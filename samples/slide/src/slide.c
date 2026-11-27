/******************************************************************************
 *	slide.c:	スライドボリュームのサンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	スライドボリュームとは、水平な溝の上につまみ（サム）が乗ってる形です。
 *	他のコントロールと同じようにCMOpenを呼び出して初期情報の設定を行います。
 *	コントロールの大きさによって、サムの大きさは変わりません。
 *	溝の長さは、指定したレクタングルによって変わります。
 *	タイトルは表示されません。
 *	クリック、ドラッグ可能な領域はサムの上のみです。
 *	サムが押され、そのまま縦方向にドラッグした場合は、直接サムの上でなくて
 *	も操作することができます。
 *	スライドボリュームは、連続的な値（線形的な値）を設定するのに用います。
 *	最小値、最大値は任意の値を設定してください。
 *	そのあと、CMDrawにウィンドウポインタを渡すことで、そのウィンドウに属す
 *	コントロールがすべて描画されます。（ただし可視状態のもののみ）
 *	るコントロールが押されたかどうかは、SXCallCtrlMを呼び出して調べます。
 *	返されたパートコードが押されたコントロールの識別子です。
 *	int として負の値であればエラーです。（CONTROL.H参照）
 *	スライドボリュームが操作された状態で、SXCallCtrlMから戻ってきたときに
 *	は、操作されたスライドボリュームには新しい値が設定され、その値に対応し
 *	た位置にサムが描画されていますので、特別な処理を行う必要はありません。
 */
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "slide.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/
Rect bounds = {				/* スライドボリュームの位置と大きさ */
	SLD_X, SLD_Y, SLD_X + SLDVOL_H + SLD_W, SLD_Y + SLDVOL_V
};

/******************************************************************************
 *	main():		メイン関数
 ******************************************************************************
 */
int main(void)
{
	ComVal cv;			/* 共通変数			*/

	if (!init(&cv)) {		/* 初期化処理を行う		*/
		showErrDialog(&cv);	/* エラーダイアログを表示する	*/
		cv.endFlag = TRUE;	/* 終了フラグをセットする	*/
	}
	/* 終了フラグがセットされるまでループする */
	while (!cv.endFlag) {
		cv.errorCode = 0;	/* エラーコードをクリアする	*/
		/* タスクマンからイベントを取得する */
		TSEventAvail(cv.eventMask, &cv.event);
		/* 自分をカレントグラフにする */
		GMSetGraph(&cv.windowPtr->graph);

		/* 各イベントに対応した処理を行う */
		switch (cv.event.ts.what) {
		case E_MSLDOWN:		/* マウスレフトダウンイベント	*/
			msLDownEvent(&cv);
			break;
		case E_KEYDOWN:		/* キーダウンイベント		*/
			keyDownEvent(&cv);
			break;
		case E_UPDATE:		/* アップデートイベント		*/
			updateEvent(&cv);
			break;
		case E_ACTIVATE:	/* アクティベートイベント	*/
			activateEvent(&cv);
			break;
		case E_SYSTEM1:		/* システムイベント		*/
		case E_SYSTEM2:
			systemEvent(&cv);
			break;
		}
		if (cv.errorCode != 0)	/* エラーが発生したか？		*/
			showErrDialog(&cv); /* エラーダイアログを表示する */
	}
	/* 終了手続きを行う */
	endProc(((cv.errorCode == 0) ? EXIT_SUCCESS : EXIT_FAILURE), &cv);

	return 0;
}

/******************************************************************************
 *	init():		初期化処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  初期化成功
 *				= FALSE: 初期化失敗（終了）
 *	注釈:	共通変数の初期化、アボート処理関数の登録、ウィンドウの作成と
 *		表示などを行う。
 */
BOOLEAN init(ComVal *pcv)
{
	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->sldVolHdl = NULL;		/* スライドボリュームのコントロールハンドル */

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* バックグラウンドカラーをライトグレーにする */
	GMBackColor(G_LGRAY);
	GMFontMode(G_PSET);		/* フォントモードをPSETにする	*/

	if (!createControl(pcv)) {	/* コントロールを作成する	*/
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	WMShow(pcv->windowPtr);		/* ウィンドウを表示する		*/
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createWindow():	ウィンドウの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createWindow(ComVal *pcv)
{
	int paramFlags;			/* パラメータの有無		*/
	Rect rc;
	Task task;			/* タスク管理レコード		*/

	static Rect winSize = { 0, 0, WIN_H, WIN_V }; /* ウィンドウサイズ */

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	paramFlags = TSTakeParam(	/* コマンドラインを解析する	*/
		task.command,		/* コマンドライン		*/
		&rc,			/* 指定されたウィンドウ位置	*/
		NULL,			/* 最終文字列を格納しない	*/
		0,			/* アドレステーブルを保存しない	*/
		NULL,			/* アドレステーブルを作成しない	*/
		NULL);			/* ポインタを確保しない		*/
	if (!(paramFlags & 1)) {	/* ウィンドウ位置の指定があるか？ */
		/* ない場合、システムからウィンドウの左上座標を取得する */
		rc = winSize;
		GMSlideRect(&rc, TSGetWindowPos());
	}

	pcv->windowPtr = WMOpen(	/* ウィンドウをオープンする	*/
		NULL,			/* ウィンドウポインタを確保する	*/
		&rc,			/* ウィンドウの表示位置		*/
		WINTITLE,		/* ウィンドウタイトル		*/
		FALSE,			/* オープン時に描画しない	*/
		WI_STD2 << 4,		/* タイトルの広い標準ウィンドウ	*/
		W_FRONT,		/* 一番手前に表示する		*/
		TRUE,			/* クローズボタンを使用する	*/
		TSGetID());		/* 自分のタスクＩＤ		*/
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createControl():	コントロールの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createControl(ComVal *pcv)
{
	pcv->sldVolHdl = CMOpen(	/* スライドボリュームを作成する	*/
		pcv->windowPtr,		/* ウィンドウポインタ		*/
		&bounds,		/* 描画する位置と大きさ		*/
		NONTITLE,		/* タイトルは意味がない		*/
		TRUE,			/* 描画許可フラグ		*/
		50,			/* コントロールの初期値		*/
		0,			/* コントロールの最小値		*/
		100,			/* コントロールの最大値		*/
		CI_SLDVOL << 4,		/* スライドボリュームのリソースＩＤ×16 */
		0);			/* ユーザーの初期値		*/
	if (pcv->sldVolHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	msLDownEvent():	マウスレフトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:
 *	ウィンドウ上でマウスの左ボタンが押された場合の処理を行う。
 *	この処理でクローズボタンによる終了、ウィンドウの移動が可能となります。
 */
void msLDownEvent(ComVal *pcv)
{
	int partCode;			/* ウィンドウのパートコード	*/
	Window *wTemp;			/* テンポラリウィンドウポインタ	*/

	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		/* ウィンドウがインアクティブで、OPT.1キーが押されてないか？ */
		if (!pcv->activeFlag && !(pcv->event.ev.how & KS_OPT1)) {
			/* ウィンドウをアクティブにする */
			WMSelect(pcv->windowPtr);
			/* ボタンが押された場所のパートコードを取得する */
			partCode = WMFind(pcv->event.ev.where.x_y, &wTemp);
			/* タイトルバー以外か、左ボタンが離されたか？ */
			if (partCode != W_INDRAG || !EMLStill())
				return;
		}
		/* マウスのボタンが押されている間、ウィンドウ上の各種処理を
		   システムに任せて、ボタンが押された、または離された場所の
		   パートコードを取得する */
		partCode = SXCallWindM(pcv->windowPtr, &pcv->event);
		switch (partCode) {
		case W_INCLOSE:		/* クローズボタン		*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			checkControl(pcv); /* コントロールをチェックする */
			break;
		}
	}
}

/******************************************************************************
 *	checkControl():	コントロールのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void checkControl(ComVal *pcv)
{
	int partCode;			/* コントロールのパートコード	*/
	Control **ctrlHdl;		/* コントロールハンドル		*/

	/* マウスのボタンが押されている間、コントロールの各種処理をシステムに
	   任せて、コントロールハンドルとボタンが押された、または離された場所
	   のパートコードを取得する */
	partCode = SXCallCtrlM(pcv->windowPtr, &pcv->event, 0, 0, 0, &ctrlHdl);
	/* スライドボリュームで、ハンドルが一致したら */
	if (partCode == C_INTHUMB && ctrlHdl == pcv->sldVolHdl)
		drawVal(pcv, ctrlHdl, LONGWORD(57, 37)); /* 現在値を描画する */
}

/******************************************************************************
 *	keyDownEvent():	キーダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	OPT.1+'Q'キーでの終了処理を行う。
 */
void keyDownEvent(ComVal *pcv)
{
	int shortCut;			/* ショートカットキー		*/

	if (pcv->event.ev.how & KS_OPT1) { /* OPT.1キーが押されたか？	*/
		/* キー入力した文字を大文字に変換する */
		shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
		if (shortCut == 'Q')	/* 終了か？			*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
	}
}

/******************************************************************************
 *	updateEvent():	アップデート処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:
 *	アップデート処理としてウィンドウ内部を描画する。
 *	この処理を行わないと、自分より下のウィンドウのアップデートやアイドル
 *	イベントの処理ができなくなります。
 */
void updateEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		WMUpdate(pcv->windowPtr); /* アップデートを開始する	*/
		drawGraph(pcv);		/* ウィンドウ内部を描画する	*/
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
	}
}

/******************************************************************************
 *	drawGraph():	ウィンドウ内部の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawGraph(ComVal *pcv)
{
	int lastBC;

	static Rect rcpart = { 55, 35, 77, 50 };

	/* カレントグラフは、すでに設定されている */

	lastBC = GMBackColor(G_WHITE);	/* バックグラウンドカラーを白にする */
	GMShadowRect(&rcpart);		/* 現在値の表示窓を描画する	*/
	GMBackColor(lastBC);		/* バックグラウンドカラーを元に戻す */
	GMShadowStrZ("0",   LONGWORD( 85, 12)); /* 目盛りの最小値表示	*/
	GMShadowStrZ(" 50", LONGWORD(124, 12)); /* 目盛りの中間値表示	*/
	GMShadowStrZ("100", LONGWORD(176, 12)); /* 目盛りの最大値表示	*/

	CMDraw(pcv->windowPtr);		/* すべてのコントロールを描画する */
	calcScale(&bounds, 10);		/* 目盛りを描画する		*/
	drawVal(pcv, pcv->sldVolHdl, LONGWORD(57, 36)); /* 現在値を描画する */
}

/******************************************************************************
 *	activateEvent():	アクティベートイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	アクティブ、インアクティブによるアクティブフラグの切り替えと、
 *		イベントマスクの切り替えを行う。
 */
void activateEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		pcv->activeFlag = TRUE;	/* アクティブフラグをセットする	*/
		/* アクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK | EM_KEYDOWN;
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK;
	}
}

/******************************************************************************
 *	systemEvent():	システムイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	全ウィンドウのクローズ、全タスクの終了、ウィンドウのセレクトに
 *		対応した処理を行う。
 */
void systemEvent(ComVal *pcv)
{
	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	}
}

/******************************************************************************
 *	showErrDialog():	エラーダイアログの表示
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void showErrDialog(ComVal *pcv)
{
	int i;

	static struct {			/* エラー情報			*/
		int code;		/* エラーコード			*/
		int manager;		/* 使用するマネージャ		*/
		int flag;		/* 表示フラッグ			*/
		char *message;		/* エラーメッセージ		*/
	} errInfo[] = {
		{ 1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{ 2, 2, D_RED,    "ウィンドウが作成できません。" },
		{ 3, 2, D_RED,    "コントロールが作成できません。" },
		{ 0, 1, D_YELLOW, "エラーが発生しました。" }
	};

	for (i = 0; errInfo[i].code != 0; i++) /* エラーコードを捜す	*/
		if (errInfo[i].code == pcv->errorCode)
			break;
	switch (errInfo[i].manager) {	/* マネージャの選択		*/
	case 1:				/* ダイアログマン		*/
		DMError(errInfo[i].flag | D_CONFIRM, errInfo[i].message);
		break;
	case 2:				/* タスクマン			*/
		TSErrDialogN(errInfo[i].flag | D_CONFIRM, errInfo[i].message);
		break;
	}
}

/******************************************************************************
 *	endProc():	終了手続き
 ******************************************************************************
 *	引数:	int code	終了コード
 *		ComVal *pcv	共通変数へのポインタ
 *	注釈:	ハンドルの解放やウィンドウの廃棄と、プログラムの終了を行う。
 */
void endProc(int code, ComVal *pcv)
{
	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL) {
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	drawVal():	指定の位置へのコントロールの現在値の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Control **ctrlHdl	コントロールハンドル
 *		LPoint lpt		ペン位置
 */
void drawVal(ComVal *pcv, Control **ctrlHdl, LPoint lpt)
{
	int val, lastBC;
	char str[16];

	/* カレントグラフは、すでに設定されている */

	val = CMValueGet(ctrlHdl);
	sprintf(str, "%3d\0", val);
	GMMove(lpt);			/* ペンを指定の位置へ移動する	*/
	lastBC = GMBackColor(G_WHITE);	/* バックグラウンドカラーを白にする */
	GMDrawStrZ(str);		/* 現在値を描画する		*/
	GMBackColor(lastBC);		/* バックグラウンドカラーを元に戻す */
}

/******************************************************************************
 *	calcScale():	スライドボリュームの目盛り位置を算出
 ******************************************************************************
 *	引数:	Rect *prc	スライドボリュームのレクタングルへのポインタ
 *		int div	目盛りの分解能
 */
void calcScale(Rect *prc, int div)
{
	int i, sd, sp;
	Point pt;

	sd = SLD_W * 1000 / div;
	pt.p.y = prc->d.top - 1;

	for (i = 0; i < div; i++) {
		sp = sd * i / 1000;
		pt.p.x = prc->d.left + sp + 5;
		drawScale(4, pt.x_y);
	}
	for (i = 0; i < 3; i++) {
		sp = sd * i * 5 / 1000;
		pt.p.x = prc->d.left + sp + 5;
		drawScale(8, pt.x_y);
	}
}

/******************************************************************************
 *	drawScale():	スライドボリュームの目盛りの描画
 ******************************************************************************
 *	引数:	int height	目盛りの高さ
 *		LPoint lpt	目盛りの描画位置
 */
void drawScale(int height, LPoint lpt)
{
	int lastFC;
	Rect rc;

	/* カレントグラフは、すでに設定されている */

	rc.l.l_t = lpt;
	rc.l.r_b = lpt;
	rc.d.top -= height;
	rc.d.right++;
	/* 傾斜していない直線は、GMLineよりGMFillRectを利用した方が処理が軽い */
	GMFillRect(&rc);		/* 目盛りの線を描画する		*/
	rc.d.left++;
	rc.d.right++;
	lastFC = GMForeColor(G_WHITE);	/* フォアグラウンドカラーを白にする */
	GMFillRect(&rc);		/* 目盛りの影を描画する		*/
	GMForeColor(lastFC);		/* フォアグラウンドカラーを元に戻す */
}
