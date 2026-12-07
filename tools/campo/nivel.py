"""nivel.py <save> <salida> <nivel> <experiencia>: solo QA. Pone al primer miembro del equipo el nivel (datos de
combate) y la experiencia (bloque A) dados, en los dos bancos; rehace la suma del Pokémon y los CRC del bloque del
equipo y de la tabla. La experiencia debe ser la del nivel en la curva de la especie."""
import struct, sys

PARTY, MON, TABLE = 0x18E00, 0xDC, 0x25F00
ORDERS = ['ABCD', 'ABDC', 'ACBD', 'ACDB', 'ADBC', 'ADCB', 'BACD', 'BADC', 'BCAD', 'BCDA', 'BDAC', 'BDCA',
          'CABD', 'CADB', 'CBAD', 'CBDA', 'CDAB', 'CDBA', 'DABC', 'DACB', 'DBAC', 'DBCA', 'DCAB', 'DCBA']


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def crypt(words, seed):
    out = []
    for w in words:
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        out.append(w ^ (seed >> 16))
    return out


def edit(mon, level, exp):
    mon = bytearray(mon)
    pid, _, chk = struct.unpack_from('<IHH', mon, 0)
    data = bytearray(struct.pack('<64H', *crypt(struct.unpack_from('<64H', mon, 8), chk)))
    a = ORDERS[((pid >> 13) & 31) % 24].index('A') * 32
    struct.pack_into('<I', data, a + 8, exp)
    chk = sum(struct.unpack('<64H', data)) & 0xFFFF
    struct.pack_into('<H', mon, 6, chk)
    struct.pack_into('<64H', mon, 8, *crypt(struct.unpack('<64H', data), chk))
    stats = bytearray(struct.pack('<42H', *crypt(struct.unpack_from('<42H', mon, 0x88), pid)))
    stats[4] = level
    struct.pack_into('<42H', mon, 0x88, *crypt(struct.unpack('<42H', stats), pid))
    return bytes(mon)


dst = bytearray(open(sys.argv[1], 'rb').read())
level, exp = int(sys.argv[3]), int(sys.argv[4])
size = next(n for n in range(0x100, 0x800, 4) if crc16(dst[PARTY:PARTY + n]) == struct.unpack_from('<H', dst, PARTY + n + 2)[0])
old = struct.unpack_from('<H', dst, PARTY + size + 2)[0]
index = next(i for i in range(0x4A) if struct.unpack_from('<H', dst, TABLE + i * 2)[0] == old)
for bank in (0, 0x26000):
    b = PARTY + bank
    dst[b + 8:b + 8 + MON] = edit(dst[b + 8:b + 8 + MON], level, exp)
    c = crc16(dst[b:b + size])
    struct.pack_into('<H', dst, b + size + 2, c)
    struct.pack_into('<H', dst, TABLE + bank + index * 2, c)
    struct.pack_into('<H', dst, TABLE + bank + 0xA2, crc16(dst[TABLE + bank:TABLE + bank + 0x94]))
open(sys.argv[2], 'wb').write(dst)
print(f'nivel {level}, experiencia {exp}')
