/******************************************************************************
 *	almain.c:	目覚まし時計
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	機能説明:
 *
 *	デジタル表示で、時刻の表示をする時計のサンプルです。
 *	初期画面では現在時刻と、設定時刻が表示されます。
 *	設定時刻は編集可能で、任意の時刻を設定することができます。
 *	[設定]ボタンを押すか、リタ－ンキ－が押されると、設定された時刻のチェッ
 *	クを行ったあと、それが妥当であれば、アイコンになり、目覚まし時計のビッ
 *	トイメージが表示されます。
 *	目覚まし時計のタスクは、インアクティブな状態でも、アイドルイベントで時
 *	刻の更新を行いますので、アイコンになった時計を画面の端に置いて、別のタ
 *	スクで作業をしていても、時刻の表示は分毎に書き換えられます。
 *	初期画面で設定された時刻に達した場合は、アイコンがアニメ－ションを行い、
 *	かつアラームを鳴らし時間になったことをユ－ザに知らせます。
 *	アイコンからウインドウ、またはウィンドウからアイコンへの移動は、右クリッ
 *	クで出るポップアップメニュ－で選択することができます。
 *
 *	＜時刻表示について＞
 *	ＩＯＣＳの関数のTIMEGET()で現在時刻を取得し、文字列に展開後、アイコン
 *	またはウィンドウの所定位置に描画します。
 *	ウィンドウの場合は、１２ドットのフォントサイズで描画を行いますが、アイ
 *	コンの場合はビットイメージとの関係上、フォントサイズ１０ドットで描画し
 *	ています。
 *
 *	＜バックグラウンドで動くタスク＞
 *	暁子.xもそうですが、他のタスクがアクティブになって、自分のタスクがアク
 *	ティブでなくなっても、動き続けて欲しい場合があります。
 *	本サンプルの時計の処理や、印刷処理などが、これにあたります。
 *	そして、このような場合、アイドルイベントを受け取ることでこれを実現しま
 *	す。
 *
 *	＜アイコンについて＞
 *	SX-WINDOW では、一度起動されたタスクに対して、アイコン状態にするという
 *	インタ－フェイスは用意されていません。
 *	SX-WINDOW ver2.0で、ディレクトリアイコンをドラッグして、デスクトップに
 *	置くといったオペレ－ションが提供されていますが、これは起動される以前の
 *	アイコンであって、前記の事柄とは根本的に異なります。
 *	目覚まし時計では、起動された初期画面のウィンドウで時間を設定し、時計の
 *	ビットイメージ表示になってからは、他のタスクのバックグラウンドで、アイ
 *	コン状の小さなウィンドウになって、時間を刻むといった処理が必要だったの
 *	で、この一連の処理に関しては、完全にアプリケ－ションで管理しています。
 *	アイコン状態に移行する場合は、コントロ－ル類を廃棄し、ウィンドウを一度
 *	廃棄して、アイコン用の小さなウィンドウを改めて作り、そこに時計のビット
 *	イメージを描画します。
 *	アイコンからウィンドウに移行する場合は、この逆の手順を行います。
 *
 *	＜アニメ－ションについて＞
 *	設定された時刻に達したとき、アイコン状態であれば、ビットイメージを高速
 *	に書き換えてアニメ－ションを行います。
 *	"alchart.h" で記述された animaChart が各タイムスライス毎の制御情報です。
 *	百分の何秒後にどのビットイメージを表示し、どのコマで効果音を鳴らすかと
 *	いう情報が、コマ単位に配列になっています。
 *	この場合は、２２枚のビットイメージを使って、６４コマのアニメ－ションを
 *	行います。
 *	目覚まし時計の場合は、以上のアニメ－ションを一度のアイドルイベントで処
 *	理していますが、本来は、１つのタスクがあるイベントで、数秒でも制御を独
 *	占してしまうことは、望ましいことではありません。
 *	その数秒の間、他のタスク、たどえば印刷中のタスクがあった場合は、プリン
 *	タにデ－タを転送する処理が中断されてしまいます。
 *	キ－やマウスのイベントがあっても、処理されないまま、イベントキュ－に溜っ
 *	てしまうことになります。
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <doslib.h>
#include <iocslib.h>
#include <music.h>
#include <music3.h>		/* OPMDRV3.X を使用する時に必要		*/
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
#include "alarm.h"		/* このプログラム固有のヘッダファイル	*/

char _sxkernelcomm[] = SXKERNEL;	/* カーネル起動コマンド		*/

Rect rcSetBtn = { 118, 56, 148, 75 };
Rect rcEdit = { 92, 32, 142, 46 };
Rect rcErace = { 0, 0, 64, 48 };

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
	int bcd, i;
	BOOLEAN resultFlag;

	pcv->windowPtr = NULL;		/* ウィンドウポインタ		*/
	pcv->activeFlag = FALSE;	/* アクティブフラグ		*/
	pcv->eventMask = EVENTMASK;	/* イベントマスク		*/
	pcv->errorCode = 0;		/* エラーコード			*/
	pcv->endFlag = FALSE;		/* 終了フラグ			*/
	pcv->iconFlag = FALSE;
	pcv->pcmDataHdl = NULL;		/* ＰＣＭデータのハンドル	*/

	TSSetAbort(endProc, (long) pcv); /* アボート処理関数を登録する	*/

	if (LOWWORD(SXVer()) < SXVER2) { /* ＳＸシステムのバージョンを調べる */
		pcv->errorCode = 1;	/* バージョン２より古い		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (CHMOD((unsigned char *) "OPM", -1) != -13) {
		pcv->errorCode = 21;	/* ドライバが登録されていない	*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	if (m_version() < 0) {
		pcv->errorCode = 21;	/* ドライバが登録されていない	*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* 待ち状態を示すマウスポインタを表示する */
	EMEnCross();
	resultFlag = loadResource(pcv);	/* リソースをすべて読み込む	*/
	/* 待ち状態を示すマウスポインタを元に戻す */
	EMDeCross();
	if (!resultFlag)		/* 読み込めなかったか？		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	if (!loadPcm(pcv))		/* アラーム用のＰＣＭデータを読み込む */
		return FALSE;

	bcd = TIMEGET();
	pcv->nowTime = TIMEBIN(bcd);
	pcv->alarmTime = 0;
	pcv->animaMode = -1;
	for (i = 0 ; i < 128 ; i++)
		pcv->pcmBufHdl[i] = NULL;

	if (!createWindow(pcv)) {	/* ウィンドウを作成する		*/
		pcv->errorCode = 2;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	/* アクセスページを０～２ページにする */
	GMAPage(G_PAGE0 | G_PAGE1 | G_PAGE2);
	GMForeColor(G_BLACK);		/* フォアグラウンドカラーを黒にする */
	/* バックグラウンドカラーをライトグレーにする */
	GMBackColor(G_LGRAY);
	GMPenMode(G_OR);
	WMShow(pcv->windowPtr);		/* ウィンドウを表示する		*/

	pcv->setBtnHdl = CMOpen(pcv->windowPtr, &rcSetBtn,
		(_LASCII)"\x04設定", TRUE, 0, 0, 1, CI_CHRBTN << 4, 0);
	if (pcv->setBtnHdl == NULL) {
		pcv->errorCode = 3;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	(*pcv->setBtnHdl)->hilite = 0;	/* [設定]ボタンを使用可能に	*/
	CMDraw(pcv->windowPtr);
	if (!createText(pcv)) {		/* テキストエディットを作成する	*/
		pcv->errorCode = 4;	/* 作成できなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* テキストエディットの表示モードをオンにする */
	TMShow(pcv->tEditHdl);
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
	LPoint lpt;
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
	} else {
		lpt = rc.l.l_t;
		rc = winSize;
		/* ウィンドウをオープンする左上座標を設定する */
		GMSlideRect(&rc, lpt);
	}

	/* ウィンドウをオープンする */
	pcv->windowPtr = WMOpen(NULL, &rc, WINTITLE,
		FALSE, WI_STD2 << 4, W_FRONT, TRUE, TSGetID());
	if (pcv->windowPtr == NULL)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	createText():	テキストエディットの作成
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  作成成功
 *				= FALSE: 作成失敗（終了）
 */
BOOLEAN createText(ComVal *pcv)
{
	int errCode;
	Rect rc;
	char str[16];

	static short funcKeyTbl[] = {	/* ファンクションキーアサインテーブル */
		K_HOME,  0,		/* [HOME]	*/
		K_DEL,   0x07,		/* [DEL]	*/
		K_RUP,   0x03,		/* [ROLL UP]	*/
		K_RDOWN, 0x12,		/* [ROLL DOWN]	*/
		K_UNDO,  0,		/* [UNDO]	*/
		K_LEFT,  0x13,		/* [←]		*/
		K_UP,    0x05,		/* [↑]		*/
		K_RIGHT, 0x04,		/* [→]		*/
		K_DOWN,  0x18,		/* [↓]		*/
		K_CLR,   0,		/* [CLR]	*/
		K_HELP,  0,		/* [HELP]	*/
		K_INS,   0,		/* [INS]	*/
		0, 0			/* テーブル終端	*/
	};

	rc = rcEdit;
	rc.d.left += 6;
	rc.d.right -= 6;
	/* テキストエディットを作成する */
	errCode = TMNew2(&rc, &rc, &pcv->windowPtr->graph, &pcv->tEditHdl);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	/* テキストエディットの表示モードをオフにする */
	TMHide(pcv->tEditHdl);
	(*pcv->tEditHdl)->lenMax = 5;	/* 入力最大文字数を設定する	*/
	(*pcv->tEditHdl)->lineHeight = T_LHEIGHT; /* 改行幅を設定する	*/
	(*pcv->tEditHdl)->editMode = 0;	/* 編集モードを通常表示にする	*/
	/* ファンクションキーアサインテーブルを設定する */
	(*pcv->tEditHdl)->funcCode = funcKeyTbl;
	sprintf(str, "%02d:%02d\0", LOWBYTE(HIWORD(pcv->alarmTime)), HIBYTE(pcv->alarmTime));
	TMSetText(pcv->tEditHdl, str, 5);

	/* キャッシュをオンにする */
	errCode = TMCacheON(pcv->tEditHdl, CACHESIZE);
	if (errCode < 0)
		return FALSE;		/* 失敗したのでFALSEを返す	*/

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	idleEvent():	アイドルイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	カーソルを点滅表示を行う。
 */
void idleEvent(ComVal *pcv)
{
	int bin, bcd, lastBC;
	Rect rc;

	/* 効果音を鳴らすためのMMLデータ */
	static char mmldata[] = { "T60@V127@P64O1C2C2C2C2" };

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	bcd = TIMEGET();
	bin = TIMEBIN(bcd) & 0x00ffff00;
	if (bin != pcv->nowTime) {
		/* 分が変わった場合 */
		pcv->nowTime = bin;
		if (pcv->iconFlag) {
			/* アニメーションのための準備 */
			if (pcv->nowTime == pcv->alarmTime) {
				pcv->animaMode = 0;
				pcv->animaWait = EMSysTime();
				MMHdlLock(pcv->pcmDataHdl);
				pcv->pcmChNo = getPcmChannel();
				if (!backupPcm(pcv)) {
					pcv->errorCode = 22;
					/* 終了フラグをセットする */
					pcv->endFlag = TRUE;
					return;
				}
				m_init(1);
				m_alloc(pcv->pcmChNo, 1024);
				m_assign(pcv->pcmChNo, pcv->pcmChNo);
				m_trk(pcv->pcmChNo, mmldata);
			} else {	/* 現在時刻の書き換え */
				rc.l.l_t = LONGWORD(20, 24);
				rc.l.r_b = LONGWORD(20 + 25, 24 + 12);
				addUpdate(pcv->windowPtr, &rc);
			}
		} else {
			/* 時刻の表示を書き換える */
			rc.l.l_t = LONGWORD(92, 14);
			rc.l.r_b = LONGWORD(92 + 36, 14 + 14);
			addUpdate(pcv->windowPtr, &rc);
		}
	} else {
		/* 分の変わり目以外の処理 */
		if (pcv->iconFlag) {
			/* アイコンの場合 */
			if (pcv->animaMode >= 0 && pcv->animaWait <= EMSysTime())
				turnClock(pcv); /* アニメーション処理	*/
		} else if (pcv->activeFlag) {
			/* カーソルを点滅させる */
			lastBC = GMBackColor(G_WHITE);
			TMEventW(pcv->tEditHdl, &pcv->event);
			GMBackColor(lastBC);
		}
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
	int nowTime;
	int lastBC;
	BOOLEAN dClickFlag = FALSE;	/* ダブルクリックフラグ		*/
	LPoint lpt;
	Window *wTemp;			/* テンポラリウィンドウポインタ	*/

	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		nowTime = EMSysTime();
		if (nowTime <= pcv->click + EMDClickGet())
			dClickFlag = TRUE;
		pcv->click = EMSysTime();

		/* ウィンドウがインアクティブで、OPT.1キーが押されてないか？ */
		if (!pcv->activeFlag && !(pcv->event.ev.how & KS_OPT1)) {
			/* ウィンドウをアクティブにする */
			WMSelect(pcv->windowPtr);
			if (!pcv->iconFlag) {
				/* ボタンが押された場所のパートコードを取得する */
				partCode = WMFind(pcv->event.ev.where.x_y, &wTemp);
				/* タイトルバー以外か、左ボタンが離されたか？ */
				if (partCode != W_INDRAG || !EMLStill())
					return;
			}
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
			/* 自分をカレントグラフにする */
			GMSetGraph(&pcv->windowPtr->graph);
			/* アイコンの場合はアイコン移動処理 */
			if (pcv->iconFlag) {
				dragIcon(pcv, dClickFlag);
				break;
			}
			/* ウィンドウの場合はボタン押されたかチェック */
			lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
			if (GMPtInRect(&rcEdit, lpt)) {
				lastBC = GMBackColor(G_WHITE);
				TMEventW(pcv->tEditHdl, &pcv->event);
				GMBackColor(lastBC);
			}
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
	int partCode;			/* コントロールのパートコード	*/
	Control **ctrlHdl;		/* コントロールハンドル		*/

	GMSetGraph(&pcv->windowPtr->graph); /* 自分をカレントグラフにする */
	/* マウスのボタンが押されている間、コントロールの各種処理をシステムに
	   任せて、コントロールハンドルとボタンが押された、または離された場所
	   のパートコードを取得する */
	partCode = SXCallCtrlM(pcv->windowPtr, &pcv->event, 0, 0, 0, &ctrlHdl);
	/* 文字ボタンで、ハンドルが一致したら */
	if (partCode == C_INBTTN && ctrlHdl == pcv->setBtnHdl)
		/* 入力時間が妥当な場合は、設定後アイコンになる */
		if (checkAlarmTime(pcv))
			if (!gotoIcon(pcv))
				pcv->endFlag = TRUE; /* 終了フラグをセットする */
}

/******************************************************************************
 *	msRDownEvent():	マウスライトダウンイベント処理
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	注釈:	ウィンドウ上でマウスの右ボタンが押された場合の処理を行う。
 */
void msRDownEvent(ComVal *pcv)
{
	int lastBC;
	LPoint lpt;

	/* イベントが自分のウィンドウか？ */
	if (pcv->event.ev.whom.win == pcv->windowPtr) {
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		lpt = GMGlobalToLocal(pcv->event.ev.where.x_y);
		if (GMPtInRect(&rcEdit, lpt)) {
			if (!pcv->iconFlag) {
				lastBC = GMBackColor(G_WHITE);
				TMEventW(pcv->tEditHdl, &pcv->event);
				GMBackColor(lastBC);
			}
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

	static char *menuItem[2] = {	/* メニューアイテム		*/
		"アラーム設定,終了",
		"アイコン化,^Q終了"
	};

	/* メニュー定義文字列の作成 */
	strcpy(str, ((pcv->iconFlag) ? menuItem[0] : menuItem[1]));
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
	case 1:				/* アラーム設定、アイコン化	*/
		if (pcv->iconFlag) {
			if (!gotoWindow(pcv))
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
		} else {
			if (!gotoIcon(pcv))
				/* 終了フラグをセットする */
				pcv->endFlag = TRUE;
		}
		break;
	case 2:				/* 終了				*/
		if (pcv->iconFlag)
			pcv->endFlag = TRUE; /* 終了フラグをセットする	*/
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
	int keyCode;			/* キーコード			*/
	int shortCut;			/* ショートカットキー		*/
	int lastBC;

	if (!pcv->iconFlag) {		/* アイコンでないか？		*/
		/* キーコードをファンクションキーアサインテーブルで変換する */
		keyCode = TMKeyToAsk(pcv->tEditHdl, &pcv->event);
		if (keyCode == -2) {	/* テーブルに登録されてないか？	*/
			/* OPT.1キーが押されたか？ */
			if (pcv->event.ev.how & KS_OPT1) {
				/* キー入力した文字を大文字に変換する */
				shortCut = toupper((int) pcv->event.ev.whom.key.ascii);
				if (shortCut == 'Q') { /* 終了か？	*/
					/* 終了フラグをセットする */
					pcv->endFlag = TRUE;
					return;
				}
			}
			/* リターンキーが押されたか？ */
			if (pcv->event.ev.whom.key.ascii == '\r') {
				if (checkAlarmTime(pcv)) /* 入力時間をチェックする */
					if (!gotoIcon(pcv)) /* アイコンへ */
						/* 終了フラグをセットする */
						pcv->endFlag = TRUE;

				return;
			}
		}
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		lastBC = GMBackColor(G_WHITE);
		TMEventW(pcv->tEditHdl, &pcv->event); /* 通常のキー処理を行う */
		GMBackColor(lastBC);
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
		/* 自分をカレントグラフにする */
		GMSetGraph(&pcv->windowPtr->graph);
		/* アクセスページを０と１ページにする */
		GMAPage(G_PAGE0 | G_PAGE1);
		GMFontMode(G_PSET);
		if (pcv->activeFlag && !pcv->iconFlag)
			TMCaret(pcv->tEditHdl, 0); /* カーソルを消去する */
		WMUpdate(pcv->windowPtr); /* アップデートを開始する	*/
		drawGraph(pcv);		/* ウィンドウ内部を描画する	*/
		WMUpdtOver(pcv->windowPtr); /* アップデートを終了する	*/
		if (pcv->activeFlag && !pcv->iconFlag)
			TMCaret(pcv->tEditHdl, 1); /* カーソルを表示する */
	}
}

/******************************************************************************
 *	drawGraph():	ウィンドウ内部の描画
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void drawGraph(ComVal *pcv)
{
	int lastBC, lastFC;
	Rect rc;
	char str[16];

	static Rect rctime    = { 92, 14, 142, 28 };
	static Rect rectFrame = { 10, 10, 150, 50 };

	if (pcv->iconFlag) {		/* アイコン状態の場合の描画処理	*/
		lastFC = GMForeColor(G_LGRAY);
		GMFontSize(LONGWORD(10, 10));
		GMFillRect(&rcErace);
		putUdPat3(pcv, pcv->iconImg[0], LONGWORD(0, 8));
		GMForeColor(lastFC);

		GMBackColor(G_LGRAY);
		GMMove(LONGWORD(20, 24));
		sprintf(str, "%02d:%02d\0", LOWBYTE(HIWORD(pcv->nowTime)), HIBYTE(pcv->nowTime));
		GMDrawStrZ(str);
	} else {			/* ウィンドウ状態の場合の描画処理 */
		GMFontSize(LONGWORD(12, 12));
		GMBackColor(G_LGRAY);
		GMShadowRect(&rectFrame); /* 影付きレクタングル描画		*/

		GMShadowStrZ("現在時刻", LONGWORD(26, 14));
		GMShadowStrZ("ｱﾗｰﾑ時刻", LONGWORD(26, 32));

		rc = rctime;
		GMInsetRect(&rc, LONGWORD(-2, -1));
		GMShadowRect(&rc);
		GMMove(LONGWORD(rctime.d.left + 6, rctime.d.top));
		sprintf(str, "%02d:%02d\0", LOWBYTE(HIWORD(pcv->nowTime)), HIBYTE(pcv->nowTime));
		GMDrawStrZ(str);

		lastBC = GMBackColor(G_WHITE);
		rc = rcEdit;
		GMInsetRect(&rc, LONGWORD(-2, -1));
		GMShadowRect(&rc);
		sprintf(str, "%02d:%02d\0", LOWBYTE(HIWORD(pcv->alarmTime)), HIBYTE(pcv->alarmTime));
		TMSetText(pcv->tEditHdl, str, 5);
		TMUpDate3(pcv->tEditHdl, &rcEdit); /* テキストの文字列を描画する */
		GMBackColor(lastBC);
		CMDraw(pcv->windowPtr);	/* コントロールの描画		*/
	}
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
		if (!pcv->iconFlag) {
			/* ウィンドウ状態の場合は、カーソルの表示 */
			TMCaret(pcv->tEditHdl, 1);
			/* アクティブ時のイベントマスクをセットする */
			pcv->eventMask = EVENTMASK | EM_KEYDOWN;
		}
	/* イベントが他のウィンドウで、自分がアクティブ状態か？ */
	} else if (pcv->activeFlag) {
		pcv->activeFlag = FALSE; /* アクティブフラグをクリアする */
		if (!pcv->iconFlag) {
			/* ウィンドウ状態の場合は、カーソルの消去 */
			TMCaret(pcv->tEditHdl, 0);
			/* インアクティブ時のイベントマスクをセットする */
			pcv->eventMask = EVENTMASK;
		}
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
	} errInfo[] = {
		{  1, 1, D_RED,    "SX SYSTEMのバージョンが違います。" },
		{  2, 2, D_RED,    "ウィンドウが作成できません。" },
		{  3, 2, D_RED,    "コントロールが作成できません。" },
		{  4, 2, D_RED,    "テキストエディットが作成できません。" },
		{  6, 1, D_RED,    "メニューが作成できません。" },
		{  8, 2, D_YELLOW, "メモリが確保できません。" },
		{ 11, 2, D_RED,    "リソースファイルが見付かりません。" },
		{ 12, 2, D_RED,    "リソースファイルがオープンできません。" },
		{ 13, 2, D_RED,    "リソースの読み込みに失敗しました。" },
		{ 21, 2, D_RED,    "OPMDRV3が登録されていません。" },
		{ 22, 2, D_RED,    "効果音が使用できません。" },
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

	/* ウィンドウポインタが確保されたままか？ */
	if (pcv->windowPtr != NULL) {
		restorePcm(pcv);
		/* ＰＣＭデータのハンドルを解放する */
		MMHdlDispose(pcv->pcmDataHdl);
		for (i = 0; i < FRAME; i++)
			/* ビットイメージハンドルを解放する */
			MMHdlDispose(pcv->iconImg[i]);
		if (!pcv->iconFlag) {
			if (pcv->tEditHdl != NULL)
				/* テキストエディットハンドルを廃棄する */
				TMDispose(pcv->tEditHdl);
			CMKill(pcv->windowPtr); /* コントロールの廃棄 */
		}
		WMDispose(pcv->windowPtr); /* ウィンドウを廃棄する	*/
}

	exit(code);			/* プログラムを終了する		*/
}

/******************************************************************************
 *	loadResource():	リソースファイルの読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  読み込み成功
 *				= FALSE: 読み込み失敗
 */
BOOLEAN loadResource(ComVal *pcv)
{
	int i, errCode;
	Handle resHdl;
	Task task;			/* タスク管理レコード		*/
	char drv[2], path[65], node[19], ext[5], nWork[23];
	char szFile[TS_NAMEMAX];	/* フルパスでファイル名が戻るバッファ */

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	strsfn(task.name, drv, path, node, ext); /* タスク名を分解する	*/
	/* タスク名よりリソースファイル名を作成する */
	strcpy(nWork, node);
	strcat(nWork, ".lb");
	strmfn(szFile, drv, path, "", ""); /* 検索パスを作成する	*/
	/* リソースファイルを検索する */
	errCode = TSSearchFile(nWork, szFile, szFile);
	if (errCode < 0) {		/* リソースファイルが見付からない */
		pcv->errorCode = 11;	/* 見付からなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	resHdl = TSResOpen(szFile);	/* リソースファイルをオープン */
	if (resHdl == NULL) {
		pcv->errorCode = 12;	/* オープンできなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}
	errCode = TSResLoad();
	if (errCode < 0) {
		pcv->errorCode = 13;	/* 読み込めなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	for (i = 0; i < FRAME; i++)
		copyResource(TSRscGet('PAT3', i + 128), (Handle *) &pcv->iconImg[i]);

	TSResRemove();			/* リソースを廃棄する */
	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	copyResource():	リソースハンドルのコピー
 ******************************************************************************
 *	引数:	Handle src	コピー元のハンドル
 *		Handle *dst	複写したハンドルを格納するポインタ
 */
void copyResource(Handle src, Handle *dst)
{
	int hsize;

	hsize = MMHdlSizeGet(src);
	*dst = MMChHdlNew(hsize + 8);
	memcpy(**dst, *src, (size_t) hsize);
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
