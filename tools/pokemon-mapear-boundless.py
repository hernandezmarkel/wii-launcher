"""Cruza metadatos locales de Boundless v1.0.4 con el catálogo de la expansión."""

import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import unicodedata


# Lecturas literales del banco 90 de v1.0.4. Para resolver un nombre
# abreviado también deben coincidir las seis estadísticas de la fila.
ABBREVIATIONS = {
    662: "Fletchindr", 740: "Crabmnable", 806: "Blacphalon",
    822: "Corvsquire", 823: "Corvknight", 847: "Barrskewda",
    851: "Centskorch", 855: "Poltegeist", 874: "Stonjorner",
    902: "Basculgion", 908: "Meowscrada", 931: "Squawkbily",
    941: "Kilwattrel", 947: "Bramblghst", 982: "Dudnsparce",
    986: "BruteBonnt", 987: "FluttrMane", 988: "SlithrWing",
    989: "SandShocks", 993: "IronJuglis", 1005: "RoarngMoon",
    1006: "IronValint", 1009: "WalkngWake", 1012: "Poltchgist",
    1016: "Fezandipti", 1020: "GougngFire", 1022: "IronBouldr",
}

BOUNDLESS_SHA256 = "8b97efdba76c707c024127e64f592efa21400c519dc68a172f8d890cf0227c1f"

# Contrastes visuales de v1.0.4. El índice por sí solo es insuficiente.
# Tatsugiri: color del individuo central con corona. Magearna: aros rojos
# y mitad inferior gris oscuro. Terapagos: caparazón y corona estelar.
VISUAL_FORMS = {
    (801, 28425): "magearna-mega",
    (978, 27565): "tatsugiri-droopy",
    (978, 27585): "tatsugiri-stretchy",
    (978, 27605): "tatsugiri-curly-mega",
    (978, 27625): "tatsugiri-droopy-mega",
    (978, 27645): "tatsugiri-stretchy-mega",
    (1024, 28685): "terapagos-terastal",
    (1024, 28705): "terapagos-stellar",
    # Cramorant: misma paleta; la presa se distingue por los píxeles del sprite de frente (miembro +0).
    # Contrastado el 01/12/2026: 26545 tiene 359 píxeles del amarillo de Pikachu (240,200,80) y 26525 solo 20,
    # con más grises azulados de Arrokuda.
    (845, 26525): "cramorant-gulping", (845, 26545): "cramorant-gorging",
    # Basculin: la raya azul es la forma nativa 1 de Gen V; el único bloque de forma de Boundless (forma 2)
    # no tiene ningún píxel azul y añade blancos y grises a la raya. Contrastado el 01/12/2026.
    (550, 25465): "basculin-white-striped",
    # Núcleos de Minior y plumajes de Squawkabilly: color dominante de la paleta normal (miembro +18)
    # en el orden de PokeAPI. Contrastado el 29/11/2026: rojo, naranja, amarillo, verde, celeste,
    # azul y violeta; azul, amarillo y gris claro.
    (774, 27245): "minior-red", (774, 27265): "minior-orange", (774, 27285): "minior-yellow",
    (774, 27305): "minior-green", (774, 27325): "minior-blue", (774, 27345): "minior-indigo",
    (774, 27365): "minior-violet",
    (931, 27445): "squawkabilly-blue-plumage", (931, 27465): "squawkabilly-yellow-plumage",
    (931, 27485): "squawkabilly-white-plumage",
}
TYPE_NAMES = ("normal", "fighting", "flying", "poison", "ground", "rock",
              "bug", "ghost", "steel", "fire", "water", "grass", "electric",
              "psychic", "ice", "dragon", "dark", "fairy")


def boundless_autoload(rom):
    """Lee la región de autocarga de la versión fijada de Boundless."""
    with rom.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != BOUNDLESS_SHA256:
            raise ValueError("La tabla de gráficos solo se ha comprobado en Boundless v1.0.4.")
        stream.seek(0x20)
        offset, _, load, size = struct.unpack("<4I", stream.read(16))
        stream.seek(offset)
        raw = stream.read(size)

    params = raw.index(struct.pack("<II", 0xDEC00621, 0x2106C0DE)) - 28
    start, end, autoload, _, _, compressed_end = struct.unpack_from("<6I", raw, params)
    compressed_end -= load
    packed, extra = struct.unpack_from("<II", raw, compressed_end - 8)
    footer = packed >> 24
    prefix = compressed_end - (packed & 0xFFFFFF)
    cursor = compressed_end - footer
    if not (0 <= prefix < cursor < compressed_end <= len(raw) and 0 < extra < 2**20):
        raise ValueError("Pie BLZ fuera de rango.")

    image = bytearray(compressed_end + extra)
    image[:prefix] = raw[:prefix]
    write = len(image)
    while write > prefix:
        cursor -= 1
        flags = raw[cursor]
        for bit in range(7, -1, -1):
            if write == prefix:
                break
            if flags & (1 << bit):
                cursor -= 2
                descriptor, = struct.unpack_from("<H", raw, cursor)
                count, distance = (descriptor >> 12) + 3, (descriptor & 0xFFF) + 3
                if count > write - prefix or write - 1 + distance >= len(image):
                    raise ValueError("Referencia BLZ fuera de rango.")
                for _ in range(count):
                    write -= 1
                    image[write] = image[write + distance]
            else:
                cursor -= 1
                write -= 1
                image[write] = raw[cursor]
            if cursor < prefix:
                raise ValueError("Flujo BLZ truncado.")
    image.extend(raw[compressed_end:])

    at = autoload - load
    for pos in range(start - load, end - load, 16):
        destination, length = struct.unpack_from("<2I", image, pos)
        if destination == 0x021FD080:
            return image[at:at + length]
        at += length
    raise ValueError("Bloque autoload con las referencias gráficas ausente.")


def sprite_references(rom):
    """Resuelve los índices que usa el cargador gráfico de Boundless 1.0.4."""
    destination = 0x021FD080
    region = boundless_autoload(rom)
    table, = struct.unpack_from("<I", region, 0x21FD0BC - destination)
    first_id, first_group = struct.unpack_from("<iI", region, 0x21FD210 - destination)
    references = {(id_, 0): first_group + 20 * (id_ + first_id)
                  for id_ in range(-first_id, -first_id + 376)}
    form_cries = {}
    for record in range(307):
        species, form, group, _, _, cry, _ = struct.unpack_from(
            "<7H", region, table - destination + record * 14)
        references[(species, form)] = group
        if cry != 0xffff:
            form_cries[(species, form)] = cry
    return references, form_cries


def read_jsonl(path):
    with path.open(encoding="utf-8-sig") as stream:
        for line in stream:
            yield json.loads(line)


def write_jsonl(path, rows):
    with path.open("w", encoding="utf-8") as stream:
        for row in rows:
            stream.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")


def canonical_name(name):
    name = name.replace("♀", "female").replace("♂", "male").casefold()
    return "".join(c for c in unicodedata.normalize("NFKD", name) if c.isalnum())


def by_name(rows):
    names = defaultdict(list)
    for row in rows:
        if key := canonical_name(row["nombre"]):
            names[key].append(row["id"])
    return names


def archive_members(inventory, archive):
    return {row["id"]: row for row in inventory
            if row["clase"] == "miembro" and row["ruta"] == archive}


def sprite_blocks(gfx):
    """Detecta la estructura completa de cada bloque sin asumir el ID de especie."""
    expected = {0: "RGCN", 2: "RGCN", 4: "RECN", 5: "RNAN", 6: "RCMN", 7: "RAMN",
                9: "RGCN", 11: "RGCN", 13: "RECN", 14: "RNAN", 15: "RCMN", 16: "RAMN",
                18: "RLCN", 19: "RLCN"}
    for start in sorted(gfx):
        if not all(gfx.get(start + rel, {}).get("formato") == kind
                   for rel, kind in expected.items()):
            continue
        yield {
            "miembro_inicial": start,
            "registrados": [gfx[start + rel]["sha256"] for rel in range(20)],
            "frontal_femenino": gfx[start + 3]["bytes"] != 0,
            "trasero_femenino": gfx[start + 12]["bytes"] != 0,
            "paleta_normal": start + 18,
            "paleta_variocolor": start + 19,
        }


def map_species(csv_dir, names, records):
    with (csv_dir / "pokemon_species.csv").open(encoding="utf-8", newline="") as stream:
        canonical = {int(row["id"]): row["identifier"] for row in csv.DictReader(stream)}
    stats = defaultdict(dict)
    with (csv_dir / "pokemon_stats.csv").open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            stats[int(row["pokemon_id"])][int(row["stat_id"])] = int(row["base_stat"])
    with (csv_dir / "pokemon_species_names.csv").open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            if row["local_language_id"] != "9":
                continue
            national = int(row["pokemon_species_id"])
            if national not in canonical:
                continue
            abbreviation = ABBREVIATIONS.get(national)
            key = canonical_name(abbreviation or row["name"])
            matches = names.get(key, [])
            # Para las especies originales, el número y el nombre coinciden
            # y la comprobación excluye copias de la especie en índices extra.
            if national <= 649 and national in matches:
                matches = [national]
            expected = [stats[national].get(stat) for stat in (1, 2, 3, 6, 4, 5)]
            candidates = []
            for idx in matches:
                record = records.get(idx, {})
                if "numero_formas" not in record:
                    continue
                candidates.append({
                    "id_boundless": idx,
                    "fila_formas": record["fila_formas"],
                    "desplazamiento_sprite": record["desplazamiento_sprite"],
                    "numero_formas": record["numero_formas"],
                    "formas_solo_paleta": record["formas_solo_paleta"],
                    "estadisticas_coinciden": record["estadisticas_base"] == expected,
                })
            if len(candidates) == 1:
                state = "confirmado por nombre"
                if abbreviation:
                    state = ("confirmado por abreviatura y estadísticas" if candidates[0]["estadisticas_coinciden"]
                             else "abreviatura pendiente de contraste")
            else:
                state = "ambiguo" if candidates else "sin correspondencia"
            yield {
                "nacional": national, "canonico": canonical[national], "nombre": row["name"],
                "estado": state, "abreviatura": abbreviation,
                "candidatos": candidates,
            }


def form_catalog(csv_dir):
    by_national = defaultdict(list)
    with (csv_dir / "pokemon.csv").open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            if row["is_default"] == "0":
                by_national[int(row["species_id"])].append(row)
    stats = defaultdict(dict)
    with (csv_dir / "pokemon_stats.csv").open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            stats[int(row["pokemon_id"])][int(row["stat_id"])] = int(row["base_stat"])
    types = defaultdict(dict)
    with (csv_dir / "pokemon_types.csv").open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            types[int(row["pokemon_id"])][int(row["slot"])] = int(row["type_id"]) - 1
    for rows in by_national.values():
        for row in rows:
            id_ = int(row["id"])
            row["estadisticas"] = [stats[id_].get(n) for n in (1, 2, 3, 6, 4, 5)]
            first = types[id_].get(1)
            row["tipos"] = [first, types[id_].get(2, first)]
    return by_national


def map_forms(catalog, species, records, references, groups):
    national_by_id = {row["candidatos"][0]["id_boundless"]: row["nacional"]
                      for row in species if row["estado"].startswith("confirmado")}
    for (internal, form), sprite in sorted(references.items()):
        if not form:
            continue
        national = national_by_id.get(internal)
        first_row = records.get(internal, {}).get("fila_formas", 0)
        dex_row = first_row + form - 1 if first_row else None
        details = records.get(dex_row, {})
        matches = [row for row in catalog.get(national, ())
                   if details.get("estadisticas_base") == row["estadisticas"]]
        state = "candidato único por estadísticas"
        by_type = [r for r in matches if r["tipos"] == details.get("tipos")]
        if by_type:
            matches = by_type
            state = "candidato único por estadísticas y tipos"
        names = [row["identifier"] for row in matches]
        # Boundless no tiene formas Gigamax ni totémicas: si queda otra identidad, se descartan.
        kept = [n for n in names if "-gmax" not in n and "totem" not in n]
        if kept and len(kept) < len(names):
            names = kept
        if national == 718 and set(names) == {"zygarde-10", "zygarde-10-power-construct"}:
            abilities = details.get("habilidades_byte_bajo")
            if abilities == [188, 188, 188]:
                names = ["zygarde-10"]
                state = "distinguido por Rompeaura"
            elif abilities == [211, 211, 211]:
                names = ["zygarde-10-power-construct"]
                state = "distinguido por Agrupamiento"
        visual = VISUAL_FORMS.get((national, sprite))
        if visual and (visual in names or national == 1024 and not names):
            names = [visual]
            state = "contraste visual en la copia v1.0.4"
        if not names and national == 773:
            types = details.get("tipos", [])
            if len(types) == 2 and types[0] == types[1] and 0 < types[0] < len(TYPE_NAMES):
                names = ["silvally-" + TYPE_NAMES[types[0]]]
                state = "resuelto por tipo de disco"
        if not names:
            state = "sin candidato por estadísticas"
        elif len(names) != 1:
            state = "ambiguo por estadísticas"
        yield {"nacional": national, "id_boundless": internal, "forma_boundless": form,
               "fila_personal": dex_row, "miembro_inicial": sprite, "bloque_completo": sprite in groups,
               "estado_identidad": state, "identidades_candidatas": names}


def extra_forms():
    """Formas regionales y alternativas que añade expand, leídas de extra_form() en expansion.cpp."""
    source = Path(__file__).resolve().parent.parent / "pokemon" / "random" / "src" / "expansion.cpp"
    text = source.read_text(encoding="utf-8")
    body = text[text.index("static bool extra_form("):]
    body = body[body.index("kExtra{"):body.index("};", body.index("kExtra{"))]
    return set(re.findall(r'"([a-z0-9-]+)"', body))


def target_forms(catalog, records):
    """Resuelve las filas del destino con el orden y los datos que usa expand."""
    battle_forms = {"zygarde-complete", "palafin-hero", "morpeko-hangry"} | extra_forms()
    for national, rows in sorted(catalog.items()):
        if not (1 <= national <= 1025):
            continue
        internal = national if national <= 649 else national + 106
        base = records.get(internal, {})
        first = base.get("fila_formas", 0)
        count = base.get("numero_formas", 0)
        if not first or count <= 1 or base.get("formas_solo_paleta"):
            continue
        extras = extra_forms()
        # Mismo orden que expand: megas y formas de combate primero, las formas añadidas después.
        added = [r for r in rows if "-mega" in r["identifier"] or r["identifier"] in battle_forms - extras]
        added += [r for r in rows if r["identifier"] in extras and "-mega" not in r["identifier"]]
        added_start = base["desplazamiento_sprite"] >= 447  # primera especie virtual de la expansión
        actual = [records.get(first + i, {}) for i in range(count - 1)]
        native = 0
        if added_start:
            # Las especies con formas nativas de Gen V conservan esas filas al principio del bloque reubicado.
            native = count - 1 - len(added)
            if native < 0 or not all(
                expected["estadisticas"] == personal.get("estadisticas_base")
                and [18 if t == 17 else t for t in expected["tipos"]] == personal.get("tipos")
                for expected, personal in zip(added, actual[native:])
            ):
                continue
            matches = [[] for _ in range(native)] + [[row] for row in added]
        else:
            # Las formas antiguas no siguen el orden de exportación de PokeAPI.
            matches = [[r for r in rows if r["estadisticas"] == personal.get("estadisticas_base")
                        and r["tipos"] == personal.get("tipos")] for personal in actual]
        for i, options in enumerate(matches):
            if len(options) == 1:
                yield options[0]["identifier"], {
                    "especie_destino": internal, "forma_destino": i + 1,
                    "sha256_base_destino": base["sha256"], "sha256_forma_destino": actual[i]["sha256"],
                }


def bind_target_forms(sprites, catalog, records):
    candidates = defaultdict(list)
    for name, binding in target_forms(catalog, records):
        candidates[name].append(binding)
    source = defaultdict(list)
    for row in sprites:
        if row["forma_boundless"] and len(row["identidades_candidatas"]) == 1:
            source[row["identidades_candidatas"][0]].append(row)
    for names in source.values():
        if len(names) != 1:
            continue
        row = names[0]
        name, = row["identidades_candidatas"]
        if len(candidates.get(name, ())) != 1 or not all("b2st" in view for view in row["vistas"]):
            continue
        row["canonico"] = name
        row["destino"] = candidates[name][0]
    return candidates


def animation_views(gfx, start):
    for view, offset in (("frontal", 8), ("trasera", 17)):
        resource = gfx[start + offset]
        row = {"vista": view, "miembro_geometria": start + offset,
               "sha256_geometria": resource["sha256"]}
        if resource.get("extension") != "B2ST":
            row["estado"] = "sin extensión B2ST"
        elif resource.get("estructura_b2st_valida"):
            row["estado"] = "B2ST validado como datos"
            row["b2st"] = {key: resource[key] for key in (
                "version_b2st", "ancho_fotograma_b2st", "alto_fotograma_b2st",
                "bytes_fotograma_b2st", "fotogramas_b2st",
                "duracion_b2st_unidades", "sha256_fotogramas_b2st", "secuencia_b2st")}
        else:
            row["estado"] = "B2ST inválido"
        yield row


def sprite_inventory(gfx, blocks, species, forms):
    groups = {block["miembro_inicial"]: block for block in blocks}
    for row in species:
        if not row["estado"].startswith("confirmado"):
            continue
        candidate = row["candidatos"][0]
        start = candidate.get("miembro_inicial")
        if start in groups:
            yield dict(groups[start], nacional=row["nacional"], canonico=row["canonico"],
                       id_boundless=candidate["id_boundless"], forma_boundless=0,
                       estado_identidad=row["estado"], vistas=list(animation_views(gfx, start)))
    for row in forms:
        start = row["miembro_inicial"]
        if start in groups:
            yield dict(groups[start], **row, vistas=list(animation_views(gfx, start)))


def resolve_meowstic(sprites):
    names = ["meowstic-male-mega", "meowstic-female-mega"]
    pair = [row for row in sprites if row.get("identidades_candidatas") == names]
    if len(pair) == 2 and pair[0]["registrados"] == pair[1]["registrados"]:
        for row, name in zip(pair, names):
            row["identidades_candidatas"] = [name]
            row["estado_identidad"] = "recursos idénticos en ambas megaformas de Meowstic"


def map_moves(project_inventory, catalog, names, scripts, vanilla):
    hashes = defaultdict(list)
    for idx, member in vanilla.items():
        if member["bytes"] > 4:
            hashes[member["sha256"]].append(idx)
    moves = {row["num"]: (key, row["name"]) for key, row in catalog.items()
             if not row.get("isZ") and not row.get("isMax")}
    for line in project_inventory.read_text(encoding="utf-8").splitlines():
        row = re.match(r"^\|\s*(\d+)\s*\|\s*(\d+)\s*\|\s*([^|]+)\|", line)
        if not row:
            continue
        official, target, spanish = row.groups()
        national = int(official)
        key, english = moves.get(national, ("", ""))
        matches = names.get(canonical_name(english), [])
        if national in matches:
            matches = [national]
        resource = scripts.get(matches[0]) if len(matches) == 1 else None
        vanilla_ids = hashes.get(resource["sha256"], []) if resource else []
        if len(matches) > 1:
            state = "identidad ambigua"
        elif not resource or resource["bytes"] <= 4:
            state = "sin script localizado"
        elif vanilla_ids:
            state = "script idéntico al original"
        else:
            state = "script distinto, dependencias por resolver"
        yield {
            "numero": national, "id_port": int(target), "nombre": spanish.strip(),
            "canonico": key, "nombre_ingles": english, "ids_boundless": matches,
            "estado": state, "miembros_base_identicos": vanilla_ids,
            "sha256_script": resource["sha256"] if resource else None,
        }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("analysis", type=Path, help="Carpeta del inventario NitroFS y bancos de nombres")
    parser.add_argument("csv_dir", type=Path, help="CSV fijados de PokeAPI")
    parser.add_argument("moves_json", nargs="?", type=Path, help="Catálogo fijado de Showdown")
    parser.add_argument("project_inventory", nargs="?", type=Path, help="Inventario de movimientos del proyecto")
    parser.add_argument("vanilla_scripts", nargs="?", type=Path, help="Inventario a/0/6/5 de la ROM de referencia")
    parser.add_argument("--rom", type=Path, help="Copia v1.0.4 para resolver los bloques de sprites")
    parser.add_argument("--destino-personal", type=Path, help="Inventario personal de la expansión de destino")
    args = parser.parse_args()
    move_inputs = (args.moves_json, args.project_inventory, args.vanilla_scripts)
    if any(move_inputs) and not all(move_inputs):
        parser.error("El inventario de movimientos requiere los tres archivos de referencia.")
    root = args.analysis
    inventory = list(read_jsonl(root / "inventario-nitro.jsonl"))
    if inventory[0].get("codigo") != "IMWE":
        parser.error("El inventario no corresponde al código IMWE.")

    gfx = archive_members(inventory, "a/0/0/4")
    records = archive_members(inventory, "a/0/1/6")
    species_names = by_name(read_jsonl(root / "nombres-90.jsonl"))

    blocks = list(sprite_blocks(gfx))
    groups = {block["miembro_inicial"] for block in blocks}
    species = sorted(map_species(args.csv_dir, species_names, records), key=lambda row: row["nacional"])
    moves = []
    if all(move_inputs):
        scripts = archive_members(inventory, "a/0/6/5")
        vanilla = archive_members(read_jsonl(args.vanilla_scripts), "a/0/6/5")
        move_names = by_name(read_jsonl(root / "nombres-403.jsonl"))
        catalog = json.loads(args.moves_json.read_text(encoding="utf-8-sig"))
        moves = list(map_moves(args.project_inventory, catalog, move_names, scripts, vanilla))
        write_jsonl(root / "mapeo-movimientos.jsonl", moves)
    forms = []
    sprites = []
    bindings = {}
    if args.rom:
        references, form_cries = sprite_references(args.rom)
        for row in species:
            for candidate in row["candidatos"]:
                internal = candidate["id_boundless"]
                sprite = references.get((internal, 0), internal * 20 if 1 <= internal <= 649 else None)
                candidate["miembro_inicial"] = sprite
                candidate["bloque_completo"] = sprite in groups
        catalog = form_catalog(args.csv_dir)
        forms = list(map_forms(catalog, species, records, references, groups))
        sprites = list(sprite_inventory(gfx, blocks, species, forms))
        for row in sprites:
            species_id, form = row["id_boundless"], row["forma_boundless"]
            if form == 0 and 710 <= species_id <= 1085:
                row["grito_boundless"] = species_id + 1580
            elif (species_id, form) in form_cries:
                row["grito_boundless"] = form_cries[species_id, form]
        resolve_meowstic(sprites)
        by_member = {row["miembro_inicial"]: row for row in sprites if row["forma_boundless"]}
        for row in forms:
            sprite = by_member.get(row["miembro_inicial"])
            if sprite:
                row.update(identidades_candidatas=sprite["identidades_candidatas"],
                           estado_identidad=sprite["estado_identidad"])
        write_jsonl(root / "mapeo-formas.jsonl", forms)
        if args.destino_personal:
            target = archive_members(read_jsonl(args.destino_personal), "a/0/1/6")
            bindings = bind_target_forms(sprites, catalog, target)
            used = {row["canonico"]: row for row in sprites if row.get("destino")}
            available = defaultdict(list)
            for row in forms:
                for name in row["identidades_candidatas"]:
                    available[name].append(row["miembro_inicial"])
            write_jsonl(root / "cobertura-formas-destino.jsonl", (
                {"canonico": name, "destinos": bindings.get(name, []),
                 "recursos_candidatos": available[name],
                 "estado": ("asignado" if name in used else
                            "sin destino identificado" if name not in bindings else
                            "identidad no resuelta" if available[name] else "sin bloque identificado")}
                for name in sorted(bindings.keys() | available.keys())
            ))
        write_jsonl(root / "inventario-sprites.jsonl", sprites)
    write_jsonl(root / "bloques-pokegra.jsonl", blocks)
    write_jsonl(root / "mapeo-especies.jsonl", species)
    print(json.dumps({
        "bloques_pokegra": len(blocks),
        "formas_en_tabla": len(forms),
        "formas_bloque_completo": sum(row["bloque_completo"] for row in forms),
        "formas_con_destino": sum(bool(row.get("destino")) for row in sprites),
        "megas_con_destino": sum(bool(row.get("destino")) and "-mega" in row["canonico"] for row in sprites),
        "bloques_vinculados_a_especie_o_forma": len(sprites),
        "especies_650_1025": Counter(row["estado"] for row in species if 650 <= row["nacional"] <= 1025),
        "movimientos": Counter(row["estado"] for row in moves),
    }, sort_keys=True, ensure_ascii=False))


if __name__ == "__main__":
    main()
