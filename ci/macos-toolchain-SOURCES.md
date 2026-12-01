# macOS CI toolchain (elf2x68k 20261024)

This release is **not** a release of elf2x68k-sx itself. It holds
prebuilt macOS builds of the
[elf2x68k](https://github.com/yunkya2/elf2x68k) cross toolchain,
for Apple Silicon (arm64) and for Intel (x86_64), built from source
with the same procedure: the arm64 build on a GitHub Actions macOS
runner by `.github/workflows/toolchain-macos.yml` in this
repository, the x86_64 build on an Intel Mac mini (macOS Sonoma
14.8.7) on 2026-12-02. They exist so that the macOS CI of this
repository can install the toolchain in minutes instead of building
it from source on every run, and so that the same prebuilt
toolchain can be installed directly on either kind of Mac. The
official elf2x68k releases ship Linux and MINGW64 binaries only; for
interactive use on macOS, the upstream Homebrew tap
(`brew install yunkya2/tap/elf2x68k`) remains the supported route.

## What was built

- elf2x68k version **20261024**, commit
  `91f902a17b1c85b0a439dcd533bb530916bb548e`
  (https://github.com/yunkya2/elf2x68k/tree/20261024), built with its
  own build scripts (`make all`) into the prefix `$HOME/m68k-xelf`
  on the build machine. Each tarball contains the resulting
  `m68k-xelf` tree, mirroring the layout of the upstream release
  tarballs; the two archives differ only in the host architecture
  of the binaries inside.
- This archive contains **no XC libraries and no SX-WINDOW kit
  material**. The XC environment is prepared at CI time by the
  toolchain's own `install-xclib.sh`, exactly as with the upstream
  Linux tarball.

## Components and licenses

The toolchain components keep the licenses of their upstream
distributions; the elf2x68k build scripts are Apache License 2.0 and
its `src/` files are BSD-licensed (see the elf2x68k README). The
complete corresponding source of the binaries in this archive is the
elf2x68k repository at the commit above (which carries all patches
and build scripts) together with these unmodified upstream tarballs:

| Component | Version | License | Source |
| --- | --- | --- | --- |
| binutils | 2.46.0 | GNU GPL v3 | https://ftp.gnu.org/gnu/binutils/binutils-2.46.0.tar.xz |
| GCC | 13.5.0 | GNU GPL v3 (target runtime libraries: GCC Runtime Library Exception) | https://gcc.gnu.org/pub/gcc/releases/gcc-13.5.0/gcc-13.5.0.tar.xz |
| newlib | 4.6.0.20260123 | Permissive licenses; see `COPYING.NEWLIB` in the source | https://sourceware.org/pub/newlib/newlib-4.6.0.20260123.tar.gz |
| GDB | 17.2 | GNU GPL v3 | https://ftp.gnu.org/gnu/gdb/gdb-17.2.tar.xz |

GCC's prerequisite libraries (GMP, MPFR, MPC, ISL) were fetched by
GCC's own `contrib/download_prerequisites` script and built in-tree,
as in any standard elf2x68k source build.
