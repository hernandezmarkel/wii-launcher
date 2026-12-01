# Inventario de Boundless Black 2

## Identidad de la copia del usuario

| Campo | Resultado |
| --- | --- |
| Versión | Boundless Black 2 v1.0.4 |
| Código y revisión | `IMWE`, revisión 0 |
| Región de la base | Negro 2 de EE. UU., según la edición que exige el parche oficial |
| Tamaño | 536 870 912 bytes |
| CRC32 | `22C7214C` |
| SHA-1 | `b0e81c3f590ffb36f663549495adb3f00d22dd2c` |
| SHA-256 | `8b97efdba76c707c024127e64f592efa21400c519dc68a172f8d890cf0227c1f` |

El SHA-256 coincide con el del resultado parcheado publicado por magickappy. El archivo de Descargas y la copia aislada tienen las mismas tres huellas. `gen5 inspect` reconoce la cabecera y registra `IMWE` como edición no soportada para instalación. NitroFS sí se puede leer. El análisis estático confirmó pies BLZ de 12 bytes en ARM9 y en overlays. [Página oficial de la versión y su huella](https://raw.githubusercontent.com/magickappy/boundless-black-2/main/download/index.html)

## Cobertura leída de los archivos

| Archivo o grupo | Unidades | Estado |
| --- | ---: | --- |
| FAT y FNT | 662 entradas y 318 rutas | Inventariadas con huellas |
| Overlays ARM9 | 344 | Índice, archivo de respaldo y rango inicial de RAM leídos de la tabla |
| Archivos NARC | 308, con 101 386 miembros | Analizados por tamaño, firma, compresión y SHA-256 |
| Pokegra `a/0/0/4` | 28 725 miembros, 1 434 bloques de 20 detectados | 376 especies ampliadas tienen bloque localizado por referencia del motor |
| Referencias de formas del cargador | 307 | Los 307 bloques están presentes. El catálogo de formas se cruza por identidad y datos de apoyo. |
| Nombres `a/0/0/2` | 496 bancos | Nombres de especies, movimientos y objetos extraídos como metadatos |
| Datos personales `a/0/1/6` | 1 547 miembros | Lectura de estadísticas y punteros para identificar filas y variantes |
| Datos de movimiento `a/0/2/1` | 920 miembros | Inventario de referencia |
| Scripts de combate `a/0/6/5` | 855 miembros | [Inventario de animaciones](INVENTARIO_ANIMACIONES.md) |
| Iconos de equipo `a/0/0/7` | 2 876 miembros | Inventario de archivos. Pendiente la relación con cada forma. |
| Iconos de objetos `a/0/2/5` | 1 536 miembros | Inventario de archivos. Los iconos de las 92 megapiedras del port siguen en su banco. |
| Partículas `a/0/0/6` | 739 miembros SPA | Pendiente cotejar las referencias de cada script |
| Texturas `a/0/1/4` | 895 miembros BTX0 | Pendiente cotejar las referencias de cada script |
| `swan_sound_data.sdat` | 6 171 entradas en la FAT del SDAT | Huellas, formatos e INFO. La tabla compacta de ondas usa índices directos en FAT y omite las entradas 691–999. |

Las filas del inventario diferencian una referencia localizada de un recurso autorizado e integrado. Se vincularon las ondas de las 376 especies añadidas y la de Mega-Charizard X. Los efectos especiales y la música quedan por vincular.

## Reproducción

Desde el launcher, compilar el objetivo `wl_pokemon_rand_tool` con `cmake --build build-pokemon --target wl_pokemon_rand_tool`. Usar `wl_pokemon_rand nitro-inventory <copia.nds>` y guardar stdout en `inventario-nitro.jsonl`. La ruta NitroFS opcional limita la lectura a un archivo. Los bancos de texto se obtienen con `narc-text <copia.nds> a/0/0/2 <banco>` y se guardan como `nombres-90.jsonl`, `nombres-403.jsonl` y `nombres-64.jsonl`.

Con la misma herramienta, inventariar `a/0/6/5` de la ROM española de QA. Ejecutar `py -X utf8 tools/pokemon-mapear-boundless.py <carpeta-qa> <csv-pokeapi> <moves.json> <INVENTARIO_MOVIMIENTOS.md> <scripts-originales.jsonl> --rom <copia-v104.nds>`. El resultado incluye `bloques-pokegra.jsonl`, `mapeo-especies.jsonl`, `mapeo-formas.jsonl` y `mapeo-movimientos.jsonl`. Los archivos de esta ronda están en `build-pokemon/qa-boundless`.

El mismo comando genera `inventario-sprites.jsonl` con 1 330 registros vinculados a una especie o a una referencia de forma de Boundless. Cada fila contiene los hashes de los 20 miembros, los índices de paleta, los indicadores de género, la geometría de frente y espalda y, para B2ST, las dimensiones, el hash por fotograma y la secuencia ordenada de índices y duraciones. Las formas conservan sus candidatos y el estado de identificación. [Criterios del mapeo](MAPEO_RECURSOS_BOUNDLESS.md)

Para aplicar un paquete gráfico compatible al perfil aislado, configurar `WL_BASE_PATCH` con el G5RP de la expansión y ejecutar `wl_pokemon_rand native-sprite-overlay <rom-española-qa> <nacional> <nombre-en-la-base> <narc-pokegra-20-miembros> <salida-nueva.g5rp>`. Conservar los auxiliares de la base de destino. Este importador comprueba el nombre de la especie ampliada, los formatos y la geometría MCSS estándar. [Restricción de los sprites B2ST](INVENTARIO_ANIMACIONES.md)

`wl_pokemon_rand narc-slice <rom> <ruta-nitrofs> <primer-miembro> <cantidad> <salida-nueva.narc>` empaqueta el intervalo elegido en un NARC nuevo y conserva los bytes de cada miembro, incluida su compresión. Solo se necesita para los recursos locales seleccionados. Para cotejar la ruta de datos de un G5RP se puede superponer el parche con `WL_BASE_PATCH`.

## Iconos de equipo · 29/11/2026 (Claude)

`a/0/0/7` de Boundless tiene 2 876 miembros, es decir, 8 + 2 · 1 434. Sigue el mismo esquema que el port (icono en 8 + 2 · bloque y femenino en 9 + 2 · bloque), con un icono por cada uno de los 1 434 bloques de Pokegra. Así, el icono de una especie o forma se localiza con el mismo bloque que ya vincula `inventario-sprites.jsonl`.

La paleta de cada icono no está en el archivo. Hay dos tablas localizadas:
- La tabla nativa de paletas de icono (un byte por especie con los nibbles de macho y hembra) está en ARM9 + 0x8C51C en Negro 2 español, con 756 entradas.
- En el ARM9 descomprimido de Boundless (`arm9-analisis.bin`) la misma tabla aparece en + 0x8C54C, también con 756 entradas.

**Paletas de los iconos ampliados, localizadas el 01/12/2026.** `PokeIcon_GetPalette` (0x02021034) empieza en Boundless con `bx pc` y un salto ARM. Ese salto lleva a código propio en un bloque de autocarga del ARM9: dirección 0x021FD080, 0x22114 bytes, que en el ARM9 descomprimido empieza en + 0x9ABC0. Ese código usa dos tablas:
- **Especies internas 710–1085** (0x022062E2). Cada entrada es un u16: el nacional en los 14 bits bajos y la paleta en los 2 altos. El icono está en 2 · (id − 710 + 0x2F3); por ejemplo, Chespin (809) está en 1708.
- **Formas** (0x02204E58). Son 307 filas de 14 bytes: especie interna, forma, primer miembro del sprite, icono (+6) y paleta (+8). Por ejemplo, Mega-Venusaur: 3, 1, 22585, 2262.

`overlay_boundless_sprites(..., icon_palettes)` copia los iconos (macho y hembra) a `8 + 2 · s` en las especies y a `8 + 2 · v` en las formas virtuales. También escribe la paleta en `GEN5_ICON_PALETTES`: en la entrada `s − 756` para las especies y en `v + 2 − 756` para las formas. Antes comprueba las huellas: Chespin es el nacional 650 y la primera forma es Mega-Venusaur con el icono 2262. La herramienta lo hace con `--paletas <base.paletas>` y escribe `<salida>.paletas`. La tarjeta del launcher y `pokemon-preparar-expansion.ps1` lo usan siempre. Son 588 iconos. Las partidas existentes conservan su propia copia de la tabla.

### Iconos de objetos · Gen5 105

El banco `a/0/2/5` de Boundless contiene 1 536 miembros. La consulta de iconos llama al índice compacto en `0x022110C0`. Para los objetos ampliados 639–1178 con gráfico, la rutina resta del índice de objeto las exclusiones anteriores. Las 287 exclusiones están en `0x02212C60` del bloque de autocarga. Los archivos RGCN y RLCN se eligen como `1025 + 2 × (id − 637 − exclusiones anteriores)` y el miembro siguiente. El auditor lo comprueba independientemente del importador.

Cada entrada de `pokemon/random/data/boundless-v104-iconos.jsonl` vincula el nombre canónico con el ID, el miembro y las dos huellas de la fuente, y con el nombre español exacto del destino. Con 135 objetos activos en ambos ports, se localizaron 133 pares nativos, incluidos 92 de megapiedras, 17 de Discos de Silvally, 21 de mentas, Cápsula Habilidad, Parche Habilidad y Tabla Duende. Gema Hada (114) y Baya Hibis (115) conservan sus gráficos donantes a falta de una copia autorizada del recurso. Los 21 diseños de menta llegan hasta el borde izquierdo del lienzo nativo de 32 píxeles. La importación conserva las posiciones de su fuente.
