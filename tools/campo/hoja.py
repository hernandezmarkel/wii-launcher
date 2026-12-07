"""hoja.py <salida.png> <cols> <png>... [--completa]: une las pantallas superiores (256x192), o las dos, de varias capturas en una hoja."""
import struct, sys, zlib


def read(p):
    d = open(p, 'rb').read()
    w, h = struct.unpack('>II', d[16:24])
    i, idat = 8, b''
    while i < len(d):
        n = struct.unpack('>I', d[i:i + 4])[0]
        if d[i + 4:i + 8] == b'IDAT':
            idat += d[i + 8:i + 8 + n]
        i += 12 + n
    raw = zlib.decompress(idat)
    bpp = (len(raw) // h - 1) // w
    rows, prev = [], bytearray(w * bpp)
    for y in range(h):
        f, line = raw[y * (w * bpp + 1)], bytearray(raw[y * (w * bpp + 1) + 1:(y + 1) * (w * bpp + 1)])
        for x in range(len(line)):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(bytes(line))
        prev = line
    return w, bpp, rows


full = '--completa' in sys.argv
args = [a for a in sys.argv[1:] if a != '--completa']
out, cols, paths = args[0], int(args[1]), args[2:]
W, H = 256, 384 if full else 192
nrows = (len(paths) + cols - 1) // cols
canvas = [bytearray(W * cols * 3) for _ in range(H * nrows)]
for k, p in enumerate(paths):
    w, bpp, rows = read(p)
    ox, oy = (k % cols) * W, (k // cols) * H
    for y in range(H):
        for x in range(W):
            canvas[oy + y][(ox + x) * 3:(ox + x) * 3 + 3] = rows[y][x * bpp:x * bpp + 3]
raw = b''.join(b'\0' + bytes(r) for r in canvas)
chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(out, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W * cols, H * nrows, 8, 2, 0, 0, 0))
                      + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
