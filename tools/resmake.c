/* resmake.c -- create a NEW .LB resource file from inside SX-WINDOW
 * using the Resource Manager itself:
 *   TSResNew() -> TSRscAdd(type, id, dataHandle, size) -> TSResSave(path)
 * Adds two PAT3 patterns (ids 1000/1001, 104 bytes each, the standard
 * 16x16 3-plane pattern layout) and logs every step to A:\MAKELOG.TXT.
 * The resulting A:\NEWRES.LB can then be checked with resdump.x and
 * with the host-side lbparse.py.
 */
#include <stdio.h>
#include <string.h>
#include <sxdef2.h>
#include <task.h>
#include <sxmemory.h>

char _sxkernelcomm[] = SXKERNEL;

#define PAT3_TYPE 0x50415433L /* 'PAT3' */
#define PAT_SIZE 104

static _Handle make_pattern(int seed)
{
	_Handle h = MMChHdlNew(PAT_SIZE);
	unsigned char *p;
	int i;
	if (h == NULL)
		return NULL;
	MMHdlLock(h);
	p = *(unsigned char **)h;
	memset(p, 0, PAT_SIZE);
	/* BitImg header: u16 reserved x2, u16 height=16, u16 width=16,
	 * then the plane data (layout measured from the kit's PAT3
	 * resources: height at +4, width at +6, data at +8). */
	p[5] = 16; p[7] = 16;
	for (i = 8; i < PAT_SIZE; i++)
		p[i] = (unsigned char)((i + seed) & 0xff);
	MMHdlUnlock(h);
	return h;
}

int main(void)
{
	FILE *out = fopen("A:\\MAKELOG.TXT", "w");
	Handle rh;
	_Handle d1;
	_Handle d2;
	_Handle r1;
	_Handle r2;
	int e;

	if (out == NULL)
		return 1;
	fprintf(out, "resmake start\n");

	rh = TSResNew();
	fprintf(out, "TSResNew=%lx\n", (unsigned long)rh);

	d1 = make_pattern(0x00);
	d2 = make_pattern(0x40);
	fprintf(out, "data handles %lx %lx\n",
		(unsigned long)d1, (unsigned long)d2);

	r1 = TSRscAdd(PAT3_TYPE, 1000, d1, PAT_SIZE);
	fprintf(out, "TSRscAdd(1000)=%lx\n", (unsigned long)r1);
	r2 = TSRscAdd(PAT3_TYPE, 1001, d2, PAT_SIZE);
	fprintf(out, "TSRscAdd(1001)=%lx\n", (unsigned long)r2);

	e = TSResSave("A:\\NEWRES.LB");
	fprintf(out, "TSResSave=%d\n", e);
	fprintf(out, "DONE\n");
	fclose(out);
	return 0;
}
