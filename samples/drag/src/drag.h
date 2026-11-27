/******************************************************************************
 *	drag.h:		drag.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x16ドラッグ処理(内容表示)")

/* ウィンドウサイズ */
#define WIN_H		484		/* ウィンドウの幅		*/
#define WIN_V		128		/* ウィンドウの高さ		*/

#define TSIZE_H		80		/* テキストの表示行数		*/
#define TSIZE_V		10
#define LHEIGHT		12		/* テキストの改行幅(ドット）	*/
#define F_READ		0

/* イベントマスク */
#define EVENTMASK	(EM_MSLDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)

/* 属性マスク */
#define ATTRMASK	(TS_SYSTEM | TS_VOLID | TS_SUBDIR | TS_ARCH)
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
	char text[1024];		/* テキストバッファ	*/
	int length;			/* テキストの長さ	*/
} ComVal;
/*
 *	関数プロトタイプ
 */
/* drag.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
void msLDownEvent(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void dropIcon(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
BOOLEAN loadFile(ComVal *, char *);
