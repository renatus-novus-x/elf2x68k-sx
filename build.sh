#!/bin/bash
# usage: build.sh [xc|newlib]
# Default entry point for building the kit skeleton. The two build
# routes stay separate (see "Choosing a build route" in README.md);
# this wrapper only fixes which one is the default.
#   xc (default): elf2x68k with the XC libraries -> skeleton-xc.x,
#                 via samples/build_skeleton_xc.sh. Requires a
#                 toolchain with the XC environment installed
#                 (install-xclib.sh).
#   newlib:       elf2x68k with Newlib/libx68k -> skeleton.x,
#                 via the top-level Makefile.
set -e
cd "$(dirname "$0")"
case "${1:-xc}" in
  xc)     exec samples/build_skeleton_xc.sh ;;
  newlib) exec make ;;
  *) echo "usage: build.sh [xc|newlib]" >&2; exit 1 ;;
esac
