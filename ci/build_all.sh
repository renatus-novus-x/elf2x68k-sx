#!/bin/bash
# usage: ci/build_all.sh <work-dir>
# Full build check used by CI: build the skeleton and every
# Workroom kit sample in both elf2x68k environments.
#   Newlib environment: Makefile (skeleton.x) + samples/build_sample.sh
#   XC environment:     samples/build_skeleton_xc.sh (skeleton-xc.x)
#                       + samples/build_sample_xc.sh
# Toolchains and the extracted kit tree are prepared under
# <work-dir> by ci/setup_toolchain.sh and ci/fetch_kit.sh. Every
# target is attempted even if an earlier one fails; the script
# exits non-zero and lists the failures at the end.
#
# Requirements: curl, wget, tar, bzip2, patch, sha256sum, python3
# with the lhafile module (an automatic pip install is attempted).
set -u
WORK=$1
[ -n "$WORK" ] || { echo "usage: $0 <work-dir>" >&2; exit 2; }
cd "$(dirname "$0")/.."
REPO=$PWD
mkdir -p "$WORK"

# The sample keys of samples/import_samples.sh (33 samples; the
# skeleton is the 34th build target).
KEYS="adjust alarm attrib bomb buttun cash chart check comm cprint
dialog drag edialog eventwr figure fileop gimage inpout mitem paint
pcontrol radio scroll sdraw sedit seditf slide spaint subwin tedit
textwr tmenu wdialog"

PASS=0
FAILED=""
step() { # step <label> <artifact-or--> <cmd...>
  local label=$1 artifact=$2
  shift 2
  echo "=== $label"
  if "$@" >"$WORK/last-step.log" 2>&1 && { [ "$artifact" = "-" ] || [ -f "$artifact" ]; }; then
    echo "PASS $label"
    PASS=$((PASS + 1))
  else
    echo "FAIL $label (log follows)"
    cat "$WORK/last-step.log"
    FAILED="$FAILED $label"
  fi
}

# python3 + lhafile is needed by the fetch/import scripts.
if ! python3 -c 'import lhafile' 2>/dev/null; then
  python3 -m pip install --break-system-packages lhafile 2>/dev/null \
    || python3 -m pip install lhafile 2>/dev/null \
    || python3 -m pip install --user lhafile 2>/dev/null || true
fi
if ! python3 -c 'import lhafile' 2>/dev/null; then
  echo "error: python3 module 'lhafile' is not available" >&2
  exit 1
fi

ci/setup_toolchain.sh "$WORK" || { echo "toolchain setup failed" >&2; exit 1; }
KIT_TREE=$WORK/kit-tree
ci/fetch_kit.sh "$KIT_TREE" || { echo "kit fetch failed" >&2; exit 1; }

echo "######## Newlib environment"
export PATH=$WORK/m68k-xelf/bin:$PATH
step "fetch kit sources" - samples/fetch_sources.sh
step "generate libsxglue.a" libsxglue.a samples/build_glue.sh
make clean >/dev/null 2>&1 || true
step "skeleton (newlib)" skeleton.x make
step "import samples" - samples/import_samples.sh "$KIT_TREE"
for k in $KEYS; do
  step "sample $k (newlib)" "samples/$k/$k.x" samples/build_sample.sh "$k"
done

echo "######## XC environment"
export PATH=$WORK/m68k-xelf-xc/bin:$PATH
step "skeleton (xc)" skeleton-xc.x samples/build_skeleton_xc.sh
for k in $KEYS; do
  step "sample $k (xc)" "samples/$k/$k-xc.x" samples/build_sample_xc.sh "$k"
done

echo "######## summary"
echo "passed: $PASS"
if [ -n "$FAILED" ]; then
  echo "failed:$FAILED"
  exit 1
fi
echo "all builds passed"
