"""Genera las medidas oficiales de Pokédex que corresponden al paquete local."""

import argparse
import csv
import hashlib
from pathlib import Path
import re
import runpy
import struct


def text_measurement(bank, message, unit):
    if message >= struct.unpack_from('<H', bank, 2)[0]:
        raise ValueError(f'No existe el mensaje nativo {message}')
    block, = struct.unpack_from('<I', bank, 12)
    start, length = struct.unpack_from('<IH', bank, block + 4 + 8 * message)
    chars = list(struct.unpack_from(f'<{length}H', bank, block + start))
    key = chars[-1] ^ 0xffff
    for pos in range(length - 1, -1, -1):
        chars[pos] ^= key
        key = (key >> 3 | key << 13) & 0xffff
    label = ''.join(chr(value) for value in chars[:-1])
    parts = re.fullmatch(r'([0-9]+),([0-9]) ' + unit, label)
    if parts is None:
        raise ValueError(f'Medida nativa inesperada en el mensaje {message}: {label!r}')
    return 10 * int(parts[1]) + int(parts[2])


def native_measurements(original, form_links, text, rows, base_names, covered):
    """Sigue la tabla nativa de mensajes para las formas cuyas filas se reubicaron."""
    for species in range(1, 650):
        remapped = rows[species]
        native_count = original[species][32]
        for form in range(1, min(native_count, remapped['numero_formas'])):
            row = remapped['fila_formas'] + form - 1
            if row <= 1131 or row in covered:
                continue
            message = species
            for _ in range(form):
                message, = struct.unpack_from('<H', form_links, 2 * message)
                if message == 0:
                    message = species
                    break
            yield (row, f'{base_names[species]}:forma-gen5-{form}', rows[row]['sha256'],
                   text_measurement(text[451], message, 'm'), text_measurement(text[471], message, 'kg'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('parche', type=Path)
    parser.add_argument('pokeapi', type=Path, help='Directorio de CSV de la expansión')
    parser.add_argument('salida', type=Path, help='CSV nuevo para append-dex-measurements')
    args = parser.parse_args()
    tools = Path(__file__).resolve().parent
    nds = runpy.run_path(str(tools / 'pokemon-auditar-iconos.py'))
    mapping = runpy.run_path(str(tools / 'pokemon-mapear-boundless.py'))
    def archive_at(rom, path):
        return nds['narc'](nds['file_at'](rom, nds['file_id'](rom, path)))

    with nds['image'](args.rom, args.parche) as rom:
        archive = archive_at(rom, 'a/0/1/6')
    with nds['image'](args.rom) as rom:
        original = archive_at(rom, 'a/0/1/6')
        form_links = archive_at(rom, 'a/0/9/7')[0]
        text = archive_at(rom, 'a/0/0/2')
    rows = {}
    for i, raw in enumerate(archive):
        if len(raw) != 76:
            continue
        first, sprite = struct.unpack_from('<HH', raw, 28)
        rows[i] = dict(fila_formas=first, numero_formas=raw[32], desplazamiento_sprite=sprite,
                       formas_solo_paleta=bool(raw[33] & 0x80), estadisticas_base=list(raw[:6]),
                       tipos=list(raw[6:8]), sha256=hashlib.sha256(raw).hexdigest())
    with (args.pokeapi / 'pokemon.csv').open(encoding='utf-8', newline='') as source:
        pokemon = {row['identifier']: row for row in csv.DictReader(source)}

    def entry(i, name):
        data = pokemon[name]
        return i, name, rows[i]['sha256'], data['height'], data['weight']

    base = {int(data['species_id']): name for name, data in pokemon.items() if data['is_default'] == '1'}
    output = [entry(national + 106, base[national]) for national in range(650, 1026)]
    catalog = mapping['form_catalog'](args.pokeapi)
    for name, binding in mapping['target_forms'](catalog, rows):
        i = rows[binding['especie_destino']]['fila_formas'] + binding['forma_destino'] - 1
        if i > 1131:
            record = entry(i, name)
            if all(int(value or 0) > 0 for value in record[3:]):
                output.append(record)
    output.extend(native_measurements(original, form_links, text, rows, base, {record[0] for record in output}))
    if len({row[0] for row in output}) != len(output):
        parser.exit(1, 'Varias identidades coinciden con la misma fila personal\n')
    with args.salida.open('x', encoding='utf-8', newline='') as target:
        writer = csv.writer(target, lineterminator='\n')
        writer.writerow(['fila', 'canonico', 'sha256', 'decimetros', 'hectogramos'])
        writer.writerows(sorted(output))
    print(f'376 especies base y {len(output) - 376} formas con las dos medidas verificables')


if __name__ == '__main__':
    main()
