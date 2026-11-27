/******************************************************************************
 *	sdmain.c:	簡易ドロー
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	簡易ペイント.xに簡単なツール選択を追加したサンプルです。
 *	まず、ポップアップメニューをやめて、処理の選択はサブウィンドウによるツー
 *	ルボックスで行うようにしました。
 *	サブウィンドウの基本的な処理については、サブウィンドウのサンプルを参照
 *	してください。
 *	サブウィンドウの中にはペン幅を指定するための数値調整ボタンのコントロー
 *	ルとビットイメージによるツールボタンを表示する様にしています。
 *	このボタンは選択されたときのビットイメージと非選択状態のビットイメージ
 *	を作成しておき、状態によってGMPutRImgを用いて表示を行います。
 *	サブウィンドウの操作は、左マウスボタンダウンイベントによって行うため簡
 *	易ペイント.xの同じイベント処理のところに、イベントがサブウィンドウへの
 *	ときは、msLDownSubwin()へ処理を移すようにします。
 *	msLDownSubwin()の中では数値調整ボタンへのイベントのときはペンサイズを
 *	更新し、それ以外の場所へのイベントの場合はGMPtInRectを用いて各ツールボ
 *	タンが押されたかをチェックして、押されたときにはそれぞれの処理を行うよ
 *	うにします。
 *	また、選択・削除処理の追加により選択図形を明確にするために選択図形を囲
 *	むレクタングルに８箇所の小さなレクタングルをハンドルとして表示するよう
 *	にしました。
 *	但し、直線のときは始点と終点の２箇所だけです。
 *	図形の入力が行われたときは、その入力された図形を自動的に選択図形としま
 *	す。
 *	これは選択コマンドによって移動させることが可能なように図形データへのハ
 *	ンドルをComValデータの中のactDataに確保してあるだけのものです。
 *	また、ハンドルの表示位置はrcHandleというRect構造体の配列に選択図形が変
 *	わる度に設定するようにしておきます。
 *	表示モードについては枠表示か塗りつぶしかどちらかが必ず選択されているも
 *	のとし、各図形の描画はこのモードによってＳＸコールを使い分けます。
 *	選択コマンドの実際の処理は、マウスレフトダウンおよびマウスレフトアップ
 *	イベントによって行うためそれぞれのイベント対応処理に追加します。
 *	まず、選択か移動か拡大かを判断するためにGMPtInRectを用いてrcHandleに格
 *	納されているRectデータの内側かを判断します。
 *	ハンドルの内側ならば拡大／縮小処理とし、どのハンドルが選択されているか
 *	をselModeに設定します。
 *	ハンドル内でないときは、checkZukei()でアクティブ図形内にマウスが存在す
 *	るかをチェックし、アクティブ図形を指していると判断できるときは移動処理
 *	としてselModeを０に設定します。
 *	それ以外のときはすでに入力されている図形を指していないか、順に
 *	checkZukei()でチェックして、該当する図形が存在するときはselModeを－１
 *	に設定して、現在の選択図形のハンドルを消去し、新しく選択されたそのデー
 *	タのハンドルをactDataに設定して、ハンドルの表示を行います。
 *	checkZukei()の処理は、直線のときはcheckLine()を用いて、それ以外の図形
 *	のときは指定の図形を囲むレクタングルの内側にマウスが存在するかを
 *	GMPtInRectでチェックしそれぞれ選択されているかの判断を行っています。
 *	移動または拡大／縮小と判断されたときのラバーバンド処理のためにアイドル
 *	イベントの処理を追加します。
 *	ラバーバンド表示の方法としては、現在選択されているデータをeraseData()
 *	で消去し、移動のときおよび選択図形が多角形の拡大／縮小のときは、
 *	setRBRect()を用いてレクタングルをセットして表示を行います。
 *	多角形のときは、setRBRect()でレクタングルを得たあと、格納してあった
 *	rgnDPointデータを用いてGMMoveとGMLineを用いて表示を行います。
 *	拡大／縮小のときは、rcPointデータを拡大／縮小後のデータに、計算して変
 *	換しています。
 *	マウスレフトアップイベントで選択図形のデータを書き換えますが、多角形の
 *	ときは新しいrgnDPointで多角形の定義を行います。
 *	削除処理は選択図形のデータをeraseData()を用いて消去し、データの確保し
 *	てあるメモリも解放してしまいます。
 *	データを解放する前に、次のデータのハンドルを選択図形のハンドルが格納し
 *	てあるところに移しておくのを忘れないように。
 *	これを忘れると図形の描画をきちんと行うことができなくなります。
 *	eraseData()は、選択図形のハンドルを消去したあと、この図形を囲むレクタ
 *	ングルをWMAddRectを用いて無効領域に追加し、メインウィンドウをカレント
 *	グラフに設定して、強制的に全部の図形の描画を行うことによって画面上から
 *	図形を消去させています。
 *
 *	使用方法:
 *	左マウスボタンによって選択中の図形の描画を行います。
 *	描画可能な図形は、直線・長方形・楕円・面取り長方形・多角形の５種類で、
 *	それぞれ枠表示モードと塗りつぶしモードがあります。
 *	更に、選択処理と削除処理を行うことができます。
 *	選択処理のときは左マウスボタンの押された場所によって図形の選択、移動、
 *	拡大／縮小処理を行います。
 *	削除処理は選択されているアクティブ図形のみ削除します。
 *	したがって、処理終了後は直前の処理に戻ります。
 *	各処理の選択はツールボックスで行います。
 *	移動・拡大／縮小処理についてはアクティブ図形のみ処理を行い、図形の内を
 *	押されたときは移動、ハンドルのいずれかを押されたときは拡大／縮小の処理
 *	を行います。
 *	アクティブ図形は、ラインの場合はその始点と終点に、それ以外の図形のとき
 *	は、図形を囲むレクタングルの各頂点および各辺の中点の８箇所にレクタング
 *	ルを表示しハンドルとしています。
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
#include "sdraw.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

Rect wsSize  = { 0, 0, SUBWIN_H, SUBWIN_V }; /* サブウィンドウサイズ	*/
/* メニューエリアリージョン */
Rect rcSubMenu = { 10, WS_INSIDE_Y + 30, 10 + 150, WS_INSIDE_Y + 30 + 60 };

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
		case E_MSLUP:		/* マウスレフトアップイベント	*/
			msLUpEvent(&cv);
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
	pcv->subwinPtr = NULL;		/* サブウィンドウポインタ	*/
	pcv->subRgnHdl = NULL;		/* サブウィンドウのリージョンハンドル */
	pcv->subActiveFlag = FALSE;	/* サブウィンドウのアクティブフラグ */

	/* サブウィンドウの数値調整ボタンのコントロールハンドル */
	pcv->adjBtnHdl = NULL;
	pcv->penSize.x_y = LONGWORD(1, 1); /* 描画ペンサイズ		*/
	pcv->drawType = 1;		/* 現在の処理メニュー番号	*/
	pcv->drawMode = 0;		/* 枠(0)表示か塗りつぶし(1)表示か */
	pcv->paletFC = G_BLACK;		/* 現在のフォアグラウンドカラー	*/
	pcv->paletBC = G_WHITE;		/* 現在のバックグラウンドカラー	*/

	pcv->animFlag = 0;		/* drawGraph処理フラグ		*/
	pcv->radius.x_y = LONGWORD(20, 20); /* ラウンドレクタングルの直径 */
	pcv->rgnCnt = 0;		/* リージョンの座標入力点数	*/
	pcv->dispRbFlag = FALSE;	/* ラバーバンド表示フラグ	*/
	pcv->data = NULL;		/* データ格納領域へのハンドル	*/
	pcv->dataCnt = 0;		/* 格納データの件数		*/
	/* 現在アクティブな図形データへのハンドル */
	pcv->actData = NULL;
	/* 選択処理のときに使用　-1:選択、0:移動、1~8:拡大・縮小 */
	pcv->selMode = -1;

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* メインウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->windowPtr->graph);
	/* アクセスページを０～２ページにする */
	GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);
	GMForeColor(pcv->paletFC);	/* フォアグラウンドカラーを設定する */
	GMBackColor(pcv->paletBC);	/* バックグラウンドカラーを黒にする */

	/* サブウィンドウのオープンを行う */
	if (!createSubwin(pcv)) {
		pcv->errorCode = 5;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	WSDelist(pcv->subwinPtr);	/* 一度サブウィンドウをリストから外す */
	pcv->subActiveFlag = TRUE;	/* サブウィンドウの表示を許可する */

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
	/* コマンドラインを解析する */
	paramFlags = TSTakeParam(task.command, &rc, NULL, 0, NULL, NULL);
	if (!(paramFlags & 1)) {	/* ウィンドウ位置の指定があるか？ */
		/* ない場合、システムからウィンドウの左上座標を取得する */
		rc = winSize;
		GMSlideRect(&rc, TSGetWindowPos());
	}

	/* ウィンドウをオープンする */
	pcv->windowPtr = WMOpen(NULL, &rc, WINTITLE,
		FALSE, WI_STD << 4, W_FRONT, TRUE, TSGetID());
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	描画フラグがTRUEのとき処理図形のラバーバンド表示を行う
 */
void idleEvent(ComVal *pcv)
{
	/* メインウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->windowPtr->graph);

	/* ラバーバンドの表示処理を行う */
	dispRubberBand(pcv, 0);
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
		/* 多角形処理中か？ */
		if (pcv->drawType == 5 && pcv->animFlag != 0) {
			setInpRgnPos(pcv);
			return;
		}
		/* マウスのボタンが押されている間、ウィンドウ上の各種処理を
		   システムに任せて、ボタンが押された、または離された場所の
		   パートコードを取得する */
		partCode = SXCallWindM(pcv->windowPtr, &pcv->event);
		switch (partCode) {
		case W_INCLOSE:		/* クローズボタン		*/
			if (pcv->animFlag != 0) { /* 図形の入力処理中か？ */
				DMError(D_CONFIRM, "図形処理中です。\r"
						   "終了できません。");
				break;
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			/* ウィンドウがアクティブか？ */
			if (pcv->activeFlag) {
				/* メインウィンドウをカレントグラフにする */
				GMSetGraph(&pcv->windowPtr->graph);

				/* 入力座標をローカル座標系に変換する */
				lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
				/* 描画フラグを１に設定 */
				pcv->animFlag = 1;
				/* 処理図形タイプが多角形のとき */
				if (pcv->drawType == 5) {
					/* downPosに入力座標を設定 */
					pcv->downPos.x_y = lpt;
					if (pcv->rgnCnt == 0) {
						pcv->rbSize.l.l_t = lpt;
						pcv->rbSize.l.r_b = lpt;
					}
					/* 入力がダブルクリックか？ */
					if (checkDClick(pcv))
						/* 多角形終了 */
						pcv->animFlag = 2;
					/* 多角形の描画を行う */
					drawGraph(pcv);
				/* 多角形以外の図形のときdownPosに入力座標を設定 */
				} else if (pcv->drawType >= 1 && pcv->drawType <= 4) {
					pcv->downPos.x_y = lpt;
					pcv->rbSize.l.l_t = lpt;
					pcv->rbSize.l.r_b = lpt;
				/* 選択メニューが選択（SELECT）のとき */
				} else if (pcv->drawType == 8)
					selectZukei(pcv, lpt);
			}
			break;
		}
	/* 自分のウィンドウ以外で、多角形処理中か？ */
	} else if (pcv->drawType == 5 && pcv->animFlag != 0)
		setInpRgnPos(pcv);
	/* イベントがサブウィンドウか？ */
	else if (pcv->subwinPtr != NULL
		&& pcv->event.ev.whom.win == &pcv->subwinPtr->win)
		/* サブウィンドウ用のイベント処理を行う */
		msLDownSubwin(pcv);
}

/******************************************************************************
 *	msLUpEvent():	マウスレフトアップイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの左ボタンが離された場合の処理を行う。
 */
void msLUpEvent(ComVal *pcv)
{
	/* イベントが自分のウィンドウか、サブウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 || pcv->event.ev.whom.win == &pcv->subwinPtr->win) {
		if (pcv->activeFlag) {
			/* pcv->clickTimeを最新の時間に書き換えておく */
			pcv->clickTime = pcv->event.ts.when;
			/* 処理対象図形が多角形ではなく、描画処理中のとき */
			if (pcv->drawType != 5 && pcv->animFlag == 1)
				/* 図形の確定処理を行う */
				decisionZukei(pcv);
		}
	} else if (pcv->animFlag == 1) {
		if (pcv->drawType == 5) {
			if (pcv->rgnCnt != 0)
				/* pcv->clickTimeを最新の時間に書き換えておく */
				pcv->clickTime = pcv->event.ts.when;
		} else 
			/* 図形の確定処理を行う */
			decisionZukei(pcv);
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

	static char *menuItem[3] = {	/* メニューアイテム		*/
		"ツールボックスを",
		"閉じる",
		"開く"
	};

	/* メニュー定義文字列の作成 */
	strcpy(str, menuItem[0]);
	strcat(str, ((pcv->subActiveFlag) ? menuItem[1] : menuItem[2]));
	menuHdl = MNConvert(NULL, str, MI_PLN); /* メニューを作成する	*/
	if (menuHdl == NULL) {
		pcv->errorCode = 6;	/* 作成できなかった		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		return;
	}
	/* メニューの表示と選択を行う */
	num = MNSelect(menuHdl, pcv->event.ev.where.x_y);
	MMHdlDispose(menuHdl);		/* メニューハンドルを解放する	*/
	if (num == 1 && pcv->subwinPtr != NULL) {
		if (pcv->subActiveFlag) {
			/* サブウィンドウを非表示にする */
			WSDelist(pcv->subwinPtr);
			pcv->subActiveFlag = FALSE;
		} else {
			/* サブウィンドウを表示する */
			WSEnlist(pcv->subwinPtr);
			pcv->subActiveFlag = TRUE;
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
	/* イベントがサブウィンドウか？ */
	} else if (pcv->event.ev.whom.win == &pcv->subwinPtr->win) {
		WMUpdate(&pcv->subwinPtr->win); /* アップデートを開始する */
		drawSubwin(pcv);	/* サブウィンドウを描画する	*/
		WMUpdtOver(&pcv->subwinPtr->win); /* アップデートを終了する */
	}
}

/******************************************************************************
 *	drawGraph():	ウィンドウ内部の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	drawTypeによって表示する内容を替える。
 */
void drawGraph(ComVal *pcv)
{
	Rect rc;
	ComData **hcd;

	/* メインウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->windowPtr->graph);

	/* 描画フラグがオフならば現在画面上に登録されている図形の描画を行う */
	if (pcv->animFlag == 0) {
		/* 画面を塗りつぶす */
		GMForeColor(pcv->paletBC);
		GMFillRect(&pcv->windowPtr->graph.rect);

		drawAll(pcv);
		return;
	}

	/* 画面上にラバーバンド表示がある場合は消去する */
	if (pcv->dispRbFlag)
		dispRubberBand(pcv, 1);

	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォアグラウンドカラーを設定する */
	GMForeColor(pcv->paletFC);

	/* 処理対象図形が多角形以外のとき */
	if (pcv->drawType != 5) {

		/* レクタングルの座標を設定する */
		rc.l.l_t = pcv->downPos.x_y;
		rc.l.r_b = pcv->upPos.x_y;

		/* レクタングルの座標をチェックする */
		if (pcv->drawType != 1)
			checkRectPos(&rc);

		/* データ登録用にメモリを確保する */
		hcd = MMChHdlNew(sizeof(ComData));
		if (hcd == NULL) {
			DMError(D_CONFIRM, "メモリが不足しています。\r"
					   "データの登録ができません。");
			return;
		}
		/* データの設定を行う */
		(*hcd)->bounds = rc;

		if (pcv->drawType == 4)
			(*hcd)->ext.radius = pcv->radius;

		/* 共通データの登録処理 */
		setComData(pcv, hcd);

	/* 多角形のとき */
	} else if (pcv->drawType == 5)
		drawGraphRgn(pcv);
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
		if (pcv->subActiveFlag)
			/* サブウィンドウをリストに登録することにより表示する */
			WSEnlist(pcv->subwinPtr);
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK;
		if (pcv->subActiveFlag)
			/* サブウィンドウをリストから削除する */
			WSDelist(pcv->subwinPtr);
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
		{ 5, 2, D_RED,    "サブウィンドウが作成できません。" },
		{ 6, 1, D_RED,    "メニューが作成できません。" },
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
	ComData **hcd, **hcd2, **temp;

	if (pcv->subwinPtr != NULL) {
		/* サブウィンドウが存在する場合 */
		/* コントロールの廃棄 */
		CMKill(&pcv->subwinPtr->win);
		/* サブウィンドウの廃棄 */
		WSDispose(pcv->subwinPtr);
		/* サブウィンドウ用のメモリを廃棄する */
	}
	if (pcv->subRgnHdl != NULL)
		GMDisposeRgn(pcv->subRgnHdl); /* リージョンハンドルを解放する */

	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL) {
		/* データ登録用のハンドルの廃棄を行う */
		hcd = pcv->data;
		while (hcd != NULL) {
			/* 図形の種類が多角形のとき*/
			hcd2 = hcd;
			if ((*hcd2)->id == 5 && (*hcd2)->ext.rgn.hdl != NULL)
				/* リージョンハンドルを解放する */
				GMDisposeRgn((*hcd2)->ext.rgn.hdl);
			temp = (*hcd2)->next;
			MMHdlDispose(hcd); /* データ登録用ハンドルを解放する */
			hcd = temp;
		}
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	checkDClick():	入力がダブルクリックかどうかのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  ダブルクリック
 *				= FALSE: ダブルクリックではない
 *	注釈:	入力がダブルクリックかどうかをチェックする。
 */
BOOLEAN checkDClick(ComVal *pcv)
{
	long dtk;
	Point pt;

	/* 多角形の入力点が３点以上あるか？*/
	if (pcv->rgnCnt != 0) {
		/* 前回の入力座標をptに取得する */
		pt.p.x = (short) pcv->rgnDPoint[pcv->rgnCnt - 1].x;
		pt.p.y = (short) pcv->rgnDPoint[pcv->rgnCnt - 1].y;
		/* 前回の入力座標位置と入力座標が同じとき */
		if (pt.x_y == pcv->downPos.x_y) {
			/* ダブルクリックの基準時間を取得する */
			dtk = EMDClickGet();

			/* ダブルクリックの範囲内である */
			if (pcv->event.ts.when <= pcv->clickTime + dtk)
				return TRUE;
		}
	}

	return FALSE;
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
		partCode = CMFind(EMMSLoc(), &pcv->subwinPtr->win, &ctrlHdl);
	} while (EMLStill());		/* 左ボタンが離されたら終わり */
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
