"""Comprueba el equipo, el PC o la bolsa de Blanco 2 / Negro 2 en modo de lectura."""

import argparse
import binascii
from itertools import permutations
from pathlib import Path
from struct import pack, unpack_from


SAVE_SIZE = 0x80000
SAVE_BANKS = (0, 0x26000)
PARTY_OFFSET, PARTY_LENGTH = 0x18E00, 0x534
PARTY_MON_SIZE, BOX_MON_SIZE, BOX_BLOCKS_SIZE = 220, 136, 128
BOX_OFFSET, BOX_STRIDE, BOX_LENGTH = 0x400, 0x1000, 0xFF0
BAG_OFFSET, BAG_LENGTH, BAG_BLOCK = 0x18400, 0x9EC, 25
BAG_POCKETS = (("objetos", 0x000, 310), ("medicinas", 0x7D8, 48),
               ("mt-mo", 0x624, 109), ("bayas", 0x898, 64), ("clave", 0x4D8, 83))
CHECKSUM_TABLE_OFFSET, CHECKSUM_TABLE_LENGTH = 0x25F00, 0x94
CHECKSUM_TABLE_CRC = 0x25FA2
BLOCK_ORDERS = tuple(permutations(range(4)))


def decipher(data, seed):
    words = []
    for offset in range(0, len(data), 2):
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        words.append(unpack_from("<H", data, offset)[0] ^ (seed >> 16))
    return words


def checked_block(image, bank, offset, size, block, label):
    start_block = bank + offset
    checksum = binascii.crc_hqx(image[start_block:start_block + size], 0xFFFF)
    footer = unpack_from("<H", image, start_block + size + 2)[0]
    table_start = bank + CHECKSUM_TABLE_OFFSET
    table = unpack_from("<H", image, table_start + block * 2)[0]
    table_checksum = binascii.crc_hqx(image[table_start:table_start + CHECKSUM_TABLE_LENGTH], 0xFFFF)
    if table_checksum != unpack_from("<H", image, bank + CHECKSUM_TABLE_CRC)[0]:
        raise ValueError(f"Checksum de la tabla de bloques incorrecto en el banco {bank:#x}.")
    if checksum != footer or checksum != table:
        raise ValueError(f"Checksum de {label} incorrecto en el banco {bank:#x}.")
    return start_block


def read_bag_item(image, bank, item):
    start = checked_block(image, bank, BAG_OFFSET, BAG_LENGTH, BAG_BLOCK, "bolsa")
    entries = []
    for pocket, offset, capacity in BAG_POCKETS:
        for slot in range(capacity):
            number, count = unpack_from("<HH", image, start + offset + 4 * slot)
            if number == item:
                entries.append((pocket, count))
    if len(entries) > 1:
        raise ValueError(f"ID de bolsa duplicado: {item} en el banco {bank:#x}.")
    if not entries:
        return None, 0, False
    pocket, count = entries[0]
    free = item < 21 * 32 and bool(image[start + 0x998 + item // 8] & (1 << (item % 8)))
    return pocket, count, free


def read_mon(image, bank, slot, box=None):
    if box is None:
        offset, size, block, label = PARTY_OFFSET, PARTY_LENGTH, 26, "equipo"
    else:
        offset, size, block, label = BOX_OFFSET + (box - 1) * BOX_STRIDE, BOX_LENGTH, box, f"caja {box}"
    start_block = checked_block(image, bank, offset, size, block, label)
    if box is None:
        capacity, count = unpack_from("<II", image, start_block)
        if capacity != 6 or not slot <= count <= capacity:
            raise ValueError(f"La plaza {slot} no está ocupada en el banco {bank:#x}.")
        start = start_block + 8 + (slot - 1) * PARTY_MON_SIZE
    else:
        start = start_block + (slot - 1) * BOX_MON_SIZE
    pid, flags, checksum = unpack_from("<IHH", image, start)
    words = decipher(image[start + 8:start + 8 + BOX_BLOCKS_SIZE], checksum)
    if flags & 4 or sum(words) & 0xFFFF != checksum:
        raise ValueError(f"Pokémon dañado en el banco {bank:#x}.")
    blocks = pack("<64H", *words)
    order = BLOCK_ORDERS[((pid >> 13) & 31) % len(BLOCK_ORDERS)]
    block_a, block_b = order.index(0) * 32, order.index(1) * 32
    species, item = unpack_from("<HH", blocks, block_a)
    if not species:
        raise ValueError(f"La plaza {slot} de {label} está vacía en el banco {bank:#x}.")
    form = blocks[block_b + 24] >> 3
    ability = blocks[block_a + 13]
    nature = blocks[block_b + 25]
    extra = unpack_from("<I", blocks, block_b + 28)[0]
    mint = None
    if extra >> 16 == 0x4735:
        ability |= extra & 0xFF00
        if species == 975 and extra & 0x80 and form < 31:
            form += 32
        kind = extra & 0x7F
        mint = kind - 1 if 1 <= kind <= 25 else None
    stats = None if box is not None else decipher(image[start + BOX_MON_SIZE:start + PARTY_MON_SIZE], pid)[5:10]
    moves = unpack_from("<4H", blocks, block_b)
    return species, form, ability, item, nature, mint, stats, moves


def read_party_combat(image, bank, slot):
    species, form, ability, item, _, _, _, moves = read_mon(image, bank, slot)
    start = bank + PARTY_OFFSET + 8 + (slot - 1) * PARTY_MON_SIZE
    pid, _, checksum = unpack_from("<IHH", image, start)
    blocks = pack("<64H", *decipher(image[start + 8:start + BOX_MON_SIZE], checksum))
    order = BLOCK_ORDERS[((pid >> 13) & 31) % len(BLOCK_ORDERS)]
    pp_at = order.index(1) * 32 + 8
    status_lo, status_hi, _, hp, max_hp = decipher(image[start + BOX_MON_SIZE:start + BOX_MON_SIZE + 10], pid)
    return dict(species=species, form=form, ability=ability, item=item, hp=hp, max_hp=max_hp,
                moves=list(moves), pp=list(blocks[pp_at:pp_at + 4]), status=status_lo | (status_hi << 16))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("guardado", type=Path)
    parser.add_argument("--caja", choices=range(1, 25), type=int, help="Caja del PC, si se quiere revisar una plaza fuera del equipo")
    parser.add_argument("--plaza", type=int, default=1)
    parser.add_argument("--forma", choices=range(63), type=int, help="Forma almacenada esperada en ambos bancos")
    parser.add_argument("--objeto", type=int, help="ID del objeto equipado esperado en ambos bancos")
    parser.add_argument("--habilidad", type=int, help="ID esperado en ambos bancos")
    parser.add_argument("--menta", type=int, help="Naturaleza efectiva esperada (0–24)")
    parser.add_argument("--especie", type=int, help="ID interno esperado en ambos bancos")
    parser.add_argument("--movimiento", type=int, help="ID de un movimiento presente en ambos bancos")
    parser.add_argument("--bolsa", type=int, metavar="ID", help="Comprueba un ID de la bolsa en ambos bancos")
    parser.add_argument("--cantidad", type=int, help="Cantidad esperada al comprobar la bolsa")
    parser.add_argument("--estado", type=lambda x: int(x, 0), help="Estado alterado esperado en el Pokémon del equipo")
    args = parser.parse_args()
    limit = 6 if args.caja is None else 30
    if not 1 <= args.plaza <= limit:
        parser.error(f"La plaza debe estar entre 1 y {limit}.")
    if args.bolsa is not None and not 1 <= args.bolsa <= 0xFFFF:
        parser.error("El ID de bolsa debe estar entre 1 y 65535.")
    if args.cantidad is not None and args.bolsa is None:
        parser.error("--cantidad requiere --bolsa.")
    if args.estado is not None and args.caja is not None:
        parser.error("--estado solo se puede comprobar en el equipo.")
    try:
        image = args.guardado.read_bytes()
        if len(image) != SAVE_SIZE:
            raise ValueError("Tamaño inesperado del guardado de Blanco 2 / Negro 2.")
        for bank in SAVE_BANKS:
            if args.bolsa is not None:
                pocket, count, free = read_bag_item(image, bank, args.bolsa)
                if args.cantidad is not None and count != args.cantidad:
                    raise ValueError(f"Objeto {args.bolsa}: cantidad {count} en el banco {bank:#x}, se esperaba {args.cantidad}.")
                print(f"Banco {bank:#07x} | bolsa | objeto {args.bolsa} | bolsillo {pocket or 'sin objeto'} | "
                      f"cantidad {count} | espacio libre {free} | checksums válidos")
                if args.estado is None and all(x is None for x in (args.forma, args.objeto, args.habilidad,
                                                                  args.menta, args.especie, args.movimiento)):
                    continue
            species, form, ability, item, nature, mint, stats, moves = read_mon(image, bank, args.plaza, args.caja)
            if args.estado is not None:
                status = read_party_combat(image, bank, args.plaza)["status"]
                if status != args.estado:
                    raise ValueError(f"Estado {status:#x} en el banco {bank:#x}, se esperaba {args.estado:#x}.")
                print(f"Banco {bank:#07x} | equipo | plaza {args.plaza} | estado {status:#x}")
            if args.forma is not None and form != args.forma:
                raise ValueError(f"Forma {form} en el banco {bank:#x}, se esperaba {args.forma}.")
            if args.objeto is not None and item != args.objeto:
                raise ValueError(f"Objeto {item} en el banco {bank:#x}, se esperaba {args.objeto}.")
            if args.especie is not None and species != args.especie:
                raise ValueError(f"Especie {species} en el banco {bank:#x}, se esperaba {args.especie}.")
            if args.movimiento is not None and args.movimiento not in moves:
                raise ValueError(f"No aparece el movimiento {args.movimiento} en el banco {bank:#x}.")
            if args.habilidad is not None and ability != args.habilidad:
                raise ValueError(f"Habilidad {ability} en el banco {bank:#x}, se esperaba {args.habilidad}.")
            if args.menta is not None and mint != args.menta:
                raise ValueError(f"Menta {mint} en el banco {bank:#x}, se esperaba {args.menta}.")
            print(f"Banco {bank:#07x} | especie {species} | forma {form} | habilidad {ability} | objeto {item} | "
                  f"naturaleza {nature} | menta {mint} | movimientos {moves} | "
                  f"Atq/Def/Vel/AtqEsp/DefEsp {tuple(stats) if stats is not None else 'se calculan al retirar'} | checksums válidos")
    except (OSError, ValueError) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
