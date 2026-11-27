/* CLIB test 1: strings / memory / ctype / conversions / sort / math.
 * Pure-CPU groups; results printed to the SX console at exit (B3 method).
 * Each group prints "NAME ok/total". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

char _sxkernelcomm[] __attribute__((section(".data.sxkernel"))) = "sxkernel.x";

static int ok, tot;
#define CK(c) do { tot++; if (c) ok++; } while (0)
#define REPORT(name) do { printf("%s %d/%d\n", name, ok, tot); ok = tot = 0; } while (0)

static int cmp_int(const void *a, const void *b)
{
	int x = *(const int *)a, y = *(const int *)b;
	return (x > y) - (x < y);
}

int main(void)
{
	char buf[128], buf2[128];
	int i;

	/* ---- string / memory ---- */
	strcpy(buf, "hello");
	CK(strlen(buf) == 5);
	strcat(buf, " world");
	CK(strcmp(buf, "hello world") == 0);
	CK(strncmp(buf, "hello", 5) == 0);
	CK(strchr(buf, 'w') == buf + 6);
	CK(strrchr(buf, 'l') == buf + 9);
	CK(strstr(buf, "wor") == buf + 6);
	strncpy(buf2, "abc", 6);
	CK(buf2[0] == 'a' && buf2[3] == 0 && buf2[5] == 0);
	memset(buf2, 0x5A, 8);
	CK(((unsigned char *)buf2)[7] == 0x5A);
	memcpy(buf2, "ABCDEFGH", 8);
	CK(memcmp(buf2, "ABCDEFGH", 8) == 0);
	memmove(buf2 + 2, buf2, 6);	/* overlap */
	CK(memcmp(buf2, "ABABCDEF", 8) == 0);
	CK(strcasecmp("AbC", "aBc") == 0);
	CK(strncasecmp("AbCd", "aBcX", 3) == 0);
	REPORT("STR");

	/* ---- ctype ---- */
	CK(isdigit('7') && !isdigit('a'));
	CK(isalpha('q') && isupper('Q') && islower('q'));
	CK(isspace(' ') && isspace('\t') && isspace('\n'));
	CK(isxdigit('f') && isxdigit('9') && !isxdigit('g'));
	CK(toupper('a') == 'A' && tolower('Z') == 'z');
	CK(isprint('~') && iscntrl('\001'));
	REPORT("CTYPE");

	/* ---- conversions / sprintf / sscanf ---- */
	CK(atoi("-123") == -123);
	CK(atol("123456") == 123456L);
	CK(atof("2.5") == 2.5);
	CK(strtol("ff", NULL, 16) == 255);
	CK(strtol("101", NULL, 2) == 5);
	CK(strtoul("4000000000", NULL, 10) == 4000000000UL);
	CK(fabs(strtod("0.125", NULL) - 0.125) < 1e-9);
	sprintf(buf, "%d|%5d|%-5d|%x|%X|%o|%c|%s|%%",
		-42, 42, 42, 255, 255, 8, 'A', "str");
	CK(strcmp(buf, "-42|   42|42   |ff|FF|10|A|str|%") == 0);
	sprintf(buf, "%f|%.2f|%e|%g", 1.5, 3.14159, 12345.0, 0.25);
	CK(strcmp(buf, "1.500000|3.14|1.234500e+04|0.25") == 0);
	i = snprintf(buf, 8, "%s", "0123456789");
	CK(i == 10 && strcmp(buf, "0123456") == 0);
	{
		int a; char w[16]; double d;
		CK(sscanf("12 xy 3.5", "%d %15s %lf", &a, w, &d) == 3
		   && a == 12 && strcmp(w, "xy") == 0 && fabs(d - 3.5) < 1e-9);
	}
	REPORT("CONV");

	/* ---- utility: qsort / bsearch / div / rand ---- */
	{
		static int v[8] = { 5, 2, 9, 1, 7, 3, 8, 4 };
		static const int want[8] = { 1, 2, 3, 4, 5, 7, 8, 9 };
		int key = 7, miss = 6;
		qsort(v, 8, sizeof(int), cmp_int);
		CK(memcmp(v, want, sizeof(v)) == 0);
		CK(bsearch(&key, v, 8, sizeof(int), cmp_int) != NULL);
		CK(bsearch(&miss, v, 8, sizeof(int), cmp_int) == NULL);
	}
	CK(abs(-7) == 7 && labs(-123456L) == 123456L);
	{
		div_t d = div(17, 5);
		CK(d.quot == 3 && d.rem == 2);
	}
	{
		int s1[4], s2[4];
		srand(42);
		for (i = 0; i < 4; i++) s1[i] = rand();
		srand(42);
		for (i = 0; i < 4; i++) s2[i] = rand();
		CK(memcmp(s1, s2, sizeof(s1)) == 0);	/* reseed reproducibility */
		CK(s1[0] != s1[1] || s1[1] != s1[2]);	/* not constant */
		printf("RAND0 %d\n", s1[0]);
	}
	REPORT("UTIL");

	/* ---- math (-lm) ---- */
	CK(fabs(sqrt(2.0) - 1.41421356237) < 1e-9);
	CK(fabs(sin(0.0)) < 1e-12 && fabs(cos(0.0) - 1.0) < 1e-12);
	CK(fabs(log(exp(1.0)) - 1.0) < 1e-9);
	CK(fabs(pow(2.0, 10.0) - 1024.0) < 1e-6);
	CK(floor(2.7) == 2.0 && ceil(2.1) == 3.0);
	REPORT("MATH");

	printf("T1 DONE\n");
	return 0;
}
