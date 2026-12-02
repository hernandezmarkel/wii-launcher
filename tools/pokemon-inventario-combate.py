"""Reúne la cobertura documentada de habilidades, movimientos, objetos y mecánicas."""

import argparse
from collections import Counter
import json
from pathlib import Path


DOCS = Path(__file__).resolve().parents[1] / "docs" / "pokemon" / "bw2"


def rows(file):
    for line_no, line in enumerate((DOCS / file).read_text("utf-8-sig").splitlines(), 1):
        if line.startswith("|"):
            cells = [cell.strip() for cell in line.strip("|").split("|")]
            if cells[0].isdecimal():
                yield line_no, cells


def abilities():
    file = "INVENTARIO_HABILIDADES.md"
    for line, (ident, name, draw, effect, implementation, visual, black, white) in rows(file):
        yield dict(id=int(ident), name=name, draw=draw, expected=effect, status=implementation.split("·")[0].strip(),
                   implementation=implementation, visual=visual, black=black, white=white, file=file, line=line)


def moves():
    file = "INVENTARIO_MOVIMIENTOS.md"
    for line, (official, internal, name, status, detail) in rows(file):
        yield dict(id=int(internal), official=int(official), name=name, status=status, detail=detail, file=file, line=line)


def objects(identity, editions):
    document = [json.loads(line) for line in identity.read_text("utf-8-sig").splitlines()]
    ids = {row["objeto"]: row for row in document}
    for edition in editions:
        table = edition.read_bytes()
        if len(table) != 16 + 1024 * 8 or table[:5] != b"G5IT\x03":
            raise ValueError(f"G5IT v3 inválido: {edition}")
        active = {i: table[16 + i * 8] for i in range(1, 1024) if any(table[16 + i * 8:24 + i * 8])}
        if active != {row["objeto"]: row["cat"] for row in document}:
            raise ValueError(f"El inventario local no coincide con {edition}")
    for ident, row in sorted(ids.items()):
        yield dict(id=ident, canonical=row["canonico"], category=row["cat"],
                   status="Contrastar efecto individual y persistencia", evidence="Ver apartados de objetos de TESTS.md")


def mechanics():
    file = "MATRIZ_EXPANSION.md"
    for line, (phase, name, status, detail) in rows(file):
        yield dict(phase=phase, name=name, status=status, detail=detail, file=file, line=line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("identidades", type=Path)
    parser.add_argument("negro", type=Path, help="Auxiliar G5IT de Negro 2")
    parser.add_argument("blanco", type=Path, help="Auxiliar G5IT de Blanco 2")
    parser.add_argument("salida", type=Path)
    args = parser.parse_args()
    result = dict(habilidades=list(abilities()), movimientos=list(moves()),
                  objetos=list(objects(args.identidades, (args.negro, args.blanco))), mecanicas=list(mechanics()))
    if len({r["id"] for r in result["habilidades"]}) != 150 or len({r["id"] for r in result["movimientos"]}) != 275:
        raise ValueError("El alcance de los inventarios ha cambiado. Revisar filas e identificadores.")
    args.salida.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for category, entries in result.items():
        print(category, len(entries), dict(Counter(entry["status"] for entry in entries)))


if __name__ == "__main__":
    main()
