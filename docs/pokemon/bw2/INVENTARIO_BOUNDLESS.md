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

Boundless guarda en otro sitio la paleta de los iconos ampliados, y todavía no se ha encontrado: no está en ARM9 ni en un archivo independiente. Sin esa tabla, importar los iconos obligaría a adivinar la paleta, así que por ahora se mantienen los iconos generados desde PokeAPI. Siguiente paso: buscarla en los overlays descomprimidos que cargan la caja y el equipo.

