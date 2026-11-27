/******************************************************************************
 *	cpmain.c:	テキストファイルの印刷
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	このプログラムは、プリントマンで行うテキスト印字処理のサンプルです。
 *	印字処理の基本的な処理の流れは、以下のとおりです。
 *
 *	・前処理
 *	PMOpen		ＳＸ上の現在選択のプリンタドライバのオ－プン
 *	PMSetDefault	印字情報Printにデフォルトの印字情報を設定する
 *	PMImageDialog	必要であれば、用紙サイズマ－ジン等の条件を設定する
 *
 *	・印字処理
 *	PMDrawString	プリンタドライバに印字デ－タを渡す
 *	PMAction	印刷処理の続行・終了・中断・再開を行う
 *			この関数を呼ぶことで、実際にプリンタデバイスに対してデ－
 *			タの送出が行われる
 *
 *	・終了処理
 *	PMClose		-プリンタドライバの終了処理
 *
 *	使用方法:
 *	このプログラムの使い方は、印刷したいファイルのアイコンをドラッグして、
 *	ウィンドウコンテンツ内に放り込むだけです。
 *	印字処理が始まると、パーティションの中のアイコンが変わって、印刷中のメッ
 *	セ－ジが表示されます。
 *	この場合、[中止]ボタンを押すと、印刷処理を中止します。
 *	タスクがインアクティブでも処理は行われ、正常に印字処理を終了した場合は、
 *	アイコンとメッセ－ジを元に戻し、その旨を知らせます。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <doslib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include <print.h>		/* プリントマンを利用するときに必要	*/
#include "cprint.h"		/* このプログラム固有のヘッダファイル	*/
#include "cpbmp.h"

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/
Rect rcPart = { 10, 10, 240, 50 };	/* パーティション		*/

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
	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	/* [印刷環境設定]ボタンのコントロールハンドル */
	pcv->setBtnHdl = NULL;
	pcv->execBtnHdl = NULL;		/* [実行]ボタンのコントロールハンドル*/
	pcv->canBtnHdl = NULL;		/* [中止]ボタンの	〃	*/
	pcv->printHdl = NULL;		/* プリントハンドル		*/
	pcv->prnStrHdl = NULL;		/* 印刷文字列のハンドル		*/
	pcv->printFlag = FALSE;		/* 印刷中フラグ			*/
	pcv->loadFlag = FALSE;		/* 読み込み済フラグ		*/
	pcv->fileName[0] = 0;		/* 読み込むファイル名		*/
	pcv->fileLen = 0;		/* ファイルの長さ		*/

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (findOwn(pcv) >= 0) {	/* 自分と同じ名前のタスクがあるか？ */
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		/* すでに起動しているので、エラーダイアログは表示しない */
		return TRUE;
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
	if (!createPrint(pcv))		/* プリントレコードを作成する	*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* [中止]ボタンをインアクティブにする */
	CMShine(pcv->canBtnHdl, C_INACTIVE);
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
	static Rect bounds[3] = {	/* 文字ボタンの位置と大きさ	*/
		/* [印刷環境設定]ボタン */
		{ CHR1_X, CHR1_Y, CHR1_X + CHRBTN_H + 12 * 6, CHR1_Y + CHRBTN_V },
		/* [実行]ボタン */
		{ CHR2_X, CHR2_Y, CHR2_X + CHRBTN_H + 12 * 2, CHR2_Y + CHRBTN_V },
		/* [中止]ボタン */
		{ CHR3_X, CHR3_Y, CHR3_X + CHRBTN_H + 12 * 2, CHR3_Y + CHRBTN_V }
	};

	/* コントロールのオープンは、描画順序の逆順で行う */
	/* [中止]ボタンを作成する */
	pcv->canBtnHdl = CMOpen(pcv->windowPtr, &bounds[2],
		(_LASCII)"\x04中止", TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	if (pcv->canBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* [実行]ボタンを作成する */
	pcv->execBtnHdl = CMOpen(pcv->windowPtr, &bounds[1],
		(_LASCII)"\x04実行", TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	if (pcv->execBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* [印刷環境設定]ボタンを作成する */
	pcv->setBtnHdl = CMOpen(pcv->windowPtr, &bounds[0],
		(_LASCII)"\x0c印刷環境設定", TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	if (pcv->setBtnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	描画フラグがTRUEのとき、処理図形のラバーバンド表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	if (pcv->printFlag) {		/* 印刷中か？			*/
		switch (PMAction(P_STAT)) { /* 印刷を続行する		*/
		case P_TIMEOUT:		/* プリンタが準備できていない	*/
			timeOut(pcv);
			break;
		case P_ERROR:		/* デバイスエラー		*/
			pcv->errorCode = 15; /* エラーが発生した	*/
			PMAction(P_END); /* 印刷を終了する		*/
			/* この処理は下に続きます */
		case P_FINISH:		/* 印刷処理正常終了		*/
			endPrint(pcv);	/* 印刷の終了手続きを行う	*/
			break;
		case P_WORKING:		/* 印刷作業中			*/
			break;
		}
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
	int num;			/* アイテム番号			*/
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
			if (pcv->printFlag) { /* 印刷中か？	*/
				num = DMError(D_YESNO, "印刷を終了しますか？");
				if (num == 2)
					/* 印刷（タスク）を終了しない */
					break;
				PMAction(P_END); /* 印刷を終了する	*/
				endPrint(pcv); /* 印刷の終了手続きを行う */
			}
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
	if (partCode == C_INBTTN) {	/* 文字ボタンか？		*/
		/* [印刷環境設定]ボタンが押されたか？ */
		if (ctrlHdl == pcv->setBtnHdl)
			setPrint(pcv);	/* 印刷環境設定ダイアログを表示する */
		/* [実行]ボタンが押されたか？ */
		else if (ctrlHdl == pcv->execBtnHdl) {
			if (pcv->loadFlag) /* 読み込み済か？		*/
				printProc(pcv); /* 印刷処理を行う	*/
		/* [中止]ボタンが押されたか？ */
		} else if (ctrlHdl == pcv->canBtnHdl) {
			PMAction(P_END); /* 印刷を終了する		*/
			endPrint(pcv); /* 印刷の終了手続きを行う	*/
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
	char drv[2], path[65], node[19], ext[5];
	char str[TS_NAMEMAX];

	/* カレントグラフは、すでに設定されている */

	GMShadowRect(&rcPart);		/* パーティションを描画する	*/
	if (pcv->printFlag) {		/* 印刷中か？			*/
		GMShadowStrZ("印刷中です．．．", LONGWORD(56, 16));
		GMPutRImg((RectImg *) iconImg[1], LONGWORD(16, 16));
	} else if (pcv->loadFlag) {	/* 読み込み済か？		*/
		strsfn(pcv->fileName, drv, path, node, ext);
		sprintf(str, "%s.%s\0", node, ext);
		GMShadowStrZ(str, LONGWORD(56, 16));
		GMShadowStrZ("        を印刷します。", LONGWORD(56, 32));
		GMPutRImg((RectImg *) iconImg[0], LONGWORD(16, 16));
	} else {
		GMShadowStrZ("印刷するテキストファイルを", LONGWORD(56, 16));
		GMShadowStrZ("ドロップしてください。", LONGWORD(56, 32));
		GMPutRImg((RectImg *) iconImg[0], LONGWORD(16, 16));
	}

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
	int num;

	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	case NOTICEENDTSK:		/* 全タスク終了の予告		*/
		if (pcv->printFlag) {	/* 印刷中か？			*/
			num = TSErrDialogN(D_YESNO, "印刷を終了しますか？");
			if (num == 2)
				/* 印刷を終了しない（タスクは終了しない）*/
				TSGetEvent(pcv->eventMask, &pcv->event);
			else {
				PMAction(P_END); /* 印刷を終了する	*/
				endPrint(pcv); /* 印刷の終了手続きを行う */
			}
		}
		break;
	case DRAGEND:			/* ドラッグの終了		*/
		/* イベントが自分のウィンドウか？ */
		if (pcv->event.ev.whom.win == pcv->windowPtr)
			dropIcon(pcv);	/* アイコンのドロップ処理を行う	*/
		break;
	}
}

/******************************************************************************
 *	dropIcon():	アイコンのドロップ処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void dropIcon(ComVal *pcv)
{
	int errCode, attrib, len;
	Drag *dragPtr;			/* ドラッグポインタ		*/
	Cell *pcell;			/* セルレコードへのポインタ	*/
	IcState *pis;			/* アイコン管理レコードへのポインタ */

	errCode = TSGetDrag(&dragPtr);
	if (errCode < 0)
		return;			/* ドラッグデータがなければ終了	*/

	/* ハンドルの属性を保存する */
	attrib = MMHdlPropGet(dragPtr->cellList);
	MMHdlLock(dragPtr->cellList);	/* ハンドルをロックする		*/
	pcell = *dragPtr->cellList;
	/* セルレコードの情報の種類がアイコン管理レコード（上位ワードが'FS'）
	   で、アイコンが１つ（ドラッグレコードのセルリストの長さがアイコン管理
	   レコードを含むセルレコードの長さと同一の場合）か？ */
	if (HIWORD(pcell->kind) == 'FS' && dragPtr->size == sizeof(IcState) + 8) {
		/* アイコン管理レコードへのポインタを取得する */
		pis = (IcState *) pcell->data;
		/* ファイルの属性をチェック */
		if ((pis->attrib & ATTRMASK) == TS_ARCH) {
			/* アイコン管理レコードよりフルパス名を作成する */
			len = TSISRecToStr(pis, pcv->fileName);
			if (len != 0) {
				TSHideDrag(); /* ラバーバンドを消去する	*/
				TSEndDrag(TS_FINISH); /* ドラッグを終了する */
				if (pcv->loadFlag) { /* 読み込み済か？	*/
					/* 印刷文字列用ハンドルを解放する */
					MMHdlDispose(pcv->prnStrHdl);
					pcv->prnStrHdl = NULL;
					/* 読み込み済フラグをクリアする	*/
					pcv->loadFlag = FALSE;
				}
				/* ドラッグされたファイルの読み込み */
				loadFile(pcv);
			}
		} else {		/* ファイルアイコン以外の場合	*/
			TSHideDrag();	/* ラバーバンドを消去する	*/
			/* アイコンを元の位置にはじき飛ばして終了する */
			TSEndDrag(TS_PUTBACK);
		}
	}
	MMHdlPropSet(dragPtr->cellList, attrib); /* ハンドルの属性を元に戻す */
	addUpdate(&rcPart);		/* メッセージを書き換える	*/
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
		{  1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{  2, 2, D_RED,    "ウィンドウが作成できません。" },
		{  3, 2, D_RED,    "コントロールが作成できません。" },
		{  8, 2, D_YELLOW, "メモリが確保できません。" },
		{ 11, 1, D_YELLOW, "ファイルが見付かりません。" },
		{ 12, 1, D_YELLOW, "ファイルの読み込みに失敗しました。" },
		{ 13, 1, D_YELLOW, "すでに印刷中のタスクがあります。" },
		{ 14, 1, D_YELLOW, "プリンタドライバが異常です。" },
		{ 15, 2, D_YELLOW, "印刷処理でエラーが発生しました。" },
		{  0, 1, D_YELLOW, "エラーが発生しました。" }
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
		/* 印刷文字列用ハンドルを解放する */
		MMHdlDispose(pcv->prnStrHdl);
		MMHdlDispose(pcv->printHdl); /* プリントハンドルを解放する */
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	findOwn():	自分と同じ名前のタスクを捜す
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	int findID	相手のタスクＩＤ
 *				< 0: 見付からない
 */
int findOwn(ComVal *pcv)
{
	int findID;
	Graph *lastGraph;
	Task task;			/* タスク管理レコード		*/

	findID = (short) TSFindOwn();	/* 自分と同じ名前のタスクを捜す	*/
	if (findID >= 0) {		/* 見付かったか？		*/
		TSGetTdb(&task, findID); /* 相手のタスク情報を取得する	*/
		if (task.state != TS_STARTUP) { /* すでに起動しているか？ */
			pcv->event.ts.whom = 0;
			pcv->event.ts.whom2 = 0;
			pcv->event.ts.when = EMSysTime();
			pcv->event.ts.what2 = WINDOWSELECT;
			pcv->event.ts.taskID = findID;
			lastGraph = GMGetGraph(); /* カレントグラフを退避する */
			/* 相手のウィンドウをアクティブにする */
			TSSendMes(findID, &pcv->event);
			GMSetGraph(lastGraph); /* カレントグラフを元に戻す */
			return findID;	/* 相手のタスクＩＤを返す	*/
		}
	}
	/* 同じ名前のタスクが見付からないか、相手が起動前の場合 */
	return -1;
}

/******************************************************************************
 *	loadFile():	ファイル読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN ret	= TRUE:  読み込み成功
 *				= FALSE: 読み込み失敗
 */
BOOLEAN loadFile(ComVal *pcv)
{
	int errCode, len;
	BOOLEAN ret = FALSE;
	FILE *fn;
	struct FILBUF filbuf;		/* ファイル情報			*/

	pcv->loadFlag = FALSE;		/* 読み込み済フラグをクリアする	*/
	errCode = TSFiles(&filbuf, pcv->fileName, TS_ARCH);
	if (errCode < 0) {
		pcv->errorCode = 11;	/* 見付からない			*/
		return FALSE;
	}
	pcv->fileLen = filbuf.filelen;
	if (pcv->fileLen == 0)
		return FALSE;

	fn = fopen(pcv->fileName, "rb");
	if (fn == NULL) {
		pcv->errorCode = 12;	/* 読み込めない			*/
		return FALSE;
	}
	/* 印刷文字列用ハンドルを確保する */
	pcv->prnStrHdl = MMChHdlNew(pcv->fileLen + 256);
	if (pcv->prnStrHdl == NULL)
		pcv->errorCode = 8;	/* 確保できなかった		*/
	else {
		len = fread(*pcv->prnStrHdl, sizeof(char), (size_t) pcv->fileLen, fn);
		if (len != pcv->fileLen) {
			pcv->errorCode = 12; /* 読み込めない		*/
			/* 印刷文字列用ハンドルを解放する */
			MMHdlDispose(pcv->prnStrHdl);
			pcv->prnStrHdl = NULL;
		} else {
			/* ファイルの読み込み済フラグをセットする */
			pcv->loadFlag = TRUE;
			ret = TRUE;
		}
	}
	fclose(fn);
	return ret;
}

/******************************************************************************
 *	addUpdate():	アップデートリージョンにレクタングルを追加
 ******************************************************************************
 *	引数:	Rect *prc	レクタングルへのポインタ
 *	注釈:	アップデートイベントを発生させる
 */
void addUpdate(Rect *prc)
{
	Rect rc;

	rc = *prc;
	GMSlideRect(&rc, GMLocalToGlobal(0)); /* グローバル座標系に変換する */
	WMAddRect(&rc);			/* アップデートリージョンに追加する */
}
