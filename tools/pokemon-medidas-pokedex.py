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


def silvally_measurements(path, type_names):
    """Lee alturas en cm y pesos en hg de las filas de Silvally de Espada y Escudo."""
    data = path.read_bytes()
    size = 0xb0
    silvally = 773
    start = silvally * size
    if len(data) % size or len(data) < start + size:
        raise ValueError('Tabla personal de Espada y Escudo incompleta')
    first, count = struct.unpack_from('<HB', data, start + 0x1e)
    if count != len(type_names) or first <= silvally or (first + count - 1) * size > len(data):
        raise ValueError('La tabla personal no contiene las 17 variantes de Silvally')
    result = {}
    for type_id, name in enumerate(type_names[1:], 1):
        offset = (first + type_id - 1) * size
        height_cm, weight_hg = struct.unpack_from('<HH', data, offset + 0x24)
        if tuple(data[offset + 6:offset + 8]) != (type_id, type_id) or not height_cm or not weight_hg or height_cm % 10:
            raise ValueError(f'Fila de medidas inesperada para Silvally {name}')
        dest_type = 18 if name == 'fairy' else type_id  # Gen V reserva el 17 para «sin tipo».
        result[dest_type] = (f'silvally-{name}', height_cm // 10, weight_hg)
    return result


def silvally_rows(rows, source, base_species):
    base = rows[base_species]
    first = base['fila_formas']
    if not first or base['numero_formas'] != len(source) + 1:
        raise ValueError('El catálogo de destino no contiene las 17 variantes de Silvally')
    expected_types = set(source)
    for row in range(first, first + len(source)):
        first_type, second_type = rows[row]['tipos']
        if first_type != second_type or first_type not in expected_types:
            raise ValueError(f'Tipo de Silvally inesperado en la fila {row}')
        expected_types.remove(first_type)
        name, height, weight = source[first_type]
        yield (row, name, rows[row]['sha256'], height, weight)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('parche', type=Path)
    parser.add_argument('pokeapi', type=Path, help='Directorio de CSV de la expansión')
    parser.add_argument('salida', type=Path, help='CSV nuevo para append-dex-measurements')
    parser.add_argument('--personal-swsh', type=Path, help='Tabla de Espada y Escudo para las variantes de Silvally')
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
    if args.personal_swsh:
        silvally = silvally_measurements(args.personal_swsh, mapping['TYPE_NAMES'])
        output.extend(silvally_rows(rows, silvally, 773 + 106))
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
