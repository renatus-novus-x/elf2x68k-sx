/******************************************************************************
 *	scroll.h:	scroll.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x0eスクロール処理")

/* ウィンドウサイズ */
#define WIN_H		300		/* ウィンドウの幅		*/
#define WIN_V		150		/* ウィンドウの高さ		*/

#define FONTSIZE	6
#define DISP_LINE	36

#define SCL_H		0
#define SCL_V		1

/* イベントマスク */
#define EVENTMASK	(EM_IDLE | EM_MSLDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)
/*
 *	構造体宣言
 */
typedef struct ScrlVal {		/* スクロールバーの値		*/
	int val;			/* 現在値			*/
	int max;			/* 最大値			*/
	int dMax;			/* コントロール定義関数のデータ	*/
} ScrlVal;

typedef struct ComVal {			/* 共通変数			*/
	Window *windowPtr;		/* ウィンドウポインタ		*/
	BOOLEAN activeFlag;		/* アクティブフラグ		*/
	TsEvent event;			/* イベントレコード		*/
	int eventMask;			/* イベントマスク		*/
	int errorCode;			/* エラーコード			*/
	BOOLEAN endFlag;		/* 終了フラグ			*/
	/* 横スクロールバーのコントロールハンドル */
	Control **scrlBrHHdl;
	/* 縦スクロールバーのコントロールハンドル */
	Control **scrlBrVHdl;
	BOOLEAN scrollFlag;		/* スクロール中フラグ		*/
	ScrlVal scrlH;			/* 横スクロール値		*/
	ScrlVal scrlV;			/* 縦スクロール値		*/
	int logHeight;			/* 論理表示高さ			*/
	int logWidth;			/* 論理表示幅			*/
	int dispX;			/* 表示開始行			*/
	int dispY;
} ComVal;
/*
 *	関数プロトタイプ
 */
/* scmain.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
void idleEvent(ComVal *);
void msLDownEvent(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);

/* scroll.c */
BOOLEAN createScrollBar(ComVal *);	/* スクロールバーの作成		*/
BOOLEAN checkScrollBar(ComVal *);	/* スクロールバーのチェック	*/
BOOLEAN setScrollOffset(ComVal *, int *);
void setScrollBar(ComVal *);
void calcScrollBar(ComVal *, ScrlVal *, ScrlVal *);
void resizeScrollBar(ComVal *);		/* スクロールバーのサイズ変更	*/
