"""Extrae desde Boundless v1.0.4 los iconos nativos de append-terrain-seeds (cuatro semillas) y de
append-safety-goggles (Gafa Protectora)."""

import argparse
import hashlib
import runpy
from pathlib import Path


ICONS = {
    "electric-seed": (1389, "d251220c1dd39e3bac4fbd2f79dc688e1f9ee9ab051c83fe62abafaab4a410b1"),
    "psychic-seed": (1391, "2b46f31892112afe4f62988e8f4600b6501e9756b4b39a41dc40afd421bf781a"),
    "misty-seed": (1393, "77cbd58c69683b8920a95ebf12190c364443073933627c8d7ca47340b13b4ff0"),
    "grassy-seed": (1395, "a960ebaadb396820468688b28e5d57c5eb0713f41519331fa1b6c2c656fdcc84"),
}
CHARACTERS_SHA256 = "c74c44706d7fe1b8b5a517ca251880ad99042e60c4b8522b5a76db6237670d0c"
# Gafa Protectora: miembros propios de caracteres y paleta.
OTHERS = {
    "safety-goggles": (1383, "484360202058881c39c790248e067c7c54e01c8d3562d1a8716c3573125eedb1",
                       "942e399d2b29df83b1f58f487f6c98ac17f4225773c6fda00915b3f7a166443c"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("boundless", type=Path)
    parser.add_argument("salida", type=Path)
    args = parser.parse_args()
    nds = runpy.run_path(str(Path(__file__).with_name("pokemon-auditar-iconos.py")))
    with nds["image"](args.boundless) as rom:
        bank = nds["narc"](nds["file_at"](rom, nds["file_id"](rom, "a/0/2/5")))
    graphics = {}
    for name, (entry, palette_hash) in ICONS.items():
        if entry + 1 >= len(bank):
            parser.error(f"El archivo gráfico de Boundless carece de {name}")
        chars, palette = bank[entry:entry + 2]
        if (hashlib.sha256(chars).hexdigest(), hashlib.sha256(palette).hexdigest()) != (
            CHARACTERS_SHA256, palette_hash
        ):
            parser.error(f"Las huellas de {name} no corresponden a Boundless v1.0.4")
        graphics[name] = chars[0x30:0x230] + palette[0x28:0x48]
    for name, (entry, chars_hash, palette_hash) in OTHERS.items():
        chars, palette = bank[entry:entry + 2]
        if (hashlib.sha256(chars).hexdigest(), hashlib.sha256(palette).hexdigest()) != (chars_hash, palette_hash):
            parser.error(f"Las huellas de {name} no corresponden a Boundless v1.0.4")
        graphics[name] = chars[0x30:0x230] + palette[0x28:0x48]
    args.salida.mkdir(parents=True, exist_ok=True)
    for name, art in graphics.items():
        (args.salida / f"{name}.4bpp").write_bytes(art)


if __name__ == "__main__":
    main()
