/******************************************************************************
 *	flmain.c:		ファイル操作のサンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	タスクマンを使用してファイルのコピー、ファイル名変更（ファイルの移動）、
 *	ファイルの削除、ディレクトリの作成、ディレクトリの削除を行います。
 *	ファイル名などの入力には、ダイアログを使用して入力を促します。
 *	入力されたファイル名のファイルの存在などを調べ、それに適切なエラーダイ
 *	アログの表示などを行います。
 *
 *	使用方法:
 *	ファイル操作.xを起動します。
 *	このときウィンドウには何も表示されません。
 *	メニューで所望のファイル操作を選択します。
 *	選択するとその処理に必要なファイル名などの入力を促すダイアログボックス
 *	が表示されます。
 *	入力したあとは、[実行]ボタンを押すと入力した情報によって処理され、[取消]
 *	ボタンを押すと処理されません。
 *	ファイル名などはフルパスで指定してください。
 *	フレーム内９０文字までのファイル名までしか入力できません。
 *	また、ダイアログではリターンキーを[実行]ボタン、エスケープキーを[取消]
 *	ボタンになるよう処理をしています。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "file.h"		/* このプログラム固有のヘッダファイル	*/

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
	pcv->resFile = NULL;		/* リソースファイルへのハンドル	*/

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!openResource(pcv))		/* リソースファイルをオープンする */
		/* オープンできなかった	*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* バックグラウンドカラーをライトグレーにする */
	GMBackColor(G_LGRAY);

	WMShow(pcv->windowPtr);		/* ウィンドウを表示する		*/
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	openResource():	リソースファイルのオープン
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  読み込み成功
 *				= FALSE: 読み込み失敗（終了）
 */
BOOLEAN openResource(ComVal *pcv)
{
	int errCode;			/* エラーコード			*/
	Task task;			/* タスク管理レコード		*/
	char drv[2], path[65], node[19], ext[5];
	char name[23], fileName[TS_NAMEMAX];

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	strsfn(task.name, drv, path, node, ext); /* タスク名を分解する	*/
	strcpy(name, node);		/* リソースファイル名を作成する	*/
	strcat(name, ".LB");
	strmfn(fileName, drv, path, "", ""); /* 検索パスを作成する	*/
	/* リソースファイルを検索する */
	errCode = TSSearchFile(name, fileName, fileName);
	if (errCode < 0) {
		pcv->errorCode = 11;	/* 見付からなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* リソースファイルをオープンする */
	pcv->resFile = TSResOpen(fileName);
	if (pcv->resFile == NULL) {
		pcv->errorCode = 12;	/* オープンできなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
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
		if (partCode == W_INCLOSE) /* クローズボタンか？	*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
	}
}

/******************************************************************************
 *	msRDownEvent():	マウスライトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの右ボタンが押された場合の処理を行う。
 */
void msRDownEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1))
		selectMenu(pcv);	/* メニューの作成と選択処理を行う */
}

/******************************************************************************
 *	selectMenu():	ポップアップメニューの作成と選択処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void selectMenu(ComVal *pcv)
{
	int num;			/* メニューのアイテム番号	*/
	Menu **menuHdl;			/* メニューハンドル		*/

	static char str[] = {		/* メニュー定義文字列		*/
		"^Cファイルのコピー,"
		"^Hファイル名変更,"
		"^Dファイルの削除,"
		"^Mディレクトリ作成,"
		"^Rディレクトリ削除"
	};

	menuHdl = MNConvert(		/* メニューを作成する		*/
		NULL,			/* メニューハンドルを確保する	*/
		str,			/* メニュー定義文字列		*/
		MI_PLN);		/* タイトル無しのリソースＩＤ	*/
	if (menuHdl == NULL) {
		pcv->errorCode = 6;	/* 作成できなかった		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		return;
	}
	num = MNSelect(			/* メニューの表示と選択を行う	*/
		menuHdl,		/* メニューハンドル		*/
		pcv->event.ev.where.x_y); /* マウスの右ボタンが押された位置 */
	MMHdlDispose(menuHdl);		/* メニューハンドルを解放する	*/
	switch (num) {
	case IDM_COPY:			/* ファイルのコピー		*/
		copyProc(pcv);
		break;
	case IDM_RENAME:		/* ファイル名変更		*/
		renameProc(pcv);
		break;
	case IDM_DELETE:		/* ファイルの削除		*/
		deleteProc(pcv);
		break;
	case IDM_MKDIR:			/* ディレクトリ作成		*/
		mkdirProc(pcv);
		break;
	case IDM_RMDIR:			/* ディレクトリ削除		*/
		rmdirProc(pcv);
		break;
	}
}

/******************************************************************************
 *	keyDownEvent():	キーダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	メニューのショートカットと、OPT.1+'Q'キーでの終了処理を行う。
 */
void keyDownEvent(ComVal *pcv)
{
	int shortCut;			/* ショートカットキー		*/

	if (pcv->event.ev.how & KS_OPT1) { /* OPT.1キーが押されたか？	*/
		/* キー入力した文字を大文字に変換する */
		shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
		switch (shortCut) {
		case 'Q':		/* 終了				*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		/* メニューのショートカットに対応する */
		case 'C':		/* ファイルのコピー		*/
			copyProc(pcv);
			break;
		case 'H':		/* ファイル名変更		*/
			renameProc(pcv);
			break;
		case 'D':		/* ファイルの削除		*/
			deleteProc(pcv);
			break;
		case 'M':		/* ディレクトリ作成		*/
			mkdirProc(pcv);
			break;
		case 'R':		/* ディレクトリ削除		*/
			rmdirProc(pcv);
			break;
		}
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
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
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
	int errCode;			/* エラーコード			*/

	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	case NOTICEEJECT:		/* ディスクイジェクトの予告	*/
		errCode = TSResLoad();	/* リソースファイルをロードする	*/
		if (errCode < 0) {
			pcv->errorCode = 13; /* ロードできなかった	*/
			/* イジェクトされては困るのでイベントを取除く */
			TSGetEvent(pcv->eventMask, &pcv->event);
		}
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
		{   1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{   2, 2, D_RED,    "ウィンドウが作成できません。" },
		{   6, 1, D_RED,    "メニューが作成できません。" },
		{   7, 1, D_YELLOW, "ダイアログが作成できません。" },
		{  11, 2, D_RED,    "リソースファイルが見付かりません。" },
		{  12, 2, D_RED,    "リソースファイルがオープンできません。" },
		{  13, 2, D_YELLOW, "リソースファイルが読み込めません。" },
		{  14, 1, D_YELLOW, "リソースの読み込みに失敗しました。" },
		{  15, 1, D_YELLOW, "ドライブの準備ができていません。" },
		{  16, 1, D_YELLOW, "ライトプロテクトされています。\r"
				    "書き込みを行うことができません。" },
		{  -2, 1, D_YELLOW, "指定したファイルが見付かりません。" },
		{  -3, 1, D_YELLOW, "指定したディレクトリが\r"
				    "見付かりません。" },
		{  -4, 1, D_YELLOW, "オープンしているファイルが\r"
				    "多すぎます。" },
		{  -5, 1, D_YELLOW, "ディレクトリやボリュームラベルは\r"
				    "アクセスできません。" },
		{ -13, 1, D_YELLOW, "ファイル名の指定に誤りがあります。" },
		{ -15, 1, D_YELLOW, "ドライブ指定に誤りがあります。" },
		{ -19, 1, D_YELLOW, "このファイルは書き込みができません。" },
		{ -20, 1, D_YELLOW, "このディレクトリはすでに存在します。" },
		{ -21, 1, D_YELLOW, "ファイルが存在するので\r"
				    "削除できません。" },
		{ -22, 1, D_YELLOW, "このファイルはすでに存在します。" },
		{ -23, 1, D_YELLOW, "ディスクがいっぱいで\r"
				    "ファイルが作成できません。" },
		{ -24, 1, D_YELLOW, "ディレクトリがいっぱいで\r"
				    "ファイルが作成できません。" },
		{   0, 1, D_YELLOW, "エラーが発生しました。" }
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
	/* リソースファイルへのハンドルが確保されたままか？ */
	if (pcv->resFile != NULL)
		TSResRemove();		/* カレントリソースファイルを廃棄する */

	exit(code);			/* プログラムを終了する		*/
}
