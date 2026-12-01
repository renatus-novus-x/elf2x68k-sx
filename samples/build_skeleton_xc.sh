#!/bin/bash
# usage: build_skeleton_xc.sh
# XC-environment build of the kit skeleton (skeleton.c) into
# skeleton-xc.x: the kit's genuine __MAINR.O startup and SXLIB.L
# (converted to ELF by x68k2elf.py) linked against the XC C library,
# using elf2x68k's XC environment. The Newlib-environment
# counterpart is the top-level Makefile (skeleton.x).
#
# Requires an elf2x68k toolchain with the XC environment installed
# (run install-xclib.sh in a copy of the toolchain) first in PATH,
# and the kit sources fetched with samples/fetch_sources.sh.
set -e
cd "$(dirname "$0")/.."
[ -f skeleton.c ] && [ -f include/window.h ] || {
  echo "error: the kit sources (skeleton.c, include/) have not been fetched;" >&2
  echo "run samples/fetch_sources.sh first" >&2
  exit 1
}
CC=m68k-xelf-gcc
SPECS="-specs=xc.sjis.floateml.specs"
# Preflight: the XC specs must be usable by the toolchain in PATH.
if ! echo 'int main(void) { return 0; }' | $CC $SPECS -x c - -c -o /dev/null 2>/dev/null; then
  echo "error: $SPECS is not usable with the m68k-xelf-gcc in PATH;" >&2
  echo "the XC environment (install-xclib.sh) is required for this build" >&2
  exit 1
fi
samples/prepare_xc_kit.sh
WORK=/tmp/sxbuild-xc-skeleton
mkdir -p $WORK
$CC $SPECS -O2 -w -Iinclude -I. -c -o $WORK/skeleton.o skeleton.c
OUT=skeleton-xc.x
$CC $SPECS -o $OUT .sxkit/xc/mainr.o $WORK/skeleton.o .sxkit/xc/libsx.a -ldos -liocs -lbas
python3 -c "
import struct
d=open('$OUT','rb').read()
t,da,b=struct.unpack('>3L', d[12:24])
print('text=%d data=%d bss=%d total=%d total%%8=%d' % (t,da,b,t+da+b,(t+da+b)%8))"
ls -l $OUT
md5sum $OUT
