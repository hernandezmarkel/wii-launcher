"""actor-qa.py <save> <salida> <guion viejo> <guion nuevo> [<id nuevo>]: solo QA. En los actores de la zona guardados
en la partida (registros de 0x50 bytes: id u32 en +8, guion u16 en +0x18) cambia el guion del actor que lleva
<guion viejo>. Con <id nuevo>, le da ese identificador y el suyo al actor que lo tenía. Rehace el CRC del bloque y el
de la tabla de los dos bancos. El bloque se localiza por su CRC, que también está en la tabla de 0x25F00."""
import binascii, struct, sys

TABLE, BANK = 0x25F00, 0x26000
src = bytearray(open(sys.argv[1], 'rb').read())
old, new = int(sys.argv[3]), int(sys.argv[4])
new_id = int(sys.argv[5]) if len(sys.argv) > 5 else None


def crc(data):
    return binascii.crc_hqx(bytes(data), 0xFFFF)


table = [struct.unpack_from('<H', src, TABLE + i * 2)[0] for i in range(0x4A)]
hits = [p for p in range(0, BANK - 0x50, 2) if struct.unpack_from('<H', src, p)[0] == old and
        struct.unpack_from('<H', src, p - 0x18 + 0x10)[0] != 0]
assert len(hits) == 1, [hex(h) for h in hits]
record = hits[0] - 0x18
# Bloque: el comienzo alineado a 0x100 y el final cuyo CRC coincide con su pie y con la tabla.
block = None
for start in range(record & ~0xFF, max(0, record - 0x8000), -0x100):
    for end in range(record + 0x50, min(BANK - 4, start + 0x8000), 4):
        footer = struct.unpack_from('<H', src, end + 2)[0]
        if footer in table and crc(src[start:end]) == footer:
            block = (start, end, table.index(footer))
            break
    if block:
        break
assert block, 'sin bloque'
start, end, index = block
print(f'actor en {record:#x}, bloque {start:#x}-{end:#x}, tabla {index}')
for bank in (0, BANK):
    r = record + bank
    assert struct.unpack_from('<H', src, r + 0x18)[0] == old
    struct.pack_into('<H', src, r + 0x18, new)
    if new_id is not None:
        mine = struct.unpack_from('<I', src, r + 8)[0]
        for o in (r + k * 0x50 for k in range(-64, 65)):
            if start + bank <= o <= end + bank - 0x50 and o != r and struct.unpack_from('<I', src, o + 8)[0] == new_id and struct.unpack_from('<H', src, o + 0x10)[0] == struct.unpack_from('<H', src, r + 0x10)[0]:
                struct.pack_into('<I', src, o + 8, mine)
        struct.pack_into('<I', src, r + 8, new_id)
    c = crc(src[start + bank:end + bank])
    struct.pack_into('<H', src, end + bank + 2, c)
    struct.pack_into('<H', src, TABLE + bank + index * 2, c)
    struct.pack_into('<H', src, TABLE + bank + 0xA2, crc(src[TABLE + bank:TABLE + bank + 0x94]))
open(sys.argv[2], 'wb').write(src)
