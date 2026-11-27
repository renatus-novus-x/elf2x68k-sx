/******************************************************************************
 *	csmain.c:	小遣い帳サンプル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *	簡単なお小遣い帳プログラムです。
 *	データの入力編集とデータのファイルへの保存、呼び出し、および現在の月か
 *	ら過去３ヶ月のデータの表示を行います。
 *	テキストマンを１つ作成して全体に使い回しで入力編集を行うようにしてあり
 *	ます。
 *	入力画面以外は、ウィンドウに情報を表示しているだけなのでサンプルの服飾
 *	的なものと考えてください。
 *	また入力編集中に、別のサンプル"チャート.x"を起動しておくとタスク間通信
 *	によりリアルタイムで"チャート.x"の情報が変更される仕組みになっています。
 *	これは入力確定のときにイベントを発行しています。
 *	詳しくは下記の使用方法、"chart.c"ソース内も参照してください。
 *	また入力編集されて保存されたデータは、この"小遣い帳.x"と同じディレクト
 *	リ内に"小遣い帳.dat"という名前で保存されます。
 *
 *	使用方法:
 *	タスク起動時は"小遣い帳へ記入"の表示になっています。
 *
 *	１．小遣い帳へ記入する場合
 *	入力を開始するには、金額や、摘要のデータが表示されているフレーム内を直
 *	接左クリックすることにより入力欄が現れます。
 *	入力確定をするには、リターンキーを押したりマウスの左クリックで他の入力
 *	項目へ入力欄を移動することによって入力確定となります。
 *	項目名は編集できないので、その部分は入力欄になりません。
 *	また表のフレーム内で右ボタンを押すことによりテキスト編集のポップアップ
 *	メニューが表示されます。
 *	カーソルが表示されている部分は中に入ってる文字が反転で表示されます。
 *	すでに編集状態になっていてセレクト状態です。
 *	フレーム内でマウスによるキャレットの移動、削除、バックスペースによる編
 *	集が可能です。
 *	また、入力編集時には、OPT.1+'X','V','C'のショートカット機能によりでテ
 *	キストマンのカット＆ペーストが行えます。
 *	ファイルへの保存は、日付の変更、過去３ヶ月の合計表示、終了のときに編集
 *	が行われていれば、実行します。
 *	"チャート.x"が起動されていれば情報変更の通知がされます。
 *	カーソルが摘要（メモ）の列にある場合は殆どのキーコードが入力可能ですが、
 *	摘要の部分は最大半角で２０文字迄入力可能です。
 *	金額の列、摘要の列の共通の事として、入力後それで確定する場合はリターン
 *	キーを押してください。
 *	リターンキーを確定キーとしているため、リターンキーで確定せずにカーソル
 *	を移動すると元のデータに戻り反転表示になって編集可能の初期状態になりま
 *	す。
 *	"チャート.x"と通信を行うタイミングはこのリターンキーが入力された時です。
 *	カット＆ペーストについては、金額の列に文字列をペーストすると文字列が入
 *	ります。
 *	リターンキーで確定が行われば無視します。
 *	入力もしくは編集が終了したあと、入力編集中のみメニューが変わっています、
 *	データを保存して終了、保存せずに終了とありますので適当なものを選択して
 *	ください。
 *	保存して終了ならば、データファイルに書き込んで終了します。
 *	データファイルが存在していなければ勿論新規に作成します。
 *	入力する日付を変更するには、ポップアップメニュー"日付の入力"により疑似
 *	ダイアログを出すことで行うことができます。
 *	月日の値が適当でないものが入力された場合はエラーダイアログにより通知し
 *	ます。
 *
 *	２．過去３ヶ月の合計表示を選択した場合
 *	システムから今日の月日を取得して、現在の月と過去３ヶ月の合計の表示をし
 *	ます。
 *	あとは月度表示と同じです。
 *
 *	３．"小遣い帳.x"と"チャート.x"と同時に起動するための注意事項
 *	"小遣い帳.x"と"チャート.x"は、ともに自分の実行ファイルのおかれてるディ
 *	レクトリからデータファイル"小遣い帳.dat"を探しますので、"小遣い帳.x"と
 *	"チャート.x"を同じディレクトリに置いて起動するようにしてください。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフマンを利用するときに必要	*/
#include <window.h>		/* ウィンドウマンを利用するときに必要	*/
#include <menu.h>		/* メニューマンを利用するときに必要	*/
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "cash.h"		/* このプログラム固有のヘッダファイル	*/
#include "csfile.h"		/* 小遣い帳データファイルのヘッダファイル */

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
	struct tm *Time;		/* 時間の構造体へのポインタ	*/
	time_t gTime;			/* 標準時間からの経過時間	*/

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->eseFlag = FALSE;
	pcv->cashTbl.tEdit = NULL;
	pcv->eseDlg.windowPtr = NULL;
	pcv->editFlag = FALSE;
	pcv->keMode = 0;
	pcv->adjBtnHdl = NULL;

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	if (!createControl(pcv)) {	/* コントロールを作成する	*/
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	WMShow(pcv->windowPtr);		/* ウィンドウの表示	*/

	/* 読み込みファイル名用疑似ダイアログ */
	if (!openEseDlg(&pcv->eseDlg, pcv->windowPtr, "日付を入力してください"))
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	pcv->eseFlag = 0;

	/* 現在の日付を取得する */
	gTime = time(NULL);
	Time = gmtime(&gTime);
	pcv->thisMonth = Time->tm_mon + 1;
	pcv->today = Time->tm_mday;
	pcv->month = pcv->thisMonth;
	pcv->day = pcv->today;

	if (!initCashTbl(pcv))		/* 初期化データの読み込み	*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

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
	char drv[2], path[65], node[19], ext[5];

	static Rect winSize = { 0, 0, WIN_H, WIN_V }; /* ウィンドウサイズ */

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	/* タスク名よりデータファイル名を作成する */
	strsfn(task.name, drv, path, node, ext);
	strmfn(pcv->dataFile, drv, path, DATA_FNODE, DATA_FEXT);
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
 *	createControl():	日付変更用の数値調整ボタンを作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗
 */
BOOLEAN createControl(ComVal *pcv)
{
	/* [前日]／[翌日]ボタンのレクタングル */
	static Rect radjBtnHdl = { BTNX, BTNY, BTNX + 95, BTNY + 18 };

	pcv->adjBtnHdl = CMOpen(pcv->windowPtr, &radjBtnHdl,
		(_LASCII)"\x08--月--日", TRUE, 128, 0, 256, CI_ADJBTN << 4, 0);
	if (pcv->adjBtnHdl == NULL)
		return FALSE;

	return TRUE;
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	カーソルを点滅表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	if (pcv->activeFlag) {
		if (!pcv->eseFlag)
			/* セル入力欄のカーソルを点滅する */
			cellEvent(&pcv->cashTbl, &pcv->event);
		else
			/* 疑似ダイアログのカーソルを点滅する */
			eseDlgEvent(&pcv->eseDlg, &pcv->event);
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
	int num;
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
			if (pcv->editFlag) { /* 編集したか？	*/
				/* 現在編集中のデータを保存する */
				saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
				postEvent(pcv);
				pcv->editFlag = FALSE; /* 編集フラグをクリアする */
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
			break;
		case W_ININSIDE:	/* ウィンドウの内側		*/
			if (pcv->eseFlag) {
				num = eseDlgEvent(&pcv->eseDlg, &pcv->event);
				execDlg(pcv, num);
			} else if (pcv->keMode == 0)
				/* コントロールをチェックする */
				checkControl(pcv);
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
	int partCode, stat, newmonth, newday;
	LPoint lpt;
	Control **ctrlHdl;		/* コントロールハンドル		*/

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
	partCode = CMFind(lpt, pcv->windowPtr, &ctrlHdl);
	switch (partCode) {
	case C_INDEC:			/* 数値調整ボタン		*/
	case C_ININC:
		if (ctrlHdl == pcv->adjBtnHdl) {
			/* 前日に戻る */
			if (pcv->cashTbl.edit)
				pcv->editFlag = TRUE; /* 編集フラグをセットする */
			/* 編集結果を配列に保存 */
			mountFocus(&pcv->cashTbl);
			focusOff(&pcv->cashTbl); /* 編集領域を解除 */
			focusOff(&pcv->cashTbl); /* 編集領域を解除 */
			newmonth = pcv->month;
			newday = pcv->day;
			/* 数値調整ボタンのリピート処理を行う */
			repeatAdjBtn(pcv, partCode, &newmonth, &newday);
			reloadData(pcv, newmonth, newday);
			pcv->month = newmonth;
			pcv->day = newday;
		}
		break;
	default:
		/* 小遣い入力の時のみイベント処理を行う */
		stat = cellEvent(&pcv->cashTbl, &pcv->event);
		pcv->editFlag |= stat & 1; /* 編集フラグをセット */
		break;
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
	int stat;

	/* イベントが自分のウィンドウで、
	   ウィンドウがアクティブか、OPT.1キーが押されたか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr
	 && (pcv->activeFlag || pcv->event.ev.how & KS_OPT1)) {
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		if (pcv->eseFlag)
			/* 疑似ダイアログのイベント処理 */
			eseDlgEvent(&pcv->eseDlg, &pcv->event);
		else {
			/* 表のイベント処理 */
			stat = cellEvent(&pcv->cashTbl, &pcv->event);
			pcv->editFlag |= stat & 1; /* 編集フラグをセット */
			if (!(stat & 2))
				/* メニューの作成と選択処理を行う */
				selectMenu(pcv);
		}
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
	int lastFC;
	Menu **menuHdl;			/* メニューハンドル		*/
	char str[256];

	static char *menuItem[4] = {	/* メニューアイテム		*/
		"日付の入力,",
		"~ ,",
		"小遣い帳への記入,",
		"過去３ヶ月の合計"
	};

	/* メニュー定義文字列の作成 */
	str[0] = 0;
	if (pcv->keMode == 1)		/* 過去３ヶ月の表示中か？	*/
		strcat(str, "~");	/* 選択できなくする		*/
	strcat(str, menuItem[0]);
	strcat(str, menuItem[1]);
	if (pcv->keMode == 0)		/* 小遣い入力表示中か？		*/
		strcat(str, "!");	/* チェックマークをつける	*/
	strcat(str, menuItem[2]);
	if (pcv->keMode == 1)		/* 過去３ヶ月の表示中か？	*/
		strcat(str, "!");	/* チェックマークをつける	*/
	strcat(str, menuItem[3]);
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
	case 1:				/* 日付の入力			*/
		focusOff(&pcv->cashTbl);
		focusOff(&pcv->cashTbl);
		setEseVal(&pcv->eseDlg, pcv->month, 0);
		setEseVal(&pcv->eseDlg, pcv->day, 1);
		showEseDlg(&pcv->eseDlg);
		pcv->eseFlag = TRUE;
		break;
	case 3:				/* 小遣い帳への記入		*/
		if (pcv->keMode != 0) {
			clearCell(&pcv->cashTbl, pcv->windowPtr);
			closeCell(&pcv->cashTbl, pcv->windowPtr);
			if (initCashTbl(pcv)) {
				/* 全体の書き直し */
				lastFC = GMForeColor(G_LGRAY);
				GMFillRect(&pcv->windowPtr->graph.rect);
				GMForeColor(lastFC);
				addUpdate(pcv->windowPtr, NULL);
				/* ボタンを表示 */
				CMShow(pcv->adjBtnHdl);
				pcv->keMode = 0;
			}
		}
		break;
	case 4:				/* 過去３ヶ月の合計		*/
		if (pcv->keMode != 1) {
			if (pcv->editFlag) { /* 編集したか？		*/
				/* 現在編集中のデータを保存 */
				saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
				postEvent(pcv);
				/* 編集フラグをクリアする */
				pcv->editFlag = FALSE;
			}
			clearCell(&pcv->cashTbl, pcv->windowPtr);
			closeCell(&pcv->cashTbl, pcv->windowPtr);
			if (initCash3M(pcv)) {
				/* 全体の書き直し */
				lastFC = GMForeColor(G_LGRAY);
				GMFillRect(&pcv->windowPtr->graph.rect);
				GMForeColor(lastFC);
				addUpdate(pcv->windowPtr, NULL);
				CMHide(pcv->adjBtnHdl); /* ボタンを消去する */
			} else {
				/* 合計計算でエラー発生 */
				initCashTbl(pcv);
				/* 全体の書き直し */
				lastFC = GMForeColor(G_LGRAY);
				GMFillRect(&pcv->windowPtr->graph.rect);
				GMForeColor(lastFC);
				addUpdate(pcv->windowPtr, NULL);
			}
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
	int num, stat;

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	if (pcv->eseFlag) {		/* 疑似ダイアログが表示されているか？ */
		num = eseDlgEvent(&pcv->eseDlg, &pcv->event);
		execDlg(pcv, num);
	} else {
		stat = cellEvent(&pcv->cashTbl, &pcv->event);
		pcv->editFlag |= stat & 1;
		/* OPT.1キーが押されたか？ */
		if (stat == 0 && pcv->event.ev.how & KS_OPT1) {
		/* キー入力した文字を大文字に変換する */
		shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
		if (shortCut == 'Q') {	/* 終了か？			*/
			if (pcv->editFlag) { /* 編集したか？		*/
				/* 現在編集中のデータを保存する */
				saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
				postEvent(pcv);
				pcv->editFlag = FALSE; /* 編集フラグをクリアする */
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
		}
		}
	}
}
/*	} else if (pcv->event.ev.how & KS_OPT1) { /* OPT.1キーが押されたか？ *
		/* キー入力した文字を大文字に変換する *
		shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
		if (shortCut == 'Q') {	/* 終了か？			*
			if (pcv->editFlag) { /* 編集したか？		*
				/* 現在編集中のデータを保存する *
				saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
				postEvent(pcv);
				pcv->editFlag = FALSE; /* 編集フラグをクリアする *
			}
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*
		}
	} else {
		stat = cellEvent(&pcv->cashTbl, &pcv->event);
		pcv->editFlag |= stat & 1;
*/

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
	int lastFC;
	char str[64];

	Rect rcTitle = { CELLPTX, CELLPTY - 18, CELLPTX + 14 * 12, CELLPTY };

	/* タイトル・日付の表示 */
	switch (pcv->keMode) {
	case 0:
		sprintf(str, "\x08%2d月%2d日", pcv->month, pcv->day);
		CMTitleSet(pcv->adjBtnHdl, (_LASCII)str);
		strcpy(str, "日付別小遣い入力表      日付");
		break;
	case 1:
		strcpy(str, "過去３ヶ月の合計");
		break;
	}

	/* 表のタイトルの表示 */
	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	lastFC = GMForeColor(G_LGRAY);
	GMFillRect(&rcTitle);
	GMForeColor(G_BLACK);
	GMShadowStrZ(str, rcTitle.l.l_t);
	/* 表の表示 */
	drawEseDlg(&pcv->eseDlg);
	drawCell(&pcv->cashTbl);
	drawFocus(&pcv->cashTbl);
	GMForeColor(lastFC);

	CMDraw(pcv->windowPtr);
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
		caretCell(&pcv->cashTbl, 1); /* 表のカーソルを表示	*/
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		/* インアクティブ時のイベントマスクをセットする */
		pcv->eventMask = EVENTMASK;
		caretCell(&pcv->cashTbl, 0); /* 表のカーソルを消去	*/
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
		if (pcv->editFlag) {	/* 編集したか？			*/
		/* 現在編集中のデータを保存 */
			saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
			postEvent(pcv);
			pcv->editFlag = FALSE; /* 編集フラグをクリアする */
		}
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
	} errinfo[] = {
		{ 1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{ 2, 2, D_RED,    "ウィンドウが作成できません。" },
		{ 3, 2, D_RED,    "コントロールが作成できません。" },
		{ 4, 2, D_RED,    "テキストエディットが作成できません。" },
		{ 6, 1, D_RED,    "メニューが作成できません。" },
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
		if (pcv->eseDlg.windowPtr != NULL)
			/* 疑似ダイアログをクローズする */
			closeEseDlg(&pcv->eseDlg);
		if (pcv->cashTbl.tEdit != NULL)
			closeCell(&pcv->cashTbl, pcv->windowPtr);
		CMKill(pcv->windowPtr);	/* すべてのコントロールを廃棄する */
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
	}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	repeatAdjBtn():	数値調整ボタンのリピート処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int partCode	コントロールのパートコード
 *		int *newmonth	次の月を格納するポインタ
 *		int *newday	次の日を格納するポインタ
 *	注釈:
 *	数値調整ボタンが押されたままのとき、リピート処理を行います。
 *	リピート時間の調整のためのディレイを行い、コントロールの値を変更します。
 */
void repeatAdjBtn(ComVal *pcv, int partCode, int *newmonth, int *newday)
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
				getTomorrow(*newmonth, *newday, newmonth, newday);
				break;
			case C_INDEC:		/* 減少ボタン		*/
				getYesterday(*newmonth, *newday, newmonth, newday);
				break;
			}
			/* 経過時間が待時間の半分を過ぎるか、
			   左ボタンが離されるまで待つ */
			while (EMSysTime() - start < wait / 2 && EMLStill())
				;
			/* コントロールタイトルを書き換える */
			sprintf(str, "\x08%2d月%2d日", *newmonth, *newday);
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
