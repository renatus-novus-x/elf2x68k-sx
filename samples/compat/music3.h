/* compat/music3.h -- declaration shim for XC's <music3.h> (OPMDRV3
 * library). Only the functions the kit samples use. The
 * implementations in sxcompat.c are real: they drive the resident
 * OPMDRV3.X through IOCS $F0 (_OPMDRV), replicating the genuine XC
 * BASLIB.L wrappers (measured from XC 2.1's BASLIB.L and the
 * OPMDRV3.X binary; see ../../docs/MUSIC-NOTES.md). Argument slots are
 * int-wide, matching how XC passes its char arguments. */
#ifndef _SXCOMPAT_MUSIC3_H
#define _SXCOMPAT_MUSIC3_H
int m_version(void);
int m_init(int mode);
int m_alloc(int ch, int size);
int m_assign(int ch, int trk);
int m_trk(int ch, void *data);
int m_mplay(int ch);
int m_mstop(int ch);
int m_enable(int sw);
int m_sysch(char *ptr);
int m_pcmlen(int no);
int m_pcmget(int no, void *buf, int len);
int m_pcmset(int no, int mode, int len, void *buf);
int m_errget(void);
#endif
