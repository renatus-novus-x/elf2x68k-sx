/* B3 item 2: show argc/argv built by sxinit (via __sx_argc/__sx_argv). */
#include <stdio.h>
extern int __sx_argc;
extern char **__sx_argv;
extern void set_title(const char *);
void test_init(void)
{
	char buf[96];
	if (__sx_argc > 1)
		sprintf(buf, "C%d %s %s", __sx_argc, __sx_argv[0], __sx_argv[1]);
	else
		sprintf(buf, "C%d %s", __sx_argc, __sx_argv ? __sx_argv[0] : "?");
	set_title(buf);
}
