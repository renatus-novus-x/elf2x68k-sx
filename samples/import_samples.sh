#!/bin/sh
# import_samples.sh -- populate samples/ from your own copy of the
# Workroom SX-68K development kit.
#
# The kit's sample sources are NOT shipped in this repository. This
# script copies them out of a kit tree, applies the small porting
# patches kept in samples/patches/, and places the run-time data
# files. Afterwards each sample builds as usual:
#
#   samples/import_samples.sh
#   samples/build_sample.sh eventwr
#
# With no argument, the kit archives are downloaded from X68000
# LIBRARY and extracted into .sxkit/kit first (see
# samples/fetch_kit.sh; the archives are verified by SHA-256).
# With an argument, that path is used as the kit tree instead:
#
#   samples/import_samples.sh /path/to/extracted-kit
#
# <kit-dir> is the root of the extracted Workroom SX-68K distribution
# (the tree that contains the work2/ and work3/ folders) as published
# by X68000 LIBRARY:
#   http://www.retropc.net/x68000/software/sharp/workroom_sx68k/
#
# Sample directories are located by the set of .C files they contain,
# so the script does not depend on how the Japanese directory names
# were decoded when you extracted the archives.
#
# Files written (all covered by .gitignore, never committed):
#   samples/<key>/src/*.c, *.h   sources, lowercased, trailing ^Z cut
#   samples/<key>/res.lb         the sample's .LB resource file
#   samples/<key>/res.pcm        the sample's .PCM file (alarm only)
#   samples/<key>/*.DAT, *.CNF   run-time data under its original name
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname -- "$SCRIPT_DIR")
if [ $# -gt 1 ]; then
    echo "usage: $0 [<extracted-kit-dir>]" >&2
    exit 2
fi
if [ $# -eq 1 ]; then
    KIT_DIR=$1
else
    KIT_DIR=$REPO_ROOT/.sxkit/kit
    if [ ! -d "$KIT_DIR/work2" ] || [ ! -d "$KIT_DIR/work3" ]; then
        "$SCRIPT_DIR/fetch_kit.sh" "$KIT_DIR"
    fi
fi
exec python3 - "$REPO_ROOT" "$KIT_DIR" <<'PYEOF'
import os, subprocess, sys

repo_root, kit_root = sys.argv[1], sys.argv[2]
if not os.path.isdir(kit_root):
    sys.exit(f'kit dir not found: {kit_root}')

# key -> (C sources, headers) as shipped in the kit. A kit sample
# directory is identified by its exact set of .C files.
SAMPLES = {
    'eventwr':  (['EVENTWR.C'], ['EVENTWR.H']),
    'scroll':   (['SCMAIN.C', 'SCROLL.C'], ['SCROLL.H']),
    'comm':     (['COMM.C'], ['COMM.H']),
    'dialog':   (['DIMAIN.C', 'DITEM.C'], ['DITEM.H']),
    'drag':     (['DRAG.C'], ['DRAG.H']),
    'fileop':   (['FILE.C', 'FLDITEM.C', 'FLMAIN.C'], ['FILE.H']),
    'mitem':    (['MITEM.C'], ['MITEM.H']),
    'radio':    (['RADIO.C'], ['RADIO.H']),
    'figure':   (['FIGURE.C'], ['FIGURE.H']),
    'adjust':   (['ADJUST.C'], ['ADJUST.H']),
    'wdialog':  (['WDIALOG.C'], ['WDIALOG.H']),
    'pcontrol': (['PCONTROL.C'], ['PCONTROL.H']),
    'buttun':   (['BUTTUN.C'], ['BUTTUN.H']),
    'cprint':   (['CPMAIN.C', 'CPRINT.C'], ['CPBMP.H', 'CPRINT.H']),
    'attrib':   (['ATTRIB.C'], ['ATTRIB.H']),
    'inpout':   (['INPOUT.C'], ['INPOUT.H']),
    'textwr':   (['TEXTWR.C'], ['TEXTWR.H']),
    'edialog':  (['EDIALOG.C'], ['EDIALOG.H']),
    'subwin':   (['SUBWIN.C', 'SWMAIN.C'], ['SUBWIN.H']),
    'slide':    (['SLIDE.C'], ['SLIDE.H']),
    'tmenu':    (['TMENU.C'], ['TMENU.H']),
    'check':    (['CHECK.C'], ['CHECK.H']),
    'seditf':   (['SEDIT.C', 'SEFILE.C', 'SESCROLL.C'], ['SEDIT.H']),
    'gimage':   (['GIMAGE.C', 'GIMAIN.C', 'GISUBWIN.C'], ['GIMAGE.H']),
    'sedit':    (['SEDIT.C', 'SEESE.C', 'SEFILE.C', 'SESCROLL.C'],
                 ['SEDIT.H']),
    'sdraw':    (['SDMAIN.C', 'SDRAW.C', 'SDSUBWIN.C'],
                 ['SDBMP.H', 'SDRAW.H']),
    'spaint':   (['SPAINT.C', 'SPMAIN.C'], ['SPAINT.H']),
    'chart':    (['CHART.C', 'CHDRAW.C', 'CHFILE.C', 'CHMAIN.C'],
                 ['CHART.H', 'CSFILE.H']),
    'paint':    (['GPAINT.C', 'GPCOLOR.C', 'GPFILE.C', 'GPLUPE.C',
                  'GPMAIN.C', 'GPPALET.C', 'GPSUB.C', 'GPSUBWIN.C',
                  'GPTOOL.C'], ['GPAINT.H']),
    'cash':     (['CASH.C', 'CSCELL.C', 'CSESE.C', 'CSFILE.C',
                  'CSMAIN.C'], ['CASH.H', 'CSFILE.H']),
    'bomb':     (['BMMAIN.C', 'BOMB.C'], ['BOMB.H']),
    'alarm':    (['ALARM.C', 'ALMAIN.C'], ['ALARM.H', 'ALCHART.H']),
    'tedit':    (['TEDIT.C', 'TEESE.C', 'TEFILE.C', 'TESCROLL.C'],
                 ['TEDIT.H']),
}

def decode_name(raw):
    """On-disk names may be raw CP932 bytes or UTF-8, depending on the
    extractor used. ASCII names decode identically either way."""
    try:
        return raw.decode('utf-8')
    except UnicodeDecodeError:
        return raw.decode('cp932')

# Index every kit directory by the set of .C files it contains.
by_srcset = {}
for root, dirs, files in os.walk(kit_root.encode()):
    cset = frozenset(f.upper() for f in files
                     if f.upper().endswith(b'.C'))
    if cset:
        by_srcset.setdefault(cset, []).append((root, files))

errors = []
for key, (srcs, hdrs) in sorted(SAMPLES.items()):
    want = frozenset(s.encode() for s in srcs)
    hits = by_srcset.get(want, [])
    if len(hits) != 1:
        errors.append(f'{key}: sample directory not found uniquely '
                      f'({len(hits)} candidates)')
        continue
    src_dir, files = hits[0]
    by_upper = {f.upper(): f for f in files}
    dst_src = os.path.join(repo_root, 'samples', key, 'src')
    os.makedirs(dst_src, exist_ok=True)
    placed = []
    for name in srcs + hdrs:
        raw = by_upper[name.encode()]
        data = open(os.path.join(src_dir, raw), 'rb').read()
        data = data.rstrip(b'\x1a')          # strip trailing CP/M EOF
        out = os.path.join(dst_src, name.lower())
        open(out, 'wb').write(data)
        placed.append(name.lower())
    # Run-time data files.
    dst_dir = os.path.join(repo_root, 'samples', key)
    for upper, target in ((b'.LB', 'res.lb'), (b'.PCM', 'res.pcm')):
        found = [f for f in files if f.upper().endswith(upper)]
        if len(found) > 1:
            errors.append(f'{key}: multiple *{upper.decode()} files')
        elif found:
            data = open(os.path.join(src_dir, found[0]), 'rb').read()
            open(os.path.join(dst_dir, target), 'wb').write(data)
            placed.append(target)
    for ext in (b'.DAT', b'.CNF'):
        for f in files:
            if f.upper().endswith(ext):
                data = open(os.path.join(src_dir, f), 'rb').read()
                name = decode_name(f)
                open(os.path.join(dst_dir, name), 'wb').write(data)
                placed.append(name)
    print(f'{key}: ' + ', '.join(placed))

if errors:
    for e in errors:
        print('ERROR:', e, file=sys.stderr)
    sys.exit(1)

# Apply the porting patches kept in samples/patches/.
patch_dir = os.path.join(repo_root, 'samples', 'patches')
for name in sorted(os.listdir(patch_dir)):
    if not name.endswith('.patch'):
        continue
    if name == 'skeleton.patch':
        # Not an import target: skeleton.c is placed by
        # samples/fetch_sources.sh with this patch already applied
        # (and verified by SHA-256). GNU patch in --batch mode would
        # reverse-apply it here and silently undo the change.
        continue
    path = os.path.join(patch_dir, name)
    def run_patch(extra):
        return subprocess.run(
            ['patch', '-p1', '--batch', '-d', repo_root, '-i', path]
            + extra, capture_output=True).returncode == 0
    if run_patch(['--dry-run']):
        if not run_patch([]):
            sys.exit(f'patch failed while applying: {name}')
        print(f'patch applied: {name}')
    elif run_patch(['-R', '--dry-run']):
        print(f'patch already applied, skipped: {name}')
    else:
        sys.exit(f'patch does not apply: {name} '
                 '(kit sources differ from the expected originals?)')
print('done: all 34 samples imported')
PYEOF
