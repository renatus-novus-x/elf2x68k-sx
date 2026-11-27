/******************************************************************************
 *	gpsubwin.c:	サブウィンドウ関係のモジュール
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "gpaint.h"		/* このプログラム固有のヘッダファイル	*/

static	struct {			/* サブウィンドウ情報レコード	*/
	Rect winSize;			/* ウィンドウサイズ		*/
	Rect wtsize;			/* タイトルバーサイズ		*/
	Point loc;			/* 起動時の親ウィンドウに対する相対位置 */
	unsigned long prio;		/* 表示優先度 (高い <<)		*/
} subinf[SUBMAX] = {
	{				/* カラー選択ウィンドウ		*/
		{ 0, 0, 328, 73 },
		{ 0, 0, 328, WS_INSIDE_Y },
		{ 435, 5 }, 4
	}, {				/* パレット設定ウィンドウ	*/
		{ 0, 0, 164, 123 },
		{ 0, 0, 164, WS_INSIDE_Y },
		{ 0, 256 }, 3
	}, {				/* ツール選択ウィンドウ		*/
		{ 0, 0, 168, 97 },
		{ 0, 0, 168, WS_INSIDE_Y },
		{ 193, 300 }, 2
	}, {				/* ルーペウィンドウ		*/
		{ 0, 0, 403, 420 },
		{ 0, 0, 403, WS_INSIDE_Y },
		{ 361, 83 }, 1
	}
};

/******************************************************************************
 *	createSubwin():	サブウィンドウ領域（リージョン）の作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createSubwin(ComVal *pcv)
{
	int i;
	Rect rc;

	for (i = 0; i < SUBMAX; i++) {
		/* リージョンハンドルの取得 */
		pcv->subRgnHdl[i] = GMNewRgn();
		if (pcv->subRgnHdl[i] == NULL)
			return FALSE;
		/* ウィンドウリージョンの設定 */
		rc = subinf[i].winSize;
		GMRectRgn(pcv->subRgnHdl[i], &rc);
		rc.d.top = rc.d.bottom - 1;
		rc.d.right = 4;
		GMXorRectRgn(pcv->subRgnHdl[i], pcv->subRgnHdl[i], &rc);
		rc.d.left = subinf[i].winSize.d.right - 1;
		rc.d.top = 0;
		rc.d.right = subinf[i].winSize.d.right;
		rc.d.bottom = 4;
		GMXorRectRgn(pcv->subRgnHdl[i], pcv->subRgnHdl[i], &rc);
		rc = (*pcv->subRgnHdl[i])->bounds;
		GMSlideRect(&rc, subinf[i].loc.x_y);
		/* ウィンドウ表示位置を補正 */
		TSAdjustRect(&rc, &rc, 16);
		/* 補正後の座標により、サブウィンドウのリージョンを移動 */
		GMSlideRgn(pcv->subRgnHdl[i], rc.l.l_t);
	}
	/* サブウィンドウはカラー選択ウィンドウとツール選択ウィンドウのみ表示 */
	if (!openSubwin(pcv, 0))
		return FALSE;

	if (!openSubwin(pcv, 2))
		return FALSE;

	/* 成功したのでTRUEを返す */
	return TRUE;
}

/******************************************************************************
 *	openSubwin():	サブウィンドウをオープンする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウの番号
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN openSubwin(ComVal *pcv, int num)
{
	/* Sサブウィンドウを作成する */
	pcv->subwinPtr[num] = WSOpen(NULL, pcv->subRgnHdl[num], subinf[num].prio + 200);

	if (pcv->subwinPtr[num] == NULL)
		/* サブウィンドウが作成できなかったので終了する */
		return FALSE;

	/* タスクＩＤの上位ワードにサブウィンドウの通し番号を入れる(０以外) */
	pcv->subwinPtr[num]->win.taskID = LONGWORD(num + 1, TSGetID());
	if (!createSubControl(pcv, num))
		return FALSE;

	/* 成功したのでTRUEを返す */
	return TRUE;
}

/******************************************************************************
 *	createSubControl():	サブウィンドウ内のコントロールの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウの番号
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createSubControl(ComVal *pcv, int num)
{
	static Rect rcslvR = { 94, WS_INSIDE_Y + 6, 158, WS_INSIDE_Y + 22 };
	static Rect rcslvG = { 94, WS_INSIDE_Y + 30, 158, WS_INSIDE_Y + 46 };
	static Rect rcslvB = { 94, WS_INSIDE_Y + 54, 158, WS_INSIDE_Y + 70 };
	static Rect rcupdnR = { 16, WS_INSIDE_Y + 4, 90, WS_INSIDE_Y + 24 };
	static Rect rcupdnG = { 16, WS_INSIDE_Y + 28, 90, WS_INSIDE_Y + 48 };
	static Rect rcupdnB = { 16, WS_INSIDE_Y + 52, 90, WS_INSIDE_Y + 72 };
	static Rect rcbtnS = { 92, WS_INSIDE_Y + 76, 122, WS_INSIDE_Y + 95 };
	static Rect rcbtnA = { 130, WS_INSIDE_Y + 76, 160, WS_INSIDE_Y + 95 };

	static Rect rcslvX = { 62, WS_INSIDE_Y + 52, 102, WS_INSIDE_Y + 68 };
	static Rect rcslvY = { 122, WS_INSIDE_Y + 52, 162, WS_INSIDE_Y + 68 };

	/* テキストタイプに設定 */
	GMSetGraph(&pcv->subwinPtr[num]->win.graph);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	switch (num) {
	case 1:				/* パレット設定ウィンドウ	*/
		/* スライドボリューム（Ｒ）を作成する */
		pcv->RGBSlvHdl[0] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcslvR, NONTITLE, TRUE, 1, 0, 31, CI_SLDVOL << 4, 0);
		if (pcv->RGBSlvHdl[0] == NULL)
		/* スライドボリューム（Ｒ）が作成できなかったので終了する */
			return FALSE;

		/* スライドボリューム（Ｇ）を作成する */
		pcv->RGBSlvHdl[1] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcslvG, NONTITLE, TRUE, 1, 0, 31, CI_SLDVOL << 4, 0);
		if (pcv->RGBSlvHdl[1] == NULL)
		/* スライドボリューム（Ｇ）が作成できなかったので終了する */
			return FALSE;

		/* スライドボリューム（Ｂ）を作成する */
		pcv->RGBSlvHdl[2] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcslvB, NONTITLE, TRUE, 1, 0, 31, CI_SLDVOL << 4, 0);
		if (pcv->RGBSlvHdl[2] == NULL)
		/* スライドボリューム（Ｂ）が作成できなかったので終了する */
			return FALSE;

		/* 数値調整ボタン（Ｒ）を作成する */
		pcv->RGBBtnHdl[0] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcupdnR, NONTITLE, TRUE, 1, 0, 31, CI_ADJBTN << 4, 0);
		if (pcv->RGBBtnHdl[0] == NULL)
		/* 数値調整ボタン（Ｒ）が作成できなかったので終了する */
			return FALSE;

		/* 数値調整ボタン（Ｇ）を作成する */
		pcv->RGBBtnHdl[1] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcupdnG, NONTITLE, TRUE, 1, 0, 31, CI_ADJBTN << 4, 0);
		if (pcv->RGBBtnHdl[1] == NULL)
		/* 数値調整ボタン（Ｇ）が作成できなかったので終了する */
			return FALSE;

		/* 数値調整ボタン（Ｂ）を作成する */
		pcv->RGBBtnHdl[2] = CMOpen(&pcv->subwinPtr[PALET]->win,
			&rcupdnB, NONTITLE, TRUE, 1, 0, 31, CI_ADJBTN << 4, 0);
		if (pcv->RGBBtnHdl[2] == NULL)
		/* 数値調整ボタンが作成できなかったので終了する */
			return FALSE;

		/* [設定]ボタンを作成する */
		pcv->setBtnHdl = CMOpen(&pcv->subwinPtr[PALET]->win, &rcbtnS,
			(_LASCII)"\x04設定", TRUE, 1, 0, 1, CI_CHRBTN << 4, 0);
		if (pcv->setBtnHdl == NULL)
		/* [設定]ボタンが作成できなかったので終了する */
			return FALSE;

		/* [取消]ボタンを作成する */
		pcv->canBtnHdl = CMOpen(&pcv->subwinPtr[PALET]->win, &rcbtnA,
			(_LASCII)"\x04取消", TRUE, 1, 0, 1, CI_CHRBTN << 4, 0);
		if (pcv->canBtnHdl == NULL)
		/* [取消]ボタンが作成できなかったので終了する */
			return FALSE;

		/* ボタン（[設定]／[取消]）使用不可フラグがオンなら */
		if (pcv->disableBtn) {
			/* 文字ボタンをインアクティブにする */
			CMShine(pcv->setBtnHdl, C_INACTIVE);
			CMShine(pcv->canBtnHdl, C_INACTIVE);
		}
		break;
	case 2:				/* ツール選択ウィンドウ		*/
		/* スライドボリュームを作成する */
		pcv->slvHHdl = CMOpen(&pcv->subwinPtr[TOOL]->win, &rcslvX,
			NONTITLE, TRUE, 1, 1, 16, CI_SLDVOL << 4, 0);
		if (pcv->slvHHdl == NULL)
		/* スライドボリュームが作成できなかったので終了する */
			return FALSE;

		pcv->slvVHdl = CMOpen(&pcv->subwinPtr[TOOL]->win, &rcslvY,
			NONTITLE, TRUE, 1, 1, 16, CI_SLDVOL << 4, 0);
		if (pcv->slvVHdl == NULL)
		/* スライドボリュームが作成できなかったので終了する */
			return FALSE;
		break;
	}

	return TRUE;
}

/******************************************************************************
 *	msLDownSubwin(): サブウィンドウのマウスレフトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウの番号（０～３）
 *	注釈:
 *	サブウィンドウ上でマウスの左ボタンが押された場合の処理を行う。
 *	この処理でクローズボタンによる消去、サブウィンドウの移動が可能となります。
 */
void msLDownSubwin(ComVal *pcv, int num)
{
	LPoint lpt, lpos;
	Rect rc = { 0, 0, WS_CLOSE_W, WS_CLOSE_W };

	/* サブウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[num]->win, G_TXT);

	/* 現在の左上隅の座標値を保存 */
	lpos = (*pcv->subRgnHdl[num])->bounds.l.l_t;
	/* 入力座標をローカル座標系に変換する */
	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
	/* クローズボタンの位置を算出 */
	GMSlideRect(&rc, LONGWORD(subinf[num].wtsize.d.right - 14, 4));
	/* クローズボタンをチェックする */
	if (GMPtInRect(&rc, lpt)) {
		if (checkPctBtn(pcv, &rc, lpt, 1)) {
			if (num == 3) {
				/* ルーペウィンドウのクローズなら */
				if (pcv->subwinPtr[TOOL] != NULL)
					/* ツールの選択番号を変更するルーペ
					   選択前の状態に戻す */
					changeTool(pcv, pcv->lupeTool);
				else {
					pcv->toolKind = pcv->lupeTool;
					/* 拡大エリアの消去 */
					dispLupeRect(pcv);
					/* サブウィンドウの消去 */
					disposeSubwin(pcv, num);
				}
			} else
				/* サブウィンドウの消去 */
				disposeSubwin(pcv, num);
		}
	} else if (GMPtInRect(&subinf[num].wtsize, lpt)) {
		/* 押された所がタイトルバー内であれば以下の処理 */
		if (!dragSubwin(pcv, &subinf[num].winSize, lpos, lpt, num)) {
			/* サブウィンドウが作成できなかったので終了する */
			pcv->errorCode = 5; /* ドラッグできなかった	*/
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
		}
	} else {
		/*押された位置がタイトルバーでない*/
		switch (num) {
		case 0:			/* カラー選択ウィンドウ		*/
			colorMsLDown(pcv);
			break;
		case 1:			/* パレット設定ウィンドウ	*/
			paletMsLDown(pcv);
			break;
		case 2:			/* ツール選択ウィンドウ		*/
			toolMsLDown(pcv);
			break;
		case 3:			/* ルーペウィンドウ		*/
			lupeMsLDown(pcv);
			break;
		}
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
 *	dragSubwin():	サブウィンドウがマウスで動かされたときの処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		Rect *prc	サブウィンドウのレクタングルへのポインタ
 *		LPoint lpos	押されたときの左上隅の座標
 *		LPoint lpt	押されたときのポインタ座標
 *		int num		サブウィンドウの番号
 *	戻り値:	BOOLEAN		= TRUE:  正常
 *				= FALSE: 異常
 */
BOOLEAN dragSubwin(ComVal *pcv, Rect *prc, LPoint lpos, LPoint lpt, int num)
{
	Point pt, npt, dpt, pt2;
	Rect rc;

	/* ルーペの拡大範囲の移動禁止フラグをオン*/
	if (pcv->subwinPtr[LUPE] != NULL)
		pcv->moveLock = TRUE;

	/* 点線でラバーバンドを表示する */
	/* サブウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[num]->win, G_TXT);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	OldFC = GMForeColor(G_BLACK);
	OldBC = GMBackColor(G_LGRAY);
	GMInvertRect(prc, WS_RUBBERBAND);

	/* サブウィンドウの左上座標からマウスの現在位置までの距離を算出 */
	pt2.p.x = pcv->event.ev.where.p.x - (*pcv->subRgnHdl[num])->bounds.d.left;
	pt2.p.y = pcv->event.ev.where.p.y - (*pcv->subRgnHdl[num])->bounds.d.top;
	rc = *prc;
	pt.x_y = lpt;
	/* ボタンが押されたままになっていれば点線のラバーバンドを移動して表示 */
	while (EMLStill()) {
		/* マウスの現在位置を取得する */
		npt.x_y = EMMSLoc();
		/* マウスが移動された場合のみラバーバンドの移動をする */
		if (pt.x_y != npt.x_y) {
			/* ラバーバンドを消去する */
			GMInvertRect(&rc, WS_RUBBERBAND);
			/* 新なレクタングルの算出 */
			dpt.p.x = npt.p.x - pt.p.x;
			dpt.p.y = npt.p.y - pt.p.y;
			GMSlideRect(&rc, dpt.x_y);
			/* 点線でラバーバンドを描く */
			GMInvertRect(&rc, WS_RUBBERBAND);
		}
		pt = npt;
	}
	/* 離されたら終わり (ラバーバンドを消去する) */
	GMInvertRect(&rc, WS_RUBBERBAND);
	/* サブウィンドウの左上座標を求める */
	pt.p.x -= pt2.p.x;
	pt.p.y -= pt2.p.y;
	/* 新しいリージョンのセット */
	GMSlideRgn(pcv->subRgnHdl[num], pt.x_y);
	/* フォア／バックグラウンドカラーを元に戻す */
	GMForeColor(OldFC);
	GMBackColor(OldBC);
	/* 新しいリージョンをセット */
	GMSlideRect(&rc, lpos);
	(*pcv->subRgnHdl[num])->bounds = rc;

	/* サブウィンドウの廃棄 */
	disposeSubwin(pcv, num);

	/* サブウィンドウリオープン */
	if (!openSubwin(pcv, num))
		return FALSE;

	/* ルーペの拡大範囲の移動禁止フラグをオフ*/
	if (pcv->subwinPtr[LUPE] != NULL)
		pcv->moveLock = FALSE;

	return TRUE;
}

/******************************************************************************
 *	drawSubwin():	サブウィンドウの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウの番号
 */
void drawSubwin(ComVal *pcv, int num)
{
	int lastPM, lastFC, lastBC;
	Rect rc;

	/* サブウィンドウをテキストタイプでカレントグラフにする */
	setGraph(&pcv->subwinPtr[num]->win, G_TXT);

	/* ルーペウィンドウ以外ならフォアグラウンドカラーをライトグレーにして
	   サブウィンドウ全体を塗りつぶす。ルーペウィンドウならタイトルバーの
	   部分のみ塗りつぶし、さらにタートルバー以外の部分は透明にする */
	lastPM = GMPenMode(G_PSET);
	lastFC = GMForeColor(G_LGRAY);	/* フォアグラウンドカラーのセット */
	lastBC = GMForeColor(G_LGRAY);	/* バックグラウンドカラーのセット */
	/* ルーペウィンドウ以外 */
	if (num != 3)
		/* サブウィンドウを塗りつぶす */
		GMFillRect(&subinf[num].winSize);
	else
		/* サブウィンドウを塗りつぶす */
		GMFillRect(&subinf[3].wtsize);
	/* サブウィンドウの外枠を黒で描く */
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーのセット */
	rc = subinf[num].winSize;
	rc.d.right -= 1;
	rc.d.bottom -= 1;
	GMFrameRect(&subinf[num].winSize);
	GMFrameRect(&rc);

	drawSubTitleBar(pcv,num);

	/* フォア／バックグラウンドカラー、モードを元に戻す */
	GMForeColor(lastFC);
	GMBackColor(lastBC);
	GMPenMode(lastPM);
}

/******************************************************************************
 *	drawSubTitleBar():	サブウィンドウのタイトルの描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウ番号
 */
void drawSubTitleBar(ComVal *pcv, int num)
{
	int lastAP;
	Rect rc;

	/* アクセスページを０と１ページにする */
	lastAP = GMAPage(G_PAGE0 | G_PAGE1);
	GMForeColor(G_DGRAY);
	rc.l.l_t = LONGWORD(1, 1);
	rc.l.r_b = LONGWORD(subinf[num].wtsize.d.right - 2, 17);
	GMFillRect(&rc);
	GMForeColor(G_WHITE);
	rc.l.r_b = LONGWORD(3, 16);
	GMFillRect(&rc);
	rc.l.l_t = LONGWORD(3, 1);
	rc.l.r_b = LONGWORD(subinf[num].wtsize.d.right - 2, 3);
	GMFillRect(&rc);
	GMForeColor(G_DGRAY);
	rc.l.l_t = LONGWORD(2, 15);
	rc.d.bottom = 18;
	GMFillRect(&rc);
	GMForeColor(G_BLACK);
	rc.l.l_t = LONGWORD(subinf[num].wtsize.d.right - 3, 2);
	rc.d.right++;
	rc.d.bottom--;
	GMFillRect(&rc);
	rc.l.l_t = LONGWORD(1, 16);
	rc.d.right -= 2;
	GMFillRect(&rc);
	rc.l.l_t = LONGWORD(3, 15);
	rc.d.bottom--;
	GMFillRect(&rc);

	/* クローズボタンの描画 */
	GMPutRImg(*pcv->tlBtnImg[16], LONGWORD(subinf[num].wtsize.d.right - 14, 4));
	GMAPage(lastAP);
}

/******************************************************************************
 *	dispSubwin():	すべてのサブウィンドウを表示／非表示にする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		BOOLEAN dsp	表示／非表示フラグ
 *				= TRUE:  表示
 *				= FALSE: 非表示
 */
void dispSubwin(ComVal *pcv, BOOLEAN dsp)
{
	int i;

	for (i = 0; i < SUBMAX; i++)
		if (pcv->subwinPtr[i] != NULL) {
			if (dsp)
				/* 表示要求なら、サブウィンドウを表示する */
				WSEnlist(pcv->subwinPtr[i]);
			else
				/* 非表示要求なら、サブウィンドウを非表示中にする */
				WSDelist(pcv->subwinPtr[i]);
		}
}

/******************************************************************************
 *	disposeSubwin():	サブウィンドウを廃棄する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		サブウィンドウの番号
 */
void disposeSubwin(ComVal *pcv, int num)
{
	switch (num) {
	case 1:				/* パレット設定ウィンドウ	*/
	case 2:				/* ツール選択ウィンドウ		*/
		CMKill(&pcv->subwinPtr[num]->win); /* コントロールを廃棄する */
		break;
	case 3:				/* ルーペウィンドウ		*/
		pcv->moveLock = TRUE;	/*拡大範囲の移動禁止フラグをオン */
		break;
	}
	/* サブウィンドウの廃棄 */
	WSDispose(pcv->subwinPtr[num]);

	/* ポインタをクリアする */
	pcv->subwinPtr[num] = NULL;
}
