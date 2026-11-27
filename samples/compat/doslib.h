/* compat/doslib.h -- minimal XC doslib.h shim for elf2x68k.
 * Only what the kit samples use: NAMECK + struct NAMECKBUF.
 * The buffer layout is the DOS _NAMECK format itself, identical to
 * elf2x68k's struct dos_nameckbuf (drive[2] path[65] name[19] ext[5]).
 */
#ifndef _SXCOMPAT_DOSLIB_H
#define _SXCOMPAT_DOSLIB_H
#include <x68k/dos.h>
struct NAMECKBUF {
	char drive[2];
	char path[65];
	char name[19];
	char ext[5];
};
#define NAMECK(path, buf) _dos_nameck((const char *)(path), \
				      (struct dos_nameckbuf *)(buf))
/* struct FILBUF: the DOS _FILES information buffer (same layout as
 * elf2x68k's struct dos_filbuf); TSFiles fills it, samples read
 * .filelen (offset 26) and .name. */
struct FILBUF {
	unsigned char	searchatr;
	unsigned char	driveno;
	unsigned long	dirsec;
	unsigned short	dirlft;
	unsigned short	dirpos;
	char		filename[8];
	char		ext[3];
	unsigned char	atr;
	unsigned short	time;
	unsigned short	date;
	unsigned int	filelen;
	char		name[23];
} __attribute__((__packed__, __aligned__(2)));
#endif
