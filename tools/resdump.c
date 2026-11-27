/* resdump.c -- enumerate the resources of A:\TARGET.LB through the
 * Resource Manager itself (oracle for the .LB format analysis) and
 * write a report to A:\RESOUT.TXT.
 *
 * Method: read the type list from the file header (u32 count at +4,
 * 8-byte entries at +0x10, type long at entry+4), TSResOpen the file,
 * then probe TSRscGet(type, id) over an ID range. For each hit, log
 * type/id/size/MM handle size, a byte sum, and a hex dump of the
 * first 32 bytes.
 */
#include <stdio.h>
#include <string.h>
#include <sxdef2.h>
#include <task.h>
#include <sxmemory.h>

char _sxkernelcomm[] = SXKERNEL;

#define ID_MIN (-512)
#define ID_MAX 8191

static unsigned long rd32(const unsigned char *p)
{
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
	       ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

int main(void)
{
	FILE *fp, *out;
	static unsigned char hdr[8192];
	long ntypes, i;
	Handle res;

	fp = fopen("A:\\TARGET.LB", "rb");
	if (fp == NULL)
		return 1;
	{
		size_t n = fread(hdr, 1, sizeof(hdr), fp);
		(void)n;
	}
	fclose(fp);

	out = fopen("A:\\RESOUT.TXT", "w");
	if (out == NULL)
		return 1;

	ntypes = (long)rd32(hdr + 4);
	fprintf(out, "numtypes=%ld dataoff=%ld\n", ntypes, (long)rd32(hdr));
	if (ntypes < 0 || ntypes > 512) {
		fclose(out);
		return 1;
	}

	res = TSResOpen("A:\\TARGET.LB");
	fprintf(out, "resopen=%lx\n", (unsigned long)res);
	if (res == NULL) {
		fclose(out);
		return 1;
	}
	TSResLoad();

	for (i = 0; i < ntypes; i++) {
		long type = (long)rd32(hdr + 0x10 + i * 8 + 4);
		char tname[5];
		int id, found = 0;
		memcpy(tname, hdr + 0x10 + i * 8 + 4, 4);
		tname[4] = 0;
		fprintf(out, "TYPE %s (%08lx)\n", tname, (unsigned long)type);
		for (id = ID_MIN; id <= ID_MAX; id++) {
			_Handle h = TSRscGet(type, id);
			if (h != NULL) {
				long sz = MMHdlSizeGet(h);
				unsigned char *p;
				long j;
				unsigned long sum = 0;
				MMHdlLock(h);
				p = *(unsigned char **)h;
				for (j = 0; j < sz; j++)
					sum += p[j];
				fprintf(out, "  id=%d size=%ld sum=%08lx first:",
					id, sz, sum);
				for (j = 0; j < sz && j < 32; j++)
					fprintf(out, " %02x", p[j]);
				fprintf(out, "\n");
				MMHdlUnlock(h);
				found++;
			}
		}
		fprintf(out, "  found=%d\n", found);
	}
	fprintf(out, "DONE\n");
	fclose(out);
	return 0;
}
