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

Entorno: Windows 11 Pro 26300, i5-1334U, Iris Xe, 16 GB. gen5 `0.1.0+a0ede91dc6`. Rust 1.100.0 GNU, MinGW 15.2. Launcher en `3db889c`.

| ID | Estado | Evidencia |
|---|---|---|
| A01 | PASS | `cargo build --release --locked` exit 0, 231 s en frío. `cargo test --release --locked -- --test-threads=1`: 172 PASS, 6 ignorados por requerir ROM inglesa. Logs en `%LOCALAPPDATA%\Gen5Toolchain\logs\`. |
| U01 | PASS (sintético) | `wl_pokemon_gen5_tests` con `fake_gen5`: protocolo JSONL, snapshot al relanzar, edición distinta, ROM inválida, juego no compatible, español experimental instalable, cancelación por stdin, fallo sin rutas en el mensaje, ruta con espacios y «ñ», update con guardado intacto, perfil saneado, sin runtime → capacidades apagadas. Falta repetir con gen5 real. |
| L03 | PASS (pruebas) | `ctest --test-dir build-pokemon` 4/4 (`wl_tests`, cuentas y Pokémon). No se ejecutaron los juegos Wii. |
| A02–A06, G01–G07, B01–B04, S01–S04, L01, L02, I01 | BLOCKED | Falta la confirmación del origen de las ROM. |
| Resto | NOT RUN | — |
