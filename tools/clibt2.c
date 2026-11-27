/* CLIB test 2: file I/O in SX task context.
 * write/read/verify, seek, text lines, rename, remove, mkdir/opendir,
 * error paths (errno).  Results printed to the SX console at exit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";

static unsigned char pat[1000];
static unsigned char got[1000];

int main(void)
{
	FILE *f;
	int i, r;
	long sz;
	DIR *d;
	struct dirent *e;
	int nent = 0, saw = 0;

	for (i = 0; i < 1000; i++) pat[i] = (unsigned char)(i * 7 + 3);

	/* relative-path binary write/read */
	f = fopen("CLIBT.TXT", "wb");
	printf("WOPEN %s\n", f ? "OK" : "NG");
	if (f) {
		r = (int)fwrite(pat, 1, 1000, f);
		printf("WRITE %d C%d\n", r, fclose(f));
	}
	f = fopen("CLIBT.TXT", "rb");
	if (f) {
		fseek(f, 0, SEEK_END);
		sz = ftell(f);
		fseek(f, 0, SEEK_SET);
		r = (int)fread(got, 1, 1000, f);
		printf("READ %d SZ %ld V %d C%d\n", r, sz,
		       memcmp(pat, got, 1000) == 0, fclose(f));
	} else printf("ROPEN NG e%d\n", errno);

	/* text mode lines */
	f = fopen("CLIBL.TXT", "w");
	if (f) {
		fputs("line1\nline2\n", f);
		fprintf(f, "n=%d\n", 42);
		fclose(f);
	}
	f = fopen("CLIBL.TXT", "r");
	if (f) {
		char l1[32], l2[32], l3[32];
		char *a = fgets(l1, sizeof l1, f);
		char *b = fgets(l2, sizeof l2, f);
		char *c = fgets(l3, sizeof l3, f);
		printf("TXT %d %d %d %s", a != NULL, b != NULL, c != NULL, l3);
		fclose(f);
	} else printf("TOPEN NG e%d\n", errno);

	/* absolute path */
	f = fopen("A:\\CLIBA.TXT", "wb");
	printf("ABS %s\n", f ? "OK" : "NG");
	if (f) { fwrite(pat, 1, 16, f); fclose(f); remove("A:\\CLIBA.TXT"); }

	/* rename + remove */
	r = rename("CLIBT.TXT", "CLIBR.TXT");
	printf("REN %d\n", r);
	printf("DEL %d %d\n", remove("CLIBR.TXT"), remove("CLIBL.TXT"));

	/* nonexistent open: NULL + errno */
	errno = 0;
	f = fopen("NOSUCHF.ILE", "r");
	printf("NOENT %s e%d\n", f ? "OPEN?" : "NULL", errno);
	if (f) fclose(f);

	/* mkdir / opendir / rmdir */
	r = mkdir("CLIBDIR", 0777);
	printf("MKDIR %d e%d\n", r, errno);
	d = opendir("CLIBDIR");
	printf("OPENDIR %s\n", d ? "OK" : "NG");
	if (d) { closedir(d); }
	d = opendir(".");
	if (d) {
		while ((e = readdir(d)) != NULL) {
			nent++;
			if (strcmp(e->d_name, "SKELETON.X") == 0) saw = 1;
		}
		closedir(d);
	}
	printf("READDIR n%d saw%d\n", nent, saw);
	printf("RMDIR %d\n", rmdir("CLIBDIR"));

	/* getcwd / chdir */
	{
		char cwd[128];
		printf("CWD %s\n", getcwd(cwd, sizeof cwd) ? cwd : "NG");
	}
	printf("T2 DONE\n");
	return 0;
}
