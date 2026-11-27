/* CLIB test 6 (testskel hook): stdio / file / malloc while the GUI
 * window is open and the event loop is running.  test_init() runs at
 * main() start, before the window is created; results go to the
 * window title via set_title() so they are visible in the screenshot
 * while the app is alive. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void set_title(const char *);

void test_init(void)
{
	char buf[128];
	int pr = -9, fr = -9, wr = -9, mr = -9;
	FILE *f;
	unsigned char *p;
	int i, bad = 0;

	/* printf + explicit fflush with the GUI task live */
	pr = printf("CLIB6 printf while GUI task runs\n");
	fr = fflush(stdout);

	/* file write while GUI task runs */
	f = fopen("CLIB6.TXT", "wb");
	if (f) {
		wr = (int)fwrite("CLIB6", 1, 5, f);
		fclose(f);
		remove("CLIB6.TXT");
	}

	/* malloc + verify */
	p = (unsigned char *)malloc(32 * 1024);
	if (p) {
		memset(p, 0x3C, 32 * 1024);
		for (i = 0; i < 32 * 1024; i += 251) if (p[i] != 0x3C) bad++;
		mr = bad;
		free(p);
	}

	sprintf(buf, "C6 p%d f%d w%d m%d", pr, fr, wr, mr);
	set_title(buf);
}
