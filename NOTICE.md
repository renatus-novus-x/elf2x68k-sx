# NOTICE — file provenance

This repository contains a mixture of files derived from the
**Workroom SX-68K / SX-WINDOW development kit** (Sharp X68000) and files
written for this project. The kit is distributed under the licence in
`docs/SX-LICENSE.txt`, which permits analysis and modification provided
that derived works are distributed free of charge, with source code
together with object code, with the licence document attached, and with
the original copyright notices retained. The kit's binaries themselves
(such as `SXLIB.L` and `__MAINR.O`) are **not** included in this
repository.

## Files derived from the development kit

- `skeleton.c`, `skeleton.h` and `include/*.h` are **not** shipped
  in this repository. They are fetched from the kit archives by
  `samples/fetch_sources.sh`, which downloads `SXWORK1.LZH` (the
  C headers: WINDOW.H, EVENT.H, TASK.H, TEXT.H, CONTROL.H, DIALOG.H,
  MENU.H, SXCALL.H, SXDEF2.H and siblings, from its `INCLUDE/`
  folder) and `SXWORK2.LZH` (the standard-window skeleton
  SKELETON.C / SKELETON.H) from the public X68000 LIBRARY archive
  (http://retropc.net/x68000/software/sharp/workroom_sx68k/) and
  verifies SHA-256 checksums pinned in the script at the archive,
  original-file and placed-file levels. The conversions applied are
  the ones this project has always used: file names are lowercased
  and the trailing ^Z (0x1A) byte is removed so that GCC accepts
  the files. `skeleton.c` additionally receives this project's
  one-line change (`_sxkernelcomm` is placed in `.data.sxkernel`),
  kept as a unified diff in `samples/patches/skeleton.patch` and
  applied by the fetch script. The fetched files land in
  `skeleton.c`, `skeleton.h` and `include/` and are covered by
  `.gitignore`.
- The kit's sample programs are **not** shipped in this repository.
  `samples/import_samples.sh` copies them, together with their
  run-time data files (each sample's `.LB` resource file, the alarm
  clock's `.PCM`, the cash book / chart `.DAT`, the text editor's
  `.CNF`), out of a kit tree that you obtained yourself, into
  `samples/<key>/` (covered by `.gitignore`). What this repository
  ships for the samples is only:
  - `samples/patches/` — this project's changes as unified diffs
    against the kit's original sources. The sample patches below
    are applied by the import script and fix latent bugs that the
    original XC compiler happened not to trigger (`skeleton.patch`
    is the skeleton change described above, applied by the fetch
    script):
    - `cash.patch` (`src/csfile.c`), `chart.patch` (`src/chfile.c`) —
      `aligned(4)` on the TSFiles output buffer.
    - `tedit.patch` (`src/tefile.c`) — an explanatory comment only;
      the B_MEMSTR copy of the default control-key table runs
      through the genuine IOCS call provided by the compat header
      (see docs/SXCALL-NOTES.md §11).
    - `bomb.patch` (`src/bmmain.c`) — initialisation of fields that
      the original code read uninitialised.

## Files generated from the kit by analysis

- `libsxglue.a` and `samples/glue_parts/*.s` — SX call wrappers produced
  by mechanically extracting the wrapper code of the kit's `SXLIB.L`
  (container format and extraction method: docs/SXCALL-NOTES.md §10;
  generators: `samples/sxlib.py`, `samples/gen_glue.py`,
  `samples/gen_archive.py`). Every generated wrapper was assembled and
  byte-compared against the original. **These files are not shipped in
  this repository.** They are generated at build time:
  `samples/fetch_sxlib.sh` downloads the kit's application disk
  (`SXWORK1.LZH`) from the public X68000 LIBRARY archive
  (http://retropc.net/x68000/software/sharp/workroom_sx68k/),
  verifies its SHA-256 checksum (pinned in the script), and extracts
  `SXLIB.L` into `.sxkit/`; `samples/build_glue.sh` then runs the
  generators. The downloaded kit files and everything generated from
  them are covered by `.gitignore`.

## Files original to this project

- `sxstart.s`, `sxinit.c`, `sxglue.s` (23 hand-written wrappers),
  `sxabort.c`, `Makefile`, `fixsize.py`, `x68k-sx.ld`
- `tools/` (resource tools and C-library/debug test programs),
  `tests/` (startup verification programs)
- `samples/compat/` (XC compatibility shims; the music3 functions in
  `sxcompat.c` are real implementations that drive the resident
  OPMDRV3.X through IOCS $F0, replicating the XC library wrappers as
  measured from the original binaries — see `docs/MUSIC-NOTES.md`),
  `samples/build_sample.sh`, `samples/import_samples.sh`,
  `samples/fetch_sources.sh` (kit skeleton/header fetching),
  `samples/*.py` (SXLIB extraction/generation/verification,
  disk-image and resource tools)
- `docs/*.md` (research notes), this file and the READMEs

## Copyright

Copyright in the original SX-WINDOW software and the development kit
belongs to their respective holders — Sharp Corporation, Hudson Soft,
Keisoku Giken, Access and INC — as stated in `docs/SX-LICENSE.txt`.
No copyright notice has been removed from any derived file.
