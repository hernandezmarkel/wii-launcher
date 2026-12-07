"""Genera semillas repetibles y compara los premios reales en el NARC de entrenadores."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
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
    parser.add_argument("--semillas", type=int, default=20)
    args = parser.parse_args()
    args.informe.parent.mkdir(parents=True, exist_ok=True)
    decoder = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
    image, narc, file_at, file_id, u16 = [
        decoder[name] for name in ("image", "narc", "file_at", "file_id", "u16")
    ]

    def read(rom, name):
        return narc(file_at(rom, file_id(rom, name)))

    def trainer_rewards(rom):
        return {
            i: u16(row, 18)
            for i, row in enumerate(read(rom, "a/0/9/1"))
            if len(row) == 20 and row[3]
        }

    with image(args.rom) as rom:
        original_items = read(rom, "a/0/2/4")
        keys = {
            i for i, row in enumerate(original_items)
            if len(row) >= 10 and (u16(row, 8) >> 7) & 15 == 4
        }
    with image(args.rom, args.expansion) as rom:
        original = trainer_rewards(rom)
        items = read(rom, "a/0/2/4")

    config = json.loads(args.config.read_text(encoding="utf-8-sig"))
    config.update(algorithm="wl-rand-gen5-9", catalog="", romRevision="")
    config.pop("itemsSha256", None)
    config["options"].update({"gifts": 1})
    env = dict(os.environ, WL_BASE_PATCH=str(args.expansion.resolve()))
    distributions = {str(i): Counter() for i, reward in original.items() if reward}
    stats = []
    with TemporaryDirectory(prefix="premios-", dir=args.informe.parent) as temp:
        temp = Path(temp)
        settings, patch = temp / "config.json", temp / "semilla.g5rp"
        for index in range(args.semillas + 1):
            gifts_on = index < args.semillas
            config["options"]["gifts"] = int(gifts_on)
            settings.write_text(json.dumps(config), encoding="utf-8")
            seed = f"beta-premios-{index + 1}" if gifts_on else "beta-premios-1"
            command = [
                str(args.generador.resolve()), "generate", str(args.rom.resolve()), args.edicion,
                seed, config["preset"], str(patch), str(settings),
            ]
            subprocess.run(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True)
            manifest = json.loads(patch.with_suffix(".g5rp.json").read_text(encoding="utf-8"))
            with image(args.rom, patch) as rom:
                actual = trainer_rewards(rom)
            assert actual.keys() == original.keys()
            changed = 0
            for trainer, before in original.items():
                after = actual[trainer]
                if not before or before in keys or not gifts_on:
                    assert after == before, (seed, trainer, after, before)
                if after != before:
                    assert 0 < after < len(items) and len(items[after]) >= 10, (trainer, after)
                    assert ((u16(items[after], 8) >> 7) & 15) in (0, 1, 2, 3, 5), (trainer, after)
                    changed += 1
                if before and gifts_on:
                    distributions[str(trainer)][after] += 1
            if gifts_on:
                assert changed, f"No se modificó ningún premio para {seed}"
            stats.append({"semilla": seed, "regalos": gifts_on, "cambios": changed,
                          "sha256": manifest["patchSha256"]})
    varying = sum(len(counts) > 1 for counts in distributions.values())
    assert varying, "Sin variación en todas las semillas"
    args.informe.write_text(json.dumps(
        {"edicion": args.edicion, "premios_distintos": varying, "semillas": stats,
         "distribucion": distributions}, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"{args.edicion}: {varying} entrenadores con variación en {args.semillas} semillas")


if __name__ == "__main__":
    main()
