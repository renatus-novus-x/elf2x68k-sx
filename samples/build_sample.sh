#!/bin/bash
# usage: build_sample.sh <sample-key>
# Builds samples/<key>/src/*.c into samples/<key>/<key>.x using this
# repository's SX environment (sxstart.s + sxinit.c + sxglue.s +
# libsxglue.a + sxabort.c). libsxglue.a is generated from SXLIB.L at
# build time (samples/build_glue.sh) and is not stored in the
# repository; it is generated here automatically if missing.
set -e
KEY=$1
cd "$(dirname "$0")/.."
[ -f libsxglue.a ] || samples/build_glue.sh
CC=m68k-xelf-gcc
CFLAGS="-Wall -O2 -g -finput-charset=cp932 -fexec-charset=cp932 -D_VARLEN=0 -Iinclude -I. -Isamples/compat -include samples/compat/compat.h -Wno-unused"
SAMP=samples/$KEY
WORK=/tmp/sxbuild-$KEY
mkdir -p $WORK
SRCS=$(ls $SAMP/src/*.c)
OBJS=""
for s in $SRCS; do
  o=$WORK/$(basename $s .c).o
  $CC $CFLAGS -c -o $o $s
  OBJS="$OBJS $o"
done
$CC $CFLAGS -c -o $WORK/sxstart.o sxstart.s
$CC $CFLAGS -c -o $WORK/sxinit.o sxinit.c
$CC $CFLAGS -c -o $WORK/sxglue.o sxglue.s
$CC $CFLAGS -c -o $WORK/sxabort.o sxabort.c
$CC $CFLAGS -c -o $WORK/sxcompat.o samples/compat/sxcompat.c
OUT=$SAMP/$KEY.x
tdbmod() {
python3 -c "
import struct
d=open('$OUT','rb').read()
t,da,b=struct.unpack('>3L', d[12:24])
print((t+da+b)%8)"
}
for PAD in 0 4 2 6 1 3 5 7; do
  printf '\t.bss\n\t.align\t4\n__sx_sizepad:\n\t.space\t%d\n' $PAD > $WORK/sxpad.s
  $CC $CFLAGS -c -o $WORK/sxpad.o $WORK/sxpad.s
  $CC -nostartfiles -Wl,-T,x68k-sx.ld -o $OUT $WORK/sxstart.o $WORK/sxinit.o $OBJS $WORK/sxglue.o libsxglue.a $WORK/sxabort.o $WORK/sxcompat.o $WORK/sxpad.o -lm 2>/dev/null
  if [ "$(tdbmod)" = "0" ]; then echo "pad=$PAD tdb%8=0"; break; fi
done
ls -l $OUT
md5sum $OUT
