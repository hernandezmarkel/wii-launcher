"""Atlas de nombres de movimiento: mide cada nombre con la fuente del juego en cada pantalla que lo muestra.

Usa la anchura de avance real de la fuente (a/0/2/3, archivo 0) y simula el ajuste del runtime (Gen5 text_fit.rs):
tras cada carácter, si el resto de la línea pasaría del borde del mapa de bits, x retrocede el exceso repartido (redondeado) entre los huecos que quedan,
como mucho 2 px por carácter. Escribe un PNG por pantalla con los nombres que necesitan ajuste (arriba sin ajuste,
recortado como lo recortaría el juego; abajo con él) y un JSON con la medida de los 834 nombres.
"""

import argparse
import json
from pathlib import Path
import runpy
import struct
import zlib

MAX_PULL = 2
SCALE = 2

# Pantalla: (anchura del mapa de bits, x inicial, alineación, origen en el código del juego)
SCREENS = {
    "resumen": (88, 3, "izquierda", "Datos del Pokémon, placas de ataque (p_sta_skill): mapa de 11 casillas"),
    "ficha-combate": (88, 0, "izquierda", "Combate, Pokémon > Movimientos > ataque (b_plist_bmp, ventana {4,4,11,2})"),
    "tutor-conocidos": (88, 0, "izquierda", "Tutor y recordador, ataques que ya sabe (move_tutor_main, ventana 14: 11 casillas)"),
    "caja": (88, 0, "izquierda", "Caja, ataques del Pokémon (box2_bmp, ventana {4,19,16,11,8})"),
    "bolsa-fila-mt": (96, 0, "izquierda", "Bolsa, fila de MT (itemmenu_disp, mapa de 12x2 casillas)"),
    "salon-fama-pc": (96, 0, "columna", "PC del Salón de la Fama, dos columnas de 96 px (hall_of_fame_pc_bmp)"),
    "intercambio-derecha": (248, 152, "izquierda", "Intercambio, resumen ancho: x = 152 en 31 casillas (pokemontrade_message)"),
    "intercambio-lado": (128, 16, "izquierda", "Intercambio, resumen lateral: x = 16 en 16 casillas (pokemontrade_message)"),
    "lista-combate": (112, None, "centrado", "Combate, Pokémon > Movimientos (b_plist_bmp, ventanas de 14 casillas)"),
    "botones-combate": (128, None, "centrado", "Combate, botones de ataque (btlv_input, mitades de 128 px)"),
}


def fitted_positions(font, text, start, width):
    """Posición x de cada carácter con el ajuste del runtime."""
    advances = [font.advance(ord(c)) for c in text]
    x, out = start, []
    for i, adv in enumerate(advances):
        out.append(x)
        x += adv
        rest, count = sum(advances[i + 1:]), len(advances) - i - 1
        over = x + rest - width
        if over > 0 and count and x < width:
            x -= min(MAX_PULL, (2 * over + count) // (2 * count))
    return out, x


def draw(font, text, positions, width, rows_out, row):
    """Pinta el texto en las filas y cuenta píxeles de tinta que pisan otra letra."""
    collisions, owner = 0, {}
    for k, (c, x) in enumerate(zip(text, positions)):
        glyph, left = font.glyph(ord(c))
        for y, line in enumerate(glyph):
            for gx, value in enumerate(line):
                px = x + left + gx
                if not value or not 0 <= px < width:
                    continue
                key = (y, px)
                if value == 1 and owner.get(key, k) != k:
                    collisions += 1
                if value == 1 or key not in owner:
                    owner[key] = k
                    rows_out[row + y][px] = value
    return collisions


def png(path, rows):
    palette = {0: (248, 248, 248), 1: (40, 40, 40), 2: (160, 160, 160), 3: (210, 210, 210),
               8: (220, 40, 40), 9: (230, 230, 245)}
    h, w = len(rows) * SCALE, len(rows[0]) * SCALE
    raw = bytearray()
    for line in rows:
        scan = bytearray()
        for v in line:
            scan += bytes(palette.get(v, (0, 0, 0))) * SCALE
        for _ in range(SCALE):
            raw += b"\0" + scan
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("g5rp", type=Path)
    parser.add_argument("salida", type=Path)
    parser.add_argument("--nombres", type=Path, help="Parche de una partida, para leer los nombres corregidos")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    nds = runpy.run_path(str(root / "pokemon-auditar-iconos.py"))
    Nftr = runpy.run_path(str(root / "pokemon-fuente-nftr.py"))["Nftr"]
    with nds["image"](args.rom, args.g5rp) as rom:
        fonts = nds["narc"](nds["file_at"](rom, nds["file_id"](rom, "a/0/2/3")))
        texts = nds["narc"](nds["file_at"](rom, nds["file_id"](rom, "a/0/0/2")))
        game = bytes(rom[12:16]).decode("ascii")
    if args.nombres:
        with nds["image"](args.rom, args.nombres) as rom:
            texts = nds["narc"](nds["file_at"](rom, nds["file_id"](rom, "a/0/0/2")))
    font = Nftr(fonts[0])
    names = nds["labels"](texts[403])
    moves = [(i, n.strip()) for i, n in enumerate(names) if i and n.strip() and n.strip() not in ("-", "---")]
    args.salida.mkdir(parents=True, exist_ok=True)
    report = {"edicion": game, "fuente": "a/0/2/3 archivo 0", "ajuste_maximo_px": MAX_PULL, "pantallas": {}}
    for screen, (width, start, align, origin) in SCREENS.items():
        rows, entries = [], []
        limit = 96 if align == "columna" else width
        for move, name in moves:
            natural = font.width(name)
            x0 = (width - natural) // 2 if start is None else start
            available = limit - x0
            entry = {"id": move, "nombre": name, "px": natural, "disponible": available}
            if natural <= available:
                entry["estado"] = "cabe"
            elif align != "izquierda":
                entry["estado"] = "no cabe"
            else:
                positions, end = fitted_positions(font, name, x0, width)
                entry["estado"] = "ajustado" if end <= width else "recortado"
                entry["px_ajustado"] = end - x0
                canvas = [[9 if c >= width else 0 for c in range(width + 24)] for _ in range(font.cell_h * 2 + 3)]
                draw(font, name, [x0 + sum(font.advance(ord(c)) for c in name[:k]) for k in range(len(name))],
                     width, canvas, 0)
                entry["pisadas"] = draw(font, name, positions, width, canvas, font.cell_h + 2)
                for line in canvas:
                    line[width] = 8
                rows += canvas
            entries.append(entry)
        tally = {state: sum(e["estado"] == state for e in entries) for state in ("cabe", "ajustado", "recortado", "no cabe")}
        report["pantallas"][screen] = {"origen": origin, "ancho_px": width, "x": start, "alineacion": align,
                                       "recuento": tally, "maximo_px": max(e["px"] for e in entries),
                                       "ajustados": [e for e in entries if e["estado"] != "cabe"]}
        if rows:
            png(args.salida / f"{game}-{screen}.png", rows)
        print(game, screen, tally)
    (args.salida / f"{game}-atlas.json").write_text(json.dumps(report, indent=1, ensure_ascii=False), encoding="utf-8",
                                                    newline="\n")
    bad = [s for s, r in report["pantallas"].items() if r["recuento"]["recortado"] or r["recuento"]["no cabe"]]
    return int(bool(bad))


if __name__ == "__main__":
    raise SystemExit(main())
