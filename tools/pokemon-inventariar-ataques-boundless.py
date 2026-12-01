"""Inventaría las dependencias alcanzables del VM visual en una copia local de Boundless."""

import argparse
from collections import Counter, defaultdict
import hashlib
import importlib.util
import json
from pathlib import Path
import runpy
import struct


def read_rows(path):
    with path.open(encoding="utf-8-sig") as stream:
        return [json.loads(line) for line in stream]


def load_decoder(repository):
    path = repository / "tools/script/btlv_effvm_script.py"
    spec = importlib.util.spec_from_file_location("pokebw2_effvm", path)
    decoder = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(decoder)
    decoder.SOURCE = repository / "src/moveeffect/btlv_effvm.c"
    return decoder


def archives(rom, inventory, decoder):
    wanted = {"a/0/6/5", "a/0/6/6"}
    result = {}
    with rom.open("rb") as stream:
        for row in inventory:
            if row.get("clase") != "archivo" or row["ruta"] not in wanted:
                continue
            stream.seek(row["offset"])
            data = stream.read(row["bytes"])
            if hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise ValueError("El inventario de scripts corresponde a otra ROM.")
            result[row["ruta"]] = decoder.read_narc(data)
    return result


def reachable(decoder, data, names, first):
    if len(data) <= 4:
        return None
    variants, = struct.unpack_from("<I", data)
    if not 0 < variants <= 32 or 4 + 56 * variants >= len(data):
        return None
    script = decoder.Script(data, "", {}, names, first)
    if not script.trace(script.starts, (script.header_end, len(data))):
        return None
    return script


def boundless_format(data, bank):
    if data.startswith(b"B2MA"):
        return {"tipo": "B2MA", "version": int.from_bytes(data[4:6], "little")}
    # Un único inicio repetido y el comando 0x100 seguido de End.
    if (len(data) == 72 and data[:60] == struct.pack("<15I", 1, *([60] * 14))
            and data[60:62] == b"\x00\x01" and data[66:] == b"M\0\xff\xff\0\0"):
        member, = struct.unpack_from("<I", data, 62)
        payload = bank[member] if member < len(bank) else b""
        return {"tipo": "comando 0x100", "miembro_referido": member,
                "miembro_contiene_b2ma": payload.startswith(b"B2MA"),
                "sha256_recurso": hashlib.sha256(payload).hexdigest() if payload else None}
    return None


def b2ma_header(blob):
    """Valida la cabecera observada de B2MA v4 sin atribuir todavía sus secciones al VM."""
    if len(blob) < 0x48 or blob[:8] != b"B2MA\x04\x00\x03\x00":
        raise ValueError("Cabecera B2MA v4 inválida.")
    spans = (0x0C, 0x10, 0x24, 0x30, 0x34, 0x38, 0x3C, 0x40)
    offsets = {f"0x{at:02x}": struct.unpack_from("<I", blob, at)[0] for at in spans}
    if offsets["0x0c"] != 0x48 or any(value and (value < 0x48 or value >= len(blob)) for value in offsets.values()):
        raise ValueError("Desplazamiento fuera del miembro B2MA.")
    return {"bytes": len(blob), "sha256": hashlib.sha256(blob).hexdigest(),
            "version": 4, "desplazamientos": offsets}


def dependencies(decoder, banks, names, first, index):
    needed = [("a/0/6/5", index)]
    visited = set()
    unreadable = []
    effects = set()
    particles = set()
    sounds = set()
    backgrounds = set()
    palettes = set()
    actors = set()
    camera = []
    waits = []
    while needed:
        route, member = needed.pop()
        key = (route, member)
        if key in visited:
            continue
        visited.add(key)
        bank = banks[route]
        script = reachable(decoder, bank[member], names, first) if 0 <= member < len(bank) else None
        if script is None:
            unreadable.append(key)
            continue
        for offset, (opcode, args, _) in sorted(script.instructions.items()):
            name = names[opcode]
            fields = {field: value for (field, _), (_, value) in zip(decoder.COMMANDS[opcode][0], args)}
            for kind, value in args:
                if kind == "effect":
                    effects.add(value)
                    needed.append(("a/0/6/5", value) if value < first else ("a/0/6/6", value - first))
                elif kind == "se":
                    sounds.add(value)
            if "particle" in fields:
                particles.add(fields["particle"])
            if name == "LoadBg":
                backgrounds.add(fields["file"])
            if name == "BgPalAnim":
                palettes.add(fields["file"])
            if name == "ClactAdd":
                actors.add(fields["file"])
            source = {"ruta": route, "miembro": member, "offset": offset, "comando": name, "argumentos": fields}
            if name.startswith("Camera"):
                camera.append(source)
            if name.startswith("Wait"):
                waits.append(source)
    return {
        "scripts": sorted(visited),
        "scripts_no_decodificados": sorted(unreadable),
        "efectos": sorted(effects),
        "particulas": sorted(particles),
        "sonidos_se": sorted(sounds),
        "fondos": sorted(backgrounds),
        "paletas": sorted(palettes),
        "actores_de_celda": sorted(actors),
        "camara": camera,
        "esperas": waits,
    }


def port_animations(rom, patch, decoder):
    reader = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
    with reader["image"](rom, patch) as image:
        index = reader["file_id"](image, "a/0/6/5")
        bank = decoder.read_narc(reader["file_at"](image, index))
    # Sigue el selector de ataques del runtime. Los índices 560–600 son efectos de escena.
    by_body = defaultdict(list)
    for index, blob in enumerate(bank[1:560], 1):
        if blob:
            by_body[blob].append(index)
    rows = {}
    for index, blob in enumerate(bank[601:], 601):
        donors = by_body.get(blob, [])
        if not blob:
            state = "animación no disponible"
        elif donors:
            state = "animación donante de Gen V"
        else:
            state = "script distinto pendiente de identificar"
        rows[index] = {
            "estado": state,
            "sha256_script": hashlib.sha256(blob).hexdigest() if blob else None,
            "donantes_identicos": donors,
            "donante_resuelto_por_gen5": donors[0] if donors else None,
        }
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("inventario_nitro", type=Path)
    parser.add_argument("mapeo_movimientos", type=Path)
    parser.add_argument("pokebw2", type=Path, help="Clon local con el lector del VM visual de pokebw2")
    parser.add_argument("salida", type=Path)
    parser.add_argument("--port", nargs=3, action="append", default=[], metavar=("EDICION", "ROM", "G5RP"),
                        help="Contrasta el banco jugable de una edición. Puede repetirse.")
    parser.add_argument("--b2ma", type=Path, help="Inventario de cabeceras B2MA y sus envoltorios, independiente de la identidad.")
    args = parser.parse_args()
    decoder = load_decoder(args.pokebw2)
    first = decoder.effect_first()
    names = decoder.command_names()
    inventory = read_rows(args.inventario_nitro)
    banks = archives(args.rom, inventory, decoder)
    rows = read_rows(args.mapeo_movimientos)
    ports = {}
    counts_port = {}
    for edition, rom, patch in args.port:
        if edition in ports:
            parser.error(f"Edición repetida: {edition}")
        ports[edition] = port_animations(Path(rom), Path(patch), decoder)
        counts_port[edition] = Counter()
    particles = {r["id"]: r for r in inventory if r.get("clase") == "miembro" and r["ruta"] == "a/0/0/6"}
    bank = banks["a/0/6/5"]
    formats = Counter()
    wrappers = defaultdict(list)
    for index, blob in enumerate(bank):
        special = boundless_format(blob, bank)
        if special:
            formats[special["tipo"]] += 1
            if special["tipo"] == "comando 0x100":
                wrappers[special["miembro_referido"]].append(index)
    if args.b2ma:
        b2ma = {}
        for index, blob in enumerate(bank):
            if blob.startswith(b"B2MA"):
                b2ma[index] = dict(b2ma_header(blob), miembro=index, envoltorios=wrappers.get(index, []))
        if wrappers.keys() - b2ma.keys():
            raise ValueError("Un envoltorio 0x100 apunta a un miembro sin cabecera B2MA.")
        with args.b2ma.open("w", encoding="utf-8") as output:
            for entry in b2ma.values():
                output.write(json.dumps(entry, sort_keys=True) + "\n")
    counts = Counter()
    with args.salida.open("w", encoding="utf-8") as output:
        for row in rows:
            if row["estado"].startswith("script") and len(row["ids_boundless"]) == 1:
                index = row["ids_boundless"][0]
                if not 0 <= index < len(bank):
                    raise ValueError(f"Índice de script fuera de a/0/6/5: {index}")
                special = boundless_format(bank[index], bank)
                if special:
                    row["formato_boundless"] = special
                    if special["tipo"] == "B2MA":
                        special["scripts_que_referencian_el_recurso"] = wrappers[index]
                deps = dependencies(decoder, banks, names, first, index)
                row["dependencias_vm"] = deps
                deps["particulas_verificadas"] = [
                    {"id": i, "sha256": particles[i]["sha256"]}
                    for i in deps["particulas"] if i in particles and particles[i]["formato"] == " SPA"
                ]
                if special:
                    state = "formato de Boundless"
                elif deps["scripts_no_decodificados"]:
                    state = "decodificación parcial"
                else:
                    state = "alcanzables en VM estándar"
            else:
                state = "sin script enlazado"
            row["estado_dependencias"] = state
            counts[state] += 1
            if ports:
                row["animacion_port"] = {}
            for edition, animations in ports.items():
                entry = animations.get(row["id_port"], {"estado": "animación no disponible"})
                row["animacion_port"][edition] = entry
                counts_port[edition][entry["estado"]] += 1
            output.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")
    summary = {"movimientos": counts, "formatos_banco": formats}
    if ports:
        summary["animaciones_port"] = counts_port
    print(json.dumps(summary, sort_keys=True, ensure_ascii=False))


if __name__ == "__main__":
    main()
