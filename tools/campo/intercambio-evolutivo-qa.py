"""Prepara cuatro intercambios reproducibles en una copia de QA local."""

import argparse
import json
import os
import re
import runpy
import shutil
import struct
import subprocess
import sys
from pathlib import Path


CAMPO = Path(__file__).resolve().parent
QA = runpy.run_path(str(CAMPO.parent / "pokemon-qa-combate.py"))
NDS = QA["NDS"]
EDICIONES = {"IRES": "0217A8F", "IRDS": "0217A91"}
OFERTAS = ((788, 704), (790, 705), (788, 705), (790, 704))


def preparar_codigo(cache, salida, sitio):
    generado = cache / "recomp"
    ov33 = (generado / "ov033.c").read_text(encoding="utf-8")
    # Tras registrar el recibido, enlaza UPDATE_PARTY con CHECK_EVOLUTION.
    # Conserva la transición a FINISH que utiliza el estado de evolución.
    registro = re.compile(
        rf"(/\* {sitio}[0-9A-F]: bl 0x0200D568 \*/[^\n]*\n[^\n]*\n"
        r"    f_main_0200D568\(cpu\);)\n"
        r"(L_[0-9A-F]+:;[\s\S]{1,250}?)(L_[0-9A-F]+):;"
    )
    ov33, cambios = registro.subn(r"\1\n    r[0] = 3u;\n    goto \3;\n\2\3:;", ov33)
    if cambios != 1:
        raise ValueError("No se encontró la transición esperada del ov033 español")
    destino = salida / "cache"
    (destino / "recomp/build").mkdir(parents=True)
    for archivo in ("manifest.json", "rom.nds", "build.json"):
        os.link(cache / archivo, destino / archivo)
    for archivo in (cache / "code").rglob("*"):
        if archivo.is_file():
            copia = destino / archivo.relative_to(cache)
            copia.parent.mkdir(parents=True, exist_ok=True)
            os.link(archivo, copia)
    for archivo in generado.iterdir():
        if archivo.is_file() and archivo.name != "ov033.c":
            os.link(archivo, destino / archivo.relative_to(cache))
    cabeceras = max((generado / nombre).stat().st_mtime_ns for nombre in ("gen5rt.h", "recomp.h"))
    for fuente in generado.glob("*.c"):
        if fuente.name == "ov033.c":
            continue
        objeto = generado / "build" / f"{fuente.name}.o"
        if objeto.is_file() and objeto.stat().st_mtime_ns >= max(cabeceras, fuente.stat().st_mtime_ns):
            os.link(objeto, destino / objeto.relative_to(cache))
    (destino / "recomp/ov033.c").write_text(ov33, encoding="utf-8")


def preparar_ofertas(rom, base, salida):
    with NDS["image"](rom, base) as imagen:
        def banco(ruta):
            return NDS["narc"](NDS["file_at"](imagen, NDS["file_id"](imagen, ruta)))

        evoluciones = banco("a/0/1/9")
        for origen, objeto, destino in ((788, 704, 789), (790, 705, 791)):
            if (6, objeto, destino) not in struct.iter_unpack("<3H", evoluciones[origen]):
                raise ValueError(f"Falta el método 6 para la especie {origen} y el objeto {objeto}")
        guiones = banco("a/0/5/6")[1240]
        ofertas = banco("a/1/6/3")
        cambios = []
        for indice, (especie, objeto) in enumerate(OFERTAS, 1):
            oferta_id = 23 + indice
            entrada = 4 * indice
            guion_at = entrada + 4 + struct.unpack_from("<i", guiones, entrada)[0]
            if struct.unpack_from("<HH", guiones, guion_at + 2) != (40, 0x800C):
                raise ValueError(f"El guion original {7000 + indice} no es una bola")
            guion = struct.pack("<6H", 46, 436, oferta_id, 0, 47, 2)
            cambios.append(("a/0/5/6", 1240, guion_at, guion.hex()))
            oferta = bytearray(ofertas[oferta_id])
            if struct.unpack_from("<I", oferta)[0] != oferta_id:
                raise ValueError(f"Falta la oferta nativa {oferta_id}")
            struct.pack_into("<III", oferta, 4, especie, 0, 25)
            struct.pack_into("<I", oferta, 12 * 4, 255)
            struct.pack_into("<I", oferta, 19 * 4, objeto)
            cambios.append(("a/1/6/3", oferta_id, 0, oferta.hex()))
    QA["prepare_patch"](rom, base, salida / "escenarios.g5rp", cambios)


def preparar_estados(origen, salida):
    for indice in range(4):
        estado = salida / f"estado-{indice}"
        estado.mkdir()
        shutil.copyfile(origen / "firmware.bin", estado / "firmware.bin")
        if indice == 0:
            shutil.copyfile(origen / "save.bin", estado / "save.bin")
        else:
            subprocess.run(
                [sys.executable, CAMPO / "actor-qa.py", origen / "save.bin", estado / "save.bin",
                 "7001", str(7001 + indice)],
                check=True,
            )
    inicio = ["1300-1305:start", "1500-1506:start"]
    guardar = ["10700-10708:x", "11900-11908:a", "12500-12508:a", "13100-13108:a"]
    for nombre, pulsaciones in (("positivo", 25), ("negativo", 13)):
        teclas = [f"{f}-{f + 8}:a" for f in range(1650, 1650 + pulsaciones * 150, 150)]
        (salida / f"{nombre}.inputs").write_text("\n".join(inicio + teclas + guardar) + "\n", encoding="ascii")
    (salida / "guardar.touches").write_text("11300-11312:60:142\n", encoding="ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path, help="caché española compilada, fuera de la salida")
    parser.add_argument("paquete", type=Path, help="G5RP de la expansión con sus auxiliares")
    parser.add_argument("estado", type=Path, help="copia de QA situada frente a la bola 7001")
    parser.add_argument("salida", type=Path, help="directorio nuevo en el mismo volumen de la caché")
    args = parser.parse_args()
    cache, salida = args.cache.resolve(), args.salida.resolve()
    if salida.exists() or salida.is_relative_to(cache):
        parser.error("la salida debe ser nueva y quedar fuera de la caché de origen")
    manifest = json.loads((cache / "manifest.json").read_text(encoding="utf-8"))
    sitio = EDICIONES.get(manifest["game_code"])
    if sitio is None:
        parser.error("se requiere una caché española de Negro 2 o Blanco 2")
    preparar_codigo(cache, salida, sitio)
    preparar_ofertas(cache / "rom.nds", args.paquete, salida)
    preparar_estados(args.estado, salida)
    print(f"Compilar solo el ov033 preparado con gen5 build \"{salida / 'cache'}\".")


if __name__ == "__main__":
    main()
