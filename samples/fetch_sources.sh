#!/bin/bash
# Fetch the Workroom SX-68K development kit's skeleton sources and
# C headers from the public X68000 LIBRARY archive, verifying SHA-256
# checksums at the archive, original-file and placed-file levels.
#
# The kit was released free of charge by the rights holders through
# the Sharp Products Users Forum programme (see docs/SX-LICENSE.txt);
# X68000 LIBRARY redistributes it under that licence. Nothing from
# the kit is stored in this repository: the archives are cached in
# .sxkit/ and the converted files land in skeleton.c, skeleton.h and
# include/, all covered by .gitignore.
#
# Conversions applied to the kit originals (the same ones this
# project has always used): file names are lowercased and a single
# trailing ^Z (0x1A) byte is removed. skeleton.c additionally gets
# this project's one-line change from samples/patches/skeleton.patch
# (_sxkernelcomm is placed in the .data.sxkernel section).
#
# If the placed files are already present and intact, this script
# does nothing. If they are present but differ from the kit-derived
# files (e.g. you edited skeleton.c), it refuses to overwrite them;
# remove the files and re-run to regenerate.
#
# Requirements: curl, sha256sum (or shasum, on macOS), patch,
# python3 with the lhafile module (pip install lhafile) for the
# LZH extraction.
set -e
cd "$(dirname "$0")/.."
# macOS does not ship sha256sum; fall back to shasum there (the
# same pattern as ci/setup_toolchain.sh).
SHA256SUM=sha256sum
command -v sha256sum >/dev/null 2>&1 || SHA256SUM="shasum -a 256"
KIT=.sxkit
BASE=http://retropc.net/x68000/software/sharp/workroom_sx68k
WORK1_SHA256=db872cb5addaefe66d1e9dac695aed0ab26001e36d3a04ba8b566a2e4303069d
WORK2_SHA256=f28311494e1048d53d3443fcf02454249fbeeffd7e24e831d9ea0f659258d21c

# SHA-256 of the files as placed (after conversion and, for
# skeleton.c, the patch). Used for the already-fetched check and
# for verifying a fresh placement.
placed_sha256() {
  cat <<'EOF'
9c8a1e15d06bdee15105cc36052252c58c115f2d98aa500d2a000937c8492e87  skeleton.c
2f549dfc530e6d780134388f0145ad155c8434fc467e221aeebf0b80fd5d4632  skeleton.h
a5d640697e978683abd48518d94ad322aef324120274dddbeee7ff920a17e58c  include/console.h
cdd25fb85c0647fbc1eb9c768c5631e0eb688f933825f8e86525d43ce34b7f69  include/control.h
264a06fee8e2e9965ae85435167d16ae47209c931259119f2908f5ca61be4ef1  include/dialog.h
5e3508b5b0cea87045b9eabdfaf1dc6c1a80d435d1b78eb683cc7a4ffbbb0674  include/event.h
d36e3cd86c9ad20dc61a2072625ea9ba4bdb30709f0a5de9d11050804904afbc  include/menu.h
e846d28d98e82304b2af23f956d7b0b822c06474e02b5998a00d6492933f727d  include/print.h
324382209b1d90a6acbaa0fae287159802a4fc617a3fe7abfd1c57345a023d0a  include/resource.h
eb306fd75b2f3f05781213a8705eee6a0048caa39b9d1aacbe089e5bb6113c92  include/sxcall.h
39681e49fde201c24112c3f85219fe613fd70cb763e3322672aaee410b2fb8ce  include/sxdef2.h
c84376acb52655462d72beb5da1145e72477b4d26d2843b5fd6a8cb5158e1e2e  include/sxgraph.h
9a0093ea7c11ab5378a7cdcbbf0174c0cde46d8e28d1cbf4794abe4071008413  include/sxmemory.h
341f9b10e3cfe9fe7f0991d3d069ffb60a9b13df56cd4421fc7f6a0a67aad348  include/task.h
37844c3b6d0d2357fed40d0682dbccffbf1456a8142695426f7faba1a54df873  include/text.h
5d62db4f554e688963cd202e0c1ea746a726833ecfe59a399f0f88ad603fc322  include/window.h
EOF
}

if placed_sha256 | $SHA256SUM -c - >/dev/null 2>&1; then
  echo "kit sources already fetched and verified (skeleton.c, skeleton.h, include/)"
  exit 0
fi
# Refuse to overwrite files that are present but not the fetched ones.
existing=$(placed_sha256 | while read -r _ f; do
  if [ -e "$f" ]; then echo "$f"; fi
done)
if [ -n "$existing" ]; then
  echo "error: the following files exist but do not match the fetched" >&2
  echo "kit files; refusing to overwrite them:" >&2
  echo "$existing" | sed 's/^/  /' >&2
  echo "Remove them and re-run this script to regenerate." >&2
  exit 1
fi

mkdir -p $KIT include
if [ ! -f $KIT/SXWORK1.LZH ]; then
  echo "Downloading $BASE/SXWORK1.LZH"
  curl -fL -o $KIT/SXWORK1.LZH "$BASE/SXWORK1.LZH"
fi
echo "$WORK1_SHA256  $KIT/SXWORK1.LZH" | $SHA256SUM -c -
if [ ! -f $KIT/SXWORK2.LZH ]; then
  echo "Downloading $BASE/SXWORK2.LZH"
  curl -fL -o $KIT/SXWORK2.LZH "$BASE/SXWORK2.LZH"
fi
echo "$WORK2_SHA256  $KIT/SXWORK2.LZH" | $SHA256SUM -c -

${PYTHON:-python3} - "$KIT" <<'EOF'
import hashlib
import sys

try:
    import lhafile
except ImportError:
    sys.exit('lhafile is required to extract the LZH archives '
             '(pip install lhafile)')
kit = sys.argv[1]

# SHA-256 of the kit original files, as stored in the archives.
ORIGINALS = {
    'CONSOLE.H': '6ae445a8dd1fad2a34421cdabe7e2e957c786e7945c4f361ca9d0858e41210fa',
    'CONTROL.H': '6c081a9446ec79c641296a3dbcd1369b160b33bbe0f3118eca02da1ea20f18f0',
    'DIALOG.H': 'd38043db1c4ce4413c6416c84369f8140b64b82e4ea51368427226af3835e2ba',
    'EVENT.H': '329000baca95995f901ab873a7337f6ddf0660771ed220c9effddefbb5ce6ddd',
    'MENU.H': '36d7e468c6aed5c6f32e4ec963ce1f576c12e29a4df4663e19179d28fccb2ffa',
    'PRINT.H': '8a1c98e63d3ff8cfdceed9d6e5994c7e2bea56c0f1e74515477a0489e4ad8c06',
    'RESOURCE.H': '7cddf0f1e8bdc29eaf37876c9becc6877617108268c0f08c01b3b74a61f4aa78',
    'SXCALL.H': '603987055151cf14c2fc0af3bd27831e263accc8bcd2fd621b03f4b30fafcd65',
    'SXDEF2.H': 'c1707cc9dfeb7ef5f14bff70996c63e84b60318948b3485e35a6a8f3695d9227',
    'SXGRAPH.H': '0ea73f1c66d666dfd0e4d5bbc139962194f315d9d7afab083f299b4f113006d9',
    'SXMEMORY.H': '28526aa9f1ceafb3ffeeeb1add0734042ca0e8ed848eec5c949b290d5a7e6a3d',
    'TASK.H': 'a6e9fc7b906b3c9c7e7a1259c077bc07b836d21907163a6b8315575a73249e00',
    'TEXT.H': 'b7dc863ac233ccf79b8b8a5f479955e628f823d3e3fa9209e77bb60eb6f40d6f',
    'WINDOW.H': '98dbdd1cdd0ded9b94ee335057eaf5fa272e5ec11c01ba73addaf33c3927fdf2',
    'SKELETON.C': 'c5d2483b05b6b8497e9cfb46a804af94e154baee7d00977e80659dd72ae49210',
    'SKELETON.H': '1cf870e224072cd70b3d8d7a251b4b0649d21bbfc683c90c22359fe2a08ed3b0',
}
HEADERS = [n for n in ORIGINALS if n not in ('SKELETON.C', 'SKELETON.H')]


def base(name):
    return name.replace('\\', '/').rstrip('/').split('/')[-1]


def convert(data):
    # Remove a single trailing ^Z (0x1A) byte, as the kit files are
    # CP/M-style terminated and GCC does not accept the ^Z.
    return data[:-1] if data.endswith(b'\x1a') else data


def extract(lf, wanted, dest):
    found = {}
    for name in lf.namelist():
        b = base(name)
        if b in wanted:
            data = lf.read(name)
            digest = hashlib.sha256(data).hexdigest()
            if digest != ORIGINALS[b]:
                sys.exit('%s: SHA-256 mismatch (got %s)' % (b, digest))
            found[b] = data
    missing = [b for b in wanted if b not in found]
    if missing:
        sys.exit('not found in archive: %s' % ', '.join(missing))
    for b, data in found.items():
        with open(dest(b), 'wb') as f:
            f.write(convert(data))
        print('placed ' + dest(b))


lf1 = lhafile.LhaFile(kit + '/SXWORK1.LZH')
extract(lf1, HEADERS, lambda b: 'include/' + b.lower())
lf2 = lhafile.LhaFile(kit + '/SXWORK2.LZH')
extract(lf2, ['SKELETON.C', 'SKELETON.H'], lambda b: b.lower())
EOF

patch --batch -p1 < samples/patches/skeleton.patch
placed_sha256 | $SHA256SUM -c -
echo "kit sources ready: skeleton.c, skeleton.h, include/ (14 headers)"
