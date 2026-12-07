"""bolsa-poner.py <save> <salida> <objeto>=<cantidad> ...: solo QA. Añade objetos en los primeros huecos libres del
bolsillo de Objetos (bloque de la bolsa 0x18400, 310 entradas) de los dos bancos y rehace el CRC del bloque y el de la
tabla, como nivel.py."""
import struct, sys

BAG, ITEMS, TABLE = 0x18400, 310, 0x25F00


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


dst = bytearray(open(sys.argv[1], 'rb').read())
wanted = [tuple(int(v) for v in a.split('=')) for a in sys.argv[3:]]
size = next(n for n in range(0x9C0, 0xA00, 4) if crc16(dst[BAG:BAG + n]) == struct.unpack_from('<H', dst, BAG + n + 2)[0])
old = struct.unpack_from('<H', dst, BAG + size + 2)[0]
index = next(i for i in range(0x4A) if struct.unpack_from('<H', dst, TABLE + i * 2)[0] == old)
for bank in (0, 0x26000):
    b = BAG + bank
    for item, count in wanted:
        slot = next(s for s in range(ITEMS) if struct.unpack_from('<H', dst, b + s * 4)[0] in (0, item))
        have = struct.unpack_from('<H', dst, b + slot * 4 + 2)[0] if struct.unpack_from('<H', dst, b + slot * 4)[0] else 0
        struct.pack_into('<HH', dst, b + slot * 4, item, have + count)
    c = crc16(dst[b:b + size])
    struct.pack_into('<H', dst, b + size + 2, c)
    struct.pack_into('<H', dst, TABLE + bank + index * 2, c)
    struct.pack_into('<H', dst, TABLE + bank + 0xA2, crc16(dst[TABLE + bank:TABLE + bank + 0x94]))
open(sys.argv[2], 'wb').write(dst)
print(' '.join(f'{i}x{n}' for i, n in wanted))
