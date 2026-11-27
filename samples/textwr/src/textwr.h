/******************************************************************************
 *	textwr.h:	textwr.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x0c文字列の描画")

/* ウィンドウサイズ */
#define WIN_H		300		/* ウィンドウの幅	*/
#define WIN_V		120		/* ウィンドウの高さ	*/

/* 文字列の表示位置 */
#define STR1_X		18		/* Ｘ座標		*/
#define STR1_Y		18		/* Ｙ座標		*/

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
} ComVal;
/*
 *	関数プロトタイプ
 */
/* textwr.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
void msLDownEvent(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
