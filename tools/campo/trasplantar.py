"""trasplantar.py <save destino> <save origen> <salida>: copia el primer miembro del equipo (0xDC bytes) del origen
al destino, en los dos bancos, y rehace el CRC del bloque del equipo y de la tabla."""
import struct, sys

PARTY, MON = 0x18E00, 0xDC
TABLE = 0x25F00


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


dst = bytearray(open(sys.argv[1], 'rb').read())
src = open(sys.argv[2], 'rb').read()
# Tamaño del bloque: el primero cuyo CRC coincide con el pie (contador u16 + CRC u16).
size = next(n for n in range(0x100, 0x800, 4) if crc16(dst[PARTY:PARTY + n]) == struct.unpack_from('<H', dst, PARTY + n + 2)[0])
old = struct.unpack_from('<H', dst, PARTY + size + 2)[0]
index = next(i for i in range(0x4A) if struct.unpack_from('<H', dst, TABLE + i * 2)[0] == old)
print(f'bloque del equipo {size:#x}, entrada {index} de la tabla')
for bank in (0, 0x26000):
    b = PARTY + bank
    dst[b + 8:b + 8 + MON] = src[b + 8:b + 8 + MON]
    c = crc16(dst[b:b + size])
    struct.pack_into('<H', dst, b + size + 2, c)
    struct.pack_into('<H', dst, TABLE + bank + index * 2, c)
    struct.pack_into('<H', dst, TABLE + bank + 0xA2, crc16(dst[TABLE + bank:TABLE + bank + 0x94]))
open(sys.argv[3], 'wb').write(dst)
