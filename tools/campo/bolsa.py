"""bolsa.py <save> <id>: cantidad del objeto en el bloque de la bolsa (0x18400, 0x9C0 bytes) de cada banco."""
import struct, sys

s = open(sys.argv[1], 'rb').read()
item = int(sys.argv[2])
res = []
for bank in (0, 0x26000):
    hits = [(o - bank, struct.unpack_from('<H', s, o + 2)[0]) for o in range(0x18400 + bank, 0x18400 + bank + 0x9C0, 4)
            if struct.unpack_from('<H', s, o)[0] == item]
    res.append(f'banco{1 if bank else 0}=' + (','.join(f'{o:#x}x{n}' for o, n in hits) or 'nada'))
print(' '.join(res))
