/******************************************************************************
 *	buttun.h:	buttun.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x0a文字ボタン")

/* ウィンドウサイズ */
#define WIN_H		200		/* ウィンドウの幅	*/
#define WIN_V		80		/* ウィンドウの高さ	*/

/* 文字ボタンの表示位置 */
#define CHR_X		16		/* Ｘ座標		*/
#define CHR_Y		28		/* Ｙ座標		*/
#define STR_X		(CHR_X + 44)	/* 文字列のＸ座標	*/
#define STR_Y		(CHR_Y +  3)	/*    〃   Ｙ座標	*/

/* 文字ボタンの状態 */
enum ChrBtnState {
	NONE,				/* まだ何もしていない	*/
	PRESS,				/* 文字ボタンが押された	*/
	EXEC,				/* 処理を実行する	*/
	NOTEXEC				/* 処理は実行しない	*/
};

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
	Control **chrBtnHdl;		/* 文字ボタンのコントロールハンドル */
	int chrBtnState;		/* 文字ボタンの状態		*/
} ComVal;
/*
 *	関数プロトタイプ
 */
/* buttun.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);	/* 文字ボタンの作成		*/
void msLDownEvent(ComVal *);
void checkControl(ComVal *);		/* 文字ボタンの状態チェック	*/
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
void drawState(ComVal *);
