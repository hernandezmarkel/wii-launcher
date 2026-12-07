"""dar.py <rom> <parche> <salida> <script>=<objeto> ...: copia el parche G5RP y le añade registros que cambian
el objeto de las bolas indicadas (script 7000-7799 del archivo 1240 de a/0/5/6). Copia también los auxiliares."""
import runpy, shutil, struct, sys
from pathlib import Path

h = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools/pokemon-auditar-iconos.py'))
rom_path, patch, out = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
pairs = [tuple(int(v) for v in a.split('=')) for a in sys.argv[4:]]
records = []
with h['image'](rom_path, patch) as rom:
    fid = h['file_id'](rom, 'a/0/5/6')
    start = struct.unpack_from('<I', rom, h['u32'](rom, 0x48) + fid * 8)[0]
    data = h['file_at'](rom, fid)
    count = h['u16'](data, 24)
    names = 16 + h['u32'](data, 20)
    block = names + h['u32'](data, names + 4)
    fs, fe = struct.unpack_from('<II', data, 28 + 1240 * 8)
    base = start + block + 8 + fs
    s = data[block + 8 + fs: block + 8 + fe]
    for script, item in pairs:
        at = (script - 7000) * 4
        target = at + 4 + struct.unpack_from('<i', s, at)[0]
        cmd, var, old = struct.unpack_from('<HHH', s, target + 2)
        assert (cmd, var) == (0x28, 0x800C), (script, hex(cmd), hex(var))
        print(f'script {script}: objeto {old} -> {item} (rom {base + target + 6:#x})')
        records.append(struct.pack('<QI', base + target + 6, 2) + struct.pack('<H', item))
payload = bytearray(patch.read_bytes())
struct.pack_into('<I', payload, 8, struct.unpack_from('<I', payload, 8)[0] + len(records))
payload += b''.join(records)
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(payload)
for ext in ('.objetos', '.habilidades', '.paletas'):
    aux = Path(str(patch) + ext)
    if aux.exists():
        shutil.copyfile(aux, str(out) + ext)
