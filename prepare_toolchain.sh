#!/bin/bash
# usage: prepare_toolchain.sh <elf2x68k-dir> <work-dir>
# Prepare the XC library environment for this toolkit from an
# elf2x68k you already have installed:
#   <work-dir>/m68k-xelf-xc   a copy of <elf2x68k-dir> with
#                             install-xclib.sh applied
# Your existing installation is never modified: the XC environment
# is installed into the copy because the generated specs files
# embed absolute paths of the copy they were installed into.
# The Newlib route needs no preparation at all; it uses
# <elf2x68k-dir> as it is.
set -e
SRC=$1
WORK=$2
[ -n "$SRC" ] && [ -n "$WORK" ] || { echo "usage: $0 <elf2x68k-dir> <work-dir>" >&2; exit 2; }
[ -x "$SRC/bin/m68k-xelf-gcc" ] || {
  echo "error: $SRC/bin/m68k-xelf-gcc not found;" >&2
  echo "pass the folder your elf2x68k is installed in (the one containing bin/)" >&2
  exit 1
}
mkdir -p "$WORK"
if [ ! -f "$WORK/m68k-xelf-xc/m68k-elf/lib/xc.sjis.floateml.specs" ]; then
  rm -rf "$WORK/m68k-xelf-xc"
  cp -a "$SRC" "$WORK/m68k-xelf-xc"
  (cd "$WORK/m68k-xelf-xc" && ./install-xclib.sh)
fi
echo "XC toolchain: $WORK/m68k-xelf-xc"
echo "Build with this toolchain first in PATH:"
echo "  export PATH=$WORK/m68k-xelf-xc/bin:\$PATH"
