# Estado del módulo Pokémon

Actualizado el 24/11/2026. Etapa **PORT**, agente Claude. Rama local `claude-markel/pokemon-bw2-port` desde `codex/pokemon-ui-v3` (`81e5c11`, entrega UI de Sol). Instrucciones activas: [plan-claude](plan-claude/PROMPT_MAESTRO_CLAUDE.md). El paquete V3 de [plan](plan/README.md) queda como referencia de la fase UI.

## Expansión · relevo del 26/11/2026

El 27/11/2026, Gen5 capacidad 19 añadió MEGA a los combates triples y rotatorios. Las dos ediciones ejecutan la transformación al elegir el movimiento, recuperan la forma y habilidad activas al volver al campo y conservan los datos de las megas permanentes al guardar. [Pruebas](TESTS.md#mega-en-triples-y-rotatorios--capacidad-19) · [Relevo](HANDOFF.md#relevo-codex--mega-en-triples-y-rotatorios--27112026)

También se verificaron en ambas ediciones la activación del sustituto tras un debilitamiento, una activación para cada entrenador aliado y el guardado tras un triple con dos megas permanentes y una temporal. [Pruebas](TESTS.md#debilitamiento-y-entrenadores-aliados)

Gen5 capacidad 20 admite los 92 iconos propios de megapiedras generados con G5IT v3. Se verificaron los bancos gráficos y la bolsa en ambas ediciones. [Pruebas](TESTS.md#iconos-propios-de-megapiedras--capacidad-20)

Consulta la [matriz vigente](MATRIZ_EXPANSION.md) y el último checkpoint de [HANDOFF](HANDOFF.md). Se integraron los 26 objetos y se verificó la Gema Hada en ambas ediciones. El runtime con capacidad 9 muestra el número nacional de las especies ampliadas, aplica mentas persistentes y permite asignar IDs de habilidad de 16 bits. El randomizador expandido asigna datos por forma y el catálogo normal todavía usa el mapa de habilidades anterior.

Gen5 con capacidad 10 corrige el cierre del primer combate de la semilla expandida `relevo-sprites`. Blanco 2 y Negro 2 ganan el combate con Nickit y regresan al mapa. Los parches nuevos enlazan 275 animaciones nativas de una fase y respetan 12 banderas de movimiento del catálogo fijado. Los efectos exclusivos pendientes siguen en la matriz. [Pruebas](TESTS.md)

El runtime con capacidad 11 aplica la potencia condicional de Pataleta, comprobada tras Sorpresa y Protección en las dos ediciones. El generador de la expansión calcula el encuadre de cada sprite en combate. La silueta de Nickit se ve completa y los 752 cuadros de las especies añadidas cubren todo el dibujo en ambas bases.

## Fases del port

| Fase | Estado |
|---|---|
| F0 | Hecha. Toolchain local, upstream `a0ede91`, riesgos y relevo. |
| F1 | Hecha para lo accesible: build y pruebas upstream, inspección e instalación de ambas ROM españolas, arranque headless. |
| F2 | Parcial: `tools/pokemon-smoke.ps1` (estado aislado, watchdog, informe, código de salida) y `tools/pokemon-replays/` (intro en español, Continuar). Sin assertions semánticas automáticas: las capturas se revisan a mano. |
| F3 | Sin defectos atribuibles todavía. Abierto: bucle de diálogo con el checkpoint inglés antes del primer combate (ver TESTS G02). |
| F4 | Bloqueada en G02+ por falta de saves del usuario en español. |
| F5 | Adapter real probado con gen5 real y ambas ROM (inspección, instalación con SHA-256, snapshot, jugar con ajustes DS). Falta recorrido manual en la UI. |
| F6 | No iniciada (solo tiempos de build e instalación). |
| F7 | Parcial: runtime distribuible en local, diagnóstico y guía de beta. Publicación sin autorizar. |

## Por edición

| Edición | ROM | Instalación | Smoke |
|---|---|---|---|
| Blanco 2 | IRDS rev 0, CRC EA70C572 (experimental upstream) | OK, 303 s, 1,2 GB | Título, intro, nombre y Ciudad Engobe OK. Checkpoint inglés carga. |
| Negro 2 | IRES rev 0, CRC 06CE7DD3 (experimental upstream) | OK, 321 s, 1,2 GB | Título, intro, nombre y Ciudad Engobe OK. |

## Siguiente tarea exacta

1. Pedir al usuario saves en español de cada edición en puntos concretos (justo antes del combate con el rival, Ruta 20, primer gimnasio, Ciudad Porcelana) para G02–G04, S01 y B01–B03.
2. Recorrido manual de la UI con el proveedor real (L01 visual) y revisión en ventana de dos pantallas, mando y audio (R02–R04).
3. Hecho: SHA-256 de ROM, ajustes DS → `pc-settings.json`, diagnóstico y [BETA_TESTERS](BETA_TESTERS.md). Pendiente de autorización: meter `pokemongen5` (`tools/preparar-runtime-pokemon.ps1`) en el ZIP y la release.

# Etapa RANDOMIZER (Claude)

Rama `claude-markel/pokemon-bw2-randomizer` (desde `claude-markel/pokemon-bw2-port`). Runtime: `gen5-recomp`, rama `claude-markel/parche-rom` (`7b6e94e`, incluye el arreglo del teclado del mote). Instrucciones: [plan-randomizador](plan-randomizador/PROMPT_MAESTRO_CLAUDE_RANDOMIZADOR.md).

| Fase | Estado |
|---|---|
| R0 | Hecha. |
| R1 | Hecha: ruta A (parche G5RP por partida, DECISIONS R-D01), PoC real en Blanco 2. |
| R2 | Hecha: núcleo `pokemon/random`, PRNG con flujos, catálogo dinámico desde la ROM (649 especies, sin tope fijo), manifest. |
| R3 | Hecha a nivel de datos: salvajes, iniciales (con gráficos), entrenadores, habilidades (veto a Superguarda), movimientos y MT, objetos (suelo, equipados, tiendas, MT), sin OHKO en ambos bandos. Regalos y estáticos: sin soporte. |
| R4 | Hecha: partidas reales (`slots.json`, carpeta por partida), Randomlocke creada desde la UI y abierta con su parche; opciones sin soporte deshabilitadas. |
| R5 | Parcial: pruebas sintéticas y de datos en ambas ediciones; arranque real con parche hasta Ciudad Engobe. Falta ver iniciales, salvajes y entrenadores aleatorios en una partida real. |
| R6 | Entrega parcial: ver TESTS («QA del randomizador») y HANDOFF. |

Siguiente tarea exacta: con una Randomlocke real de cada edición, confirmar iniciales, primer combate con el rival y hierba de la Ruta 19; corregir lo que salga.

### Relevo Codex · S0

24/11/2026, propietario Codex. Launcher `claude-markel/pokemon-bw2-randomizer` en `3bca09fe40a136e1fa419241fd670e4e3be07316`. Runtime `claude-markel/parche-rom` en `7b6e94e26852cbf4715a96d0e6dad9add8184178`. Ambos árboles limpios, sin submódulos ni cambios pendientes que copiar. Se ven procesos Claude inactivos, sin compilador ni ejecución de Gen5. No se intervino en ellos. El usuario indica el relevo.

Los dos originales españoles están disponibles localmente. El binario Gen5 devuelve `0.1.0+7b6e94e268`. No se localiza la carpeta de QA anterior en `%LOCALAPPDATA%/Gen5Toolchain`. Se conservan commits y evidencias documentadas de generación/PoC, y se comprueba primero el contrato con `wl_pokemon_rand_tests`.

Ticket RZ-REAL, R5. Encontrar una instalación utilizable por edición o recuperar una base de prueba nueva solo si falta. Después comprobar consumo semántico del parche dentro del juego con el runtime y los replays existentes. C08 indirectos, regalos/estáticos, T22 y T23 siguen abiertos.

R5 continúa. Protección contra arranque vanilla de una Randomlocke dañada superó el test de adapter. Blanco 2 `EA70C572` restaurado con el runtime existente. Negro 2 `06CE7DD3` en preparación. RZ-REAL sigue abierto hasta ver resultados en partida.

### R5 · compilación y UI reales

El nuevo motor pasa las cinco suites CTest. Las ediciones españolas IRDS e IRES, revisión 0, generan sus parches y arrancan desde la UI real. El SHA-256 de cada copia instalada coincide con el original. Se corrigió el repintado al terminar los trabajos de catálogo y generación en segundo plano. Los replays siguen hasta el mirador para separar la prueba en partida de la prueba de arranque.

### R5 · datos observados en juego

25/11/2026. El selector de las dos ediciones españolas muestra el sprite, el nombre y el tipo principal de Ferroseed para la semilla `prueba-1` del preset Clásico. Bel entrega Ferroseed en cada ejecución independiente de Gen5. Se corrigió la mezcla de sprite aleatorio y nombre/tipo vanilla observada en la primera prueba. El motor del launcher queda en `wl-rand-gen5-3`, con el veto del Torneo Mundial comprobado sobre sus datos. RZ-REAL continúa con el primer combate y un encuentro salvaje por edición.

### R5 · primer combate superado y v4 compilada

En Blanco 2 y Negro 2 se observó el primer combate entre Ferroseed y Paras y el paso posterior al Centro Pokémon. El replay necesitaba dejar de hablar con Bel y encararse al rival. Los seis archivos locales de equipos especiales quedan cubiertos por el veto de v4. Sigue en ejecución la comprobación de Ruta 19 con dicha versión, estados separados y la misma semilla de prueba.

### R5 · guardados, habilidades y diálogos verificados

Las dos ediciones guardaron tras el combate inicial y el tutorial del Centro Pokémon. Una ejecución nueva cargó cada archivo aislado. El resumen de Ferroseed muestra Recurrente y Conversión, con Rompemoldes en Blanco 2 y Justiciero en Negro 2 para los ejemplares observados. Se reprodujo la referencia errónea a Tepig fuera del selector y v5 muestra Ferroseed en los dos replays. El trabajo pendiente de RZ-REAL continúa desde copias de los guardados, sin repetir el acceso a Ciudad Engobe.

### R5 · encuentros salvajes ejecutados

Los recorridos v5 llegan a la Ruta 19, terminan el tutorial y encuentran a Riolu en hierba en ambas ediciones españolas. Coinciden la especie y el intervalo de nivel de la tabla modificada. Los primeros lanzamientos de Poké Ball se ejecutaron dentro del juego. Falta observar la captura completada. Se prepara un guardado propio antes de pisar la hierba para que la repetición empiece en la ruta.

A nivel de datos se confirmaron las cuatro categorías de objetos activas por separado. La versión de trabajo sigue marcada como entrega parcial hasta cerrar las pruebas pendientes descritas en TESTS.

### R6 · cierre de la validación inicial

El motor `wl-rand-gen5-5` está compilado. Blanco 2 y Negro 2 españoles completaron arranque, recepción del inicial, primer combate, guardado y recarga, encuentro en hierba y captura. Los recorridos se hicieron con instalaciones y guardados de QA independientes. Las ROM mantienen los SHA-256 de origen.

El randomizador integrado queda validado para este recorrido y la matriz documentada. La entrega es parcial respecto de C10 y las pruebas avanzadas. Regalos y estáticos siguen deshabilitados. Faltan pruebas en juego de MT, efectos concretos de habilidad, jefes y equipos especiales. Los guardados locales más cercanos se quedan en Ruta 19. Para avanzar a los escenarios tardíos sin recorrer la aventura completa hacen falta checkpoints españoles preparados en estos puntos.

# Etapa EXPANSION (Claude)

25/11/2026. Rama `claude-markel/pokemon-bw2-randomizer` (sobre `1925a1f` de Sol). Runtime `gen5-recomp` `claude-markel/parche-rom` `434bdb8` (añade `romPatch` a `version --json`). Instrucciones: carpeta del usuario `claude_bw2_expansion` (PROMPT_MAESTRO_CLAUDE_EXPANSION, WORKFLOW_EXPANSION_GEN9).

| Fase | Estado |
|---|---|
| E0 | Hecha: [AUDITORIA_SOL](AUDITORIA_SOL.md). Gate superado; un defecto corregido. |
| E1 | Investigación hecha: [PLAN_EXPANSION](PLAN_EXPANSION.md). **BLOCKED**: decisión del usuario sobre la vía (A/B/C) y sobre una fuente de sprites con permiso. |
| E2–E8 | No iniciadas. |

Siguiente tarea exacta: con la decisión del usuario, microprototipo de límites (especie > 649 leída por el runtime en una instalación expandida separada, vanilla intacta) y catálogo común con estados.

### EXPANSION · vía C y catálogo común (E2 parcial)

25/11/2026. El usuario eligió la vía C (por fases, adaptadores por región verificados). Hecho: catálogo común de referencia `pokemon/random/{include/wl/pokemon/rand/catalog.h,src/catalog.cpp}` con importador determinista de Showdown (fuentes fijadas en `pokemon/random/FUENTES_CATALOGO.md`) y validador (especie base por número sin huecos, preevoluciones existentes, 18 tipos, stats 1–255, movimientos únicos). Estados DATA_ONLY/IMPLEMENTED/VERIFIED/BLOCKED/UNSUPPORTED; formas de Mega, Gigamax, Primigenia, Eternamax y Tera marcadas BLOCKED.

Resultado: 1025 especies base (Gen VI 72, VII 88, VIII 96, IX 120), 352 formas (136 bloqueadas), 835 movimientos, 317 habilidades; todo DATA_ONLY. Comparación con Blanco 2 (`compare-catalog`): 22 especies pasan a tipo Hada en Gen IX, 55 cambian de BST; 93 movimientos cambian de potencia, 14 de precisión y 3 de tipo. Vanilla no se toca.

Siguiente tarea exacta (EX-E2-LIMITES): localizar en el código ARM9/overlays de B2/W2 los límites de especie (649), tipos (17) y movimientos (559) con ayuda de pokebw2 y del recompilador; diseñar la instalación expandida (ROM modificada en local, `gen5 install` una vez) y el microprototipo de una especie > 649 leída por el runtime.

### EXPANSION · mapa de límites

25/11/2026. `LIMITES_EXPANSION.md`: especies 650–685 ocupadas (huevo y atrezo), Pokédex del guardado limitada a 672 especies y `lastSpecies` a 1023, habilidad de 8 bits (máximo 255 frente a 316), 17 tipos en tablas fijas. Diseño: índices internos propios 686+ con número nacional en el catálogo y formato de guardado expandido solo para partidas expandidas. Siguiente tarea exacta: microprototipo con una entrada nueva en el índice 710 del archivo personal (copia de una especie existente) usada en un encuentro de la Ruta 19 desde el guardado de QA de Sol, para ver qué rutas del código la aceptan o la rechazan.

### EXPANSION · microprototipo

Ver «Microprototipo E2» en `LIMITES_EXPANSION.md`: los archivos de datos admiten entradas nuevas y reubicación; el archivo de nombres no admite más entradas (bloquea el arranque); los gráficos necesitan índices propios. Siguiente tarea exacta: `WL_PROTO_SKIP="a/0/0/4 a/0/0/2"` y el replay de captura de Sol desde `runs/*w2-guardar-en-ruta19/state` para ver el encuentro con la especie 710.

### EXPANSION · prototipo en combate

25/11/2026. Blanco 2 español: un combate salvaje real con la especie 710 (datos de Pikachu) funciona; nombre «?????» y sprite del hueco ocupado, como se esperaba. Siguiente tarea exacta: diseñar el archivo de nombres de la expansión y el índice de gráficos propio (sin cambiar el número de entradas de `a/0/0/2` 90), probando que el nombre y el sprite correcto aparecen en ese mismo combate; después repetir en Negro 2.

### EXPANSION · nombres e índices altos

25/11/2026. Ver «Segunda ronda» en `LIMITES_EXPANSION.md`. Siguiente tarea exacta (EX-E2-HLE): en `gen5-recomp` localizar con pokebw2 la función que devuelve el nombre de especie y la que calcula el índice de gráficos; añadir en `hle.rs` una sustitución identificada por patrón (como `observes_options`) que sirva nombres y sprites de especies expandidas desde un archivo propio; probar con la especie 710 en el mismo replay de combate.

### EXPANSION · archivo de nombres

Ver «Tercera ronda» en `LIMITES_EXPANSION.md`: cualquier cambio en `a/0/0/2` 90 bloquea el arranque. Siguiente tarea exacta: traza de lecturas de cartucho del rango de `a/0/0/2` en el arranque con y sin parche (gen5) para encontrar la causa.

### EXPANSION · E2: nombres de especies nuevas resueltos

25/11/2026. El bloqueo al cambiar el archivo de nombres venía de la colocación: lo movido tras la región DSi de la ROM no se lee si el juego corre como DS. `gen5-recomp` `8f69258` (`romPatch: 2`) permite al parche mover la frontera NTR/TWL de la cabecera (solo la copia en memoria) y `RomPatch` lo hace solo cuando lo necesita. Archivo de nombres con 1026 entradas: arranca igual que vanilla. Especie 710 con nombre «Prototipo» en un combate real de Blanco 2; Negro 2 reproduce 46 500 fotogramas sin fallos. Detalle en `LIMITES_EXPANSION.md` (cuarta ronda). ctest 5/5; gen5 `rom_patch` 3/3.

Siguiente tarea exacta (EX-E2-GRAFICOS): repetir el prototipo de índice 754 con la frontera movida (gráficos propios detrás de los de formas) y medir si desaparece la lentitud; si funciona, los sprites nuevos van por datos; si no, por `PokeGra_LoadClAct*` en `hle.rs`.

### EXPANSION · E2: especie nueva visible en combate sin código

25/11/2026. Las especies nuevas usan índices internos desde 756: el juego busca el sprite de la especie `s` > 651 en `(s − 2)·20`, y hasta el archivo 15 065 están las formas y sus paletas. Especie 756 con datos, movimientos, nombre y sprite propios: combate normal en Blanco 2; la captura no se llegó a completar en el replay (`LIMITES_EXPANSION.md`, quinta ronda).

Siguiente tarea exacta (EX-E2-ICONOS): con el mismo prototipo, comprobar icono (`a/0/0/7`), grito, Pokédex y guardado de la especie 756 tras capturarla (equipo, caja, guardar y recargar).

### EXPANSION · E2: especie nueva en el equipo

25/11/2026. Causa del «Huevo malo»: protección del overlay 36 que corrompe a propósito todo Pokémon con especie > 649 al volver del combate. `gen5-recomp` `cbf4a0f` añade el gancho `SpeciesLimit` (activo solo con `GEN5_SPECIES_LIMIT`). Con él y el icono añadido, la especie 756 aparece en el equipo con su nombre, nivel y PS (`LIMITES_EXPANSION.md`, séptima ronda).

Siguiente tarea exacta (EX-E2-ICONOS): gancho para la paleta del icono de especies ≥ 756 (tabla `sPokeIconPalettes`), luego resumen, caja y guardar/cargar. Inventario pendiente: 32 comparaciones más con 649 en el código.

### EXPANSION · E2: especie nueva jugable de principio a fin (prototipo)

26/11/2026. Con los ganchos `SpeciesLimit` y `IconPalette` de gen5 (`cbf4a0f`, `dead762`) la especie 756 como inicial combate, aparece en el equipo con icono de su color, muestra su pantalla de datos y sobrevive a guardar y cargar (`LIMITES_EXPANSION.md`, rondas 7–9).

Siguiente tarea exacta (EX-E2-POKEDEX): número de Pokédex de la pantalla de datos y registro en una Pokédex ampliada (guardado expandido aparte); después caja (PC) y revisar las 32 comparaciones con 649 restantes.

### Relevo de habilidades y formas del 27/11/2026

La generación de Randomlocke admite el ID 263 y fija la huella de G5AB v2. Ambas ediciones ejecutan su efecto de combate en ataques Dragón físicos y especiales. Los mapas con manejadores heredados se consideran provisionales. Se separaron 58 formas originales que compartían datos. El catálogo cuenta 82 formas con fila propia y los encuentros conservan la forma original cuando el sorteo devuelve la misma especie.

Shellos del Mar Este conservó la forma 1 y la habilidad 263 tras captura, dos guardados y recarga. El depósito, la recarga de la caja y la retirada conservan ambos datos. La ficha rápida del PC muestra Mandíbula Dragón. Quedan la revisión de otros consumidores de IDs de habilidad, los efectos modernos restantes y las formas temporales de combate. [Matriz vigente](MATRIZ_EXPANSION.md) · [Pruebas](TESTS.md#mandíbula-dragón-y-formas-compartidas)

### Habilidades modernas · capacidad 21

27/11/2026. Inventario completo de los IDs 165–314. En Blanco 2 y Negro 2 se verificaron en combate Garra Dura, Fuerza Cerebral, Peluche, Punk Rock y Escama de Hielo. Se confirmó su sorteo determinista y su persistencia con guardado y recarga. Mandíbula Dragón y Puño Férreo superaron la regresión. El bloque de daño deja 6 verificadas, 0 parciales, 35 provisionales y 109 pendientes. [Inventario](INVENTARIO_HABILIDADES.md) · [Pruebas](TESTS.md#garra-dura-y-fuerza-cerebral--capacidad-21)

### Prioridad de movimiento · capacidad 22

27/11/2026. Alas Vendaval cambia el orden real de acción en ambas ediciones y funciona con megas permanentes. Una mega temporal que la obtiene al transformarse la aplica desde el turno siguiente. El grupo queda con 6 verificadas, 1 parcial, 35 provisionales y 108 pendientes. [Pruebas](TESTS.md#alas-vendaval--capacidad-22)


## 06/12/2026 · Objetivo de la primera versión

Fase 05 en curso, Gen5 139 `fd0752f` y launcher `ac4a163` como base de este cambio de prioridades. La versión 1.0 debe completar la aventura de Randomlocke en ambos ports e incluir combates privados por Internet, individuales y dobles, con equipos de las partidas. Los sistemas cooperativos del Dualocke siguen en el backlog. El cierre exige resultados de progresión, compatibilidad de guardados, integración gráfica y combates en dos equipos. [Workflow](PLAN_EXPANSION.md#workflow-vigente-de-la-versión-10) · [Relevo](HANDOFF.md)

## 07/12/2026 · Coliseo por IP y puerto

Gen5 139 habilita sesiones directas en el motor original. El anfitrión configura el puerto TCP y el invitado usa IP y puerto. Se verificó el enlace cruzado con la expansión en dos procesos del mismo PC. Queda la aceptación entre dos ordenadores por LAN e Internet. La fase 05 sigue abierta por el acceso a las dos evoluciones equipadas desde una partida normal. El intercambio entre jugadores queda aplazado. [Workflow](PLAN_EXPANSION.md#workflow-vigente-de-la-versión-10) · [Pruebas](TESTS.md#coliseo-directo-por-ip-y-puerto)
