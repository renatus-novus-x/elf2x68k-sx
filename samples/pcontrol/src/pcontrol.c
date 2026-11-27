/******************************************************************************
 *	pcontrol.c:	複数コントロールの組み合わせサンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	各種ボタンやスライドボリュームを使用した、コントロールマンのサンプルで
 *	す。
 *	チェックボックスがＯＮの場合は、数値調整ボタンとスライドボリュームが同
 *	期します。
 *	どちらかの値が変化したら、それに合わせてもう一方の値も変化します。
 *	チェックボックスがＯＦＦの場合は、同期しません。
 *	ラジオボタンの「する」が選択されていれば、文字ボタンは選択可能な状態に
 *	なり、ラジオボタンの「しない」が選択されている場合は、文字ボタンは選択
 *	不可な状態に設定されます。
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
#include "pcontrol.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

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
	/* スライドボリュームのコントロールハンドル */
	pcv->sldVolHdl = NULL;
	/* 数値調整ボタンのコントロールハンドル*/
	pcv->adjBtnHdl = NULL;
	/* チェックボックスのコントロールハンドル*/
	pcv->chkBoxHdl = NULL;
	pcv->chrBtnHdl = NULL;		/* 文字ボタンのコントロールハンドル*/
	pcv->radBtn1Hdl = NULL;		/* ラジオボタン１の	  〃	*/
	pcv->radBtn2Hdl = NULL;		/* ラジオボタン２の	  〃	*/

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
	static Rect bounds[6] = {	/* コントロールの位置と大きさ	*/
		/* スライドボリューム */
		{ SLD_X, SLD_Y, SLD_X + SLDVOL_H + SLD_W, SLD_Y + SLDVOL_V },
		/* 数値調整ボタン */
		{ ADJ_X, ADJ_Y, ADJ_X + ADJBTN_H + 6 * 3, ADJ_Y + ADJBTN_V },
		/* チェックボックス */
		{ CHK_X, CHK_Y, CHK_X + CHKBOX_H, CHK_Y + CHKBOX_V },
		/* 文字ボタン */
		{ CHR_X, CHR_Y, CHR_X + CHRBTN_H + 12 * 3, CHR_Y + CHRBTN_V },
		/* ラジオボタン１ */
		{ RAD1_X, RAD1_Y, RAD1_X + RADBTN_H, RAD1_Y + RADBTN_V },
		/* ラジオボタン２ */
		{ RAD2_X, RAD2_Y, RAD2_X + RADBTN_H, RAD2_Y + RADBTN_V }
	};

	/* コントロールのオープンは、描画順序の逆順で行う */
	/* ラジオボタン２を作成する */
	pcv->radBtn2Hdl = CMOpen(pcv->windowPtr, &bounds[5],
		NONTITLE, TRUE, 0, 0, 1, CI_RADBTN << 4, 0);
	if (pcv->radBtn2Hdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* ラジオボタン１を作成する */
	pcv->radBtn1Hdl = CMOpen(pcv->windowPtr, &bounds[4],
		NONTITLE, TRUE, 1, 0, 1, CI_RADBTN << 4, 0);
	if (pcv->radBtn1Hdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* 文字ボタンを作成する */
	pcv->chrBtnHdl = CMOpen(pcv->windowPtr, &bounds[3],
		(_LASCII)"\x06ボタン", TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	if (pcv->chrBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* チェックボックスを作成する */
	pcv->chkBoxHdl = CMOpen(pcv->windowPtr, &bounds[2],
		NONTITLE, TRUE, 0, 0, 1, CI_CHKBOX << 4, 0);
	if (pcv->chkBoxHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* 数値調整ボタンを作成する */
	pcv->adjBtnHdl = CMOpen(pcv->windowPtr, &bounds[1],
		(_LASCII)"\x03 50", TRUE, 50, 0, 100, CI_ADJBTN << 4, 0);
	if (pcv->adjBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* スライドボリュームを作成する */
	pcv->sldVolHdl = CMOpen(pcv->windowPtr, &bounds[0],
		NONTITLE, TRUE, 50, 0, 100, CI_SLDVOL << 4, 0);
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
	int val;			/* コントロールの値		*/
	Control **ctrlHdl;		/* コントロールハンドル		*/
	char str[16];

	/* マウスのボタンが押されている間、コントロールの各種処理をシステムに
	   任せて、コントロールハンドルとボタンが押された、または離された場所
	   のパートコードを取得する */
	partCode = SXCallCtrlM(pcv->windowPtr, &pcv->event, 0, 0, 0, &ctrlHdl);
	switch (partCode) {
	case C_INBTTN:			/* 文字ボタン			*/
		if (ctrlHdl == pcv->chrBtnHdl)
			;		/* 必要な処理をここで行う	*/
		break;
	case C_INCHECK:			/* チェックボックス（ラジオボタン）*/
		/* ラジオボタン１か？ */
		if (ctrlHdl == pcv->radBtn1Hdl) {
			CMValueSet(ctrlHdl, 1); /* 自分の値を 1(ON)にする */
			/* ラジオボタン２の値を 0(OFF)にする */
			CMValueSet(pcv->radBtn2Hdl, 0);
			/* 文字ボタンをアクティブにする */
			CMShine(pcv->chrBtnHdl, C_ACTIVE);
		/* ラジオボタン２か？ */
		} else if (ctrlHdl == pcv->radBtn2Hdl) {
			CMValueSet(ctrlHdl, 1); /* 自分の値を 1(ON)にする */
			/* ラジオボタン１の値を 0(OFF)にする */
			CMValueSet(pcv->radBtn1Hdl, 0);
			/* 文字ボタンをインアクティブにする */
			CMShine(pcv->chrBtnHdl, C_INACTIVE);
		/* チェックボックスか？ */
		} else if (ctrlHdl == pcv->chkBoxHdl) {
			/* スライドボリュームと同期するか？ */
			if (CMValueGet(pcv->chkBoxHdl)) {
				/* スライドボリュームに数値調整ボタンの値を
				   設定する */
				val = CMValueGet(pcv->adjBtnHdl);
				CMValueSet(pcv->sldVolHdl, val);
			}
		}
		break;
	case C_INDEC:			/* 数値調整ボタン		*/
	case C_ININC:
		if (ctrlHdl == pcv->adjBtnHdl)
			/* 数値調整ボタンのリピート処理を行う */
			repeatAdjBtn(pcv, partCode);
		break;
	case C_INTHUMB:			/* スライドボリューム		*/
		if (ctrlHdl == pcv->sldVolHdl) {
			/* 数値調整ボタンと同期するか？ */
			if (CMValueGet(pcv->chkBoxHdl)) {
				/* 数値調整ボタンにスライドボリュームの値を
				   設定する */
				val = CMValueGet(pcv->sldVolHdl);
				sprintf(str, "\x03%3d", val);
				CMTitleSet(pcv->adjBtnHdl, (_LASCII)str);
				CMValueSet(pcv->adjBtnHdl, val);
			}
		}
		break;
	}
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
	int i, sp, lastFC;
	Rect rc;

	static Rect rcpart[2] = {
		{ PART1_L, PART1_T, PART1_R, PART1_B },
		{ PART1_L, PART1_T, PART1_R, PART1_B }
	};

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */

	/* パーティション（影付きレクタングル）を描画する */
	GMShadowRect(&rcpart[0]);
	GMShadowRect(&rcpart[1]);
	GMShadowStrZ("文字ボタンの使用", LONGWORD(TTL1_X, TTL1_Y));
	GMShadowStrZ("する    しない", LONGWORD(TTL2_X, TTL2_Y));
	GMShadowStrZ("ｽﾗｲﾄﾞﾎﾞﾘｭｰﾑと数値調整ﾎﾞﾀﾝの同期", LONGWORD(TTL3_X, TTL3_Y));

	CMDraw(pcv->windowPtr);		/* すべてのコントロールを描画する */
	/* スライドボリュームの目盛りを描画する */
	rc.d.top = SLD_Y - 5;
	rc.d.bottom = SLD_Y - 1;
	for (i = 0; i <= 10; i++) {
		sp = (i != 10) ? SLD_W * 100 * i / 1000 : SLD_W;
		rc.d.left = SLD_X + 5 + sp;
		rc.d.right = rc.d.left + 1;
		/* 傾斜していない直線は、GMLineよりGMFillRectを利用した方が
		   処理が軽い */
		GMFillRect(&rc);	/* 目盛りの線を描画する		*/
		rc.d.left++;
		rc.d.right++;
		/* フォアグラウンドカラーを白にする */
		lastFC = GMForeColor(G_WHITE);
		GMFillRect(&rc);	/* 目盛りの影を描画する		*/
		GMForeColor(lastFC);	/* フォアグラウンドカラーを元に戻す */
	}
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
 *	repeatAdjBtn():	数値調整ボタンのリピート処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int partCode	コントロールのパートコード
 *	注釈:
 *	数値調整ボタンが押されたままのとき、リピート処理を行います。
 *	リピート時間の調整のためのディレイを行い、コントロールの値を変更します。
 */
void repeatAdjBtn(ComVal *pcv, int partCode)
{
	int max, min, val;		/* 数値調整ボタンの値		*/
	int start;			/* リピート開始時のシステム時間	*/
	int wait = ADJFIRST;		/* 待時間（リピート開始時間）	*/
	BOOLEAN syncFlag;		/* スライドボリュームとの同期フラグ */
	Control **ctrlHdl = pcv->adjBtnHdl; /* コントロールハンドル	*/
	char str[16];

	max = CMMaxGet(ctrlHdl);	/* コントロールの最大値を取得する */
	min = CMMinGet(ctrlHdl);	/* コントロールの最小値を取得する */
	/* スライドボリュームとの同期フラグを設定する */
	syncFlag = CMValueGet(pcv->chkBoxHdl);
	/* マウスの左ボタンが離されるまで、リピート処理を行う */
	do {
		start = EMSysTime();	/* システム時間を取得する	*/
		/* 押されているのは数値調整ボタンか？ */
		if (ctrlHdl == pcv->adjBtnHdl) {
			/* 押されたボタンを強調表示する */
			CMShine(ctrlHdl, partCode);
			val = CMValueGet(ctrlHdl); /* 現在値を取得する	*/
			switch (partCode) {
			case C_ININC:	/* 増加ボタン			*/
				if (++val > max) /* 値が最大値より大きいか？ */
					val = max;
				break;
			case C_INDEC:	/* 減少ボタン			*/
				if (--val < min) /* 値が最小値より小さいか？ */
					val = min;
				break;
			}
			/* 経過時間が待時間の半分を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait / 2 && EMLStill())
				;
			/* コントロールタイトルを書き換える */
			sprintf(str, "\x03%3d", val);
			CMTitleSet(ctrlHdl, (_LASCII)str);
			CMValueSet(ctrlHdl, val); /* 新しい値をセットする */
			/* スライドボリュームと同期するか？ */
			if (syncFlag != 0)
				/* スライドボリュームに数値調整ボタンの値を
				   設定する */
				CMValueSet(pcv->sldVolHdl, val);
			/* 経過時間が待時間を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait && EMLStill())
				;
			wait = ADJNEXT;	/* 待時間にリピート間隔を設定する */
		}
		/* マウスがコントロールの上か調べる */
		partCode = CMFind(EMMSLoc(), pcv->windowPtr, &ctrlHdl);
	} while (EMLStill());		/* 左ボタンが離されたら終わり	*/
}
