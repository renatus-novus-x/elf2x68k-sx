/******************************************************************************
 *	tefile.c:	ファイルのロード、セーブ処理関数
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <stat.h>
#include <io.h>
#include <doslib.h>
#include <iocslib.h>
#include <sxmemory.h>		/* メモリマンを利用するときに必要	*/
#include <sxgraph.h>		/* グラフ系マネージャを利用するときに必要 */
#include <control.h>		/* コントロールマンを利用するときに必要	*/
#include <dialog.h>		/* ダイアログマンを利用するときに必要	*/
#include <text.h>		/* テキストマンを利用するときに必要	*/
#include <task.h>		/* タスクマンを利用するときに必要	*/
#include "tedit.h"		/* このプログラム固有のヘッダファイル	*/

/******************************************************************************
 *	loadCnfFile():	コンフィグレーションファイルの読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  読み込み成功
 *				= FALSE: 読み込み失敗（終了）
 */
BOOLEAN loadCnfFile(ComVal *pcv)
{
	int size, i, cnt, flag, no = 0;
	int errCode;			/* エラーコード			*/
	char c;
	FILE *fn;
	Task task;			/* タスク管理レコード		*/
	char drv[2], path[65], node[19], ext[5];
	char name[23], fileName[TS_NAMEMAX];
	char buf[64], num[5];

	TSGetTdb(&task, TS_OWN);	/* タスク管理レコードを取得する	*/
	strsfn(task.name, drv, path, node, ext); /* タスク名を分解する	*/
	strcpy(name, node);		/* リソースファイル名を作成する	*/
	strcat(name, ".CNF");
	strmfn(fileName, drv, path, "", ""); /* 検索パスを作成する	*/
	/* コンフィグレーションファイルを検索する */
	errCode = TSSearchFile(name, fileName, fileName);
	if (errCode < 0) {
		pcv->errorCode = 17;	/* 見付からなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	/* デフォルトのコントロールキーテーブルをコピーする */
	/* port patch (elf2x68k): the B_MEMSTR copy of the default control-key
	   table is skipped. With the bundled CNF (which assigns every key
	   slot 00-10) the parse below overwrites all copied slots, so the
	   result is identical; executing the copy in this environment
	   leads to a later system error 1 (see B-LOG checkpoint 2). */
	if (0) B_MEMSTR((unsigned char *)(*pcv->tEditHdl)->ctrlCode, (unsigned char *) pcv->ctrlKeyTbl, sizeof(short) * 8);
	/* コンフィグレーションファイルをオープンする */
	fn = fopen(fileName, "rb");
	if (fn == NULL) {
		pcv->errorCode = 18;	/* オープンできなかった		*/
		return FALSE;		/* 失敗したのでFALSEを返す	*/
	}

	size = 50;
	/* 1行分のデータを読み出す */
	while (fgets(buf, size, fn) != NULL) {
		/* データの解析を行う */
		for (i = 0, cnt = 0, flag = 0; i < size; i++) {
			/* id番号の取得 */
			if (flag == 0 && buf[i] >= '0' && buf[i] <= '9')
				num[cnt++] = buf[i];
			/* ；以下をコメントと見なし次の行の読み出しに移る */
			else if (buf[i] == ';')
				break;
			/* id番号を取得し処理フラグを設定する */
			else if (flag == 0 && cnt != 0) {
				if (cnt > 2)
					break;
				no = (num[0] & 0x0f) * 10;
				no += num[1] & 0x0f;
				cnt = 0;
				switch (no) {
				case 11: /* TABサイズの設定を行う	*/
					flag = 2;
					break;
				case 12: /* 改行コードの表示を決定する	*/
					flag = 3;
					break;
				case 13: /* EOFコードの表示を決定する	*/
					flag = 4;
					break;
				default:
					if (no >= 0 && no <= 10)
						/* コントロールキーテーブルを
						   設定する */
						flag = 1;
					break;
				}
				if (flag == 0)
					break;
			/* コントロールキーテーブルの設定 */
			} else if (flag == 1 && buf[i] == '^') {
				c = buf[++i];
				/* アルファベット以外は対象外 */
				if (!(c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z'))
					break;
				/* コントロールキーテーブルを作成する */
				pcv->ctrlKeyTbl[no] = c & 0x1f;
				break;
			/* データの取得を行う */
			} else if (flag >= 2 && flag <= 4 && buf[i] >= '0' && buf[i] <= '9') {
				num[cnt++] = buf[i];
			/* TABサイズの設定 */
			} else if (flag == 2 && cnt != 0) {
				if (cnt <= 2) {
					no = num[0] & 0x0f;
					if (cnt != 1)
						no = no * 10 + (num[1] & 0x0f);
					(*pcv->tEditHdl)->tabSize = no * FONTSIZE;
					cnt = 0;
				}
				break;
			/* 改行コード表示 */
			} else if (flag == 3 && cnt != 0) {
				/* '0'(0x30) または '1'(0x31) のときのみ対応 */
				if (cnt == 1 && (num[0] == '0' || num[0] == '1')) {
					(*pcv->tEditHdl)->editMode &= ~T_SHOWCR;
					if (num[0] == '1')
						(*pcv->tEditHdl)->editMode |= T_SHOWCR;
				}
				break;
			/* [EOF]表示 */
			} else if (flag == 4 && cnt != 0) {
				/* '0'(0x30) または '1'(0x31) のときのみ対応 */
				if (cnt == 1 && (num[0] == '0' || num[0] == '1')) {
					(*pcv->tEditHdl)->editMode &= ~T_SHOWEOF;
					if (num[0] == '1')
						(*pcv->tEditHdl)->editMode |= T_SHOWEOF;
				}
				break;
			}
		}
	}
	fclose(fn);			/* ファイルをクローズする	*/

	/* コントロールキーテーブルのアドレスを置き換える。
	   デフォルトで設定されているテーブルは、SXシステム内に用意されている
	   静的なテーブルのため、直接書き換えてはいけません */
	(*pcv->tEditHdl)->ctrlCode = pcv->ctrlKeyTbl;

	return TRUE;			/* 成功したのでTRUEを返す	*/
}

/******************************************************************************
 *	readFile():	ファイルの読み込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	int		>= 0: 読み込み成功
 *				= -1: 読み込み失敗
 *				= -2: ファイルが見付からない
 */
int readFile(ComVal *pcv, char *pname)
{
	FILE *fn;
	int hdlProp, fileLen, data, errCode, len;

	fn = fopen(pname, "rb");
	if (fn == NULL)
		return -2;

	pcv->editFlag = FALSE;		/* 編集フラグをクリアする	*/
	if ((*pcv->tEditHdl)->length) {
		/* テキストエディットをすべて消去する */
		TMHide(pcv->tEditHdl);	/* 非表示属性にする		*/
		/* 全範囲領域選択する(表示の変更はしない) */
		TMSetSelCal(pcv->tEditHdl, 0, (*pcv->tEditHdl)->length, (*pcv->tEditHdl)->length);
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
		/* ハンドルのロックを解除する */
		MMHdlUnlock((*pcv->tEditHdl)->text);
		/* ハンドルのサイズを変更する */
		errCode = MMHdlSizeSet((*pcv->tEditHdl)->text, fileLen + 8);
		/* ハンドルの属性を元に戻す */
		MMHdlPropSet((*pcv->tEditHdl)->text, hdlProp);
		if (errCode < 0) {
			pcv->errorCode = 8; /* メモリが確保できなかった	*/
			fclose(fn);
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
			pcv->errorCode = 11; /* リードエラー		*/
			fclose(fn);
			return -1;
		}
		TMHide(pcv->tEditHdl);
		(*pcv->tEditHdl)->length = fileLen;
		/* テキストエディットの段落情報を再計算する */
		TMSetSelCal(pcv->tEditHdl, 0, T_LENMAX, 0);
		/* テキストエディットの先頭行までスクロールする */
		TMPinScroll(pcv->tEditHdl);
		TMSetSelCal(pcv->tEditHdl, 0, 0, 0);
		TMShow(pcv->tEditHdl);
		/* テキストエディット全体をアップデートする */
		addUpdate(pcv->windowPtr, &pcv->view);
	}
	fclose(fn);
	strcpy(pcv->fileName, pname);	/* ファイル名をワークに登録する	*/
	setWinTitle(pcv);		/* ウィンドウタイトルを設定する	*/

	return 0;
}

/******************************************************************************
 *	saveFile():	ファイルのセーブ
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 */
void saveFile(ComVal *pcv)
{
	/* 疑似ダイアログを表示してファイル名を取得する */
	TMCaret(pcv->tEditHdl, 0);
	pcv->eseFlag = SAVE;
	/* 疑似ダイアログに文字列を設定する */
	setEseStr(&pcv->eseDlg[1], pcv->fileName, (int) strlen(pcv->fileName));
	showEseDlg(&pcv->eseDlg[1]);
}

/******************************************************************************
 *	getFileName():	疑似ダイアログよりファイル名を取得する
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		int num		= 1: [実行]ボタン
 *				= 2: [取消]ボタン
 */
void getFileName(ComVal *pcv, int num)
{
	int mode, len;
	EseDlg *erp;
	char fWork[TS_NAMEMAX];

	/* ファイル入出力モードを取得する */
	mode = pcv->eseFlag;
	if (mode == SAVE)
		mode = NONE;

	/* 読み込みか、保存か、疑似ダイアログワークを選択 */
	erp = &pcv->eseDlg[pcv->eseFlag - 1];
	if (num == 1) {			/* [実行]ボタンか？		*/
		/* 入力文字列をワークにコピーする */
		len = getEseStr(erp, fWork);
		if (len == NULL) {
			/* 文字列が指定されていない場合 */
			hideEseDlg(erp); /* 疑似ダイアログを消去する	*/
			pcv->eseFlag = NONE;
			TMCaret(pcv->tEditHdl, 1);
			return;
		}
		fWork[len] = 0;
		/* ファイル名とドライブの状態をチェックする */
		if (!checkDrive(pcv, fWork, mode))
			return;

		/* ファイル入出力の実行なら */
		if (mode == 1)
			/* 新規ファイルでエディタを起動する */
			newFile(pcv, fWork);
		else {
			/* ファイル名をワークに設定する */
			setName(pcv, fWork);
			writeFile(pcv);	/* ファイルへの書き込み		*/
		}
	}
	hideEseDlg(erp);		/* 疑似ダイアログを消去する	*/
	setEseStr(erp, "", 0);		/* 疑似ダイアログ文字列をクリアする */
	pcv->eseFlag = NONE;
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
 *	newFile():	新規ファイルでエディタの起動
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		char *fName	ファイル名へのポインタ
 */
void newFile(ComVal *pcv, char *fName)
{
	char command[TS_NAMEMAX];

	/* コマンドラインを作成する */
	command[0] = sprintf(&command[1], "%s", fName);
	TSFockB(0, 0, MYNAME, command, 0, 0); /* エディタをもう一つ起動する */
}

/******************************************************************************
 *	setName():	編集ファイル名の設定
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *		char *fWork	ファイル名へのポインタ
 *	注釈:
 *	編集ファイル名をタスク管理レコードのコマンドラインに設定する。
 *	（sameFile()で参照）
 */
void setName(ComVal *pcv, char *fWork)
{
	Task mytask;
	size_t len;

	len = strlen(fWork);
	strncpy(pcv->fileName, fWork, len + 1);

	/* ファイル名の変更があったのでタスク管理レコードに設定
	   （タスク起動チェックに必要）*/
	TSGetTdb(&mytask, TS_OWN);	/* タスク管理レコードを取得する	*/
	mytask.command[0] = len;
	strncpy((char *) &mytask.command[1], fWork, len);
	TSSetTdb(&mytask, TS_OWN);

	setWinTitle(pcv);		/* ウィンドウタイトルを設定する	*/
}

/******************************************************************************
 *	writeFile():	ファイルへの書き込み
 ******************************************************************************
 *	引数:	ComVal *pcv	共通変数へのポインタ
 *	戻り値:	BOOLEAN		= TRUE:  保存処理終了
 *				= FALSE: 取消または異常終了
 */
BOOLEAN writeFile(ComVal *pcv)
{
	int len;
	FILE *fn;

	fn = fopen(pcv->fileName, "wb");
	if (fn == NULL) {
		pcv->errorCode = 13;	/* ファイルができなかった	*/
		pcv->fileName[0] = 0;
		return FALSE;
	}
	TMCacheFlush(pcv->tEditHdl);	/* キャッシュをフラッシュする */
	/* ファイルに書き込む */
	len = fwrite((unsigned char *) *(*pcv->tEditHdl)->text, sizeof(char), (size_t)(*pcv->tEditHdl)->length, fn);
	if (len != (*pcv->tEditHdl)->length) {
		pcv->errorCode = 12;	/* ライトエラー			*/
		pcv->fileName[0] = 0;
		return FALSE;
	}
	/* ファイルの最後に EOF のコードを付加する */
	fseek(fn, 0, SEEK_END);
	fputc('\x1a', fn);
	pcv->editFlag = FALSE;		/* 編集フラグをクリアする	*/
	fclose(fn);

	return TRUE;
}
