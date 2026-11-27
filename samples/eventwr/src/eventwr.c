/******************************************************************************
 *	eventwr.c:	イベントの描画
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	このプログラムは、各種イベントの内容（状態）をウィンドウ上に描画します。
 *	アイドルイベントではマウスポインタの現在位置（グローバル座標系）、
 *	マウス関係のイベントではボタンのアップダウンおよびダブルクリック、
 *	キーダウンイベントではASCIIコード、シフトキービットを各々リアルタイム
 *	で描画します。
 *	ダブルクリックはイベントとして知らされるのではなく、２度マウスのボタン
 *	がクリックされた時間の差を調べて、アプリケーション側で判断しなくてはな
 *	りません。
 *
 *	使用方法:	マウスや、キーボードの操作を行う。
 */
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "eventwr.h"		/* このプログラム固有のヘッダファイル	*/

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
		/* 自分をカレントグラフにする */
		GMSetGraph(&cv.windowPtr->graph);

		/* 各イベントに対応した処理を行う */
		switch (cv.event.ts.what) {
		case E_IDLE:		/* アイドルイベント		*/
			idleEvent(&cv);
			break;
		case E_MSLDOWN:		/* マウスレフトダウンイベント	*/
			msLDownEvent(&cv);
			break;
		case E_MSLUP:		/* マウスレフトアップイベント	*/
			msLUpEvent(&cv);
			break;
		case E_MSRDOWN:		/* マウスライトダウンイベント	*/
			msRDownEvent(&cv);
			break;
		case E_MSRUP:		/* マウスライトアップイベント	*/
			msRUpEvent(&cv);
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
	int i;

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->lastLpt = 0;		/* 前のポインタ座標		*/
	pcv->lastTime[MSL] = 0;		/* マウスのボタンが最後に押された時間 */
	pcv->lastTime[MSR] = 0;
	for (i = 0; i < 6; i++)
		pcv->dispStr[i][0] = 0;	/* 表示文字列			*/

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
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	現在のポインタ座標の表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	Point pt;

	pt = pcv->event.ev.where;	/* ポインタ座標を取得する	*/
	if (pcv->lastLpt != pt.x_y) {	/* マウスが移動したか？		*/
		/* 表示文字列を作成する */
		sprintf(pcv->dispStr[PTX], "%4d\0", pt.p.x);
		sprintf(pcv->dispStr[PTY], "%4d\0", pt.p.y);
		drawDispStr(pcv, PTX);	/* 表示文字列を描画する		*/
		drawDispStr(pcv, PTY);
		pcv->lastLpt = pt.x_y;	/* 現在のポインタ座標を保存する	*/
	}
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
			/* タイトルバー以外で、ウィンドウの外側か、
			   左ボタンが離されたか？ */
			if (partCode != W_INDRAG && partCode != W_ININSIDE
			 || !EMLStill())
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
			/* マウスのボタンダウン状態を描画する */
			drawMSDown(pcv, MSL);
			break;
		}
	}
}

/******************************************************************************
 *	msLUpEvent():	マウスレフトアップイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの左ボタンが離された場合の処理を行う。
 */
void msLUpEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr)
		/* マウスのボタンアップ状態を描画する */
		drawMSUp(pcv, MSL);
}

/******************************************************************************
 *	msRDownEvent():	マウスライトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの右ボタンが押された場合の処理を行う。
 */
void msRDownEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr)
		/* マウスのボタンダウン状態を描画する */
		drawMSDown(pcv, MSR);
}

/******************************************************************************
 *	msRUpEvent():	マウスライトアップイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの右ボタンが離された場合の処理を行う。
 */
void msRUpEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr)
		/* マウスのボタンアップ状態を描画する */
		drawMSUp(pcv, MSR);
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
	/* 表示文字列を作成する */
	sprintf(pcv->dispStr[ASC], " %-2c\0", pcv->event.ev.whom.key.ascii);
	sprintf(pcv->dispStr[SFT], " %08x \0", pcv->event.ev.how);
	drawDispStr(pcv, ASC);		/* 表示文字列を描画する		*/
	drawDispStr(pcv, SFT);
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
	int i;

	static Rect strFrame[6] = {	/* 文字列表示フレーム		*/
		{ STR1_X - 2, STR1_Y - 1, STR1_X +  4 * 6 + 2, STR1_Y + 12 + 2 },
		{ STR2_X - 2, STR2_Y - 1, STR2_X +  4 * 6 + 2, STR2_Y + 12 + 2 },
		{ STR3_X - 2, STR3_Y - 1, STR3_X + 14 * 6 + 2, STR3_Y + 12 + 2 },
		{ STR4_X - 2, STR4_Y - 1, STR4_X + 14 * 6 + 2, STR4_Y + 12 + 2 },
		{ STR5_X - 2, STR5_Y - 1, STR5_X +  3 * 6 + 2, STR5_Y + 12 + 2 },
		{ STR6_X - 2, STR6_Y - 1, STR6_X + 10 * 6 + 2, STR6_Y + 12 + 2 }
	};

	/* カレントグラフは、すでに設定されている */

	/* 固定文字列を描画する */
	GMShadowStrZ("ポインタ座標(X,Y)", LONGWORD(TTL1_X, TTL1_Y));
	GMShadowStrZ("マウス左ボタン",    LONGWORD(TTL2_X, TTL2_Y));
	GMShadowStrZ("マウス右ボタン",    LONGWORD(TTL3_X, TTL3_Y));
	GMShadowStrZ("キーボード",        LONGWORD(TTL4_X, TTL4_Y));
	for (i = 0; i < 6; i++)
		GMShadowRect(&strFrame[i]); /* 文字列表示フレームを描画する */
	drawDispStr(pcv, ALL);		/* 表示文字列を描画する		*/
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
	if (pcv->windowPtr != NULL)
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	drawMSDown():	マウスボタンダウンイベント情報の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int mode	表示文字列の種類（MSL, MSR）
 */
void drawMSDown(ComVal *pcv, int mode)
{
	/* マウスの左ボタンがダブルクリックされたか？ */
	if (pcv->event.ts.when - pcv->lastTime[mode] <= EMDClickGet()) {
		pcv->lastTime[mode] = 0;
		/* 表示文字列を作成する */
		sprintf(pcv->dispStr[mode], " %-13s", "DOUBLE CLICK");
	} else
		/* 表示文字列を作成する */
		sprintf(pcv->dispStr[mode], " %-13s", "DOWN");
	drawDispStr(pcv, mode);		/* 表示文字列を描画する		*/
	/* 最後にマウスのボタンが押された時間を設定する */
	pcv->lastTime[mode] = pcv->event.ts.when;
}

/******************************************************************************
 *	drawMSUp():	マウスボタンアップイベント情報の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int mode	表示文字列の種類（MSL, MSR）
 */
void drawMSUp(ComVal *pcv, int mode)
{
	/* 表示文字列を作成する */
	sprintf(pcv->dispStr[mode], " %-13s", "U P");
	drawDispStr(pcv, mode);		/* 表示文字列を描画する		*/
}

/******************************************************************************
 *	drawDispStr():	表示文字列の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int mode	表示文字列の種類（ALL～SFT）
 */
void drawDispStr(ComVal *pcv, int mode)
{
	int i;

	static LPoint strPos[6] = {	/* 文字列表示位置		*/
		LONGWORD(STR3_X, STR3_Y), /* マウス左ボタン		*/
		LONGWORD(STR4_X, STR4_Y), /* マウス右ボタン		*/
		LONGWORD(STR1_X, STR1_Y), /* ポインタ座標Ｘ		*/
		LONGWORD(STR2_X, STR2_Y), /*      〃     Ｙ		*/
		LONGWORD(STR5_X, STR5_Y), /* ASCIIコード（キーボード）	*/
		LONGWORD(STR6_X, STR6_Y)  /* シフトキービット（ 〃  ）	*/
	};

	/* カレントグラフは、すでに設定されている */

	if (mode != ALL) {
		GMMove(strPos[mode]);	/* ペンを指定の位置へ移動する	*/
		GMDrawStrZ(pcv->dispStr[mode]); /* 文字列を描画する	*/
	} else
		for (i = 0; i < 6; i++) {
			GMMove(strPos[i]); /* ペンを指定の位置へ移動する */
			GMDrawStrZ(pcv->dispStr[i]); /* 文字列を描画する */
		}
}
