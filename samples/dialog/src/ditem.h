/******************************************************************************
 *	ditem.h:	ダイアログ.x用ヘッダファイル
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	((_LASCII) "\x10ダイアログの表示")

/* ウィンドウサイズ */
#define WIN_H		210		/* ウィンドウの幅	*/
#define WIN_V		50		/* ウィンドウの高さ	*/

/* 文字ボタンの表示位置 */
#define CHR_X		150		/* Ｘ座標		*/
#define CHR_Y		20		/* Ｙ座標		*/

/* ダイアログの表示位置 */
#define DLG_X		266		/* Ｘ座標		*/
#define DLG_Y		168		/* Ｙ座標		*/
#define DLG_H		236		/* ダイアログの幅	*/
#define DLG_V		176		/* ダイアログの高さ	*/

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
	Handle resFile;			/* リソースファイルへのハンドル	*/
	Control **chrBtnHdl;		/* 文字ボタンのコントロールハンドル */
	int radBtn;			/* ラジオボタンの状態		*/
	int chkBox;			/* チェックボックスの状態	*/
	LASCII text;			/* 編集可能テキストの内容	*/
} ComVal;
/*
 *	関数プロトタイプ
 */
/* dimain.c */
BOOLEAN init(ComVal *);
BOOLEAN openResource(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createControl(ComVal *);
void msLDownEvent(ComVal *);
void checkControl(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);

/* dlgitem.c */
int dialogProc(ComVal *);
int filterProc(Dialog *, Event *);
void setDItemControl(Dialog *, int, int);
int getDItemControl(Dialog *, int);
void setDItemText(Dialog *, int, _LASCII);
void getDItemText(Dialog *, int, _LASCII);
