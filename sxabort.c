/* sxabort.c -- TSSetAbort / TSAbort semantic approximation for elf2x68k.
 *
 * Measured original behaviour (SXCALL-NOTES.md sec.6): TSSetAbort stores the
 * handler at task-DB +12 and the user long at +16 (reached via TSGetTdb),
 * returns the old handler; TSAbort calls handler(code, userlong) -- in the
 * original the handler is endProc(), which terminates via exit(), and the
 * default handler is _exit, i.e. TSAbort never returns in practice.
 *
 * This version keeps handler+param in private statics instead of the SX
 * task DB.  Difference: if the SX system itself (not our wrappers) ever
 * tries to invoke the abort handler through the task DB, it will not find
 * it.  That path is unverified either way (see SXCALL-NOTES.md).
 */
#include <stdlib.h>

typedef void (*abort_handler_t)(int code, long param);

static abort_handler_t sx_abort_handler = (abort_handler_t)0;
static long sx_abort_param = 0;

abort_handler_t TSSetAbort(abort_handler_t handler, long param)
{
	abort_handler_t old = sx_abort_handler;
	sx_abort_handler = handler;
	sx_abort_param = param;
	return old;
}

void TSAbort(int code)
{
	if (sx_abort_handler)
		sx_abort_handler(code, sx_abort_param);
	exit(code);
}
