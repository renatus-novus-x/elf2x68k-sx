#!/usr/bin/env python3
"""lbparse.py <file.lb> -- parse an SX-WINDOW .LB resource file.

Grammar (measured 2026-11-27 against the Resource Manager oracle):
  +0x00 u32  dataOff   (= 0x10 + 8*numTypes)
  +0x04 u32  numTypes
  +0x08 u32  opaque (authoring-session value, loader-ignored)
  +0x0C u32  opaque
  +0x10      type list: numTypes * { u32 opaque, char type[4] }
  +dataOff   resource map:
               u32 opaque (authoring-session pointer)
               per type, in type-list order, a block:
                 u32 blkField (= 16 + 16*count), u32 count,
                 char type[4], u32 opaque, u32 '$$$$' (0x24242424),
                 count * reference { u32 id<<16, u32 size,
                                     u32 opaque, u32 dataOff }
               Block size = 20 + 16*count. Resource data blobs live
               at the referenced absolute file offsets (in practice
               right after the map, in reference order).
"""
import struct, sys

def u32(d, o): return struct.unpack_from('>I', d, o)[0]
def u16(d, o): return struct.unpack_from('>H', d, o)[0]

def parse(path):
    d = open(path, 'rb').read()
    dataoff, ntypes = u32(d, 0), u32(d, 4)
    types = []
    for i in range(ntypes):
        t = d[0x10 + i*8 + 4: 0x10 + i*8 + 8].decode('ascii', 'replace')
        types.append(t)
    print(f'{path}: size={len(d)} dataOff={dataoff} numTypes={ntypes} '
          f'hdrA={u32(d,8):#010x} hdrB={u32(d,12)} types={types}')
    print(f'  mapOpaque={u32(d, dataoff):#010x}')
    off = dataoff + 4
    ok = True
    for t in types:
        b2, cnt = u32(d, off), u32(d, off+4)
        bt = d[off+8:off+12].decode('ascii', 'replace')
        print(f'  block @{off:#x}: type={bt} count={cnt} blkField={b2} '
              f'(expect {16 + 16*cnt}) opaque={u32(d, off+12):#010x} '
              f'tag={u32(d, off+16):#010x}')
        if bt != t:
            print(f'    !! type mismatch: list={t} block={bt}')
            ok = False
        if b2 != 16 + 16*cnt:
            print('    !! blkField mismatch')
            ok = False
        roff = off + 20
        for j in range(cnt):
            rid = u16(d, roff)          # id in high half of first u32
            if rid >= 0x8000:
                rid -= 0x10000
            sz = u32(d, roff+4)
            doff = u32(d, roff+12)
            blob = d[doff:doff+sz]
            s = sum(blob) & 0xffffffff
            print(f'    id={rid} size={sz} dataOff={doff:#x} sum={s:08x} '
                  f'refOpaque={u32(d,roff+8):#010x}')
            if doff + sz > len(d):
                print('    !! data overruns file')
                ok = False
            roff += 16
        off += 20 + 16*cnt
    print(f'  map ends at {off:#x}; file size {len(d):#x}; ok={ok}')
    return ok

if __name__ == '__main__':
    for p in sys.argv[1:]:
        parse(p)
