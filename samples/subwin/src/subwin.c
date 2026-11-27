/******************************************************************************
 *	subwin.c:	サブウィンドウの処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "subwin.h"		/* このプログラム固有のヘッダファイル	*/

static Rect wsSize = { 0, 0, SUBWIN_H, SUBWIN_V }; /* サブウィンドウサイズ */

/******************************************************************************
 *	createSubwin():	サブウィンドウの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createSubwin(ComVal *pcv)
{
	Rect rc;

	pcv->subRgnHdl = GMNewRgn();	/* リージョンハンドルを確保する	*/
	if (pcv->subRgnHdl == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* サブウィンドウの外枠（リージョン）を設定する */
	rc = wsSize;
	rc.d.right--;
	rc.d.bottom--;
	GMRectRgn(pcv->subRgnHdl, &rc);
	rc.d.left += 4;
	rc.d.top += 4;
	rc.d.right++;
	rc.d.bottom++;
	GMOrRectRgn(pcv->subRgnHdl, pcv->subRgnHdl, &rc);
	GMSlideRgn(pcv->subRgnHdl, TSGetWindowPos());

	return openSubwin(pcv);		/* サブウィンドウがオープンできたか？ */
}

/******************************************************************************
 *	openSubwin():	サブウィンドウのオープン
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  オープン成功
 *				= FALSE: オープン失敗
 */
BOOLEAN openSubwin(ComVal *pcv)
{
	pcv->subwinPtr = WSOpen(	/* サブウィンドウをオープンする	*/
		NULL,			/* サブウィンドウポインタを確保する */
		pcv->subRgnHdl,		/* リージョンハンドル		*/
		32);			/* プライオリティ値（通常は32以上）*/
	if (pcv->subwinPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* バックグラウンドカラーをライトグレーにする */
	GMBackColor(G_LGRAY);
	/* タスクＩＤの上位ワードにサブウィンドウの通し番号を入れる(０以外) */
	pcv->subwinPtr->win.taskID = LONGWORD(1, TSGetID());
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	closeSubwin():	サブウィンドウのクローズ
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void closeSubwin(ComVal *pcv)
{
	WSDispose(pcv->subwinPtr);	/* サブウィンドウをクローズする	*/
}

/******************************************************************************
 *	msLDownSubwin(): サブウィンドウのマウスレフトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	int		サブウィンドウのパートコード
 *	注釈:
 *	サブウィンドウ上でマウスの左ボタンが押された場合の処理を行う。サポート
 *	される処理は、サブウィンドウの移動、クローズボタンの強調表示で、マウス
 *	のボタンが押された、または離された場所のパートコードを取得します。
 */
int msLDownSubwin(ComVal *pcv)
{
	LPoint lpt;

	static Rect rcClose = {		/* サブウィンドウのクローズボタン */
		CLOSE_X, CLOSE_Y, CLOSE_X + WS_CLOSE_W, CLOSE_Y + WS_CLOSE_W
	};
	static Rect wsInside = {	/* サブウィンドウの内側		*/
		WS_INSIDE_X, WS_INSIDE_Y, SUBWIN_H - 2, SUBWIN_V - 2
	};

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);

	/* イベント発生時のポインタ座標をローカル座標系に変換する */
	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
	if (GMPtInRect(&rcClose, lpt)) { /* クローズボタンが押されたか？ */
		if (checkPctBtn(pcv, &rcClose, lpt)) {
			WSDelist(pcv->subwinPtr); /* サブウィンドウを消去する */
			pcv->subActiveFlag = FALSE;
			return WS_INCLOSE;
		}
	} else if (GMPtInRect(&wsInside, lpt)) { /* サブウィンドウの内側か？ */
		return WS_ININSIDE;

	/* サブウィンドウのドラッグリージョン（内側でない）*/
	} else {
		dragSubwin(pcv, lpt);	/* サブウィンドウをドラッグする	*/
		return WS_INDRAG;
	}

	return 0;
}

/******************************************************************************
 *	dragSubwin():	サブウィンドウのドラッグ（移動）処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	ポインタ座標(ローカル座標系）
 */
void dragSubwin(ComVal *pcv, LPoint lpt)
{
	Point pt, pt2, npt, dpt;
	Rect rc;

	rc = wsSize;
	GMInvertRect(			/* ラバーバンドを描画する	*/
		&rc,			/* 表示するレクタングル		*/
		WS_RUBBERBAND);		/* サブウィンドウのラバーバンド	*/

	pt.x_y = lpt;
	/* サブウィンドウの左上座標からマウスの現在位置までの距離を計算する */
	pt2.p.x = pcv->event.ev.where.p.x - (*pcv->subRgnHdl)->bounds.d.left;
	pt2.p.y = pcv->event.ev.where.p.y - (*pcv->subRgnHdl)->bounds.d.top;
	/* マウスの左ボタンが押されたままなら、ラバーバンドを移動する */
	do {
		npt.x_y = EMMSLoc();	/* マウスの現在位置を取得する	*/
		if (npt.x_y != pt.x_y) { /* マウスが移動したか？	*/
			/* ラバーバンドを消去する */
			GMInvertRect(&rc, WS_RUBBERBAND);
			/* 移動後のレクタングルを設定する */
			dpt.p.x = npt.p.x - pt.p.x;
			dpt.p.y = npt.p.y - pt.p.y;
			GMSlideRect(&rc, dpt.x_y);
			/* ラバーバンドを描画する */
			GMInvertRect(&rc, WS_RUBBERBAND);
		}
		pt = npt;
	} while (EMLStill());		/* 左ボタンが離されたら終わり */
	GMInvertRect(&rc, WS_RUBBERBAND); /* ラバーバンドを消去する	*/

	/* 左ボタンが離された位置がドラッグ開始位置と同じか？ */
	if (pt.x_y == lpt)
		return;			/* 同じ場合はこのまま		*/

	/* 移動後のサブウィンドウの外枠（リージョン）を設定する */
	pt.p.x -= pt2.p.x;
	pt.p.y -= pt2.p.y;
	GMSlideRgn(pcv->subRgnHdl, pt.x_y);

	/* サブウィンドウの移動は、サブウィンドウを一度クローズして
	   新しいリージョンで再度オープンする */
	closeSubwin(pcv);		/* サブウィンドウをクローズする	*/
	if (!openSubwin(pcv)) {		/* サブウィンドウをオープンする	*/
		/* サブウィンドウがオープンできなかったので、ドラッグは失敗 */
		pcv->subActiveFlag = FALSE;
		pcv->errorCode = 5;
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
	}
}

/******************************************************************************
 *	drawSubwin():	サブウィンドウの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawSubwin(ComVal *pcv)
{
	int lastAP, lastPM;
	Rect rc;

	/* サブウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr->win.graph);

	rc = wsSize;
	/* サブウィンドウを描画する場合は、まず全体（全ページ）をクリアする */
	lastAP = GMAPage(G_ALLPAGE);	/* アクセスページを全ページにする */
	/* ペンモードをバックグラウンドカラーにする */
	lastPM = GMPenMode(G_BACK << 8 | G_PSET);
	GMFillRect(&rc);		/* サブウィンドウ内をクリアする	*/
	GMPenMode(lastPM);		/* ペンモードを元に戻す		*/
	GMAPage(lastAP);		/* アクセスページを元に戻す	*/

	GMFrameRect(&rc);		/* サブウィンドウの外枠を描画する */
	rc.d.right--;
	rc.d.bottom--;
	GMFrameRect(&rc);

	drawSubTitleBar(pcv);		/* タイトルバーを描画する	*/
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
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを元に戻す */

	/* クローズボタンを描画する */
	GMPutRImg((RectImg *) wsClose, LONGWORD(CLOSE_X, CLOSE_Y));
}

/******************************************************************************
 *	checkPctBtn():	ピクチャーボタンのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	ピクチャーボタンのレクタングルへのポインタ
 *		LPoint lpt	ポインタ座標(ローカル座標系）
 *	戻り値:	BOOLEAN overFlag = TRUE:  ピクチャーボタンの上で離された
 *				 = FALSE: ピクチャーボタンの外で離された
 */
BOOLEAN checkPctBtn(ComVal *pcv, Rect *prc, LPoint lpt)
{
	BOOLEAN now, overFlag = TRUE;

	revFillRect(prc);		/* ピクチャーボタンを反転する	*/
	/* マウスの左ボタンが離されるまでループする */
	do {
		now = GMPtInRect(prc, EMMSLoc());
		if (now != overFlag) {
			/* マウスの位置がピクチャーボタン上から変化したら、
			   ピクチャーボタンを反転する */
			revFillRect(prc);
			overFlag = now;
		}
	} while (EMLStill());		/* 左ボタンが離されたら終わり	*/

	return overFlag;
}

/******************************************************************************
 *	revFillRect():	レクタングルの全面反転
 ******************************************************************************
 *	引数:	Rect *prc	反転するレクタングルへのポインタ
 */
void revFillRect(Rect *prc)
{
	int lastPM;

	lastPM = GMPenMode(G_XOR);	/* ペンモードをXORに設定する	*/
	GMFillRect(prc);
	GMPenMode(lastPM);		/* ペンモードを元に戻す		*/
}
