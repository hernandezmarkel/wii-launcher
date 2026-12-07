"""meter.py <save> <salida> <id> <cantidad> <bolsillo: objetos|botiquin|bayas>: pone el objeto en el primer hueco del
bolsillo, en los dos bancos, y rehace el CRC del bloque de la bolsa y de la tabla. Solo para preparar partidas de QA."""
import struct, sys

BAG, TABLE = 0x18400, 0x25F00
POCKETS = {'objetos': (0x000, 310), 'botiquin': (0x7D8, 48), 'bayas': (0x898, 64)}


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


s = bytearray(open(sys.argv[1], 'rb').read())
item, count, pocket = int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
size = next(n for n in range(0x900, 0xA00, 4) if crc16(s[BAG:BAG + n]) == struct.unpack_from('<H', s, BAG + n + 2)[0])
old = struct.unpack_from('<H', s, BAG + size + 2)[0]
index = next(i for i in range(0x4A) if struct.unpack_from('<H', s, TABLE + i * 2)[0] == old)
start, slots = POCKETS[pocket]
for bank in (0, 0x26000):
    b = BAG + bank
    at = next(b + start + i * 4 for i in range(slots) if struct.unpack_from('<H', s, b + start + i * 4)[0] in (0, item))
    struct.pack_into('<HH', s, at, item, count)
    c = crc16(s[b:b + size])
    struct.pack_into('<H', s, b + size + 2, c)
    struct.pack_into('<H', s, TABLE + bank + index * 2, c)
    struct.pack_into('<H', s, TABLE + bank + 0xA2, crc16(s[TABLE + bank:TABLE + bank + 0x94]))
    print(f'banco {bank:#x}: {item} x{count} en {at - b:#x} (bloque {size:#x}, tabla {index})')
open(sys.argv[2], 'wb').write(s)
