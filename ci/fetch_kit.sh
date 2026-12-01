#!/bin/bash
# usage: ci/fetch_kit.sh <dest-dir>
# CI entry point: the implementation lives in samples/fetch_kit.sh
# (download the Workroom SX-68K kit archives from X68000 LIBRARY,
# verify SHA-256, extract the kit tree). Kept as a separate path so
# the workflows' step layout does not change.
set -e
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec "$SCRIPT_DIR/../samples/fetch_kit.sh" "$1"
