# Compilación local

## BUG-06 · beta.3.5

Enlazar Gen5 `f76dcd3bfc5a7dd83e2700fa5b0e7ccbe425b8a0` siguiendo [Erronka Ports](#erronka-ports), con `GEN5_COMMIT=f76dcd3bfc` al construir desde un worktree y `'-DWL_VERSION_SUFFIX=beta.3.5'` en CMake. El runtime conserva capacidad 140. La instalación requiere **Actualizar port** para regenerar el C de ov287. El [informe de QA](QA_HOTFIX_MEGA_ABILITY.md) documenta la candidata y los checks de compatibilidad.

## Hotfix PWT Fayenza · beta.3.4

Preparar Gen5 en `39ba835657babbeff2e03a34547ac59b742ca46e` y enlazar su biblioteca siguiendo [Erronka Ports](#erronka-ports). Fijar `GEN5_COMMIT` a los diez primeros caracteres del commit si se compila desde un worktree. Configurar el launcher con `'-DWL_VERSION_SUFFIX=beta.3.4'` y `-DWL_UPDATER_TESTING=OFF`. El comando `erronka-ports.exe --runtime gen5 version --json` debe anunciar `0.1.0+39ba835657` y capacidad 140.

Usar **Actualizar port** tras instalar el launcher. La corrección reside en el runtime. Se conservan las recetas, recursos y archivos de las Randomlockes existentes. Para repetir la comprobación, usar una copia independiente de la caché con la estructura `<directorio>/<edición>/<CRC32>` y ejecutar `gen5 update <caché> --cc=<gcc> --json`. Los checks y el paquete local están descritos en el [informe del hotfix](QA_HOTFIX_PWT_FAYENZA.md).

Desde la raíz del worktree, el entorno existente activa MinGW 15.2, CMake 4.4.3, Ninja y zlib. El override de SDL3 apunta a una copia local del mismo tag fijado por el launcher.

```powershell
. .\tools\entorno-mods.ps1
$sdl = 'C:/Users/herna/Documents/GitHub/mp9-recomp/build/launcher/_deps/sdl3-src'
$fonts = 'C:/Users/herna/Documents/GitHub/wii-launcher/build-beta7/fuentes-origen'
cmake -S . -B build-pokemon -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_POKEMON_DEV=OFF "-DFETCHCONTENT_SOURCE_DIR_SDL3=$sdl" "-DWL_INTER_DIR=$fonts"
cmake --build build-pokemon --parallel 5
ctest --test-dir build-pokemon --output-on-failure
```

El ejecutable es `build-pokemon/wii-launcher.exe`. Abre Pokémon desde la barra lateral o con `--pokemon`. Sin checkout local de SDL3, omitir su override para usar la versión y el hash de CMake. Inter es opcional para compilar. El build compila el launcher y sus pruebas.

## Demostración y QA

```powershell
cmake -S . -B build-pokemon-dev -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_POKEMON_DEV=ON "-DFETCHCONTENT_SOURCE_DIR_SDL3=$sdl" "-DWL_INTER_DIR=$fonts"
cmake --build build-pokemon-dev --parallel 5
ctest --test-dir build-pokemon-dev --output-on-failure
.\tools\prueba-pokemon-ui.ps1
```

Ejecutar las dos suites CTest por separado. Las pruebas existentes de salas y mods comparten puertos y directorios temporales. Los PNG y BMP de smoke se guardan en una carpeta propia en `build-pokemon/qa/`, con datos locales y roaming aislados por proceso. El caso de ventana mínima usa `WL_POKEMON_QA_MIN_WINDOW` en la compilación de QA.

Para un recorrido interactivo, crear directorios de prueba y definir `WL_LOCALAPPDATA` y `WL_APPDATA` antes de abrir `build-pokemon-dev/wii-launcher.exe --pokemon-preview home`. Los accesos `library`, `edition`, `ds`, `new`, `saves`, `conflict`, `random`, `random-advanced`, `dual`, `dual-rules`, `dual-session`, `pvp` y `profile` abren vistas concretas. El proceso de prueba desactiva la consulta automática de actualizaciones y los escenarios se reinician al cerrarlo.

## Port Gen5 Recomp (Claude)

Upstream en `..\gen5-recomp` (`git clone https://github.com/danicenador/gen5-recomp.git`, `git checkout a0ede91dc62dd8c6d94fab81938e0214306e3d6f`). Toolchain: Rust 1.100.0 GNU en `%LOCALAPPDATA%\Gen5Toolchain` y MinGW 15.2 del toolchain de MP9.

```powershell
. .\tools\entorno-gen5.ps1
cd $env:GEN5_SRC
cargo build --release --locked                 # A01: 231 s en frío en i5-1334U, 16 GB
cargo test --release --locked -- --test-threads=1
cd -
cmake --build build-pokemon --parallel 6
ctest --test-dir build-pokemon --output-on-failure   # incluye wl_pokemon_gen5_tests con fake_gen5
.\build-pokemon\wii-launcher.exe --pokemon            # usa WL_GEN5_EXE / WL_GEN5_CC del entorno
```

Para probar sin tocar datos reales, definir antes `WL_LOCALAPPDATA` y `WL_APPDATA` a carpetas temporales. Las instalaciones (~1,2 GB cada una según upstream) y guardados quedan ahí. Instalar desde la CLI directamente: `gen5 install <rom> --data-dir=<dir> --cc=<gcc> --json`.

Rollback: el launcher solo lee `gen5.exe`; borrar `<cache>\<edición>.install` hace que vuelva a pedir la ROM sin tocar el guardado.

## Randomizador

`cargo build --release --locked` en la rama `claude-markel/parche-rom` de gen5-recomp (aplica `GEN5_ROM_PATCH`). En el launcher, `wl_pokemon_rand` (biblioteca), `wl_pokemon_rand_tool` (herramienta local, sale como `wl_pokemon_rand.exe`) y `wl_pokemon_rand_tests` (ctest). Los parches y manifests generados quedan en `%APPDATA%\WiiLauncher\pokemon\saves\<edición>\<partida>\random\` o en `qa\random\` y nunca se versionan.

### Reproducción del relevo

```powershell
. .\tools\entorno-gen5.ps1
$qa = Join-Path $PWD 'build-pokemon/qa-randomizer-relevo'
cmake -S . -B build-pokemon "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$qa/bin"
cmake --build build-pokemon --parallel 3
ctest --test-dir build-pokemon --output-on-failure
```

El ejecutable anterior sigue utilizable porque la salida nueva está en `$qa/bin`. El fork del runtime ya tiene binario verificado. Si faltan sus instalaciones, gen5 puede reconstruir las dos bases aisladas una vez con `install`, reutilizadas por todas las seeds. Los logs JSONL y replays, parches y estados de prueba están en `$qa`. Para detectar las instalaciones en la UI aislada, los dos índices `.install` bajo `WL_LOCALAPPDATA/WiiLauncher/pokemon/cache` contienen exactamente la ruta de la instalación, sin BOM ni salto al final. No se relocaliza una instalación existente del usuario.

### Build incremental y datos del selector

El cambio de texto del selector se prueba con las bases de instalación existentes y gen5 `0.1.0+7b6e94e268`. El parche Clásico final pesa 1 266 496 bytes en las dos ediciones. El selector añade el banco localizado sin mover el archivo completo. La compilación incremental solo afecta al launcher y a su CLI de diagnóstico. Para volver a ejecutar el recorrido use `tools/pokemon-smoke.ps1 -State <checkpoint> -Inputs <replay> -Touches <gestos>` con `GEN5_ROM_PATCH` apuntando al G5RP de esa edición. Las rutas y comandos exactos están en HANDOFF.

La versión `wl-rand-gen5-4` añade cinco archivos de equipos fijos a la cobertura anterior. Reutiliza las instalaciones españolas y el mismo ejecutable gen5. El build incremental y el lote de doce tiradas están registrados en TESTS. Para reproducir la tirada de QA use la orden `generate` de la CLI con preset `classic` y seed `prueba-1` para la edición correcta.

La versión del motor verificada más reciente es `wl-rand-gen5-5`. Para comprobar el guardado, el smoke añade `save_changed` al informe comparando el SHA al iniciar y terminar. `save_written` se conserva como indicador de existencia de archivo. Una prueba de escritura debe corroborar la captura del diálogo, el cambio de SHA y una recarga real. Los dos checkpoints posteriores al combate están identificados en HANDOFF.

## Animaciones locales de Boundless

Compilar Gen5 con `cargo build --release --locked` y comprobar `gen5 version --json` con `expansion` 103 o superior. Ejecutar «Actualizar port» en cada instalación para que su biblioteca recompilada incorpore el gancho gráfico. En la CLI, el equivalente es `gen5 update <instalación> --cc=<gcc> --json`.

Compilar el objetivo `wl_pokemon_rand_tool` del launcher. Desde la raíz del launcher, ejecutar una vez por edición:

```powershell
.\tools\pokemon-animar-expansion.ps1 -Rom <copia-española.nds> -Expansion <base.g5rp> `
  -BoundlessRom <copia-de-Boundless-v1.0.4.nds> -Output <salida-nueva.g5rp>
```

El script usa Python 3.11 o superior y los CSV fijados de la preparación habitual de la expansión. La ROM de Boundless debe ser la copia local cuyo SHA-256 está en [el inventario](INVENTARIO_BOUNDLESS.md). Para activarlo en el launcher, usar el parche y sus auxiliares con el nombre `expansion.g5rp` en `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\<edición>`. Para QA, las dos salidas completas están bajo `build-pokemon/qa-boundless/expansiones-verificadas`.

El mismo script prepara las formas verificables de la base indicada. Genera `personal-destino.jsonl` y `cobertura-formas-destino.jsonl` bajo `<salida>.boundless-local`. Los paquetes con las 99 formas están en `build-pokemon/qa-boundless/formas-verificadas`. Usar una base preparada de la edición correspondiente, anterior a la generación de una seed.

Las seeds que se generen sobre la base animada heredan sus gráficos. Para ensayar los gráficos sobre una seed anterior, crear otra copia del parche y su manifiesto mediante el flujo de generación de la misma semilla y configuración con la base animada. Conservar el perfil de partida y sus auxiliares.

### Preparación de un solo paso (30/11/2026)

`tools/pokemon-preparar-expansion.ps1 -Rom <ROM española> -Edition <edición> -BoundlessRom <copia v1.0.4>` hace todo de una vez:

1. Comprueba el SHA-256 de Boundless y rechaza cualquier otra versión.
2. Genera la base en una carpeta temporal.
3. La anima con `pokemon-animar-expansion.ps1 -IncluirGritos`.
4. Copia el parche y sus auxiliares (`.habilidades`, `.objetos`, `.paletas`) a la caché que lee el launcher: `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\<edición>`.

El parche anterior solo se sustituye si todo el proceso sale bien. `-OutDir` cambia la carpeta de salida para QA. Sin `-BoundlessRom`, el comportamiento es el de siempre. Comprobado con Blanco 2 en `build-pokemon/qa-boundless/preparacion-launcher`: 376 especies, 209 formas, 1 170 secuencias y 377 gritos.

Desde el 01/12 no hace falta Python. `pokemon/random/data/boundless-v104-identidades.jsonl` es un manifiesto fijo con 585 identidades. Por cada una guarda el bloque, los 20 hashes y el grito, sin gráficos ni sonido; se regenera con `tools/pokemon-manifiesto-boundless.py` a partir de la salida del mapeo. `wl_pokemon_rand boundless-sprite-overlay ... --gritos --formas <base>.txt` toma el número de forma de destino de las líneas «forma» que escribe `expand`. El parche resultante es idéntico byte a byte al del pipeline en Python, comprobado en Negro 2. En el launcher, la pestaña «Instalación» de cada edición con la expansión preparada muestra la tarjeta «Animaciones de Boundless» (`app/pokemon_boundless.cpp`):
1. El jugador elige su copia de la ROM.
2. En segundo plano, con barra de progreso, el launcher guarda la base sin animar como `expansion-base.g5rp` (con su `.txt`) la primera vez.
3. Aplica las pistas y los gritos con el manifiesto incrustado en el ejecutable.
4. Sustituye `expansion.g5rp` solo si todo sale bien. Las Randomlockes existentes conservan su propio parche.

La ROM se valida por su código `IMWE`, su tamaño y la huella de los 20 miembros de cada bloque del manifiesto, así que no hace falta leer 512 MB para calcular el SHA-256. Si la base es anterior a las líneas «forma», pide volver a preparar la expansión. El script de preparación también deja `expansion-base.g5rp` y la borra al preparar sin Boundless.

El usuario probó la tarjeta del launcher en su instalación el 01/12/2026 y creó una Randomlocke. El relevo posterior amplía ese recorrido para importar los iconos de objetos y requiere repetir la prueba con Gen5 105.

### Banco local de gritos

Añadir `-IncluirGritos` al comando anterior para empaquetar los gritos con los gráficos. Esta opción requiere Gen5 capacidad 104 y «Actualizar port» en cada edición para recompilar los puntos de entrada de audio. El parche incluye el banco sonoro en Pokegra. Los archivos auxiliares de habilidades, objetos y paletas son los de la base elegida. Las dos bases probadas están en `build-pokemon/qa-boundless/audio-verificado`.

El lanzador reutiliza el parche al crear una Randomlocke con la expansión. Los manifiestos nuevos registran capacidad mínima 103 para gráficos y 104 cuando incluyen el banco de gritos. Al abrir una partida, el launcher comprueba la capacidad y el SHA-256 del parche y de las tablas registradas de paletas, habilidades y objetos. La semilla Clásico `boundless-104` conserva íntegro el banco de gritos en ambas ediciones. La generación local sigue realizándose con el script. Usar la carpeta y el nombre de parche indicados en la sección anterior para que el lanzador encuentre una base preparada. Para auditar el sonido en un replay, definir `GEN5_TRACE_CRY=1` y `GEN5_AUDIO_WAV=<salida.wav>`.

## Runtime con capacidad romPatch

`gen5-recomp` rama `claude-markel/parche-rom` en `8f69258`: `cargo build --release --locked`; `gen5 version --json` debe mostrar `"romPatch":2` (1 = parche de datos; 2 = además la frontera NTR/TWL de la cabecera, necesaria si un archivo se mueve tras la región DSi). El launcher acepta `romPatch >= 1`. Tras recompilar gen5, cada instalación necesita `gen5 update` (unos 20 s cada una) o «Actualizar port» en el launcher.

Para reproducir QA de los movimientos ampliados, compilar gen5 `accd17d` y comprobar `"expansion":10`. Ejecutar `gen5 update <caché> --cc=<gcc> --json` con las dos cachés bajo `build-pokemon/qa-randomizer-relevo/cache`. Se reutiliza la ROM importada y el C generado cambia en el overlay 168. Regenerar con `expand <rom> <fuentes> <csv> <sprites> <salida.g5rp>`. Con `WL_BASE_PATCH` apuntando a esa salida y `WL_RAND_EXPANSION=1`, ejecutar `generate <rom> <edición> relevo-sprites chaos <semilla.g5rp>`. Los replays registrados en [TESTS](TESTS.md) usan el parche de semilla, su límite de especie y su valor de Hada, más las tablas `.paletas`, `.habilidades` y `.objetos` de la base.

### Habilidades de 16 bits y formas independientes

- `. .\tools\entorno-gen5.ps1`, luego `cmake --build build-pokemon` y `ctest --test-dir build-pokemon --output-on-failure`. Rust en `gen5-recomp` con `cargo build --release --locked` y `cargo test --release --locked -- --test-threads=1`.
- Actualizar las dos instalaciones de QA con `gen5 update <cache> --cc=<gcc> --json`. Se necesita el código regenerado de los overlays de combate 167 y PC 255.
- La orden `wl_pokemon_rand expand` vuelve a crear la base y sus tres archivos de tabla. Una base nueva con G5AB v2 requiere Gen5 capacidad 12. Para generar por CLI usar `WL_BASE_PATCH` y `WL_RAND_EXPANSION=1`. El launcher pasa a cada partida la tabla que utilizó el generador.
- El verificador de guardado acepta `--especie 422 --forma 1 --habilidad 263 --plaza 2` para el equipo. Añadir `--caja 1 --plaza 1` para inspeccionar una caja. Ambos modos leen una copia y requieren checksums válidos de los dos bancos.

### Pasivas y prioridad de habilidades modernas

Compilar Gen5 `6f760bb` con `cargo build --release --locked` y comprobar `"expansion":22` en `gen5 version --json`. Usar «Actualizar port» en cada edición o `gen5 update <caché> --cc=<gcc> --json` para reconstruir los ganchos del overlay 167. Las bases G5AB v2 y los perfiles Randomlocke existentes conservan su formato y son compatibles.

### Perfil reproducible de un tramo de combate

Ejecutar `gen5 boot <instalación> <fotograma-final>` con los parámetros de replay y parche descritos en [TESTS](TESTS.md#rendimiento-de-seis-sprites-en-triples). Definir `GEN5_PROFILE=<frames.csv>` y `GEN5_PROFILE_FROM=40400` para renderizar y medir todos los fotogramas desde ese punto. Definir `GEN5_BOOT_SECONDS=300` para que el replay llegue al combate. Confirmar en el informe el fotograma final y medir RAM y CPU del proceso que ejecuta el juego.

### Iconos de objetos de Boundless · Gen5 105

Compilar el launcher y Gen5 desde los commits de relevo. El runtime debe indicar capacidad 105. En el launcher, actualizar cada port y volver a seleccionar la ROM local de Boundless v1.0.4 en la tarjeta de Instalación. La opción `-BoundlessRom` de `pokemon-preparar-expansion.ps1` aplica el mismo lote con `--iconos` y el manifiesto fijo del repositorio. `-OutDir` permite generar las dos expansiones en un directorio aislado.

La expansión contiene `G5IO` al final del NARC `a/0/2/5`. Las Randomlockes nuevas heredan el banco de iconos y declaran `minimumExpansion: 105`. Cada perfil existente conserva el parche y los auxiliares que tenía al crearse. La base, sus efectos, el guardado y la agenda de tiendas conservan sus formatos.

La tarjeta del launcher prepara los cuatro archivos de la edición en un directorio identificado por sus huellas. Activa el directorio con una única sustitución de `boundless.activa`. Cuando falta una referencia válida o algún archivo de la generación, se usa el paquete anterior de la edición. Al generar una Randomlocke con el paquete activo se comprueban las cuatro huellas. Una nueva importación del mismo paquete restaura una tabla dañada con los bytes de su huella.

Para verificar la misma ruta de instalación con una caché aislada que contenga una expansión previa de una sola edición:

```powershell
wl_pokemon_rand boundless-install <rom-española> <copia-v104.nds> pokemon/random/data/boundless-v104-identidades.jsonl pokemon/random/data/boundless-v104-iconos.jsonl <cache-de-la-edición>
```

Para generar los atlas, ejecutar `py -B -X utf8 tools/pokemon-auditar-iconos.py <ROM española> <caché/code/arm9.bin> <Boundless.nds> <antes.g5rp> <después.g5rp> pokemon/random/data/boundless-v104-iconos.jsonl <salida>`. Las dos copias deben tener su auxiliar `.objetos` al lado. El comparador solo modifica mapas privados de memoria y rechaza cualquier cambio fuera del banco de objetos.
## Gen5 106 y objetos ampliados

Tras compilar el runtime con `cargo build --release --locked`, copiar cada caché de QA a un directorio nuevo. Ejecutar `gen5 codegen <caché>` y `gen5 build <caché> <gcc>`. La primera compilación reaprovechó 258 unidades de cada edición y recompiló solo ARM9, ov036 y ov142. La DLL anterior queda en su caché. `gen5 version --json` debe declarar `expansion: 106`.

Para preparar la prueba de Crêpe Luminalia, ejecutar `wl_pokemon_rand expand` con `WL_EXPAND_QA_WIDE_ITEMS=1` y las copias españolas. Aplicar `boundless-sprite-overlay --iconos pokemon/random/data/boundless-v104-iconos.jsonl` como en el procedimiento habitual, desde la copia local de Boundless v1.0.4. Conservar los auxiliares de la expansión. En `generate`, `WL_BASE_PATCH` apunta a esa salida y `WL_RAND_EXPANSION=1` activa el catálogo expandido. El manifiesto de semilla debe declarar `itemsFormat: 4`, `minimumExpansion: 106` y la huella de los objetos.

Las ejecuciones de esta ronda se prepararon en `build-pokemon/qa-auditoria-combate/crepe-luminalia-106`. La copia exacta de `items.js` y las otras tres fuentes fijadas de Showdown están en `build-pokemon/qa-randomizer-relevo/mega-icon-qa/sources`. `generar.ps1 -Nombre expansion-136 -Sources <directorio>` prepara las dos bases completas y repite la semilla. La preparación inicial tendrá 134 pares G5IO sobre 136 objetos.

El preparador reutiliza un candidato local G5IT v4 de la edición correspondiente. Se le pasan los dos parches y el directorio nuevo:

```powershell
& .\tools\pokemon-preparar-expansion.ps1 -Rom $rom -Edition $edition -Tool $tool `
    -MigrarObjetosDesde $expansionAnterior -CandidatoObjetos $expansionV4 -OutDir $salidaNueva
```

El comando subyacente es `wl_pokemon_rand migrate-items <rom> <parche anterior> <candidato> <directorio nuevo>`. Reutiliza el candidato en cada migración. El auxiliar G5IT conserva la cabecera anterior salvo la versión, las filas existentes y las altas de la tabla candidata. Los auxiliares de habilidad y paletas son los del parche instalado previamente. Se comprueban las categorías de combate, los surtidos de las tiendas, las filas de efectos y los pares gráficos anteriores antes de escribir.

La reproducción de guardados usa `py -3 tools/pokemon-qa-guardado.py <save.bin> --bolsa 639 --cantidad 2 --estado 0` tras el escenario de curación. El control de compra guarda una unidad en ambos bancos.

## Lote de curativos y activación en el launcher

Compila incrementalmente `wl_pokemon_rand_tool` y `wii_launcher`. El runtime `c9352a1` ya admite el lote, con capacidad 106. Prepara por separado cada ROM española y el paquete G5IT v4 que termina en la entrada 639.

```powershell
& .\tools\pokemon-preparar-curativos.ps1 -Rom $rom -Base $base136 `
    -PokeApiCsv $csv -IconDir $iconosLocales -OutDir $salidaNueva -Tool $tool
```

El directorio gráfico contiene `shalour-sable.png`, `big-malasada.png` y `pewter-crunchies.png`, en 24 o 32 píxeles y con transparencia binaria. El script los convierte a teselas y paleta BGR555. La salida contiene `expansion.g5rp` y los tres auxiliares. `-TiendasQA` añade el lote a seis listas de compra para los replays. Las copias jugadas están en `build-pokemon/qa-auditoria-combate/lote-curativos-106/<edición>/normal-final` y `tiendas-final`.

Abre la edición correcta, entra en **Instalación → Recursos de la expansión → Activar paquete de objetos** y selecciona `expansion.g5rp` con los auxiliares al lado. Si el port usa Gen5 105, pulsa **Actualizar port** con el runtime 106 disponible. Una vez activada, la generación se mantiene en un directorio identificado por sus cuatro huellas. Las partidas anteriores conservan sus propios archivos aleatorios. Los paquetes que amplían un catálogo pueden añadir filas a la expansión activa. Para reproducir por CLI una configuración con huella anterior, apunta `WL_BASE_PATCH` al paquete previo que conserva esa huella. [Pruebas](TESTS.md#lote-de-curativos-gen5-106)

## G5IT v5 y Gen5 107

Compila el runtime y actualiza cada caché con `gen5 update <caché> --cc=$env:WL_GEN5_CC`; `gen5 version --json` debe declarar `expansion: 107`. Para pasar una expansión v3 o v4 a v5:

```powershell
& $tool widen-items $rom $expansionAnterior $directorioNuevo
```

La salida conserva los auxiliares de habilidades y paletas y todos los objetos. Para QA, `qa-alias-items <rom> <expansión v4/v5> <directorio nuevo> <ID modelo> <IDs...>` añade copias numeradas del objeto modelo con su icono y las pone en seis tiendas. Los scripts de la ronda están en `build-pokemon/qa-auditoria-combate/g5it-v5-107` (`estado.py`, `lleno.py`, `tienda.py`, `repetir.ps1`). En el launcher, un paquete v5 con un port anterior se rechaza al activarlo y pide «Actualizar port».

## Energía Potenciadora (Gen5 108)

`gen5 version --json` debe declarar `expansion: 108`. Para añadir el objeto a una expansión v5:

```powershell
& $tool append-booster $rom $expansionV5 $directorioNuevo 643 $icono4bpp   # o - para usar el icono del donante
```
## Caramelos Exp. (Gen5 109)

Tras compilar el runtime hay que actualizar las cachés (gancho 125). `gen5 version --json` debe declarar `expansion: 109`. Para añadir los cinco caramelos a una expansión v5:

```powershell
& $tool append-candies $rom $expansionV5 $directorioNuevo $primerId   # --qa-shop los pone en seis tiendas
```

## Mochis (Gen5 110)

`gen5 version --json` debe declarar `expansion: 110` para el Mochi Reinicio. No hay ganchos nuevos. Los seis mochis de estadística no piden versión nueva.

```powershell
& $tool append-mochis $rom $expansion $directorioNuevo $primerId        # seis IDs consecutivos; --qa-shop para la QA
& $tool append-fresh-start $rom $expansionV5 $directorioNuevo $id      # Mochi Reinicio
```

## Catálogo combinado, equipables y semillas (Gen5 111 y 112)

Para una base nueva, encadena cada orden sobre la salida anterior. Usa `widen-items` sobre el lote de curativos v4, luego `append-booster` con 643, `append-candies` desde 644, `append-mochis` desde 649, `append-fresh-start` con 655 y `append-held` desde 656. Los equipables de `equipables/r1` con IDs 643–649 correspondían a otro catálogo de QA.

```powershell
py -3 -B tools/pokemon-extraer-iconos-semillas.py $copiaBoundless $iconosLocales
& $tool append-terrain-seeds $rom $expansion111 $directorioNuevo 663 $iconosLocales
& $tool activate-items $rom $expansionActiva $nuevoPaquete
```

La última orden usa el mismo backend que **Activar paquete de objetos**. Requiere el parche y los tres auxiliares de la edición correspondiente. Para las semillas, instala Gen5 con capacidad 112 y pulsa **Actualizar port**. El cambio en ov167 de los equipables se verificó ejecutando `gen5 codegen <caché>` seguido de `gen5 build <caché> <gcc>` sobre las instalaciones aisladas de Negro 2 y Blanco 2, con un archivo compilado y 260 reutilizados en cada una. Los perfiles existentes conservan sus propios parches. Las altas aparecen en las Randomlockes nuevas que usen el paquete activado.

La Gafa Protectora (Gen5 113) se añade sobre el paquete 112. El extractor de iconos también deja `safety-goggles.4bpp`:

```powershell
& $tool append-safety-goggles $rom $expansion112 $directorioNuevo 672 $iconosLocales
```

La carpeta padre de `$directorioNuevo` debe existir. Instala Gen5 con capacidad 113 antes de activar el paquete.

Los competitivos de la fase 5 se añaden de uno en uno, sobre el paquete anterior, con su identidad de PokéAPI:

```powershell
& $tool append-competitive $rom $expansion113 $directorioNuevo 673 $iconosLocales assault-vest   # Gen5 114
& $tool append-competitive $rom $expansion114 $directorioNuevo 674 $iconosLocales heavy-duty-boots   # Gen5 115
& $tool append-competitive $rom $expansion115 $directorioNuevo 675 $iconosLocales covert-cloak   # Gen5 116
& $tool append-competitive $rom $expansion116 $directorioNuevo 676 $iconosLocales clear-amulet   # Gen5 117
& $tool append-competitive $rom $expansion117 $directorioNuevo 677 $iconosLocales mirror-herb   # Gen5 118
& $tool append-competitive $rom $expansion118 $directorioNuevo 678 $iconosLocales loaded-dice   # Gen5 119
& $tool append-competitive $rom $expansion119 $directorioNuevo 679 $iconosLocales punching-glove   # Gen5 120
& $tool append-competitive $rom $expansion120 $directorioNuevo 680 $iconosLocales throat-spray   # Gen5 121
& $tool append-competitive $rom $expansion121 $directorioNuevo 681 $iconosLocales protective-pads   # Gen5 122
& $tool append-competitive $rom $expansion122 $directorioNuevo 682 $iconosLocales room-service   # Gen5 123
& $tool append-competitive $rom $expansion123 $directorioNuevo 683 $iconosLocales blunder-policy   # Gen5 124
& $tool append-competitive $rom $expansion124 $directorioNuevo 684 $iconosLocales adrenaline-orb   # Gen5 125
& $tool append-competitive $rom $expansion125 $directorioNuevo 685 $iconosLocales terrain-extender   # Gen5 126
& $tool append-competitive $rom $expansion126 $directorioNuevo 686 $iconosLocales roseli-berry   # Gen5 127
& $tool append-competitive $rom $expansion127 $directorioNuevo 687 $iconosLocales utility-umbrella   # Gen5 128
& $tool append-competitive $rom $expansion128 $directorioNuevo 688 $iconosLocales ability-shield   # Gen5 129
py -3 -B tools/pokemon-extraer-iconos-candidatos.py $copiaBoundless build-pokemon/qa-auditoria-combate/crepe-luminalia-106/candidatos-boundless.jsonl $iconosLocales ice-stone tart-apple sweet-apple syrupy-apple cracked-pot black-augurite peat-block auspicious-armor malicious-armor metal-alloy linking-cord sachet whipped-dream
& $tool append-evolution $rom $expansion129 $directorioNuevo 689 $iconosLocales   # 689–705, sigue en Gen5 129
& $tool append-gold-cap $rom $expansionEvolutivos $directorioNuevo 706 $iconosLocales   # Chapa Dorada, Gen5 130
& $tool append-fossils $rom $expansionChapa $directorioNuevo 707 $iconosLocales   # 707–712, sigue en Gen5 130
& $tool append-beast-ball $rom $expansionFosiles $directorioNuevo 713 $iconosLocales   # Ente Ball, Gen5 131
```

Si `$iconosLocales` no trae `<identidad>.4bpp`, el objeto usa el icono del donante.

## Gen5 132 y capturas ampliadas

Runtime `79cc5b6`. Compilarlo con `cargo build --release --locked` en `gen5-recomp` y comprobar `gen5.exe version --json` (`expansion: 132`, `romPatch: 2`). Dejar el ejecutable en la ruta configurada del launcher y elegir «Actualizar port» para cada edición. Los ganchos nuevos requieren actualizar la caché recompilada. Los paquetes Gen5 131, G5IT v5 y las semillas guardadas se usan con los mismos archivos. [Pruebas](TESTS.md#captura-y-registro-ampliado-gen5-132)

## Gen5 133 y néctares

```powershell
py -3 -B tools/pokemon-extraer-iconos-candidatos.py $copiaBoundless $inventarioCandidatos $iconosLocales red-nectar yellow-nectar pink-nectar purple-nectar
& $tool append-nectars $rom $expansionEnteBall $directorioNuevo 714 $iconosLocales
```

El paquete necesita capacidad 133. Las Randomlockes nuevas lo usan tras activar la expansión en el launcher. Las partidas anteriores conservan la copia del paquete y la semilla con que se crearon. [Pruebas](TESTS.md#néctares-de-oricorio-gen5-133)

## Gen5 134 y Galanuez

```powershell
py -3 -B tools/pokemon-extraer-iconos-candidatos.py $copiaBoundless $inventarioCandidatos $iconosLocales galarica-cuff galarica-wreath
& $tool append-galarica $rom $expansionNectares $directorioNuevo 718 $iconosLocales
```

Actualizar el runtime y recompilar el port con «Actualizar port». El lote 718–719 exige 134. Las expansiones anteriores siguen siendo compatibles y solo las partidas nuevas usan el paquete activado. [Pruebas](TESTS.md#brazal-y-corona-galanuez-gen5-134)

## Gen5 135 y medidas de la ficha de captura

Compilar el runtime `5a3d665` con `cargo build --release --locked` y elegir «Actualizar port». El cambio de código recompila ov296 en cada edición. Para preparar cada paquete local, usar los CSV de PokeAPI de la misma revisión con que se creó la expansión (`de6760be38b60a3024f1d9054330ff265f0dc619` en la prueba).

```powershell
py -3 -B tools/pokemon-medidas-pokedex.py $rom $expansionGalanuez $csvPokeApi $csvMedidasNuevo
& $tool append-dex-measurements $rom $expansionGalanuez $directorioNuevo $csvMedidasNuevo
```

La salida de 48.456.700 bytes por edición conserva las tablas auxiliares. Activar `expansion.g5rp` mediante el procedimiento habitual del launcher para las partidas nuevas. Su manifiesto exige Gen5 135. Las semillas existentes mantienen sus archivos y pueden abrirse tras actualizar el runtime. [Pruebas](TESTS.md#medidas-de-la-ficha-de-captura-gen5-135)

## Gen5 135 y tablas Thumb corregidas

El runtime `d169e8e` mantiene capacidad 135. Compilarlo con `cargo build --release --locked` y elegir «Actualizar port» para incorporar los nuevos destinos del compilador. `gen5 version --json` debe mostrar `0.1.0+d169e8ef4b`. El paquete y las semillas conservan su compatibilidad con los datos preparados en el checkpoint de medidas. El prototipo de Mochila Escape se mantiene en `build-pokemon/qa-auditoria-combate/mochila/fuente-claude`. [Pruebas](TESTS.md#cambio-forzado-de-la-mochila-escape)

## Gen5 136 y Mochila Escape

Compilar el runtime con `cargo build --release --locked`. Elegir «Actualizar port» y activar el paquete local correspondiente a cada edición para las Randomlockes nuevas. Los paquetes anteriores mantienen sus catálogos y semillas. El PNG de entrada proviene de PokéAPI y se usa como recurso local, atribuido en el inventario de iconos.

```powershell
uv run --with 'pillow==12.0.0' tools/pokemon-icono-4bpp.py $pngMochila (Join-Path $iconosLocales 'eject-pack.4bpp')
& $tool append-competitive $rom $expansion135 $directorioNuevo 720 $iconosLocales eject-pack
```

La salida conserva G5IT v5 y requiere `expansion: 136`. El parche con la Mochila Escape ocupa 48.458.272 bytes en cada edición.

## Pruebas que requieren ROM o escritorio

En `gen5-recomp`, con las rutas de las ROM españolas definidas, ejecutar `cargo test --release --locked --lib local -- --ignored --test-threads=1`. Para las cuatro pruebas de escritorio y GPU, ejecutar un comando separado por nombre con los mismos argumentos y sustituir `local` por el nombre del caso.

- `settings_pages_render_on_gpu`
- `pc_settings_switch_layouts_and_return_without_game_input`
- `single_screen_raises_the_bottom_screen_over_the_blurred_top`
- `split_windows_present_native_and_scaled_frames`

## Gen5 136 y recuperación de medidas originales

Usar la ROM base española de la edición y el paquete que incluye Mochila Escape como entradas. csvPokeApi es la misma fuente de medidas usada en el checkpoint de Gen5 135.

~~~powershell
py -3 -B tools/pokemon-medidas-pokedex.py $rom $expansionMochila $csvPokeApi $csvMedidasNuevo
& $tool append-dex-measurements $rom $expansionMochila $directorioNuevo $csvMedidasNuevo
~~~

El paquete local combinado ocupa 48.459.684 bytes en cada edición y mantiene Gen5 136 y G5IT v5. Se preparó en build-pokemon/qa-auditoria-combate/pokedex-p0/<edición>/medidas-con-nativas. [Pruebas](TESTS.md#medidas-de-60-formas-nativas-en-gen5-136)

## Medidas de las 17 formas de Silvally

La tabla personal de Espada y Escudo se usa como referencia local. La revisión consultada es 9b5f0cb6a364b26d2a877a47437128d21b4fa83d y el archivo personal_swsh tiene SHA-256 1ef724155dcb4bc9b2163995e998ec82ba1045e94c308efb64700e41f2c7743a. [Referencia](https://github.com/kwsch/PKHeX/blob/9b5f0cb6a364b26d2a877a47437128d21b4fa83d/PKHeX.Core/Resources/byte/personal/personal_swsh)

~~~powershell
py -3 -B tools/pokemon-medidas-pokedex.py $rom $expansionMochila $csvPokeApi $csvMedidasNuevo --personal-swsh $personalSwsh
& $tool append-dex-measurements $rom $expansionMochila $directorioNuevo $csvMedidasNuevo
~~~

El paquete local combinado ocupa 48.460.128 bytes por edición en build-pokemon/qa-auditoria-combate/pokedex-p0/<edición>/medidas-silvally. La acción «Activar paquete de objetos» aplica el lote de objetos y conserva los bancos de medidas que ya tenía instalados la edición. El paquete completo se probó en juego con una caché de QA.

## Última Palabra en Gen5 136

Compilar el runtime 9a57e92 y usar «Actualizar port» en ambas ediciones para recompilar los ganchos de ARM9 y ov167. La capacidad sigue en 136. Se pueden usar los mismos parches, catálogos y semillas. El generador escribe las etapas en los paquetes nuevos y el runtime las aplica también a los paquetes anteriores.

Con el entorno de Gen5 cargado, desde el launcher ejecutar el plan de juego local de cada bloque con el arnés existente.

~~~powershell
$qa = 'build-pokemon/qa-auditoria-combate'
$env:GEN5_BATTLE_ITEM_DEBUG = '1'
py -3 -B tools/pokemon-qa-combate.py "$qa/ultima-palabra/plan-sustituto-limites.json" --out "$qa/ultima-palabra/repeticion" --cache "$qa/cache-captura-p0" --gen5 $env:WL_GEN5_EXE --jobs 2
~~~

El paquete combinado con las medidas de 376 especies añadidas y 291 formas se conserva bajo pokedex-p0/<edición>/medidas-silvally. El identificador de Mochila Escape sigue siendo 720.

## Gen5 137 y formas coronadas

El runtime `a937d06` identifica los equipables en G5IT v5. El launcher `94059db` exige capacidad 137 en paquetes que los contienen. En la máquina de pruebas, los dos iconos 4bpp se extrajeron de la copia local de Boundless usando `tools/pokemon-extraer-iconos-candidatos.py` y el inventario de candidatos de `crepe-luminalia-106`. El resultado queda en `formas-equipadas/iconos-locales`. `$salida` es un directorio ya creado y los dos subdirectorios de destino deben estar libres.

~~~powershell
& $tool append-competitive $rom $expansion136 "$salida/espada" 721 $iconosLocales rusted-sword
& $tool append-competitive $rom "$salida/espada/expansion.g5rp" "$salida/coronadas" 722 $iconosLocales rusted-shield
& $tool activate-items $rom $expansionActiva "$salida/coronadas/expansion.g5rp"
py -3 -B tools/pokemon-auditar-movimientos.py $rom "$salida/coronadas/expansion.g5rp" "$fuentes/moves.json" "$salida/movimientos.json"
~~~

Aplicar **Actualizar port** con el runtime 137 disponible antes de activar el paquete de su edición. El backend conserva las partidas y los parches de semillas ya creadas. Los paquetes comprobados de este lote se guardan en `build-pokemon/qa-auditoria-combate/formas-equipadas/<edición>/coronadas`. Las correcciones de Triple Flecha, Cerco Dimensión y Vendaval Gélido se aplican al ejecutar el generador `expand` actual. El procedimiento de ampliación de objetos conserva las filas de movimientos del paquete anterior.

La lista nacional requiere el runtime `b09b499` o posterior y código generado de ARM9, ov299 y ov302. En QA se ejecuta `gen5 codegen <caché>` seguido de `gen5 build <caché> <gcc>` sobre la caché aislada de cada edición. Los replays `pokedex-guardar-r2.inputs` y `pokedex-buscar-resultados.inputs` del directorio `formas-equipadas` usan una copia del guardado de captura de Pecharunt.

## Gen5 138 y máscaras de Ogerpon

Compilar el runtime `20e4c38` o posterior. El paquete reserva 723–725 y mantiene el formato G5IT v5. Preparar los iconos locales Fuente, Horno y Cimiento con el mismo extractor de candidatos de las formas coronadas. Pasar `wellspring-mask hearthflame-mask cornerstone-mask` al extractor. Las salidas usan tres subdirectorios nuevos, y cada alta reutiliza el paquete anterior.

~~~powershell
& $tool append-competitive $rom $expansion137 "$salida/fuente" 723 $iconosLocales wellspring-mask
& $tool append-competitive $rom "$salida/fuente/expansion.g5rp" "$salida/horno" 724 $iconosLocales hearthflame-mask
& $tool append-competitive $rom "$salida/horno/expansion.g5rp" "$salida/mascaras" 725 $iconosLocales cornerstone-mask
& $tool activate-items $rom $expansionActiva "$salida/mascaras/expansion.g5rp"
~~~

Los paquetes de QA están en `build-pokemon/qa-auditoria-combate/formas-equipadas/<edición>/mascaras`. El launcher lee la nueva generación desde `boundless.activa`. Usar **Actualizar port** con el runtime 138 para recompilar ARM9 antes de activar la expansión. Los perfiles de Randomlocke existentes conservan su propio catálogo.

## Paquete local de Confites y Alcremie (Gen5 139)

Compilar `wl_pokemon_rand_tool` y el launcher. Con la carpeta `Graphics` de la copia local de Añil y un Python con Pillow, generar los recursos locales. Para cada ROM española, usar su paquete propio de Gen5 138 con máscaras y medidas.

```powershell
. ./tools/entorno-gen5.ps1
./tools/pokemon-preparar-alcremie.ps1 -Graphics $anilGraphics -Out $sprites -Python $python
& $tool append-alcremie-forms $rom $base138 $formas $sprites
& $tool append-sweets $rom "$formas/expansion.g5rp" $confites "$sprites/iconos"
py -3 tools/pokemon-alcremie-auditar.py $rom "$confites/expansion.g5rp"
```

La primera orden genera las 62 altas de forma y las medidas. La segunda añade los siete iconos y objetos. Si se aplican consecutivamente sobre Gen5 138, la salida requiere el runtime Gen5 139. Seleccionar el `expansion.g5rp` final con sus tres auxiliares en «Activar paquete de objetos». Para la compilación incremental, las cachés de QA reutilizadas están en `formas-equipadas/cache-gen5-137-{b2,w2}`. La salida final local comprobada está en `build-pokemon/qa-auditoria-combate/alcremie/<edición>/confites-r2`.


### Actualizar la búsqueda nacional y la forma en combate dentro de Gen5 139

Compilar `gen5-recomp` en `fd0752f` con `cargo build --release --locked`. El binario anuncia `0.1.0+fd0752f015`, expansión 139 y RomPatch 2. Usar «Actualizar port» con ese ejecutable para incorporar los ganchos de ov302 y ov167. La comprobación incremental en las copias de QA usó `gen5 codegen <cache>` seguido de `gen5 build <cache> <gcc>` por edición. Los paquetes `confites-r2`, las semillas y los guardados existentes pueden reutilizarse.


### Orden por altura y peso en Gen5 139

Compilar el runtime `e1d229e`, que anuncia `0.1.0+e1d229e5e9` con expansión 139. «Actualizar port» recompila el overlay 302. El runtime utiliza las medidas existentes del paquete de expansión y conserva los G5RP y las semillas anteriores. Para pruebas aisladas, reutilizar las cachés españolas `formas-equipadas/cache-gen5-137-{b2,w2}` con `gen5 codegen` y `gen5 build` según el procedimiento anterior.

### Siluetas y variantes de la Pokédex en Gen5 139

Compilar el runtime desde `9c8cae8` con `cargo build --release --locked` y usar «Actualizar port» con el ejecutable resultante. Se necesitan los ganchos de ARM9, ov298 y ov302. Los paquetes Gen5 138 y 139 conservan su compatibilidad con el runtime. El registro distingue las observaciones nuevas de la forma base en los dos bancos de guardado y mantiene el agregado que leen los runtimes anteriores.

### Prueba controlada de intercambio evolutivo

La herramienta `tools/campo/intercambio-evolutivo-qa.py` requiere la caché ya compilada, el G5RP de la edición y la copia de QA frente a la bola 7001. Prepara la salida en el mismo volumen para compartir las unidades compiladas y la ROM por enlace. Compila únicamente con `gen5 build` en la caché de salida, ya que el cambio de QA reside en el C generado de ov033.

```powershell
. ./tools/entorno-gen5.ps1
$q = 'build-pokemon/qa-auditoria-combate'
$ed = 'b2'
$game = 'pokemon-black-2'
$out = "$q/intercambio-evolutivo/repeticion-$ed"
py -3 tools/campo/intercambio-evolutivo-qa.py "$q/formas-equipadas/cache-gen5-137-$ed" `
    "$q/alcremie/$game/confites-r2/expansion.g5rp" "$q/campo/estados/$game-bola7001" $out
& $env:WL_GEN5_EXE build "$out/cache" $env:WL_GEN5_CC
$env:GEN5_ROM_PATCH = (Resolve-Path "$out/escenarios.g5rp").Path
$env:GEN5_ITEMS = "$env:GEN5_ROM_PATCH.objetos"
$env:GEN5_ABILITY_MAP = "$env:GEN5_ROM_PATCH.habilidades"
$env:GEN5_ICON_PALETTES = "$env:GEN5_ROM_PATCH.paletas"
$env:GEN5_SPECIES_LIMIT = '1131'
$env:GEN5_FAIRY = '572'
$env:GEN5_DEX_DEBUG = '1'
foreach ($caso in 0..3) {
    $teclas = if ($caso -lt 2) { 'positivo' } else { 'negativo' }
    ./tools/pokemon-smoke.ps1 -Cache "$out/cache" -State "$out/estado-$caso" `
        -Inputs "$out/$teclas.inputs" -Touches "$out/guardar.touches" -Frames 14000 `
        -Out "$out/runs" -Name "intercambio-$caso-$ed" -RequireSaveChange
}
```

Para Blanco 2, usar `w2` y `pokemon-white-2`. Contrastar el guardado de cada caso con `tools/campo/equipo.py` y `tools/campo/pokedex-qa.py`. Tras probar, abrir los guardados positivos con la caché normal y el paquete `confites-r2`, sin la oferta de QA.

### Actualizar el registro variocolor dentro de Gen5 139

Compilar el runtime `672dd37` o posterior y usar «Actualizar port». El ejecutable recompila ov298, conserva la capacidad 139 y reutiliza los paquetes de ambas ediciones. La lectura de G5D1 permanece disponible para partidas anteriores. G5C1 se añade en los siguientes guardados al registrar observaciones con el runtime actualizado. [Pruebas](TESTS.md#registro-variocolor-moderno)

### Pruebas del Coliseo local

Compilar el runtime en su repositorio. Regenerar el C y recompilar incrementalmente cada caché una vez para incluir los ganchos de ARM9. El binario y las cachés deben corresponder al mismo conjunto de ganchos. Las pruebas usan la bola 7001 de Ruta 19 y un G5RP local del auditor. El script copia los guardados y el runtime conserva las escrituras únicamente en memoria.

```powershell
. ./tools/entorno-gen5.ps1
$q = 'build-pokemon/qa-auditoria-combate'
$ed = 'b2'
$game = 'pokemon-black-2'
$cache = "$q/formas-equipadas/cache-gen5-137-$ed"
& $env:WL_GEN5_EXE codegen $cache
& $env:WL_GEN5_EXE build $cache $env:WL_GEN5_CC
$estado = "$q/campo/estados/$game-bola7001"
py tools/campo/combate-privado-qa.py $env:WL_GEN5_EXE $cache $estado "$q/enlace-local/individual-$ed"
py tools/campo/combate-privado-qa.py $env:WL_GEN5_EXE $cache $estado "$q/enlace-local/dobles-$ed" --dobles
py tools/campo/combate-privado-qa.py $env:WL_GEN5_EXE $cache $estado "$q/enlace-local/desconexion-$ed" --desconexion
py tools/campo/combate-privado-qa.py $env:WL_GEN5_EXE $cache $estado "$q/enlace-local/moderno-$ed" --expansion "$q/alcremie/$game/confites-r2/expansion.g5rp"
```

Para Blanco 2, usar `w2` y `pokemon-white-2`. Cada salida debe ser nueva. La prueba moderna añade una copia local del parche a la salida. Los resultados incluyen la comparación de los dos motores y el hash de ambos guardados. Las ROM, guardados y paquetes de partida quedan fuera de Git. [Evidencia](TESTS.md#combate-privado-en-el-coliseo)

Para cruzar las ediciones con el catálogo base, añadir `--invitado` seguido de la caché y el estado de la otra edición. El anfitrión y el invitado reciben guiones locales específicos de sus respectivas ROM.

La opción `--campo` evita el parche de guion y reproduce la entrada desde el mapa. Cada proceso lee una copia de la partida. En dicha sesión, `GEN5_LOCAL_BATTLE_FIELD=1` habilita L+R+Select al terminar de cargar el mapa. Para el relevo de tres turnos, ejecutar el auditor con `--relevo`. Para megas, el auditor admite `--mega permanente`, `--mega ninguna`, `--mega anfitrion` y `--mega invitado` junto a `--expansion`. También acepta el G5RP del escenario moderno ya preparado para evitar otra copia local del mismo paquete.

El auditor admite `--campo --latencia-ms 70 130` para ensayar demora asimétrica en el enlace local y `--campo --reglas-incompatibles` para comprobar el rechazo de un catálogo incompatible antes de abrir el Coliseo. `--campo --desincronizacion` reproduce la discrepancia durante el combate con el runtime histórico `779db1b`, anterior a la negociación de datos.

Para ensayar el cruce con la expansión, usar `--expansion` con el paquete del anfitrión y añadir `--invitado <caché> <estado>` y `--expansion-invitado <paquete>` con la caché, estado y paquete de la otra edición. Se pueden reutilizar los dos paquetes preparados en `enlace-local/moderno-{b2,w2}-r1/coliseo.g5rp` con sus auxiliares. El runtime rechaza equipos sin intercambiarlos si difieren las tablas de combate.

El modo `--campo` conserva la entrada L+R+Select. Con `--confirmacion-tardia` se ejercita una demora en la decisión del invitado. `--confirmacion-unilateral` verifica que la oferta del anfitrión llega y ambos procesos permanecen en el mapa.

Con `--campo --revancha` el auditor completa dos combates consecutivos. Con `--campo --reconexion` el relé de QA cierra la primera pareja de sockets al llegar la primera orden nativa. El auditor requiere que las mismas dos instancias regresen a su mapa, vuelvan a confirmar y completen un combate nuevo. Ambas opciones admiten `--latencia-ms 70 130`.

Para probar un cambio real antes de confirmar, ejecutar el auditor con `--campo --equipar-antes --expansion <paquete>` y usar como estado el guardado de `alcremie/acceso-normal/actual/partidas/*-ruta-r5-<edición>-704/state`. El estado inicial contiene el Saquito Fragante que el juego recogió. El auditor prepara el equipo en las copias y ejecuta «Dar» en la interfaz real. Comprueba el objeto equipado de los dos motores y los hashes de los guardados.

### Coliseo directo por IP y puerto

Construir el runtime `704649f` o posterior con `cargo build --release --locked` y usar el mismo ejecutable en ambos ordenadores. El runtime anuncia `directColiseum: true` en `gen5 version --json` y conserva la capacidad 139. Se puede reutilizar la caché del port que ya tenga los ganchos del Coliseo en el código generado. Si la caché es anterior a esos ganchos, usar «Actualizar port» con el ejecutable actual. Conservar los paquetes y semillas existentes.

El script carga desde el disco la partida indicada y sus archivos de Randomlocke si los tiene. Cerrar primero cualquier juego que esté usando esa carpeta. En cada ordenador, `$cache` apunta a su instalación española y `$partida` al directorio de su propia partida que contiene `save.bin`.

```powershell
# Anfitrión
.\tools\pokemon-coliseo-directo.ps1 -Gen5 $gen5 -Cache $cache -Partida $partida `
    -Anfitrion -Puerto 47631

# Invitado. Sustituir la dirección por la IP del anfitrión.
.\tools\pokemon-coliseo-directo.ps1 -Gen5 $gen5 -Cache $cache -Partida $partida `
    -Unirse '192.168.1.10:47631'
```

Para dobles, añadir `-Dobles` en ambos comandos. El anfitrión tiene 60 segundos en el arranque para que se conecte el invitado. Ya en el campo, ambos pulsan L+R+Select para confirmar. Tras el resultado o una caída, ambos vuelven a confirmar para abrir un encuentro nuevo. Guardado y firmware permanecen en memoria durante todo este modo. Para retomar y guardar la aventura, cerrar Gen5 y abrir la partida de forma normal.

El invitado usa la IP local en LAN y una dirección del anfitrión accesible desde su red para la prueba por Internet. Si el anfitrión está tras un router, el puerto TCP tiene que llegar al ordenador que lo escucha. Según la conexión disponible, puede hacer falta redirección de puerto o una dirección IPv6 enrutable. IPv6 se escribe como `[dirección]:puerto`. El comando nativo acepta `--coliseo-host=IP:PUERTO` para escuchar en una dirección concreta. Las dos partidas deben usar tablas de combate compatibles, incluso cuando sus semillas o ediciones difieran.

Para verificar la prueba entre ordenadores, usar copias de las partidas y calcular SHA-256 de `save.bin` y `firmware.bin` en cada PC antes y después. Ejecutar individual, doble cruzado, revancha y corte de red en un turno. Verificar resultado, regreso al mapa, PS, PP y objeto equipado, y reabrir cada partida en modo normal. Repetir con dos redes distintas y registrar edición, formato, versión de Gen5 y resultado.

En un solo ordenador, el auditor admite `--directa <IP>` para vincular el anfitrión a una interfaz y ejecutar los dos motores con las opciones públicas de Gen5. `--probar-puerto` abre y cierra una conexión TCP antes de que llegue el invitado. Para reproducir la caída y recuperación, añadir `--reconexion --latencia-ms 70 130`. [Resultados](TESTS.md#coliseo-directo-por-ip-y-puerto)

### Candidata privada a Gen5 Expansion 1.0

El runtime de la candidata es `2aa6f0a` (`0.1.0+2aa6f0aa8d`, capacidad 139, RomPatch 2 y Coliseo directo). La configuración de Coliseo está en el launcher desde `3583c92`. `da2ab1a` habilita la primera activación de un paquete y `dc5e732` incorpora el sorteo de regalos sin cambiar Gen5 139. Compilar Rust en release con `cargo build --locked --release` y la configuración release existente del launcher con `cmake --build build-pokemon --parallel 3`, después de cargar `tools/entorno-gen5.ps1`. La ruta del ejecutable del launcher se obtiene de `CMAKE_RUNTIME_OUTPUT_DIRECTORY` en la caché. Este checkpoint usa `build-pokemon/qa-randomizer-relevo/bin/wii-launcher.exe`. El ZIP local `build-pokemon/qa-auditoria-combate/beta-privada/Gen5-Expansion-1.0-candidata-QA.zip` incluye el launcher, el runtime en `pokemon/gen5/gen5.exe`, las fuentes de interfaz y sus licencias, la opción de Coliseo por PowerShell y la guía de instalación. El archivo `versiones-qa.json` registra los ejecutables, sus huellas y las revisiones.

Usar la misma compilación de Gen5 en ambas máquinas. El modo privado del launcher valida el perfil y utiliza el binario que corresponda. Para actualizar, conservar el directorio de instalación nombrado por edición y CRC. Al probar una caché que se había renombrado para QA, `gen5 update` rechazó esa ruta; se repitió sobre los directorios habituales `<caché>/<edición>/<CRC>`. Las alternativas de evolución se cargan en memoria sobre cada semilla anterior. Los paquetes, guardados y auxiliares originales se reutilizan. [Instalación, actualización y errores conocidos](BETA_TESTERS.md)

## Creador ZX, importador y compilador automático

- `wl_pokemon_toolchain.exe` (en `qa-randomizer-relevo\bin`) prueba la instalación automática de GCC fuera de la interfaz. [Detalle](TOOLCHAIN_AUTOMATICA.md)
- El importador de ZX está en `pokemon/src/zx_import.cpp`; su prueba es parte de `wl_pokemon_tests`.
- Regresión de Beta 2: exportar `4bdffd3` con `git archive` a una carpeta temporal, compilar su `wl_pokemon_rand` y comparar el SHA-256 del `.g5rp` con el actual para los presets `classic`, `balanced` y `chaos` en las dos ediciones y para las configuraciones JSON guardadas. Deben coincidir byte a byte: solo `wl-rand-gen5-10` puede cambiar el parche.
- Comprobación mínima de una opción nueva: `wl_pokemon_rand generate <rom> <edición> <semilla> chaos <salida.g5rp> <config.json>` termina con código 0.

## Beta 2 Hotfix 1 (09/12/2026)

```bash
source "$SCRATCH/env.sh"   # MinGW 20.0 / CMake / Ninja / Rust de Gen5Toolchain (ver HANDOFF)
cmake -S . -B build-hotfix -DWL_VERSION_SUFFIX=beta.2.1 && cmake --build build-hotfix && ctest --test-dir build-hotfix
(cd ../gen5-recomp && cargo build --release --offline)   # gen5 0.1.0+3a0cd82321, capacidad 140
```

El candidato se monta copiando la publicación de la Beta 2 (`build-pokemon/publicacion-gen5-beta.2/...`) y sustituyendo `wii-launcher.exe` y `pokemon/gen5/gen5.exe`. Luego se actualizan `versiones.json` (huellas, `wl-rand-gen5-11`, `trainerMovesMigration`) y el LEEME, y se crean `Compress-Archive` y `SHA256.txt`. El resultado está en `build-pokemon/beta2-hotfix1`.

Paquete de expansión automático: herramienta `wl_pokemon_rand` (`build-hotfix/wl_pokemon_rand.exe`).

```bash
wl_pokemon_rand expansion-package <rom> <expansion.g5rp> <salida> [<expansion.g5rp anterior>]  # receta, tablas, entrada.json
wl_pokemon_rand expansion-index-sign <indice.json> <clave privada>                                # solo con clave de prueba aquí
wl_pokemon_rand expansion-status  <indice> <clave pública> <edición> <rom> <carpeta> <capacidad> <launcher>
wl_pokemon_rand expansion-install <indice> <clave pública> <edición> <rom> <carpeta> <capacidad> <launcher> <trabajo> <archivos>
wl_pokemon_rand expansion-delta|expansion-undelta <rom> <entrada> <salida>
```

La firma real del índice se hace con la misma clave que `wl_release sign`, en la publicación y nunca desde aquí.

## Erronka Ports

Un solo `erronka-ports.exe` con Gen5 enlazado ([arquitectura](../../ARQUITECTURA_ERRONKA_PORTS.md)). Herramientas: MinGW 20.0 de `%LOCALAPPDATA%\WiiLauncher\toolchains\mingw-20.0\MinGW` (g++ 15.2), CMake y Ninja de MP9, Rust de `%LOCALAPPDATA%\Gen5Toolchain`.

```bash
source "$SCRATCH/env.sh"; export CARGO_HOME="$LOCALAPPDATA/Gen5Toolchain/cargo"   # CMake busca ahí libwindows.0.52.0.a
(cd ../gen5-recomp && cargo rustc --release --locked --lib --crate-type staticlib --target-dir target/embed)
cmake -S . -B build-erronka -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_VERSION_SUFFIX=beta.2.1 \
      -DWL_GEN5_STATICLIB=C:/Users/herna/Documents/GitHub/gen5-recomp/target/embed/release/libgen5.a   # + las rutas de SDL3, Inter y zlib habituales
cmake --build build-erronka && ctest --test-dir build-erronka
build-erronka/erronka-ports.exe --runtime gen5 version --json   # 0.1.0+ffd4f44d12, expansion 140
```

Sin `WL_GEN5_STATICLIB` sale un `erronka-ports.exe` que usa un `gen5.exe` externo (`WL_GEN5_EXE` o `pokemon/gen5/gen5.exe`): solo para desarrollo.

Empaquetado: `bash tools/empaquetar.sh build-erronka <salida>` → `ErronkaPorts-<versión>/`, `ErronkaPorts-<versión>-actualizacion.zip` y `assets/` con `update.txt` sin firmar. Si existe `build-erronka/licencias/`, la copia y añade los textos a `LICENCIAS.txt` (el updater solo transporta ese archivo). `wl_release pack` empaqueta `erronka-ports.exe` con la ruta de manifiesto `wii-launcher.exe` (la que entiende el updater de la Beta 2).

Prueba de la transición (builds con `-DWL_UPDATER_TESTING=ON -DWL_UPDATE_PUBKEY=<clave de prueba>`; la Beta 2 desde un worktree en `f0cd267`):

```powershell
powershell -ExecutionPolicy Bypass -File tests\e2e\transicion-erronka.ps1 -OldExe <beta2>\wii-launcher.exe `
  -NewExe <erronka 2.1> -NewerExe <erronka 2.2 (WL_VERSION_OVERRIDE)> -Release <build>\wl_release.exe -Key <clave de prueba> `
  -Work <carpeta> -Python <python.exe> -Fonts <carpeta Inter> -Roaming $env:APPDATA\WiiLauncher `
  -PokemonCache $env:LOCALAPPDATA\WiiLauncher\pokemon\cache -Rand <build>\wl_pokemon_rand.exe -GamesRoot $env:LOCALAPPDATA
```

Todo se copia a `<carpeta>`; los originales solo se leen.

## Editor de partidas «PKHeX»

La biblioteca `wl_pokemon_savedit` (`pokemon/savedit`) se enlaza en `erronka-ports.exe`; no añade dependencias (usa
`bcrypt` y `ntdll`, ya presentes en Windows). Herramienta de QA: objetivo `wl_pokemon_savedit_tool` → `wl_pokemon_savedit.exe`
(`info`, `selftest`, `running`; ver [QA_EDITOR_PARTIDAS](QA_EDITOR_PARTIDAS.md)).

Candidata 1.1.0-beta.3 (en PowerShell, el sufijo entre comillas: si no, `beta.3` se parte en `beta`):

```powershell
cmake -S . -B build-erronka '-DWL_VERSION_SUFFIX=beta.3'
cmake --build build-erronka; ctest --test-dir build-erronka
bash tools/empaquetar.sh build-erronka build-pokemon/erronka-ports-beta3-pkhex
```

## Animaciones de movimientos de Boundless (B2MA)

Opcional y solo local. Con la ROM de Boundless Black 2 v1.0.4 del jugador (SHA-256 verificado), el launcher añade al parche de expansión el archivo `a/0/6/5` ampliado: el módulo SCN1 de Boundless (miembro 844), un par envoltorio + B2MA por movimiento y el manifiesto G5BM. Ningún dato de Boundless va en el repositorio ni en las publicaciones.

- **Requisito de runtime.** `gen5 version` declara `"b2ma": 1`. Sin ese campo, la casilla «Incluir animaciones de movimientos de Boundless» (tarjeta «Recursos de la expansión», junto a «Seleccionar ROM de Boundless») no aparece y el parche sale idéntico al de siempre.
- **Flujo del launcher.** `install_boundless_expansion(..., animations)` aplica primero las animaciones de sprites y gritos y después `add_boundless_animations`: lee `a/0/6/5` de la edición con el parche superpuesto y el de Boundless, ejecuta `pack_boundless_animations` (módulo + miembros + manifiesto con la tabla Boundless→Erronka de `boundless_anim.cpp`, 113 movimientos, 4 híbridos) y lo coloca con `RomPatch::replace_file`, que busca hueco libre en la ROM, respeta el tamaño declarado y mueve la frontera TWL si hace falta. Con `animations = false` (por defecto) el camino anterior no cambia ni un byte.
- **Línea de comandos.** `wl_pokemon_rand boundless-anim-patch <rom española> <boundless.nds> <entrada.g5rp> <salida.g5rp>` hace lo mismo sobre un parche ya preparado. `boundless-anim-package` solo genera el NARC.
- **Híbridos (607, 710, 841, 946).** Su guion trae dos tablas de 14 entradas, una para el donante y otra para el B2MA; el motor elige con un byte del parámetro del ataque. El empaquetador apunta las dos al guion del B2MA.
- **Límites.** Las generaciones nuevas de «Activar paquete de expansión» (objetos) no arrastran las animaciones: hay que volver a importar la ROM de Boundless. Las partidas ya creadas conservan su parche. Los movimientos 631, 817, 844 y 925 son animaciones solo de sonido (sin imágenes ni fondos).
