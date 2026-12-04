"""Extrae desde Boundless v1.0.4 los iconos nativos de las identidades pedidas, con los miembros y las huellas de
`candidatos-boundless.jsonl` (caracteres y paleta). Deja `<identidad>.4bpp` (544 bytes) en la salida, como
pokemon-extraer-iconos-semillas.py, para append-competitive y append-evolution. Una identidad sin miembro o con
otra huella se rechaza."""

import argparse
import hashlib
import json
import runpy
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("boundless", type=Path)
    parser.add_argument("candidatos", type=Path)
    parser.add_argument("salida", type=Path)
    parser.add_argument("identidades", nargs="+")
    args = parser.parse_args()
    rows = {}
    for line in args.candidatos.read_text(encoding="utf-8").splitlines():
        if line.strip():
            row = json.loads(line)
            rows[row["canonico"]] = row
    nds = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
    with nds["image"](args.boundless) as rom:
        bank = nds["narc"](nds["file_at"](rom, nds["file_id"](rom, "a/0/2/5")))
    graphics = {}
    for name in args.identidades:
        row = rows.get(name)
        if not row or not row.get("miembro"):
            parser.error(f"{name} no tiene miembro de Boundless")
        entry = int(row["miembro"])
        if entry + 1 >= len(bank):
            parser.error(f"El archivo gráfico de Boundless carece de {name}")
        chars, palette = bank[entry:entry + 2]
        if (hashlib.sha256(chars).hexdigest(), hashlib.sha256(palette).hexdigest()) != (
            tuple(row["sha256"])
        ):
            parser.error(f"Las huellas de {name} no corresponden a Boundless v1.0.4")
        graphics[name] = chars[0x30:0x230] + palette[0x28:0x48]
    args.salida.mkdir(parents=True, exist_ok=True)
    for name, art in graphics.items():
        (args.salida / f"{name}.4bpp").write_bytes(art)
        print(name, len(art))


if __name__ == "__main__":
    main()
