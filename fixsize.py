#!/usr/bin/env python3
"""Inspect the header sizes of a linked .X file.

Reads the .X header, prints text/data/bss, their total and
total % 8 as diagnostics on stderr, and prints on stdout only
the .bss pad size that would bring the total to % 8 == 0
(exit 0 when that pad is 0, 1 otherwise).

History: this was the driver of the Makefile's former size
auto-adjustment, against a supposed SX adoption size rule
("the SX kernel dies during $A41E task adoption when the total
image size is % 8 == 4").  The rule turned out to be an
artifact of our own linker script: x68k-sx.ld set __end with
the symbol assignment "_end = ALIGN(0x8)", which does not
advance the location counter, so __end pointed 4 bytes past
the image end exactly when the total was % 8 == 4, and
sxstart's BSS clear overran into kernel memory.  The linker
script now sets "_end = .;", the auto-adjustment is gone, and
this script remains only as a header-inspection utility
(SXSTART-NOTES.md sec. 7.2).
"""
import struct
import sys

def main() -> int:
    path = sys.argv[1]
    with open(path, "rb") as f:
        hdr = f.read(24)
    if len(hdr) < 24 or hdr[:2] != b"HU":
        print(f"fixsize: {path}: not an .X file", file=sys.stderr)
        print(0)
        return 1
    text, data, bss = struct.unpack(">3L", hdr[12:24])
    total = text + data + bss
    pad = (8 - total % 8) % 8
    print(f"fixsize: {path}: text={text} data={data} bss={bss} "
          f"total={total} total%8={total % 8} pad={pad}", file=sys.stderr)
    print(pad)
    return 0 if pad == 0 else 1

if __name__ == "__main__":
    sys.exit(main())
