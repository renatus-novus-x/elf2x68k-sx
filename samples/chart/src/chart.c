/******************************************************************************
 *	chart.c:	僠儍乕僩偺張棟娭悢
 ******************************************************************************
 *	Workroom SX-68K Sample Program Copyright 1994 SHARP
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sxgraph.h>		/* 僌儔僼宯儅僱乕僕儍傪棙梡偡傞偲偒偵昁梫 */
#include <dialog.h>		/* 僟僀傾儘僌儅儞傪棙梡偡傞偲偒偵昁梫	*/
#include <task.h>		/* 僞僗僋儅儞傪棙梡偡傞偲偒偵昁梫	*/
#include "chart.h"		/* 偙偺僾儘僌儔儉屌桳偺僿僢僟僼傽僀儖	*/
#include "csfile.h"		/* 彫尛偄挔僨乕僞僼傽僀儖偺僿僢僟僼傽僀儖 */

/******************************************************************************
 *	opening():	僨乕僞僼傽僀儖偺懚嵼傪妋擣偡傞
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 *	栠傝抣:	BOOLEAN		= TRUE:  懚嵼偡傞
 *				= FALSE: 懚嵼偟側偄
 */
BOOLEAN opening(ComVal *pcv)
{
	int errCode;
	char *fep;
	char pathName[128];
	Task task;			/* 僞僗僋娗棟儗僐乕僪		*/

	TSGetTdb(&task, TS_OWN);	/* 僞僗僋娗棟儗僐乕僪傪庢摼偡傞	*/
	strcpy(pathName, task.name);
	/* 僼儖僷僗柤傛傝僼傽僀儖柤偺愭摢傪媮傔傞 */
	SXSearchFname(pathName, &fep);
	fep[0] = 0;
	/* 僨乕僞僼傽僀儖傪僒乕僠 */
	errCode = TSSearchFile(DATA_FNODE DATA_FEXT, pcv->fileName, pathName);
	if (errCode < 0) {
		/* 僨乕僞僼傽僀儖偑尒晅偐傜側偄応崌 */
		DMError(D_CONFIRM, "僨乕僞僼傽僀儖偑尒晅偐傝傑偣傫丅");
		return FALSE;
	}
	return TRUE;
}

/******************************************************************************
 *	getMaxDay():	巜掕寧偺慡擔悢傪曉偡
 ******************************************************************************
 *	堷悢:	int month	巜掕偺寧
 *	栠傝抣:	int days	擔悢
 *	拲庍:	寧偺抣偑侾乣侾俀偱側偄偲偒偼侽傪曉偟傑偡丅
 */
int getMaxDay(int month)
{
	int days = 0;

	switch (month) {
	case 1:				/* 31擔傑偱偁傞寧	*/
	case 3:
	case 5:
	case 7:
	case 8:
	case 10:
	case 12:
		days = 31;
		break;
	case 4:				/* 30擔傑偱偁傞寧	*/
	case 6:
	case 9:
	case 11:
		days = 30;
		break;
	case 2:				/* 俀寧偼俀俉擔傑偱塠擭偼柍帇	*/
		days = 28;
		break;
	}
	return days;
}

/******************************************************************************
 *	lastMonth():	擖椡偺寧偺侾寧慜偺寧傪曉偡
 ******************************************************************************
 *	堷悢:	int mon		巜掕偺寧
 *	栠傝抣:	int		侾儢寧慜偺寧
 */
int lastMonth(int mon)
{
	/* 侾堷偔 */
	mon--;

	/* 侽埲壓偵側偭偨傜侾俀偨偡 */
	if (mon < 1)
		mon += 12;

	return mon;
}

/******************************************************************************
 *	getDate():	寧擔傪僔僗僥儉偐傜庢摼偡傞
 ******************************************************************************
 *	堷悢:	int *month	寧傪奿擺偡傞億僀儞僞
 *		int *day	擔傪奿擺偡傞億僀儞僞
 */
void getDate(int *month, int *day)
{
	time_t gdate;			/* 昗弨帪娫偐傜偺宱夁帪娫	*/
	struct tm *date;		/* tm峔憿懱傊偺億僀儞僞		*/

	/* 俷俽偐傜尰嵼偺擔帪傪庢摼偡傞 */
	gdate = time(NULL);
	date = gmtime(&gdate);

	/* 崱擔偺擔晅 */
	*month = date->tm_mon + 1;
	*day = date->tm_mday;
}

/******************************************************************************
 *	drawTextArea():	僥僉僗僩昞帵晹暘偺僶僢僋僌儔僂儞僪偺昤夋
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 */
void drawTextArea(ComVal *pcv)
{
	int oldfc, oldbc, oldpm;
	Region **rgnHdl;

	/* 僥僉僗僩儌乕僪偵愝掕偡傞 */
	setGraph(pcv, G_TXT);

	/* 儗僋僞儞僌儖偺昤夋 */
	rgnHdl = GMNewRgn();
	if (rgnHdl == NULL) {
		DMError(D_CONFIRM, "儊儌儕偑妋曐偱偒傑偣傫丅");
		return;
	}

	/* 昤夋懏惈 */
	oldfc = GMForeColor(G_LGRAY);
	oldbc = GMBackColor(G_THRU);
	oldpm = GMPenMode(G_PSET);

	GMRectRgn(rgnHdl, &pcv->windowPtr->graph.rect);
	GMDiffRectRgn(rgnHdl, rgnHdl, &rcGraph);
	GMFillRgn(rgnHdl);
	GMDisposeRgn(rgnHdl);		/* 儕乕僕儑儞僴儞僪儖傪夝曻偡傞	*/
	GMShadowRect(&rcGraph);

	/* 昤夋懏惈傪尦偵栠偡 */
	GMForeColor(oldfc);
	GMBackColor(oldbc);
	GMPenMode(oldpm);
}

/******************************************************************************
 *	clearDisp():	夋柺偺徚嫀
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 */
void clearDisp(ComVal *pcv)
{
	int oldpm, oldfc;		/* 僨僼僅儖僩偺儁儞儌乕僪	*/

	oldpm = GMPenMode(G_PSET);
	oldfc = GMForeColor(GC_WHITE);
	GMFillRect(&rcGraph);
	/* 昤夋懏惈傪僨僼僅儖僩偺抣偵偡傞 */
	GMPenMode(oldpm);
	GMForeColor(oldpm);
}

/******************************************************************************
 *	readData():	慡僨乕僞傪撉傒崬傓
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 *	栠傝抣:	BOOLEAN		= TRUE:  撉傒崬傒惉岟
 *				= FALSE: 撉傒崬傒幐攕
 */
BOOLEAN readData(ComVal *pcv)
{
	int i, j;

	/* 僨乕僞奿擺椞堟傪僋儕傾偡傞 */
	for (i = 0; i < 12; i++)
		for (j = 0; j < 7; j++)
			pcv->money[i][j] = 0;

	/* 奺寧偺崌寁傪攝楍偵搊榐偡傞 */
	for (i = 1; i < 13; i++)
		if (!sumMonth(pcv, i, pcv->money[i - 1], &pcv->sum[i - 1]))
			return FALSE;

	return TRUE;
}

/******************************************************************************
 *	sumMonth():	傂偲寧偺僨乕僞偺崌寁傪庢摼偡傞
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 *		int month	寧
 *		int *tMoney	嬥妟奿擺僶僢僼傽傊偺億僀儞僞
 *		int *sum	崌寁偺嬥妟傪奿擺偡傞億僀儞僞
 *	栠傝抣:	BOOLEAN		= TRUE:  崌寁偺寁嶼偵惉岟
 *				= FALSE: 崌寁偺寁嶼偑偱偒側偐偭偨
 */
BOOLEAN sumMonth(ComVal *pcv, int month, int *tMoney, int *sum)
{
	int i, max, day;
	BOOLEAN ret = TRUE;
	short index[512];
	KZDATA kzbuff;			/* 僨乕僞僶僢僼傽	*/

	/* 僨乕僞傪僋儕傾偡傞 */
	*sum = 0;
	for (i = 0; i < 7; i++)
		tMoney[i] = 0;

	/* 僨乕僞埵抲僥乕僽儖傪撉傒崬傓 */
	if (!readTable(pcv, index))
		/* 僨乕僞埵抲僥乕僽儖偑撉傒崬傔側偐偭偨 */
		return FALSE;

	/* 儖乕僾悢傪媮傔傞 */
	max = getMaxDay(month);

	/* 侾寧暘僨乕僞偺崌寁傪媮傔傞 */
	for (day = 1; day <= max; day++) {
		if (index[(month - 1) * 32 + (day - 1)] != -1) {
			/* 僨乕僞偑懚嵼偟偨応崌偩偗僨傿僗僋偐傜儘乕僪 */
			ret = loadFile(pcv, month, day, &kzbuff.money[0]);
			if (!ret)
				/* 撉傒崬傒僄儔乕敪惗 */
				break;
			/* 崁栚偛偲偵僨乕僞傪壛嶼 */
			for (i = 0; i < 7; i++)
				tMoney[i] += kzbuff.money[i];
		}
	}
	/* 崌寁傪寁嶼 */
	for (i = 0; i < 7; i++)
		*sum += tMoney[i];

	return ret;
}

/******************************************************************************
 *	drawStrM():	巜掕嵗昗傪拞怱偵暥帤楍傪昤夋偡傞
 ******************************************************************************
 *	堷悢:	char *pstr	昞帵暥帤楍
 *		LPoint lpt	儁儞埵抲
 *
 */
void drawStrM(char *pstr, LPoint lpt)
{
	Point pt;

	pt.x_y = lpt;
	pt.p.x -= LOWWORD(GMStrWidth(pstr, 0, (int) strlen(pstr))) / 2;
	pt.p.y -= LOWWORD(GMFontInfo()) / 2;
	drawStrZ(pstr, pt.x_y);		/* 暥帤楍傪昤夋偡傞	*/
}

/******************************************************************************
 *	drawStrZ():	巜掕偺埵抲傊偺暥帤楍偺昤夋
 ******************************************************************************
 *	堷悢:	char *pstr	昞帵暥帤楍
 *		LPoint lpt	儁儞埵抲
 */
void drawStrZ(char *pstr, LPoint lpt)
{
	GMMove(lpt);			/* 儁儞傪巜掕偺埵抲傊堏摦偡傞	*/
	GMDrawStrZ(pstr);		/* 暥帤楍傪昤夋偡傞		*/
}

/******************************************************************************
 *	changeData():	僨乕僞曄峏偺庤懕偒傪偡傞
 ******************************************************************************
 *	堷悢:	ComVal *pcv	嫟捠曄悢傊偺億僀儞僞
 *	拲庍:
 *	彫尛偄挔.X傛傝僨乕僞僼傽僀儖偺曄峏偺捠抦傪庴偗僌儔僼偺昞帵傪曄峏
 */
void changeData(ComVal *pcv)
{
	int tmonth;
	int mon1, mon2, mon3;		/* 尰嵼偺侾丄俀丄俁儢寧慜偺寧	*/
	BOOLEAN drawFlag = FALSE;

	/* 曄峏寧偺崌寁傪嵞寁嶼 */
	tmonth = pcv->event.ts.whom;
	sumMonth(pcv, tmonth, pcv->money[tmonth - 1], &pcv->sum[tmonth - 1]);
	/* 尰嵼偺忬懺偵傛傝怳傝暘偗傞 */
	switch (pcv->kind) {
	case GK_CRCL:			/* 墌僌儔僼偺偲偒	*/
		/* 崌寁偑侽偱偁傟偽僨乕僞側偟偲敾抐 */
		if (pcv->sum[tmonth - 1] == 0) {
			/* 儊僢僙乕僕昞帵 */
			DMError(D_CONFIRM, "摉寧僨乕僞偑偁傝傑偣傫丅");
			/* 僼儔僌傪弶婜忬懺偵栠偡 */
			pcv->kind = GK_INIT;
			drawFlag = TRUE;
			break;
		}
		/* 偙偺張棟偼壓偵懕偒傑偡 */
	case GK_RADAR:			/* 儗乕僟乕僠儍乕僩偺偲偒	*/
		/* 嵞昤夋偺昁梫偑偁傞応崌偺傒嵞昤夋 */
		if (pcv->month == tmonth)
			drawFlag = TRUE;
		break;
	case GK_BAR:			/* 朹僌儔僼偺偲偒	*/
	case GK_LINE:			/* 愜傟慄僌儔僼偺偲偒	*/
		/* 1񎎙儢寧慜偺寧偺庢摼 */
		mon1 = lastMonth(pcv->month);
		mon2 = lastMonth(mon1);
		mon3 = lastMonth(mon2);
		/* 崌寁抣偺曄峏 */
		/* 嵞昤夋偺昁梫偑偁傞応崌偺傒嵞昤夋 */
		if (tmonth == pcv->month || tmonth == mon1 || tmonth == mon2 || tmonth == mon3)
			drawFlag = TRUE;
		break;
	}
	if (drawFlag)
		addUpdate(pcv->windowPtr, &rcGraph); /* 昤夋偡傞	*/
}
