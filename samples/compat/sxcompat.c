/* sxcompat.c -- XC library functions the kit samples use, implemented
 * for elf2x68k. Linked into every sample build.
 *
 * strmfn(): XC's path composition helper, the inverse of NAMECK:
 * joins drive ("A:"), path, name and ext (".EXT") into one full path
 * string, inserting a backslash between path and name when the path
 * does not already end with one. Used by the samples' checkDrive()
 * after NAMECK decomposes a path.
 */
#include <string.h>

/* strsfn(): XC's string-based path decomposition, the counterpart of
 * strmfn(). Output fields follow the NAMECKBUF layout the samples
 * allocate (drv[2], path[65], node[19], ext[5]): drv receives the
 * 2 characters "A:" with no NUL terminator; path keeps its trailing
 * backslash; ext includes its leading dot. NULL outputs are skipped.
 */
void strsfn(const char *src, char *drv, char *path, char *node, char *ext)
{
	const char *p = src;
	const char *slash, *dot, *fname;

	if (drv) {
		drv[0] = 0;
		drv[1] = 0;
	}
	if (p[0] && p[1] == ':') {
		if (drv) {
			drv[0] = p[0];
			drv[1] = p[1];
		}
		p += 2;
	}
	slash = strrchr(p, '\\');
	if (slash) {
		if (path) {
			size_t n = (size_t)(slash - p) + 1;
			memcpy(path, p, n);
			path[n] = '\0';
		}
		fname = slash + 1;
	} else {
		if (path) {
			path[0] = '\0';
		}
		fname = p;
	}
	dot = strrchr(fname, '.');
	if (dot && dot != fname) {
		if (node) {
			size_t n = (size_t)(dot - fname);
			memcpy(node, fname, n);
			node[n] = '\0';
		}
		if (ext) {
			strcpy(ext, dot);
		}
	} else {
		if (node) {
			strcpy(node, fname);
		}
		if (ext) {
			ext[0] = '\0';
		}
	}
}

void strmfn(char *dst, const char *drive, const char *path,
	    const char *name, const char *ext)
{
	char *p = dst;
	size_t n;

	if (drive) {
		/* drive is a NAMECKBUF-style fixed 2-char field ("A:"),
		 * not necessarily NUL-terminated */
		n = 0;
		while (n < 2 && drive[n]) {
			n++;
		}
		memcpy(p, drive, n);
		p += n;
	}
	if (path) {
		n = strlen(path);
		memcpy(p, path, n);
		p += n;
	}
	if (name) {
		if (p != dst && p[-1] != '\\' && p[-1] != ':') {
			*p++ = '\\';
		}
		n = strlen(name);
		memcpy(p, name, n);
		p += n;
	}
	if (ext) {
		n = strlen(ext);
		memcpy(p, ext, n);
		p += n;
	}
	*p = '\0';
}

/* min()/max(): XC provides these as int functions; some samples call
 * them unparenthesized as functions (not macros). */
int min(int a, int b) { return a < b ? a : b; }
int max(int a, int b) { return a > b ? a : b; }

/* OPMDRV3 music functions (XC music3 library): real linkage to the
 * resident OPMDRV3.X through IOCS $F0 (_OPMDRV, trap #15), replicating
 * the genuine XC BASLIB.L wrappers (MMLLIB.O / MMLLIB3.O) whose code
 * was extracted and measured, cross-checked against the disassembly
 * of OPMDRV3.X itself. The confirmed interface specification is in
 * ../../docs/MUSIC-NOTES.md. Like the genuine library, each call stores
 * its IOCS result in an error variable that m_errget() returns. */
static int m_err_no;

/* IOCS $F0 (_OPMDRV) trampoline: int opmdrv_call(fn, d2, d3, a1).
 * Written as a standalone assembly function so that the result in
 * D0 cannot be clobbered by register save/restore around the trap
 * (an inline-asm version lost the result exactly that way). */
int opmdrv_call(int fn, long d2, long d3, const void *a1);
__asm__ (
	"\t.text\n"
	"\t.globl\topmdrv_call\n"
	"opmdrv_call:\n"
	"\tmovem.l\t%d2-%d3, -(%sp)\n"
	"\tmovel\t%sp@(12), %d1\n"	/* fn */
	"\tmovel\t%sp@(16), %d2\n"
	"\tmovel\t%sp@(20), %d3\n"
	"\tmovel\t%sp@(24), %a1\n"
	"\tmoveq\t#-16, %d0\n"		/* IOCS $F0 */
	"\ttrap\t#15\n"
	"\tmovem.l\t(%sp)+, %d2-%d3\n"
	"\trts\n"
);

static int m_store(int r) { m_err_no = r; return r; }

/* fn94: returns the constant stored in the driver ($12930320 in the
 * OPMDRV3.X shipped with the X68000 Z XVI); negative when the driver
 * is not resident. */
int m_version(void) { return m_store(opmdrv_call(94, 0, 0, 0)); }

/* fn0: full initialisation; mode selects the assignment preset. */
int m_init(int mode) { return m_store(opmdrv_call(0, mode, 0, 0)); }

/* fn1: D2 = (track << 16) | size. */
int m_alloc(int trk, int size)
{
	return m_store(opmdrv_call(1, ((long) (trk & 0xffff) << 16) |
					(unsigned short) size, 0, 0));
}

/* fn2: D2 = (channel << 16) | track. track = -1 queries the
 * assignment of the channel. */
int m_assign(int ch, int trk)
{
	return m_store(opmdrv_call(2, ((long) (ch & 0xffff) << 16) |
					(unsigned short) trk, 0, 0));
}

/* fn6: D2 = track, A1 = MML text; compiles the MML into the track
 * buffer and returns the compiler error code (0 = ok). */
int m_trk(int trk, void *data)
{
	return m_store(opmdrv_call(6, trk, 0, data));
}

/* Shared channel-mask conversion of the genuine play-control
 * wrappers: a negative argument means all 25 channels. */
static long m_mask(int ch)
{
	return ch < 0 ? 0x01ffffffL : (ch & 0x01ffffffL);
}

/* fn8: play (masked channels; 0/-1 = all, restarting). */
int m_mplay(int ch) { return m_store(opmdrv_call(8, m_mask(ch), 0, 0)); }

/* fn10: stop (masked channels; 0/-1 = all). */
int m_mstop(int ch) { return m_store(opmdrv_call(10, m_mask(ch), 0, 0)); }

/* fn26: enable/disable channels by mask (bit set = enable). */
int m_enable(int sw) { return m_store(opmdrv_call(26, m_mask(sw), 0, 0)); }

/* fn43: with a "high" pointer such as (char *) -1, returns the
 * current system-channel mode (0..5). With a 3-letter string of
 * 'o'/'p'/'m' (the order of the OPM/MIDI/PCM channel groups),
 * selects the matching mode. */
int m_sysch(char *ptr)
{
	static const char modes[6][4] = {
		"opm", "omp", "mop", "mpo", "pom", "pmo"
	};
	int i;
	if ((unsigned long) ptr >= 0x4e415349UL)	/* "NASI" gate */
		return m_store(opmdrv_call(43, -1, 0, 0));
	for (i = 0; i < 6; i++) {
		if ((ptr[0] | 0x20) == modes[i][0] &&
		    (ptr[1] | 0x20) == modes[i][1] &&
		    (ptr[2] | 0x20) == modes[i][2])
			return m_store(opmdrv_call(43, i, 0, 0));
	}
	return m_store(opmdrv_call(43, -1, 0, 0));
}

/* fn58: registered PCM data length of a note (0 = none). */
int m_pcmlen(int no) { return m_store(opmdrv_call(58, no, 0, 0)); }

/* fn57: copy a note's registered PCM data out (D2 = note,
 * D3 = buffer capacity, A1 = buffer). */
int m_pcmget(int no, void *buf, int len)
{
	return m_store(opmdrv_call(57, no, len, buf));
}

/* fn42: register PCM data for a note (D2 = length, 0 clears the
 * note; D3 = (note << 16) | mode; A1 = data). */
int m_pcmset(int no, int mode, int len, void *buf)
{
	return m_store(opmdrv_call(42, len,
		((long) (no & 0xffff) << 16) | (unsigned short) mode, buf));
}

int m_errget(void) { return m_err_no; }

/* XC iocslib/doslib names used by the alarm sample. TIMEGET is IOCS
 * _TIMEGET (BCD 0x00HHMMSS); TIMEBIN converts each BCD field to
 * binary, keeping the 0xHHMMSS packing the sample's display code
 * expects; CHMOD is DOS _CHMOD (attr -1 = get attribute). */
#include <x68k/iocs.h>
#include <x68k/dos.h>
int TIMEGET(void) { return _iocs_timeget(); }
int TIMEBIN(int bcd)
{
	int h = (bcd >> 16) & 0xff, m = (bcd >> 8) & 0xff, s = bcd & 0xff;
	h = (h >> 4) * 10 + (h & 0xf);
	m = (m >> 4) * 10 + (m & 0xf);
	s = (s >> 4) * 10 + (s & 0xf);
	return (h << 16) | (m << 8) | s;
}
int CHMOD(const char *path, int mode) { return _dos_chmod(path, mode); }
