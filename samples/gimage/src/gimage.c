/******************************************************************************
 *	gimage.c:	イメージ編集の処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include "gimage.h"		/* このプログラム固有のヘッダファイル	*/

/******************************************************************************
 *	paintPen():	ペンでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintPen(ComVal *pcv, LPoint lpt)
{
	Point npt, opt, penSize[2];
	Rect rc;

	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォアグラウンドカラーを選択中のパレット番号にする */
	GMForeColor(pcv->paletNo);
	rc.l.l_t = lpt;
	rc.l.r_b = lpt;
	drawFig(pcv, &rc);		/* マウスの押された場所を描画する */
	GMMove(lpt);			/* ペンの座標の初期値を設定する */

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl);

	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;

	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォアグラウンドカラーを選択中のパレット番号にする */
	GMForeColor(pcv->paletNo);
	GMPenMode(G_PSET);		/* ペンモードをPSETにする	*/
	drawFig(pcv, &rc);		/* マウスの押された場所を描画する */
	GMMove(lpt);			/* ペンの座標の初期値を設定する */

	penSize[0] = pcv->penSize;
	penSize[1].x_y = 0;
	npt.x_y = lpt;
	opt.x_y = lpt;
	while (EMLStill()) {
		/* マウスが移動された場合のみ直線を描画する */
		if (opt.x_y != npt.x_y) {
			/* オフスクリーン用グラフをカレントグラフにする */
			GMSetGraph(&pcv->offGraph);
			pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;

			/* ウィンドウの範囲になるよう調節する */
			ajustPoint(&npt, penSize);
			/* オフスクリーンに描画する */
			GMLine(npt.x_y);
			/* メインウィンドウをグラフィックタイプでカレントグラフ
			   にする */
			setGraph(pcv, MAIN, G_GRP);

			/* メインウィンドウに描画する */
			GMLine(npt.x_y);
		}
		opt = npt;
		/* メインウィンドウをカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
	}
	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl);
}

/******************************************************************************
 *	paintRgn():	リージョンでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintRgn(ComVal *pcv, LPoint lpt)
{
	int ct;
	unsigned long ClickTime;
	unsigned long DblClickT;
	Point npt, opt, bpt, wpt;
	Rect rc;
	Event ev;

	struct {
		Point pt[500];		/* ラバーバンドペンサイズ	*/
	} **hRgn;

	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォアグラウンドカラーをパレット番号の15にする */
	GMForeColor(15);
	GMPenMode(G_XOR);		/* ペンモードをXORにする	*/
	DblClickT = EMDClickGet();	/* ダブルクリックの既定値を取得する */
	/* マウスレフトダウンイベント発生時の時間をセットする */
	ClickTime = pcv->event.ts.when;

	/* リージョンの座標データ用ハンドルを確保する */
	hRgn = MMChHdlNew(2048);
	if (hRgn == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* ラバーバンドのための初期のレクタングルを設定する */
	rc.l.l_t = lpt;
	rc.l.r_b = lpt;
	drawFig(pcv, &rc);		/* ラバーバンドを描画する	*/
	ct = 0;
	(*hRgn)->pt[ct++].x_y = lpt;
	opt.x_y = lpt;
	npt.x_y = lpt;
	wpt.x_y = lpt;
	bpt.x_y = lpt;

	while (1) {
		/* イベントキューからすべてのイベントを取り出す。そうしないと、
		   イベントが溜まって途中でマウスレフトダウンイベントが受け取れ
		   なくなる */
		if (EMGet(EM_EVERY, &ev) && ev.what == E_MSLDOWN) {
			/* マウスレフトダウンイベントがあったとき */
			if (ev.when <= ClickTime + DblClickT
			 && (*hRgn)->pt[ct - 1].x_y == npt.x_y && ct >= 3) {
				/* ダブルクリックでかつクリック座標が前回クリッ
				   クされた座標と違っていて３点以上入力されてい
				   たならリージョン座標のセットを終了する */
				drawFig(pcv, &rc); /* 最後の仮表示を消去する */
				break;
			} else {
				/* マウスレフトダウンイベント発生時の時間を
				   設定する */
				ClickTime = ev.when;
				(*hRgn)->pt[ct++] = wpt;
				rc.l.l_t = wpt.x_y;
				bpt = wpt;
				if (ct >= 512) {
					DMError(D_CONFIRM, "これ以上座標は指定できません。\r"
							   "多角形の登録を終了します。");
					break;
				}
				drawFig(pcv, &rc);
			}
			/* 先行するマウスレフトアップイベントを取り除く（これが
			   ないと、途中でマウスダウンイベントが拾えなくなる）*/
			EMLWait();
		}
		/* マウスが移動された場合のみラバ－バンドを描画する */
		if (opt.x_y != npt.x_y) {
			/* 前回のラバーバンドを消して */
			drawFig(pcv, &rc);
			wpt = npt;
			/* ウィンドウ内におさまるように座標を調整する */
			ajustEndPoint(bpt.x_y, &wpt);
			rc.l.r_b = wpt.x_y;
			/* 再度ラバーバンドを描画する */
			drawFig(pcv, &rc);
		}

		opt = npt;
		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
	}

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl);

	/* データよりリージョンを作成しオフスクリーンに描画する */
	if (!makeRgn(pcv, (*hRgn)->pt, ct, &rc)) {
		/* ビッツのメモリをアンロックする */
		GMUnlockBits(pcv->offBitsHdl);
		return;
	}

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv, MAIN, G_GRP);

	/* オフスクリーンからコピーして描画する */
	GMTransImg(&(*pcv->offBitsHdl)->bmap, pcv->windowPtr->graph.bmap, &rc, &rc);

	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl);

	/* リージョンの座標データ用ハンドルを解放する */
	MMHdlDispose(hRgn);
}

/******************************************************************************
 *	makeRgn():	リージョン図形の登録および描画処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Point *ptt	リージョン用の座標テーブルへのポインタ
 *		int ct		リージョン用の座標の個数
 *		Rect *prcrgn	作成されたリージョンを囲むレクタングルへのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  正常終了
 *				= FALSE: 異常終了
 *	注釈:	与えられたデータからリージョン図形の作成および描画を行う。
 */
BOOLEAN makeRgn(ComVal *pcv, Point *ptt, int ct, Rect *prcrgn)
{
	int i, errCode;
	Region **rgnHdl;

	/* リージョンの仮表示の消去を行う */
	/* 表示位置をデータの先頭に設定する */
	GMMove(ptt[0].x_y);
	/* データを元に仮表示を消去する */
	for (i = 1; i < ct; i++)
		GMLine(ptt[i].x_y);

	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;

	/* フォアグラウンドカラーを選択中のパレット番号にする */
	GMForeColor(pcv->paletNo);
	GMBackColor(0);
	/* ペンモードをPSETにする */
	GMPenMode(G_PSET);
	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/

	/* 空のリージョンを作成する */
	rgnHdl = GMNewRgn();
	if (rgnHdl == NULL) {
		/* 待ち状態を示すマウスポインタを元に戻す */
		EMDeCross();
		DMError(D_CONFIRM, "メモリが確保できません。");
		return FALSE;
	}
	/* リージョンの記録開始 */
	GMOpenRgn();
	/* 表示位置をデータの先頭に設定する */
	GMMove(ptt[0].x_y);
	/* リージョン図形の記録を行う */
	for (i = 1; i < ct; i++)
		GMLine(ptt[i].x_y);
	/* 始点データと結ぶ */
	GMLine(ptt[0].x_y);
	/* リージョンの記録終了 */
	errCode = GMCloseRgn(rgnHdl);
	if (errCode < 0) {
		GMDisposeRgn(rgnHdl);	/* リージョンハンドルを解放する	*/
		/* 待ち状態を示すマウスポインタを元に戻す */
		EMDeCross();
		DMError(D_CONFIRM, "メモリが不足しています。\r"
				   "リージョンの記録ができません。");
		return FALSE;
	}
	/* リージョンを囲むレクタングルの座標をcomDataのboundsに設定する */
	*prcrgn = (*rgnHdl)->bounds;

	/* 入力されたリージョンをオフスクリーンに描画する */
	if (pcv->toolKind == 5)
		GMFrameRgn(rgnHdl);
	else
		GMFillRgn(rgnHdl);

	GMDisposeRgn(rgnHdl);		/* リージョンハンドルを解放する	*/
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	return TRUE;
}

/******************************************************************************
 *	paintBrush():	ブラシでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintBrush(ComVal *pcv, LPoint lpt)
{
	Point npt, opt;
	Rect rc;
	Region **rgnHdl;

	/* 使用するリージョンハンドルを取得する */
	rgnHdl = GMNewRgn();
	if (rgnHdl == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl);	/* オフスクリーン用ビッツハンドル */
	GMLockBits(pcv->wkBitsHdl);	/* ワーク用ビッツハンドル	*/

	/* ワーク用グラフをカレントにする */
	GMSetGraph(&pcv->wkGraph);
	/* ビットマップをセットする */
	pcv->wkGraph.bmap = &(*pcv->wkBitsHdl)->bmap;
	/* ワークのビットマップにブラシ／消しゴムのビットイメージを描く */
	GMPutRImg(*pcv->brushImg[(pcv->toolKind == 6) ? 0 : 1], 0);
	/* ビットイメージをリージョンに変換する */
	GMImgToRgn(rgnHdl, &(*pcv->wkBitsHdl)->bmap, &brSize);

	opt.x_y = lpt;
	npt.x_y = lpt;
	/* ブラシでペイントする */
	brushing(pcv, rgnHdl, &opt, &npt, NULL);
	if (pcv->toolKind == 7) {	/* 消しゴムが選択されているか？	*/
		/* 消しゴムのビットマップをXORで描画する */
		rc.d.left = npt.p.x - 8;
		rc.d.top = npt.p.y - 8;
		rc.d.right = npt.p.x + 8;
		rc.d.bottom = npt.p.y + 8;
		drawEraser(pcv, &rc);
	}
	while (EMLStill()) {
		/* マウスが移動された場合のみブラシで描画する */
		if (opt.x_y != npt.x_y)
			/* ブラシでペイントする */
			brushing(pcv, rgnHdl, &opt, &npt, NULL);
		opt = npt;
		/* メインウィンドウをカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
	}
	if (pcv->toolKind == 7) {	/* 消しゴムが選択されているか？	*/
		ajustPoint(&opt, NULL);
		rc.d.left = opt.p.x - 8;
		rc.d.top = opt.p.y - 8;
		rc.d.right = opt.p.x + 8;
		rc.d.bottom = opt.p.y + 8;
		/* 消しゴムのビットイメージをXORで描画する */
		drawEraser(pcv, &rc);
	}

	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl);
	GMUnlockBits(pcv->wkBitsHdl);

	GMDisposeRgn(rgnHdl);		/* リージョンハンドルを解放する	*/
}

/******************************************************************************
 *	brushing():	ブラシでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Region **rgnHdl	ブラシのリージョンハンドル
 *		Point *popt	前回のマウスレフトダウン時の座標へのポインタ
 *		Point *pnpt	今回のマウスレフトダウン時の座標へのポインタ
 *		Point *psize	ペンサイズの配列へのポインタ
 */
void brushing(ComVal *pcv, Region **rgnHdl, Point *popt, Point *pnpt, Point *psize)
{
	int i;
	Point dpt;
	LPoint lpt;
	Rect rc;
	Region **rgnHdl2, **subRgnHdl;

	rgnHdl2 = GMNewRgn();
	if (rgnHdl2 == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}
	subRgnHdl = GMNewRgn();
	if (subRgnHdl == NULL) {
		GMDisposeRgn(rgnHdl2);	/* リージョンハンドルを解放する	*/
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* 前回ポイントと今回ポイントの座標をウィンドウ内になるよう調節する */
	ajustPoint(pnpt, psize);
	ajustPoint(popt, psize);

	/* ブラシリージョンの位置を設定する */
	GMMoveRgn(rgnHdl, LONGWORD(popt->p.x - 8, popt->p.y - 8));

	dpt.p.x = pnpt->p.x - popt->p.x;
	dpt.p.y = pnpt->p.y - popt->p.y;
	if (dpt.x_y != 0) {
		GMSlidedRgn(rgnHdl2, rgnHdl, dpt.x_y);
		/* サブウィンドウのリージョン部分を除いた新たなリージョンを
		   作成する */
		/* メインウィンドウをカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);

		lpt = GMGlobalToLocal(0);
		for (i = 0; i < SUBMAX; i++) {
			/* サブウィンドウのリージョンをコピーして */
			GMCopyRgn(subRgnHdl, pcv->subRgnHdl[i]);
			/* 座標をローカル座標系に変換する */
			GMSlideRgn(subRgnHdl, lpt);
			/* 新たなリージョンを求める */
			GMDiffRgn(rgnHdl2, rgnHdl2, subRgnHdl);
		}
	} else
		/* 座標に変化がない(LDOWN の初回)はDOWN時の座標に描画するだけ */
		GMCopyRgn(rgnHdl2, rgnHdl);

	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;

	/* 消しゴムが選択されているときはカラー番号は15に固定 */
	GMForeColor((pcv->toolKind == 7) ? 15 : pcv->paletNo);

	GMPenMode(G_PSET);
	/* オフスクリーンにリージョンを描画する */
	GMFillRgn(rgnHdl2);
	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv, MAIN, G_GRP);

	/* 消しゴムが選択されているときはカラー番号は15に固定 */
	GMForeColor((pcv->toolKind == 7) ? 15 : pcv->paletNo);

	GMPenMode(G_PSET);
	/* メインウィンドウにもリージョンを描画する */
	GMFillRgn(rgnHdl2);

	if (pcv->toolKind == 7) {
		rc.d.left = popt->p.x - 8;
		rc.d.top = popt->p.y - 8;
		rc.d.right = popt->p.x + 8;
		rc.d.bottom = popt->p.y + 8;
		drawEraser(pcv, &rc);
		rc.d.left = pnpt->p.x - 8;
		rc.d.top = pnpt->p.y - 8;
		rc.d.right = pnpt->p.x + 8;
		rc.d.bottom = pnpt->p.y + 8;
		drawEraser(pcv, &rc);
	}

	GMDisposeRgn(subRgnHdl);	/* リージョンハンドルを解放する	*/
	GMDisposeRgn(rgnHdl2);
}

/******************************************************************************
 *	drawEraser():		消しゴムの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	消しゴムのレクタングルへのポインタ
 */
void drawEraser(ComVal *pcv, Rect *prc)
{
	/* メインウィンドウをテキストタイプでカレントグラフにする */
	setGraph(pcv, MAIN, G_TXT);

	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	GMPenMode(G_XOR);		/* ペンモードをXORにする	*/
	GMPenSize(LONGWORD(1, 1));	/* ペンサイズを(1, 1)に設定する	*/

	GMForeColor(G_WHITE);		/* フォアグラウンドカラーを白にする */
	GMFillRect(prc);		/* 消しゴムのレクタングルを塗りつぶす */

	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* 消しゴムのレクタングルのフレームを描く */
	GMFrameRect(prc);

	GMAPage(G_ALLPAGE);		/* アクセスページを全ページに戻す */
	GMPenMode(G_PSET);		/* ペンモードも元に戻す		*/
}

/******************************************************************************
 *	paintFig():	図形でのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintFig(ComVal *pcv, LPoint lpt)
{
	int lastPM;
	Point npt, opt, wpt;
	Rect rc;

	lastPM = GMPenMode(G_XOR);	/* ペンモードをXORにする	*/
	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォアグラウンドカラーをパレット番号の15にする */
	GMForeColor(15);

	/* ラバーバンドのための初期のレクタングルを設定する */
	rc.l.l_t = lpt;
	rc.l.r_b = lpt;

	drawFig(pcv, &rc);		/* ラバーバンドを描画する	*/
	opt.x_y = lpt;
	npt.x_y = lpt;
	/* マウスの左ボタンが押されたままなら、ラバーバンドを移動する */
	do {
		npt.x_y = EMMSLoc();	/* マウスの現在位置を取得する	*/
		if (npt.x_y != opt.x_y) { /* マウスが移動したか？	*/
			drawFig(pcv, &rc); /* ラバーバンドを消去する	*/
			if (pcv->toolKind == 1) { /* 直線か？		*/
				/* 終点を調節しセットする */
				wpt = npt;
				ajustEndPoint(lpt, &wpt);
				rc.l.r_b = wpt.x_y;
			} else	/* 直線以外				*/
				/* レクタングルを調節する */
				makeRect(lpt, npt.x_y, &rc);
			drawFig(pcv, &rc); /* ラバーバンドを描画する	*/
		}
		opt = npt;
	} while (EMLStill());		/* 左ボタンが離されたら終わり	*/
	drawFig(pcv, &rc);		/* ラバーバンドを消去する	*/

	GMPenMode(lastPM);		/* ペンモードを元に戻す		*/
	/* フォアグラウンドカラーを選択中のパレット番号にする */
	GMForeColor(pcv->paletNo);
	drawFig(pcv, &rc);		/* メインウィンドウに描画する	*/

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl);

	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl)->bmap;

	/* フォアグラウンドカラーを選択中のパレット番号にする */
	GMForeColor(pcv->paletNo);
	/* ペンモードをPSETにする */
	GMPenMode(G_PSET);
	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* オフスクリーンに描画する */
	drawFig(pcv, &rc);

	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl);
}

/******************************************************************************
 *	drawFig():	実際の図形描画処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	描画するレクタングルへのポインタ
 *	注釈:
 *	指定した図形を描画する。多角形についてはラバーバンド描画のときのみ対応。
 */
void drawFig(ComVal *pcv, Rect *prc)
{
	switch (pcv->toolKind) {
	case 0:				/* ペン				*/
	case 1:				/* 直線				*/
	case 5:				/* 多角形			*/
	case 11:			/* 多角形の塗りつぶし		*/
		/* ラインの描画を行う */
		GMMove(prc->l.l_t);
		GMLine(prc->l.r_b);
		break;
	case 2:				/* 長方形			*/
		GMFrameRect(prc);
		break;
	case 8:				/* 長方形の塗りつぶし		*/
		GMFillRect(prc);
		break;
	case 3:				/* 面取り長方形			*/
		GMFrameRRect(prc, pcv->radius.x_y);
		break;
	case 9:				/* 面取り長方形の塗りつぶし	*/
		GMFillRRect(prc, pcv->radius.x_y);
		break;
	case 4:				/* 円				*/
		GMFrameOval(prc);
		break;
	case 10:			/* 円の塗りつぶし		*/
		GMFillOval(prc);
		break;
	}
}

/******************************************************************************
 *	makeRect():	レクタングルの作成
 ******************************************************************************
 *	引数:	LPoint lpt1	第１点
 *		LPoint lpt2	第２点
 *		Rect *prc	２点より作成されるレクタングルへのポインタ
 */
void makeRect(LPoint lpt1, LPoint lpt2, Rect *prc)
{
	Point pt1, pt2;

	pt1.x_y = lpt1;
	pt2.x_y = lpt2;

	/* pt2がウィンドウを外れていれば調節する */
	ajustPoint(&pt2, NULL);

	/* pt1とpt2のＸ座標を比較して小さい方をpt1、大きい方をpt2に設定する */
	prc->d.left = min(pt1.p.x, pt2.p.x);
	prc->d.right = max(pt1.p.x, pt2.p.x);

	/* pt1とpt2のＹ座標を比較して小さい方をpt1、大きい方をpt2に設定する */
	prc->d.top = min(pt1.p.y, pt2.p.y);
	prc->d.bottom = max(pt1.p.y, pt2.p.y);
}

/******************************************************************************
 *	ajustPoint():	点をウィンドウ内に調節する
 ******************************************************************************
 *	引数:	Point *ppt	調節する点へのポインタ
 *		Point *psize	ペンサイズの配列へのポインタ
 *	注釈:
 *	点がメインウィンドウを外れていたらウィンドウ内に調節する。
 *	ペンサイズが設定されている場合のウィンドウの内側は、ウィンドウの端から
 *	ペンサイズ分内側の値として考える。
 */
void ajustPoint(Point *ppt, Point *psize)
{
	Rect wsSize = { 0, 0, WIN_H, WIN_V };

	if (psize != NULL) {		/* ペンサイズが設定されているか？ */
		/* 左上座標はペンサイスを足した値 */
		wsSize.d.left += psize[1].p.x;
		wsSize.d.top += psize[1].p.y;
		/* 右下座標はペンサイスを引いた値 */
		wsSize.d.right -= psize[0].p.x;
		wsSize.d.bottom -= psize[0].p.y;
	}
	/* 点がウィンドウを外れていれば調節する */
	if (ppt->p.x < wsSize.d.left)
		ppt->p.x = wsSize.d.left;
	else if (ppt->p.x > wsSize.d.right)
		ppt->p.x = wsSize.d.right;
	if (ppt->p.y < wsSize.d.top)
		ppt->p.y = wsSize.d.top;
	else if (ppt->p.y > wsSize.d.bottom)
		ppt->p.y = wsSize.d.bottom;
}

/******************************************************************************
 *	ajustEndPoint():	直線の終点をウィンドウ内に調節する
 ******************************************************************************
 *	引数:	LPoint lptb	直線の始点
 *		Point *ppte	直線の終点／調整された直線の終点
 *	注釈:
 *	直線の終点がメインウィンドウを外れていたらウィンドウ内に調節する。
 */
void ajustEndPoint(LPoint lptb, Point *ppte)
{
	int mode = 0;
	double a, b;
	Point ptb;

	ptb.x_y = lptb;

	/* Ｘ軸に平行な直線かＹ軸に平行な直線か判断する */
	if (ptb.p.x == ppte->p.x)
		mode = 1;		/* Ｙ軸に平行な直線: 例）X = 5;	*/
	if (ptb.p.y == ppte->p.y) {
		if (mode == 1)
			return;		/* 同一点であるから何もしない	*/

		mode = 2;		/* Ｘ軸に平行な直線: 例）Y = 5;	*/
	}

	switch (mode) {
	case 0:				/* Ｘ軸とＹ軸に平行でない直線	*/
		/* 直線の方程式y = ax + bのaおよびbを求める */
		a = (double)(ppte->p.y - ptb.p.y) / (double)(ppte->p.x - ptb.p.x);
		b = (double) ptb.p.y - a * (double) ptb.p.x;

		if (ppte->p.x < 0) {	/* Ｘ座標がウィンドウより左か？	*/
			ppte->p.x = 0;	/* Ｘ座標を左端の座標にする	*/
			ppte->p.y = (short) b; /* Ｙ座標を調節する	*/
		/* Ｘ座標がウィンドウより右か？ */
		} else if (ppte->p.x > WIN_H) {
			ppte->p.x = WIN_H; /* Ｘ座標を右端の座標にする	*/
			/* Ｙ座標を調節する */
			ppte->p.y = (short)(a * WIN_H + b);
		}
		if (ppte->p.y < 0) {	/* Ｙ座標がウィンドウより上か？	*/
			ppte->p.x = (short)(-b / a); /* Ｘ座標を調節する */
			ppte->p.y = 0;	/* Ｙ座標を上端の座標にする	*/
		} else if (ppte->p.y > WIN_V) { /* Ｙ座標を下端の座標にする */
			/* Ｘ座標を調節する */
			ppte->p.x = (short)((WIN_V - b) / a);
			ppte->p.y = WIN_V; /* Ｙ座標を下端の座標にする	*/
		}
		break;
	case 1:				/* Ｙ軸に平行な直線		*/
		if (ppte->p.y < 0)	/* Ｙ座標がウィンドウより上か？	*/
			ppte->p.y = 0;	/* Ｙ座標を上端の座標にする	*/
		else if (ppte->p.y > WIN_V) /* Ｙ座標がウィンドウより下か？ */
			ppte->p.y = WIN_V; /* Ｙ座標を下端の座標にする	*/
		break;
	case 2:				/* Ｘ軸に平行な直線		*/
		if (ppte->p.x < 0)	/* Ｘ座標がウィンドウより左か？	*/
			ppte->p.x = 0;	/* Ｘ座標を左端の座標にする	*/
		else if (ppte->p.x > WIN_H) /* Ｘ座標がウィンドウより右か？ */
			ppte->p.x = WIN_H; /* Ｘ座標を右端の座標にする	*/
		break;
	}
}
