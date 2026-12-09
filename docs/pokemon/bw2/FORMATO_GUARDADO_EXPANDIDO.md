# Formato del guardado de Blanco 2 / Negro 2 con la expansión

Referencia usada por `pokemon/savedit`. Fuentes: `ref-pokebw2` (descompilación), runtime Gen5 (`src/nds/pokedex.rs`,
`abilities.rs`, `forms.rs`, `items.rs`, `extras.rs`) y PKHeX `26.12.02` (`2a98ea6`) solo como contraste.
Todos los enteros son little-endian.

## Archivo

- 0x80000 bytes. Dos bancos: 0x00000 y 0x26000 (0x26000 bytes cada uno).
- 74 bloques por banco. CRC16-CCITT (inicial 0xFFFF, polinomio 0x1021) de cada bloque en `offset+length+2` y su
  copia en la tabla `0x25F00 + 2·i` (bloque 73, 0x94 bytes).
- Cierre del banco en 0x25F94: `u32 contador`, `u32 tamaño (0x25FA4)`, `u32 magia 0x31053527`, `u16`, `u16 CRC` de
  0x25F00..0x25F94 (en 0x25FA2).
- Banco activo: si los dos son válidos, el 0 cuando `c0 ≥ c1` (o `c0 == 0 && c1 == 0xFFFFFFFF`), si no el 1.
  El juego escribe los dos bancos iguales; el editor solo replica un bloque en el otro banco si allí era idéntico.

Bloques que usa el editor:

| Bloque | Offset | Largo | Contenido |
|---|---|---|---|
| 0 | 0x00000 | 0x3E0 | nombres de cajas (`+4 + 0x28·caja`, 20 u16) |
| 1–24 | 0x400 + 0x1000·(n−1) | 0xFF0 | cajas: 30 × 136 B |
| 25 | 0x18400 | 0x9EC | bolsa |
| 26 | 0x18E00 | 0x534 | equipo: capacidad `+0`, cuenta `+4`, 6 × 220 B desde `+8` |
| 27 | 0x19400 | 0xB0 | entrenador: nombre `+4` (8 u16), TID/SID `+0x14`, versión `+0x1F` (22 W2, 23 B2), sexo `+0x21`, tiempo `+0x24` (u16 h, u8 m, u8 s) |
| 52 | 0x21100 | 0xF0 | dinero `+0` (u32), medallas `+4` (u32) |
| 54 | 0x21400 | 0x4DC | Pokédex nativa |
| 57 | 0x21B00 | 0x1AC | Metro Batalla: PB `+0` (u16) |

## Bolsa (bloque 25)

| Bolsillo | Offset | Plazas | Máximo |
|---|---|---|---|
| Objetos | 0x000 | 310 | 999 |
| Objetos clave | 0x4D8 | 83 | 999 |
| MT y MO | 0x624 | 109 | 1 |
| Medicinas | 0x7D8 | 48 | 999 |
| Bayas | 0x898 | 64 | 999 |

Entrada `u16 objeto, u16 cantidad`. Bitmap «espacio libre» en 0x998 (21 u32): solo llega al objeto 671; los IDs
ampliados por encima no tienen bit. Al quitar un objeto ≤671 el editor borra su bit. El bolsillo de cada objeto sale
del catálogo (`a/0/2/4`, `(traits >> 7) & 15`; los alias G5IT >638 usan el bolsillo de su donante).

## Pokédex nativa (bloque 54)

`magia +0`, `flags +4`, capturados `+0x08` (0x54 B), vistos `+0x5C` (4 × 0x54: macho, hembra, variocolor macho,
variocolor hembra), mostrados `+0x1AC` (4 × 0x54), formas vistas `+0x2FC`, mostradas `+0x312`, idiomas `+0x328`
(0x1B0), Spinda `+0x4D8`. Bit `especie−1`.

## Registros de la expansión fuera de los bancos

Cada uno lleva firma (4 B) + copia del cierre del banco (16 B) + datos + CRC16 de todo lo anterior. Uno por banco.
El runtime solo escribe si el hueco está entero a 0xFF o ya tiene su firma; el editor igual (si hay otros datos,
no lo toca). Tras editar un banco hay que resellarlos con el cierre nuevo.

- **G5D1** (Pokédex ampliada): 0x7EC00, 0x200 por banco. Datos: mapa de vistos (245 B) y de capturados (245 B).
  Fila de agregado de especie = ID interno; fila de forma base = interno − 756 + 1 (1..376); forma alternativa =
  `form_file + forma − 1`. Las especies 1–649 nunca van aquí.
- **G5C1**: 0x7F200, 0x500 por banco. El editor lo conserva tal cual.

## Registro PK5

136 B (PC) / 220 B (equipo). PID u32, `u16` flags, `u16` checksum (suma de los 64 u16 descifrados). Bloques A/B/C/D
de 32 B barajados por `((pid >> 13) & 31) % 24` y cifrados con el LCRNG `0x41C64E6D·x + 0x6073` sembrado con el
checksum; la parte de equipo (0x88..0xDB) se cifra con el PID. **Una plaza vacía es un registro cifrado de ceros**
(PID 0, checksum 0), no 136 ceros.

Campos (desbarajados): A `0x08` especie, `0x0A` objeto, `0x0C` TID, `0x0E` SID, `0x10` exp, `0x14` amistad/ciclos,
`0x15` habilidad (byte bajo), `0x17` idioma, `0x18` EV; B `0x28` movimientos, `0x30` PP, `0x34` Más PP, `0x38`
IV (bit 30 huevo, bit 31 mote), `0x40` (bit 0 fatídico, bits 1–2 sexo, bits 3–7 forma), `0x41` naturaleza, `0x42`
(bit 0 habilidad oculta, bit 1 N), **`0x44` palabra ampliada**; C `0x48` mote (11 u16: texto, 0xFFFF, ceros y
0xFFFF en la última), `0x5F` juego de origen; D `0x68` entrenador (8 u16), `0x78` fecha de huevo, `0x7B` fecha de
encuentro, `0x7E` lugar del huevo, `0x80` lugar de encuentro, `0x82` Pokérus, `0x83` ball, `0x84` nivel de
encuentro | sexo del entrenador << 7. Equipo: `0x88` estado, `0x8C` nivel, `0x8E` PS, `0x90` PS máx., Atq, Def,
Vel, AtE, DfE, `0x9C…` correo.

### Palabra ampliada `0x4735xxxx` (bloque B + 0x1C)

- bits 8–15: byte alto de la habilidad (habilidades >255, solo si la partida tiene `habilidades.bin` G5AB ancho).
- bit 7 (0x80): forma de Alcremie + 32 (especie interna 975, formas 32–62).
- bits 0–6: menta 1–25 → naturaleza efectiva `menta − 1`.
- Si la palabra no lleva la marca 0x4735 y no es 0, son datos ajenos: el editor no la toca (y no permite
  habilidades >255 ni mentas en ese Pokémon). Si queda en 0x47350000 se vuelve a 0.

## Especies, movimientos y objetos de la expansión

- Interno ≤649 = nacional; 650–755 reservado; ≥756 → nacional = interno − 106 (756 = Chespin, 650).
- Movimientos de la expansión desde el 601 (560–600 son animaciones de estado, no movimientos).
- Objetos: `objetos.bin` G5IT (`"G5IT"`, versión en el byte 4, 1024 × 8 B: tipo, tipo de combate, donante u16,
  icono u16, paleta u16). Megapiedra: tipo 0x50, donante = especie, tipo de combate = forma.
- `extras.bin` G5RX: primera caja de huevos, Caramelo Infinito, bolsillo donante, número de huevos, ciclos. Si el
  bolsillo clave no tiene el caramelo, el runtime lo vuelve a dar y rellena los huecos de las cajas de huevos.

## Formas de combate (no se conservan fuera del combate)

Castform 351, Cherrim 421, Darmanitan 555 (formas impares), Meloetta 648, Aegislash 681, Wishiwashi 746, Mimikyu
778, Cramorant 845, Eiscue 875, Morpeko 877, Zacian/Zamazenta 888/889 (formas >0), Ogerpon 1017 (formas ≥4),
Zygarde 718 y Palafin 964 (por sus estadísticas de forma de combate). Las megas de la expansión son permanentes.
