/******************************************************************************
 *	chmain.c:	小遣い帳
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	小遣い帳で作成したデータをグラフで表示します。
 *	グラフの種類としては円グラフ、棒グラフ、折れ線グラフ、レーダーチャート
 *	の４種類を表示します。
 *	円グラフは１月のお小遣い帳７項目のデータの割合を表示します。
 *	棒グラフは４ヶ月のデータを表示します。
 *	折れ線グラフは４ヶ月のデータの各項目の推移を表示します。
 *	レーダーチャートは１ヶ月の各項目の情報の表示をします。
 *	４種類のグラフは文字ボタンにより選択され、現在表示している月を[次月]／
 *	[前月]ボタンにより前後に１つづつ変化させられます。
 *	起動時に日付をシステムから取得しそれを表示月の初期値としてあります。
 *	またデータは初期に各月の合計として１～１２月分全部をメモリにロードしま
 *	す。これにより容易に小遣い帳のデータ変更に対応出来るようにしています。
 *	ウィンドウはグラフィックスクリーンでオープンし、ウィンドウの作業領域の
 *	上部２０ドット分をテキストスクリーンの設定にしてボタンコントロールを表
 *	示しています。
 *	通信については、イベントレコードの what2 のパラメータに変更情報のポイ
 *	ンタが格納されています。
 *	それを参照する事によりデータ変更を行っています。
 *
 *	使用方法:
 *	"チャート.x"を起動し、所望のグラフを文字ボタンにより選択してください。
 *
 *	そして[次月]／[前月]ボタンを押す事によって表示月が１だけ前後に動きます
 *	ので表示させたい月を選択してください。
 *	起動時は現在の日付になっています。
 *	グラフを何も表示されていないときでも月を変化させれば、内部的には月は変
 *	更しています。
 *	"チャート.x"起動時に小遣い帳データファイル"小遣い帳.dat"が存在するか
 *	チェックし無ければ、"チャート.x"は起動しませんので、まず小遣い帳プログ
 *	ラムでデータファイルを作成してください。
 *	また"小遣い帳.x"で編集を行ってるときに、編集中の月とグラフを表示してい
 *	る月が合致していれば、"チャート.x"の表示がそれに対応して変化します。
 *	月が異なってる場合でも内部的にはデータの変更は勿論行われています。
 *
 *	注意事項:	タスク間通信によって"小遣い帳.x"と同期させるため
 *	"小遣い帳.x"と"チャート.x"は共に自分の実行ファイルのおかれてるディレク
 *	トリにデータファイル"小遣い帳.dat"を見にいきますので"小遣い帳.x"と
 *	"チャート.x"を同じディレクトリに置いて動かすようにしてください。
 *	こまめに"小遣い帳.dat"を各々のディレクトリに同じものを置いていただけれ
 *	ば矛盾は殆ど生じませんが、そういう手間を省くために使用するのであれば同
 *	じディレクトリに置く事をおすすめします。
 *	同じデータを持たなければチャートと小遣い帳との間に矛盾が生じます。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <iocslib.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "chart.h"		/* このプログラム固有のヘッダファイル	*/
#include "csfile.h"		/* 小遣い帳データファイルのヘッダファイル */

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/
Rect rcGraph = { GRPX, GRPY, WIN_H - GRPX, WIN_V - 8 };
char *crclTtl[] = {			/* 円グラフ項目名表示用	*/
	"住居", "光熱・水道", "食物", "被服", "貯蓄", "教養・娯楽", "雑費"
};
int gColor[7] = {			/* 色の順番		*/
	GC_RED, GC_BLUE, GC_PURPLE, GC_GREEN, GC_WBLUE, GC_YELLOW, GC_GRAY
};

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
		case E_MSLDOWN:		/* マウスレフトダウンイベント	*/
			msLDownEvent(&cv);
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

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->kind = GK_INIT;		/* 選択状態			*/
	pcv->drawMode = 0;
	pcv->lastBmapPtr = NULL;

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	/* データファイルの存在を確認する */
	if (!opening(pcv)) {
		pcv->errorCode = 0;	/* バージョンが古い		*/
		return FALSE;		/* 無ければ終了 */
	}

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	GMAPage(G_ALLPAGE);		/* アクセスページを全ページにする */
	GMForeColor(G_LGRAY);
	GMFillRect(&pcv->windowPtr->graph.rect);
	GMForeColor(G_BLACK);
	GMBackColor(G_LGRAY);

	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	/* 日付の取得 */
	getDate(&pcv->month, &pcv->day);
	resultFlag = readData(pcv);	/* データをすべて読み込む	*/
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	if (!resultFlag)		/* 読み込めなかったか？		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* コントロールを作成する */
	if (!createControl(pcv)) {
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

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
		FALSE, WI_STDG << 4, W_FRONT, TRUE, TSGetID());
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createControl():	コントロールの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createControl(ComVal *pcv)
{
	Point pt;
	Rect rc;
	char str[16];

	/* ボタン１個の大きさ */
	static Rect BtnRect  = { 0, 0, 54, 19 };
	static Rect BtnRect2 = { 0, 0, 71, 19 };

	/* ボタンのタイトル文字列 */
	static LASCII BtnTitle[4] = {
		"\x08円グラフ",
		"\x08棒グラフ",
		"\x06折れ線",
		"\x08レーダー"
	};

	/* 円グラフ */
	rc = BtnRect;
	pt.p.x = BTNSX;
	pt.p.y = BTNSY;
	GMSlideRect(&rc, pt.x_y);
	pcv->crclBtnHdl = CMOpen(pcv->windowPtr, &rc,
		BtnTitle[0], TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	/* ボタンが作成出来なかった */
	if (pcv->crclBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	/* 棒グラフ */
	rc = BtnRect;
	pt.p.x += BtnRect.d.right + BTNSL;
	GMSlideRect(&rc, pt.x_y);
	pcv->barBtnHdl = CMOpen(pcv->windowPtr, &rc,
		BtnTitle[1], TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	/* ボタンが作成出来なかった */
	if (pcv->barBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	/* 折れ線グラフ */
	rc = BtnRect;
	pt.p.x += BtnRect.d.right + BTNSL;
	GMSlideRect(&rc, pt.x_y);
	pcv->lineBtnHdl = CMOpen(pcv->windowPtr, &rc,
		BtnTitle[2], TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	/* ボタンが作成出来なかった */
	if (pcv->lineBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	/* レーダーチャート */
	rc = BtnRect;
	pt.p.x += BtnRect.d.right + BTNSL;
	GMSlideRect(&rc, pt.x_y);
	pcv->radarBtnHdl = CMOpen(pcv->windowPtr, &rc,
		BtnTitle[3], TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	/* ボタンが作成出来なかった */
	if (pcv->radarBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	/* 月指定の数値調整ボタン */
	rc = BtnRect2;
	pt.p.x += BtnRect.d.right + BTNSL;
	GMSlideRect(&rc, pt.x_y);
	pcv->adjBtnHdl = CMOpen(pcv->windowPtr, &rc,
		NONTITLE, TRUE, 128, 0, 256, CI_ADJBTN << 4, 0);
	/* ボタンが作成出来なかった */
	if (pcv->adjBtnHdl == NULL)
		/* ボタンが作成できなかったので終了する */
		return FALSE;

	/* 現在の日付をタイトルに登録 */
	sprintf(str, "\x04%2d月", pcv->month);
	CMTitleSet(pcv->adjBtnHdl, (_LASCII)str);
	/* 成功したのでTRUEを返す */
	return TRUE;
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
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			/* アニメーションのためテキストモードにする */
			setGraph(pcv, G_TXT);
			checkControl(pcv); /* コントロールをチェックする */
			break;
		}
	}
}

/******************************************************************************
 *	checkControl():	コントロールのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void checkControl(ComVal *pcv)
{
	int partCode, lastAP;
	BOOLEAN drawFlag = FALSE;
	Control **ctrlHdl;		/* コントロールハンドル		*/

	/* マウスのボタンが押されている間、コントロールの各種処理をシステムに
	   任せて、コントロールハンドルとボタンが押された、または離された場所
	   のパートコードを取得する */
	partCode = SXCallCtrlM(pcv->windowPtr, &pcv->event, 0, 0, 0, &ctrlHdl);
	switch (partCode) {
	case C_INBTTN:			/* 文字ボタン		*/
		/* [円グラフ]ボタンが押された */
		if (ctrlHdl == pcv->crclBtnHdl) {
			/* 選択の処理のフラグを立てる */
			pcv->kind = GK_CRCL;
			drawFlag = TRUE;
		/* [棒グラフ]ボタンが押された */
		} else if (ctrlHdl == pcv->barBtnHdl) {
			/* 選択の処理のフラグを立てる */
			pcv->kind = GK_BAR;
			drawFlag = TRUE;
		/* [折れ線]ボタンが押された */
		} else if (ctrlHdl == pcv->lineBtnHdl) {
			/* 選択の処理のフラグを立てる */
			pcv->kind = GK_LINE;
			drawFlag = TRUE;
		/* [レーダー]ボタンが押された */
		} else if (ctrlHdl == pcv->radarBtnHdl) {
			/* 選択の処理のフラグを立てる */
			pcv->kind = GK_RADAR;
			drawFlag = TRUE;
		}
		break;
	case C_INDEC:			/* 数値調整ボタン	*/
	case C_ININC:
		if (ctrlHdl == pcv->adjBtnHdl) {
			/* 数値調整ボタンが押された */
			setGraph(pcv, G_TXT);
			/* アクセスページを０と１ページにする */
			lastAP = GMAPage(G_PAGE0 | G_PAGE1);
			/* 数値調整ボタンのリピート処理を行う */
			repeatAdjBtn(pcv, partCode);
			GMAPage(lastAP);
			drawFlag = TRUE;
		}
		break;
	}
	if (drawFlag)
		addUpdate(pcv->windowPtr, &rcGraph); /* 描画する	*/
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
 */
void drawGraph(ComVal *pcv)
{
	setGraph(pcv, G_GRP);		/* グラフィック画面に描画 */
	clearDisp(pcv);			/* 画面を消去する	*/

	/* 選択されている状態により描画する */
	switch (pcv->kind) {
	case GK_INIT:
		break;
	case GK_CRCL:
		drawCircle(pcv);	/* 円グラフ描画		*/
		break;
	case GK_BAR:
		drawBar(pcv);		/* 棒グラフ描画		*/
		break;
	case GK_LINE:
		drawLine(pcv);		/* 折れ線グラフ描画	*/
		break;
	case GK_RADAR:
		drawRadar(pcv);		/* レーダーチャート描画	*/
		break;
	}

	drawTextArea(pcv);
	/* アクセスページを０と１ページにする */
	GMAPage(G_PAGE0 | G_PAGE1);
	/* ボタンを描画する */
	CMDraw(pcv->windowPtr);
	GMAPage(G_ALLPAGE);		/* アクセスページを全ページにする */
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
	int i;				/* ループカウンタ	*/

	static int Palette[16] = {	/* デフォルトのパレット	*/
		     0, 0x5294, 0x0020, 0x003e, 0x4000, 0x07c0, 0x0420, 0x07fe,
		0x8000, 0xf800, 0x8020, 0xf83e, 0x8400, 0xffc0, 0xad6a, 0xfffe
	};

	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		pcv->activeFlag = TRUE;	/* アクティブフラグをセットする	*/
		/* アクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK | EM_KEYDOWN;
		for (i = 0; i < 16; i++)
			GPALET(i, Palette[i]); /* パレットを設定する	*/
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
	case DATA_CHANGE:		/* 小遣い帳からデータ変更の通知	*/
		changeData(pcv);	/* データ変更の手続きをする	*/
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
	} errinfo[] = {
		{ 1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{ 2, 2, D_RED,    "ウィンドウが作成できません。\r"
				  "画面モードを変更してください。" },
		{ 3, 2, D_RED,    "コントロールが作成できません。" },
		{ 8, 2, D_YELLOW, "メモリが確保できません。" },
		{ 0, 1, D_YELLOW, "エラーが発生しました。" }
	};

	for (i = 0; errinfo[i].code != 0; i++) /* エラーコードを捜す	*/
		if (errinfo[i].code == pcv->errorCode)
			break;
	switch (errinfo[i].manager) {	/* マネージャの選択		*/
	case 1:				/* ダイアログマン		*/
		DMError(errinfo[i].flag | D_CONFIRM, errinfo[i].message);
		break;
	case 2:				/* タスクマン			*/
		TSErrDialogN(errinfo[i].flag | D_CONFIRM, errinfo[i].message);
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
	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL) {
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	setGraph():	描画スクリーンの変更
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int mode	描画スクリーン
 *				= G_TXT: テキスト画面
 *				= G_GRP: グラフィック画面
 */
void setGraph(ComVal *pcv, int mode)
{
	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	if (mode == pcv->drawMode)
			/* 現在と同じ描画スクリーン */
		return;

	switch (mode) {
	case G_TXT:
		pcv->lastBmapPtr->rect = pcv->graphBmap.rect;
		/* ビットマップを元に戻す（テキスト）*/
		GMSetBitmap(pcv->lastBmapPtr);
		GMForeColor(G_BLACK);
		GMBackColor(G_LGRAY);
		pcv->drawMode = mode;
		GMAPage(G_ALLPAGE);	/* アクセスページを全ページにする */
		break;
	case G_GRP:
		/* ビットマップをグラフィック画面の描画モードに */
		pcv->graphBmap.type = G_GRP; /* スクリーンタイプ	*/
		pcv->graphBmap.rect = pcv->windowPtr->graph.bmap->rect;
		pcv->graphBmap.base = G_GRPBASE; /* ベースアドレス	*/
		pcv->graphBmap.line = G_GRPLINE; /* １ラインのバイト数	*/
		pcv->graphBmap.opt.bRatio = G_GRPRATIO;
		/* ビットマップを交換する */
		pcv->lastBmapPtr = GMExgBitmap(&pcv->graphBmap);
		GMForeColor(GC_BLACK);
		GMBackColor(GC_WHITE);
		pcv->drawMode = mode;
		break;
	}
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
	int start;			/* リピート開始時のシステム時間	*/
	int wait = ADJFIRST;		/* 待時間（リピート開始時間）	*/
	Control **ctrlHdl = pcv->adjBtnHdl; /* コントロールハンドル	*/
	char str[16];

	/* マウスの左ボタンが離されるまで、リピート処理を行う */
	do {
		start = EMSysTime();	/* システム時間を取得する	*/
		/* 押されているのは数値調整ボタンか？ */
		if (ctrlHdl == pcv->adjBtnHdl) {
			/* 押されたボタンを強調表示する */
			CMShine(ctrlHdl, partCode);
			switch (partCode) {
			case C_ININC:		/* 増加ボタン		*/
				/* 値が 12月より大きいか？ */
				if (++pcv->month > 12)
					pcv->month = 1;
				break;
			case C_INDEC:		/* 減少ボタン		*/
				/* 値が 1月より小さいか？ */
				if (--pcv->month < 1)
					pcv->month = 12;
				break;
			}
			/* 経過時間が待時間の半分を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait / 2 && EMLStill())
				;
			/* コントロールタイトルを書き換える */
			sprintf(str, "\x04%2d月", pcv->month);
			CMTitleSet(ctrlHdl, (_LASCII)str);
			/* 経過時間が待時間を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait && EMLStill())
				;
			wait = ADJNEXT;	/* 待時間にリピート間隔を設定する */
		}
		/* マウスがコントロールの上か調べる */
		partCode = CMFind(EMMSLoc(), pcv->windowPtr, &ctrlHdl);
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
