/******************************************************************************
 *	sefile.c:	ファイルのロード、セーブ処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1993 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <stat.h>
#include <io.h>
#include <doslib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "sedit.h"		/* このプログラム固有のヘッダファイル	*/

/******************************************************************************
 *	readFile():	ファイルの読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	int		>= 0: 読み込み成功
 *				= -1: 読み込み失敗
 *				= -2: ファイルが見つからない
 */
int readFile(ComVal *pcv, char *pname)
{
	int hdlProp, fileLen, data, errCode, len;
	FILE *fn;

	fn = fopen(pname, "rb");
	if (fn == NULL)
		return -2;

	pcv->editFlag = FALSE;		/* 編集フラグをクリアする	*/
	if ((*pcv->tEditHdl)->length) {
		/* テキストエディットをすべて消去する */
		TMHide(pcv->tEditHdl);	/* 非表示属性にする		*/
		/* 全範囲領域選択する(表示の変更はしない) */
		TMCheckSel(pcv->tEditHdl, 0, (*pcv->tEditHdl)->length, (*pcv->tEditHdl)->length);
		TMDelete(pcv->tEditHdl); /* セレクト部分を削除する	*/
		TMCacheFlush(pcv->tEditHdl);
		TMShow(pcv->tEditHdl);	/* 表示属性に戻す		*/
	}
	fseek(fn, -1, SEEK_END);
	fileLen = ftell(fn);		/* ファイルサイズを求める	*/
	fseek(fn, 0, SEEK_SET);

	if (fileLen) {
		/* ハンドルの属性を保存 */
		hdlProp = MMHdlPropGet((*pcv->tEditHdl)->text);
		/* ハンドル を <unlocked block> にする */
		MMHdlUnlock((*pcv->tEditHdl)->text);
		/* ハンドルのサイズを変更する */
		errCode = MMHdlSizeSet((*pcv->tEditHdl)->text, fileLen + 8);
		/* ハンドルの属性を元に戻す */
		MMHdlPropSet((*pcv->tEditHdl)->text, hdlProp);
		if (errCode < 0) {
			fclose(fn);
			pcv->errorCode = 8; /* メモリが確保できなかった	*/
			return -1;
		}
		len = fread((unsigned char *) *(*pcv->tEditHdl)->text, sizeof(char), (size_t) fileLen, fn);
		/* バイナリモードでファイルをオープンしているので、
		   テキストの終了コード EOF('\x1a')を読み込まないようにする */
		fseek(fn, -1, SEEK_END);
		data = fgetc(fn);
		if (data != '\x1a') {
		/* ファイルの最後が EOF で終わってない場合 */
			(*(*pcv->tEditHdl)->text)[len] = data;
			len++;
			fileLen++;
			data = 0;
		}
		if (len < fileLen) {
			fclose(fn);
			pcv->errorCode = 11; /* リードエラー		*/
			return -1;
		}
		TMHide(pcv->tEditHdl);
		(*pcv->tEditHdl)->length = fileLen;
		/* テキストエディットの段落情報をを再計算する */
		TMSetSelCal(pcv->tEditHdl, 0, 0, 0);
		/* テキストエディットの先頭行までスクロール */
		TMPinScroll(pcv->tEditHdl);
		TMShow(pcv->tEditHdl);
		/* テキストエディット全体をアップデートする */
		addUpdate(pcv->windowPtr, &pcv->view);
	}
	fclose(fn);
	strcpy(pcv->fileName, pname);	/* ファイル名をワークに登録する	*/
	setWinTitle(pcv, pcv->fileName); /* ウィンドウタイトルを設定する */

	return 0;
}

/******************************************************************************
 *	saveFile():	ファイルのセーブ
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void saveFile(ComVal *pcv)
{
	char fWork[TS_NAMEMAX];

	strcpy(fWork, pcv->fileName);
	/* ファイル名とドライブの状態をチェックする */
	if (!checkDrive(pcv, fWork, 0)) {
		showErrDialog(pcv); /* エラーダイアログを表示する */
		pcv->errorCode = 0; 
		return;
	}
	setWinTitle(pcv, fWork);	/* ウィンドウタイトルを設定する	*/

	writeFile(pcv, fWork);		/* ファイルへの書き込み		*/
	if (pcv->errorCode != 0)	/* エラーが発生したか？		*/
		showErrDialog(pcv);	/* エラーダイアログを表示する	*/

	TMCaret(pcv->tEditHdl, 1);
}

/******************************************************************************
 *	checkDrive():		ファイル名、ドライブのチェック
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		char *fName	ファイル名へのポインタ
 *		int mode	ファイルのアクセスモード
 *				= 0: 保存
 *				= 1: 読み込み
 *	戻り値:	BOOLEAN		= TRUE:  正常終了
 *				= FALSE: 異常終了
 */
BOOLEAN checkDrive(ComVal *pcv, char *fName, int mode)
{
	int stat;
	struct NAMECKBUF nminf;

	/* 入力されたファイル名を分解・検査 */
	stat = NAMECK((unsigned char *) fName, &nminf);
	if (stat != 0) {
		pcv->errorCode = 14;	/* ファイル名がおかしい		*/
		return FALSE;
	}
	/* フルパス名を作成する */
	strmfn(fName, (char *) nminf.drive, (char *) nminf.path, (char *) nminf.name, (char *) nminf.ext);

	/* 指定ファイル名のドライブの状態を取得する */
	stat = TSDrvctrl(0, nminf.drive[0] & 0x1f);
	/* ドライブが準備されているかをチェックする */
	if ((stat & 0x06) != 0x02) {
		pcv->errorCode = 15;	/* 準備ができていない		*/
		return FALSE;
	}
	/* プロテクトされているかどうかをチェックする */
	if (mode == 0 && (stat & 0x0a) == 0x0a) {
		pcv->errorCode = 16;	/* ライトプロテクト		*/
		return FALSE;
	}

	return TRUE;
}

/******************************************************************************
 *	writeFile():	ファイルへの書き込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  保存処理終了
 *				= FALSE: 取消または異常終了
 */
BOOLEAN writeFile(ComVal *pcv, char *pname)
{
	int len;
	FILE *fn;

	fn = fopen(pname, "wb");
	if (fn == NULL) {
		pcv->errorCode = 13;	/* ファイルができなかった	*/
		return FALSE;
	}
	TMCacheFlush(pcv->tEditHdl);	/* キャッシュをフラッシュする */
	/* ファイルに書き込む */
	len = fwrite((unsigned char *) *(*pcv->tEditHdl)->text, sizeof(char), (size_t)(*pcv->tEditHdl)->length, fn);
	if (len != (*pcv->tEditHdl)->length) {
		pcv->errorCode = 12;	/* ライトエラー			*/
		return FALSE;
	}
	/* ファイルの最後に EOF のコードを付加する */
	fseek(fn, 0, SEEK_END);
	fputc('\x1a', fn);
	pcv->editFlag = FALSE;		/* 編集フラグをクリアする	*/
	fclose(fn);

	return TRUE;
}
