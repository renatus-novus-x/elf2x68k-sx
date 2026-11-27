/* compat/iocslib.h -- XC iocslib.h shim.
 * B_MEMSTR must stay the genuine IOCS $85 call (TRAP #15, executed in
 * supervisor mode): tedit copies the default control-key table out of
 * the SX kernel's static data, which sits in the supervisor-only area
 * below the area-set boundary, so a plain user-mode memcpy of it takes
 * a bus error (system error 1). Mapping B_MEMSTR to memcpy caused
 * exactly that; see SXCALL-NOTES.md section 11. GPALET maps to
 * elf2x68k's _iocs_gpalet. */
#ifndef _SXCOMPAT_IOCSLIB_H
#define _SXCOMPAT_IOCSLIB_H
#include <string.h>
#include <x68k/iocs.h>
#define B_MEMSTR(src, dst, count) _iocs_b_memstr((src), (dst), (count))
#define GPALET(code, color) _iocs_gpalet((code), (color))
#endif
