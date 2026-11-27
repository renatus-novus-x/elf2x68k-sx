#!/usr/bin/env python3
# Generate per-function .s files for every SXCALL.MAC call whose SXLIB.L
# wrapper extracts cleanly (survey_all 'clean'), plus TSCommunicateS
# (abort tail), assemble them, byte-verify against the originals, and
# pack into ../libsxglue.a. The original 23 wrappers stay in sxglue.s;
# the two errno wrappers (MMChHdlNew/MMHdlSizeSet) are hand-written.
import json, re, shutil, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from sxlib import build_symbol_map
import gen_glue

_bindir = os.environ.get('M68K_XELF_BIN') or \
    os.path.dirname(shutil.which('m68k-xelf-gcc') or '')
if not _bindir:
    sys.exit('m68k-xelf-gcc not found: put the elf2x68k toolchain on '
             'PATH or set M68K_XELF_BIN to its bin directory')
BIN = _bindir + '/'
PARTS = os.environ.get('GLUE_PARTS') or os.path.join(HERE, 'glue_parts')
os.makedirs(PARTS, exist_ok=True)
survey = json.load(open(os.path.join(HERE, 'survey_all.json')))
modules, symmap = build_symbol_map()
inv = json.load(open(os.path.join(HERE, 'inventory.json')))
callnum = {k: int(v) for k, v in inv['callnum'].items()}

def funclen(mod, off, text):
    end = len(text)
    for n2, (m2, o2, t2) in symmap.items():
        if m2 == mod and o2 > off:
            end = min(end, o2)
    return end - off

def gen_abort(fn):
    # TSCommunicateS: lift, replacing the jsr placeholder with jsr TSAbort
    mod, off, text = symmap[fn]
    ln = funclen(mod, off, text)
    code = text[off:off+ln]
    insns = gen_glue.disasm(code)
    # branch targets (bare-address operands)
    targets = set()
    for addr, raw, txt in insns:
        mnem = txt.split()[0]
        operand = txt[len(mnem):].strip()
        if re.match(r'^0x[0-9a-f]+$', operand):
            targets.add(int(operand, 16))
    lines = {}   # addr -> [lines]
    for addr, raw, txt in insns:
        emit = []
        if raw == callnum[fn].to_bytes(2, 'big'):
            emit.append(f'\t.word\t0x{callnum[fn]:04x}\t| {fn}')
        elif raw[:2] == b'\xb0\x7c':
            # cmp.w #imm,Dn: GAS would pick the CMPI encoding (0c40);
            # emit the original CMP-with-immediate-EA words verbatim.
            emit.append('\t.word\t0xb07c')
            emit.append(f'\t.word\t0x{raw[2:].hex()}')
        elif '0x46ff0001' in txt:
            emit.append('\tjsr\tTSAbort')
        else:
            mnem = txt.split()[0]
            operand = txt[len(mnem):].strip()
            if re.match(r'^0x[0-9a-f]+$', operand):
                emit.append(f'\t{mnem}\tL{fn}_{int(operand, 16):x}')
            else:
                emit.append(f'\t{txt}')
        lines[addr] = emit
    out = [f'\t.globl\t{fn}', f'{fn}:']
    for addr, raw, txt in insns:
        if addr in targets:
            out.append(f'L{fn}_{addr:x}:')
        out.extend(lines[addr])
    return '\n'.join(out) + '\n'

def main():
    clean = sorted([fn for fn, (cls, _) in survey.items() if cls == 'clean'],
                   key=lambda f: callnum[f])
    objs = []
    flags_all = {}
    for fn in clean:
        src, flags = gen_glue.gen_function(fn)
        if flags:
            flags_all[fn] = flags
        path = f'{PARTS}/{fn}.s'
        open(path, 'w').write('\t.text\n' + src)
        obj = f'{PARTS}/{fn}.o'
        subprocess.run([BIN + 'm68k-xelf-gcc', '-c', '-o', obj, path], check=True)
        objs.append(obj)
    # TSCommunicateS (abort tail)
    src = gen_abort('TSCommunicateS')
    path = f'{PARTS}/TSCommunicateS.s'
    open(path, 'w').write('\t.text\n' + src)
    obj = f'{PARTS}/TSCommunicateS.o'
    subprocess.run([BIN + 'm68k-xelf-gcc', '-c', '-o', obj, path], check=True)
    objs.append(obj)
    # errno wrappers: reuse the hand-written block from gen_glue
    path = f'{PARTS}/_errno_wrappers.s'
    open(path, 'w').write('\t.text\n' + gen_glue.HANDWRITTEN)
    obj = f'{PARTS}/_errno_wrappers.o'
    subprocess.run([BIN + 'm68k-xelf-gcc', '-c', '-o', obj, path], check=True)
    objs.append(obj)
    # archive
    arc = os.environ.get('LIBSXGLUE_A') or \
        os.path.join(HERE, '..', 'libsxglue.a')
    if os.path.exists(arc):
        os.remove(arc)
    # 'D': deterministic mode (zeroed timestamps) so the generated
    # archive is byte-reproducible.
    subprocess.run([BIN + 'm68k-xelf-ar', 'rcsD', arc] + objs, check=True)
    print('archived', len(objs), 'objects ->', arc)
    if flags_all:
        print('FLAGS:', flags_all)
    # ---- verification: compare every archived function to the original
    textcache = {}
    def obj_text(obj):
        subprocess.run([BIN + 'm68k-xelf-objcopy', '-O', 'binary', '-j', '.text',
                        obj, '/tmp/part.bin'], check=True)
        t = open('/tmp/part.bin', 'rb').read()
        r = subprocess.run([BIN + 'm68k-xelf-nm', obj], capture_output=True, text=True)
        syms = {}
        for line in r.stdout.splitlines():
            m = re.match(r'([0-9a-f]+) T (\w+)$', line.strip())
            if m:
                syms[m.group(2)] = int(m.group(1), 16)
        return t, syms
    bad = []
    checked = 0
    for fn in clean + ['TSCommunicateS', 'MMChHdlNew', 'MMHdlSizeSet']:
        obj = f'{PARTS}/{fn}.o' if fn not in ('MMChHdlNew', 'MMHdlSizeSet') else f'{PARTS}/_errno_wrappers.o'
        t, syms = obj_text(obj)
        if fn not in syms:
            bad.append((fn, 'symbol missing')); continue
        off = syms[fn]
        nxt = [o for n2, o in syms.items() if o > off]
        end = min(nxt) if nxt else len(t)
        mine = bytearray(t[off:end])
        mod, ooff, otext = symmap[fn]
        ln = funclen(mod, ooff, otext)
        orig = bytearray(otext[ooff:ooff+ln])
        if fn in ('TSCommunicateS', 'MMChHdlNew', 'MMHdlSizeSet'):
            i = orig.find(b'\x46\xff\x00\x01')
            if i >= 0 and len(orig) == len(mine):
                orig[i:i+4] = b'\0\0\0\0'; mine[i:i+4] = b'\0\0\0\0'
        if bytes(mine) != bytes(orig):
            bad.append((fn, f'orig {len(orig)}B mine {len(mine)}B'))
        checked += 1
    print(f'verified {checked} functions, mismatches: {bad}')

if __name__ == '__main__':
    main()
