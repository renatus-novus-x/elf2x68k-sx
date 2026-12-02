/* sxtimes.c -- times() for the Newlib route (route 1), provided by
 * the SX environment itself.
 *
 * Stock libx68k's times() is an ENOSYS stub returning -1, so
 * newlib's clock() (which sums the tms fields reported by times())
 * always returns -1 on route 1.  This file implements times() with
 * the IOCS _ONTIME counter and is linked into every route 1 SX
 * program ahead of libx68k, shadowing the stub; libx68k itself is
 * not modified.  (Route 2 does not use this file: XC's own clock()
 * is the same _ONTIME-minus-startup design.)
 *
 * _ONTIME returns the current time of day as a 1/100 second
 * counter (struct iocs_time.sec) and a day counter
 * (struct iocs_time.day).  Elapsed time since the start point is
 *
 *   (now.sec - start.sec) + (now.day - start.day) * 8640000
 *
 * in 1/100 second units; the day term corrects the midnight wrap
 * of the 1/100 second counter.
 *
 * The start point is __ontime, recorded by sxinit.c from
 * _iocs_ontime() as its first step, exactly as __crt1_startup does
 * before main: clock() then measures from task start, matching
 * XC's startclock semantics.  If __ontime is still {0, 0} (a
 * startup that did not record it), the first call takes the
 * current counter as the start point instead.
 *
 * CLK_TCK is CLOCKS_PER_SEC (1000) in this newlib, and its clock()
 * returns the sum of the four tms fields, so the fields are filled
 * in 1/1000 second units (the 1/100 second delta scaled by 10; the
 * effective resolution stays 10 ms).  _ONTIME provides elapsed
 * real time only, with no user/system split, so the elapsed time
 * goes to tms_utime and the other fields are 0: clock() on this
 * route is an elapsed-time approximation, not CPU time.
 */

#include <sys/times.h>
#include <x68k/iocs.h>		/* struct iocs_time, _iocs_ontime() */

/* Startup-time _ONTIME snapshot, recorded by sxinit.c. */
extern struct iocs_time __ontime;

static struct iocs_time _times_start;
static int _times_start_valid;

static clock_t
_times_elapsed (void)
{
  struct iocs_time now = _iocs_ontime ();
  long long elapsed;

  if (!_times_start_valid)
    {
      if (__ontime.sec != 0 || __ontime.day != 0)
	_times_start = __ontime;
      else
	_times_start = now;
      _times_start_valid = 1;
    }

  elapsed = (long long) (now.sec - _times_start.sec)
	  + (long long) (now.day - _times_start.day) * 8640000LL;
  if (elapsed < 0)
    elapsed = 0;

  /* Convert 1/100 second units to CLK_TCK (1000) units. */
  return (clock_t) (elapsed * 10);
}

clock_t
times (struct tms *buf)
{
  clock_t elapsed = _times_elapsed ();

  if (buf != NULL)
    {
      buf->tms_utime = elapsed;
      buf->tms_stime = 0;
      buf->tms_cutime = 0;
      buf->tms_cstime = 0;
    }
  return elapsed;
}
