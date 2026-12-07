"""Audita la salida de semillas progresivas y su control sobre el mismo catálogo."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("generador", type=Path)
    parser.add_argument("rom", type=Path)
    parser.add_argument("edicion", choices=["pokemon-black-2", "pokemon-white-2"])
    parser.add_argument("expansion", type=Path)
    parser.add_argument("config", type=Path)
    parser.add_argument("informe", type=Path)
    parser.add_argument("--semillas", type=int, default=100)
    args = parser.parse_args()
    args.informe.parent.mkdir(parents=True, exist_ok=True)
    tools = Path(__file__).resolve().parent
    decoder = runpy.run_path(str(tools / "pokemon-auditar-iconos.py"))
    image, narc, file_at, file_id, u16 = [
        decoder[name] for name in ("image", "narc", "file_at", "file_id", "u16")
    ]

    def read(rom, name):
        return narc(file_at(rom, file_id(rom, name)))

    def train(rom):
        teams = {}
        for i, (row, mons) in enumerate(zip(read(rom, "a/0/9/1"), read(rom, "a/0/9/2"))):
            if len(row) != 20 or not row[3]:
                continue
            stride = 8 + (2 if row[0] & 2 else 0) + (8 if row[0] & 1 else 0)
            assert len(mons) == row[3] * stride and 1 <= row[3] <= 6, (i, row[3], len(mons))
            teams[i] = (row[2], [(u16(mons, j+4), u16(mons, j+2)) for j in range(0, len(mons), stride)])
        return teams

    def wild(rom):
        return [
            (u16(row, i) & 2047, u16(row, i) >> 11, row[i+2], row[i+3])
            for row in read(rom, "a/1/2/7") for season in range(0, len(row)-231, 232)
            for i in range(season+8, season+232, 4)
        ]

    def numbers(source, name):
        return {int(i, 0) for i in re.findall(r"0x[0-9a-f]+|[0-9]+", re.search(
            rf"constexpr int {name}\[\] = \{{([^}}]+)\}};", source).group(1))}

    source = (tools.parent / "pokemon/random/src/gen5.cpp").read_text(encoding="utf-8")
    core = (tools.parent / "pokemon/random/src/core.cpp").read_text(encoding="utf-8")
    rivals = {first + i for first in numbers(source, "kRivalBattles") for i in range(3)}
    important = rivals | numbers(source, "kBosses")
    excluded = set.union(*(numbers(core, name) for name in ("legendary", "mythical", "ultra")))
    with image(args.rom, args.expansion) as rom:
        personal = read(rom, "a/0/1/6")
        evolutions = read(rom, "a/0/1/9")
        base_trainer, base_wild = train(rom), wild(rom)
    species = [*range(1, 650), *range(756, 1132)]
    bst = {i: sum(personal[i][:6]) for i in species}
    parent = {}
    for i in species:
        row = evolutions[i]
        for j in range(0, min(len(row), 42)-5, 6):
            if u16(row, j) and u16(row, j+4) in bst:
                parent.setdefault(u16(row, j+4), i)
    stages = {}
    for i in species:
        root, level = i, 0
        while root in parent and level < 4:
            root, level = parent[root], level+1
        stages[i] = level

    def eligible(i):
        assert i in bst, i
        national = i if i <= 649 else i - 106
        assert national not in excluded, (i, national)

    def verify_role(old, new):
        eligible(new)
        if old in bst:
            assert bst[new] * 10 <= bst[old] * 11 and stages[new] <= stages[old], (old, new)

    def group(level):
        return "inicio" if level <= 13 else "intermedio" if level <= 39 else "avanzado" if level <= 59 else "postgame"

    config = json.loads(args.config.read_text(encoding="utf-8-sig"))
    config.update(algorithm="wl-rand-gen5-9", catalog="", romRevision="")
    config.pop("itemsSha256", None)
    config["options"].update({"legendary": 0, "mythical": 0, "ultra": 0, "trainerSize": 3,
                              "trainerExtras": 2, "trainerDifficulty": 1})
    env = dict(os.environ, WL_BASE_PATCH=str(args.expansion.resolve()))
    counters = {str(m): {} for m in (0, 1)}
    stats = []

    def measure(mode, area, i, level):
        key = area + "/" + group(level)
        row = counters[str(mode)].setdefault(key, {"bst": Counter(), "etapa": Counter(), "nivel": Counter()})
        row["bst"][bst[i]] += 1
        row["etapa"][stages[i]] += 1
        row["nivel"][level] += 1

    with TemporaryDirectory(prefix="progresion-", dir=args.informe.parent) as temp:
        temp = Path(temp)
        settings, patch = temp / "config.json", temp / "semilla.g5rp"
        for index in range(args.semillas):
            for mode in (0, 1):
                config["options"]["progressive"] = mode
                settings.write_text(json.dumps(config), encoding="utf-8")
                seed = f"beta-progresion-{index + 1}"
                command = [
                    str(args.generador.resolve()), "generate", str(args.rom.resolve()), args.edicion,
                    seed, config["preset"], str(patch), str(settings),
                ]
                process = subprocess.run(command, env=env, capture_output=True)
                if process.returncode:
                    raise RuntimeError(process.stderr.decode(errors="replace") + process.stdout.decode(errors="replace"))
                with image(args.rom, patch) as rom:
                    starter_script = read(rom, "a/0/5/6")[854]
                    starters = [u16(starter_script, at) for at in (0x58B, 0x5C0, 0x5E2)]
                    actual_trainer, actual_wild = train(rom), wild(rom)
                assert len(set(starters)) == 3, starters
                for i in starters:
                    eligible(i)
                    if mode:
                        assert bst[i] <= 350 and stages[i] == 0, i
                    measure(mode, "iniciales", i, 5)
                assert actual_trainer.keys() == base_trainer.keys()
                assert len(actual_wild) == len(base_wild)
                for (old, _, low, high), (new, _, new_low, new_high) in zip(base_wild, actual_wild):
                    assert (low, high) == (new_low, new_high)
                    if not new:
                        assert not old
                        continue
                    eligible(new)
                    if mode:
                        verify_role(old, new)
                    measure(mode, "salvajes", new, high)
                for trainer, (battle_type, before) in base_trainer.items():
                    new_type, after = actual_trainer[trainer]
                    assert new_type == battle_type
                    count = len(before) if trainer in rivals else min(len(before), 3)
                    assert len(after) == min(6, count + (2 if trainer in important else 0)), trainer
                    ace = max(before[:count], key=lambda mon: mon[1])
                    for j, (new, level) in enumerate(after):
                        eligible(new)
                        old, old_level = before[j] if j < count else ace
                        assert level == old_level, trainer
                        if mode and not (trainer in rivals and j < count):
                            verify_role(old, new)
                        measure(mode, "entrenadores", new, level)
                manifest = json.loads(patch.with_suffix(".g5rp.json").read_text(encoding="utf-8"))
                stats.append({"semilla": seed, "progresion": mode, "iniciales": starters,
                              "sha256": manifest["patchSha256"]})
            if (index + 1) % 10 == 0:
                print(f"{args.edicion}: {index+1}/{args.semillas} semillas y controles", flush=True)
    for groups in counters.values():
        for row in groups.values():
            row["bst_maximo"] = max(row["bst"])
            row["bst_medio"] = round(sum(bst * n for bst, n in row["bst"].items()) / sum(row["bst"].values()), 2)
    args.informe.write_text(json.dumps(
        {"edicion": args.edicion, "semillas": stats, "distribucion": counters},
        ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"{args.edicion}: {args.semillas} semillas progresivas y {args.semillas} controles verificados")


if __name__ == "__main__":
    main()
