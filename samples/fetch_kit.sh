#!/bin/bash
# usage: samples/fetch_kit.sh [dest-dir]
# Download the Workroom SX-68K development kit archives
# (SXWORK1.LZH, SXWORK2.LZH, SXWORK3.LZH) from the public X68000
# LIBRARY archive, verify their SHA-256 checksums, and extract them
# into <dest-dir>/work1, <dest-dir>/work2 and <dest-dir>/work3 --
# the extracted-kit tree that samples/import_samples.sh takes as
# its argument. The default <dest-dir> is .sxkit/kit in the
# repository root (covered by .gitignore, never committed).
#
# The kit was released free of charge by the rights holders through
# the Sharp Products Users Forum programme (see docs/SX-LICENSE.txt);
# X68000 LIBRARY redistributes it under that licence.
#
# File names inside the archives are CP932 bytes; they are written
# to disk as-is (the import script locates samples by their .C file
# sets and decodes names itself), mirroring a locally extracted kit.
# On macOS, whose filesystem requires UTF-8 file names, the names
# are decoded from CP932 to UTF-8 instead; the import script does
# not depend on how the Japanese names were decoded.
#
# Requirements: curl, sha256sum (or shasum, on macOS), python3 with
# the lhafile module.
set -e
# macOS does not ship sha256sum; fall back to shasum there (the
# same pattern as ci/setup_toolchain.sh).
SHA256SUM=sha256sum
command -v sha256sum >/dev/null 2>&1 || SHA256SUM="shasum -a 256"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname -- "$SCRIPT_DIR")
DEST=${1:-$REPO_ROOT/.sxkit/kit}
NAME_MODE=raw
[ "$(uname -s)" = "Darwin" ] && NAME_MODE=utf8
BASE=http://retropc.net/x68000/software/sharp/workroom_sx68k
mkdir -p "$DEST/.archives"
for n in 1 2 3; do
  case $n in
    1) SHA256=db872cb5addaefe66d1e9dac695aed0ab26001e36d3a04ba8b566a2e4303069d ;;
    2) SHA256=f28311494e1048d53d3443fcf02454249fbeeffd7e24e831d9ea0f659258d21c ;;
    3) SHA256=0ee47b68be6d4ac9339db73f59b720bf4fef661e3ad8042bc927d82ac79a0d2c ;;
  esac
  ARC=$DEST/.archives/SXWORK$n.LZH
  if [ ! -f "$ARC" ]; then
    echo "Downloading $BASE/SXWORK$n.LZH"
    curl -fL -o "$ARC" "$BASE/SXWORK$n.LZH"
  fi
  echo "$SHA256  $ARC" | $SHA256SUM -c -
  mkdir -p "$DEST/work$n"
  ${PYTHON:-python3} - "$DEST" "$ARC" "work$n" "$NAME_MODE" <<'EOF'
import os
import sys

try:
    import lhafile
except ImportError:
    sys.exit('lhafile is required to extract the LZH archives '
             '(pip install lhafile)')
utf8 = len(sys.argv) > 4 and sys.argv[4] == 'utf8'
if utf8:
    dest, sub = sys.argv[1], sys.argv[3]
else:
    dest, sub = os.fsencode(sys.argv[1]), os.fsencode(sys.argv[3])
arc = sys.argv[2]
lf = lhafile.LhaFile(arc)
for name in lf.namelist():
    # lhafile decodes the CP932 name bytes as latin-1; encoding back
    # recovers the original bytes. In raw mode they are used as the
    # on-disk name unchanged; in utf8 mode (macOS) they are decoded
    # from CP932 to a str, which the filesystem accepts.
    raw = name.encode('latin-1')
    if utf8:
        # Decode before splitting: a CP932 trail byte can be 0x5C
        # ('\'), so splitting the raw bytes first would corrupt
        # characters such as the one ending the figure sample's
        # directory name.
        parts = [p for p in raw.decode('cp932').replace('\\', '/')
                 .split('/') if p and p not in ('.', '..')]
    else:
        parts = [p for p in raw.replace(b'\\', b'/').split(b'/')
                 if p and p not in (b'.', b'..')]
    if not parts:
        continue
    out = os.path.join(dest, sub, *parts)
    if raw.endswith(b'/'):
        os.makedirs(out, exist_ok=True)
        continue
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'wb') as f:
        f.write(lf.read(name))
print('extracted %s -> %s' % (arc, os.path.join(sys.argv[1], sys.argv[3])))
EOF
done
echo "kit tree ready: $DEST (work1, work2, work3)"
