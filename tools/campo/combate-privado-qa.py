"""Reproduce un combate del Coliseo local sobre dos copias de un guardado."""

import argparse
import hashlib
import ipaddress
import json
import os
from pathlib import Path
import runpy
import re
import socket
import struct
import subprocess
import threading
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
        # LockAll, el guion marcado del Coliseo, FreeAll, End.
        guion = struct.pack("<8H", 46, 663, 0, 0, 0, 0x3e98 if dobles else 0x3e97, 47, 2)
        if expansion and bolas[actor:actor + len(guion)] == guion:
            return expansion.resolve()
        if struct.unpack_from("<HH", bolas, actor + 2) != (40, 0x800C):
            raise ValueError("El guion 7001 del mapa de QA no corresponde a una bola")
        if expansion:
            QA["prepare_patch"](rom, expansion, salida, [("a/0/5/6", 1240, actor, guion.hex())])
            return salida
        nombres = 16 + NDS["u32"](narc, 20)
        datos = nombres + NDS["u32"](narc, nombres + 4) + 8
        offset = inicio + datos + NDS["u32"](narc, 28 + 1240 * 8) + actor
    salida.write_bytes(QA["SIGNATURE"] + struct.pack("<IQI", 1, offset, len(guion)) + guion)
    return salida


def cambiar_potencia_placaje(rom, salida):
    with NDS["image"](rom) as image:
        file_id = NDS["file_id"](image, "a/0/2/1")
        fat = NDS["u32"](image, 0x48)
        inicio = NDS["u32"](image, fat + 8 * file_id)
        narc = NDS["file_at"](image, file_id)
        if NDS["narc"](narc)[33][3] != 50:
            raise ValueError("El Placaje de origen no tiene la potencia esperada")
        nombres = 16 + NDS["u32"](narc, 20)
        datos = nombres + NDS["u32"](narc, nombres + 4) + 8
        offset = inicio + datos + NDS["u32"](narc, 28 + 33 * 8) + 3
    salida.write_bytes(QA["SIGNATURE"] + struct.pack("<IQIB", 1, offset, 1, 1))
    return salida


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def comprobar(rol, code, run, moderno, dobles, mega, relevo, objeto_moderno=661):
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
        atacante = 851 if moderno else 25
        if (len(final) != 4 or any(final[species]["hp"] for species in (19, 263))
                or any(final[species]["hp"] != 16 for species in (atacante, 60))):
            raise RuntimeError(f"{rol} no reprodujo el Surf con los dos KO y el aliado inmune")
        if moderno:
            lobo = final[atacante]
            if (lobo["form"], lobo["ability"], lobo["item"], lobo["stages"][2]) != (1, 220, 661, 8):
                raise RuntimeError(f"{rol} no conservó la forma, la Pluma Feérica y los dos aumentos de Coránima")
        for species in (19, 263):
            if final[species]["pp"][0] != 34:
                raise RuntimeError(f"{rol} no ejecutó la orden del combatiente {species}")
        return rng[1], acciones
    if relevo:
        final = {mon["species"]: mon for mon in acciones[-1]["mons"]}
        actuaciones = {mon["species"] for accion in acciones for mon in accion["mons"]
                       if accion["actor"] == mon["id"]}
        ataques = sum(accion["actor"] == final[25]["id"] for accion in acciones)
        if (actuaciones != {25, 19, 263} or len({accion["turn"] for accion in acciones}) < 2
                or final[25]["pp"][0] != 35 - ataques or final[25]["hp"] != 16
                or any(final[species]["hp"] for species in (19, 263))):
            raise RuntimeError(f"{rol} no reprodujo el relevo y los dos KO en turnos distintos")
        return rng[1], acciones
    a, b = acciones[:2]
    host, guest = a["mons"]
    ganador, debilitado = acciones[-1]["mons"]
    if (a["actor"] != guest["id"] or host["stages"][0] != 5 or guest["pp"][0] != 34
            or b["actor"] != host["id"] or b["mons"][0]["pp"][0] != (14 if moderno else 34)
            or ganador["hp"] != 16 or debilitado["hp"] != 0):
        raise RuntimeError(f"{rol} no reprodujo las dos acciones y el KO esperados")
    if moderno and mega != "anfitrion" and (ganador["species"], ganador["form"], ganador["ability"], ganador["item"],
                    ganador["moves"][0], ganador["stages"][2]) != (851, 1, 220, objeto_moderno, 626, 7):
        raise RuntimeError(f"{rol} no reprodujo a Lycanroc Nocturno con Fuerza Lunar, Coránima y el objeto {objeto_moderno}")
    if mega:
        rival = ganador if mega == "anfitrion" else a["mons"][1]
        forma = 0 if mega == "ninguna" else 1
        habilidad = 66 if forma == 0 else 181
        if (rival["species"], rival["form"], rival["ability"]) != (6, forma, habilidad):
            raise RuntimeError(f"{rol} registra forma {rival['form']} y habilidad {rival['ability']}"
                               f" del rival. Se esperaba {forma} y {habilidad}.")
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


def repetir_enlace(destino, ida, vuelta, conexiones, cortar):
    repetidor = socket.create_server(("127.0.0.1", 0))
    puerto_invitado = repetidor.getsockname()[1]
    repetidor.settimeout(55 if conexiones > 1 else 10)

    def transferir(origen, destino, milisegundos):
        try:
            while datos := origen.recv(4096):
                time.sleep(milisegundos / 1000)
                destino.sendall(datos)
            destino.shutdown(socket.SHUT_WR)
        except OSError:
            # La otra dirección también saldrá al cerrarse los sockets.
            try:
                destino.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass

    def cortar_al_elegir(invitado, anfitrion, terminado):
        while not terminado.wait(0.03):
            if cortar.exists() and "received 0x107" in cortar.read_text(encoding="utf-8", errors="replace"):
                for lado in (invitado, anfitrion):
                    try:
                        lado.shutdown(socket.SHUT_RDWR)
                    except OSError:
                        pass
                return

    def atender():
        try:
            with repetidor:
                for sesion in range(conexiones):
                    invitado, _ = repetidor.accept()
                    with invitado, socket.create_connection(destino, timeout=5) as anfitrion:
                        anfitrion.settimeout(None)
                        terminado = threading.Event()
                        if sesion == 0 and cortar:
                            threading.Thread(target=cortar_al_elegir, args=(invitado, anfitrion, terminado),
                                             daemon=True).start()
                        envio = threading.Thread(target=transferir, args=(invitado, anfitrion, ida), daemon=True)
                        envio.start()
                        try:
                            transferir(anfitrion, invitado, vuelta)
                            envio.join(timeout=3)
                        finally:
                            terminado.set()
        except OSError:
            pass  # El auditor comprueba el motivo en los dos procesos del juego.

    threading.Thread(target=atender, daemon=True).start()
    return puerto_invitado


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gen5", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("origen", type=Path, help="guardado preparado frente a la bola 7001")
    parser.add_argument("salida", type=Path, help="directorio nuevo para las evidencias del combate")
    modalidad = parser.add_mutually_exclusive_group()
    modalidad.add_argument("--expansion", type=Path, help="paquete real de la expansión con sus auxiliares")
    modalidad.add_argument("--desconexion", action="store_true", help="cierra el invitado al recibir órdenes")
    parser.add_argument("--dobles", action="store_true", help="dos Pokémon activos por jugador")
    modalidad.add_argument("--relevo", action="store_true", help="individual con un sustituto en el equipo invitado")
    modalidad.add_argument("--desincronizacion", action="store_true", help="el invitado carga un Placaje de potencia diferente")
    modalidad.add_argument("--reglas-incompatibles", action="store_true",
                           help="comprueba el rechazo de un movimiento distinto durante la negociación")
    parser.add_argument("--latencia-ms", type=int, nargs=2, metavar=("IDA", "VUELTA"),
                        help="retarda los datos de las dos direcciones del enlace local")
    parser.add_argument("--campo", action="store_true", help="abre el Coliseo desde el campo sin parche de guion")
    parser.add_argument("--directa", type=ipaddress.ip_address, metavar="IP",
                        help="arranca ambas instancias con las opciones de conexión directa")
    parser.add_argument("--probar-puerto", action="store_true",
                        help="abre y cierra una conexión TCP antes de que entre el invitado")
    confirmacion = parser.add_mutually_exclusive_group()
    confirmacion.add_argument("--confirmacion-tardia", action="store_true",
                              help="el invitado espera hasta el fotograma 2800 para confirmar desde el campo")
    confirmacion.add_argument("--confirmacion-unilateral", action="store_true",
                              help="el invitado no confirma y ambos permanecen en el campo")
    confirmacion.add_argument("--revancha", action="store_true",
                              help="completa dos combates separados sin reiniciar ninguna instancia")
    confirmacion.add_argument("--reconexion", action="store_true",
                              help="corta la primera conexión y completa un combate en las mismas instancias")
    confirmacion.add_argument("--equipar-antes", action="store_true",
                              help="el anfitrión equipa Saquito Fragante desde una bolsa que ya lo contiene")
    parser.add_argument("--invitado", nargs=2, type=Path, metavar=("CACHÉ", "ESTADO"),
                        help="caché y guardado de la otra edición para el ensayo cruzado")
    parser.add_argument("--expansion-invitado", type=Path,
                        help="paquete de la expansión de la otra edición para el ensayo cruzado")
    parser.add_argument("--mega", choices=("permanente", "ninguna", "invitado", "anfitrion"),
                        help="Mega-Charizard X permanente o con Charizardita X en el invitado")
    args = parser.parse_args()
    if args.directa:
        args.campo = True
    elif args.probar_puerto:
        parser.error("--probar-puerto requiere --directa")
    if args.latencia_ms and any(demora < 0 for demora in args.latencia_ms):
        parser.error("las demoras deben ser no negativas")
    if (args.desincronizacion or args.reglas_incompatibles) and (not args.campo or args.invitado):
        parser.error("el ensayo de discrepancia requiere --campo y dos instancias de la misma edición")
    confirmar_campo = args.confirmacion_tardia or args.confirmacion_unilateral
    repetir = args.revancha or args.reconexion
    if (confirmar_campo or repetir) and (not args.campo or args.relevo or args.desconexion
                                        or args.desincronizacion or args.reglas_incompatibles or args.mega):
        parser.error("la confirmación y reconexión requieren --campo sin otro control ni replay específico")
    if args.equipar_antes and (not args.campo or not args.expansion or args.mega):
        parser.error("--equipar-antes requiere --campo y la expansión en ambas instancias")
    if args.dobles and (args.relevo or args.mega):
        parser.error("--dobles necesita sus propios equipos y entradas")
    if args.mega and not args.expansion:
        parser.error("el ensayo de megaevoluciones requiere --expansion")
    if args.expansion_invitado and not (args.invitado and args.expansion):
        parser.error("--expansion-invitado requiere --invitado y --expansion")
    if args.invitado and args.expansion and not args.expansion_invitado:
        parser.error("el ensayo cruzado con expansión requiere un paquete de cada edición")
    root = args.salida.resolve()
    root.mkdir(parents=True)
    parche = args.expansion.resolve() if args.expansion else None
    if not args.campo:
        parche = preparar_guion(args.cache / "rom.nds", root / "coliseo.g5rp", parche, args.dobles)
    parche_invitado = parche
    if args.invitado:
        parche_invitado = args.expansion_invitado.resolve() if args.expansion_invitado else None
        if not args.campo:
            parche_invitado = preparar_guion(args.invitado[0] / "rom.nds", root / "coliseo-invitado.g5rp",
                                             parche_invitado, args.dobles)
    if args.desincronizacion or args.reglas_incompatibles:
        parche_invitado = cambiar_potencia_placaje(args.cache / "rom.nds", root / "placaje-invitado.g5rp")
    replay = root / "replay.inputs"
    if repetir:
        cuadros = 15500
    elif args.equipar_antes:
        cuadros = 14200
    elif args.relevo:
        cuadros = 11500
    else:
        cuadros = 9500 if args.dobles and args.expansion else FRAMES
    inicio = ["1300-1305:start", "1500-1506:start"]
    if args.campo:
        inicio = [f"{i}-{i + 12}:l+r+select" for i in range(1000, 3000, 300)]
    if repetir:
        inicio += [f"{i}-{i + 12}:l+r+select" for i in range(8100, 9400, 300)]
    primer_boton = 3100 if args.campo else 1650
    if args.equipar_antes:
        inicio = [f"{i}-{i + 12}:l+r+select" for i in range(7800, 9800, 250)]
        primer_boton = 9950
    botones = [f"{i}-{i + 8}:a" for i in range(primer_boton, cuadros - 40, 100)]
    replay.write_text("\n".join([*inicio, *botones]) + "\n", encoding="ascii")
    replay_tardio = root / "replay-campo-invitado.inputs"
    if confirmar_campo:
        confirmaciones = [] if args.confirmacion_unilateral else [
            f"{i}-{i + 12}:l+r+select" for i in range(2800, 3300, 150)
        ]
        replay_tardio.write_text("\n".join([*confirmaciones, *botones]) + "\n", encoding="ascii")
    if args.reconexion:
        replay_tardio.write_text("\n".join([*inicio, *[b for b in botones if int(b.split("-")[0]) >= 8100]]) + "\n",
                                encoding="ascii")
    replay_equipo = root / "replay-equipo-anfitrion.inputs"
    if args.equipar_antes:
        bolsa = ["4000-4008:x"]
        bolsa += [f"{i}-{i + 5}:a" for i in (5900, 6000, 6150, 6350, 6550)]
        bolsa += [f"{i}-{i + 5}:b" for i in (6800, 7000, 7300)]
        replay_equipo.write_text("\n".join([*bolsa, *inicio, *botones]) + "\n", encoding="ascii")
    replay_mega = root / "replay-mega.inputs"
    if args.mega in ("invitado", "anfitrion"):
        if args.campo:
            inicio_mega = [*inicio, "3750-3756:r"]
            ataques_mega = [f"{i}-{i + 8}:a" for i in range(4100, cuadros - 40, 100)]
        else:
            inicio_mega = [*inicio, *[f"{i}-{i + 5}:r" for i in range(3100, 5200, 100)]]
            ataques_mega = botones
        replay_mega.write_text("\n".join([*inicio_mega, *ataques_mega]) + "\n", encoding="ascii")
    replay_relevo = root / "replay-relevo.inputs"
    if args.relevo:
        sin_elegir_primero = [f"{i}-{i + 8}:a" for i in range(1650, cuadros - 40, 100)
                             if i < 4400 or i > 6200]
        replay_relevo.write_text("\n".join(["1300-1305:start", "1500-1506:start", *sin_elegir_primero]) + "\n",
                                  encoding="ascii")
    espera = root / "espera.inputs"
    espera.write_text("\n".join(["1300-1305:start", "1500-1506:start", *botones[:6]]) + "\n", encoding="ascii")
    ip_anfitrion = str(args.directa) if args.directa else "127.0.0.1"
    familia = socket.AF_INET6 if args.directa and args.directa.version == 6 else socket.AF_INET
    with socket.socket(familia) as reservation:
        reservation.bind((ip_anfitrion, 0))
        puerto = reservation.getsockname()[1]
    ip_invitado, puerto_invitado = ip_anfitrion, puerto
    if args.latencia_ms or args.reconexion:
        ip_invitado = "127.0.0.1"
        puerto_invitado = repetir_enlace((ip_anfitrion, puerto), *(args.latencia_ms or (0, 0)),
                                         2 if repetir else 1, root / "join.log" if args.reconexion else None)
    casos = []
    evidencia = {}
    try:
        for rol, especie, mov, velocidad in (("host", 25, 33, 25), ("join", 19, 45, 70)):
            estado = root / rol
            cache, origen, parche_rol = args.cache, args.origen, parche
            if rol == "join":
                if args.invitado:
                    cache, origen = args.invitado
                parche_rol = parche_invitado
            pokemon = dict(species=especie, item=0, ability=0, moves=[[mov, 35]], level=10,
                           hp=16, max_hp=16, attack=40, defense=9, speed=velocidad, status=0)
            if rol == "host" and args.expansion:
                pokemon.update(species=851, form=1, ability=220, item=0 if args.equipar_antes else 661,
                               special_attack=70, moves=[[626, 15]])
            if rol == "host" and args.mega == "anfitrion":
                pokemon.update(species=6, form=0, ability=66, item=529)
            if rol == "join" and args.mega and args.mega != "anfitrion":
                permanente = args.mega == "permanente"
                pokemon.update(species=6, form=int(permanente), ability=181 if permanente else 66,
                               item=0 if permanente else 529, special_defense=8)
            equipo = [pokemon]
            if args.dobles:
                if rol == "host":
                    pokemon.update(moves=[[57, 15]], special_attack=100)
                    equipo.append(dict(pokemon, species=60, form=0, item=0, ability=11,
                                       moves=[[45, 35]], speed=20))
                else:
                    equipo.append(dict(pokemon, species=263, speed=60))
            if args.relevo and rol == "join":
                equipo.append(dict(pokemon, species=263, speed=60))
            QA["prepare_save"](origen, estado, equipo)
            guardado = estado / "save.bin"
            firmware = estado / "firmware.bin"
            original = sha(guardado), sha(firmware)
            entradas = replay_equipo if rol == "host" and args.equipar_antes else replay
            if rol == "join" and (confirmar_campo or args.reconexion):
                entradas = replay_tardio
            if rol == "join" and args.desconexion:
                entradas = espera
            if rol == "join" and args.relevo:
                entradas = replay_relevo
            if (rol, args.mega) in (("join", "invitado"), ("host", "anfitrion")):
                entradas = replay_mega
            entorno = {
                **os.environ,
                "GEN5_RUNTIME_WORKER": "1",
                "GEN5_LOCAL_BATTLE": f"{rol}:{puerto if rol == 'host' else puerto_invitado}",
                "GEN5_LOCAL_BATTLE_NATIVE": "1",
                "GEN5_LOCAL_BATTLE_MODE": "double" if args.dobles else "single",
                "GEN5_LOCAL_BATTLE_CROSS_EDITION": "1" if args.invitado else "0",
                "GEN5_STATE_DIR": str(estado),
                "GEN5_LOCAL_BATTLE_FIELD": "1" if args.campo else "0",
                "GEN5_AUTO_CONTINUE": "1" if args.campo else "0",
                "GEN5_ROM_PATCH": str(parche_rol) if parche_rol else "",
                "GEN5_INPUT_FILE": str(entradas),
                "GEN5_BATTLE_STATE_DEBUG": "1",
                "GEN5_OVERLAY_LOG": str(root / f"{rol}-overlays.txt"),
                "GEN5_BOOT_SECONDS": "75",
                "GEN5_SCREEN_EVERY": "400",
            }
            if not parche_rol:
                entorno.pop("GEN5_ROM_PATCH")
            if args.latencia_ms or repetir or args.equipar_antes:
                entorno["GEN5_BOOT_FPS"] = "240"
            if rol == "host" and args.equipar_antes:
                entorno["GEN5_TOUCH"] = "4600-4607:60:92,5500-5506:180:47"
                entorno["GEN5_SCREEN_RANGE"] = "4350-7500:350"
            if repetir:
                entorno["GEN5_BOOT_SECONDS"] = "95"
                entorno["GEN5_SCREEN_EVERY"] = "1600"
            if rol == "join" and args.relevo:
                entorno["GEN5_TOUCH"] = ",".join(
                    f"{f + d}-{f + d + 8}:{x}:{y}"
                    for f in (4700, 5000, 5300, 5600, 5900)
                    for d, x, y in ((0, 187, 32), (100, 128, 106))
                )
                entorno["GEN5_SCREEN_RANGE"] = "4500-6200:100"
            if args.expansion:
                entorno.update(GEN5_SPECIES_LIMIT="1131", GEN5_FAIRY="572", GEN5_ITEMS=f"{parche_rol}.objetos",
                               GEN5_ABILITY_MAP=f"{parche_rol}.habilidades", GEN5_ICON_PALETTES=f"{parche_rol}.paletas")
            if args.mega:
                entorno["GEN5_MEGA_DEBUG"] = str(root / f"{rol}-mega.log")
                if args.campo and entradas == replay_mega:
                    entorno["GEN5_TOUCH"] = "3000-3008:128:93"
            comando = [str(args.gen5.resolve()), "boot", str(cache.resolve()), str(cuadros),
                       str(root / f"{rol}-pantallas")]
            if args.directa:
                for variable in tuple(entorno):
                    if variable.startswith("GEN5_LOCAL_BATTLE"):
                        entorno.pop(variable)
                ip, port = (ip_anfitrion, puerto) if rol == "host" else (ip_invitado, puerto_invitado)
                direccion = f"[{ip}]:{port}" if ":" in ip else f"{ip}:{port}"
                comando.append(f"--coliseo-{rol}={direccion}")
                if args.dobles:
                    comando.append("--coliseo-doubles")
            with (root / f"{rol}.log").open("wb") as log:
                proc = subprocess.Popen(comando, env=entorno, stdout=log, stderr=subprocess.STDOUT)
            casos.append((rol, proc, guardado, original))
            if rol == "host" and args.probar_puerto:
                limite = time.monotonic() + 10
                while True:
                    try:
                        socket.create_connection((ip_anfitrion, puerto), timeout=1).close()
                        break
                    except ConnectionRefusedError:
                        if time.monotonic() >= limite or proc.poll() is not None:
                            raise
                        time.sleep(0.03)
        if args.desconexion:
            desconectar_invitado(casos, root)
        for rol, proc, guardado, original in casos:
            code = proc.wait(timeout=105 if repetir else 85)
            run = (root / f"{rol}.log").read_text(encoding="utf-8", errors="replace")
            for line in run.splitlines():
                if "native " in line or "private " in line or "stopped:" in line:
                    print(rol, line)
            if sha(guardado) != original[0]:
                raise RuntimeError(f"El guardado de {rol} cambió")
            if args.directa and sha(guardado.with_name("firmware.bin")) != original[1]:
                raise RuntimeError(f"El firmware de {rol} cambió")
            print(rol, f"salida {code}, guardado SHA-256 {original[0]}")
            if args.desconexion:
                if rol == "host" and (code != 0 or "the other process closed the connection" not in run
                                      or "aborted and returned to the field, adventure team unchanged: true" not in run):
                    raise RuntimeError("El anfitrión no regresó al campo tras perder al invitado")
            elif args.confirmacion_unilateral:
                recibio = "private link received the peer's field team" in run
                ofrecio = "private link offered the current field team" in run
                if code != 0 or ofrecio != (rol == "host") or recibio != (rol == "join"):
                    raise RuntimeError(f"{rol} no permaneció disponible para la segunda confirmación")
                if "native Coliseum event started" in run:
                    raise RuntimeError(f"{rol} abrió el Coliseo sin confirmación del invitado")
            elif args.reglas_incompatibles:
                if code == 0 or "incompatible battle data" not in run:
                    raise RuntimeError(f"{rol} no rechazó las reglas incompatibles")
                if "private link connected" in run or "native Coliseum event started" in run:
                    raise RuntimeError(f"{rol} intercambió equipos o abrió el Coliseo con reglas incompatibles")
            elif args.desincronizacion:
                if code != 0 or "aborted and returned to the field, adventure team unchanged: true" not in run:
                    raise RuntimeError(f"{rol} no canceló el combate tras la discrepancia")
                motivo = ("battle commands differ from the native checker's simulation" if rol == "join"
                          else "the other process closed the connection")
                if motivo not in run:
                    raise RuntimeError(f"{rol} no registró la causa esperada de la cancelación")
            else:
                sesiones = run.split("gen5: private link reconnected in the field")
                if len(sesiones) != (2 if repetir else 1):
                    raise RuntimeError(f"{rol} inició {len(sesiones)} conexiones con el juego abierto")
                if args.reconexion:
                    primero = sesiones.pop(0)
                    if ("aborted and returned to the field, adventure team unchanged: true" not in primero
                            or "the other process closed the connection" not in primero
                            or "received 0x107" not in primero):
                        raise RuntimeError(f"{rol} no canceló el primer combate tras la pérdida de conexión")
                evidencia[rol] = []
                for sesion in sesiones:
                    if args.campo:
                        confirmaciones = [
                            sesion.find("private link offered the current field team"),
                            sesion.find("private link received the peer's field team"),
                        ]
                        inicio_coliseo = sesion.find("native Coliseum event started")
                        if not all(0 <= marca < inicio_coliseo for marca in confirmaciones):
                            raise RuntimeError(f"{rol} abrió el Coliseo antes de validar ambas confirmaciones")
                    evidencia[rol].append(comprobar(
                        rol, code, sesion, bool(args.expansion), args.dobles, args.mega, args.relevo,
                        704 if args.equipar_antes else 661,
                    ))
        if evidencia and evidencia["host"] != evidencia["join"]:
            raise RuntimeError("Las dos instancias discrepan en el RNG o el estado tras las acciones")
    finally:
        for _, proc, _, _ in casos:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=5)


if __name__ == "__main__":
    main()
