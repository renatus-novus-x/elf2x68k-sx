/* CLIB test 3: malloc stress on the SX-MM heap (sxstart v3).
 * _heap_size overridden to 256 KB.  Repeated alloc/fill/verify/free,
 * realloc growth, calloc zeroing.  Results to the SX console at exit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";
long _heap_size = 256 * 1024;

#define NBLK 48
static unsigned char *blk[NBLK];
static int blksz[NBLK];
static unsigned long lcg = 12345;
static int rnd(int n) { lcg = lcg * 1103515245UL + 12345UL; return (int)((lcg >> 16) % (unsigned)n); }

int main(void)
{
	int cyc, i, bad = 0, nulls = 0;
	unsigned char *p;

	for (cyc = 0; cyc < 200; cyc++) {
		for (i = 0; i < NBLK; i++) {
			blksz[i] = 16 + rnd(1500);
			blk[i] = (unsigned char *)malloc(blksz[i]);
			if (!blk[i]) { nulls++; continue; }
			memset(blk[i], i ^ cyc, blksz[i]);
		}
		for (i = 0; i < NBLK; i++) {
			int j;
			if (!blk[i]) continue;
			for (j = 0; j < blksz[i]; j += 97)
				if (blk[i][j] != (unsigned char)(i ^ cyc)) bad++;
		}
		/* free the even slots, realloc the odd ones bigger */
		for (i = 0; i < NBLK; i += 2) { free(blk[i]); blk[i] = NULL; }
		for (i = 1; i < NBLK; i += 2) {
			if (!blk[i]) continue;
			p = (unsigned char *)realloc(blk[i], blksz[i] + 500);
			if (!p) { nulls++; continue; }
			blk[i] = p;
			if (blk[i][0] != (unsigned char)(i ^ cyc)) bad++;
			blksz[i] += 500;
		}
		for (i = 0; i < NBLK; i++) { free(blk[i]); blk[i] = NULL; }
	}
	printf("CYC bad%d null%d\n", bad, nulls);

	/* calloc zeroing + free(NULL) + malloc(0) */
	p = (unsigned char *)calloc(64, 16);
	{
		int z = 1, j;
		if (p) { for (j = 0; j < 1024; j++) if (p[j]) z = 0; }
		printf("CALLOC %s z%d\n", p ? "OK" : "NG", z);
	}
	free(p);
	free(NULL);
	p = (unsigned char *)malloc(0);
	printf("MAL0 %s\n", p ? "PTR" : "NULL");
	free(p);

	/* one large block: 200 KB of the 256 KB heap */
	p = (unsigned char *)malloc(200 * 1024);
	if (p) {
		long j; int b2 = 0;
		memset(p, 0xC3, 200 * 1024);
		for (j = 0; j < 200 * 1024; j += 4093) if (p[j] != 0xC3) b2++;
		printf("BIG OK bad%d\n", b2);
		free(p);
	} else printf("BIG NG\n");

	printf("T3 DONE\n");
	return 0;
}
