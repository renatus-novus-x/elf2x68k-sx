#!/usr/bin/env python3
"""fataddl.py <image> <hostfile> <name_bytes_hex> <ext3>
Adds a file to the root directory of a FAT12 image using the Human68k
long-name directory format: name bytes 0-7 in the name field, ext at
8-10, attr at 11, name bytes 8-17 (continuation) at bytes 12-21,
zero-padded; cluster at 26, size at 28 (measured from the genuine
Workroom sample disks, SXWORK3I.xdf). For names of <=8 bytes this
degenerates to a plain 8.3 entry with a zero continuation area."""
import sys, struct

img_path, host, name_hex, ext = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
data = open(host, 'rb').read()
img = bytearray(open(img_path, 'rb').read())
bps = struct.unpack_from('<H', img, 11)[0]
spc = img[13]
rsvd = struct.unpack_from('<H', img, 14)[0]
nfats = img[16]
rootn = struct.unpack_from('<H', img, 17)[0]
spf = struct.unpack_from('<H', img, 22)[0]
fat_off = rsvd * bps
root_off = fat_off + nfats * spf * bps
data_off = root_off + rootn * 32

def fat_get(i):
    off = fat_off + i * 3 // 2
    v = img[off] | (img[off+1] << 8)
    return (v >> 4) if i & 1 else (v & 0xfff)

def fat_set(i, val):
    for f in range(nfats):
        base = fat_off + f * spf * bps
        off = base + i * 3 // 2
        v = img[off] | (img[off+1] << 8)
        if i & 1:
            v = (v & 0x00f) | (val << 4)
        else:
            v = (v & 0xf000) | val
        img[off] = v & 0xff
        img[off+1] = (v >> 8) & 0xff

ncl = (len(data) + spc * bps - 1) // (spc * bps)
free = []
i = 2
while len(free) < ncl:
    if fat_get(i) == 0:
        free.append(i)
    i += 1
for j, c in enumerate(free):
    fat_set(c, free[j+1] if j + 1 < len(free) else 0xfff)
    off = data_off + (c - 2) * spc * bps
    chunk = data[j*spc*bps:(j+1)*spc*bps]
    img[off:off+len(chunk)] = chunk

name = bytes.fromhex(name_hex)
assert 1 <= len(name) <= 18, len(name)
extb = ext.encode('ascii')
assert len(extb) == 3
entry = bytearray(32)
entry[0:8] = name[:8].ljust(8, b' ')
entry[8:11] = extb
entry[11] = 0x20
cont = name[8:]
entry[12:12+len(cont)] = cont
struct.pack_into('<H', entry, 26, free[0] if free else 0)
struct.pack_into('<I', entry, 28, len(data))
for k in range(rootn):
    off = root_off + k * 32
    if img[off] in (0x00, 0xe5):
        img[off:off+32] = entry
        break
else:
    raise SystemExit('no free root entry')
open(img_path, 'wb').write(img)
print('added', name, ext, len(data), 'bytes, clusters', free)
