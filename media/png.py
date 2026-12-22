"""png.py <raw> <width> <channels> <out.png> [scale]: raw pixels (or a 32-bit .bmp) to PNG."""
import struct, sys, zlib
raw, w, n, out = open(sys.argv[1], 'rb').read(), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
k = int(sys.argv[5]) if len(sys.argv) > 5 else 1
if raw[:2] == b'BM':
    px = raw[54:]; raw = b''.join(px[i + 2:i + 3] + px[i + 1:i + 2] + px[i:i + 1] for i in range(0, len(px), 4)); n = 3
h, rows = len(raw) // (w * n), []
for y in range(h):
    r = raw[y * w * n:(y + 1) * w * n]
    if k > 1: r = b''.join(r[i:i + n] * k for i in range(0, len(r), n))
    if n == 4 or k > 1: rows += [b'\0' + r] * k
    else: rows.append(b'\0' + r)
def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(out, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w * k, h * k, 8, 6 if n == 4 else 2, 0, 0, 0))
                      + chunk(b'IDAT', zlib.compress(b''.join(rows), 9)) + chunk(b'IEND', b''))
