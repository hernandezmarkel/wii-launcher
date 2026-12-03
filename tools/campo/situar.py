"""situar.py <save entrada> <save salida> <x> <z> <dir 0-3: arriba izq abajo der> [altura en casillas] [--check]: mueve al jugador dentro de la
misma zona (bloque 0x19500 de B2/N2, en los dos bancos) y rehace los CRC del bloque y de la tabla."""
import struct, sys

BLOCK, SIZE = 0x19500, 0xA8
BANK2 = 0x26000
TABLE, TABLE_SIZE = 0x25F00, 0x94
BLOCK_INDEX = (0x25F38 - TABLE) // 2


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


src, dst = sys.argv[1], sys.argv[2]
s = bytearray(open(src, 'rb').read())
for bank in (0, BANK2):
    b = BLOCK + bank
    stored = struct.unpack_from('<H', s, b + SIZE + 2)[0]
    table = struct.unpack_from('<H', s, TABLE + bank + BLOCK_INDEX * 2)[0]
    tcrc = struct.unpack_from('<H', s, TABLE + bank + 0xA2)[0]
    print(f'banco {bank:#x}: crc {crc16(s[b:b + SIZE]):#06x} guardado {stored:#06x} tabla {table:#06x}; '
          f'tabla crc {crc16(s[TABLE + bank:TABLE + bank + TABLE_SIZE]):#06x} guardado {tcrc:#06x}')
if '--check' in sys.argv:
    sys.exit()
x, z, d = (int(v) for v in sys.argv[3:6])
height = int(sys.argv[6]) if len(sys.argv) > 6 and sys.argv[6].isdigit() else None
for bank in (0, BANK2):
    b = BLOCK + bank
    struct.pack_into('<I', s, b + 0x84, (x << 16) | 0x8000)
    struct.pack_into('<I', s, b + 0x8C, (z << 16) | 0x8000)
    struct.pack_into('<H', s, b + 0x98, d * 0x4000)
    if height is not None:
        struct.pack_into('<I', s, b + 0x88, height << 16)
    c = crc16(s[b:b + SIZE])
    struct.pack_into('<H', s, b + SIZE + 2, c)
    struct.pack_into('<H', s, TABLE + bank + BLOCK_INDEX * 2, c)
    struct.pack_into('<H', s, TABLE + bank + 0xA2, crc16(s[TABLE + bank:TABLE + bank + TABLE_SIZE]))
open(dst, 'wb').write(s)
print('escrito', dst)
