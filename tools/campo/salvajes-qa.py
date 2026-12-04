"""salvajes-qa.py <rom> <paquete G5RP> <zona> [<salida> <especie> [<nivel>]]: solo QA. Muestra los encuentros de
hierba de la zona (a/1/2/7, índice en el byte 0x14 de la cabecera de zona). Con <salida>, escribe una copia del paquete (y sus
auxiliares) con tasa de hierba 50 y cuyos doce huecos de hierba normal de todas las estaciones son <especie> al <nivel> (por defecto, el del
primer hueco). La especie es el índice interno (las nuevas, 756 + nacional − 650)."""
import runpy
import struct
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
NDS = runpy.run_path(str(TOOLS / 'pokemon-auditar-iconos.py'))
QA = runpy.run_path(str(TOOLS / 'pokemon-qa-combate.py'))
SEASON = 0xE8  # 7 tasas + relleno, 12 huecos de hierba, 12 de hierba alta, 12 de hierba especial, agua...

rom_path, patch, zone = Path(sys.argv[1]), Path(sys.argv[2]), int(sys.argv[3])
with NDS['image'](rom_path, patch) as rom:
    headers = NDS['narc'](NDS['file_at'](rom, NDS['file_id'](rom, 'a/0/1/2')))[0]
    index = headers[zone * 0x30 + 0x14]  # un byte; el siguiente no es parte del índice
    table = NDS['narc'](NDS['file_at'](rom, NDS['file_id'](rom, 'a/1/2/7')))[index]
print(f'zona {zone}: encuentros {index}, {len(table)} bytes, {len(table) // SEASON} estaciones')
for season in range(len(table) // SEASON):
    base = season * SEASON
    slots = [struct.unpack_from('<HBB', table, base + 8 + 4 * k) for k in range(12)]
    print(f'  estación {season}: tasa hierba {table[base]}', [(s & 0x7FF, s >> 11, lo, hi) for s, lo, hi in slots])
if len(sys.argv) > 4:
    out, species = Path(sys.argv[4]), int(sys.argv[5])
    edits = []
    for season in range(len(table) // SEASON):
        base = season * SEASON
        level = int(sys.argv[6]) if len(sys.argv) > 6 else table[base + 10]
        # Tasa de hierba 50 (la Ruta 19 tiene 1) para que el encuentro salga al primer paseo.
        part = bytes([50]) + table[base + 1:base + 8] + b''.join(struct.pack('<HBB', species, level, level) for _ in range(12))
        edits.append(('a/1/2/7', index, base, part.hex()))
    QA['prepare_patch'](rom_path, patch, out, edits)
    print('copia con', species, 'en', out)
