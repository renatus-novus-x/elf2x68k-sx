/******************************************************************************
 *	comm.c:		タスク間通信のサンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	このタスクを２つ以上起動して、タスク間の通信を行います。
 *	あるタスクの[送信]ボタンを押すことにより、相手側のタスクへイベントを発
 *	行しています。
 *	[送信]ボタンが押されたときに、自分と同じ名前のタスクをTSFindOwnで捜し
 *	て、存在していればTSSendMesによりE_SYSTEM2イベントでwhat2をMESSAGE(128)
 *	としてイベントを発行します。
 *	また、自分と同じ名前のタスクが複数存在する場合は、TSFindTsknですべて捜
 *	して、イベントを発行します。
 *	イベントを受け取った側は、その旨を表示します。
 *	通信の手段としては、TSSendMesとTSCommunicateを使う２通りがありますが、
 *	このサンプルでは、TSSendMesを使用しています。
 *	いずれの場合もイベントは13(E_SYSTEM2)に固定で、これはシステムにより決
 *	められています。
 *	またwhat2の値は、-32768～127までがシステム予約なので、128～32767を使用
 *	します。
 *
 *	使用方法:
 *	このタスクを複数起動してウィンドウ上の[送信]ボタンを押すと、他のウィン
 *	ドウにメッセージが送信され、メッセージが表示されます。
 */
#include <ctype.h>
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "comm.h"		/* このプログラム固有のヘッダファイル	*/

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
		case E_MSRDOWN:		/* マウスライトダウンイベント	*/
			msRDownEvent(&cv);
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
	pcv->chrBtnHdl = NULL;		/* 文字ボタンのコントロールハンドル */
	pcv->tEditHdl = NULL;		/* テキストエディットハンドル	*/
	pcv->sendStr = NULL;		/* 送信文字列のハンドル		*/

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
	if (!createText(pcv)) {		/* テキストエディットを作成する	*/
		pcv->errorCode = 4;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* 送信文字列のハンドルを確保する */
	pcv->sendStr = MMChHdlNew(LENMAX);
	if (pcv->sendStr == NULL) {
		pcv->errorCode = 8;	/* 確保できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	WMShow(pcv->windowPtr);		/* ウィンドウを表示する		*/
	/* テキストエディットの表示モードをオンにする */
	TMShow(pcv->tEditHdl);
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
	static Rect bounds = {		/* 文字ボタンの位置と大きさ	*/
		CHR_X - (CHRBTN_H + 12 * 2), CHR_Y - CHRBTN_V, CHR_X, CHR_Y
	};

	pcv->chrBtnHdl = CMOpen(	/* 文字ボタンを作成する		*/
		pcv->windowPtr,		/* ウィンドウポインタ		*/
		&bounds,		/* 描画する位置と大きさ		*/
		(_LASCII)"\x04送信",	/* 文字ボタンのタイトル		*/
		TRUE,			/* 描画許可フラグ		*/
		0,			/* コントロールの初期値		*/
		0,			/* コントロールの最小値		*/
		1,			/* コントロールの最大値		*/
		CI_CHRBTN << 4,		/* 文字ボタンのリソースＩＤ×16	*/
		0);			/* ユーザーの初期値		*/
	if (pcv->chrBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createText():	テキストエディットの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createText(ComVal *pcv)
{
	int ret;

	static Rect rctext = {		/* テキスト入力欄の表示位置	*/
		TXT_L, TXT_T, TXT_R, TXT_B
	};

	static short funcKeyTbl[] = {	/* ファンクションキーアサインテーブル */
		K_HOME,  0,		/* [HOME]	*/
		K_DEL,   0x07,		/* [DEL]	*/
		K_RUP,   0x03,		/* [ROLL UP]	*/
		K_RDOWN, 0x12,		/* [ROLL DOWN]	*/
		K_UNDO,  0,		/* [UNDO]	*/
		K_LEFT,  0x13,		/* [←]		*/
		K_UP,    0x05,		/* [↑]		*/
		K_RIGHT, 0x04,		/* [→]		*/
		K_DOWN,  0x18,		/* [↓]		*/
		K_CLR,   0,		/* [CLR]	*/
		K_HELP,  0,		/* [HELP]	*/
		K_INS,   0,		/* [INS]	*/
		0, 0			/* テーブル終端	*/
	};

	ret = TMNew2(			/* テキストエディットを作成する	*/
		&rctext,		/* ディスティネーションレクタングル */
		&rctext,		/* ビューレクタングル		*/
		&pcv->windowPtr->graph,	/* グラフポインタ		*/
		&pcv->tEditHdl);	/* 確保したテキストエディットハンドル */
	if (ret < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* テキストエディットの表示モードをオフにする */
	TMHide(pcv->tEditHdl);
	(*pcv->tEditHdl)->lenMax = LENMAX; /* 入力最大文字数を設定する	*/
	(*pcv->tEditHdl)->lineHeight = T_LHEIGHT; /* 改行幅を設定する	*/
	(*pcv->tEditHdl)->editMode = 0;	/* 編集モードを通常表示にする	*/
	/* ファンクションキーアサインテーブルを設定する */
	(*pcv->tEditHdl)->funcCode = funcKeyTbl;

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	カーソルを点滅表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	TMEventW(pcv->tEditHdl, &pcv->event); /* カーソルを点滅させる	*/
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
	/* [送信]ボタンか？ */
	if (partCode == C_INBTTN && ctrlHdl == pcv->chrBtnHdl)
		/* 同名のすべてのタスクにメッセージを送信する */
		sendMessage(pcv);
	else
		/* テキストエディットに関しての処理を行う */
		TMEventW(pcv->tEditHdl, &pcv->event);
}

/******************************************************************************
 *	msRDownEvent():	マウスライトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの右ボタンが押された場合の処理を行う。
 */
void msRDownEvent(ComVal *pcv)
{
	int lastBC;

	/* カレントグラフは、すでに設定されている */

	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1)) {
		/* バックグラウンドカラーを白にする */
		lastBC = GMBackColor(G_WHITE);
		/* ポップアップメニューの処理を行う */
		TMEventW(pcv->tEditHdl, &pcv->event);
		GMBackColor(lastBC);	/* バックグラウンドカラーを元に戻す */
	}
}

/******************************************************************************
 *	keyDownEvent():	キーダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	キーの入力と、OPT.1+'Q'キーでの終了処理を行う。
 */
void keyDownEvent(ComVal *pcv)
{
	int keyCode;			/* キーコード			*/
	int shortCut;			/* ショートカットキー		*/
	int lastBC;

	/* カレントグラフは、すでに設定されている */

	/* キーコードをファンクションキーアサインテーブルで変換する */
	keyCode = TMKeyToAsk(pcv->tEditHdl, &pcv->event);
	if (keyCode == -2) {		/* テーブルに登録されてないか？	*/
		/* OPT.1キーが押されたか？ */
		if (pcv->event.ev.how & KS_OPT1) {
			/* キー入力した文字を大文字に変換する */
			shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
			if (shortCut == 'Q') { /* 終了か？		*/
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
				return;
			}
		}
		/* リターンキーが押されたか？ */
		if (pcv->event.ev.whom.key.ascii == '\r') {
			sendMessage(pcv); /* 現在編集中の文字列を送信する */
			return;
		}
	}
	lastBC = GMBackColor(G_WHITE);	/* バックグラウンドカラーを白にする */
	TMEventW(pcv->tEditHdl, &pcv->event); /* 通常のキー処理を行う	*/
	GMBackColor(lastBC);		/* バックグラウンドカラーを元に戻す */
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
		if (pcv->activeFlag)	/* ウィンドウがアクティブか？	*/
			TMCaret(pcv->tEditHdl, 0); /* カーソルを消去する */
		WMUpdate(pcv->windowPtr); /* アップデートを開始する	*/
		drawGraph(pcv);		/* ウィンドウ内部を描画する	*/
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
		if (pcv->activeFlag)	/* ウィンドウがアクティブか？	*/
			TMCaret(pcv->tEditHdl, 1); /* カーソルを表示する */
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

	static Rect textframe = {	/* テキスト入力欄の表示位置	*/
		TXT_L - 2, TXT_T - 1, TXT_R + 2, TXT_B + 2
	};

	/* カレントグラフは、すでに設定されている */

	/* テキスト入力欄のタイトルを描画する */
	GMShadowStrZ("メッセージ", LONGWORD(TTL_X, TTL_Y));
	lastBC = GMBackColor(G_WHITE);	/* バックグラウンドカラーを白にする */
	GMShadowRect(&textframe);
	TMUpDate3(pcv->tEditHdl, &textframe); /* テキストの文字列を描画する */
	GMBackColor(lastBC);		/* バックグラウンドカラーを元に戻す */

	CMDraw(pcv->windowPtr);		/* すべてのコントロールを描画する */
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
		pcv->eventMask = EVENTMASK | EM_IDLE | EM_KEYDOWN;
		TMCaret(pcv->tEditHdl, 1); /* カーソルを表示する	*/
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK;
		TMCaret(pcv->tEditHdl, 0); /* カーソルを消去する	*/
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
	int lastBC;

	/* カレントグラフは、すでに設定されている */

	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	case MESSAGE:			/* メッセージの送信		*/
		/* バックグラウンドカラーを白にする */
		lastBC = GMBackColor(G_WHITE);
		/* タスク間通信で受信したメッセージを表示する */
		MMHdlLock((Handle)pcv->event.ts.whom);
		TMChangeText(pcv->tEditHdl, *(Handle)pcv->event.ts.whom,
			pcv->event.ts.whom2);
		MMHdlUnlock((Handle)pcv->event.ts.whom);
		GMBackColor(lastBC);	/* バックグラウンドカラーを元に戻す */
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
		{ 4, 2, D_RED,    "テキストエディットが作成できません。" },
		{ 8, 2, D_RED,    "メモリが確保できません。" },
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
		/* 送信文字列のハンドルを解放する */
		MMHdlDispose(pcv->sendStr);
		if (pcv->tEditHdl != NULL)
			/* テキストエディットハンドルを廃棄する */
			TMDispose(pcv->tEditHdl);
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	sendMessage():	メッセージの送信
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void sendMessage(ComVal *pcv)
{
	int len, taskID, findID;
	long select[3];
	Graph *lastGraph;
	Task task;			/* タスク管理レコード		*/

	/* カレントグラフは、すでに設定されている */

	MMHdlLock(pcv->sendStr);	/* ハンドルをロックする		*/
	/* TMGetTextの前に現在の選択状態を保存する */
	TMGetSelect(pcv->tEditHdl, select);
	/* 現在編集中のテキストを送信文字列にコピーする */
	len = TMGetText(pcv->tEditHdl, *pcv->sendStr, LENMAX);
	TMSetSelect(			/* 選択状態を元に戻す		*/
		pcv->tEditHdl,
		select[0],		/* 選択開始位置			*/
		select[1],		/* 選択終了位置			*/
		select[2]);		/* 現在の選択位置		*/
	MMHdlUnlock(pcv->sendStr);	/* ハンドルのロックを解除する	*/

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	taskID = TSGetID();		/* 自分のタスクＩＤを取得する	*/
	/* 自分と同じ名前のタスクがあるか調べる（戻り値の下位16ビットのみ使用
	   する）*/
	findID = (short) TSFindOwn();
	/* タスクが見付からなくなるまで続ける */
	while (findID >= 0) {
		/* 自分以外のタスクが見付かったか？ */
		if (findID != taskID) {
			/* メッセージを作成する */
			/* 送信文字列のハンドルを設定する */
			pcv->event.ts.whom = (long) pcv->sendStr;
			pcv->event.ts.whom2 = len; /* 文字数を設定する	*/
			pcv->event.ts.when = EMSysTime();
			pcv->event.ts.what2 = MESSAGE;
			pcv->event.ts.taskID = taskID;
			lastGraph = GMGetGraph(); /* カレントグラフを退避する */
			TSSendMes(	/* メッセージを送信する		*/
				findID,	/* 送信先のタスクＩＤ		*/
				&pcv->event); /* イベントレコード	*/
			GMSetGraph(lastGraph); /* カレントグラフを元に戻す */
		}
		/* さらに、自分と同じ名前のタスクがあるか調べる（戻り値の下位
		   16ビットのみ使用する）*/
		findID = (short) TSFindTskn(&task.name[0], findID);
	}
}
