/* B3 item 2: atexit + stdio flush at exit, in SX task context. */
#include <stdio.h>
#include <stdlib.h>
char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";
static void at(void) { printf("ATEXIT-RAN\n"); }
int main(int argc, char **argv)
{
	atexit(at);
	printf("MAIN argc=%d arg0=%s NOFLUSH", argc, argv[0]);
	return 0;	/* no explicit fflush: exit() must flush */
}
