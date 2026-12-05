"""Compara el catálogo fijado con las filas PML que carga una expansión."""

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import runpy


NDS = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
STAT = dict(enumerate(("atk", "def", "spa", "spd", "spe", "accuracy", "evasion"), 1))
CONDITION = {"par": 1, "slp": 2, "frz": 3, "brn": 4, "psn": 5, "tox": 5, "confusion": 6}
TYPES = (
    "Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug", "Ghost", "Steel",
    "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon", "Dark", None, "Fairy",
)
TARGET = {
    "normal": 0, "any": 0, "adjacentAllyOrSelf": 1, "adjacentAlly": 2, "adjacentFoe": 3,
    "allAdjacent": 4, "allAdjacentFoes": 5, "allyTeam": 6, "self": 7, "all": 8,
    "randomNormal": 9, "foeSide": 11, "allySide": 12, "scripted": 13,
}


def signed(byte):
    return byte if byte < 128 else byte - 256


def catalogue(data):
    moves = {}
    for move in data.values():
        number = move.get("num", 0)
        if (560 <= number <= 919
                and not isinstance(move.get("isZ"), (dict, str))
                and not isinstance(move.get("isMax"), (bool, str))
                and move.get("isNonstandard") not in {"CAP", "LGPE", "Custom"}
                and not isinstance(move.get("realMove"), str)):
            if number in moves:
                raise ValueError(f"Número de movimiento ambiguo en el catálogo: {number}")
            moves[number] = move
    return moves


def audit(move, row):
    findings, review = {}, []
    status_move = move["category"] == "Status"
    accuracy = move["accuracy"]
    flags = int.from_bytes(row[32:36], "little")
    for field, expected, actual in (
        ("tipo", TYPES.index(move["type"]), row[0]),
        ("categoria", {"Status": 0, "Physical": 1, "Special": 2}[move["category"]], row[2]),
        ("potencia", move["basePower"], row[3]),
        ("precision", 101 if accuracy is True else accuracy, row[4]),
        ("pp", move["pp"], row[5]),
        ("prioridad", move["priority"], signed(row[6])),
        ("contacto", bool(move["flags"].get("contact")), bool(flags & 1)),
        ("atraviesa_sustituto", bool(move["flags"].get("bypasssub")), bool(flags & (1 << 13))),
    ):
        if expected != actual:
            findings[field] = [expected, actual]
    expected_target = TARGET.get(move["target"])
    if expected_target is not None and row[20] != expected_target:
        findings["objetivo"] = [move["target"], expected_target, row[20]]

    encoded_boosts = {
        STAT.get(stat, str(stat)): [signed(row[24 + i]), row[27 + i]]
        for i, stat in enumerate(row[21:24]) if stat
    }
    effects = [(move, move["target"] == "self", 0 if status_move else 100)]
    if move.get("self"):
        effects.append((move["self"], True, 0 if status_move else 100))
    for effect in [move.get("secondary"), *(move.get("secondaries") or ())]:
        if effect:
            chance = effect.get("chance", 100)
            effects.append((effect, False, chance))
            if effect.get("self"):
                effects.append((effect["self"], True, chance))
    expected_boosts, expected_conditions = [], []
    for effect, self_target, chance in effects:
        expected_boosts.extend((stat, amount, chance, self_target) for stat, amount in effect.get("boosts", {}).items())
        condition = effect.get("status", effect.get("volatileStatus"))
        if condition:
            expected_conditions.append((condition, chance, self_target))
    for stat, amount, chance, to_user in expected_boosts:
        if encoded_boosts.get(stat) != [amount, chance]:
            findings.setdefault("etapas", []).append([stat, amount, chance, encoded_boosts.get(stat)])
        if not status_move and row[1] != (7 if to_user else 6):
            findings.setdefault("destino_etapas", []).append([stat, "usuario" if to_user else "objetivo", row[1]])
    for condition, chance, to_user in expected_conditions:
        if condition == "flinch" and row[15] != chance:
            findings.setdefault("probabilidad_retroceso", []).append([chance, row[15]])
        elif condition in CONDITION and not to_user and [row[8], row[10]] != [CONDITION[condition], chance]:
            findings.setdefault("estado", []).append([condition, chance, row[8], row[10]])
        if condition not in CONDITION and condition != "flinch":
            review.append(f"estado especial: {condition}")
        if to_user:
            review.append(f"estado propio: {condition}")
    if len({to_user for *_, to_user in expected_boosts}) > 1 or len(expected_conditions) > 1:
        review.append("efectos distintos en una acción")
    for key in ("forceSwitch", "selfSwitch", "thawsTarget", "basePowerCallback", "condition",
                "onHit", "onTry", "onTryHit", "onModifyMove", "onPrepareHit"):
        if move.get(key):
            review.append(key)
    if move["flags"].get("bypasssub"):
        review.append("confirmar Sustituto en la ruta lógica del runtime")
    return {
        "numero": move["num"], "movimiento": move["name"], "fila": move["num"] + 41,
        "pml": row.hex(), "calidad": row[1], "etapas_pml": encoded_boosts,
        "discrepancias_pml": findings, "revisar_runtime": review,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("expansion", type=Path)
    parser.add_argument("moves", type=Path, help="moves.json fijado que usó el generador")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    source = args.moves.read_bytes()
    moves = catalogue(json.loads(source))
    with NDS["image"](args.rom, args.expansion) as rom:
        rows = NDS["narc"](NDS["file_at"](rom, NDS["file_id"](rom, "a/0/2/1")))
    report = []
    for number, move in sorted(moves.items()):
        index = number + 41
        if index >= len(rows) or len(rows[index]) != 36 or rows[index] == rows[0]:
            raise ValueError(f"Falta la fila PML {index} de {move['name']}")
        report.append(audit(move, rows[index]))
    counts = Counter(key for entry in report for key in entry["discrepancias_pml"])
    result = {"sha256_fuente": hashlib.sha256(source).hexdigest(),
              "movimientos": len(report), "discrepancias_por_campo": counts, "filas": report}
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({key: value for key, value in result.items() if key != "filas"}, ensure_ascii=False))


if __name__ == "__main__":
    main()
