"""Extrae desde Boundless v1.0.4 los iconos nativos de append-terrain-seeds (cuatro semillas) y de
append-safety-goggles (Gafa Protectora), además de los de Chaleco Asalto y Botas Gruesas."""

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
# Gafa Protectora, Chaleco Asalto y Botas Gruesas: miembros propios de caracteres y paleta.
OTHERS = {
    "safety-goggles": (1383, "484360202058881c39c790248e067c7c54e01c8d3562d1a8716c3573125eedb1",
                       "942e399d2b29df83b1f58f487f6c98ac17f4225773c6fda00915b3f7a166443c"),
    "assault-vest": (1377, "4069bf840ed7cb3ce4379fb53edda7de5bb2ada3ffbb26f3afc67512a359caf6",
                     "b849f1f40a191d41e9a05ddc13f84b45773dccd662ad71eb319476099691d8cf"),
    "heavy-duty-boots": (1379, "d311885a4e5675fe2407bd1e4e2b74e0939c607d7041f7aac5d4df53bc9a3b55",
                         "76177f8d6adb04727eaed45ca0a93c55181d893068deb9a4e9a85eeecc5ee3b1"),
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
