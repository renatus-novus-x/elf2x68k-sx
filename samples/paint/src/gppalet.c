/******************************************************************************
 *	gppalet.c:	パレット設定ウィンドウ関係のモジュール
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <iocslib.h>
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "gpaint.h"		/* このプログラム固有のヘッダファイル	*/

static Rect rcbm = { 16, WS_INSIDE_Y + 76, 16 + 20, WS_INSIDE_Y + 76 + 20 };

/******************************************************************************
 *	paletMsLDown():	パレット設定ウィンドウでのマウス左ダウン処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void paletMsLDown(ComVal *pcv)
{
	int partCode, cnum, cwork;
	int i = 0, rgbf = 0;
	LPoint lpt;
	Control **ctrlHdl;		/* コントロールハンドル		*/
	char str[16];

	/* マウスのボタンが押されている間、コントロールの各種処理をシステムに
	   任せて、コントロールハンドルとボタンが押された、または離された場所
	   のパートコードを取得する */
	partCode = SXCallCtrlM(&pcv->subwinPtr[PALET]->win, &pcv->event, 0, 0, NULL, &ctrlHdl);

	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	/* フォントモードのセット */
	OldFM = GMFontMode(G_PSET);
	/* バックグラウンドカラーは白 */
	OldBC = GMBackColor(G_WHITE);
	/* フォアグラウンドカラーは黒 */
	OldFC = GMForeColor(G_BLACK);
	/* 現在設定されている色のパレット値を取得する */
	cwork = pcv->oldPaletBuf[pcv->paletNo];

	switch (partCode) {
	case C_INBTTN:			/* 文字ボタン		*/
		if (ctrlHdl == pcv->setBtnHdl) {
			/* [設定]ボタンだったなら */
			for (i = 0; i < 16; i++)
				pcv->paletBuf[i] = pcv->oldPaletBuf[i];
			pcv->editFlag = TRUE; /* 編集フラグをセットする	*/
		} else if (ctrlHdl == pcv->canBtnHdl)
			/* [取消]ボタンだったなら */
			for (i = 0; i < 16; i++)
				pcv->oldPaletBuf[i] = pcv->paletBuf[i];
		/* 文字ボタンをインアクティブにする */
		CMShine(pcv->setBtnHdl, C_INACTIVE);
		CMShine(pcv->canBtnHdl, C_INACTIVE);
		pcv->disableBtn = TRUE;
		/* 設定値によってコントロールの描画をし直す */
		setPalet(pcv->oldPaletBuf);
		drawPaletCtrl(pcv);
		break;
	case C_INDEC:			/* 数値調整ボタン	*/
	case C_ININC:
		/* 増加ボタン、又は減少ボタンだったなら */
		if (ctrlHdl == pcv->RGBBtnHdl[0]) {
			rgbf = 0;
			cwork = cwork & 0x0000f83f;	/* G,Bデータをマスク */
			i = 6;				/* シフト数 = 6	*/
		} else if (ctrlHdl == pcv->RGBBtnHdl[1]) {
			rgbf = 1;
			cwork = cwork & 0x000007ff;	/* R,Bデータをマスク */
			i = 11;				/* シフト数 = 11 */
		} else if (ctrlHdl == pcv->RGBBtnHdl[2]) {
			rgbf = 2;
			cwork = cwork & 0x0000ffc1;	/* R,Gデータをマスク */
			i = 1;				/* シフト数 = 1	*/
		} else
			break;
		repeatAdjBtn(pcv, &pcv->subwinPtr[PALET]->win, pcv->RGBBtnHdl[rgbf], pcv->RGBSlvHdl[rgbf], partCode, 3);
		/* 新しいパレット値を作成する */
		cnum = CMValueGet(pcv->RGBBtnHdl[rgbf]);
		cwork = cwork | (cnum << i);
		break;
	case C_INTHUMB:			/* スライドボリューム	*/
		if (ctrlHdl == pcv->RGBSlvHdl[0]) {	/* Ｒ	*/
			rgbf = 0;
			cwork = cwork & 0x0000f83f;	/* G,Bデータをマスク */
			i = 6;				/* シフト数 = 6	*/
		} else if (ctrlHdl == pcv->RGBSlvHdl[1]) { /* Ｇ	*/
			rgbf = 1;
			cwork = cwork & 0x000007ff;	/* R,Bデータをマスク */
			i = 11;				/* シフト数 = 11 */
		} else if (ctrlHdl == pcv->RGBSlvHdl[2]) { /* Ｂ	*/
			rgbf = 2;
			cwork = cwork & 0x0000ffc1;	/* R,Gデータをマスク */
			i = 1;				/* シフト数 = 1	*/
		}
		/* R､G､Bの値を取り出す */
		cnum = CMValueGet(pcv->RGBSlvHdl[rgbf]);
		/* 数値調整ボタンのタイトルを設定する */
		sprintf(str, "\x03%3d", cnum);
		CMTitleSet(pcv->RGBBtnHdl[rgbf], (_LASCII)str);
		CMValueSet(pcv->RGBBtnHdl[rgbf], cnum);
		/* 新しいパレット値を作成する */
		cwork = cwork | (cnum << i);
		break;
	default:
		/* コントロールでないとき */
		/* 入力座標をローカル座標系に変換する */
		lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
		/* "I"のレクタングルを設定 */
		if (GMPtInRect(&rcbm, lpt)) {
			cwork = pcv->oldPaletBuf[pcv->paletNo];
			/* 文字表示位置の設定 */
			GMMove(LONGWORD(16 + 10, WS_INSIDE_Y + 80));
			if ((cwork & 0x00000001) == 0) {
				GMDrawChar('1');
				cwork ^= 0x00000001;
			} else {
				GMDrawChar('0');
				cwork ^= 0x00000001;
			}
			/* 設定されたパレット値を保存する */
			setPalet(pcv->oldPaletBuf);
		}
		break;
	}
	/* [設定]／[取消]ボタンでなくパレットの値が変わったなら */
	if (partCode != C_INBTTN && pcv->oldPaletBuf[pcv->paletNo] != cwork) {
		if ((*pcv->setBtnHdl)->hilite != 0) {
			/* 文字ボタンをアクティブにする */
			CMShine(pcv->setBtnHdl, C_ACTIVE);
			CMShine(pcv->canBtnHdl, C_ACTIVE);
			pcv->disableBtn = FALSE;
		}
		/* 設定されたパレット値を保存する */
		pcv->oldPaletBuf[pcv->paletNo] = cwork;
		setPalet(pcv->oldPaletBuf);
	}

	/* バック／フォアグラウンドカラーを元に戻す */
	GMBackColor(OldBC);
	GMForeColor(OldFC);
	/* フォントモードを元に戻す */
	GMPenMode(OldFM);
}

/******************************************************************************
 *	drawPaletWnd():	パレット設定ウィンドウの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawPaletWnd(ComVal *pcv)
{
	int i;
	Rect rc;

	drawSubwin(pcv, PALET);		/* サブウィンドウを描画する	*/

	/* パレット設定ウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[PALET]->win, G_TXT);

	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	/* フォントモードのセット */
	OldFM = GMFontMode(G_PSET);
	/* バックグラウンドカラーはライトグレー */
	OldBC = GMBackColor(G_LGRAY);
	/* フォアグラウンドカラーは黒 */
	OldFC = GMForeColor(G_BLACK);
	/* 文字表示開始位置の設定 */
	/* "R"を描画 */
	GMShadowStrZ("R", LONGWORD(6, WS_INSIDE_Y +  7));
	/* "G"を描画 */
	GMShadowStrZ("G", LONGWORD(6, WS_INSIDE_Y + 31));
	/* "B"を描画 */
	GMShadowStrZ("B", LONGWORD(6, WS_INSIDE_Y + 55));
	/* "I"を描画 */
	GMShadowStrZ("I", LONGWORD(6, WS_INSIDE_Y + 79));

	/* フォントモードを元に戻す */
	GMFontMode(OldFM);

	/* 影付きレクタングルを表示する */
	GMBackColor(G_WHITE);
	GMShadowRect(&rcbm);
	GMBackColor(G_LGRAY);

	/* レクタングル位置の初期設定をする */
	rc.l.l_t = LONGWORD(92, WS_INSIDE_Y + 4);
	rc.l.r_b = LONGWORD(92 + 68, WS_INSIDE_Y + 4 + 20);
	/* ペンモードをセットする */
	OldPM = GMPenMode(G_PSET);

	for (i = 0; i < 3; i++) {
		/* 影付きレクタングル（スライドボリュームの枠）を描く */
		GMShadowRect(&rc);
		/* Ｙ方向だけ24ドットスライドして描画 */
		GMSlideRect(&rc, LONGWORD(0, 24));
	}
	/* バック／フォアグラウンドカラーを元に戻す */
	GMBackColor(OldBC);
	GMForeColor(OldFC);

	/* ペンモードを元に戻す */
	GMPenMode(OldPM);

	/* コントロールを描画する */
	drawPaletCtrl(pcv);
}

/******************************************************************************
 *	drawPaletCtrl():	パレット設定ウィンドウでのコントロールの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawPaletCtrl(ComVal *pcv)
{
	int cnum, cwork = 0;
	char str[16];

	static Rect rc1 = {
		68, WS_INSIDE_Y + 76, 68 + 20, WS_INSIDE_Y + 76 + 20
	};
	static Rect rc2 = {
		69, WS_INSIDE_Y + 75, 69 + 19, WS_INSIDE_Y + 75 + 19
	};

	/* パレット設定ウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[PALET]->win, G_TXT);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	/* フォントモードのセット */
	GMPenMode(G_PSET);
	/* フォントモードのセット */
	GMFontMode(G_PSET);
	/* バックグラウンドカラーは白 */
	GMBackColor(G_WHITE);
	/* フォアグラウンドカラーは黒 */
	GMForeColor(G_BLACK);

	/* 選択中のパレットデータを取得する */
	cwork = pcv->oldPaletBuf[pcv->paletNo];
	/* 文字表示開始位置の設定 */
	GMMove(LONGWORD(16 + 10, WS_INSIDE_Y + 80));

	GMDrawChar(((cwork & 0x00000001) == 0) ? '0' : '1');

	/* バックグラウンドカラーはグレー */
	GMBackColor(G_LGRAY);
	/* Ｒ（赤）データを設定する */
	cnum = (cwork >> 6) & 0x0000001f;
	CMValueSet(pcv->RGBSlvHdl[0], cnum);
	sprintf(str, "\x03%3d", cnum);
	CMTitleSet(pcv->RGBBtnHdl[0], (_LASCII)str);
	CMValueSet(pcv->RGBBtnHdl[0], cnum);

	/* Ｇ（緑）データを設定する */
	cnum = (cwork >> 11) & 0x0000001f;
	CMValueSet(pcv->RGBSlvHdl[1], cnum);
	sprintf(str, "\x03%3d", cnum);
	CMTitleSet(pcv->RGBBtnHdl[1], (_LASCII)str);
	CMValueSet(pcv->RGBBtnHdl[1], cnum);

	/* Ｂ（青）データを設定する */
	cnum = (cwork >> 1) & 0x0000001f;
	CMValueSet(pcv->RGBSlvHdl[2], cnum);
	sprintf(str, "\x03%3d", cnum);
	CMTitleSet(pcv->RGBBtnHdl[2], (_LASCII)str);
	CMValueSet(pcv->RGBBtnHdl[2], cnum);

	CMDraw(&pcv->subwinPtr[PALET]->win);
	/* 色確認用のレクタングルを表示 */
	GMAPage(G_ALLPAGE);		/* アクセスページを全ページにする */
	GMBackColor(G_THRU);
	GMShadowRect(&rc1);
	GMBackColor(G_LGRAY);
	/* パレット設定ウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[PALET]->win, G_GRP);
	/* フォアグラウンドカラーをパレット番号で設定する */
	GMForeColor(pcv->paletNo);
	/* 設定色を描画する */
	GMFillRect(&rc2);

	/* パレット設定ウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[PALET]->win, G_TXT);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
}

/******************************************************************************
 *	setPalet():	カラーパレットを１６色すべてセットする
 ******************************************************************************
 *	引数:	int *pbuff	パレットデータへのポインタ
 */
void setPalet(int *pbuff)
{
	int i;

	for (i = 0; i < 16; i++)
		GPALET(i, pbuff[i]);
}
