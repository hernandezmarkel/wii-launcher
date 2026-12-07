"""pokemon-evoluciones.py <rom> <parche> <especie nacional>...: las siete entradas de evolución (método, parámetro,
especie de destino, en índice de archivo) de cada especie en la ROM con el parche G5RP aplicado. Las especies de la
expansión (650 en adelante) se leen en su índice de archivo: `--primer-indice` más su distancia a 650."""
import argparse
import runpy
import struct
from pathlib import Path

h = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("parche", type=Path)
    parser.add_argument("especies", nargs="+", type=int)
    parser.add_argument("--primer-indice", type=int, default=756,
                        help="índice de archivo de la especie nacional 650 (756 en la expansión)")
    args = parser.parse_args()
    with h["image"](args.rom, args.parche) as rom:
        bank = h["narc"](h["file_at"](rom, h["file_id"](rom, "a/0/1/9")))
        first = args.primer_indice
        for national in args.especies:
            index = national if national <= 649 else first + national - 650
            if index >= len(bank):
                print(f"{national}: sin archivo ({index})")
                continue
            data = bank[index]
            slots = [struct.unpack_from("<HHH", data, at) for at in range(0, min(len(data), 42), 6)]
            used = [s for s in slots if s[0]]
            print(f"{national} (archivo {index}):", "; ".join(f"método {m} parámetro {p} → {t}" for m, p, t in used))


if __name__ == "__main__":
    main()
