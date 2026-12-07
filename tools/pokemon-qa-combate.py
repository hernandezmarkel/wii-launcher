"""Prepara y comprueba escenarios de combate de QA sobre copias de los datos."""

import argparse
import binascii
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import struct
import subprocess


TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parent
SAVE = runpy.run_path(str(TOOLS / "pokemon-qa-guardado.py"))
NDS = runpy.run_path(str(TOOLS / "pokemon-auditar-iconos.py"))
BANKS = SAVE["SAVE_BANKS"]
PARTY = SAVE["PARTY_OFFSET"]
MON_BYTES = SAVE["PARTY_MON_SIZE"]
EDITION = {
    "b2": ("pokemon-black-2", "06CE7DD3"),
    "w2": ("pokemon-white-2", "EA70C572"),
}
SIGNATURE = b"G5RP\x01\0\0\0"
TRACE = "gen5-qa: "


def decode(buf, seed):
    words = SAVE["decipher"](buf, seed)
    return bytearray(struct.pack(f"<{len(words)}H", *words))


def edit_mon(record, changes):
    pid, flags, checksum = struct.unpack_from("<IHH", record)
    blocks = decode(record[8:136], checksum)
    if flags & 4 or sum(struct.unpack("<64H", blocks)) & 0xFFFF != checksum:
        raise ValueError("El Pokémon del guardado de origen está dañado")
    order = SAVE["BLOCK_ORDERS"][((pid >> 13) & 31) % 24]
    a, b = 32 * order.index(0), 32 * order.index(1)
    for key, offset in (("species", a), ("item", a + 2)):
        if key in changes:
            struct.pack_into("<H", blocks, offset, changes[key])
    if "ability" in changes:
        ability = changes["ability"]
        blocks[a + 13] = ability & 255
        extra, = struct.unpack_from("<I", blocks, b + 28)
        if ability > 255 or extra >> 16 == 0x4735:
            struct.pack_into("<I", blocks, b + 28, 0x47350000 | (ability & 0xFF00) | (extra & 255))
    if "form" in changes:
        form = changes["form"]
        species, = struct.unpack_from("<H", blocks, a)
        if not 0 <= form < (63 if species == 975 else 32):
            raise ValueError(f"Forma {form} fuera de rango para la especie {species}")
        blocks[b + 24] = (blocks[b + 24] & 7) | ((form & 31) << 3)
        extra, = struct.unpack_from("<I", blocks, b + 28)
        if extra >> 16 == 0x4735:
            struct.pack_into("<I", blocks, b + 28, (extra & ~0x80) | (0x80 if form >= 32 else 0))
        elif form >= 32:
            if extra:
                raise ValueError("La forma ampliada necesita una palabra de extensión libre")
            struct.pack_into("<I", blocks, b + 28, 0x47350080)
    if "moves" in changes:
        moves = changes["moves"]
        if not 1 <= len(moves) <= 4 or any(len(move) != 2 for move in moves):
            raise ValueError("Se necesita entre uno y cuatro pares de movimiento y PP")
        for index, (move, pp) in enumerate([*moves, *([[0, 0]] * (4 - len(moves)))]):
            struct.pack_into("<H", blocks, b + 2 * index, move)
            blocks[b + 8 + index] = pp
            blocks[b + 12 + index] = 0
    checksum = sum(struct.unpack("<64H", blocks)) & 0xFFFF
    struct.pack_into("<H", record, 6, checksum)
    record[8:136] = decode(blocks, checksum)
    stats = decode(record[136:220], pid)
    fields = (("status", "I", 0), ("level", "B", 4), ("hp", "H", 6), ("max_hp", "H", 8),
              ("attack", "H", 10), ("defense", "H", 12), ("speed", "H", 14),
              ("special_attack", "H", 16), ("special_defense", "H", 18))
    for key, fmt, offset in fields:
        if key in changes:
            struct.pack_into("<" + fmt, stats, offset, changes[key])
    record[136:220] = decode(stats, pid)
    return record


def prepare_save(source, output, roster):
    output.mkdir()
    shutil.copyfile(source / "firmware.bin", output / "firmware.bin")
    data = bytearray((source / "save.bin").read_bytes())
    for bank in BANKS:
        party = bank + PARTY
        originals = []
        count, = struct.unpack_from("<I", data, party + 4)
        for index in range(count):
            SAVE["read_mon"](data, bank, index + 1)
            start = party + 8 + index * MON_BYTES
            originals.append(data[start:start + MON_BYTES])
        if roster:
            if not 1 <= len(roster) <= 6:
                raise ValueError("El equipo de QA debe contener entre uno y seis Pokémon")
            for index, spec in enumerate(roster):
                start = party + 8 + index * MON_BYTES
                data[start:start + MON_BYTES] = edit_mon(originals[spec.get("from", 0)].copy(), spec)
            struct.pack_into("<I", data, party + 4, len(roster))
            crc = binascii.crc_hqx(data[party:party + SAVE["PARTY_LENGTH"]], 0xffff)
            struct.pack_into("<H", data, party + SAVE["PARTY_LENGTH"] + 2, crc)
            table = bank + SAVE["CHECKSUM_TABLE_OFFSET"]
            struct.pack_into("<H", data, table + 52, crc)
            crc = binascii.crc_hqx(data[table:table + SAVE["CHECKSUM_TABLE_LENGTH"]], 0xffff)
            struct.pack_into("<H", data, bank + SAVE["CHECKSUM_TABLE_CRC"], crc)
            for index in range(len(roster)):
                SAVE["read_mon"](data, bank, index + 1)
    (output / "save.bin").write_bytes(data)


def prepare_patch(rom_path, original, output, edits):
    base = original.read_bytes()
    if base[:8] != SIGNATURE:
        raise ValueError(f"G5RP inválido: {original}")
    chunks = {}
    cursor = 12
    for _ in range(NDS["u32"](base, 8)):
        offset, size = struct.unpack_from("<QI", base, cursor)
        cursor += 12
        chunks[offset] = bytearray(base[cursor:cursor + size])
        cursor += size
    if cursor != len(base):
        raise ValueError(f"G5RP truncado: {original}")
    with NDS["image"](rom_path, original) as rom:
        for archive, index, at, encoded in edits:
            file_id = NDS["file_id"](rom, archive)
            narc_at = NDS["u32"](rom, NDS["u32"](rom, 0x48) + 8 * file_id)
            narc = NDS["file_at"](rom, file_id)
            rows = NDS["narc"](narc)
            part = bytes.fromhex(encoded)
            if not 0 <= at <= len(rows[index]) - len(part):
                raise ValueError(f"Edición fuera del miembro {index} en {archive}")
            names = 16 + NDS["u32"](narc, 20)
            body = names + NDS["u32"](narc, names + 4) + 8
            offset = narc_at + body + NDS["u32"](narc, 28 + index * 8) + at
            for start, chunk in chunks.items():
                if start <= offset and offset + len(part) <= start + len(chunk):
                    chunk[offset - start:offset - start + len(part)] = part
                    break
                if max(start, offset) < min(start + len(chunk), offset + len(part)):
                    raise ValueError("La edición cruza el límite de un tramo G5RP")
            else:
                chunks[offset] = part
    with output.open("xb") as stream:
        stream.write(SIGNATURE + struct.pack("<I", len(chunks)))
        for offset, chunk in sorted(chunks.items()):
            stream.write(struct.pack("<QI", offset, len(chunk)))
            stream.write(chunk)
    for suffix in ("habilidades", "paletas", "objetos"):
        shutil.copyfile(f"{original}.{suffix}", f"{output}.{suffix}")


def check(combat, trace, probe):
    if not probe:
        yield "El caso carece de criterios semánticos"
        return
    for pattern in probe.get("match", []):
        if not re.search(pattern, combat, re.MULTILINE):
            yield f"Falta traza {pattern}"
    if probe.get("absent") and not trace:
        # Sin combate, una traza ausente no demuestra nada (pasó con un combate que no llegó a empezar).
        yield "Sin estado de combate: las trazas ausentes no prueban nada"
    for pattern in probe.get("absent", []):
        if re.search(pattern, combat, re.MULTILINE):
            yield f"Traza inesperada {pattern}"
    for test in probe.get("battle", []):
        snapshots = [s for s in trace if all(s.get(k) == v for k, v in test["at"].items())]
        index = test.get("index", 0)
        if not -len(snapshots) <= index < len(snapshots):
            yield f"Falta evento {test['at']} índice {index}"
            continue
        snapshot = snapshots[index]
        for key, expected in test.get("event", {}).items():
            if snapshot.get(key) != expected:
                yield f"{test['at']} {key}: {snapshot.get(key)}; esperado: {expected}"
        if "mon" not in test:
            continue
        mon = next((m for m in snapshot["mons"] if m["id"] == test["mon"]), {})
        for key, expected in test["is"].items():
            if mon.get(key) != expected:
                yield f"{test['at']} Pokémon {test['mon']} {key}: {mon.get(key)}; esperado: {expected}"


def check_saved(before, after, tests):
    banks = [bank for bank in BANKS if before[bank:bank + 0x26000] != after[bank:bank + 0x26000]]
    if tests and not banks:
        yield "Ningún banco cambió al guardar"
    for test in tests:
        slot = test["slot"]
        for bank in BANKS:
            SAVE["read_mon"](after, bank, slot)
        for bank in banks:
            info = SAVE["read_party_combat"](after, bank, slot)
            for key, expected in test["is"].items():
                if info[key] != expected:
                    yield f"Guardado banco {bank:#x}, plaza {slot}, {key}: {info[key]}; esperado: {expected}"


def run_case(scenario, edition, args):
    game, crc = EDITION[edition]
    def path(name):
        return (REPO / scenario[name].format(ed=edition, game=game, crc=crc)).resolve()

    cache = args.cache / game / crc
    source = path("state")
    name = f"{edition}-{scenario['name']}"
    out = args.out / name
    out.mkdir()
    state = source
    if scenario.get("party"):
        state = out / "fixture"
        prepare_save(source, state, scenario["party"])
    patch = path("patch")
    edits = scenario.get("edits", [])
    if edits:
        patched = out / "fixture.g5rp"
        prepare_patch(cache / "rom.nds", patch, patched, edits)
        patch = patched
    touch_spec = scenario["touches"]
    if isinstance(touch_spec, dict):
        touch_spec = touch_spec[edition]
    touches = (REPO / touch_spec.format(ed=edition, game=game, crc=crc)).resolve() if isinstance(touch_spec, str) else out / "replay.touches"
    if isinstance(touch_spec, list):
        touches.write_text("\n".join(touch_spec) + "\n", encoding="ascii")
    inputs = path("inputs")
    if "keys" in scenario:
        generated = out / "replay.inputs"
        generated.write_text(inputs.read_text("utf-8-sig") + "\n" + "\n".join(scenario["keys"]) + "\n", encoding="ascii")
        inputs = generated
    env = dict(os.environ, GEN5_ROM_PATCH=str(patch), GEN5_ABILITY_MAP=f"{patch}.habilidades",
               GEN5_ITEMS=f"{patch}.objetos", GEN5_ICON_PALETTES=f"{patch}.paletas",
               GEN5_FAIRY="572", GEN5_SPECIES_LIMIT="1131", GEN5_BATTLE_ABILITY_DEBUG="1",
               GEN5_ACTION_DEBUG="1", GEN5_BATTLE_STATE_DEBUG="1")
    command = [args.powershell, "-NoProfile", "-File", str(TOOLS / "pokemon-smoke.ps1"),
               "-Cache", str(cache), "-Gen5", str(args.gen5), "-Inputs", str(inputs), "-Touches", str(touches),
               "-State", str(state), "-Out", str(out), "-Name", name,
               "-Frames", str(scenario["frames"]), "-ScreenshotEvery", str(scenario.get("capture_every", 250))]
    result = subprocess.run(command, cwd=REPO, env=env, capture_output=True, text=True, errors="replace")
    (out / "smoke.txt").write_text(result.stdout + result.stderr, encoding="utf-8")
    run = next(out.glob(f"*-{name}"), None)
    if result.returncode or run is None:
        return dict(case=name, execution="FAIL", errors=[f"Smoke terminó con código {result.returncode}"])
    combat = (run / "report.txt").read_text("utf-8-sig")
    trace = [json.loads(line[len(TRACE):]) for line in combat.splitlines() if line.startswith(TRACE)]
    (out / "battle.json").write_text(json.dumps(trace, indent=2), encoding="utf-8")
    probe = scenario.get("expect", {})
    errors = list(check(combat, trace, probe))
    before = (state / "save.bin").read_bytes()
    after = (run / "state/save.bin").read_bytes()
    unchanged = before == after
    if not unchanged and not probe.get("saved"):
        errors.append("La copia del guardado cambió sin que el caso lo pidiera")
    errors.extend(check_saved(before, after, probe.get("saved", [])))
    return dict(case=name, execution="PASS", semantic="FAIL" if errors else "PASS",
                save_unchanged=unchanged, errors=errors, replay=str(run))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plan", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--gen5", type=Path, required=True)
    parser.add_argument("--powershell", default=shutil.which("pwsh") or "powershell.exe")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--case", action="append", help="Subcadena de los casos a ejecutar; se admite repetir")
    args = parser.parse_args()
    args.out, args.cache, args.gen5 = (p.resolve() for p in (args.out, args.cache, args.gen5))
    scenarios = json.loads(args.plan.read_text("utf-8-sig"))
    selected = [(s, ed) for s in scenarios for ed in EDITION
                if not args.case or any(term in f"{ed}-{s['name']}" for term in args.case)]
    if not selected:
        parser.error("No hay escenarios seleccionados")
    args.out.mkdir(parents=True, exist_ok=False)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        jobs = [pool.submit(run_case, s, ed, args) for s, ed in selected]
        results = []
        for (scenario, ed), job in zip(selected, jobs):
            try:
                result = job.result()
            except (OSError, ValueError, IndexError, struct.error) as error:
                result = dict(case=f"{ed}-{scenario['name']}", execution="FAIL", errors=[str(error)])
            results.append(result)
            print(json.dumps(result, ensure_ascii=False), flush=True)
    (args.out / "results.json").write_text(json.dumps(results, ensure_ascii=False, indent=2), encoding="utf-8")
    return int(any(result.get("semantic") != "PASS" for result in results))


if __name__ == "__main__":
    raise SystemExit(main())
