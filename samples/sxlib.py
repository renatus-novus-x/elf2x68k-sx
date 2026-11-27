#!/usr/bin/env python3
# SXLIB.L parser: extract per-function wrapper code bytes from the
# X68000 HLK-format library, using the container structure measured
# from _TSSENDMES.O / A1F9.O / A00E.O / _SXKCOMM.O (see SXCALL-NOTES).
#
# Module layout (measured):
#   d0 00 <size:4BE> <module-name cstr>
#   records (with occasional stray 1-byte records interspersed):
#     c0 <secno> <size:4BE> <name cstr>        section definition
#     b2 <secno> <value:4BE> <name cstr>       symbol (secno 0xff = external ref)
#     20 <secno> <addr:4BE> <data...>          section data record(s)
#     10 <x>                                   data chunk / relocation marker
# Text assembly (verified on _TSSENDMES.O: sums exactly to text size):
#   span from first data record to module end, minus 20 01 headers,
#   minus leading 10 xx marker, minus 10 xx markers that immediately
#   follow an external-operand placeholder (46 ff 00 01), truncated
#   to the text section size.
import os, struct, sys

# SXLIB.L is not stored in this repository. It is fetched from the
# public X68000 LIBRARY archive by samples/fetch_sxlib.sh into
# .sxkit/LIB/ (override the location with the SXLIB_L env var).
LIB = os.environ.get('SXLIB_L') or os.path.join(
    os.path.dirname(os.path.abspath(__file__)), '..', '.sxkit',
    'LIB', 'SXLIB.L')

def parse_index(d):
    entries = []
    off = 64
    while True:
        name = d[off:off+16].split(b'\0')[0]
        if not name or not all(32 <= c < 127 for c in name):
            break
        moff, msize = struct.unpack('>LL', d[off+28:off+36])
        entries.append((name.decode(), moff, msize))
        off += 48
    return entries

def parse_module(d, moff, msize):
    m = d[moff:moff+msize]
    assert m[0] == 0xd0, 'bad module header'
    total = struct.unpack('>L', m[2:6])[0]
    p = 6
    name = b''
    while m[p] != 0:
        name += m[p:p+1]; p += 1
    p += 1
    sections = {}   # secno -> (size, name)
    symbols = []    # (name, secno, value)
    pos = p
    data_start = None
    while pos < len(m):
        b = m[pos]
        if b == 0xc0 and pos + 7 <= len(m):
            secno = m[pos+1]
            size = struct.unpack('>L', m[pos+2:pos+6])[0]
            q = pos + 6
            nm = b''
            while q < len(m) and m[q] != 0:
                nm += m[q:q+1]; q += 1
            if q < len(m) and len(nm) <= 16 and all(32 <= c < 127 for c in nm):
                sections[secno] = (size, nm.decode())
                pos = q + 1
                continue
            pos += 1
        elif b == 0xb2 and pos + 7 <= len(m):
            secno = m[pos+1]
            val = struct.unpack('>L', m[pos+2:pos+6])[0]
            q = pos + 6
            nm = b''
            while q < len(m) and m[q] != 0:
                nm += m[q:q+1]; q += 1
            if q < len(m) and 0 < len(nm) <= 40 and all(32 <= c < 127 for c in nm):
                symbols.append((nm.decode(), secno, val))
                pos = q + 1
                continue
            pos += 1
        elif b == 0x20 and pos + 6 <= len(m) and m[pos+1] in (1, 2, 3):
            data_start = pos
            break
        elif b == 0x10 and data_start is None and sections and symbols:
            data_start = pos
            break
        else:
            pos += 1
    text = b''
    if 1 in sections:
        tsize = sections[1][0]
        # Locate the data region: prefer the first 20 01 record after the
        # header area; fall back to the first 10 chunk marker.
        region = None
        for i in range(pos, len(m) - 1):
            if m[i] == 0x20 and m[i+1] == 1:
                region = i
                break
        if region is None:
            for i in range(pos, len(m) - 1):
                if m[i] == 0x10:
                    region = i
                    break
        if region is not None:
            # Tokenize: [20 sec addr:4] header | [10 n] + (n+1) data bytes |
            # [46 ff 00 01] external-operand sentinel (= 4 placeholder bytes)
            out = bytearray()
            i = region
            ok = True
            while len(out) < tsize:
                if i + 6 <= len(m) and m[i] == 0x20 and m[i+1] in (1, 2, 3):
                    if m[i+1] != 1:
                        ok = False; break
                    i += 6
                elif i + 2 <= len(m) and m[i] == 0x10:
                    n = m[i+1] + 1
                    out += m[i+2:i+2+n]
                    i += 2 + n
                elif m[i:i+4] == b'\x46\xff\x00\x01':
                    out += b'\x46\xff\x00\x01'
                    i += 4
                else:
                    ok = False; break
            if ok and len(out) >= tsize:
                text = bytes(out[:tsize])
    return {'name': name.decode(), 'sections': sections, 'symbols': symbols,
            'text': text, 'raw': m}

def build_symbol_map():
    d = open(LIB, 'rb').read()
    idx = parse_index(d)
    symmap = {}   # 'TSEventAvail' -> (module, offset, textbytes)
    modules = {}
    for name, moff, msize in idx:
        try:
            mod = parse_module(d, moff, msize)
        except Exception as e:
            print('parse fail', name, e, file=sys.stderr)
            continue
        modules[name] = mod
        for sname, secno, val in mod['symbols']:
            if secno == 1 and sname.startswith('_'):
                symmap[sname[1:]] = (name, val, mod['text'])
    return modules, symmap

if __name__ == '__main__':
    modules, symmap = build_symbol_map()
    print('modules:', len(modules), 'text symbols:', len(symmap))
    for fn in ('TSEventAvail', 'TSSendMes', 'TSCommunicate', 'WMOpen', 'WMFind',
               'SXVer', 'GMSetGraph', 'TSTakeParam', 'MMHeapInit'):
        if fn in symmap:
            mod, off, text = symmap[fn]
            print(fn, 'module', mod, 'offset', hex(off), 'textlen', len(text))
        else:
            print(fn, 'NOT FOUND')
