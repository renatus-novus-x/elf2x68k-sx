#!/bin/bash
# Generate sxglue2.s (the single-file, readable form of the SX call
# wrappers) from SXLIB.L, and byte-verify every generated function
# against the original with samples/verify.py. Fetches SXLIB.L first
# if it is not present (samples/fetch_sxlib.sh).
#
# The generated file is a build product, not a repository file: it is
# covered by .gitignore and can be regenerated at any time. See
# docs/SXGLUE2.md for what sxglue2.s is for, and how it came to be.
set -e
cd "$(dirname "$0")/.."
[ -f .sxkit/LIB/SXLIB.L ] || samples/fetch_sxlib.sh
${PYTHON:-python3} samples/gen_glue.py
${PYTHON:-python3} samples/verify.py
ls -l sxglue2.s
