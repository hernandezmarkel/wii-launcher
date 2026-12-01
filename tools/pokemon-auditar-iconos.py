"""Verifica los iconos de una edición y genera un atlas HTML local de los objetos de G5IT."""

import argparse
import base64
from contextlib import contextmanager
import hashlib
import html
import json
import mmap
from pathlib import Path
import runpy
import struct
import zlib


SIGNATURE = bytes.fromhex("fd 03 fe 03 02 00 03 00 04 00 05 00 06 00 07 00")
FALLBACKS = {
    "Gema Hada": ("fairy-gem", "https://bulbapedia.bulbagarden.net/wiki/Fairy_Gem"),
    "Baya Hibis": ("roseli-berry", "https://github.com/msikma/pokesprite/blob/master/items/berry/roseli.png"),
}


def u16(data, at):
    return struct.unpack_from("<H", data, at)[0]


def u32(data, at):
    return struct.unpack_from("<I", data, at)[0]


@contextmanager
def image(path, patch=None):
    with path.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_COPY) as rom:
        if patch:
            payload = patch.read_bytes()
            if payload[:8] != b"G5RP\x01\0\0\0":
                raise ValueError(f"G5RP inválido: {patch}")
            cursor = 12
            for _ in range(u32(payload, 8)):
                offset, size = struct.unpack_from("<QI", payload, cursor)
                cursor += 12
                rom[offset:offset+size] = payload[cursor:cursor+size]
                cursor += size
            if len(payload) != cursor:
                raise ValueError(f"G5RP truncado: {patch}")
        yield rom


def file_id(rom, path):
    fnt = u32(rom, 0x40)
    directory = 0
    for part in path.split("/"):
        row = fnt + directory * 8
        offset = fnt + u32(rom, row)
        index = u16(rom, row + 4)
        while True:
            token = rom[offset]
            if token == 0:
                raise ValueError(f"Archivo ausente: {path}")
            length = token & 127
            name = rom[offset+1:offset+1+length].decode("ascii")
            offset += length + 1
            if token & 128:
                if name == part:
                    directory = u16(rom, offset) & 4095
                    break
                offset += 2
            elif name == part:
                return index
            else:
                index += 1
    raise ValueError(f"No es un archivo: {path}")


def file_at(rom, index):
    start, end = struct.unpack_from("<II", rom, u32(rom, 0x48) + index*8)
    return rom[start:end]


def narc(data):
    count = u16(data, 24)
    names = 16 + u32(data, 20)
    block = names + u32(data, names+4)
    if data[:4] != b"NARC" or data[block:block+4] != b"GMIF":
        raise ValueError("NARC inválido")
    return [data[block+8+start:block+8+end] for start, end in struct.iter_unpack("<II", data[28:28+count*8])]


def labels(data):
    size, section = u16(data, 2), u32(data, 12)
    out = []
    for i in range(size):
        row = section + 4 + 8*i
        at, count = section + u32(data, row), u16(data, row+4)
        if count == 0:
            out.append("")
            continue
        key = u16(data, at+2*(count-1)) ^ 0xffff
        words = []
        for j in range(count-1, -1, -1):
            words.append(u16(data, at+2*j) ^ key)
            key = ((key >> 3) | (key << 13)) & 0xffff
        out.append("".join(chr(c) for c in words[:0:-1]))
    return out


def decode_icon(chars, palette):
    if (len(chars), len(palette)) != (560, 552) or chars[:4] != b"RGCN" or palette[:4] != b"RLCN":
        raise ValueError("El icono no está en formato RGCN/RLCN nativo")
    entries = struct.unpack_from("<16H", palette, 0x28)
    colors = [tuple(((c >> k) & 31) * 255 // 31 for k in (0, 5, 10)) + (255 if i else 0,)
              for i, c in enumerate(entries)]
    pixels, points = [], []
    for y in range(32):
        for x in range(32):
            tile = (y//8)*4 + x//8
            byte = chars[0x30+tile*32+(y%8)*4+(x%8)//2]
            ink = (byte >> (4*(x%2))) & 15
            pixels.extend(colors[ink])
            if ink:
                points.append((x, y))
    if not points or len(points) == 1024:
        raise ValueError("Icono vacío o sin transparencia")
    x, y = zip(*points)
    return bytes(pixels), (min(x), min(y), max(x), max(y))


def png(width, height, rgba):
    def chunk(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name+data))
    scanlines = b"".join(b"\0" + rgba[i:i+4*width] for i in range(0,len(rgba),4*width))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width,height,8,6,0,0,0))
            + chunk(b"IDAT", zlib.compress(scanlines)) + chunk(b"IEND", b""))


def audit(args):
    importer = runpy.run_path(str(Path(__file__).with_name("pokemon-mapear-boundless.py")))
    autoload = importer["boundless_autoload"](args.source)
    # GetItemGraphicsDatID delega en el índice compacto (ARM9 0x022110C0).
    omitted = sorted(struct.unpack_from("<287H", autoload, 0x02212C60 - 0x021FD080))
    if len(set(omitted)) != 287:
        raise ValueError("Tabla compacta de objetos inesperada")
    with image(args.source) as source:
        origin = narc(file_at(source, file_id(source, "a/0/2/5")))
        origin_names = labels(narc(file_at(source, file_id(source, "a/0/0/2")))[64])
    with image(args.rom,args.before) as before, image(args.rom,args.after) as after:
        index = file_id(before, "a/0/2/5")
        old, new = (narc(file_at(rom, index)) for rom in (before,after))
        changed = [i for i in range(u32(before,0x4c)//8) if file_at(before,i) != file_at(after,i)]
        if changed != [index] or new[:len(old)] != old:
            raise ValueError("Se han alterado datos o miembros gráficos preexistentes")
        names = labels(narc(file_at(after, file_id(after, "a/0/0/2")))[64])
    table = Path(str(args.before)+".objetos").read_bytes()
    if table != Path(str(args.after)+".objetos").read_bytes() or table[:5] != b"G5IT\x03":
        raise ValueError("No coinciden las tablas de objetos de las dos bases")
    records = {row["nombre_es"]:row for row in map(json.loads,args.manifest.read_text(encoding="utf-8").splitlines())}
    arm = args.arm9.read_bytes()
    start = arm.index(SIGNATURE)
    if arm.count(SIGNATURE) != 1:
        raise ValueError("Tabla ARM9 de iconos ambigua")
    members = new[-1]
    if members[:6] != b"G5IO\x01\0" or len(members) != 8+6*u16(members,6):
        raise ValueError("Falta un G5IO válido al final del banco")
    changes = {i:(c,p) for i,c,p in struct.iter_unpack("<3H",members[8:])}
    if len(changes) != u16(members,6):
        raise ValueError("Hay IDs de objeto duplicados en G5IO")
    added = set()
    for i in range(1,639):
        at = 16 + 8*i
        kind, _, _, chars, palette = struct.unpack_from("<BB3H",table,at)
        if not chars:
            continue
        added.add(i)
        if not palette:
            chars, palette = struct.unpack_from("<HH",arm,start+chars*4)
        old_image, old_box = decode_icon(old[chars],old[palette])
        new_image, new_box = old_image, old_box
        row = records.get(names[i], {}).copy()
        if bool(row) != (i in changes):
            raise ValueError(f"Cobertura incorrecta de {i} {names[i]}")
        if row:
            c, p = changes[i]
            member = row["miembro"]
            source_id = row["origen"]
            if not 639 <= source_id <= 1178 or source_id in omitted or member != (
                1025 + 2 * (source_id - 637 - sum(value < source_id for value in omitted))
            ):
                raise ValueError(f"El ARM9 de Boundless indica otro recurso para {i}")
            if new[c] != origin[member] or new[p] != origin[member+1]:
                raise ValueError(f"Los datos del icono {i} difieren de Boundless")
            for key, blob in zip(("sha256_grafico","sha256_paleta"),(new[c],new[p])):
                if hashlib.sha256(blob).hexdigest() != row[key]:
                    raise ValueError(f"Huella incorrecta en {i}")
            if "".join(c for c in origin_names[row["origen"]].lower() if c.isalnum()) != row["canonico"].replace("-", ""):
                raise ValueError(f"Nombre de origen incorrecto en {i}")
            new_image, new_box = decode_icon(new[c],new[p])
        imported = bool(row)
        if not imported and names[i] in FALLBACKS:
            row["canonico"], row["referencia_visual"] = FALLBACKS[names[i]]
        row.update(id=i, nombre=names[i], clase={80:"Megapiedra",82:"Disco"}.get(kind,"Otro"),
                   estado="Importado de Boundless" if imported else "Donante de Gen V. Recurso pendiente",
                   caja_anterior=old_box,caja_nueva=new_box,
                   sha256_pixeles_antes=hashlib.sha256(old_image).hexdigest(),
                   sha256_pixeles_despues=hashlib.sha256(new_image).hexdigest())
        yield row,old_image,new_image
    if changes.keys() - added:
        raise ValueError("G5IO incluye un objeto que no pertenece a G5IT")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("rom","arm9","source","before","after","manifest","output"):
        parser.add_argument(name,type=Path)
    args = parser.parse_args()
    rows = list(audit(args))
    rows.sort(key=lambda triple:(triple[0]["clase"],triple[0]["nombre"]))
    args.output.mkdir(parents=True,exist_ok=True)
    links = []
    cards = []
    def thumb(image):
        return base64.b64encode(png(32,32,image)).decode("ascii")
    for row,old,new in rows:
        ref = f'Boundless v1.0.4 · objeto {row["origen"]} · NARC {row["miembro"]}' if "origen" in row else "Icono de la base"
        citation = f'<br><a href="{html.escape(row["referencia_visual"])}">Referencia visual</a>' if "referencia_visual" in row else ""
        links.append(json.dumps(row,ensure_ascii=False))
        cards.append(f'<article><b>{row["id"]} · {html.escape(row["nombre"])}</b><small>{row["clase"]}</small>'
                     f'<div><figure><img src="data:image/png;base64,{thumb(old)}"><figcaption>Anterior</figcaption></figure>'
                     f'<figure><img src="data:image/png;base64,{thumb(new)}"><figcaption>Actual</figcaption></figure></div>'
                     f'<small>{html.escape(ref)}<br>{row["estado"]}{citation}</small></article>')
    (args.output/"inventario.jsonl").write_text("\n".join(links)+"\n",encoding="utf-8")
    (args.output/"atlas.html").write_text(
        '<!doctype html><html lang="es"><meta charset="utf-8"><title>Atlas local de objetos</title>'
        '<style>body{background:#edf1f5;color:#182536;font:16px system-ui;margin:32px}'
        'main{display:grid;grid-template-columns:repeat(auto-fill,minmax(214px,1fr));gap:12px}'
        'article{border-radius:8px;padding:12px;background:white}small{display:block;color:#495569}'
        'article div{display:flex;gap:12px;margin:12px 0}figure{margin:0;text-align:center}'
        'img{width:64px;height:64px;image-rendering:pixelated;background:#e6edf2}figcaption{font-size:12px}</style>'
        '<h1>Iconos de objetos</h1><p>Comparación local a escala 2× con sus índices nativos.</p><main>'
        + "".join(cards) + "</main></html>",encoding="utf-8")
    columns = 10
    width, height = columns*72, ((len(rows)+columns-1)//columns)*40
    contact = bytearray(b"\xf0\xf4\xf9\xff"*(width*height))
    for index, (_,old,new) in enumerate(rows):
        ox, oy = index%columns*72, index//columns*40
        for dx, icon in ((0,old),(36,new)):
            for y in range(32):
                for x in range(32):
                    a=(y*32+x)*4
                    if icon[a+3]:
                        b=((oy+y)*width+ox+dx+x)*4
                        contact[b:b+4] = icon[a:a+4]
    (args.output/"comparacion.png").write_bytes(png(width,height,contact))
    print(len(rows), "objetos revisados,", sum("origen" in row for row,_,_ in rows), "comparados con Boundless")


if __name__ == "__main__":
    main()
