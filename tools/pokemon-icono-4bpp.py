"""Convierte un icono local con transparencia a caracteres y paleta de objetos de Gen V."""

import argparse
from pathlib import Path
import struct

from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('png', type=Path)
    parser.add_argument('salida', type=Path)
    args = parser.parse_args()

    with Image.open(args.png) as source:
        icon = source.convert('RGBA')
    opaque = icon.getchannel('A').point(lambda alpha: 255 if alpha >= 128 else 0)
    bounds = opaque.getbbox()
    if bounds is None or opaque.getextrema()[0] != 0:
        parser.error('El icono necesita silueta y fondo transparente')
    icon = icon.crop(bounds)
    icon.thumbnail((24, 24), Image.Resampling.NEAREST)
    pixels = [(x, y, rgba[:3]) for y in range(icon.height) for x in range(icon.width)
              if (rgba := icon.getpixel((x, y)))[3] >= 128]
    if not pixels:
        parser.error('La silueta no se conserva al reducir el icono')

    samples = Image.new('RGB', (len(pixels), 1))
    samples.putdata([rgb for _, _, rgb in pixels])
    indexed = samples.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    palette = indexed.getpalette()
    colors = [0]
    for i in range(15):
        r, g, b = palette[3 * i:3 * i + 3]
        colors.append((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))
    chars = bytearray(512)
    dx, dy = (32 - icon.width) // 2, (32 - icon.height) // 2
    for (x, y, _), color in zip(pixels, indexed.getdata()):
        x, y = x + dx, y + dy
        tile = y // 8 * 4 + x // 8
        offset = tile * 32 + (y % 8) * 4 + (x % 8) // 2
        chars[offset] |= (color + 1) << (4 * (x % 2))
    with args.salida.open('xb') as output:
        output.write(chars + struct.pack('<16H', *colors))


if __name__ == '__main__':
    main()
