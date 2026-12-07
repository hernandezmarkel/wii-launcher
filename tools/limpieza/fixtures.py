"""fixtures.py <build-pokemon> <manifiesto> [--borrar]: parches fixture.g5rp de casos ya ejecutados.

Solo cuenta los fixture.g5rp de una carpeta de caso del ejecutor (con smoke.txt) fuera de las
carpetas protegidas. Son copias del paquete base con las ediciones del plan y se regeneran al
volver a ejecutar el caso. Conserva los archivos auxiliares (.habilidades, .objetos, .paletas).
"""
import os, sys

root, manifest = sys.argv[1], sys.argv[2]
PROTECT = ('qa-auditoria-combate' + os.sep + 'gen5-112', 'qa-auditoria-combate' + os.sep + 'equipables')
total, rows = 0, []
for d, ds, fs in os.walk(root):
    rel = os.path.relpath(d, root)
    if any(rel.startswith(p) for p in PROTECT):
        ds[:] = []
        continue
    ds[:] = [x for x in ds if x != 'screens']
    if 'fixture.g5rp' in fs and 'smoke.txt' in fs:
        p = os.path.join(d, 'fixture.g5rp')
        s = os.path.getsize(p)
        total += s
        rows.append(f'{s}\t{os.path.relpath(p, root)}')
with open(manifest, 'w', encoding='utf-8') as f:
    f.write('\n'.join(rows) + '\n')
print(len(rows), f'{total / 2**30:.2f} GB')
if '--borrar' in sys.argv:
    for r in rows:
        os.remove(os.path.join(root, r.split('\t', 1)[1]))
    print('borrados')
