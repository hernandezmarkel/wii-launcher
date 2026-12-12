# Decisiones

## Hotfix del Torneo Fayenza · 12/12/2026

Resolver la ambigüedad en el despachador de overlays de Gen5 con las firmas que ya identifican cada módulo en RAM. Cuando la RAM no distingue un candidato único, interpretar las instrucciones del módulo cargado. La prueba con la ROM sin expansión mostró el mismo cierre, por lo que el arreglo se aplica al runtime sin migrar semillas, recursos ni guardados. [Evidencia](QA_HOTFIX_PWT_FAYENZA.md).

## D01. Módulo independiente en el launcher

Separar los modelos de Pokémon de los manifiestos e instaladores Wii. Reutilizar SDL, ImGui, preferencias y el parser JSON existente. La biblioteca del módulo ofrecerá tipos consumibles sin SDL por el adapter y las pruebas.

## D02. Recursos originales

Crear ilustraciones pixeladas y sonidos de interfaz propios. Los nombres de las ediciones sirven para identificarlas. El repositorio recibe únicamente código y Markdown, sin volcados, guardados ni recursos del juego.

## D03. Demostración local separada

Compilar la demostración de interfaz mediante una opción explícita y mantenerla apagada por defecto. El contrato de producción parte de capacidades no disponibles hasta que exista un proveedor verificado.

## D04. Apoyo a QA

Skill oficial screenshot instalada desde openai/skills@49f948faa9258a0c61caceaf225e179651397431. El script Windows usa System.Drawing y escritura local. Sin ejecución durante instalación. Para QA, preferir las capturas del propio launcher.

## D05. Base del port: Gen5 Recomp a0ede91 (Claude)

Se usa `danicenador/gen5-recomp` en `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`, el SHA que fijó Sol, que coincidía con `master` el 24/11/2026. MIT o Apache-2.0, solo código propio. Alternativas (pokebw2, GPL-3.0; Frigate) no se compilan: no hay evidencia de que superen la cobertura de gen5 y mezclar runtimes está prohibido. El clon vive fuera del repo del launcher; el launcher solo consume `gen5.exe`.

## D06. Toolchain local, sin cambios globales

Rust 1.100.0 con rustup en `%LOCALAPPDATA%\Gen5Toolchain` (`--no-modify-path`, host `x86_64-pc-windows-gnu`, como el CI de upstream). `rustup-init.exe` oficial verificado con su `.sha256`. MinGW 15.2 reutilizado del toolchain de MP9. Upstream usa UCRT64 en CI; la diferencia queda anotada por si aparece un problema de enlace.

## D07. Cambios mínimos al contrato UI v1

- `EventKind::Snapshot` y `PortEvent::state`: el proveedor real informa del estado inicial (operación 0). `Installation::apply` solo lo acepta sin operación en curso y con estados estables. El mock no lo usa.
- `Inspected` con soporte `Experimental` pasa a `NotInstalled` (antes `Incompatible`), con un mensaje que dice «experimental». Sin esto las ROM españolas del usuario no se podrían instalar. `Unsupported` y edición distinta siguen en `Incompatible`.
- Errores mostrados: textos propios en español; nunca el `message` ni el stderr de gen5, que pueden contener rutas. El stderr va a `%LOCALAPPDATA%\WiiLauncher\pokemon\logs\<edición>-<operación>.log`.
- Rutas: caché en `%LOCALAPPDATA%\WiiLauncher\pokemon\cache`, guardado en `%APPDATA%\WiiLauncher\pokemon\saves\<edición>\<perfil>\` (`GEN5_STATE_DIR`) y `pc-settings.json` por edición (`GEN5_SETTINGS_FILE`). Reinstalar o actualizar no toca el guardado.
- Capacidades activas solo tras `gen5 version --json` correcto: inspeccionar, instalar, actualizar, cancelar y jugar. `settings`, `saves`, `cloud` y las de Randomlocke/Dualocke siguen apagadas.

## D08. Identidad de la ROM y runtime distribuible

- El adapter calcula el SHA-256 local (CNG) al inspeccionar y lo expone en `RomIdentity::sha256`, que no sale del equipo. `install` se rechaza si el archivo ya no coincide con el inspeccionado: nunca se instala una ROM distinta de la verificada.
- El runtime distribuible es solo `pokemon\gen5\gen5.exe` con LICENSE-MIT, LICENSE-APACHE y `VERSION.txt` (SHA upstream y hash del binario), más un MinGW-w64 opcional en `pokemon\gen5\mingw`. `tools/preparar-runtime-pokemon.ps1` lo arma y falla si aparece un `.nds`, `.bin`, `.sav`, `game.dll` o un manifest de instalación. Publicarlo en el ZIP o en una release lo decide el usuario.

## D09. Pantallas y controles del launcher → pc-settings.json

`PortRequest::settings` (opcional, solo en Play) lleva los ajustes efectivos de la edición (personalizados o globales). Antes de abrir el juego, el adapter reescribe de forma atómica solo cuatro claves de primer nivel del `pc-settings.json` de la edición: `layout` (Única → `Single`, Apilada → `Stacked`, Ventanas separadas → `Split`; «Del runtime» no lo toca), `scale` (Automática → `null`, 1×–4×), `fullscreen` y `auto_continue`. El resto (velocidad, zona muerta, asignaciones) se conserva línea a línea; si el archivo no tiene el formato de serde_json no se toca. Esquema comprobado en `src/runtime/settings.rs` y `screen.rs` de a0ede91. «Entrada táctil» no tiene equivalente (el ratón siempre es el lápiz) y las asignaciones del launcher usan otros nombres: se remapean con F1 dentro del juego. `auto_continue` solo actúa en las versiones inglesas según upstream. Capacidad `settings` activada con el proveedor real.

## D10. Cambios locales sobre gen5-recomp

Las correcciones del runtime se hacen en el clon `..\gen5-recomp`, rama `claude-markel/teclado-mote` sobre `a0ede91`, con commits pequeños y pruebas (licencia MIT/Apache del upstream). Primer cambio, `d8f4c73`: en pantalla única con «Smart», el teclado de nombres fuera de la introducción (mote del inicial, capturas) cambia las pantallas (motor A abajo) sin la superposición 280 o con la del mapa cargada; ahora ese intercambio sube la pantalla inferior. Causa: `scene_wants_panel` solo miraba el intercambio en la escena `Opening`. No se ha podido reproducir en headless (no hay replay hasta el inicial en español); lo confirma el usuario. Cambiar `version` de gen5 marca las instalaciones como `outdated`: «Actualizar port» las pone al día sin tocar el guardado.

# Etapa RANDOMIZER

## R-D01. Ruta A: parche de datos por partida sobre la ROM, núcleo propio en C++

Evidencia (R1): gen5 ejecuta el código desde la instalación (`code/` + `game.dll`), pero todos los archivos de datos (NARC) se leen en tiempo de ejecución por el cartucho desde `rom.nds`. Se añadió al runtime (`gen5-recomp`, rama `claude-markel/parche-rom`, `7b6e94e`) `GEN5_ROM_PATCH`: un archivo G5RP con rangos que se superponen a las lecturas del cartucho. Cada partida aleatoria = un parche propio (NARC reescritos en su sitio o en el relleno libre de la ROM tras la región TWL, y sus entradas de FAT). Sin copia de la ROM de 512 MiB, sin tocar la instalación ni la ROM original y sin recompilar. PoC: cambiar la cadena 54:6 de `a/0/0/2` («¡Hooola! ¿Qué tal?») hizo que Blanco 2 mostrara «¡Parche del launcher!» en headless (run `20261124-222447-w2-poc-texto`).

Descartadas: B (Universal Pokémon Randomizer ZX como herramienta separada): GPL-3.0, Java, su CLI no admite semilla explícita según la referencia, y produce una ROM nueva entera; C (ROM distinta + recompilación por semilla): minutos y 1,2 GB por semilla. UPR ZX (`7f00eb8`, clon local `..\upr-zx-referencia`) se usa solo como referencia de formatos y desplazamientos (hechos sobre los datos del juego); no se copia su código. Las CRC de archivos de su `gen5_offsets.ini` sirven para verificar que los NARC de la ROM son los esperados.

Límite: solo cambia lo que es dato. Lo que vive en el ARM9 o en overlays (lista de MT, gritos de iniciales en el overlay 316, tutores en el overlay 36) no se toca.

## R-D02. Partidas reales y su carpeta

`%APPDATA%\WiiLauncher\pokemon\saves\slots.json` guarda la lista; cada partida vive en `<edición>\<id>\` (la aventura normal sigue en `principal`, con id `principal-<edición>`). Una Randomlocke añade `random\run.g5rp` y `random\run.json`, publicados con staging y rename. Nunca se regenera una partida existente; duplicar copia la carpeta como inactiva; la papelera conserva los datos (sin borrado definitivo desde la UI real).

## R-D03. Reglas de selección

Similar = BST ±10 %, ampliando de 5 en 5 %; Alta (entrenadores) = +10 % a +30 %. Salvajes: una correspondencia por especie original en todo el juego. Movimientos: Potencia Original ±10, Similar ±25, Libre; precisión mínima; tipo; STAB al 50 %. Habilidades excluidas siempre: Predicción, Multitipo, Ilusión y Modo Daruma. Objetos: rangos de objetos clave, MT/MO y exclusivos fuera del reparto (identificadores tomados como referencia de UPR ZX). Entrenadores con especie nueva pierden los movimientos fijos y usan los aprendidos por nivel (sin OHKO).

## R-D04. Filtros estrictos y protección de contenido por run

`wl-rand-gen5-2` devuelve un error si un hueco de aprendizaje queda sin candidatos con los filtros elegidos. STAB y evitar duplicados son preferencias. Un hueco marcado «ofensivo» puede reemplazar un movimiento sin potencia. La restricción de etapa salvaje y el rango bajo de iniciales no amplían el conjunto si queda vacío. Elegir los iniciales sin reposición evita que una opción de fuerza similar se quede repitiendo el mismo candidato. El rival deriva su inicial de la familia original verificada en cada variante. Los equipos de sus eventos conservan el tamaño.

Los nuevos parches excluyen Metrónomo como vía para invocar OHKO fuera de los movimientos conocidos. Se verifica que ni las 101 MT/MO ni los 60 movimientos de tutor contienen esos IDs en IRDS e IRES rev. 0. Regalos, Pokémon estáticos y tablas especiales aún requieren auditoría. El veto no modifica propiedades de movimientos ni la aventura normal.

Los parches anteriores conservan el manifest y SHA originales. Las nuevas partidas creadas desde UI guardan el CRC de la instalación. El catálogo en memoria se liga a edición y CRC; se rechaza un arranque incoherente antes de escribir datos. El staging se reserva de forma exclusiva y solo se limpian los archivos de una preparación propia.

## R-D05. Textos del selector y movimientos del Torneo Mundial

El algoritmo `wl-rand-gen5-3` añade el nombre local y el tipo principal del inicial al selector. La caja leía el nombre y el tipo de la especie vanilla aunque el sprite y el Pokémon recibido ya correspondían a la tirada. El parche sustituye solo las tres entradas del banco de Ciudad Engobe, conserva sus controles de centrado y mantiene el tamaño y dirección del banco. En el runtime actual, relocalizar el NARC entero provocó una pantalla blanca desde el arranque, aun con el banco bien decodificado. El cambio no contiene textos, gráficos ni ROMs en Git. El grito sigue usando la tabla del overlay 316.

Se auditó la tabla `a/2/5/0` del Torneo Mundial en IRDS e IRES rev. 0. Contiene 1000 registros de 16 bytes, incluidos huecos. En cada edición hay 16 ranuras OHKO y una de Metrónomo. El parche sustituye únicamente esas ranuras. Conserva Pokémon, objetos y demás campos del torneo. La CLI comprueba el veto también en la tabla parcheada. Fuente del formato `upr-zx-referencia` local en `7f00eb8` y las dos ROM españolas. Las tablas especiales ajenas a este NARC y los regalos siguen pendientes de identificación.

## R-D06. Veto en las instalaciones de combate locales

`wl-rand-gen5-4` extiende el veto a las seis tablas locales de equipos fijos de 16 bytes por entrada. Cuatro corresponden al Torneo Mundial e incluyen los Pokémon de alquiler. Las otras sirven al Metro Batalla y al Rascacielos Negro o Cavernogal Blanco. Cada tabla usa un flujo propio. La sustitución evita duplicar un movimiento del mismo set y conserva especie, forma, objeto, naturaleza, campos restantes, tamaño e índice. El legado conserva sus propios parches.

Las tablas y offsets se confirmaron directamente en IRDS e IRES rev. 0 usando como referencia el [formato de instalaciones documentado por pokebw2](https://github.com/fuddlesworth/pokebw2/blob/cdfda02c671e9484bb762d6c4af3edc844ad9469/tools/data/facility_data.py). La comparación `audit-facilities-v4.json` registra 86 sustituciones por edición y confirma que las demás secciones del G5RP permanecen idénticas a v3 con la misma semilla. Quedan por identificar los sets de scripts especiales.

## R-D07. Coherencia de los diálogos de Ciudad Engobe

`wl-rand-gen5-5` incluye los doce argumentos de nombre del inicial que aún conservaban especies vanilla en el script 854. Cada grupo pertenece a la misma elección original y contiene únicamente argumentos de `WordSetPokeSpecies`. Se verificaron en las dos ROM y se contrastaron con el [script de Ciudad Engobe documentado por pokebw2](https://github.com/fuddlesworth/pokebw2/blob/cdfda02c671e9484bb762d6c4af3edc844ad9469/res/field/scripts/aspertia_city.s). `audit-dialogue-v5.json` verifica que todos los demás rangos de v4 permanecen idénticos para la misma seed. La recarga con v5 de una copia del checkpoint antiguo se hizo solo en QA para reproducir la despedida. En la aplicación, la partida guarda y conserva su G5RP inicial.

## EX-D01. Capacidad de parches anunciada por el runtime

`gen5 version --json` devuelve `romPatch: 1` en el fork; el launcher activa Randomlocke por ese campo. La comparación con `0.1.0+7b6e94e268` se mantiene solo para runtimes anteriores.

## EX-D02. Expansión: instalación propia, no parche por partida

Las especies >649, el tipo Hada y las mecánicas nuevas viven en código (tablas fijas, combate, guardado). Requieren una instalación expandida separada y recompilada una vez; vanilla y sus partidas no se tocan. Vía concreta pendiente del usuario (`PLAN_EXPANSION.md`). White2Upgrade no tiene licencia y parte de Blanco 2 inglés: solo referencia.

## EX-D03. Catálogo de referencia

Showdown (datos MIT del servidor, fijados por SHA-256) es la referencia versionada Gen IX del perfil expandido. El catálogo generado no se versiona; se regenera de forma determinista. Ninguna entrada pasa de DATA_ONLY sin un adaptador que la implemente y pruebas en juego. Las formas que dependen de Mega, Gigamax, Primigenia, Eternamax o Tera quedan BLOCKED.

## EX-D04. Sprites de especies nuevas

Fuente propuesta por el usuario (25/11/2026): PokeAPI/sprites `sprites/pokemon/versions/generation-v/black-white` (frente, espalda y variocolor, #001–#1025). Del #650 en adelante son sprites de la comunidad de Smogon (proyecto de sprites en estilo Gen V; créditos en el hilo y la hoja enlazados en el README de PokeAPI/sprites). El repositorio no tiene licencia explícita. Uso: solo local y personal, con créditos; nunca en Git, CI, ZIP ni releases. El launcher los descargaría al crear la instalación expandida, fijados por commit y hash. Antes de cualquier distribución pública hay que confirmar permiso con los autores.

## EX-D05 · Frontera NTR/TWL en el parche (25/11/2026)

Los archivos que crecen se mueven al relleno tras la región DSi, el único espacio grande libre (cientos de MiB frente a 202 KiB). Para que el SDK los lea, el parche G5RP puede cambiar los bytes 0x90–0x93 de la cabecera y gen5 los aplica solo a la copia en memoria (`romPatch: 2`). Alternativas descartadas: limitarse a 202 KiB (no caben nombres ni gráficos) o sustituir funciones del SDK en el runtime (más frágil por región). Riesgo: en modo DSi real la región TWL sí se usaría; gen5 ejecuta el juego como DS, así que no aplica.

## Relación entre la semilla y los objetos modernos · 26/11/2026

Los objetos nuevos se admiten por entradas activas de G5IT v1 y nombres existentes en la ROM expandida. Los números reservados sin efecto quedan fuera. El manifiesto guarda la huella `itemsSha256` y el adaptador comprueba la tabla y la capacidad 6 del runtime antes de abrir el guardado. Las partidas ya creadas sin esa huella conservan su ruta de carga.

`wl-rand-gen5-6` identifica las semillas nuevas expandidas. El perfil ordinario continúa con `wl-rand-gen5-5`. La Gema Hada usa el multiplicador de gemas de Gen V del motor actual. La modernización general de combate y las reglas abiertas de Rotom, fusiones, megas, bosses y evoluciones quedan sometidas al workflow vigente.

Las mentas de G5IT v2 cambian los modificadores de estadísticas y conservan la naturaleza original. El campo checksummed `PKM_PARAM_SPARE_WORD` identifica datos de expansión con la marca `0x4735` en los 16 bits altos. El byte bajo guarda naturaleza de estadísticas más uno. Se conservan los otros bits del campo y se rechaza el uso sobre un campo de otro formato. G5IT v1 mantiene sus efectos y textos originales para perfiles existentes. El manifiesto indica `itemsFormat: 2` para que el launcher requiera capacidad 8. [Referencia oficial de las mentas](https://swordshield.pokemon.com/en-us/gameplay/features-raise-pokemon/)

## Identidad de formas y semillas · 26/11/2026

`wl-rand-gen5-7` separa los flujos de habilidad, learnset y MT por el par de especie interna y forma almacenada. La fila personal se resuelve a partir de los datos de la ROM. Las variantes con fila propia participan en la asignación, mientras que el sorteo de especies para encuentros mantiene una entrada por especie base. Un traslado de la fila conserva la asignación. Se mantiene `wl-rand-gen5-5` para el perfil ordinario y los manifiestos existentes siguen cargando sus propios parches. La regla de movimientos de electrodomésticos de Rotom queda abierta.

## Identificadores de habilidad de 16 bits · 26/11/2026

El runtime con capacidad 9 acepta un mapa optativo `G5AB` v2. Cabecera de ocho bytes `47 35 41 42 02 00 00 00`, seguida de 257–65536 bytes, uno por ID. Cada byte identifica un manejador de Gen V o vale cero si no hay un manejador compartido. El mapa anterior conserva su formato y sus lecturas de un byte.

El Pokémon conserva el byte bajo original. El byte intermedio de `PKM_PARAM_SPARE_WORD` guarda el alto si la palabra lleva la marca de la expansión. Se conserva el modificador de menta. Los datos personales distribuyen los tres bytes altos en las posiciones 53–55, dentro del espacio que Gen V deja sin usar en la máscara de MT. Se comprobaron esas posiciones en las dos ROM originales. Las MT/MO originales siguen usando los bits 0–100, y el getter nativo omite los bytes de habilidad al devolver la última palabra de la máscara.

## Identidad del ataque y script visual · 26/11/2026

El runtime con capacidad 10 relaciona el script de cada movimiento ampliado con el original de Gen V por igualdad de bytes en el NARC que ya contiene el parche. Los movimientos conservan su ID en el motor de combate. La resolución se hace al cargar G5RP, y el ajuste visual se aplica tanto al camino inmediato como a la cola. Los perfiles existentes pueden usar el runtime actualizado con su parche original. Los perfiles nuevos declaran `expandedMoveAnimations` en el manifiesto cuando su catálogo contiene ataques ampliados. El adaptador comprueba esa capacidad antes de abrir el guardado.

El generador usa los scripts nativos de una fase y traslada por separado las interacciones soportadas de Showdown a los bits de Gen V. Desde el 02/12/2026, las animaciones donantes de los 275 ataques se aceptan para la primera versión. Las fases de carga y recarga y los efectos exclusivos requieren su propia implementación y pruebas.

### Mandíbula Dragón y filas de forma independientes

- Identificador oficial 263, nombre completo y textos de las fuentes fijadas. Su manejador modifica ×1,5 el Ataque o Ataque Especial usado en el daño de movimientos Dragón. Está sujeto a supresión por Bilis. Se reutiliza el cálculo de combate de Gen V y su redondeo final. El mapa G5AB usa cero como donante para ese ID. [Datos de habilidades de Pokémon Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts) · [Composición y redondeo de modificadores](https://github.com/smogon/pokemon-showdown/blob/master/sim/battle.ts)
- El manifiesto fija G5AB v2 y su SHA-256. El adaptador requiere capacidad 12 para estas partidas. Los perfiles que usan el mapa de 256 bytes conservan el arranque anterior. PW2Code referencia otro formato para los bytes altos y su megaevolución experimental depende de NitroKernel. Conservamos el formato G5AB verificado en las partidas del proyecto. [PW2Code](https://github.com/Paideieitor/PW2Code)
- Los índices de formas declaran filas propias a partir del final del intervalo de especies reservado. La RNG usa la identidad de especie y forma. El gráfico se resuelve con el índice original. El almacenamiento seguirá distinguiendo forma persistente de forma activa en combate. Los metadatos `battleOnly` y `requiredItem` son referencias para los disparadores, y la mega salvaje capturada sigue la regla del proyecto de permanecer como mega. [Formas en Pokémon Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/FORMES.md)

### Recursos gráficos de Boundless · 29/11/2026

La fuente se identifica por SHA-256 y las correspondencias usan especie nacional e identidad canónica. El número de forma solo se usa dentro de la tabla a la que pertenece. Los parches animados se producen localmente. Se almacena una pista de planos 4bpp por vista y el motor actualiza la textura de cada sprite sin cargar los fotogramas en el heap de Nintendo DS. El juego conserva el control de la paleta y las transformaciones. La importación abarca las especies base de la expansión. Las formas requieren confirmar las correspondencias canónicas con la versión de destino.

### Objetos y tienda de megapiedras · 01/12/2026

La decisión de precio y tienda que documentó Claude sigue vigente. Las 92 megapiedras y los 17 Discos se venden a 5 000 ₽ en las tiendas 22, 20 y 21, por ese orden hasta llenar sus listas. Esta revisión solo cambia gráficos. Se usa una tabla de sustitución G5IO dentro del parche que crea el launcher a partir de la copia local de Boundless. Se mantiene la tabla G5IT instalada junto a la expansión.
## 02/12/2026 · Animaciones de movimientos y prioridades de cierre

Las animaciones propias de los movimientos modernos quedan **APLAZADAS POR DECISIÓN DEL USUARIO**. La primera versión de la expansión conserva las animaciones donantes de quinta generación de los 275 movimientos incorporados. La lógica y los efectos completos de cada movimiento siguen siendo requisitos de cierre. La QA visual de esta versión comprueba que las animaciones donantes se reproducen correctamente y que el turno continúa.

Se conservan los 119 recursos B2MA validados, los 113 enlaces del banco de Boundless, los extractores, los inventarios y la investigación técnica para una futura actualización audiovisual. Los sprites animados, megaformas, iconos y gritos ya incorporados siguen formando parte de la expansión.

El plan conserva el [orden del cierre V2](PLAN_EXPANSION.md#prioridades-del-cierre-v2-del-02122026). El alcance actualizado figura en el [workflow 1.0](PLAN_EXPANSION.md#workflow-vigente-de-la-versión-10).

## 03/12/2026 · Objetos fuera de la tabla nativa

G5IT v4 declara objetos compatibles con el bolsillo y el flujo de uso de un objeto nativo. El ID propio conserva su fila de datos, texto, icono, cantidad y persistencia. El máximo de esta etapa es 671, el último bit del Espacio Libre ya serializado. El launcher exige capacidad 106 para las partidas v4 y mantiene los requisitos de las tablas anteriores.

Crêpe Luminalia es el objeto 639. Los 350 ₽ y las listas básicas de compra pertenecen al paquete de QA. El script de preparación habitual sigue generando los paquetes ya aprobados. El icono se prepara desde la copia local de Boundless y su redistribución requiere verificar los permisos de la fuente gráfica. [Inventario](INVENTARIO_OBJETOS.md)

## 03/12/2026 · Catálogos de objetos ampliados

Los IDs de Galleta Yantra, Malasada Maxi y Rokikos son 640–642, con un donante de efectos común. Se conserva G5IT v4 y capacidad 106. Los paquetes nuevos se activan encima de los datos ya instalados de la misma edición y preservan el parche de los perfiles anteriores. El manifiesto de generación y los JSON compartidos con semilla fijan la huella SHA-256 de los objetos. Los presets sin semilla siguen siendo reutilizables con otros catálogos.

Se usan PNG de referencia de PokéSprite para preparar el lote local. La paleta de Rokikos reduce un solo matiz de 12 píxeles al color vecino en BGR555. Los precios se tomaron del catálogo fijado y se comprobaron en tiendas de QA. La ruta de distribución y el surtido de producción se conservan. [Créditos](CREDITOS_SPRITES.md#iconos-del-lote-de-curativos)

## 03/12/2026 · G5IT v5 y Gen5 107

Para superar 671 no se amplía el mapa del Espacio Libre ni se reutiliza espacio del guardado. Los objetos por encima de 671 viven solo en su bolsillo y el menú no ofrece moverlos al Bolsillo extra. Así se conservan el bloque de bolsa, sus checksums y la compatibilidad de los guardados de 105 y 106. La capacidad sube a 107 por el gancho 124 y el cambio de límites; las partidas v4 siguen funcionando con 107. Una expansión v3 o v4 pasa a v5 con `widen-items`, que solo amplía la tabla de bolsillos de combate y cambia la versión. Las semillas existentes conservan su parche y su huella de objetos.

## 03/12/2026 · Energía Potenciadora (Provisional)

El nombre completo no cabe en 16 caracteres, así que se usa «E. Potenciadora». Donante Piedra Eterna, porque no tiene efecto en combate ni fuera. Precio 0 y fuera de tiendas hasta decidir cómo se obtiene. El icono viene de Boundless (miembros 1235 y 1236, comprobados por SHA) y solo se usa en local hasta confirmar el permiso de redistribución. Todo esto queda pendiente de la decisión del usuario.
## 03/12/2026 · Caramelos Exp. (Provisional)

Un único sistema para los cinco tamaños: el tipo de la fila G5IT fija los puntos y el runtime aplica las reglas de experiencia, movimientos y evolución del Caramelo Raro. No se añade ninguna restricción del Level Cap, que sigue informativo. Nombres «Caramelo Exp. XS» a «XL». Precios 20, 240, 1000, 3000 y 10 000, sin tienda hasta decidir cómo se obtienen. Comparten el icono del Caramelo Raro porque no hay arte propio con permiso. Todo esto queda pendiente de la decisión del usuario.

## 03/12/2026 · Mochis (Provisional)

Los mochis de estadística reutilizan la regla nativa de las plumas en lugar de la de Gen IX: suben 10 puntos hasta 255 por estadística y 510 en total. Copiar el tope de 252 obligaría a tocar el código nativo de los puntos de base y cambiaría también las plumas, así que se deja la desviación documentada. Precio 9800 ₽ como las vitaminas, iconos de las vitaminas y sin tienda hasta decidir la obtención. Las chapas quedan Aplazadas: el entrenamiento extremo cambia los IV y su forma en este port es una decisión de diseño pendiente del usuario.

## 03/12/2026 · IDs de equipables y venta de semillas

El catálogo combinado conserva Energía Potenciadora, caramelos y mochis en 643–655. Los siete equipables se añaden en 656–662 y las cuatro semillas de campo en 663–666. Los IDs 643–649 del antiguo paquete de equipables quedan ligados a aquel fixture.

Las semillas entran en la aleatorización de objetos del suelo y equipados. Se omiten en la selección de tiendas hasta fijar un precio. Los iconos de Boundless se generan desde una copia local. Su redistribución, los precios personalizados y la ubicación en tiendas requieren una decisión del usuario.

## 04/12/2026 · Captura y compatibilidad Gen5 132

Se mantiene la pantalla de primera captura. La huella usa el marcador nativo mientras falte un recurso propio. Los vistos y capturados ampliados se vinculan al cierre del banco en el espacio libre del mismo guardado. Se requiere Gen5 132 para jugar partidas con especies de la expansión, incluso con un manifiesto de semilla anterior. Los parches G5RP y las tablas G5IT existentes sirven con el runtime actualizado. [Pruebas](TESTS.md#captura-y-registro-ampliado-gen5-132)

## Última Palabra en Gen5 136

La retirada sigue las reglas desde la séptima generación. Si se impiden las dos bajadas, o las dos características ya están en el límite correspondiente, el usuario permanece en su plaza. Una sola bajada válida permite iniciar el relevo cuando hay un sustituto. Espejo Mágico aplica el efecto al atacante original y el Pokémon que refleja ejecuta el relevo. Mochila Escape queda excluida de esa resolución, incluido el caso reflejado. [Referencia de Última Palabra](https://bulbapedia.bulbagarden.net/wiki/Parting_Shot) · [Referencia de Mochila Escape](https://bulbapedia.bulbagarden.net/wiki/Eject_Pack)

## 05/12/2026 · Equipables de forma y compatibilidad

Las formas coronadas usan el efecto del objeto al entrar en combate. La sustitución de Cabeza de Hierro dura mientras está coronado. Los PP gastados se reflejan en la plaza del movimiento guardado. G5IT conserva su formato y requiere Gen5 137 para estos dos objetos. Los perfiles anteriores mantienen su parche y su catálogo. El precio cero los excluye de las tiendas aleatorias hasta decidir el precio y el surtido del proyecto. [Pruebas](TESTS.md#formas-coronadas-en-gen5-137)

La Máscara Turquesa identifica la forma por defecto de Ogerpon. Por decisión del usuario, el objeto narrativo queda excluido. Turquesa sigue siendo la forma predeterminada si Ogerpon carece de Fuente, Horno y Cimiento. El alcance del inventario pasa de 225 a 224 identidades activas. Fuente, Horno y Cimiento son las tres máscaras equipables con efecto de forma y potencia verificado en la referencia. [Inventario](INVENTARIO_OBJETOS.md#máscaras-de-ogerpon-en-gen5-138) · [Referencia](https://bulbapedia.bulbagarden.net/wiki/Ogerpon)

## Confites y formas de Alcremie (Gen5 139)

Se adopta la evolución por Piedra Día de Pokémon Añil. Su copia local define el método `SHINYSTONE` y calcula la crema por `personalID % 9`. El orden de decoraciones sigue sus filas y sus PNG, contrastados con las identidades de los Confites. El ejemplar sin Confite evoluciona a Vainilla con Fresa. Con un Confite equipado, su ID fija la decoración y se consume al evolucionar. Los siete objetos quedan sin precio de tienda. [Milcery en Pokémon Añil](https://wikipokemonanil.com/pokemon/milcery.html) · [Formas de Alcremie](https://www.wikidex.net/wiki/Alcremie)


## 06/12/2026 · Alcance aprobado para Gen5 Expansion 1.0

La primera versión exige completar una Randomlocke con toda la expansión en ambas ediciones y poder combatir en el juego contra un amigo por Internet en individuales y dobles. El combate privado conserva ambos guardados y verifica que las versiones sean compatibles. Incluye las especies, habilidades, movimientos, objetos, formas y megas ya aprobados, Level Cap, entrenadores, bosses e integración gráfica. Se conserva la decisión previa del Level Cap informativo. Las decisiones de balance y progresión pendientes siguen abiertas.

Se aplazan el Dualocke completo, sincronización de capturas, SoulLink, rutas compartidas, equipo rival en tiempo real, ruleta, reglas multijugador automáticas, animaciones propias de movimientos y Chapa Plateada. Sus implementaciones y documentación se mantienen en el proyecto. El catálogo de la fase 05 sigue en 224 entradas activas. La validación integral incluye varias semillas, progresión completa, postgame, partidas anteriores y desconexiones entre dos jugadores. [Workflow vigente y backlog](PLAN_EXPANSION.md#workflow-vigente-de-la-versión-10)

## 06/12/2026 · Prioridad funcional de la primera versión

Los iconos provisionales que funcionan permanecen en la primera versión hasta disponer de recursos definitivos reutilizables. La siguiente prueba de multijugador es un combate individual privado entre dos instancias locales con el motor original. El intercambio entre jugadores se puede aplazar cuando las evoluciones correspondientes disponen de una vía alternativa ya aprobada. Saquito Fragante y Dulce de Nata conservan su método equipado. El Cordón Unión aprobado tiene su propio catálogo y su alcance actual no incluye esas dos especies. [Inventario](INVENTARIO_OBJETOS.md) · [Combate privado](COMBATE_PRIVADO.md)

## 07/12/2026 · Evoluciones sin intercambio de la candidata

Se conservan las evoluciones originales de los paquetes y se añaden rutas de aventura sin enlace. Los niveles de las ramas con intercambio y de las que antes dependían de un movimiento salen de Pokémon Añil 4.14.0. Roca del Rey funciona de día al subir de nivel con Poliwhirl o Slowpoke de Kanto. Clamperl puede llegar a Huntail al nivel 40 o a Gorebyss mediante Piedra Agua. Spritzee y Swirlix evolucionan al nivel 27 o al subir de nivel con su objeto correspondiente equipado, que se consume. [Pokémon Añil · Spritzee](https://wikipokemonanil.com/pokemon/spritzee.html) · [Swirlix](https://wikipokemonanil.com/pokemon/swirlix.html) · [Poliwhirl](https://wikipokemonanil.com/pokemon/poliwhirl.html) · [Clamperl](https://wikipokemonanil.com/pokemon/clamperl.html)

Poipole mantiene el requisito de conocer Pulso Dragón. La compatibilidad con el tutor de Pueblo Chamota se añade al cargar las tablas del paquete y se mantiene con movimientos aleatorios. Los cambios se aplican en memoria en las dos ediciones españolas con expansión. No cambian el formato del guardado ni las huellas de las semillas. [Evolución y aprendizaje de Poipole](https://bulbapedia.bulbagarden.net/wiki/Poipole_(Pok%C3%A9mon)/Generation_VII_learnset) · [Pruebas](TESTS.md#candidata-privada-de-gen5-expansion)

Caos 24 no contiene Cordón Unión en las tablas de suelo y objetos salvajes auditadas, y el objeto está excluido de tiendas aleatorias por carecer de precio de tienda. Se conserva el uso del Cordón y se añaden los niveles de Pokémon Añil para esas ocho ramas. Kadabra, Machoke, Graveler, Haunter y Gurdurr evolucionan al 45, Boldore al 40, Phantump al 38 y Pumpkaboo al 37. Las rutas por objeto y por intercambio siguen disponibles. [Kadabra](https://wikipokemonanil.com/pokemon/kadabra.html) · [Boldore](https://wikipokemonanil.com/pokemon/boldore.html) · [Phantump](https://wikipokemonanil.com/pokemon/phantump.html) · [Pumpkaboo](https://wikipokemonanil.com/pokemon/pumpkaboo.html)

## 07/12/2026 · Recompensas de entrenadores y NPC

El algoritmo `wl-rand-gen5-8` aplica «Regalos y premios» a las entregas con objeto fijo y guion comprobado de Blanco 2 y Negro 2 españoles. Las dos ramas del mismo regalo usan el mismo resultado. La clasificación de objetos clave se lee del cartucho original, porque la expansión reutiliza algunos IDs. Las MO se conservan. Con «MT como objetos» activado, una sola permutación reparte las MT de suelo y de regalos, manteniendo las repeticiones y las identidades disponibles. En este cambio siguen pendientes los premios calculados por eventos especiales y los intercambios con NPC. Las partidas anteriores conservan su propio G5RP y reproducen su semilla si «Regalos y premios» está desactivado.

## 08/12/2026 · Creador con paridad de ZX 4.6.1

Las opciones de Universal Pokémon Randomizer ZX 4.6.1 se reimplementan sin copiar su código (GPL-3). El clon `..\upr-zx-referencia` solo sirve para conocer opciones, disposición y el formato de los ajustes. Toda configuración que use una opción nueva o un modo nuevo genera con `wl-rand-gen5-10`. Las configuraciones anteriores conservan su algoritmo y su parche, y ninguna partida se regenera. Cada opción nueva usa su propio flujo de la semilla.

Las opciones que necesitan datos sin localizar (estáticos, intercambios, movimientos de MT y tutores, recogida) o cambios en el código del juego (texto instantáneo, tabla de tipos, Pokédex Nacional, correr, modo difícil, música) se muestran desactivadas y marcadas como sin soporte. «Equilibrar precios» queda fuera a propósito porque los precios están pendientes de decisión. Las clases de jefes, importantes y de la Liga salen de la lista de clases de pokebw2. [Paridad](PARIDAD_RANDOMIZADOR_ZX.md)

El importador traduce los ajustes de ZX 4.6.1 al esquema propio y lista lo que no importa. No promete el mismo resultado que ZX con la misma semilla.

Los encuentros dinámicos no se combinan con los modos de ZX que reparten especies en la tabla fija (por hueco, por zona, atrápalos a todos, zonas por tipo).

## 09/12/2026 · Beta 2 Hotfix 1

- **La migración solo cambia los movimientos de los entrenadores.** Las partidas `wl-rand-gen5-10` con «Mejores movimientos» se actualizan una vez, antes de jugar. Es versionada, tiene copia de seguridad y verificación, y no regenera nada. El guardado no se toca.
- **Reparar el Mapa es opcional.** El launcher nunca cambia por su cuenta los objetos de una partida existente. Las Randomlockes conservan su `objetos.bin`.
- **La expansión se distribuye como receta.** No se distribuyen los `.g5rp`: la receta se reconstruye con la ROM del jugador y no contiene datos del cartucho. Sí contiene gráficos de terceros, así que publicarla es decisión de Markel. No se ha alojado nada.
- **La instalación automática sustituye el paquete activo** por una generación nueva y conserva las anteriores. No fusiona tablas de objetos: ninguna partida existente lee la expansión activa.
- **Los paquetes con colisiones de objetos de la historia se rechazan** al generar y al activar (139 y anteriores).
- **El hotfix lleva la versión 1.1.0-beta.2.1.** Es mayor que beta.2 y menor que beta.3 para el updater. Su nombre es «Gen5 Expansion 1.0 Beta 2 Hotfix 1».
- **Robasombra en Gen V.** No hay «atraviesa Sustituto»: el robo se hace, pero el daño lo recibe el sustituto. Las bajadas del objetivo no se roban.

## 09/12/2026 · Erronka Ports

- **Un solo ejecutable con Gen5 enlazado y el juego en otro proceso** (opción A de cuatro; ver [arquitectura](../../ARQUITECTURA_ERRONKA_PORTS.md#integración-de-gen5-opciones-estudiadas)). Un fallo del juego no cierra el launcher. El `game.dll` de cada instalación sigue siendo un componente interno: se compila con la ROM del jugador y no se puede distribuir.
- **Los datos no se mueven.** Las carpetas siguen llamándose `WiiLauncher`; cambiar el nombre visible no justifica mover partidas, ROM ni instalaciones.
- **El repositorio y `kAppId` no cambian** sin que Markel lo decida.
- **La ruta `wii-launcher.exe` del manifiesto significa «el ejecutable principal».** El updater de la Beta 2 solo acepta esa ruta y rechaza las desconocidas; el nuevo la escribe como `erronka-ports.exe`. Así una sola Release sirve a la Beta 2 y a Erronka Ports.
- **Puente en vez de paso manual.** El binario nuevo, si se ejecuta como `wii-launcher.exe`, coloca `erronka-ports.exe` y espera su señal de salud; Erronka Ports redirige los accesos directos y retira el exe antiguo. Si un acceso directo no se puede cambiar, `wii-launcher.exe` se queda como puente.
- **Nombre visible:** «Erronka Ports — Gen5 Expansion Beta 2 Hotfix 1» para este candidato; la versión del updater sigue siendo 1.1.0-beta.2.1.
- **Licencias en `LICENCIAS.txt`.** Con Gen5 dentro del exe hay que acompañarlo de las licencias de Rust; el updater solo transporta `LICENCIAS.txt`, así que lleva los textos completos.
- **Movimientos aplazados.** No se hacen auditorías nuevas de movimientos, habilidades o combate ni especies nuevas en este hotfix.

## D11. Editor de partidas propio en lugar de PKHeX

Erronka Ports integra un editor de partidas de Blanco 2 / Negro 2 escrito en C++ (`pokemon/savedit`) en vez de lanzar
`PKHeX.exe` o incrustar PKHeX.Core. PKHeX (GPL-3.0, `26.12.02`/`2a98ea6`) solo se leyó como referencia del formato; no se
copia ni se enlaza código. Así no hace falta .NET ni un segundo programa y la licencia de Erronka Ports no cambia.
El editor usa el catálogo de cada partida (ROM de la instalación + parche y tablas de la Randomlocke), escribe solo al
guardar, con copia previa, juego cerrado y sustitución atómica, y conserva byte a byte todo lo que no se edita.
Detalle en [INTEGRACION_PKHEX](INTEGRACION_PKHEX.md).
