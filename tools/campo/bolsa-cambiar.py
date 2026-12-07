"""bolsa-cambiar.py <save> <salida> <objeto viejo> <objeto nuevo>: solo QA. En el bolsillo de Objetos de los dos
bancos (bloque de la bolsa 0x18400, 310 entradas) cambia el objeto viejo por el nuevo con la misma cantidad y rehace
el CRC del bloque y el de la tabla, como master-ball.py de la QA de megas."""
import binascii
import struct
import sys

BAG, ITEMS, SIZE, TABLE, INDEX = 0x18400, 310, 0x9EC, 0x25F00, 25


def crc(data):
    return binascii.crc_hqx(bytes(data), 0xFFFF)


data = bytearray(open(sys.argv[1], 'rb').read())
old, new = int(sys.argv[3]), int(sys.argv[4])
for bank in (0, 0x26000):
    bag = bank + BAG
    assert crc(data[bag:bag + SIZE]) == struct.unpack_from('<H', data, bag + SIZE + 2)[0], 'CRC de la bolsa'
    changed = 0
    for slot in range(ITEMS):
        item, count = struct.unpack_from('<HH', data, bag + 4 * slot)
        if item == old:
            struct.pack_into('<HH', data, bag + 4 * slot, new, count)
            changed += 1
    assert changed == 1, changed
    total = crc(data[bag:bag + SIZE])
    struct.pack_into('<H', data, bag + SIZE + 2, total)
    struct.pack_into('<H', data, bank + TABLE + INDEX * 2, total)
    struct.pack_into('<H', data, bank + TABLE + 0xA2, crc(data[bank + TABLE:bank + TABLE + 0x94]))
open(sys.argv[2], 'wb').write(data)
print(f'{old} -> {new}')
