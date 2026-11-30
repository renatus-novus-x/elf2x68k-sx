/* sxinit.c -- SX-task C runtime initialisation for elf2x68k (B3).
 *
 * Called by sxstart.s after the $A41E adoption, on the final stack,
 * with the BSS already cleared.  Replaces the parts of elf2x68k's
 * __crt1_startup that cannot run in SX task context (crt1 bus-errors
 * there; see SXSTART-NOTES.md):
 *
 *   - __ontime recorded from IOCS _ONTIME as the very first step,
 *     exactly as __crt1_startup does before main: libx68k's times()
 *     (and thus clock()) then measures from task start, matching
 *     XC's startclock semantics.  Without this, times() falls back
 *     to the first call as its start point.  __ontime is read by
 *     times.c only (poll.c / sleep.c call _iocs_ontime() directly),
 *     so recording it here changes nothing else.
 *   - __at_exit_init() + atexit(__FINI_SECTION__) + __INIT_SECTION__()
 *     (same order as crt1; __dosinit() is a no-op on Human68k 3.02 and
 *     is deliberately skipped -- it only hooks DOS vectors on DOS <= 2)
 *   - environ[] built from the task environment area (pointer passed
 *     by sxstart.s in _ENV0; format: long size, then NUL-separated
 *     "NAME=value" strings, terminated by an empty string)
 *   - argc/argv built from the task database obtained via TSGetTdb:
 *     argv[0] = Task.name, arguments tokenised from Task.command
 *     (an _LASCII: length byte + text), with crt1-compatible quoting
 *     (space/tab separators, '...' and "..." grouping, quotes removed)
 *   - main(argc, argv, environ) is called, then exit(ret) so atexit
 *     handlers run and stdio is flushed (libx68k _exit -> DOS _EXIT2).
 *
 * The task database is prefetched here (mirroring __main step 5 in
 * SXCALL-NOTES.md sec.7) and kept in __sx_tdb for sxabort.c / apps.
 */
#include <stdlib.h>
#include <string.h>
#include <x68k/iocs.h>		/* struct iocs_time, _iocs_ontime() */

/* from libx68k crt1.c: startup-time _ONTIME snapshot, read by times() */
extern struct iocs_time __ontime;

/* from sxglue.s */
struct Task;
extern int TSGetTdb(struct Task *, int);

/* from the linker / libx68k (crt1 equivalents) */
extern void __at_exit_init(void);
extern void __INIT_SECTION__(void);
extern void __FINI_SECTION__(void);
extern char *_ENV0;		/* set by sxstart.s from task-context A3 */

/* Task database layout (kit TASK.H / SXCALL.H, measured offsets):
 *   +0   char name[90]        program name as registered
 *   +90  LASCII command       length byte + command-line text
 *   +372 char *envPtr
 * Only the first two fields are used here; the buffer is oversized. */
static unsigned char sx_tdb[1024];
unsigned char *__sx_tdb = sx_tdb;

char **environ = 0;

/* Published for apps whose main() takes no arguments. */
int __sx_argc = 0;
char **__sx_argv = 0;

static char *sx_env_array[128];
static char sx_cmd_copy[256];
static char sx_argv0[90];
static char *sx_argv[64];

extern int main(int argc, char **argv, char **envp);

static void build_environ(void)
{
	const unsigned char *area = (const unsigned char *)_ENV0;
	long size;
	int n = 0;

	if (area == 0) {
		sx_env_array[0] = 0;
		environ = sx_env_array;
		return;
	}
	size = *(const long *)area;
	area += 4;
	if (size < 0)
		size = 0;
	/* strings live in the first (size) bytes of the area */
	{
		const unsigned char *p = area;
		const unsigned char *end = area + size;
		while (p < end && *p != 0 && n < 127) {
			sx_env_array[n++] = (char *)p;
			while (p < end && *p != 0)
				p++;
			p++;	/* skip NUL */
		}
	}
	sx_env_array[n] = 0;
	environ = sx_env_array;
}

static int build_argv(void)
{
	int argc = 0;
	const unsigned char *cmd;
	int len;
	char *p;

	/* argv[0]: program name from the task database */
	memcpy(sx_argv0, sx_tdb, 89);
	sx_argv0[89] = 0;
	sx_argv[argc++] = sx_argv0;

	/* arguments: Task.command is an _LASCII at offset 90 */
	cmd = sx_tdb + 90;
	len = cmd[0];
	if (len > 255)
		len = 255;
	memcpy(sx_cmd_copy, cmd + 1, len);
	sx_cmd_copy[len] = 0;

	p = sx_cmd_copy;
	while (*p && argc < 63) {
		/* skip separators */
		while (*p == ' ' || *p == '\t')
			p++;
		if (*p == 0)
			break;
		sx_argv[argc++] = p;
		/* scan one token, honouring quotes like crt1 */
		{
			char *out = p;
			while (*p && *p != ' ' && *p != '\t') {
				if (*p == '"' || *p == '\'') {
					char q = *p++;
					while (*p && *p != q)
						*out++ = *p++;
					if (*p == q)
						p++;
				} else {
					*out++ = *p++;
				}
			}
			if (*p)
				p++;
			*out = 0;
		}
	}
	sx_argv[argc] = 0;
	return argc;
}

void __sx_init0(void)
{
	int argc, ret;

	/* task-start snapshot for times()/clock(), mirroring crt1 */
	__ontime = _iocs_ontime();

	TSGetTdb((struct Task *)sx_tdb, -1);
	build_environ();
	argc = build_argv();
	__sx_argc = argc;
	__sx_argv = sx_argv;

	__at_exit_init();
	atexit(__FINI_SECTION__);
	__INIT_SECTION__();

	ret = main(argc, sx_argv, environ);
	exit(ret);
	/* never returns */
}
