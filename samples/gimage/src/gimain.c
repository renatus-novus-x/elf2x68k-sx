/******************************************************************************
 *	gimain.c:	イメージ編集（グラフマンの使用例）
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	グラフマンを使用して簡単なイメージ描画を行うサンプルです。
 *	イメージ編集を行うには、ビッツを用いてイメージのビットマップを扱ってい
 *	ます。
 *	ビッツの使用方法は、このサンプルを参考にしてください。
 *	リージョンで図形を描く場合、あるいはブラシを用いて描画する場合など、
 *	グラフマンのリージョン関係の関数を多数使用していますので、参考にしてく
 *	ださい。
 *	また、使用しているアイコンなどのビットイメージは、リソースにまとめてあ
 *	ります。
 *
 *	使用方法:
 *	まずウィンドウが表示されると、描画色を選ぶ１６色の色選択ウィンドウとツー
 *	ルウィンドウが表示されます。
 *	ツールウィンドウは、イメージ描画する際のツールを選択します。
 *	ツールの種類は、ペン、直線、長方形、面取り長方形、楕円、多角形、長方形
 *	塗りつぶし、面取り長方形塗りつぶし、楕円塗りつぶし、多角形塗りつぶし、
 *	ブラシ、消しゴムの１２種類です。
 *	選択されているツールボタンは、押された状態のイメージで表示されます。
 *	ペンは、マウスの左ボタンを押しながら移動させると、自由に描くことができ
 *	ます。
 *	長方形、面取り長方形、楕円は、マウスの左ボタンを押すとボタンが離される
 *	まで図形の含まれる大きさのレクタングルのラバーバンドを表示して、離され
 *	ると図形が描画されます。
 *	塗りつぶしが選択されている場合は、図形の中が塗りつぶされます。
 *	直線は、マウスの左ボタンが押された時点から離された時点までの直線が描画
 *	されます。
 *	多角形は、マウスの左ボタンを押して多角形の点を入力していきます。
 *	そして、左ボタンのダブルクリックにて開始点と結び多角形図形を描画します。
 *	但し、２点以上入力しないでダブルクリックを行っても多角形図形は作成され
 *	ません（何もしません）。
 *	塗りつぶしの多角形の場合、多角形の中が塗りつぶされます。
 *	以上のツールは、ツールウィンドウの左にある数値調整ボタンで、ペン幅の値
 *	を変えることによって、描画するペンの幅を変更することができます。
 *	（塗りつぶし図形は除く）
 *	ブラシは、感覚的にはペンで描く場合と変わりません。
 *	ですがブラシは、ブラシのビットイメージをリージョンデータに変換してそれ
 *	を塗りつぶす、という描画方法です。
 *	応用すると色々なブラシを作成することができます。
 *	消しゴムも実はブラシの応用です。
 *	正方形のリージョンを作成し決められたパレットの番号の色で、塗りつぶして
 *	いるだけです。
 *	色選択ウィンドウは、描画する色を１６色の中から選択するウィンドウです。
 *	選択中の色は、ボタンが押された状態のビットイメージで表示されます。
 *	消しゴムを除くすべてのツールは、選択された色を使用して描画します。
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
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "gimage.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

Rect brSize = { 0, 0, 16, 16 };		/* ブラシのサイズ		*/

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
	BOOLEAN resultFlag;

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->subwinPtr[TOOL] = NULL;	/* サブウィンドウポインタ	*/
	pcv->subwinPtr[PALET] = NULL;
	pcv->subRgnHdl[TOOL] = NULL;	/* サブウィンドウのリージョンハンドル */
	pcv->subRgnHdl[PALET] = NULL;
	pcv->subActiveFlag[TOOL] = FALSE; /* サブウィンドウのアクティブフラグ */
	pcv->subActiveFlag[PALET] = FALSE;

	/* ペン幅調整ボタンのコントロールハンドル */
	pcv->adjBtnHdl = NULL;
	pcv->resMap = NULL;		/* リソースマップのハンドル	*/

	/* オフスクリーン用グラフ作成完了フラグ */
	pcv->offGraphOK = FALSE;
	pcv->offBitsHdl = NULL;		/* オフスクリーン用ビッツハンドル */
	pcv->wkGraphOK = FALSE;		/* ワーク用グラフ作成完了フラグ	*/
	pcv->wkBitsHdl = NULL;		/* ワーク用ビッツハンドル	*/

	pcv->paletNo = 3;		/* パレット番号の初期値は３	*/
	pcv->toolKind = 0;		/* ツールの種類の初期値はペン	*/
	pcv->penSize.x_y = LONGWORD(1, 1); /* 描画用ペンサイズ初期値	*/
	/* ラウンドレクタングルに使用する半径 */
	pcv->radius.x_y = LONGWORD(20, 20);

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	resultFlag = loadResource(pcv);	/* リソースをすべて読み込む	*/
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	if (!resultFlag)		/* 読み込めなかったか？		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv, MAIN, G_GRP);
	GMPenMode(G_PSET);		/* ペンモードをPSETにする	*/
	/* グラフィックスクリーンをパレット番号15でクリアする */
	GMForeColor(15);
	GMBackColor(15);
	GMFillRect(&pcv->windowPtr->graph.rect);

	if (!createOffScreen(pcv)) {	/* オフスクリーンを作成する	*/
		pcv->errorCode = 9;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createSubwin(pcv)) {	/* サブウィンドウを作成する	*/
		pcv->errorCode = 5;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	WSDelist(pcv->subwinPtr[TOOL]);	/* サブウィンドウをリストから外す */
	WSDelist(pcv->subwinPtr[PALET]);
	pcv->subActiveFlag[TOOL] = TRUE; /* サブウィンドウの表示を許可する */
	pcv->subActiveFlag[PALET] = TRUE;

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
		/* グラフィックをサポートしたタイトルの広い標準ウィンドウ */
		WI_STDG2 << 4,
		W_FRONT,		/* 一番手前に表示する		*/
		TRUE,			/* クローズボタンを使用する	*/
		TSGetID());		/* 自分のタスクＩＤ		*/
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createOffScreen():	オフスクリーンの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createOffScreen(ComVal *pcv)
{
	int errCode;

	/* オフスクリーン用グラフとワーク用グラフをクリアする */
	memset(&pcv->offGraph, 0, sizeof(Graph));
	memset(&pcv->wkGraph, 0, sizeof(Graph));

	/* オフスクリーン用ビッツハンドルを確保する（GR2モードにする）*/
	pcv->offBitsHdl = GMNewBits(G_GR2, &pcv->windowPtr->graph.rect, 0);
	/* ワーク用ビッツハンドルを確保する（TXTモードにする）*/
	pcv->wkBitsHdl = GMNewBits(G_TXT, &brSize, G_PAGE0);
	if (pcv->offBitsHdl == NULL || pcv->wkBitsHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* ビッツのビットイメージ領域をパレット番号15でクリアする */
	memset((*pcv->offBitsHdl)->data, 0xff, (size_t)(*pcv->offBitsHdl)->size);
	/* ビッツのビットイメージ領域をパレット番号0でクリアする */
	memset((*pcv->wkBitsHdl)->data, 0, (size_t)(*pcv->wkBitsHdl)->size);

	/* オフスクリーン用グラフ情報を作成する */
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;
	errCode = GMCalcGraph(&pcv->offGraph);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* オフスクリーン用グラフ作成完了フラグをオンにする */
	pcv->offGraphOK = TRUE;

	/* ワーク用グラフ情報を作成する */
	pcv->wkGraph.bmap = &(*pcv->wkBitsHdl)->bmap;
	errCode = GMCalcGraph(&pcv->wkGraph);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* ワーク用グラフ作成完了フラグをオンにする */
	pcv->wkGraphOK = TRUE;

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
	int partCode;			/* パートコード			*/
	int i;
	LPoint lpt;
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
			if (pcv->activeFlag) { /* ウィンドウがアクティブか？ */
				/* メインウィンドウをグラフィックタイプで
				   カレントグラフにする */
				setGraph(pcv, MAIN, G_GRP);

				/* 入力座標をローカル座標系に変換する */
				lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
				switch (pcv->toolKind) {
				case 0:	/* ペン				*/
					paintPen(pcv, lpt);
					break;
				case 5:	/* 多角形			*/
				case 11: /* 多角形塗りつぶし		*/
					paintRgn(pcv, lpt);
					break;
				case 6:	/* ブラシ			*/
				case 7:	/* 消しゴム			*/
					paintBrush(pcv, lpt);
					break;
				/* 直線、長方形＆塗りつぶし、面取り長方形＆
				   塗りつぶし、円＆塗りつぶし */
				default:
					paintFig(pcv, lpt);
					break;
				}
				/* メインウィンドウをグラフィックタイプを
				   カレントグラフにする */
				setGraph(pcv, MAIN, G_GRP);
				GMBackColor(15);
			}
			break;
		}
	} else {
		for (i = 0; i < SUBMAX; i++) {
			/* イベントがサブウィンドウか？ */
			if (pcv->subwinPtr[i] != NULL
			 && pcv->event.ev.whom.win == &pcv->subwinPtr[i]->win) {
				/* サブウィンドウをテキストタイプでカレント
				   グラフにする */
				setGraph(pcv, i, G_TXT);
				/* ボタンが押された場所のパートコードを取得
				   する */
				partCode = msLDownSubwin(pcv, i);
				/* サブウィンドウの内側か？ */
				if (partCode == WS_ININSIDE) {
					/* ツールウィンドウか？ */
					if (i == TOOL)
						/* コントロールをチェックする */
						checkSubControl(pcv);
					/* ピクチャーボタンが押されたか調べる */
					selectPctBtn(pcv, i);
				}
				return;
			}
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
	/* イベントが自分のウィンドウで、ウィンドウがアクティブか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr && pcv->activeFlag)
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
	char str[256];

	static char *menuItem[4] = {	/* メニューアイテム		*/
		"ツールウィンドウを",
		",色選択ウィンドウを",
		"閉じる",
		"開く"
	};

	/* メニュー定義文字列の作成 */
	strcpy(str, menuItem[0]);
	strcat(str, ((pcv->subActiveFlag[TOOL]) ? menuItem[2] : menuItem[3]));
	strcat(str, menuItem[1]);
	strcat(str, ((pcv->subActiveFlag[PALET]) ? menuItem[2] : menuItem[3]));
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
	case 1:				/* ツールウィンドウ		*/
	case 2:				/* 色選択ウィンドウ		*/
		if (pcv->subwinPtr[num - 1] != NULL) {
			if (pcv->subActiveFlag[num - 1]) {
				/* サブウィンドウを非表示にする */
				WSDelist(pcv->subwinPtr[num - 1]);
				pcv->subActiveFlag[num - 1] = FALSE;
			} else {
				/* サブウィンドウを表示する */
				WSEnlist(pcv->subwinPtr[num - 1]);
				pcv->subActiveFlag[num - 1] = TRUE;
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
	int i;

	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		WMUpdate(pcv->windowPtr); /* アップデートを開始する	*/
		drawGraph(pcv);		/* ウィンドウ内部を描画する	*/
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
	} else {
		for (i = 0; i < SUBMAX; i++) {
			/* イベントがサブウィンドウか？ */
			if (pcv->subwinPtr[i] != NULL
			 && pcv->event.ev.whom.win == &pcv->subwinPtr[i]->win) {
				/* アップデートを開始する */
				WMUpdate(&pcv->subwinPtr[i]->win);
				/* サブウィンドウ内部を描画する */
				drawSubwin(pcv, i);
				/* アップデートを終了する */
				WMUpdtOver(&pcv->subwinPtr[i]->win);
				return;
			}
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
	setGraph(pcv, MAIN, G_GRP);

	GMBackColor(15);
	GMPenMode(G_PSET);

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;
	/* オフスクリーンからメインウィンドウにコピーする */
	GMTransImg(&(*pcv->offBitsHdl)->bmap, pcv->windowPtr->graph.bmap,
		&pcv->windowPtr->graph.rect, &pcv->windowPtr->graph.rect);
	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl);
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
		/* サブウィンドウを表示する */
		if (pcv->subActiveFlag[TOOL])
			WSEnlist(pcv->subwinPtr[TOOL]);
		if (pcv->subActiveFlag[PALET])
			WSEnlist(pcv->subwinPtr[PALET]);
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
		{  1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{  2, 2, D_RED,    "ウィンドウが作成できません。\r"
				   "画面モードを変更してください。" },
		{  3, 2, D_RED,    "コントロールが作成できません。" },
		{  5, 2, D_RED,    "サブウィンドウが作成できません。" },
		{  6, 1, D_RED,    "メニューが作成できません。" },
		{  9, 2, D_RED,    "オフスクリーンが作成できません。" },
		{ 11, 2, D_RED,    "リソースファイルが見付かりません。" },
		{ 12, 2, D_RED,    "リソースファイルがオープンできません。" },
		{ 13, 2, D_RED,    "リソースの読み込みに失敗しました。" },
		{ 14, 2, D_RED,    "リソースの取得に失敗しました。" },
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
	int i;

	/* サブウィンドウを廃棄する */
	for (i = 0; i < SUBMAX; i++) {
		if (pcv->subwinPtr[i] != NULL)
			closeSubwin(pcv, i); /* サブウィンドウをクローズする */
		if (pcv->subRgnHdl[i] != NULL)
			/* リージョンハンドルを解放する */
			GMDisposeRgn(pcv->subRgnHdl[i]);
	}

	if (pcv->offBitsHdl != NULL)
		/* オフスクリーン用ビッツハンドルを廃棄する */
		GMDisposeBits(pcv->offBitsHdl);

	if (pcv->wkBitsHdl != NULL)
		/* ワーク用のビッツハンドルを廃棄する */
		GMDisposeBits(pcv->wkBitsHdl);

	/* オフスクリーン用グラフが作成されているか？ */
	if (pcv->offGraphOK) {
		/* ビットマップポインタだけヌルにして */
		pcv->offGraph.bmap = NULL;
		/* グラフをクローズする */
		GMCloseGraph(&pcv->offGraph);
	}
	/* ワーク用グラフが作成されているか？ */
	if (pcv->wkGraphOK) {
		/* ビットマップポインタだけヌルにして */
		pcv->wkGraph.bmap = NULL;
		/* グラフをクローズする */
		GMCloseGraph(&pcv->wkGraph);
	}
	/* リソースがオープンされていれば */
	if (pcv->resMap != NULL)
		TSResRemove();		/* カレントリソースの削除	*/

	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL)
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	loadResource():	すべてのリソースの読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  読み込み成功
 *				= FALSE: 読み込み失敗
 *	注釈:	すべてのリソースを読み込み、配列に登録する
 */
BOOLEAN loadResource(ComVal *pcv)
{
	int i, errCode;
	Task task;			/* タスク管理レコード		*/
	char drv[2], path[65], node[19], ext[5];
	char szFile[TS_NAMEMAX];	/* フルパスでファイル名が戻るバッファ */

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	strsfn(task.name, drv, path, node, ext); /* タスク名を分解する	*/
	strmfn(szFile, drv, path, "", ""); /* 検索パスを作成する	*/
	/* リソースファイルを検索する */
	errCode = TSSearchFile("イメージ編集.lb", szFile, szFile);
	if (errCode < 0) {
		pcv->errorCode = 11;	/* 見付からなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* リソースのオープン、リソースマップを獲得する */
	pcv->resMap = TSResOpen(szFile);
	if (pcv->resMap == NULL) {
		pcv->errorCode = 12;	/* オープンできなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* すべてのリソースを読み込む（ファイルはクローズされる）*/
	errCode = TSResLoad();
	if (errCode < 0) {
		pcv->errorCode = 13;	/* 読み込めなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* ハンドルの配列をクリアする */
	for (i = 0; i < 13; i++)
		pcv->pctBtnImg[i] = NULL;
	pcv->brushImg[0] = NULL;
	pcv->brushImg[1] = NULL;
	pcv->plBtnImg = NULL;

	/* リソースデータの取得 */
	for (i = 0; i < 13; i++) {
		pcv->pctBtnImg[i] = TSRscGet('PAT3', BTNSTID + i);
		if (pcv->pctBtnImg[i] == NULL) {
			/* ハンドルがNULLの場合 */
			pcv->errorCode = 14; /* 取得できなかった	*/
			return FALSE;	/* 失敗したのでFALSEを返す	*/
		}
	}
	pcv->brushImg[0] = TSRscGet('PAT2', BRSSTID);
	pcv->brushImg[1] = TSRscGet('PAT2', BRSSTID + 1);
	pcv->plBtnImg = TSRscGet('PAT4', COLSTID);
	if (pcv->brushImg[0] == NULL || pcv->brushImg[1] == NULL
	 || pcv->plBtnImg == NULL) {
		/* ハンドルがNULLの場合 */
		pcv->errorCode = 14;	/* 取得できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	setGraph():	カレントグラフをテキストまたはグラフィックにする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int kind	ウィンドウの種類
 *		int type	G_TXT: テキストタイプ
 *				G_GRP: グラフィックタイプ
 */
void setGraph(ComVal *pcv, int kind, int type)
{
	Graph *graphPtr;		/* グラフポインタ		*/

	switch (kind) {
	case TOOL:			/* ツールウィンドウ		*/
	case PALET:			/* 色選択ウィンドウ		*/
		graphPtr = &pcv->subwinPtr[kind]->win.graph;
		break;
	default:			/* メインウィンドウ		*/
		graphPtr = &pcv->windowPtr->graph;
		break;
	}
	GMSetGraph(graphPtr);		/* 自分をカレントグラフにする	*/

	switch (type) {
	case G_TXT:			/* テキストタイプ		*/
		graphPtr->bmap->type = G_TXT;
		graphPtr->bmap->base = G_TXTBASE;
		graphPtr->bmap->line = G_TXTLINE;
		graphPtr->bmap->opt.tbm.page = G_TXTPAGE;
		switch (kind) {
		case MAIN:		/* メインウィンドウ		*/
			/* アクセスページを全ページにする */
			GMAPage(G_ALLPAGE);
			break;
		case TOOL:		/* ツールウィンドウ		*/
		case PALET:		/* 色選択ウィンドウ		*/
			/* アクセスページを０と１ページにする */
			GMAPage(G_PAGE0 | G_PAGE1);
			break;
		}
		break;
	case G_GRP:			/* グラフィックタイプ		*/
		graphPtr->bmap->type = G_GRP;
		graphPtr->bmap->base = G_GRPBASE;
		graphPtr->bmap->line = G_GRPLINE;
		graphPtr->bmap->opt.bRatio = G_GRPRATIO;
		break;
	}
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
	Control **ctrlHdl = pcv->adjBtnHdl; /* コントロールハンドル	*/
	char str[16];

	max = CMMaxGet(ctrlHdl);	/* コントロールの最大値を取得する */
	min = CMMinGet(ctrlHdl);	/* コントロールの最小値を取得する */
	/* マウスの左ボタンが離されるまで、リピート処理を行う */
	do {
		start = EMSysTime();	/* システム時間を取得する	*/
		/* 押されているのは数値調整ボタンか？ */
		if (ctrlHdl == pcv->adjBtnHdl) {
			/* 押されたボタンを強調表示する */
			CMShine(ctrlHdl, partCode);
			val = CMValueGet(ctrlHdl); /* 現在値を取得する	*/
			switch (partCode) {
			case C_ININC:		/* 増加ボタン		*/
				if (++val > max) /* 値が最大値より大きいか？ */
					val = max;
				break;
			case C_INDEC:		/* 減少ボタン		*/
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
			/* 経過時間が待時間を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait && EMLStill())
				;
			wait = ADJNEXT;	/* 待時間にリピート間隔を設定する */
		}
		/* マウスがコントロールの上か調べる */
		partCode = CMFind(EMMSLoc(), &pcv->subwinPtr[TOOL]->win, &ctrlHdl);
	} while (EMLStill());		/* 左ボタンが離されたら終わり */
}
