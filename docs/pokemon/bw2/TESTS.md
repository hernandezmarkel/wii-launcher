# QA de la interfaz Pokémon V3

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
| A06 | B2 y W2 | PASS parcial | Reinstalar sobre la instalación existente desde el adapter: 10 s, Ready verificado. Update tras cambio de versión solo sintético. |
| G01 | W2 | PASS (smoke) | `w2-baseline` 2300 fotogramas: Juniper «¡Hooola! ¿Qué tal?» con acentos correctos. `intro-es.inputs` 13200: teclado de nombre en español (Á É Í…), llegada a Ciudad Engobe con 3D y diálogo «¿Diga? ¿Sí? ¿Quién es?». Intro inglesa de upstream se desincroniza (textos más largos). |
| G01 | B2 | PASS (smoke) | Mismo replay `intro-es.inputs` 13200 en Negro 2: mismo recorrido y escena final. Prueba independiente de la de W2. |
| G02 | W2 | BLOCKED | El checkpoint inglés `before-first-combat` (save upstream, no verificado por su autor) carga en la ROM española y llega al mirador, pero el diálogo de Bel se repite en bucle con solo A, y con abajo+izquierda (como en `battle.inputs`) la cámara queda en la escalera sin que empiece el combate. Sin ROM inglesa no se puede atribuir a la ROM española, al save o a los inputs. Requiere save propio del usuario antes del combate con el rival. |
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
