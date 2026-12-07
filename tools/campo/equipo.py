"""equipo.py <save>: especie y objeto equipado de cada miembro del equipo (bloque 0x18E00 de B2/N2), en los dos bancos."""
import struct, sys

ORDERS = ['ABCD', 'ABDC', 'ACBD', 'ACDB', 'ADBC', 'ADCB', 'BACD', 'BADC', 'BCAD', 'BCDA', 'BDAC', 'BDCA',
          'CABD', 'CADB', 'CBAD', 'CBDA', 'CDAB', 'CDBA', 'DABC', 'DACB', 'DBAC', 'DBCA', 'DCAB', 'DCBA']


def decrypt(raw):
    pid, _, chk = struct.unpack_from('<IHH', raw, 0)
    words = list(struct.unpack_from('<64H', raw, 8))
    seed = chk
    for i in range(64):
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        words[i] ^= seed >> 16
    data = struct.pack('<64H', *words)
    order = ORDERS[((pid >> 13) & 31) % 24]
    a = order.index('A')
    b = order.index('B')
    return struct.unpack_from('<HH', data, a * 32) + (struct.unpack_from('<4H', data, b * 32), struct.unpack_from('<4B', data, b * 32 + 8))


s = open(sys.argv[1], 'rb').read()
for bank in (0, 0x26000):
    base = 0x18E00 + bank
    n = struct.unpack_from('<I', s, base + 4)[0]
    mons = [decrypt(s[base + 8 + i * 0xDC: base + 8 + i * 0xDC + 0x88]) for i in range(min(n, 6))]
    print(f'banco{1 if bank else 0}: ' + ' '.join(f'especie {m[0]} objeto {m[1]} movimientos {m[2]} PP {m[3]}' for m in mons))
