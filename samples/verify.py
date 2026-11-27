#!/usr/bin/env python3
# Assemble sxglue2.s and byte-compare each function against the
# original SXLIB.L extraction.
import json, re, shutil, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from sxlib import build_symbol_map

_bindir = os.environ.get('M68K_XELF_BIN') or \
    os.path.dirname(shutil.which('m68k-xelf-gcc') or '')
if not _bindir:
    sys.exit('m68k-xelf-gcc not found: put the elf2x68k toolchain on '
             'PATH or set M68K_XELF_BIN to its bin directory')
BIN = _bindir + '/'
survey = json.load(open(os.path.join(HERE, 'survey.json')))
modules, symmap = build_symbol_map()

def funclen(mod, off, text):
    end = len(text)
    for n2, (m2, o2, t2) in symmap.items():
        if m2 == mod and o2 > off:
            end = min(end, o2)
    return end - off

def main(extra_objs):
    subprocess.run([BIN + 'm68k-xelf-gcc', '-c', '-o', '/tmp/sxglue2.o',
                    os.path.join(HERE, '..', 'sxglue2.s')],
                   check=True)
    subprocess.run([BIN + 'm68k-xelf-objcopy', '-O', 'binary', '-j', '.text',
                    '/tmp/sxglue2.o', '/tmp/sxglue2.bin'], check=True)
    text = open('/tmp/sxglue2.bin', 'rb').read()
    r = subprocess.run([BIN + 'm68k-xelf-nm', '/tmp/sxglue2.o'],
                       capture_output=True, text=True)
    syms = {}
    for line in r.stdout.splitlines():
        m = re.match(r'([0-9a-f]+) T (\w+)$', line.strip())
        if m:
            syms[m.group(2)] = int(m.group(1), 16)
    offs = sorted(syms.values())
    def mylen(off):
        nxt = [o for o in offs if o > off]
        return (min(nxt) if nxt else len(text)) - off
    clean = [fn for fn, (cls, _) in survey.items() if cls == 'clean']
    same, diff, missing = [], [], []
    for fn in clean:
        if fn not in syms:
            missing.append(fn); continue
        mod, off, otext = symmap[fn]
        ln = funclen(mod, off, otext)
        orig = otext[off:off+ln]
        mine = text[syms[fn]:syms[fn]+mylen(syms[fn])]
        if mine == orig:
            same.append(fn)
        else:
            diff.append((fn, orig, mine))
    print(f'identical: {len(same)}  differ: {len(diff)}  missing: {missing}')
    for fn, orig, mine in diff:
        print(f'--- {fn}: orig {len(orig)}B vs mine {len(mine)}B')
        print('  orig:', orig.hex(' '))
        print('  mine:', mine.hex(' '))
    # hand-written errno wrappers: compare modulo the 4-byte errno operand
    for fn in ('MMChHdlNew', 'MMHdlSizeSet'):
        mod, off, otext = symmap[fn]
        ln = funclen(mod, off, otext)
        orig = bytearray(otext[off:off+ln])
        mine = bytearray(text[syms[fn]:syms[fn]+mylen(syms[fn])])
        # locate placeholder in orig, zero both operands
        i = orig.find(b'\x46\xff\x00\x01')
        ok = len(orig) == len(mine)
        if ok and i >= 0:
            orig[i:i+4] = b'\0\0\0\0'
            mine[i:i+4] = b'\0\0\0\0'
            ok = orig == mine
        print(f'{fn}: errno-wrapper match (modulo operand): {ok}')

if __name__ == '__main__':
    main(sys.argv[1:])
