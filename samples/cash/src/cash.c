/******************************************************************************
 *	cash.c:		小遣い帳の処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <event.h>		/* イベントマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "cash.h"		/* このプログラム固有のヘッダファイル	*/
#include "csfile.h"		/* 小遣い帳データファイルのヘッダファイル */

/* 小遣い入力表用タイトル */
static char	*KEvtil[] = {
	"  住   居", " 光熱・水道", "  食   物", "  被   服",
	"  貯   蓄", " 教養・娯楽", "  雑   費", "  合   計"
};

/******************************************************************************
 *	initCashTbl():	小遣い入力表の初期化
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  初期化成功
 *				= FALSE: 初期化失敗
 */
BOOLEAN initCashTbl(ComVal *pcv)
{
	BOOLEAN ret;

static char	*KEhtil[] = {
	"  項   目", "  金   額", "   摘      要"
};

/* 小遣い入力表の各属性を示すテーブル */
static CAtt	KEattrib[] = {
	{ 0, 2, 12, 12 },
	{ 0, 0,  4, 12 },
	{ 1, 1, 21, 21 }
};

	pcv->keTitle[0] = KEhtil;
	pcv->keTitle[1] = KEvtil;
	pcv->keData[0] = (char *) pcv->money;
	pcv->keData[1] = pcv->info[0];

	/* 合計用のデータを初期化 */
	strcpy(pcv->info[7], "");
	pcv->money[7] = 0;

	/* １日のデータを読み込む */
	if (!loadFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]))
		return FALSE;

	/* 表を作成する */
	ret = openCell(&pcv->cashTbl, pcv->windowPtr,
		LONGWORD(CELLPTX, CELLPTY), /* 表の表示開始位置	*/
		3, 7,			/* 表のサイズ		*/
		6);			/* フォントサイズ	*/
	if (!ret) {
		DMError(D_CONFIRM, "表が作成できません。");
		return FALSE;
	}

	/* 表の各データを登録 */
	setCellData(&pcv->cashTbl,	/* 表の構造体		*/
		KEattrib,		/* セルの属性を示すテーブル */
		pcv->keData,		/* 各データ配列		*/
		pcv->keTitle);		/* 項目文字列の配列	*/
	pcv->keMode = 0;		/* 小遣い帳記入のモード	*/

	return TRUE;
}

/******************************************************************************
 *	initCash3M():	過去３ヶ月の合計表の初期化
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  初期化成功
 *				= FALSE: 初期化失敗
 */
BOOLEAN initCash3M(ComVal *pcv)
{
	int i, imonth;
	BOOLEAN resultFlag;

static char *SKoumoku = "  項   目";
static char *SKongetu = " 今  月";

/* 小遣い入力表の各属性を示すテーブル */
static CAtt	K3attrib[] = {
	{ 0, 2, 12, 12 },
	{ 0, 0,  4,  8 },
	{ 1, 0,  4,  8 },
	{ 2, 0,  4,  8 },
	{ 3, 0,  4,  8 }
};

	pcv->k3Title[0] = pcv->ke3Til;
	pcv->k3Title[1] = KEvtil;
	pcv->k3Data[0] = (char *) pcv->money1;
	pcv->k3Data[1] = (char *) pcv->money2;
	pcv->k3Data[2] = (char *) pcv->money3;
	pcv->k3Data[3] = (char *) pcv->money;

	/* 合計用のデータを初期化 */
	pcv->money1[7] = 0;
	pcv->money2[7] = 0;
	pcv->money3[7] = 0;
	pcv->money[7] = 0;

	/* 表の横タイトル文字列の作成 */
	pcv->ke3Til[0] = SKoumoku;
	pcv->ke3Til[4] = SKongetu;
	for (i = 3; i > 0; i--) {
		imonth = (pcv->thisMonth > i) ? pcv->thisMonth - i : pcv->thisMonth - i + 12;
		sprintf(pcv->ke3STil[3-i], " %3d 月\0", imonth);
		/* 文字列のポインタを登録 */
		pcv->ke3Til[4 - i] = pcv->ke3STil[3 - i];
	}
	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	/* 過去３ヶ月の合計を算出する */
	resultFlag = get3Month(pcv, pcv->thisMonth);
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	if (!resultFlag)
		return FALSE;

	/* 表を作成する */
	resultFlag = openCell(&pcv->cashTbl, pcv->windowPtr,
		LONGWORD(CELLPTX, CELLPTY), /* 表の表示開始位置	*/
		5, 7,			/* 表のサイズ		*/
		6);			/* フォントサイズ	*/
	if (!resultFlag) {
		DMError(D_CONFIRM, "表が作成できません。");
		return FALSE;
	}

	/* 表の各データを登録 */
	setCellData(&pcv->cashTbl,	/* 表の構造体		*/
		K3attrib,		/* セルの属性を示すテーブル */
		pcv->k3Data,		/* 各データ配列		*/
		pcv->k3Title);		/* 項目文字列の配列	*/
	pcv->keMode = 1;		/* 小遣い帳記入のモード	*/

	return TRUE;
}

/******************************************************************************
 *	getTomorrow():	翌日の日付を求める
 ******************************************************************************
 *	引数:	int month	月
 *		int day		日
 *		int *pmonth	翌日の月を格納するポインタ
 *		int *pday	翌日の日を格納するポインタ
 *	注釈:
 *	指定した月日の翌日を求める。
 *	うるう年の計算は行っていません。
 */
void getTomorrow(int month, int day, int *pmonth, int *pday)
{
	int nday;

	nday = ++day;
	if (!checkDate(month, day)) {
		nday = 1;
		if (++month > 12)
			month = month - 12;
	}
	*pmonth = month;
	*pday = nday;
}

/******************************************************************************
 *	getYesterday():	前日の日付を求める
 ******************************************************************************
 *	引数:	int month	月
 *		int day		日
 *		int *pmonth	前日の月を格納するポインタ
 *		int *pday	前日の日を格納するポインタ
 *	注釈:
 *	指定した月日の前日を求める。
 *	うるう年の計算は行っていません。
 */
void getYesterday(int month, int day, int *pmonth, int *pday)
{
	if (--day < 1) {
		if (--month < 1)
			month += 12;
		day = getMaxDay(month);
	}
	*pmonth = month;
	*pday = day;
}

/******************************************************************************
 *	checkDate():	日付のチェック
 ******************************************************************************
 *	引数:	int imonth	チェックする月
 *		int iday	チェックする日
 *	戻り値:	BOOLEAN		= TRUE:  正常な日付
 *				= FALSE: 不正な日付
 *	注釈:
 *	指定の日付が正しい日付かチェックする
 *	うるう年の計算は行っていません。
 */
BOOLEAN checkDate(int imonth, int iday)
{
	int max;

	if (iday < 1)
		/* 日の範囲外 */
		return FALSE;

	/* 月ごとの日数範囲チェック */
	max = getMaxDay(imonth);

	return (iday <= max);
}

/******************************************************************************
 *	getMaxDay():	指定月の全日数を返す
 ******************************************************************************
 *	引数:	int month	指定の月
 *	戻り値:	int days	日数
 *	注釈:	月の値が１～１２でないときは０を返します。
 */
int getMaxDay(int month)
{
	int days = 0;

	switch (month) {
	case 1:				/* 31日まである月	*/
	case 3:
	case 5:
	case 7:
	case 8:
	case 10:
	case 12:
		days = 31;
		break;
	case 4:				/* 30日まである月	*/
	case 6:
	case 9:
	case 11:
		days = 30;
		break;
	case 2:				/* ２月は２８日まで閏年は無視	*/
		days = 28;
		break;
	}
	return days;
}

/******************************************************************************
 *	clearData():	配列内のデータをクリアする
 ******************************************************************************
 *	引数:	int *tMoney	金額を格納するポインタ
 *		char *tInfo	摘要を格納するポインタ
 */
void clearData(int *tMoney, char *tInfo)
{
	int i;				/* ループカウンタ	*/

	/* 金額 */
	for (i = 0; i < 7; i++)
		tMoney[i] = 0;
	/* 摘要 */
	for (i = 0; i < 7 * 21; i++)
		tInfo[i] = 0;
}

/******************************************************************************
 *	sumMonth():	指定月の合計を算出
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int month	月
 *		int *tMoney	金額を格納するポインタ
 *		char *tInfo	摘要を格納するポインタ
 *	戻り値:	BOOLEAN		= TRUE:  合計の算出に成功
 *				= FALSE: 合計の計算が行えない
 */
BOOLEAN sumMonth(ComVal *pcv, int month, int *tMoney, char *tInfo)
{
	int max, day, i;
	short index[512];
	KZDATA kzbuff;			/* データバッファ	*/

	/* データをクリアする */
	clearData(tMoney, tInfo);
	/* データ位置テーブルを読み込む */
	if (!readTable(pcv,index))
		/* データ位置テーブルが読み込めなかった */
		return FALSE;

	/* ループ数を求める */
	max = getMaxDay(month);

	/* １月分データの合計を求める */
	for (day = 1; day <= max; day++) {
		if (index[(month - 1) * 32 + (day - 1)] != -1) {
			/* データが存在した場合だけディスクからロード */
			if (!loadFile(pcv, month, day, &kzbuff.money[0], &kzbuff.info[0][0]))
				/* 読み込みエラー発生 */
				return FALSE;

			/* 項目ごとにデータを加算 */
			for (i = 0; i < 7; i++)
				*(tMoney + i) += kzbuff.money[i];
		}
	}

	return TRUE;
}

/******************************************************************************
 *	get3Month():	現在の月と過去３ヶ月のデータを取得する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int month	月
 *	戻り値:	BOOLEAN		= TRUE:  合計の算出に成功
 *				= FALSE: 合計の計算が行えない
 */
BOOLEAN get3Month(ComVal *pcv, int month)
{
	int imonth;

	/* ３ヶ月前のデータを取得する */
	imonth = (month > 3) ? month - 3 : (month - 3) + 12;
	if (!sumMonth(pcv, imonth, pcv->money1, pcv->info[0]))
		return FALSE;

	/* ２ヶ月前のデータを取得する */
	imonth = (month > 2) ? month - 2 : (month - 2) + 12;
	if (!sumMonth(pcv, imonth, pcv->money2, pcv->info[0]))
		return FALSE;

	/* １ヶ月前のデータを取得する */
	imonth = (month > 1) ? month - 1 : (month - 1) + 12;
	if (!sumMonth(pcv, imonth, pcv->money3, pcv->info[0]))
		return FALSE;

	/* 今月のデータを取得 */
	if (!sumMonth(pcv, month, pcv->money, pcv->info[0]))
		return FALSE;

	return TRUE;
}

/******************************************************************************
 *	execDlg():	疑似ダイアログのステータスにより処理を実行
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int mode	実行モード
 *				= 1: 実行
 *				= 2: 取消
 */
void execDlg(ComVal *pcv, int mode)
{
	int omonth, oday, lastFC, tm, td;
	char str[16];

	if (mode == 0)
		/* 何も処理を行わない */
		return;

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	omonth = pcv->month;
	oday = pcv->day;
	if (mode == 1) {
		/* 日付の文字列を取得 */

		getEseVal(&pcv->eseDlg, &tm, 0);
		getEseVal(&pcv->eseDlg, &td, 1);
		if (!checkDate(tm, td)) {
			DMError(D_CONFIRM, "不正な日付が入力されました。");
			return;
		}
		pcv->month = tm;
		pcv->day = td;
		/* 数値調整ボタンに日付を登録 */
		sprintf(str, "\x08%2d月%2d日", pcv->month, pcv->day);
		CMTitleSet(pcv->adjBtnHdl, (_LASCII)str);
		if (pcv->editFlag) {	/* 編集したか？		*/
			/* 現在編集中のデータを保存する */
			saveFile(pcv, omonth, oday, pcv->money, pcv->info[0]);
			postEvent(pcv);
			pcv->editFlag = FALSE; /* 編集フラグをクリアする	*/
		}
		clearCell(&pcv->cashTbl, pcv->windowPtr);
		/* 指定の日付のデータを読み込む */
		loadFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
		/* 全体の書き直し */
		lastFC = GMForeColor(G_LGRAY);
		GMFillRect(&pcv->windowPtr->graph.rect);
		GMForeColor(lastFC);
		addUpdate(pcv->windowPtr, NULL);
		pcv->keMode = 0;
	}
	hideEseDlg(&pcv->eseDlg);	/* 疑似ダイアログを消去する	*/
	pcv->eseFlag = FALSE;
}

/******************************************************************************
 *	reloadData():	日付を変えて小遣いデータを読み込む
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int month	月
 *		int day		日
 */
void reloadData(ComVal *pcv, int month, int day)
{
	int lastFC;
	Rect rc;

	if (pcv->editFlag) {		/* 編集したか？		*/
		/* 現在編集中のデータを保存する */
		saveFile(pcv, pcv->month, pcv->day, pcv->money, pcv->info[0]);
		postEvent(pcv);
		pcv->editFlag = FALSE;	/* 編集フラグをクリアする */
	}
	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	/* 指定の日付のデータを読み込む */
	loadFile(pcv, month, day, pcv->money, pcv->info[0]);
	/* 表と日付表示の書き換え */
	lastFC = GMForeColor(G_LGRAY);
	addUpdate(pcv->windowPtr, &rc);
	GMFillRect(&pcv->cashTbl.rcAll);
	addUpdate(pcv->windowPtr, &pcv->cashTbl.rcAll);
	GMForeColor(lastFC);
}

/******************************************************************************
 *	postEvent():	チャート.Xへデータ変更の通知をする
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void postEvent(ComVal *pcv)
{
	int sendtask;
	Graph *lastGraph;

	/* "チャート.x"のファイル名 */
	static char *fnGraph = "チャート.x";

	sendtask = 0;
	while (1) {
		/* "チャート.x" のタスクＩＤを取得する（TSFindTsknの戻り値の
		   下位16ビットのみ使用する）*/
		sendtask = (short) TSFindTskn(fnGraph, sendtask);
		if (sendtask < 1)
			/* タスクが見付からない場合 */
			break;
		/* タスクが存在していれば "チャート.x" にデータ変更を伝える通知
		   イベントを作成する */
		pcv->event.ts.whom = pcv->month;
		pcv->event.ts.whom2 = pcv->day;
		pcv->event.ts.when = EMSysTime();
		pcv->event.ts.what2 = DATA_CHANGE;
		pcv->event.ts.taskID = TSGetID();
		lastGraph = GMGetGraph(); /* カレントグラフを退避する	*/
		TSSendMes(sendtask, &pcv->event); /* イベントを送る	*/
		GMSetGraph(lastGraph);	/* カレントグラフを元に戻す	*/
	}
}
