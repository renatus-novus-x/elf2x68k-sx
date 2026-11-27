/******************************************************************************
 *	inpout.h:	inpout.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x10文字列入出力処理")

/* ウィンドウサイズ */
#define WIN_H		485		/* ウィンドウの幅	*/
#define WIN_V		195		/* ウィンドウの高さ	*/

/* テキスト入力欄の表示位置 */
#define TXT_L		4		/* 左端座標		*/
#define TXT_T		2		/* 上端座標		*/
#define TXT_R		(WIN_H - 1)	/* 右端座標		*/
#define TXT_B		(WIN_V - 1)	/* 下端座標		*/

#define CACHESIZE	4096		/* キャッシュサイズ	*/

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
	TEdit **tEditHdl;		/* テキストエディットハンドル	*/
} ComVal;
/*
 *	関数プロトタイプ
 */
/* inpout.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createText(ComVal *);
void idleEvent(ComVal *);
void msLDownEvent(ComVal *);
void msRDownEvent(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
