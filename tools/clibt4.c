/* CLIB test 4: time / environment in SX task context.
 * environ[] is built by sxinit.c from the SX task environment area.
 * Results printed to the SX console at exit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";
extern char **environ;

int main(void)
{
	time_t t = time(NULL);
	struct tm *lt, *gt;
	char *p;

	printf("TIME %ld\n", (long)t);
	lt = localtime(&t);
	if (lt)
		printf("LOCAL %04d-%02d-%02d %02d:%02d:%02d\n",
		       lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
		       lt->tm_hour, lt->tm_min, lt->tm_sec);
	else printf("LOCAL NG\n");
	gt = gmtime(&t);
	if (gt)
		printf("GMT %04d-%02d-%02d %02d:%02d:%02d\n",
		       gt->tm_year + 1900, gt->tm_mon + 1, gt->tm_mday,
		       gt->tm_hour, gt->tm_min, gt->tm_sec);
	else printf("GMT NG\n");
	printf("CTIME %s", ctime(&t));	/* ctime adds \n */
	printf("CLOCK %ld\n", (long)clock());

	/* environment via sxinit-built environ[] */
	{
		int n = 0;
		if (environ) while (environ[n]) n++;
		printf("ENVN %d\n", n);
	}
	p = getenv("path");
	printf("ENVpath %s\n", p ? p : "NULL");
	p = getenv("PATH");
	printf("ENVPATH %s\n", p ? p : "NULL");
	p = getenv("comspec");
	printf("ENVcomspec %s\n", p ? p : "NULL");
	p = getenv("NOSUCHVAR_XYZ");
	printf("ENVnone %s\n", p ? p : "NULL");

	printf("T4 DONE\n");
	return 0;
}
