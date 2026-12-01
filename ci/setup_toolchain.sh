#!/bin/bash
# usage: ci/setup_toolchain.sh <work-dir>
# Prepare the two elf2x68k toolchains used by the CI build under
# <work-dir>:
#   <work-dir>/m68k-xelf      Newlib environment (release tarball)
#   <work-dir>/m68k-xelf-xc   XC environment (a copy of the above
#                             with install-xclib.sh applied)
# The elf2x68k release is pinned by version and SHA-256. The XC
# environment must be installed into a copy of the toolchain (not
# the original) because the generated specs files embed absolute
# paths of the copy they were installed into.
set -e
WORK=$1
[ -n "$WORK" ] || { echo "usage: $0 <work-dir>" >&2; exit 2; }
mkdir -p "$WORK"
ELF2X68K_VERSION=20261024
TARBALL=elf2x68k-Linux-$ELF2X68K_VERSION.tar.bz2
URL=https://github.com/yunkya2/elf2x68k/releases/download/$ELF2X68K_VERSION/$TARBALL
SHA256=8104310f677c81f39b7b61a6fc6e1a936b76fce1bba4f50df4bd6d8fef03f3ef

if [ ! -x "$WORK/m68k-xelf/bin/m68k-xelf-gcc" ]; then
  if [ ! -f "$WORK/$TARBALL" ]; then
    echo "Downloading $URL"
    curl -fL -o "$WORK/$TARBALL" "$URL"
  fi
  echo "$SHA256  $WORK/$TARBALL" | sha256sum -c -
  tar -xjf "$WORK/$TARBALL" -C "$WORK"
fi
echo "Newlib toolchain: $WORK/m68k-xelf"

if [ ! -f "$WORK/m68k-xelf-xc/m68k-elf/lib/xc.sjis.floateml.specs" ]; then
  rm -rf "$WORK/m68k-xelf-xc"
  cp -a "$WORK/m68k-xelf" "$WORK/m68k-xelf-xc"
  (cd "$WORK/m68k-xelf-xc" && ./install-xclib.sh)
fi
echo "XC toolchain:     $WORK/m68k-xelf-xc"
