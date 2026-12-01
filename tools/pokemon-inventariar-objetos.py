"""Contrasta G5IT con las identidades actuales y el primer lote V2 de objetos pendientes."""

import argparse
import csv
import json
from pathlib import Path


FAMILIES = {
    "experiencia": ("exp-candy-xs", "exp-candy-s", "exp-candy-m", "exp-candy-l", "exp-candy-xl"),
    "entrenamiento": ("health-mochi", "muscle-mochi", "resist-mochi", "genius-mochi", "clever-mochi",
                      "swift-mochi", "fresh-start-mochi", "bottle-cap", "gold-bottle-cap"),
    "fosiles": ("jaw-fossil", "sail-fossil", "fossilized-bird", "fossilized-fish", "fossilized-drake",
                "fossilized-dino"),
    "mascaras": ("teal-mask", "wellspring-mask", "hearthflame-mask", "cornerstone-mask"),
    "evolucion": ("tart-apple", "sweet-apple", "syrupy-apple", "cracked-pot", "chipped-pot",
                  "unremarkable-teacup", "masterpiece-teacup", "galarica-cuff", "galarica-wreath",
                  "auspicious-armor", "malicious-armor", "leaders-crest", "linking-cord",
                  "black-augurite", "peat-block", "metal-alloy"),
    "bayas": ("roseli-berry", "kee-berry", "maranga-berry"),
    "balls": ("beast-ball",),
}


def existing(table_path, identity_path, api):
    table = table_path.read_bytes()
    if len(table) != 16 + 1024 * 8 or table[:5] != b"G5IT\x03":
        raise ValueError(f"Se esperaba G5IT v3 en {table_path}")
    records = [json.loads(line) for line in identity_path.read_text(encoding="utf-8-sig").splitlines()]
    active = {i: table[16 + i * 8] for i in range(1, 1024) if any(table[16 + i * 8:24 + i * 8])}
    if len(records) != len(active) or {row["objeto"] for row in records} != active.keys():
        raise ValueError("El inventario de identidades no cubre exactamente los objetos activos de G5IT.")
    by_name = {}
    for row in records:
        name, port_id, api_id = row["canonico"], row["objeto"], row["pokeapi"]
        if active[port_id] != row["cat"] or api[api_id]["identifier"] != name or name in by_name:
            raise ValueError(f"Identidad de objeto discrepante o repetida: {row}")
        by_name[name] = (port_id, api_id)
    return by_name


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("objetos", type=Path, help="expansion.g5rp.objetos")
    parser.add_argument("identidades", type=Path, help="Inventario JSONL de los objetos preparados")
    parser.add_argument("pokeapi", type=Path, help="items.csv de las fuentes fijadas")
    parser.add_argument("salida", type=Path)
    args = parser.parse_args()
    with args.pokeapi.open(encoding="utf-8-sig", newline="") as stream:
        api = {int(row["id"]): row for row in csv.DictReader(stream)}
    by_name = existing(args.objetos, args.identidades, api)
    catalog = {}
    for item_id, row in api.items():
        catalog.setdefault(row["identifier"], []).append(item_id)
    pending = 0
    with args.salida.open("w", encoding="utf-8") as output:
        for family, names in FAMILIES.items():
            for name in names:
                # El ID canónico puede aparecer en más de un registro de juegos en PokeAPI.
                ids = catalog[name]
                current = by_name.get(name)
                pending += current is None
                row = {"familia": family, "canonico": name, "ids_pokeapi": ids,
                       "estado": "incorporado" if current else "pendiente",
                       "id_port": current[0] if current else None}
                output.write(json.dumps(row, ensure_ascii=False) + "\n")
    print(f"{len(by_name)} incorporados en G5IT. {pending} pendientes en el primer lote de {sum(map(len, FAMILIES.values()))}.")


if __name__ == "__main__":
    main()
