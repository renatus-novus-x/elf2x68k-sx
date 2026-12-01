[English](README.en.md) | [日本語](README.md)

[![ubuntu](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/ubuntu.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/ubuntu.yml)
[![wsl](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/wsl.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/wsl.yml)
[![macos](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/macos.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/macos.yml)

![elf2x68k-sx banner with overlapping SX-WINDOW-style windows](docs/social-preview.png)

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
  Binaries can also be launched directly from Human68k; when the
  kernel is not found they print an error and exit, like the original.
- **651 SX call wrappers**: 23 hand-written (`sxglue.s`) plus 628 generated
  from a measured extraction of the original SXLIB.L wrapper code and
  **byte-verified** against it. The generated archive (`libsxglue.a`)
  is not stored in this repository; it is generated from SXLIB.L at
  build time (see *Build* below).
- **Resource creation** without the official resource linker: an SX
  application writes its own `.LB` file through the Resource Manager
  (`tools/resmake.c`, consumer example `tools/respic.c`).
- **All 34 samples from the official Workroom SX-68K development kit**
  build with this environment; every one was run-verified on an
  emulator (pix68k, SX-WINDOW ver3.1). The sample sources themselves
  are not shipped; the kit is downloaded automatically when you
  import them (see *Build* below).

## Requirements

- The elf2x68k cross toolchain (`m68k-xelf-gcc` etc.) on your `PATH`.
  Host-side builds are verified on Ubuntu 24.04 LTS, on
  Ubuntu 24.04 under WSL2, and on macOS Sonoma (Intel Mac mini,
  via the upstream Homebrew tap `brew install yunkya2/tap/elf2x68k`)
  (the skeleton, all kit samples, and all five book samples from
  the floppy disk bundled with the book *SX-WINDOW ver.3.1
  Development Kit* build there).
  The default build route (the XC libraries) additionally needs an
  XC environment: a copy of the toolchain with upstream's
  `install-xclib.sh` applied (see *Choosing a build route*). The
  Newlib route builds with the stock toolchain.
- Building anything requires fetching the kit's skeleton and
  headers once (`samples/fetch_sources.sh`: curl, patch, and
  python3 with the lhafile module for the LZH extraction).
  Building the samples or applications additionally requires
  fetching `SXLIB.L` for the wrapper generation.
- To run the built applications: SX-WINDOW ver3.1 on an X68000 or an
  emulator. This repository does not contain SX-WINDOW itself or any part
  of the original development kit binaries (see *License and provenance*).

## Build

The standard-window skeleton (the default XC-library route):

```sh
samples/fetch_sources.sh   # fetch the kit skeleton and headers (first time only)
./build.sh          # produces skeleton-xc.x (7,816 bytes)
```

`./build.sh` is a thin wrapper for the default route; the actual
build is `samples/build_skeleton_xc.sh`. The Newlib route is
`./build.sh newlib` (the top-level Makefile), which produces
`skeleton.x` (15,772 bytes). See *Choosing a build route* for
which route to use when.

Like `SXLIB.L`, the skeleton and headers are fetched from the kit
archives (`SXWORK1.LZH` / `SXWORK2.LZH`) publicly distributed by
X68000 LIBRARY and verified by SHA-256; they are not stored in
this repository.

Both builds are reproducible: a clean checkout produces a
`skeleton-xc.x` with md5 `8fbd710c06bf14f1ce6e22c14c3eb7d6`
(verified identical in the Ubuntu, WSL, and macOS CI) and a
`skeleton.x` with md5 `0518a2a4b18c7f8618b00566944d2778`.
Those values were verified with elf2x68k's GCC 13.5.0; a different GCC
version generates different code and the md5 will not match (measured
with GCC 13.4.0 under WSL). The Homebrew build on macOS, although the
same GCC version, also produced a different md5 for `skeleton.x` due
to toolchain composition differences (the size matches).

Generating the SX call wrappers (needed to build samples and
applications on the Newlib route; not needed on the XC-library
route):

```sh
samples/build_glue.sh   # fetches SXLIB.L and generates libsxglue.a
```

`SXLIB.L` is fetched from the Workroom SX-68K development kit
archive (`SXWORK1.LZH`) publicly distributed by X68000 LIBRARY and
verified by SHA-256. Neither the fetched kit files nor the
generated archive are stored in this repository.
`samples/build_sample.sh` runs this step automatically when the
archive is missing.

The wrappers can also be generated in a readable single-file form
(`sxglue2.s`), where each wrapper's argument passing and call
number can be read with annotations, for study and auditing.
Generation and verification take one command, and the generated
file is not stored in this repository either. See
[docs/SXGLUE2.md](docs/SXGLUE2.md) for the background and scope.

```sh
samples/build_sxglue2.sh   # generates sxglue2.s and verifies it byte for byte
```

Kit samples (the sources are not included in this repository; the
import script downloads the Workroom SX-68K archives from X68000
LIBRARY, verifies them by SHA-256, and imports from them. If you
already have an extracted kit tree, you can pass it as an argument
instead. This project's porting patches ship as diffs in
`samples/patches/` and are applied by the import):

```sh
samples/import_samples.sh   # fetch the kit and import the samples
samples/build_sample_xc.sh eventwr   # the default route; produces samples/eventwr/eventwr-xc.x
samples/build_sample.sh eventwr      # the Newlib route; produces samples/eventwr/eventwr.x
```

## Choosing a build route

This repository has three build routes: two using elf2x68k, and
the original environment. Pick by purpose.

- **Route 2: elf2x68k + XC libraries (default)** — use this route
  for deliverables. It links against the original XC C library, so
  behavior stays close to the original and the output is the
  smallest. Entry points: `./build.sh` and
  `samples/build_sample_xc.sh`.
- **Route 3: original XC** — building with the original
  development environment (XC 2.1) on an X68000 or an emulator.
  Use this route to check ground truth (no scripts for it are
  included in this repository).
- **Route 1: elf2x68k + Newlib / libx68k** — use this route for
  work inside the C library. It is the only route where libx68k
  or Newlib bugs can be fixed or their behavior changed. Entry
  points: `make` (`./build.sh newlib`) and
  `samples/build_sample.sh`.

For all 34 kit samples and all five book samples, the route 1 and
route 2 outputs were verified to display identical screens.

## Samples

All 34 samples from the official Workroom SX-68K development kit,
built with this environment and run on SX-WINDOW ver3.1
(window area only, cropped). For the full screens at native
resolution, see the [gallery](docs/GALLERY.md).

### Basic samples

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/skeleton.png" width="240"><br>Standard window (skeleton)</td>
<td align="center" valign="top"><img src="docs/screenshots/eventwr.png" width="240"><br>Event drawing (eventwr)</td>
<td align="center" valign="top"><img src="docs/screenshots/textwr.png" width="240"><br>Text drawing (textwr)</td>
<td align="center" valign="top"><img src="docs/screenshots/attrib.png" width="240"><br>Text attributes (attrib)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/figure.png" width="240"><br>Figures (figure)</td>
<td align="center" valign="top"><img src="docs/screenshots/buttun.png" width="240"><br>Text button (buttun)</td>
<td align="center" valign="top"><img src="docs/screenshots/radio.png" width="240"><br>Radio buttons (radio)</td>
<td align="center" valign="top"><img src="docs/screenshots/check.png" width="240"><br>Check box (check)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/slide.png" width="240"><br>Slide volume (slide)</td>
<td align="center" valign="top"><img src="docs/screenshots/adjust.png" width="240"><br>Numeric adjuster (adjust)</td>
<td align="center" valign="top"><img src="docs/screenshots/scroll.png" width="240"><br>Scrolling (scroll)</td>
<td align="center" valign="top"><img src="docs/screenshots/pcontrol.png" width="240"><br>Multiple controls (pcontrol)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/edialog.png" width="240"><br>Error dialog (edialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/wdialog.png" width="240"><br>Railroad-crossing dialog (wdialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/dialog.png" width="240"><br>Dialog (dialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/mitem.png" width="240"><br>Menu selection (mitem)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/tmenu.png" width="240"><br>Titled menu (tmenu)</td>
<td align="center" valign="top"><img src="docs/screenshots/subwin.png" width="240"><br>Sub-window (subwin)</td>
<td align="center" valign="top"><img src="docs/screenshots/inpout.png" width="240"><br>String input/output (inpout)</td>
<td align="center" valign="top"><img src="docs/screenshots/cprint.png" width="240"><br>Text printing (cprint)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/comm.png" width="240"><br>Inter-task communication (comm)</td>
<td align="center" valign="top"><img src="docs/screenshots/drag.png" width="240"><br>Dragging (drag)</td>
<td align="center" valign="top"><img src="docs/screenshots/fileop.png" width="240"><br>File operations (fileop)</td>
</tr>
</table>

### Applied samples

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/sedit.png" width="240"><br>Simple editor (sedit)</td>
<td align="center" valign="top"><img src="docs/screenshots/spaint.png" width="240"><br>Simple paint (spaint)</td>
<td align="center" valign="top"><img src="docs/screenshots/sdraw.png" width="240"><br>Simple draw (sdraw)</td>
<td align="center" valign="top"><img src="docs/screenshots/gimage.png" width="240"><br>Image editor (gimage)</td>
</tr>
</table>

### Practical samples

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/tedit.png" width="240"><br>Text editor (tedit)</td>
<td align="center" valign="top"><img src="docs/screenshots/alarm.png" width="240"><br>Alarm clock (alarm)</td>
<td align="center" valign="top"><img src="docs/screenshots/cash.png" width="240"><br>Petty cash book (cash)</td>
<td align="center" valign="top"><img src="docs/screenshots/chart.png" width="240"><br>Chart (chart)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/paint.png" width="240"><br>Paint (paint)</td>
<td align="center" valign="top"><img src="docs/screenshots/bomb.png" width="240"><br>Bomb game (bomb)</td>
</tr>
</table>

### Fukubukuro (lucky bag)

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/seditf.png" width="240"><br>Simple editor (fukubukuro) (seditf)</td>
</tr>
</table>

## Known limitations (measured, see docs/)

- `system()` (with a command string) and the spawn family always fail
  in SX because the child process is never executed (the same is true
  in the original XC environment; they do not crash). `system(NULL)`
  returns -1 on both routes (on route 1, thanks to the libx68k fix).
- On route 1, `clock()` works inside an SX task when libx68k
  carries the `times()` implementation (an approximation:
  per-process CPU time cannot be measured, so elapsed time is
  used). Stock elf2x68k's libx68k returns -1. Route 2 uses the
  original XC implementation of `clock()`.
- Environment variables are the SX task environment (essentially `path`).
- The alarm-clock sample's music3 linkage is fully implemented (all
  13 functions drive the resident OPMDRV3.X through IOCS $F0). Sound
  output is recording-verified at DOS level, and the actual alarm
  sounding inside the SX context is also verified
  (see `docs/MUSIC-NOTES.md`).

## Documentation

Detailed research notes (in Japanese) live in `docs/`:

- [SXSTART-NOTES.md](docs/SXSTART-NOTES.md) — startup code design and the measured task-adoption model
- [SXCALL-NOTES.md](docs/SXCALL-NOTES.md) — SX calling conventions and the SXLIB.L extraction
- [RESOURCE-NOTES.md](docs/RESOURCE-NOTES.md) — the `.LB` resource file format and creation procedure
- [CLIB-NOTES.md](docs/CLIB-NOTES.md) — C library behaviour in the SX task context
- [DEBUG-NOTES.md](docs/DEBUG-NOTES.md) — debugger options (official SDB.X vs. ix68k MCP)
- [BOOK-NOTES.md](docs/BOOK-NOTES.md) — the two published SX-WINDOW books used as references
- [MUSIC-NOTES.md](docs/MUSIC-NOTES.md) — the music3 library / OPMDRV3.X interface specification

## License and provenance

This project is a product of analysing and modifying the SX-WINDOW
development kit software, and is distributed under the terms of the kit's
licence: free of charge only, source code together with object code, the
licence document attached, and the original copyright notices retained.
The licence text (in Japanese, Shift_JIS) is in `docs/SX-LICENSE.txt`.
See `NOTICE.md` for which files come from the kit and which are original
to this project. The original software's copyright holders are Sharp,
Hudson, Keisoku Giken, Access and INC, as stated in the licence document.
