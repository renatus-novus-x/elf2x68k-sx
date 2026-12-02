#!/bin/bash
# usage: build_all.sh [xc|newlib]
# Build every imported kit sample in one go.
#   xc     (default) samples/build_sample_xc.sh -> samples/<key>/<key>-xc.x
#   newlib           samples/build_sample.sh    -> samples/<key>/<key>.x
#
# The kit sources must have been fetched and the samples imported:
#   samples/fetch_sources.sh
#   samples/import_samples.sh <extracted-kit-dir>
# Samples that fail are listed at the end, and the exit status is
# non-zero if any sample failed.
set -u
ROUTE=${1:-xc}
case "$ROUTE" in
  xc)     BUILD=samples/build_sample_xc.sh ;;
  newlib) BUILD=samples/build_sample.sh ;;
  *) echo "usage: $0 [xc|newlib]" >&2; exit 2 ;;
esac
cd "$(dirname "$0")/.."
[ -f skeleton.c ] && [ -f include/window.h ] || {
  echo "error: the kit sources (skeleton.c, include/) have not been fetched;" >&2
  echo "run samples/fetch_sources.sh first" >&2
  exit 1
}
KEYS=""
for d in samples/*/src; do
  [ -d "$d" ] || continue
  KEYS="$KEYS $(basename "$(dirname "$d")")"
done
[ -n "$KEYS" ] || {
  echo "error: no samples have been imported;" >&2
  echo "run samples/import_samples.sh <extracted-kit-dir> first" >&2
  exit 1
}
ok=0
nfail=0
failed=""
for k in $KEYS; do
  echo "=== $k ($ROUTE) ==="
  if "$BUILD" "$k"; then
    ok=$((ok + 1))
  else
    nfail=$((nfail + 1))
    failed="$failed $k"
  fi
done
echo
echo "build_all: $ok built, $nfail failed (route: $ROUTE)"
if [ "$nfail" -gt 0 ]; then
  echo "failed:$failed"
  exit 1
fi
