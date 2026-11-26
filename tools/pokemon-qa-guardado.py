"""Comprueba el equipo de un guardado de Blanco 2 / Negro 2 en modo de lectura."""

import argparse
import binascii
from itertools import permutations
from pathlib import Path
from struct import pack, unpack_from


SAVE_SIZE = 0x80000
SAVE_BANKS = (0, 0x26000)
PARTY_OFFSET, PARTY_LENGTH = 0x18E00, 0x534
PARTY_MON_SIZE, BOX_BLOCKS_SIZE = 220, 128
BLOCK_ORDERS = tuple(permutations(range(4)))


def decipher(data, seed):
    words = []
    for offset in range(0, len(data), 2):
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        words.append(unpack_from("<H", data, offset)[0] ^ (seed >> 16))
    return words


def read_mon(image, bank, slot):
    party = bank + PARTY_OFFSET
    checksum = binascii.crc_hqx(image[party:party + PARTY_LENGTH], 0xFFFF)
    if checksum != unpack_from("<H", image, party + PARTY_LENGTH + 2)[0]:
        raise ValueError(f"Checksum de equipo incorrecto en el banco {bank:#x}.")
    capacity, count = unpack_from("<II", image, party)
    if capacity != 6 or not slot <= count <= capacity:
        raise ValueError(f"La plaza {slot} no está ocupada en el banco {bank:#x}.")
    start = party + 8 + (slot - 1) * PARTY_MON_SIZE
    pid, flags, checksum = unpack_from("<IHH", image, start)
    words = decipher(image[start + 8:start + 8 + BOX_BLOCKS_SIZE], checksum)
    if flags & 4 or sum(words) & 0xFFFF != checksum:
        raise ValueError(f"Pokémon dañado en el banco {bank:#x}.")
    blocks = pack("<64H", *words)
    order = BLOCK_ORDERS[((pid >> 13) & 31) % len(BLOCK_ORDERS)]
    block_a, block_b = order.index(0) * 32, order.index(1) * 32
    species = unpack_from("<H", blocks, block_a)[0]
    ability = blocks[block_a + 13]
    nature = blocks[block_b + 25]
    extra = unpack_from("<I", blocks, block_b + 28)[0]
    mint = None
    if extra >> 16 == 0x4735:
        ability |= extra & 0xFF00
        kind = extra & 0xFF
        mint = kind - 1 if 1 <= kind <= 25 else None
    stats = decipher(image[start + 136:start + PARTY_MON_SIZE], pid)
    moves = unpack_from("<4H", blocks, block_b)
    return species, ability, nature, mint, stats[5:10], moves


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("guardado", type=Path)
    parser.add_argument("--plaza", choices=range(1, 7), type=int, default=1)
    parser.add_argument("--habilidad", type=int, help="ID esperado en ambos bancos")
    parser.add_argument("--menta", type=int, help="Naturaleza efectiva esperada (0–24)")
    parser.add_argument("--especie", type=int, help="ID interno esperado en ambos bancos")
    parser.add_argument("--movimiento", type=int, help="ID de un movimiento presente en ambos bancos")
    args = parser.parse_args()
    try:
        image = args.guardado.read_bytes()
        if len(image) != SAVE_SIZE:
            raise ValueError("Tamaño inesperado del guardado de Blanco 2 / Negro 2.")
        for bank in SAVE_BANKS:
            species, ability, nature, mint, stats, moves = read_mon(image, bank, args.plaza)
            if args.especie is not None and species != args.especie:
                raise ValueError(f"Especie {species} en el banco {bank:#x}, se esperaba {args.especie}.")
            if args.movimiento is not None and args.movimiento not in moves:
                raise ValueError(f"No aparece el movimiento {args.movimiento} en el banco {bank:#x}.")
            if args.habilidad is not None and ability != args.habilidad:
                raise ValueError(f"Habilidad {ability} en el banco {bank:#x}, se esperaba {args.habilidad}.")
            if args.menta is not None and mint != args.menta:
                raise ValueError(f"Menta {mint} en el banco {bank:#x}, se esperaba {args.menta}.")
            print(f"Banco {bank:#07x} | especie {species} | habilidad {ability} | naturaleza {nature} | "
                  f"menta {mint} | movimientos {moves} | Atq/Def/Vel/AtqEsp/DefEsp {tuple(stats)} | checksums válidos")
    except (OSError, ValueError) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
