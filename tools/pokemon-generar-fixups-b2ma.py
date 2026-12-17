#!/usr/bin/env python3
"""Genera boundless-anim-fixups.inc a partir de los JSON de fase2."""

import argparse
import json
from pathlib import Path


BASE = 0x02400000
UTILITIES = (0x0220FF3D, 0x022104ED, 0x022106C0, 0x02210729,
             0x022107C0, 0x022107DD, 0x02210821, 0x02210835)


def load(directory, name):
    return json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))


def generate(directory):
    references = load(directory, "referencias_modulo844")["referencias"]
    raw = load(directory, "refs_raw")
    translations = [load(directory, "traduccion_" + edition)
                    for edition in ("negra2", "blanca2")]
    pools = {(ref["site"], ref["value"]): ref["pool"]
             for ref in raw["refs"] if ref["kind"] == "literal"}
    # Export 6 también salta al auxiliar que llama al filtro original.
    omitted = {int(raw["exports"][index], 16) & ~1 for index in (4, 6)}
    omitted.add(0x1B94)
    fixups = {}
    sentinels = {}
    for ref in references:
        address = int(ref["valor"], 16)
        for use in ref["usos"]:
            # La tabla de despacho pertenece al export 4.
            if use["tipo"] != "literal" or int(use["funcion_modulo"], 16) in omitted:
                continue
            site = int(use["sitio"], 16)
            offset = pools[site, address] - BASE
            if offset < 0 or offset % 4:
                raise ValueError(f"Offset de literal inválido: {offset:#x}")
            if address in UTILITIES:
                sentinel = UTILITIES.index(address) + 1
                if sentinel == 2:
                    raise ValueError("El centinela 2 se usa fuera de los exports omitidos")
                if sentinels.setdefault(offset, sentinel) != sentinel:
                    raise ValueError(f"Centinelas incompatibles en {offset:#x}")
            else:
                values = tuple(translate(table, address) for table in translations)
                if fixups.setdefault(offset, values) != values:
                    raise ValueError(f"Traducciones incompatibles en {offset:#x}")
    if fixups.keys() & sentinels.keys():
        raise ValueError("Un literal tiene traducción y centinela")
    lines = ["// Generado por tools/pokemon-generar-fixups-b2ma.py.",
             "constexpr EditionFixup kFixups[] = {"]
    for offset, (black, white) in sorted(fixups.items()):
        lines.append(f"    {{0x{offset:04X}, 0x{black:08X}, 0x{white:08X}}},")
    lines.extend(["};", "", "constexpr SentinelFixup kSentinels[] = {"])
    for offset, sentinel in sorted(sentinels.items()):
        lines.append(f"    {{0x{offset:04X}, {sentinel}}},")
    lines.extend(["};", ""])
    return "\n".join(lines)


def translate(table, address):
    # Cuatro slots de la misma tabla consecutiva (TRADUCCION.md, sección 3).
    base = 0x0209B1A8 if address in (0x0209B1AC, 0x0209B1B0, 0x0209B1B4) else address
    key = f"0x{base:08X}"
    entry = table["funciones"].get(key) or table["datos"].get(key)
    if not entry or not entry.get("destino"):
        raise ValueError(f"Falta la traducción de {address:#010x}")
    return int(entry["destino"], 16) + address - base


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fase2", type=Path, help="Carpeta con los JSON del análisis")
    args = parser.parse_args()
    output = Path(__file__).resolve().parents[1] / "pokemon/random/data/boundless-anim-fixups.inc"
    output.write_text(generate(args.fase2), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
