"""Comprueba los registros G5D1 de una copia de guardado de Blanco 2 o Negro 2."""

import argparse
import binascii
import struct
from pathlib import Path


def crc(data):
    return binascii.crc_hqx(data, 0xffff)


def read_bank(data, bank):
    start = bank * 0x26000
    footer = data[start + 0x25f94:start + 0x25fa4]
    count, size, magic, _, checksum = struct.unpack('<IIIHH', footer)
    valid_footer = (size, magic, checksum) == (
        0x25fa4, 0x31053527, crc(data[start + 0x25f00:start + 0x25f94]))
    record = data[0x7ec00 + bank * 0x200:0x7ee00 + bank * 0x200]
    valid_record = (valid_footer and record[:4] == b'G5D1' and record[4:20] == footer
                    and crc(record[:-2]) == int.from_bytes(record[-2:], 'little'))
    return count, valid_footer, record if valid_record else None


def check_row(row, record):
    if record is None:
        return 'ausente'
    mask = 1 << (row % 8)
    byte = row // 8
    return f'visto={int(bool(record[20 + byte] & mask))} capturado={int(bool(record[265 + byte] & mask))}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('guardado', type=Path)
    parser.add_argument('filas', type=int, nargs='+')
    parser.add_argument('--esperado', choices=['visto', 'capturado', 'sin-registro'])
    args = parser.parse_args()
    data = args.guardado.read_bytes()
    if len(data) != 0x80000 or any(not 1 <= row < 1960 for row in args.filas):
        parser.error('se esperan 524.288 bytes y filas entre 1 y 1959')
    banks = [read_bank(data, i) for i in range(2)]
    valid = [i for i, (_, footer, _) in enumerate(banks) if footer]
    if not valid:
        parser.exit(1, 'No hay cabeceras nativas válidas\n')
    main_wrapped = len(valid) == 2 and (banks[0][0], banks[1][0]) == (0, 0xffffffff)
    current = 0 if main_wrapped else max(valid, key=lambda i: (banks[i][0], -i))
    for i, (count, footer, record) in enumerate(banks):
        print(f'Banco {i} contador={count} CRC nativo={footer} G5D1 válido={record is not None} activo={i == current}')
        for row in args.filas:
            print(f'  fila {row} {check_row(row, record)}')
    if args.esperado:
        expected = {'visto': {'visto=1 capturado=0'}, 'capturado': {'visto=1 capturado=1'},
                    'sin-registro': {'ausente', 'visto=0 capturado=0'}}[args.esperado]
        if any(check_row(row, banks[current][2]) not in expected for row in args.filas):
            parser.exit(1, 'El banco activo no contiene el estado esperado\n')


if __name__ == '__main__':
    main()
