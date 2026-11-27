#!/usr/bin/env python3
"""fatadd.py <image> <hostfile> <name83_name_bytes_hex> <ext3>
Adds a file to the root directory of a FAT12 image, writing the 8.3 name
as raw bytes (for CP932 names mtools mangles)."""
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
assert len(name) <= 8
entry = name.ljust(8, b' ') + ext.encode('ascii')
assert len(entry) == 11
for k in range(rootn):
    off = root_off + k * 32
    if img[off] in (0x00, 0xe5):
        img[off:off+11] = entry
        img[off+11] = 0x20
        for t in range(12, 26):
            img[off+t] = 0
        struct.pack_into('<H', img, off+26, free[0] if free else 0)
        struct.pack_into('<I', img, off+28, len(data))
        break
else:
    raise SystemExit('no free root entry')
open(img_path, 'wb').write(img)
print('added', entry, len(data), 'bytes, clusters', free)
