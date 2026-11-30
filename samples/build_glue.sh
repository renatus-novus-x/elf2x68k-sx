#!/bin/bash
# Generate libsxglue.a (628 SX call wrappers, byte-verified against
# the originals by the generator itself) from SXLIB.L. Fetches
# SXLIB.L first if it is not present (samples/fetch_sxlib.sh).
#
# The generated archive is a build product, not a repository file:
# it is covered by .gitignore and can be regenerated at any time.
set -e
cd "$(dirname "$0")/.."
[ -f .sxkit/LIB/SXLIB.L ] || samples/fetch_sxlib.sh
${PYTHON:-python3} samples/gen_archive.py
ls -l libsxglue.a
