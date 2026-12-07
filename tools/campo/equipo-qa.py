"""equipo-qa.py <save> <salida> <miembros>: solo QA. Deja el equipo con ese número de miembros en los dos bancos: si
crece, copia el primer Pokémon en los huecos nuevos; si mengua, solo baja el contador. Rehace los CRC del bloque del
equipo y de la tabla, como nivel.py."""
import binascii, struct, sys

PARTY, MON, TABLE = 0x18E00, 0xDC, 0x25F00


def crc(data):
    return binascii.crc_hqx(bytes(data), 0xFFFF)


dst = bytearray(open(sys.argv[1], 'rb').read())
count = int(sys.argv[3])
assert 1 <= count <= 6
size = next(n for n in range(0x100, 0x800, 4) if crc(dst[PARTY:PARTY + n]) == struct.unpack_from('<H', dst, PARTY + n + 2)[0])
old = struct.unpack_from('<H', dst, PARTY + size + 2)[0]
index = next(i for i in range(0x4A) if struct.unpack_from('<H', dst, TABLE + i * 2)[0] == old)
for bank in (0, 0x26000):
    b = PARTY + bank
    have = struct.unpack_from('<I', dst, b + 4)[0]
    for slot in range(have, count):
        dst[b + 8 + slot * MON:b + 8 + (slot + 1) * MON] = dst[b + 8:b + 8 + MON]
    struct.pack_into('<I', dst, b + 4, count)
    c = crc(dst[b:b + size])
    struct.pack_into('<H', dst, b + size + 2, c)
    struct.pack_into('<H', dst, TABLE + bank + index * 2, c)
    struct.pack_into('<H', dst, TABLE + bank + 0xA2, crc(dst[TABLE + bank:TABLE + bank + 0x94]))
open(sys.argv[2], 'wb').write(dst)
print(f'equipo de {count}')
