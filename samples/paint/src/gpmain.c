/******************************************************************************
 *	gpmain.c:	グラフィックペイント
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	このサンプルソースは、グラフマンを使用してイメージ描画を行うサンプルで
 *	"イメージ編集.x"を基本にさらに色々な機能を付け足しています。
 *	付け足した機能の主なものは、ペンパターンの使用、カラーパレットの変更、
 *	拡大編集、そしてファイの保存、ファイルのロードなどです。
 *	ファイル入出力時には、疑似ダイアログを使用してファイル名の入力を促して
 *	います。
 *	また、いつでもメニューより絵のサイズの設定疑似ダイアログを表示すること
 *	によって、絵のサイズを変更することができます。
 *	リージョン関係の関数も"イメージ編集.x"では、使用してないものも数ありま
 *	すので参考になると思います。
 *
 *	使用方法:
 *	"ペイント.x"を実行すると、まず、絵のサイズの初期値（８０×２５６）と同
 *	じ大きさのウィンドウが開かれます。
 *	初期化が終るとディスクトップ上にカラー選択ウィンドウ、ツール選択ウィン
 *	ドウが表示され描画ウィンドウに絵を描くことができます。
 *	起動時のツールは、ペンとなっています。
 *	また、コマンドライン上で"キャンバス.x"で使用している PIX形式のファイル
 *	を指定することによりそのファイルの絵を表示することができます。
 *	起動後に PIX形式のファイルをドラッグしてくることによっても同様に表示可
 *	能です。
 *	詳しい使用方法については、このプログラムの仕様書でもある"gpaint.doc"を
 *	読むようにしてください。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <console.h>		/* コンソール系マネージャを利用するときに必要 */
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "gpaint.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

int OldFC;
int OldBC;
int OldPM;
Point OldPS;
int OldFM;

int PaletOrg[16] = {
	     0, 0x5294, 0x0020, 0x003e, 0x0400, 0x07c0, 0x0420, 0x07fe,
	0x8000, 0xf800, 0x8020, 0xf83e, 0x8400, 0xffc0, 0xad6a, 0xfffe
};

/******************************************************************************
 *	main():		メイン関数
 ******************************************************************************
 */
int main(int argc, char **argv)
{
	ComVal cv;			/* 共通変数			*/

	cv.argc = argc;
	cv.argv = argv;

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
	BitImg *wPtr;

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* 変数の初期化を行う */
	initVal(pcv);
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

	if (!createOffScreen(pcv)) {	/* オフスクリーンを作成する	*/
		pcv->errorCode = 9;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createSubwin(pcv)) {	/* サブウィンドウを作成する	*/
		pcv->errorCode = 5;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* ブラシのビットイメージを１プレーンで保存 */
	wPtr = (*pcv->penImg[pcv->toolStat[2]])->data;
	memcpy(pcv->brushImg, wPtr, 32);

	/* 直後にアクティベートイベントが発生するのでそのために一度リストから
	   削除する */
	dispSubwin(pcv, 0);		/* サブウィンドウをリストから外す */

	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	/* フォア／バックグラウンドカラーを設定する */
	GMForeColor(15);
	GMBackColor(15);

	WMShow(pcv->windowPtr);		/* ウィンドウを表示する		*/
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	initVal():	各変数の初期化を行う
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void initVal(ComVal *pcv)
{
	int i;

	pcv->windowPtr = NULL;		/* ウィンドウポインタ	*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ	*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク	*/
	pcv->errorCode = 0;		/* エラーコード		*/
	pcv->endFlag = FALSE;		/* 終了フラグ		*/
	pcv->offBitsHdl[0] = NULL;
	pcv->offBitsHdl[1] = NULL;
	pcv->wkBitsHdl = NULL;
	pcv->resMap = NULL;
	pcv->offGraphOK = FALSE;
	pcv->wkGraphOK = FALSE;

	strcpy(pcv->fileName, "未設定.PIX");
	checkDrive(pcv->fileName, 2, 0);
	for (i = 0; i < SUBMAX; i++) {
		/* サブウィンドウのリージョンハンドルをヌルクリア */
		pcv->subRgnHdl[i] = NULL;

		/* サブウィンドウポインタをヌルクリア */
		pcv->subwinPtr[i] = NULL;
	}

	pcv->clickTime = 0;		/* マウス左ボタンのクリック時刻	*/
	pcv->toolKind = 0;		/* ツールの種類			*/
	/* 選択されているツールボタンの種類 */
	pcv->toolStat[0] = 1;		/* ペンが選択されているとき	*/
	pcv->toolStat[1] = 2;		/* 塗りつぶしが選択されているとき */
	pcv->toolStat[2] = 0;		/* ブラシが選択されているとき	*/
	pcv->toolStat[3] = 0;		/* 消しゴムが選択されているとき	*/
	pcv->toolStat[4] = 0;		/* ルーペが選択されているとき	*/
	/* ルーペのモードボタンの表示状態（倍率）*/
	pcv->lupeStat = 0;
	pcv->moveLock = TRUE;		/* ルーペの拡大範囲の移動禁止フラグ */
	pcv->paletNo = 3;		/* パレット番号の初期値は３	*/
	pcv->ptrnNo = 1;		/* パターン番号の初期値は１	*/
	/* ペンパターン色のフォア／バックグラウンドカラー切り替えフラグ */
	pcv->foreBack = 0;
	/* ペンパターン色のフォアグラウンドカラー */
	pcv->ptrnColor[0] = 3;
	/* ペンパターン色のバックグラウンドカラー */
	pcv->ptrnColor[1] = 15;
	pcv->ptrnUse = FALSE;		/* パターン使用フラグの初期値は０ */
	pcv->penSize.x_y = LONGWORD(1, 1); /* 描画用ペンサイズ初期値	*/
	pcv->brushSize.x_y = LONGWORD(16, 16); /* 描画用ブラシサイズ初期値 */
	/* ラウンドレクタングルに使用する半径 */
	pcv->radius.x_y = LONGWORD(20, 20);
	/* ボタン（[設定]／[取消]）使用不可フラグ ON */
	pcv->disableBtn = TRUE;
	pcv->lupeRate = 4;		/* 拡大比率 = ×4		*/
	pcv->lupeTool = 0;		/* ルーペ使用前のツールの種類の保存 */
	pcv->undoFlag = FALSE;		/* UNDOは無し			*/
	/* オフスクリーン用ビッツのインデックス */
	pcv->offIdx = 0;
	pcv->editFlag = FALSE;		/* 編集フラグ			*/
	pcv->fileMode = 0;		/* ファイル入出力モード		*/
	pcv->sizeDlg = 0;		/* サイズ変更疑似ダイアログは非表示 */
	pcv->rcLupe.l.l_t = 0;		/* 拡大範囲のレクタングル	*/
	pcv->rcLupe.l.r_b = LONGWORD(100, 100);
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
	LASCII wTitle;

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

	/* ファイル名をタイトルに設定する */
	wTitle[0] = sprintf((char *) &wTitle[1], "%s %s", WINTITLE, pcv->fileName);
	pcv->windowPtr = WMOpen(	/* ウィンドウをオープンする	*/
		NULL,			/* ウィンドウポインタを確保する	*/
		&rc,			/* ウィンドウの表示位置		*/
		wTitle,			/* ウィンドウタイトル		*/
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
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	カーソルの点滅表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	/* ファイル入出力疑似ダイアログが表示されていたら */
	if (pcv->fileMode != 0) {
		/* メインウィンドウをテキストタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_TXT);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		OldPM = GMPenMode(G_PSET); /* ペンモードはPSET */
		OldFM = GMFontMode(G_PSET); /* フォントモードはPSET */
		/* フォアグラウンドカラーを黒にする */
		OldFC = GMForeColor(G_BLACK);
		/* バックグラウンドカラーを白にする */
		OldBC = GMBackColor(G_WHITE);

		/* カーソルを点滅させる */
		TMEventW(pcv->fTEditHdl, &pcv->event);

		GMPenMode(OldPM);	/* ペンモードを元に戻す		*/
		GMFontMode(OldFM); /* フォントモードを元に戻す	*/
		GMForeColor(OldFC);	/* フォアグラウンドカラーを元に戻す */
		GMBackColor(OldBC);	/* バックグラウンドカラーを元に戻す */
	}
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
	int num, i;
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
			if (pcv->editFlag) { /* 編集したか？		*/
				num = DMError(D_EXEC, "現在までの編集結果を破棄します。");
				if (num == 2)
					break;
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			/* メインウィンドウをカレントグラフにする */
			GMSetGraph(&pcv->windowPtr->graph);
			lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
			/* ファイル入出力ダイアログ表示中か？ */
			if (pcv->fileMode > 0)
				checkFileDlg(pcv, lpt);
			/* サイズ設定ダイアログ表示中か？ */
			else if (pcv->sizeDlg > 0)
				checkSizeDlg(pcv);
			/* ウィンドウがアクティブか？ */
			else if (pcv->activeFlag) {
				/* マウス左ボタンが押されたときの描画処理 */
				switch (pcv->toolKind) {
				case 0:	/* ペン				*/
				case 1:	/* 塗りつぶし			*/
					switch (pcv->toolStat[pcv->toolKind]) {
					case 1:
						if (pcv->toolKind == 0)
							/* 鉛筆 */
							paintPen(pcv, lpt);
						else
							/* 同じ色の領域の塗りつぶし */
							paintOfDomain(pcv, lpt);
						break;
					case 5:	/* リージョン		*/
						paintRgn(pcv, lpt);
						break;
					default:
						/* 直線、長方形、面取り長方形、楕円 */
						paintFig(pcv, lpt);
						break;
					}
					break;
				case 2:	/* ブラシ			*/
				case 3:	/* 消しゴム			*/
					paintBrush(pcv, lpt);
					break;
				case 4:	/* ルーペ			*/
					/* ルーペの拡大範囲が移動できるなら*/
					if (!pcv->moveLock)
						moveLupeRect(pcv, lpt);
					break;
				}
			}
			break;
		}
	} else {
		for (i = 0; i < SUBMAX; i++) {
			/* イベントがサブウィンドウか？ */
			if (pcv->subwinPtr[i] != NULL
			 && pcv->event.ev.whom.win == &pcv->subwinPtr[i]->win) {
				/* サブウィンドウ用のイベント処理を行う */
				msLDownSubwin(pcv, i);
				break;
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
	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1)) {
		/* ファイル入出力疑似ダイアログが表示されているか？ */
		if (pcv->fileMode != 0) {
			/* メインウィンドウをテキストタイプでカレントグラフ
			   にする */
			setGraph(pcv->windowPtr, G_TXT);
			/* アクセスページを０と１ページにする */
			GMAPage(G_PAGE0 | G_PAGE1);
			/* フォントモードをPSETにする */
			OldFM = GMFontMode(G_PSET);
			/* フォアグラウンドカラーを黒にする */
			OldFC = GMForeColor(G_BLACK);
			/* バックグラウンドカラーを白にする */
			OldBC = GMBackColor(G_WHITE);
			/* ポップアップメニュー処理 */
			TMEventW(pcv->fTEditHdl, &pcv->event);
			GMFontMode(OldFM); /* フォントモードを元に戻す */
			/* フォアグラウンドカラーを元に戻す */
			GMForeColor(OldFC);
			/* バックグラウンドカラーを元に戻す */
			GMBackColor(OldBC);
		} else
			selectMenu(pcv); /* メニューの作成と選択処理を行う */
	}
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

	static char *menuItem[13] = {	/* メニューアイテム		*/
		"取り消し,",
		"~ ,",
		"カラー選択ウィンドウを開く,",
		"ツール選択ウィンドウを開く,",
		"~ ,",
		"保存,",
		"読み込み,",
		"~ ,",
		"UNDOを使用",
		"絵のサイズ変更",
		"する,",
		"しない,"
	};

	/* メニュー定義文字列の作成 */
	str[0] = 0;
	if (!pcv->undoFlag)		/* UNDOを使用しないか？		*/
		strcat(str, "~");	/* 選択できなくする		*/
	strcat(str, menuItem[0]);	/* 取り消し			*/
	strcat(str, menuItem[1]);	/* 空白行			*/
	/* カラー選択ウィンドウが表示されているか？ */
	if (!pcv->activeFlag || pcv->subwinPtr[COLOR] != NULL)
		strcat(str, "~");	/* 選択できなくする		*/
	strcat(str, menuItem[2]);	/* カラー選択ウィンドウ		*/
	/* ツール選択ウィンドウが表示されているか？ */
	if (!pcv->activeFlag || pcv->subwinPtr[TOOL] != NULL)
		strcat(str, "~");	/* 選択できなくする		*/
	strcat(str, menuItem[3]);	/* ツール選択ウィンドウ		*/
	strcat(str, menuItem[4]);	/* 空白行			*/
	if (!pcv->editFlag)		/* まだ編集されてないか？	*/
		strcat(str, "~");	/* 選択できなくする		*/
	strcat(str, menuItem[5]);	/* 保存				*/
	strcat(str, menuItem[6]);	/* 読み込み			*/
	strcat(str, menuItem[7]);	/* 空白行			*/
	strcat(str, menuItem[8]);	/* UNDOを使用			*/
	strcat(str, ((!pcv->undoFlag) ? menuItem[10] : menuItem[11]));
	strcat(str, menuItem[9]);	/* 絵のサイズ変更		*/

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
	case 1:				/* 取り消し			*/
		execUndo(pcv);		/* UNDO の処理を行う		*/
		break;
	case 3:				/* カラー選択ウィンドウを開く	*/
		/* カラー選択ウィンドウが作成されていないか？ */
		if (pcv->subwinPtr[COLOR] == NULL) {
			/* カラー選択ウィンドウの表示 */
			if (!openSubwin(pcv, COLOR)) {
				pcv->errorCode = 5; /* 作成できなかった	*/
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
			}
		}
		break;
	case 4:				/* ツール選択ウィンドウを開く	*/
		/* ツール選択ウィンドウが作成されていないか？ */
		if (pcv->subwinPtr[TOOL] == NULL) {
			/* ツール選択ウィンドウの表示 */
			if (!openSubwin(pcv, 2)) {
				pcv->errorCode = 5; /* 作成できなかった	*/
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
			}
		}
		break;
	case 6:
	case 7:
		if (pcv->sizeDlg > 0) {
			/* サイズ設定の疑似ダイアログを消去する */
			changePicSize(pcv, 0);
			/* メインウィンドウをカレントグラフにする */
			GMSetGraph(&pcv->windowPtr->graph);
		}
		/* ファイル入出力の疑似ダイアログを表示させる */
		if (preperaFInOut(pcv)) {
			pcv->fileMode = num - 5;
			dispEseDlg(pcv, 0);
		} else {
			DMError(D_CONFIRM, "疑似ダイアログが作成できません。");
			dispLupeRect(pcv); /* 拡大レクタングルを表示する */
		}
		break;
	case 9:				/* アンドゥのオンオフを設定する	*/
		changeUndo(pcv);
		break;
	/* 絵のサイズ設定の疑似ダイアログを表示させる */
	case 10:
		if (createSizeSetCtrl(pcv))
			dispEseDlg(pcv, 1);
		else {
			DMError(D_CONFIRM, "疑似ダイアログが作成できません。");
			dispLupeRect(pcv); /* 拡大レクタングルを表示する */
		}
		break;
	}
}

/******************************************************************************
 *	keyDownEvent():	キーダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	キーの入力と、OPT.1+'Q'キーでの終了処理を行う。
 */
void keyDownEvent(ComVal *pcv)
{
	int shortCut;			/* ショートカットキー		*/
	int num;
	int lastFC, lastBC, lastPM, lastFM;

	if (pcv->event.ev.how & KS_OPT1) { /* OPT.1キーが押されたか？	*/
		/* キー入力した文字を大文字に変換する */
		shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
		if (shortCut == 'Q') {	/* 終了か？			*/
			if (pcv->editFlag) { /* 編集したか？		*/
				num = DMError(D_EXEC, "現在までの編集結果を破棄します。");
				if (num == 2) /* [取消]ボタン		*/
					return; /* 終了しない		*/
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
		}
	/* ファイル入出力疑似ダイアログが表示されているか？ */
	} else if (pcv->fileMode != 0) {
		/* メインウィンドウをテキストタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_TXT);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		lastPM = GMPenMode(G_PSET); /* ペンモードはPSET */
		lastFM = GMFontMode(G_PSET); /* フォントモードはPSET	*/
		lastFC = GMForeColor(G_BLACK); /* フォアグラウンドカラーは黒 */
		lastBC = GMBackColor(G_WHITE); /* バックグラウンドカラーは白 */

		switch (pcv->event.ev.whom.key.ascii) {
		case '\r':		/* リターンキーかENTERキー	*/
			execFileDlg(pcv, 1); /* [実行]ボタンと同じ処理を行う */
			break;
		case '\x1b':		/* ESCキー			*/
			execFileDlg(pcv, 2); /* [取消]ボタンと同じ処理を行う */
			break;
		default:
			if (pcv->event.ev.whom.key.code != 0)
				/* １文字入力する */
				TMEventW(pcv->fTEditHdl, &pcv->event);
			break;
		}
		/* メインウィンドウをテキストタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_TXT);
		GMPenMode(lastPM);	/* ペンモードを元に戻す		*/
		GMFontMode(lastFM);	/* フォントモードを元に戻す	*/
		GMForeColor(lastFC);	/* フォアグラウンドカラーを元に戻す */
		GMBackColor(lastBC);	/* バックグラウンドカラーを元に戻す */
	/* 絵のサイズ設定疑似ダイアログが表示されているか？ */
	} else if (pcv->sizeDlg != 0) {
		switch (pcv->event.ev.whom.key.ascii) {
		case '\r':		/* リターンキーかENTERキー	*/
					/* [実行]ボタンと同じ処理を行う	*/
			changePicSize(pcv, 1);
			break;
		case '\x1b':		/* ESCキー			*/
					/* [取消]ボタンと同じ処理を行う	*/
			changePicSize(pcv, 0);
			break;
		default:
			/* UNDOキーが押されたか？ */
			if (pcv->event.ev.whom.key.code == K_UNDO)
				execUndo(pcv); /* UNDOの処理を行う */
			break;
		}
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
		/* メインウィンドウをテキストタイプでカレントグラフにする */
		setGraph(pcv->windowPtr, G_TXT);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		OldPM = GMPenMode(G_PSET);
		/* フォアグラウンドカラーを黒にする */
		OldFC = GMForeColor(G_BLACK);
		/* バックグラウンドカラーを白にする */
		OldBC = GMBackColor(G_WHITE);
		/* ファイル入出力疑似ダイアログが表示されていたら */
		if (pcv->fileMode > 0)
			TMCaret(pcv->fTEditHdl, 0); /* カーソルを消去する */

		GMForeColor(OldFC);	/* フォアグラウンドカラーを元に戻す */
		GMBackColor(OldBC);	/* バックグラウンドカラーを元に戻す */
		GMPenMode(OldPM);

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
				switch (i) {
				case 0:
					drawColorWnd(pcv);
					break;
				case 1:
					drawPaletWnd(pcv);
					break;
				case 2:
					drawToolWnd(pcv);
					break;
				case 3:
					drawLupeWnd(pcv);
					break;
				case 4:
					break;
				}
				/* アップデートを終了する */
				WMUpdtOver(&pcv->subwinPtr[i]->win);
				break;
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
	Rect rc;

	/* メインウィンドウをテキストタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_TXT);
	GMAPage(G_PAGE0 | G_PAGE1);	/* アクセスページを０と１ページにする */
	OldPM = GMPenMode(G_PSET);

	/* フォアグラウンドカラーをライトグレーにする */
	OldFC = GMForeColor(G_LGRAY);
	/* ウィンドウが絵よりも大きいと */
	if (pcv->pictSize.d.right < 340) {
		rc = pcv->nowWinSize;
		rc.d.left = pcv->pictSize.d.right;
		/* ライトグレーでウィンドウを塗りつぶす */
		GMFillRect(&rc);
	}
	if (pcv->pictSize.d.bottom < 120) {
		rc = pcv->nowWinSize;
		rc.d.top = pcv->pictSize.d.bottom;
		/* ライトグレーでウィンドウを塗りつぶす */
		GMFillRect(&rc);
	}
	GMForeColor(OldFC);
	GMPenMode(OldPM);

	/* 拡大レクタングルを表示する */
	dispLupeRect(pcv);

	/* ファイル入出力疑似ダイアログが表示されていたら */
	if (pcv->fileMode > 0)
		dispEseDlg(pcv, 0);
	/* サイズ設定疑似ダイアログが表示されていたら */
	else if (pcv->sizeDlg > 0)
		dispEseDlg(pcv, 1);

	/* ウィンドウ全体を描き直す */
	/* メインウィンドウをグラフィックタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_GRP);
	/* オフスクリーン用ビッツをロックする */
	GMLockBits(pcv->offBitsHdl[pcv->offIdx]);
	/* ビットマップをセットする */
	pcv->offGraph.bmap = &(*pcv->offBitsHdl[pcv->offIdx])->bmap;

	/* 指定のレクタングルの部分をオフスクリーンからコピーする */
	GMTransImg(&(*pcv->offBitsHdl[pcv->offIdx])->bmap, pcv->windowPtr->graph.bmap, &pcv->pictSize, &pcv->pictSize);

	/* オフスクリーン用ビッツをアンロックする */
	GMUnlockBits(pcv->offBitsHdl[pcv->offIdx]);

	/* ルーペの拡大範囲の移動禁止フラグをクリア*/
	if (pcv->subwinPtr[LUPE] != NULL)
		pcv->moveLock = FALSE;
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
		pcv->eventMask = EVENTMASK | EM_IDLE | EM_MSRDOWN | EM_KEYDOWN;
		/* サブウィンドウを表示する */
		dispSubwin(pcv, 1);
		/* パレットをセットする */
		setPalet(pcv->oldPaletBuf);
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする
		   （該当するイベントのタイプより、アイドルイベント、
		   マウスライトダウン、キーダウンを外す）*/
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
	int num;

	switch (pcv->event.ts.what2) {	/* イベントの種類は？		*/
	case CLOSEALL:			/* 全ウィンドウのクローズ	*/
	case ENDTSK:			/* 全タスクの終了		*/
		pcv->endFlag = TRUE;	/* 終了フラグをセットする	*/
		break;
	case WINDOWSELECT:		/* ウィンドウのセレクト		*/
		WMSelect(pcv->windowPtr); /* ウィンドウをアクティブにする */
		break;
	case NOTICEENDTSK:		/* 全タスク終了の予告		*/
		if (pcv->editFlag) {	/* 編集したか？			*/
			num = TSErrDialogN(D_EXEC, "全ての編集結果を破棄します。");
			if (num == 2)
				/* イベントを取除くだけにする */
				TSGetEvent(pcv->eventMask, &pcv->event);
		}
		break;
	case DRAGEND:			/* ドラッグの処理		*/
		/* イベントが自分のウィンドウか？ */
		if (pcv->event.ev.whom.win == pcv->windowPtr)
			dropIcon(pcv);	/* アイコンのドロップ処理を行う	*/
		break;
	}
}

/******************************************************************************
 *	dropIcon():	アイコンのドロップ処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void dropIcon(ComVal *pcv)
{
	int errCode, len, num;
	int lastFC, lastBC, lastFM;
	LPoint lpt;
	Drag *dragPtr;			/* ドラッグポインタ		*/
	Cell *pcell;			/* セルレコードへのポインタ	*/
	char path[TS_NAMEMAX];		/* フルパス名			*/

	/* メインウィンドウをテキストタイプでカレントグラフにする */
	setGraph(pcv->windowPtr, G_TXT);
	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
	if (pcv->fileMode > 0 && !(GMPtInRect(&rcFdlg, lpt)))
		return;

	/* ドラッグポインタを取得する */
	errCode = TSGetDrag(&dragPtr);
	if (errCode < 0)		/* ドラッグレコードが無いか？	*/
		return;

	MMHdlLock(dragPtr->cellList);	/* セルリストへのハンドルをロックする */
	pcell = *dragPtr->cellList;	/* セルレコードへのポインタを取得する */
	TSHideDrag();			/* ラバーバンドを消去する	*/
	/* セルレコードの情報の種類がアイコン管理レコード（上位ワードが'FS'）
	   か？ */
	if (HIWORD(pcell->kind) == 'FS') {
		/* アイコンは１つ（ドラッグレコードのセルリストの長さがアイコン
		   管理レコードを含むセルレコードの長さと同一の場合）か？ */
		if (dragPtr->size == sizeof(IcState) + 8 ) {
			/* アイコンのフルパスを取得する */
			len = TSISRecToStr(
				(IcState *) pcell->data, /* アイコン管理レコード */
				path);	/* パス名格納ポインタ		*/
			if (len != 0) {
				TSEndDrag(TS_FINISH); /* ドラッグを終了する */
				/* ファイル疑似ダイアログ表示中か？ */
				if (pcv->fileMode > 0) {
					/* アクセスページを０～２ページにする */
					GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);
					lastFC = GMForeColor(G_BLACK);
					lastBC = GMBackColor(G_WHITE);
					lastFM = GMFontMode(G_PSET);
					/* ドラッグファイル名とセレクト部分を
					   入れ換える */
					TMInsert(pcv->fTEditHdl, path, (int) strlen(path));
					TMSetSelect(pcv->fTEditHdl, 0, (*pcv->fTEditHdl)->length, 0);
					GMFontMode(lastFM);
					GMForeColor(lastFC);
					GMBackColor(lastBC);
				} else {
					/* 拡大エリアの消去 */
					dispLupeRect(pcv);
					num = 1;
					if (pcv->editFlag) /* 編集したか？ */
						num = DMError(D_EXEC, "現在までの編集結果を破棄します。");
					if (num == 1) {
						/* ファイルを読み込む */
						loadFile(pcv, path);
						/* すべてのウィンドウの
						   アップデートを行う */
						allUpdate(pcv);
					}
				}
			} else
				/* アイコンを元の位置にはじき飛ばして終了する */
				TSEndDrag(TS_PUTBACK);
		} else
			/* アイコンを元の位置にはじき飛ばして終了する */
			TSEndDrag(TS_PUTBACK);
	} else
		/* アイコンを元の位置にはじき飛ばして終了する */
		TSEndDrag(TS_PUTBACK);
	/* セルリストへのハンドルのロックを解除する */
	MMHdlUnlock(dragPtr->cellList);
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
		{  8, 2, D_YELLOW, "メモリが確保できません。" },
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

	for (i = 0; i < SUBMAX; i++) {
		if (pcv->subwinPtr[i] != NULL) {
			/* コントロールハンドルを廃棄する */
			CMKill(&pcv->subwinPtr[i]->win);
			/* ウィンドウを廃棄する */
			WSDispose(pcv->subwinPtr[i]);
		}
		if (pcv->subRgnHdl[i] != NULL)
			/* リージョンハンドルを解放する */
			GMDisposeRgn(pcv->subRgnHdl[i]);
	}
	/* 疑似ダイアログがでていれば*/
	if (pcv->fileMode != 0 || pcv->sizeDlg != 0)
		/* コントロールを廃棄する */
		CMKill(pcv->windowPtr);
	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL)
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/

	if (pcv->offBitsHdl[0] != NULL)
		/* オフスクリーン用ビッツハンドルを廃棄する */
		GMDisposeBits(pcv->offBitsHdl[0]);

	if (pcv->offBitsHdl[1] != NULL)
		/* オフスクリーン用ビッツハンドルを廃棄する */
		GMDisposeBits(pcv->offBitsHdl[1]);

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
	/* ファイル入出力疑似ダイアログが表示されていたら */
	if (pcv->fileMode != 0 && pcv->fTEditHdl != NULL)
		TMDispose(pcv->fTEditHdl); /* テキストを廃棄する	*/
	/* パレット値を元に戻す */
	setPalet(PaletOrg);

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	setGraph():	書き込む画面の切り替えを行う
 ******************************************************************************
 *	引数:	Window *winPtr	ウィンドウポインタ
 *		int type	= G_TXT: テキストタイプ
 *				= G_GRP: グラフィックタイプ
 */
void setGraph(Window *winPtr, int type)
{
	GMSetGraph(&winPtr->graph);
	switch (type) {
	case G_TXT:			/* テキストタイプ		*/
		winPtr->graph.bmap->type = G_TXT;
		winPtr->graph.bmap->base = G_TXTBASE;
		winPtr->graph.bmap->line = G_TXTLINE;
		winPtr->graph.bmap->opt.tbm.page = G_TXTPAGE;
		/* アクセスページを全ページにする */
		winPtr->graph.bmap->opt.tbm.aPage = G_ALLPAGE;
		break;
	case G_GRP:			/* グラフィックタイプ		*/
		winPtr->graph.bmap->type = G_GRP;
		winPtr->graph.bmap->base = G_GRPBASE;
		winPtr->graph.bmap->line = G_GRPLINE;
		break;
	}
}

/******************************************************************************
 *	repeatAdjBtn():	数値調整ボタンのリピート処理
 ******************************************************************************
 *	引数:	ComVal *pcv		共通変数へのポインタ
 *		Window *winPtr		ウィンドウポインタ
 *		Control **hadjbtn	数値調整ボタンのコントロールハンドル
 *		Control **hsldvol	スライドボリュームのコントロールハンドル
 *		int partCode		コントロールのパートコード
 *		int len			コントロールタイトルの表示桁数
 *	注釈:
 *	数値調整ボタンが押されたままのとき、リピート処理を行います。
 *	リピート時間の調整のためのディレイを行い、コントロールの値を変更します。
 */
void repeatAdjBtn(ComVal *pcv, Window *winPtr, Control **hadjbtn, Control **hsldvol, int partCode, int len)
{
	int max, min, val;		/* 数値調整ボタンの値		*/
	int start;			/* リピート開始時のシステム時間	*/
	int wait = ADJFIRST;		/* 待時間（リピート開始時間）	*/
	Control **ctrlHdl = hadjbtn;	/* コントロールハンドル		*/
	char str[16];

	max = CMMaxGet(ctrlHdl);	/* コントロールの最大値を取得する */
	min = CMMinGet(ctrlHdl);	/* コントロールの最小値を取得する */
	/* マウスの左ボタンが離されるまで、リピート処理を行う */
	do {
		start = EMSysTime();	/* システム時間を取得する	*/
		/* 押されているのは数値調整ボタンか？ */
		if (ctrlHdl == hadjbtn) {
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
			CMValueSet(ctrlHdl, val); /* 新しい値をセットする */
			/* コントロールタイトルを書き換える */
			str[0] = sprintf(&str[1], "%*d", len, val);
			CMTitleSet(ctrlHdl, (_LASCII)str);
			/* スライドボリュームの値を設定する */
			CMValueSet(hsldvol, val);
			/* 経過時間が待時間を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait && EMLStill())
				;
			wait = ADJNEXT;	/* 待時間にリピート間隔を設定する */
		}
		/* マウスがコントロールの上か調べる */
		partCode = CMFind(EMMSLoc(), winPtr, &ctrlHdl);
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
