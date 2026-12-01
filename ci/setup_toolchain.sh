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
#
# On macOS the upstream elf2x68k releases have no binary to
# download, so a toolchain prebuilt in this repository is used
# instead (the release tagged toolchain-macos-<version>; the arm64
# build comes from .github/workflows/toolchain-macos.yml, the
# x86_64 build from the same procedure run on an Intel Mac; see
# ci/macos-toolchain-SOURCES.md for provenance and licenses).
set -e
WORK=$1
[ -n "$WORK" ] || { echo "usage: $0 <work-dir>" >&2; exit 2; }
mkdir -p "$WORK"
ELF2X68K_VERSION=20261024
if [ "$(uname -s)" = "Darwin" ]; then
  if [ "$(uname -m)" = "x86_64" ]; then
    TARBALL=elf2x68k-Darwin-x86_64-$ELF2X68K_VERSION.tar.bz2
    SHA256=d8343283fba725fe83344cac93790862f2542a0838d77ca6bb810696e2ea5ccf
  else
    TARBALL=elf2x68k-Darwin-arm64-$ELF2X68K_VERSION.tar.bz2
    SHA256=cd5f93aa8402d6dc81103d69032402d5528de30fd2be8ccffa3cf209ed9b2116
  fi
  URL=https://github.com/renatus-novus-x/elf2x68k-sx/releases/download/toolchain-macos-$ELF2X68K_VERSION/$TARBALL
else
  TARBALL=elf2x68k-Linux-$ELF2X68K_VERSION.tar.bz2
  URL=https://github.com/yunkya2/elf2x68k/releases/download/$ELF2X68K_VERSION/$TARBALL
  SHA256=8104310f677c81f39b7b61a6fc6e1a936b76fce1bba4f50df4bd6d8fef03f3ef
fi
SHA256SUM=sha256sum
command -v sha256sum >/dev/null 2>&1 || SHA256SUM="shasum -a 256"

if [ ! -x "$WORK/m68k-xelf/bin/m68k-xelf-gcc" ]; then
  if [ ! -f "$WORK/$TARBALL" ]; then
    echo "Downloading $URL"
    curl -fL -o "$WORK/$TARBALL" "$URL"
  fi
  echo "$SHA256  $WORK/$TARBALL" | $SHA256SUM -c -
  tar -xjf "$WORK/$TARBALL" -C "$WORK"
fi
echo "Newlib toolchain: $WORK/m68k-xelf"

if [ ! -f "$WORK/m68k-xelf-xc/m68k-elf/lib/xc.sjis.floateml.specs" ]; then
  rm -rf "$WORK/m68k-xelf-xc"
  cp -a "$WORK/m68k-xelf" "$WORK/m68k-xelf-xc"
  (cd "$WORK/m68k-xelf-xc" && ./install-xclib.sh)
fi
echo "XC toolchain:     $WORK/m68k-xelf-xc"
