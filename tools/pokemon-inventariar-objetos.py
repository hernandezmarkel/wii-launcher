"""Contrasta G5IT con las identidades actuales y el alcance de objetos modernos."""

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

# Identidades del alcance de cierre con un uso en el motor del port. El resto de los
# objetos clave, los consumibles de captura de Let's Go y las mecánicas descartadas
# no se infieren a partir de la fecha o del número de PokeAPI.
ADDITIONAL = {
    "competitivos": ("weakness-policy", "assault-vest", "luminous-moss", "snowball", "safety-goggles",
                    "adrenaline-orb", "terrain-extender", "protective-pads", "electric-seed",
                    "psychic-seed", "misty-seed", "grassy-seed", "throat-spray", "eject-pack",
                    "blunder-policy", "room-service", "booster-energy", "mirror-herb"),
    "equipables": ("heavy-duty-boots", "utility-umbrella", "ability-shield", "clear-amulet",
                   "punching-glove", "covert-cloak", "loaded-dice", "fairy-feather"),
    "evolucion": ("whipped-dream", "sachet", "ice-stone", "strawberry-sweet", "love-sweet",
                 "berry-sweet", "clover-sweet", "flower-sweet", "star-sweet", "ribbon-sweet"),
    "consumibles": ("lumiose-galette", "shalour-sable", "big-malasada", "pewter-crunchies"),
    "cambio de forma": ("red-nectar", "yellow-nectar", "pink-nectar", "purple-nectar",
                      "rusted-sword", "rusted-shield"),
    "bayas": ("hopo-berry",),
}

FAMILY_SUPPORT = {
    "competitivos": ("Eventos de objetos equipados y efectos del combate.", "Alta", "Equipables tras implementar el efecto."),
    "equipables": ("Efectos pasivos, inmunidades y registro del objeto equipado.", "Alta", "Pool de equipables."),
    "consumibles": ("Uso desde la bolsa, curación de estados y mensaje.", "Baja", "Objetos consumibles."),
    "evolucion": ("Disparador de evolución, especies de destino y conservación en guardados.", "Alta",
                 "Pool de evolución condicionado por el método."),
    "cambio de forma": ("Forma persistente o de combate, datos propios y comprobación de especie.", "Alta",
                      "Solo tras verificar su efecto y la obtención."),
    "experiencia": ("Experiencia, subida de nivel, aprendizaje, evolución y consumo único.", "Alta", "Objetos consumibles."),
    "entrenamiento": ("Límites de EV o IV, cambios de estadísticas y persistencia.", "Alta", "Objetos consumibles."),
    "fosiles": ("Restauración de fósiles y selección de especie.", "Media", "Pool de fósiles."),
    "mascaras": ("Forma de Ogerpon, cambio de tipo y efecto de equipamiento.", "Alta", "Equipables tras verificar las formas."),
    "bayas": ("Activación por evento, consumo, equipamiento y registro.", "Media", "Pool de bayas y equipables."),
    "balls": ("Regla de captura, persistencia de la Poké Ball y arte de batalla.", "Alta", "Pool de Poké Balls."),
}


def existing(table_path, identity_path, api):
    table = table_path.read_bytes()
    if len(table) != 16 + 1024 * 8 or table[:5] not in (b"G5IT\x03", b"G5IT\x04", b"G5IT\x05"):
        raise ValueError(f"Se esperaba G5IT v3, v4 o v5 en {table_path}")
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


def spanish_text(csv_dir):
    with (csv_dir / "item_names.csv").open(encoding="utf-8-sig", newline="") as stream:
        names = {int(row["item_id"]): row["name"] for row in csv.DictReader(stream)
                 if row["local_language_id"] == "7"}
    descriptions = {}
    with (csv_dir / "item_flavor_text.csv").open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            if row["language_id"] != "7":
                continue
            item, version = int(row["item_id"]), int(row["version_group_id"])
            if item not in descriptions or version >= descriptions[item][0]:
                descriptions[item] = (version, " ".join(row["flavor_text"].split()))
    return names, descriptions


def catalog_rows(families, catalog, by_name, names, descriptions):
    seen = set()
    for family, identities in families.items():
        for name in identities:
            if name in seen:
                raise ValueError(f"Identidad repetida en el catálogo: {name}")
            seen.add(name)
            ids = catalog[name]
            current = by_name.get(name)
            row = {"familia": family, "canonico": name, "ids_pokeapi": ids,
                   "estado": "incorporado" if current else "pendiente",
                   "id_port": current[0] if current else None}
            if names is not None:
                label = next((names[ident] for ident in ids if ident in names), None)
                flavor = max((descriptions[ident] for ident in ids if ident in descriptions), default=(None, None))
                dependencies, difficulty, randomlocke = FAMILY_SUPPORT[family]
                row.update(nombre_es=label, efecto_descripcion_fuente=flavor[1], version_efecto=flavor[0],
                           referencia_icono=f"https://github.com/PokeAPI/sprites/blob/master/sprites/items/{name}.png",
                           icono_verificado=False, obtencion_port="Pendiente de integrar" if not current else "Consultar TESTS.md",
                           dependencias=dependencies, dificultad_estimada=difficulty, randomlocke_previsto=randomlocke)
            yield row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("objetos", type=Path, help="expansion.g5rp.objetos")
    parser.add_argument("identidades", type=Path, help="Inventario JSONL de los objetos preparados")
    parser.add_argument("pokeapi", type=Path, help="items.csv de las fuentes fijadas")
    parser.add_argument("salida", type=Path)
    parser.add_argument("--completo", action="store_true", help="Añade el alcance ampliado y sus metadatos")
    args = parser.parse_args()
    with args.pokeapi.open(encoding="utf-8-sig", newline="") as stream:
        api = {int(row["id"]): row for row in csv.DictReader(stream)}
    by_name = existing(args.objetos, args.identidades, api)
    catalog = {}
    for item_id, row in api.items():
        catalog.setdefault(row["identifier"], []).append(item_id)
    families = FAMILIES
    names = descriptions = None
    if args.completo:
        families = {key: FAMILIES.get(key, ()) + ADDITIONAL.get(key, ())
                    for key in dict.fromkeys((*FAMILIES, *ADDITIONAL))}
        names, descriptions = spanish_text(args.pokeapi.parent)
    rows = list(catalog_rows(families, catalog, by_name, names, descriptions))
    with args.salida.open("w", encoding="utf-8") as output:
        for row in rows:
            output.write(json.dumps(row, ensure_ascii=False) + "\n")
    pending = sum(row["estado"] == "pendiente" for row in rows)
    if args.completo:
        print(f"{len(by_name)} incorporados en G5IT. {pending} pendientes de {len(rows)} identidades del alcance ampliado.")
    else:
        print(f"{len(by_name)} incorporados en G5IT. {pending} pendientes en el primer lote de {len(rows)}.")


if __name__ == "__main__":
    main()
