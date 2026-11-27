/******************************************************************************
 *	spmain.c:	簡易ペイント
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	処理を行ってるイベントは、アイドルイベント、マウスレフトダウンイベント、
 *	マウスレフトアップイベント、マウスライトダウンイベント、キーダウンイベ
 *	ント、アップデートイベント、アクティベートイベント、システムイベントで
 *	す。
 *
 *	要点を大きく分けると以下の５つの点に分けることができます。
 *	（１）図形の描画
 *	（２）図形描画のためのデータの取得
 *	（３）ラバーバンド表示
 *	（４）アップデートイベントへの対応
 *	（５）ポップアップメニューによる処理図形の選択
 *
 *	それぞれについて説明します。
 *	（１）図形の描画
 *	ウィンドウへの描画は常にグラフを経由して行われるため、GMSetGraphで必ず
 *	自分のグラフに設定してから描画を行う必要があります。
 *	これは、必ず守ってください。
 *	設定しないときちんと描画が行われません。
 *	このプログラムで処理している図形は、直線、長方形、楕円、面取り長方形、
 *	多角形の５種類ですが、これはすべてＳＸコールに用意されている関数で簡単
 *	に描画することが可能です。
 *	直線は、GMMoveでペン位置を移動してからGMLineで任意の位置まで直線を引く
 *	ことができます。
 *	長方形はGMFrameRect、楕円はGMFrameOval、面取り長方形はGMFrameRRectでレ
 *	クタングルデータを指定することにより描画をおこなうことができます。
 *	多角形については、データが確定されるまでは直線で入力された点を結んで仮
 *	表示とし、確定後はリージョンを定義してからGMFraneRgnで描画を行っていま
 *	す。
 *	リージョン定義の手順としては、まずGMOpenRgnをコールしてリージョンの定
 *	義を開始することを宣言します。
 *	その後、入力された最初の点までGMMoveでペンを移動させ、入力されている点
 *	を順にGMLineで結び、最後の点と最初の点を結んだあと、GMCloseRgnをコール
 *	してリージョンの定義が終了したことを宣言します。
 *	このリージョンハンドルは後述のComDataに格納しておきます。
 *	このハンドルを利用して、以降何度でもGMFrameRgnで同じ多角形を描画するこ
 *	とが可能となります。
 *
 *	（２）図形描画のためのデータの取得
 *	多角形以外の図形については、マウスの左ボタンが押された位置と、離された
 *	位置の２点で描画を行います。
 *	マウスレフトダウンおよびマウスレフトアップのイベント発生時のイベントレ
 *	コードのwhom2を参照することによってマウスの位置を知ることができます。
 *	但し、この座標はグローバル座標系です。
 *	描画はローカル座標系で行うため、GMGlobalToLocalをコールして座標を変換
 *	する必要があります。
 *	このようにして取得した座標を、左上座標をボタンダウンの座標、右下座標を
 *	ボタンダウンの座標としてレクタングルデータとして設定していますが、この
 *	データがヌルレクタングルとなるとＳＸコールでは描画されないため、ライン
 *	のとき以外はcheckRectPos()によってRectデータを調節しています。
 *	多角形のときは、左ボタンが押された位置を結び、ダブルクリックされたとこ
 *	ろで図形として確定しているため、ダウンのときのデータを上記の方法で取得
 *	し格納しておきます。
 *	アップのときはダブルクリック判断のためにイベントレコードのwhenを参照し
 *	て発生時間のみをセーブしておきます。
 *	ダブルクリックの判断はマウスレフトダウンが発生した位置が、前回の入力位
 *	置と同じならば、このイベントの発生時間と直前のマウスレフトダウンの発生
 *	時間の間隔を求め、ダブルクリックの標準時間以下の場合をダブルクリックと
 *	見なします。
 *
 *	（３）ラバーバンド表示
 *	図形確定まで選択されている図形のラバーバンド表示を行います。
 *	この処理はアイドルイベントでEMLStillをコールし左ボタンが押され続けてる
 *	間は、EMGetでアイドルイベント発生時のマウス位置を取得し、すでに取得さ
 *	れているマウスレフトダウン時の位置とで、選択されている図形の描画を行い
 *	ます。
 *	多角形が選択されているときは、直前に入力された点とを直線で結びラバーバ
 *	ンド表示とします。
 *	このとき、すでに描画されている図形を消してしまわないように、GMPenMode
 *	でペンモードをXORに設定しています。
 *
 *	（４）アップデートイベントへの対応
 *	アップデートイベント発生以前に入力された全部の図形を描画できるようにし
 *	ておく必要があります。
 *	このため入力された図形の描画に必要なデータを保存しておきます。
 *	ここでは、ComDataという構造体を用意し、図形が確定される毎にその図形に
 *	必要な分だけのメモリをMMChHdlNewをコールして確保しデータを設定するよう
 *	にしました。
 *	参照の方法は、ComValデータに最後に入力された図形データのハンドルを格納
 *	する変数を追加し、更に各データにも、１つ前に入力されたデータのハンドル
 *	を格納できるようにしておいて、これをたどることによって入力された全部の
 *	データを参照できるようにしてみました。
 *	１番最初のデータのこの位置にはNULLを設定し、これ以上はデータがないとい
 *	うことを示すようにしました。
 *	上記のようにして保存されたデータを元に図形を描画していきます。
 *	（１）で述べたように、多角形をリージョンとして登録し、そのハンドルを保
 *	存しておけば、ここでGMFrameRgnを１度呼ぶだけで、多角形の描画を行うこと
 *	が可能となります。
 *
 *	（５）ポップアップメニューによる処理図形の選択
 *	ポップアップメニューの処理はマウスライトダウンイベントで行います。
 *	MNSelectをコールしてメニューのどこが選択されたかを判断し、処理図形フラ
 *	グの変更を行うことにより処理図形の選択を行っています。
 *	このとき選択されている図形のメニューにチェックマークも移動させます。
 *	ここでは、メニューアイテムリストを直接操作しています。
 *
 *	使用方法:
 *	マウスの左ボタンによって選択中の図形の描画を行います。
 *	描画可能な図形は、直線、長方形、楕円、面取り長方形、多角形の５種類です。
 *	マウスライトダウンでポップアップメニューが開き、図形の選択を行うことが
 *	できます。
 *	メニューの選択されている図形には、チェックマークがついています。
 *	デフォルトの図形は直線です。
 *	リージョン以外の図形は、マウスの左ボタンが離された時点で図形を確定しま
 *	す。
 *	多角形については、左ボタンの押された位置を結んで１つの図形としています。
 *	ダブルクリックで図形の確定となります。
 *	また、多角形の入力可能点数は１００点としてあります。
 *	これを越えるとメッセージが表示され、確定と見なされます。
 */
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "spaint.h"		/* このプログラム固有のヘッダファイル	*/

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

	pcv->penSize.x_y = LONGWORD(5, 5); /* 描画ペンサイズ		*/
	pcv->drawType = 1;		/* 現在の処理メニュー番号	*/
	pcv->drawMode = 0;		/* 枠(0)表示か塗りつぶし(1)表示か */
	pcv->paletFC = G_WHITE;		/* 現在のフォアグラウンドカラー	*/

	pcv->animFlag = 0;		/* drawGraph処理フラグ		*/
	pcv->radius.x_y = LONGWORD(20, 20); /* ラウンドレクタングルの直径 */
	pcv->rgnCnt = 0;		/* リージョンの座標入力点数	*/
	pcv->dispRbFlag = FALSE;	/* ラバーバンド表示フラグ	*/
	pcv->data = NULL;		/* データ格納領域へのハンドル	*/
	pcv->dataCnt = 0;		/* 格納データの件数		*/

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
	GMBackColor(G_BLACK);		/* バックグラウンドカラーを黒にする */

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
		/* マウスのボタンが押されている間、ウィンドウ上の各種処理を
		   システムに任せて、ボタンが押された、または離された場所の
		   パートコードを取得する */
		partCode = SXCallWindM(pcv->windowPtr, &pcv->event);
		switch (partCode) {
		case W_INCLOSE:		/* クローズボタン		*/
			/* 図形の入力処理中のとき */
			if (pcv->animFlag != 0) {
				DMError(D_CONFIRM, "図形処理中です。\r"
						   "終了できません。");
				break;
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			if (pcv->activeFlag) {
				/* メインウィンドウをカレントグラフにする */
				GMSetGraph(&pcv->windowPtr->graph);

				/* 描画フラグを１に設定 */
				pcv->animFlag = 1;
				/* 入力座標をローカル座標系に変換する */
				lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
				/* 処理図形タイプが多角形のとき */
				if (pcv->drawType == 5) {
					/* downPosに入力座標を設定 */
					pcv->downPos.x_y = lpt;
					if (pcv->rgnCnt == 0) {
						pcv->rbSize.l.l_t = lpt;
						pcv->rbSize.l.r_b = lpt;
					}
					/* 入力がダブルクリックかどうかをチェックする */
					if (checkDClick(pcv))
						/* ダブルクリックのとき多角形終了 */
						pcv->animFlag = 2;
					/* 多角形の描画を行う */
					drawGraph(pcv);
				/* 多角形以外の図形のときdownPosに入力座標を設定 */
				} else {
					pcv->downPos.x_y = lpt;
					pcv->rbSize.l.l_t = lpt;
					pcv->rbSize.l.r_b = lpt;
				}
			}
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
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		if (pcv->activeFlag) {
			/* pcv->clickTimeを最新の時間に書き換えておく */
			pcv->clickTime = pcv->event.ts.when;
			/* 処理対象図形が多角形ではなく、描画処理中のとき */
			if (pcv->drawType != 5 && pcv->animFlag == 1) {
				/* メインウィンドウをカレントグラフにする */
				GMSetGraph(&pcv->windowPtr->graph);

				/* 入力座標値をグローバルからローカルに変換し、
				   upPos に設定する */
				pcv->upPos.x_y = GMGlobalToLocal(pcv->event.ev.where.x_y);
				/* animFlagを描画に設定 */
				pcv->animFlag = 2;
				/* 描画処理を行う */
				drawGraph(pcv);
			}
		}
	} else if (pcv->animFlag == 1) {
		if (pcv->drawType == 5) {
			if (pcv->rgnCnt != 0)
				/* pcv->clickTimeを最新の時間に書き換えておく */
				pcv->clickTime = pcv->event.ts.when;
		} else {
			/* メインウィンドウをカレントグラフにする */
			GMSetGraph(&pcv->windowPtr->graph);

			/* 入力座標値をグローバルからローカルに変換し、
			   upPos に設定する */
			pcv->upPos.x_y = GMGlobalToLocal(pcv->event.ev.where.x_y);
			/* animFlagを描画に設定 */
			pcv->animFlag = 2;
			/* 描画処理を行う */
			drawGraph(pcv);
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
	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1))
		if (pcv->animFlag == 0)	/* 図形の入力処理でないか？	*/
			selectMenu(pcv); /* メニューの作成と選択処理を行う */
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
		"直線,",
		"長方形,",
		"楕円,",
		"面取り長方形,",
		"多角形"
	};

	/* メニュー定義文字列の作成 */
	str[0] = 0;
	for (i = 0; i < 5; i++) {
		if (i == pcv->drawType - 1)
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
	case 1:				/* 直線				*/
	case 2:				/* 長方形			*/
	case 3:				/* 楕円				*/
	case 4:				/* 面取り長方形			*/
	case 5:				/* 多角形			*/
		pcv->drawType = num;	/* 選択されたアイテム番号を保存する */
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
 *	注釈:	drawTypeによって表示する内容を替える。
 */
void drawGraph(ComVal *pcv)
{
	Rect rc;
	ComData **hcd;

	/* メインウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->windowPtr->graph);

	/* 描画フラグが０ならば現在画面上に登録されている図形の描画を行う */
	if (pcv->animFlag == 0) {
		/* 背景を白で塗りつぶす */
		GMForeColor(G_WHITE);
		GMFillRect(&pcv->windowPtr->graph.rect);

		drawAll(pcv);
		return;
	}

	/* 画面上にラバーバンド表示がある場合は消去する */
	if (pcv->dispRbFlag)
		dispRubberBand(pcv, 1);

	/* ペンサイズの設定 */
	GMPenSize(pcv->penSize.x_y);

	/* フォアグラウンドカラーの設定 */
	switch (pcv->drawType) {
	case 1:
		pcv->paletFC = G_LGRAY;
		break;
	case 2:
		pcv->paletFC = G_YELLOW;
		break;
	case 3:
		pcv->paletFC = G_RED;
		break;
	case 4:
		pcv->paletFC = G_GREEN;
		break;
	case 5:
		pcv->paletFC = G_BLUE;
		break;
	}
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

		/* 図形の描画を行う */
		drawZukei(pcv->drawType, pcv->drawMode, &rc, pcv->radius.x_y);

		/* 描画フラグをクリアする */
		pcv->animFlag = 0;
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
			MMHdlDispose(hcd); /* データ登録ハンドルを解放する */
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
 */
BOOLEAN checkDClick(ComVal *pcv)
{
	long dtk;

	/* 多角形の入力点が３点以上あるか？*/
	if (pcv->rgnCnt != 0) {
		/* 前回の入力座標位置と入力座標が同じとき */
		if (pcv->downPos.x_y == pcv->rgnPoint[pcv->rgnCnt - 1].x_y) {
			/* ダブルクリックの基準時間を取得する */
			dtk = EMDClickGet();

			/* ダブルクリックの範囲内である */
			if (pcv->event.ts.when <= pcv->clickTime + dtk)
				return TRUE;
		}
	}

	return FALSE;
}
