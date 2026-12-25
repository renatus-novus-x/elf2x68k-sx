#!/bin/bash
# usage: prepare_toolchain.sh <elf2x68k-dir>
# Install the XC library environment into your existing elf2x68k
# by running its own install-xclib.sh there.
#
# install-xclib.sh only adds files (xc-elf/, download/, three
# libraries and six specs files under m68k-elf/lib/, fifteen
# headers under m68k-elf/sys-include/); it overwrites nothing
# from the stock distribution. This script records exactly the
# files it added in <elf2x68k-dir>/.elf2x68k-sx-xclib-manifest,
# so uninstall_toolchain.sh can remove precisely those and
# nothing else.
#
# If the XC environment is already present and this script did
# not add it (no manifest), nothing is changed: it is yours.
# The Newlib route needs no preparation at all.
set -e
DIR=$1
[ -n "$DIR" ] || { echo "usage: $0 <elf2x68k-dir>" >&2; exit 2; }
[ -x "$DIR/bin/m68k-xelf-gcc" ] || {
  echo "error: $DIR/bin/m68k-xelf-gcc not found;" >&2
  echo "pass the folder your elf2x68k is installed in (the one containing bin/)" >&2
  exit 1
}
MANIFEST="$DIR/.elf2x68k-sx-xclib-manifest"
SPECS="$DIR/m68k-elf/lib/xc.sjis.floateml.specs"

if [ -f "$MANIFEST" ]; then
  echo "XC environment already prepared by this script in $DIR"
  exit 0
fi
if [ -f "$SPECS" ] || [ -d "$DIR/xc-elf" ]; then
  echo "XC environment already present in $DIR (not added by this script); leaving it as is"
  exit 0
fi

BEFORE=$(mktemp)
AFTER=$(mktemp)
trap 'rm -f "$BEFORE" "$AFTER"' EXIT
(cd "$DIR" && find . -type f | sort) > "$BEFORE"
(cd "$DIR" && ./install-xclib.sh)
(cd "$DIR" && find . -type f | sort) > "$AFTER"
comm -13 "$BEFORE" "$AFTER" > "$MANIFEST"
echo "XC environment installed into $DIR"
echo "Added files recorded in $MANIFEST"
echo "Build with this toolchain first in PATH:"
echo "  export PATH=$DIR/bin:\$PATH"
echo "To undo: ./uninstall_toolchain.sh $DIR"
