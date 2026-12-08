"""Simula los encuentros dinámicos (G5EN v1) de una partida generada, con el mismo sorteo que el runtime.

Para cada fase (inicio, intermedio, avanzado, postgame, por el nivel máximo del hueco como en
pokemon-auditar-progresion-beta.py) sortea N encuentros: un hueco al azar con las probabilidades del juego
(12 de hierba, 5 de agua y 5 de pesca) y un contador al azar, y aplica la tabla como `dynamic_encounters.rs`.
Comprueba que cada especie es elegible (sin legendarios, singulares ni ultraentes), que con progresión no supera
la etapa del hueco ni el 110 % de su BST, que el mismo contador da la misma especie y que la tabla cubre todos
los huecos. Escribe un JSON con la media y la distribución de BST, las especies distintas y las repeticiones.
"""

import argparse
import json
import random
import re
import runpy
import struct
from collections import Counter, defaultdict
from pathlib import Path

MASK = (1 << 64) - 1
GRASS = [20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1]
SURF = [60, 30, 5, 4, 1]
FISH = [40, 40, 15, 4, 1]
# Bloques de 12 o 5 huecos de a/1/2/7 y su ENCTYPE (enc_pokeset.h).
BLOCKS = [(0, 12, GRASS, 0), (12, 12, GRASS, 1), (24, 12, GRASS, 2), (36, 5, SURF, 3), (41, 5, SURF, 4),
          (46, 5, FISH, 5), (51, 5, FISH, 6)]


def mix(z):
    z = (z + 0x9E3779B97F4A7C15) & MASK
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
    return z ^ (z >> 31)


def parse(table):
    assert table[:4] == b"G5EN" and table[4] == 1, "no es G5EN v1"
    count, key = struct.unpack_from("<HQ", table, 6)
    lists = {}
    for species in range(count):
        offset = struct.unpack_from("<I", table, 16 + 4 * species)[0]
        if offset:
            n = struct.unpack_from("<H", table, offset)[0]
            lists[species] = list(struct.unpack_from(f"<{n}H", table, offset + 2))
    return key, lists


def pick(key, lists, original, level, kind, counter):
    candidates = lists.get(original)
    if not candidates:
        return None
    x = mix(key ^ ((counter * 0x9E3779B97F4A7C15) & MASK) ^ (original << 32) ^ (level << 48) ^ (kind << 56))
    return candidates[x % len(candidates)]


def group(level):
    return "inicio" if level <= 13 else "intermedio" if level <= 39 else "avanzado" if level <= 59 else "postgame"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("expansion", type=Path)
    parser.add_argument("partida", type=Path, help="parche .g5rp con .encuentros y .json al lado")
    parser.add_argument("informe", type=Path)
    parser.add_argument("--simulaciones", type=int, default=10000)
    args = parser.parse_args()
    tools = Path(__file__).resolve().parent
    decoder = runpy.run_path(str(tools / "pokemon-auditar-iconos.py"))
    image, narc, file_at, file_id, u16 = [decoder[n] for n in ("image", "narc", "file_at", "file_id", "u16")]

    def read(rom, name):
        return narc(file_at(rom, file_id(rom, name)))

    key, lists = parse(Path(str(args.partida) + ".encuentros").read_bytes())
    manifest = json.loads(Path(str(args.partida) + ".json").read_text(encoding="utf-8"))
    config = json.loads(manifest["config"])
    progressive = bool(config["options"].get("progressive"))
    with image(args.rom, args.expansion) as rom:
        personal = read(rom, "a/0/1/6")
        evolutions = read(rom, "a/0/1/9")
        wild_base = read(rom, "a/1/2/7")
    with image(args.rom, args.partida) as rom:
        wild_game = read(rom, "a/1/2/7")
    assert wild_base == wild_game, "con encuentros dinámicos los huecos de la ROM no cambian"
    species = [*range(1, 650), *range(756, 1132)]
    bst = {i: sum(personal[i][:6]) for i in species}
    parent = {}
    for i in species:
        row = evolutions[i]
        for j in range(0, min(len(row), 42) - 5, 6):
            if u16(row, j) and u16(row, j + 4) in bst:
                parent.setdefault(u16(row, j + 4), i)
    stage = {}
    for i in species:
        root, n = i, 0
        while root in parent and n < 4:
            root, n = parent[root], n + 1
        stage[i] = n
    core = (tools.parent / "pokemon/random/src/core.cpp").read_text(encoding="utf-8")
    excluded = set()
    for name in ("legendary", "mythical", "ultra"):
        body = re.search(rf"constexpr int {name}\[\] = \{{([^}}]+)\}};", core).group(1)
        excluded |= {int(v, 0) for v in re.findall(r"0x[0-9a-f]+|[0-9]+", body)}

    # Huecos por fase con su peso: (original, nivel mínimo, nivel máximo, ENCTYPE, probabilidad dentro de la tabla).
    slots = defaultdict(list)
    for f in wild_base:
        for season in range(0, len(f) - 231, 232):
            for first, count, rates, kind in BLOCKS:
                for s in range(count):
                    at = season + 8 + 4 * (first + s)
                    original = u16(f, at) & 2047
                    if original in bst:
                        slots[group(f[at + 3])].append((original, f[at + 2], f[at + 3], kind, rates[s]))
    uncovered = sorted({s[0] for rows in slots.values() for s in rows if s[0] not in lists})
    assert not uncovered, f"especies originales sin lista: {uncovered}"

    rng = random.Random(f"simulacion-{args.partida.name}")
    report = {"partida": args.partida.name, "progresion": progressive, "simulaciones": args.simulaciones, "fases": {}}
    for phase in ("inicio", "intermedio", "avanzado", "postgame"):
        rows = slots[phase]
        weights = [row[4] for row in rows]
        drawn, originals = Counter(), []
        for _ in range(args.simulaciones):
            original, low, high, kind, _ = rng.choices(rows, weights)[0]
            level = rng.randint(low, max(low, high))
            counter = rng.randrange(65536)
            new = pick(key, lists, original, level, kind, counter)
            assert new == pick(key, lists, original, level, kind, counter)
            national = new if new <= 649 else new - 106
            assert new in bst and national not in excluded, (original, new)
            if progressive:
                assert stage[new] <= stage[original] and bst[new] * 10 <= bst[original] * 11, (original, new)
            drawn[new] += 1
            originals.append(bst[original])
        values = [bst[s] for s in drawn.elements()]
        report["fases"][phase] = {
            "huecos": len(rows),
            "bst_original_medio": round(sum(originals) / len(originals), 1),
            "bst_medio": round(sum(values) / len(values), 1),
            "bst_minimo": min(values),
            "bst_maximo": max(values),
            "especies_distintas": len(drawn),
            "mas_repetida": max(drawn.values()) / args.simulaciones,
            "etapas": dict(sorted(Counter(stage[s] for s in drawn.elements()).items())),
        }
        print(f"{phase:10s} {report['fases'][phase]}")
    args.informe.parent.mkdir(parents=True, exist_ok=True)
    args.informe.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
