/* compat/iocslib.h -- XC iocslib.h shim.
 * B_MEMSTR (IOCS $85) is a plain memory copy for the samples' use
 * (key table copy), mapped to memcpy with the same argument order
 * (src, dst, count). GPALET maps to elf2x68k's _iocs_gpalet. */
#ifndef _SXCOMPAT_IOCSLIB_H
#define _SXCOMPAT_IOCSLIB_H
#include <string.h>
#include <x68k/iocs.h>
static __inline__ void B_MEMSTR(const unsigned char *src,
				unsigned char *dst, int count)
{
	memcpy(dst, src, (unsigned) count);
}
#define GPALET(code, color) _iocs_gpalet((code), (color))
#endif
