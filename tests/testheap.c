/* B3 item 1: large heap via SX MM (app overrides _heap_size to 1 MB).
 * With the B2 startup (static 64 KB arena) the 512 KB malloc fails. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
long _heap_size = 1024 * 1024;
extern void set_title(const char *);
extern long __sx_heap_base;
void test_init(void)
{
	char buf[64];
	unsigned char *p1, *p2;
	long i;
	int ok = 1;
	p1 = (unsigned char *)malloc(512 * 1024);
	if (!p1) { set_title("HEAP NG1"); return; }
	p2 = (unsigned char *)malloc(256 * 1024);
	if (!p2) { set_title("HEAP NG2"); return; }
	memset(p1, 0xA5, 512 * 1024);
	memset(p2, 0x5A, 256 * 1024);
	for (i = 0; i < 512 * 1024; i += 4096) if (p1[i] != 0xA5) ok = 0;
	for (i = 0; i < 256 * 1024; i += 4096) if (p2[i] != 0x5A) ok = 0;
	sprintf(buf, "HEAP %s %lx", ok ? "OK" : "BAD", __sx_heap_base);
	set_title(buf);
}
