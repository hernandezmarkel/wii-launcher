"""Lector de las fuentes de Blanco 2 y Negro 2 (a/0/2/3): anchura de avance y dibujo de los glifos.

Sigue gf_font.c: la cabecera FINF estándar, las anchuras en el formato propio de Game Freak (tres anchuras comunes,
una clase de 2 bits por glifo, una tabla hash y cubos de excepciones) y celdas con x, anchura y avance delante de los
píxeles. La anchura de una línea es la de GFL_FontGetLineWidth: avance de cada carácter más el espaciado.
"""

import struct


class Nftr:
    def __init__(self, data):
        data = bytes(data)
        assert data[:4] == b"RTFN", "no es NFTR"
        self.data = data
        (self.font_type, self.line_feed, self.alter, self.def_left, self.def_glyph,
         self.def_char, self.encoding, glyphs, widths, maps) = struct.unpack_from("<BBHbBBBIII", data, 0x18)
        (self.cell_w, self.cell_h, self.cell_size, self.baseline, self.max_w,
         self.bpp, self.flags) = struct.unpack_from("<BBHbBBB", data, glyphs)
        self.glyphs = glyphs + 8
        self.wblob = data[widths:maps]
        self.map = {}
        at = maps
        while at and at + 12 <= len(data):  # el último enlace del juego apunta fuera del archivo
            first, last, method, _, nxt = struct.unpack_from("<HHHHI", data, at)
            body = at + 12
            if method == 0:
                base = struct.unpack_from("<H", data, body)[0]
                for c in range(first, last + 1):
                    self.map.setdefault(c, base + c - first)
            elif method == 1:
                for k, c in enumerate(range(first, last + 1)):
                    self.map.setdefault(c, struct.unpack_from("<H", data, body + 2 * k)[0])
            else:
                count = struct.unpack_from("<H", data, body)[0]
                for k in range(count):
                    c, index = struct.unpack_from("<HH", data, body + 2 + 4 * k)
                    self.map.setdefault(c, index)
            at = nxt
        self.unknown = self.map.get(ord("?"), 0)

    def index(self, c):
        return self.map.get(c, self.unknown)

    def glyph_width(self, index):
        w = self.wblob
        bit = index * 2
        bits_at, hash_at, buckets_at = struct.unpack_from("<III", w, 4)
        klass = (w[bits_at + (bit >> 3)] >> (6 - (bit & 7))) & 3
        if klass < 3:
            return w[klass]
        parity = ((index >> 12) ^ (index >> 11) ^ (index >> 10) ^ (index >> 9)) & 1
        value = struct.unpack_from("<b", w, hash_at + (((index & 0x1FF) ^ (parity << 3)) & 0x1FF))[0]
        if value >= 0:
            return value
        at = buckets_at
        for _ in range(-value - 1):
            at += w[at] * 3 + 1
        for k in range(w[at]):
            e = at + 1 + 3 * k
            if index == (w[e] << 8 | w[e + 1]):
                return w[e + 2]
        return self.def_char

    def advance(self, c):
        return self.glyph_width(self.index(c))

    def width(self, text, spacing=0):
        return sum(self.advance(ord(c)) + spacing for c in text)

    def glyph(self, c):
        index = self.index(c)
        cell = self.data[self.glyphs + index * self.cell_size:self.glyphs + (index + 1) * self.cell_size]
        bits = int.from_bytes(cell[3:], "big")
        total = (self.cell_size - 3) * 8
        rows = []
        for y in range(self.cell_h):
            row = []
            for x in range(self.cell_w):
                shift = total - (y * self.cell_w + x + 1) * self.bpp
                row.append((bits >> shift) & ((1 << self.bpp) - 1) if shift >= 0 else 0)
            rows.append(row)
        return rows, cell[0]

    def render(self, text, spacing=0, width=None):
        """Filas de índices de color (0 fondo); con width, recorta como una ventana de esa anchura."""
        full = self.width(text, spacing)
        width = full if width is None else width
        canvas = [[0] * max(width, 1) for _ in range(self.cell_h)]
        x = 0
        for c in text:
            rows, left = self.glyph(ord(c))
            for y, row in enumerate(rows):
                for gx, value in enumerate(row):
                    px = x + left + gx
                    if value and 0 <= px < width:
                        canvas[y][px] = value
            x += self.advance(ord(c)) + spacing
        return canvas
