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

## SX-WINDOW, and what this repository does

SX-WINDOW is a window system that runs on Human68k, the X68000's
operating system. With its windows, menus and dialogs you can build
GUI applications that respond to mouse input through events.

This repository is a development environment for cross-building
SX-WINDOW applications from an Ubuntu, WSL2 or macOS host. It
provides a replacement for the startup code (`__MAINR.O`) the
original development kit required, 651 SX call wrappers, and build
procedures for all 34 samples of the official Workroom SX-68K
development kit. The applications you build run on SX-WINDOW ver3.1
on a real X68000 or an emulator.

## Quick start

### 1. Prerequisite, and preparing the XC library environment

This repository is a toolkit that adds SX-WINDOW support to
elf2x68k; it does not include elf2x68k itself. Install elf2x68k
first (see the
[elf2x68k releases page](https://github.com/yunkya2/elf2x68k/releases);
binaries are provided for Linux and Windows, and on macOS the
Homebrew tap `brew install yunkya2/tap/elf2x68k` works).

The default build route (XC libraries) needs the XC library
environment. The bundled script adds it to your existing
elf2x68k; the files it adds are recorded, and the uninstall
script removes exactly those:

```sh
git clone https://github.com/renatus-novus-x/elf2x68k-sx.git
cd elf2x68k-sx
./prepare_toolchain.sh ~/m68k-xelf
    # argument: your installed elf2x68k (the folder containing bin/)
export PATH=~/m68k-xelf/bin:$PATH
python3 -m pip install lhafile   # for the fetch scripts; only if missing
```

If you only use the Newlib route, no preparation is needed: your
elf2x68k is used as it is. See *Choosing a build route* for the
reasoning.

On macOS, where installing elf2x68k itself can be heavy, a
procedure using this repository's own release assets (a prebuilt
toolchain) is also kept; see *Build details and reproducibility*.

### 2. Build the skeleton

```sh
samples/fetch_sources.sh   # fetch the kit skeleton and headers (first time only)
./build.sh                 # produces skeleton-xc.x (7,816 bytes)
```

The skeleton is the smallest SX application that opens a standard
window, and the starting point for your own applications.

### 3. Run it on SX-WINDOW

You need SX-WINDOW ver3.1 to run it. SX-WINDOW ver3.1 is
[distributed free of charge by X68000 LIBRARY](http://www.retropc.net/x68000/software/sharp/sxwindow/)
(the image set `SXWIN311.LZH` to `SXWIN316.LZH`). Set the
downloaded images in your emulator, or write them to real
floppy disks, and start SX-WINDOW.

Copy the built `skeleton-xc.x` onto an SX-WINDOW disk and launch
it by double-clicking it in the filer. You can also run it
directly from the Human68k command line; in that case the SX
kernel starts automatically and the window opens (if the kernel
is not found, the program prints an error and exits).

## Writing your own application

- Start from `skeleton.c`. It contains the basic structure of an
  SX application — window creation, the event loop, and shutdown —
  so copying it and editing is the fastest way in.
- The SX calls (the functions for windows, drawing and so on) are
  declared in the headers under `include/`; the kit samples are
  the worked examples of how to call them.
- Which sample to read first, by what you want to do:

| Goal | Samples |
|---|---|
| Windows and events, the basics | eventwr |
| Drawing text and figures | textwr, figure |
| Buttons and other controls | buttun, radio, check, pcontrol |
| Dialogs and menus | dialog, mitem |
| File operations | fileop |
| Text input and editing | inpout, tedit |
| Displaying and editing images | gimage, spaint |

To build the kit samples, import them first (the sources are not
included in this repository; they are downloaded automatically
at import time):

```sh
samples/import_samples.sh              # fetch the kit and import the samples
samples/build_sample_xc.sh eventwr     # produces samples/eventwr/eventwr-xc.x
samples/build_all.sh                   # builds every imported sample at once
                                       # (XC library route; pass newlib for the Newlib route)
```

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

## Choosing a build route

This repository has three build routes: two using elf2x68k, and
the original environment. Pick by purpose.

- **XC library route (elf2x68k + XC libraries, default)** — use
  this route for deliverables. It links against the original XC
  C library, so behavior stays close to the original and the
  output is the smallest. Entry points: `./build.sh` and
  `samples/build_sample_xc.sh`.
- **Newlib route (elf2x68k + Newlib / libx68k)** — use this route
  for work inside the C library. It is the only route where
  libx68k or Newlib bugs can be fixed or their behavior changed.
  Entry points: `make` (`./build.sh newlib`) and
  `samples/build_sample.sh`.
- **Original XC route** — building with the original development
  environment (XC 2.1) on an X68000 or an emulator. Use this
  route to check ground truth (no scripts for it are included in
  this repository).

For all 34 kit samples and all five book samples, the Newlib
route and XC library route outputs were verified to display
identical screens.

## Build details and reproducibility

### What is included, and how it is made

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
  build time.
- **Resource creation** without the official resource linker: an SX
  application writes its own `.LB` file through the Resource Manager
  (`tools/resmake.c`, consumer example `tools/respic.c`).
- **All 34 samples from the official Workroom SX-68K development kit**
  build with this environment; every one was run-verified on an
  emulator (pix68k, SX-WINDOW ver3.1). The sample sources themselves
  are not shipped; the kit is downloaded automatically when you
  import them.

### How fetching and generation work

The skeleton, the headers and `SXLIB.L` are fetched from the kit
archives (`SXWORK1.LZH` / `SXWORK2.LZH`) publicly distributed by
X68000 LIBRARY and verified by SHA-256; they are not stored in
this repository. Fetching needs curl, patch, and python3 with the
lhafile module for the LZH extraction.

Generating the SX call wrappers (needed to build samples and
applications on the Newlib route; not needed on the XC-library
route):

```sh
samples/build_glue.sh   # fetches SXLIB.L and generates libsxglue.a
```

`samples/build_sample.sh` runs this step automatically when the
archive is missing.

The wrappers can also be generated in a readable single-file form
(`sxglue2.s`), where each wrapper's argument passing and call
number can be read with annotations, for study and auditing.
The generated file is not stored in this repository either. See
[docs/SXGLUE2.md](docs/SXGLUE2.md) for the background and scope.

```sh
samples/build_sxglue2.sh   # generates sxglue2.s and verifies it byte for byte
```

When importing the kit samples, if you already have an extracted
kit tree you can pass it as an argument instead. This project's
porting patches ship as diffs in `samples/patches/` and are
applied at import time (they fix latent bugs in the original
samples).

```sh
samples/build_sample.sh eventwr   # the Newlib route; produces samples/eventwr/eventwr.x
```

The Newlib-route skeleton is built with `./build.sh newlib` (the
top-level Makefile) and produces `skeleton.x` (16,200 bytes).

### Reproducibility

Both builds are reproducible: a clean checkout produces a
`skeleton-xc.x` with md5 `8fbd710c06bf14f1ce6e22c14c3eb7d6`
(verified identical in the Ubuntu, WSL, and macOS CI) and a
`skeleton.x` with md5 `2d8f0a74cd1d150361a24611f7ff662b`.
Those values were verified with elf2x68k's GCC 13.5.0; a different GCC
version generates different code and the md5 will not match (measured
with GCC 13.4.0 under WSL). The Homebrew build on macOS, although the
same GCC version, also produced a different md5 for `skeleton.x` due
to toolchain composition differences (the size matches).

Host-side builds are verified on Ubuntu 24.04 LTS, on
Ubuntu 24.04 under WSL2, and on macOS Sonoma (Intel Mac mini)
(the skeleton, all kit samples, and all five book samples from
the floppy disk bundled with the book *SX-WINDOW ver.3.1
Development Kit* build there), against upstream elf2x68k release
20261024. In CI, `ci/setup_toolchain.sh` prepares a
version-pinned toolchain (SHA-256 verified) and builds
everything. For macOS, where upstream provides no binary, that
script also keeps a procedure using this repository's own
release assets (a prebuilt toolchain, `toolchain-macos-20261024`).

### Coexisting with an existing elf2x68k installation, and uninstalling

This toolkit only adds parts to your elf2x68k.
`prepare_toolchain.sh` runs elf2x68k's own `install-xclib.sh`
in your existing installation to add the XC library
environment. That installer only adds files and overwrites
nothing from the stock distribution; the added files are
recorded in `.elf2x68k-sx-xclib-manifest` in the installation
folder. If the XC environment is already present, nothing is
changed. Unless the XC specs are passed explicitly, builds
still link against Newlib, byte-identical to before the
addition.

To uninstall, run `./uninstall_toolchain.sh ~/m68k-xelf`: only
the recorded files are removed, restoring the prior state.
Then delete the cloned repository (and any `PATH` line you
added to your shell startup file). The lhafile module fetched
for the scripts can be removed with
`python3 -m pip uninstall lhafile`.

## Known limitations (measured, see docs/)

- `system()` (with a command string) and the spawn family always fail
  in SX because the child process is never executed (the same is true
  in the original XC environment; they do not crash).
- On the Newlib route, `clock()` works because the SX startup
  code provides its own `times()` (elapsed time via IOCS _ONTIME;
  per-process CPU time cannot be measured, so this is an
  approximation. Stock libx68k leaves `times()` unimplemented, in
  which case `clock()` always returns -1). The XC library route
  uses the original XC implementation of `clock()`.
- Environment variables are the SX task environment (essentially `path`).
- The official debugger SDB.X starts if SXWIN.X is copied to
  SXWDB.X on the PATH, and works on elf2x68k-built binaries for
  function-name breakpoints, symbol-annotated disassembly, and
  instruction stepping. Source-line stepping and local-variable
  display are unavailable because elf2x68k output carries no C
  symbols or line-number information (see `docs/DEBUG-NOTES.md`,
  in Japanese).
- The alarm-clock sample's music3 linkage is fully implemented (all
  13 functions drive the resident OPMDRV3.X through IOCS $F0). Sound
  output is recording-verified from the Human68k command line, and
  the actual alarm sounding inside the SX context is also verified
  (see `docs/MUSIC-NOTES.md`).

## Documentation

Detailed research notes (in Japanese) live in `docs/`:

- [SCRIPTS.md](docs/SCRIPTS.md) — every command the build scripts run, and the checks they add (in Japanese)
- [SXSTART-NOTES.md](docs/SXSTART-NOTES.md) — startup code design and the measured task-adoption model
- [SXCALL-NOTES.md](docs/SXCALL-NOTES.md) — SX calling conventions and the SXLIB.L extraction
- [RESOURCE-NOTES.md](docs/RESOURCE-NOTES.md) — the `.LB` resource file format and creation procedure
- [CLIB-NOTES.md](docs/CLIB-NOTES.md) — C library behaviour in the SX task context
- [DEBUG-NOTES.md](docs/DEBUG-NOTES.md) — debugger options (official SDB.X, ix68k MCP, gdbserver-x68k)
- [SCD-NOTES.md](docs/SCD-NOTES.md) — the SCD debug-info format and a DWARF conversion prototype (in Japanese)
- [BOOK-NOTES.md](docs/BOOK-NOTES.md) — the published SX-WINDOW books used as references
- [CMAG-SAMPLES.md](docs/CMAG-SAMPLES.md) — building and running the C MAGAZINE serial samples, with screenshots (in Japanese)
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

## Acknowledgements

In developing this project, I used Muse, Meta's personal AI agent, within its free plan for support with builds, emulator verification, and documentation. My thanks to it here.

If you are interested in a personal agent, you can try Muse here: https://muse.ai/join (enter the code **RARMB6** in Settings within 48 hours of joining, and both you and I receive bonus tokens)
