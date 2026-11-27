/******************************************************************************
 *	sdsubwin.c:	サブウィンドウの処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "sdraw.h"		/* このプログラム固有のヘッダファイル	*/
#include "sdbmp.h"

/******************************************************************************
 *	createSubwin():		サブウィンドウの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createSubwin(ComVal *pcv)
{
	Rect rc;

	/* サブウィンドウ用のリージョンハンドルの取得 */
	pcv->subRgnHdl = GMNewRgn();
	if (pcv->subRgnHdl == NULL)
		return FALSE;
	/* ウィンドウリージョンの設定 */
	rc = wsSize;
	GMRectRgn(pcv->subRgnHdl, &rc);
	rc.d.top = rc.d.bottom - 1;
	rc.d.right = 4;
	GMXorRectRgn(pcv->subRgnHdl, pcv->subRgnHdl, &rc);
	rc.d.left = wsSize.d.right - 1;
	rc.d.top = 0;
	rc.d.right = wsSize.d.right;
	rc.d.bottom = 4;
	GMXorRectRgn(pcv->subRgnHdl, pcv->subRgnHdl, &rc);
	GMSlideRgn(pcv->subRgnHdl, TSGetWindowPos());

	/* サブウィンドウの作成 */
	pcv->subwinPtr = WSOpen(NULL, pcv->subRgnHdl, 16);
	if (pcv->subwinPtr == NULL) {
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	/* サブウィンドウ構造体の中のウィンドウ構造体のtaskIDの上位ワードに */
	/* サブウィンドウの通し番号を入れる */
	pcv->subwinPtr->win.taskID = LONGWORD(1, TSGetID());

	/* 数値調整ボタンを作成する */
	if (!createSubControl(pcv))
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	GMSetGraph(&pcv->subwinPtr->win.graph);
	GMForeColor(G_BLACK);
	GMBackColor(G_LGRAY);

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createSubControl():	サブウィンドウ内のコントロールの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createSubControl(ComVal *pcv)
{
	static Rect rcSubCtl = {	/* コントロールの位置大きさ	*/
		90, WS_INSIDE_Y + 4, 90 + ADJBTN_H + 6 * 3 + 4, WS_INSIDE_Y + 4 + ADJBTN_V
	};

	/* コントロールのタイトルを設定する */
	sprintf((char *) pcv->adjBtnTtl, "\x03%3d", pcv->penSize.p.x);
	pcv->adjBtnHdl = CMOpen(&pcv->subwinPtr->win, &rcSubCtl, pcv->adjBtnTtl,
		TRUE, (int) pcv->penSize.p.x, 1, 50, CI_ADJBTN << 4, 0);
	if (pcv->adjBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	return TRUE;
}

/******************************************************************************
 *	msLDownSubwin(): サブウィンドウのマウスレフトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:
 *	サブウィンドウ上でマウスの左ボタンが押された場合の処理を行う。
 *	この処理でクローズボタンによる消去、サブウィンドウの移動が可能となります。
 */
void msLDownSubwin(ComVal *pcv)
{
	int partCode;			/* コントロールのパートコード	*/
	Point pt, pt2, npt, dpt;
	Rect rc;
	Control **ctrlHdl;		/* コントロールハンドル		*/

	static Rect wsclose = {		/* サブウィンドウのクローズボタン */
		CLOSE_X, CLOSE_Y, CLOSE_X + WS_CLOSE_W, CLOSE_Y + WS_CLOSE_W
	};
	static Rect wstsize = {		/* サブウィンドウのタイトルバー */
		0, 0, SUBWIN_H, WS_INSIDE_Y
	};

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);

	/* 入力座標をローカル座標系に変換する */
	pt.x_y = GMGlobalToLocal(pcv->event.ev.where.x_y);
	/* クローズボタンが押された場合サブウィンドウを消去 */
	if (GMPtInRect(&wsclose, pt.x_y)) {
		/* クローズボタンのチェック処理 */
		if (checkPctBtn(pcv, &wsclose, pt.x_y, 1)) {
			/* サブウィンドウを非表示にする */
			WSDelist(pcv->subwinPtr);
			pcv->subActiveFlag = FALSE;
		}
	/* 押された場所がタイトルバー内のとき-->移動のための処理を行う */
	} else if (GMPtInRect(&wstsize, pt.x_y)) {
		/* サブウィンドウの左上座標からマウスの現在位置までの距離を算出 */
		pt2.p.x = pcv->event.ev.where.p.x - (*pcv->subRgnHdl)->bounds.d.left;
		pt2.p.y = pcv->event.ev.where.p.y - (*pcv->subRgnHdl)->bounds.d.top;
		/* 現在のサブウィンドウのレクタングルをrcに代入する */
		rc = wsSize;
		/* 点線でラバーバンドを描画する */
		GMInvertRect(&rc, WS_RUBBERBAND);

		/* ボタンが押されままになっていれば、点線のラバーバンドを
		   移動して描画する */
		while (EMLStill()) {
			/* マウスの現在位置を取得する */
			npt.x_y = EMMSLoc();
			/* マウスが移動した場合のみラバーバンドの移動を行う */
			if (npt.x_y != pt.x_y) {
				/* 表示されているラバーバンドを消去する */
				GMInvertRect(&rc, WS_RUBBERBAND);
				/* 移動した先のレクタングルを算出する */
				dpt.p.x = npt.p.x - pt.p.x;
				dpt.p.y = npt.p.y - pt.p.y;
				GMSlideRect(&rc, dpt.x_y);
				/* 移動先にラバーバンドを表示する */
				GMInvertRect(&rc, WS_RUBBERBAND);
			}
			/* ptの値をnptに置き換える */
			pt = npt;
		}
		/* 離されたとき、点線を消去する */
		GMInvertRect(&rc, WS_RUBBERBAND);
		/* サブウィンドウの左上座標を求める */
		pt.p.x -= pt2.p.x;
		pt.p.y -= pt2.p.y;
		/* 新しいリージョンのセット */
		GMSlideRgn(pcv->subRgnHdl, pt.x_y);
		/* コントロールの廃棄 */
		CMKill(&pcv->subwinPtr->win);
		/* 移動前のサブウィンドウを一度クローズする */
		WSDispose(pcv->subwinPtr);
		/* 移動後の位置にサブウィンドウを再オープンする */
		pcv->subwinPtr = WSOpen(NULL, pcv->subRgnHdl, 16);
		if (pcv->subwinPtr == NULL) {
			pcv->errorCode = 5; /* 作成できなかった		*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			return;
		}
		/* サブウィンドウ構造体の中のウィンドウ構造体のtaskIDの
		   上位ワードにサブウィンドウの通し番号を入れる */
		pcv->subwinPtr->win.taskID = LONGWORD(1, TSGetID());

		/* 数値調整ボタンを作成する */
		if (!createSubControl(pcv)) {
			pcv->errorCode = 3; /* 作成できなかった		*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			return;
		}
		GMSetGraph(&pcv->subwinPtr->win.graph);
		GMForeColor(G_BLACK);
		GMBackColor(G_LGRAY);
	/* タイトルバー以外の場所のとき */
	} else {
		partCode = CMFind(pt.x_y, &pcv->subwinPtr->win, &ctrlHdl);
		/* 数値調整ボタンで、ハンドルが一致したら */
		if ((partCode == C_INDEC || partCode == C_ININC)
		 && ctrlHdl == pcv->adjBtnHdl) {
			/* 数値調整ボタンのリピート処理を行う */
			repeatAdjBtn(pcv, partCode);
			/* ペン幅をワークに設定する */
			pcv->penSize.p.x = CMValueGet(pcv->adjBtnHdl);
			pcv->penSize.p.y = pcv->penSize.p.x;
		/* コントロール以外の場所のとき */
		} else if (GMPtInRect(&rcSubMenu, pt.x_y))
			/* メニューのどこがクリックされたかを判断する */
			checkMenu(pcv, pt.x_y);
	}
}

/******************************************************************************
 *	checkPctBtn():	ピクチャーボタンのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	ピクチャーボタンのレクタングルへのポインタ
 *		LPoint lpt	ポインタ座標(ローカル座標系）
 *	戻り値:	BOOLEAN		= TRUE:  ボタンが押された
 *				= FALSE: ボタンは押されてない
 */
BOOLEAN checkPctBtn(ComVal *pcv, Rect *prc, LPoint lpt, int mode)
{
	BOOLEAN ret = TRUE;

	if (!GMPtInRect(prc, lpt))
		return FALSE;

	if (mode == 1)
		revFillRect(prc);
	else
		revFrameRect(prc);
	/* マウスボタンが離されるまでループ */
	while (EMLStill()) {
		lpt = EMMSLoc();
		if (GMPtInRect(prc, lpt)) {
			/* ボタン内にカーソルが移動 */
			if (!ret) {
			/* ボタンが押されてなければフレームを反転 */
				if (mode == 1)
					revFillRect(prc);
				else
					revFrameRect(prc);
				ret = TRUE;
			}
		} else {
			/* ボタン外にカーソルが移動 */
			if (ret) {
			/* ボタンが押されていたならフレームを反転 */
				if (mode == 1)
					revFillRect(prc);
				else
					revFrameRect(prc);
				ret = FALSE;
			}
		}
	}
	/* マウスボタンが離された場合の処理 */
	if (ret) {
		/* ボタンが押されていればフレームを戻す */
		if (mode == 1)
			revFillRect(prc);
		else
			revFrameRect(prc);
	}
	/* ボタンが離された場所をチェック */
	if (!GMPtInRect(prc, lpt))
		return FALSE;

	return ret;
}

/******************************************************************************
 *	revFillRect():	レクタングル全体の反転
 ******************************************************************************
 *	引数:	Rect *prc	反転するレクタングルへのポインタ
 */
void revFillRect(Rect *prc)
{
	int lastAP, lastFC, lastPM;

	/* アクセスページを０と１ページにする */
	lastAP = GMAPage(G_PAGE0 | G_PAGE1);
	lastPM = GMPenMode(G_XOR);	/* ペンモードをXORにする	*/
	lastFC = GMForeColor(G_BLACK);

	GMFillRect(prc);

	GMForeColor(lastFC);
	GMPenMode(lastPM);
	GMAPage(lastAP);
}

/******************************************************************************
 *	revFrameRect():	レクタングルのフレームを反転
 ******************************************************************************
 *	引数:	Rect *prc	反転するレクタングルへのポインタ
 */
void revFrameRect(Rect *prc)
{
	int lastAP, lastFC, lastPM;

	/* アクセスページを０と１ページにする */
	lastAP = GMAPage(G_PAGE0 | G_PAGE1);
	lastPM = GMPenMode(G_XOR);	/* ペンモードをXORにする	*/
	lastFC = GMForeColor(G_BLACK);

	GMFrameRect(prc);

	GMForeColor(lastFC);
	GMPenMode(lastPM);
	GMAPage(lastAP);
}

/******************************************************************************
 *	drawSubwin():	サブウィンドウの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawSubwin(ComVal *pcv)
{
	int lastFC, lastBC;
	Rect tr;

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);

	GMAPage(G_ALLPAGE);		/* アクセスページを全ページにする */
	/* フォアグラウンドカラーをライトグレーに設定してサブウィンドウ全体を
	   塗りつぶす */
	lastFC = GMForeColor(G_LGRAY);
	lastBC = GMBackColor(G_LGRAY);
	/* サブウィンドウを塗りつぶす */
	GMFillRect(&wsSize);

	/* サブウィンドウの外枠を黒で描画する */
	GMForeColor(G_BLACK);
	tr = wsSize;
	tr.d.right -= 1;
	tr.d.bottom -= 1;
	GMFrameRect(&wsSize);
	GMFrameRect(&tr);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	drawSubTitleBar(pcv);		/* タイトルバーを描画する	*/

	/* カラー、モード等をセーブしてあったものに戻す */
	GMForeColor(G_BLACK);
	GMBackColor(lastBC);

	/* メニュー用のレクタングル表示 */
	drawMenu(pcv);
	GMShadowStrZ("線の太さ", LONGWORD(34, WS_INSIDE_Y + 8));

	/* コントロールを表示する */
	CMDraw(&pcv->subwinPtr->win);
}

/******************************************************************************
 *	drawSubTitleBar():	サブウィンドウのタイトルバーの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawSubTitleBar(ComVal *pcv)
{
	int i;

	/* サブウィンドウのタイトルバーの描画情報 */
	static struct {
		int color;
		Rect rc;
	} wsTitle[7] = {
		{ G_DGRAY, {		1,  1, SUBWIN_H - 2, 17 }},
		{ G_WHITE, {		1,  1,		  3, 16 }},
		{ G_WHITE, {		3,  1, SUBWIN_H - 2,  3 }},
		{ G_DGRAY, {		2, 15, SUBWIN_H - 2, 18 }},
		{ G_BLACK, { SUBWIN_H - 3,  2, SUBWIN_H - 1, 17 }},
		{ G_BLACK, {		1, 16, SUBWIN_H - 3, 17 }},
		{ G_BLACK, {		3, 15, SUBWIN_H - 3, 16 }}
	};
	/* サブウィンドウ用クローズボタンのレクタングルイメージ */
	static unsigned short wsClose[4 + 10 * 2] = {
		0, 0, WS_CLOSE_W, WS_CLOSE_W, /* バウンドレクタングル	*/
		/* ビットイメージ（１ページ目）*/
		0x0040, 0x7fc0, 0x7fc0, 0x7ec0, 0x7dc0, 0x7fc0, 0x77c0, 0x6fc0,
		0x7fc0, 0xffc0,
		/* ビットイメージ（２ページ目）*/
		     0, 0x0040, 0x2140, 0x1240, 0x0c40, 0x0c40, 0x1240, 0x2140,
		0x0040, 0x7fc0
	};

	/* サブウィンドウのタイトルバーを描画する */
	for (i = 0; i < 7; i++) {
		GMForeColor(wsTitle[i].color);
		GMFillRect(&wsTitle[i].rc);
	}
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒に戻す */

	/* クローズボタンを描画する */
	GMPutRImg((RectImg *) wsClose, LONGWORD(CLOSE_X, CLOSE_Y));
}

/******************************************************************************
 *	drawMenu():	メニュー用のレクタングル表示
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawMenu(ComVal *pcv)
{
	int no;
	/* フォアグラウンドカラーを黒にする */
	GMForeColor(G_BLACK);

	for (no = 1; no <= 9; no++)
		drawPctBtn(pcv, no);
}

/******************************************************************************
 *	calcPctBtn():	サブウィンドウのピクチャーボタンの位置を算出
 ******************************************************************************
 *	引数:	int no		表示するボタン番号(1～11)
 *		Rect *prc	表示位置のレクタングルを格納するポインタ
 */
void calcPctBtn(int no, Rect *prc)
{
	Point pt;

	static Rect pbsize = { 0, 0, SW_MENUH, SW_MENUV };

	*prc = pbsize;
	pt.x_y = rcSubMenu.l.l_t;
	if (no >= 6) {
		no -= 5;
		pt.p.y += SW_MENUV;
	}
	pt.p.x += (no - 1) * SW_MENUH;
	GMSlideRect(prc, pt.x_y);
}

/******************************************************************************
 *	drawPctBtn():	サブウィンドウに指定メニューを表示
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		表示するピクチャーボタン番号
 */
void drawPctBtn(ComVal *pcv, int num)
{
	int lastAP;
	Rect rc;

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);

	/* アクセスページを０と１ページにする */
	lastAP = GMAPage(G_PAGE0 | G_PAGE1);
	calcPctBtn(num, &rc);

	/* ビットマップイメージを描画する */
	GMPutRImg((RectImg *) wsPctBtn[num - 1], rc.l.l_t);
	setPctBtn(pcv, num);
	GMAPage(lastAP);
}

/******************************************************************************
 *	setPctBtn():	ピクチャーボタンの選択状態を再設定する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		選択されたピクチャーボタンの番号
 */
void setPctBtn(ComVal *pcv, int num)
{
	Rect rc;

	switch (num) {
	case 1:				/* 直線			*/
	case 2:				/* 長方形		*/
	case 3:				/* 楕円			*/
	case 4:				/* 面取り長方形		*/
	case 5:				/* 多角形		*/
	case 8:				/* 選択			*/
		if (num == pcv->drawType) {
		/* 選択されている */
			calcPctBtn(num, &rc);
			revFrameRect(&rc);
		}
		break;
	case 6:				/* 枠表示		*/
	case 7:				/* 塗りつぶし		*/
		if (num == pcv->drawMode + 6) {
		/* 選択されている */
			calcPctBtn(num, &rc);
			revFrameRect(&rc);
		}
		break;
	}
}

/******************************************************************************
 *	checkMenu():	どのメニューが選択されたか判断する処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	クリック位置（ローカル座標系）
 */
void checkMenu(ComVal *pcv, LPoint lpt)
{
	int i;
	Rect rc;

	for (i = 1; i <= 9; i++) {
		calcPctBtn(i, &rc);
		/* 入力座標がrcの中かどうかをチェックする */
		if (GMPtInRect(&rc, lpt)) {
			/* drawTypeおよびdrawModeの設定を行う */
			setDrawType(pcv, i);
			break;
		}
	}
}

/******************************************************************************
 *	setDrawType():	指定メニューからグローバル変数を設定
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		選択されたピクチャーボタンの番号
 *	注釈:	指定されたメニューの位置からdrawTypeおよびdrawModeの設定を行う。
 */
void setDrawType(ComVal *pcv, int num)
{
	int mode;
	LPoint lpt;
	Rect rc;

	GMSetGraph(&pcv->subwinPtr->win.graph);

	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
	switch (num) {
	case 1:				/* 直線			*/
	case 2:				/* 長方形		*/
	case 3:				/* 楕円			*/
	case 4:				/* 面取り長方形		*/
	case 5:				/* 多角形		*/
		/* 現在設定されている値と異なるときは再設定を行う */
		if (pcv->drawType != num) {
			/* 以前選択されていたピクチャーボタンを解除する */
			calcPctBtn(pcv->drawType, &rc);
			revFrameRect(&rc);
			pcv->drawType = num;
			/* 新たにピクチャーボタンを選択状態にする */
			calcPctBtn(pcv->drawType, &rc);
			revFrameRect(&rc);
		}
		break;
	case 6:				/* 枠表示		*/
	case 7:				/* 塗りつぶし		*/
		mode = num - 6;
		/* 現在設定されている値と異なるときは再設定を行う */
		if (pcv->drawMode != mode) {
			/* 以前選択されていたピクチャーボタンを解除する */
			calcPctBtn(pcv->drawMode + 6, &rc);
			revFrameRect(&rc);
			pcv->drawMode = mode;
			/* 新たにボタンを選択状態に */
			calcPctBtn(pcv->drawMode + 6, &rc);
			revFrameRect(&rc);
		}
		break;
	case 8:				/* 選択			*/
		/* 現在設定されている値と異なるときは再設定を行う */
		if (pcv->drawType != num) {
			/* 以前選択されていたピクチャーボタンを解除する */
			calcPctBtn(pcv->drawType, &rc);
			revFrameRect(&rc);
			pcv->drawType = num;
			/* 新たにピクチャーボタンを選択状態に */
			calcPctBtn(pcv->drawType, &rc);
			revFrameRect(&rc);
			/* モードを選択に設定する */
			pcv->selMode = -1;
		}
		break;
	case 9:				/* 削除			*/
		/* マウスが離されるまでピクチャーボタンを選択表示する */
		calcPctBtn(num, &rc);
		if (checkPctBtn(pcv, &rc, lpt, 0))
			/* 図形の削除処理を行う */
			deleteData(pcv);
		break;
	}
}
