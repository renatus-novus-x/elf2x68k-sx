#!/bin/bash
# Prepare the XC-environment kit objects .sxkit/xc/mainr.o and
# .sxkit/xc/libsx.a by converting the Workroom kit's __MAINR.O and
# SXLIB.L with the elf2x68k toolchain's x68k2elf.py.
#
# The kit binaries are fetched by samples/fetch_sxlib.sh and are not
# stored in this repository; the converted objects are build
# products under .sxkit/, which is covered by .gitignore.
set -e
cd "$(dirname "$0")/.."
[ -f .sxkit/LIB/SXLIB.L ] && [ -f .sxkit/LIB/__MAINR.O ] || samples/fetch_sxlib.sh
X68K2ELF=$(command -v x68k2elf.py || true)
[ -n "$X68K2ELF" ] || {
  echo "error: x68k2elf.py not found in PATH" >&2
  echo "(it is part of the elf2x68k toolchain; put its bin/ in PATH)" >&2
  exit 1
}
mkdir -p .sxkit/xc
[ -f .sxkit/xc/mainr.o ] || python3 "$X68K2ELF" .sxkit/LIB/__MAINR.O .sxkit/xc/mainr.o
[ -f .sxkit/xc/libsx.a ] || python3 "$X68K2ELF" .sxkit/LIB/SXLIB.L .sxkit/xc/libsx.a
