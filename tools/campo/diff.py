"""diff.py <save a> <save b>: rangos de bytes que cambian en el primer banco (0..0x26000)."""
import sys

a, b = (open(p, 'rb').read() for p in sys.argv[1:3])
end = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x26000
runs, start = [], None
for i in range(end):
    if a[i] != b[i]:
        if start is None:
            start = i
        last = i
    elif start is not None and i - last > 4:
        runs.append((start, last))
        start = None
if start is not None:
    runs.append((start, last))
for s, e in runs:
    print(f'{s:#07x}-{e:#07x} {a[s:e + 1].hex()} -> {b[s:e + 1].hex()}')
