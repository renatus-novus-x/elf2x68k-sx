/******************************************************************************
 *	gpaint.c:	ペイント編集の処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include "gpaint.h"		/* このプログラム固有のヘッダファイル	*/

/******************************************************************************
 *	paintFig():	図形でのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintFig(ComVal *pcv, LPoint lpt)
{

	Point npt, opt, wpt;
	Rect rc;

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	/* ペンサイズを設定する */
	OldPS.x_y = GMPenSize(pcv->penSize.x_y);
	OldFC = GMForeColor(15);	/* パレット番号を15にする	*/
	OldPM = GMPenMode(G_XOR);	/* ペンモードをXORにする	*/

	/* ラバーバンドのための初期のレクタングルを設定する */
	rc.l.l_t = lpt;
	rc.l.r_b = lpt;

	drawFig(pcv, &rc);		/* ラバーバンドを表示する	*/
	opt.x_y = lpt;
	npt.x_y = lpt;
	while (EMLStill()) {
		/* マウスが移動された場合のみラバ－バンドを表示する */
		if (opt.x_y != npt.x_y) {
			/* 前回のラバーバンドを消して */
			drawFig(pcv, &rc);
			if (pcv->toolKind == 0 && pcv->toolStat[0] == 0) {
				/* 直線のときは終点を調節しセットする */
				wpt = npt;
				ajustEndPoint(lpt, &wpt, &pcv->pictSize);
				rc.l.r_b = wpt.x_y;
			} else
				/* 直線以外はレクタングルを調節する */
				makeRect(lpt, npt.x_y, &pcv->pictSize, &rc);
			/* 再度ラバーバンドを表示する */
			drawFig(pcv, &rc);

		}
		opt = npt;
		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
	}
	/* ラバーバンドを消去する */
	drawFig(pcv, &rc);

	/* 何か描画されたなら */
	if (lpt != npt.x_y)
		/* UNDOのためにデータをセーブする */
		saveDataForUndo(pcv);

	/* フォアグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);
	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* オフスクリーンに描画する */
	drawFig(pcv, &rc);

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);
	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* メイングラフにも直接描く*/
	drawFig(pcv, &rc);

	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* フォア／バックグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	GMBackColor(OldBC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);
	/* ペンサイズを元に戻す */
	GMPenSize(OldPS.x_y);
	/* 何か描画されたか？ */
	if (lpt != npt.x_y && !pcv->editFlag)
		pcv->editFlag = TRUE;	/* 編集フラグをセットする	*/
}

/******************************************************************************
 *	drawFig():	実際の図形表示処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	描画するレクタングルへのポインタ
 *	注釈:
 *	指定の図形を指定の座標を用いて表示する。
 *	リージョンについてはラバーバンド表示のときのみ対応。
 */
void drawFig(ComVal *pcv, Rect *prc)
{
	switch (pcv->toolStat[pcv->toolKind]) {
	case 0:				/* 直線			*/
	case 1:				/* ペン			*/
	case 5:				/* リージョン、リージョン塗りつぶし */
		/* ラインの描画を行う */
		GMMove(prc->l.l_t);
		GMLine(prc->l.r_b);
		break;
	case 2:				/* 長方形、長方形塗りつぶし	*/
		if (pcv->toolKind == 0)
			GMFrameRect(prc);
		else if (pcv->toolKind == 1)
			GMFillRect(prc);
		break;
	case 3:				/* 面取り長方形、面取り長方形塗りつぶし */
		if (pcv->toolKind == 0)
			GMFrameRRect(prc, pcv->radius.x_y);
		else if (pcv->toolKind == 1)
			GMFillRRect(prc, pcv->radius.x_y);
		break;
	case 4:				/* 円、円塗りつぶし	*/
		if (pcv->toolKind == 0)
			GMFrameOval(prc);
		else if (pcv->toolKind == 1)
			GMFillOval(prc);
		break;
	}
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
	unsigned long clickTime;
	unsigned long DblClickT;
	Point npt, opt, bpt, wpt;
	Rect rc;
	Event ev;

	struct {
		Point pt[500];	/* リージョン点データ	*/
	} **hRgn;

	/* UNDOのためにデータをセーブする */
	saveDataForUndo(pcv);

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);

	OldPS.x_y = GMPenSize(pcv->penSize.x_y); /* ペンサイズを設定する */
	OldFC = GMForeColor(15);	/* パレット番号を15にする	*/
	OldPM = GMPenMode(G_XOR);	/* ペンモードをXORにする	*/
	DblClickT = EMDClickGet();	/* ダブルクリックの既定値を取得する */
	/* マウスレフトダウンイベント発生時の時間をセットする */
	clickTime = pcv->event.ts.when;

	/* リージョンの座標データ用ハンドルを確保する */
	hRgn = MMChHdlNew(2048);
	if (hRgn == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* ラバーバンドのための初期のレクタングルを設定する */
	rc.l.l_t = lpt;
	rc.l.r_b = lpt;

	drawFig(pcv, &rc);		/* ラバーバンドを表示する	*/
	ct = 0;
	(*hRgn)->pt[ct++].x_y = lpt;
	npt.x_y = lpt;
	opt.x_y = lpt;
	bpt.x_y = lpt;
	wpt.x_y = lpt;
	while (1) {
		/* イベントキューからすべてのイベントを取り出す。そうしないと、
		   イベントが溜まって途中でマウスレフトダウンイベントが受け取れ
		   なくなる */
		if (EMGet(EM_EVERY, &ev) && ev.what == E_MSLDOWN) {
			/* マウスレフトダウンイベントがあったとき */
			if (ev.when <= clickTime + DblClickT
			 && (*hRgn)->pt[ct - 1].x_y == npt.x_y && ct >= 3) {
				/* ダブルクリックでかつクリック座標が前回クリッ
				   クされた座標と違っていて３点以上入力されてい
				   たならリージョン座標のセットを終了する */
				drawFig(pcv, &rc); /* 最後の仮表示を消去する */
				break;
			} else {
				/* マウスレフトダウンイベント発生時の時間をセットする */
				clickTime = ev.when;
				rc.l.l_t = wpt.x_y;
				(*hRgn)->pt[ct++] = wpt;
				bpt = wpt;
				if (ct >= 512) {
					DMError(D_CONFIRM, "これ以上座標は指定できません。\r"
							   "リージョンの登録を終了します。");
					break;
				}
				drawFig(pcv, &rc);
			}
			/* 先行するマウスレフトアップイベントを取り除く。これが
			   ないと、途中でマウスダウンイベントが拾えなくなる */
			EMLWait();
		}
		/* マウスが移動された場合のみラバ－バンドを表示する */
		if (opt.x_y != npt.x_y) {
			/* 前回のラバーバンドを消して */
			drawFig(pcv, &rc);
			wpt = npt;
			/* ウィンドウ内におさまる様に座標を調整する */
			ajustEndPoint(bpt.x_y, &wpt, &pcv->pictSize);
			rc.l.r_b = wpt.x_y;
			/* 再度ラバーバンドを表示する */
			drawFig(pcv, &rc);
		}

		opt = npt;
		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();

	}

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* データよりリージョンを作成しオフスクリーンに描画する */
	if (!makeRgn(pcv, (*hRgn)->pt, ct, &rc)) {
		/* ビッツのメモリをアンロックする */
		GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);
		return;
	}

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);

	/* オフスクリーンからコピーして描画する */
	GMTransImg(&(*pcv->offBitsHdl[pcv->offIdx])->bmap, pcv->windowPtr->graph.bmap, &rc, &rc);

	/* ビッツのメモリをアンロックする */
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* リージョンの座標データ用ハンドルを解放する */
	MMHdlDispose(hRgn);

	/* ペンサイズを元に戻す */
	GMPenSize(OldPS.x_y);

	/* 描画終了処理 */
	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		pcv->editFlag = TRUE;	/* 編集フラグをセットする	*/
}

/******************************************************************************
 *	makeRgn():	与えられたデータからリージョン図形の作成および描画を行う
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Point *ptt	リージョン用の座標テーブルへのポインタ
 *		int ct		リージョン用の座標の個数
 *		Rect *prc	作成されたリージョンを囲むレクタングルを格納す
 *				るポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 *	注釈:	リージョン図形の登録および描画処理を行う。
 */
BOOLEAN makeRgn(ComVal *pcv, Point *ptt, int ct, Rect *prc)
{
	int i, errCode;
	Region **rgnHdl;

	/* リージョンの仮表示の消去を行う */
	/* 表示位置をデータの先頭に設定する */
	GMMove(ptt[0].x_y);
	/* データを元に仮表示を消去する */
	for (i = 1; i < ct; i++)
		GMLine(ptt[i].x_y);
	/* フォアグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);

	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);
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
	/* リージョンを囲むレクタングルの座標をprcに設定する */
	*prc = (*rgnHdl)->bounds;

	/* 入力されたリージョンをオフスクリーンに描画する */
	if (pcv->toolKind == 0)
		GMFrameRgn(rgnHdl);
	else
		GMFillRgn(rgnHdl);

	GMDisposeRgn(rgnHdl);		/* リージョンハンドルを解放する	*/
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	return TRUE;
}

/******************************************************************************
 *	paintPen():	ペンでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintPen(ComVal *pcv, LPoint lpt)
{
	Point pt, npt, opt, penSize[2];
	Rect rc;

	/* UNDOのためにデータをセーブする */
	saveDataForUndo(pcv);

	penSize[0] = pcv->penSize;
	penSize[1].x_y = 0;

	/* ウィンドウの範囲になるよう調節する */
	pt.x_y = lpt;
	ajustPoint(&pt, penSize, &pcv->pictSize);
	lpt = pt.x_y;

	rc.l.l_t = lpt;
	rc.l.r_b = lpt;

	/* ビッツを使用するためにメモリをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	GMPenSize(pcv->penSize.x_y);	/* ペンサイズを設定する		*/
	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);
	/* マウスの押された場所を描画する */
	drawFig(pcv, &rc);
	/* ペンの座標の初期値を設定する */
	GMMove(lpt);

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	/* ペンサイズの設定 */
	OldPS.x_y = GMPenSize(pcv->penSize.x_y);
	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);

	/* マウスの押された場所を描画する */
	drawFig(pcv, &rc);
	/* ペンの座標の初期値を設定する */
	GMMove(lpt);

	opt.x_y = lpt;
	npt.x_y = lpt;
	while (EMLStill()) {
		/* マウスが移動された場合のみ直線を表示する */
		if (opt.x_y != npt.x_y) {
			/* オフスクリーン用グラフをカレントグラフにする */
			GMSetGraph(&pcv->offGraph);
			pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;
			/* ウィンドウの範囲になるよう調節する */
			ajustPoint(&npt, penSize, &pcv->pictSize);
			/* オフスクリーンに描画する */
			GMLine(npt.x_y);
			/* メインウィンドウをグラフィックタイプで
			   カレントグラフにする */
			setGraph(pcv->windowPtr, G_GRP);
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
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* フォア／バックグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	GMBackColor(OldBC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);
	/* ペンサイズを元に戻す */
	GMPenSize(OldPS.x_y);

	/* 描画終了処理 */
	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		pcv->editFlag = TRUE;	/* 編集フラグをセットする	*/
}

/******************************************************************************
 *	paintOfDomain():	指定された点と同じ色の領域の塗りつぶし
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintOfDomain(ComVal *pcv, LPoint lpt)
{
	int errCode;
	Rect rc;
	Region **rgnHdl;

	/* 使用するリージョンハンドルを取得する */
	rgnHdl = GMNewRgn();
	if (rgnHdl == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* UNDOのためにデータをセーブする */
	saveDataForUndo(pcv);

	/* ビッツを使用するためにハンドルをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	/* オフスクリーン用グラフをカレントグラフにする */
	GMSetGraph(&pcv->offGraph);
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	/* 同じ色の点の領域をリージョンに変換する */
	errCode = GMPaintRgn(rgnHdl, pcv->offGraph.bmap, lpt);
	if (errCode < 0) {
		GMDisposeRgn(rgnHdl);	/* リージョンハンドルを解放する	*/
		/* ビッツハンドルをアンロックする */
		GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);
		/* 待ち状態を示すマウスポインタを元に戻す */
		EMDeCross();
		DMError(D_CONFIRM, "図形が複雑すぎて枠のデータを\r"
				   "作成できません。");
		return;
	}
	/* リージョンを囲むレクタングルの座標をrcに設定する */
	rc = (*rgnHdl)->bounds;
	/* フォア／バックグラウンドカラーをセットする */
	setFBColor(pcv);
	/* 領域を塗りつぶす */
	GMFillRgn(rgnHdl);

	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);

	/* オフスクリーンからコピーして描画する */
	GMTransImg(&(*pcv->offBitsHdl[pcv->offIdx])->bmap, pcv->windowPtr->graph.bmap, &rc, &rc);

	/* ビッツハンドルをアンロックする */
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* 描画終了処理 */
	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		pcv->editFlag = TRUE;	/* 編集フラグをセットする	*/

	GMDisposeRgn(rgnHdl);		/* リージョンハンドルを解放する	*/
}

/******************************************************************************
 *	paintBrush():	ブラシでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		LPoint lpt	マウスレフトダウン時の座標
 */
void paintBrush(ComVal *pcv, LPoint lpt)
{
	int stat;
	BitImg *wPtr;
	Point npt, opt, dpt[2];
	Rect rc;
	Region **rgnHdl;

	/* 使用するリージョンハンドルを取得する */
	rgnHdl = GMNewRgn();
	if (rgnHdl == NULL) {
		DMError(D_CONFIRM, "メモリが確保できません。");
		return;
	}

	/* UNDOのためにデータをセーブする */
	saveDataForUndo(pcv);

	/* ビッツを使用するためにハンドルをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);
	GMLockBits(pcv->wkBitsHdl);

	/* ワーク用グラフをカレントグラフにする */
	GMSetGraph(&pcv->wkGraph);
	/* ビットマップをセットする */
	pcv->wkGraph.bmap = &(*pcv->wkBitsHdl)->bmap;

	rc = brrect;
	if (pcv->toolKind == 2) {
		/* ブラシが選択されているとき */
		wPtr = pcv->brushImg;
		rc.d.right = pcv->brushSize.p.x;
		rc.d.bottom = pcv->brushSize.p.y;

	} else {
		/* マウスポインタを消しゴムに変える */
		MSSetCsr(pcv->mousePtn);
		/* 消しゴムが選択されているとき */
		wPtr = (*pcv->eraserImg)->data + 16;
	}
	GMAPage(G_PAGE0);
	/* ワークのビットマップにビットイメージを描く */
	GMPutImg(wPtr, &rc);
	/* ビットイメージをリージョンに変換する */
	GMImgToRgn(rgnHdl, &(*pcv->wkBitsHdl)->bmap, &rc);

	stat = GMEmptyRgn(rgnHdl);
	if (stat == 1)
		/* ヌルリージョンなら何もしないで終了する */
		goto errend;

	opt.x_y = lpt;
	npt.x_y = lpt;
	dpt[0].x_y = 0;
	dpt[1].x_y = 0;
	/* ブラシでペイントする */
	brushing(pcv, rgnHdl, &opt, &npt, dpt);
	while (EMLStill()) {
		/* マウスが移動された場合のみブラシで描画する */
		if (opt.x_y != npt.x_y)
			/* ブラシでペイントする */
			brushing(pcv, rgnHdl, &opt, &npt, dpt);
		opt = npt;
		/* メインウィンドウをカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
	}
	/* 描画終了処理 */
	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		pcv->editFlag = TRUE;	/* 編集フラグをセットする	*/
errend:
	/* ビッツハンドルをアンロックする */
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);
	GMUnlockBits(pcv->wkBitsHdl);

	GMDisposeRgn(rgnHdl);		/* リージョンハンドルを解放する	*/

	/* ペンサイズを元に戻す */
	GMPenSize(OldPS.x_y);

	if (pcv->toolKind == 3)
		/* マウスポインタを元に戻す */
		MSInitCsr();
}

/******************************************************************************
 *	brushing():	ブラシでのペイント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Region **rgnHdl	ブラシのリージョンハンドル
 *		Point *opt	前回のマウスレフトダウン時の座標へのポインタ
 *		Point *npt	今回のマウスレフトダウン時の座標へのポインタ
 *		Point *dpt	ペンサイズの配列へのポインタ
 */
void brushing(ComVal *pcv, Region **rgnHdl, Point *opt, Point *npt, Point *dpt)
{
	int i;
	Point pt;
	LPoint lpt;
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
	ajustPoint(npt, dpt, &pcv->pictSize);
	ajustPoint(opt, dpt, &pcv->pictSize);

	/* ブラシリージョンの位置を設定する */
	if (pcv->toolKind == 2) {
		/* ブラシが選択されているとき */
		pt.p.x = opt->p.x - (pcv->brushSize.p.x / 2);
		pt.p.y = opt->p.y - (pcv->brushSize.p.y / 2);
	} else {
		/* 消しゴムが選択されているとき*/
		pt.p.x = opt->p.x - 8;
		pt.p.y = opt->p.y - 8;
	}
	GMMoveRgn(rgnHdl, pt.x_y);

	pt.p.x = npt->p.x - opt->p.x;
	pt.p.y = npt->p.y - opt->p.y;
	if (pt.x_y != 0) {
		GMSlidedRgn(rgnHdl2, rgnHdl, pt.x_y);
		/* サブウィンドウのリージョン部分を除いた新たなリージョンを
		   作成する */
		/* メインウィンドウをカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		lpt = GMGlobalToLocal(0);
		for (i = 0; i < SUBMAX; i++)
			/* サブウィンドウが表示されていたら */
			if (pcv->subwinPtr[i] != NULL) {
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
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	if (pcv->toolKind == 3) {
		/* 消しゴムが選択されているときはカラー番号は15に固定*/
		GMForeColor(15);	/* 消しゴムのパレット番号セット*/
		GMPenMode(G_PSET);
	} else
		/* フォア／バックグラウンドカラーをセットする */
		setFBColor(pcv);
	/* オフスクリーンにリージョンを描画する */
	GMFillRgn(rgnHdl2);
	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	if (pcv->toolKind == 3) {
		/* 消しゴムが選択されているときはカラー番号は15に固定*/
		/* 消しゴムのパレット番号セット*/
		OldFC = GMForeColor(15);
		OldBC = GMBackColor(15);
		OldPM = GMPenMode(G_PSET);
	} else
		/* フォア／バックグラウンドカラーをセットする */
		setFBColor(pcv);
	/* メインウィンドウにもリージョンを描画する */
	GMFillRgn(rgnHdl2);

	/* フォア／バックグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	GMBackColor(OldBC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);

	GMDisposeRgn(subRgnHdl);	/* リージョンハンドルを解放する	*/
	GMDisposeRgn(rgnHdl2);
}

/******************************************************************************
 *	dispEseDlg():	疑似ダイアログを表示する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int dmode	= 0: ファイル入出力疑似ダイアログ
 *				= 1: 絵のサイズ設定疑似ダイアログ
 */
void dispEseDlg(ComVal *pcv, int dmode)
{
	static Rect rcFile = { 26, 40, 318, 70 };
	static Rect rcGCntrol = { 26, 40, 192, 88 };
	static Rect rcButton = { 234, 79, 314, 109 };

	/* メインウィンドウをテキストタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_TXT);

	/* 疑似ダイアログを表示する */
	GMScrewRect(&rcFdlg);

	/* ２ページのみ使用する */
	GMAPage(G_ALLPAGE);		/* アクセスページを全ページにする */
	/* フォアグラウンドカラーを黒にする */
	OldFC = GMForeColor(G_BLACK);
	/* バックグラウンドカラーを白にする */
	OldBC = GMBackColor(G_WHITE);
	/* ペンモードをPSETに設定する */
	OldPM = GMPenMode(G_PSET);
	/* ペンサイズを(1,1)に設定する */
	OldPS.x_y = GMPenSize(LONGWORD(1, 1));
	/* フォントモードのセット */
	OldFM = GMFontMode(G_PSET);

	if (dmode == 0) {		/* ファイル疑似ダイアログ */
		/* ファイル名入力用のレクタングルを表示する */
		GMShadowRect(&rcFile);

		/* バックグラウンドカラーをライトグレーにする */
		GMBackColor(G_LGRAY);
		/* ボタンのレクタングルを表示する */
		GMShadowRect(&rcButton);

		/* 文字を描画 */
		if (pcv->fileMode == 2)
			GMShadowStrZ("読み込みファイル名", LONGWORD(26, 24));
		else if (pcv->fileMode == 1)
			GMShadowStrZ("保存ファイル名", LONGWORD(26, 24));

		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		GMBackColor(G_WHITE);	/* バックグラウンドカラーを白にする　*/
		/* テキストの文字列を描画する */
		TMUpDate(pcv->fTEditHdl, &rcView);
	} else {			/* 絵のサイズの疑似ダイアログ	*/

		/* バックグラウンドカラーをライトグレーにする */
		GMBackColor(G_LGRAY);
		/* コントロールのレクタングルを表示する */
		GMShadowRect(&rcGCntrol);
		/* ボタンのレクタングルを表示する */
		GMShadowRect(&rcButton);

		/* 文字を描画 */
		GMShadowStrZ("絵のサイズの設定", LONGWORD(26, 24));
		/* 文字を描画 */
		GMShadowStrZ("X", LONGWORD(30, 46));
		/* 文字を描画 */
		GMShadowStrZ("Y", LONGWORD(30, 69));
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		CMShow(pcv->adjBtnHdl[0]);
		CMShow(pcv->adjBtnHdl[1]);
	}
	/* コントロールを描画する */
	CMDraw(pcv->windowPtr);

	/* フォントモードを元に戻す */
	GMFontMode(OldFM);
	/* フォアグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	/* バックグラウンドカラーを元に戻す */
	GMBackColor(OldBC);
	/* ペンモードを元に戻す */
	GMPenMode(OldPM);
	/* ペンサイズを元に戻す */
	GMPenSize(OldPS.x_y);
}

/******************************************************************************
 *	newPicture():	新規編集処理(消しゴムで[NEW]ボタンが押されたとき)
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void newPicture(ComVal *pcv)
{
	int num;

	/* ツール選択ウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr[TOOL]->win.graph);

	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	num = DMError(D_YESNO, "絵を消去します。\r"
			       "よろしいですか？");
	if (num == 1) {
		GMLockBits(pcv->offBitsHdl[pcv->offIdx]);
		/* ビッツのビットイメージ領域をパレットNo.15でクリア */
		memset((*pcv->offBitsHdl[pcv->offIdx])->data, 0xff, (size_t)(*pcv->offBitsHdl[pcv->offIdx])->size);

		/* メインウィンドウをグラフィックタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_GRP);

		/* ウィンドウ全体を描き直す */
		pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;
		GMTransImg(&(*pcv->offBitsHdl[pcv->offIdx])->bmap, pcv->windowPtr->graph.bmap, &pcv->pictSize, &pcv->pictSize);
		/* ビッツをアンロックする */
		GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);
		pcv->editFlag = FALSE;	/* 編集フラグをクリアする	*/
	}
}

/******************************************************************************
 *	saveDataForUndo():	アンドゥ用にデ－タをセーブする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void saveDataForUndo(ComVal *pcv)
{
	unsigned short idx;

	if (pcv->undoFlag) {
		/* 現在使用中のビッツハンドルではないほうのインデックスを取得する */
		idx = (pcv->offIdx | 0xfffe) ^ 0xffff;
		/* ビッツをロックする */
		GMLockBits(pcv->offBitsHdl[pcv->offIdx]);
		GMLockBits(pcv->offBitsHdl[idx]);
		/*pcv->offGraph.bmap = &(*pcv->offBitsHdl[idx])->bmap;*/
		/* 現在使用中のバッファからUNDO用のバッファにコピー */
		GMCopy(&(*pcv->offBitsHdl[pcv->offIdx])->bmap, &(*pcv->offBitsHdl[idx])->bmap, &pcv->pictSize, &pcv->pictSize, G_PSET, NULL);
		GMUnlockBits(pcv->offBitsHdl[idx]);
		GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);
	}
}

/******************************************************************************
 *	execUndo():	アンドゥを実行する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void execUndo(ComVal *pcv)
{
	unsigned short idx;

	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		return;

	/* UNDO機能がONならば処理を行う */
	if (pcv->undoFlag) {
		/* メインウィンドウをグラフィックタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_GRP);
		/* 現在使用中のビッツハンドルではないほうのインデックスを取得する */
		idx = (pcv->offIdx | 0xfffe) ^ 0xffff;
		/* ビッツをロックする */
		GMLockBits(pcv->offBitsHdl[idx]);
		pcv->offGraph.bmap = &(*pcv->offBitsHdl[idx])->bmap;

		/* 現在UNDO用のバッファからウィンドウにコピー */
		GMTransImg(&(*pcv->offBitsHdl[idx])->bmap, pcv->windowPtr->graph.bmap, &pcv->pictSize, &pcv->pictSize);
		/* ビッツをアンロックする */
		GMUnlockBits(pcv->offBitsHdl[idx]);

		/* ビッツインデックスを入れ換える */
		pcv->offIdx = idx;

		/* ルーペウィンドウが表示されていたら */
		if (pcv->subwinPtr[LUPE] != NULL)
			/* ルーペウィンドウの内部を描く */
			drawLupeRect(pcv);
	}
}
