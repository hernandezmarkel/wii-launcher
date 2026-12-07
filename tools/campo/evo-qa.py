"""evo-qa.py <rom> <parche> <salida> <especie>=<método>:<parámetro>:<destino> ...: solo QA. Copia el parche G5RP y le
añade registros que escriben la primera entrada libre de evolución de cada especie (archivo de a/0/1/9), p. ej.
6=8:690:947 para que Charizard evolucione a Flapple con el objeto 690. Copia también los auxiliares."""
import runpy, shutil, struct, sys
from pathlib import Path

h = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools/pokemon-auditar-iconos.py'))
rom_path, patch, out = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
records = []
with h['image'](rom_path, patch) as rom:
    fid = h['file_id'](rom, 'a/0/1/9')
    start = struct.unpack_from('<I', rom, h['u32'](rom, 0x48) + fid * 8)[0]
    data = h['file_at'](rom, fid)
    assert data[:4] == b'NARC'
    btaf = 16
    count = struct.unpack_from('<H', data, btaf + 8)[0]
    btnf = btaf + struct.unpack_from('<I', data, btaf + 4)[0]
    gmif = btnf + struct.unpack_from('<I', data, btnf + 4)[0]
    for arg in sys.argv[4:]:
        species, spec = arg.split('=')
        species = int(species)
        method, param, target = (int(v) for v in spec.split(':'))
        fs, fe = struct.unpack_from('<II', data, btaf + 12 + species * 8)
        entry = data[gmif + 8 + fs: gmif + 8 + fe]
        slot = next(at for at in range(0, len(entry) - 5, 6) if not struct.unpack_from('<H', entry, at)[0])
        address = start + gmif + 8 + fs + slot
        print(f'especie {species}: hueco {slot // 6} -> método {method} parámetro {param} destino {target} (rom {address:#x})')
        records.append(struct.pack('<QI', address, 6) + struct.pack('<HHH', method, param, target))
payload = bytearray(patch.read_bytes())
# Un registro que ya cubre la dirección (la tabla reemplazada por la expansión) se edita en su sitio: G5RP no
# admite rangos solapados.
spans, cursor = [], 12
for _ in range(struct.unpack_from('<I', payload, 8)[0]):
    offset, size = struct.unpack_from('<QI', payload, cursor)
    spans.append((offset, size, cursor + 12))
    cursor += 12 + size
extra = []
for record in records:
    address, size = struct.unpack_from('<QI', record, 0)
    inside = [s for s in spans if s[0] <= address and address + size <= s[0] + s[1]]
    if inside:
        offset, _, data_at = inside[0]
        payload[data_at + address - offset: data_at + address - offset + size] = record[12:]
    else:
        extra.append(record)
struct.pack_into('<I', payload, 8, struct.unpack_from('<I', payload, 8)[0] + len(extra))
payload += b''.join(extra)
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(payload)
for ext in ('.objetos', '.habilidades', '.paletas'):
    aux = Path(str(patch) + ext)
    if aux.exists():
        shutil.copyfile(aux, str(out) + ext)
