/******************************************************************************
 *	radio.h:	radio.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x0cラジオボタン")

/* ウィンドウサイズ */
#define WIN_H		230		/* ウィンドウの幅		*/
#define WIN_V		80		/* ウィンドウの高さ		*/

/* ラジオボタンのタイトル表示位置 */
#define TTL1_X		58		/* ラジオボタン１のＸ座標	*/
#define TTL1_Y		20		/*        〃       Ｙ座標	*/
#define TTL2_X		(TTL1_X + 80)	/* ラジオボタン２のＸ座標	*/
#define TTL2_Y		TTL1_Y		/*        〃       Ｙ座標	*/

/* ラジオボタンの表示位置 */
#define RAD1_X		(TTL1_X + 2)	/* ラジオボタン１のＸ座標	*/
#define RAD1_Y		(TTL1_Y + 16)	/*        〃       Ｙ座標	*/
#define RAD2_X		(TTL2_X + 2)	/* ラジオボタン２のＸ座標	*/
#define RAD2_Y		RAD1_Y		/*        〃       Ｙ座標	*/

/* イベントマスク */
#define EVENTMASK	(EM_MSLDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)
/*
 *	構造体宣言
 */
typedef struct ComVal {			/* 共通変数			*/
	Window *windowPtr;		/* ウィンドウポインタ		*/
	BOOLEAN activeFlag;		/* アクティブフラグ		*/
	TsEvent event;			/* イベントレコード		*/
	int eventMask;			/* イベントマスク		*/
	int errorCode;			/* エラーコード			*/
	BOOLEAN endFlag;		/* 終了フラグ			*/
	/* ラジオボタン１のコントロールハンドル */
	Control **radBtn1Hdl;
	/* ラジオボタン２のコントロールハンドル */
	Control **radBtn2Hdl;
} ComVal;
/*
 *	関数プロトタイプ
 */
/* radio.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);	/* ラジオボタンの作成		*/
void msLDownEvent(ComVal *);
void checkControl(ComVal *);		/* ラジオボタンの状態チェック	*/
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
