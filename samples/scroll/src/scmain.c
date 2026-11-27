/******************************************************************************
 *	scmain.c:	スクロ-ル処理のサンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	このプログラムは、コントロールマンとグラフマンを使用したスクロール処理
 *	のサンプルです。
 *
 *	ウィンドウコンテンツ内の固定文字列を、スクロールバー、またはサイズボッ
 *	クスによるウインドウ拡大／縮小の要求に応じて、スクロールバーとコンテン
 *	ツへの表示処理を行います。
 */
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "scroll.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

static char	*szString[DISP_LINE] = {
"scroll.c: スクロ-ル処理のサンプル",
" ",
"コントロールマンとグラフマンを使用した、スクロール処理のサンプルです。",
"ウィンドウコンテンツ内の固定文字列（編集は出来ません）を、スクロールバー、",
"またはサイズボックスによるウインドウ拡大縮小の要求に応じて、スクロールと、",
"コンテンツへの表示処理を行います。",
" ",
"スクロール処理は、大きく分けて２つのフェーズがあります。",
"スクロールバーに対する処理と、コンテンツに対する処理で、両者の関連付けは",
"アプリケーションにまかされています。",
"すなわち、スクロールバーのサイズの設定から、スクロールボックスの位置、コン",
"テンツ内の表示処理などすべてアプリケーションが処理しなければなりません。",
" ",
"スクロールバーに対する処理は、このサンプルでは scroll.c の以下の関数が",
"行います。",
" ",
"    createScrollBar();    // スクロールバーの作成",
"    checkScrollBar();     // スクロールバーのチェック",
"    resizeScrollBar();    // サイズボックスによるスクロールバーのサイズ変更",
"    setScrollBar();       // コントロールマンに対してスクロールバーの値設定",
"    calcScrollBar();      // スクロールバーの現在値、最大値の算出",
" ",
"基本的な処理の流れとしては、まず初期化時にスクロールバーのレクタングルを",
"計算して、CMOpenを行い、以後、ユーザーからスクロールバーへの要求か、サイズ",
"ボックスへの処理要求があるごとに、スクロールの現在値をアップデートして、",
"CMMinSet、CMMaxSet、CMValueSetで設定します。",
"サイズボックスによって位置やサイズが変わる場合は、一度CMHideで表示を消して",
"から、CMMove、CMSizeで位置やサイズの変更後、CMShowで表示します。",
"なお、スクロールバーの現在値はアプリケーション側で管理しなければなりません。",
" ",
"通常、このサンプルのようにテキストのみをコンテンツに表示するプログラムでは、",
"テキストマンを使う方が圧倒的に簡単です。",
"テキストマンを使えばコンテンツ内のテキスト描画処理は、すべてやってくれる",
"ので、更新領域の計算をして再描画を行うような処理は不要になります。",
"このサンプルでは、コンテンツ内のスクロール処理を自前の updateEvent()で行う",
"場合の処理方法について示しています。"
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
		case E_IDLE:		/* アイドルイベント		*/
			idleEvent(&cv);
			break;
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
	int i;
	int width;			/* １行の文章幅			*/

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->scrlBrHHdl = NULL;		/* 横スクロールバーのコントロールハンドル */
	pcv->scrlBrVHdl = NULL;		/* 縦スクロールバーの	  〃	*/
	pcv->scrollFlag = FALSE;	/* スクロール中フラグ		*/
	pcv->scrlH.val = 0;		/* 横スクロールの現在値		*/
	pcv->scrlV.val = 0;		/* 縦スクロールの現在値		*/
	pcv->dispX = 0;			/* 表示開始行			*/
	pcv->dispY = 0;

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
	/* スクロールバーとサイズボックスを使用する */
	WMOptionSet(W_SCROLL | W_SBOX | W_SBOXON);

	if (!createScrollBar(pcv)) {	/* スクロールバーを作成する	*/
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	pcv->logHeight = 12 * DISP_LINE; /* 論理的なウィンドウサイズを求める */
	pcv->logWidth = 0;
	for (i = 0; i < DISP_LINE; i++) {
		width = LOWWORD(GMStrWidth(szString[i], 0, (int) strlen(szString[i])));
		if (pcv->logWidth < width)
			pcv->logWidth = width;
	}
	setScrollBar(pcv);
	resizeScrollBar(pcv);		/* スクロールバーのサイズを変更する */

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
 *	注釈:	スクロール中であれば、スクロール処理を行う。
 */
void idleEvent(ComVal *pcv)
{
	if (pcv->scrollFlag) {		/* スクロール中か？		*/
		if (EMLBttn()) {	/* マウスの左ボタンが押されているか？ */
			/* イベントが自分のウィンドウか？ */
			if (pcv->event.ev.whom.win == pcv->windowPtr)
				/* スクロールバーをチェックする */
				checkScrollBar(pcv);
		} else
			pcv->scrollFlag = FALSE; /* スクロールは終了した */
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
			/* スクロールバーをチェックする */
			pcv->scrollFlag = checkScrollBar(pcv);
			break;
		case W_INSIZE:		/* サイズボックス		*/
		case W_INZMOUT:
		case W_INZMIN:
			/* スクロールバーのサイズを変更する */
			resizeScrollBar(pcv);
			break;
		}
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
	int lastPM, lastAP, i;
	Rect rc;

	/* カレントグラフは、すでに設定されている */

	rc = pcv->windowPtr->graph.rect;
	rc.d.right -= SCRLBR_H;
	rc.d.bottom -= SCRLBR_H;
	GMClipRect(&rc);
	/* ペンモードをバックグラウンドカラーにする */
	lastPM = GMPenMode(G_BACK << 8 | G_PSET);
	GMFillRect(&rc);		/* ウィンドウ内をクリアする	*/
	GMPenMode(lastPM);		/* ペンモードを元に戻す		*/
	/* 描画するときのカラーが黒とライトグレーだけの場合、アクセスページを
	   １ページのみにすると、描画やスクロールの速度が速くなります */
	lastAP = GMAPage(G_PAGE1);
	for (i = 0; i < DISP_LINE; i++) {
		GMMove(LONGWORD(-pcv->dispX, i * 12 - pcv->dispY));
		GMDrawStrZ(szString[i]);
	}
	GMAPage(lastAP);		/* アクセスページを元に戻す	*/
	GMClipRect(&pcv->windowPtr->graph.rect);

	CMDraw(pcv->windowPtr);		/* すべてのコントロールを描画する */
	WMDrawGBox(pcv->windowPtr);	/* サイズボックスを描画する	*/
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
		{ 8, 2, D_YELLOW, "メモリが確保できません。" },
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
