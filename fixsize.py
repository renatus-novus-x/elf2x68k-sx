#!/usr/bin/env python3
"""Check the SX adoption size rule on a linked .X file (B3).

The SX kernel dies during $A41E task adoption when the total image
size (text+data+bss from the .X header) is % 8 == 4.  Verified
builds use % 8 == 0, so this script drives the size to % 8 == 0:

  - if total % 8 == 0: print "0", exit 0 (nothing to do)
  - else: print the .bss pad size that makes it % 8 == 0, exit 1

Diagnostics go to stderr; stdout carries only the pad size so the
Makefile can consume it.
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
