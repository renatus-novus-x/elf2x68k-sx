/******************************************************************************
 *	tmenu.h:	ﾀｲﾄﾙ付ﾒﾆｭｰ.x用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x12タイトル付メニュー")
#define MTITLE		"\x10メニュータイトル" /* メニュータイトル	*/

/* ウィンドウサイズ */
#define WIN_H		240		/* ウィンドウの幅		*/
#define WIN_V		50		/* ウィンドウの高さ		*/

/* イベントマスク */
#define EVENTMASK	(EM_MSLDOWN | EM_MSRDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)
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
	int lastMenu;			/* 前回選択したメニュー番号	*/
	int checkMark;			/* チェックマーク付のメニュー番号 */
} ComVal;
/*
 *	関数プロトタイプ
 */
/* tmenu.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
void msLDownEvent(ComVal *);
void msRDownEvent(ComVal *);
void selectMenu(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
