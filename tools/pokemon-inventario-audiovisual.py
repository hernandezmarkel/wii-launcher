"""Inventario audiovisual reproducible de la expansión a partir de la salida local de Boundless.

Uso: py -X utf8 tools/pokemon-inventario-audiovisual.py <carpeta .boundless-local> <salida.jsonl>

Lee inventario-sprites.jsonl (bloques de origen con identidad, vistas B2ST, paletas y grito),
cobertura-formas-destino.jsonl (asignación a filas del destino) y mapeo-especies.jsonl. Escribe una
línea por identidad canónica e imprime la cobertura por categoría. «importado» significa que el
pipeline prepara el recurso para el parche; «verificado» solo se marca para las identidades
comprobadas en pantalla y registradas en TESTS.md (lista VERIFIED).
"""
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path

# Comprobadas en pantalla en Blanco 2 y Negro 2 (TESTS.md).
VERIFIED = {
    "nickit", "tyrantrum", "koraidon", "charizard-mega-x", "zygarde-complete", "morpeko-hangry",
    "palafin-hero", "raichu-alola", "ninetales-alola",
}
REGIONS = ("-alola", "-galar", "-hisui", "-paldea")


def read_jsonl(path):
    with path.open(encoding="utf-8") as stream:
        return [json.loads(line) for line in stream if line.strip()]


def category(name, form):
    if not form:
        return "especie base"
    if "-mega" in name:
        return "megaevolución"
    if any(region in name for region in REGIONS):
        return "forma regional"
    return "forma alternativa"


def main():
    root, out = Path(sys.argv[1]), Path(sys.argv[2])
    sprites = read_jsonl(root / "inventario-sprites.jsonl")
    coverage = {row["canonico"]: row for row in read_jsonl(root / "cobertura-formas-destino.jsonl")}
    rows, totals = [], defaultdict(Counter)
    seen = set()
    for record in sprites:
        name, form, national = record.get("canonico"), record.get("forma_boundless", 0), record.get("nacional", 0)
        if not name or name in seen:
            continue
        if not form and not 650 <= national <= 1025:
            continue  # especies de Gen I–V: sprites nativos del juego
        seen.add(name)
        assigned = not form or coverage.get(name, {}).get("estado") == "asignado"
        views = record.get("vistas") or {}
        views = list(views.values()) if isinstance(views, dict) else list(views)
        animated = assigned and len(views) == 2 and all(v.get("b2st") for v in views)
        cry = record.get("grito_boundless") is not None and (not form or name == "charizard-mega-x")
        entry = {
            "canonico": name, "nacional": national, "forma_origen": form, "categoria": category(name, form),
            "fuente": "Boundless Black 2 v1.0.4", "bloque_origen": record.get("miembro_inicial"),
            "destino": None if not form else (coverage.get(name, {}).get("destinos") or [None])[0],
            "sha256_miembros": record.get("registrados"),
            "animacion_frontal_trasera": "importado" if animated else "no importado",
            "variocolor": "importado" if animated and record.get("paleta_variocolor") is not None else "no importado",
            "grito": "importado" if cry else ("especie base" if form else "no importado"),
            "icono": "generado desde PokeAPI (paleta de Boundless sin localizar)",
            "validacion": "verificado en pantalla" if name in VERIFIED else "sin verificar en pantalla",
            "permisos": "uso local; no redistribuir (créditos de Boundless)",
        }
        rows.append(entry)
        cat = entry["categoria"]
        totals[cat]["identidades"] += 1
        totals[cat]["animadas"] += entry["animacion_frontal_trasera"] == "importado"
        totals[cat]["variocolor"] += entry["variocolor"] == "importado"
        totals[cat]["grito propio"] += entry["grito"] == "importado"
        totals[cat]["verificadas"] += entry["validacion"] == "verificado en pantalla"
    for name, row in coverage.items():
        if name not in seen and row.get("estado") != "asignado":
            rows.append({"canonico": name, "categoria": "sin bloque o sin destino", "estado": row.get("estado")})
            totals["sin bloque o sin destino"]["identidades"] += 1
    with out.open("w", encoding="utf-8", newline="\n") as stream:
        for row in rows:
            stream.write(json.dumps(row, ensure_ascii=False) + "\n")
    for cat, counter in totals.items():
        print(cat, dict(counter))


if __name__ == "__main__":
    main()
