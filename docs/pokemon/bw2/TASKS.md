# Tareas

- [x] S0. Auditoría, worktree y copia íntegra del paquete V3.
- [x] S1. Contrato de port, configuración y snapshots con pruebas sintéticas.
- [x] S2. Diseño nativo, catálogo, navegación, temas y movimiento reducido.
- [x] S3a/b. Fichas, instalación, DS, partidas y Randomlocke.
- [x] S3c/d. Dualocke, perfiles, privacidad, copias y ajustes de interacción.
- [x] S4. Matriz ejecutada, recorridos, capturas y regresiones registradas. Quedan las comprobaciones de entorno de U22.
- [x] S5. Contrato y entrega para el relevo.
- [ ] Aprobación visual del usuario.
- [ ] Con aprobación, F0/F1 de Claude. Validar el baseline de Blanco 2 y Negro 2 y preparar adapter real en F5.

## Port base (Claude, plan-claude)

| ID | Dep. | Dueño | Criterio | Estado |
|---|---|---|---|---|
| P-F0 | — | Claude | Inventario, toolchain local, upstream fijado, documentos de relevo | DONE (`3db889c` y este checkpoint) |
| P-F1-BUILD | P-F0 | Claude | gen5 compila con `--locked` y pasa sus pruebas sin ROM | DONE (231 s, 172 PASS / 6 ignorados) |
| P-F1-ROM | P-F1-BUILD | Claude | `inspect` + `install` + `boot` de Blanco 2 y Negro 2 por separado | DONE (TESTS A02, A04, G01) |
| P-F2-HARNESS | P-F1-ROM | Claude | Smoke headless con timeout, código de salida y assertions por edición | DOING: tools/pokemon-smoke.ps1 sin assertions semánticas |
| P-F4-SAVES | P-F2-HARNESS | Usuario | Saves en español antes del rival, Ruta 20, gimnasio 1 y Porcelana por edición | BLOCKED: pedirlos al usuario |
| P-F3-MOTE | — | Claude | Con pantalla única, el teclado del mote tras elegir inicial queda oculto (informe del usuario, Blanco 2) | DOING: arreglo en gen5-recomp `claude-markel/teclado-mote` d8f4c73 con prueba unitaria; falta compilar (gen5.exe en uso) y que el usuario lo confirme |
| P-F3-RIVAL | — | Claude | Bucle de diálogo antes del primer combate | DONE: no se da en una partida española real (G02 humano PASS); solo con el checkpoint inglés |
| P-F5-ADAPTER | P-F0 | Claude | Adapter real conectado a la UI, sin mock en producción | DOING: probado con gen5 real y ambas ROM; falta recorrido manual en la UI |
| P-F5-SHA256 | P-F5-ADAPTER | Claude | SHA-256 local de la ROM además del CRC de upstream | DONE: se calcula al inspeccionar y se exige igual al instalar (ctest + flujo real W2) |
| P-F5-SETTINGS | P-F1-ROM | Claude | Mapear Pantallas y controles al esquema real de `pc-settings.json` | DONE parcial: distribución, escala, pantalla completa y continuar; táctil y asignaciones no tienen equivalente (F1 en el juego) |
| P-F5-SAVES | P-F1-ROM | Claude | Copias de seguridad del guardado antes de jugar y servicio de partidas | TODO (capacidad `saves` apagada) |
| P-F7-PACK | P-F5-ADAPTER | Claude | Empaquetar `gen5.exe` y un MinGW portable en `pokemon\gen5\` del ZIP, solo artefactos autorizados | DOING: `tools/preparar-runtime-pokemon.ps1` prepara la carpeta en local; meterla en el ZIP y en una release necesita autorización |

## Randomizador (Claude)

| ID | Criterio | Estado |
|---|---|---|
| RZ-R1 | Parche consumido por el port real sin recompilar | DONE (PoC de texto, `2cc733d`) |
| RZ-CORE | Núcleo determinista, catálogo dinámico, manifest | DONE (`8bfbbf1`, ctest `wl_pokemon_rand_tests`) |
| RZ-DATA | Categorías de R3 sobre datos, sin OHKO ni Superguarda | DONE (escaneo en ambas ediciones) |
| RZ-UI | Crear y continuar Randomlocke desde la UI, aislada | DONE (`66df21d` y siguientes) |
| RZ-REAL | Ver iniciales, salvajes y entrenadores aleatorios en partida real de cada edición | DONE para ejecución básica: inicial, primer combate y encuentro salvaje en ambas ediciones. T06 completa con captura en ambas ediciones. |
| RZ-GIFTS | Regalos y Pokémon estáticos (scripts) | TODO, opción deshabilitada |
| RZ-CAPS | Level Caps con bloqueo/estricto; Nuzlocke asistido/estricto | TODO, deshabilitados (solo informativo/manual) |
| RZ-CRY | Grito de los iniciales (overlay 316, código) | TODO, limitación documentada |

## Expansión · movimientos de combate

- [x] Separar los scripts de ataques ampliados de los efectos de escena y repetir el primer combate con la semilla afectada en ambas ediciones.
- [x] Comprobar los 275 scripts de una fase y las banderas de las bases nuevas contra el catálogo fijado.
- [ ] Probar en combate las interacciones importadas. Empezar por Paso Dimensional y Protección, un movimiento de sonido frente a Sustituto y uno de puño con Puño Férreo.
- [x] Registrar el resultado del turno anterior para Pataleta y comprobar en ambas ROM el retroceso de Sorpresa y Protección.
- [ ] Verificar inmunidad, recarga, cambio, reflejos y reacciones múltiples antes de dar por completo el movimiento.

### Inventario S1 del relevo

| Requisito | Datos, UI y estado de verificación |
|---|---|
| C01–C03 | UI de Sol y catálogo base Gen V activo. Generaciones, exclusiones y BST llegan a los pools; Gen VI–IX y formas avanzadas quedan fuera de la base. T17 revalidada con restricciones. |
| C04–C05 | NARC salvajes y script de iniciales, gráficos y variantes del rival. T05/T06 de datos; ejecución semántica en curso. |
| C06–C08 | Habilidades, Superguarda, movimientos, MT y fuentes conocidas, ambos idiomas españoles. T12 ampliada a Metrónomo, MT y tutores. Fuentes especiales pendientes. |
| C09–C11 | Entrenadores y objetos del suelo, equipados, tiendas y MT. Regalos no verificados y deshabilitados. No se reescriben stats/tipos/evoluciones. |
| C12–C13 | Level Cap indicativo y modo Nuzlocke manual. |
| C14–C15 | RNG y presets existentes, hashes y algoritmo actualizado. T02/T03 comprobados en ambas ediciones. |
| C16–C17 | Partidas independientes, staging seguro y rechazo de arranque sin parche/por revisión. T22/T23 pendientes a nivel de save real. |
| C18 | La sincronización Pokémon no tiene proveedor activo. Sin interacción con el backend de cuenta. |

### Prioridades del relevo en R5

- [x] T05 selector español y entrega del inicial aleatorio, Blanco 2 y Negro 2. Revisar el paso del rival en los replays siguientes.
- [x] T12 tabla local del Torneo Mundial auditada y saneada. Revisar fuentes de movimientos fijados fuera de las tablas registradas en TESTS.
- [ ] RZ-REAL. Completar el primer combate, comprobar su especie y movimiento, guardar el resultado en QA y llegar a la hierba de la Ruta 19 en cada edición.
- [ ] RZ-GIFTS. Verificar la semántica por script y edición antes de habilitar regalos y encuentros estáticos.

- [x] T05 · primer combate contra el rival observado en cada edición.
- [x] T12 · seis archivos locales de equipos especiales. Quedan fuentes de scripts o eventos no identificadas.
- [ ] T06 · observar encuentro y captura en Ruta 19. Las tablas de encuentros de v4 coinciden exactamente con las de v3 para el mismo preset y semilla.

- [x] T22 · escritura y recarga aisladas después del primer combate en ambas ediciones.
- [x] T07/T10 Parcial · resumen real con movimientos y habilidad aleatorios en las dos ediciones. Quedan las pruebas focalizadas de activación de habilidad y aprendizaje al subir de nivel.
- [x] T05 · nombre del inicial recibido en la despedida de Ciudad Engobe, corregido y verificado en ambas ediciones.

- [x] T06 · encuentro independiente en hierba de la Ruta 19 en Blanco 2 y Negro 2 con v5.
- [x] T06 · captura de Kirlia completa en Blanco 2 y Negro 2. Checkpoints previos disponibles en HANDOFF.
- [x] T15/T16 datos · activar por separado los objetos del suelo, equipados, tienda y MT. La parte de regalos y el uso en juego siguen pendientes.

### Siguiente tramo del relevo

- [ ] C10/RZ-GIFTS. Clasificar entregas opcionales y estáticos por script y revisión, verificar protección de progreso y comprobar cada primera entrega en juego. Mantener el ajuste deshabilitado hasta pasar ese criterio.
- [ ] T07, T09, T10, T11 y T14. Con checkpoints de progreso, activar habilidad y observar su efecto, evolución, aprendizaje por nivel y por MT, y un combate de jefe. T05 y T06 ya están cerrados para las dos revisiones españolas.
- [ ] T22–T24 y T26–T28. Permanecen pendientes el ensayo real de una aventura y dos runs de la misma edición tras reinicio, los fallos reales de disco/permisos y los conflictos de proveedor cuando esté disponible.

## Expansión (Claude)

| ID | Criterio | Estado |
|---|---|---|
| EX-E0 | Auditoría de Sol y gate | DONE (`AUDITORIA_SOL.md`) |
| EX-E0-FIX | Detección del runtime con parches por capacidad, no por versión | DONE (gen5 `434bdb8`) |
| EX-E1 | Plan con evidencia y vía elegida | DONE: vía C elegida por el usuario (25/11) |
| EX-E2-CAT | Catálogo común Gen I–IX importado y validado | DONE: 1025 especies, 352 formas, 835 movimientos, 317 habilidades, todo DATA_ONLY |
| EX-E2-LIMITES | Límites de especie/tipo/movimiento en el código y microprototipo >649 | DOING: mapa hecho (`LIMITES_EXPANSION.md`); falta el microprototipo |
| EX-E2+ | Catálogo común, límites, Hada, especies, habilidades, movimientos, objetos | TODO |
| EX-SPRITES | Descarga local fijada de PokeAPI/sprites (BW), conversión a NCGR/NCLR 4bpp + iconos, y créditos visibles de los spriters de Smogon (en la UI de la instalación expandida y en un CREDITOS junto a ella; requisito del usuario) | TODO (tras el prototipo >649) |
| EX-E2-NOMBRES | Nombres de especies nuevas | DONE: archivo de nombres ampliado + frontera NTR/TWL (gen5 `8f69258`) |
| EX-E2-GRAFICOS | Sprites de especies nuevas | DONE en combate: índices internos desde 756, sprite en (s − 2)·20 |
| EX-E2-ICONOS | Icono, grito, Pokédex y guardado de especies ≥ 756 | TODO (siguiente) |

### Habilidades ampliadas y formas

- [x] Activar G5AB v2 en las semillas de la expansión, con huella de la tabla y comprobación de capacidad.
- [x] Separar las 58 formas originales declaradas que compartían datos y verificar el contenido de sus filas en ambas ROM.
- [x] Proteger la tabla regional de los sorteos de datos personales.
- [x] Verificar guardado, recarga, depósito y retirada de 263 en ambas ediciones con los dos bancos válidos.
- [x] Corregir la etiqueta de la ficha rápida del PC y verificarla al cargar la caja.
- [ ] Ampliar el filtro del PC, la IA y los chequeos posteriores al combate.
- [ ] Implementar el estado de mega temporal separado del Pokémon persistente. Probar cambio, retirada, fin del combate y captura de mega permanente antes de activar estos casos en encuentros normales.
