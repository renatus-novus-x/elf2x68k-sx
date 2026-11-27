[English](README.en.md) | [日本語](README.md)

# elf2x68k-sx

An SX-WINDOW development kit for the [elf2x68k](https://github.com/yunkya2/elf2x68k)
cross toolchain. Build GUI applications for SX-WINDOW (Sharp's window system
for the X68000, running on Human68k) from a modern host, with a custom startup
code and SX call wrappers — no native X68000 build tools required.

## What you get

- **SX startup code** (`sxstart.s` + `sxinit.c`) that replaces the official
  `__MAINR.O`: Xcmdhead module header, task adoption via the (undocumented)
  $A41E call, heap/stack allocated through the SX Memory Manager, and
  argc/argv/environ construction, atexit and exit-time stdio flush.
- **651 SX call wrappers**: 23 hand-written (`sxglue.s`) plus 628 generated
  from a measured extraction of the original SXLIB.L wrapper code and
  **byte-verified** against it (`libsxglue.a`, sources in
  `samples/glue_parts/`).
- **Resource creation** without the official resource linker: an SX
  application writes its own `.LB` file through the Resource Manager
  (`tools/resmake.c`, consumer example `tools/respic.c`).
- **All 34 samples from the official Workroom SX-68K development kit**,
  ported and building with this environment (`samples/`); every one was
  run-verified on an emulator (pix68k, SX-WINDOW ver3.1).

## Requirements

- The elf2x68k cross toolchain (`m68k-xelf-gcc` etc.) on your `PATH`.
- To run the built applications: SX-WINDOW ver3.1 on an X68000 or an
  emulator. This repository does not contain SX-WINDOW itself or any part
  of the original development kit binaries (see *License and provenance*).

## Build

The standard-window skeleton:

```sh
make            # produces skeleton-b.x (15,668 bytes)
```

This build is reproducible: a clean checkout produces a `skeleton-b.x`
with md5 `2e0b321fa484ccf37ff4302cfeae8eb3`.

Kit samples:

```sh
samples/build_sample.sh eventwr   # produces samples/eventwr/eventwr.x
```

The image size matters: the SX kernel rejects a task image whose
(text+data+bss) % 8 == 4 during task adoption. The Makefile and the sample
build script pad the image automatically (`fixsize.py`).

## Known limitations (measured, see docs/)

- `system()` / spawn-family calls crash the whole SX session — do not use.
- `clock()` always returns -1 in an SX task.
- Environment variables are the SX task environment (essentially `path`).
- Launching elf2x68k binaries directly from DOS (FSX resident + COMMAND.X
  shell) currently fails during task adoption; launch from SX instead.
  This affects elf2x68k binaries in general, not only SX applications.
- The alarm-clock sample's music3 linkage is fully implemented (all
  13 functions drive the resident OPMDRV3.X through IOCS $F0). Sound
  output is recording-verified at DOS level; only the actual alarm
  sounding inside the SX context is unverified
  (see `docs/MUSIC-NOTES.md`).

## Documentation

Detailed research notes (in Japanese) live in `docs/`:

- `SXSTART-NOTES.md` — startup code design and the measured task-adoption model
- `SXCALL-NOTES.md` — SX calling conventions and the SXLIB.L extraction
- `RESOURCE-NOTES.md` — the `.LB` resource file format and creation procedure
- `CLIB-NOTES.md` — C library behaviour in the SX task context
- `DEBUG-NOTES.md` — debugger options (official SDB.X vs. ix68k MCP)
- `BOOK-NOTES.md` — the two published SX-WINDOW books used as references
- `MUSIC-NOTES.md` — the music3 library / OPMDRV3.X interface specification

## License and provenance

This project is a product of analysing and modifying the SX-WINDOW
development kit software, and is distributed under the terms of the kit's
licence: free of charge only, source code together with object code, the
licence document attached, and the original copyright notices retained.
The licence text (in Japanese, Shift_JIS) is in `docs/SX-LICENSE.txt`.
See `NOTICE.md` for which files come from the kit and which are original
to this project. The original software's copyright holders are Sharp,
Hudson, Keisoku Giken, Access and INC, as stated in the licence document.
