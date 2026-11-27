/******************************************************************************
 *	check.h:	check.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x10チェックボックス")

/* ウィンドウサイズ */
#define WIN_H		250		/* ウィンドウの幅	*/
#define WIN_V		80		/* ウィンドウの高さ	*/

/* チェックボックスの表示位置 */
#define CHK_X		70		/* Ｘ座標		*/
#define CHK_Y		30		/* Ｙ座標		*/
#define TTL_X		(CHK_X + 20)	/* タイトルのＸ座標	*/
#define TTL_Y		(CHK_Y + 1)	/*     〃    Ｙ座標	*/

/* イベントマスク */
#define EVENTMASK	(EM_MSLDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)
/*
 *	構造体宣言
 */
typedef struct ComVal {			/* 共通変数		*/
	Window *windowPtr;		/* ウィンドウポインタ	*/
	BOOLEAN activeFlag;		/* アクティブフラグ	*/
	TsEvent event;			/* イベントレコード	*/
	int eventMask;			/* イベントマスク	*/
	int errorCode;			/* エラーコード		*/
	BOOLEAN endFlag;		/* 終了フラグ		*/
	/* チェックボックスのコントロールハンドル */
	Control **chkBoxHdl;
} ComVal;
/*
 *	関数プロトタイプ
 */
/* check.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);	/* チェックボックスの作成	*/
void msLDownEvent(ComVal *);
void checkControl(ComVal *);		/* チェックボックスの状態チェック */
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
