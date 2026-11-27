/* CLIB test 5 (isolated): system() in SX task context.
 * Run separately because it may fail or block; whatever is on the
 * console screen at the fixed frame count is the evidence. */
#include <stdio.h>
#include <stdlib.h>

char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";

int main(void)
{
	int r;
	printf("SYSNULL start\n");
	fflush(stdout);
	r = system(NULL);
	printf("SYSNULL %d\n", r);
	fflush(stdout);
	r = system("DIR");
	printf("SYSDIR %d\n", r);
	printf("T5 DONE\n");
	return 0;
}
