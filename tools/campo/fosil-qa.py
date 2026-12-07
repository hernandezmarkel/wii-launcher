"""fosil-qa.py <rom> <parche> <salida>: solo QA. Copia el parche G5RP (y sus auxiliares) y convierte la bola 7001 de la
Ruta 19 (actor 2 de la zona 558 de a/1/2/6) en la investigadora de fósiles del Museo de Ciudad Gres: guion global
10280 e identificador de actor 6, el que mueve el guion (el actor 6 de la zona pasa a ser el 2). Así se prueba la
restauración desde el estado de la bola."""
import runpy, shutil, struct, sys
from pathlib import Path

h = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools/pokemon-auditar-iconos.py'))
rom_path, patch, out = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
ZONE, ACTOR = 558, 2
with h['image'](rom_path, patch) as rom:
    fid = h['file_id'](rom, 'a/1/2/6')
    start = struct.unpack_from('<I', rom, h['u32'](rom, 0x48) + fid * 8)[0]
    data = h['file_at'](rom, fid)
    names = 16 + h['u32'](data, 20)
    block = names + h['u32'](data, names + 4)
    fs, fe = struct.unpack_from('<II', data, 28 + ZONE * 8)
    d = data[block + 8 + fs: block + 8 + fe]
    base = 8 + d[4] * 20
    ids = [struct.unpack_from('<H', d, base + a * 36)[0] for a in range(d[5])]
    at = base + ACTOR * 36
    assert struct.unpack_from('<H', d, at + 10)[0] == 7001, ids
    where = start + block + 8 + fs + at
    other = start + block + 8 + fs + base + ids.index(6) * 36 if 6 in ids else None
print(f'actores {ids}; bola en {where:#x}')
records = [struct.pack('<QI', where, 2) + struct.pack('<H', 6),
           struct.pack('<QI', where + 10, 2) + struct.pack('<H', 10280)]
if other is not None:
    records.append(struct.pack('<QI', other, 2) + struct.pack('<H', ACTOR))
payload = bytearray(patch.read_bytes())
struct.pack_into('<I', payload, 8, struct.unpack_from('<I', payload, 8)[0] + len(records))
payload += b''.join(records)
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(payload)
for ext in ('.objetos', '.habilidades', '.paletas'):
    shutil.copyfile(str(patch) + ext, str(out) + ext)
