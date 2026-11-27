/* compat/music3.h -- declaration shim for XC's <music3.h> (OPMDRV3
 * library). Only the functions the kit samples use. The
 * implementations in sxcompat.c are inert stubs: the genuine music3
 * library is part of the commercial XC package and drives OPMDRV3.X
 * through its resident interface. The alarm sample gates all music
 * use behind a real DOS CHMOD("OPM") presence check, so these stubs
 * are only reached when OPMDRV3.X is actually resident; they keep
 * the program functional (no sound is produced). */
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
