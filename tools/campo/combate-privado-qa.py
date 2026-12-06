"""Reproduce un combate del Coliseo local sobre dos copias de un guardado."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import re
import socket
import struct
import subprocess
import time


QA = runpy.run_path(str(Path(__file__).resolve().parents[1] / "pokemon-qa-combate.py"))
NDS = QA["NDS"]
FRAMES = 7500


def preparar_guion(rom, salida, expansion, dobles):
    with NDS["image"](rom, expansion) as image:
        file_id = NDS["file_id"](image, "a/0/5/6")
        fat = NDS["u32"](image, 0x48)
        inicio = NDS["u32"](image, fat + 8 * file_id)
        narc = NDS["file_at"](image, file_id)
        bolas = NDS["narc"](narc)[1240]
        actor = 8 + struct.unpack_from("<i", bolas, 4)[0]
        if struct.unpack_from("<HH", bolas, actor + 2) != (40, 0x800C):
            raise ValueError("El guion 7001 del mapa de QA no corresponde a una bola")
        # LockAll, el guion marcado del Coliseo, FreeAll, End.
        guion = struct.pack("<8H", 46, 663, 0, 0, 0, 0x3e98 if dobles else 0x3e97, 47, 2)
        if expansion:
            QA["prepare_patch"](rom, expansion, salida, [("a/0/5/6", 1240, actor, guion.hex())])
            return
        nombres = 16 + NDS["u32"](narc, 20)
        datos = nombres + NDS["u32"](narc, nombres + 4) + 8
        offset = inicio + datos + NDS["u32"](narc, 28 + 1240 * 8) + actor
    salida.write_bytes(QA["SIGNATURE"] + struct.pack("<IQI", 1, offset, len(guion)) + guion)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def comprobar(rol, code, run, moderno, dobles):
    resultado = 0 if rol == "host" else 1
    cierre = f"returned to the field, result {resultado}, adventure team unchanged: true"
    if code != 0 or cierre not in run:
        raise RuntimeError(f"{rol} no volvió al mapa con su equipo intacto y el resultado {resultado}")
    rng = re.search(r"received 0x101 from player 1 \(32 bytes\) RNG=([0-9a-f]{8})", run)
    if rng is None or "crossed barrier 0xca" not in run:
        raise RuntimeError(f"{rol} no sincronizó el inicio y cierre del combate")
    acciones = [json.loads(line.split(": ", 1)[1]) for line in run.splitlines()
                if line.startswith("gen5-qa: ") and '"phase":"fin-accion"' in line]
    if len(acciones) < 2:
        raise RuntimeError(f"{rol} no registró las acciones de los dos jugadores")
    if dobles:
        final = {mon["species"]: mon for mon in acciones[-1]["mons"]}
        if (len(final) != 4 or any(final[species]["hp"] for species in (19, 263))
                or any(final[species]["hp"] != 16 for species in (25, 60))):
            raise RuntimeError(f"{rol} no reprodujo el Surf con los dos KO y el aliado inmune")
        for species in (19, 263):
            if final[species]["pp"][0] != 34:
                raise RuntimeError(f"{rol} no ejecutó la orden del combatiente {species}")
        return rng[1], acciones
    a, b = acciones[:2]
    host, guest = a["mons"]
    ganador, debilitado = acciones[-1]["mons"]
    if (a["actor"] != guest["id"] or host["stages"][0] != 5 or guest["pp"][0] != 34
            or b["actor"] != host["id"] or b["mons"][0]["pp"][0] != (14 if moderno else 34)
            or ganador["hp"] != 16 or debilitado["hp"] != 0):
        raise RuntimeError(f"{rol} no reprodujo las dos acciones y el KO esperados")
    if moderno and (ganador["species"], ganador["form"], ganador["ability"], ganador["item"],
                    ganador["moves"][0], ganador["stages"][2]) != (851, 1, 220, 661, 626, 7):
        raise RuntimeError(f"{rol} no reprodujo a Lycanroc Nocturno con Fuerza Lunar y Coránima")
    return rng[1], acciones


def desconectar_invitado(casos, root):
    invitado = casos[1][1]
    log = root / "join.log"
    limite = time.monotonic() + 55
    while time.monotonic() < limite and invitado.poll() is None:
        if "received 0x107" in log.read_text(encoding="utf-8", errors="replace"):
            invitado.terminate()
            invitado.wait(timeout=5)
            return
        time.sleep(0.1)
    raise RuntimeError("El invitado no llegó a la selección de órdenes del Coliseo")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gen5", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("origen", type=Path, help="guardado preparado frente a la bola 7001")
    parser.add_argument("salida", type=Path, help="directorio nuevo para las evidencias del combate")
    modalidad = parser.add_mutually_exclusive_group()
    modalidad.add_argument("--expansion", type=Path, help="paquete real de la expansión con sus auxiliares")
    modalidad.add_argument("--desconexion", action="store_true", help="cierra el invitado al recibir órdenes")
    modalidad.add_argument("--dobles", action="store_true", help="dos Pokémon activos por jugador")
    parser.add_argument("--invitado", nargs=2, type=Path, metavar=("CACHÉ", "ESTADO"),
                        help="caché y guardado de la otra edición para el ensayo cruzado")
    args = parser.parse_args()
    if args.invitado and args.expansion:
        parser.error("el ensayo cruzado base necesita un parche de campo distinto por edición")
    root = args.salida.resolve()
    root.mkdir(parents=True)
    parche = root / "coliseo.g5rp"
    preparar_guion(args.cache / "rom.nds", parche, args.expansion, args.dobles)
    parche_invitado = parche
    if args.invitado:
        parche_invitado = root / "coliseo-invitado.g5rp"
        preparar_guion(args.invitado[0] / "rom.nds", parche_invitado, None, args.dobles)
    replay = root / "replay.inputs"
    botones = [f"{i}-{i + 8}:a" for i in range(1650, FRAMES - 40, 100)]
    replay.write_text("\n".join(["1300-1305:start", "1500-1506:start", *botones]) + "\n", encoding="ascii")
    espera = root / "espera.inputs"
    espera.write_text("\n".join(["1300-1305:start", "1500-1506:start", *botones[:6]]) + "\n", encoding="ascii")
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        puerto = reservation.getsockname()[1]
    casos = []
    evidencia = {}
    try:
        for rol, especie, mov, velocidad in (("host", 25, 33, 25), ("join", 19, 45, 70)):
            estado = root / rol
            cache, origen, parche_rol = args.cache, args.origen, parche
            if rol == "join" and args.invitado:
                cache, origen = args.invitado
                parche_rol = parche_invitado
            pokemon = dict(species=especie, item=0, ability=0, moves=[[mov, 35]], level=10,
                           hp=16, max_hp=16, attack=40, defense=9, speed=velocidad, status=0)
            if rol == "host" and args.expansion:
                pokemon.update(species=851, form=1, ability=220, item=661, special_attack=70,
                               moves=[[626, 15]])
            equipo = [pokemon]
            if args.dobles:
                if rol == "host":
                    pokemon.update(moves=[[57, 15]], special_attack=100)
                    equipo.append(dict(pokemon, species=60, ability=11, moves=[[45, 35]], speed=20))
                else:
                    equipo.append(dict(pokemon, species=263, speed=60))
            QA["prepare_save"](origen, estado, equipo)
            guardado = estado / "save.bin"
            original = sha(guardado)
            entorno = {
                **os.environ,
                "GEN5_RUNTIME_WORKER": "1",
                "GEN5_LOCAL_BATTLE": f"{rol}:{puerto}",
                "GEN5_LOCAL_BATTLE_NATIVE": "1",
                "GEN5_LOCAL_BATTLE_MODE": "double" if args.dobles else "single",
                "GEN5_LOCAL_BATTLE_CROSS_EDITION": "1" if args.invitado else "0",
                "GEN5_STATE_DIR": str(estado),
                "GEN5_ROM_PATCH": str(parche_rol),
                "GEN5_INPUT_FILE": str(espera if args.desconexion and rol == "join" else replay),
                "GEN5_BATTLE_STATE_DEBUG": "1",
                "GEN5_OVERLAY_LOG": str(root / f"{rol}-overlays.txt"),
                "GEN5_BOOT_SECONDS": "75",
                "GEN5_SCREEN_EVERY": "400",
            }
            if args.expansion:
                entorno.update(GEN5_SPECIES_LIMIT="1131", GEN5_FAIRY="572", GEN5_ITEMS=f"{parche}.objetos",
                               GEN5_ABILITY_MAP=f"{parche}.habilidades", GEN5_ICON_PALETTES=f"{parche}.paletas")
            with (root / f"{rol}.log").open("wb") as log:
                proc = subprocess.Popen(
                    [str(args.gen5.resolve()), "boot", str(cache.resolve()), str(FRAMES),
                     str(root / f"{rol}-pantallas")],
                    env=entorno, stdout=log, stderr=subprocess.STDOUT,
                )
            casos.append((rol, proc, guardado, original))
        if args.desconexion:
            desconectar_invitado(casos, root)
        for rol, proc, guardado, original in casos:
            code = proc.wait(timeout=85)
            run = (root / f"{rol}.log").read_text(encoding="utf-8", errors="replace")
            for line in run.splitlines():
                if "native " in line or "private " in line or "stopped:" in line:
                    print(rol, line)
            if sha(guardado) != original:
                raise RuntimeError(f"El guardado de {rol} cambió")
            print(rol, f"salida {code}, guardado SHA-256 {original}")
            if args.desconexion:
                if rol == "host" and (code != 0 or "the other process closed the connection" not in run
                                      or "aborted and returned to the field, adventure team unchanged: true" not in run):
                    raise RuntimeError("El anfitrión no regresó al campo tras perder al invitado")
            else:
                evidencia[rol] = comprobar(rol, code, run, bool(args.expansion), args.dobles)
        if not args.desconexion and evidencia["host"] != evidencia["join"]:
            raise RuntimeError("Las dos instancias discrepan en el RNG o el estado tras las acciones")
    finally:
        for _, proc, _, _ in casos:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=5)


if __name__ == "__main__":
    main()
