"""bolas.py <rom> <zona> [parche]: NPC de la zona con su script; marca las bolas de objeto (7000-7799) y ocultos."""
import runpy, struct, sys
from pathlib import Path

h = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools/pokemon-auditar-iconos.py'))
rom_path, zone = Path(sys.argv[1]), int(sys.argv[2])
patch = Path(sys.argv[3]) if len(sys.argv) > 3 else None
with h['image'](rom_path, patch) as rom:
    zones = h['file_at'](rom, h['file_id'](rom, 'a/0/1/2'))
    headers = h['narc'](zones)[0]
    ent_id = struct.unpack_from('<H', headers, zone * 0x30 + 0x16)[0]
    ents = h['narc'](h['file_at'](rom, h['file_id'](rom, 'a/1/2/6')))[ent_id]
print(f'zona {zone} entidades {ent_id}')
counts = ents[4:8]
off = 8
bg = counts[0]
for i in range(bg):
    e = ents[off + i * 0x14: off + (i + 1) * 0x14]
    scr = struct.unpack_from('<H', e, 0)[0]
    x, z = struct.unpack_from('<I', e, 8)[0], struct.unpack_from('<I', e, 0x10)[0]
    print(f'bg {i} scr {scr} raw {e.hex()}')
off += bg * 0x14
for i in range(counts[1]):
    e = ents[off + i * 0x24: off + (i + 1) * 0x24]
    uid, model, move, evt, flag, scr, dirn = struct.unpack_from('<7H', e, 0)
    rail = struct.unpack_from('<I', e, 0x18)[0]
    gx, gz, gy = struct.unpack_from('<HHh', e, 0x1c)
    tag = 'BOLA' if 7000 <= scr < 7800 else ''
    print(f'npc {i} uid {uid} model {model} scr {scr} flag {flag} rail {rail} x {gx} z {gz} y {gy} {tag}')
