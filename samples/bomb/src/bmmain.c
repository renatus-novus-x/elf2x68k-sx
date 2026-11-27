/******************************************************************************
 *	bmmain.c:	爆弾ゲーム
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	１つ目のセルが開かれるときのマウスレフトアップイベントからinitMap()を
 *	呼び出し「爆弾」「数字」「無印」セルを配置します。
 *	セルや爆弾残数表示用などのビットマップは、"爆弾ゲーム.lb"に持ち、
 *	GMPutRImgや、GMPlotImgで描画しています。
 *	アイドルイベントごとに sTrendsフラグをみて、ゲーム進行中ならタイマー関
 *	数timeCounter()を呼び出し、EMSysTimeでシステム時間を得て、ゲームスター
 *	らの秒数を計算しています。
 *	トか同じくアイドルイベントでは、マウスボタンの状態チェックをして、ボタ
 *	ンダウンのままで移動された場合のへこみセル移動処理 donwMoving()の呼び
 *	出しチェックも行います。
 *	flagLR の内容変更は左右それぞれのマウスボタンダウン・アップイベントで
 *	行っています。
 *	このほか、マウスレフトダウンでクリックされたセルをへこます処理、アップ
 *	でへこまされたセルを開く処理、マウスライトダウンでクリックされたセルに
 *	「旗」や「？」マークを描く処理などを行っています。
 *	「無印」セルが開かれると、massOpen()から再帰関数 safetyZone()を呼び、
 *	一度に周辺のセルを開いて良いかをチェックし openCell()で開きます。
 *	ゲームクリアーされたら bestTime()でレベルごとのベストタイムの記録と比
 *	較して、記録更新ならば enterDlg()でプレイヤーの名前入力用のダイアログ
 *	を作成してファイルに保持します。
 *	recordDlg()では、３つのレベルごとの記録を表示するダイアログを作成して
 *	います。
 *	この記録は、メニュー項目５番目の「ベストタイム」が選択されたときも作成
 *	されます。
 *
 *	使用方法:
 *	画面上のいくつものマス目（以後「セル」と呼びます）には、「爆弾」が散ら
 *	ばって隠れています。
 *	隠れてる「爆弾」の数は、ウィンドウ左上に並べられています（「10」と書か
 *	れた大きい爆弾は爆弾10個分を表します）。
 *	「爆弾」セルには危険信号として「旗」を立て（マウス右ボタン）、安全なセ
 *	ルはどんどん開けていって（マウス左ボタン）、「爆弾」以外の安全セルを全
 *	部開くことができればクリアー！です。
 *	安全セルには無印のセルと数字のセルがあり、例えば「３」セルは、周囲８方
 *	向隣のセルの中に「爆弾」セルが「３」個あるということを示しています。
 *	無印のセルは、すぐ隣のどのセルも「爆弾」ではない、ということを示します。
 *	まず初めの一手は、とにかくどれか１つセルを開けてください。
 *	運が良ければ一度にその周辺が開くかもしれません。
 *	そのあとは１つ１つ開いたセルの数を考えて、「爆弾」だ！と思ったセルには
 *	「旗」を立てていきます。
 *	「爆弾」かどうかはっきり自信が持てないセルには、「旗」を立ててからもう
 *	一度右クリックで「？」マークを付けておくこともできます。
 *	ゲームレベルは「ビギナークラス」「ミドルクラス」「エキスパートクラス」
 *	の３段階です。
 *	レベルごとにクリアーしたベストタイムを記録します。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stat.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "bomb.h"		/* このプログラム固有のヘッダファイル	*/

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
	int i, j;

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/

	/* すでに自分と同じ名前のタスクがあるか？ */
	if (findOwn(pcv) >= 0) {
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		return TRUE;		/* 終了する			*/
	}

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* elf2x68k port: gridX/gridY/bombNum/level were read by
	 * createWindow() before being assigned below (uninitialized
	 * stack in main's ComVal). XC builds happened to see other
	 * values; assign the defaults before createWindow(). */
	pcv->gridX = 30;
	pcv->gridY = 16;
	pcv->bombNum = 99;
	pcv->level = IDL_EXP;
	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	pcv->gridX = 30;
	pcv->gridY = 16;
	pcv->bombNum = 99;
	pcv->level = IDL_EXP;

	if (!mountImgRes(pcv))		/* イメージデータ用ハンドルを確保 */
		return FALSE;

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	/* アクセスページを０～２ページにする */
	GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);

	for (i = 0; i < pcv->gridY; i++) { /* 爆弾マップの初期化	*/
		for (j = 0; j < pcv->gridX; j++) {
			pcv->fCheck[i][j] = 0;
			pcv->fMap[i][j] = 0;
		}
	}

	pcv->restCell = pcv->gridX * pcv->gridY; /* 未処理セル数	*/
	pcv->restFlag = pcv->bombNum;	/* 残り旗数			*/
	pcv->sTrends = IDT_BEFORE;	/* ゲーム進行状況(開始前)	*/
	pcv->seconds = 0;		/* 経過タイム			*/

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
	char *pbuff[32];
	char drv[2], path[65], node[19], ext[5];

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	/* 起動パス名と、自分のタスク名を取得 */
	strsfn(task.name, drv, path, node, ext);
	strcpy(pcv->myPath, drv);
	strcat(pcv->myPath, path);
	strcat(pcv->myPath, "\\");
	strcpy(pcv->myName, node);
	strcat(pcv->myName, ext);
	/* コマンドラインを解析する */
	paramFlags = TSTakeParam(task.command, &rc, NULL, 2, pbuff, NULL);
	/* コマンドラインのオプションスイッチ処理 */
	getParam(pcv, pbuff);
	if (!(paramFlags & 1)) {	/* ウィンドウ位置の指定があるか？ */
		/* ない場合、システムからウィンドウの左上座標を取得する */
		rc.l.l_t = 0;
		rc.l.r_b = WSIZE(pcv->gridX, pcv->gridY);
		GMSlideRect(&rc, TSGetWindowPos());
	}

	/* ウィンドウをオープンする */
	pcv->windowPtr = WMOpen(NULL, &rc, WINTITLE,
		FALSE, WI_STD2 << 4, W_FRONT, TRUE, TSGetID());
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void idleEvent(ComVal *pcv)
{
	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	if (pcv->sTrends != IDT_OVER && pcv->sTrends != IDT_CLEAR) {
		if (pcv->restCell == pcv->bombNum)	/* ゲームクリア処理 */
			clearGame(pcv);

		/* ゲーム開始時か実行中ならタイマー処理 */
		if (pcv->sTrends == IDT_BEGIN || pcv->sTrends == IDT_PLAYING)
			timeCounter(pcv);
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
	unsigned char iCheck;
	CPoint gridpos;
	LPoint lpt;
	Rect rc = { 0, 0, 16, 16 };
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
			/* 自分をカレントグラフにする */
			GMSetGraph(&pcv->windowPtr->graph);
			/* ウィンドウ内のどこか？ */
			lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);

			/* セル上が押された */
			if (getGrid(pcv, lpt, &gridpos)) {
				if (pcv->sTrends == IDT_OVER || pcv->sTrends == IDT_CLEAR)
					/* ゲーム終了状態なら何もしない */
					return;

				/* 押されたセルの属性を取得 */
				iCheck = pcv->fCheck[gridpos.y][gridpos.x];
				/* 押されたセルのレクタングルを作成 */
				GMSlideRect(&rc, GRID(gridpos.x, gridpos.y));
				/* セルが離されるまでセルを反転 */
				if (!(iCheck == IDC_OPEN || iCheck == IDC_FLAG))
					if (!checkPctBtn(pcv, &rc, lpt))
						return;

				if (pcv->sTrends == IDT_BEFORE) {
					/* タイマーカウント開始＿（ゲームスタート）*/
					pcv->sTrends = IDT_BEGIN; /* 開始時に変更 */
					initMap(pcv, &gridpos); /* セルマップ作成 */
				}
				/* 未オープンセルなら */
				if (iCheck == IDC_FACE)
					drawBitmap(pcv, &gridpos); /* セルをオープン */
			} else if (GMPtInRect(&pcv->rcReplay, lpt))
				/* セル以外の場所で再ゲームボタン上が押された */
				if (checkPctBtn(pcv, &pcv->rcReplay, lpt))
					regame(pcv);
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
	unsigned char iCheck;
	CPoint gridpos;
	LPoint lpt;
	Rect rc;
	Window *wTemp;			/* テンポラリウィンドウポインタ	*/

	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1)) {
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		/* ボタンが押された場所のパートコードを取得する */
		partCode = WMFind(pcv->event.ev.where.x_y, &wTemp);
		rc.l.l_t = LONGWORD(10, 70);
		rc.l.r_b = LONGWORD(10 + pcv->gridX * 16, 70 + pcv->gridY * 16);
		lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
		if (!GMPtInRect(&rc, lpt)) {
			/* フィールド外で押されたらメニュー処理 */
			selectMenu(pcv); /* メニューの作成と選択処理を行う */
			if (pcv->endFlag) /* 終了フラグがセットされているか？ */
				return;
		}
		if (partCode != W_ININSIDE)
			return;

		/* ウィンドウ内のどこか？ */
		if (getGrid(pcv, lpt, &gridpos)) { /* セルマップ上が押されたなら */
			/* ゲーム終了状態なら何もしないでﾘﾀｰﾝ */
			if (pcv->sTrends == IDT_OVER || pcv->sTrends == IDT_CLEAR)
				return;

			if (pcv->sTrends == IDT_BEFORE) { /* ゲーム開始前なら */
				/* タイマーカウント開始（ゲームスタート）*/
				pcv->sTrends = IDT_BEGIN; /* 開始時に変更 */
				initMap(pcv, &gridpos); /* セルマップ作成 */
			}
			/* 押されたセルの状態を求める */
			iCheck = pcv->fCheck[gridpos.y][gridpos.x];
			/* オープン済セルならﾘﾀｰﾝ */
			if (iCheck == IDC_OPEN)
				return;

			/* オープンしていないセルなら */
			if (iCheck == IDC_FACE || iCheck == IDC_FLAG) {
				/* セル状態変更 */
				iCheck += 1;
				if (iCheck == IDC_FLAG) {
					/* 旗セルに変更なら */
					if (pcv->restFlag >= -99)
						/* 残り旗数１減らす */
						pcv->restFlag--;
				} else
					/* 旗セルから変更なら */
					pcv->restFlag++; /* 残り旗数１増やす */
			} else if (iCheck == IDC_QMARK)
				/* '?'マークを元に戻す */
				iCheck = IDC_FACE;
			/* セルの状態を変更 */
			pcv->fCheck[gridpos.y][gridpos.x] = iCheck;
			/* 指定セルにマーク */
			drawMark(pcv, gridpos.x, gridpos.y, iCheck);
			/* 情報表示部分をアップデート */
			rc.l.l_t = LONGWORD(MARGIN, MARGIN + INFO_HEIGHT - 25);
			rc.l.r_b = LONGWORD(pcv->windowPtr->graph.rect.d.right - MARGIN, MARGIN + INFO_HEIGHT);
			addUpdate(pcv->windowPtr, &rc);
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

	static char *menuItem[5] = {	/* メニューアイテム		*/
		"ビギナークラス,",
		"ミドルクラス,",
		"エキスパートクラス,",
		"~ ,",
		"ベストタイム"
	};

	/* メニュー定義文字列の作成 */
	str[0] = 0;
	for (i = 0; i < 5; i++) {
		if (i == pcv->level)
			strcat(str, "!"); /* チェックマークを表示する	*/
		strcat(str, menuItem[i]);
	}
	menuHdl = MNConvert(NULL, str, MI_PLN); /* メニューを作成する	*/
	if (menuHdl == NULL) {
		pcv->errorCode = 6;	/* 作成できなかった		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		return;
	}
	/* メニューの表示と選択を行う */
	num = MNSelect(menuHdl, pcv->event.ev.where.x_y);
	MMHdlDispose(menuHdl);		/* メニューハンドルを解放する	*/
	switch (num) {
	case 1:				/* ビギナークラス		*/
	case 2:				/* ミドルクラス			*/
	case 3:				/* エキスパートクラス		*/
		changeLevel(pcv, num);	/* ゲームレベル変更処理		*/
		break;
	case 5:				/* ベストタイム			*/
		recordDlg(pcv);		/* ベストタイムダイアログ処理	*/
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
	Rect rectInfo, rectField, rc;

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	/* ウィンドウのレクタングルをコピーしておく */
	rc = pcv->windowPtr->graph.rect;

	GMPenMode(G_BACK << 8);		/* ペンモードセット		*/
	/* フォアグラウンドカラーをライトグレーにする */
	GMForeColor(G_LGRAY);
	GMFillRect(&rc);		/* ウィンドウをライトグレーで塗りつぶす */

	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* バックグラウンドグラウンドカラーをライトグレーに戻す */
	GMBackColor(G_LGRAY);

	rectInfo = rc;			/* 情報フィールド表示用	*/
	rectInfo.d.left += MARGIN - 1;
	rectInfo.d.top += MARGIN - 1;
	rectInfo.d.right -= MARGIN - 1;
	rectInfo.d.bottom = rectInfo.d.top + INFO_HEIGHT + 2;
	GMShadowRect(&rectInfo);

	rectField = rectInfo;		/* セル表示用		*/
	rectField.d.top = MARGIN * 2 + INFO_HEIGHT - 1;
	rectField.d.bottom = rc.d.bottom - (MARGIN - 1);
	GMShadowRect(&rectField);

	rc.d.left += MARGIN + 6;	/* タイム表示のタイトル座標 */
	rc.d.top += MARGIN + TMMGY + 2;
	GMShadowStrZ("経過時間", rc.l.l_t);

	drawCell(pcv);			/* セルマップの描画	*/
	drawTime(pcv);			/* 経過秒数の表示 */
	drawRgBtn(pcv);			/* 再ゲームボタンの表示 */
	drawZan(pcv);			/* 残り旗数の表示 */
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
	Task task;

	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	case SAVE:
		TSGetTdb(&task, TS_OWN); /* タスク管理レコードを取得する */
		/* ゲームのレベルをコマンドラインに保存 */
		sprintf((char *) task.command, "\x03-c%-1d", pcv->level);
		TSSetTdb(&task, TS_OWN);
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
		{ 6, 1, D_RED,    "メニューが作成できません。" },
		{ 7, 1, D_YELLOW, "ダイアログが作成できません。" },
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
		/* ボタンのイメージデータ・ダイアログアイテムなどの
		   リソースハンドルを廃棄する */
		TSResRemove();		/* リソースを廃棄	*/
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
