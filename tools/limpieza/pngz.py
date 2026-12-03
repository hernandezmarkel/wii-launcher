"""pngz.py <dir> [--dry] [--jobs N]: recomprime sin pérdida los PNG sin comprimir (mismos píxeles).

Cada archivo se reescribe con los mismos chunks y los datos IDAT recomprimidos con zlib 9 y los
filtros originales; se verifica que los datos descomprimidos son idénticos antes de sustituirlo.
"""
import os, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor

SIG = b'\x89PNG\r\n\x1a\n'


def chunks(data):
    at = 8
    while at < len(data):
        n, = struct.unpack_from('>I', data, at)
        yield data[at + 4:at + 8], data[at + 8:at + 8 + n]
        at += 12 + n


def chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)


def one(path):
    try:
        data = open(path, 'rb').read()
        if data[:8] != SIG:
            return 0, 0
        parts = list(chunks(data))
        raw = zlib.decompress(b''.join(b for k, b in parts if k == b'IDAT'))
        packed = zlib.compress(raw, 9)
        out = [SIG]
        done = False
        for k, b in parts:
            if k == b'IDAT':
                if not done:
                    out.append(chunk(b'IDAT', packed))
                    done = True
            else:
                out.append(chunk(k, b))
        new = b''.join(out)
        if len(new) >= len(data) * 0.9:
            return len(data), len(data)
        check = zlib.decompress(b''.join(b for k, b in chunks(new) if k == b'IDAT'))
        if check != raw:
            return len(data), len(data)
        tmp = path + '.tmpz'
        with open(tmp, 'wb') as f:
            f.write(new)
        os.replace(tmp, path)
        return len(data), len(new)
    except Exception as e:
        print('ERROR', path, e, flush=True)
        return 0, 0


def main():
    root = sys.argv[1]
    jobs = int(sys.argv[sys.argv.index('--jobs') + 1]) if '--jobs' in sys.argv else 6
    paths = [os.path.join(d, f) for d, _, fs in os.walk(root) for f in fs if f.lower().endswith('.png')]
    if '--dry' in sys.argv:
        paths = paths[:50]
    before = after = 0
    with ProcessPoolExecutor(jobs) as pool:
        for i, (b, a) in enumerate(pool.map(one, paths, chunksize=64)):
            before += b
            after += a
            if i % 20000 == 0:
                print(i, len(paths), f'{(before - after) / 2**30:.2f} GB', flush=True)
    print(f'{len(paths)} PNG; antes {before / 2**30:.2f} GB, después {after / 2**30:.2f} GB, '
          f'liberado {(before - after) / 2**30:.2f} GB')


if __name__ == '__main__':
    main()
