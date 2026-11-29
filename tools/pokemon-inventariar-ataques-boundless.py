"""Inventaría las dependencias alcanzables del VM visual en una copia local de Boundless."""

import argparse
from collections import Counter, defaultdict
import hashlib
import importlib.util
import json
from pathlib import Path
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("inventario_nitro", type=Path)
    parser.add_argument("mapeo_movimientos", type=Path)
    parser.add_argument("pokebw2", type=Path, help="Clon local con el lector del VM visual de pokebw2")
    parser.add_argument("salida", type=Path)
    args = parser.parse_args()
    decoder = load_decoder(args.pokebw2)
    first = decoder.effect_first()
    names = decoder.command_names()
    inventory = read_rows(args.inventario_nitro)
    banks = archives(args.rom, inventory, decoder)
    rows = read_rows(args.mapeo_movimientos)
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
            output.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")
    print(json.dumps({"movimientos": counts, "formatos_banco": formats}, sort_keys=True, ensure_ascii=False))


if __name__ == "__main__":
    main()
