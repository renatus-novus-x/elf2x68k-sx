/******************************************************************************
 *	adjust.h:	adjust.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x0e数値調整ボタン")

/* ウィンドウサイズ */
#define WIN_H		240		/* ウィンドウの幅	*/
#define WIN_V		80		/* ウィンドウの高さ	*/

/* 数値調整ボタンの表示位置 */
#define ADJ_X		81		/* Ｘ座標		*/
#define ADJ_Y		25		/* Ｙ座標		*/

/* 数値調整ボタンのリピート時間（1／100秒単位）*/
#define ADJFIRST	40		/* リピート開始時間	*/
#define ADJNEXT		12		/* リピート間隔		*/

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
	/* 数値調整ボタンのコントロールハンドル */
	Control **adjBtnHdl;
} ComVal;
/*
 *	関数プロトタイプ
 */
/* adjust.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);	/* 数値調整ボタンの作成		*/
void msLDownEvent(ComVal *);
void checkControl(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
void repeatAdjBtn(ComVal *, int);	/* 数値調整ボタンのリピート処理	*/
