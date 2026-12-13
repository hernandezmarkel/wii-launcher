# QA de la interfaz Pokémon V3

## BUG-06 · Habilidad de combate · 13/12/2026

La beta.3.4 mostraba Mar Llamas en ambas ediciones tras el cambio a Herbívoro en el motor. Gen5 `f76dcd3bfc` verifica nombre, descripción y multiplicador, incluida la habilidad 263 de 16 bits. Las copias aisladas confirman restauración de la forma y la habilidad de origen, persistencia de la mega permanente, habilidades copiadas o sustituidas y la conservación de la identidad al aplicar Bilis. Rust dio 259 aprobadas con 6 ignoradas. CTest aprobó 7 de 7 suites. [Cobertura por edición y escenarios](QA_HOTFIX_MEGA_ABILITY.md).

## Hotfix PWT Fayenza · 12/12/2026

La beta.3.3 reprodujo el cierre del PWT en las ediciones españolas. Gen5 `39ba835657` completó las tres rondas, el regreso al vestíbulo, el evento posterior y guardar/recargar en las dos ediciones. Se comprobaron los dos bancos de guardado y los hashes de los archivos fuente. Rust dio 259 aprobadas con 6 ignoradas. CTest aprobó 7 de 7 suites. [Escenarios, trazas y comandos](QA_HOTFIX_PWT_FAYENZA.md).

Ejecución local del 24/11/2026 en Windows x64, Intel Iris Xe, MinGW 15.2 y SDL3 3.4.16. Código `12b99f9`. Matrices de referencia [UI01–UI10](plan/WORKFLOW_SOL_INTERFAZ.md) y [U11–U24](plan/MATRIZ_QA_UI.md). Los resultados se limitan al modelo, aplicación y escenarios declarados para cada caso.

## Evidencia y comandos

- `cmake --build build-pokemon --parallel 3` y `cmake --build build-pokemon-dev --parallel 3` pasan sin diagnósticos del nuevo código. El launcher y sus pruebas se compilan sin ejecutar ports.
- `ctest --test-dir build-pokemon --output-on-failure` y, por separado, `ctest --test-dir build-pokemon-dev --output-on-failure` dan 3/3 cada uno. Las pruebas existentes de salas y mods chocaron al ejecutar ambas suites concurrentemente. La repetición secuencial de ambos builds pasó. Registros locales en `build-pokemon/qa/ctest-normal.txt` y `ctest-dev.txt`.
- `tools/prueba-pokemon-ui.ps1` produce 15 PNG/BMP en `build-pokemon/qa/ca26dcde-83e2-4c1d-8996-d92dbc23ade2/`. Render 1120×700, 1400×875, 1680×1050 y ventana mínima 900×580. Las escalas se fuerzan con `WL_SCALE`, por lo que representan la escala interna del launcher.
- Recorrido nativo con teclado y ratón, separado del smoke sin pantalla. Tab enfoca Volver en la ficha y Enter abre Biblioteca. Inspección de Blanco 2 y Negro 2, confirmación e instalación sintética. Detectados y corregidos el recorte de acciones tras la inspección y el tamaño del diálogo. Confirmada la corrección en Negro 2. Se activó el tema claro en un perfil aislado.
- Recorrido Dualocke con el fixture de amigos. Semilla propia generada, invitación pendiente, controles bloqueados durante la espera, aceptación doble y cambio de 3 frente a 2 observado en Progreso. Conflicto con dos revisiones, copia de ambas, confirmación explícita y copia manual de Dualocke con aprobación del rival antes de habilitar Restaurar.
- Auditoría local `tools/comprobar-publicable.sh` y `git diff ac4aa3f HEAD --check`. Control binario con `strings`: `--pokemon-preview`, `Brote Prisma` y `fixture-ambar` están ausentes de la variante normal y presentes en la de QA.

## Matriz UI01–UI10

| ID | Estado | Evidencia |
|---|---|---|
| UI01 | PASS | Biblioteca y fichas, nueve ediciones y dos pilotos. Las siete futuras sólo informan disponibilidad. CTest verifica los nueve IDs y pilotos. |
| UI02 | PASS | Ventana real con inspección de cada fixture. CTest prueba edición incorrecta, mensaje de rechazo y aislamiento. La selección de archivo y el arrastre están cableados a la misma inspección. |
| UI03 | PASS | Modal y progreso indeterminado observados en ventana. CTest prueba instalación y actualización, progreso inválido, cancelación, error, reintento y Ready final del fixture. |
| UI04 | PASS | CTest prueba Started/Closing/Exited, doble operación, otro ID y eventos obsoletos. |
| UI05 | PASS | Render normal sin marca de demostración. Adaptador ausente y capacidades vacías. Comprobación del binario normal sin fixtures ni CLI de prueba. |
| UI06 | PASS | Escalas internas 100/125/150 %, ventana mínima con scroll, foco visible y Tab/Enter en ventana. Físicamente no se probó mando ni cambio de DPI entre monitores. |
| UI07 | PASS | Pantallas DS en el render, CTest para duplicados de controles, revisión de claves y operaciones de fixture. Guardados de demostración sólo en memoria. |
| UI08 | PASS | CTest de launcher y cuentas en ambas variantes. Capturas de Wii, login y mods. No se ejecutan los juegos. |
| UI09 | PASS | Cobertura de los modelos C++ con `wl_pokemon_tests`; documento de CLI y fases verificados. |
| UI10 | PASS | Auditoría de árbol rastreado, verificación de binarios y ausencia de operaciones remotas. |

## Matriz U11–U24

| ID | Estado | Evidencia |
|---|---|---|
| U11 | PASS | Render de Inicio y Biblioteca, parejas, Platino, buscar, disponibilidad y acciones de favoritos/continuar en el flujo de partidas. |
| U12 | PASS | CTest prueba un hueco activo por edición y modalidad, rivales distintos, colisión y copia desvinculada. Render de partidas y nueva configuración en la app. |
| U13 | PASS | Render básico y avanzado. CTest ejecuta las mismas rutinas de import/export del editor, semilla opcional en JSON, esquemas y borradores inválidos. |
| U14 | PASS | CTest con catálogo sintético para generaciones, exclusiones y BST vacío/contradictorio. UI presenta exclusiones y los invariantes OHKO/Superguarda. Confirmación del pool del motor pendiente. |
| U15 | PASS | Ventana de creación, generación de semilla y doble aceptación local observadas. CTest cubre revisiones, invitación expirada, familias, seeds distintas y reaceptación. |
| U16 | PASS | Bloqueo visual 3 frente a 2. CTest para 2 frente a 2, oficial pendiente y última revisión offline. Restricción del juego pendiente del motor. |
| U17 | PASS | Render PvP e instrucciones in-game. CTest para tamaño, dobles, interrupción e idempotencia. Conexión, consumibles y cap compartido se verifican con el motor. |
| U18 | PASS | Render de perfil con seis huecos. CTest de intersección, capturas, cementerio, stats y snapshots históricos. Autorización de servidor pendiente. |
| U19 | PASS | UI de comparativa, medallas, capturas y cementerio. Fixtures fechados y CTest excluye bajas PvP. Sin cronología general. |
| U20 | PASS | Diferencias de manifest y seeds separadas en CTest. Conflicto sintético recorrido, con copia de dos revisiones y elección explícita. Sin guardados reales. |
| U21 | PASS | Modelos de archivo y copia inactiva comprobados. Se recorrió copia manual de Dualocke, bloqueo, solicitud y autorización antes de habilitar restauración de muestra. Cambio de PC real pendiente del proveedor. |
| U22 | BLOCKED | Tema oscuro y claro, escalas, foco, ventana mínima y preferencia del sistema observados. Las animaciones estaban deshabilitadas por Windows. Queda validar el movimiento completo, las variantes regionales en un recorrido y audio audible. |
| U23 | PASS | CTest de consentimiento, ubicación/actividad y datos stale. Se comprobaron el fixture aislado y la auditoría Git. No hay conexión Discord ni Supabase de Pokémon en las pruebas. |
| U24 | PASS | Documento de entrega, contrato y SHA, reproducción de QA, regresiones Wii y tickets del relevo registrados. |

La puerta visual sigue abierta. Quedan U22 y la revisión del usuario, más el QA del port real cuando se conecte el proveedor. El [QA del motor](plan/MATRIZ_QA.md) conserva sus criterios independientes.

## QA del port (Claude)

Entorno: Windows 11 Pro 26300, i5-1334U (12 hilos), Iris Xe, 16 GB. gen5 `0.1.0+a0ede91dc6`. Rust 1.100.0 GNU, MinGW 15.2. Evidencia local (fuera de Git) en `%LOCALAPPDATA%\Gen5Toolchain\qa\` (`runs\<fecha>-<escenario>\` con `report.txt`, `summary.json` y capturas). Smoke: `tools/pokemon-smoke.ps1`; replays en `tools/pokemon-replays/`.

ROM locales (copias de los cartuchos del usuario, no versionadas):

| Edición | Código | Rev. | CRC32 | SHA-256 | Soporte gen5 |
|---|---|---|---|---|---|
| Blanco 2 (España) | IRDS | 0 | EA70C572 | 1B0243FD…8ED7C360 | experimental |
| Negro 2 (España) | IRES | 0 | 06CE7DD3 | 87FFDB8E…080A98BC | experimental |

| ID | Edición | Estado | Evidencia |
|---|---|---|---|
| A01 | — | PASS | `cargo build --release --locked` exit 0, 231 s en frío. `cargo test --release --locked -- --test-threads=1`: 172 PASS, 6 ignorados (requieren ROM inglesa). |
| A02 | B2 y W2 | PASS | `gen5 inspect`: IRDS → `pokemon-white-2`, IRES → `pokemon-black-2`, rev. 0, `experimental`. El adapter rechaza la ROM de la otra edición (prueba sintética). |
| A03 | — | PASS (sintético) | ROM inválida, juego no Gen V y edición cruzada con `fake_gen5`. No se probó una ROM real truncada. |
| A04 | B2 y W2 | PASS | `gen5 install` exit 0: W2 303 s, B2 321 s (sin otra carga en el equipo salvo un smoke corto), 1,2 GB cada una. Ruta Unicode y espacios solo con `fake_gen5`. |
| A05 | — | PASS (sintético) | Cancelación por stdin y reintento con `fake_gen5`. Pendiente con gen5 real. |
| A06 | B2 y W2 | PASS | Reinstalar sobre una instalación existente: 10–11 s. Cambio real de versión de gen5 (a0ede91 → d8f4c73): el launcher mostró «Actualizar port», el usuario actualizó desde la UI y `status` quedó `ready` con el guardado intacto. |
| G01 | W2 | PASS (smoke) | `w2-baseline` 2300 fotogramas: Juniper «¡Hooola! ¿Qué tal?» con acentos correctos. `intro-es.inputs` 13200: teclado de nombre en español (Á É Í…), llegada a Ciudad Engobe con 3D y diálogo «¿Diga? ¿Sí? ¿Quién es?». Intro inglesa de upstream se desincroniza (textos más largos). |
| G01 | B2 | PASS (smoke) | Mismo replay `intro-es.inputs` 13200 en Negro 2: mismo recorrido y escena final. Prueba independiente de la de W2. |
| G02 | W2 | PASS (humano) | El usuario jugó en ventana desde el launcher: introducción, elección de Tepig y primer combate con el rival, sin bloqueos (24/11, gen5 d8f4c73). El bucle con el checkpoint inglés queda sin explicar pero no aparece en una partida real española. Save local de después del combate en `qaixtureswhite2-es	ras-primer-combate` (fuera de Git). |
| G02 | B2 | BLOCKED | Sin save ni replay de Negro 2. |
| R02 | B2 | PASS parcial | Ajustes del launcher (apilada, ventana, escala 2) escritos en `pc-settings.json` y aceptados por gen5 al abrir Negro 2. Sin revisión visual de la ventana ni del táctil. |
| U02 | — | PASS parcial | «Copiar diagnóstico local» incluye edición, estado, código/revisión/CRC de la ROM, soporte, último mensaje y carpeta de registros, sin rutas personales. Formulario en [BETA_TESTERS](BETA_TESTERS.md). Sin prueba en ventana. |
| L01 | B2 y W2 | PASS (adapter) | `wl_pokemon_gen5_tests --real`: snapshot, inspección, instalación verificada, snapshot Ready al relanzar, Play abre la ventana del juego con guardado en `<saves>\<edición>\qa`, cierre forzado → Ready. Falta el recorrido manual en la UI. |
| U01 | — | PASS | Pruebas de contrato con `fake_gen5` en ctest y flujo real anterior. Sin mock en el binario normal. |
| L03 | — | PASS (pruebas) | `ctest --test-dir build-pokemon` 4/4. No se ejecutaron los juegos Wii. |
| I01 | B2 y W2 | PASS parcial | Textos, acentos, ¿ ¡ y teclado de nombre en español correctos en la introducción. Progresión más allá de Ciudad Engobe sin probar. |
| P01 | B2 y W2 | PASS parcial | Build gen5 231 s en frío; instalación W2 303 s, B2 321 s; reinstalación sobre una existente 10–11 s. Headless de 13200 fotogramas (intro): B2 1,9 ms de juego + 0,1 ms 3D por fotograma, 137 fotogramas por encima de 16,7 ms (pico 233 ms en carga). W2 3,3 ms + 0,7 ms, 464 por encima, pero se ejecutó a la vez que la compilación de B2: repetir sin carga. Sin medida en ventana. |
| R02b | W2 | FAIL → arreglo pendiente de confirmar | Informe del usuario: tras elegir a Tepig, «¿Qué mote quieres ponerle a Tepig?» con la pantalla inferior escondida en pantalla única. Espacio la muestra (solución temporal). Arreglo `d8f4c73` en gen5-recomp; prueba unitaria PASS, sin prueba en ventana. |
| S01–S04, B01–B04, R01, R03–R05, P02–P03, G03–G07 | — | NOT RUN / BLOCKED | Sin saves del usuario ni replays en español; R02–R04 requieren revisión en ventana. |

## QA del randomizador (Claude)

Rama `claude-markel/pokemon-bw2-randomizer`; gen5 `0.1.0+7b6e94e268`. Comando de datos: `build-pokemon\wl_pokemon_rand.exe generate <rom> <edición> <semilla> <preset> [salida.g5rp]` (genera dos veces, compara y escanea el resultado parcheado). Evidencia local en `%LOCALAPPDATA%\Gen5Toolchain\qa\random\` y `qa\runs\`.

| ID | Tipo | Estado | Evidencia |
|---|---|---|---|
| T01 | R | PASS parcial | `rom.nds` de la instalación intacto (SHA-256 1B0243FD…); las partidas normales no reciben parche (`GEN5_ROM_PATCH` vacío, prueba con `fake_gen5`). Guardar y recargar con parche: NOT RUN. |
| T02 | S/D | PASS | Misma ROM, configuración y semilla → mismo parche y manifest (12 combinaciones, ambas ediciones). |
| T03 | S/D | PASS | Semillas `prueba-1` y `prueba-2` dan parches distintos en los tres presets y ambas ediciones. |
| T04 | S | PASS | PRNG SHA-256 + xoshiro256**, sin reloj, locale ni orden de contenedores hash (`wl_pokemon_rand_tests`). |
| T05 | D/R | PASS datos, BLOCKED real | Script 854 escrito en las 9 posiciones, verificadas antes de escribir; gráficos de la caja sustituidos. Falta verlo en partida. |
| T06 | D/R | PASS datos, BLOCKED real | 5276 huecos y 238 especies sustituidas; niveles y métodos conservados. |
| T07, T09 | D | PASS datos | 708 entradas con habilidades nuevas; por familia con «Conservar habilidad». |
| T08 | S/D | PASS | 0 Superguarda tras escaneo con el veto activo (también en el hueco oculto). |
| T10, T11 | D | PASS datos | 9993 movimientos por nivel; MT aleatorias con las MO intactas. |
| T12 | D | PASS | 0 OHKO en movimientos por nivel, huevo y equipos fijos de entrenador (por efecto de Guillotina, Perforador, Fisura y Frío Polar); se retiraron 52, 12 y 10. Movimientos que invocan otros (Metrónomo…): no filtrados, documentado. |
| T13 | R | NOT RUN | Combate real con NPC. |
| T14 | D | PASS datos | 1808 Pokémon de entrenador; tamaño mínimo por formato; jefes conservan tamaño con «Restringir jefes». |
| T15 | D | PASS datos | 574 objetos del suelo; MT barajadas entre sí; MO y objetos clave nunca se tocan; tiendas de MT y básicas intactas. |
| T16 | S/D | PASS | Estadísticas, tipos y evoluciones no se escriben (solo habilidades, MT y objetos del archivo personal). |
| T17 | S | PASS | Pool vacío o BST contradictorio rechazados por `validate` y por el generador, sin relajar filtros. |
| T18 | S/U | PASS | Gen VI–IX deshabilitadas en la base; tablas de generación hasta 1025 sin tope en el catálogo. |
| T19, T20 | U | PASS (Sol) | Presets, borradores e importación de Sol; ahora con catálogo real y opciones sin soporte deshabilitadas. |
| T21 | R/U | PASS | UI real aislada: Partidas → Nueva → Randomlocke → Generar semilla → Crear Randomlocke: aparece `random-…/random/{run.g5rp,run.json}` y la partida activa; «Continuar partida» abrió gen5 con el parche (manifest y hash verificados). |
| T22 | R | PASS parcial | Carpeta y parche por partida; la normal sigue en `principal`; la lista sobrevive al reinicio. |
| T23 | S/R | PASS parcial | Publicación con staging y rename; un fallo de escritura borra el staging. No se ofrece cancelar (0,1 s). |
| T24 | R | PASS | Una sola operación por edición: no se lanza otra con el juego abierto. |
| T25 | D/R | PASS | 90–140 ms por semilla, sin recompilar; parche de ~1,2 MB. |
| T26 | U/R | PASS parcial | El manifest fija algoritmo, catálogo y configuración; si no coincide la instalación o el hash, la partida no se abre (`fake_gen5`). |
| T27 | S/U | PASS | Manifest sin rutas ni datos de la ROM. |
| T29 | R/U | PASS parcial | Level Caps informativo: 13, 18, 24, 30, 33, 39, 48, 51 en el manifest; bloqueo y estricto deshabilitados. |
| T30, T31 | U | PASS | Nuzlocke solo manual; regalos y expansión deshabilitados con aviso. |
| T32 | R/U | PASS pruebas | ctest 5/5. |
| T34 | R | PASS arranque | Ambas ROM españolas arrancan con parche aleatorio hasta Ciudad Engobe (`*-random-intro`). |
| T28, T33, T35 | — | NOT RUN | Sin nube ni mods de Pokémon; el resumen solo da recuentos (sin spoilers). |

### QA del relevo · primer corte

Base `3bca09f`; protección `47ee239`; motor `3a37b1d` con runtime `0.1.0+7b6e94e268`. Windows x64, MinGW 15.2; `ctest --test-dir build-pokemon --output-on-failure` dio 5/5. Evidencia en `build-pokemon/qa-randomizer-relevo/`. Se movió solo la salida incremental a `bin/` porque el launcher anterior estaba abierto.

| ID | Estado en este corte | Evidencia |
|---|---|---|
| T01, T22 | PASS integridad; NOT RUN recarga de guardado | SHA-256 de original y copia QA iguales en IRDS/IRES. Las dos runs desde UI se escribieron en sus carpetas aisladas. |
| T02–T03, T25 | PASS | Tres presets × dos seeds por edición. Cada ejecución genera dos veces y exige parche y manifest idénticos. Cambiar semilla cambió el SHA. 276–343 ms por semilla en el lote, sin recompilar. |
| T05, T14 | PASS datos; pendiente efecto en combate | Se verifican 30 variantes del rival por edición y el primer triple se escanea en el G5RP final. |
| T08 | PASS datos | Superguarda cero con veto. Con el veto desactivado se observaron cuatro slots en cada ROM del fixture personalizado. |
| T12 | PASS fuentes auditadas; pendientes otras | OHKO/Metrónomo cero en learnsets, huevo y entrenadores procesados. Auditoría `audit-tm-tutores.json`: 101 MT/MO y 60 tutores sin los cinco IDs conocidos en ambas revisiones. |
| T17 | PASS | Configuración con precisión 100 y tipo propio rechazada sin sustituir un movimiento de otro tipo. |
| T21 | PASS creación y arranque | UI de producción aislada → nueva Randomlocke → generar → Continuar. Manifest con CRC y SHA verificado por edición; log Gen5 `Booting ARM9` y ventana visible. B2 salió de «Generando…» sin intervención tras corregir el evento SDL. |
| T23, T26 | PASS sintético para archivos ausentes y revisión | Adapter rechazó copia sin archivos y CRC incoherente sin crear save. Manifest anterior correcto siguió cargando. Crash, disco y permisos reales pendientes. |
| T32 | PASS regresión | Cinco suites CTest, incluidos adaptador, cuentas, Wii y mods. |

Las ROM y sus parches, saves y capturas permanecen fuera de Git. Los recorridos en curso se consignan por edición en el cierre.

### QA del relevo · selector y Torneo Mundial

Runtime `0.1.0+7b6e94e268`, launcher con `wl-rand-gen5-3`. ROM españolas IRDS `EA70C572` e IRES `06CE7DD3`, rev. 0. Preset Clásico, semilla `prueba-1`. Parches `w2-v3-inplace-classic-prueba-1.g5rp` (SHA-256 `36829c23…76502c`) y `b2-v3-inplace-classic-prueba-1.g5rp` (`6aa5a9a0…6844e`). Los archivos de evidencia siguen en `build-pokemon/qa-randomizer-relevo` fuera de Git.

| ID | Estado actual | Evidencia |
|---|---|---|
| T05 | PASS selector y entrega · ambas ediciones | `runs/20261125-001152-{b2,w2}-combate-v3`, capturas `frame-10200.png` (Ferroseed, Planta), `frame-11400.png` (recibido). La primera prueba de Blanco 2 mostró Tepig/Fuego junto al sprite de Ferroseed; reproducido y corregido. El replay conserva sus entradas en `replay.inputs`. |
| T12 | PASS datos del Torneo Mundial · ambas ediciones | `audit-pwt.json` detecta 17 movimientos en la tabla original. Los dos logs `*-v3-inplace-classic-prueba-1.log` registran 17 sustituciones y 0 OHKO/Metrónomo residuales en las cuatro fuentes del escáner. Los combates especiales fuera de las tablas auditadas siguen pendientes. |
| T16 | PASS datos de preservación | `audit-preserve.json` confirma estadísticas base, tipos, evoluciones y MO, y 5274/5276 huecos salvajes sustituidos en el preset Caos anterior. Las dos tablas añadidas al parche final son de texto y movimientos del Torneo Mundial. |
| T22 | PASS parcial · recarga real de Blanco 2 | Guardado creado dentro del juego en `runs/20261124-234841-w2-final-rival/state`. Cargado con el mismo G5RP en `20261124-235625-w2-recarga-final`, y con una copia del estado en las pruebas posteriores. Negro 2 tiene su propio checkpoint creado desde una partida de prueba. |
| T32 | PASS regresión | El build incremental enlaza el launcher y la CLI de datos. CTest pasa las cinco suites, con una comprobación nueva de posición de miembros NARC y tabla truncada. |

### QA del relevo · combate y versión v4

| ID | Estado | Evidencia |
|---|---|---|
| T01 | PASS inicio sin parche y comparativa de selector en B2 | `runs/20261125-110420-b2-selector-vanilla/screens/frame-10250.png` muestra Tepig y Fuego con la misma ruta de prueba. Blanco 2 también carga su checkpoint sin parche en `w2-bel-vanilla`. |
| T05, T13, T14 | PASS primer combate · W2 y B2 | `runs/20261125-110310-{b2,w2}-rival-combate` muestra a Paras Nv. 5 y al Ferroseed recibido (por ejemplo, `frame-41370.png` en B2 y `frame-42840.png` en W2). Las capturas hasta `frame-52000.png` registran la resolución del combate y el retorno al mapa. No cubre jefes ni combates de instalaciones. |
| T02–T03, T25 | PASS matriz v4 | Doce combinaciones. SHA semántico idéntico al repetir y distinto al cambiar seed. 186–303 ms, 1,39 MB por parche. Logs `*-v4-*-matrix.log` con las mismas instalaciones, sin ejecutar `gen5 install`. |
| T12 | PASS seis equipos fijos locales | `audit-battle-facilities.json` encuentra 80 entradas OHKO y 6 de Metrónomo por edición. `audit-facilities-v4.json` verifica las 86 sustituciones, sin cambios en otros campos y sin duplicar un movimiento al sustituir. Escaneo final 0/0/0/0 en las cuatro fuentes agrupadas (nivel, huevo, entrenadores y equipos fijos). |
| T16, T34 | PASS datos v4 · IRDS/IRES rev. 0 | `audit-preserve-v3.json` y `audit-facilities-v4.json` enlazan la preservación de stats, tipos, evolución, MO y estructura de encuentros entre v3 y v4. El parche v4 difiere únicamente en los rangos de los seis equipos fijos. |
| T32 | PASS CTest final v4 | Incremental de launcher y CLI con MinGW. Las cinco suites pasaron en 24,58 s. |

### QA del relevo · guardado y diálogos v5

| ID | Estado | Evidencia |
|---|---|---|
| T05 | PASS nombre en diálogo real v5 | `runs/20261125-130048-{b2,w2}-hierba-v5/screens/frame-03760.png` muestra Ferroseed al volver a hablar con la madre. El mismo diálogo con v4 mostraba Tepig. `audit-dialogue-v5.json` limita las diferencias a doce argumentos del script 854. |
| T07, T10 | PASS parcial · valores usados por el juego | `runs/20261125-112300-{b2,w2}-resumen-v4/screens/frame-10400.png`. Ferroseed Nv. 5, Recurrente y Conversión, Rompemoldes (W2), Justiciero (B2). El parche final v5 conserva estos datos byte por byte. Pendientes el efecto concreto de la habilidad y el aprendizaje por nivel en ejecución. |
| T22 | PASS guardado y recarga por edición | Tras el rival, el menú muestra Ferroseed y la escritura cambia el SHA de cada copia (W2 `9F8FC55D… → C822420B…`, B2 `EEF37FA8… → 25783E14…`). `runs/20261125-112209-{b2,w2}-recarga-tras-rival-v4` vuelve al mapa de cada guardado. La prueba del launcher con una aventura y dos seeds distintas de la misma edición sigue parcial. |
| Diagnóstico | PASS guardado copiado | La prueba `w2-v4-sin-guardar` carga un estado sin escribir nuevos datos. El informe emite `save_written:true` por existir la copia y `save_changed:false` por conservar el SHA. |
| T02–T03, T25, T32 | PASS versión final v5 | 12 combinaciones v5, dos generaciones por entrada, 127–252 ms, 1,39 MB de parche. CTest 5/5 tras enlazar la versión final. |

### QA de Ruta 19 y categorías de objetos

| ID | Estado | Evidencia |
|---|---|---|
| T06 | PASS encuentro real · W2 y B2 | `runs/20261125-130445-w2-captura-v5/screens/frame-39250.png` muestra Riolu Nv. 3 con Ferroseed en hierba. En `20261125-130445-b2-captura-v5/screens/frame-44250.png` aparece Riolu Nv. 4. Los replays incluyen salida del edificio, tutorial de Bel y pasos sobre hierba tras el tutorial. |
| T06 | FAIL captura en primera prueba | Se lanzaron Poké Balls reales. En B2 el segundo lanzamiento está en `frame-63500.png`, y el jugador queda fuera de combate en `frame-65750.png`. En W2 el primer lanzamiento falla y Riolu sigue activo al final. El resultado del script informa solo de que se alcanzó el último fotograma. |
| T15 y T16 | PASS datos de categorías independientes · v5 | Ocho parches alternativos, uno por categoría y edición, en `*-v5-item-*.g5rp`. `audit-items-v5.json` observa 571 huecos de suelo modificados, 39 posiciones de MT redistribuidas sin perder ninguna, 259 entradas de objetos equipados y 21 tiendas por edición. Solo difieren las tablas previstas en cada variante. Las once tiendas protegidas y los scripts de regalos se conservan. Regalos y pruebas en juego de objetos por categoría siguen pendientes. |
| T01 | PASS integridad de originales tras los recorridos | SHA-256 de las dos ROM originales y sus copias instaladas idéntico a A02. El runtime del repositorio separado permanece en `7b6e94e`. |

### Cierre de T06 · captura y punto de partida repetible

Las dos ejecuciones de `runs/20261125-130924-{b2,w2}-guardar-en-ruta19` terminan con `save_changed:true`. Cada nuevo replay carga su propia copia de ese estado con el G5RP `wl-rand-gen5-5`, preset Clásico, seed `prueba-1`.

| Edición | SHA-256 del G5RP | Captura observada |
|---|---|---|
| Blanco 2 IRDS rev. 0 | `2c78bd79…2e9311c` | `runs/20261125-131133-w2-captura-corta-v5`: Kirlia Nv. 4 en hierba, PS reducidos, Poké Ball en `frame-47000.png` y comienzo del mensaje de captura con la bola cerrada en `frame-47500.png`. |
| Negro 2 IRES rev. 0 | `c0c64098…1b354a3` | `runs/20261125-131135-b2-captura-corta-v5`: Kirlia Nv. 2 en hierba, efecto observado de Pantalla de Luz, estrella de captura en `frame-47000.png` y registro de Kirlia en Pokédex en `frame-47500.png`. |

T06 PASS en las dos ediciones. Se verificó la captura en ejecución. Los checkpoints reutilizables corresponden al estado inmediatamente anterior a entrar en hierba. T11, T15 de regalos y los escenarios avanzados permanecen pendientes con las condiciones de TASKS.

## QA de la auditoría E0 (Claude, 25/11/2026)

Ver `AUDITORIA_SOL.md`. ctest 5/5; determinismo PASS (8 combinaciones); escaneo sin OHKO/Metrónomo/Superguarda PASS; continuar Randomlocke desde guardado de Ruta 19 PASS en W2 y B2; vanilla PASS en W2 y B2. Runs `build-pokemon/qa-randomizer-relevo/runs/20261125-1805*-auditoria-*`.

## QA del catálogo (Claude, 25/11/2026)

`wl_pokemon_rand_tests` añade el importador (ids canónicos, formas bloqueadas, OHKO, precisión infalible, huecos, preevolución huérfana, tipo inválido). `import-catalog` sobre las fuentes fijadas: PASS sin errores. `compare-catalog` con Blanco 2: 22 retipos a Hada, 55 BST distintos, 93/14/3 cambios de potencia/precisión/tipo en movimientos. ctest 5/5.

## EX-T · Frontera NTR/TWL (25/11/2026)

Arranque headless 2300 fotogramas con `baseline.inputs` (Blanco 2): vanilla 612; archivo de nombres movido sin frontera 0; con frontera 611; 1026 nombres 612. Combate real con la especie 710 y su nombre (W2). B2: replay de 46 500 fotogramas PASS. gen5: `cargo test rom_patch` 3/3 (incluye la frontera y el rechazo de otros bytes de cabecera).

## Relevo de la expansión · objetos y semillas · 26/11/2026

- Launcher: compilación incremental y CTest 5/5. El adaptador abre manifiestos anteriores y comprueba las tablas de objetos presentes, ausentes y alteradas en manifiestos nuevos. Gen5: compilación release, 181 pruebas correctas y 6 omitidas por requisitos de entorno. QA con ambos DLL regenerados por gen5 `0.1.0+1d2180a37d`.
- Gema Hada en el rival, Flabébé con Viento Feérico y Eevee. W2 `runs/20261126-190134-w2-gema-v6`, 49 100 fotogramas, mensaje en 47 900. B2 `runs/20261126-190435-b2-gema-v6`, 51 000 fotogramas, mensaje en 46 450. El primer impacto quita 7 PS en las dos grabaciones. Viento Feérico se repite sin mensaje de gema. La ruta de activación del manejador original registra el consumo.
- `generate` con `WL_BASE_PATCH`, `WL_RAND_EXPANSION=1`, Caos y semillas `relevo-objetos-1` y `relevo-objetos-2`: resultados deterministas en ambas ediciones. Inspección del G5RP aplicado sobre cada ROM en memoria: 40/43 objetos modernos en suelo, 18/25 en datos personales de salvajes y 11/15 en tiendas, respectivamente. Escaneo de OHKO, Metrónomo y Superguarda a cero para esa configuración.
- Semilla `relevo-tipos`, filtro «mismo tipo» y potencia libre: el catálogo disperso de 834 movimientos genera sin error en ambos juegos. Clásico `prueba-1` sin expansión coincide byte a byte con el G5RP v5 histórico en las dos ediciones.
- Los replays usan copias de estado. Los datos y capturas están en `build-pokemon/qa-randomizer-relevo`, fuera de Git. Las bases regeneradas de datos contienen sprites donantes salvo Flabébé. Falta validar todos los objetos en partida, incluido el comportamiento oficial de las mentas.

### Número nacional en la ficha · gen5 expansión 7

- Cargo release: 183 pruebas correctas, 6 omitidas. Se probaron el reconocimiento de los dos ganchos, el rango interno 756–1131 y el cruce a cuatro cifras.
- Actualización incremental de las dos DLL de QA. Un gancho de cada clase en el overlay 207. La ficha muestra **1025** y Pecharunt en `runs/20261126-191531-{w2,b2}-resumen-nacional-v7/screens/frame-101000.png`. Los replays recorren 102 000 fotogramas y parten de las copias de cada estado anterior al inicial.
- Control sin expansión: Ferroseed mantiene el **175** regional en `runs/20261126-191551-{w2,b2}-resumen-regional-control-v7/screens/frame-06200.png`. Se usaron `resumen-equipo-v4.inputs` y los dos estados de recarga tras el rival. Se verificó la ficha. Persistencia de la Pokédex ampliada y guardado/recarga específico de Pecharunt quedan pendientes.

### Mentas persistentes · gen5 expansión 8

- CTest 5/5. Se aceptan las tablas v1 y v2, se rechaza una versión desconocida y el adaptador impide abrir v2 con un runtime que solo soporta v1.
- En cada ROM ES, el recompilador encontró cinco lecturas de estadísticas en ARM9 y una para los colores en el overlay 207. Fixtures G5IT v2, mismo Ferroseed y copia del estado. W2 `20261126-194753-w2-menta-aplicar-guardar`; B2 `20261126-194808-b2-menta-aplicar-guardar`. La menta se aplica desde la bolsa y se guarda desde el menú.
- Lectura independiente de bloques de equipo en ambos bancos: checksum válido, mismo PID, naturaleza original y `0x47350004` guardado. W2 conserva Fuerte (Ataque 10 → 11 y Ataque Especial 7 → 6); B2 conserva Plácida (Ataque 11 → 12 y Ataque Especial 7 → 6).
- Recarga real `20261126-194840-w2-menta-recarga` y `20261126-194916-b2-menta-recarga`. En `frame-06200.png` se ve la naturaleza original. En `frame-06900.png` se ven las estadísticas corregidas y los colores de Firme. Segundo intento W2 en `20261126-194916-w2-menta-repetida`, captura `frame-03900.png` con «No tendría ningún efecto».
- Los fixtures, el lector de verificación y las capturas están bajo `build-pokemon/qa-randomizer-relevo`. El siguiente alcance de QA de mentas es depósito y extracción en PC y crianza.

### Formas con datos propios · wl-rand-gen5-7

- Ambas ROM españolas tienen 24 formas con fila de datos propia. El adaptador valida límites y colisiones al cargar el catálogo. La búsqueda de especies internas se hace por ID exacto, incluidos los huecos de la expansión.
- Dos semillas Caos, `formas-relevo-1` y `formas-relevo-2`, en ambas ROM. Generación doble determinista. Cero OHKO, Metrónomo y Superguarda con esas opciones. Clásico `prueba-1` sin expansión sigue idéntico byte a byte a su G5RP de referencia en ambas ediciones.
- Análisis independiente de los NARC con `build-pokemon/qa-randomizer-relevo/formas-qa/verify-rotom.py`: Rotom original y los cinco electrodomésticos tienen conjuntos distintos de habilidades, movimientos y MT. Las cinco formas mantienen los tres conjuntos cuando sus filas pasan de 692–696 a 1132–1136 en ambas ROM. Las seis MO se conservan. Esto cubre generación y estabilidad de datos; queda pendiente el recorrido de electrodomésticos en el juego.

### Persistencia de habilidades de 16 bits · gen5 expansión 9

- Cargo release 186 correctas, 6 omitidas. Mapa anterior y G5AB v2, rechazo de cabeceras truncadas y donantes inválidos, límites de 16 bits, limpieza del byte alto al volver a un ID nativo y convivencia con el modificador de menta.
- B2 y W2, copias aisladas. El resumen muestra el ID 256 con el texto «Gas Reactivo» en `20261126-200345-{w2,b2}-ability256-lectura`. Las partidas guardadas por el juego en `20261126-200617-{w2,b2}-ability256-guardar` conservan 256 y la menta en ambos bancos con checksum válido. Recargas `20261126-200632-{w2,b2}-ability256-recarga`.
- Parche Habilidad, `20261126-200459-{w2,b2}-ability256-cambio`: la rutina recibe 256 completo, asigna 107 desde la fila del fixture, limpia el byte alto y conserva el de menta. Se comprueban los dos bancos. Los datos especiales de Ferroseed solo están en la fixture, no forman parte del catálogo.
- B2 `20261126-201526-b2-ability256-asignada` y W2 `20261126-201527-w2-ability256-asignada`: el Parche Habilidad asigna 256 desde la fila personal partiendo de 107. El juego guarda `0x47350104` en ambos bancos, con checksums válidos, y el nombre aparece tras recargar en `20261126-201549-{w2,b2}-ability256-asignada-recarga/screens/frame-06900.png`.
- La nueva recompilación mantiene arranque y ficha del control clásico en las dos ediciones (`20261126-201623-{w2,b2}-ability-wide-control-clasico`). Los fixtures de esta prueba declaran cero como manejador del ID 256. El efecto de combate de Gas Reactivo queda pendiente.
- Comprobación reutilizable con `py tools/pokemon-qa-guardado.py <copia-save.bin> --habilidad 256 --menta 3`. Comprueba la plaza del equipo, el checksum del Pokémon y el del equipo en ambos bancos. Se verificó el resultado al pasar de 107 a 256 y al volver a 107. Rechazó un ID esperado incorrecto y una copia con el checksum alterado.

### Base gráfica y ejecución de una semilla expandida

- `sprites-qa`: 376/376 PNG por variante (frontal, trasera y sus dos variocolor), 376 G5SP con ID, tamaño, índices y paleta válidos. `expand` incorpora 376/376 sprites en cada base y conserva 99 avisos de alcance como evoluciones sustitutas, textos recortados y habilidades equivalentes.
- `generate` con Caos y `relevo-sprites` sobre las dos bases. Determinista. Los dos parches declaran `wl-rand-gen5-7`, G5IT v2 y el límite de especie 1131. Escaneo de OHKO, Metrónomo y Superguarda a cero para esta configuración. Iniciales internos 941, 933 y 281. El mapa de habilidades del generador todavía es el anterior.
- Blanco 2 y Negro 2 llegan al primer combate con Nickit y Kirlia en `runs/20261126-201928-{w2,b2}-relevo-sprites-rival/screens/frame-41100.png`. Con Gen5 capacidad 9, las dos ediciones entran en la pantalla de error al usar Pataleta. Primeras capturas del fallo en el fotograma 47700 de W2 y 46200 de B2. La marca `PASS` del script solo indica que se alcanzó el fotograma pedido. En B2, Finta inflige daño en el replay de aislamiento `20261126-203118-b2-finta-aislamiento`.

### Regresión del primer combate con ataques ampliados · Gen5 capacidad 10

- Runtime `0.1.0+accd17d1f8`. Cargo release 187 correctas, 6 omitidas, incluida la prueba del lector de scripts. CTest 5/5, incluido el rechazo de un manifiesto que exige animaciones ampliadas con un runtime anterior. El adaptador conserva la ruta de los manifiestos sin el campo nuevo.
- Los ganchos se encontraron una vez por ruta en el overlay 168 de cada ROM española. Los parches anteriores también superan el punto del fallo. Con esos parches, el script de preparación de Excavar de Pataleta ocultaba a Nickit entre turnos. Las bases posteriores usan un script de una fase. [Límites y causa](LIMITES_EXPANSION.md)
- `sprites-qa/{w2,b2}-relevo-sprites-validacion-final.g5rp`. Comparación independiente de los NARC de las dos ROM. 275 datos de movimiento con 12 banderas iguales a la fuente fijada, 275 scripts de una fase, huellas coincidentes con los manifiestos. Banderas de los 559 movimientos originales y archivos de animaciones y escenas originales intactos. Pataleta tiene ID 748, banderas `0x0049` y animación nativa 529. Paso Dimensional tiene ID 662 y banderas `0x2040`, entre ellas el paso por Sustituto. El cotejo de banderas prueba el contenido del parche. Faltan sus recorridos individuales de interacción y la implementación de los efectos exclusivos.
- W2 `runs/20261126-204620-w2-movimientos-qa-final`. Pataleta conserva su nombre y PP, inflige daño y el siguiente turno muestra a Nickit visible con 9/10 PP (`frame-48400.png`). Victoria y regreso al Centro Pokémon (`frame-54800.png`).
- B2 `runs/20261126-204620-b2-movimientos-qa-final`. Animación de ataque y aparición de Nickit al alcanzar el nivel 6 (`frame-50700.png`). El replay prolongado `20261126-204916-b2-movimientos-qa-salida` llega al Centro Pokémon (`frame-53600.png`). En ambas pruebas se usaron copias y el guardado de partida permaneció idéntico.
- Controles vanilla en `runs/20261126-204828-{w2,b2}-movimientos-control-vanilla`, sin G5RP. El resumen de Ferroseed funciona en las dos ediciones. Las dos compilaciones incrementales terminan en `ready`.

### Guardado y recarga después del primer combate expandido

- B2 `runs/20261126-205118-b2-movimientos-guardar`. W2 `runs/20261126-205408-w2-movimientos-guardar-salida`. El juego guarda en Ciudad Engobe después de ganar y subir a nivel 6. Cambia el SHA de cada copia y los dos bancos conservan la especie 933, la habilidad 238 y los movimientos 748, 185 y 887. Los checksums de Pokémon y equipo son válidos en ambas ediciones.
- Recargas B2 `20261126-205408-b2-movimientos-recarga` y W2 `20261126-205621-w2-movimientos-recarga`. En `frame-06900.png` se ven a Nickit, Pataleta, Finta y Vendaval Gélido tras cargar. El recorrido W2 anterior `20261126-205118-w2-movimientos-guardar` dejaba abierto el diálogo de Bel cuando pulsaba X, por lo que fue necesario retrasar la apertura del menú.
- El lector de guardados admite `--especie 933 --movimiento 748`. Se comprobó que rechaza un ID de especie incorrecto y un movimiento ausente. Se volvió a ejecutar el control `--habilidad 256 --menta 3` con el fixture previo.
- `pokemon-smoke.ps1 -RequireSaveChange` exige un guardado nuevo o con SHA distinto. En B2 `20261126-210347-b2-qa-guardado-assert-final` exige y comprueba la escritura real. En W2 `20261126-210347-w2-qa-guardado-ausente-final` el runtime llega a 100 fotogramas y el wrapper devuelve 1 porque la copia conserva el mismo SHA. Con el modo por defecto ese arranque sin replay pasa. El cambio también elimina el argumento de replay vacío que PowerShell 7 enviaba al omitir `-Inputs`.

### Críticos garantizados en movimientos modernos

- CTest 5/5. En el NARC de movimientos de las dos ROM, los IDs 858, 859 y 911 tienen `critStage=6`. Se conservaron los 559 valores originales y la fase de crítico de Pataleta sigue en 0. Azote Torrencial tiene tres impactos y Truco Floral tiene precisión infalible.
- Fixtures `sprites-qa/{w2,b2}-qa-criticos.g5rp`. Nickit se enfrenta a Snorlax con Salpicadura. Truco Floral produce el mensaje de golpe crítico en los dos ports (`runs/20261126-205439-{w2,b2}-movimientos-critico`, fotogramas 47700 y 46200 respectivamente).
- Golpe Oscuro en Negro 2 (`runs/20261126-210010-b2-golpe-oscuro-mensaje-critico`, `frame-46360.png`). Azote Torrencial en Blanco 2 (`runs/20261126-205945-w2-movimientos-azote-primero`, mensajes de crítico y «N.º de golpes: 3» en `frame-48330.png`). Para colocar Azote Torrencial primero se regeneró el fixture con `WL_EXPAND_QA_MOVES=818,870,817,33`.

### Potencia de Pataleta · Gen5 capacidad 11

- Cargo release 189 correctas y 6 omitidas. El modelo comprueba que solo afecta al mismo Pokémon en el próximo turno y que se limpia al entrar al campo. Los casos de protección mixta y robo están cubiertos por pruebas del modelo.
- Sorpresa impide actuar a Nickit antes del primer Pataleta. En los dos ports se observa primero 75 → 150 y después 75 → 75 en ataques posteriores. Logs de `runs/20261126-215420-{w2,b2}-pataleta-sorpresa-interprete`. La primera potencia doble aparece en el fotograma 48227 de W2 y 46757 de B2.
- Contra Snorlax con Protección, la siguiente vez que Pataleta alcanza al objetivo conserva 75 en ambas ediciones. Logs de `runs/20261126-215420-{w2,b2}-pataleta-proteccion-interprete`. Los cuatro recorridos alcanzan su último fotograma con el SHA del guardado de partida intacto.
- La primera implementación solo colocaba los observadores en el C generado. La traza de `20261126-215122-b2-pataleta-traza` mostró que faltaban finales de acción y turno. Al reconocer los mismos puntos en el intérprete se verificó el avance de turno y la recuperación de 150. Quedan pendientes las pruebas en combate de inmunidad, recarga, cambio y casos múltiples.

### Encuadre de los sprites ampliados · 27/11/2026

- CTest 5/5. `expansion_sprite_bounds` coloca píxeles fuera del cuadro de 48×48 del donante y valida los límites frente y espalda del recurso empaquetado.
- `pataleta-qa/validar-encuadre.py` verificó los 752 cuadros de cada edición y que todos los archivos de gráficos del juego original son idénticos. Nickit de frente usa la región (16, 16) a (80, 80) en la textura. De espaldas usa (16, 0) a (80, 56).
- `runs/20261127-082329-{w2,b2}-nickit-encuadre/screens/frame-41200.png` muestra a Nickit de frente y de espaldas en el mismo combate, con la cabeza y las orejas completas. Se reutilizaron los PNG locales atribuidos.
- Las bases normales se regeneraron con las 376 especies y la semilla `relevo-sprites` dio el mismo resultado en dos generaciones por edición. El escaneo de esta configuración devolvió cero OHKO, Metrónomo y Superguarda. Gen5 `0.1.0+10a8cdaa86`. Los dos combates llegan al Centro Pokémon en `runs/20261127-083354-{w2,b2}-relevo-sprites-encuadre`, fotogramas 54800 y 53600 respectivamente.

### Mandíbula Dragón y formas compartidas

#### Pruebas sintéticas y de datos

- CTest 5/5. Se rechazó una tabla de habilidades ausente y una partida G5AB v2 con el runtime anterior. Un manifiesto heredado siguió abriendo. Cargo 191 aprobadas y 6 omitidas por requisitos de entorno. Comprobó el ×1,5, una habilidad distinta, un movimiento de otro tipo, la supresión con Bilis y la firma de lectura de la ficha del PC.
- La generación de QA usó `relevo-id263` con el mismo catálogo y configuraciones que solo permitían 263 o 7. Cada salida se generó dos veces por edición. El análisis comprobó los dos bytes en los huecos normales y ocultos, incluso en el inicial y una fila propia de forma. Sin huella correcta no se inicia una partida G5AB v2.
- `dragon-qa/formas.py` inspeccionó ambas bases completas y la semilla `relevo-formas-compartidas-1`. Los NARC de datos personales, aprendizaje y evolución tienen 1190 registros. Comprobó las 58 filas nuevas, la ausencia de colisiones, la conservación del archivo regional 709 y la independencia de los sorteos respecto de la forma base. La generación cuenta 82 formas con fila propia y conserva el número de especies. Con ese preset Caos se asignó 263 a seis filas por edición sin forzar las exclusiones.
- No hubo cambios de gráficos o animaciones. La cobertura de animaciones de ataques añadidos y de sprites ampliados se mantiene como pendiente en la matriz.

#### Pruebas en los juegos

| Escenario | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Garra Dragón (337), físico | `20261127-085836-w2-garra-{boost,control}`. El Pokémon con 263 usa Garra Dragón, la proporción pasa de 4096 a 6144 y el rival pierde PS. | `20261127-085836-b2-garra-{boost,control}`. Proporción 4096→6144. En la captura 48000 queda menos barra de PS con 263 que con el control de habilidad 7. |
| Dragoaliento (225), especial | `20261127-090625-w2-dragoaliento`. Proporción 4096→6144 con Ataque Especial base 10 de Nickit. | `20261127-090625-b2-dragoaliento`. Proporción 4096→6144 con Ataque Especial base 8 de Nickit. |
| Paliza (251), Siniestro | `20261127-085310-w2-dragon-boost`. Proporción 4096→4096. | `20261127-085310-b2-dragon-boost`. Proporción 4096→4096. |
| Captura y recarga de Shellos (422, forma 1, habilidad 263) | `20261127-090843-w2-shellos-captura2` guarda dos veces. `20261127-091346-w2-shellos-texto` recupera forma y habilidad. | `20261127-090843-b2-shellos-captura2` guarda dos veces. `20261127-091346-b2-shellos-texto` recupera forma y habilidad. |
| Depósito y grabación de Caja 1 | `20261127-091718-w2-pc-guardar` guarda el Pokémon de QA en Caja 1, plaza 1. | `20261127-091718-b2-pc-guardar` guarda el Pokémon de QA en Caja 1, plaza 1. |
| Recarga de la caja y ficha rápida | `20261127-092705-w2-pc-ficha-ancha`, captura 07400. La Caja 1 muestra Mandíbula Dragón. | `20261127-092705-b2-pc-ficha-ancha`, captura 07400. La Caja 1 muestra Mandíbula Dragón. |
| Retirada y doble guardado | `20261127-092258-w2-pc-retirada`. El verificador lee especie 422, forma 1 y habilidad 263 en equipo, plaza 2, en ambos bancos. | `20261127-092258-b2-pc-retirada`. El verificador confirma los mismos datos y los checksums. |
| Shellos Mar Este (422, forma 1) | `20261127-090317-w2-shellos-encuentro` muestra la variante azul en el combate real. | `20261127-090317-b2-shellos-encuentro` muestra la variante azul en el combate real. |

En las dos ediciones, `tools/pokemon-qa-guardado.py` validó especie 422, forma 1, habilidad 263 y los checksums de los dos bancos en equipo y caja. Para acelerar el recorrido al PC se copió el equipo capturado a un checkpoint aislado del Centro Pokémon y se recalcularon los CRC de esa copia. El depósito y las escrituras de la caja los ejecutó el juego.

El multiplicador se mide en el cálculo del juego. El daño final conserva sus tiradas aleatorias y críticos. El estado base de Ruta 19 y las ROM se abren en copias de QA. El encuentro de Shellos se controló en una copia del parche y no fija probabilidades para las partidas normales.

### Habilidades anchas sin colisión de un byte · gen5 capacidad 13

Fixture `build-pokemon/qa-randomizer-relevo/habilidad-byte-qa/fixture.py`: copia el guardado `runs/20261125-130924-{w2,b2}-guardar-en-ruta19` y deja a Ferroseed envenenado (estado 5) con la habilidad 286 (byte bajo 30) o con Cura Natural (30) como control. Recalcula solo los CRC de la copia. El encuentro (parche `dragon-qa/{ed}-shellos-este.g5rp` con el mapa G5AB v2 ampliado hasta 319), la huida y la Cura Natural los ejecuta el juego. Replay `{ed}-huida2.inputs` con `huida2.touches` mediante `run.ps1`.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| 286, tras huir | `20261127-100501-w2-286-huida2`: sigue ENV | `20261127-100344-b2-286-huida2`: ENV en combate (`frame-09000`) y después |
| Cura Natural (30), tras huir | `20261127-100542-w2-cura-natural-huida2`: curado | `20261127-100427-b2-cura-natural-huida2`: curado |

Los inicios `20261127-100015-w2-286-inicio` y `20261127-100033-w2-cura-natural-inicio` muestran ENV antes del combate. Pruebas unitarias `expanded_abilities_never_narrow_into_gen5_ones` (286 → 0, 309 → 0, 309 → 0xFF en intercambiados) y `ability_byte_guards_match_only_their_call_sites`. Cargo 193 correctas y 6 omitidas; CTest 5/5. Recogida es aleatoria (10 %) y usa la misma guarda que Cura Natural: no tiene recorrido propio.

### Forma temporal en combate · gen5 capacidad 14

Bases `formas-combate-qa/{w2,b2}-meloetta.g5rp` con `WL_EXPAND_STARTER=648`, `WL_EXPAND_QA_MOVES=547,150,33,45` (Canto Arcaico primero, al nivel 1), `WL_EXPAND_QA_RIVAL=129,0,150` (Magikarp con Salpicadura) y `WL_EXPAND_QA_FORM_ABILITY=648,1,7`: la fila 702 (Meloetta Danza) tiene Flexibilidad (7) y la de Lírica conserva Dicha (32). Estado `runs/20261125-000754-{ed}-caja-v3`, replay `{ed}-largo.inputs`. Meloetta gana con un solo Canto Arcaico y termina el combate en forma Danza (`20261127-103201-w2-magikarp-arreglo/screens/frame-49000.png`). `formas-combate-qa/equipo.py` lee el equipo del volcado de RAM (`GEN5_DUMP`) y valida la suma de cada Pokémon.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Con el gancho | `20261127-103201-w2-magikarp-arreglo`: especie 648, forma 0, habilidad 32 | `20261127-103647-b2-magikarp-arreglo`: forma 0, habilidad 32 |
| Comportamiento original (`GEN5_FORM_NATIVE=1`) | `20261127-103412-w2-magikarp-nativo`: forma 0, habilidad 7 | `20261127-103848-b2-magikarp-nativo`: forma 0, habilidad 7 |

Contra Snorlax, con varios Canto Arcaico, Meloetta vuelve a Lírica durante el combate y el recálculo nativo la deja en 32 en los dos modos (`20261127-102748-w2-meloetta-arreglo`, `20261127-102935-w2-meloetta-nativo`). Prueba unitaria `only_shaymin_land_forme_is_permanent`. Cargo 191 correctas y 6 omitidas (más 3); CTest 5/5. El launcher exige capacidad 14 para crear o abrir partidas con la expansión.


Darmanitan Modo Daruma (`formas-combate-qa/{ed}-darmanitan.g5rp`, `WL_EXPAND_STARTER=555`, `WL_EXPAND_QA_MOVES=150`, `WL_EXPAND_QA_RIVAL=143,0,33`, `WL_EXPAND_QA_FORM_ABILITY=555,0,161,555,1,7`: la fila base tiene Modo Daruma, 161, y la de Daruma Flexibilidad, 7). Darmanitan solo usa Salpicadura, Snorlax lo baja de la mitad, pasa a Daruma (`20261127-105121-w2-darmanitan-arreglo/screens/frame-50000.png`) y se debilita en esa forma.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Con el gancho | `20261127-105121-w2-darmanitan-arreglo`: forma 0, habilidad 161 | `20261127-105622-b2-darmanitan-arreglo`: forma 0, habilidad 161 |
| Original (`-Native`) | `20261127-105343-w2-darmanitan-nativo`: forma 0, habilidad 7 | `20261127-110255-b2-darmanitan-nativo3`: forma 0, habilidad 7 |

Las tiradas del combate no son deterministas entre ejecuciones: `20261127-105830-b2-darmanitan-nativo` terminó sin entrar en Daruma (161). Cambiar de Pokémon (`Clear_ForSwitch`) y terminar el combate escriben solo la forma; con el gancho la habilidad guardada no cambia en ningún `ChangeForm`, así que ambos caminos quedan cubiertos por el mismo punto. Castform y Cherrim usan `ChangeForm` igual; sin recorrido propio.

### Megas permanentes · Mega-Charizard X (6, forma 1)

Bases `megas-qa/{ed}-charizard.g5rp` (`WL_EXPAND_STARTER=133`, `WL_EXPAND_QA_MOVES=150`, `WL_EXPAND_QA_RIVAL=6,0,33,1`) y `megas-qa/{ed}-captura.g5rp` (`WL_EXPAND_QA_WILD=6,1,2`: toda la hierba con Mega-Charizard X nivel 2 y ratio 255). Estado de captura `megas-qa/{ed}-estado-master`: copia del guardado de la Ruta 19 con las Poké Balls cambiadas por Master Balls (`master-ball.py`, recalcula los CRC); el combate, la captura y el guardado los ejecuta el juego (replay `{ed}-captura.inputs` con `captura.touches`, el de Shellos de Codex).

| Prueba | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Mega-Charizard X en combate (rival) | `20261127-111935-w2-mega-rival`: sprite de la mega (`frame-48500`); en RAM especie 6, forma 1, habilidad 181 (Garra Dura) | Pendiente |
| MEGA-03 captura y MEGA-04 guardado | `20261127-112411-w2-mega-captura`: equipo plaza 2, especie 6, forma 1, habilidad 181, CRC válidos en los dos bancos | `20261127-112511-b2-mega-captura`: lo mismo |
| Recarga y ficha | `20261127-112634-w2-mega-recarga`: icono de la mega en el equipo, ficha con su sprite, tipos Fuego/Dragón y Garra Dura | Pendiente |

La semilla `megas-1` se genera sobre la base con megas en los presets Equilibrado y Caos (`megas-qa/w2-semilla-*.g5rp`). Pendientes MEGA-05 (PC) y las pruebas de megaevolución temporal (MEGA-01, 02, 07–12).


MEGA-05 (depósito y retirada en el PC): `megas-qa/pc.py` copia el equipo de la captura a la copia del Centro Pokémon de Codex (recalcula los CRC del equipo); el depósito, la retirada y los guardados los hace el juego con los replays de `dragon-qa`. Depósito: `20261127-112941-w2-mega-pc-guardar` y `20261127-113021-b2-mega-pc-guardar`, Caja 1 plaza 1 con especie 6, forma 1, habilidad 181 en los dos bancos. Retirada: `20261127-113103-w2-mega-pc-retirar` y `20261127-113135-b2-mega-pc-retirar`, equipo plaza 2 con la misma forma y habilidad, estadísticas recalculadas iguales a las de la captura y CRC válidos.

### Megaevolución temporal · gen5 capacidad 15

Bases `formas-combate-qa/{ed}-megatemp.g5rp`: `WL_EXPAND_STARTER=133`, `WL_EXPAND_QA_MOVES=150`, `WL_EXPAND_QA_RIVAL=6,120,33,0` (rival con Charizard base y Charizardita X, item 120). `run.ps1 ... -Base megatemp` (con `GEN5_ITEMS`). `GEN5_MEGA_DEBUG=<archivo>` registra cada paso.

| | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Charizard megaevoluciona al atacar, sprite de Mega-Charizard X y combate continúa hasta el Centro Pokémon | `20261127-125103-w2-megatemp` (`frame-47750`, `48250`, `52000`) | `20261127-125422-b2-megatemp` (`frame-46750`, `52000`) |

Antes de la corrección del retorno: `20261127-115522-w2-megatemp` muestra «Se ha producido un error» tras la megaevolución; la traza del intérprete (`formas-combate-qa/interp.txt`) muestra `PutCmdArgs` ejecutado varias veces. Cargo 192 correctas (una ejecución tuvo un fallo aislado no reproducible). Cubre parcialmente MEGA-01 y MEGA-09 (una por bando por contador); faltan MEGA-02 medido, 07, 08, 10–12.


Control del jugador (gen5 capacidad 16): mantener R al elegir el ataque. Estado `megas-qa/{ed}-estado-jugador` (`jugador.py`: el primer Pokémon del guardado de la Ruta 19 pasa a ser Charizard con Charizardita X; solo especie y objeto), base `megas-qa/{ed}-magikarp.g5rp` (`WL_EXPAND_QA_WILD=129,0,5`), toques `toques.touches` (¡LUCHAR! y primer ataque) y R mantenido en `{ed}-mega-jugador.inputs` frente a `{ed}-sin-r.inputs`. Con `GEN5_MEGA_DEBUG`:

| | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Con R | `20261127-132230-w2-log-jug`: megaevoluciona (mon 0, bando 0); `frame-11300` muestra a Mega-Charizard X de espaldas usando el ataque | `20261127-132355-b2-log-jug`: megaevoluciona (mon 0, bando 0) |
| Sin R | `20261127-132306-w2-log-sinr`: no megaevoluciona | `20261127-132433-b2-log-sinr`: no megaevoluciona |

### Megapiedras generadas · capacidad 17

Bases `megas-qa/{ed}-piedras.g5rp` (con `WL_EXPAND_QA_WILD=129,0,5`). El informe asigna cada piedra (`megapiedra charizarditex = objeto 529`). Estado `megas-qa/{ed}-estado-piedra` (`jugador.py ... 529`).

| | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Charizardita X generada (529), R al elegir el ataque | `20261127-134414-w2-piedra-jugador`: megaevoluciona | `20261127-134513-b2-piedra-jugador`: megaevoluciona |
| Bolsa con Falinksita (440), Feraligatrita (441) y Charizardita X | `20261127-134626-w2-bolsa`: nombres en el bolsillo de objetos | — |
| `sItemPockets` tras la carga (`QA_DUMP=0208F4CC:280`) | `20261127-134812-w2-bolsa2`: 440 y 441 en el bolsillo 0; Supercaña, Bici y Esferas conservan el 4 | — |

`pokemon_rand_tests` comprueba que el validador acepta megapiedras con especie original o de la expansión y rechaza una sin forma. La semilla Caos `megas-2` se genera sobre la expansión preparada con las 118 entradas de G5IT. CTest 5/5, Cargo 192.


### Botón MEGA · gen5 capacidad 18

La pantalla de movimientos muestra un botón MEGA abajo a la izquierda (el sitio del botón MOVER de los combates triples) cuando el Pokémon puede megaevolucionar; tocarlo lo pone amarillo (activado) o azul, y R hace lo mismo. Base `megas-qa/{ed}-boton.g5rp`, estado `megas-qa/{ed}-estado-piedra` (Charizard con Charizardita X 529), toques `boton.touches` (¡LUCHAR!, botón MEGA, primer ataque) y `sinboton.touches` (sin tocar el botón), replay `{ed}-ver.inputs` sin R.

| | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Botón visible, azul | `20261127-141804-w2-boton-ver/screens/frame-11900` | — |
| Tocado: amarillo y megaevoluciona | `20261127-141914-w2-boton-con` (`frame-11700` amarillo; `frame-12700` Mega-Charizard X ataca) | `20261127-142058-b2-boton-con`: megaevoluciona |
| Sin tocar: no megaevoluciona | `20261127-142006-w2-boton-sin` | `20261127-142151-b2-boton-sin` |

### MEGA en triples y rotatorios · capacidad 19

#### Relevo y pruebas automáticas

- Se compararon los G5IT de las dos ediciones y el catálogo local fijado. Hay 92 entradas de megapiedra con objetivos distintos y 97 megaformas en el catálogo. Las cinco diferencias se detallan en [Relevo](HANDOFF.md#relevo-codex--mega-en-triples-y-rotatorios--27112026).
- CTest 5/5. Cargo 197 aprobadas, 6 omitidas por requisitos de entorno. Cubren la correspondencia de propietarios, la reserva y cancelación de una activación y el rechazo cuando el entrenador ya la ha usado.
- El adaptador C++ real del launcher recibió `ready=1` y `expansion=1` en las dos ediciones usando Gen5 `0.1.0+85a6040159`, las cachés actualizadas y copias de las bases G5IT v2 de capacidad 18. El resultado está en `multi-mega-qa/adapter-check/result.txt`.
- En `multi-mega-qa/fixture.py` se prepararon, por edición, equipos de QA con dos Charizard con piedra y un Mega-Charizard X permanente. Se escribe únicamente una copia del guardado anterior al primer rival. El estilo y los miembros del equipo del rival se fijan en copias del parche. Los primeros fixtures se detenían al cargar los datos del rival. La versión final mantiene los NARC de entrenadores en sus posiciones originales y usa entradas de 18 bytes por Pokémon con objeto y movimientos. Las entradas de 20 bytes del caso histórico de un solo rival tenían sobrante tolerado al final de su registro.

#### Ejecución en el juego

Se ejecutaron las ROM españolas de Blanco 2 (EA70C572) y Negro 2 (06CE7DD3) con la recompilación nativa y las cachés aisladas. El equipo de QA incluye dos Charizard con Charizardita X y una mega permanente sin objeto. En triples se usa Protección para que el Pokémon seleccionado actúe antes de que su compañero pueda terminar el combate con Surf.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Triples | `20261127-152033-w2-triple-fin-guardado` | `20261127-152033-b2-triple-fin-guardado` |
| Rotatorios | `20261127-152033-w2-rotatorio-fin-guardado` | `20261127-152033-b2-rotatorio-fin-guardado` |
| Cancelar selección en triples | `20261127-152238-w2-triple-cancelada` | `20261127-152238-b2-triple-cancelada` |
| Girar sin volver a activar MEGA | `20261127-152238-w2-rotatorio-cancelada` | `20261127-152238-b2-rotatorio-cancelada` |
| R en triples | `20261127-152750-w2-triple-otra-entrada` | `20261127-152750-b2-triple-otra-entrada` |
| Botón táctil tras girar | `20261127-152750-w2-rotatorio-otra-entrada` | `20261127-152750-b2-rotatorio-otra-entrada` |
| Retirar la mega temporal y volver a enviarla | `20261127-151921-w2-mega-19-cambio3` | `20261127-151921-b2-mega-19-cambio3` |
| Intentar una segunda mega temporal tras un cambio | `20261127-152849-w2-mega-19-limite` | `20261127-152849-b2-mega-19-limite` |
| Regresión en individuales | `20261127-150322-w2-mega-19-individual` | `20261127-150322-b2-mega-19-individual` |
| Regresión en dobles | `20261127-150805-w2-doble-control-19` | `20261127-151228-b2-doble-guardar-19` |

- En triples, tocar MEGA y confirmar Protección transformó al Pokémon 0. El Pokémon 1 pudo actuar y siguió en forma 0. MOVER seguía visible en el menú (`20261127-151807-w2-triple-prioridad`, fotograma 49200).
- En rotatorios, R, giro a la derecha y R antes del ataque transformaron al Pokémon 1. La traza sigue viendo su forma 1 en turnos posteriores y registra una sola transformación. Ambos estilos se jugaron con la mega permanente en el campo.
- En los controles negativos de ambas ediciones, se armó MEGA y se pulsó B en triples o se giró a otro Pokémon en rotatorios. Al elegir el ataque sin volver a activarla, el combatiente actuó en forma 0 con `pending None`. Los replays positivos repiten esos pasos y rearman MEGA.
- En los cuatro combates avanzados cambió el SHA del guardado. `pokemon-qa-guardado.py` verificó ambos bancos y sus checksums. El Charizard de la plaza 1 (triples) o 2 (rotatorios) quedó en forma 0 con habilidad 66. La mega permanente de la plaza 3 conservó forma 1, habilidad 181 y objeto 0.
- En el cambio manual de Pokémon se retiró la mega temporal, entró la permanente y se volvió a enviar la temporal. El servidor y el cliente registraron `switch-in mon 0 form 1 ability 181`. El registro de cambio de forma confirmó que la habilidad almacenada seguía siendo 66.
- En la prueba de límite se enviaron dos candidatos con Charizardita X en el mismo combate. Tras la primera transformación, se intentó activar MEGA en el segundo tanto con el toque como con R. Su menú dejó de mostrar MEGA y su acción se ejecutó en forma 0 con `pending None`.
- En individuales y dobles el botón inferior izquierdo sigue ejecutando la transformación.

Los directorios de ejecución están en `build-pokemon/qa-randomizer-relevo/runs`. Los replays, toques y trazas `GEN5_MEGA_DEBUG` están en `multi-mega-qa`. Las trazas y los guardados aportan la evidencia del estado que el contador de fotogramas no mide.

#### Debilitamiento y entrenadores aliados

Pruebas en las dos ediciones españolas, con Gen5 `0.1.0+85a6040159`. Se utilizaron copias de la partida anterior al primer rival y del parche de expansión. Los replays cambiaron los datos de ese combate para reproducir cada condición con el motor nativo.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Selección de MEGA y debilitamiento antes de actuar | `20261127-184633-w2-mega-ko-intento` | `20261127-184633-b2-mega-ko-intento` |
| Activación con el sustituto | `20261127-185003-w2-mega-ko-reemplazo` | `20261127-185003-b2-mega-ko-reemplazo` |
| Dos entrenadores del mismo bando | `20261127-185059-w2-mega-aliados-turno` | `20261127-185059-b2-mega-aliados-turno` |
| Dos megas permanentes y una temporal en triples | `20261127-185156-w2-mega-dos-permanentes` | `20261127-185156-b2-mega-dos-permanentes` |

- En el individual, el Charizard 0 de 1 PS confirmó MEGA y Salpicadura. El Ataque Rápido del rival lo debilitó primero. El Charizard 1 entró con Charizardita X, confirmó MEGA y se transformó antes de ejecutar Surf. `reemplazo.log` registra la selección de ambos y una sola transformación, la del sustituto.
- En el 2 contra 2 local, el jugador y el aliado de la IA llevaron Charizardita X. El jugador activó MEGA al usar Protección y el aliado la activó al usar Salpicadura. `turno.log` registra dos transformaciones en el mismo flujo y turno, con Pokémon 0 y 6 de los entrenadores 0 y 2. Ambos siguen en forma 1 al actuar en el turno siguiente. El escenario utiliza la IA provisional existente y el comando de aventura para combates con aliado.
- En triples se enviaron de inicio dos Mega-Charizard X permanentes, uno equipado con Charizardita X y otro sin objeto. El tercer Charizard se transformó con MEGA y usó Protección. `comparte.log` registra una sola transformación y la actuación del permanente equipado en forma 1. Tras el guardado, cambió el SHA de ambos archivos de partida. Las plazas 1, 2 y 3 se verificaron en los dos bancos. La temporal quedó en forma 0 con habilidad 66 y ambas permanentes conservaron la forma 1, la habilidad 181 y sus respectivos objetos.
- Para repetir desde la raíz del launcher, cargar `tools/entorno-gen5.ps1` y ejecutar `tools/pokemon-smoke.ps1` con las cachés de QA y el estado de `multi-mega-qa/<ed>-ko/state` o `multi-mega-qa/<ed>-aliados/state`. Usar los replays `reemplazo.inputs/.touches` o `turno.inputs/.touches`, respectivamente. Las variables `GEN5_ROM_PATCH`, `GEN5_ABILITY_MAP`, `GEN5_ITEMS` y `GEN5_ICON_PALETTES` deben apuntar a `battle.g5rp` y sus archivos auxiliares en la misma carpeta. Activar `GEN5_FAIRY=572`, `GEN5_SPECIES_LIMIT=1131` y `GEN5_MEGA_DEBUG` a un archivo nuevo. Comparar las líneas `selection` y `done` para comprobar qué Pokémon actuó y se transformó.
- Para comprobar dos permanentes, usar `multi-mega-qa/<ed>-triple-permanentes` y `final.inputs/.touches` con `-RequireSaveChange`. Ejecutar luego `pokemon-qa-guardado.py` sobre el guardado resultante con `--especie 6`. Los valores esperados de `--plaza/--forma/--habilidad/--objeto` son `1/0/66/529`, `2/1/181/529` y `3/1/181/0`.

### Iconos propios de megapiedras · capacidad 20

#### Comprobaciones automáticas

- Compilación incremental de ambos repositorios. CTest 5/5. Cargo 197 aprobadas y 6 omitidas por requisitos de entorno. El validador acepta G5IT v1–v3, exige dos índices gráficos en cada piedra v3 y rechaza versiones futuras.
- El verificador local `mega-icon-qa/verificar.py` decodificó las 92 imágenes en ambas bases. Comprobó 92 imágenes distintas, transparencia, cobertura de los 184 archivos nuevos, igualdad entre ediciones y los 1025 miembros anteriores de `a/0/2/5` idénticos. En G5IT cotejó que los números, especies y formas de las piedras y las entradas completas de los demás objetos coinciden con la base v2.
- La semilla `iconos-mega-1` con preset Caos se generó de forma determinista en ambas ediciones y produjo manifiestos con `itemsFormat: 3`.
- Las dos cachés de QA quedaron en `ready` con Gen5 `0.1.0+4a3c477d96`. El adaptador real del launcher detectó y habilitó las bases v2 y v3 para ambas ediciones. Los resultados están en `mega-icon-qa/adaptador/result-v2.txt` y `result-v3.txt`.

#### Verificación en juego

- La bolsa muestra las megapiedras en OBJETOS junto a una Poké Ball intacta. El texto y el icono corresponden al elemento enfocado. Se recorrieron Falinksita, Feraligatrita y las dos Charizarditas en `20261127-200241-w2-iconos-mega-cap20` y `20261127-200241-b2-iconos-mega-cap20`.
- En `20261127-200241-w2-cap20-charizardita` y `20261127-200241-b2-cap20-charizardita`, Charizard con la piedra 529 ejecutó la transformación a la forma 1 al seleccionar MEGA. Las trazas `*-cap20-mega.log` registran el cambio.
- En `20261127-195904-w2-iconos-g5it3-menta` y `20261127-195904-b2-iconos-g5it3-menta`, el juego aplicó Menta Firme con G5IT v3 y guardó. Ambos bancos conservaron el modificador 3 y la naturaleza original (0 en Blanco 2 y 7 en Negro 2).
- Las bases regeneradas y el atlas local están en `build-pokemon/qa-randomizer-relevo/mega-icon-qa`. Para repetir la prueba de bolsa, usar los parches `<ed>-expansion.g5rp` y sus auxiliares, el estado `<ed>-bolsa` y el replay `<ed>-bolsa.inputs` con `megas-qa/bolsa.touches`.

### Garra Dura y Fuerza Cerebral · capacidad 21

#### Pruebas automáticas

- En el commit `0f2d7fb`, Cargo aprobó 198 pruebas y omitió 6 que requieren otro entorno. Se comprueban el evento correcto, la supresión por Bilis y el redondeo de los multiplicadores.
- El generador real produjo semillas deterministas con 3 554 asignaciones de cada habilidad por edición al forzar los IDs 181 y 233 por separado. La comprobación lee los IDs almacenados en los NARC del parche generado.

#### Pruebas en Blanco 2 y Negro 2

Se reprodujeron los combates en cada port español, con copias de QA del guardado y de la expansión. Estas son las trazas del cálculo que usa el juego. La unidad del multiplicador es 4 096.

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Garra Dura, Placaje de contacto | 4 096 → 5 325 | 4 096 → 5 325 |
| Garra Dura, Rapidez sin contacto | 4 096 → 4 096 | 4 096 → 4 096 |
| Mega-Charizard X permanente y temporal, Garra Dragón | 4 096 → 5 325 en ambas formas mega | 4 096 → 5 325 en ambas formas mega |
| Fuerza Cerebral, Impactrueno supereficaz | 4 096 → 5 120 | 4 096 → 5 120 |
| Fuerza Cerebral, Placaje neutro | 4 096 → 4 096 | 4 096 → 4 096 |
| Mandíbula Dragón, Garra Dragón | 4 096 → 6 144 | 4 096 → 6 144 |

- En los ocho escenarios `*-abl-*-guardar` de las 20:29 se verificó que el juego escribió la partida y que ambos bancos conservaron los IDs esperados. Garra Dura se guardó en las formas 0 y 1. Tras la mega temporal se guardaron la forma 0, Mar Llamas (66) y la Charizardita X. Fuerza Cerebral se guardó como 233.
- Los replays `*-abl-*-datos` de las 20:32 volvieron a cargar las partidas y abrieron la ficha de Garra Dura en Charizard y Mega-Charizard X, y de Fuerza Cerebral en Charizard. La base española usada para QA muestra «Fuerza Cerebra» por el límite de longitud del texto en esa base. Los bancos guardados conservan el ID completo.
- Evidencia local en `build-pokemon/qa-randomizer-relevo/runs` y `modern-abilities-qa`. Los replays con el prefijo `*-abl-` de las 20:27 usan el motor recompilado, con `GEN5_BATTLE_ABILITY_DEBUG=1` y su estado en `modern-abilities-qa/<ed>/<caso>`. El parche y sus auxiliares son `megas-qa/<ed>-boton.g5rp`. Para repetir la ficha, usar `recarga-datos.inputs` y `recarga-datos.touches` durante 9 400 fotogramas con el guardado escrito por el juego.

### Peluche, Punk Rock y Escama de Hielo · capacidad 21

#### Pruebas automáticas

- En Gen5 `9865999`, Cargo aprobó 199 pruebas y omitió 6. El launcher conserva sus 5 pruebas CTest aprobadas.
- El generador real produjo 3 554 asignaciones de cada ID por edición al forzar 218, 244 y 246 por separado. Las pruebas unitarias del cálculo cubren la composición de efectos y la supresión de Rompemoldes por Bilis.

#### Pruebas en Blanco 2 y Negro 2

| Acción comprobada | Multiplicador nativo en ambas ediciones |
| --- | --- |
| Peluche recibe Placaje, de contacto y ajeno al tipo Fuego | 4 096 → 2 048 |
| Peluche recibe Ascuas, de tipo Fuego sin contacto | 4 096 → 8 192 |
| Peluche recibe Puño Fuego, de tipo Fuego y contacto | 4 096 → 4 096 |
| Punk Rock usa Eco Voz o Placaje | 4 096 → 5 325 con Eco Voz. Placaje queda en 4 096. |
| Punk Rock recibe Eco Voz o Pistola Agua | 4 096 → 2 048 con Eco Voz. Pistola Agua queda en 4 096. |
| Punk Rock recibe Eco Voz del rival con Rompemoldes | 4 096 → 4 096. El portador quedó a 17 de 19 PS, frente a 18 de 19 sin Rompemoldes. |
| Escama de Hielo recibe Pistola Agua o Placaje | 4 096 → 2 048 con Pistola Agua. Placaje queda en 4 096. |
| Garra Dura usa Placaje después de recibir Bilis | 4 096 → 4 096 |
| Puño Férreo usa Puño Fuego | El efecto original conserva 4 915. El control con Flexibilidad queda en 4 096. |
| Mandíbula Dragón usa Garra Dragón | 4 096 → 6 144 |

- Replays de combate de las 20:39 y 20:41 bajo `runs/*-abl-*`. Para repetir, `modern-abilities-qa/rivales.py` prepara las copias que usa cada caso. Usar `megas-qa/<ed>-ver.inputs` y `megas-qa/sinboton.touches`, junto con el parche del rival correspondiente y sus auxiliares. Los replays de Bilis usan `<ed>/bilis.inputs` y `<ed>/bilis.touches`.
- En Blanco 2 se guardó después de vencer al rival. En Negro 2 se guardó desde el menú de campo. `pokemon-qa-guardado.py` confirmó los IDs 218, 244 y 246 en los dos bancos de las seis partidas. Las recargas `*-abl-{peluche,rock,escamas}-datos` abrieron las fichas de cada habilidad a partir de esos guardados. La base de QA muestra «Escama de Hiel» en la ficha por el límite de longitud del texto. El ID 246 se conserva completo.

### Alas Vendaval · capacidad 22

#### Pruebas automáticas

- Cargo aprobó 200 y omitió 6. El caso unitario comprueba tipo Volador, PS completos, PS reducidos, debilitamiento y supresión de la habilidad.
- El generador real asignó 3 554 veces el ID 177 en cada edición al forzarlo. Las instalaciones españolas de QA quedaron en `ready` con Gen5 `0.1.0+6f760bb3b0`.

#### Pruebas en Blanco 2 y Negro 2

- Un Charizard más lento que Magikarp actuó primero con Ataque Ala y 19 de 19 PS. Con el mismo movimiento y 12 de 19 PS actuó primero Magikarp. La traza del servidor cambia 7 a 8 en el primer caso, y queda en 7 en el segundo. Las capturas del fotograma 11 880 muestran quién actuó primero en los replays `*-abl-alas-volador` y `*-abl-alas-danado`.
- Con Placaje y PS completos el valor quedó en 7. Con Mega-Charizard X permanente a PS completos y Ataque Ala pasó a 8. Replays `*-abl-alas-normal` y `*-abl-alas-permanente`.
- Los replays `*-abl-alas-menu-guardar` escribieron la partida. Los dos bancos conservaron el ID 177 y los replays `*-abl-alas-datos` abrieron su ficha tras recargar.
- En `*-abl-alas-temporal-semilla` se usó el parche generado por el Randomlocke. Charizard tenía Mar Llamas antes de megaevolucionar y recibió Alas Vendaval de la fila sorteada para Mega-Charizard X. En el turno de transformación, Magikarp actuó primero. En el siguiente, Ataque Ala salió primero y la prioridad interna del servidor pasó de 7 a 8. En ambas ediciones se observaron los diálogos de acción de los fotogramas 12 000 y 16 000. El motor ordena el turno antes de transformar al Pokémon y debe revisarse ese punto para cubrir el turno de activación.

### Lote pasivo de potencia y daño · capacidad 23

Runtime `4e9bc90`, launcher `ff6df3b`. Pruebas unitarias `flag_and_type_power_modifiers` y `damage_defense_modifiers_and_unbreakable_ones`; `cargo test` 199 en verde y `ctest` 5/5.

Combate real en Blanco 2 y Negro 2 con `GEN5_BATTLE_ABILITY_DEBUG=1`. `modern-abilities-qa/lote-pasivas.py` prepara los estados `<ed>/pas-*` (Charizard del guardado `megas-qa/<ed>-estado-piedra` con la habilidad y el movimiento del caso) y los rivales `<ed>/rival-*.g5rp` (Magikarp salvaje con un movimiento y, si procede, Rompemoldes). `lote-pasivas.ps1` lanza los replays `megas-qa/<ed>-ver.inputs` con `sinboton.touches` durante 14 100 fotogramas, de seis en seis. Los 56 replays acabaron en PASS con estos ratios:

- Potencia: Mandíbula Fuerte con Mordisco, Megadisparador con Hidropulso, Cortante con Corte, Acero Templado y Alma Acerada con Cabeza de Hierro y Transportarrocas con Lanzarrocas pasan de 4096 a 6144. Transistor con Impactrueno, a 5325. Pompa con Pistola Agua, a 8192. Los controles (Placaje o Pistola Agua sin pulso) quedan en 4096.
- Daño recibido: Pelaje Recio a 2048 con Placaje y con Psicocarga; 4096 con Pistola Agua y con Placaje de un rival con Rompemoldes. Pompa a 2048 con Ascuas; Sal Purificadora a 2048 con Impresionar y 4096 con Placaje y con Rompemoldes. Guardia Espectro a 2048 con PS completos, también contra Rompemoldes. Armadura Prisma a 3072 con Pistola Agua supereficaz, también contra Rompemoldes, y 4096 con Placaje.
- Sorteo: `pasivas-qa` contiene la base `wl_pokemon_rand expand` de cada edición (mapa G5AB de 301 bytes, sin avisos para 262, 272, 276 y 292) y cuatro generaciones deterministas en las que solo queda una habilidad ancha permitida. Con la de Sal Purificadora, el Patrat salvaje recibió la 272 y el registro del daño la muestra como defensora (`*-abl-pas-sorteo-sal`, estado `pas-sorteo` con Placaje).
- Las capturas de los fotogramas finales muestran el turno siguiente del combate. Con seis replays en paralelo, un replay de Negro 2 no entró en combate; al repetirlo solo, dio el resultado esperado.

No se repitió guardado y recarga por habilidad: el efecto depende solo de la ID, cuya persistencia ancha se probó con Mandíbula Dragón.

### Antibalas · capacidad 24

Runtime `87f13a0`. Prueba unitaria `bulletproof_blocks_only_bullet_moves`; `cargo test` 200 en verde, `ctest` 5/5. Instalaciones de QA actualizadas con `gen5 update` (registros `pasivas-qa/*-cap23-update.log`). El generador emite 171 → 43 en el mapa G5AB; los rivales de `lote-pasivas.py` copian ese valor en su tabla.

Combate real en las dos ediciones, estados `pas-antibalas` y `pas-insonorizar` (Charizard con 171 o 43 y Salpicadura):

- Bomba Lodo contra Antibalas: el registro marca `bullet true`; en pantalla salen el aviso «Antibalas de Ferroseed» y «No afecta a Ferroseed…», y los PS siguen en 19/19 (capturas cada 100 fotogramas en `*-b2-abl-pas-antibalas-bomba`, fotogramas 12 100–12 300).
- Eco Voz contra Antibalas: `bullet false` y recibe daño. Placaje también daña.
- Bomba Lodo de un rival con Rompemoldes: el manejador no se ejecuta y Charizard baja a 15/19.
- Regresión de Insonorizar: Eco Voz queda bloqueado (19/19) y Bomba Lodo hace daño.

### Inmunidades de Pompa y Sal Purificadora · capacidad 25

`pasivas-qa/estados.py` prepara los estados `inm-*` (Blastoise para la quemadura, porque Charizard es de tipo Fuego, con Llamasfera; Charizard con Toxisfera). `lote-pasivas.py` da a los rivales el mapa con 199 → 41 y 272 → 102. Instalaciones actualizadas con `gen5 update`. Resultado en las dos ediciones, capturas del fotograma 14 100:

- Pompa con Llamasfera: sin estado. Torrente con Llamasfera: QUE.
- Sal Purificadora contra Onda Trueno: sin estado y traza `status guard weather 0->1`. Mar Llamas: PAR. Rival con Rompemoldes: PAR.
- Sal Purificadora con Toxisfera: sin estado. Mar Llamas: ENV.

### Pieles, Voz Fluida y Primer Auxilio · capacidad 26

Instalaciones actualizadas con `gen5 update`, rivales con 96 en el mapa para 174, 182, 184, 204 y 206. Resultado en las dos ediciones (`*-abl-piel-*`, `*-abl-voz-fluida-*` y `*-abl-primer-auxilio*`):

- Placaje con Piel Helada, Piel Feérica, Piel Celeste y Piel Eléctrica cambia de tipo 0 a 14, 18, 2 y 12, y su potencia pasa de 4096 a 4915. Ascuas con Piel Feérica conserva el Fuego y queda en 4096.
- Eco Voz con Voz Fluida pasa de tipo 0 a 10.
- Primer Auxilio con Gigadrenado sube la prioridad de 7 a 10, y Charizard actúa antes que Magikarp (capturas cada 100 fotogramas en `*-b2-abl-primer-auxilio-contacto`, del 12 000 al 12 300: Gigadrenado, «¡Es muy eficaz!» y después Placaje del rival). Con Placaje queda en 7.

### Firmeza, Hidrorrefuerzo y Combustible · capacidad 27

Rivales con 154 en el mapa para 192, 195 y 243 e instalaciones actualizadas. Resultados en las dos ediciones (`*-abl-golpe-*`):

- Firmeza con Placaje: `raise Some((2, 1))`.
- Hidrorrefuerzo con Pistola Agua: `Some((2, 2))`. En pantalla salen el aviso «Hidrorrefuerzo de Ferroseed» y «¡La Defensa de Ferroseed ha subido mucho!» (capturas cada 100 fotogramas en `*-b2-abl-golpe-hidro-especial`). Con Placaje: `None`.
- Combustible con Ascuas: `Some((5, 6))`. En pantalla salen el aviso y «¡La Velocidad de Ferroseed ha subido muchísimo!». Con Placaje: `None`.

### Pulso Cura con Megadisparador · capacidad 28

`pasivas-qa/estados.py` crea el estado `cura-herido`: Charizard con 5 de 19 PS. La vida actual está en el bloque de combate del equipo, cifrado con el PID. El rival Magikarp solo conoce Pulso Cura, con Megadisparador o sin ella. En las dos ediciones, la traza da `ratio 50->75` con Megadisparador y `50->50` con Nado Rápido. En el fotograma 14 100, Charizard tiene 19/19 PS en el primer caso y 15/19 en el control.

### Auras y Rompeaura · capacidad 29

Rivales con 57 en el mapa para 186, 187, 188 y 252. Resultados en las dos ediciones (`*-abl-aura-*`, `*-abl-rompeaura-*`):

- Charizard con Aura Oscura contra Magikarp con Mordisco: la traza da `field [(0, 186), (12, 33)]` y la potencia de Mordisco pasa de 4096 a 5448. En Negro 2, el Mordisco de Charizard también pasa a 5448. En Blanco 2, el Mordisco del rival hizo retroceder a Charizard.
- Con Rompeaura en el rival, la potencia pasa a 3072 para los dos.
- Con el aura en el rival y Rompeaura en Charizard: 3072. Con el aura solo en el rival y Charizard con Mandíbula Fuerte: 5448 para el Mordisco rival.

### Geofagia, Cuerpo Horneado, Surcavientos y Termoconversión · capacidad 30

`pasivas-qa/estados.py` prepara los estados `abs-*` (Blastoise con 5 PS para Geofagia y Cuerpo Horneado, y Charizard para las otras). Los rivales llevan en el mapa 270 → 154, 273 → 78, 274 → 157 y 297 → 10. Resultado en las dos ediciones:

- Geofagia contra Bofetón Lodo: traza `check 4`, sin daño y cura de 5 a 9 PS. Con Placaje recibe daño (3/19).
- Cuerpo Horneado contra Ascuas: sin daño. Salen el aviso y «¡La Defensa de Ferroseed ha subido mucho!» (capturas cada 100 fotogramas en `*-b2-abl-abs-horneado-fuego`). Con Rompemoldes en el rival y con Torrente como control: daño y quemadura.
- Surcavientos contra Tornado: sin daño. Salen el aviso y «¡El Ataque de Ferroseed ha subido!». Con Placaje recibe daño.
- Termoconversión con Ascuas: `raise Some((1, 1))`. Con Placaje: `None`.
- Con la base generada (`pasivas-qa/<ed>-base.g5rp`) y su mapa sin retoques, el aviso muestra «Cuerpo Horneado de Ferroseed» en las dos ediciones (fotogramas 12 100–12 300 de `*-abl-abs-horneado-fuego`). El generador escribió 171 → 43, 174 → 96, 186 → 57, 192 → 154, 199 → 41, 252 → 57, 270 → 154, 272 → 102, 273 → 78, 274 → 157 y 297 → 10.

### Tesoros del Desastre, Batería y Fuente Energía · capacidad 31

Bases regeneradas (`pasivas-qa/<ed>-base.g5rp`, 284–287 → 57 y Fuente Energía → 57). Los rivales con habilidad mayor de 255 escriben el byte alto en las casillas 53–55 de la fila personal. Resultados en las dos ediciones (`*-abl-ruina-*`), en la fase de daño:

- Tablilla Debacle en Charizard: el Placaje de Magikarp pasa de 4096 a 3072. Ascuas no cambia, y el Placaje del propio portador tampoco.
- Caldero Debacle en Charizard: la Pistola Agua de Magikarp pasa a 3072.
- Espada Debacle en Magikarp: su Placaje contra Charizard pasa a 5461. Abalorio Debacle en Magikarp: su Pistola Agua pasa a 5461. Los ataques de Charizard contra el portador no cambian.
- Batería y Fuente Energía: solo prueba unitaria (`auras_and_ally_steel`). Necesitan un combate doble.

### Movimientos con donante nativo · capacidad 32

Bases regeneradas e instalaciones actualizadas con `gen5 update`. Charizard usa el movimiento ampliado contra Magikarp, con Placaje (`*-abl-mov-*`, capturas cada 100 fotogramas). En las dos ediciones, la traza `move N handlers of D` aparece en los cuatro casos:

- Calamidad (918 → Superdiente): Magikarp queda con la mitad de su barra de PS.
- Escudo Real (629 → Protección): «¡Ferroseed se está protegiendo!» y después «¡Ferroseed se ha protegido!» ante el Placaje.
- Triple Axel (854 → Triple Patada): «N.º de golpes: 3».
- Dracoenergía (861 → Estallido): el manejador queda conectado. No se ha medido la potencia.

### Segundo lote de movimientos · capacidad 33

Nuevos donantes nativos: Clemencia → Falso Tortazo, Cura Floral → Pulso Cura, Foco → Señuelo, Vendaval Gélido y Simún de Arena → Vendaval, Electormenta → Trueno, Giro Mortífero → Giro Rápido y Furia Taurina → Demolición. En las dos ediciones, Clemencia y Electormenta registran la traza de sus manejadores. En la fase de daño, Electroderrape pasa de 4096 a 5461 contra Magikarp (supereficaz), y Nitrochoque (neutro) se queda en 4096.

### Eficacias especiales · capacidad 34

Instalaciones actualizadas con `gen5 update`. En las dos ediciones, Liofilización contra Magikarp da la traza `effectiveness 2->4` y en pantalla «¡Es muy eficaz!». Rayo Hielo, como control, da «No es muy eficaz…» (fotogramas 12 000–12 900 de `*-abl-mov-liofilizacion-*` y `*-abl-mov-rayo-hielo-*`). Plancha Voladora contra Agua da `3->3`, que es correcto (Lucha y Volador neutros), pero no distingue el efecto. Mil Flechas solo tiene prueba unitaria: hace falta un defensor Volador.

### Animaciones por forma del movimiento

El generador elige ahora la animación entre los movimientos de Gen V con la misma bandera de forma de Showdown. 47 de 48 encuentran donante de su forma; la lista está en el informe de `expand` (`pasivas-qa/<ed>-base.g5rp.txt`, regenerado con `pasivas-qa/bases.ps1`). En las dos ediciones, Psicocolmillo usa la animación de Hipercolmillo y se ven los colmillos sobre Magikarp. Puño Jet usa la de Puño Sombra, y por su prioridad Charizard actúa antes que Magikarp (capturas cada 25 fotogramas en `*-abl-anim-*`).

### Regresión final de la noche · capacidad 34

Con el runtime y las bases finales, los 176 replays de `lote-pasivas.ps1` (88 casos por edición) llegaron al fotograma final. 22 no tienen traza por diseño: controles nativos, Insonorizar, Rompemoldes, animaciones y Rayo Hielo. Otros 3 no la tuvieron porque, con seis replays en paralelo, no saltó el encuentro (`w2-pas-carga`, `w2-abs-geofagia-barro` y `b2-pas-mandibula-no-mordisco-aura`). Repetidos solos, dieron la traza esperada. Las dos generaciones de Randomlocke con la semilla `noche-final` son deterministas, con un catálogo de 268 habilidades (255 más las 13 anchas con efecto propio) y sin movimientos OHKO.

### Nieve de Gen IX en lugar de granizo · capacidad 35

Decisión de Markel del 28/11: ante una duda de diseño, se aplica la regla de la Gen 9 o de Champions. Instalaciones actualizadas y bases regeneradas. Resultados en las dos ediciones:

- Snorunt con Alerta Nieve (`nieve-alerta`): el Placaje de Magikarp pasa de 4096 a 2731 en la fase de daño, el equivalente a Defensa ×1,5, y al final del turno no hay daño por clima.
- Charizard con Paisaje Nevado (`nieve-paisaje`): sale «¡Ha empezado a nevar!» (los textos 87, 92 y 96 de los archivos 17 y 19 de `a/0/0/2`) y nadie recibe daño al final del turno. Antes de enganchar `GetMoveWeather` (arm9) el movimiento fallaba con «¡Pero ha fallado!».

### Sprite de Mega-Zygarde

`pokemon-preparar-expansion.ps1` descarga también el id 10120 (Zygarde Completo) del commit fijado, y `expand` lo usa para `zygarde-mega` con el aviso «usa el sprite de Zygarde Completo (10120)». La base `pasivas-qa/<ed>-zygarde.g5rp` (`WL_EXPAND_QA_WILD=718,1,5`) pone un Mega-Zygarde salvaje. En las dos ediciones el combate muestra ese sprite (`*-abl-mega-zygarde`, fotograma 14 100).

### Quitanieves · capacidad 36

El rival tiene Alerta Nieve y Placaje, y Charizard tiene Quitanieves (el control usa Nado Rápido). En las dos ediciones, el gancho `BattleSwiftSwimWeather` (ov167 + 0x246e0) responde lluvia cuando nieva: la traza pasa de `weather 3->2`, y sin nieve de `0->255`. Magikarp actúa primero en los dos casos. El Charizard del guardado tiene la Velocidad de Ferroseed y sigue siendo más lento aunque la duplique, así que el orden no distingue el efecto. Queda como implementada sin verificación jugable.

### Reacciones y prioridad · capacidad 37

Bases regeneradas. En las dos ediciones:

- Baba (183) con el Placaje rival: traza `Some((5, 255))`, aviso y «¡La Velocidad del Magikarp salvaje ha bajado!». Con Ascuas: `None`.
- Cólera (201) con 11 de 19 PS y el Placaje rival: aviso y «¡El Ataque Especial de Ferroseed ha subido!».
- Regia Presencia (214) contra Ataque Rápido: `blocked true`, aviso y «No afecta a Ferroseed…». Con Placaje: `false`.
- Vigilante (198): 4096 → 8192 contra el Magikarp recién salido. Monotema (255): 4096 → 6144 con Placaje.
- La primera ejecución de Regia Presencia no bloqueó nada. El bando se calculaba como `(id / 6) & 1`, pero el juego usa `id < 12` (`GetSideFromMonID`). Eso también corrige los aliados de Alma Acerada, Batería y Fuente Energía, que antes contaban como aliado al rival salvaje (id 12).

### Climas primigenios y donantes del mapa · capacidad 38

Error del generador: el mapa G5AB solo recibía el donante de una habilidad de 165 a 255 cuando alguna especie normal de la expansión la tenía. Comparado con el mapa anterior, ahora ganan donante Piel Celeste (184 → 96), Piel Eléctrica (206 → 96), Rizos Rebeldes (221 → 154) y los tres climas primigenios. Las pruebas anteriores de Piel Celeste y Piel Eléctrica usaban rivales con el mapa retocado a mano, así que en una partida generada no habrían funcionado.

En las dos ediciones (`*-abl-primal-*`):

- Mar del Albor: llueve desde el principio y Ascuas contra Charizard da «No afecta a Ferroseed…» (traza `2->0` y `3->0`).
- Tierra del Ocaso: hace sol y Pistola Agua da «No afecta a Ferroseed…».
- Ráfaga Delta: Lanzarrocas contra Charizard pasa de 4 a 3 en la parte Volador y sigue siendo «muy eficaz» por la parte Fuego.

### Ensañamiento · capacidad 39

`pasivas-qa/estados.py` crea el estado `envenenado`: el código de condición 5 va en +0x88 del bloque de combate del equipo, como en `habilidad-byte-qa`. Un primer intento con el bit 3 no envenenó a Charizard. El rival Magikarp tiene Ensañamiento y Placaje. Con instalaciones actualizadas, en las dos ediciones: traza `critical on poisoned target` y «¡Un golpe crítico!». Con el rival sin Ensañamiento no hay crítico.

### Revés · capacidad 40

Charizard con 2 PS (estados `reves` y `detonacion`) y el rival con Pistola Agua, supereficaz y sin contacto. En las dos ediciones, Revés da la traza `damage 4 -> 2`: deja la cuarta parte de los PS del atacante y devuelve los 2 PS perdidos. En pantalla salen el aviso «Revés de Ferroseed» y «¡El Magikarp salvaje ha sido herido!». Con Detonación y Pistola Agua no hay reacción. Con Placaje, Detonación sí reacciona (control nativo).

### Psicocolmillo · capacidad 41

Psicocolmillo toma los manejadores de Demolición. El rival Magikarp usa Reflejo y después Charizard usa Psicocolmillo. En las dos ediciones sale «¡El efecto de Reflejo en el equipo enemigo se ha disipado!» (`*-abl-anim-psicocolmillo-reflejo`).

### Electropico, Branquibocado, Prensa Metálica e Hidrovapor · capacidad 42

`move_power_modifier` en la fase de potencia. En las dos ediciones:
- Prensa Metálica toma los manejadores de Estrujón y su potencia se escala a 100 (traza 4096 → 3413).
- Hidrovapor, con Sequía, pasa de 4096 a 12288: ×1,5 con sol sobre el ×0,5 del motor.
- Electropico, con Magikarp actuando antes, queda en ×1, que es el caso negativo correcto. El doble queda sin prueba en combate.

### Regresión de la capacidad 42

`lote-pasivas.ps1` completo: 226 replays, todos en PASS. Los que no tienen traza son, por diseño, controles nativos o casos negativos. Cuatro casos no entraron en combate con seis replays en paralelo (`w2-mov-triple-axel`, `b2-pas-transistor`, `b2-pas-transistor-no` y `b2-pas-carga`). Repetidos solos, dieron la traza esperada.

### Pelusa · capacidad 43

El trabajo de cambio de estadística de Justiciero recibe `count` (+0xf) y los ids (+0x10) de todos los demás Pokémon en el campo. En las dos ediciones salen el aviso «Pelusa de Ferroseed» y «¡La Velocidad del Magikarp salvaje ha bajado!» tras el Placaje rival. El primer intento en Negro 2 no llegó al combate y se repitió.

### Fuerza G y Láser Veleidoso · capacidad 44

En las dos ediciones, Fuerza G pasa de 4096 a 6144 después de que el rival use Gravedad (`IsFieldEffectActive`, ov167 + 0x3c1b4) y no cambia sin ella. Láser Veleidoso tira `BattleRandom` (+ 0x23800) solo en el flujo real. En esta prueba no salió el doble, así que queda sin verificación suficiente.

### Movimientos con donante nativo: lote de verificación

21 casos `don-*` en las dos ediciones (`*-abl-don-*`, capturas cada 100 fotogramas). Los 42 replays registran `move N handlers of D`. En pantalla:
- Escudo Real, Barrera Espinosa, Búnker, Obstrucción, Telatrampa y Muralla Ardiente: «se ha protegido» ante Placaje.
- Explosión Bruma: el usuario se debilita.
- Voltioplancha: «¡Es muy eficaz!» y Magikarp se debilita.
- Cura Floral: «los PS del Magikarp salvaje están al máximo».
- Fría Acogida: «¡Ha empezado a nevar!».
- Vendaval Gélido y Simún de Arena fallaron por precisión (80 %).
- Viraje golpea, pero el guardado no tiene otro Pokémon con el que cambiar, así que el cambio no se probó.
- El resto golpea sin un efecto distinguible en un solo turno.

### Lariat Oscuro, Paso Dimensional y claves de Showdown · capacidad 45

`INVENTARIO_MOVIMIENTOS.md` ahora también trata como lógica pendiente las claves de datos de Showdown que exigen código: `overrideOffensiveStat`, `ignoreDefensive`, `smartTarget`, `stealsBoosts`, etcétera. Antes, Plancha Corporal o Dardos Dragón contaban como plantilla. Lariat Oscuro toma los manejadores de Guardia Baja y Paso Dimensional los de Amago. En las dos ediciones, Paso Dimensional contra la Protección del rival da «el Magikarp salvaje se ha dejado engañar». Calamidad, como control, queda bloqueada. De Lariat Oscuro solo se comprobó la traza del manejador.

### Plancha Corporal · capacidad 46

En el gancho de la estadística de ataque (`attack_ratio`), Plancha Corporal multiplica la proporción por la Defensa entre el Ataque del usuario, cada uno con sus niveles. En Negro 2 da Ataque 11, Defensa 15 y 4096 → 5585. En Blanco 2, Ataque 10, Defensa 15 y 4096 → 6144.

### Coraza Reflejo

El generador le da como donante Cuerpo Puro (29). En las dos ediciones, el Gruñido rival da el aviso «Coraza Reflejo de Ferroseed» y «¡Las características de Ferroseed no bajan!». Insonorizar, como control nativo, bloquea el mismo Gruñido con «No afecta a Ferroseed…».

### Tenacidad, Espada Indómita, Escudo Recio y Ultraimpulso · capacidad 47

`BattlePopWork` (ov167 + 0x12b48, entrada de `BattleHandler_PopWork`) ajusta los trabajos de cambio de estadística (tipo 14) según la habilidad real de quien los empuja. Espada Indómita y Escudo Recio usan ahora Descarga como donante. Antes usaban Autoestima y Armadura Batalla, que no tenían nada que ver. El registro de una vez por combate se vacía en `BattleFlowReset`. En las dos ediciones:
- Tenacidad: el Gruñido rival da el aviso y «¡El Ataque Especial de Ferroseed ha subido mucho!».
- Espada Indómita: traza `stat 3->1`. En Negro 2, el aviso y «¡El Ataque de Ferroseed ha subido!» al entrar (fotogramas 6 600–6 800).
- Escudo Recio: traza `stat 3->2`.

### Regresión de la capacidad 47

`lote-pasivas.ps1` completo: 294 replays, todos en PASS. Solo `b2-pas-mandibula-no-mordisco` se quedó sin traza fuera de los casos previstos: el encuentro no saltó. Repetido solo, dio la traza esperada.

### Coránima, Relincho Blanco y Relincho Negro · capacidad 48

Usan Autoestima como donante. `pop_work` cambia la estadística a Ataque Especial para Coránima y Relincho Negro. Relincho Blanco y Relincho Negro (264 y 265) pasan a `kOwnWideAbilities` y se sortean, y el generador escribe 153 en el mapa. Ultraimpulso, Coránima y los relinchos solo actúan al debilitar a un rival. Con el Charizard de prueba (nivel 5) no se ha logrado un debilitamiento en un turno, así que quedan sin verificación jugable.

### Habilidades al debilitar

La base `pasivas-qa/<ed>-nivel1.g5rp` (`WL_EXPAND_QA_WILD=129,0,1`) pone a Magikarp de nivel 1, y `pasivas-qa/ko.py` da a Charizard Dracoenergía. En las dos ediciones lo debilita en un turno: Ultraimpulso da `stat 1->2`, Relincho Negro y Coránima dan `stat 1->3`, y Relincho Blanco muestra su aviso tras «¡El Magikarp salvaje se ha debilitado!».

### Golpe Fantasma, Cuchilla Solar y Cerco Dimensión · capacidad 49

En las dos ediciones:
- Golpe Fantasma (manejadores de Golpe Umbrío): «Ferroseed ha desaparecido en un abrir y cerrar de ojos» y «¡Ferroseed ha evitado el ataque!» ante el Placaje rival.
- Cuchilla Solar (Rayo Solar): sin sol, «ha absorbido luz solar» y carga. Con Sequía ataca en el mismo turno.
- Cerco Dimensión (Amago): contra Protección, «se ha dejado engañar por Amago». El texto nombra al donante.

Limitación visual: el turno de carga reproduce la animación de una fase del movimiento.

### Campos · capacidad 50

Los cuatro movimientos de campo usan los manejadores de Salpicadura. El gancho `BattleSplashMessage` (ov167 + 0x2cd56) pone el campo durante 5 turnos y cambia el texto por los índices 1000–1003 de los bancos 17 y 19, que añade el generador. El runtime guarda el campo y lo descuenta en `BattleTurnEnd`. Los casos usan Blastoise (`pasivas-qa/campos.py`) como atacante que toca el suelo, porque Charizard es de tipo Volador. Resultados en Blanco 2 y Negro 2:
- Campo Eléctrico, Psíquico y de Hierba: ×1,3 al tipo del campo (4096 → 5325). Con Charizard como atacante no cambia.
- Campo de Niebla: Dragoaliento contra Magikarp, 4096 → 2048.
- Campo de Hierba: Terratemblor contra Magikarp, 4096 → 2048. Fitoimpulso sube de prioridad (`priority 7->8`) y golpea primero en el segundo turno, con `megas-qa/turnos.touches` y `QA_FRAMES=18000`.
- Voltiocambio ×2 y Pulso Campo ×2. Vasta Fuerza ×1,5, que con el campo queda en 4096 → 7987.
- Rodillo de Acero quita el campo.
- En pantalla, «¡El terreno de combate se ha cubierto de hierba!».
- Electrogénesis, Psicogénesis y Herbogénesis ponen su campo al entrar. Manto Frondoso reduce el Placaje a 2730/4096.

Regresión: `lote-pasivas.ps1` completo dio 338 replays en PASS. Cinco replays sin trazas se repitieron solos. Cuatro dieron su traza. Láser Veleidoso no muestra traza si no sale el doble.

Limitaciones: los campos no protegen de problemas de estado ni curan. El Campo Psíquico no bloquea la prioridad. Pulso Campo no cambia de tipo. Los movimientos de campo no tienen animación. Las génesis no muestran aviso ni texto.

### Cola Surf · capacidad 51

Donante: Nado Rápido, como Quitanieves. Un Blastoise con Cola Surf se enfrenta a un Magikarp que usa Campo Eléctrico. Cuando el campo está activo, la consulta de clima de Nado Rápido recibe lluvia: traza `ability 207 mon 0 weather 0->2`. Sin campo, la respuesta es `0->255`. Mismo resultado en Blanco 2 y Negro 2.

### Donantes nativos · capacidad 52

Probado con Charizard, `megas-qa/turnos.touches` y `QA_FRAMES=18000`, en las dos ediciones. Son las trazas `handlers of`. Capturas de Blanco 2:
- Trueno Súbito y Palma Rauda (Golpe Bajo): «¡Pero ha fallado!» contra Salpicadura. Trueno Súbito golpea primero contra Placaje.
- Limpieza General (Danza Dragón): «¡El Ataque de Ferroseed ha subido!».
- Bálsamo Osado (Paz Mental): suben el Ataque Especial y la Defensa Especial.
- Rayo Meteórico y Electrorrayo (Viento Cortante): cargan un turno y golpean en el siguiente.
- Recogearena (Recuperación): «¡Ferroseed ha recuperado PS!».

El generador añade los datos que Showdown aplica en `onHit`: las subidas de Limpieza General y Bálsamo Osado, y el 50 % de Recogearena.

### Donantes nativos · capacidad 53

Mismo método que en la capacidad 52. Capturas de Blanco 2 y trazas en las dos ediciones:
- Cambiapoder (Truco Fuerza): «¡Ferroseed ha cambiado su Ataque por su Defensa!».
- Decalcomanía (Imitación), contra Magikarp con Herbogénesis: aparece el aviso de la habilidad y el texto «ha copiado Herbogénesis». Al repetirlo, falla.
- Escaramuza (Sorpresa): golpea en el primer turno y falla en el segundo.
- Cura Selvática (Recuperación, 25 % y objetivo propio desde el generador): «¡Ferroseed ha recuperado PS!».
- Plegaria Lunar: solo se ha comprobado la traza.

### Homenaje Póstumo · capacidad 54

`pasivas-qa/campos.py` copia el primer Pokémon del guardado en el segundo puesto del equipo, con 0 PS. Con ese aliado debilitado, la traza es `move 895 fainted 1 power ratio 4096->8192` (potencia 100). Con un solo Pokémon, `fainted 0` y 4096. Mismo resultado en Blanco 2 y Negro 2. El recuento usa los Pokémon con 0 PS del mismo bando en `POKE_CON`.

### Puño Furia · capacidad 55

El runtime cuenta los golpes que recibe cada Pokémon, según su puntero de `BattleMon`. Solo cuenta el flujo real, no la simulación de la IA, y el recuento se reinicia con cada combate. Contra el Placaje de Magikarp, la traza pasa de `hits 1 ... 4096->8192` a `hits 2 ... 4096->12288` (Negro 2). Contra Salpicadura siempre es `hits 0`, en las dos ediciones. El recuento de Magikarp (`defender hit`) es independiente del de Charizard. Limitación: un golpe absorbido por un sustituto también cuenta.

### Desahogo · capacidad 56

`BattleTurnEnd` guarda los niveles de características de cada Pokémon. Desahogo duplica su potencia si alguno está más bajo que al acabar el turno anterior. Si el Pokémon no estaba en el campo, se compara con el nivel neutro. Prueba con Blastoise, más lento que Magikarp. Cuando Magikarp usa Gruñido, cada turno da `stages ...->[5..]`, luego `[4..]` y `[3..]`, siempre con `lowered true 4096->8192`. Con Placaje, `lowered false 4096->4096`. Mismo resultado en Blanco 2 y Negro 2.

### Regresión de la capacidad 56

`lote-pasivas.ps1` completo: 390 replays, todos en PASS. Los replays sin trazas son controles negativos y coinciden en las dos ediciones.

### Campos contra problemas de estado · capacidad 57

El gancho `BattleConditionCheckFail` está en ov167 + 0x0cd7e, en `ServerEvent_MoveConditionCheckFail` justo después de leer el indicador de fallo. Fuerza el fallo en dos casos, siempre que el objetivo toque el suelo:
- Campo de Niebla: estados 1–5, confusión y Bostezo.
- Campo Eléctrico: sueño y Bostezo.

Resultados en Blanco 2 y Negro 2:
- Blastoise con Nebulogénesis contra Onda Trueno: traza `terrain 3 blocks condition 1` y no queda paralizado.
- Charizard con Nebulogénesis: por ser volador no toca el suelo y queda paralizado («¡Ferroseed ya está paralizado!»).
- Blastoise con Electrogénesis contra Hipnosis: traza `terrain 1 blocks condition 2`.
- Control sin campo: Hipnosis no da traza. En la captura, la Hipnosis falló por precisión.

Limitación: se muestra el texto genérico de fallo, no el del campo.

### Mutatipo y Líbero · capacidad 58

En el cálculo de potencia del flujo real (no en la simulación de la IA), el runtime escribe el tipo del movimiento en `type1` y `type2` del `BattleMon` (+0xf8). Solo lo hace una vez por entrada al campo: `BattleMonAppeared` borra la marca. Charizard con Mutatipo e Impactrueno da `type 9/2->12`. Con Líbero y Pistola Agua da `9/2->10`. En las dos ediciones, la traza sale una sola vez a lo largo de tres turnos. No se ha medido si el STAB ya se aplica en el primer golpe. El cambio no muestra aviso ni texto, y los movimientos de estado no lo activan.

### Mimetismo · capacidad 59

Al calcular el daño, el runtime pone al atacante y al defensor con Mimetismo el tipo del campo activo y guarda sus tipos originales. Cuando ya no hay campo, se los devuelve. Charizard con Mimetismo y Placaje contra un Magikarp que usa Campo Eléctrico da `ability 250 type 9/2->12/12`. Sin campo no da traza. Mismo resultado en las dos ediciones. La vuelta al tipo original no se ha visto: el rival renueva el campo cada turno. Mutatipo y Líbero también aceptan ahora movimientos de tipo Hada (18).

### Tipo de Danza Despertar y Pulso Campo · capacidad 60

El gancho `BattleMoveParamType` está en ov167 + 0x10780, en `ServerEvent_GetMoveParam` justo después de leer `MOVE_TYPE`. Cambia el tipo que guarda el parámetro del movimiento. Como r6 ya está a cero en ese punto, el usuario se obtiene del valor `MON` del evento. Danza Despertar de Charizard da `move 727 type 0->9` (Fuego). Pulso Campo de Blastoise con Campo de Niebla da `move 846 type 0->18`, y el cálculo de daño ya lo ve como tipo 18 con ×2. Mismo resultado en Blanco 2 y Negro 2.

### Campo Psíquico frente a la prioridad · capacidad 61

El gancho `BattleNoEffectCheck` está en ov167 + 0x0990a, en `ServerControl_CheckNoEffect`, después de `ServerEvent_CheckNoEffect`. Solo actúa en la tercera comprobación (evento 0x2d). Fuerza «sin efecto» cuando se cumplen cuatro condiciones:
- Hay Campo Psíquico.
- El objetivo toca el suelo.
- El usuario es del bando contrario.
- La prioridad que el motor calculó para la acción del usuario supera la neutra (7). El gancho `BattleAbilityPriority` la guarda por Pokémon.

En las dos ediciones, Blastoise con Psicogénesis contra el Ataque Rápido de Magikarp da `psychic terrain blocks priority 8`. En Blanco 2 no pierde PS. Con Charizard (volador) no hay traza.

### Regresión de la capacidad 61

`lote-pasivas.ps1` completo: 412 replays en PASS. En Negro 2, Clemencia, Dracoenergía, Electroderrape, Nitrochoque y Telatrampa salieron sin traza porque no saltó el encuentro. Repetidos solos, todos dieron su traza.

### Donantes verificados en pantalla (capacidad 61)

- Furia Taurina (Demolición) contra el Reflejo de Magikarp: «El efecto de Reflejo en el equipo enemigo se ha disipado».
- Clemencia (Falsotortazo), con `una-pasiva.ps1` y la base `<ed>-nivel1.g5rp`: deja a Magikarp de nivel 1 con 1 PS y no lo debilita.
- Foco (Señuelo): «¡Pero ha fallado!» en combate individual.
- Furia Natural (Superdiente): Magikarp baja a la mitad de PS y luego a un cuarto.
- Patada Hacha (Patada Salto), contra Protección: Charizard se estrella y pasa de 19 a 10 PS. Al fallar, «¡Ferroseed ha fallado y se ha caído!».
- Plegaria Lunar: «¡Ferroseed ha recuperado PS!».
- Resarcimiento (Metal Burst), con Blastoise más lento que Magikarp: recibe el Placaje y devuelve daño.
- Traza nueva `gen5: entry move <id> power|damage ratio <r>`: muestra el multiplicador de cada movimiento expandido al entrar en el gancho de potencia y daño, en el flujo real.
- Mil Púas Tóxicas (Carga Tóxica): con Punto Tóxico, el Placaje rival envenena a Magikarp y la potencia pasa a 8192 (Blanco 2). En Negro 2 no salió el veneno.
- Dracoenergía (Estallido): con los PS llenos, Magikarp queda en rojo. Con 3/19 PS (`pasivas-qa/campos.py`), apenas pierde vida.
- Marcha Espectral y Chulería: la traza de entrada no cambia (4096). Marcha Espectral no llegó a ver a Magikarp envenenado. Chulería con Impulso aplica su potencia antes del gancho, así que sigue sin medirse.

### Fallo por condición y pérdida de tipo · capacidad 62

El gancho `BattleNoEffectCheck` comprueba además la condición propia de varios movimientos (r7 = parámetro del movimiento):
- Poltergeist falla si el objetivo no lleva objeto.
- Rodillo de Acero falla si no hay campo.
- Llama Final y Electropalmas fallan si el usuario no tiene el tipo Fuego o Eléctrico. Si lo tiene, lo pierde en `BattleTurnEnd`, y un usuario con ese único tipo pasa a Normal, porque el motor no tiene tipo «???».

Trazas en las dos ediciones:
- Charizard con Llama Final: `condition fails false`, luego `type loss 9/2->2/2`, y el segundo uso falla.
- Electropalmas y Poltergeist contra Magikarp salvaje fallan siempre.
- Rodillo de Acero sin campo falla. Con Campo Eléctrico, `fails false` y quita el campo.

### Efectos sin manejador nativo · capacidad 63

`BattleNoEffectCheck` aplica en el flujo real (no en la simulación de la IA), justo antes de que el movimiento alcance al objetivo:
- Cambiavelocidad: intercambia la Velocidad.
- Reversión: invierte los niveles.
- Polvo Mágico: convierte al objetivo en tipo Psíquico.
- Gas Corrosivo: quita el objeto.
- Trampa Venenosa: −1 a Ataque, At. Esp. y Velocidad si el objetivo está envenenado.

Robasombra toma los niveles subidos del objetivo en el gancho de potencia. Todos dan su traza en las dos ediciones. Trampa Venenosa solo la da después de que Punto Tóxico envenene a Magikarp. Robasombra y Reversión se probaron contra Rizo Defensa. No muestran texto propio ni se ha medido su efecto en combate, así que figuran como «sin verificación suficiente».

### Electrificación, Cortina Plasma, Puños Plasma, Alquitranazo, Bomba Caramelo y Bastión Final · capacidad 64

Las marcas por Pokémon se guardan por combate y las de turno se limpian en `BattleTurnEnd`. El tipo se cambia en `BattleMoveParamType`. Como Magikarp es más rápido que Charizard, Electrificación y Puños Plasma se probaron usados por el rival. En ese caso, el Placaje de Charizard da `move 33 type 0->12`. Con Cortina Plasma de Charizard, el Placaje de Magikarp da lo mismo.

Bastión Final sube cinco características y falla al repetirlo. Bomba Caramelo da `speed 6->5` al final del turno. Alquitranazo marca al objetivo, pero no se ha probado su debilidad al Fuego. Todas las trazas son iguales en Blanco 2 y Negro 2.

### Atrapar, suprimir y fallar · capacidad 65

- Mil Temblores y Presa Maxilar escriben la condición de Mal de Ojo (`conditions[22]`, tipo «depende de un Pokémon») al golpear.
- Octopresa atrapa, baja Defensa y Def. Esp. en cada `BattleTurnEnd` y falla si el objetivo ya está atrapado.
- Núcleo Castigo pone Bilis permanente si el objetivo ya actuó.
- Eructo falla sin una baya consumida.

Todas las trazas salen en Blanco 2 y Negro 2. Escudo Tatami usa los manejadores de Protección. Como Magikarp es más rápido, su Placaje llega antes y la protección falla por ser la última acción. La comprobación de primer turno no se ejecuta en los movimientos de protección.

### Regresión de la capacidad 65

`lote-pasivas.ps1` completo: 474 replays, todos en PASS.

### Categoría variable, Asalto Espadón, Aguijón Letal y Velo Aurora · capacidad 66

- `BattleMoveParamCategory` (ov167 + 0x10790) cambia la categoría de Géiser Fotónico y Moluscañón a física cuando el Ataque supera al At. Esp. Con Charizard, la traza es `category 2->1 (atk 10 spa 7)` en las dos ediciones.
- Asalto Espadón deja al usuario recibiendo el doble de daño hasta el final del turno siguiente: `target takes double ratio 4096->8192`.
- Velo Aurora usa los manejadores de Reflejo.
- Aguijón Letal da +3 Ataque al final del turno si el objetivo quedó debilitado. Contra Magikarp salvaje de nivel 1, el combate termina antes y no hay traza.

Bola de Polen, Bramido Dragón y Oído Cocina se marcan como no aplicables en combates individuales.

### Expulsarena y Antibarrera · capacidad 67

- Expulsarena toma el manejador de Justiciero. `justified_type` responde «Siniestro» a cualquier golpe, y `justified_stat` convierte el trabajo de subida en `CHANGE_WEATHER` (comando 29: arena, 5 turnos, cadena vacía). En Blanco 2 aparecen el aviso, la arena y el daño de la tormenta. En Negro 2 hay traza con Placaje y con Pistola Agua.
- Antibarrera toma Intimidación. `pop_work` convierte su trabajo en `REMOVE_SIDE_EFFECT` (comando 26: efectos Reflejo y Pantalla de Luz, bando rival). La traza sale al entrar en las dos ediciones.

### Habilidades más allá de la 255 · capacidad 68

`kOwnWideAbilities` añade 257, 266, 267, 283, 288, 289, 293, 296, 299, 300, 302, 311, 313 y 314. El mapa G5AB llega hasta la 314. En las dos ediciones dan su traza:
- Cuerpo Áureo bloquea Onda Trueno.
- Cola Armadura bloquea Ataque Rápido.
- Latido Oricalco da Placaje 5461 con sol.
- Motor Hadrónico pone el campo al entrar y da Ascuas 5461.
- Crin de Fuego da Ascuas 6144.
- Aura Protectora deja el Placaje rival en 2048.
- Néctar Dulce da `stat 1->7`.
- General Supremo da 4506 con un aliado debilitado y no cambia sin él.

Velo Pastel, Unidad Ecuestre, Ojo Mental, Cadena Tóxica y Salpicante usan donantes de Gen V y no tienen prueba propia.

### Capacidad 69

Piel Dragontina se añade a las -ate. Disemillar, Dinamo y Energía Eólica usan Justiciero: su trabajo pasa a `CHANGE_WEATHER` sin clima, es decir, sin efecto, y el runtime pone el campo o la carga. Coraza Ira suma a la regla de Enfado los niveles que faltan. Perro Guardián cambia a +1 el trabajo de Intimidación cuando todos sus objetivos tienen esa habilidad. Paleosíntesis y Carga Cuark multiplican por la estadística más alta.

Todas dan su traza en las dos ediciones: ver INVENTARIO_HABILIDADES, filas 269, 271, 275, 277, 280, 281, 282 y 309. Para los casos de Blastoise y de PS reducidos se usa `pasivas-qa/campos.py`.

### Capacidad 70

- Fuerte Afecto (Autoestima, una vez por combate): con la base de nivel 1 regenerada (`WL_EXPAND_QA_WILD=129,0,1`), da la traza `bond` en las dos ediciones.
- Mano Rápida: `priority 7->8` en Blanco 2.
- Olor Persistente (Justiciero con contacto): `reacts to the hit` en las dos ediciones.
- Oportunista copia el Rizo Defensa del rival al final del turno, en las dos ediciones.
- Impulso Anguila usa Levitación y no tiene prueba propia.

### Regresión de la capacidad 70

`lote-pasivas.ps1` completo: 532 replays, todos en PASS.

### Capacidad 71

- `BattleProtectBreak` (ov167 + 0x108f2, después de leer `FLAG` en `ServerEvent_CheckProtectBreak`) deja pasar los ataques de contacto de Puño Invisible y Turbotaladro. Se usa el movimiento de `BattleMoveParamEntry`.
- Capa Tóxica convierte el trabajo de Justiciero en `ADD_SIDE_EFFECT` (comando 25: Púas Tóxicas, permanente, cadena 0x98 con el bando).
- Cuerpo Mortal escribe la condición de Canto Mortal (`conditions[20]`, tipo «turnos», 3) en los dos Pokémon. El motor cuenta los turnos y debilita a Charizard.

Todo comprobado en Blanco 2, con trazas en Negro 2.

### Coste en PS de Cabeza Sorpresa, Metaláser y Clorofiláser

El generador pone el byte de curación de estos movimientos a −50. Con un valor negativo, el motor lo lee como `MOVE_PARAM_HP_COST` y, tras el golpe, cobra al usuario ese porcentaje de sus PS máximos como retroceso. En Blanco 2, Metaláser de Charizard contra Magikarp lo deja en 9/19.

### Golpe Mordaza, Polvo Explosivo, Truco Defensa y Proliferación · capacidad 72

`BattleNoEffectCheck` añade tres condiciones de fallo:
- Golpe Mordaza: el objetivo no puede usar movimientos de sonido durante dos turnos.
- Polvo Explosivo: los movimientos de Fuego del objetivo fallan ese turno.
- Truco Defensa: los movimientos de estado del bando rival fallan ese turno.

En las dos ediciones fallan, respectivamente, el Gruñido, las Ascuas y la Onda Trueno de Magikarp. Proliferación pasa a tener de 1 a 10 golpes en los datos.

### Fertilizante, Defensa Floral, Aura Magnética y Piñón Auxiliar · capacidad 73

`move_side_effect` sube los niveles de los Pokémon que alcanza el movimiento. Fertilizante y Defensa Floral actúan sobre los de tipo Planta. Aura Magnética y Piñón Auxiliar actúan sobre el usuario si tiene Más o Menos. Dan su traza en las dos ediciones. Última Palabra solo usa la plantilla, sin el cambio de Pokémon.

### Regresión de la capacidad 73

`lote-pasivas.ps1` completo: 564 replays, todos en PASS.

### Estruendo Escama y Deslome · capacidad 74

Los dos usan los manejadores de Tambor. `pop_work` reescribe sus trabajos cuando el dueño es quien usó el movimiento (`BattleMoveParamEntry` guarda ahora el movimiento y el usuario):
- El coste en PS de Estruendo Escama baja a 1/3.
- La subida pasa a +1 en Estruendo Escama y a +2 en Deslome. El runtime añade el resto de estadísticas.
- El texto de «Ataque al máximo» se desactiva.

En Blanco 2, Charizard pasa de 19 a 13 PS con Estruendo Escama. Las trazas salen en las dos ediciones.

### Absorbefuerza y Purificación · capacidad 75

Los dos usan los manejadores de Divide Dolor:
- `CHANGE_HP` (+0x10 usuario, +0x14 objetivo) pasa a curar al usuario: el Ataque del objetivo en Absorbefuerza, la mitad de PS en Purificación.
- En Purificación, el trabajo de mensaje se convierte en `CURE_CONDITION` (comando 11) para el problema de estado del objetivo. En Absorbefuerza, el mensaje se desactiva.

En Blanco 2, Absorbefuerza cura a Charizard de 17 a 19 PS. Purificación, tras el envenenamiento de Punto Tóxico, muestra «¡El Magikarp salvaje se ha curado del envenenamiento!» y cura a Charizard de 15 a 19 PS. Las trazas salen en las dos ediciones.

### Megasol, Medicina Extraña, Unísono y Cerrojo Feérico · capacidad 76

- Megasol: Ascuas 4096 → 6144 en las dos ediciones.
- Cerrojo Feérico pone la condición de Mal de Ojo de 2 turnos a usuario y objetivo; traza en las dos ediciones.
- Medicina Extraña y Unísono actúan al entrar sobre los aliados del bando (`BattleMonAppeared`) y necesitan un combate doble para probarse.

### Regresión de la capacidad 76

`lote-pasivas.ps1` completo: 576 replays, todos en PASS.

### Maduración y Carrillo · capacidad 77

`berry_work` (en `pop_work`) actúa cuando el dueño del trabajo lleva una baya (objetos 149–212):
- `RECOVER_HP`: Maduración duplica la cantidad y Carrillo suma 1/3 de los PS máximos.
- `STAT_CHANGE`: Maduración duplica la subida de las bayas de apuro (objetos 201–207).

Las pruebas usan Charizard con 8/19 PS y Baya Aranja (`pasivas-qa/campos.py`). Con Maduración o Carrillo, la barra queda llena en las dos ediciones. Sin ellas, queda en 18/19. La Baya Lichi con Maduración dio traza en Blanco 2.

### Gas Reactivo, Títere Tóxico, Receptor y Reacción Química · capacidad 78

- Gas Reactivo marca a los demás con Bilis al entrar y al final de cada turno. El portador se identifica por su ID de combate: `BattleMonAppeared` puede recibir otra copia del `BattleMon`, con un puntero distinto al de `POKE_CON`. Unísono y Medicina Extraña también comparan por ID.
- Títere Tóxico confunde al envenenar, desde `BattleConditionCheckFail`, con r4 como atacante.
- Receptor y Reacción Química comparan los PS del final del turno anterior.

Trazas de Gas Reactivo y Títere Tóxico en las dos ediciones. Receptor y Reacción Química necesitan un combate doble.

Mutatipo y Líbero también guardan ahora el ID de combate en lugar del puntero. Así se reinician bien al volver a entrar. Repetidas las pruebas en las dos ediciones, sale una traza por entrada.

### Amor Filial · capacidad 79

`BattleMultihitMax` está en ov167 + 0x11448, en `ServerEvent_CheckMultihitHits`, justo cuando vuelve `PML_MoveGetParam(HIT_MAX)`. Un ataque de un solo golpe devuelve 0 en ese punto. Si el usuario tiene Amor Filial y el ataque es de daño, el máximo pasa a 2. En el gancho de potencia, el segundo golpe se multiplica por 1/4. En las dos ediciones, el Placaje de Charizard da `hits twice` y `second hit ratio 4096->1024`.

Nota: los ganchos solo actúan al principio de un bloque, es decir, al volver de una llamada. Cada vez que se cambia su dirección hay que ejecutar `gen5 update`.

### Aguzar y Teracaparazón · capacidad 80

- `BattleAlwaysCrit` está en ov167 + 0x10ec2, en `ServerEvent_CheckCritical`, justo cuando vuelve `PML_MoveIsAlwaysCrit`. Fuerza el crítico del siguiente ataque de quien usó Aguzar, hasta el final del turno siguiente. Para probarlo, Magikarp conoce Aguzar y Placaje (los rivales de `lote-pasivas.py` admiten ahora un segundo movimiento). En Negro 2 dio `critical hit for mon 12`. En Blanco 2, Magikarp no llegó a usar Aguzar.
- Teracaparazón reduce a ×1/2 la eficacia de los golpes mientras el portador tiene los PS llenos: Placaje neutro, 4096 → 2048, en las dos ediciones.
- Evocarrecuerdos, Teracambio y Teraformación 0 quedan como no aplicables, porque el encargo excluye la teracristalización.

### Remoto · capacidad 81

`MoveFlagEntry` es un gancho del módulo principal en la entrada de `getMoveFlag` (0x0202143c o 0x02021410, según la edición). Cuando la pregunta es de contacto (bit 0) sobre el movimiento en curso y su usuario (`BattleMoveParamEntry`) tiene Remoto, la cambia por el bit 31, que nunca está activo. En Blanco 2, el Placaje de Charizard contra un Magikarp con Piel Tosca no le quita PS (19/19). Sin Remoto, Piel Tosca lo deja en 17/19.

### Hachazo Pétreo y Tajo Metralla · capacidad 82

En `move_side_effect`, el runtime pide un trabajo con `BattleHandler_PushWork` (ADD_SIDE_EFFECT), lo rellena y llama directamente a `BattleHandler_AddSideEffect` (ov167 + 0x13a50). Después lo saca con `PopWork` sobre `flow + 0x1d78`. Esta llamada directa funciona, a diferencia de `Execute` o `PopWork` con curación. En Blanco 2, Hachazo Pétreo muestra «¡El equipo enemigo está rodeado de piedras puntiagudas!». Tajo Metralla pone Púas. Las trazas salen en las dos ediciones.

### Regresión de la capacidad 82

`lote-pasivas.ps1` completo: 602 replays, todos en PASS.

### Red Viscosa · capacidad 83

Gen V no tiene esta condición de bando, así que el runtime guarda qué bandos están cubiertos. Cuando entra un Pokémon que toca el suelo, `BattleMonAppeared` le baja un nivel de Velocidad, sin texto, sobre el `BattleMon` del servidor (se busca por ID). La marca da traza en las dos ediciones. La bajada al entrar requiere un cambio de Pokémon y no se ha probado.

### Halloween y Condena Silvana · capacidad 84

Gen V no tiene tercer tipo, así que en un objetivo de un solo tipo el runtime pone Fantasma o Planta como segundo tipo. Con Magikarp, la traza sale en las dos ediciones.

Intento descartado: curar la quemadura con Aria Burbuja llamando directamente a `BattleHandler_CureCondition` (ov167 + 0x132e8). Negro 2 se detuvo con «unimplemented BIOS call 0x63». Se ha quitado. Como con la curación de PS, solo es seguro llamar directamente a funciones que no esperan al cliente, como `BattleHandler_AddSideEffect`.

Intento descartado: Geocontrol con los manejadores de Viento Cortante. Carga bien («ha provocado un remolino»), pero en el turno siguiente el usuario se hace daño a sí mismo (Charizard pasó de 19 a 10 PS) en lugar de subir sus estadísticas. Se ha revertido.

### Regresión de la capacidad 84

`lote-pasivas.ps1` completo: 610 replays, todos en PASS.

### Órdenes del servidor escritas por el runtime · capacidades 85 a 87

Las llamadas directas a `ServerControl_RecoverHPCore` (ov167 + 0xd5d8) tampoco vuelven desde `BattleTurnEnd`. Aplican 1 PS y el resto del final del turno deja de ejecutarse. Por eso el runtime hace él mismo lo que hacen esas funciones. Cambia el dato del BattleMon del servidor y escribe las órdenes en la cola (`BtlServerFlow` + 0xc), con el formato de `BtlServerCmdQueue_Put`: la orden y sus argumentos en big-endian. Las posiciones se leen de `BtlServerFlow` + 0x1ab8.

- **Campo de Hierba (85).** En `BattleTurnEnd`, cada combatiente en el suelo recupera 1/16 de sus PS con `SC_EFFECT_BY_POS` 0x263, `SC_OP_ADD_HP` y `SC_UPDATE_HP_GAUGE`. Caso `manto-frondoso-no-herbogenesis` con los toques `turnos`. En las dos ediciones, las trazas `grassy terrain heals mon 0` van turno a turno (17 → 18, 16 → 17 y 15 → 16 de 19) y el final del turno sigue ejecutándose. En Blanco 2 se ve el efecto de curación y la barra sube.
- **Salazón (86).** El daño se escribe en `ServerEvent_CheckWeatherDamage`, que se ejecuta para cada combatiente antes de `ServerControl_CheckFainted`, así que el KO lo gestiona el motor. Caso nuevo `mov-salazon`: Ferroseed usa Salazón contra Magikarp, que es de tipo Agua y pierde 1/4. Negro 2: 14 → 10 y 6 → 2 de 18. Blanco 2: 13 → 9 y 5 → 1 de 17. En Blanco 2, la barra baja y luego sale «¡El Magikarp salvaje se ha debilitado!» con la experiencia.
- **Aria Burbuja (87).** Solo cura una quemadura que el objetivo ya tenía al recibir el golpe. La cura se escribe al empezar las comprobaciones del turno, antes del daño de la quemadura, con `SC_OP_CURE_CONDITION`, `SC_SET_GAUGE_STATUS` y el texto 0x108. Caso `quema-aria`: Magikarp se quema con Cuerpo Llama y Ferroseed usa Aria Burbuja; sale la traza `move 705 cures the burn of mon 12` en las dos ediciones. Como la quemadura depende de Cuerpo Llama (30 %), no siempre ocurre. El texto no se ha capturado en pantalla.

### Atiborramiento, Plegaria Vital y Poder Fúngico · capacidad 88

- **Llamada descartada.** Llamar a `BattleHandler_ForceUseItem` (ov167 + 0x140bc) desde un gancho detiene el juego: «unimplemented BIOS call 0x1F» desde `BattleNoEffectCheck` y «undefined instruction» desde `BattleTurnEnd`. Por eso Hora del Té y Rumia siguen pendientes.
- **Atiborramiento.** Toma el manejador de Tambor (187), que empuja sus trabajos en su propio contexto, y el runtime los reescribe en `BattlePopWork`. El coste de PS pasa a ser `FORCE_USE_ITEM` con la baya propia, consumida con `SC_OP_CONSUME_ITEM`. La subida pasa a ser +2 de Defensa, y el texto de Tambor se apaga. Casos `mov-atiborramiento` (Charizard con 12 PS y Baya Aranja) y `mov-atiborramiento-sin`. Con baya, en las dos ediciones sale la traza `move 788 mon 0 eats item 155`, y luego falla porque ya no hay baya. En Negro 2 se ve «¡Ferroseed ha restaurado…!», la barra pasa de 12 a 19/19 y sale la animación de subida. Sin baya falla siempre.
- **Plegaria Vital.** Revive al primer debilitado del bando con la mitad de sus PS, escritos en el servidor y en la cola. Caso `mov-plegaria-vital` (con un compañero debilitado): traza `move 904 revives mon 1 with 9 HP` en las dos ediciones. Caso `-solo`: falla.
- **Poder Fúngico.** Gancho `BattleSpecialPriority` en `ServerEvent_CheckSpecialPriority`, tras leer el valor (r0 = prioridad especial, r4 = Pokémon). El primer intento puso el gancho a mitad de bloque (0x105dc) y no se disparaba; la dirección buena es 0x105da. Caso `micelio` (Salpicadura): traza `ability 298 move 150 special priority 1->0` en las dos ediciones. Caso `micelio-placaje`: sin cambio.

Regresión completa de la capacidad 88 en las dos ediciones: 624 PASS (la de la capacidad 87 dio 602 PASS).

### Cambio de Cancha · capacidad 89

Los efectos de bando están en `sSideEffects[2][14]` de ov169 (ranuras de 16 bytes: objeto de evento, condición, turnos y capas). Es la primera variable de su bss, en 0x0689e960 en las dos ediciones. El runtime intercambia las ranuras de los dos bandos y pone el otro bando en el objeto de evento (+0x3a). Caso `mov-cambio-cancha` contra `rival-reflejo`, en las dos ediciones. Primero, la traza `swaps side effect 0 layers 0<->1`: el Reflejo de Magikarp pasa al bando del jugador. Después, Magikarp vuelve a usar Reflejo y no falla, y el siguiente cambio da `1<->1`.

### Autotomía · capacidad 90

Toma el manejador de Relevo (226), que empuja tres trabajos: `ADD_POS_EFFECT` (30, efecto 4), `SET_CONTINUE_FLAG` (23) y `SWITCH` (41). En `BattlePopWork`, antes del efecto de posición, el runtime cobra la mitad de los PS y crea el sustituto como `ServerControl_Substitute`: `substituteHP` en BattleMon + 0x1f2, `SC_OP_CREATE_SUBSTITUTE`, `SC_SUBSTITUTE_CREATE` y el texto 0x311. También pone las características a 0 con `SC_OP_RESET_STAT_STAGES`.

Caso nuevo `mov-autotomia`: equipo con un segundo Pokémon sano y los toques `autotomia`, que eligen el relevo y pulsan «Cambiar». Sale la traza `pays 10 HP for a substitute of 4` en las dos ediciones. En Negro 2, la barra baja de 19 a 9 y sale «¡Ferroseed ha creado un sustituto!». Después aparece «¡Adelante, Ferroseed!», y el relevo sale con el muñeco del sustituto y sus PS llenos.

Nota sobre el enum de trabajos: desde `BTL_HANDLER_STAT_CHANGE`, el enum de `btl_handler.h` del decomp va una posición por detrás de los valores reales (STAT_CHANGE es 14, ADD_SIDE_EFFECT 25, ADD_POS_EFFECT 30, FORCE_USE_ITEM 34 y SWITCH 41).

### Hora del Té · capacidad 91

Usa el mismo método que Atiborramiento: toma el manejador de Tambor, y el runtime convierte su primer trabajo (`CHANGE_HP`) en la baya del usuario y el segundo (`STAT_CHANGE`) en la del rival. Si el rival no tiene baya, su trabajo pasa a ser un `MESSAGE` con el texto apagado, que no hace nada. Caso `mov-hora-te`: Charizard con 12 PS y Baya Aranja contra Magikarp sin baya. Sale la traza `mon 0 eats item 155` en las dos ediciones. En Blanco 2 se ve «¡Ferroseed ha restaurado…!» y la barra pasa de 12 a 19/19. Después falla, porque ya nadie tiene baya. La baya del rival queda sin prueba.

### Rumia · capacidad 92

Toma el manejador de Impulso (3), que al final de cada turno empuja un `STAT_CHANGE`. El runtime lo reescribe en `BattlePopWork`. El turno siguiente a comer una baya, el trabajo pasa a ser `FORCE_USE_ITEM` con la baya consumida, y conserva el aviso de la habilidad. El resto de turnos pasa a ser un `MESSAGE` sin texto ni aviso. Caso `rumia-aranja`: Charizard con 8 PS y Baya Aranja la come al entrar. Sale la traza `ability 291 mon 0 chews item 155` en las dos ediciones. En Negro 2, la barra pasa de 14 a 19 con «¡Ferroseed ha restaurado su salud con Baya Aranja!».

Impulso no actúa en el primer turno en el campo, así que una baya comida al entrar se rumia un turno más tarde de lo debido.

### Geocontrol · capacidad 93

El generador deja los datos de Showdown (estado, subidas propias) y añade el bit `MOVE_FLAG_CHARGE`. El runtime le da los manejadores de Viento Cortante para que `ServerControl_CheckChargeTurn` gaste el primer turno en cargar, y apaga el texto «ha levantado un remolino». Caso `mov-geocontrol`, con capturas cada 60 fotogramas en Negro 2. En el primer turno sale «¡Ferroseed ha usado Geocontrol!» con la animación y sin subidas. En el segundo, el jugador no elige: Magikarp usa Salpicadura, Ferroseed vuelve a usar Geocontrol y sale «¡El Ataque Especial de Ferroseed ha subido mucho!», seguido de la Defensa Especial. Ya no se daña a sí mismo como en el intento con la plantilla de Viento Cortante.

### Pico Cañón y Coraza Trampa · capacidad 94

Las dos se marcan en `BattleAbilityPriority`, cuando el motor ordena las acciones (sin las simulaciones de la IA), y se borran al final del turno.

- **Pico Cañón.** Un golpe de contacto contra el usuario calentado quema al atacante, con las órdenes de `ServerControl_AddCondition` escritas en la cola: `SC_OP_SET_CONDITION`, el icono, el efecto 0x258 y el texto 0xff. Caso `mov-pico-canon` contra el Placaje de Magikarp: traza `move 731 burns mon 12` en las dos ediciones. En Blanco 2 sale el icono de quemadura y luego «¡El Magikarp salvaje se resiente de la quemadura!».
- **Coraza Trampa.** Un ataque físico contra el usuario arma la trampa. Al actuar, falla si no se ha armado. Contra Placaje: traza `trap triggered by move 33` y el movimiento no falla. Contra Salpicadura falla siempre, en las dos ediciones.

### Mutapetito · capacidad 95

El runtime alterna el modo en `BattleTurnEnd` (después del primer turno en el campo) y lo borra al entrar. `BattleMoveParamType` da a Rueda Aural (824) el tipo Eléctrico en modo Saciado y Siniestro en modo Voraz. Caso `mutapetito` contra Salpicadura. En Negro 2 salen la traza `ability 258 mon 0 hangry true` y la siguiente Rueda Aural con `move 824 type 12->16`. En Blanco 2, la primera Rueda Aural es Eléctrica («¡Es muy eficaz!») y debilita a Magikarp antes del final del turno.

### Cambio Heroico · capacidad 96

`BattleMonAppeared` puede ejecutarse más de una vez en una misma entrada. Por eso un Palafin cuenta como retirado cuando aparece otro Pokémon de su bando, no cuando él vuelve a aparecer. El primer intento lo contaba al aparecer y se transformaba nada más empezar.

Caso nuevo `cambio-heroico`: dos Palafin (índice 1070) con Cambio Heroico y Autotomía, y los toques `heroico`. El primero se releva con el segundo, y el segundo con el primero. Al volver el primero, sale la traza `ability 278 mon 0 hero attack 25` en Negro 2 y `22` en Blanco 2. El segundo Palafin, que solo ha entrado una vez, no se transforma.

Regresión completa de la capacidad 96 en las dos ediciones: 642 PASS.

### Hospitalidad · capacidad 97

Al entrar, `BattleMonAppeared` cura un cuarto a cada aliado en el campo con las órdenes de PS escritas en la cola. En individual no hay aliados. El caso `hospitalidad` comprueba que el portador entra sin efecto ni errores en las dos ediciones. Los combates dobles no se han probado.

### Agrupamiento, Hélice Caudal, Acérrimo, Recogebolas y Comandar · capacidades 98 a 101

- **Agrupamiento (98).** Caso `agrupamiento`: Zygarde (índice 824) con 8 PS. Al final del primer turno sale la traza `complete 8/19->27/38` en las dos ediciones. La barra conserva el máximo que leyó al salir el Pokémon (`BtlvGaugeMon`: tipo, bando, PS, PS máximos y nivel en + 0x2c). El runtime la localiza por esos valores (`gauges updated 1`) y le pone el nuevo máximo. En Negro 2 se lee 27/38. El primer intento, que solo cambiaba el BattleMon, mostraba 27/19.
- **Hélice Caudal y Acérrimo (99).** Gancho `BattleBaitTarget` (ov167 + 0x15532): r0 es el nuevo objetivo, r4 el original y r7 el atacante. En individual no hay redirección, así que no se pueden probar.
- **Recogebolas (100).** Gancho `BattleBallCapture` (ov167 + 0x15d84) tras `CheckBallCapture`. La variable `GEN5_QA_BALL_MISS`, que solo usa la QA, fuerza el fallo. Caso `recogebolas` con los toques `captura`: sale «¡Oh, no! ¡El Pokémon se ha escapado!», el combate sigue y aparece la traza `ability 237 mon 0 fetches ball 4` en las dos ediciones.
- **Comandar (101).** El caso `comandar` (Tatsugiri en individual, sin Dondozo) solo comprueba que sale sin efecto ni errores.

Con esto ya no quedan habilidades pendientes. Mandato sigue pendiente entre los movimientos: el motor no tiene cómo hacer que otro Pokémon repita su movimiento, y llamar a la ejecución desde un gancho se cuelga.

Regresión completa de la capacidad 101 en las dos ediciones: 650 PASS.

### Sprites de las formas de combate · capacidad 102

`tools/pokemon-sprites-expansion.ps1 -Ids 10256,10187` descarga y convierte Palafin Heroico y Morpeko Voraz desde la fuente fijada, con sus cuatro variantes. Zygarde Completo (10120) ya estaba. El generador añade las tres como formas de su especie, igual que las megas y sin tratarlas como megas. El runtime las pone con `megas::battle_form` (`ChangeForm` y `SC_CHANGE_FORM`).

- **Agrupamiento.** En Negro 2 sale el sprite de Zygarde Completo, con 27/38 PS.
- **Mutapetito.** Caso nuevo `mutapetito-morpeko` (índice 983): las trazas `battle form mon 0 -> 1` y `-> 0` se alternan en las dos ediciones. En Negro 2, el sprite de espaldas cambia de amarillo (Saciado) a morado (Voraz) y vuelve.
- **Cambio Heroico.** Sale la traza `battle form mon 0 -> 1 changed true`, y el Ataque pasa a ser el de la forma Heroica (18). En la prueba, el Palafin que vuelve lo hace tras el muñeco del sustituto de Autotomía, así que su sprite no se ve.

Regresión completa de la capacidad 102 en las dos ediciones: 652 PASS.

### Línea del suelo de los sprites de frente

El generador copiaba del donante (Metapod) el origen de la hoja, que hace de línea del suelo en la vista de frente. En los sprites altos de la expansión, como Zygarde, la silueta bajaba de esa línea, y en las animaciones de movimiento la parte de abajo quedaba bajo la plataforma. Ahora, en el sprite de frente, la línea del suelo es el pixel más bajo de la silueta cuando este queda por debajo del origen del donante. Los sprites de espalda no cambian. En Negro 2, con capturas cada 30 fotogramas, la Salpicadura de Zygarde lo muestra entero sobre la plataforma.

### Importación gráfica aislada · 29/11/2026

- **Datos.** En ambos parches el comando rechaza la pareja nacional 827 y nombre Charizard. El caso válido con la pareja 827 y Nickit cambia ocho de los 24 640 miembros del archivo Pokegra. Las ocho diferencias caen dentro del mismo bloque de 20 miembros.
- **Ejecución.** `20261129-210928-{w2,b2}-pak-sintetico` llega al fotograma 14 300 con Gen5 `faa0d7d`. El recurso es una figura sintética de QA empaquetada con los formatos existentes.
- **Visual.** Las dos capturas del fotograma 14 000 muestran la figura amarilla y magenta en la posición trasera del Pokémon del jugador. La pantalla de acción del combate sigue operativa. Esto valida la aplicación de un paquete Pokegra estándar. Quedan pendientes los replays de B2ST, vista frontal, paletas variocolor, cambios de forma, audio y combates múltiples.
- **Datos B2ST.** Se validaron 1 366 cabeceras, tamaños de plano y secuencias comprimidas. La descompresión independiente del motor produjo 27 812 fotogramas. Se cotejaron la suma de las duraciones y el índice máximo de cada secuencia del inventario por especie y forma. Nickit da 72 unidades de frente y 60 de espalda. El cruce devuelve formas diferentes para Zygarde Completo y Mega-Zygarde.
- **Extracción.** `narc-slice` reempaquetó los 20 miembros del caso sintético con la misma huella que el paquete preparado para QA. Se extrajo el bloque de Greninja de Boundless para análisis local y se comprobó que la ruta estándar de importación lo rechaza. También se rechazó una extracción que sobrepasaba los límites del NARC.
- **Evidencia.** Los parches, estados y capturas están en `build-pokemon/qa-boundless`. La ROM original y los guardados de juego del usuario quedan fuera de los replays.

### Reproducción de sprites de Boundless en combate · Gen5 103

- **Datos.** En las dos bases actuales se verificaron 752 secuencias, sus fotogramas, dimensiones y tiempos, además de las paletas normal y variocolor. 728 pistas proceden de B2ST v5 y 24 de v6. Una descompresión independiente de las 24 pistas v6, con el diccionario inicial, produjo los mismos planos que los parches finales.
- **Corrección visual.** El primer replay de Tyrantrum detectó que encadenar el fotograma anterior como diccionario en B2ST v6 deformaba la imagen. La rutina de Boundless usa el plano inicial fijo y puede seleccionar cualquier fotograma directamente. Con la corrección, Tyrantrum se ve entero desde atrás en las dos ediciones.
- **Nickit.** Los recorridos de Negro 2 `20261129-214644-b2-nickit-boundless` y Blanco 2 `20261129-215213-w2-nickit-boundless103` muestran ambas vistas animadas durante el mismo combate. Se revisaron fotogramas 41 200 y cercanos. La cabeza y las orejas son visibles en ambas vistas. Los logs registran las secuencias de 11 y 6 fotogramas.
- **Tyrantrum y Koraidon.** `20261129-215750-{b2,w2}-tyrantrum-koraidon-b2st-corregido` muestra ambos en el port nativo. En el plano general del fotograma 40 600 se ven completos en sus plataformas. Al acercarse la cámara se recorta parte del sprite grande en el límite de pantalla. El test alcanza el fotograma 41 800 y verifica la reproducción posterior a la entrada.
- **Randomlocke.** Generar dos veces la semilla `boundless-103` con el preset Clásico produce la misma salida en cada edición. Frente a la base estática, el manifiesto conserva las mismas reglas, catálogo y auxiliares. Los archivos con diferencias son Pokegra y los gráficos del selector de iniciales.
- **Automatización.** CTest, 5 de 5 suites. Cargo, 218 pruebas aprobadas y 6 omitidas por dependencias de ROM o entorno gráfico. Las pruebas de clip verifican temporización, escritura por filas, índices inválidos y final de flujo.
- **Pendiente de QA de combate.** Variocolor, diferencias de género, cambios de forma, combates múltiples y medida comparable de rendimiento.

### Importación por identidad de las megaformas

- **Datos.** Se cotejaron 950 pistas y 950 paletas en cada edición. Se verificaron por SHA-256 los planos descomprimidos y las paletas RGB555 y se compararon los pasos y las duraciones. De los archivos NitroFS del parche base, las diferencias corresponden a Pokegra. Sus miembros ajenos a los 475 bloques importados conservan el mismo contenido.
- **Mega permanente.** Los replays `20261129-221247-{b2,w2}-formas-captura` muestran a Mega-Charizard X salvaje con su animación frontal. La traza muestra varios índices de fotograma en el miembro 22668. El recorrido de esta ronda cubre el sprite salvaje. Para captura y persistencia de la forma, consultar la prueba histórica de guardados de las megas permanentes.
- **Mega temporal.** `20261129-221247-{b2,w2}-formas-boton` muestra el sprite normal antes de activar MEGA y a Mega-Charizard X de espalda en el fotograma 12 500. La traza del motor registra el cambio a la forma 1 y la reproducción del miembro 22677. La verificación específica de la restauración visual y de variocolor queda pendiente.
- **Triples.** `20261129-221948-{b2,w2}-seis-triple-formas` reproduce hasta cinco texturas animadas en un fotograma. Los replays alcanzan 52 000 fotogramas. Este escenario usa una mega permanente y el botón de MEGA tiene una temporización diferente con la alineación nueva del rival.

### Gritos de Boundless · Gen5 104

- **Datos.** Se compararon frecuencia, divisor y PCM8 de las 377 referencias de cada paquete con las ondas 2290–2666 del SDAT local. Hay 377 claves de especie y forma y 376 ondas distintas. Los dos bancos G5CR pesan 8 072 600 bytes y tienen SHA-256 `41ac6ba021d61494d17554a66d2f08333a1b755aeb921baf4994af76855d1484`.
- **Audio del juego.** Los replays `20261129-223235-{b2,w2}-gritos-moderno` cargan los gritos de Koraidon y Tyrantrum. `20261129-223432-{b2,w2}-gritos-mega-valido` carga el de Mega-Charizard X. Los seis casos se registraron como WAV de la mezcla del port. El pico de correlación con la muestra se alinea en el mismo punto relativo en los seis casos, con hasta dos muestras de diferencia. Mega-Charizard X obtuvo 0,787 en Negro 2 y 0,769 en Blanco 2. Con la música en primer plano, Koraidon obtuvo 0,174 en ambas ediciones y Tyrantrum 0,427 y 0,476. La cobertura jugable se limita a esos tres gritos por edición.
- **Randomlocke.** Dos generaciones de `boundless-104` en Clásico coinciden byte a byte dentro de cada edición. El banco de gritos de las cuatro salidas conserva la huella de la expansión base.
- **Automatización.** CTest, 5 de 5 suites. Cargo, 219 aprobadas y 6 omitidas por dependencias de ROM o entorno gráfico. El caso del banco prueba resolución de forma, retorno a la especie, conservación de datos y rechazo de un archivo truncado.

### Seis gráficos simultáneos · Gen5 104

- **Datos y ejecución.** En `20261129-223759-{b2,w2}-seis-texturas-104` ambos ports alcanzan 52 000 fotogramas. En 868 fotogramas de Negro 2 y 1 003 de Blanco 2 la traza registra actualizaciones de los seis slots de textura a la vez, con seis miembros distintos y al menos seis índices por miembro.
- **Visual.** Se revisaron las capturas 40 600 y 41 200 de ambas ediciones. La entrada y la selección de acción muestran los sprites animados importados. La vista de cámara deja parcialmente ocultos algunos Pokémon del lado del jugador durante el menú. El fixture usa Nickit, Rowlet y Sprigatito como rivales y Mega-Charizard Y, Tyrantrum y Mega-Charizard X del lado del jugador.

### Dependencias de movimientos de Boundless

- **Datos.** El inventario de 275 filas se generó con el lector del VM de `pokebw2` y los NARC del archivo local v1.0.4, cotejados por SHA-256. Los 24 scripts originales pasan la lectura de referencias alcanzables. Los envoltorios 707 y 783 enlazan miembros B2MA existentes. La relación inversa identifica el caso ambiguo del miembro 706. Los scripts extendidos siguen pendientes de prueba en el motor.

### Compatibilidad del launcher con los recursos audiovisuales

- **Datos reales.** El generador prepara cuatro casos sin variar la semilla `boundless-104`. Blanco 2 y Negro 2 declaran capacidad 103 con la base animada y 104 con el banco G5CR. Cada manifiesto contiene la huella SHA-256 de la paleta de su base.
- **Automatización del adaptador.** El runtime simulado de capacidad 6 rechaza el manifiesto que pide 104, sin crear un guardado. El adaptador rechaza el perfil con paletas ausentes y abre el que tiene la huella esperada. El caso de manifiestos previos conserva su comportamiento. CTest, 5 de 5 suites.

### Rendimiento de seis sprites en triples

El perfil usa el mismo replay de seis Pokémon por edición con las bases de control y animada de `seis2`. `GEN5_PROFILE_FROM=40400` evita que el renderizado de cada fotograma ralentice el arranque. Ambas variantes alcanzan 41 740 fotogramas. La columna «p95» se calcula sobre los 1 061 fotogramas del intervalo 40 680–41 740. La CPU acumulada y la RAM pico corresponden al proceso de juego durante el recorrido completo. Los dos puertos se midieron en paralelo y se hizo una pasada por variante.

| Edición | p95 de fotograma de control → animado | Fotogramas >16,7 ms de control → animado | RAM pico de control → animado | CPU acumulada de control → animado |
| --- | ---: | ---: | ---: | ---: |
| Negro 2 | 8,86 → 9,31 ms | 0 → 2 | 88,7 → 127,3 MiB | 122,7 → 140,1 s |
| Blanco 2 | 8,88 → 9,18 ms | 0 → 3 | 98,7 → 127,5 MiB | 123,0 → 138,6 s |

El parche de combate pasa de 27 921 548 a 48 276 584 bytes por edición. Se conservan los CSV, informes y `perfil.json` bajo `build-pokemon/qa-boundless/medicion-proceso-*`. Estas cifras corresponden al renderer de QA y al proceso anfitrión. Quedan pendientes los FPS de una ventana real y la medida aislada de carga de sprites.

### Regresión tras el relevo de Codex · 30/11/2026 (Claude)

Runtime `79ac93d` (formas de combate por fila personal, PS reales de Agrupamiento, barra por combatiente, retirada real de Palafin y Mutapetito solo con Morpeko). Lote completo de habilidades y movimientos en las dos ediciones: **652 PASS**, sin fallos. Las bases de QA incluyen las 130 formas nuevas.

### Comandar en dobles y aura de la megaevolución · 01/12/2026 (Claude)

Runtime `35ec051`. Fixture `modern-abilities-qa/comandar.py`: el primer rival de `multi-mega-qa/<ed>-doble` pasa a combate doble con dos Magikarp (Salpicadura). El equipo es Tatsugiri (1084) con Comandar y Dondozo (1083). El caso de control, `comandar-no`, quita Comandar a Tatsugiri. Se lanza con `una-doble.ps1 <ed> <estado> <nombre>` (replay `guardar` de los dobles, 66 000 fotogramas).

| Caso | Blanco 2 | Negro 2 |
| --- | --- | --- |
| Comandar | `20261201-084413-w2-abl-comandar-doble2` | `20261201-084413-b2-abl-comandar-doble2` |
| Control sin Comandar | `20261201-083822-w2-abl-comandar-no-doble` | `20261201-083822-b2-abl-comandar-no-doble` |
| Aura MEGA | `20261201-084825-w2-mega-aura` | `20261201-084825-b2-mega-aura` |

- **Comandar.** PASS de ejecución y visual. La traza `ability 279 mon 0 commands Dondozo 1` sale en las dos ediciones. Desde el segundo turno, Tatsugiri ya no se ve en el campo (fotograma 52 000) y Dondozo sí. El combate termina y la partida sigue sin errores. En el control no hay traza y Tatsugiri sigue a la vista.
- **Primer intento.** Sin la búsqueda en el orden de acciones, no pasaba nada: al empezar el combate, `BattleMonAppeared` aún no conoce el flujo.
- **Comandar, PASS parcial.** Tatsugiri entra en Dondozo al empezar el primer turno, no en cuanto aparece. Sin probar: que un ataque falle contra Tatsugiri, que el menú le impida cambiar, y la salida al retirarse Dondozo.
- **Aura MEGA.** PASS visual. Tras tocar MEGA, el aura de subida de características (efecto 0x261) rodea a Charizard en el fotograma 12 400, y luego aparece Mega-Charizard X (12 700). En las dos ediciones.

Regresión completa con el runtime `35ec051` en las dos ediciones: **652 PASS**, sin fallos.

### Iconos de Boundless, Cramorant y Basculin raya blanca · 01/12/2026 (Claude)

Launcher `92c3a6f`.

- **Datos.** `boundless-sprite-overlay ... --paletas` sobre la base de `manifiesto-qa` (Negro 2) da 588 iconos de equipo con su paleta. El reparto de las 376 especies (175 de la paleta 0, 95 de la 1 y 106 de la 2) es idéntico al de la tabla del ARM9 de Boundless. `pokemon-preparar-expansion.ps1 -BoundlessRom -OutDir` en Blanco 2 deja `expansion.g5rp.paletas` y `expansion-base.g5rp.paletas`.
- **Iconos en pantalla.** PASS visual en `runs/20261201-104618-b2-iconos-boundless` y `20261201-105044-w2-iconos-boundless`, en el selector de Pokémon del combate. El equipo es Chespin, Fennekin, Froakie, Sylveon, Mimikyu y Gholdengo (`modern-abilities-qa/iconos.py`).
- **Formas.** PASS visual en `qa-boundless/runs/20261201-122019-b2-formas-cramorant2` y `20261201-122103-w2-formas-cramorant2`: Basculin raya blanca salvaje de frente y Cramorant Tragatodo del jugador de espaldas. Engulletodo se identificó solo por datos.
- **Intento previo.** Con Cramorant como salvaje (`formas-cramorant`) no hubo encuentro en el replay. Las dos ediciones llegaron al final sin errores.

### Comandar contra ataques · 01/12/2026 (Claude)

Runtime `51468b7`: la traza `defender hit` ahora incluye la ID del combatiente golpeado. Estado `comandar-salpicadura`: Tatsugiri (ID 0) y Dondozo (ID 1) solo tienen Salpicadura. Rival `rival-doble-placaje`: dos Magikarp (ID 12 y 13) con Placaje. `QA_RIVAL=rival-doble-placaje una-doble.ps1 <ed> comandar-salpicadura <nombre>`, 66 000 fotogramas.

| Edición | Ejecución | Golpes a Dondozo (1) | Golpes entre Magikarp (12, 13) | Golpes a Tatsugiri (0) |
| --- | --- | ---: | ---: | ---: |
| Negro 2 | `20261201-175135-b2-abl-comandar-placaje2` | 3 | 8 | 0 |
| Blanco 2 | `20261201-175135-w2-abl-comandar-placaje2` | 5 | 4 | 0 |

- **PASS semántico parcial.** Hay `ability 279 mon 0 commands Dondozo 1` en las dos ediciones, y después ningún golpe a Tatsugiri. La IA reparte los Placajes entre todos los objetivos adyacentes, también su aliado. La traza no registra los ataques esquivados, así que no cuenta cuántos apuntaron a Tatsugiri.
- **Sin probar.** El bloqueo del cambio desde el menú y la salida de Tatsugiri cuando Dondozo se retira.

- **Salida al caer Dondozo.** PASS de ejecución y visual en `20261201-175355-{b2,w2}-abl-comandar-salida` (estado `comandar-dondozo-1ps`, Dondozo con 1 PS). Placaje debilita a Dondozo y aparece la traza `ability 279 mon 0 leaves Dondozo`. En el fotograma 54 000, Tatsugiri vuelve a verse en el campo y el combate sigue.
- **Evasión vista en pantalla.** En `20261201-175135-b2-abl-comandar-placaje2`, fotograma 54 000: «¡Charizard ha evitado el ataque!». Charizard es el mote de la copia de Tatsugiri.
- **Bloqueo del cambio.** Sin verificar. Usa el mismo camino del cliente que Caída Libre (`CONDITION_SKY_DROP` en `ROOT_SEQ_SELECT`). Los toques de `comandar-cambio.touches` no coincidieron con el menú de Tatsugiri.
### Silvally, Discos y Sistema Alfa · 01/12/2026 (Claude)

Decisión del usuario: añadir los 17 Discos originales reutilizando más números de objeto (opción 1). Cómo se obtienen y su precio siguen pendientes.

- **Generador** (launcher `5fe4871`):
  - Las 17 formas se sintetizan con los datos de Silvally y el tipo de cada Disco, en el orden de PokeAPI (Lucha = forma 1 … Hada = forma 17), porque `pokemon.csv` no tiene sus filas.
  - Los Discos son del tipo 0x52 de G5IT (especie 879 y forma). Toman los 12 números libres que dejan las megapiedras y cinco nuevos: 612–615, objetos del Lanzador, y 622, sin nombre. Usan el icono de la Tabla de su tipo.
  - El Disco Fuego es el objeto 607.
  - La base da «135 añadidos»: 26 objetos previos, 92 megapiedras y 17 Discos.
- **Boundless.** El manifiesto pasa a 605 filas con los 17 bloques de Silvally («resuelto por tipo de disco»). Con la tarjeta o el script se importan 229 formas y 605 iconos.
- **Runtime** (`884bb59`):
  - Sistema Alfa (225): un Silvally con un Disco toma su forma con `megas::battle_form` y su tipo, en el orden de acciones.
  - Multiataque (759) toma el tipo del Disco.
- **Ejecución, semántica y visual.** PASS en `runs/20261201-181240-b2-silvally-disco-fuego` y `20261201-181424-w2-silvally-disco-fuego`.
  - Trazas: `battle form mon 0 -> 9`, `ability 225 mon 0 form 9 changed true types 9 9` y `move 759 type 0->9`.
  - Silvally de espaldas con la cola y la cresta rojas de la forma Fuego.
  - En el control `silvally-sin-disco` no hay cambio de forma y la cola sigue azul.
- **Pendiente.** Cómo se obtienen los Discos y su precio (10 000 provisional, sin tienda). La forma solo cambia en combate, como las demás formas de combate del port.
- **CTest.** 5 de 5.

Regresión completa con el runtime `884bb59` en las dos ediciones: **652 PASS**, sin fallos.

### Tiendas, Magearna Color Vetusto y pruebas repetidas · 01/12/2026 (Claude)

Runtime `82de4dc`, launcher `df073b5`.

- **Megapiedras y Discos (decisión del usuario).** Cuestan 5 000 ₽. Se venden en la tienda 22 (inciensos), la 20 (objetos de combate) y la 21 (hierbas), en ese orden y hasta llenar cada lista. PASS de datos en el parche de Negro 2: las listas quedan con 45, 45 y 43 objetos, y los últimos de cada una cuestan 5 000. No se ha recorrido ninguna tienda en pantalla.
- **Magearna Color Vetusto.** Es una forma añadida (forma 3), con el sprite 10147 de la fuente fijada. Con la Magearnita pasa a Mega Color Vetusto (forma 2). PASS visual en Negro 2 (`20261201-195727-b2-magearna-original-mega2`) y en las dos ediciones de la tanda final.
- **Pruebas repetidas tras todos los cambios.** Las expansiones finales se generaron con `pokemon-preparar-expansion.ps1 -BoundlessRom` en `qa-boundless/final-qa`: 229 formas, 605 iconos y 377 gritos por edición.
  - Regresión completa: **652 PASS**, sin fallos.
  - `modern-abilities-qa/casos-sesion.ps1`, en las dos ediciones: Silvally con y sin Disco, Mega-Magearna Color Vetusto, megaevolución, iconos de equipo y Comandar (activación, control, ataques y salida). Todos PASS, con las mismas trazas que en las pruebas individuales.
  - Formas (`formas-manifiesto.ps1 -Name formas-final`): PASS en las dos ediciones.
  - Capturas revisadas: Mega-Magearna Color Vetusto, Mega-Charizard X, el equipo con los iconos de Boundless, y Basculin raya blanca contra Cramorant Tragatodo.
  - En la tanda final no se captó el fotograma del aura MEGA; la megaevolución sí se ve en el fotograma 12 600.

### Prueba manual del launcher · 01/12/2026 (usuario)

Con el launcher de desarrollo (`Probar launcher Pokemon.cmd`), el usuario aplicó la tarjeta de Boundless en su instalación y creó una Randomlocke con expansión. Su resultado: «funciona bien». En la misma prueba se corrigieron dos fallos del launcher (`e1e330e`): «Jugar» de Biblioteca abría siempre la partida «principal», y la casilla de expansión no tenía efecto en una partida normal.

### Auditoría de iconos de objetos · Gen5 105

- **Código del relevo.** Blanco 2 y Negro 2 se compararon desde la base final de Claude (`80dbf4c` en launcher y `82de4dc` en runtime). En ambas bases, y en los parches de la misma semilla Clásico, el único archivo NitroFS que difiere es `a/0/2/5`. Todos los miembros preexistentes y G5IT coinciden byte a byte.
- **Datos y atlas.** El auditor verificó los 135 objetos activos de cada edición. Para los 133 con recurso, recalculó el miembro desde la tabla del ARM9 de Boundless, contrastó el nombre y leyó el gráfico y la paleta originales. Decodificó píxeles, transparencia y caja de cada icono anterior y nuevo. El atlas muestra ambas versiones a 2× con nombre, ID y referencia. Gema Hada y Baya Hibis conservan donantes.
- **Bolsa real.** `20261201-224924-{b2,w2}-iconos-105-bolsa-real`. Se ven Falinksita, Feraligatrita, Charizardita X y Charizardita Y con su diseño y descripción. El intento anterior sin la secuencia de toques se quedó en el menú, aunque llegó al último fotograma.
- **Selección y equipamiento reales.** `20261201-225302-{b2,w2}-iconos-105-entregar`. El Disco Fuego se ve en la bolsa. Se ejecuta «Dar» y el diálogo confirma que el objeto 607 reemplaza a Charizardita X en el Pokémon del fixture. El estado se ensayó en copias con ambos checksums válidos. Quedan por comprobar el guardado posterior al intercambio y la presentación en tiendas.

### Migración Gen5 105 y renderizado de tienda

Evidencia local en `build-pokemon/qa-boundless/cierre-105`. Las ejecuciones usan Gen5 `8310249`; la verificación estructural reutiliza el atlas de 135 entradas.

- **Instalación real por la biblioteca del launcher.** `boundless-install` activó el mismo conjunto gráfico y los tres auxiliares de la auditoría en copias de las cachés 104 de Negro 2 y Blanco 2. Coinciden las cuatro huellas por edición y las huellas de los archivos anteriores. Se comprobaron repetición, rechazo de una huella falsa del manifiesto, referencia bloqueada y reparación de un auxiliar alterado. La prueba de selección de CTest es sintética e incluye referencia incompleta e inválida. El selector de archivos de la interfaz queda pendiente.
- **Determinismo y equivalencia.** Para `migracion-105-a` y `migracion-105-b`, antes y después de migrar, el generador repitió el mismo resultado por paquete en ambas ediciones. La comparación completa de los miembros NitroFS del parche de cada semilla detectó una sola diferencia, el banco gráfico `a/0/2/5`. Los perfiles existentes conservan su propio parche.
- **Equipamiento, guardado y recarga reales.** `20261201-231726-{b2,w2}-guardar-disco` y `20261201-231934-{b2,w2}-recarga-disco`. El Disco Fuego sustituyó a Charizardita X. El objeto 607 quedó en las dos copias del bloque y ambos checksums son válidos. Tras reiniciar y seleccionar Continuar con el control normal, la partida abrió en la ruta y la huella de `save.bin` se conservó.
- **Tiendas, datos y visual.** Los NARC preparados de ambas ediciones contienen las 92 megapiedras y 17 discos una vez cada uno en las listas 22, 20 y 21, a 5 000 ₽. `20261201-232320-{b2,w2}-tienda-objetos` abre el menú real de compra de un Centro Pokémon con un surtido de prueba. En las capturas se leen Charizardita X y Disco Fuego con sus respectivos iconos. Falta recorrer los vendedores de producción y comprobar el icono de cada entrada en ellos.
- **Incidencia independiente registrada en Gen5 105.** Negro 2 con el guardado histórico del Centro y `GEN5_AUTO_CONTINUE=1` fallaba en el fotograma 72, incluso con ROM base y sin auxiliares (`20261201-232231-b2-auto-continuar-control`). El arranque directo quedó corregido y se volvió a probar en ambos ports. [Regresión](#arranque-directo-de-blanco-2-y-negro-2)

### Arranque directo de Blanco 2 y Negro 2

Runtime `10fe84d`, Gen5 105. El menú usa `StartMenu_WipeOut` en ov162 + `0x3128` en Negro 2 español y + `0x3160` en Blanco 2 español. La búsqueda valida los argumentos del salto nativo, el destino Thumb y el prólogo del destino. La llamada conserva el contexto de registros del menú.

- **ROM base.** El replay `20261202-111317-{b2,w2}-auto-continuar-resuelto` carga copias del guardado histórico del Centro Pokémon sin entradas y muestra al jugador junto al PC en ambas ediciones. El Negro 2 anterior se detenía en el fotograma 72.
- **Expansión.** `20261202-111357-b2-auto-continuar-expansion` y `20261202-111402-w2-auto-continuar-expansion` cargan directamente las copias del guardado con Disco Fuego y muestran al jugador en la ruta correspondiente. Se conservó la huella de los guardados.
- **Automáticas.** Rust 220 aprobadas, seis omitidas por requisitos de ROM inglesa o GPU. Los cuatro replays anteriores son pruebas en el juego real headless con las ROM españolas y revisión de capturas.

### Amor Filial y Reversión en Gen5 105

- **Amor Filial, positivo.** Los dos replays `*-cierre-2-placaje` muestran que los primeros dos impactos llegan al rival y que el segundo cambia el multiplicador de daño de 4096 a 1024. El gancho usa el contador nativo de impactos y la identidad del movimiento. El caso de Placaje con habilidad 66 conserva la ruta de un solo impacto por ataque.
- **Amor Filial, controles.** Cuchilla Solar completa su carga y causa daño una sola vez. Doble Patada usa sus impactos nativos y conserva el cálculo sin modificador de Amor Filial en ambas ediciones. Quedan pendientes los efectos secundarios de cada impacto, la supresión y la interacción con megaformas.
- **Amor Filial, doble.** `20261202-112803-{b2,w2}-cierre-2-rapidez` registra impactos de Rapidez sobre los dos Magikarp (combatientes 12 y 13) sin activación adicional. El otro Zygarde conoce Salpicadura. En este mismo fixture sus 8/19 PS iniciales permiten detectar que Hospitalidad no se activa con los dos envíos de inicio.
- **Reversión, positivo y negativo.** `*-cierre-2-reversion-rizo` muestra el cambio efectivo del nivel de Defensa de 7 a 5 (de +1 a −1), con las demás etapas en 6. `*-cierre-2-reversion-neutra` rechaza el movimiento y conserva las etapas. Los replays `20261202-112436-*-cierre-2-reversion-sustituto` muestran el muñeco de Sustituto de Magikarp con Espada Indómita y carecen de inversiones sobre él. Se usa `SC_OP_SET_STAT_STAGES` para comunicar la inversión a los clientes.
- **Reproducción.** Datos y replays en `build-pokemon/qa-boundless/cierre-105`. Los controles usan guardados aislados con la habilidad y movimientos indicados. Se corrigió además el uso de rutas relativas del replay tras cambiar de directorio con PowerShell. El caso `b2-qa-ruta-relativa` reproduce la configuración que antes fallaba antes de arrancar la ROM.
- **Semillas.** `auditoria-iconos-105` generada dos veces en cada edición. El SHA-256 coincide entre las dos ejecuciones de la misma edición. Los manifiestos de control declaran 104 y los nuevos 105. El parche resultante conserva exactamente las asignaciones del control.
- **Automatización.** CTest 5 de 5. Rust 220 aprobadas y 6 omitidas por requisitos de entorno. La prueba G5IO cubre lectura normal, archivo anterior y rechazo de truncamientos, IDs repetidos y referencias con firma incorrecta.

- **Medicina y consumibles en bolsa.** `20261201-225933-{b2,w2}-iconos-105-menta-parche` muestra Menta Firme y Parche Habilidad en cada edición. Se revisó la silueta de la menta al cargar la misma paleta que Boundless, incluidos los píxeles que llegan al borde izquierdo del recurso.
- **Integridad negativa.** Se cambió la huella de la paleta de Gengarita en una copia del manifiesto. El CLI devolvió un error y dejó la salida sin crear.

### Agrupamiento y barras de PS iguales en dobles

Runtime `8310249`. El fixture `iconos-objetos-qa/preparar-agrupamiento-doble.py` toma la ficha de Zygarde de la prueba individual anterior y la duplica en un guardado aislado anterior al primer rival. Ambos Zygarde empiezan a 8/19, conocen Salpicadura y solo el de la segunda plaza tiene Agrupamiento. El rival usa dos Magikarp con Salpicadura. Se reutilizan las entradas de `multi-mega-qa/<ed>-doble/guardar.inputs` y sus toques. Las capturas conservan el apodo del fixture de guardado.

En `20261201-230157-{b2,w2}-agrupamiento-recalc`, la traza indica `mon 1 updates gauge view 4` y `form 1 complete 8/19->20/31 gauge true`. Las dos barras empiezan en 8/19 en el fotograma 48 800. Se comprobó que la primera conserva 8/19 y la segunda queda en 20/31 en el fotograma 52 400 de Negro 2 y 52 800 de Blanco 2. El primer intento con una ficha de prueba de otro nivel cambió la forma pero no aumentó el máximo, por lo que se rehízo el fixture con la ficha ya comprobada en individual.

Se verificó la misma firma Thumb de `BattlePosToViewPos` en ambas ROM españolas. El runtime usa la función nativa para seleccionar la entrada de la vista. Falta repetir con Zygarde 10 % y en los otros formatos de combate.

### Agrupamiento en triples y rotatorios

Gen5 105, runtime `8310249`, con las dos ROM españolas. `cierre-105/preparar-agrupamiento-multiple.py` prepara el guardado desechable y el primer rival con tres Magikarp y Salpicadura. Los Zygarde 50 % conservan «Ferroseed» como apodo del fixture. Todos los aliados de cada escenario empiezan con los mismos PS. Se pasa `GEN5_ABILITY_MAP`, `GEN5_SPECIES_LIMIT=1131` y `GEN5_BATTLE_ABILITY_DEBUG=1`. Reproducir con el `replay.inputs` de cada ejecución y los toques `multi-mega-qa/<edición>-<formato>/guardar.touches`.

| Formato | Datos del fixture | Resultado semántico en cada edición |
| --- | --- | --- |
| Triple | Tres Zygarde a nivel 5 y 8/19 PS. Solo el de la segunda plaza tiene Agrupamiento. | Una activación, `mon 1`, barra de vista 4, forma 1 y 20/31 PS. Las otras dos barras se mantienen. |
| Rotatorio | Tres Zygarde a nivel 6 y 10/23 PS. Solo el de la primera plaza activa tiene Agrupamiento. | Una activación, `mon 0`, barra de vista 2, forma 1 y 18/31 PS. Las otras dos barras se mantienen. |

Trazas y capturas en los cuatro directorios `20261201-23321*-*-agrupamiento-*-final`. Se cotejaron las líneas de cambio de forma y actualización de barra y se observó en pantalla el sprite de Zygarde Completo y la barra verde del combatiente. El apodo permanece igual. Se descartaron los replays que arrancaron con la configuración de especie o habilidades incompleta, aunque alcanzaran el fotograma final. Quedan la forma 10 %, el umbral exacto, la rotación previa a la activación y la restauración al terminar el combate.

### Ocho correcciones de combate · 02/12/2026 (Claude)

Runtime `b14d582` (desde `9beec9a`). Todo se probó en las dos ediciones.

| Arreglo | Caso | Resultado |
| --- | --- | --- |
| Hospitalidad en el envío inicial de dobles | `hospitalidad-doble` (Blastoise con Hospitalidad, aliado a 64/160) | `heals mon 1 64->104/160`, una sola vez |
| Gas Reactivo al entrar | `gas-intimidacion`, rival `rival-doble-intimida` | Suprime 3 combatientes antes de los eventos de entrada y restaura 3 al caer el portador (1 PS) |
| Comandar antes de la primera acción | `comandar-salpicadura` con `GEN5_ACTION_DEBUG` | Con Comandar solo actúa el combatiente 1 (Dondozo) en todo el combate. En el control actúan el 0 y el 1 |
| Rumia con la baya comida al entrar | `rumia-entrada` (Baya Aranja comida al entrar) | `chews item 155` al final del primer turno, tras un solo Placaje |
| Turbotaladro a través de Protección | `turbotaladro-proteccion` | `through protection damage ratio 4096->1024`. Puño Invisible conserva el daño completo |
| Reacciones de contacto | `mov-escudo-real` y `don-{barrera-espinosa,bunker,obstruccion,telatrampa,muralla}` | `move N reacts to contact by mon 12` en los seis casos. Veneno del Búnker visto en pantalla |
| Polvo Explosivo | `mov-polvo-explosivo-fuego` | Ascuas falla y `explodes on mon 12 17->13/17` |
| Plegaria Vital con elección | `plegaria-dos` (dos aliados debilitados), toques `plegaria-2` | Se abre la lista del equipo a mitad de turno. Al elegir el segundo, `revives chosen mon 2 (slot 2) with 9 HP` |

- **Ganchos nuevos.**
  - `BattleAfterSwitchIn` (ov167 + 0x7BE8): Hospitalidad, Gas Reactivo y Comandar. Se dispara también en el envío inicial.
  - `BattleMidTurnSwitchIn` (+ 0x63B4) y `BattleReadyPartyCount` (+ 0x1C876): Plegaria Vital.
  - `PartyListSwitchError` (ov287 + 0x5D34 y + 0x28C4): la lista solo acepta a los debilitados.
- **Comandar.** La marca de recarga (12), puesta solo en las copias de los clientes, hace que Tatsugiri no abra su menú.
- **Plegaria Vital, límites.**
  - Como en Ida y Vuelta, la pantalla a mitad de turno no permite cancelar la selección entera.
  - El botón del Pokémon elegido sigue mostrando «DEBILITADO».
  - La IA revive al primero.
- **Regresiones completas.** Tras los siete primeros, **652 PASS**. Tras Plegaria Vital, **652 PASS**.

### Validación del relevo en Gen5 105

Se recompiló el runtime de Claude desde `b14d582` y se ejecutaron 15 escenarios por edición con las ROM españolas y los overlays de QA que incluyen los ganchos del relevo. Las 30 ejecuciones concluyeron y las copias de los guardados conservaron el mismo SHA-256. Los resultados reproducidos figuran debajo. Las 652 ejecuciones de la sección anterior corresponden al relevo de Claude.

| Escenario | Negro 2 y Blanco 2 |
| --- | --- |
| Hospitalidad en dobles | Una cura de 64 a 104/160 al enviar a los dos iniciales. |
| Gas Reactivo en dobles | Tres supresiones antes de los eventos de entrada y tres restauraciones al caer el portador. |
| Comandar en dobles | Con la habilidad actúa solo Dondozo. En el control actúan Dondozo y Tatsugiri. |
| Rumia al entrar | Una Baya Aranja consumida al salir se vuelve a comer después de un Placaje, al final del primer turno. |
| Turbotaladro y Puño Invisible | Placaje atraviesa Protección con ambos. Turbotaladro registra el multiplicador 4096→1024. Puño Invisible conserva su ruta de daño completo. |
| Escudo Real, Barrera Espinosa, Búnker, Obstrucción, Telatrampa y Llama Protectora | Cada protección registra la reacción ante un Placaje bloqueado. Una traza de reacción acredita la ejecución del manejador. Las interacciones pendientes figuran en el inventario de movimientos. |
| Polvo Explosivo | Cancela Ascuas y resta un cuarto de los PS máximos. Negro 2 17→13/17. Blanco 2 18→14/18. |
| Plegaria Vital | El selector permite elegir la plaza 2 y restaura 9 PS. En un control independiente también se eligió la plaza 1 con el mismo resultado. Pulsar B deja abierto el selector. El Pokémon activo es rechazado con «ya está luchando». |

**Hospitalidad en los cuatro formatos.** Con el runtime de Claude, en triples un extremo curaba a ambos aliados de 8 a 12/19 y en rotatorios curaba a las dos plazas laterales de 10 a 15/23. Desde `bffc626`, la plaza extrema solo cura a la central, la central cura a ambas vecinas y el frente de rotatorios deja las plazas laterales a 10/23. En dobles se repite la cura de 64 a 104/160 y en individual el portador entra sin curar. Se cotejaron las variaciones de PS del servidor con las barras en el combate. Los escenarios conservan el apodo «Ferroseed» de los guardados de pruebas.

**Barrera Espinosa y Búnker en el mismo turno.** El fixture `preparar-escudos-con-donante.py` usa las filas de Protección verificadas y adapta el objetivo de Placaje para que un golpe de contacto alcance las dos plazas. El original aplicaba dos veces Barrera Espinosa por atacante. Desde `88fb5c4`, `BattleProtectTarget` entrega atacante y objetivo reales al manejador. Las dos ediciones registran una reacción de Barrera Espinosa en la plaza 0 y una de Búnker en la plaza 1 por atacante. Las capturas muestran el veneno tras la corrección. La regresión de 20 replays repite los seis escudos en individuales, Búnker frente a un ataque sin contacto, Turbotaladro, Puño Invisible y Plegaria Vital. En pantalla se comprobaron también el veneno de Búnker y la quemadura de Llama Protectora en los individuales. [Comportamiento de referencia](https://github.com/smogon/pokemon-showdown/blob/master/data/moves.ts)

Los fixtures, los replays y la evidencia se conservan en `build-pokemon/qa-validacion-claude-105`. `runs` guarda la repetición de Claude, `original` y `corregido` guardan la comparación de Hospitalidad y `controles` tiene las selecciones de Plegaria Vital. Para los escudos, usar los directorios `escudos/*escudos-con-donante*` y `regresiones-escudos`. Los primeros ensayos de dobles usaron un parche de prueba que aún heredaba el efecto de Gruñido en la ficha de los dos escudos y se descartaron. Los replays ejecutaron el juego mediante `tools/pokemon-smoke.ps1`. Por separado, CTest aprobó 5/5 y Rust aprobó 220 con 6 omitidas.

**Plegaria Vital en `b14d582`.** Esa versión usaba el selector de cambios a mitad de turno. La auditoría posterior registra la selección previa, cancelación, PP y recarga.

### Auditoría semántica de combate · 02/12/2026

Se verificaron los cambios `036c502` y `477752c` de Plegaria Vital con las ROM españolas. En individual, cancelar conserva 15 PP, y confirmar consume 1 PP y revive solo al debilitado seleccionado. Al abrir el equipo tras recargar, el revivido tiene 10/20 PS y el otro sigue con 0/20. Los checksums de ambos bancos se cotejaron después de cada guardado comprobado.

El runtime `80d3850` incorpora la descongelación del objetivo alcanzado por Chorro de Vapor. Las cachés de QA españolas se copiaron a `qa-auditoria-combate/cache-vapor`. `codegen` reconoció el nuevo gancho en ambos ov167 y la compilación reutilizó 260 archivos y recompiló uno por edición. Los cuatro casos de vapor, agua, ascuas y usuario congelado pasaron por separado en ambas ediciones.

Los replays automatizados comprueban acciones, estados, tipos, etapas, PP, objeto consumido, formas y guardado. [Pruebas, casos y fallos reproducidos](QA_RELEVO_CLAUDE.md#auditoría-semántica--02122026)

**Cinco habilidades pendientes en `e17a6c0` y `5d2959c` (gen5-recomp).** Pruebas en dobles con las ROM españolas, estados en `build-pokemon/qa-randomizer-relevo/modern-abilities-qa` (`mutatipo-estado.py`, `pendientes-cinco.py`) y trazas `GEN5_BATTLE_ABILITY_DEBUG`:

- Mutatipo y Líbero: Danza Espada deja al usuario de tipo Normal (`type 9/2->0`), una vez por entrada. B2 y W2.
- Receptor y Reacción Química: al caer el aliado con Potencia, el portador la recibe en el mismo debilitamiento (`takes 37 from mon 1`); con Superguarda no hay cambio. B2 y W2.
- Coránima: `sp. atk 6->7` al caer el aliado; Autoestima ya no suma otra subida. B2 y W2.
- Unísono: el entrante copia el +4 de Ataque del aliado tras dos Danzas Espada (`stages [10, …]`), y se envía `SET_STAT_STAGES` a los clientes. B2 con cambio a mitad de combate; W2 solo al inicio del combate, porque el cambio automático no entró a tiempo.
- Pareja de Baile: repite Danza Espada del aliado con aviso de habilidad, sin gastar PP; con dos portadores solo hay una copia por baile. B2 y W2 (capturas cada 60 fotogramas).

### Revalidación de las habilidades en 5d2959c

Ocho pruebas nuevas de Mutatipo, Líbero y Pareja de Baile pasan en las ROM españolas. Verifican el tipo Normal tras Danza Espada y el consumo de PP, además del +2 de Ataque copiado del rival sin coste adicional de PP y el control sin la habilidad. En Blanco 2 y Negro 2, Unísono copia +2 de Ataque al entrar tras el debilitamiento de un aliado. El control entra en la misma plaza y conserva el Ataque neutro.

En el envío inicial de dobles de ambas ediciones, Espada Indómita deja a Pikachu en +1 de Ataque y Unísono mantiene a Charizard en etapa neutra hasta la primera acción. Los dos controles sin Unísono pasan. Las copias de guardado permanecen byte a byte iguales. [Trazas y reproducción](QA_RELEVO_CLAUDE.md#revalidación-de-5d2959c)

### Unísono tras Espada Indómita en b4db5de

Unísono y Medicina Extraña se resuelven en `ServerEvent_MemberInComplete` (gancho 107), después de las habilidades de entrada y antes de la primera acción. La traza `entrada` registra las etapas del servidor en ese punto. Los planes se ejecutaron con las ROM españolas (`build-pokemon/qa-auditoria-combate/*-107*`).

- Envío inicial (`plan-unisono-orden-5d2959c`): Pikachu con Espada Indómita y Charizard con Unísono quedan los dos en +1 de Ataque; el control sin Unísono deja a Charizard neutro. Pasa en B2 y W2, dos veces.
- Relevo (`plan-unisono`, `plan-relevo-5d2959c`): el portador que entra tras el KO copia +2 de Ataque de Danza Espada; el control entra neutro. Pasa en B2 y W2. Algunas repeticiones no llegan al cambio en los fotogramas del plan (`position: None`, igual para el caso y su control), por la variación del reloj.

#### Lectura de las etapas en el cliente

Se recompiló el runtime limpio `b4db5de` y únicamente el overlay de combate 167 de cada copia de QA. La sonda `sonda-etapas-cliente.py` consulta el `BattleMon` del `BtlPokeCon` del cliente visible (`forServer = 0`). Registra las siete etapas tras ejecutar `SC_OP_SET_STAT_STAGES` y al abrir el menú de acciones. Los controles se leen después del envío y al abrir ese mismo menú.

| Escenario | Negro 2 español | Blanco 2 español |
| --- | --- | --- |
| Espada Indómita en el envío inicial | Unísono en +1 al procesar el comando y al abrir el menú. Control en 0. | Mismo resultado. |
| Relevo tras KO con Danza Espada del aliado | Unísono en +2 al procesar el comando y al abrir el menú. Control en 0. | Mismo resultado. |

Ocho casos completados pasan en servidor y cliente. Los dos primeros replays de relevo de Blanco 2 quedaron en el selector de equipo al tocar la plaza debilitada. El plan `plan-unisono-cliente-w2-relevo.json` ajusta los toques y completa los dos relevos. Los guardados de las copias conservan su huella en las diez ejecuciones.

La sonda, los planes y `valida-etapas-cliente.py` están en `build-pokemon/qa-auditoria-combate`. Los directorios `unisono-cliente-b2-b4db5de`, `unisono-cliente-w2-b4db5de` y `unisono-cliente-w2-relevo-b4db5de` contienen los informes de juego y `client-results.json` con las etapas del cliente, el punto de lectura y el resultado del servidor.

### Auditoría de combate y frontera de objetos · 03/12/2026

Se ejecutaron 102 replays con las dos ROM españolas, incluidos controles, repeticiones por problemas del fixture y 26 pruebas de la corrección `6bbd3cf`. El resumen de cada carpeta registra el estado del guardado y criterios semánticos. La sonda de la sesión anterior registra PS y etapas del cliente. El estado de quemadura se verificó también en la pantalla de combate.

| Bloque | Resultado de combate |
| --- | --- |
| Chorro de Vapor | El registro de ambas expansiones indica Agua y 30 % de quemadura. Con la tirada fijada al 100 % en QA, quema al objetivo y Velo Agua lo protege. Termoconversión aún permite la quemadura. |
| Cola Armadura | Bloquea Ataque Rápido. Picotazo con Alas Vendaval a PS completos obtiene +1 y todavía inflige daño. Los PS se cotejan en el cliente. |
| Paleosíntesis y Carga Cuark | En ambas ediciones el rival con Velocidad entre 19 y 22 actúa antes del portador con 17 pese al clima o campo activo. Los controles confirman el orden base. |
| Cuerpo Áureo | Fuego Fatuo quema con Rompemoldes, Turbollama, Terravoltaje o Micelio activos. Si Bilis suprime Rompemoldes, vuelve el bloqueo. En dobles Gruñido baja al compañero y protege al portador frente al atacante ordinario. En triples y rotatorios se comprueba la plaza atacada y se cotejan las etapas en servidor y cliente. |
| Dinamo y Baya Aranja | Placaje deja al portador bajo el umbral, activa Dinamo y consume una Aranja. Acaba con 30 PS en servidor y cliente. Impactrueno recibe ×2. Los controles con Gruñido y Pistola Agua conservan el factor base. |
| Desahogo | Gruñido baja a etapa 5 y activa ×2. Respondón sube a 7 y mantiene ×1. El cliente refleja ambas etapas. El patrón del primer verificador omite dos palabras de la traza y el resultado se corrige al reevaluarla. |
| Homenaje Póstumo | Cero, uno y dos debilitados dan factores ×1, ×2 y ×3. El ataque acierta y consume un PP en todos los casos. |
| Mutapetito y Rueda Aural | En ambos juegos Morpeko alterna y la segunda Rueda pasa de Eléctrico a Siniestro. Un Pikachu con la misma habilidad y el mismo movimiento conserva su forma y no acierta. |
| Objeto equipado 639 | Tras añadir el campo al fixture, el control 50 conserva su objeto y el 639 pierde el suyo al entrar y guardar en ambos juegos. Las dos copias tienen checksums válidos. El primer plan omitía el campo y se conserva como incidencia del generador. |

`cargo build --release --locked` completado. `cargo test --locked --lib` sobre `6bbd3cf` da 217 aprobadas, seis omitidas y cero fallos. [Trazas y pendientes para Claude](QA_RELEVO_CLAUDE.md#auditoría-del-03122026) · [Inventario de objetos](INVENTARIO_OBJETOS.md)

### Persistencia de un objeto equipado con ID 639

Runtime `2e68b2a`. En dos copias de las cachés españolas se regeneraron las fuentes y se verificaron los dos ganchos del ARM9 y el gancho de ov167. Los ocho replays confirman en estado de combate y en ambos bancos de guardado que un objeto con ID 639 y donante nativo registrado se conserva. El control con el objeto 50 conserva su valor y los IDs 639 y 640 sin registro se descartan.

En dos procesos nuevos, los guardados resultantes vuelven a entrar en combate con el ID 639. Pasaron 217 pruebas de Rust, con seis omitidas y cero fallos, y las cinco suites CTest del launcher.

Las rutas de bolsa e instalación del launcher siguen pendientes de ampliación. El canario permanece en el directorio de QA. [Plan, controles y ubicaciones](INVENTARIO_OBJETOS.md#persistencia-del-primer-id-ampliado)

### Corrección del motor de combate (03/12/2026)

Runtime `b8f0c3d`. Rust: 217 aprobadas, 6 omitidas y 3 de integración. CTest: 5 de 5. `plan-claude-prioridad-estados-velocidad.json`: 90 de 90 en Blanco 2 y Negro 2, con un caso repetido por un arranque sin combate. Cubre individuales, dobles, triples y rotatorio. Regresiones en `claude-reg`: Cuerpo Áureo 26/26 (regresión 12, dobles 4, suprimido 2 y tres plazas 8). `plan-cierre-velocidad-rival-fijado` pasa 12/12 y `plan-regresiones-5d2959c` 8/8. El lote 1 pasa 28/30: fallan dos controles de Paleosíntesis en Blanco 2 porque el Magikarp sin fijar sacó Velocidad 11 contra 12. Es el fixture que la auditoría ya descartó. [Detalle](QA_RELEVO_CLAUDE.md#corrección-del-03122026)
## Crêpe Luminalia en Gen5 106

| Escenario | Negro 2 español | Blanco 2 español |
| --- | --- | --- |
| Botiquín y texto | Nombre, icono local y cantidad 3 visibles. | Mismo resultado. |
| Comprar y guardar | Compra a 350 ₽ en el vendedor de QA. ID 639 y cantidad 1 en ambos bancos. | Mismo resultado. |
| Venta | El vendedor paga 175 ₽. La cantidad baja de 1 a 0 y se valida el guardado. | Mismo resultado. |
| Uso fuera de combate y guardado | Quemadura, parálisis, sueño, congelación y veneno curados por separado. Estado 0 y cantidad 2 en ambos bancos. | Mismo resultado. |
| Recarga | Nuevo arranque con el guardado resultante. Botiquín muestra cantidad 2. | Mismo resultado. |
| Pokémon sano | El juego indica que no tendría efecto. Cantidad 3 en ambos bancos. | Mismo resultado. |
| Cancelación | Estado de quemadura y cantidad 3 conservados y verificados en ambos bancos. | Mismo resultado. |
| Equipar y guardar | El Pokémon queda con el ID 639 equipado y la bolsa conserva las otras dos unidades. Verificado en ambos bancos. | Mismo resultado. |
| Bolsillo extra | Conserva las tres unidades y activa el bit del Espacio Libre del ID 639 en ambos bancos. | Mismo resultado. |
| Uso en combate | Visible en Curación de estados. Al confirmar el Pokémon quemado se cura y la nueva consulta de la bolsa muestra dos unidades. | Mismo resultado. |
| Generación y obtención en Randomlocke | Dos parches idénticos de la semilla `qa-crepe-106`. Manifiesto G5IT v4 y capacidad 106. Compra jugada sobre ese parche y una unidad presente en los dos bancos. | Mismo resultado dentro de la edición. |

Evidencia local en `build-pokemon/qa-auditoria-combate/crepe-luminalia-106/replays`. Los fixtures se prepararon con copias aisladas y ambas tablas de checksums válidas antes de jugar. Bolsa y equipo se vuelven a leer de cada banco al terminar. Las aserciones de estos escenarios se sustentan en guardados y cuadros visibles, además del resultado de ejecución.

Compilación incremental de ambas DLL, CTest 5/5 y Rust 221 pruebas aprobadas, seis omitidas por requisitos de escritorio o gráficos. Las pruebas unitarias comprueban compatibilidad con v3, el límite 671 y el rechazo de 672. Los escenarios ejecutados con el binario de relevo anterior a los cambios pueden consultarse en [QA](QA_RELEVO_CLAUDE.md#verificación-independiente-de-b8f0c3d).

El adaptador real con proceso sintético rechaza G5IT v4 en capacidad 105, lo arranca en 106 y rechaza el auxiliar truncado sin escribir el guardado. Los dos replays `legado-105-en-106` abren una semilla G5IT v3 derivada de la base completa de 135 objetos, con el runtime `c9352a1`. Se conservaron las huellas de semilla y guardado de entrada.

La superposición `migracion-136.g5rp` conserva los 135 registros y los 133 iconos originales de la expansión, con los bancos de Pokémon, habilidades y paletas intactos. Se comparó cada archivo de las dos ROM con su parche v3, y los cambios se limitaron a los seis archivos esperados de objetos y texto. Una copia de guardado de 105 compró Crêpe Luminalia y guardó una unidad en ambos bancos en cada edición de la semilla migrada. Falta probar la actualización del paquete desde la interfaz del launcher.

El comando `migrate-items` y el preparador con `-CandidatoObjetos` reprodujeron el mismo parche y sus tres auxiliares en cada edición. Los dos controles rechazaron el candidato de la otra edición y un destino ya existente. Los destinos anteriores conservaron su huella. La prueba se ejecutó sobre parches de juego reales y el adaptador se validó por separado con un proceso sintético.

El adaptador del launcher también reconoció las dos instalaciones aisladas de `c9352a1` y sus perfiles migrados de Randomlocke. El ejecutable de QA `qa-adaptador-real.exe` reenvía `version` y `status` al runtime real y usa `boot` durante la prueba de `PortAction::Play` para ejecutar el replay y recoger capturas. Cada edición abrió el perfil, curó la quemadura con el ID 639, consumió una unidad y cerró correctamente. Los dos bancos de cada guardado nuevo registran estado 0, cantidad 2 y checksums válidos. Evidencia bajo `perfiles-adaptador` y `adaptador-logs-confirmado`. La tarjeta visual de importación queda por validar.
## Lote de curativos Gen5 106

Se usaron las ROM españolas IRES e IRDS con las dos cachés recompiladas de QA. La primera batería usó el binario de capacidad 106 preparado antes del commit definitivo, con etiqueta `0.1.0+b8f0c3d92c`. La curación en campo y combate volvió a pasar con la compilación exacta de `c9352a1`, con seis verificaciones de guardado y seis de resultado en combate. Resultados por separado para los tres IDs en Blanco 2 y Negro 2.

| Escenario | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Quemadura fuera de combate y guardado | 3 de 3 | 3 de 3 |
| Quemadura y consumo en la bolsa de combate | 3 de 3 | 3 de 3 |
| Compra de una unidad en tienda de QA y guardado | 3 de 3 | 3 de 3 |
| Equipar una unidad, devolver el objeto previo y guardar | 3 de 3 | 3 de 3 |
| Venta de la única unidad y guardado | 3 de 3 | 3 de 3 |
| Cancelación con el Pokémon quemado | 3 de 3 | 3 de 3 |
| Recarga del guardado y reaparición de cada objeto en el Botiquín | 3 de 3 | 3 de 3 |

El verificador de guardados leyó estado 0, cantidad 2 y checksums válidos en los dos bancos de cada caso de campo. Las capturas de combate muestran el cambio de cantidad de 3 a 2 y la desaparición de la quemadura. En el primer lote el icono perdía canales al desplazar valores de tipo byte en PowerShell y la descripción de Rokikos perdía el final. Se corrigieron los desplazamientos y se ajustó el texto a tres líneas. Las capturas de la segunda compilación muestran el color y los textos corregidos en los seis combates. En los casos de compra, ambos bancos contienen una unidad con el ID nuevo. Equipar guarda el ID nuevo y conserva las dos unidades restantes en las medicinas.

En Windows, el selector abrió el paquete real de cada edición en un perfil aislado. La verificación posterior comparó las cuatro huellas de ambas generaciones activas con los paquetes preparados. También se corrigió el redibujado al entrar en la pantalla de instalación y se acotaron los avisos a su edición. La prueba por CLI migró dos bases v3 y dos v4, conservó la generación previa, rechazó el paquete de la otra edición y volvió a activar el mismo paquete tras truncar su tabla de objetos. La interrupción del proceso durante la escritura temporal conservó la base seleccionada y el reintento publicó el nuevo paquete. Reimportar Boundless en las bases 105 aisladas reprodujo las dos huellas históricas.

En ambos ports se generaron dos veces los parches de 136 y 139 entradas. La huella de la tabla distingue los catálogos y cada repetición de la misma versión es idéntica. Un JSON fijado al catálogo de 136 se rechazó al usar el nuevo paquete. Con su base original reprodujo el parche byte a byte. El análisis de tres semillas nuevas confirmó que 640, 641 y 642 salen en las asignaciones de objetos de Pokémon salvajes o tiendas de ambas ediciones. La obtención en una aventura aleatorizada queda pendiente de prueba jugable por ID. CTest aprobó 5 de 5 suites. Rust aprobó 221 pruebas y omitió seis por requisitos de escritorio o gráficos.

Evidencia local en `build-pokemon/qa-auditoria-combate/lote-curativos-106`, incluidos `replays`, `combate-c9352a1-resumen.png`, `recarga-final-resumen.png`, `activar-final`, `actualizar-105` e `interrumpir`. El selector se ejecutó en `%LOCALAPPDATA%/Gen5Toolchain/qa/ui-objetos-164917`. [Compilación y activación](BUILD.md#lote-de-curativos-y-activación-en-el-launcher)

## G5IT v5 y Gen5 107

Runtime `c1bea0d` y launcher `c4e2660`. Rust aprobó 218 pruebas unitarias y 3 de integración; CTest 5 de 5. Las pruebas sintéticas cubren v5 con alias en 672 y 1023, la tabla con todas las filas de 639 a 1023, los rechazos (efecto propio, donante ampliado o ausente, icono propio sin paleta, v4 con 672 y v6), el lanzamiento de una partida v5 con 106 (rechazada), una tabla v5 declarada como v4 (rechazada), la partida v5 con 107 y la partida v4 anterior con 107.

Paquetes de QA en `build-pokemon/qa-auditoria-combate/g5it-v5-107`: `widen-items` sobre el lote de curativos v4 y `qa-alias-items` con copias de Rokikos (donante Cura Total) en 671, 672 y 1023, más una variante con todos los IDs de 671 a 1023. Cachés recompiladas con 107 en `cache-107`. Resultados por edición:

| Escenario | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Quemadura fuera de combate, uso y guardado (671, 672, 1023) | 3 de 3 | 3 de 3 |
| Uso en la bolsa de combate, de 3 a 2 y sin quemadura | 3 de 3 | 3 de 3 |
| Control con Pokémon sano, guardado idéntico | 3 de 3 | 3 de 3 |
| Bolsillo extra: 671 entra; 672 y 1023 sin la opción | 3 de 3 | 3 de 3 |
| Compra de una unidad y guardado | 3 de 3 | 3 de 3 |
| Botiquín con 48 IDs distintos entre 672 y 1023, uso, guardado y recarga | 1 de 1 | 1 de 1 |
| Paquete v4 anterior (640) con el runtime 107 | 1 de 1 | 1 de 1 |

El verificador leyó IDs, cantidades, el bit de Espacio Libre y checksums válidos en los dos bancos. Con 671 el bit queda activo; con 672 y 1023 el mapa no cambia. En el Botiquín lleno, los 48 huecos conservaron ID y cantidad y el mapa del Espacio Libre siguió vacío. La activación por CLI sobre copias de dos instalaciones v4 publicó una generación v5 nueva y conservó la anterior. Una semilla nueva en cada edición declaró `itemsFormat: 5` y `minimumExpansion: 107`.

## Energía Potenciadora y Gen5 108

Runtime `ad797ab` y launcher `c714e0e`. Rust aprobó 218 pruebas unitarias y 3 de integración, incluidas las de la cabecera (válida en el último ID de bolsa; rechazada en 638, sin alias y en v4). CTest 5 de 5.

Plan `build-pokemon/qa-auditoria-combate/plan-energia-potenciadora.json` (generado por `energia-potenciadora/plan.py`), ejecución `energia-potenciadora/final-108`, con paquetes `base` (objeto 643 sobre `v5-base`) y `sequia` (rival con Sequía, objeto 639 con icono del donante):

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Paleosíntesis: consume al entrar y sube Velocidad | Pasa | Pasa |
| Carga Cuark: consume y sube Ataque | Pasa | Pasa |
| Sin la habilidad: no consume | Pasa | Pasa |
| Con sol del rival: no consume, efecto del clima | Pasa | Pasa |
| Con Campo Eléctrico (Electrogénesis): no consume | Pasa | Pasa |
| Gas Reactivo del rival: no consume ni activa | Pasa | Pasa |
| Bilis tras consumir: el efecto termina | Pasa | Pasa |

Cada caso comprobó en la traza el objeto llevado, el consumido y la entrada Paradoja (estadística y origen). Sin probar en juego: cambio y reentrada, persistencia tras el combate y el guardado, la IA y Truco/Desarme.
## Caramelos Exp. y Gen5 109

Runtime `47e9858` y launcher `6a5a79d`. Rust aprobó 219 pruebas unitarias (incluida la de los tipos 0x42–0x46, los puntos y el tope de experiencia) y 3 de integración; CTest 5 de 5, con la validación de G5IT (caramelo solo en v5, solo con donante Caramelo Raro y tipo dentro del rango).

Paquetes `build-pokemon/qa-auditoria-combate/caramelos-exp/<edición>/base` (`append-candies` sobre la Energía Potenciadora, IDs 644–648). Partidas copiadas de `g5it-v5-107/<edición>/sano-671` con `estado.py`. La repetición la genera `replay.py`, la lanza `usar.ps1` en las dos ediciones y `equipo.py` comprueba nivel, experiencia y movimientos en los dos bancos. Ejecución final en `caramelos-exp/final`:

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Caramelo M: nivel 5 → 17, aprende Ascuas (nivel 7) y Pantallahumo (10), ofrece Furia Dragón (17) y se rechaza | Pasa | Pasa |
| Caramelo XS: nivel 5 → 6, sin movimientos nuevos | Pasa | Pasa |
| Caramelo XS a nivel 17: solo experiencia (3125 → 3225) y mensaje propio | Pasa | Pasa |

En los tres casos el guardado tiene checksums válidos y el contador baja en uno. El mensaje de subida muestra el nivel final aunque la partida de prueba tenía menos experiencia de la que pide su nivel.

## Mochis y Gen5 110

Launcher `73f585e` y `bdfcde9`, runtime `b165394`. Rust aprobó las pruebas de `items` (incluida la del tipo 0x47 en v5 y su rechazo en v4); CTest 1 de 1 en `wl_pokemon_rand_tests`, con el tipo 0x47 aceptado con cualquier donante y el 0x48 rechazado.

Paquetes `build-pokemon/qa-auditoria-combate/mochis/<edición>/base` (`append-mochis` sobre los caramelos, IDs 649–654) y `reinicio` (`append-fresh-start`, ID 655). Partidas: `sano-<ID>` copiadas de `g5it-v5-107/<edición>/sano-671` con `estado.py`, y variantes con puntos de base escritos por `mochis/ev.py`, que rehace la suma del Pokémon y el checksum del equipo. `equipo.py` imprime ahora puntos de base, amistad y estadísticas.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Cada uno de los seis mochis desde 0: +10 en su estadística, amistad +5, contador 3 → 2 | Pasa | Pasa |
| Mochi Vigor con 100 en PS (donde la vitamina se para): 110 | Pasa | Pasa |
| Mochi Vigor con 250 en PS: 255 | Pasa | Pasa |
| Mochi Vigor con 510 en total: «No tendría ningún efecto», sin consumo | Pasa | Pasa |
| Mochi Reinicio con 100/20/0/30/0/4: todo a 0, mensaje propio, contador 3 → 2 | Pasa | Pasa |
| Mochi Reinicio sin puntos de base: «No tendría ningún efecto», sin consumo | Pasa | Pasa |

Todos los guardados tienen checksums válidos. Las partidas de prueba tienen menos experiencia de la que pide su nivel, así que el recálculo nativo de estadísticas baja el nivel guardado de 5 a 4; es un efecto de la partida de QA, no de los objetos.

## Equipables y activación en Gen5 111

El relevo encontró finalizadas las 20 ejecuciones de `equipables/r1`. Diez pasaron y diez se cerraron al activar Bola de Nieve, Musgo Brillante, Seguro Debilidad, Biglia o Maranga. Cada activación falló en las dos ediciones. Véanse `results.json`, `report.txt`, `battle.json`, las capturas y las copias de estado de cada caso. El control de Bola de Nieve, el del Seguro, ambas bayas con la categoría incorrecta y la restauración de PP de Lupu pasaron.

El overlay 167 conserva la reacción nativa de Pila. Dos ganchos sustituyen sus comparaciones del tipo recibido y de la estadística aplicable. La ruta de uso sincroniza el cambio de etapa y devuelve el resultado a la transacción nativa, que consume el objeto. Tras compilar un archivo y reutilizar 260 por edición, `equipables/codex-consolidado` obtuvo 20 PASS semánticos sobre las copias españolas, diez por edición. En las cinco activaciones se comprobaron las etapas, el ID consumido y la ausencia de una segunda subida en el turno siguiente. Lupu pasó de 0 a 10 PP en la ranura del movimiento usado. Las copias del guardado de entrada conservaron su huella. Las aserciones se hicieron sobre el servidor del combate.

Pluma Feérica conservó el objeto en sus ocho escenarios iniciales en `equipables/codex-pluma`. El cálculo de potencia de Viento Feérico mostró 4915 llevando la Pluma y 4096 sin ella en ambas ediciones. En `equipables/codex-pluma-control` se cambió únicamente el tipo de la fila de prueba del movimiento 625. Agua y Normal dieron 4096 con el objeto en ambos juegos. Siete de ocho controles pasaron y el replay Agua sin objeto de Blanco 2 quedó inconcluso porque el Pokémon no llegó a atacar. Los KO iniciales limitan la comparación por daño bruto. La traza del factor de potencia es previa a esa limitación.

Se reusaron las pruebas anteriores con G5IT v5 de los IDs 671, 672 y 1023 en ambos bancos y el Botiquín con 48 entradas distintas. También se recuperaron los 14 PASS de Energía Potenciadora, seis de Caramelos Exp. y 22 de Mochis. La evidencia de cada escenario y los casos pendientes constan en sus apartados.

El backend del launcher activó el catálogo combinado en copias de Gen5 111 desde tablas v3, v4 y v5 en ambas ediciones. Conservó el parche histórico y verificó las huellas tras activar. Dos generaciones por edición con la misma semilla dieron datos idénticos y el manifiesto declaró `itemsFormat: 5` y `minimumExpansion: 111`. Se probó por CLI el backend que usa el selector. Falta repetir con el selector visual, obtener los nuevos objetos por las fuentes reales de una Randomlocke y comprobar la persistencia tras sus combates.

## Semillas de campo y Gen5 112

`plan-semillas-g112.json` y `gen5-112/semillas-qa-cierre/results.json` en `build-pokemon/qa-auditoria-combate`. Ocho PASS semánticos por edición, todos con el guardado de entrada intacto. Los combates usan el motor real de las ediciones españolas sobre equipos preparados para aislar los efectos.

| Escenario | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Semilla Electro con Campo Eléctrico de entrada y Charizard de tipo Volador | Defensa +1 y consumo | Defensa +1 y consumo |
| Semilla Hierba con Campo de Hierba de entrada | Defensa +1 y consumo | Defensa +1 y consumo |
| Semilla Bruma con Campo de Niebla de entrada | Def. Esp. +1 y consumo | Def. Esp. +1 y consumo |
| Semilla Psique con Campo Psíquico de entrada | Def. Esp. +1 y consumo | Def. Esp. +1 y consumo |
| Semilla Electro bajo Campo de Hierba | Conserva ID y etapas | Conserva ID y etapas |
| Campo Eléctrico por movimiento durante el turno | Defensa +1 y consumo | Defensa +1 y consumo |
| Campo Eléctrico por movimiento con Torpeza | Conserva ID y etapas | Conserva ID y etapas |
| Campo Eléctrico por movimiento con Respondón | Defensa −1 y consumo | Defensa −1 y consumo |

El primer piloto perdió los IDs en la creación del combatiente. Un segundo piloto mostró que el cambio nativo reentraba en el flujo durante el envío inicial. El lote corregido mantiene los nuevos tipos de equipable en la ruta nativa de datos y comunica el consumo usando la cola de batalla. Las aserciones leen etapas, ID equipado y consumido en el servidor. Quedan la lectura interna del cliente, controles de Liviano y Desarme y la validación en formatos múltiples.

`gen5-112/semillas-qa-guardar` aprobó cuatro replays de guardado, dos por edición. Tras un combate con Campo Eléctrico, la plaza 1 guardó 0 si consumió Semilla Electro y 664 si conservó Semilla Hierba. El lector comprobó los checksums del equipo y del Pokémon en los dos bancos. Al continuar y entrar en otro combate, se verificaron los mismos IDs en las dos ediciones. `semillas-qa-recarga` recoge los PASS de Blanco 2 y los dos replays iniciales de Negro 2 sin encuentro. `semillas-qa-recarga-b2` repite estos dos casos con movimientos más largos en la hierba y obtiene ambas aserciones de entrada.

La extracción de los cuatro iconos se reprodujo byte a byte. El backend activó el paquete 112 desde 111 en ambas ediciones y conservó las huellas previas. Los manifiestos de generación indican capacidad 112 y `itemsFormat: 5`, con G5IT SHA-256 `fb85479c6bd2d32275b77c7aec266bf86e0f429fbe79ebd990db39e2b1cf4551`.

En cada edición se generó dos veces `relevo-gen5-112` con los mismos datos. La inspección del parche generado encontró diez apariciones de las semillas en los scripts de objetos visibles y ocultos y dos en la tabla de Pokémon equipados, además de cero semillas en el inventario de las tiendas. La obtención en partida se comprobó después, en la [fase 3 del relevo](#obtención-real-en-campo-fase-3-del-relevo-gen5-112).

La corrección del comando de mensaje se verificó visualmente en `equipables/codex-texto`. El cliente muestra Ataque de Bola de Nieve y Ataque Especial de Seguro Debilidad con el nombre del Pokémon. Cuatro replays de esos equipables, cuatro de semillas y dos de Coránima pasaron sus comprobaciones semánticas después de corregir el texto. Las capturas comprueban lo que ve el jugador. La lectura independiente de las etapas internas del cliente sigue pendiente. Rust aprobó 222 pruebas unitarias y tres de integración, con seis unitarias ignoradas. CTest aprobó 5/5.

## Fase 2 del relevo Gen5 112

Runtime `a08b7b0`. Rust aprobó las pruebas de `held_items`, entre ellas la nueva para el daño fijo, el último golpe y las bayas. CTest pasó 5/5. Se usaron `plan-fase2-equipables.json` (generado por `plan-fase2.py`), la ejecución `fase2/r1`, el paquete `gen5-112/<edición>/paquete` y `cache-fase2`, recompilada con `gen5-fase2.exe`. Las aserciones leen el servidor del combate. Todos los guardados de entrada quedaron intactos.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Biglia contra Doble Patada: espera al primer golpe y sube Defensa +1 una sola vez tras el segundo | Pasa | Pasa |
| Biglia con Maduración: Defensa +2 | Pasa | Pasa |
| Biglia con Rumia: +1 al comerla y +1 al masticarla al final del turno siguiente (comida forzada) | Pasa | Pasa |
| Maranga con Rumia contra Pistola Agua: Def. Esp. +1 y luego +2 | Pasa | Pasa |
| Seguro Debilidad en Rattata contra Movimiento Sísmico (Lucha, daño fijo): se conserva sin subidas | Pasa | Pasa |
| Seguro Debilidad en Rattata contra Golpe Kárate: se consume, Ataque y At. Esp. +2 | Pasa | Pasa |

El corte por debilitamiento usa los PS del portador al reaccionar. Un movimiento múltiple que acaba antes de lo previsto (fallo por precisión en cada golpe, el atacante debilitado o dormido) no come la baya. Showdown sí la come tras el movimiento. Es un caso marginal que queda documentado.
## Obtención real en campo (fase 3 del relevo Gen5 112)

Runtime `a08b7b0` (`gen5-fase2.exe`, `cache-fase2`). Herramientas en `tools/campo` y ejecuciones en `build-pokemon/qa-auditoria-combate/campo/runs`. Se partió de la partida de QA `g5it-v5-107/<edición>/sano-671`, en la Ruta 19 (zona 437). `situar.py` coloca al jugador junto a la bola visible del script 7001 (casilla 61,676, entidad 558 de `a/1/2/6`). Para ello reescribe la posición del bloque 0x19500 en los dos bancos y rehace sus CRC y los de la tabla. `dar.py` copia el paquete y cambia solo el objeto de ese script (orden `0x28` con `0x800C`). Las semillas se probaron sobre el paquete 112 y los IDs 672 y 1023 sobre `g5it-v5-107/<edición>/v5-qa`, el único con alias por encima de 671. La recogida es la del juego: el jugador pulsa A ante la bola, aparece el mensaje y guarda desde el menú.

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida de Semilla Electro, Hierba, Bruma y Psique (663–666) con su nombre en el mensaje, y guardado | 4 de 4 | 4 de 4 |
| Recogida de 672 y 1023, y guardado | 2 de 2 | 2 de 2 |
| `bolsa.py`: cantidad 1 en el bolsillo de Objetos (semillas) o Botiquín (672 y 1023) de los dos bancos | 6 de 6 | 6 de 6 |
| Tras recargar, la bolsa muestra nombre, icono, cantidad y descripción de cada objeto | 6 de 6 | 6 de 6 |
| Dar la Semilla Electro recogida a Charizard desde la bolsa y guardar: `equipo.py` lee 663 en el equipo de los dos bancos y la semilla sale de la bolsa | Pasa | Pasa |
| Combate con ese Charizard (`trasplantar.py` lo lleva a la partida de combate `mov-plegaria-vital-solo`) contra un rival con Campo Eléctrico (645): Defensa +1, objeto 0 y consumido 663 | Pasa | Pasa |
| Terminar el combate y guardar en el campo: Charizard queda sin objeto en los dos bancos y la semilla no vuelve a la bolsa | Pasa | Pasa |

La bola 7002 (79,674) está en lo alto de un risco de altura 6 y no se alcanza desde la posición guardada: la altura se recalcula al cargar. La 7323 (85,687) funciona igual que la 7001. El caso de combate no emite la traza `terrain seed`, porque no lleva la variable de depuración. Las etapas y el consumo se leen del estado del servidor. Las hojas de capturas están en `campo/hoja-bolsa.png`, `hoja-medicinas.png` y `hoja-terminar.png`.

### Baya Lupu desde la bolsa

`tools/campo/lupu.ps1`. La Baya Lupu (662) se recogió de la bola 7001 sobre el paquete 112 y entró en el bolsillo de Bayas (0x18c98) de los dos bancos. El caso de uso válido parte de la partida guardada tras el combate de la semilla, con PP gastados, y recibe la baya con `meter.py`.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| PP llenos: «No tendría ningún efecto», la baya se conserva y los PP no cambian | Pasa | Pasa |
| Cancelar en «¿Restaurar qué movimiento?»: la baya se conserva | Pasa | Pasa |
| Uso válido en Conversión: «¡PP restaurados!» y «Ya no tienes Baya Lupu...»; 20 → 30 y 21 → 30 (tope) | Pasa | Pasa |
| Guardado y lectura de los dos bancos en los tres casos | Pasa | Pasa |

El paquete 112 se generó antes de corregir la descripción y muestra «Restablece 10 PP de un movimiento de un Pokémon.». El texto oficial llegará al regenerar el paquete con el launcher `4feed4d` o posterior.

## Gafa Protectora (fase 4 del relevo Gen5 112)

Runtime `6cdb637` (`gen5-gafa.exe`, `cache-gafa`, capacidad 113). Paquete `build-pokemon/qa-auditoria-combate/gafa/<edición>/paquete`, generado con `append-safety-goggles` sobre el 112: Gafa Protectora en el ID 672.

**Combate.** Plan `gafa/plan-gafa.json` (generado por `gafa/plan.py`), ejecuciones `gafa/r1` y `gafa/r2`, con `GEN5_BATTLE_ITEM_DEBUG=1`.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Tormenta de arena con Gafa: PS 40, traza `safety goggles mon 0 weather` | Pasa | Pasa |
| Tormenta de arena sin Gafa: PS 38 | Pasa | Pasa |
| Espora contra la Gafa: sin estado, traza `blocks powder move 147` | Pasa | Pasa |
| Espora sin Gafa: dormido | Pasa | Pasa |
| Espora contra la Gafa con Torpeza: dormido, la Gafa sigue equipada y sin traza | Pasa | Pasa |
| Arañazo contra un rival con Efecto Espora: sin estado, traza `blocks effect spore` | Pasa | Pasa |

El primer caso de Torpeza de Negro 2 pasó con un combate que no llegó a empezar. Se endurecieron sus expectativas y se repitió. `pokemon-qa-combate.py` ahora rechaza un caso con trazas ausentes y sin estado de combate.

**Campo.** `tools/campo/gafa.ps1` (pasos `recoger`, `ver` y `dar`).

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida en la bola 7001 de la Ruta 19 y guardado: 672 en el hueco 8 del bolsillo de Objetos (0x18420) de los dos bancos | Pasa | Pasa |
| Tras recargar, la bolsa muestra «Gafa Protectora», su icono, «x 1» y la descripción completa | Pasa | Pasa |
| Darla a Charizard desde la bolsa y guardar: `equipo.py` lee 672 en los dos bancos y la bolsa queda sin ella | Pasa | Pasa |

Hoja de capturas: `campo/hoja-gafa.png`.

**Aleatorización.** `generate ... chaos` con `WL_BASE_PATCH` al paquete de la Gafa y `WL_RAND_EXPANSION=1`, semillas `relevo-gafa-1` a `-8` en Negro 2 y `-1`, `-2` en Blanco 2, en `gafa/aleatorio`. Cada semilla generada dos veces dio el mismo parche. Aplicado sobre la ROM en memoria, en las ocho semillas de Negro 2 la Gafa salió 6 veces en el suelo, 4 en objetos equipados de salvajes y ninguna en tiendas. Las tiendas la excluyen, igual que a las semillas, hasta que se decida su precio.

**Regresiones con `gen5-gafa.exe`.** `plan-semillas-g112` 16/16 y `plan-fase2-equipables` 12/12, en `gafa/regresion-*`. CTest 5/5 y `cargo test held_items` 5/5.

Sin caso propio todavía: Polvo Ira en dobles (la lógica está en `bait_target` pero falta una partida doble sobre este paquete), Gas Reactivo (habilidad 256, fuera del byte de datos personales que edita el plan) y Truco o Desarme.

## Chaleco Asalto (fase 5 del relevo Gen5 112)

Runtime `dd4bf2b` (`gen5-chaleco.exe`, `cache-chaleco`, capacidad 114, con `gen5 update` por los ganchos nuevos). Paquete `chaleco/<edición>/paquete`, generado con `append-competitive ... 673 competitivos/iconos assault-vest` sobre el de la Gafa.

**Combate.** Plan `chaleco/plan-chaleco.json` (de `chaleco/plan.py`), ejecución final `chaleco/r4`.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Pistola Agua del rival contra el Chaleco: traza `ratio 4096 -> 6144` y el objeto se conserva | Pasa | Pasa |
| Pistola Agua sin Chaleco: sin traza | Pasa | Pasa |
| Placaje (físico) contra el Chaleco: sin traza de Def. Esp. | Pasa | Pasa |
| Solo Salpicadura con Chaleco: queda bloqueada, usa Forcejeo y los PP siguen en 5/5 | Pasa | Pasa |
| Salpicadura y Arañazo con Chaleco: el jugador elige Salpicadura, sale el aviso y luego usa Arañazo (PP 5 y 34) | Pasa | Pasa |
| Chaleco con Torpeza: Salpicadura se usa (PP 4) y no hay traza | Pasa | Pasa |

En `r1` el mismo Pistola Agua quitó 2 PS con Chaleco y 4 sin él. Las estadísticas del rival cambian entre ejecuciones, así que los PS no son una expectativa fija; el multiplicador sí. La hoja `chaleco/hoja-mixto.png` muestra el aviso en Blanco 2.

**Campo.** `tools/campo/objeto.ps1 -Id 673 -Paquete chaleco -Gen5 gen5-chaleco.exe -CacheDir cache-chaleco`, pasos `recoger`, `ver` y `dar`.

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida en la bola 7001 y guardado: 673 en el hueco 8 de Objetos de los dos bancos | Pasa | Pasa |
| Tras recargar, la bolsa muestra «Chaleco Asalto», su icono, «x 1» y la descripción | Pasa | Pasa |
| Dárselo a Charizard desde la bolsa y guardar: 673 equipado en los dos bancos y fuera de la bolsa | Pasa | Pasa |

Hoja: `campo/hoja-chaleco.png`.

**Aleatorización.** Seis semillas `relevo-chaleco-N` por edición en `chaleco/aleatorio`, Caos con `WL_RAND_EXPANSION=1`. El Chaleco salió 10 veces en el suelo, 6 en salvajes y ninguna en tiendas en cada edición. Repetir una semilla da el mismo parche.

**Regresiones con `gen5-chaleco.exe`.** Gafa 12/12, fase 2 12/12 y semillas 16/16. `b2-semilla-psique` necesitó una repetición porque su primer combate no empezó. CTest 5/5 y `cargo test held_items` 5/5.

## Botas Gruesas (fase 5 del relevo Gen5 112)

Runtime `4ee322a` (`gen5-botas.exe`, `cache-botas`, capacidad 115, con `gen5 update` por el cambio del análisis y los ganchos de ov169). Paquete `botas/<edición>/paquete`, generado con `append-competitive ... 674 competitivos/iconos heavy-duty-boots` sobre el del Chaleco.

**Combate.** Plan `botas/plan-botas.json` (de `botas/plan.py`), ejecución final `botas/r3`. Turno 1: el rival, más rápido, coloca la trampa mientras el jugador usa Salpicadura. Turno 2: el jugador cambia al segundo Pokémon, que entra sobre la trampa. Se comprueba al final del turno 2.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Trampa Rocas con Botas: PS intactos (40), traza `ignore StealthRock` y el objeto se conserva | Pasa | Pasa |
| Trampa Rocas sin Botas: 20 PS y sin traza | Pasa | Pasa |
| Púas con Botas (Blastoise): PS intactos y traza `ignore Spikes` | Pasa | Pasa |
| Púas sin Botas: 35 PS y sin traza | Pasa | Pasa |
| Púas Tóxicas con Botas: sin estado y traza `ignore ToxicSpikes` | Pasa | Pasa |
| Púas Tóxicas con Botas en Venusaur (Veneno): absorbe las púas, sin estado y sin traza | Pasa | Pasa |
| Trampa Rocas con Botas y Torpeza: 20 PS, el objeto se conserva y sin traza | Pasa | Pasa |

**Campo.** `tools/campo/objeto.ps1 -Id 674 -Paquete botas -Gen5 gen5-botas.exe -CacheDir cache-botas`, pasos `recoger`, `ver -Abajo 9` y `dar -Abajo 9`.

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida en la bola 7001 y guardado: 674 en la bolsa de los dos bancos | Pasa | Pasa |
| Tras recargar, la bolsa muestra «Botas Gruesas», su icono, «x 1» y la descripción | Pasa | Pasa |
| Dárselas a Charizard desde la bolsa y guardar: 674 equipado en los dos bancos y fuera de la bolsa | Pasa | Pasa |

Hoja: `campo/hoja-botas.png`.

**Aleatorización.** Seis semillas `relevo-botas-N` por edición en `botas/aleatorio`, Caos con `WL_RAND_EXPANSION=1` y `WL_BASE_PATCH` absoluto, con `qa-randomizer-relevo/bin/wl_pokemon_rand.exe`. Las Botas salieron 8 veces en el suelo, 5 en salvajes y ninguna en tiendas en cada edición; el Chaleco, 3, 7 y 0. Cada generación es determinista.

**Regresiones con `gen5-botas.exe`.** Gafa 12/12, Chaleco 12/12, semillas 16/16, fase 2 12/12, clima y prioridad 8/8, lote 106 8/8. `b2-chaleco-fisico` y `b2-chaleco-estado` necesitaron una repetición porque su primer combate no empezó. CTest 5/5 y `cargo test held_items` 6/6.

## Capa Furtiva (fase 5 del relevo Gen5 112)

Runtime `7b27ec4` (`gen5-capa.exe`, `cache-capa`, capacidad 116, con `gen5 update` por los ganchos nuevos). Paquete `capa/<edición>/paquete`, generado con `append-competitive ... 675 competitivos/iconos covert-cloak` sobre el de las Botas.

**Combate.** Plan `capa/plan-capa.json` (de `capa/plan.py`), ejecución final `capa/r2`. Dos turnos; el rival ataca y el jugador usa Salpicadura. El plan fuerza al 100 % el efecto secundario de Golpe Cuerpo, Burbuja y Golpe Cabeza; Golpe Cabeza lleva prioridad +1 para que el rival ataque antes. Se comprueba al final del turno 2.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Golpe Cuerpo contra la Capa: sin estado, traza `blocks Condition` y el objeto se conserva | Pasa | Pasa |
| Golpe Cuerpo sin Capa: paralizado y sin traza | Pasa | Pasa |
| Burbuja contra la Capa: Velocidad intacta y traza `blocks StatChange` | Pasa | Pasa |
| Burbuja sin Capa: Velocidad −2 tras dos golpes | Pasa | Pasa |
| Golpe Cabeza contra la Capa: Salpicadura se usa los dos turnos (PP 3) y traza `blocks Flinch` | Pasa | Pasa |
| Golpe Cabeza sin Capa: retrocede los dos turnos (PP 5) | Pasa | Pasa |
| Placaje con Toque Tóxico contra la Capa: sin estado y traza `blocks PoisonTouch` | Pasa | Pasa |
| Golpe Cuerpo contra la Capa con Torpeza: paralizado y sin traza | Pasa | Pasa |

**Campo.** `tools/campo/objeto.ps1 -Id 675 -Paquete capa -Gen5 gen5-capa.exe -CacheDir cache-capa`, pasos `recoger`, `ver -Abajo 9` y `dar -Abajo 9`.

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida en la bola 7001 y guardado: 675 en la bolsa de los dos bancos | Pasa | Pasa |
| Tras recargar, la bolsa muestra «Capa Furtiva», el icono del donante, «x 1» y la descripción | Pasa | Pasa |
| Dársela a Charizard desde la bolsa y guardar: 675 equipado en los dos bancos y fuera de la bolsa | Pasa | Pasa |

Hoja: `campo/hoja-capa.png`.

**Aleatorización.** Seis semillas `relevo-capa-N` por edición en `capa/aleatorio`, como las de las Botas. La Capa salió 7 veces en el suelo, 2 en salvajes y ninguna en tiendas en cada edición; las Botas, 4, 3 y 0. Cada generación es determinista.

**Regresiones con `gen5-capa.exe`.** Gafa 12/12, Chaleco 12/12, Botas 14/14, semillas 16/16, fase 2 12/12, clima y prioridad 8/8, lote 106 8/8. CTest 5/5 y `cargo test held_items` 7/7.

## Amuleto Puro (fase 5 del relevo Gen5 112)

Runtime `d3c750d` (`gen5-amuleto.exe`, `cache-amuleto`, capacidad 117, con `gen5 update`). Paquete `amuleto/<edición>/paquete`, generado con `append-competitive ... 676 competitivos/iconos clear-amulet` sobre el de la Capa.

**Combate.** Plan `amuleto/plan-amuleto.json` (de `amuleto/plan.py`), ejecución `amuleto/r1`. Dos turnos; el jugador usa Salpicadura. Se comprueba al final del turno 2.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Gruñido contra el Amuleto: Ataque intacto, traza `refuses stat change -1 from mon 12` y el objeto se conserva | Pasa | Pasa |
| Gruñido sin Amuleto: Ataque −2 | Pasa | Pasa |
| Burbuja al 100 % contra el Amuleto: Velocidad intacta | Pasa | Pasa |
| Intimidación al entrar contra el Amuleto: Ataque intacto | Pasa | Pasa |
| Intimidación sin Amuleto: Ataque −1 | Pasa | Pasa |
| Gruñido contra el Amuleto con Torpeza: Ataque −2 y sin traza | Pasa | Pasa |

En Blanco 2, tras el Gruñido rechazado sale «¡Las características de … no bajan!» (`amuleto/hoja-mensaje.png`).

**Campo.** `tools/campo/objeto.ps1 -Id 676 -Paquete amuleto -Gen5 gen5-amuleto.exe -CacheDir cache-amuleto`, pasos `recoger`, `ver -Abajo 9` y `dar -Abajo 9`: recogida y guardado, bolsa con nombre, icono del donante y descripción, y equiparlo a Charizard y guardar, en las dos ediciones. Hoja: `campo/hoja-amuleto.png`.

**Aleatorización.** Seis semillas `relevo-amuleto-N` por edición en `amuleto/aleatorio`. El Amuleto salió 14 veces en el suelo, 8 en salvajes y ninguna en tiendas en cada edición; la Capa, 6, 5 y 0. Cada generación es determinista.

**Regresiones con `gen5-amuleto.exe`.** Gafa 12/12, Chaleco 12/12, Botas 14/14, Capa 16/16, semillas 16/16, fase 2 12/12, clima y prioridad 8/8, lote 106 8/8. CTest 5/5 y `cargo test held_items` 8/8.

## Hierba Copia, Dado Trucado, Guante de Boxeo, Espray Bucal, Paracontacto y Servicio Raro (fase 5 del relevo Gen5 112)

Cada objeto tiene su carpeta en `build-pokemon/qa-auditoria-combate`, con `plan.py`, el plan JSON, las ejecuciones, `aleatorio` y el paquete en `<edición>/paquete`. Cada paquete se genera con `append-competitive` sobre el anterior. En todos los planes el rival es Patrat o Purrloin, el jugador lleva el objeto y se comprueba con trazas de `GEN5_BATTLE_ITEM_DEBUG=1` y el estado del combate.

| Objeto | Runtime y caché | Casos | Negro 2 | Blanco 2 |
| --- | --- | --- | --- | --- |
| Hierba Copia (677) | `gen5-hierba.exe`, `cache-hierba` | Aullido rival: copia +1 Ataque y se consume; Danza Espada: +2; sin Hierba; con Torpeza | 4/4 | 4/4 |
| Dado Trucado (678) | `gen5-dado.exe`, `cache-dado` | Ataque Furia y Semilladora: 4 o 5 golpes; sin Dado; Torpeza; Encadenado (5→5); Doble Patada (2→2); Triple Patada (3→3) | 7/7 | 7/7 |
| Guante de Boxeo (679) | `gen5-guante.exe`, `cache-guante` | Megapuño contra Piel Tosca: sin daño de contacto y potencia ×1,1; sin Guante: −5 PS; Placaje con Guante: −5 PS; Torpeza: −5 PS | 4/4 | 4/4 |
| Espray Bucal (680) | `gen5-espray.exe`, `cache-espray` | Gruñido y Vozarrón: +1 At. Esp. y consumo; sin Espray; Placaje; Torpeza | 5/5 | 5/5 |
| Paracontacto (681) | `gen5-servicio.exe`, `cache-paracontacto` | Placaje y Megapuño contra Piel Tosca: sin daño; sin objeto: −5 PS; Burbuja: sin traza; Torpeza: −5 PS | 5/5 | 5/5 |
| Servicio Raro (682) | `gen5-servicio.exe`, `cache-paracontacto` | Espacio Raro propio o del rival: −1 Velocidad y consumo; sin objeto; sin Espacio Raro; Torpeza | 5/5 | 5/5 |

**En pantalla.**
- `dado/hoja-golpes.png`: «N.º de golpes: 5.» con y sin Dado en Negro 2, cuyo valor nativo ya era 5. En Blanco 2, «N.º de golpes: 4.» con Dado y «3.» sin él.
- `hierba/hoja-copia.png`: «¡El Ataque de Ferroseed ha subido!» tras el Aullido rival.
- `espray/hoja-subida.png`: el Gruñido y después «¡El Ataque Especial de Ferroseed ha subido!», en las dos ediciones.

**Campo.** `tools/campo/objeto.ps1 -Id <ID> -Paquete <carpeta>`, pasos `recoger`, `ver -Abajo 9` y `dar -Abajo 9`. Para los seis, en las dos ediciones: recogida y guardado, bolsa con nombre, icono y descripción, y equiparlo a Charizard y guardar. Hojas: `campo/hoja-hierba.png`, `hoja-dado.png`, `hoja-dado-texto.png` (texto oficial final), `hoja-guante.png`, `hoja-espray.png`, `hoja-paracontacto.png` y `hoja-servicio.png`.

**Aleatorización.** Seis semillas `relevo-<carpeta>-N` por edición, deterministas. Apariciones del objeto nuevo en suelo, salvajes y tiendas, iguales en las dos ediciones:

| Objeto | Suelo | Salvajes | Tiendas |
| --- | ---: | ---: | ---: |
| Hierba Copia | 4 | 5 | 0 |
| Dado Trucado | 8 | 2 | 0 |
| Guante de Boxeo | 7 | 3 | 0 |
| Espray Bucal | 5 | 2 | 0 |
| Paracontacto | 7 | 2 | 0 |
| Servicio Raro | 6 | 7 | 0 |

**Regresiones.**
- `gen5-hierba.exe`: los nueve planes anteriores, 110/110.
- `gen5-dado.exe`: más Hierba, 118/118.
- `gen5-guante.exe`: 131/132. `w2-semilla-campo-en-turno` no llegó a empezar el combate; se repitió en la batería final.
- Final con `gen5-servicio.exe` y `cache-paracontacto`: 170/170 (los once planes de objetos y los cuatro generales).
- CTest 5/5 y `cargo test held_items` 12/12.

## Seguro Fallo, Nerviosfera, Cubresuelos, Baya Hibis, Parasol Multiuso y Escudo Habilidad (fase 5 del relevo Gen5 112)

Misma estructura que el lote anterior: carpeta por objeto en `build-pokemon/qa-auditoria-combate`, paquetes encadenados de 683 a 688 con `append-competitive`, y trazas de `GEN5_BATTLE_ITEM_DEBUG=1` (más `GEN5_BATTLE_ABILITY_DEBUG=1` para el Cubresuelos).

| Objeto | Casos | Negro 2 | Blanco 2 |
| --- | --- | --- | --- |
| Seguro Fallo (683) | Fallo por precisión: +2 Velocidad y consumo; acierto; sin objeto; Torpeza. Planes extra: Fisura (fallo de OHKO) y movimiento de varios golpes | 4/4 | 4/4 |
| Nerviosfera (684) | Intimidación: +1 Velocidad y consumo; con Cuerpo Puro; sin Intimidación; sin objeto; Torpeza | 5/5 | 5/5 |
| Cubresuelos (685) | Electrogénesis y Campo Eléctrico: 8 turnos; sin objeto: 5; Torpeza: 5 | 5/5 | 5/5 |
| Baya Hibis (686) | Hada supereficaz: daño reducido y consumo; Hada neutro: no se usa; Baya Caoca contra Hada: no se usa; Torpeza | 4/4 | 4/4 |
| Parasol Multiuso (687) | Sol con Sequía: Ascuas recibido sin ×1,5; Ascuas del portador sin cambio; sin objeto; Torpeza | 4/4 | 4/4 |
| Escudo Habilidad (688) | Abatidoras, Intercambio y Bilis bloqueados; sin objeto: cambian; Escudo con Torpeza: sigue bloqueando | 6/6 | 6/6 |

**Campo.** `tools/campo/objeto.ps1`, pasos `recoger`, `ver -Abajo 9` y `dar -Abajo 9`, en las dos ediciones: recogida y guardado, bolsa con nombre, icono y descripción, y equiparlo y guardar. La Baya Hibis se mira en el bolsillo de bayas (`bolsa-bayas.touches`). Hojas: `campo/hoja-seguro.png`, `hoja-nerviosfera.png`, `hoja-cubresuelos.png`, `hoja-hibis.png`, `hoja-parasol.png` y `hoja-escudo.png`.

**Aleatorización.** Seis semillas `relevo-<carpeta>-N` por edición, deterministas. Apariciones iguales en las dos ediciones:

| Objeto | Suelo | Salvajes | Tiendas |
| --- | ---: | ---: | ---: |
| Seguro Fallo | 5 | 7 | 0 |
| Nerviosfera | 7 | 2 | 0 |
| Cubresuelos | 5 | 3 | 0 |
| Baya Hibis | 7 | 8 | 0 |
| Parasol Multiuso | 9 | 5 | 0 |
| Escudo Habilidad | 7 | 4 | 0 |

**Regresión final** con `gen5-escudo.exe` (runtime `a0317a9`, sin Mochila Escape) y `cache-mochila`, 21 planes: 226/228 en la tanda conjunta; los dos casos restantes (`w2-fase2-maranga-rumia` y `w2-sin-servicio`, sin estado de combate por carga) pasan repetidos solos, 228/228. CTest 5/5 y `cargo test held_items` 14/14.

## Objetos evolutivos 689–705 (fase 5 del relevo Gen5 112)

Paquete en `build-pokemon/qa-auditoria-combate/evolutivos/<edición>/paquete`, sobre el 688, con `append-evolution` y los iconos de `evolutivos/iconos`. Los iconos salen de Boundless v1.0.4 con `tools/pokemon-extraer-iconos-candidatos.py`, que comprueba las huellas de `candidatos-boundless.jsonl`.

**Tabla de evoluciones.** `py -3 tools/pokemon-evoluciones.py <rom> <paquete> <especies>` antes y después del lote, en las dos ediciones. Cada especie lleva el método y el ID esperados, y las evoluciones previas (Scyther → Scizor, el intercambio de Kadabra) siguen igual.

**Campo.** `tools/campo/objeto.ps1 -Paso recoger` y después `tools/campo/evolucion.ps1`, que da al Charizard de la copia de QA una evolución con el objeto (`tools/campo/evo-qa.py`, solo QA), lo usa desde la bolsa, deja correr la evolución y guarda.

| Objeto | Prueba | Negro 2 | Blanco 2 |
| --- | --- | --- | --- |
| Manzana Ácida (690) | Recogida, bolsa con icono y texto, «Usar», evolución a Flapple (947), objeto gastado y guardado | PASS | PASS |
| Cordón Unión (702) | Lo mismo, hacia Alakazam (65) | PASS | PASS |
| Manzana Ácida con la evolución puesta para la Manzana Dulce | «NO APTO» en la lista y «No tendría ningún efecto.»; Charizard y la manzana siguen igual | PASS | PASS |

Hoja: `campo/hoja-evolutivos.png`. Sin prueba en campo: los métodos equipados (19, 20 y 6).

**Aleatorización.** Seis semillas `relevo-evolutivos-N` por edición, deterministas. Los 17 salen en el suelo y en salvajes, iguales en las dos ediciones, y ninguno en tiendas. La Energía Potenciadora tampoco (antes, 6 en tiendas). La Galleta Yantra (640, 350 ₽) sigue en tiendas.

CTest 5/5.

## Chapa Dorada (706, Gen5 130)

Runtime `17f4c60`, copiado como `build-pokemon/qa-auditoria-combate/gen5-chapa.exe` (`expansion: 130`). Paquete en `chapa/<edición>/paquete`, sobre el de los evolutivos, con `append-gold-cap` y los iconos de `chapa/iconos`. Rust: 20 pruebas de `items` (tipo 0x48 válido con el mensaje 29, 0x49 no). CTest 5/5 (capacidad 130 para el tipo 0x48; `kGoldBottleCapKind` válido y el siguiente no).

**Campo.** `tools/campo/objeto.ps1 -Id 706 -Paquete chapa -Paso recoger` y después `tools/campo/usar.ps1 -Id 706 -Paquete chapa -Abajo 3 -Bolsillo 1`, con la caché `cache-mochila`. El Charizard de la copia de QA tiene nivel 4; la prueba positiva lo pone antes a nivel 60 con `-Nivel 60 -Experiencia 216000`.

| Prueba | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida en la bola 7001: una unidad en el Botiquín, en los dos bancos | PASS | PASS |
| Nivel 4: «No tendría ningún efecto.»; valores individuales iguales y la chapa sigue en la bolsa | PASS (1/20/2/0/10/5) | PASS (10/14/24/26/4/29) |
| Nivel 60: «¡Ferroseed ha completado el Entrenamiento Extremo!»; los seis a 31, PS máximos 19 → 182, chapa gastada, suma del Pokémon correcta y guardado | PASS | PASS |

Runs `20261204-180014-chapa-negativo-*` y `20261204-175937-chapa-positivo-*` / `20261204-175953-chapa-positivo-*`. Sin caso propio: nivel 50 o más con los seis ya a 31 (lo cubre la prueba de Rust del efecto).

**Aleatorización.** Las semillas `relevo-chapa-N` se generaron por error con un `wl_pokemon_rand.exe` antiguo de `build-pokemon/` (el de la compilación está en `build-pokemon/qa-randomizer-relevo/bin/`) y no cuentan. Con el binario correcto, en las semillas `relevo-fosiles-N` (sección de los fósiles), la 706 sale 5 veces en el suelo y 5 en salvajes por edición, y ninguna en tiendas (precio 0).

## Fósiles 707–712 (fase 5 del relevo Gen5 112)

Paquete en `build-pokemon/qa-auditoria-combate/fosiles/<edición>/paquete`, sobre el de la Chapa Dorada, con `append-fossils`. El guion 1253 es idéntico en las dos ediciones españolas y coincide con la descompilación (`global_10280.s`).

**Campo.** `tools/campo/fosil.ps1` parte del estado de la bola 7001, pone los fósiles en la bolsa y convierte la bola en la investigadora (guion 10280, actor 6). Runtime `gen5-chapa.exe`, caché `cache-mochila`.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Solo Fósil Mandíbula: sin menú, «¡Es un Tyrunt!», Tyrunt (802) en el equipo con sus movimientos, fósil gastado y guardado | PASS | PASS |
| Mandíbula, Aleta, Ornitofósil y Dracofósil: lista con los tres primeros, segundo menú con el Dracofósil; Dracozolt (986), Ornitofósil y Dracofósil gastados, Mandíbula y Aleta intactos | PASS | PASS |
| Ictiofósil y Plesiofósil (uno solo en la lista): segundo menú directo; Arctovish (989), los dos gastados | PASS | PASS |
| Ornitofósil sin mitad de abajo: «¡Si tienes un fósil, tráemelo!»; nada gastado | PASS | PASS |
| Mandíbula, Ornitofósil y Dracofósil, «Salir» en el segundo menú: «¿Seguro que no?»; nada gastado | PASS | PASS |
| Ornitofósil y Dracofósil con el equipo lleno (`equipo-qa.py`, seis miembros): «Ah, vaya. Veo que ya tienes…», los dos fósiles gastados y guardado; con un hueco libre (cinco miembros), al hablar otra vez «¡Es un Dracozolt!» y «ha obtenido un Dracozolt» (la pareja guardada como 0xFF00 + n). El guardado de esta segunda parte no se hizo: las A abrieron el teclado del mote | PASS | sin probar |
Sin caso propio: Dracovish y Arctozolt (mismo código que las otras dos parejas) y el Fósil Aleta (mismo camino que el de Mandíbula).

**Aleatorización.** Seis semillas `relevo-fosiles-N` por edición, con `build-pokemon/qa-randomizer-relevo/bin/wl_pokemon_rand.exe`. Suelo/salvajes/tiendas por edición, iguales en las dos: 706 5/5/0, 707 7/5/0, 708 2/5/0, 709 7/6/0, 710 5/3/0, 711 7/6/0, 712 4/4/0. Ninguno en tiendas (precio 0). Se conservan los `.json`; los `.g5rp` se regeneran con la misma orden.

CTest 5/5.

## Ente Ball 713 (Gen5 131)

Runtime `gen5-ente.exe` (Gen5 131, con `GEN5_QA_BALL_CATCH`), caché `cache-ente` (recompilada con `gen5 update`). Paquete en `ente/<edición>/paquete`, sobre el de los fósiles, con `append-beast-ball`. Encuentros de la Ruta 19 (zona 437, tabla 128) cambiados con `salvajes-qa.py` al nivel 30; estado `20261125-130924-<ed>-guardar-en-ruta19` con sus Poké Balls cambiadas por Ente Balls (`bolsa-cambiar.py`). Rust: 234 pruebas (tipo 0x49 válido, 0x4a no; ×5 para Ultraentes, ×0,1 para Necrozma, Magearna y nativos). CTest 5/5 (capacidad 131; tipo 0x49 solo con la Poké Ball de donante).

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Bolsa de combate: la Ente Ball sale en Poké Balls con su nombre y texto | PASS | PASS |
| Contra Nihilego: traza `beast ball 713 species 899 modifier 0x5000` | PASS | PASS |
| Contra Patrat: traza `modifier 0x19a`; sin forzar, se escapa | PASS | — |
| Patrat capturado (forzado con `GEN5_QA_BALL_CATCH`): registro en la Pokédex, al equipo y guardado; la ball guardada es la 4 (Poké Ball) | PASS | PASS |
| Capturar una especie de la expansión (Nihilego, Chespin) | FAIL previo | FAIL previo |

El último caso falla igual con una Poké Ball y el paquete de los fósiles (Nihilego en Negro 2): no lo causa la Ente Ball. Pantalla de error tras «Los datos de…».

**Paquete.** Comparado archivo a archivo con el de los fósiles (`comparar_g5rp.py` de la sesión): cabecera igual y solo cambian los archivos 349 (textos), 371 (datos de objetos) y 575, los tres en huecos recuperados. 54 343 508 bytes frente a 236 479 816.

## Captura y registro ampliado (Gen5 132)

Prueba real en los dos ports españoles. Casos en `build-pokemon/qa-auditoria-combate/campo/runs`, runtime `79cc5b6`, cachés `cache-captura-p0`, paquete de Ente Ball y copias de Ruta 19. `GEN5_QA_BALL_CATCH=1` garantiza la captura en las pruebas positivas. `GEN5_DEX_DEBUG=1` registra consultas, altas y huellas. Los controles validan el guardado y el resultado del juego. En la huida se usó la mecánica normal.

| Caso | Resultado compartido en Negro 2 y Blanco 2 | Evidencia (`*-pokemon-*`) |
| --- | --- | --- |
| Patrat nuevo y recaptura | Ficha estándar la primera vez, mote directamente la segunda. Dos capturas confirmadas por especie y CRC del equipo. | `captura-nativo-p0`, `nativo-recaptura-p0` |
| Nihilego nuevo con Ente Ball | Multiplicador 0x5000, ficha «Registro de Pokédex completo», equipo y dos bancos con visto y capturado. | `captura-registro-p0`, captura en `frame-14000.png` en Negro 2 |
| Cerrar, recargar y capturar otro Nihilego | El runtime consulta capturado `true` antes de marcar. El ejemplar nuevo se guarda en la plaza 3. Se conserva G5D1 al guardar otra vez. | `captura-recarga-p0`, `recaptura-ub-p0` |
| Nihilego visto sin capturarlo | Visto 1 y capturado 0 en los dos bancos. Negro 2 necesitó pulsaciones más tardías para guardar. | `huida-guardada-p0` en Negro 2, `huida-p0` en Blanco 2 |
| Pecharunt y equipo lleno | El equipo se mantiene en seis. Pecharunt, interno 1131, aparece en caja 1 plaza 1 con CRC, visto y capturado válidos en ambos bancos. Con el acceso nacional ya habilitado, la primera ficha muestra 1025. | `captura-limite-pc-p0`, `captura-nacional-p0`, `frame-14000.png` |
| Lycanroc Nocturno | Forma 1 en la ficha y en el equipo. Visto y capturado en las filas 851 y 1297. El intento con Flabébé produjo forma 0 y se contó solo como prueba de especie base. | `captura-lycanroc-p0`, `captura-forma-p0` |
| Rattata de Alola y Mega-Charizard X | Formas 1 en los guardados de las dos ediciones. Filas 1138 y 1133 con visto y capturado. | `captura-alola-p0`, `captura-mega-p0` |
| Bisharp con y sin Distintivo Líder | Ambos suben de 50 a 51. Con 703 se convierte en Kingambit, gasta el objeto y registra 1089. Sin 703 sigue siendo Bisharp. El Caramelo Raro se consume en ambos casos. | `distintivo-703`, `distintivo-0` |

La prueba unitaria de G5D1 cubre el último byte del cierre, los dos mapas, un registro caducado o dañado y un espacio ocupado por datos externos. Rust 235 + 3 aprobadas y 6 ignoradas. CTest 5/5, incluida la prueba del adaptador que rechaza Gen5 131 y abre el mismo manifiesto con 132. La semilla `captura-regresion` (balanced) se generó dos veces por edición: parches idénticos dentro de cada edición, manifiesto con capacidad 132, escaneo sin OHKO, Metrónomo ni Superguarda en las categorías filtradas.

Para reproducir el recorrido, usar `tools/campo/salvajes-qa.py` con zona 437 y los índices de especie y forma anteriores, seguido de `tools/campo/captura.ps1 -CacheDir cache-captura-p0 -Gen5 gen5-captura-pokedex.exe`. Para leer el resultado, `py -3 tools/campo/pokedex-qa.py <save.bin> <fila> --esperado capturado` y `py -3 tools/pokemon-qa-guardado.py <save.bin> --caja 1 --plaza 1 --especie 1131`. `pokedex-p0/nacional-fixture.py` habilita el acceso nacional en una copia de QA y actualiza CRC. Las copias y evidencias quedan fuera de Git.

Queda pendiente acceder a las especies modernas desde la lista nacional y sus filtros, así como sus descripciones, huellas propias y medidas. No hay recorrido de la campaña ni migración de un guardado con historial de captura fuera de la pareja de fixtures comprobados.

El 05/12 se reabrió la Pokédex regional a partir del guardado de la recaptura. `pokedex-consulta-nativa-pokemon-*`, fotograma 6500, muestra a Patrat como capturado en ambas ediciones. La prueba unitaria de G5D1 cubre el salto del contador nativo de `0xffffffff` a `0`.

## Néctares de Oricorio (Gen5 133)

Caso de uso real en Negro 2 y Blanco 2 con copias de la Ruta 19. Para crear el equipo y llenar el Botiquín en los controles se usó `nectares/nectar-fixture.py` de QA. El juego ejecutó la selección, el uso, el cambio de forma y el guardado. Las pruebas `nectar-{rojo,amarillo,rosa,violeta}` verifican formas 0–3, consumo de una unidad y CRC en los dos bancos. `control-nectar-{igual,incompatible,cancelar}` conserva forma y cantidad tras cancelar, seleccionar la misma forma o intentar usarlo sobre Ferroseed.

La semilla `nectar-regresion` (balanced) se generó por duplicado en ambas ediciones. Requiere capacidad 133. Una bola de la copia de QA se vinculó al guion `7150`, que la semilla había sorteado con el Néctar Rosa (716). El juego lo recoge y guarda en el Botiquín en `nectar-recogida-semilla`. En `nectar-semilla`, la forma Plácida recibe la habilidad 47 en Negro 2 y la 271 en Blanco 2, según su ranura, al usar el néctar. Ambos IDs pertenecen a la fila 1294 de la semilla. El guardado conserva la forma y el registro en G5D1, y `nectar-recarga` abre el equipo desde ese mismo guardado en un proceso nuevo.

El empaquetado inicial agotó el hueco disponible al final de Negro 2. El generador ahora reutiliza relleno comprobado entre archivos reubicados fuera del final lógico de la ROM original. Si mueve una copia completa que ya no tiene referencias, la retira del mismo G5RP. La prueba sintética verifica que no cambia un archivo vecino ni un rango protegido ajeno a la FAT. Los dos paquetes finales tienen 48.425.924 bytes cada uno.

Rust 236 + 3 aprobadas y 6 ignoradas con `--test-threads=1`. Una ejecución en paralelo terminó con `STATUS_ACCESS_VIOLATION`. La repetición en serie y las pruebas específicas de objetos pasaron. CTest 5/5. Los guardados y replays de campo quedan en `build-pokemon/qa-auditoria-combate/campo/runs`.

## Brazal y Corona Galanuez (Gen5 134)

Replays del 05/12 en los ports españoles. `galanuez/galanuez-fixture.py` prepara las copias con Slowpoke, forma e ítem. Se prueba el uso real desde la bolsa, el resultado de la evolución, el consumo y la recarga, con CRC en los dos bancos. El juego ejecuta su evolución nativa y el runtime selecciona la identidad regional. [Referencia oficial](https://swordshield.pokemon.com/es-es/expansionpass/pokemon/slowpoke/)

| Caso | Negro 2 y Blanco 2 |
| --- | --- |
| Brazal Galanuez (718) | Slowbro de Galar (`80/2`), habilidad 259, forma 1165 registrada, una unidad gastada. La recarga abre el equipo con la forma y la habilidad. |
| Corona Galanuez (719) | Slowking de Galar (`199/1`), habilidad 261, forma 1195 registrada, una unidad gastada. La recarga conserva los datos. |
| Brazal con Slowpoke de Kanto | Conserva `79/0` y una unidad. |
| Caramelo Raro desde nivel 36 | Slowpoke de Galar permanece `79/1` al nivel 37. Slowpoke de Kanto evoluciona al Slowbro original (`80/0`). |
| Cancelación sobre Slowpoke de Galar | Conserva `79/1` y el Brazal. |
| Recogida de la Corona en Randomlocke | Semilla `galanuez-regresion`, guion 7333 sorteado. La prueba vincula una bola accesible de una copia de QA a ese guion, recoge el objeto y comprueba la unidad en la bolsa de ambos bancos. |

La misma semilla produjo bytes idénticos en dos ejecuciones por edición, con manifiesto Gen5 134. Después de cambiar el asignador, `captura-regresion` regenerada con el paquete anterior de Ente Ball conserva exactamente el mismo SHA-256 en las dos ediciones. En el lote Galanuez cambian los archivos lógicos 349, 371 y 372. El paquete tiene 48.428.744 bytes por edición.

## Medidas de la ficha de captura (Gen5 135)

Ejecución de los dos ports españoles con `tools/campo/captura.ps1`, `cache-captura-p0` y copias de Ruta 19. `GEN5_QA_BALL_CATCH=1` garantiza la captura en esta prueba. Se revisó la imagen del fotograma 14000 en los dos juegos y la traza de selección de forma.

| Caso | Resultado visible en Negro 2 y Blanco 2 | Evidencia en `campo/runs` |
| --- | --- | --- |
| Patrat | Número regional 010, 0,5 m, 11,6 kg y texto original | `20261205-095735-captura-medidas-cierre-patrat-pokemon-*` |
| Pecharunt | Número nacional 1025 con Pokédex nacional habilitada, 0,3 m y 0,3 kg | `20261205-095946-captura-medidas-cierre-nacional-pokemon-*` |
| Lycanroc Nocturno | Sprite Nocturno, 1,1 m y 25,0 kg. La traza usa la fila 1297 en los dos bancos de texto | `20261205-095638-captura-medidas-forma-corregida-pokemon-*` |
| Lycanroc Nocturno con paquete anterior | Sprite Nocturno y marcadores de medida desconocida. La ficha termina sin error | `20261205-095852-captura-medidas-cierre-paquete-anterior-pokemon-*` |

En la prueba de datos de cada edición cambiaron solo el archivo lógico 349 y sus bancos 451 y 471. Los 733 mensajes originales de cada banco coinciden con el paquete previo. Los dos bancos incluyen 376 bases y 214 formas con datos, con 77 filas ampliadas vacías. Regenerar el paquete reproduce las mismas huellas del parche y sus archivos auxiliares. Una fila con una huella distinta se rechaza. La semilla con los nuevos bancos declara `minimumExpansion: 135`. El código recompiló una unidad y reutilizó 260 por edición.

Regresión automatizada en Gen5 `5a3d665`: Rust, 241 pruebas aprobadas y 6 ignoradas. Launcher, CTest 5 de 5.

## Cambio forzado de la Mochila Escape

Comparación con el intento de Claude en `build-pokemon/qa-auditoria-combate/mochila/ejecucion` de 04/12. Se recuperó su diff de runtime sobre `c92889d` y se cambió únicamente la detección de tablas del recompilador. Se generaron bibliotecas independientes en `cache-mochila-tabla`. Tras comprobar que `recomp.h` solo sumaba declaraciones, se reutilizaron 256 objetos de fuentes idénticas y se recompilaron las otras cinco unidades por edición.

En `mochila/ejecucion-tabla-confirmar` (05/12 10:17), Gruñido reduce Ataque de etapa 6 a 5 y abre la lista de sustitutos. Tras confirmar, Charizard tiene `position=null`, `item=0`, `consumed=689`. Pikachu ocupa `position=0` y el combate llega al final del turno. Se comprobó el sprite en pantalla y los guardados de prueba conservan sus bytes originales. La comprobación offline de ambas trazas queda en `resultados-semanticos-confirmacion.json`. Pasaron ambas ediciones al comprobar el consumo y la posición en la segunda entrada. El mensaje de retirada del prototipo sigue diciendo «Botón Escape».

Comando de repetición de la ruta positiva, desde el launcher con la caché y el binario indicados en el relevo.

```powershell
$q='build-pokemon/qa-auditoria-combate'
$env:GEN5_BATTLE_ITEM_DEBUG='1'
py -3 -B tools/pokemon-qa-combate.py "$q/mochila/plan-tabla-confirmar.json" --out "$q/mochila/repeticion-local" --cache "$q/cache-mochila-tabla" --gen5 "$q/gen5-mochila-tabla-qa.exe" --jobs 2 --case mochila-grunido
```

Controles del prototipo en `mochila/ejecucion-tabla-controles`. Ocho casos aprobados, cuatro por edición. Sin sustituto, sin bajada y con Torpeza, el objeto conserva 689, queda en el campo y el consumo permanece en cero. Hierba Blanca conserva su lógica nativa y restablece el Ataque tras Gruñido.

Regresión del runtime actual `d169e8e`. En `mochila/ejecucion-boton-135`, Placaje activa el Botón Escape 547, se consume y entra Pikachu en las dos ediciones. En `campo/runs/20261205-101943-captura-tabla-signed-lycanroc-pokemon-*`, ambas capturas conservan la forma Nocturna y muestran 1,1 m y 25,0 kg. Se revisó el fotograma 14000. Las bibliotecas recompilaron cinco unidades y reutilizaron 256 por edición. Los dos guardados del control de Botón Escape conservaron sus bytes originales.

## Mochila Escape (Gen5 136)

- `mochila/ejecucion-136-final` ejecutó diez casos semánticos, cinco por edición. Gruñido baja Ataque y consume 720. El sustituto entra y el cliente muestra «¡Se activó la Mochila Escape!». Sin compañero, sin bajada o con Torpeza, se conserva el objeto. Hierba Blanca conserva su efecto original. `mochila/ejecucion-136-checkpoint` repitió Gruñido y verificó la activación por Intimidación al entrar en ambos ports.
- `mochila/ejecucion-136-movimientos` confirma Lanzamiento con 720 y la regresión del Botón Escape 547 en las dos ediciones. El caso inicial de Última Palabra usaba el número oficial 575. En el catálogo ampliado su fila de ejecución es 616.
- La semilla `mochila-recogida-1` genera 720 en el guion 7288 en ambas ediciones. En una copia de QA se intercambia ese objeto con el guion 7333 accesible. `mochila-recogida-guardada-*` recoge una unidad con la acción nativa y la conserva en ambos bancos. `mochila-equipo-guardado-*` usa Dar desde la bolsa, vuelve a guardar y comprueba 720 en el Pokémon y cero unidades en la bolsa. `mochila-recarga-equipo-*` vuelve a cargar esa partida. Los datos se conservan idénticos al consultar el equipo.
- `mochila/ejecucion-136-consumo` parte del Pokémon que recibió la mochila en el juego. La copia de QA sitúa al jugador en hierba y añade un sustituto. Tras el cambio, la huida y el guardado nativo, ninguna de las dos plazas lleva el objeto. Se comprueba la integridad del equipo en ambos bancos. La ROM, el guardado original y la semilla sin modificaciones se mantienen en archivos separados.
- CTest 5 de 5, incluida la detección de capacidad 136 por el tipo G5IT `0x7a`. Rust 242 aprobadas en la batería habitual.

En `mochila/ejecucion-136-ultima-control`, la exclusión de la mochila pasa en las dos ediciones cuando la copia de QA añade las dos bajadas a la fila 616. La misma prueba con su fila de producción identifica un fallo del movimiento, con ambas etapas todavía en 6. Los resultados se registran por separado del cambio forzado y del Lanzamiento. [QA](QA_RELEVO_CLAUDE.md#última-palabra-y-mochila-escape)

### Activación de la Mochila Escape desde Gen5 135

El mismo backend que usa el selector del launcher activó el paquete 136 en copias de las dos ediciones. El comparador anterior rechazaba la fila 720 porque la potencia 50 de Lanzamiento se aparta de la de Piedra Eterna. La migración ahora exige exactamente ese valor e instala el mensaje 1005 en los bancos 17 y 19. Los controles con potencia 49 y candidato cruzado se rechazaron. Las tres huellas auxiliares coinciden tras activar y el paquete anterior conserva su SHA-256.

Los dos replays del paquete activado en mochila/ejecucion-136-activacion-validada muestran «¡Se activó la Mochila Escape!» y la pantalla de relevo en el fotograma 13800. El combate confirma objeto 720 consumido y sustituto en la plaza activa. El ensayo anterior omitía GEN5_BATTLE_ITEM_DEBUG y por eso no registró la línea de consumo que esperaba el auditor. Se verificaron CTest 5 de 5 y la compilación del launcher.

## Seis pruebas Rust dependientes del entorno

Las seis pruebas se mantienen como optativas. Las cuatro gráficas pasaron por separado en Windows. Las tres de ventanas crean un `EventLoop` cada una. En un único proceso, winit devuelve `RecreationAttempt` al crear el segundo. Cada caso pasa al ejecutarse en su propio proceso. La prueba de render de ajustes también requiere GPU y escribe las previsualizaciones en `target`.

Las dos pruebas de ROM pasaron con Negro 2 y Blanco 2 españoles al indicar `GEN5_QA_B2_ROM` y `GEN5_QA_W2_ROM`. Comprueban las firmas de arranque y opciones y la conservación del código original. Las rutas por defecto históricas siguen admitidas. [Comandos](BUILD.md#pruebas-que-requieren-rom-o-escritorio)

## Medidas de 60 formas nativas en Gen5 136

La preparación agrega las medidas de 60 formas de Gen V cuyas filas personales se movieron para permitir habilidades, movimientos y MT independientes. El extractor sigue los enlaces de forma del archivo a/0/9/7 y descifra su entrada original de los bancos 451 y 471. La asociación lleva la huella de la fila personal de la expansión. El recuento pasa de 214 a 274 formas con datos, con 376 especies base.

- **Datos, por edición.** Las primeras 733 entradas de cada banco mantienen su texto. Al comparar contra los paquetes de Mochila Escape, el único archivo cambiado es el 349, a/0/0/2. Dentro de ese archivo solo cambian los dos bancos de medidas.
- **En el juego, por edición.** Los replays locales campo/runs/20261205-144603-captura-medidas-nativas-sawsbuck-pokemon-* capturan a Sawsbuck Verano. Se comprobó el registro y en el fotograma 14000 la ficha muestra el sprite Verano y 1,9 m y 92,5 kg. La traza resuelve especie 586, forma 1, fila 1416.
- **Semillas, por edición.** La semilla mochila-recogida-1 de Gen5 136 generó dos parches con la misma huella SHA-256. La regeneración de captura-regresion con su base Gen5 135 y la configuración del manifiesto también coincide byte a byte con el parche anterior.
- **Identificación de las filas restantes.** Las filas 1301–1317 son las variantes de tipo de Silvally. Se resolvieron en el lote siguiente. [Pruebas](#medidas-de-silvally-por-tipo)

## Medidas de Silvally por tipo

La tabla personal de Espada y Escudo contiene 18 formas para el nacional 773. Las filas 1135–1151 cubren sus 17 tipos alternativos. Cada una tiene 230 cm y 1005 hg. Se resolvieron las filas del port por tipo doble idéntico. El tipo Hada corresponde a 17 en el origen y a 18 en el port. [Tabla consultada](https://github.com/kwsch/PKHeX/blob/9b5f0cb6a364b26d2a877a47437128d21b4fa83d/PKHeX.Core/Resources/byte/personal/personal_swsh) · [Campos de la tabla](https://github.com/kwsch/PKHeX/blob/9b5f0cb6a364b26d2a877a47437128d21b4fa83d/PKHeX.Core/PersonalInfo/Info/PersonalInfo8SWSH.cs)

- **Datos en ambos ports.** 376 especies base y 291 formas con medidas. Las 17 filas nuevas conservan sus identidades y las 650 entradas anteriores coinciden. El parche modifica solo los bancos 451 y 471 respecto del lote anterior.
- **Captura en ambos ports.** En campo/runs/20261205-151156-captura-medidas-silvally-hada-master-pokemon-*, el encuentro de QA captura a Silvally Hada con Master Ball. La traza registra especie 879, forma 17, fila 1317. El fotograma 14000 muestra el tipo Hada, su sprite y las medidas 2,3 m y 100,5 kg. La captura usa la Pokédex regional de la copia de QA. Queda pendiente su consulta desde la lista nacional ampliada.

## Última Palabra y Mochila Escape en Gen5 136

Runtime 9a57e92 y generador ccce293. Las pruebas jugables ejecutan los puertos españoles con guardados de QA y parches de encuentro aislados. Rust 242 aprobadas en la batería y las 6 optativas aprobadas en ejecuciones separadas. CTest 5 de 5. Se comprobaron los SHA-256 de captura-regresion con su base 135 y de dos generaciones de ultima-palabra-136 por edición.

| Validación en ambos ports | Resultado semántico | Evidencia local bajo ultima-palabra |
| --- | --- | --- |
| Última Palabra con y sin reserva | Ataque y At. Esp. pasan de 6 a 5. Con reserva entra Pikachu y el usuario gasta un PP. Sin reserva se mantienen las bajadas y la plaza del usuario. La Mochila del afectado se conserva. | raiz-b2, raiz-w2 |
| Amuleto Puro, Cuerpo Puro y Protección | Si se bloquean las bajadas, conservan las etapas. Los controles de Amuleto y Cuerpo Puro tienen reserva y comprueban que tampoco se cambia al usuario. | interacciones-r1 |
| Hierba Blanca, Respondón, Competitivo y Tenacidad | La Hierba restaura las dos características y se consume. Respondón suma una etapa a cada característica. Competitivo deja etapas 9 y 5. Tenacidad deja 5 y 9. | interacciones-r1, sustituto-limites |
| Espejo Mágico y límites de etapa | El reflejo baja las dos características del atacante original y cambia al portador de Espejo Mágico. Con ambas etapas al mínimo falla el relevo. Con solo Ataque al mínimo baja At. Esp. y sí cambia. | sustituto-limites |
| Sustituto y otros movimientos de estado | Última Palabra y Rugido de Guerra aplican ambas bajadas. Confidencia baja At. Esp. Ojos Llorosos se bloquea. | sustituto-limites |
| Mochila en dobles | Rugido de Guerra del rival o de un aliado activa la Mochila una sola vez. Gruñido baja Ataque a los dos portadores. Solo sale el más rápido y entra la reserva. El otro conserva 720. Con dos activos y sin reserva, el control conserva el objeto. Última Palabra en dobles conserva ambas Mochilas. | dobles-r1, dobles-r2, doble-b2-r4, aliado-r2 |
| Última Palabra reflejada contra una Mochila | Las dos bajadas se aplican al usuario original. La Mochila sigue equipada incluso si el Pokémon que refleja carece de reserva. | reflejo-mochila |
| Botón Escape, Lanzamiento e Intimidación | Botón Escape sigue retirando al portador tras Placaje. Lanzamiento consume la Mochila. Gruñido e Intimidación vuelven a activar la Mochila en individuales. | regresion-boton-lanzamiento, regresion-grunido-intimidacion, regresion-intimidacion-w2-r2 |

Los primeros ensayos de dos portadores leían fin-accion antes de ejecutar el cambio de la Mochila. La prueba corregida comprueba allí las dos bajadas y después la entrada del sustituto y el consumo de un solo objeto. El control de reserva inicial incluía el inicial que entrega el guion. Se preparó el guardado con un Pokémon para llegar al combate con exactamente dos activos. El ensayo inicial de bajada aliada seleccionaba Salpicadura en el segundo hueco. Se fijaron los movimientos y la selección del aliado.
## Formas coronadas en Gen5 137

El paquete local conserva las filas de forma de Zacian 994 y Zamazenta 995. En las copias de combate de Negro 2 y Blanco 2 se equiparon 721 y 722. Antes del primer turno, las formas usaron sus tipos de Acero y la habilidad de la fila coronada. Intimidación bajó el Ataque del rival un nivel. Los controles con objeto cruzado conservaron sus tipos, forma y habilidad original. Las capturas de la pantalla de movimientos muestran Tajo Supremo y Embate Supremo con 5 PP. Tras seleccionar el ataque quedaron 4 PP y el rival se debilitó. Los cuatro guardados posteriores restauraron forma 0, habilidad 66 y movimiento 442 con 4 PP, y conservaron el objeto. En pruebas independientes, Truco conservó la Espada en Negro 2 y Lanzamiento conservó el Escudo en Blanco 2.

La semilla `coronadas-137` contiene asignaciones distintas para habilidad, repertorio y MT entre las dos filas de cada especie. Se comprobó por lectura de bancos. `activate-items` activó el paquete sobre copias de Gen5 136, con los mismos cuatro archivos que utiliza el selector. Ambos manifiestos de generación indican `minimumExpansion: 137` y las generaciones repetidas de la misma edición producen el mismo parche. Los guiones aleatorios 7384 y 7132 dieron respectivamente 721 y 722 en ambas ediciones.

Para comprobar la recogida se intercambiaron los objetos entre guiones de una copia de la semilla. Negro 2 los recogió en el guion 7323 y Blanco 2 en el 7001. Los cuatro estados guardados contienen una unidad con CRC válido en ambos bancos. Sobre copias de estos estados con Zacian o Zamazenta en el equipo, las cuatro ejecuciones `recogidas/*-dar-*` utilizaron **Dar** desde la bolsa. Las dos copias de guardado de cada ejecución conservan el objeto en la primera plaza y cero unidades en la bolsa. `recarga-equipables` traslada esa plaza desde el guardado real de equipamiento a un estado anterior a un encuentro. Las cuatro recargas entraron en combate con el objeto y la forma correcta, la habilidad original de la fila coronada y el ataque correspondiente. El golpe redujo sus PP de 5 a 4.

Evidencia en `build-pokemon/qa-auditoria-combate/formas-equipadas`. Los planes `plan-coronadas.json` y `plan-coronadas-persistencia.json` producen los directorios `r1` y `r2`. Se verificaron 242 pruebas habituales de Rust, seis optativas y cinco suites de CTest. Ambas instalaciones de QA recompilaron ov167 y reutilizaron 260 unidades.

## Auditoría de las 275 filas de movimientos

En cada edición se leyeron los archivos de movimiento `a/0/2/1` con `tools/pokemon-auditar-movimientos.py`. En el paquete 136 hay 26 divergencias de objetivo, tres de destino de etapas, tres de magnitud o probabilidad de etapas y una de probabilidad de retroceso. Tras corregir Triple Flecha, Cerco Dimensión y Vendaval Gélido quedan 26 divergencias de objetivo y dos de etapas. El inventario marca cada diferencia como hallazgo de datos. El runtime reemplaza algunas rutas. Por ejemplo, Estruendo Escama y Bastión Final aplican las cinco etapas aunque la fila solo admita tres. Los filtros y movimientos dirigidos a aliados requieren replays específicos. La fuente JSON omite funciones de Showdown y la auditoría señala los efectos que necesitan contraste con el código.

La fila 884 recién generada codifica un descenso de un nivel en Defensa al 50% y retroceso al 30%. En `formas-equipadas/triple-flecha-r1` se aplicó esa fila a copias de los dos paquetes completos. En Negro 2 se observaron tres descensos del rival y turnos con su PP intacto tras el retroceso. En Blanco 2 hubo descensos hasta −6, turnos con retroceso y turnos en que el rival actuó y gastó PP. En las dos ediciones bajaron los PS con el golpe. La muestra comprueba que las rutas funcionan; las probabilidades se verificaron en los datos.

### Mochila Escape en triples y rotatorios

`formas-equipadas/plan-mochila-multiples-r2.json` usa únicamente los archivos de entrenadores de los fixtures múltiples antiguos sobre el paquete Gen5 137. En los cuatro casos sin reserva, Gruñido baja Ataque y las etapas conservan las dos Mochilas en juego al fin de turno. El plan anterior dejaba una reserva creada por el guion del inicial.

`plan-mochila-multiples-r3.json` deja un solo rival capaz de ejecutar Gruñido. En triples se confirma el cambio: el combatiente 1 consume 720 y el 3 entra en la posición central 2. El segundo portador conserva su Mochila. En rotatorios, la rotación lleva al combatiente 1 al frente y el 3 entra en la posición 0 tras el consumo. En Blanco 2 el cambio ocurre en el turno siguiente al que el plan original esperaba. Las dos trazas confirman el estado al terminar el turno de la retirada. Quedan las pruebas combinadas de aliados, bajadas múltiples y Última Palabra en esos formatos.

## Lista nacional y ficha hasta el 1025

Runtime `b09b499`. En las copias de las partidas que habían capturado a Pecharunt se abrió la Pokédex Nacional, se recorrió la lista y se eligió el 1025. Los dos juegos muestran Pecharunt, tipo Veneno/Fantasma, altura 0,3 m y peso 0,3 kg. La primera iteración mostró el 1025 en la lista pero abrió a Hitmonchan 107 porque el cursor limitaba el ID a diez bits. La prueba posterior verifica que los dos bancos contienen el cursor 1131 y conservan sus CRC y el registro G5D1 del encuentro. Al recargar se abre directamente la lista con Pecharunt seleccionado. En las copias de la captura de Lycanroc Nocturno, los dos juegos lo muestran en la entrada nacional 745. Los contadores de Pecharunt muestran tres avistados y dos capturados, frente a los dos y uno del port anterior para el mismo guardado. Las filas sin registro conservan los interrogantes.

Los replays están en `formas-equipadas/lista`, con los nombres `lista-guardar-r2`, `lista-recarga` y `lista-nocturno`. La lista muestra la forma registrada. Quedan el selector de formas, las descripciones y las huellas modernas.

### Búsqueda nacional por número

Runtime `0731020`. La búsqueda antigua daba dos resultados para los guardados de captura de Pecharunt. En `lista/busqueda-codigo-*` se abrió la búsqueda desde el menú real de ambas ediciones. El resultado nuevo conserva a Paras (visto) y Ferroseed (capturado) y muestra a Pecharunt 1025 con su icono de capturado. Las dos ejecuciones abren su ficha desde el tercer resultado. No hay otras altas sin registro en esa búsqueda. Los dos replays del filtro Veneno dan solo Pecharunt. El filtro Normal devuelve «No se ha encontrado ningún Pokémon» en ambas ediciones. Los replays conservaron los archivos de guardado y se ejecutaron después de recompilar ov299 y ov302. Se reutilizaron 259 unidades, comprobando la coincidencia del código antes de copiar los objetos de QA.

El orden numérico amplía el recorrido para los filtros de tipo y color y usa el registro nativo o G5D1 según la especie. Se probó tipo. Quedan por validar el filtro de color, el regional, el contador de cuatro cifras con una Pokédex llena y las formas alternativas en resultados. Los filtros de inicial y silueta y los órdenes alternativos aún usan las tablas originales.

## Garrote Liana por forma

Runtime `97d6817`. Las diez pruebas de `formas-equipadas/garrote-liana-r1` ejecutan el movimiento 945. Fuente cambia de Planta a Agua y el rival con Absorbe Agua conserva los PS. Horno lo cambia a Fuego y el rival con Absorbe Fuego conserva los PS. Cimiento usa Roca y debilita a un rival de Fuego con Superguarda. Turquesa y Pikachu conservan Planta contra el control de Absorbe Fuego. Los ataques gastan un PP. Se usaron las formas ya existentes en los guardados de QA. [Mecánica de referencia](https://bulbapedia.bulbagarden.net/wiki/Ivy_Cudgel)

## Cerco Dimensión y Vendaval Gélido

En ambos juegos, Hoopa Desatado gasta un PP de Cerco Dimensión, inflige daño y baja de etapa 6 a 5 en Defensa. Los controles de Hoopa Contenido y Pikachu consumen un PP, conservan Defensa en 6 y dejan intactos los PS del rival. Protección se ejecuta primero y el ataque la atraviesa. El primer replay de Protección de Negro 2 no inició combate; la repetición aislada completó la comprobación. El aviso de Protección usa el nombre de Amago.

Vendaval Gélido reduce la Velocidad efectiva del objetivo mediante una bajada de etapa. En diez intentos por edición hubo impactos que bajaron la etapa y otros que causaron daño sin bajarla. La fila nueva fija el 30% y reemplaza la confusión del donante. El clima requiere una comprobación independiente.

Plan local `formas-equipadas/plan-calidad-movimientos.json` y trazas en `calidad-movimientos` y `calidad-repeticion`. Son diez escenarios semánticos en total sobre copias de los dos paquetes completos. Runtime `c1771d1` y generador `15b13b0`. Los paquetes de semillas anteriores conservan las filas históricas. [Referencia de efectos](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/moves.ts)

## Máscaras de Ogerpon en Gen5 138

Runtime `20e4c38` y launcher `037dffd`. Fuente 723, Horno 724 y Cimiento 725 usan los iconos locales de Boundless y sus descripciones españolas. Los seis recorridos de `formas-equipadas/ogerpon-equipo` seleccionan **Dar** desde la bolsa. Guardan los objetos en la primera plaza con la forma 1, 2 o 3 y la habilidad 11, 104 o 5 respectivamente. La bolsa conserva cero unidades de la máscara y los CRC de los dos bancos son válidos. En `ogerpon-quitar`, la recarga abre el equipo desde el guardado recién escrito. **Quitar** devuelve Fuente en Negro 2 y Cimiento en Blanco 2 a la bolsa, restaura la forma Turquesa y la habilidad 128, y conserva Garrote Liana. Se comprobaron los dos bancos al guardar.

Los diez casos de `plan-ogerpon-mascaras.json` verifican el estado efectivo del combate. Las tres máscaras aplican la forma y la habilidad antes de actuar, Garrote Liana cambia de tipo y la razón de potencia nativa pasa de 4096 a 4915. Los controles de Ogerpon sin máscara y Pikachu con Máscara Fuente conservan 4096. Los rivales pierden PS en ambos juegos. Las comprobaciones de los controles se corrigieron para medir pérdida de PS después de reducir el Ataque del fixture, que antes exigía un KO. En los cuatro casos de Lanzamiento, Ogerpon conserva la máscara y deja intactos los PS rivales. Pikachu la consume e inflige daño. Quedan intercambios en el PC, interacciones con supresión de objetos y más escenarios de formatos múltiples.

La semilla `mascaras-138` genera dos veces el mismo G5RP y manifiesto por edición. Su SHA-256 es `da365b95e38d41455f08a155252aa4f4e659a8d4fe23004f0dc681556a6f9585` en Negro 2 y `2fd0fddf2d5438e5dc5c759e3fad1f28f88d90362eaf54ea2ed7d458a91dcefa` en Blanco 2. `mascaras-138-3` coloca 723, 724 y 725 en los guiones 7272, 7266 y 7184 de ambas ediciones. Para los replays se colocaron las máscaras en copias de los guiones accesibles 7323 y 7001. `ogerpon-recogida-r3` y `ogerpon-recogida-r2` verifican las seis recogidas y una unidad de cada objeto en ambos bancos. El primer intento añadía registros G5RP solapados. La herramienta de QA incorpora la sustitución en el tramo del NARC existente. El primer guardado de posición de Negro 2 apuntaba a otra bola y se sustituyó por el correspondiente al guion 7323.

El backend de activación publicó localmente el candidato sobre copias de las dos ediciones que usaban Gen5 137. Coinciden los tres auxiliares y los bancos de datos, gráficos, textos y datos personales. Queda probar el recorrido completo en el selector gráfico del launcher. El paquete ocupa 48.467.220 bytes por edición, 4.312 más que su base. Cada port recompiló ARM9 y reutilizó 260 unidades. Pasaron 242 pruebas habituales de Rust, seis optativas en procesos separados con las ROM de QA y cinco suites de CTest. Las pruebas optativas de ventanas requieren procesos separados porque winit rechaza recrear el bucle de eventos dentro del mismo proceso.

## Confites y Alcremie (Gen5 139)

Runtime `fa22877`. Pareja de ROM españolas de QA. El estado y las capturas quedan en `build-pokemon/qa-auditoria-combate/alcremie/runs`; los paquetes con el dibujo del PC corregido están bajo `<edición>/confites-r2`.

| Escenario | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Recogida de los siete Confites (726–732) | 7/7, una unidad en Objetos en los dos bancos | 7/7, una unidad en Objetos en los dos bancos |
| Evolución nativa desde la bolsa, Milcery con Confite Lazo, crema Tres Sabores | Forma 62, Piedra Día 0, objeto equipado 0, forma guardada en ambos bancos | Mismo resultado |
| G5D1 tras evolucionar | Filas 975 y 1484 vistas y capturadas, CRC válidos | Mismo resultado |
| Depósito y retirada, después de reiniciar el port | Caja 1 plaza 1 y equipo plaza 2 conservan forma 62, habilidad 175 y CRC | Mismo resultado |
| Dibujo del PC | `pc-dibujo-r2-b2/frame-10500.png`, silueta completa | `pc-dibujo-r2-w2/frame-10500.png`, silueta completa |
| Captura fija de la forma 30 | Forma 30 y filas 975 y 1452 en ambos bancos | Mismo resultado |
| Campo de encuentro 31 | La traza vio 38 y la captura guardó 6; véase la corrección del sexto bit | La variante sorteada y capturada fue 21 |
| Paquete activado desde el selector y Randomlocke creada | Semilla `06e8dc0b-b307092f`, manifiesto 139, huella de objetos fijada | Semilla `578122f8-b5c68b2d`, manifiesto 139, huella fijada |

Las 14 recogidas usaron un guion accesible de una bola de Ruta 19 en cada copia de QA (7323 en Negro 2 y 7001 en Blanco 2). El lote `recoger-r2-*` conserva capturas, guardados y verificaciones. El primer intento del fixture añadía un tramo G5RP que solapaba el banco de guiones. La segunda tanda sustituyó el dato dentro del banco existente. Los replays de evolución partieron de copias de Ruta 19 con Milcery, Piedra Día y Confite Lazo preparados. El juego ejecutó la evolución, el consumo y el guardado. Para el PC se trasladó el ejemplar evolucionado a una copia del Centro Pokémon. El juego escribió los cambios de equipo y caja. La captura se ejecutó en Ruta 19, zona 437, con una Master Ball y un encuentro preparado. Se comprobó el resultado y no solo el tiempo de ejecución.

`pokemon-alcremie-auditar.py` verifica 224 entradas, 296 huecos y 63 filas por edición, con nombres, iconos y gráficos de las altas. La semilla `alcremie-139` con preset Caos reprodujo su parche y manifiesto por edición. Presenta 63 ternas distintas de habilidad, 63 listas de movimientos por nivel y 63 mapas de MT distintos. Se reprodujo byte a byte tanto el parche como el manifiesto históricos `mascaras-138` con su base original y preset Caos. Rust 244 aprobadas y 6 optativas aprobadas en procesos separados. CTest 5/5, incluida la selección con un auxiliar más allá del límite clásico de rutas de Windows.

El primer intento visual mostró fragmentos porque el generador ordenaba los 144 tiles linealmente. El resultado correcto agrupa los cuatro bloques OBJ. El primer intento del launcher guardó una semilla 138 después de mostrar «Paquete activo» en un perfil profundo. Se corrigió la apertura de la ruta larga y se comprobó la nueva huella en el manifiesto 139. Los casos con Gen5 138 conservaron su propio parche y auxiliares en el perfil de QA.

### Regresiones del PC, las semillas y los filtros

Se reutilizó el guardado de equipamiento ya comprobado para cada máscara. Los 12 replays `ogerpon-pc-*` y `ogerpon-retirar-*` depositan y retiran a Ogerpon con Fuente, Horno y Cimiento. Las formas 1, 2 y 3 conservan, respectivamente, los objetos 723, 724 y 725 y las habilidades 11, 104 y 5 en ambos bancos. El equipo conserva sus estadísticas predepósito. Los seis replays de `ogerpon-pc-bolsa-r3-*` retiraron las tres máscaras a la bolsa, dejaron forma 0 y habilidad 128 en la caja y guardaron una unidad del objeto. Los seis `ogerpon-pc-equipar-*` volvieron a equiparlas desde la bolsa del PC. Se recuperaron la forma y la habilidad esperadas, con cero unidades en la bolsa. Los primeros intentos de retirada pulsaron «No» y los guardados conservaron la máscara. El replay definitivo confirma «Sí» sin desplazar el cursor.

En las dos semillas creadas desde la interfaz, `evolucion-semilla-ui-*` usa la Piedra Día sobre una copia de campo con Milcery y Confite Lazo. La forma 62 mantiene la habilidad de su fila de semilla, 7 en Negro 2 y 212 en Blanco 2, tras guardar y abrir el port en otro proceso. El launcher se reabrió con el perfil de QA y volvió a mostrar ambas partidas. Las semillas 138 permanecen con su parche y sus auxiliares originales.

El filtro nacional Blanco devuelve únicamente Alcremie número 869 en la copia de QA y dibuja su forma 62 en las dos ediciones. El filtro Gris conserva Ferroseed y excluye a Alcremie en el mismo guardado. `dex-blanco-r2-*/screens/frame-11900.png` y `dex-color-blanco-*/screens/frame-11900.png` muestran las listas. Se habilitó el modo nacional en la copia y se mantuvo el registro G5D1 capturado. Quedan los filtros de inicial y silueta, las ordenaciones alternativas y la navegación entre variantes.

Con la semilla `alcremie-139`, el PC equipó Máscara Fuente y guardó la habilidad de la fila de esa forma, 32 en Negro 2 y 141 en Blanco 2. `ogerpon-pc-mover-r2-*` movió al portador de Fuente desde Caja 1 a Caja 2, plaza 1, con forma 1, objeto 723, habilidad 11 y CRC válidos en los dos bancos. El primer replay cambió de caja y dejó el cursor en el encabezado. La revisión baja el cursor a la cuadrícula antes de colocar al Pokémon.

El sondeo de semillas Caos `alcremie-confites-1` a `alcremie-confites-10` encontró los siete Confites en guiones de suelo de las dos ediciones y ninguno en los surtidos de tiendas examinados. Blanco 2 recogió Confite Fruto (731) directamente en el guion 7001 de `alcremie-confites-2` y guardó una unidad en ambos bancos. El artefacto `confites-semillas-suelo.json` registra una ubicación por Confite y edición. Negro 2 tiene las siete recogidas con ubicación preparada en la copia de QA.


### Búsqueda nacional por inicial

Runtime `676e4c1`. Recompilación incremental de ov302 en las dos ROM españolas. Cada compilación reutilizó 260 unidades. El banco 90 del paquete Gen5 139 contiene las iniciales de las 376 especies nuevas en las dos ediciones. El lector compara el nombre localizado de la base con el criterio de una letra que ofrece la interfaz original.

| Filtro en la Pokédex Nacional | Negro 2 y Blanco 2 |
| --- | --- |
| A | Un resultado, Alcremie número 869 en su forma registrada 62 |
| B | «No se ha encontrado ningún Pokémon» |
| F | Un resultado, Ferroseed número 597 |
| A y Blanco | Un resultado, Alcremie número 869 |
| A y Gris | «No se ha encontrado ningún Pokémon» |
| P en el paquete Gen5 138 | Dos resultados, Paras visto y Pecharunt número 1025 capturado |

Las capturas de `alcremie/runs/*-dex-inicial-*` muestran el resultado efectivo. Ver `frame-11900.png` para A y F, `frame-11400.png` para B, `frame-14700.png` para A con Blanco, `frame-14600.png` para A con Gris, y `frame-12500.png` para P con 138. El guardado quedó intacto en cada replay. Los primeros intentos tocaron el texto de la letra. La coordenada correcta está en su casilla, x135 en la pantalla inferior. Se usaron `pokedex-buscar.inputs` con las pulsaciones `alcremie/pokedex-inicial-*.touches`, los guardados `alcremie/<edición>/estado-dex` y los paquetes `confites-r2`. El caso P usa los guardados `formas-equipadas/lista/*-busqueda-codigo-<edición>/state` y los paquetes `formas-equipadas/<edición>/mascaras`.

Pasaron 245 pruebas habituales de Rust, las seis optativas en procesos separados y las cinco suites CTest. La prueba nueva cubre la decodificación de la inicial, el plegado de acentos y el rechazo de offsets inválidos.


### Orden alfabético nacional

Runtime `a6fd65f`. La colación del banco 90 reproduce las 649 posiciones del miembro 5 de `a/0/9/7` en los dos juegos españoles. Usa letras sin acentos y el ID para resolver empates. Con el runtime anterior, «Alfabética» en Negro 2 daba dos resultados, Ferroseed y Paras, aunque el guardado tenía Alcremie capturado. Con el cambio, ambas ediciones muestran **Alcremie 869, Ferroseed 597 y Paras 046**, en ese orden. Al combinar la ordenación con la inicial A, solo aparece el Alcremie registrado en su forma 62. Al volver al orden numérico aparecen **Paras, Ferroseed y Alcremie**. Los seis recorridos conservan el guardado.

Las evidencias están en `alcremie/runs/*-dex-orden-*`, en los fotogramas 11900 para los órdenes completos y 13300 para Alfabética con A. Se usaron los guardados `alcremie/<edición>/estado-dex` y los paquetes `confites-r2`. Recompilación incremental de ov302 con 260 unidades reutilizadas por edición. Pasaron 245 pruebas habituales de Rust.


### Captura y retorno de las formas altas de Alcremie

Runtime `fd0752f`. El valor 31 del encuentro de Ruta 19 sortea formas; el control con valor 30 fuerza la forma 30. El error histórico en Negro 2 registraba a Alcremie forma 38 al entrar y lo escribía como 6 tras la captura. La pérdida ocurría al restaurar la forma base del combatiente. El runtime conserva el sexto bit durante el combate y lo reincorpora cuando las rutas nativas recuperan la forma original.

| Replay y resultado semántico | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Captura con el valor 31 en la tabla de encuentros | Forma 43 antes y después de capturar. G5D1 fila 1465 | Forma 33 antes y después de capturar. G5D1 fila 1455 |
| Control de captura con valor 30 | Forma 30 y fila 1452 | Forma 30 y fila 1452 |
| Retirar Alcremie forma 62, enviar a Ferroseed, huir y guardar | Forma 62 y habilidad 175 conservadas | Forma 62 y habilidad 175 conservadas |
| Alcremie forma 62 a 1 PS cae ante Rattata, entra Ferroseed, huye y guarda | Forma 62, habilidad 175 y 0 PS en el equipo | Forma 62, habilidad 175 y 0 PS en el equipo |

Las cuatro capturas conservan también la fila base 975. Se comprobaron los CRC y los datos de equipo y G5D1 en ambos bancos. El primer replay con el valor 31 de Negro 2 sorteó una variante baja, 14. Para el relevo, el primer intento de huida falló por la Velocidad de Ferroseed. El fixture definitivo le da Velocidad suficiente para huir tras el cambio. Este ajuste vive únicamente en la copia de QA.

Evidencias en `alcremie/runs/20261206-132204-captura-correccion-31-b2`, `20261206-132126-captura-correccion-31-w2`, `*-captura-correccion-30-*`, `*-forma62-cambio-r3-*` y `*-forma62-debilitamiento-*`. Los replays de captura usan los estados `qa-randomizer-relevo/megas-qa/<b2|w2>-estado-master`, el mismo archivo `captura.touches` y los G5RP del lote `alcremie/<edición>/captura-30` o `captura-31`. Se puede regenerar el encuentro con `tools/campo/salvajes-qa.py` sobre el paquete final, zona 437, especie interna 975, nivel 2 y forma de tabla 30 o 31. Los casos de cambio y debilitamiento usan las otras copias de estado y los replays homónimos de `alcremie`.

Las cachés de las dos ediciones solo recompilaron ov167 tras el cambio y reutilizaron 260 unidades. Rust 245 habituales y seis optativas aprobadas en procesos separados. CTest 5 de 5 en este checkpoint de launcher. La corrección deja la capacidad Gen5 en 139 y conserva el formato del guardado y de los paquetes.

Los guardados de las capturas altas se abrieron de nuevo con el binario final `0.1.0+fd0752f015` y el paquete `confites-r2`. En los dos replays `20261206-132740-recarga-captura-alcremie-*`, el juego abrió la ficha del Alcremie recién capturado, con su sprite, tipo Hada, nivel 2 y procedencia Ruta 19. El SHA-256 del guardado de cada edición se conservó al recargar.


### Altura y peso en la Pokédex Nacional

Runtime `e1d229e`. Las dos ediciones incluyen Alcremie número 869 en la forma 62 ya registrada y Ferroseed número 597. Los órdenes descendentes de altura y peso colocan primero a Ferroseed (0,6 m, 18,8 kg). Los ascendentes colocan primero a Alcremie (0,3 m, 0,5 kg). Paras está visto y se excluye de los cuatro órdenes por medidas. Al combinar la inicial A con «Ligero-Pesado» queda solo Alcremie. El control alfabético conserva a Alcremie, Ferroseed y Paras. Se comprobó el resultado en las capturas, además del guardado intacto.

Evidencias en `alcremie/runs/*-dex-medidas-*`, fotograma 11900 para los órdenes completos y 13300 para la inicial combinada. La prueba usa `alcremie/<edición>/estado-dex`, el paquete `confites-r2`, las pulsaciones `formas-equipadas/pokedex-buscar.inputs` y los toques `alcremie/pokedex-orden-*.touches`. Se recompiló solo ov302 en ambas ediciones con 260 unidades reutilizadas. Rust aprobó 246 pruebas habituales y las 6 optativas en procesos separados. CTest aprobó las 5 suites.

Con el binario final se capturó y guardó a Silvally Hada (especie 879, forma 17, fila 1317) en ambas ediciones. Los dos bancos acreditan equipo, Pokédex y CRC válidos. El primer replay de búsqueda abrió la lista regional y su guardado no tenía registro G5D1. El caso definitivo parte de las capturas guardadas `*-silvally-medidas-captura-*`, con el modo nacional activado en copias de QA y el registro conservado. Los cuatro recorridos `*-dex-silvally-capturado-*` muestran a Silvally Hada delante de Ferroseed en «Pesado-Ligero» y a Ferroseed primero en «Ligero-Pesado». Los guardados de entrada quedaron intactos.
## Búsqueda nacional por silueta

Gen5 139, runtime `f526758`. Se reconstruyó ov302 en las cachés españolas de ambas ediciones. La prueba usa una copia de guardado con Ferroseed y Alcremie registrados.

| Filtro | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Categoría de Alcremie | Un resultado, Alcremie 869 con la forma 62 | Un resultado, Alcremie 869 con la forma 62 |
| Categoría de Ferroseed | Un resultado, Ferroseed 597 | Un resultado, Ferroseed 597 |
| Categoría de Ferroseed e inicial A | Cero resultados | Cero resultados |

Evidencia en `alcremie/runs` con los sufijos `dex-silueta-8-r4-*` y `dex-silueta-r2-0-*` en el fotograma 12600, y `dex-silueta-a-0-*` en el 12000. Los seis recorridos conservaron el guardado. Rust aprobó 247 pruebas habituales.

## Selector de variantes de especies modernas

Runtime `153ec79`. Se recompilaron ARM9 y ov298 en ambas ediciones y se reutilizaron 259 unidades. Se prepararon copias de QA con dos filas de Alcremie procedentes de capturas reales y el diario enlazado al banco de la partida. El replay abre la ficha desde los resultados de silueta, entra en «Forma», pulsa R, vuelve a «Datos» y reabre «Forma». Ambos guardados conservan su hash.

| Comprobación | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Inicio | «Forma 44», ID 43 y dos formas avistadas | «Forma 34», ID 33 y dos formas avistadas |
| Cambio con R | «Forma 63», sprite e icono de la variante 62 | «Forma 63», sprite e icono de la variante 62 |
| Volver a Datos y reabrir | Se conserva el sprite de la variante 62 | Se conserva el sprite de la variante 62 |

Evidencia en `alcremie/runs/20261206-182535-dex-variantes-r3-{b2,w2}`, fotogramas 14000, 14800, 15400 y 16600. Rust 247 habituales y CTest 5 de 5. Las seis pruebas optativas de Rust quedan fuera de esta tanda.

### Forma base con variantes registradas

Runtime `6f0d1a2`. Ambos replays `20261206-182837-captura-base-alcremie-{b2,w2}` capturaron un Alcremie con forma 0 en Ruta 19 y guardaron el bit exacto de la fila 220 y el agregado de la fila 975. Los dos bancos de cada guardado validaron los CRC nativos y G5D1. Se copió solo el bit nuevo de la captura a los guardados aislados de las pruebas de variantes. Al abrirlos en otro proceso, ambas ediciones mostraron tres formas avistadas. Se recorrieron la forma alta inicial, «Forma 1» y «Forma 63» con sus sprites e iconos. Ambos recorridos de consulta conservaron el guardado. Capturas en `alcremie/runs/20261206-183032-dex-variantes-base-r2-{b2,w2}`, fotogramas 14000, 14600 y 16600. Rust aprobó 248 pruebas habituales.

## Saquito Fragante y Dulce de Nata en un intercambio

Se abrió un intercambio real del juego en copias de QA. El guion de la bola 7001 se sustituye por `FieldTradeStart` con una oferta preparada. El ov033 de QA enlaza el estado de actualización del equipo con el estado original de comprobación de la evolución. El motor ejecuta su propio método 6, animación de evolución, consumo y guardado. El parche que activa ese estado existe solo en la caché de QA.

| Pokémon y objeto del intercambio | Negro 2, ambos bancos | Blanco 2, ambos bancos |
| --- | --- | --- |
| Spritzee + Saquito Fragante (704) | Aromatisse (789), objeto consumido | Aromatisse (789), objeto consumido |
| Swirlix + Dulce de Nata (705) | Slurpuff (791), objeto consumido | Slurpuff (791), objeto consumido |
| Spritzee + Dulce de Nata | Spritzee (788), conserva 705 | Spritzee (788), conserva 705 |
| Swirlix + Saquito Fragante | Swirlix (790), conserva 704 | Swirlix (790), conserva 704 |

Evidencia en `intercambio-evolutivo/runs/*intercambio-r2-{0,1,2,3}-{b2,w2}`. Las cuatro evoluciones se recargaron con las cachés normales y conservaron sus guardados. Se comprobaron especies, objetos, trazas de registro y CRC. La primera iteración reactivaba el intercambio por exceso de entradas A y no guardaba. Los replays finales separan las pulsaciones de los casos con y sin evolución. La reproducción del G5RP, ov033 y el estado del control 3 dio SHA-256 idéntico en ambas ediciones. La prueba cubre la mecánica local de evolución. El transporte entre jugadores queda pendiente. [Reproducción](BUILD.md#prueba-controlada-de-intercambio-evolutivo)

Las seis optativas de Rust se ejecutaron después en procesos separados. Pasaron los dos controles de ROM española y las cuatro pruebas de escritorio y GPU. La batería conserva sus condiciones de ejecución optativa.

## Megaevoluciones de especies originales en el selector

Runtime `9c8cae8`. Negro 2 y Blanco 2 capturaron un Mega-Charizard X salvaje. La fila 1133 quedó vista y capturada en los dos bancos de cada guardado, con CRC válidos. En cada edición se abrió la Pokédex Nacional en la copia de QA y se pasó de «Forma base» a «Mega-Charizard X». Cambiaron la etiqueta, el icono y el sprite. Después de volver a «Datos» y reabrir «Forma», se conservó la megaforma. Los dos replays de consulta conservaron el guardado. La regresión de Alcremie siguió ofreciendo las tres formas registradas en ambas ediciones.

La primera revisión del gancho `DexDetailVariantSelect` interceptaba `addToDex` al capturar y omitía los bits nativos del ejemplar mostrado para la especie original. Al abrir la lista nacional el juego mostraba un error. Se acotó esa intercepción a los llamadores de ov298 y se repitió la captura desde los guardados de entrada protegidos. Evidencia en `alcremie/runs/*captura-charizard-x-dex-final-*` y `*dex-forma-mega-etiqueta-*` en los fotogramas 7600, 9200 y 10800.

## Registro variocolor moderno

Runtime `672dd37`. Ambas ediciones ejecutaron ciclos completos de captura y guardado mediante el comando nativo de encuentro estático, con variocolor forzado en copias de QA. Sprigatito, Alcremie forma 62 y Mega-Charizard X conservaron sus registros G5D1 y G5C1 en ambos bancos. Alcremie forma 62 normal pasó como control. Se validaron el registro de captura y los CRC mediante `pokedex-qa.py --color`.

| Captura | Fila de G5C1 | Resultado al reabrir la Pokédex en Negro 2 y Blanco 2 |
| --- | ---: | --- |
| Sprigatito variocolor | 257 | Un variocolor con su sprite |
| Alcremie forma 62 variocolor | 1484 | «Forma 63 (Variocolor)» y su paleta |
| Mega-Charizard X permanente variocolor | 1133 | Un variocolor con su sprite. El avistamiento de la megaforma deja intacto el contador de la forma base |
| Alcremie forma 62 normal | 1484 | Control de persistencia en los mapas de color normal |

Las recargas corrieron con la expansión normal y sobre copias con la Pokédex Nacional habilitada. El selector en ambas ediciones también abrió un guardado de capacidad fabricado exclusivamente para QA con 63 formas normales y 63 variocolor de Alcremie. R pasó del primer registro a la entrada 126, con dibujo y texto válidos. Los replays de consulta mantuvieron sus guardados intactos. Evidencias en `variocolor/runs/*captura-final-*`, `*recarga-final-*` y `*limite-final-126-*`. Los scripts locales `variocolor/preparar.py` y `limite-126.py` generan los encuentros y el control de capacidad.

Como regresión de compatibilidad, ambas ediciones abrieron una partida Gen5 139 anterior que tenía tres formas de Alcremie en G5D1. El selector mostró las tres y cero variocolor, con los guardados intactos. Evidencia en `variocolor/runs/20261206-191959-regresion-g5d1-{b2,w2}`, fotograma 16600. Pasaron 249 pruebas habituales de Rust y las cinco suites de CTest.

## Combate privado en el Coliseo

Se abrió el motor del Coliseo en dos procesos por edición con copias de QA. Los menús nativos recibieron las entradas de cada lado. El auditor requiere coincidencia del RNG y del estado después de cada acción, victoria y derrota, regreso al mapa, equipo vivo sin cambios y el mismo SHA-256 del archivo de guardado de entrada.

| Escenario | Negro 2 español | Blanco 2 español | Comprobación |
| --- | --- | --- | --- |
| Individual base | `nativo-b2-r5` | `nativo-w2-r5` | Gruñido baja un nivel el Ataque de Pikachu. Placaje deja a Rattata a 0 PS. Cada movimiento gasta un PP. |
| Individual con catálogo Gen5 139 | `moderno-b2-r1` | `moderno-w2-r1` | Lycanroc Nocturno conserva el ID 851, la forma 1 y Pluma Feérica (661). Fuerza Lunar (626) gasta un PP y logra el KO. Coránima (220) sube un nivel el Ataque Especial en los dos procesos. |
| Dobles, dos combatientes por jugador | `dobles-b2-r4` | `dobles-w2-r3` | Rattata y Zigzagoon gastan un PP de Gruñido cada uno. Surf debilita a ambos. Poliwag conserva los PS con Absorbe Agua. |
| Pérdida del invitado durante el combate | `desconexion-b2-r5` | `desconexion-w2-r5` | Tras la primera orden del servidor, se cierra el proceso invitado. El anfitrión cancela el combate, vuelve al mapa y conserva equipo y guardado. |
| Individual cruzado con catálogo base | `cruzado-b2-w2-r1` | `cruzado-b2-w2-r1` | Negro 2 aloja y Blanco 2 se une. Las dos instancias coinciden en RNG, etapas, PP y PS y vuelven al campo con resultados opuestos. |

Evidencia en `build-pokemon/qa-auditoria-combate/enlace-local`, con archivos de entrada por proceso, trazas de las dos instancias y pantallas. Los equipos se prepararon para los ensayos. La prueba moderna acredita el efecto de Coránima y la conservación de Pluma Feérica. El multiplicador de la Pluma se verificó anteriormente en sus propias pruebas y este combate no cuantifica su efecto. Las pruebas de combates completados conservan los guardados de sus cuatro procesos por caso de dos ediciones. [Reproducción](BUILD.md#pruebas-del-coliseo-local)

Las primeras desconexiones cerraban el proceso supervisor de Gen5. El proceso que ejecutaba ARM9 y mantenía el socket siguió vivo. El auditor final ejecuta directamente el proceso de juego y comprueba su cierre. Pasaron 249 pruebas habituales de Rust, seis optativas en procesos separados y las cinco suites de CTest.

### Megaevolución, relevo y acceso desde el campo

Runtime `1f4cdff`, Gen5 139. Con la Charizardita X equipada y sin pulsar MEGA, el anfitrión transformaba al invitado como si fuera IA. La prueba `mega-ninguna-b2-r1` registró forma 1 y habilidad 181 en su motor, frente a forma 0 y habilidad 66 en el invitado. El enlace transmite la elección al confirmar el ataque y la entrega al comprobador antes de reproducir las acciones. La selección queda limitada al entrenador correspondiente.

| Escenario | Negro 2 español | Blanco 2 español | Evidencia |
| --- | --- | --- | --- |
| Charizardita X sin elegir MEGA | `mega-ninguna-b2-r2` | `mega-ninguna-w2-r3` | Forma 0, Mar Llamas, misma resolución en ambos procesos. |
| MEGA temporal confirmada | `mega-anfitrion-b2-r3` | `mega-invitado-w2-r2` | El anfitrión o el invitado activa MEGA con R. Los dos motores ven forma 1 y Garra Dura. Al volver al mapa se conserva el Charizard de la partida. |
| Mega-Charizard X permanente | `mega-permanente-b2-r3` | `mega-permanente-w2-r1` | La forma 1 y Garra Dura permanecen activas sin piedra. El guardado original conserva la megaforma. |
| Relevo tras perder al primer Pokémon | `relevo-b2-r4` | `relevo-w2-r4` | El jugador elige a Zigzagoon tras caer Rattata. Se cotejan las seis acciones de tres turnos y los dos KO. |
| Entrada desde el mapa, ROM y guion originales | `campo-b2-r3` | `campo-w2-r3` | Ambas copias entran al Coliseo con L+R+Select. En cada pareja coinciden RNG, PP, etapas y PS y se vuelve al mapa. |

Los primeros replays de relevo dejaban seleccionado el primer Pokémon debilitado o abrían Movimientos. Se corrigieron los toques del auditor para seleccionar el segundo y confirmar «Cambiar». Los replays r4 obtuvieron dos KO en tres turnos. El criterio inicial esperaba que el segundo rival cayera de un golpe. Las trazas archivadas pasaron al corregir la comprobación de PP para contar las acciones ejecutadas. El acceso desde el mapa usa `caad900`. El auditor prepara los equipos en copias y usa la ROM base directamente en ese escenario.

### Discrepancias y latencia del enlace

Runtime `779db1b`, Gen5 139. Las cachés de ambas ediciones recompilaron la unidad de ov167 y reutilizaron las restantes.

| Escenario | Negro 2 español | Blanco 2 español | Resultado medido |
| --- | --- | --- | --- |
| Discrepancia del comprobador nativo | `desync-b2-r1` | `desync-w2-r1` | Placaje de potencia 50 en el anfitrión y 1 en el invitado. El invitado detecta la diferencia y cierra el enlace. Ambos vuelven al mapa sin ganador y conservan sus equipos y los hashes SHA-256 de sus guardados. |
| Demora asimétrica con salida desde el campo | `latencia-b2-r1` | `latencia-w2-r1` | Relé TCP local con 70 ms en la ida y 130 ms en la vuelta por bloque reenviado. Coinciden RNG, PS, PP y etapas. Ambos vuelven al campo con resultados opuestos y guardados intactos. |
| Regresión positiva de expansión y dobles | `desync-mega-b2-r1` | `desync-dobles-w2-r1` | Activación temporal de la mega del anfitrión en Negro 2 y Surf con aliado inmune en dobles en Blanco 2. Coinciden los estados entre los procesos y se conservan los guardados. |

Pasaron las 249 pruebas habituales de Rust, las seis optativas en procesos separados y las cinco suites de CTest. Las pruebas de red se ejecutaron íntegramente en el mismo ordenador.

### Negociación de reglas y combate cruzado con expansión

Runtime `d5b09d1`. En `negociacion-b2-r1` y `negociacion-w2-r1`, los cuatro procesos rechazaron Placaje con dos potencias durante el saludo. Ninguno envió el equipo ni abrió el Coliseo y los cuatro guardados conservaron su SHA-256. En `cruzado-expansion-b2-w2-r1`, Negro 2 y Blanco 2 completaron un individual con las tablas de expansión de cada ROM. Ambas instancias recibieron el RNG `d31b10d7`, registraron la forma nocturna de Lycanroc (851, forma 1), Coránima, Fuerza Lunar y Pluma Feérica, y coincidieron en la subida a +1 de Ataque Especial, PP 15 a 14 y el KO. Ambas regresaron al mapa con resultado y guardado intacto. Pasaron 249 pruebas habituales de Rust después del cambio de negociación.

### Recogida de los evolutivos en semillas ordinarias

Gen5 139, runtime `d5b09d1`. Reproducción en `build-pokemon/qa-auditoria-combate/alcremie/acceso-normal/actual`. El generador actual usa el preset Caos y la expansión 139 de cada edición. Las dos ejecuciones deterministas de cada combinación generaron un parche completo de 49.768.184 bytes. El guion 7323 de Ruta 19 en `a/0/5/6`, miembro 1240, da 704 en `acceso-evolutivo-24` y 705 en `acceso-evolutivo-70`. La bola es el actor 6 en (85, 687).

El recorrido parte del guardado de Ruta 19 creado por el juego y avanza mediante direcciones, huida de encuentros, el diálogo de Mirto y el guardado del menú. Cada caso usa una copia del checkpoint previo a la bola. Las copias nunca recibieron escrituras manuales del guardado ni guiones especiales. Los dos objetos empiezan ausentes. El juego muestra el mensaje de recogida y los dos bancos contienen después una unidad del ID esperado en `0x18404`. Se cotejaron los CRC del bloque de bolsa y su tabla. En las recargas se ven los nombres en el bolsillo Objetos.

| Semilla y objeto | Negro 2 español | Blanco 2 español |
| --- | --- | --- |
| `acceso-evolutivo-24`, Saquito Fragante (704) | `004306-ruta-r5-b2-704` y `004423-recarga-b2-704` | `004306-ruta-r5-w2-704` y `004423-recarga-w2-704` |
| `acceso-evolutivo-70`, Dulce de Nata (705) | `004337-ruta-r5-b2-705` y `004432-recarga-b2-705` | `004336-ruta-r5-w2-705` y `004432-recarga-w2-705` |

Las salidas están en `partidas/20261207-*`. Capturas de recogida en `frame-06200.png` y de bolsa tras recarga en `frame-02800.png`. El primer ensayo con el guion 7001 tomó el ramal inferior. Se escogió una semilla con la bola del tramo este (7323) y se cruzó la ruta con los controles del juego. La obtención queda verificada. La evolución sigue pendiente en el flujo normal del Club Unión.

### Confirmación por separado desde el mapa

Runtime `389fd93`. El auditor exige que cada proceso ofrezca su equipo actual y reciba el del otro antes de abrir el Coliseo. Las entradas del anfitrión empiezan a confirmar en el fotograma 1000 y las del invitado en el 2800. Los dos motores coinciden en RNG, PS, PP y etapas cuando se completa el combate.

| Caso | Negro 2 español | Blanco 2 español |
| --- | --- | --- |
| Confirmación tardía | `campo-espera-b2-r1`, con demoras de 70 y 130 ms | `campo-espera-w2-r1` |
| Solo confirma el anfitrión | `campo-unilateral-b2-r1` | `campo-unilateral-w2-r1` |

Los casos unilaterales reciben la oferta y se quedan en el campo. Los confirmados regresan al mapa con victoria y derrota, los equipos previos al combate y los mismos hashes de sus guardados. `campo-dobles-b2-r1` confirmó el mismo flujo en dobles. `campo-reglas-w2-r1` siguió rechazando el catálogo incompatible antes de ofrecer equipos. Estas pruebas usan TCP de bucle local. El cambio de equipo previo se comprobó en el ensayo posterior de la bolsa.

### Revancha y reconexión del Coliseo

Runtime `5aa8344`, Gen5 139. La misma pareja de procesos permanece abierta durante cada prueba. Para cada combate completado se comparan las trazas de ambos motores tras las acciones, los resultados y el estado del equipo de aventura. La conexión anterior se cierra y la segunda negocia un RNG de combate propio. Los hashes SHA-256 de los dos guardados permanecen idénticos a los de entrada.

| Caso | Negro 2 español | Blanco 2 español | Resultado |
| --- | --- | --- | --- |
| Dos individuales consecutivos | `revancha-b2-r1` | `revancha-w2-r1` | Dos victorias del anfitrión y dos derrotas del invitado. Cada combate empieza con los PS, PP y etapas de su propio inicio. |
| Corte en la primera orden | `reconexion-b2-r1` | `reconexion-w2-r1` | El relé local corta ambos sentidos al observar `0x107`. Los dos vuelven al mapa y completan un nuevo combate. El ensayo de Negro 2 añade 70 y 130 ms por sentido. |
| Dos combates cruzados con la expansión | `revancha-cruzada-moderna-r1` | `revancha-cruzada-moderna-r1` | Blanco 2 aloja y Negro 2 se une. Ambos combates registran Lycanroc Nocturno, Fuerza Lunar, +1 de Ataque Especial por Coránima y Pluma Feérica equipada. |

La prueba habitual de Rust pasó con 249 casos. Los replays usan dos instancias locales con equipos preparados en copias. La reconexión inicia un combate nuevo tras volver al mapa. Quedan las pruebas a través de Internet y el flujo gráfico del launcher.

### Equipo actual y menús antes de confirmar

Runtime `a439fb1`, Gen5 139. `equipo-actual-b2-r1` y `equipo-actual-w2-r1` perdían el enlace inicial al pasar varios segundos en la bolsa. El reloj de red dependía de `FieldmapProc_Update`, que deja de actualizarse al abrir ese menú. La espera ahora atiende el puerto al presentar cada fotograma hasta comenzar un combate.

En `equipo-actual-b2-r2` y `equipo-actual-w2-r2`, el anfitrión empezó con Lycanroc Nocturno sin objeto, abrió la bolsa y equipó el Saquito Fragante (704) recogido previamente. El equipo de combate se preparó en una copia de ese guardado. La entrada táctil eligió el objeto y la captura `host-pantallas/frame-06300.png` confirma la acción «Dar». Ambos motores recibieron en combate especie 851, forma nocturna y objeto 704, ejecutaron Fuerza Lunar y registraron el aumento de Coránima. No se repitió la negociación durante la preparación del equipo. En ambas ediciones regresaron al campo con el equipo previo al combate y el mismo SHA-256 del archivo de partida.

Se aprobaron 249 pruebas habituales de Rust después del ajuste. Los cinco CTest y las seis optativas de Rust se repitieron también en el checkpoint de reconexión. [Reproducción](BUILD.md#pruebas-del-coliseo-local)

### Coliseo directo por IP y puerto

Runtime `704649f`, Gen5 139. Dos procesos de Gen5 ejecutaron el motor nativo y sus menús por TCP en la interfaz Wi-Fi del mismo ordenador. El auditor prepara copias de las partidas y comprueba RNG, resultado, trazas de las acciones y estado del equipo al regresar al mapa. Los SHA-256 de `save.bin` y `firmware.bin` coincidieron con los de entrada en cada ejecución aprobada. Las rutas de esta tabla cuelgan de `build-pokemon/qa-auditoria-combate/enlace-local`.

| Caso | Evidencia | Resultado |
| --- | --- | --- |
| Individual, Negro 2 | `directa-ip-individual-b2-r2` | RNG idéntico, victoria y derrota, ambos de vuelta al mapa. |
| Dobles, anfitrión Blanco 2 e invitado Negro 2 | `directa-ip-dobles-cruzados-r2` | Lycanroc Nocturno con Coránima y Pluma Feérica. Surf logra dos KO y su aliado activa Absorbe Agua. Coránima sube dos etapas. Coinciden PS, PP, turnos y resultado en los dos motores. |
| Revancha individual cruzada, anfitrión Negro 2 e invitado Blanco 2 | `directa-ip-revancha-cruzada-r1` | Sondeo inicial del puerto y dos combates consecutivos con la expansión. Cada uno negocia su RNG y restaura el equipo de aventura. |
| Mega temporal, Blanco 2 | `directa-ip-mega-w2-r2` | El invitado elige MEGA. Ambos motores observan Mega-Charizard X y su habilidad propia. El equipo previo se recupera al volver al campo. |
| Mega permanente, Negro 2 | `directa-ip-mega-permanente-b2-r1` | Mega-Charizard X participa sin piedra y mantiene su forma en el equipo de aventura. |
| Corte y reconexión, Blanco 2 | `directa-ip-puerto-reconexion-w2-r1` | El anfitrión mantiene el puerto después de un sondeo vacío. Con demoras añadidas de 70 y 130 ms por sentido y un corte en la primera orden, ambos vuelven al mapa y disputan un combate nuevo. |
| IPv6, Blanco 2 | `directa-ipv6-w2-r1` | Individual por `::1` en la interfaz de bucle local. |
| Rechazo de datos, Blanco 2 | `directa-ip-reglas-w2-r1` | Los dos procesos cierran el enlace antes de aceptar un equipo al detectar diferencias en las tablas de combate. |
| Rechazo de versión y formato, Negro 2 | `directa-ip-negociacion-r2` | Un cliente de prueba modifica un campo del saludo por caso. El runtime rechaza ambas discrepancias y conserva el guardado y firmware. |

En el primer doble, el invitado llegó al mapa después del último fotograma de trazas previsto. La segunda ejecución dio margen para registrar el retorno. El primer replay de mega repetía R y A antes de que el menú de movimientos estuviese abierto. La revisión abre «Luchar», activa R y después confirma el movimiento.

Se aprobó la compilación release, 251 casos habituales de Rust, las seis pruebas optativas en procesos separados y las cinco suites de CTest. El script PowerShell se comprobó con los archivos de una Randomlocke Gen5 139 y un ejecutable de prueba que registraba los argumentos y el entorno. Los replays nativos ejecutaron directamente el binario de Gen5. Quedan la aceptación entre dos ordenadores, el recorrido desde una partida real de cada jugador y la prueba por Internet desde redes distintas. [Reproducción](BUILD.md#coliseo-directo-por-ip-y-puerto)

## Candidata privada de Gen5 Expansion

Checkpoint de la candidata `2aa6f0a`, capacidad 139, y launcher `da2ab1a` (`3583c92` añade el Coliseo). Los primeros replays de evolución y Coliseo de esta ronda se hicieron con `e5aa61d`. Evidencias privadas bajo `build-pokemon/qa-auditoria-combate/beta-privada`. Las entradas que siguen usan ROM españolas y copias de QA.

**Evolución en el motor original.** `evolucion-r3` usa las semillas Caos `acceso-evolutivo-24` y `acceso-evolutivo-70` sin cambiar el G5RP. La copia de QA prepara el Pokémon, su nivel, la experiencia y el objeto equipado. El replay abre la bolsa, usa Caramelo Raro, ejecuta la evolución y guarda mediante el juego. Ambos bancos pasan CRC y conservan la especie y el objeto esperados.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Spritzee con Saquito Fragante y Swirlix con Dulce de Nata | Ambos evolucionan y consumen su objeto | Mismo resultado |
| Spritzee con Dulce de Nata por debajo del nivel 27 | Conserva especie y objeto | Mismo resultado |
| Swirlix sube al 27 sin objeto | Slurpuff | Slurpuff |
| Karrablast y Shelmet suben al 32 | Escavalier y Accelgor | Escavalier y Accelgor |

El primer replay actuó en el bolsillo de Objetos y la segunda ronda llegó a la evolución pero venció el límite de tiempo antes de guardar. La revisión entra en Medicinas y permite 110 s. El control de publicación no admite ensayos donde solo se vea el mensaje de evolución sin escritura válida.

**Segunda ronda de evoluciones.** `evolucion-r4` verifica en ambas ediciones a Lickitung al nivel 35 y Spritzee al 27 sin objeto. Poipole evoluciona con Pulso Dragón y conserva su especie al subir con otro ataque. Los ocho replays guardan el resultado y validan ambos bancos. El caso de Poipole parte del ataque preparado en el equipo. Sigue pendiente enseñarlo desde el menú del tutor.

**Cordón Unión.** `obtencion-evolutivos.json` encontró cero apariciones del ítem 702 en tablas de suelo y de objetos equipados salvajes de Caos 24, y una de cada fuente en Caos 70 en ambas ediciones. Con `2aa6f0a`, los seis replays de `evolucion-r5` sobre Caos 24 comprueban Kadabra al 45, su control al 44 y Boldore al 40 en cada edición. Ningún ejemplar lleva Cordón. Los resultados coinciden en los dos bancos de cada guardado.

**Progresión inicial.** `arranques` ejecuta la introducción desde Nueva partida con dos semillas por edición y confirma Ciudad Engobe en el fotograma 13 200. `rival` continúa el replay largo desde el principio. Ese recorrido llega al mapa pero deja pendiente la selección del inicial. `rival-desde-mirador` parte de guardados españoles anteriores a la entrega, selecciona el inicial del parche e inicia el primer combate. Con Caos 24, Keldeo derrota al Cramorant del rival y termina con 16/25 PS en Negro 2 y 17/25 en Blanco 2. Con Caos 70, Necrozma cae ante Eternatus en ambas ediciones. `primer-rival-guardados` verifica la victoria de Negro 2 con Caos 24 (Cramorant queda a 0 PS en el turno 3) y la derrota de Blanco 2 con Caos 70 (Necrozma queda a 0 PS en el turno 2). Los dos casos guardaron en el Centro Pokémon. Las copias se abrieron con `2aa6f0a` en `recarga-tras-rival`. Se recuperó el control del personaje. Los siguientes replays salieron del Centro, ejecutaron los diálogos de entrega de Ciudad Engobe y guardaron fuera. En `post-rival-entregas-r2`, los dos bancos de cada copia conservan el inicial, la zona 427, 10 Poké Balls y el Mapa de Teselia. El primer intento terminó durante el diálogo y no guardó. El replay final deja tiempo para completar la escena antes de abrir el menú. Queda el recorrido hasta la primera medalla y del resto de la aventura al postgame.

**Ruta 19 y primera medalla.** En `ruta19-real`, Negro 2 Caos 24 y Blanco 2 Caos 70 retomaron las copias guardadas en Ciudad Engobe. Pasaron por la caseta, vieron el tutorial de Bel en el motor original y guardaron en la zona 437 con el inicial, 10 Poké Balls, una Poción y el Mapa de Teselia en ambos bancos. El usuario continuó manualmente desde esa copia de Negro 2 hasta ganar la Medalla Base. El checkpoint `primera-medalla-b2-caos24` conserva la partida con la zona 435 y el bit de la medalla activo en ambos bancos. Los CRC de la ficha y su tabla se comprobaron con `checked_block` (bloque 0x34, desplazamiento 0x21100, tamaño 0xf0). Blanco 2 sigue verificado hasta Ruta 19.

**Datos y determinismo.** `catalogos-y-progresion.json` registra cuatro combinaciones de edición y semilla. Cada tabla contiene 814 filas de entrenadores, con referencias de especie, nivel y movimiento comprobadas y ocho caps informativos. El generador repitió cada semilla dos veces y reprodujo las cuatro huellas históricas. El escáner no encontró OHKO, Metrónomo ni Superguarda en las fuentes que cubre. La inspección encontró 10 evoluciones por movimiento ausente del aprendizaje por nivel de los cuatro parches. Las rutas alternativas se construyen a la carga y respetan las filas anteriores.

**Coliseo.** `coliseo-semillas/combate-24` completó un doble directo de Negro 2 contra Blanco 2 en el mismo ordenador con la semilla Caos 24. Los dos motores coincidieron en RNG, ataques, KO, PS, PP, etapas y restauración del equipo. Guardados y firmware conservaron sus hashes. `coliseo-datos.json` confirma por datos que ambas ediciones comparten las huellas de combate de la semilla 24 y que las tablas personales cambian entre 24 y 70. El adaptador gráfico validó la ruta de anfitrión e invitado con un ejecutable de prueba, incluido IPv6, la protección de la partida y los rechazos de edición, dirección y puerto. Queda la aceptación LAN e Internet entre dos ordenadores.

**Interfaz del launcher.** En el perfil de `launcher-qa` se ejecutó «Actualizar port» en Negro 2 desde una instalación anterior. Con el port listo, la ficha de una Randomlocke Caos 24 permitió alojar y unirse por IP y puerto. La interfaz lanzó el Gen5 real, que negoció los dos roles con Blanco 2 por bucle local y cargó el mapa de Ruta 19. Los perfiles conservaron sus guardados y firmware. En esta parte se probó la apertura del enlace y del juego. El doble completo corresponde al replay anterior.

**Regresión de captura en la candidata.** `captura-139` repite en los dos ports cuatro capturas con `2aa6f0a`: Alcremie forma 30 en las filas 975 y 1452, y Pecharunt (nacional 1025, interno 1131) enviado al PC con el equipo lleno. Los CRC nativos y G5D1 son válidos en ambos bancos de los cuatro guardados. La caja conserva el ejemplar de Pecharunt en la primera plaza en ambos bancos. El fixture activa captura garantizada y selecciona el encuentro para ejercer los límites del motor.

**Primera activación.** En el primer ZIP el selector quedaba oculto en perfiles que aún no tenían un paquete. `da2ab1a` permite activar el primero desde Instalación. La prueba con el backend rechazó el paquete de la edición contraria sin crear el marcador y activó el correcto con las cuatro huellas intactas en cada edición española. Los paquetes anteriores siguen usando la ruta de actualización. Con el launcher extraído del ZIP y sin configurar `WL_GEN5_EXE`, ambas ediciones mostraron «Paquete activo» al seleccionar su G5RP en el diálogo de Windows. Negro 2 creó `QA Candidata 139 B2` con preset Caos y semilla `beta-privada-ui-139`. Se compararon el parche y los tres auxiliares con el manifiesto (capacidad 139 y límite interno 1131). «Continuar partida» ejecutó el binario incluido y se vio la introducción. El guardado y el parche del perfil anterior conservaron sus huellas. En Blanco 2 se verificó la activación del paquete y queda generar y abrir la partida desde este ZIP.

**Actualización.** `actualizacion/{b2,w2}-candidata.log` registra estado `ready` con `2aa6f0a` en ambas cachés españolas con las rutas canónicas. Se conservaron los perfiles que apuntan a las semillas ya generadas.

**Batería.** 252 pruebas habituales de Rust, seis optativas en procesos separados con las ROM españolas y cinco suites de CTest aprobadas. La ejecución conjunta de optativas se descartó por la falta de rutas de ROM y porque winit solo admite un bucle gráfico por proceso. La puerta de progresión sigue abierta. [Instrucciones y pendientes](BETA_TESTERS.md)


## Regalos y premios de entrenadores

Launcher `dc5e732`, runtime `2aa6f0a`. `beta-privada/objetos-regalos-final` conserva la auditoría de las ROM españolas y sus parches. Caos 24 dio 190 entregas normales y una permutación de 64 ubicaciones de MT por edición. Se verificaron las ramas repetidas del Huevo Suerte y los cambios de ocho líneas de diálogo específico. Las referencias de Mapa (442) y Vuelo (421) se conservaron. Comparadas con la misma semilla con la opción desactivada, las tablas de entrenadores, especies y tiendas son iguales.

El replay de acceso a Ruta 19 comenzó en los guardados de `post-rival-entregas-r2`. El guardia dio Disco Bicho (604) en vez de Poción (17), terminó el tutorial de Bel y guardó en la zona 437. El lector comprobó una unidad del Disco, cero Pociones y el Mapa en ambos bancos de Negro 2 y Blanco 2. `ruta19-jugable/*/evidence.json` registra los resultados. Se conservaron las dos huellas históricas de Caos 24 con la opción desactivada y se generó por duplicado el parche con la opción activada. CTest aprobó las cinco suites.

Para reproducir el caso en la CLI, indicar `WL_BASE_PATCH` con `alcremie/<edición>/confites-r2/expansion.g5rp`, activar `WL_RAND_EXPANSION=1` y ejecutar `wl_pokemon_rand generate <rom> <edición> acceso-evolutivo-24 chaos <salida> <config>`. Las dos configuraciones de control y las trazas están junto al parche de cada edición. La cobertura de datos incluye los premios de gimnasio. La comprobación de bolsa de esta ronda se hizo en el regalo de la caseta. Quedan los premios dinámicos y los intercambios especiales fuera de las firmas de los guiones verificados.

## Compilación de la Beta 1 y registro de errores

Con el ZIP público verificado y una copia de la ROM española de Negro 2, `gen5 install <rom> --data-dir=<qa> --json` reprodujo el fallo sin GCC en PATH. El JSON registró el error de programa ausente y stderr quedó vacío. La ventana de la beta corregida inició `gen5 update` con la ruta absoluta al GCC MinGW-w64 detectado, sin configurar `WL_GEN5_CC` ni cambiar PATH. Evidencias locales bajo `build-pokemon/qa-auditoria-combate/beta-privada/compilacion-beta1`.

`ctest --test-dir build-pokemon --output-on-failure` superó 5/5 suites en el launcher `66dfe01`. El caso del adaptador comprueba que el detalle solo aparece en el log y que el lector interpreta respuestas de error superiores a 4096 bytes.

Negro 2 español pasó la recompilación con el GCC disponible y devolvió `ready` en la caché aislada. Después se completó «Actualizar port» desde la interfaz, el estado mostró «Instalación lista y verificada» y «Jugar» abrió la ventana nativa hasta la pantalla de créditos de inicio.

Blanco 2 español pasó la instalación desde una caché nueva con el mismo runtime y GCC. El resultado fue `ready`. La prueba de arranque sin ventana avanzó 2200 fotogramas y se inspeccionó la captura de la introducción.

## Correcciones de la Beta 1 (Beta 2 local)

Launcher `f77c13b`, runtime `8f4d062`. Evidencias en `build-pokemon/qa-auditoria-combate/beta2-auditoria`. Rust 247 + 5 pruebas habituales y seis optativas; CTest 5 de 5.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Premios: los 148 entrenadores varían en 20 semillas y el control apagado los conserva | PASS | PASS |
| Premio jugado contra un Pokémon Ranger y un líder, guardado de origen intacto | PASS | PASS |
| Azote Torrencial en combate antes de `64f380a` | PASS | FAIL (sin traza del ataque) |
| Azote Torrencial en combate con `64f380a` | PASS | PASS |
| Auditor de textos: sin nombres vacíos ni mensajes de uso incoherentes | PASS | PASS |
| Progresión con suelo, 30 semillas y 30 controles: iniciales ≤ 350, etapa y potencia por hueco, tamaño de equipos con dos extras | PASS | PASS |
| ZIP de la Beta 2 extraído: huellas de `versiones.json` y `gen5 version` | PASS | |

BST medio de los salvajes con progresión (sin ella, unos 407 en todas las fases): inicio 307, intermedio 354, avanzado 400, postgame 384.

## Nombres largos de movimiento (ajuste por anchura)

Gen5 `b990546`, launcher con `restore_truncated_move_names`. Detalle en `QA_NOMBRES_MOVIMIENTOS.md`.

| Caso | Negro 2 | Blanco 2 |
| --- | --- | --- |
| Atlas: 834 nombres en 10 pantallas, ninguno recortado | PASS | PASS |
| Ficha del ataque en combate con Canto Encantador: antes cortado («Canto Encantado»), después completo | PASS | PASS (después) |
| Resumen con los cuatro nombres más anchos: antes cortados, después completos | PASS | PASS (después) |
| Partida nueva: «Torm. Diamantes» en nombre, mayúsculas y tres mensajes | PASS | PASS |
| Rust `text_fit` (reparto del exceso) y CTest 5 de 5 | PASS | |

### 08/12/2026 · GCC automático

| Caso | Resultado |
| --- | --- |
| Instalación desde cero, reutilización, huella incorrecta, descarga cancelada y continuada, restos limpiados, extracción fallida y cancelada, carpeta común (`wl_pokemon_toolchain_tests`) | PASS (7 casos) |
| CTest completo | 6 de 6 |
| Descarga real de nuwen.net | Pendiente del permiso de Markel |

## Beta 2 Hotfix 1 (09/12/2026)

Launcher `ab3e53a`, runtime `3a0cd82`. Solo las pruebas técnicas mínimas y las obligatorias. Todo con copias en `build-hotfix/qa-*`; ninguna toca un guardado real.

| Prueba | Resultado |
|---|---|
| CTest | 6 de 6 |
| Compilación del launcher y de Gen5 (release) | Sin errores ni avisos nuevos |
| Migración de movimientos: siete casos (con y sin la opción, cada edición, dos veces, interrumpida, fallida) | PASS, guardado idéntico en todos ([detalle](MIGRACION_MOVIMIENTOS_ENTRENADORES.md#pruebas-copias-build-hotfixqa-migraciont)) |
| Reparar el Mapa en la copia `t/m` | PASS: sin colisiones, guardado idéntico, idempotente |
| Paleta Hada en la copia `t/m` | 576 → 572, idempotente |
| Receta G5RD de 139b, B2 y W2 | Reconstrucción con el mismo SHA |
| Instalación automática: once casos | PASS ([detalle](INSTALACION_AUTOMATICA_EXPANSION.md#comprobaciones-hechas-con-copias)) |
| ZIP del candidato extraído | Las huellas coinciden con `versiones.json`; `gen5 version --json` da capacidad 140 |
| Launcher en un perfil aislado (`APPDATA` y `LOCALAPPDATA` propios) | Arranca y sigue abierto a los 8 s |
| Updater: `update.txt` 1.1.0-beta.2.1 firmado con una clave de prueba | Aceptado sobre beta.1 y beta.2; rechazado sobre beta.2.1 y beta.3 |

Sin probar jugando:

- Esc;
- Robasombra y los otros seis movimientos;
- los equipos de la v2;
- el aviso de migración en pantalla;
- el color Hada en todas las pantallas;
- la tarjeta de expansión con un índice servido.

Están en [QA_BETA_2_HOTFIX](QA_BETA_2_HOTFIX.md).

## Transición a Erronka Ports

09/12/2026. `tests/e2e/transicion-erronka.ps1`, sobre copias aisladas (`WL_LOCALAPPDATA`, `WL_APPDATA` y `WL_SHORTCUT_DIRS` apuntan a una carpeta de trabajo; los originales solo se leen) y un feed local en 127.0.0.1. **19 de 19** ([resultados](resultados-transicion-erronka.md)).

| Requisito | Casos |
|---|---|
| Actualización desde la Beta 2 | TR-01 (updater de la Beta 2 → Erronka, salud en ~7 s), TR-02 (retira `wii-launcher.exe`), TR-03 (acceso directo redirigido), TR-04 (copia de la Beta 2 en `.wl-backup`), TR-09 (registro) |
| Partidas con el mismo hash | TR-05, TR-12, TR-21: SHA-256 de cada archivo de la copia de `%APPDATA%\WiiLauncher` antes y después |
| Configuraciones | TR-07 (`prefs.ini`) |
| Instalaciones | TR-06 (2 929 archivos de la instalación de Negro 2 y la expansión, idénticos), TR-08 (el `gen5.exe` suelto no se toca) |
| Ports existentes | TR-13 y capturas: Wii Party y MP9 «Listo para jugar»; las partidas Pokémon aparecen en Partidas |
| Actualización fallida | TR-20 (Erronka no da salud → vuelta atrás a la Beta 2 en 60 s, sin `erronka-ports.exe`), TR-22 (acceso directo intacto), TR-23 (sin bucle: el aplicador se lanzó una vez) |
| Sin bucle ni rebaja | TR-10 (reabrir: consulta el feed y no reinstala), TR-11 (Erronka → 1.1.0-beta.2.2 con el updater nuevo), TR-30 (un `wii-launcher.exe` viejo no sustituye un `erronka-ports.exe` más nuevo) |
| Migración de «Mejores movimientos» | TR-40: en la copia de las partidas reales, 1 de 3 Randomlockes pendiente; migrada (7 407 movimientos en 1 896 Pokémon), guardado idéntico, segunda vez sin cambios; las otras dos no se tocan |

CTest de `build-erronka` (Gen5 enlazado): 6/6. `erronka-ports.exe --runtime gen5 version --json`: `0.1.0+ffd4f44d12`, expansión 140.

## Editor de partidas «PKHeX» (09/12/2026)

`wl_pokemon_savedit selftest` en copias de las cuatro partidas de este PC (Negro 2 expandida, Negro 2 sin empezar,
Blanco 2 Randomlocke antigua y Blanco 2 original): 124 comprobaciones correctas, 0 fallos y los originales con el mismo
SHA-256. Detección del juego abierto con procesos simulados (`gen5.exe run`, `erronka-ports.exe --runtime gen5 run`).
CTest 6/6. Detalle y matriz de las 16 comprobaciones en [QA_EDITOR_PARTIDAS](QA_EDITOR_PARTIDAS.md).
