/******************************************************************************
 *	slide.h:	slide.c用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x12スライドボリューム")

/* ウィンドウサイズ */
#define WIN_H		240		/* ウィンドウの幅	*/
#define WIN_V		80		/* ウィンドウの高さ	*/

/* スライドボリュームの表示位置 */
#define SLD_X		82		/* Ｘ座標		*/
#define SLD_Y		35		/* Ｙ座標		*/
#define SLD_W		101		/* 幅			*/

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
	/* スライドボリュームのコントロールハンドル */
	Control **sldVolHdl;
} ComVal;
/*
 *	関数プロトタイプ
 */
/* slide.c */
BOOLEAN init(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);	/* スライドボリュームの作成	*/
void msLDownEvent(ComVal *);
void checkControl(ComVal *);		/* スライドボリュームの状態チェック */
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
void drawVal(ComVal *, Control **, LPoint);
void calcScale(Rect *, int);
void drawScale(int, LPoint);
