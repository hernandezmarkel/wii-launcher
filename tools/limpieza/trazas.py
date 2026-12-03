"""trazas.py <build-pokemon> [--jobs N]: comprime con gzip las trazas report.txt de más de 1 MB.

Deja report.txt.gz junto al original, comprueba que descomprime idéntico y solo entonces borra el
.txt. Respeta las carpetas de las tandas vigentes (gen5-112, equipables, fase2).
"""
import gzip, os, sys
from concurrent.futures import ProcessPoolExecutor

PROTECT = ('gen5-112', 'equipables', 'fase2')


def one(path):
    try:
        data = open(path, 'rb').read()
        out = path + '.gz'
        with gzip.open(out, 'wb', compresslevel=6) as f:
            f.write(data)
        with gzip.open(out, 'rb') as f:
            if f.read() != data:
                os.remove(out)
                return 0, 0
        size = os.path.getsize(out)
        os.remove(path)
        return len(data), size
    except Exception as e:
        print('ERROR', path, e, flush=True)
        return 0, 0


def main():
    root = sys.argv[1]
    jobs = int(sys.argv[sys.argv.index('--jobs') + 1]) if '--jobs' in sys.argv else 6
    paths = []
    for d, ds, fs in os.walk(root):
        rel = os.path.relpath(d, root).split(os.sep)
        if any(p in rel for p in PROTECT):
            ds[:] = []
            continue
        ds[:] = [x for x in ds if x != 'screens']
        if 'report.txt' in fs:
            p = os.path.join(d, 'report.txt')
            if os.path.getsize(p) > 2**20:
                paths.append(p)
    before = after = 0
    with ProcessPoolExecutor(jobs) as pool:
        for b, a in pool.map(one, paths, chunksize=8):
            before += b
            after += a
    print(f'{len(paths)} trazas; antes {before / 2**30:.2f} GB, después {after / 2**30:.2f} GB')


if __name__ == '__main__':
    main()
