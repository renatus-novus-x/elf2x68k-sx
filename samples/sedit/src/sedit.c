/******************************************************************************
 *	sedit.c:	簡易エディタ
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	テキストマンを利用した文字列の入出力処理のサンプルに、スクロールバーと
 *	サイズボックスのコントロールを付け、ファイルのセーブロード機能を追加し
 *	たサンプルです。
 *	引き数無しで起動した場合には、新規ファイルで編集作業が始まります。
 *	タスクの起動時に、Human68kのコマンドから編集ファイル名を指定するか、
 *	OPT.1キーを押しながらアイコンをダブルクリックしてコマンド入力ウィンド
 *	ウで引き数として編集ファイル名を指定した場合は、該当するファイルをロー
 *	ドしてからウィンドウが起動します。
 *
 *	キー入力イベントの際の編集処理、コンテンツへの表示処理、カーソルの表示
 *	と点滅などの制御、マウスの左クリックによるカットペースト、などの一連の
 *	テキスト編集に関わる処理は、すべてテキストマンが行います。
 *	マウスの右クリックのイベントが発生した場合は、コンテンツ内でクリックさ
 *	れた場合は、テキストマンによりカット＆ペーストのポップアップメニューを
 *	表示します。
 *	タイトルバーで右クリックされた場合は、アプリケーション側で用意したファ
 *	イルのセーブロードなどの機能をポップアップメニューで表示します。
 *
 *	テキストマンのアプリケーションインターフェイスについては、文字列入出力
 *	のサンプルと同様ですので、そちらを参照してください。
 *	スクロール処理に関しては、コントロールのスクロールバーのサンプルを参照
 *	してください。
 *	スクロールについても、コンテンツ内の描画処理はテキストマンが管理してい
 *	るので、アプリケーションが更新領域の設定をして再描画をするというような
 *	処理は、必要ありません。
 *
 *	新規ファイルのセーブ時に表示されるダイアログは、疑似ダイアログと呼ばれ
 *	るもので、ダイアログマンのコールを使用する一般のダイアログとは異なり、
 *	ウィンドウのアクティベートの変更や、アイコンのドロップが可能となってい
 *	ます。
 *	疑似ダイアログの原理として、アプリケーション側ですべて自分のウィンドウ
 *	内にダイアログ用のクリッピングされた部分を管理したり、コントロールマン
 *	や、テキストマンよりダイアログのアイテムを作成したり、イベント処理など
 *	を行わなければなりません。
 *	あくまでも、親ウィンドウ上にダイアログのイメージを描画するということな
 *	ので、ダイアログの大きさは親ウィンドウの大きさによって制限されます。
 *	親ウィンドウより大きいと親ウィンドウの境界でクリッピングされます。
 *	なお、このサンプルでは、ファイル名を取得する目的で疑似ダイアログを使用
 *	しています。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "sedit.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

short funcKeyTbl[] = {			/* ファンクションキーアサインテーブル */
	K_HOME,  0,			/* [HOME]	*/
	K_DEL,   0x07,			/* [DEL]	*/
	K_RUP,   0x03,			/* [ROLL UP]	*/
	K_RDOWN, 0x12,			/* [ROLL DOWN]	*/
	K_UNDO,  0,			/* [UNDO]	*/
	K_LEFT,  0x13,			/* [←]		*/
	K_UP,    0x05,			/* [↑]		*/
	K_RIGHT, 0x04,			/* [→]		*/
	K_DOWN,  0x18,			/* [↓]		*/
	K_CLR,   0,			/* [CLR]	*/
	K_HELP,  0,			/* [HELP]	*/
	K_INS,   0,			/* [INS]	*/
	0, 0				/* テーブル終端	*/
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
	int errCode;			/* エラーコード			*/

	/* 共通変数の初期化 */
	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/

	pcv->tEditHdl = NULL;		/* テキストエディットハンドル	*/
	pcv->editFlag = FALSE;		/* 編集フラグ			*/

	/* 横スクロールバーのコントロールハンドル */
	pcv->scrlBrHHdl = NULL;
	/* 縦スクロールバーのコントロールハンドル */
	pcv->scrlBrVHdl = NULL;
	/* スクロールバーのチェック間隔のワーク */
	pcv->scrlTime = 0;
	pcv->scrlFlag = FALSE;		/* スクロール中のフラグ		*/

	pcv->eseDlg.windowPtr = NULL;
	pcv->eseDlg.title = NULL;
	pcv->eseDlg.tEditHdl = NULL;
	pcv->eseDlg.execBtnHdl = NULL;
	pcv->eseDlg.canBtnHdl = NULL;
	pcv->eseFlag = NONE;		/* 疑似ダイアログ表示状態フラグ初期化 */
	pcv->fileName[0] = 0;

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
	/* 描画するときのカラーが黒とライトグレーだけの場合、カーソル点滅時に
	   アクセスページが０、１ページのままだと黒いカーソルになりません。
	   また、アクセスページを１ページのみにすると、描画やスクロールの速度
	   が速くなります */
	GMAPage(G_PAGE1);
	/* フォントカインドを ROM12ドットにする */
	GMFontKind(G_ROM12);
	GMFontMode(G_PSET);		/* フォントモードをPSETにする	*/
	/* スクロールバーとサイズボックスを使用する */
	WMOptionSet(W_SCROLL | W_SBOX | W_SBOXON);

	if (!createScrollBar(pcv)) {	/* スクロールバーを作成する	*/
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createText(pcv)) {		/* テキストエディットを作成する	*/
		pcv->errorCode = 4;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* 保存ファイル名用疑似ダイアログ */
	if (!openEseDlg(&pcv->eseDlg, pcv->windowPtr, "保存ファイル名"))
		return FALSE;

	if (pcv->fileName[0] != 0) {
		errCode = readFile(pcv, pcv->fileName); /* ファイルを読み込む */
		if (errCode < 0 && errCode != -2)
			return FALSE;	/* 失敗したのでFALSEを返す	*/
	}

	setWinTitle(pcv);		/* ウィンドウタイトルを設定する	*/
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
	char command[256] = "";		/* コマンドライン文字列		*/

	static Rect winSize = { 0, 0, WIN_H, WIN_V }; /* ウィンドウサイズ */

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	/* コマンドラインを解析する */
	paramFlags = TSTakeParam(task.command, &rc, command, 0, NULL, NULL);
	if (!(paramFlags & 1)) {	/* ウィンドウ位置の指定があるか？ */
		/* ない場合、システムからウィンドウの左上座標を取得する */
		rc = winSize;
		GMSlideRect(&rc, TSGetWindowPos());
	}
	if (paramFlags & 2)		/* コマンドラインに引数があるか？ */
		/* ある場合、ファイル名と見なして設定する */
		strcpy(pcv->fileName, command);

	/* ウィンドウをオープンする */
	pcv->windowPtr = WMOpen(NULL, &rc, NONTITLE,
		FALSE, WI_STD2 << 4, W_FRONT, TRUE, TSGetID());
	if (pcv->windowPtr == NULL)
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
	int errCode;
	Rect rc;

	rc = pcv->windowPtr->graph.rect;
	rc.d.left += TXT_L;
	rc.d.top  += TXT_T;
	pcv->view = rc;
	rc.d.right = rc.d.left + FONTSIZE * LINELEN; /* １行の桁数 */
	pcv->view.d.right -= SCRLBR_H;
	pcv->view.d.bottom -= SCRLBR_H;
	/* テキストエディットを作成する */
	errCode = TMNew2( &rc, &pcv->view, &pcv->windowPtr->graph, &pcv->tEditHdl);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* テキストエディットの表示モードをオフにする */
	TMHide(pcv->tEditHdl);
	(*pcv->tEditHdl)->lenMax = T_LENMAX; /* 入力最大文字数を設定する */
	(*pcv->tEditHdl)->lineHeight = T_LHEIGHT; /* 改行幅を設定する	*/
	/* 編集モードを改行コード表示、[EOF]表示、
	   コントロールコードの編集許可、下揃えにセットする */
	(*pcv->tEditHdl)->editMode = T_SHOWCR | T_SHOWEOF | T_EDITCTRL | T_UNDER;
	/* ファンクションキーアサインテーブルを設定する */
	(*pcv->tEditHdl)->funcCode = funcKeyTbl;
	/* キャッシュをオンにする */
	errCode = TMCacheON(pcv->tEditHdl, CACHESIZE);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	カーソルの点滅表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	if (pcv->scrlFlag) {		/* スクロール中か？ */
		if (EMLBttn()) {	/* マウスの左ボタンが押されているか？ */
			/* イベントが自分のウィンドウか？ */
			if (pcv->event.ev.whom.win == pcv->windowPtr)
				/* スクロールバーを更新する */
				checkScrollBar(pcv);
		} else
			pcv->scrlFlag = FALSE; /* スクロールは終了した	*/
	} else {
		if ((pcv->scrlTime + CHKTIME) < pcv->event.ts.when) {
			setScrollBar(pcv);
			pcv->scrlTime = pcv->event.ts.when;
		}
		if (pcv->activeFlag) {	/* ウィンドウがアクティブか？	*/
			if (pcv->eseFlag == NONE) {
				/* 自分をカレントグラフにする */
				GMSetGraph(&pcv->windowPtr->graph);

				/* アクセスページを１ページのみにする */
				GMAPage(G_PAGE1);
				/* カーソルを点滅させる */
				TMEventW(pcv->tEditHdl, &pcv->event);
			} else
				/* 疑似ダイアログが表示されていたら */
				eseDlgEvent(&pcv->eseDlg, &pcv->event);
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
	int num;
	Window *wTemp;			/* テンポラリウィンドウポインタ	*/

	static Rect rcSize = { MINSIZE_H, MINSIZE_V, MAXSIZE_H, MAXSIZE_V };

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
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		/* SXCallWindM2を利用するときは、アクセスページを０と１ページに
		   設定する。それ以外の場合、拡大したときにサイズボックスの影が
		   残ることがある */
		GMAPage(G_PAGE0 | G_PAGE1);
		/* マウスのボタンが押されている間、ウィンドウ上の各種処理を
		   システムに任せて、ボタンが押された、または離された場所の
		   パートコードを取得する */
		partCode = SXCallWindM2(pcv->windowPtr, &pcv->event, &rcSize);
		GMAPage(G_PAGE1);	/* アクセスページを１ページのみに戻す */
		switch (partCode) {
		case W_INCLOSE:		/* クローズボタン		*/
			/* 疑似ダイアログが表示されているか？ */
			if (pcv->eseFlag == SAVE) {
				/* 疑似ダイアログを消去する */
				hideEseDlg(&pcv->eseDlg);
				pcv->eseFlag = NONE;
			}
			if (pcv->editFlag) { /* 編集したか？		*/
				/* このまま終了するかどうかユーザーに確認する。
				   [はい]ボタンの場合は終了、
				   [いいえ]ボタンの場合は編集を継続する */
				num = TSErrDialogN(D_EXEC, "現在までの編集結果を破棄します。");
				if (num == 2) /* [いいえ]ボタンか？	*/
					break;
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			/* 疑似ダイアログが表示されているか？ */
			if (pcv->eseFlag == SAVE) {
				num = eseDlgEvent(&pcv->eseDlg, &pcv->event);
				if (num != 0)
					getFileName(pcv, num);
			/* ビューレクタングルの内側か？ */
			} else if (GMPtInRect(&pcv->view, EMMSLoc()))
				/* 内側の場合はテキストマンに任せる */
				pcv->editFlag |= TMEventW(pcv->tEditHdl, &pcv->event);
			/* スクロールバーの場合は、スクロール処理を行う */
			pcv->scrlFlag = checkScrollBar(pcv);
			break;
		case W_INSIZE:		/* サイズボックス		*/
		case W_INZMOUT:
		case W_INZMIN:
			releaseClip(pcv->windowPtr);
			if (pcv->eseFlag == SAVE)
				drawEseDlg(&pcv->eseDlg);
			/* スクロールバーのサイズを変更する */
			resizeScrollBar(pcv);
			/* ビューレクタングルのサイズを変更する */
			resizeView(pcv);
			break;
		}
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
	int partCode;			/* ウィンドウのパートコード	*/
	Window *wTemp;			/* テンポラリウィンドウポインタ	*/

	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1)) {
		/* ファイル入出力疑似ダイアログが表示されているか？ */
		if (pcv->eseFlag == SAVE)
			eseDlgEvent(&pcv->eseDlg, &pcv->event);
		else {
			partCode = WMFind(pcv->event.ev.where.x_y, &wTemp);
			if (partCode == W_INDRAG)
				/* メニューの作成と選択処理を行う */
				selectMenu(pcv);
			else
				/* クリップボードの処理を行う */
				pcv->editFlag |= TMEventW(pcv->tEditHdl, &pcv->event);
		}
	}
}

/******************************************************************************
 *	selectMenu():	ポップアップメニューの作成と選択処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void selectMenu(ComVal *pcv)
{
	int i;
	int num;			/* メニューのアイテム番号	*/
	Menu **menuHdl;			/* メニューハンドル		*/
	char str[256];

	static char *menuItem[3] = {	/* メニューアイテム		*/
		"^N新規,",
		"^S保存,",
		"^Q終了"
	};

	/* メニュー定義文字列の作成 */
	str[0] = 0;
	for (i = 0; i < 3; i++) {
		if (i == 1 && !pcv->editFlag) /* 編集してないか？	*/
			strcat(str, "~"); /* 選択できなくする		*/
		strcat(str, menuItem[i]);
	}
	menuHdl = MNConvert(NULL, str, MI_PLN); /* メニューを作成する	*/
	if (menuHdl == NULL) {
		pcv->errorCode = 6;	/* 作成できなかった		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		return ;
	}
	/* メニューの表示と選択を行う */
	num = MNSelect(menuHdl, pcv->event.ev.where.x_y);
	MMHdlDispose(menuHdl);		/* メニューハンドルを解放する	*/
	switch (num) {
	case 1:				/* 新規				*/
		TSFockB(0, 0, MYNAME, 0, 0, 0);
		break;
	case 2:				/* 保存				*/
		if (pcv->editFlag)	/* 編集したか？			*/
			saveFile(pcv);	/* ファイルをセーブする		*/
		break;
	case 3:				/* 終了				*/
		num = 1;
		if (pcv->editFlag)	/* 編集したか？			*/
			num = TSErrDialogN(D_EXEC, "現在までの編集結果を破棄します。");
		if (num == 1)		/* [実行]ボタンか？		*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
		break;
	}
}

/******************************************************************************
 *	keyDownEvent():	キーダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:
 *	キーの入力、メニューのショートカット、OPT.1+'Q'キーでの終了処理を行う。
 */
void keyDownEvent(ComVal *pcv)
{
	int keyCode;			/* キーコード			*/
	int shortCut;			/* ショートカットキー		*/
	int num;

	if (pcv->eseFlag == SAVE) {	/* 疑似ダイアログが表示されているか？ */
		num = eseDlgEvent(&pcv->eseDlg, &pcv->event);
		if (num != 0)
			getFileName(pcv, num);
	} else if (pcv->event.ev.how & KS_OPT1) { /* OPT.1キーが押されたか？ */
		/* キーコードをファンクションキーアサインテーブルで変換する */
		keyCode = TMKeyToAsk(pcv->tEditHdl, &pcv->event);
		/* ショートカットに有効なキーが押されたか？ */
		if (keyCode == -2) {
			/* キー入力した文字を大文字に変換する */
			shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
			switch (shortCut) {
			case 'Q':	/* 終了				*/
				if (pcv->editFlag) { /* 編集したか？	*/
					num = TSErrDialogN(D_EXEC, "現在までの編集結果を破棄します。");
					if (num == 2) /* [取消]ボタンか？ */
						break;
				}
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
				break;
			/* メニューのショートカットに対応する */
			case 'N':	/* 新規				*/
				TSFockB(0, 0, MYNAME, 0, 0, 0);
				break;
			case 'S':	/* 保存				*/
				if (pcv->editFlag) /* 編集したか？	*/
					/* ファイルをセーブする */
					saveFile(pcv);
				break;
			default:
				/* テキストマンのショートカットに対応する */
				pcv->editFlag |= TMEventW(pcv->tEditHdl, &pcv->event);
				break;
			}
		}
	} else
		/* 通常のキー処理を行う */
		pcv->editFlag |= TMEventW(pcv->tEditHdl, &pcv->event);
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
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		GMAPage(G_PAGE1);	/* アクセスページを１ページのみにする */
		if (pcv->activeFlag) {	/* ウィンドウがアクティブか？	*/
			if (pcv->eseFlag == NONE)
				/* ウィンドウ内のカーソルを消去する */
				TMCaret(pcv->tEditHdl, 0);
			else
				/* 疑似ダイアログのカーソルを消去する */
				caretEseDlg(&pcv->eseDlg, 0);
		}
		WMUpdate(pcv->windowPtr); /* アップデートを開始する	*/
		drawGraph(pcv);		/* ウィンドウ内部を描画する	*/
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
		GMAPage(G_PAGE1);	/* アクセスページを１ページのみにする */
		if (pcv->activeFlag) {	/* ウィンドウがアクティブか？	*/
			if (pcv->eseFlag == NONE)
				/* ウィンドウ内にカーソルを表示する */
				TMCaret(pcv->tEditHdl, 1);
			else
				/* 疑似ダイアログのカーソルを表示する */
				caretEseDlg(&pcv->eseDlg, 1);
		}
	}
}

/******************************************************************************
 *	drawGraph():	ウィンドウ内部の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawGraph(ComVal *pcv)
{
	/* テキストエディットの文字列を描画する */
	TMUpDate(pcv->tEditHdl, &pcv->view);
	CMDraw(pcv->windowPtr);		/* コントロールを描画する	*/
	WMDrawGBox(pcv->windowPtr);	/* サイズボックスを描画する	*/
	drawEseDlg(&pcv->eseDlg);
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
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		GMAPage(G_PAGE1);	/* アクセスページを１ページのみにする */
		if (pcv->eseFlag == NONE)
			/* ウィンドウ内にカーソルを表示する */
			TMCaret(pcv->tEditHdl, 1);
		else
			/* 疑似ダイアログのカーソルを表示する */
			caretEseDlg(&pcv->eseDlg, 1);
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK;
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		GMAPage(G_PAGE1);	/* アクセスページを１ページのみにする */
		if (pcv->eseFlag == NONE)
			/* ウィンドウ内のカーソルを消去する */
			TMCaret(pcv->tEditHdl, 0);
		else
			/* 疑似ダイアログのカーソルを消去する */
			caretEseDlg(&pcv->eseDlg, 0);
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
		/* 疑似ダイアログが表示されているときは消去する */
		if (pcv->eseFlag == SAVE) {
			hideEseDlg(&pcv->eseDlg);
			pcv->eseFlag = NONE;
		}
		if (pcv->editFlag) {	/* 編集したか？			*/
			num = TSErrDialogN(D_EXEC, "現在までの編集結果を破棄します。");
			if (num == 2)	/* [取消]ボタンか？		*/
				/* 終了しないのならイベントを取除く */
				TSGetEvent(pcv->eventMask, &pcv->event);
		}
		break;
	case DRAGEND:			/* ドラッグの終了		*/
		/* イベントが自分のウィンドウか？ */
		if (pcv->event.ev.whom.win == pcv->windowPtr) {
			if (pcv->eseFlag == NONE) {
				if (pcv->editFlag) { /* 編集したか？	*/
					/* ラバーバンドを消去する */
					TSHideDrag();
					num = TSErrDialogN(D_EXEC, "現在までの編集結果を破棄します。");
					if (num == 2) /* [取消]ボタンか？ */
						break;
				}
				/* アイコンのドロップ処理を行う */
				dropIcon(pcv);
			/* 表示されていないか？ */
			} else if (pcv->eseDlg.visible)
				/* 疑似ダイアログのドロップ処理 */
				dropEseIcon(&pcv->eseDlg, &pcv->event);
		}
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
	int errCode, len;
	Drag *dragPtr;			/* ドラッグポインタ		*/
	Cell *pcell;			/* セルレコードへのポインタ	*/
	IcState *pis;			/* アイコン管理レコードへのポインタ */
	char fWork[TS_NAMEMAX];

	/* ドラッグポインタを取得する */
	errCode = TSGetDrag(&dragPtr);
	if (errCode < 0)
		/* ドラッグレコードが無い */
		return;

	MMHdlLock(dragPtr->cellList);	/* セルリストへのハンドルをロックする */
	pcell = *dragPtr->cellList;	/* セルレコードへのポインタを取得する */
	TSHideDrag();			/* ラバーバンドを消去する	*/
	/* セルレコードの情報の種類がアイコン管理レコード（上位ワードが'FS'）
	   か？ */
	if (HIWORD(pcell->kind) == 'FS') {
		/* アイコンは１つ（ドラッグレコードのセルリストの長さがアイコン
		   管理レコードを含むセルレコードの長さと同一の場合）か？ */
		if (dragPtr->size == sizeof(IcState) + 8 ) {
			/* アイコン管理レコードへのポインタを取得する */
			pis = (IcState *) pcell->data;
			/* ファイルの属性をチェックする */
			if ((pis->attrib & ATTRMASK) == TS_ARCH) {
				/* アイコンのフルパスを取得する */
				len = TSISRecToStr(
					pis, /* アイコン管理レコード	*/
					fWork); /* パス名格納ポインタ	*/
				if (len >= 0) {
					/* ドラッグを終了する */
					TSEndDrag(TS_FINISH);
					/* ファイルを読み込む */
					readFile(pcv, fWork);
					/* エラーが発生したか？ */
					if (pcv->errorCode != 0) {
						/* エラーダイアログを表示する */
						showErrDialog(pcv);
						pcv->errorCode = 0; 
					}
				} else	/*ファイル名の取得に失敗した	*/
					/* アイコンを元の位置にはじき飛ばして
					   終了する */
					TSEndDrag(TS_PUTBACK);
			} else		/* ファイルアイコン以外の場合	*/
				/* アイコンを元の位置にはじき飛ばして終了する */
				TSEndDrag(TS_PUTBACK);
		} else
			/* アイコンが２つ以上か他のドラッグレコードだったら
			   アイコンを元の位置にはじき飛ばして終了する */
			TSEndDrag(TS_PUTBACK);
	}
	/* セルリストへのハンドルのロックを解除する */
	MMHdlUnlock(dragPtr->cellList);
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
		{  4, 2, D_RED,    "テキストエディットが作成できません。" },
		{  6, 1, D_RED,    "メニューが作成できません。" },
		{  8, 2, D_YELLOW, "メモリが確保できません。" },
		{ 11, 2, D_YELLOW, "ファイルの読み込みに失敗しました。" },
		{ 12, 2, D_YELLOW, "ファイルの書き込みに失敗しました。" },
		{ 13, 2, D_YELLOW, "保存ファイルが作成できません。" },
		{ 14, 2, D_YELLOW, "ファイル名が正しくありません。" },
		{ 15, 2, D_YELLOW, "ドライブの準備ができていません。" },
		{ 16, 2, D_YELLOW, "ライトプロテクトされています。\r"
				   "書き込みを行うことができません。" },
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
		if (pcv->eseDlg.windowPtr != NULL)
			/* 疑似ダイアログをクローズする */
			closeEseDlg(&pcv->eseDlg);
		if (pcv->tEditHdl != NULL)
			/* テキストエディットハンドルを廃棄する */
			TMDispose(pcv->tEditHdl);
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	resizeView():	ビューレクタングルのサイズ変更
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void resizeView(ComVal *pcv)
{
	Rect rc;

	rc = pcv->windowPtr->graph.rect;
	rc.d.left += TXT_L;
	rc.d.top  += TXT_T;
	rc.d.right -= SCRLBR_H;
	rc.d.bottom -= SCRLBR_H;
	if (pcv->view.d.right != rc.d.right || pcv->view.d.bottom != rc.d.bottom) {
		pcv->view = rc;
		/* テキストエディットの表示モードをオフにする */
		TMHide(pcv->tEditHdl);
		/* ビューレクタングルを変更する */
		TMSetView(pcv->tEditHdl, &pcv->view);
		/* テキストエディットの表示モードをオンにする */
		TMShow(pcv->tEditHdl);
		WMDrawGBox(pcv->windowPtr); /* サイズボックスを描画する	*/
		/* スクロールバーの領域をアップデートリージョンより取除く */
		SXValidScBar(pcv->windowPtr);
	}
}

/******************************************************************************
 *	setWinTitle():	ウィンドウタイトルの設定
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void setWinTitle(ComVal *pcv)
{
	LASCII wTitle;

	/* ファイル名が無ければ"（新規）" */
	wTitle[0] = sprintf((char *) &wTitle[1], "%s %s", WINTITLE,
		((strlen(pcv->fileName) == 0) ? "（新規）" : pcv->fileName));
	WMTitleSet(pcv->windowPtr, wTitle);
}

/******************************************************************************
 *	addUpdate():	アップデートリージョンにレクタングルを追加
 ******************************************************************************
 *	引数:	Window *winPtr	ウィンドウポインタ
 *		Rect *prc	レクタングルへのポインタ
 *				= NULL: ウィンドウ内全体
 *	注釈:	アップデートイベントを発生させる
 */
void addUpdate(Window *winPtr, Rect *prc)
{
	Rect rc;

	if (prc == NULL)
		/* ポインタが NULL の場合はウィンドウ内全体を書き換える */
		rc = winPtr->graph.rect;
	else
		rc = *prc;
	GMSetGraph(&winPtr->graph);	/* 自分をカレントグラフにする	*/
	GMSlideRect(&rc, GMLocalToGlobal(0)); /* グローバル座標系に変換する */
	WMAddRect(&rc);			/* アップデートリージョンに追加する */
}
