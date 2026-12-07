"""Contrasta textos de movimientos y el inventario del paquete local de Gen5."""

import argparse
import json
from pathlib import Path
import re
import runpy


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("g5rp", type=Path)
    parser.add_argument("informe", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    decoder = runpy.run_path(str(root / "pokemon-auditar-iconos.py"))
    image, narc, file_at, file_id, labels = [
        decoder[name] for name in ("image", "narc", "file_at", "file_id", "labels")
    ]
    text = (root.parent / "docs/pokemon/bw2/INVENTARIO_MOVIMIENTOS.md").read_text(encoding="utf-8")
    modern = {int(i) for i in re.findall(r"^\|\s*\d+\s*\|\s*(\d+)\s*\|", text, re.MULTILINE)}
    assert len(modern) == 275, f"El inventario tiene {len(modern)} IDs modernos"
    expected = set(range(1, 560)) | modern

    def entry(bank, i):
        return bank[i].strip() if i < len(bank) else ""

    def usable(value):
        return value not in ("", "-", "---", "???") and "\ufffd" not in value and "\0" not in value

    with image(args.rom, args.g5rp) as rom:
        game = bytes(rom[12:16]).decode("ascii")
        files = narc(file_at(rom, file_id(rom, "a/0/0/2")))
        moves = narc(file_at(rom, file_id(rom, "a/0/2/1")))
    names, uppercase, descriptions, uses = (labels(files[i]) for i in (403, 488, 402, 16))
    problems = {"ids_invalidos": [], "nombres_invalidos": [], "mayusculas_invalidas": [],
                "descripciones_ausentes": [], "mensajes_incoherentes": [],
                "nombres_de_16_o_mas": [], "abreviaturas_conocidas": []}
    for i in sorted(expected):
        name = entry(names, i)
        if i >= len(moves) or len(moves[i]) < 18:
            problems["ids_invalidos"].append(i)
        if not usable(name):
            problems["nombres_invalidos"].append(i)
        if not usable(entry(uppercase, i)):
            problems["mayusculas_invalidas"].append(i)
        if not usable(entry(descriptions, i)):
            problems["descripciones_ausentes"].append(i)
        if i in modern:
            for variant in range(3):
                # Los mensajes de uso llevan códigos de control con NUL; basta con que nombren el movimiento.
                message = entry(uses, i*3+variant)
                if "�" in message or name.casefold() not in message.casefold():
                    problems["mensajes_incoherentes"].append([i, variant])
        if len(name) >= 16:
            problems["nombres_de_16_o_mas"].append([i, name])
    if entry(names, 632) == "Tormenta de Diam":
        problems["abreviaturas_conocidas"].append([632, "Tormenta de Diamantes"])
    args.informe.parent.mkdir(parents=True, exist_ok=True)
    args.informe.write_text(json.dumps(
        {"edicion": game, "originales": 559, "modernos": len(modern), **problems},
        indent=2, ensure_ascii=False), newline="\n", encoding="utf-8")
    print(game, {key: len(rows) for key, rows in problems.items()})
    return int(any(problems[key] for key in ("ids_invalidos", "nombres_invalidos", "mayusculas_invalidas",
                  "mensajes_incoherentes")))


if __name__ == "__main__":
    raise SystemExit(main())
