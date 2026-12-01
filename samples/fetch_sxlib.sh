#!/bin/bash
# Fetch SXLIB.L (and __MAINR.O) of the Workroom SX-68K development
# kit from the public X68000 LIBRARY archive, verifying SHA-256
# checksums at both the archive and the file level.
#
# The kit was released free of charge by the rights holders through
# the Sharp Products Users Forum programme (see docs/SX-LICENSE.txt);
# X68000 LIBRARY redistributes it under that licence. Nothing from
# the kit is stored in this repository: the files land in .sxkit/,
# which is covered by .gitignore.
#
# Requirements: curl, sha256sum (or shasum, on macOS), python3 with
# the lhafile module (pip install lhafile) for the LZH extraction.
set -e
cd "$(dirname "$0")/.."
# macOS does not ship sha256sum; fall back to shasum there (the
# same pattern as ci/setup_toolchain.sh).
SHA256SUM=sha256sum
command -v sha256sum >/dev/null 2>&1 || SHA256SUM="shasum -a 256"
KIT=.sxkit
URL=http://retropc.net/x68000/software/sharp/workroom_sx68k/SXWORK1.LZH
ARCHIVE_SHA256=db872cb5addaefe66d1e9dac695aed0ab26001e36d3a04ba8b566a2e4303069d
SXLIB_SHA256=529729624da331a871e88c637c0131ea3705474ca333385518808c73fc89129b
MAINR_SHA256=97209d4e32208f077af44c2000517ee159f8f685851c6d2a876fe95ed933b70a

if [ -f $KIT/LIB/SXLIB.L ] && \
   echo "$SXLIB_SHA256  $KIT/LIB/SXLIB.L" | $SHA256SUM -c - >/dev/null 2>&1; then
  echo "SXLIB.L already fetched and verified ($KIT/LIB/SXLIB.L)"
  exit 0
fi

mkdir -p $KIT/LIB
if [ ! -f $KIT/SXWORK1.LZH ]; then
  echo "Downloading $URL"
  curl -fL -o $KIT/SXWORK1.LZH "$URL"
fi
echo "$ARCHIVE_SHA256  $KIT/SXWORK1.LZH" | $SHA256SUM -c -

${PYTHON:-python3} - "$KIT" <<'EOF'
import sys
try:
    import lhafile
except ImportError:
    sys.exit('lhafile is required to extract the LZH archive '
             '(pip install lhafile)')
kit = sys.argv[1]
lf = lhafile.LhaFile(kit + '/SXWORK1.LZH')
for name in lf.namelist():
    base = name.replace('\\', '/').rstrip('/').split('/')[-1]
    if base in ('SXLIB.L', '__MAINR.O'):
        with open(kit + '/LIB/' + base, 'wb') as f:
            f.write(lf.read(name))
        print('extracted LIB/' + base)
EOF

echo "$SXLIB_SHA256  $KIT/LIB/SXLIB.L" | $SHA256SUM -c -
echo "$MAINR_SHA256  $KIT/LIB/__MAINR.O" | $SHA256SUM -c -
echo "SXLIB.L ready: $KIT/LIB/SXLIB.L"
