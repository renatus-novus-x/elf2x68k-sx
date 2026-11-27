/******************************************************************************
 *	gpcolor.c:	カラー選択ウィンドウ関係のモジュール
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include "gpaint.h"		/* このプログラム固有のヘッダファイル	*/

Rect pb1size = { 0, 0, 20, 20 };

/******************************************************************************
 *	colorMsLDown():	カラー選択ウィンドウでのマウス左ダウン処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void colorMsLDown(ComVal *pcv)
{
	int sno, kind;
	unsigned long DblClickT;

	kind = selectPalet(pcv, &sno);
	switch (kind) {			/* 何かが選択された		*/
	case 0:				/* 色アイコンが選択された	*/
		/* 現在選択されている色と同じ色が選択されたか？ */
		if (sno == pcv->paletNo) {
			/* ダブルクリックの既定値を取り出す */
			DblClickT = EMDClickGet();
			/* ダブルクリック既定時間の範囲内であり、
			   サブウィンドウが作成されていなければ */
			if (pcv->event.ts.when <= pcv->clickTime + DblClickT
			 && pcv->subwinPtr[PALET] == NULL) {
				/* パレット設定ウィンドウの表示 */
				if (!openSubwin(pcv, PALET))
					/* サブウィンドウが作成できなかったので
					   終了する */
					DMError(D_CONFIRM, "サブウィンドウがオープンできません。");
			} else
				/* マウスレフトダウンイベント発生時の時間をセットする */
				pcv->clickTime = pcv->event.ts.when;
			break;
		}
		/* 現在選択されている色と違う色が選択された */
		/* この処理は下に続きます */
	case 1:
		/* 設定された内容に変更する */
		changePalet(pcv, sno, kind);
		break;
	case 2:
		if (sno != pcv->foreBack && pcv->ptrnUse)
			/* 設定された内容に変更する */
			changePalet(pcv, sno, kind);
		break;
	case 3:
		if (sno != pcv->ptrnNo && pcv->ptrnUse)
			/* 設定された内容に変更する */
			changePalet(pcv, sno, kind);
		break;
	}

}

/******************************************************************************
 *	drawColorWnd():	カラー選択ウィンドウの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawColorWnd(ComVal *pcv)
{
	int i;
	Rect rc;

	drawSubwin(pcv, COLOR);		/* サブウィンドウを描画する	*/

	/* カラー選択ウィンドウをカレントグラフにする */
	GMSetGraph(&pcv->subwinPtr[COLOR]->win.graph);

	/* ペンモードを塗りつぶしに設定する */
	GMPenMode(G_PSET);
	for (i = 0; i < 16; i++) {
		/* カラー選択ウィンドウをテキストタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);

		GMAPage(G_ALLPAGE);	/* アクセスページを全ページにする */
		calcColorPctBtn(i, &rc);
		GMPutRImg(*pcv->plBtnImg[1], rc.l.l_t);
		if (i == pcv->paletNo)
			revFrameRect(&rc);

		/* カラー選択ウィンドウをグラフィックタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_GRP);
		/* フォアグラウンドカラーをパレット番号で設定する */
		GMForeColor(i);
		/* パレットの色でレクタングルを塗りつぶす */
		GMFillRect(&rc);
	}
	/* ペンパターンのイメージを描画する */
	drawPenPtnImg(pcv);
}

/******************************************************************************
 *	drawPenPtnImg():	ペンパターンのイメージをウィンドウに描画する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawPenPtnImg(ComVal *pcv)
{
	int i;
	Rect rc;

	/* テキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);

	/* ペンパターンの使用フラグがオフか？ */
	if (!pcv->ptrnUse) {
		/* アクセスページを０～２ページにする */
		GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);
		/* パターン ON/OFFのボタン */
		GMPutRImg(*pcv->tlBtnImg[15], LONGWORD(4, WS_INSIDE_Y + 26));

		/* ペンパターンの使用フラグがオフなら使用不可のボタンを描く */
		for (i = 0; i < 2; i++) {
			/* 枠を凸型のビットイメージで表示 */
			calcFBPctBtn(i, &rc);
			/* アクセスページを全ページにする */
			GMAPage(G_ALLPAGE);
			GMForeColor(G_LGRAY);
			GMFillRect(&rc);
			plusRectImg(pcv->plBtnImg[2], 0, 0, rc.l.l_t, 2);
		}
		/* テキストタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		for (i = 0; i < 12; i++) {
			calcTilePctBtn(i, &rc);
			/* ペンパターンの使用フラグがオフなら使用不可のボタン
			   を描画する */
			plusRectImg(pcv->tlBtnImg[14], pcv->tileImg[i], LONGWORD(2, 2), rc.l.l_t, 2);
		}

	/* ペンパターンの使用フラグがオンのとき */
	} else {

		/* ペンパターンON/OFF領域の描画を行う */
		/* アクセスページを０～２ページにする */
		GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);
		/* パターン ON/OFFのボタン */
		GMPutRImg(*pcv->tlBtnImg[15], LONGWORD(4, WS_INSIDE_Y + 26));

		GMAPage(G_ALLPAGE);	/* アクセスページを全ページにする */
		/* フォア／バックグラウンドカラー設定アイコンの描画を行う */
		drawFBBtn(pcv);

		/* テキストタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		/* ペンパターンイメージボタンの描画位置の初期設定をする */
		for (i = 0; i < 12; i++) {
			calcTilePctBtn(i, &rc);
			plusRectImg(pcv->tlBtnImg[14], pcv->tileImg[i], LONGWORD(2, 2), rc.l.l_t, 0);
			if (i == pcv->ptrnNo)
				revFrameRect(&rc);
		}
	}
}

/******************************************************************************
 *	drawFBBtn():	フォア／バックグラウンドカラー設定アイコンの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawFBBtn(ComVal *pcv)
{
	int i;
	Rect rc;

	/* ペンモードを塗りつぶしに設定する */
	GMPenMode(G_PSET);
	for (i = 0; i < 2; i++) {
		/* テキストタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);
		GMAPage(G_ALLPAGE);	/* アクセスページを全ページにする */
		calcFBPctBtn(i, &rc);
		GMPutRImg(*pcv->plBtnImg[0], rc.l.l_t);
		if (i == pcv->foreBack)
			revFrameRect(&rc);

		/* グラフィックタイプでカレントグラフにする */
		setGraph(&pcv->subwinPtr[COLOR]->win, G_GRP);
		/* 描画色を設定する */
		GMForeColor(pcv->ptrnColor[i]);
		/* パレットの色で楕円を塗りつぶす */
		GMFillOval(&rc);
	}
}

/******************************************************************************
 *	selectPalet():	色・パターンの選択状態をチェックする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int *pnum	選択された番号
 *	戻り値:	int		= 0: パレット色が選択
 *				= 1: ペンパターンON/OFFが選択
 *				= 2: フォア／バックグラウンドカラー切替えが選択
 *				= 3: パターンが選択
 *				< 0: 選択なし
 */
int selectPalet(ComVal *pcv, int *pnum)
{
	int i;
	LPoint lpt;
	Rect rc;

	/* テキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);

	/* 入力座標をローカル座標系に変換する */
	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);

	*pnum = -1;
	/* 押された所がカラー選択アイコンの部分か調べる */
	for (i = 0; i < 16; i++) {
		calcColorPctBtn(i, &rc);
		if (GMPtInRect(&rc, lpt)) {
			*pnum = i;	/* 選択されたパレット番号をセット */
			return 0;	/* カラー選択アイコンが選択された */
		}
	}
	/* 押された所がペンパターンON/OFFアイコンの部分か調べる */
	rc.l.l_t = LONGWORD(4, WS_INSIDE_Y + 26);
	rc.l.r_b = LONGWORD(4 + 20, WS_INSIDE_Y + 26 + 20);
	if (GMPtInRect(&rc, lpt))
		/* ボタンが離されるまで押された表示 */
		if (checkPctBtn(pcv, &rc, lpt, 0))
			return 1;	/* ペンパターンON/OFFが選択された */

	/* 押された所が、フォア／バックグラウンドカラー設定アイコンの部分か
	   調べる */
	for (i = 0; i < 2; i++) {
		calcFBPctBtn(i, &rc);
		if (GMPtInRect(&rc, lpt)) {
			/* フォア／バックグラウンドカラーの種別をセットする */
			*pnum = i;
			/* フォア／バックグラウンドカラー設定が選択された */
			return 2;
		}
	}

	/* 押された所がペンパターン選択アイコンの部分か調べる */
	for (i = 0; i < 12; i++) {
		calcTilePctBtn(i, &rc);
		if (GMPtInRect(&rc, lpt)) {
			*pnum = i;
			return 3;	/* 選択された種類の番号を返す */
		}
	}

	return -1;
}

/******************************************************************************
 *	changePalet():	現在選択中のパレット番号を変更する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		今回の選択番号
 *		int kind	選択された項目の種別
 */
void changePalet(ComVal *pcv, int num, int kind)
{
	Rect rc;
	Rect rcf;

	/* テキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[COLOR]->win, G_TXT);

	switch (kind) {
	case 0:				/* カラー選択アイコン	*/
		/* 前回選択されていたカラーの元に戻す */
		calcColorPctBtn(pcv->paletNo, &rcf);
		revFrameRect(&rcf);

		/* 今回選択されたカラーのフレームを反転 */
		calcColorPctBtn(num, &rcf);
		revFrameRect(&rcf);
		/* 選択されたカラーの番号をセットする */
		pcv->paletNo = num;

		if (pcv->ptrnUse) {
		/* ペンパターン使用フラグがオンのとき */
			/* ペンパターン使用時のフォア／バックグラウンドカラーを
			   セットする */
			pcv->ptrnColor[pcv->foreBack] = num;
			/* フォア／バックグラウンドカラー設定アイコンを描画
			   する */
			drawFBBtn(pcv);
		}

		/* パレット設定ウィンドウが表示されているか？ */
		if (pcv->subwinPtr[PALET] != NULL) {
			/* パレット設定ウィンドウをカレントグラフにする */
			GMSetGraph(&pcv->subwinPtr[PALET]->win.graph);
			/* コントロールを描画しなおす */
			drawPaletCtrl(pcv);
		}
		break;
	case 1:				/* ペンパターンON/OFFアイコン	*/
		/* ペンパターンの使用フラグを逆にする */
		pcv->ptrnUse = !pcv->ptrnUse;
		/* ペンパターン関係のアイコンを描画する */
		drawPenPtnImg(pcv);
		break;
	/* フォア／バックグラウンドカラー設定アイコン */
	case 2:
		/* フォア／バックグラウンドカラーの選択状態をセットする */
		pcv->foreBack = num;
		/* フォア／バックグラウンドカラー設定アイコンを描画する */
		drawFBBtn(pcv);
		break;
	case 3:				/* ペンパターン選択アイコン	*/
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		/* 前回選択されていたパターンのフレームを元に戻す */
		calcTilePctBtn(pcv->ptrnNo, &rc);
		revFrameRect(&rc);

		/* 今回選択されたパターンのフレームを反転 */
		calcTilePctBtn(num, &rc);
		revFrameRect(&rc);
		/* 選択されたパターンの番号をセットする */
		pcv->ptrnNo = num;
		break;
	}
}

/******************************************************************************
 *	calcColorPctBtn():	ピクチャーボタンの位置を算出（カラーウィンドウ）
 ******************************************************************************
 *	引数:	int no		表示するボタン番号(0～15)
 *		Rect *rc	表示位置のレクタングルを格納するポインタ
 */
void calcColorPctBtn(int no, Rect *prc)
{
	*prc = pb1size;
	GMSlideRect(prc, LONGWORD(4 + no * 20, WS_INSIDE_Y + 2));
}

/******************************************************************************
 *	calcTilePctBtn():	ピクチャーボタンの位置を算出(タイルパターン用)
 ******************************************************************************
 *	引数:	int no		表示するボタン番号(0～11)
 *		Rect *rc	表示位置のレクタングルを格納するポインタ
 */
void calcTilePctBtn(int no, Rect *prc)
{
	*prc = pb1size;
	GMSlideRect(prc, LONGWORD(4 + 80 + no * 20, WS_INSIDE_Y + 26));
}

/******************************************************************************
 *	calcFBPctBtn():	ピクチャーボタンの位置を算出(フォア・バック用)
 ******************************************************************************
 *	引数:	int no		表示するボタン番号(0～1)
 *		Rect *rc	表示位置のレクタングルを格納するポインタ
 */
void calcFBPctBtn(int no, Rect *prc)
{
	static Rect pb2size = { 0, 0, 20, 14 };

	*prc = pb2size;
	GMSlideRect(prc, LONGWORD(4 + 30 + no * 20, WS_INSIDE_Y + 26 + 6));
}
