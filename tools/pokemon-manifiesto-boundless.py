"""Genera el manifiesto fijo de identidades gráficas de Boundless Black 2 v1.0.4 (solo en desarrollo).

Uso: py -X utf8 tools/pokemon-manifiesto-boundless.py <inventario-sprites.jsonl> <salida.jsonl>

Parte de la salida de pokemon-mapear-boundless.py y conserva solo lo que no depende del destino: identidad
canónica, número de bloque, hashes de sus 20 miembros y grito. No contiene gráficos ni sonido. El vínculo con
las filas de cada base lo hace `wl_pokemon_rand boundless-sprite-overlay --formas <base>.txt`, sin Python.
"""
import json
import sys

KEYS = ("canonico", "nacional", "forma_boundless", "id_boundless", "miembro_inicial", "estado_identidad",
        "identidades_candidatas", "registrados", "grito_boundless")

source, out = sys.argv[1], sys.argv[2]
rows = []
with open(source, encoding="utf-8") as stream:
    for line in stream:
        row = json.loads(line)
        form, national = row.get("forma_boundless", 0), row.get("nacional", 0)
        if form == 0:
            keep = 650 <= national <= 1025 and str(row.get("estado_identidad", "")).startswith("confirmado")
        else:
            names = row.get("identidades_candidatas") or []
            # Formas sin fila en pokemon.csv de PokeAPI (Silvally): la identidad es su único candidato.
            if not row.get("canonico") and len(names) == 1 and row.get("estado_identidad") == "resuelto por tipo de disco":
                row["canonico"] = names[0]
            keep = len(names) == 1 and names[0] == row.get("canonico")
        if keep and len(row.get("registrados") or []) == 20:
            rows.append({key: row.get(key) for key in KEYS})
# Mismo orden que el inventario: el parche resultante es idéntico byte a byte al del pipeline en Python.
with open(out, "w", encoding="utf-8", newline="\n") as stream:
    stream.write(json.dumps({"manifiesto": "boundless-black-2", "version": "1.0.4",
                             "sha256_rom": "8b97efdba76c707c024127e64f592efa21400c519dc68a172f8d890cf0227c1f",
                             "filas": len(rows)}, ensure_ascii=False) + "\n")
    for row in rows:
        stream.write(json.dumps(row, ensure_ascii=False, separators=(",", ":")) + "\n")
print(len(rows), "filas")
