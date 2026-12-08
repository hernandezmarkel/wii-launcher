# Mapa de límites de Blanco 2 / Negro 2 para la expansión (E2)

25/11/2026, Claude. Fuente: decompilación `fuddlesworth/pokebw2` (`cdfda02`, GPL-3.0; solo consultada para localizar estructuras, sin copiar código), datos de las ROM españolas y el catálogo de referencia. Cada límite indica dónde está y qué implica.

## Identificadores de especie

| Límite | Dónde | Efecto en la expansión |
|---|---|---|
| 1–649 especies reales | `generated/species.txt` (686 entradas) | El campo de especie es de 16 bits en todas partes: el número 1025 cabe. |
| 650 = Huevo, 651 = Huevo malo, 652–685 = atrezo del PokéStar | `constants/pokemon.h`, `musical_mcss.c`, `resonance_resort_data.c` | **Las especies 650–685 están ocupadas.** Las nuevas no pueden usar su número nacional directamente: hace falta una tabla de correspondencia número nacional ↔ índice interno (o mover el huevo y el atrezo, que toca muchos módulos). |
| Formas en 685+ del archivo personal | `a/0/1/6`, campo de forma en byte 28 | Las formas regionales nuevas se añaden detrás; el índice interno de forma ya es indirecto. |
| `species > 649` rechazado | `cygnus_flow.c` (C-Gear), `mystery_gift_data.h` | Funciones online y de regalos: quedan como límite documentado (no son necesarias para jugar). |
| Lista de la Pokédex de 649 nombres | `pokedex_list_main.h` (`POKEDEX_LIST_SPECIES_COUNT`), `pokedex_search_engine.c` (`NATIONAL_COUNT`) | Tamaño fijo de arrays de la pantalla de Pokédex: requiere código nuevo. |
| Tablas de 650 en el GTS | `worldtrade_deposit.c` | Online, fuera de alcance. |

## Guardado

| Límite | Dónde | Efecto |
|---|---|---|
| Pokédex: 0x54 bytes por lista (672 especies) | `pokedex_savedata.h`, bloque 0x36 | **1025 especies no caben en el bloque de Pokédex del guardado.** Hace falta un formato de guardado expandido, versionado y separado del vanilla. |
| `lastSpecies : 10` bits | mismo bloque | Máximo 1023: también requiere el formato expandido. |
| Idiomas de la Pokédex solo hasta la 493 | `POKEDEX_LANGUAGE_SPECIES_MAX` | Sin impacto para jugar. |
| Habilidad en los datos originales: 8 bits | `PkmBlockA` y datos personales 24–26 | G5AB v2 amplía el campo a 16 bits en el Pokémon y sus filas personales. Desde gen5 capacidad 13 ningún llamador conocido lo estrecha a otro ID (ver la auditoría de habilidades de un byte). |

## Tipos

| Límite | Dónde | Efecto |
|---|---|---|
| 17 tipos | `POKEDEX_SEARCH_TYPE_COUNT`, `PSTA_TYPE_COUNT` y la tabla de efectividad del combate | El tipo Hada (17) necesita tabla 18×18, iconos y paletas en resumen, combate, Pokédex y caja. El campo de tipo es de 8 bits: cabe. |

## Movimientos y objetos

| Límite | Dónde | Efecto |
|---|---|---|
| 559 movimientos | `a/0/2/1` y tablas de efectos del combate | Los identificadores son de 16 bits. Cada movimiento nuevo necesita datos, animación y su efecto en el código de combate. |
| 638 objetos | `generated/items.txt` | 16 bits; mentas, Cápsula y Parche necesitan efecto y pantalla de uso. |

## Conclusiones para el diseño

1. Las especies nuevas usarán **índices internos propios** (686+), con su número nacional en el catálogo. Así el huevo y el atrezo no se tocan.
2. La expansión necesita un **formato de guardado expandido** propio (Pokédex de 1025 y, si se quieren todas las habilidades, habilidad de 16 bits). Solo lo usan las partidas expandidas; las vanilla no se migran nunca.
3. Si no se amplía el formato de los datos del Pokémon, el máximo es 255 habilidades: habría que elegir cuáles entran. Es una decisión que se presentará con datos cuando llegue E4.
4. Pokédex, resumen, combate y cajas tienen tamaños fijos en su código: cada uno es un trabajo de código que gen5 recompila una vez por instalación expandida, no por semilla.

## Microprototipo E2 (25/11/2026)

`wl_pokemon_rand proto-species <rom> 25 <salida.g5rp>` añade una copia de Pikachu en el índice 710 (personal, movimientos por nivel, evolución, gráficos y nombre) y la pone en todos los huecos salvajes. `WL_PROTO_SKIP` excluye archivos para aislar fallos. Blanco 2 español, headless 2300 fotogramas con `baseline.inputs`, comparado con vanilla (611 intercambios de 3D):

| Variante | Resultado |
|---|---|
| Personal, movimientos, evolución y salvajes ampliados (reubicados en el relleno de la ROM) | Igual que vanilla (611). El juego acepta archivos de datos con más entradas y reubicados. |
| Solo gráficos `a/0/0/4` con el hueco 710 sobrescrito | Se degrada (293 intercambios): ese hueco ya lo usa el gráfico de una forma; los gráficos nuevos necesitan índices propios. |
| Solo 25 nombres añadidos al archivo de nombres (`a/0/0/2` 90) | **No arranca** (0 intercambios). Reubicar `a/0/0/2` sí funciona (PoC del randomizador); lo que rompe es cambiar el número de entradas del archivo de nombres. Los nombres nuevos irán en un archivo de texto propio leído por el código de la expansión. |

**Encuentro real con la especie 710 (PASS parcial).** Con la variante de datos (sin nombres ni gráficos) y el replay de captura de Sol desde su guardado de Ruta 19 (`runs/20261125-184732-w2-proto-encuentro`), el combate salvaje empieza con la especie 710 al nivel 2: el motor de combate, los datos personales y los movimientos de un índice > 685 funcionan. El nombre sale como «?????» (no hay entrada de nombre) y el sprite es el que ya ocupa el hueco 710 de gráficos (un Unown), como se esperaba. Conclusión: los datos de especie nueva funcionan sin tocar código; nombres y gráficos necesitan su propio archivo y su propio índice, y la Pokédex, el formato de guardado expandido.

### Segunda ronda (índice 754, fuera de los huecos de gráficos de formas)

| Variante | Resultado |
|---|---|
| Especie en 754 con datos y sprite propios, sin nombre (personal rellenado de 710 a 753 con entradas vacías) | El juego carga, pero va muy lento (36 ms de juego por fotograma frente a ~5 ms) y no llega al combate en 300 s. Algo recorre las entradas añadidas o el archivo de gráficos ampliado; hay que localizarlo antes de usar índices tan altos. |
| Lo mismo con el nombre añadido (archivo de nombres de 686 a 755 entradas) | No arranca, igual que con 711 entradas. Confirmado: el archivo de nombres no admite más entradas sin cambiar código. |

Conclusión de E2: los datos de una especie nueva sí funcionan en combate (índice 710), pero el nombre, el sprite y los índices altos necesitan código. La vía prevista es la que gen5 ya usa para el menú de opciones (`src/recomp/hle.rs`): funciones del juego sustituidas por implementaciones del runtime, instaladas una vez en el runtime de la expansión y no por semilla. Los candidatos son la carga del nombre de especie (mensajes residentes de `g_PMLSpeciesNamesResident`), el índice de gráficos por especie y forma, y la Pokédex. Se localizan con `pokebw2` y se identifican por patrón de instrucciones, como el observador de opciones, para que funcionen en todas las regiones verificadas.

### Tercera ronda: el archivo de nombres (25/11/2026)

- Las claves de cifrado de los 687 nombres siguen la fórmula estándar (`0x7C89 + j·0x2983`) y el codificador ahora conserva clave y campo desconocido de cada entrada existente aunque se añadan más (`encode_gen5_raw`). Descartado como causa.
- **Cambiar un solo nombre** de `a/0/0/2` 90 (sin añadir entradas, ida y vuelta byte a byte idéntica) ya impide el arranque, mientras que cambiar un texto de `a/0/0/2` 54 funciona. Los nombres se cargan al arrancar con `GFL_MsgSysLoadData(preload = FALSE)` (`PML_SpeciesNamesResidentInit`), es decir, lectura bajo demanda desde el archivo.
- Las marcas «error flag» del informe en la etiqueta FS son mensajes de guardado al ARM7, no errores de lectura: descartado.

Hipótesis (resuelta en la cuarta ronda): la lectura bajo demanda del archivo de nombres no pasa por el mismo camino que el resto, o guarda posiciones de la imagen original. Siguiente paso: registrar en gen5 las lecturas de cartucho del rango de `a/0/0/2` durante el arranque (con y sin parche) y compararlas. Hasta entonces, los nombres de especies nuevas se servirán desde un hook del runtime en lugar de editar ese archivo.

### Cuarta ronda: causa encontrada y resuelta (25/11/2026)

La causa no era el archivo de nombres sino **dónde** se colocaba. Cuando un archivo crece, el parche lo mueve al relleno final de la ROM, que en Blanco 2 / Negro 2 (juegos mejorados para DSi) está **después de la región TWL** (cabecera: fin NTR `0x90` y inicio TWL `0x92` = `0x11880000`; datos TWL hasta `0x118EC400`). Corriendo como DS, el SDK no lee del cartucho a partir del inicio de la región TWL: con un registro de lecturas en gen5 se vio que el juego nunca pedía el archivo movido y se quedaba parado. Las pruebas anteriores que funcionaban cabían en su sitio o en el hueco de 202 KiB anterior a la región TWL. El segundo prototipo (índice 754, gráficos de 8 MiB movidos al final) iba lento por la misma razón.

Solución: `gen5-recomp` `8f69258` (`romPatch: 2`) admite en el parche G5RP un rango en los bytes `0x90–0x93` de la cabecera, que se aplica a la copia que el juego ve en `0x027FFE00`. `RomPatch` del launcher mueve esa frontera detrás del último archivo colocado tras la región TWL (múltiplo de 512 KiB). Solo cambia la copia en memoria: la ROM y la instalación no se tocan. Mover solo `0x90`, o además `0x80`, no basta; el campo que cuenta es el inicio TWL (`0x92`).

| Prueba (Blanco 2, headless 2300 fotogramas, `baseline.inputs`) | Resultado |
|---|---|
| Nombre de igual longitud, en su sitio | 611 intercambios (igual que vanilla) |
| Nombre más largo, movido al final, sin frontera | 0 (no arranca) |
| Lo mismo con la frontera movida | 611 |
| Archivo de nombres con 1026 entradas (687 + 339), frontera movida | 612 |
| Especie 710 con datos y nombre, replay de captura de Sol desde la Ruta 19 | Combate salvaje contra «Prototipo» Nv. 2 con su nombre (`runs/20261125-193044-w2-proto-nombre`) |
| Negro 2, misma especie con nombre, replay de Sol de 46 500 fotogramas | Llega al final sin fallos (`runs/20261125-193209-b2-proto-nombre`); el combate no se capturó en esa ruta |

Consecuencias: los nombres de especies nuevas sí pueden ir en el propio archivo de nombres ampliado (sin hook), y el espacio disponible para datos crece de 202 KiB a cientos de MiB. Los gráficos se reintentan con índices propios en este mismo esquema antes de recurrir a sustituciones del runtime.

### Quinta ronda: sprites de especies nuevas por datos (25/11/2026)

El índice del sprite lo calcula `GetPokemonDataIDBase` (`pokegra.c` en pokebw2): especie `s` ≤ 649 → archivo `s · 20`; `s` > 651 → `(s − 2) · 20` (huevo y huevo malo no tienen sprite); las formas usan su propia zona desde el archivo `0x3584` (13 700) y las paletas de formas desde `0x3AB9` (15 033) hasta el final (15 065). Por eso la especie 710 mostraba el sprite de una forma y la 754 (archivo 15 040, en plena zona de paletas) dejaba el combate en blanco.

Regla: **las especies nuevas empiezan en el índice interno 756** (primer `(s − 2) · 20` ≥ 15 065 alineado). Entre 710 y 755 quedan entradas de relleno sin uso.

| Prueba (Blanco 2, replay de captura de Sol desde la Ruta 19) | Resultado |
|---|---|
| Especie 754 con datos, nombre y gráficos | Pantalla en blanco al entrar en combate (sprite leído de la zona de paletas) |
| Especie 756 con datos, nombre y sprite en `(756 − 2) · 20` | Combate normal contra «Prototipo» Nv. 2 con su propio sprite (copia del de Pikachu); la Poké Ball se lanza pero en ese replay no atrapa (`runs/20261125-194418-w2-proto-756b`) |

Con esto, una especie nueva visible en combate (datos, movimientos, nombre y sprite) no necesita código nuevo. Pendiente de comprobar con el mismo método: icono de caja/equipo (`a/0/0/7`), grito (`POKE_VOICE_SPECIES_MAX`: fuera de rango usa el de la especie 1), Pokédex y guardado.

### Sexta ronda: equipo y «Huevo malo» (25/11/2026, sin resolver)

- La especie nueva como inicial (script 854, `WL_PROTO_STARTER`) se elige y combate contra el rival con sprite de espalda y movimientos propios, con índices 756, 1023, 1024 y 1132.
- Tras el combate, en el equipo aparece como **«Huevo malo»** con cualquier índice ≥ 756; Pikachu con el mismo parche, no. La Pokédex no es la causa (rechaza especies > 649).
- La marca la pone `PML_PkmDecryptCheck` (`0x0201DDF4` en Blanco 2 ES) al curar el equipo tras el combate (`0x02020F38`, llamada desde el overlay 12). Con una compilación de diagnóstico solo de QA (`build-pokemon/qa-randomizer-relevo/cache-diag`, vigilancia de escrituras en el Pokémon) no hay escrituras entre el último cifrado y la comprobación: la suma se calcula sobre datos distintos de los que se cifran, o el cifrado y el descifrado usan estados distintos. Siguiente paso: registrar las lecturas/escrituras del bloque completo (0x88 + 0x54) durante la vuelta del combate y comparar con Pikachu.
- Corrección: en la quinta ronda la Poké Ball se lanzó pero la captura no se completó.

### Séptima ronda: causa del «Huevo malo» (25/11/2026)

Con un registro de escrituras sobre el Pokémon (compilación de diagnóstico solo de QA) se vio que, al volver del combate, una función del overlay 36 (`0x021C9DDC` en Blanco 2 ES) recorre el equipo y, si la especie es **mayor que 649**, escribe `0xFF` en los bytes `0x1E–0x1F` de los datos cifrados. Es una protección deliberada: la siguiente lectura detecta la suma de control incorrecta y marca el Pokémon como huevo malo.

Solución: `gen5-recomp` `cbf4a0f` añade un gancho (`Hle::SpeciesLimit`) que se identifica por la secuencia Thumb que construye el 649 (válido en cualquier región con el mismo código) y, solo si `GEN5_SPECIES_LIMIT` está definido, sube ese límite. Sin la variable el juego se comporta igual que antes. Requiere regenerar el C de la instalación (`gen5 codegen` + `gen5 build`, unos 2 min).

Resultado con el límite subido: la especie 756 sigue siendo ella misma tras el combate (no huevo malo), pero abrir el equipo daba el error del juego («Se ha producido un error»). Primera hipótesis: el archivo de iconos `a/0/0/7` (1510 archivos: 8 + 2 por especie, sin desplazamiento) no tenía el índice 756. El prototipo ahora añade el icono.

Hay al menos 32 comparaciones más con 649 en el código (main y overlays 12, 36, 165, 197, 199, 299, 302, 332): validaciones de especie, Pokédex y bucles. No se pueden subir todas a la vez (la Pokédex escribiría fuera de su bloque de guardado); cada una necesita decidirse por separado.

**Confirmado (W2, `runs/20261125-234301-w2-iconos2-756`):** con el límite subido y el icono añadido, tras el combate contra el rival la especie 756 aparece en el equipo como «Prototipo», Nv. 5, PS 18/18, con su icono. Pendiente: el color del icono sale de la tabla `sPokeIconPalettes` del código (756 entradas, `0x0208C548` en arm9 W2 ES); para la 756 se lee el byte siguiente a la tabla y la paleta no es la correcta (sale rosa). Necesita otro gancho que dé la paleta de las especies nuevas.

### Octava ronda: color del icono (26/11/2026)

`gen5-recomp` `dead762` añade el gancho `IconPalette`: `PokeIcon_GetPalette` (`0x02021060` en W2 ES) lee la paleta de una tabla de 756 entradas; para índices ≥ 756 el runtime apunta a una entrada con la paleta pedida (0, 1 o 2) según `GEN5_ICON_PALETTES` (un byte por especie desde la 756). Verificado: el icono de la especie 756 sale amarillo como el de Pikachu (`runs/20261125-234942-w2-paleta-756`).

Pantalla de datos: no se ha podido abrir con el replay (ni con A ni tocando «Datos»), y tampoco con Pikachu en el mismo replay, así que es un problema de la secuencia de entrada y no de la especie. Queda pendiente con otra ruta de entrada.

### Novena ronda: datos, guardar y cargar (26/11/2026)

Blanco 2 ES, especie 756 como inicial, `GEN5_SPECIES_LIMIT=1200` y `GEN5_ICON_PALETTES`:

| Prueba | Resultado |
|---|---|
| Pantalla de datos (`runs/20261126-000443-w2-resumen4-756`) | Nombre, tipo Eléctrico, estadísticas, habilidad Elec. Estát., movimientos, sprite e icono correctos. El submenú del equipo necesita varias pulsaciones de A seguidas en el replay. |
| Número de Pokédex en la pantalla de datos | Sale 200: viene de una tabla de número regional/nacional del código. Pendiente de gancho. |
| Guardar en el Centro Pokémon (`runs/20261126-001327-w2-guardar3-756`, el guardado cambia) y cargar con Continuar (`runs/20261126-001622-w2-cargar-756`) | La especie 756 sigue en el equipo con sus datos tras recargar. El formato de Pokémon de 16 bits guarda la especie sin cambios; la Pokédex no la registra porque rechaza especies > 649. |

En el menú X del replay, la primera pulsación de una flecha solo muestra el cursor; para llegar a «Guardar» hacen falta tres «abajo».

### Décima ronda: número de Pokédex (26/11/2026)

La pantalla de datos toma el número regional de una tabla de datos, no de código: el archivo **709 del NARC personal** (`a/0/1/6`, u16 por especie, 999 = no está en la Pokédex regional; 685 entradas en W2 ES). El prototipo la amplía con 999 hasta el índice nuevo y la pantalla muestra «???» en lugar de un número falso (`runs/20261126-001747-w2-numero-756`). Con la Pokédex nacional el juego mostraría el índice interno (756): para mostrar el número nacional real (650–1025) hará falta un gancho que traduzca índice interno → número nacional.

### Undécima ronda: sprites de PokeAPI (26/11/2026)

Formato del sprite de una especie (`a/0/0/4`, 20 archivos): 0/1 dibujo de una celda 96x96 en mosaicos (frente, hembra), 2/3 hoja de 256x128 lineal a 4 bits para el sprite animado, 4 celdas (RECN), 5 animaciones de celdas, 6 multiceldas, 7 animaciones de multiceldas, 8 datos del motor 3D por celda (MCSS), 9–17 lo mismo de espalda y 18/19 paletas normal y variocolor.

Conversión (prototipo): `tools/pokemon-sprite-indices.ps1` pasa los PNG (frente, espalda y sus variocolor) a un intermedio G5SP con índices de 4 bits y dos paletas; `proto-species` con `WL_PROTO_SPRITE` escribe los dibujos de una celda y, para el animado, usa la estructura de Metapod (una sola parte) con la celda 0 reescrita a 4 OAM que cubren los 96x96 (la espalda usa también la estructura del frente y el dibujo se sube hasta 40 píxeles si arriba hay filas vacías). Verificado con Sprigatito (906): pantalla de datos y sprite de espalda en el combate contra el rival (`runs/20261126-003101-w2-sprite-combate4`). El sprite no tiene animación propia (se mueve entero como Metapod). Créditos en `CREDITOS_SPRITES.md`.

### Duodécima ronda: generador de especies (26/11/2026)

`wl_pokemon_rand expand <rom> <fuentes> <csv-pokeapi> <sprites> <salida.g5rp> [primera última]` (biblioteca `expansion.h/.cpp`) crea las especies 650–1025 en los índices 756–1131: datos personales desde los CSV de PokeAPI (commit `de6760be38b6`, BSD-3: estadísticas, puntos de esfuerzo, tipos, ratio de captura, felicidad, ciclos huevo, crecimiento, grupos huevo, color, altura, peso, experiencia base, habilidades de Gen V), movimientos por nivel desde `learnsets.json` de Showdown (sha256 `a7bc6573…`, solo movimientos ≤ 559), evoluciones entre especies nuevas por nivel, amistad o intercambio, nombres en español (recortados a 10 caracteres), tabla regional, sprites G5SP e iconos provisionales. Escribe también `<salida>.paletas` (para `GEN5_ICON_PALETTES`) y `<salida>.txt` con la tabla índice ↔ número nacional y los avisos.

Primera ejecución: 376 especies, 562 avisos (374 sin sprite convertido todavía, 87 sin ninguna habilidad de Gen V → provisional, 42 con tipo Hada → Normal provisional, 34 evoluciones sin equivalente todavía, 1 nombre recortado: «Melenaleteo»). Parche de 19,5 MB, generado en 1 s.

Verificado en W2 (`runs/20261126-003738-w2-expansion-chespin`): Chespin (650 → índice 756) como inicial con `WL_EXPAND_STARTER=650` combate contra el rival, sube a Nv. 6 y su pantalla de datos muestra nombre, Espesura, Látigo Cepa y Gruñido y su sprite.

**Iconos (26/11/2026):** el icono (`a/0/0/7`, RGCN de 32x64 en mosaicos, dos fotogramas de 32x32) se genera del frente del G5SP: se recorta, se reduce a 30 píxeles como mucho con el color más frecuente de cada bloque y se pasa a la paleta común de iconos (3 paletas del archivo 0) más parecida; el segundo fotograma va un píxel más arriba. La paleta elegida se escribe en `<salida>.paletas` para `GEN5_ICON_PALETTES`. Verificado con Chespin en el equipo (`runs/*-w2-icono-chespin`).

**Encuadre en combate (27/11/2026).** `MCSS_DrawQuad` toma el encuadre de los binarios de gráficos 8 y 17 de cada especie en `a/0/0/4`. Las celdas RECN de 96×96 ya cubrían la imagen, pero el cuadro de textura heredado de Metapod cubría solo 48×48 desde (16, 16). La mitad superior de la cabeza y las orejas de Nickit quedaban fuera, junto con píxeles de los lados. El generador mide la silueta de cada vista, alinea el cuadro a ocho píxeles dentro de la hoja, conserva el origen y actualiza las dimensiones usadas por otras escenas. Las vistas normal y variocolor comparten esa geometría.

### Decimotercera ronda: randomizador sobre la expansión (26/11/2026)

- `NdsRom::apply_patch` superpone un G5RP ya generado (la expansión): las lecturas y la FAT lo ven, el espacio libre del final empieza tras sus datos y un `RomPatch` creado después lo incluye entero al serializar (escribe dentro de sus rangos si hace falta). Resultado: **un solo parche combinado** expansión + partida aleatoria, sin recompilar nada.
- El catálogo del randomizador añade las especies de la expansión (índices ≥ 756, número nacional para generación, legendarios, míticos y ultraentes) y la opción `expansion` de la configuración (generaciones I–IX) deja de estar bloqueada cuando la expansión está superpuesta.
- Prueba (W2, semilla `exp-2`, preset equilibrado): 1518 de 9744 huecos salvajes con 64 especies nuevas. Con la semilla `exp-4`, el primer encuentro de la Ruta 19 es Varoom (965) a Nv. 4 (con el sprite provisional porque su G5SP aún no estaba convertido).
- Herramienta: `WL_BASE_PATCH=<expansión.g5rp> WL_RAND_EXPANSION=1 wl_pokemon_rand generate …` y `wild-count` para contar huecos por rango.

**Negro 2 (26/11/2026):** instalación de QA regenerada con los ganchos (`gen5 codegen` + `build`: los dos ganchos se encuentran una vez cada uno por patrón). La expansión generada desde la ROM de Negro 2 con Chespin de inicial se comporta igual que en Blanco 2: combate contra el rival con su sprite de espalda, equipo con su icono y pantalla de datos completa (`runs/*-b2-expansion-chespin`).

### Decimocuarta ronda: expansión completa preparada y activable (26/11/2026)

- Sprites: los 376 G5SP convertidos (los que medían más de 96x96 se reducen y se apoyan abajo).
- `tools/pokemon-preparar-expansion.ps1 -Rom <ROM> -Edition pokemon-white-2|pokemon-black-2` descarga y comprueba las fuentes fijadas, convierte los sprites y deja `expansion.g5rp` (+ `.paletas`, `.txt`) en `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\<edición>`. Generadas para las dos ediciones: 376 especies, todas con sprite e icono; 220 avisos (42 Hada → Normal, 25 nombres recortados a 10 caracteres, 24 evoluciones sustitutas por nivel, habilidades nuevas con equivalente provisional).
- Launcher: el adaptador ofrece la expansión cuando gen5 anuncia `"expansion": 1` y existe ese parche; la casilla «Preparar expansión Gen IX» de Randomlocke (de Sol) genera catálogo y partida sobre él, guarda `speciesLimit` en el manifiesto y copia las paletas de iconos a la partida; al jugar se pasan `GEN5_SPECIES_LIMIT` y `GEN5_ICON_PALETTES`. Las instalaciones hechas con un gen5 anterior aparecen como «actualizar» y la actualización regenera el código con los ganchos.
- Prueba W2 con la expansión preparada (semilla `exp-4`): Charcadet salvaje (935) en la Ruta 19 con su sprite (`runs/20261126-010655-w2-final-exp-4`).

### Decimoquinta ronda: tipo Hada en combate (26/11/2026)

- En Gen V el tipo 17 es «sin tipo» (`TYPE_NULL`), así que Hada es el **18**. La tabla de efectividad está en el overlay 167 como `TYPE_CHART[17][17]` y se lee en `GetTypeEffectiveness` (`0x021BD140` en W2 ES).
- `gen5-recomp` `6a13858`: gancho `TypeEffectiveness` (función entera, identificada por su código Thumb; aparece una vez en W2 y en B2). El runtime responde con la tabla original; con `GEN5_FAIRY=1` usa la de Gen VI: Hada atacando (×2 a Lucha, Dragón y Siniestro; ×½ a Fuego, Veneno y Acero), Hada defendiendo (inmune a Dragón; ×2 de Veneno y Acero; ×½ de Lucha, Bicho y Siniestro) y Acero sin resistencia a Fantasma y Siniestro. `version --json` anuncia `"expansion": 2` y el launcher exige ese nivel.
- El generador escribe el tipo 18 en las 42 especies Hada; el manifiesto de la partida lleva `"fairy": true` y el launcher pasa `GEN5_FAIRY=1`.
- Prueba W2 (`runs/*-w2-hada`): Flabébé (Hada) de inicial combate contra el rival y su pantalla de datos funciona; **el icono de tipo sale con basura** porque la pantalla precarga 17 iconos (`typeIconChars[17]`). Pendiente: icono y nombre de Hada en datos, combate (lista de movimientos), Pokédex y caja.
- Hecho: con Hada activo, las 22 especies originales que pasaron a Hada en Gen VI toman sus tipos actuales (PokeAPI) y Beso Dulce, Encanto y Luz Lunar pasan a Hada (byte 0 de `a/0/2/1`).

**Iniciales con la expansión (26/11/2026):** el selector de iniciales podía fallar si tocaba una especie Hada (el banco de nombres de tipos no tiene la 18) o si los nombres no cabían. Ahora usa «HADA» y repite la elección de forma determinista hasta 20 veces; los gráficos de la caja usan el hueco `(s − 2)·20` para especies > 651. 30/30 semillas caóticas de Negro 2 generan; con `b2e-1` la partida elige inicial y combate contra el rival con normalidad (`runs/20261126-113946-b2-iniciales-exp2`).

**Icono del tipo Hada (análisis, pendiente):** los iconos de tipo están en el archivo común de menús (`ARCID_APP_MENU_COMMON`): paleta 0x21, dibujos `0x22 + tipo` (17 tipos) y después los de categoría; la paleta de cada icono sale de `sTypeIconPalettes` (22 entradas: tipos y categorías). La pantalla de datos precarga 17 dibujos en `typeIconChars[17]` (`PSTA_TYPE_COUNT`), y lo mismo hacen la bolsa, la caja y la Pokédex con sus propios arrays: con el tipo 18 se lee fuera del array y sale basura. Arreglarlo exige un dibujo «HADA» propio en ese archivo y ganchos en cada pantalla que carga los iconos (o ampliar esos arrays), así que queda como tarea aparte (EX-HADA-ICONO). El combate y la tabla de tipos ya funcionan.

### Decimosexta ronda: movimientos Hada en combate (26/11/2026)

- Causa del «Se ha producido un error» con Encanto de tipo Hada: `MOVE_TYPE_TILE_PALETTES[17]` del overlay 168 (paleta del botón de cada movimiento, `0x021F3844` en W2 ES) se leía con el tipo 18 fuera de la tabla. `gen5-recomp` `24ef514` añade el gancho `MoveTilePalette` (patrón Thumb, presente una vez en W2 y en B2) que le da la paleta de Psíquico; `version --json` anuncia `"expansion": 3` y el launcher exige ese nivel.
- Beso Dulce, Encanto y Luz Lunar vuelven a ser Hada en las partidas expandidas.
- Verificado (W2, Togepi de inicial con `WL_EXPAND_STARTER=175`): la lista de movimientos muestra Encanto con el icono «FAIRY» de smogon/sprites y botón rosa (`runs/20261126-124252-w2-togepi-movs3`), y el combate llega a 70 000 fotogramas sin error.
- Sigue pendiente el icono de Hada en las pantallas que precargan 17 iconos (datos, caja, bolsa).

### Decimoséptima ronda: icono de Hada en datos, caja y bolsa (26/11/2026)

Las tres pantallas precargan 17 iconos de tipo con `ClActSys_LoadChars` (bucles en ov207, ov255 y ov142 de W2 ES) y leen el del tipo 18 fuera de su array. `gen5-recomp` (`"expansion": 4`) añade dos ganchos de entrada de función identificados por patrón: `TypeIconLoad` (al cargar el archivo 0x32, Siniestro, carga también el 52, Hada, con los mismos argumentos) y `TypeIconProxy` (si `ClActSys_GetCharProxy` recibe un puntero en lugar de un recurso, usa el de Hada). Solo activos con `GEN5_FAIRY`. Verificado en la pantalla de datos de Togepi (tipo y movimiento Encanto con el icono «FAIRY» rosa, `runs/20261126-161831-w2-hada-datos`). El color del icono quedó corregido (desbordamiento al pasar a BGR555).

### Decimoctava ronda: movimientos de Gen VI–IX (26/11/2026)

- Los movimientos nuevos (número 560–919, sin Z ni Dinamax) van en índices internos **601 + (n − 560)**: los archivos 560–600 de `a/0/6/5` son animaciones de estados, no de movimientos. Se generan 275.
- Datos (`a/0/2/1`, 36 bytes): plantilla de Gen V según el tipo de efecto (daño, estado, cambios de características propios o del rival, curación, drenaje, retroceso, golpes múltiples, prioridad, crítico, retroceso por miedo) con tipo, categoría, potencia, precisión, PP, prioridad, objetivo, banderas de contacto y sonido y efectos secundarios de Showdown. Animación: la del movimiento de Gen V del mismo tipo y categoría con potencia más cercana. Textos: nombre y nombre en mayúsculas (PokeAPI, español), descripción (último texto en español, en líneas de 22) y las tres frases «¡… ha usado X!» (archivos 403, 488, 402 y 16 de `a/0/0/2`).
- Las especies nuevas los aprenden por nivel (generación más reciente). El randomizador los incluye en su catálogo (834 movimientos) y salta los huecos 560–600.
- Verificado (W2, Flabébé de inicial con `WL_EXPAND_QA_MOVES=585,583,577,605`): la lista muestra Fuerza Lunar, Carantoña, Beso Drenaje y Brillo Mágico como Hada; usa Fuerza Lunar, gana el combate y al subir a Nv. 6 ofrece aprender Viento Feérico (`runs/20261126-163004-w2-movs-nuevos3`). Randomizador con expansión: los tres presets generan en las dos ediciones.
- Limitación: los efectos únicos que en Gen V dependen de código por movimiento (p. ej. Velo Aurora, Puño Drenaje dinámico…) usan la plantilla más cercana; se documentan en el informe de avisos cuando se amplíe.

**Selección del archivo visual.** En la ROM española, `BtlvEffvm_Start` (overlay 168) interpreta los IDs desde 569 como efectos de escena y lee `a/0/6/6` restando 569. Ese archivo tiene 115 entradas. Pataleta tiene ID interno 748, por lo que la VM solicitaba la entrada 179 y entraba en el assert de `ArchiveMoveImageTop`. El script de Pataleta sí existía en `a/0/6/5`. Referencia consultada en `ref-pokebw2` (`cdfda02c6`), `src/moveeffect/btlv_effvm.c` y `src/gfl/arc_tool.c`, contrastada con el stack y el desensamblado de las ROM españolas.

Gen5 capacidad 10 aplica el ID nativo del script únicamente al reproducir o encolar un ataque en `BtlvEffect_StartMove`. Las llamadas de capturas, entradas, estados y otros efectos de escena toman sus rutas normales. Datos, textos y PP siguen accediendo al movimiento ampliado. La expansión anterior asignaba 13 scripts con varias fases. Las bases nuevas seleccionan un script de una sola fase, lo que evita reutilizar la preparación de Excavar para Pataleta. Las animaciones propias y la comprobación de efectos específicos siguen pendientes.

**Críticos garantizados.** `MoveData.critStage` (byte 14) reserva el valor 6. `PML_MoveIsAlwaysCrit` lo consulta y `ServerEvent_CheckCritical` mantiene los bloqueos de crítico antes de aplicarlo. El importador traduce el indicador `willCrit` para Truco Floral, Golpe Oscuro y Azote Torrencial. Se usa el cálculo de daño de Gen V. El catálogo fijado conserva los tres golpes de Azote Torrencial y la precisión infalible de Truco Floral.

### Decimonovena ronda: habilidades nuevas (26/11/2026)

- Las habilidades 165–255 se guardan con su número real (el byte de habilidad es de 8 bits; las 256–310 de Gen IX siguen usando una equivalente). Nombre, descripción corta e información larga en español (PokeAPI) en los archivos 374, 375 y 396 de `a/0/0/2`.
- En combate, `AbilityEvent_AddItem` busca los manejadores por número. `gen5-recomp` (`"expansion": 5`) añade el gancho `AbilityHandlers` (patrón Thumb, una vez en W2/B2): si la habilidad es > 164, usa los manejadores de su equivalente de Gen V según `GEN5_ABILITY_MAP` (archivo `<expansión>.habilidades`, que el launcher copia a la partida como `habilidades.bin`). Las que no tienen equivalente en la tabla solo muestran su nombre.
- Verificado (W2): Flabébé muestra «Velo Flor» con su descripción en la pantalla de datos y aprende Viento Feérico al subir de nivel (`runs/20261126-163727-w2-habilidad`).

## Revalidación del relevo · 26/11/2026

Evidencia de `ref-pokebw2` `cdfda02c6` y código local. El perfil completo usa hasta la especie interna **1131**, nacional **1025**. Hada es el tipo interno **18** y el 17 queda reservado como hueco de tipo. Esto actualiza los supuestos iniciales de este documento.

| Superficie y ubicación | Capacidad y causa | Necesidad, solución por evaluar y pruebas |
| --- | --- | --- |
| Especie y forma, `include/pml/poke_party.h:69,102` y `include/field/encounter/encounter.h:59–60` | Especie de 16 bits en equipo/PC. Un encuentro usa 11 bits de especie y 5 de forma, máximos 2047 y 31. Colisiones de IDs con Huevo, atrezo y gráficos. | Preservar los índices y distinguir forma permanente y de combate. Captura, PC y guardado en ambos juegos antes de extender la codificación. |
| Habilidad, `include/pml/poke_party.h:74`, `include/pml/personal.h` y `pokemon/random/src/gen5.cpp:593` | Dos almacenes de 8 bits, el bloque del Pokémon y los datos personales. `AbilityHandlers` traduce manejadores, sin ampliar el ID. | Más de 255 IDs. Trazar accesos, evolución, PC, equipo, combate e IA. Estudiar bits libres, checksum y persistencia. Verificar IDs con el mismo byte bajo. |
| Pokédex, `include/system/savedata/pokedex_savedata.h`, `include/app/pokedex/pokedex_list_main.h:22,94` | UI de 649 especies, 672 bits por mapa y última especie de 10 bits. | Registrar visto y capturado por número nacional en datos versionados de la partida. Verificar recarga, formas y el nacional 1025. |
| Movimientos y animaciones, `a/0/2/1`, `a/0/6/5`, `expansion_move_index` | IDs de 16 bits. Los internos 560–600 se reservan para animaciones de estados. | Mantener el hueco. Resolver los movimientos por ID y verificar filtros sobre learnsets con originales y modernos. Auditar efectos, animación y sonido. |
| Objetos, `a/0/2/4`, `src/nds/items.rs` del runtime y `src/pml/item.c:787` de la referencia | ID de 16 bits. G5IT v1 reserva 1024 filas. La tabla original de gráficos termina en 638 y la bolsa/tiendas tienen otros tamaños. | Trazar validadores, gráficos, bolsillos, eventos e IA. Probar frontera 638/639 y persistencia por bolsillo antes de ampliar el catálogo. |
| Guardado, `src/nds/machine.rs:2263`, `src/nds/backup.rs` del runtime | `GEN5_STATE_DIR/save.bin` representa el respaldo del cartucho. Cifrado y checksum son del juego. | Mantener guardados aislados por semilla. Toda ampliación debe tolerar escritura interrumpida, reinicio y copia de perfil. |
| Sprites y audio, `GetPokemonDataIDBase`, `POKE_VOICE_SPECIES_MAX` de la referencia y G5SP | Zonas reservadas de sprites y paletas. El grito fuera de rango usa el de una especie base. | Inventariar recursos con licencia y probar ambos planos, shiny, icono y grito por forma. |
| Combate, `src/battle/handler/item_handlers.c:631,4380,4399`, `include/battle/btl_event.h` de la referencia | El motor registra manejadores por evento. Los compara con datos de partida durante el ataque. Los ganchos nuevos se aplican al recompilar el DLL de QA. | Probar activación, potencia y consumo por separado, luego aplicar el mismo criterio a acciones, golpes múltiples, clima y transformaciones. Matriz para formatos individual, doble, triple y rotatorio. |

El bloque B del Pokémon declara 14 bits libres y una palabra libre en `include/pml/poke_party.h:105–106`. Son candidatos a investigar para guardar datos ampliados de una forma compatible. No se ha confirmado aún que todos los caminos de copia, cifrado y guardado los conserven.

El motor expone `PKM_PARAM_SPARE_WORD` (`0x72`) en `include/constants/pokemon.h:79` y en los getters y setters de `src/system/poke_tool.c:1751,2207`. Es un punto de prueba para persistencia a través de la API que ya recifra el bloque. La habilidad base del combate ya es `u16` en `include/battle/btl_pokeparam.h:132`; los registros de combate, torneos y otras representaciones todavía tienen campos de un byte y se deben auditar por separado.

Para mentas, `PokeParty_RecalcStatsCore` lee cinco veces la naturaleza antes de aplicar los modificadores (`src/system/poke_tool.c:1378–1394`). La ficha de estadísticas obtiene el color en `src/app/p_status/p_sta_skill.c:465`. Gen5 capacidad 8 modifica esas seis lecturas con el dato persistente de G5IT v2. Las lecturas de naturaleza real en otros caminos conservan el comportamiento original. Se comprobó la recarga y el checksum de ambos bancos de guardado. Caja y crianza requieren pruebas separadas.

**Acceso regional de la ficha corregido.** `PStaInfo_PrintInfo` indexa su tabla regional por especie interna antes de formatear. Referencia `src/app/p_status/p_sta_info.c:234–245`. Gen5 v7 detecta el código del overlay 207 en ambas ediciones y toma la rama nacional con el número correcto para las nuevas especies; usa cuatro cifras a partir de 1000. La Pokédex y sus estructuras de guardado siguen independientes.

**Rotom en el motor original.** `src/field/script/scrcmd_pokemon.c:692` enlaza el script al cambio de equipo. `PML_PkmChangeRotomForme` en `src/system/poke_tool.c:454` reemplaza o elimina el movimiento del aparato, usa el hueco elegido si el set está lleno, conserva al menos un movimiento y llama a `PokeParty_ChangeForme`. `src/system/poke_personal.c:191` resuelve los datos mediante la especie, la forma y las entradas consecutivas de `formFile`. Esto permite probar primero datos propios para formas existentes sin cambiar el orden, la selección ni la regla de movimientos de Rotom.

**Habilidad de 16 bits en los accesos comunes de Gen5.** `src/recomp/hle.rs` reconoce el caso de habilidad en `PML_PkmGetParamCore` y `PML_PkmSetParamCore`, y los tres slots en `PML_PersonalGetParam` de las dos ROM ES. La extensión en `src/nds/abilities.rs` usa el byte intermedio del campo extra del Pokémon y los bytes 53–55 de las filas personales. En cada una de las 710 entradas de las ROM originales esas posiciones estaban a cero. Los bits usados por MT/MO no varían. Se verificaron asignación y recarga del ID 256. El cálculo de combate, la IA y estructuras auxiliares conservan conversiones propias que deben revisarse antes de ampliar el catálogo jugable.

Conversiones confirmadas para el siguiente checkpoint: `EventBattleReturn_PickupItems` y `EventBattleReturn_NaturalCure` en `src/battle/event_battle_return.c:409,456` convierten el resultado a `u8` antes de comparar la habilidad. La IA copia la habilidad visible a `knownAbilities` de un byte en `src/battle/ai/tr_ai.c:85,2255`. Probar IDs con el mismo byte bajo que habilidades de Gen V antes de habilitar el mapa ancho en semillas nuevas.

### Dependencias de habilidades y formas para las megas

- `ref-pokebw2/src/system/poke_personal.c`, `PML_PersonalGetDatID`. El índice de datos es de 16 bits y el archivo de forma se obtiene como `formFile + forma - 1`. El índice de gráfico es otro campo. Las 58 formas compartidas ahora reciben filas al final de los NARC de datos personales, movimientos por nivel y evoluciones. Tomar cada entrada como identidad `(especie, forma)` conserva las probabilidades por especie. El archivo personal 709 contiene la tabla regional. Los sorteos de habilidades, MT y objetos equipados requieren un registro exacto de 76 bytes.
- `include/pml/poke_party.h`, `PkmBlockB`. La forma vive en cinco bits y la habilidad ampliada usa el byte alto de la extensión G5AB del mismo bloque. Equipo y PC comparten los cuatro bloques cifrados. El lector QA valida el CRC del bloque, la tabla de CRC y el checksum del Pokémon para cada banco.
- `src/battle/btl_pokeparam.c`, `setupBySrcData`, `ChangeForm`, `Clear_ForSwitch`. `BattleMon` tiene forma inicial y activa. El cambio nativo ya llama a `PokeParty_ChangeForme` y modifica el objeto de equipo. Para una mega temporal hace falta conservar la forma de origen persistente y restaurarla después de cambiar o salir del combate. La captura debe copiar la forma salvaje almacenada. Si esta forma es mega, el consumo y el contador de megas temporales no intervienen.
- `src/battle/btl_server_flow.c`, `ServerEvent_GetAttackPower`. El overlay 167 de ambas revisiones ES conserva forma de acceso idéntica al multiplicador de Ataque y Ataque Especial. Gen5 verifica la firma antes de ejecutar G5AB con el catálogo que incluye 263. El dato en combate usa 16 bits. El estado de Bilis se obtiene con el mismo campo de condición que usa el getter nativo.
- `src/app/box/box2_main.c`, `PokeInfoDataMake`, y `include/app/box/box2_main.h`, `Box2PokeInfo` y `Box2SearchParam`. El motor original cachea un byte para el nombre rápido y el filtro. La ficha consulta ahora el getter completo en el overlay 255. El filtro conserva un byte. El registro cifrado de la caja conserva el ID de 16 bits. `src/battle/ai/tr_ai.c` conserva `knownAbilities` como bytes. `src/battle/event_battle_return.c` convierte el resultado a `u8` en los chequeos de Recogida, Recogemiel y Cura Natural. IDs futuros con esos bytes bajos pueden activar comparaciones erróneas. Pendientes pruebas de estos llamadores, crianza y registros de instalaciones.

La forma temporal exige preservar tanto el ID de forma como el ID de habilidad original. `ChangeForm` llama a `PokeParty_ChangeForme` y esta actualiza la habilidad del Pokémon de equipo. `Clear_ForSwitch` restaura el ID de habilidad del combatiente y escribe la forma al equipo, pero no vuelve a escribir la habilidad del equipo en esa rama. La siguiente prueba debe comprobar los dos campos en el Pokémon persistente, los PS actuales y máximos y los modificadores de estadísticas.

El objeto equipado tiene 16 bits en `PkmBlockA`. La bolsa usa `BagItem.item` de 16 bits y 310 huecos para objetos generales. El límite actual de 638 que afecta a las megapiedras está en las tablas de objetos de Gen5 y en `src/nds/items.rs`, no en el campo de guardado del Pokémon. Hay que comprobar datos e índices de bolsa, gráficos, tiendas y equipamiento antes de asignar identificadores.

### Auditoría de habilidades de un byte (27/11/2026, gen5 `1b8cbbb`, capacidad 13)

Inventario: los 22 llamadores de `PKM_PARAM_ABILITY` de `ref-pokebw2` y los 17 que aparecen en el C generado como `movs r1, #0xA` + `bl PokeParty_GetParam`/`PML_PkmGetParam` en las dos revisiones españolas. Un ID mayor que 255 guardado en un byte se convierte en su byte bajo: 286 → 30 (Cura Natural), 309 → 53 (Recogida), 266 → 10 (Absorbe Elec.).

| Llamador | Dónde | Antes | Ahora |
| --- | --- | --- | --- |
| `EventBattleReturn_PickupItems` | ov166 +0x56e | `u8`, Recogida (53) y Recolección (118) | Guarda: más de 255 → 0 |
| `EventBattleReturn_NaturalCure` | ov166 +0x692 | `u8`, Cura Natural (30) | Guarda: más de 255 → 0 |
| `enc_pokeset`, `leadAbility` | ov036 | `u8` en +0x1b, habilidades de campo del líder | Guarda: más de 255 → 0 |
| `BsubwayScr_PackBattleMon` | ov033 | `u8` en +0x20 del equipo guardado | Guarda: más de 255 → 0. Ese registro pierde la habilidad ancha |
| `GuessAbility`, `knownAbilities` | ov170 (IA) | `u8` con la habilidad revelada | Guarda: más de 255 → 0; la IA adivina entre las de la especie (IDs completos) |
| `SetTradedPokemonData` | main, solo intérprete | `u8` en +0x1b | Guarda: más de 255 → 0xFF (la propia de la especie) |

Verificados como anchos, sin cambio: combate (`btl_pokeparam` guarda `u16`; la búsqueda de manejadores usa `lsls #16`), lista del equipo en combate (`u16`), escenarios (`int`), Pokéwood (`u32`), velocidad de eclosión (`int`, compara 49 y 40), nombre en el intercambio y en el Xtransceiver (ID completo), evolución y forma (`setAbilityForForm` lee los datos personales con los ganchos de 16 bits), Cápsula y Parche (getter, setter y `PML_PersonalGetParamSingle` completos) y ficha del PC (gancho `BoxAbilityLabel`).

Pendientes: el filtro de búsqueda del PC guarda el criterio en un byte (`Box2SearchParam`). No da falsos positivos porque compara con el ID completo, pero no permite buscar habilidades mayores que 255. La crianza hereda el hueco y la marca oculta, no el ID, y no tiene prueba en juego. `scrcmd_pokemon` devuelve el valor a una variable de script de 16 bits. El equipo guardado del Metro Batalla necesitaría almacenamiento propio si se usa para reconstruir Pokémon con habilidad ancha.

Las guardas se aplican en el C generado y, con la misma firma, en el intérprete (`Machine::ability_guard_at`): `SetTradedPokemonData` no tiene función recompilada en ninguna de las dos ROM.

### Formas persistentes y temporales en combate (27/11/2026, gen5 `31d755a`, capacidad 14)

Modelo nativo (`btl_pokeparam.c`): al crear el combatiente se copian `core.baseForm` y `core.baseAbility` (identidad persistente) y `form`/`ability` (estado activo). `ChangeForm(mon, form)` cambia la forma activa y llama a `PokeParty_ChangeForme` sobre la copia del equipo del combate, que recalcula tipos, estadísticas y también la habilidad guardada desde la fila de la nueva forma (`setAbilityForForm`). La habilidad activa (`mon->ability`) no cambia, salvo Shaymin al volver a Tierra. Al cambiar de Pokémon (`Clear_ForSwitch`) o al terminar (`BattleMon_WriteToSrc(keepBaseForm)`) solo se repone la forma con `PokeParty_SetParam(FORM)`, sin recalcular la habilidad.

Consecuencia con habilidades propias por forma: un Pokémon que termina el combate en una forma temporal vuelve a su forma base con la habilidad guardada de la forma temporal. En vanilla no se veía porque las filas de Meloetta y Darmanitan tienen la misma habilidad.

Corrección: dos ganchos en `ChangeForm` (overlay 167, +0x12 y +0x48, mismos bytes en IRDS e IRES, también en el intérprete) guardan la habilidad de la copia antes de `PokeParty_ChangeForme` y la reponen antes de cifrarla de nuevo. Excepción: Shaymin a forma 0 (permanente). Separación resultante: A (especie y forma persistentes) = `core.baseForm` y la forma guardada tras el combate; B (forma activa) = `mon->form`; C (habilidad asignada) = la guardada, que ya no cambia en combate; D (habilidad activa) = `mon->ability`, nativa. Las megas usarán su propia regla (habilidad de la megaforma activa mientras dure).

Pendiente de prueba: Darmanitan Modo Daruma (habilidad Modo Daruma y PS < 50 %), Castform y Cherrim (clima), cambio de Pokémon a mitad de combate y derrota. Las tres pasan por el mismo `ChangeForm`.


### Megaevoluciones como formas persistentes (27/11/2026)

Cada mega de PokeAPI (97 entradas «…-mega…» hasta Z-A y Megadimensión en el commit fijado) es una forma nueva de su especie (87 especies). La base recibe `formFile` (fila nueva al final de a/0/1/6), `formCount` y `formSpriteOffset`; la fila de la mega copia la de la base y toma estadísticas, tipos (Hada = 18), peso, altura y su habilidad en las tres casillas (con la misma regla que las especies nuevas: hasta 164 nativa, 165–255 real con donante provisional, 263 propia, el resto por equivalente). Aprendizaje y MT de la base; sin evoluciones. No hace falta ningún gancho nuevo del runtime: el juego ya resuelve la fila, los tipos, la habilidad y los gráficos por forma.

Gráficos: el juego busca la forma f en el sprite `0x3584 + (formSpriteOffset + f − 1) · 20` de a/0/0/4 y en el icono `8 + 2 · (685 + formSpriteOffset + f − 1)` de a/0/0/7, la «especie virtual» `685 + formSpriteOffset + f − 1`. Las megas ocupan especies virtuales desde la primera libre tras la expansión (1132), con lo que los iconos quedan contiguos y los sprites dejan dos huecos de relleno. La paleta del icono es la entrada virtual + 2 de `GEN5_ICON_PALETTES` (el gancho IconPalette ya la cubre). Sprites estáticos de estilo Gen V de PokeAPI/sprites (96 de 97; falta Mega-Zygarde, que usa el de su especie).

Pendiente: especies que ya tienen formas no reciben su mega (ninguna de las 87 actuales, pero lo avisa el generador); nombre de forma en la ficha; Pokédex («???» en la ficha); encuentros salvajes de megas en Randomlocke (frecuencia sin decidir); megapiedras; megaevolución temporal en combate (menú, una por entrenador, restaurar al terminar, habilidad de la mega activa solo en combate).


### Megaevolución temporal: prototipo (27/11/2026, gen5 `ac33bf4`, capacidad 15)

Disparo: en `ServerControl_Fight` (gancho `BattleFightStart` ya existente), si el combatiente lleva la megapiedra de su especie (G5IT, tipo `0x50`, «donante» = especie, «tipo» = forma mega), está en su forma base y su bando no ha megaevolucionado en este combate. Las megas permanentes (forma ≠ 0) no megaevolucionan ni gastan el turno del bando. No ocurre mientras la IA simula acciones (`BtlServerFlow::simulating`, +0x774), porque esas copias no deben cambiar.

Secuencia: la misma que el juego usa para devolver a Shaymin a la forma Tierra al congelarse (overlay 167, mismos bytes en las dos ROM; el runtime localiza las seis funciones desde esa secuencia): `AbilityEvent_RemoveItem`, `ChangeForm(mon, forma)`, comando `SC_CHANGE_FORM` (0x4f) a la vista, habilidad activa = la de la fila de la mega (`PML_PersonalGetParamSingle`), `AbilityEvent_AddItem`, mensaje 0xde («¡X ha cambiado de forma!»). La habilidad guardada no cambia (gancho de capacidad 14) y el combate escribe la forma base al terminar.

Fallo encontrado y corregido: el runtime llamaba a funciones del juego con `lr` = la propia función. Si la función volvía por un epílogo interpretado (el `switch` de `PutCmdArgs` lo es), el intérprete saltaba a `lr` y ejecutaba la función de nuevo: el comando de cambio de forma se escribía tres veces en la cola y el juego mostraba «Se ha producido un error». Ahora el retorno de las llamadas del runtime es una dirección centinela que el intérprete reconoce.

Pendiente para cerrar la etapa E: decisión del jugador desde el menú de combate (hoy megaevoluciona automáticamente al atacar, también el jugador); animación de transformación propia (hoy la del cambio de forma); restricción a bosses en entrenadores normales (lista sin decidir; hoy cualquier entrenador con la piedra); megapiedras restantes (95) y su tienda; textos «X megaevoluciona».


### Megapiedras en números reutilizados (27/11/2026, gen5 `15ddd88` y `68f3780`, capacidad 17)

92 megapiedras de Showdown `items.js` (campo `megaStone`; fijado por SHA-256 en `pokemon-preparar-expansion.ps1`), con nombre y descripción en español de PokeAPI. Solo falta la de Crucibelle (CAP, no oficial). Datos copiados de Hueso Raro, icono de Piedra Eterna (pendiente: iconos propios). G5IT tipo `0x50`: «donante» = especie, «tipo» = forma mega; el runtime ya no las trata como donantes de combate.

Sin ampliar la tabla de objetos (639 entradas y `ITEM_LAST` en una docena de llamadores, varias tablas indexadas por objeto en la bolsa): se reutilizan números que B2/W2 no usa: 120–133, 426–427, 528–531, los objetos clave de Cuarta Generación y de HeartGold/SoulSilver (428–446, 448–449, 451–465, 467–491, 501–504) y, al final, los del Lanzador (592–610, solo en conexión). Se conservan la Supercaña (447), la Bici (450), la Gracídea (466), las Esferas y los objetos de B2/W2. El bolsillo de cada objeto está en `sItemPockets` del módulo principal (u8 por objeto): el runtime pone el del objeto de icono, también desde el bucle de fotogramas (cada 64), así que la bolsa y las tiendas lo ven desde el arranque. El validador de G5IT del launcher acepta las megapiedras (antes rechazaba la tabla entera con la Charizardita de prueba).

Pendiente: iconos propios, tienda (precio, sitio y desbloqueo sin decidir; hoy solo con `WL_EXPAND_QA_SHOP`), entran en el sorteo de objetos equipados como objetos añadidos.

### Activación de MEGA por entrenador (Gen5 `85a6040`, capacidad 19)

El motor agrupa seis IDs de combatiente por cliente. Los grupos de 0, 6, 12 y 18 pertenecen a los entrenadores 0, 2, 1 y 3 respectivamente. `MegaBattle` mantiene una reserva por entrenador y consume la activación al completar el cambio de forma en `ServerControl_Fight`. Los entrenadores 0 y 2 pueden megaevolucionar en el mismo turno del 2 contra 2. Queda verificado en ambas ediciones con un aliado de la IA. Si un Pokémon se debilita antes de actuar, el sustituto todavía puede activar MEGA. [Pruebas](TESTS.md#debilitamiento-y-entrenadores-aliados)

### Iconos de las megapiedras (capacidad 20)

A ambas ROM se les añaden 184 miembros en `a/0/2/5` a partir del índice 1025. Cada objeto apunta a un archivo RGCN de 32×32 píxeles indexados y un RLCN con su paleta. Se mantienen los 1025 miembros del juego en sus índices.

G5IT v3 conserva cabecera, tamaño de entrada e ID de objeto. Para una megapiedra de tipo `0x50`, los bytes 4–5 y 6–7 de la entrada son los índices RGCN y RLCN. El runtime asigna el bolsillo por clase de objeto. Las megapiedras siguen el bolsillo de Piedra Eterna, incluso con arte propio. Las mentas guardadas con modificador siguen funcionando en G5IT v2 y v3. El launcher exige capacidad 20 al detectar G5IT v3 y conserva la compatibilidad con bases y manifiestos v2.

### Sprites de Boundless v1.0.4

El cargador de Boundless amplía el bloque Pokegra con `B2ST` v5/v6. El importador local decodifica los dos formatos y empaqueta los planos y los tiempos en `G5AF` dentro del NARC. La geometría MCSS incorpora un puntero de ocho bytes al miembro correspondiente. Gen5 103 actualiza únicamente los slots de textura MCSS que tengan una pista mapeada. Cada slot conserva el límite de 256 × 128 a cuatro bits por pixel. La medida de triples con seis sprites está en [TESTS](TESTS.md#rendimiento-de-seis-sprites-en-triples). Queda pendiente validar escenas que usan sprites fuera de MCSS. [Formato y evidencia](INVENTARIO_ANIMACIONES.md)

En formas, el importador recalcula el bloque a partir del desplazamiento gráfico de la fila de especie y verifica el SHA-256 de las filas personal de la especie y de la forma. Omite las variantes que solo cambian paleta. La expansión habilita 97 megas y tres formas de combate en sus propias filas. El registro de una identidad en Boundless no habilita una forma adicional del destino. La secuencia visual del Pokémon al cambiar de forma usa la pista del bloque recién cargado.

### Gráficos simultáneos y audio

Los replays de triples usan seis slots de textura separados de 16 KiB. En las dos ediciones se observan seis miembros gráficos reproduciendo varios índices durante el mismo combate. La prueba usa tres enemigos modernos y dos megas permanentes junto a un Pokémon moderno en el equipo del jugador. La cámara puede ocultar parcialmente alguno de los seis según la vista. Siguen pendientes las pruebas específicas de rotatorios, variocolor, sustitutos y restauración visual tras una transformación.

Para el audio, Gen5 104 reconoce los ganchos de las dos ediciones españolas por dirección y firma Thumb. El importador exige PCM8 sin bucle con longitud múltiplo de cuatro y máximo `0x5c30` bytes por grito, según la capacidad del búfer nativo. El tamaño máximo del lote es 23 460 bytes por muestra. Se comparte la ruta original de reproducción y el banco G5CR pesa 8 072 600 bytes por expansión preparada.

### Banco de iconos G5IO

Gen5 105 lee al iniciar el miembro final de `a/0/2/5` si empieza por `G5IO`. Le siguen la versión 1 y el número de registros como enteros de 16 bits. Cada registro contiene el ID de objeto, el miembro RGCN y el miembro RLCN como enteros de 16 bits. El lector comprueba tamaños, IDs, firmas y duplicados. El gancho existente aplica el par en el mismo sitio donde consulta el icono de G5IT. El bolsillo y los efectos siguen resolviéndose con las entradas originales de G5IT v1–v3. Un archivo anterior sin G5IO usa su ruta existente.

### Capacidad de objetos y catálogo V2

Las 92 megapiedras y 17 discos ocupan las 109 entradas de `mega_stone_numbers()` en `pokemon/random/src/expansion.cpp`. G5IT reserva 1.024 filas. El catálogo del randomizador, los verificadores de objetos y la carga de iconos del runtime todavía limitan la ruta existente al 638. La tabla de datos `a/0/2/4`, los bancos de nombres y el índice gráfico deben admitir cada ID nuevo. Ampliar la capacidad de G5IT por sí sola resulta insuficiente.

`tools/pokemon-inventariar-objetos.py` cruza la tabla G5IT activa con las identidades del inventario prospectivo y el `items.csv` fijado. Las 135 identidades se verificaron y el resultado para el primer lote V2 coincide en ambas ediciones. Cinco caramelos de experiencia, siete mochis, dos chapas, seis fósiles, cuatro máscaras, dieciséis objetos de evolución, dos bayas y una Poké Ball forman los 43 pendientes de las 44 identidades auditadas. Baya Hibis ya está incorporada. La lista se guarda en `build-pokemon/qa-boundless/cierre-105/objetos-catalogo-pokemon-{black,white}-2.jsonl`. Todavía falta cerrar el catálogo completo de objetos equipables y demás familias.

El 03/12/2026 se ejecutó el alcance ampliado sobre ambas tablas. El inventario registra 90 ausencias entre 91 identidades candidatas, con 18 competitivos y ocho equipables. La siguiente incorporación está condicionada por las lecturas nativas de datos, bolsillo, nombre e icono para IDs superiores a 638. [Inventario y frontera](INVENTARIO_OBJETOS.md)

El runtime `2e68b2a` habilita el trayecto de objeto equipado entre el Pokémon guardado y el combate para IDs ampliados registrados con donante nativo. Ocho controles reproducen la frontera en ambas ediciones. La bolsa todavía requiere adaptar sus tablas de bolsillo, orden, posesión y Espacio Libre. [Evidencia](INVENTARIO_OBJETOS.md#persistencia-del-primer-id-ampliado)

El primer piloto con IDs nuevos deberá probar al menos un objeto por cada ruta afectada. Para la bolsa y el equipo, entran la lectura de parámetros, cantidades, uso, consumo, equipar y recarga. Para los encuentros y el suelo, entran los límites de los formatos de personal y scripts, la generación de tienda y los filtros de Randomlocke. Para la Pokédex ampliada sigue vigente el límite del bloque 0x36. Antes de ampliar las listas de la interfaz, el registro de visto, capturado y forma deberá pasar un piloto persistente con Pecharunt y una mega, probado en las dos ediciones.

### Etiqueta de Plegaria Vital en G5IT

El generador guarda el índice del nuevo texto «REVIVIR» en los bytes 12–13 de la cabecera de G5IT. Es un entero de 16 bits en orden little-endian. El texto se añade al banco 2 que usa la lista del equipo. Un valor cero conserva la etiqueta nativa. El índice y el banco de mensajes deben proceder de la misma expansión preparada para que la ficha muestre el texto nuevo. Se comprobaron las dos ediciones españolas con `477752c` y runtime `036c502`. [Pruebas](QA_RELEVO_CLAUDE.md#plegaria-vital-904)

### Orden de acciones, prioridad efectiva y aumentos de paradojas

El motor ordena una sola vez por turno con la clave `tipo<<22 | prioridad<<16 | prioridad especial<<13 | Velocidad`. `ActionOrder_RecalcAndSort` solo se reutiliza tras rotar. No hay reordenación dinámica de octava generación: un cambio de Velocidad a mitad de turno, como el sol o el campo que fija el rival, cuenta desde el turno siguiente. La Velocidad de Paleosíntesis y Carga Cuark entra en `ServerEvent_CalculateSpeed` mediante el gancho 110 de `ov167+0x06b7e` como un factor más del cálculo. Las pruebas confirman que se combina con Pañuelo Elegido y con la parálisis. Viento Afín y Espacio Raro usan ese mismo valor, pero no tienen replay propio. Energía Potenciadora no existe como objeto y sigue pendiente, igual que el aviso de activación. La prioridad efectiva de Cola Armadura, Regia Presencia, Cuerpo Vívido y Campo Psíquico es la que `ServerEvent_GetMovePriority` calculó para la acción. Mano Rápida usa la prioridad especial 2 de Garra Rápida. [Pruebas](QA_RELEVO_CLAUDE.md#corrección-del-03122026)
## Objetos ampliados en la bolsa (Gen5 106)

G5IT v4 admite IDs 639–671 para objetos que reutilizan un efecto nativo. El último ID deriva de las 21 palabras a partir de `0x998` en el bloque de bolsa. El formato del bloque permanece en `0x9ec` bytes. Los slots conservan IDs y cantidades de 16 bits. El límite de 1023 de la tabla auxiliar sirve para la representación y queda por encima de lo que esta ampliación admite en la bolsa.

ARM9 protege la consulta de bolsillos, los accesos del archivo de datos y los bancos de texto. En ov142, la enumeración del Espacio Libre puede recorrer los IDs nuevos. El máximo de entradas sigue cubierto por 614 slots físicos y 639 registros de pantalla. El conteo de la pantalla consulta los slots de guardado y la tabla `inBag` nativa deja de indexarse fuera de rango. El orden alfabético sitúa cada alias con su donante hasta que exista un índice por nombre español ampliado. En ov036 se permite mostrar el icono y la descripción en tiendas de objetos.

La bolsa de combate consulta el miembro 0 de `a/2/2/8` y usa un byte por ID. El generador v4 completa los IDs hasta 671, con ceros para los huecos y la misma categoría que el donante para cada alias. Los casos con un objeto comprado o curado pasan por el flujo original de bolsa y guardado.

Las familias que requieran otros disparadores conservan sus propios pendientes. Para superar 671 hará falta revisar la representación del Espacio Libre y la versión de guardado. Para incorporar nuevas familias se deben comprobar también los encuentros, los Pokémon de entrenador, los regalos y los scripts que otorguen ese ID.

## Frontera de objetos después del lote de curativos

G5IT v4 mantiene la ventana 639–671 del mapa original del Espacio Libre. Los IDs 639–642 están ocupados. Quedan 29 IDs ampliados disponibles en el formato vigente, frente a 86 identidades pendientes del alcance revisado. Un formato que admita todo el catálogo tiene que decidir la representación persistente de los IDs superiores a 671 en el Espacio Libre, sin extender el mapa dentro de campos vecinos. Las pruebas deben conservar ambos bancos de partidas de 105 y 106, además de verificar bolsa, espacio libre, objetos equipados y semillas.

## Objetos hasta el ID 1023 (Gen5 107, G5IT v5)

El tope de 671 venía solo del mapa de Espacio Libre de `BagSave`: 21 palabras en `0x998`, que llegan al final del bloque de `0x9ec` bytes protegido por checksum. Los huecos de los bolsillos guardan el ID y la cantidad en 16 bits, la tabla G5IT tiene 1024 filas y los bancos de datos, texto e iconos crecen por ID. No hay sitio libre en el bloque para ampliar el mapa sin pisar campos vecinos, y el brief prohíbe reutilizar espacio sin comprobarlo.

G5IT v5 admite alias con donante nativo hasta 1023 sin cambiar el formato del guardado. Los IDs por encima de 671 se guardan en su bolsillo con normalidad, pero no pueden pasar al Bolsillo extra (Espacio Libre). En el runtime:

- `BagFreeSpaceCheck`, el total y la lista del Espacio Libre se quedan en 671 aunque la tabla llegue más lejos.
- El conteo de la pantalla filtra por el bit solo en los IDs que lo tienen.
- El gancho 124 (`ov142+0x2736`, firma `e0 70 0a 20 20 71`) sustituye la cuarta acción del menú, «Bolsillo extra», por ninguna cuando el objeto supera 671. Volver al bolsillo sigue disponible para todos.
- La tabla de bolsillos de combate `a/2/2/8` pasa de 672 a 1024 bytes, un byte por ID.

Un guardado que contenga IDs por encima de 671 necesita la expansión con su tabla para mostrarlos. Sin ella, el juego trata la fila como un objeto sin datos, igual que antes con 639–671. La capacidad 106 sigue abriendo las partidas v4; las v5 piden 107. Quedan 352 IDs libres (672–1023) además de los 29 de la ventana anterior.

## Energía Potenciadora (Gen5 108)

El efecto se activa con un campo de la cabecera G5IT v5 (bytes 14–15), no con un efecto de objeto nuevo: el objeto es un alias de Piedra Eterna y el runtime reconoce su ID. Solo puede haber un objeto con este efecto por expansión. Diferencias conocidas con Gen IX: si un rival entra a la vez con Sequía o una habilidad de campo, su clima o campo se resuelve primero aunque el portador sea más rápido, y el objeto no se consume. El objeto no se puede vender (precio 0) y no está en tiendas.
## Caramelos Exp. (Gen5 109)

Los caramelos son alias de G5IT v5 con tipo 0x42–0x46, el único caso en que una fila por encima de 638 lleva tipo. El mensaje de experiencia es el 27 tras la base de mensajes de la lista del equipo, así que el lote exige que la lista tenga los 27 mensajes de mentas, Cápsula y Parche. Solo se usan desde la bolsa fuera de combate, como el Caramelo Raro. Un caramelo que cruza varios niveles muestra el nivel final y las estadísticas una vez, y pregunta por cada movimiento nuevo en orden de nivel.

## Mochis (Gen5 110)

Los seis mochis de estadística son filas de datos con el bit sin límite (byte 22, 0x02), así que no gastan tipos de G5IT. El Mochi Reinicio usa el tipo 0x47 y el mensaje 28 de la lista del equipo, que exige el 27 de los caramelos: el lote añade los dos si faltan, en orden, para que los índices no cambien.

## Límites confirmados en el relevo de Gen5 111–112

La Gafa Protectora usa el tipo de equipable 0x69 y sube la capacidad a 113. Una tabla que la contenga no se activa con un Gen5 anterior. G5IT sigue en v5. La Gafa ocupa el ID 672, por encima de 671, así que no entra en el Bolsillo extra y no gasta ninguno de sus cinco IDs libres.

El Chaleco Asalto usa el tipo 0x6A (capacidad 114) y el ID 673. Su aviso de combate ocupa el índice 1004 de los bancos estándar 17 y 19, justo después de los textos de los campos (1000–1003). Ese hueco solo existe si el paquete ya trae esos textos.

Las Botas Gruesas usan el tipo 0x6B (capacidad 115) y el ID 674. Sus ganchos viven en ov169, que se carga en la VRAM LCDC; desde `4ee322a` el análisis del recompilador acepta punteros a 0x06800000–0x068A4000 para recompilar esos manejadores.

La Capa Furtiva usa el tipo 0x6C (capacidad 116) y el ID 675. El Amuleto Puro usa el tipo 0x6D (capacidad 117) y el ID 676; su aviso reutiliza el texto 198 del banco SET.

Del 0x6E al 0x73 (capacidades 118–123, IDs 677–682) van la Hierba Copia, el Dado Trucado, el Guante de Boxeo, el Espray Bucal, el Paracontacto y el Servicio Raro. El Guante usa la Cinta Fuerte (266) como donante y sustituye su manejador de potencia. Los demás son alias de la Piedra Eterna.

Del 0x74 al 0x79 (capacidades 124–129, IDs 683–688) van el Seguro Fallo, la Nerviosfera, el Cubresuelos, la Baya Hibis, el Parasol Multiuso y el Escudo Habilidad. La Baya Hibis usa la Baya Caoca (184) como donante y el runtime cambia el tipo que comprueba. Los demás son alias de la Piedra Eterna. Los ganchos del overlay 167 llegan al 155; una caché anterior a este runtime no los tiene.

Los evolutivos 689–705 no tienen tipo G5IT: son alias de la Piedra Fuego o del Mejora. Su evolución está en la tabla `a/0/1/9`, con el ID del objeto como parámetro de 16 bits, y la comprueba `CheckEvolveSpecies` nativa. Cada especie tiene siete entradas; Eevee las tiene ocupadas y no admite la Piedra Hielo.

La Chapa Dorada (706) usa el tipo 0x48 de G5IT v5 (capacidad 130) y el mensaje 29 de la lista del equipo. Es un alias de Más PS, así que va al Botiquín. Los tipos de uso en el equipo quedan en 0x42–0x48; el 0x49 es el siguiente libre.

Los fósiles 707–712 no tienen tipo G5IT. Su restauración es un parche del guion 1253 de `a/0/5/6`, que solo se aplica sobre el guion original: un segundo lote de fósiles tendría que partir del guion ya parcheado. Las parejas de Galar se guardan como 0xFF00 + n en la variable de recogida del original, así que caben 256.

La Ente Ball (713) se guarda como Poké Ball: el juego no tiene número de ball ni gráficos para ella. Una ball propia necesitaría ganchos en `PML_ItemMonsBallConvID` y en los archivos de ball del combate, el resumen y la caja.

Las capacidades físicas del guardado son 310 objetos, 83 claves, 109 MT/MO, 48 medicinas y 64 bayas distintas. El límite por entrada es 999 unidades, salvo las MT/MO con una unidad. El Bolsillo extra selecciona entradas de esos bolsillos y su mapa de 21 palabras solo representa IDs hasta 671. Se conservaron `BagSave` y los dos bancos. El caso real de 48 medicinas reutiliza la evidencia de Gen5 107. El resto de capacidades se contrastó con `include/save/bag.h` y el lector de QA.

La Pokédex ampliada sigue pendiente. En `include/system/savedata/pokedex_savedata.h`, el bloque 0x36 ocupa 0x4DC bytes. Registra capturas en 84 bytes y vistos y mostrados en cuatro listas del mismo tamaño diferenciadas por sexo y shiny. Las formas usan listas de 11 bytes, con índices de la tabla nativa. El puntero de selección guarda 10 bits y la lista de interfaz declara 649 filas. Las 1025 especies requieren al menos 129 bytes por lista y 11 bits para expresar el último nacional. Antes de cambiar el tamaño del bloque, el primer piloto debe registrar originales, Pecharunt y una mega con identidades distintas, recargar los dos bancos y comprobar que el guardado anterior sigue abriendo. [Auditoría previa](LIMITES_EXPANSION.md#décima-ronda-número-de-pokédex-26112026)

## Captura y registro ampliado (Gen5 132)

La causa del cierre era la lectura fuera del archivo `a/1/6/5`. En `PokedexInfo_LoadFootprint`, ov296 `+0x1d28`, el último miembro nativo es 654 para la especie 649. El runtime usa el miembro 5 como marcador visual para las especies modernas. En `PokedexInfo_PrintEntry`, mismo overlay, el bucle de formas de texto nativas se evita para las especies modernas y `WordSetNumber` recibe el nacional correcto y cuatro cifras cuando corresponde.

Los cuatro ganchos ARM9 para visto, capturado y sus escrituras amplían el registro. `G5D1` usa el hueco físico `0x7ec00–0x7efff`, después de las claves de Unova Link y antes de Dream Radar. Dos registros de 512 bytes, uno por banco, guardan la imagen exacta de su cierre nativo, dos mapas de 1.960 bits y su CRC. En las ROM españolas preparadas la fila personal más alta es 1422. Los mapas agregan género y shiny. Las filas de forma se interpretan con la tabla personal de la propia partida. Una migración que reordene esas filas necesitará traducir las identidades. El bloque nativo `0x36` y el tamaño de 524.288 bytes se conservan. Los guardados antiguos sin G5D1 empiezan con los mapas ampliados vacíos. El historial guardado por el juego original permanece en su bloque nativo.

La lista nacional, la búsqueda por nombre y forma y la ficha desde ese listado quedan pendientes. `PokedexListWork::names[649]` está delante de los actores y demás recursos en la misma estructura, y `PokedexSearchEngine_LoadList` y `LoadOrder` reservan 0x512 bytes. La búsqueda usa tablas de formas, iniciales y siluetas de `a/0/9/7`. Se deben actualizar juntos los tamaños y tablas antes de añadir especies a la navegación. [Pruebas](TESTS.md#captura-y-registro-ampliado-gen5-132)

## Ficha de captura por forma (Gen5 135)

Al abrir `PokedexInfo_Create`, el motor lee el total de formas de la fila personal que acaba de cargar. La fila ampliada de Lycanroc Nocturno no tiene subformas propias y la comprobación devolvía la ficha a la forma base. El gancho de ov296 `+0x1ec` valida la relación original entre especie y forma antes de mantener la variante en la ficha. Las medidas usan la fila personal resuelta en `+0xe2a` y `+0xe5a`.

Los bancos españoles de altura y peso son 451 y 471 en `a/0/0/2`. La lectura de un texto puede reservar su cadena antes de comprobar el índice. El gancho `+0xc36` verifica el recuento en la cabecera del banco y usa la entrada de reserva del juego cuando falta la fila. Así se conservan los paquetes anteriores y los casos sin datos. Gen5 136 recupera 60 de las 77 filas desde los bancos originales y las 17 variantes de Silvally de las tablas de Espada y Escudo. [Pruebas](TESTS.md#medidas-de-silvally-por-tipo) Las filas personales, el guardado y las medidas que usa el combate conservan su formato y su contenido. [Pruebas](TESTS.md#medidas-de-la-ficha-de-captura-gen5-135)

## Tablas Thumb con comprobación de signo en combate

`BattleHandler_Execute` de ov167 usa `cmp #0x34; bgt` para el límite superior y `cmp #0; bge` para saltar al índice de la tabla. El analizador escogía el límite más cercano y traducía solo el primer caso. Al entrar en el caso SWITCH 41, el intérprete continuaba después del retorno del marco original. Las trazas del prototipo de Mochila Escape muestran dos retornos con SP desplazado, seguidos de la instrucción indefinida. El salto está en `0x021b0b7c` en Negro 2 y `0x021b0b9c` en Blanco 2.

El runtime `d169e8e` reconoce el patrón firmado cuando el salto del límite superior cae al final de la tabla y los dos controles usan el registro que se duplica como índice. Se decodifican las 53 entradas y sus 23 destinos distintos en ambas ediciones. El mismo patrón aparece en los overlays 012, 182 y 211. Los cambios de datos y la capacidad del port conservan Gen5 135. [Relevo](HANDOFF.md)

## Capacidad de la lista nacional y sus filtros

La referencia de Gen V permite acotar los cambios sobre la lista. Las rutas nacionales de PokedexSearchEngine_LoadList y PokedexSearchEngine_LoadOrder reservan 0x512 bytes para 649 entradas de 16 bits. PokedexListMain_InitList reserva 649 filas de FrameList y escribe un nombre por fila en PokedexListWork. Los demás campos de ese contexto van detrás de names en memoria. Ampliar el recuento exige ampliar también FrameList y separar el almacenamiento de los nombres del contexto nativo o resolver los nombres al dibujar. PokedexListMain_ExitList y PokedexListMain_ListPrint consumen ese mismo almacenamiento.

El buscador también empaqueta la especie en 10 bits y la forma en seis. El ID interno 1131 de Pecharunt se reduciría a 107 bajo la máscara 0x3ff. Los catálogos de orden, iniciales y siluetas y la lectura de vistos y capturados son dependencias distintas. Antes de activar la lista ampliada hay que validar sus consumidores tanto en el modo nacional como en el regional. La captura y el registro persistente G5D1 ya funcionan por filas personales y tienen su propia validación.

Las ubicaciones en la referencia están en src/app/pokedex/pokedex_search_engine.c, src/app/pokedex/pokedex_list_main.c e include/app/pokedex/pokedex_list_main.h. Se contrastó la recompilación de ambos overlays españoles. En ov299, las instrucciones que cargan 649 para la lista y la limpieza están en 0x021a030c y 0x021a04b6 (Negro 2) y 0x021a032c y 0x021a04d6 (Blanco 2). En ov302, las dos reservas de 0x512 se cargan desde 0x021ae1de y 0x021ae2ae (Negro 2) y 0x021ae1fe y 0x021ae2ce (Blanco 2). La instrucción que lee 0x3ff para extraer la especie está en 0x021ae13e y 0x021ae15e, respectivamente.

El runtime `b09b499` amplía la reserva de la lista directa de ov302 y mantiene el salto de IDs internos 649 → 756. En ov299, FrameList y la liberación de nombres usan el nuevo límite y las referencias de nombres se trasladan detrás de los 0xc70 bytes del contexto original. Los contadores suman las bases del registro G5D1. Al abrir la ficha, `PokeDex_SetLastSpecies` y `PokeDex_GetLastSpecies` conservan la parte alta del identificador en el bit 22 del campo nativo que tenía diez bits para la especie. Los dos bancos conservan su estructura y su CRC. Se verificó el ID 1131 al seleccionar y recargar Pecharunt en ambos juegos. [Pruebas](TESTS.md#lista-nacional-y-ficha-hasta-el-1025)

El runtime `0731020` amplía `PokedexSearchEngine_LoadOrder` solo en el modo nacional de orden numérico y sin inicial ni silueta seleccionadas. La tabla numérica usa IDs completos y el filtro solicita la forma mostrada mediante el registro. Procesa 16 filas por llamada para terminar dentro de los 121 fotogramas de espera de ov300. La ruta original de órdenes y filtros con tablas empaquetadas sigue disponible. Ampliar estos otros criterios requiere sus bancos de datos y un formato de fila que represente las formas modernas sin truncar la especie. [Pruebas](TESTS.md#búsqueda-nacional-por-número)

## Datos con varias etapas y Sustituto

MoveData reserva tres posiciones para los identificadores de característica y tres para sus etapas. El motor las recorre de forma nativa y aplica por separado los límites y eventos de cambios. Las filas con datos extraídos de efectos calculados por Showdown deben incluir una asociación expresa. Última Palabra cabe en dos posiciones. Estruendo Escama y Bastión Final ya tienen una ruta de ejecución propia para cinco subidas.

En los overlays españoles 167, el retorno de ApplyMoveStatChanges en +0xd152 conserva el resultado y la identidad del atacante. La repetición de la comprobación de Sustituto en StatChangeCore está en +0xd250. Desde las dos llamadas de ApplyMoveStatChanges se consulta la bandera nativa que permite atravesarlo. La retirada se prepara al terminar MoveExecuteEnd en +0x94ca y usa el mismo trabajo SWITCH que Ida y Vuelta. [Pruebas](TESTS.md#última-palabra-y-mochila-escape-en-gen5-136)

## Alcremie y los siete Confites

Las bases españolas de Gen5 138 contienen 1.423 filas personales. Milcery 974 y Alcremie 975 conservan una fila cada uno. Sus campos de inicio y número de formas están en cero. El inventario canónico de Boundless integrado identifica únicamente `alcremie`. El sistema oficial combina nueve cremas y siete Confites, con la forma fijada al evolucionar. [Datos de Alcremie](https://bulbapedia.bulbagarden.net/wiki/Alcremie) · [Confites](https://bulbapedia.bulbagarden.net/wiki/Sweet)

El campo de forma guardado ocupa cinco bits. Para mantener 63 identidades con datos propios, hacen falta 62 filas adicionales y un sexto bit recuperable en los Pokémon que lo usen. Un candidato para investigar es un bit libre de la palabra ampliada del bloque B. `ABILITY_HIGH_MASK` usa 0xff00 y el campo de Menta ocupa la máscara 0xff. Antes de reservar un bit hay que acotar la Menta a los valores que admite, comprobar otros lectores de esa palabra y conservar la semántica de su etiqueta. Probar primero ida y vuelta de las formas 31, 32 y 62 en equipo, caja, captura, evolución y recarga. Verificar los dos bancos y un Pokémon con Menta y habilidad superior a 255. Queda localizar recursos de variantes y acordar un disparador equivalente de evolución dentro del port.

### Sexto bit de Alcremie en Gen5 139

El bloque B del Pokémon reserva cinco bits para la forma. Alcremie (interno 975, nacional 869) conserva esos cinco bits y guarda el sexto en `0x80` del byte inferior de la palabra etiquetada `0x4735`. El resto del byte sigue almacenando la menta y el siguiente la parte alta de la habilidad. El bloque sigue cubierto por su checksum. El setter rechaza la forma 63 y conserva palabras de terceros. Los Pokémon ya guardados siguen leyendo sus cinco bits originales. La Pokédex G5D1 registra el número de fila personal de la forma y tiene espacio para las 62 filas nuevas sin cambiar el formato.

En la tabla de hierba, la forma 30 se capturó en las dos ediciones. El valor empaquetado 31 activa una selección de variante. Negro 2 mostró la forma 38 y capturó la 6 en ese escenario. Blanco 2 capturó la 21. Queda comprobar la captura de una variante superior a 31 en este recorrido. [Pruebas](TESTS.md#confites-y-alcremie-gen5-139)

El gráfico que usa el PC se almacena en cuatro bloques OBJ, de 64×64, 32×64, 64×32 y 32×32. El orden anterior de filas de 96 píxeles descomponía la silueta en franjas al usar G5SP. El generador escribe cada bloque por separado. Los parches anteriores conservan sus bytes.


### Inicial en orden numérico nacional

El banco 1 de `a/0/9/7` solo tiene 650 bytes. El runtime `676e4c1` toma las iniciales modernas del banco 90 de `a/0/0/2` ya presente en los G5RP. La lectura en ov302 usa los IDs internos completos y conserva las comparaciones de visto, tipo y color y la forma mostrada. La búsqueda por inicial está verificada con paquetes 138 y 139 y no requiere migración ni regeneración. Quedan la silueta, los órdenes alternativos y la selección de variantes. [Pruebas](TESTS.md#búsqueda-nacional-por-inicial)


### Forma base de Alcremie en el combatiente

La forma activa tiene un byte en `BattleMon + 0x141`, mientras que `BattleMonCore::baseForm` comparte el byte 0x1b con `transformed`, ILUSIÓN y el flag de entrada. Al copiar al equipo, retirar al Pokémon o debilitarlo, ov167 recuperaba los cinco bits truncados. `fd0752f` conserva el sexto bit en el relleno de `BattleMonCore` en 0xeb, incluido en la copia del núcleo de Transformación, y lo usa junto a esos cinco bits al consultar el Ataque base o restaurar la forma. Direcciones relativas en las dos ROM españolas. Almacenamiento inicial 0x20d48, consulta de Ataque base 0x20d7c, debilitamiento 0x22410, cambio 0x2249e y escritura del equipo 0x22b12. Estas posiciones pertenecen a la memoria de combate. El formato persistente sigue siendo el seis bits de Gen5 139. [Pruebas](TESTS.md#captura-y-retorno-de-las-formas-altas-de-alcremie)


### Órdenes ampliados por peso y altura

En ov302, los cuatro órdenes usan originalmente miembros 6 a 9 de `a/0/9/7`, con un campo de especie de 10 bits. El runtime `e1d229e` reutiliza la lista nacional de IDs completos, mantiene el requisito original de captura y ordena los resultados válidos. Para las formas ampliadas toma la misma fila de altura y peso que la ficha en los bancos 451 y 471 de `a/0/0/2`. Se comprobó que las tablas personales antiguas todavía guardan valores donantes en varias formas, por lo que leer solo el peso o altura del dato personal moderno puede devolver otro orden. Para las formas originales sigue leyendo la medida del registro personal nativo. Los valores desconocidos quedan al final y los empates se resuelven por número nacional. Los guardados y el formato G5RP conservan su compatibilidad.

Boundless v1.0.4 contiene 1.109 bytes en el miembro 2 de `a/0/9/7`, frente a 733 en la ROM original. Las 376 especies base modernas tienen un ID de Boundless unívoco en `qa-boundless/mapeo-especies.jsonl` y una categoría de silueta en dicho banco. Veinte filas usan la categoría 0, que debe contrastarse por identidad y nunca confundirse con un dato ausente. El miembro 0 permite seguir la cadena de formas, con 1.271 entradas. Como la cadena y las siluetas tienen tamaños distintos, hay que comprobar por separado las formas con `mapeo-formas.jsonl` y evitar inferir una silueta por el número interno.
## Categorías de silueta de especies modernas

El filtro de ov302 usa las clases de las 376 especies modernas por número nacional. El orden de categorías en PokéAPI difiere del orden de la ROM. Se convirtió cada categoría al índice nativo contrastando el miembro 2 de `a/0/9/7` en las dos ediciones españolas. Las 649 especies originales conservan sus propios valores, incluidas las ocho diferencias con el catálogo externo. Boundless coincide con la categoría convertida en 43 de 376 casos, por lo que su tabla de clasificación quedó descartada. Las formas modernas usan la categoría base salvo Lycanroc Nocturno, cuya silueta bípeda es explícita. Queda por contrastar individualmente toda forma adicional con un cambio de silueta. [Datos de PokéAPI fijados](https://github.com/PokeAPI/pokeapi/blob/5787c890a4d0650e4c624bf1d17e5e7286b4500c/data/v2/csv/pokemon_species.csv) · [Clasificación de formas](https://bulbapedia.bulbagarden.net/wiki/Body_shape)

## Registro de la forma base ampliada

El diario G5D1 conserva una fila agregada por especie moderna. Las filas 1 a 376 de sus dos bitsets recogen el visto y capturado de cada forma base moderna, por separado del registro nativo. Se auditaron las tablas personales de las dos ROM españolas originales y de ambos paquetes `confites-r2`. La primera fila real de variante es 685, fuera de ese tramo. La lectura de datos anteriores conserva toda observación inequívoca. Si el agregado histórico puede explicarse por una variante, el avistamiento de la forma base se mantiene como desconocido hasta encontrarla. G5D1 todavía carece de observación de sexo o variocolor por forma moderna y la elección del sprite mostrado vive durante la sesión. [Pruebas](TESTS.md#forma-base-con-variantes-registradas)

### Registros de color y capacidad de «Forma»

G5C1 guarda los avistamientos y capturas de cada color en `0x7f200–0x7fbff`, en dos ranuras de `0x500` bytes vinculadas a los mismos cierres de banco que G5D1. Dream Radar accede a `0x7f000–0x7f097`. El tamaño del guardado y el agregado G5D1 se conservan. Se conserva cualquier ranura ocupada por datos ajenos. El color de encuentros anteriores que solo dejaron un agregado se desconoce.

Ov298 amplía las dos tablas de la ficha a 128 entradas fuera de la estructura original. Su capacidad cubre las 126 combinaciones de forma y color de Alcremie. La visualización de variocolor de una megaforma añadida de una especie original se consulta por fila. El port conserva por separado los avistamientos nativos de la forma base cuando detecta la primera variante añadida. El registro independiente por sexo en especies modernas sigue pendiente. [Pruebas](TESTS.md#registro-variocolor-moderno)

## Distribución de la expansión (Beta 2 Hotfix 1)

- `a/0/1/1` tiene 577 archivos. La paleta de los movimientos Hada es la 572 (RLCN). Del 573 al 576 hay pantallas RCSN añadidas después. El manifiesto apuntaba al último archivo (576), y de ahí venía el recuadro negro. Ahora se busca la paleta por su contenido (`fairy_tile_palette_file`): es igual a la de Psíquico (469) salvo el degradado.
- Los números de objeto 437, 442, 453, 458, 465, 471 y 504 son objetos de la historia. Las megapiedras van en 466 y 492–497. Un paquete que los use para otra cosa se rechaza.
- **Lo que se puede distribuir.** Más del 95 % de los datos propios de un `expansion.g5rp` son gráficos de combate nuevos (`a/0/0/4`, que pasa de 8,3 a 32,6 MB). La receta G5RD evita los datos del cartucho, pero no evita esos gráficos, que son de terceros. [Detalle](INSTALACION_AUTOMATICA_EXPANSION.md#licencias-qué-se-distribuye-y-qué-no)
- **Robasombra.** Gen V no tiene la bandera «atraviesa Sustituto», así que el robo se hace aunque el objetivo tenga sustituto.
