/******************************************************************************
 *	tedit.h:	ﾃｷｽﾄｴﾃﾞｨﾀ.xのための関数型、構造体マクロ宣言
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 *
 *	定数定義
 */
/* ウィンドウタイトル */
#define WINTITLE	"テキストエディタ"
#define MYNAME		"ﾃｷｽﾄｴﾃﾞｨﾀ.X"

/* テキスト入力欄の表示位置 */
#define TXT_L		4		/* 左端座標		*/
#define TXT_T		2		/* 上端座標		*/

#define FONTSIZE	6		/* 半角文字のサイズ	*/

/* ウィンドウの幅 */
#define WIN_H		(TXT_L + FONTSIZE * 70 + SCRLBR_H)
/* ウィンドウの高さ */
#define WIN_V		(TXT_T + FONTSIZE * 2 * 13 + SCRLBR_H)

#define LINELEN		128
#define MINSIZE_H	363
#define MINSIZE_V	146
#define MAXSIZE_H	(LINELEN * FONTSIZE + SCRLBR_H)
#define MAXSIZE_V	1024
#define ESE_X		16
#define ESE_Y		16

#define CACHESIZE	4096
#define SCROLLINT	20
#define CHKTIME		64

#define NONE		0
#define LOAD		1
#define SAVE		2

/* イベントマスク */
#define EVENTMASK	(EM_IDLE | EM_MSLDOWN | EM_MSRDOWN | EM_UPDATE | EM_ACTIVATE | EM_SYSTEM1 | EM_SYSTEM2)

/* ファイル属性マスク */
#define ATTRMASK	(TS_SYSTEM | TS_VOLID | TS_SUBDIR | TS_ARCH)
/*
 *	構造体宣言
 */
typedef struct ScrlVal {		/* スクロールバーの値		*/
	int val;			/* 現在値			*/
	int max;			/* 最大値			*/
	int dMax;			/* コントロール定義関数のデータ	*/
} ScrlVal;

typedef struct EseDlg {
	Window *windowPtr;
	TEdit **tEditHdl;
	BOOLEAN visible;
	char **title;
	Point ttlPos;
	Rect rcFrame;			/* 外枠のレクタングル		*/
	Rect rcText;
	Rect rcPart;			/* 文字ボタンのパーティション	*/
	/* テキストエディットのディスティネーションレクタングル */
	Rect rcDest;
	Control **execBtnHdl;		/* 実行				*/
	Control **canBtnHdl;		/* 取消				*/
} EseDlg;

typedef struct ComVal {			/* 共通変数			*/
	Window *windowPtr;		/* ウィンドウポインタ		*/
	BOOLEAN activeFlag;		/* アクティブフラグ		*/
	TsEvent event;			/* イベントレコード		*/
	int eventMask;			/* イベントマスク		*/
	int errorCode;			/* エラーコード			*/
	BOOLEAN endFlag;		/* 終了フラグ			*/

	TEdit **tEditHdl;		/* テキストエディットハンドル	*/
	Rect view;			/* ビューレクタングル		*/
	BOOLEAN editFlag;		/* 編集フラグ			*/

	/* 横スクロールバーのコントロールハンドル */
	Control **scrlBrHHdl;
	/* 縦スクロールバーのコントロールハンドル */
	Control **scrlBrVHdl;
	ScrlVal scrlH;			/* 横スクロール値		*/
	ScrlVal scrlV;			/* 縦スクロール値		*/
	/* スクロールバーのチェック間隔のワーク */
	int scrlTime;
	int scrlShift;			/* スクロール計算用ワーク	*/
	BOOLEAN scrlFlag;		/* スクロール中のフラグ		*/

	EseDlg eseDlg[2];		/* 疑似ダイアログ用ワーク	*/
	/* 疑似ダイアログ表示状態フラグ（0=非表示、1=LOAD、2=SAVE）*/
	int eseFlag;
	char fileName[TS_NAMEMAX];	/* 現在編集中のファイル名	*/

	short ctrlKeyTbl[16];		/* 固有のコントロールキーテーブル */
} ComVal;
/*
 *	外部変数宣言
 */
extern short funcKeyTbl[];		/* ファンクションキーアサインテーブル */
/*
 *	関数プロトタイプ
 */
/* tedit.c */
BOOLEAN init(ComVal *);
BOOLEAN checkTask(ComVal *);
BOOLEAN createWindow(ComVal *);
BOOLEAN createText(ComVal *);
void idleEvent(ComVal *);
void msLDownEvent(ComVal *);
void msRDownEvent(ComVal *);
void selectMenu(ComVal *);
void keyDownEvent(ComVal *);
void updateEvent(ComVal *);
void drawGraph(ComVal *);
void activateEvent(ComVal *);
void systemEvent(ComVal *);
void dropIcon(ComVal *);
void showErrDialog(ComVal *);
void endProc(int, ComVal *);
int sameFile(ComVal *, char *);
void resizeView(ComVal *);
void setWinTitle(ComVal *);
void addUpdate(Window *, Rect *);

/* tescroll.c */
BOOLEAN createScrollBar(ComVal *);
int checkScrollBar(ComVal *);
void setScrollBar(ComVal *);
void calcScrollBar(ComVal *, ScrlVal *, ScrlVal *);
void resizeScrollBar(ComVal *);

/* tefile.c */
BOOLEAN loadCnfFile(ComVal *);
int readFile(ComVal *, char *);
void saveFile(ComVal *);
void getFileName(ComVal *, int);
BOOLEAN checkDrive(ComVal *, char *, int);
void newFile(ComVal *, char *);
void setName(ComVal *, char *);
BOOLEAN writeFile(ComVal *);

/* teese.c */
BOOLEAN openEseDlg(EseDlg *, Window *, char *);
void closeEseDlg(EseDlg *);
void drawEseDlg(EseDlg *);
void showEseDlg(EseDlg *);
void hideEseDlg(EseDlg *);
BOOLEAN createEseText(EseDlg *);
BOOLEAN createEseControl(EseDlg *);
void caretEseDlg(EseDlg *, BOOLEAN);
int eseDlgEvent(EseDlg *, TsEvent *);
BOOLEAN dropEseIcon(EseDlg *, TsEvent *);
int getEseStr(EseDlg *, char *);
int setEseStr(EseDlg *, char *, int);
void setClip(Window *, Rect *);
void releaseClip(Window *);
