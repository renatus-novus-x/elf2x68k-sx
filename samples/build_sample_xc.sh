#!/bin/bash
# usage: build_sample_xc.sh <sample-key>
# XC-environment build of samples/<key>/src/*.c into
# samples/<key>/<key>-xc.x: the kit's genuine __MAINR.O startup and
# SXLIB.L (converted to ELF by x68k2elf.py) linked against the XC
# C library, using elf2x68k's XC environment.
#
# Requires an elf2x68k toolchain with the XC environment installed
# (run install-xclib.sh in a copy of the toolchain) first in PATH.
# The kit sources must have been fetched and the sample imported:
#   samples/fetch_sources.sh
#   samples/import_samples.sh <extracted-kit-dir>
set -e
KEY=$1
cd "$(dirname "$0")/.."
[ -f skeleton.c ] && [ -f include/window.h ] || {
  echo "error: the kit sources (skeleton.c, include/) have not been fetched;" >&2
  echo "run samples/fetch_sources.sh first" >&2
  exit 1
}
CC=m68k-xelf-gcc
SPECS="-specs=xc.sjis.floateml.specs"
# Preflight: the XC specs must be usable by the toolchain in PATH.
# (With the plain Newlib toolchain this fails, which almost always
# means PATH points at a toolchain without install-xclib.sh applied.)
if ! echo 'int main(void) { return 0; }' | $CC $SPECS -x c - -c -o /dev/null 2>/dev/null; then
  echo "error: $SPECS is not usable with the m68k-xelf-gcc in PATH;" >&2
  echo "the XC environment (install-xclib.sh) is required for this build" >&2
  exit 1
fi
samples/prepare_xc_kit.sh
SAMP=samples/$KEY
WORK=/tmp/sxbuild-xc-$KEY
mkdir -p $WORK
# No compat headers: the XC environment provides doslib.h /
# iocslib.h / io.h / stat.h / music.h itself. Only compat.h (the PI
# definition) is force-included, as in the XC comparison builds.
CFLAGS="$SPECS -O2 -w -Iinclude -I$SAMP/src -include samples/compat/compat.h"
OBJS=""
for s in $SAMP/src/*.c; do
  o=$WORK/$(basename $s .c).o
  $CC $CFLAGS -c -o $o $s
  OBJS="$OBJS $o"
done
OUT=$SAMP/$KEY-xc.x
$CC $SPECS -o $OUT .sxkit/xc/mainr.o $OBJS .sxkit/xc/libsx.a -ldos -liocs -lbas
python3 -c "
import struct
d=open('$OUT','rb').read()
t,da,b=struct.unpack('>3L', d[12:24])
print('text=%d data=%d bss=%d total=%d total%%8=%d' % (t,da,b,t+da+b,(t+da+b)%8))"
ls -l $OUT
md5sum $OUT
