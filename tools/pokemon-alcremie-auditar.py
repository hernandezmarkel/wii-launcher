"""Comprueba el paquete local de Alcremie y, opcionalmente, una semilla generada."""

import argparse
import runpy
import struct
from hashlib import sha256
from pathlib import Path


NDS = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
SWEETS = (
    "Confite Fresa", "Confite Corazón", "Confite Flor", "Confite Estrella",
    "Confite Trébol", "Confite Fruto", "Confite Lazo",
)


def bank(rom, path):
    return NDS["narc"](NDS["file_at"](rom, NDS["file_id"](rom, path)))


def read_forms(rom):
    personal = bank(rom, "a/0/1/6")
    learnsets = bank(rom, "a/0/1/8")
    evolution = bank(rom, "a/0/1/9")
    first, offset = struct.unpack_from("<HH", personal[975], 28)
    if personal[975][32] != 63 or first <= 975 or len(personal) != first + 62:
        raise ValueError("Las 63 filas personales de Alcremie no son accesibles")
    if len(learnsets) != len(personal) or len(evolution) != len(personal):
        raise ValueError("Las tablas de Alcremie no comparten sus índices")
    if struct.unpack_from("<3H", evolution[974]) != (8, 107, 975):
        raise ValueError("Falta la evolución por Piedra Día")
    rows = (975, *range(first, first + 62))
    return rows, offset + 685, personal, learnsets


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("parche", type=Path)
    parser.add_argument("--semilla", type=Path)
    args = parser.parse_args()
    sidecar = lambda suffix: args.parche.with_name(args.parche.name + suffix).read_bytes()
    table = sidecar(".objetos")
    if table[:5] != b"G5IT\x05" or len(table) != 16 + 1024 * 8:
        parser.error("Se requiere G5IT v5")
    active = {i for i in range(1, 1024) if any(table[16 + i * 8:24 + i * 8])}
    with NDS["image"](args.rom, args.parche) as rom:
        rows, first_sprite, _, _ = read_forms(rom)
        sprites = bank(rom, "a/0/0/4")
        icons = bank(rom, "a/0/0/7")
        item_art = bank(rom, "a/0/2/5")
        text = bank(rom, "a/0/0/2")
        names = NDS["labels"](text[64])
        item_rows = bank(rom, "a/0/2/4")
        icon_map = item_art[-1]
        if icon_map[:6] != b"G5IO\x01\0":
            raise ValueError("Falta el atlas de objetos")
        atlas = {i: (ch, pal) for i, ch, pal in struct.iter_unpack("<3H", icon_map[8:])}
        palettes = sidecar(".paletas")
        for form in range(1, 63):
            slot = first_sprite + form - 1
            if any(not sprites[slot * 20 + i] for i in (0, 2, 9, 11, 18, 19)):
                raise ValueError(f"Falta un miembro gráfico de la forma {form}")
            if not icons[8 + 2 * slot].startswith(b"RGCN") or not 0 <= palettes[slot + 2 - 756] <= 2:
                raise ValueError(f"Icono de Pokémon inválido en la forma {form}")
        for offset, name in enumerate(SWEETS):
            item = 726 + offset
            row = 16 + item * 8
            ch, pal = atlas[item]
            if (names[item], table[row], struct.unpack_from("<H", table, row + 2)[0]) != (name, 128 + offset, 229):
                raise ValueError(f"Identidad incorrecta de Confite {item}")
            if (item_rows[item][:2] != b"\0\0" or not item_art[ch].startswith(b"RGCN") or
                    not item_art[pal].startswith(b"RLCN")):
                raise ValueError(f"Precio o icono no válido del Confite {item}")
    print(f"{len(active)} objetos activos, {1023 - 638 - sum(i > 638 for i in active)} IDs ampliados libres")
    print(f"7 Confites con texto e icono. {len(rows)} formas en filas {rows[0]}, {rows[1]}–{rows[-1]}.")
    if args.semilla:
        with NDS["image"](args.rom, args.semilla) as rom:
            seed_rows, _, personal, learnsets = read_forms(rom)
            if seed_rows != rows:
                raise ValueError("La generación cambió las filas de forma de Alcremie")
            abilities = len({personal[i][24:27] + personal[i][53:56] for i in rows})
            moves = len({learnsets[i] for i in rows})
            tms = len({personal[i][40:53] for i in rows})
        print(f"Variación observada en la semilla: {abilities} ternas de habilidad, {moves} listas de nivel y {tms} tablas de MT.")
        print(f"SHA-256 del parche de semilla: {sha256(args.semilla.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    main()
