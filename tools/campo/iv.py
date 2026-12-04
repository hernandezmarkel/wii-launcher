"""iv.py <save>: nivel, experiencia y valores individuales (PS, Ata, Def, Vel, AtE, DfE) del primer miembro del equipo,
en los dos bancos. Solo QA."""
import struct, sys

ORDERS = ['ABCD', 'ABDC', 'ACBD', 'ACDB', 'ADBC', 'ADCB', 'BACD', 'BADC', 'BCAD', 'BCDA', 'BDAC', 'BDCA',
          'CABD', 'CADB', 'CBAD', 'CBDA', 'CDAB', 'CDBA', 'DABC', 'DACB', 'DBAC', 'DBCA', 'DCAB', 'DCBA']


def crypt(words, seed):
    out = []
    for w in words:
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        out.append(w ^ (seed >> 16))
    return out


s = open(sys.argv[1], 'rb').read()
for bank in (0, 0x26000):
    mon = s[0x18E00 + bank + 8:0x18E00 + bank + 8 + 0xDC]
    pid, _, chk = struct.unpack_from('<IHH', mon, 0)
    data = struct.pack('<64H', *crypt(struct.unpack_from('<64H', mon, 8), chk))
    order = ORDERS[((pid >> 13) & 31) % 24]
    a, b = order.index('A') * 32, order.index('B') * 32
    exp = struct.unpack_from('<I', data, a + 8)[0]
    packed = struct.unpack_from('<I', data, b + 0x10)[0]
    ivs = [(packed >> (5 * i)) & 31 for i in range(6)]
    stats = struct.pack('<42H', *crypt(struct.unpack_from('<42H', mon, 0x88), pid))
    ok = sum(struct.unpack('<64H', data)) & 0xFFFF == chk
    print(f'banco{1 if bank else 0}: nivel {stats[4]} experiencia {exp} IV {ivs} '
          f'PS {struct.unpack_from("<H", stats, 6)[0]}/{struct.unpack_from("<H", stats, 8)[0]} suma {"ok" if ok else "MAL"}')