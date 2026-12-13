# Handoff · BUG-06, ficha de habilidad en combate — 13/12/2026

Ramas locales `codex/hotfix-mega-ability-display`. El PWT sigue corregido. Gen5 `f76dcd3bfc5a7dd83e2700fa5b0e7ccbe425b8a0`, capacidad 140. La [beta.3.5 está publicada](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.3.5) con los manifiestos firmados. [Evidencia e integración para Kai](QA_HOTFIX_MEGA_ABILITY.md).

- El cliente recibe la habilidad de la mega temporal y la ficha consulta el combatiente asociado a la fila. El nombre ampliado usa el mismo ID que la descripción. La anulación conserva la identidad que se muestra.
- Se reprodujo el fallo y se verificó la corrección en ambas ediciones. La partida y la semilla siguen siendo válidas. Compilar y usar **Actualizar port** para instalar la ficha corregida de ov287.
- Continuar la validación con los perfiles de los testers cuando usen la beta.3.5. El cambio de BUG-06 deja el trabajo restante de descripciones en BUG-05.

# Handoff · Hotfix del Torneo Fayenza — 12/12/2026

Ramas locales `codex/hotfix-pwt-crash` en launcher y runtime. La [beta.3.4](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.3.4) está publicada con Gen5 `39ba835657babbeff2e03a34547ac59b742ca46e`, capacidad 140. [Informe para Kai y reproducción](QA_HOTFIX_PWT_FAYENZA.md).

- El despachador de Gen5 confundía los overlays del torneo al coincidir su dirección y sus primeras instrucciones. El cambio está en `src/nds/machine.rs`.
- En Negro 2 y Blanco 2 españoles se comprobó la inscripción, las tres rondas, la salida, el evento posterior de Equipo Plasma, el guardado y la recarga. Las pruebas usaron copias aisladas, una mega permanente y una forma con ID ampliado.
- Los perfiles de Randomlocke conservan sus semillas y archivos. Al actualizar a la beta.3.4 el launcher pide **Actualizar port**, según su comprobación habitual de versión.
- Verificadas las firmas de los manifiestos y la descarga pública del ZIP. Siguiente comprobación de campo: confirmar el progreso desde las partidas de los testers anteriores al torneo.

# Handoff · Editor de partidas «PKHeX» (1.1.0-beta.3 local) — 09/12/2026
Rama local **`claude-markel/editor-partidas`** del launcher (sale de `claude-markel/pokemon-bw2-randomizer`, HEAD anterior `e0e05bd`); runtime Gen5 sin cambios (`ffd4f44`, capacidad 140). **Sin push, merge, etiqueta ni release.**

- **Qué hay:** sección «PKHeX» en Pokémon y botón «Editar con PKHeX» en cada partida activa de B2/N2. Editor nativo en C++ (`pokemon/savedit`, `app/pokemon_pkhex.cpp`), sin código de PKHeX (solo referencia, `26.12.02`/`2a98ea6`, GPL-3.0). Detalle: [INTEGRACION_PKHEX](INTEGRACION_PKHEX.md), formato: [FORMATO_GUARDADO_EXPANDIDO](FORMATO_GUARDADO_EXPANDIDO.md), pruebas: [QA_EDITOR_PARTIDAS](QA_EDITOR_PARTIDAS.md).
- **Pruebas:** `wl_pokemon_savedit selftest` en copias de las 4 partidas de este PC (B2 y W2): 124 OK, 0 fallos, originales con el mismo SHA-256. Detección del juego con procesos simulados. CTest 6/6 en `build-erronka-pruebas` y `build-erronka`. Capturas de las 8 pestañas.
- **Candidata local:** `build-pokemon/erronka-ports-beta3-pkhex/` (`1.1.0-beta.3`, Gen5 `0.1.0+ffd4f44d12`). La anterior (`build-pokemon/erronka-ports-beta2-hotfix1`) se conserva. `update.txt` sin firmar.
- **Para seguir:** beta testing de Markel; editor de cintas, nombres de lugares/juegos, bits nativos de formas/variocolor/idiomas de la Pokédex, nombres en inglés para Showdown, sprites. Probar una Randomlocke `wl-rand-gen5-11` con huevos.
- **Decisión de Markel pendiente:** publicar (o no) esta beta; cómo se llama la versión (se usó `1.1.0-beta.3`).

---
# Handoff · Erronka Ports (Beta 2 Hotfix 1) — 09/12/2026
WiiLauncher pasa a ser **Erronka Ports**: un solo `erronka-ports.exe` con Gen5 enlazado dentro; el juego corre en otro proceso del mismo exe (`--runtime gen5`). Datos sin mover (`%LOCALAPPDATA%` y `%APPDATA%\WiiLauncher`). Arquitectura completa: [ARQUITECTURA_ERRONKA_PORTS](../../ARQUITECTURA_ERRONKA_PORTS.md). **Sin push, merge, etiqueta ni release.**

| Repositorio | Commit | Cambio |
|---|---|---|
| Gen5 (`claude-markel/parche-rom`) | `6ab34cf` | CLI como biblioteca: `gen5_main` y `self_command` para enlazarlo en el launcher |
| Gen5 | `82fee6f` | Menú de Esc en español: «¿Quieres salir del juego?», «Volver al juego» (seleccionado) y «Salir del juego» |
| Gen5 | `ffd4f44` | gcc con `CREATE_NO_WINDOW` (desde un exe GUI fallaba sin mensaje) |
| Launcher (`claude-markel/pokemon-bw2-randomizer`) | `1ccfebd` | `erronka-ports.exe`, metadatos de Windows, updater con `installed_file`, puente desde `wii-launcher.exe` |
| Launcher | `ec945a0` | Expansión: espacio previo, tres intentos, preferencia de actualización automática; prueba de transición |
| Launcher | `6ce13f2` | El motivo de espera de la retirada se anota una vez; prueba con ports, migración y vuelta atrás |
| Launcher | (siguiente) | Documentación, CHANGELOG 1.1.0-beta.2.1, empaquetado `ErronkaPorts-*` |

- **Candidato nuevo:** `build-pokemon/erronka-ports-beta2-hotfix1/Erronka-Ports-1.1.0-beta.2.1-Gen5-Expansion-Beta-2-Hotfix-1-Windows-x64.zip` (SHA en `SHA256.txt` de la carpeta). Contiene `erronka-ports.exe` (Gen5 `0.1.0+ffd4f44d12`, capacidad 140, clave de producción), manifiestos, fuentes, licencias, `versiones.json` y `LEEME-BETA.md`. `assets/` tiene el `update.txt` **sin firmar** para la Release. El candidato anterior (`build-pokemon/beta2-hotfix1`) se conserva.
- **Pruebas:** CTest 6/6 en `build-erronka`; transición en copias aisladas 19/19 ([resultados](resultados-transicion-erronka.md), `tests/e2e/transicion-erronka.ps1`).
- **Builds:** `build-erronka` (producción, Gen5 enlazado), `build-erronka-pruebas` (`WL_UPDATER_TESTING`, clave de prueba del scratchpad). `build-hotfix` es el del candidato anterior.

**Publicada el 09/12/2026 con autorización de Markel:** [v1.1.0-beta.2.1](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.2.1), prerelease con la etiqueta en la base pública `ac4aa3f` (los commits de desarrollo siguen en local, como en las betas de Gen5). `update.txt` e `instaladores.txt` firmados con la clave de producción y verificados; descarga pública HTTP 200 con la misma huella del exe. Lleva también `ErronkaPorts-1.1.0-beta.2.1-completo.zip` (con los instaladores de `instaladores-2026-11-19-b5`). Solo la ven los launchers con «Recibir versiones beta» marcado: el canal estable rechaza las betas (comportamiento de siempre).

Decisiones pendientes de Markel:

1. (Hecho) Publicar `v1.1.0-beta.2.1` (el updater de la Beta 2 solo ve etiquetas `v…`). Antes, firmar `update.txt` con la clave de producción. **El workflow de release no compila Gen5**: un exe hecho en CI sería sin Gen5 enlazado. Hasta adaptar el workflow (clonar gen5-recomp y compilar la staticlib), la Release debe subir el exe compilado en local.
2. Publicar o no las recetas de la expansión: inventario y propuesta de separar datos propios y gráficos generados en local en [INSTALACION_AUTOMATICA_EXPANSION](INSTALACION_AUTOMATICA_EXPANSION.md#inventario-de-procedencia-139b-negro-2-09122026).
3. Cambiar o no el nombre del repositorio de GitHub (no se ha tocado; `kAppId` sigue siendo `wii-launcher`).

**Aplazado (no tocar en este hotfix):** auditorías de movimientos, habilidades y combate, y especies nuevas. Se mantienen las correcciones ya hechas (Robasombra, Bastión Final, Trampa Venenosa, Fertilizante, Defensa Floral, Aura Magnética, Piñón Auxiliar) y la migración de «Mejores movimientos».

---
# Handoff · Beta 2 Hotfix 1 — 09/12/2026
Launcher `ab3e53a` (`claude-markel/pokemon-bw2-randomizer`, 1.1.0-beta.2.1) y runtime `3a0cd82` (`claude-markel/parche-rom`, capacidad 140). Candidato local en `build-pokemon/beta2-hotfix1`. **Sin push, merge, etiqueta ni release.** Publicar la Beta 2 no autoriza publicar este hotfix.

Commits del hotfix:

| Repositorio | Commit | Cambio |
|---|---|---|
| Runtime | `d92d394` | Esc sin diálogo nativo, informes de errores y guardado atómico |
| Runtime | `6b080b2` | Un pánico cierra con código 71 tras escribir el informe |
| Runtime | `61b9ff2` | Robasombra con el trabajo nativo de cambio de etapas |
| Runtime | `3a0cd82` | Otros seis movimientos nuevos con el trabajo nativo |
| Launcher | `7fe3ae5` | «Mejores movimientos» v2 (`wl-rand-gen5-11`), migración de partidas y exportar informe de errores |
| Launcher | `3fd2be0` | Colisiones de objetos de la historia y «Reparar el Mapa» opcional |
| Launcher | `d2f0f04` | Paleta del recuadro Hada buscada por su contenido |
| Launcher | `2c95289` | Receta G5RD, índice firmado e instalador de la expansión |
| Launcher | `ab3e53a` | Interfaz de instalar, actualizar y reparar la expansión |

Hay un documento para cada parte:

- [QA_BETA_2_HOTFIX](QA_BETA_2_HOTFIX.md): estado por área (implementado, compilado, comprobado o pendiente de beta);
- [INSTALACION_AUTOMATICA_EXPANSION](INSTALACION_AUTOMATICA_EXPANSION.md): formatos, flujo, licencias y pruebas;
- [MIGRACION_MOVIMIENTOS_ENTRENADORES](MIGRACION_MOVIMIENTOS_ENTRENADORES.md): v2, migración y «Reparar el Mapa».

Siguiente acción: decisiones de Markel.

1. Si se publica el hotfix y cómo: como `v1.1.0-beta.2.1` para que lo vea el updater, como prerelease `gen5-expansion-…`, o las dos cosas.
2. Si se publican las recetas de la expansión, que contienen gráficos de terceros (ver la sección Licencias de INSTALACION_AUTOMATICA_EXPANSION). Mientras tanto, la interfaz dice que no hay paquetes y la activación manual sigue en Opciones avanzadas.
3. Pruebas de beta de la lista de QA_BETA_2_HOTFIX.

No hacer: subir ROM, recetas ni paquetes sin esa decisión. No tocar los guardados reales (todas las pruebas usaron copias).
---
# Handoff RANDOMIZER · extras — 08/12/2026
Launcher `f0cd267`, runtime `77867b8` (`claude-markel/parche-rom`). Candidata 6 local en `build-pokemon/beta2-candidata-6`. Sin push, merge ni release.

- Extras por partida: `extras.bin` (G5RX 1: cabecera de 16 bytes y 20 por huevo), `extrasFormat`/`extrasSha256` en el manifiesto, `GEN5_EXTRAS` en el runtime (`src/nds/extras.rs`, ganchos en `BagSave_SubItem` y `GameData_GetBag`). El regalo se da una vez, cuando falta el caramelo en objetos clave.
- Huevos: objetos solo nativos (≤ 638): el juego borra al guardar los ampliados que no se pueden equipar.
- `kStoryItemStones` incluye el Bloc amigos (437 → 497). Los objetos clave con uso en el campo (ItemMenu_Use* del overlay 142) quedan todos fuera de las piedras.
- Pendiente: probar una eclosión real.
- Publicación preparada (sin publicar): `build-pokemon/publicacion-gen5-beta.2` con `Gen5-Expansion-1.0-beta.2-Windows-x64.zip` (SHA-256 `a1ea1be9…8b6f54`), `SHA256SUMS.txt` y `notas-release.md`. Misma forma que la Beta 1: prerelease `gen5-expansion-1.0-beta.2` con la etiqueta en la base pública `ac4aa3f`. Publicada el 08/12/2026 con autorización de Markel: [prerelease](https://github.com/hernandezmarkel/wii-launcher/releases/tag/gen5-expansion-1.0-beta.2); descarga pública HTTP 200 con la misma huella. El paquete 139b se comparte en privado.
---
# Handoff EXPANSION — 25/11/2026 18:30
Agente: Claude (Claude Code). Rama `claude-markel/pokemon-bw2-randomizer` en `Documents\GitHub\wii-launcher-pokemon`; runtime `gen5-recomp` `claude-markel/parche-rom` `8f69258` (recompilado: `0.1.0+8f69258e90`, `romPatch: 2`).
Etapa EXPANSION / fase E1 / ticket EX-E1 / BLOCKED (decisión del usuario).

## Hecho
- E0: auditoría de Sol en `AUDITORIA_SOL.md`; ctest 5/5; determinismo y escaneo en ambas ediciones; smoke de Randomlocke continuada y vanilla en `build-pokemon/qa-randomizer-relevo/runs/20261125-1805*-auditoria-*`.
- Corrección: el adapter dependía de la cadena de versión exacta; gen5 ahora anuncia `romPatch`. Instalaciones de QA actualizadas.
- E1: `PLAN_EXPANSION.md`. Clones de referencia (no versionados, fuera del repo): `..\ref-white2upgrade` (`882df3f`, sin licencia, base `IRDO`), `..\upr-zx-referencia`.

## Siguiente acción exacta
1. Leer la decisión del usuario (A, B o C) en el hilo o en STATUS.
2. Con C: microprototipo de límites y `pokemon/catalog` común con estados DATA_ONLY/IMPLEMENTED/VERIFIED/BLOCKED.

## No hacer
- No copiar código ni sprites de White2Upgrade sin permiso de sus autores. No push, merge ni release.

---

# Handoff RANDOMIZER — 24/11/2026 (noche)
Agente: Claude (Claude Code)
Rama/worktree: `claude-markel/pokemon-bw2-randomizer` en `Documents\GitHub\wii-launcher-pokemon`
Runtime: `Documents\GitHub\gen5-recomp`, rama `claude-markel/parche-rom` (`7b6e94e` = upstream `a0ede91` + arreglo del teclado del mote + `GEN5_ROM_PATCH`). Hay que compilarlo (`cargo build --release --locked`) para que el launcher aplique parches.
Etapa / ticket: RANDOMIZER / RZ-REAL (BLOCKED, prueba humana)
Contrato UI: v1.1 + `PortAdapter::rom_image`, `SlotStore` y capacidades `saves`/`random` (CONTRATO_UI_PORT, DECISIONS R-D01–R-D03)
Adapter: REAL. Randomizador: REAL a nivel de datos y de lanzamiento; efecto en partida sin confirmar.
Configuración y semilla de prueba: presets `classic`, `balanced`, `chaos`; semillas `prueba-1`, `prueba-2`. Catálogos: W2 `3b5765f20d394ae9`, B2 `3c9762e2d80cda3f`. Algoritmo `wl-rand-gen5-1`.

## Hecho
- Núcleo `pokemon/random` (NDS, NARC, textos Gen V, parche G5RP, PRNG) y adaptador Gen V — ver TESTS «QA del randomizador».
- Partidas reales (`pokemon/src/slots.cpp`) y UI (`app/pokemon_randomizer.cpp`, cambios mínimos en `pokemon_library.cpp` y `pokemon_random.cpp`).
- Herramienta `build-pokemon\wl_pokemon_rand.exe` (`info`, `find-text`, `text-poc`, `generate`).

## Reproducción
- `. .\tools\entorno-gen5.ps1`; `cmake --build build-pokemon`; `ctest --test-dir build-pokemon`.
- Datos: `.\build-pokemon\wl_pokemon_rand.exe generate <rom> pokemon-white-2 prueba-1 classic <salida.g5rp>`.
- Headless con parche: `$env:GEN5_ROM_PATCH=<salida.g5rp>; .\tools\pokemon-smoke.ps1 -Cache <instalación> -Inputs tools\pokemon-replays\intro-es.inputs -Frames 13200 -Name x`.
- UI aislada: `WL_LOCALAPPDATA`/`WL_APPDATA` temporales y un `<local>\WiiLauncher\pokemon\cache\<edición>.install` con la ruta de una instalación.

## Siguiente acción exacta
1. Con la prueba del usuario: si los iniciales, salvajes o entrenadores no cambian, comparar el NARC parcheado con lo que lee el juego (`GEN5_ROM_PATCH` + `debug boot`) y revisar el desplazamiento del script 854 en la ROM española.
2. RZ-GIFTS solo con desplazamientos verificados por ROM.

## Qué NO hacer
- No versionar parches, manifests ni catálogos (derivan de la ROM). No push, merge ni release. No empezar expansión, Dualocke, SoulLink, PKHeX, huevos, tracker ni laboratorio.

---

# Handoff — 24/11/2026 (tarde)
Agente: Claude (Claude Code)
Rama/worktree: `claude-markel/pokemon-bw2-port` en `Documents\GitHub\wii-launcher-pokemon` (worktree del repo wii-launcher)
HEAD al checkpoint: ver `git log -1`
Upstream fijado: `danicenador/gen5-recomp` `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`, clon en `Documents\GitHub\gen5-recomp`, sin cambios locales
Etapa / fase / ticket: PORT / F2–F4 / P-F4-SAVES BLOCKED (esperando saves del usuario), P-F5-ADAPTER DOING
Contrato UI: [CONTRATO_UI_PORT.md](CONTRATO_UI_PORT.md) v1 + [DECISIONS](DECISIONS.md) D05–D07
Adapter: REAL, probado con gen5 real y las dos ROM españolas; recorrido manual de la UI pendiente
Propiedad: un único escritor. Port: `pokemon/src/gen5.cpp`, `pokemon/include/wl/pokemon/gen5.h`, `tests/*gen5*`, `tools/pokemon-*`, `docs/pokemon/bw2/*`. La UI de Sol solo se toca en el cableado de `app/pokemon_library.cpp`.

## Objetivo actual
Cubrir G02 (combate con el rival) y guardado/carga (S01) en ambas ediciones con saves del usuario.

## Hecho y evidencias
- Toolchain local y build de gen5 (A01) — [BUILD](BUILD.md).
- Adapter real (`Gen5Adapter`) con pruebas sintéticas en ctest y flujo real `wl_pokemon_gen5_tests --real` en W2 y B2 (L01 adapter).
- Instalaciones QA: `%LOCALAPPDATA%\Gen5Toolchain\qa\cache\pokemon-white-2\EA70C572` y `...\pokemon-black-2\06CE7DD3`.
- Smoke headless de ambas ediciones hasta Ciudad Engobe — [TESTS](TESTS.md) G01.

## En curso
- G02 W2: bucle de diálogo de Bel con el checkpoint inglés `before-first-combat`; sin atribuir. Runs `20261124-202906-w2-es-rival`, `...-203026-w2-es-rival-range`, `...-203104-w2-es-rival2`.
- Nada sin comitear tras este checkpoint.

## Reproducción exacta
- `. .\tools\entorno-gen5.ps1`
- Smoke: `.\tools\pokemon-smoke.ps1 -Cache <instalación> -Inputs tools\pokemon-replays\intro-es.inputs -Frames 13200 -Name x`
- Checkpoint: añadir `-State <carpeta con save.bin y firmware.bin>` e `-Inputs tools\pokemon-replays\w2-rival.inputs -Frames 24000`.
- Flujo real del adapter: `.\build-pokemon\wl_pokemon_gen5_tests.exe --real $env:WL_GEN5_EXE $env:WL_GEN5_CC <rom> pokemon-white-2 <data-dir> <saves-dir>` (abre el juego 12 s y lo cierra).

## Pruebas
Ver [TESTS](TESTS.md). PASS: A01, A02, A04, G01 (ambas), L01 (adapter), U01, L03. BLOCKED: G02, S01–S04. NOT RUN: resto.

## Siguiente acción exacta
1. Con saves del usuario: copiar `save.bin` a una carpeta local de fixtures (fuera de Git) y ejecutar el smoke con `-State` desde cada punto.
2. Sin saves: recorrido manual de la UI (`.build-pokemonwii-launcher.exe --pokemon` con `WL_GEN5_EXE`) y F6 (frame pacing con `GEN5_PROFILE`, alt-tab, mando).

## Riesgos y límites
- Español es `experimental` upstream; la introducción funciona en ambas ediciones, el resto sin probar.
- Los checkpoints upstream son de la ROM inglesa y figuran como no verificados por su autor.
- El juego lanzado sigue abierto si se cierra el launcher (a propósito).

## Qué NO debe hacerse
- No copiar ROMs, `.gen5-cache`, instalaciones, `game.dll`, C generado, capturas ni saves a Git, CI, releases ni Supabase.
- No push, merge ni release sin autorización.
- No randomizador, expansión, Dualocke ni otras ediciones.
- No editar flags del save ni relajar comprobaciones para avanzar.

### Relevo Codex · S0

24/11/2026, propietario Codex. Launcher `claude-markel/pokemon-bw2-randomizer` en `3bca09fe40a136e1fa419241fd670e4e3be07316`. Runtime `claude-markel/parche-rom` en `7b6e94e26852cbf4715a96d0e6dad9add8184178`. Ambos árboles limpios, sin submódulos ni cambios pendientes que copiar. Se ven procesos Claude inactivos, sin compilador ni ejecución de Gen5. No se intervino en ellos. El usuario indica el relevo.

Los dos originales españoles están disponibles localmente. El binario Gen5 devuelve `0.1.0+7b6e94e268`. No se localiza la carpeta de QA anterior en `%LOCALAPPDATA%/Gen5Toolchain`. Se conservan commits y evidencias documentadas de generación/PoC, y se comprueba primero el contrato con `wl_pokemon_rand_tests`.

Ticket RZ-REAL, R5. Encontrar una instalación utilizable por edición o recuperar una base de prueba nueva solo si falta. Después comprobar consumo semántico del parche dentro del juego con el runtime y los replays existentes. C08 indirectos, regalos/estáticos, T22 y T23 siguen abiertos.

Preparación de QA del relevo. La búsqueda de `game.dll` y `rom.nds` en QA, launcher local y checkouts no encuentra instalaciones reutilizables. Se recupera una base aislada por edición con `gen5 install <rom> --data-dir=<build-pokemon/qa-randomizer-relevo/cache> --cc=<gcc> --json`, sin recompilar gen5 ni generar instalaciones por semilla. Logs `install-w2.jsonl` y `install-b2.jsonl` en el directorio de QA. Límite previsto de diez minutos por edición. Antes de ejecutar el port, comprobar `finished`, `state=ready` y el CRC esperado de cada edición.

#### RZ-REAL · protección de arranque

Núcleo recuperado. El adapter transporta `requires_random` (incluye las copias sin prefijo `random-`) y solo lanza la partida si Gen5 entiende G5RP y coinciden manifiesto, edición y SHA del parche. El rechazo deja la instalación utilizable, no crea guardado y se muestra en Partidas. El runtime del fork del relevo se reconoce por versión. Una versión nueva puede declarar `romPatch: 1` en `version --json`. CTest enfocado 3/3, incluido el caso de copia sin sus dos archivos.

El launcher previo está en ejecución y bloquea su EXE. Para compilar en el mismo árbol sin cerrarlo se cambió en caché `CMAKE_RUNTIME_OUTPUT_DIRECTORY` a `build-pokemon/qa-randomizer-relevo/bin`. No se cambió el nombre ni empaquetado del launcher. W2 restaurado, B2 en compilación. Siguiente acción: cerrar el escaneo C08 y medir resultados en los juegos con replays aislados.

#### RZ-REAL · segundo checkpoint

Algoritmo `wl-rand-gen5-2` para nuevas runs. CTest 5/5. Se recuperaron ambas instalaciones españolas en `build-pokemon/qa-randomizer-relevo/cache`, con gen5 `0.1.0+7b6e94e268`. Generación validada con tres presets × dos semillas por edición, y configuraciones que activan el filtro estricto o permiten Superguarda. La carga del parche y el avance de intro W2 se observaron en `runs/*w2-r2-intro`; eso todavía no demuestra los cambios en los combates.

El siguiente paso es reproducir la escena de Bel, elegir un inicial y observar el primer combate con el payload final en cada edición. Las pruebas de datos ya confirman la ternaria del primer rival y las 30 variantes por edición. Replays en QA `*w2-r2-directo` y `*b2-final-directo`. Capturas cada 460 fotogramas, estado aislado, watchdog de 750 s.

#### UI en runtime real

Las dos ediciones crearon y abrieron una Randomlocke en el launcher de QA con `WL_LOCALAPPDATA` y `WL_APPDATA` exclusivos. Se reprodujo una interfaz detenida en «Generando…» hasta mover el ratón. El worker avisa ahora con un evento SDL y B2 confirmó el avance a Partidas sin otra entrada. Las acciones se limitan al proceso propio de QA. Consultar `ui-local/WiiLauncher/pokemon/logs` y `ui-roaming/WiiLauncher/pokemon/saves` dentro de `build-pokemon/qa-randomizer-relevo`.

#### Selector y veto del Torneo Mundial

25/11/2026. Se verificó la recepción real de Ferroseed en Blanco 2 y Negro 2. El selector muestra el nombre y el tipo correctos con el banco parcheado en sitio. Con una reubicación del NARC el juego quedaba blanco (`w2-diag-story`); el parche solo del torneo sí arrancaba (`w2-diag-pwt`). La solución final conserva el offset de texto y pasa por ambas cajas, sin cambiar gen5.

Siguiente acción exacta. Usar `starter-con-rival.inputs` y `starter-confirm.touches` en la carpeta QA con los checkpoints separados `runs/20261124-235625-w2-recarga-final/state` y `runs/20261124-235900-b2-prestarter-save/state`. Aplicar `{w2,b2}-v3-inplace-classic-prueba-1.g5rp`. Tras recibir Pokédex, cerrar el último texto y dejar de pulsar A mientras se baja del mirador. Consultar `replay.inputs` en los runs `*-rival-verificado` para continuar desde sus pruebas. Un smoke con exit 0 solo demuestra llegada al fotograma pedido.

#### Primer combate y prueba de Ruta 19

25/11/2026. La prueba del rival pasó en ambas ediciones. El bucle de «¡Oye, oye!» era la interacción repetida con Bel. En `runs/20261125-110310-{b2,w2}-rival-combate/replay.inputs`, los pulsos B cierran su diálogo y caminar un paso abajo y girar a la derecha permite iniciar el combate con el rival. Continuar con A hasta el Centro Pokémon. Las dos salidas de Centro llegan a la entrega de las Deportivas.

El siguiente replay es `runs/20261125-111410-{b2,w2}-ruta19-v4/replay.inputs`, con los parches `{w2,b2}-v4-classic-prueba-1.g5rp` y los checkpoints previos al selector de cada edición. Tras las Deportivas y los mapas, cerrar los textos, guardar desde X y salir por el paso norte. La hierba de Ruta 19 debe producir una de las especies verificadas de `audit-preserve-v3.json`. La auditoría de v4 comprueba que las tablas de encuentros son las mismas.

#### Checkpoint utilizable tras el primer combate

Los dos guardados válidos de QA son `runs/20261125-111410-w2-ruta19-v4/state` y `runs/20261125-111410-b2-ruta19-v4/state`. Cargar sus copias con `-State`. Las pruebas confirmaron ambos SHA y el resumen real del inicial. Los replays largos pueden terminar por el watchdog. Para seguir en la Ruta 19 usar las copias del checkpoint y `runs/20261125-130048-{b2,w2}-hierba-v5/replay.inputs` con el parche `*-v5-classic-prueba-1.g5rp`, sin rehacer el primer combate. Al ordenar capturas usar el número de fotograma, porque el nombre se amplía a seis dígitos a partir de 100000.

#### Encuentros de Ruta 19 reproducidos

Los dos replays `runs/20261125-130445-{b2,w2}-captura-v5/replay.inputs` prueban el encuentro real. Los primeros intentos de captura fallaron. La acción inmediata es usar el estado de `runs/*-guardar-en-ruta19/state` si `summary.json` indica `save_changed:true` y la pantalla de guardado dice Ruta 19. Cargar una copia con el G5RP v5 Clásico de su edición y entrar en la hierba a la derecha. Esto evita repetir el tutorial.

Para RZ-GIFTS, el desensamblado de scripts permite identificar argumentos del evento de entrega, pero también hay réplicas del mismo regalo ligadas al progreso y textos que describen el objeto concreto. Por ejemplo, el Huevo Suerte del script 676 se entrega en dos ramas y su diálogo explica el efecto. Dejar fuera esos casos hasta validar evento y texto conjuntamente. Usar checkpoints españoles próximos a regalos opcionales, una MT utilizable y combates avanzados para las pruebas de ejecución de la matriz.

#### Fin del recorrido inicial en las dos ediciones

25/11/2026. La rama local `claude-markel/pokemon-bw2-randomizer` conserva el trabajo de Claude y las correcciones del relevo. Motor `wl-rand-gen5-5`, runtime `0.1.0+7b6e94e268`, instalaciones españolas IRDS/IRES rev. 0. T06 PASS en ambas, con encuentro y captura de Kirlia.

Estados reutilizables en `build-pokemon/qa-randomizer-relevo/runs/20261125-130924-{b2,w2}-guardar-en-ruta19/state`. Parches `{b2,w2}-v5-classic-prueba-1.g5rp` en la raíz de QA. Los últimos inputs completos que culminan en captura están en `runs/20261125-131133-w2-captura-corta-v5/replay.inputs` y `runs/20261125-131135-b2-captura-corta-v5/replay.inputs`. Para repetir se copia el estado mediante `tools/pokemon-smoke.ps1 -State`. Partir de esa copia conserva el checkpoint anterior y permite probar variantes sin repetir el tutorial.

Siguiente acción de desarrollo. Priorizar regalos opcionales y sus textos según la auditoría de scripts, luego verificar una entrega en cada edición con los guardados españoles próximos. El siguiente lote de QA requiere una MT utilizable y un combate de jefe o instalación accesible. Mantener los resultados de objetos y veto como comprobaciones de datos hasta observar esas escenas. No hace falta reinstalar ni recompilar el port por cada semilla.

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

Pistas para EX-E2-HLE (pokebw2): los nombres de especie se leen de un MsgData residente (`g_PMLSpeciesNamesResident`) mediante `GFL_MsgDataLoadStrbuf`, `GFL_MsgDataLoadStrbufNew` y `GFL_MsgDataLoadRawStr`; los gráficos, mediante `PokeGra_LoadClAct*` de `include/pml/poke_graphic.h` (especie, forma, sexo, variocolor, dirección). Un hook sobre esas funciones para especies expandidas evita ampliar el archivo de nombres original.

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

### EXPANSION · estado 26/11/2026 13:10 y encargo

Encargo del usuario: con autonomía total, terminar el mod para Blanco 2 y Negro 2 con todas las especies, movimientos, habilidades y objetos, y pruebas de que funciona con Randomlocke. Hecho: 376 especies jugables (datos, nombres, sprites, iconos, evoluciones), tipo Hada completo en combate (tabla, 64 especies, 3 movimientos, botón rosa propio, icono FAIRY de smogon en las pantallas que cargan iconos al momento), randomizador sobre la expansión y casilla del launcher. gen5 `34a68e0` (`"expansion": 3`), launcher `d32704f`.

Siguiente tarea exacta, en orden: (1) icono Hada en pantalla de datos, caja y bolsa (arrays de 17 iconos precargados: bucles en ov142 `0x0219DA92` y ov255 `0x021D07C6` de W2 ES y el de p_status; gen5 puede llamar a funciones del juego con `call_any`); (2) movimientos posteriores a Gen V (>559: datos en a/0/2/1, nombres, animación provisional y efectos); (3) habilidades nuevas reales (>164; byte de habilidad de 8 bits); (4) objetos (mentas, Cápsula y Parche Habilidad); (5) formas regionales; (6) Pokédex y número nacional; (7) QA de Randomlocke completa en las dos ediciones.

### EXPANSION · 26/11/2026 17:00 — movimientos y habilidades hechos; siguiente: objetos

Hecho desde el relevo anterior: icono Hada en datos/caja/bolsa (gen5 `TypeIconLoad/Proxy`), botones Hada con paleta propia, 275 movimientos de Gen VI–IX (índices 601+, datos por plantilla, animación donante, textos 403/488/402/16), habilidades 165–255 con nombre/descripción (374/375/396) y efectos de la equivalente (gen5 `AbilityHandlers`, `GEN5_ABILITY_MAP`). gen5 `d9acc32` (`"expansion": 5`), launcher `8edc9da`.

Siguiente tarea exacta (EX-OBJETOS): mentas, Cápsula Habilidad y Parche Habilidad. Datos de objeto en `a/0/2/4` (639 × 36 bytes), nombres en `a/0/0/2` 64 (plural 482; descripciones por localizar), iconos en el NARC de gráficos de objetos con tabla de índices. El uso desde la bolsa pasa por `StatusRcv_CanUseItem` / `StatusRcv_UseItem` (plist_sys.c): ganchos para los objetos nuevos que cambien la naturaleza (campo de naturaleza de Gen V), el hueco de habilidad o la habilidad oculta, llamando a `PML_PkmSetParam` con `call_any`. Después: formas regionales, Pokédex/número nacional y QA completa de Randomlocke.

### Relevo Codex · objetos integrados · 26/11/2026

Ramas locales `claude-markel/pokemon-bw2-randomizer` (launcher) y `claude-markel/parche-rom` (runtime). Se recuperó el trabajo local sobre los objetos. Gema Hada verificada en combate real de ambas ediciones. El launcher incluye los 26 objetos en el randomizador expandido y verifica `objetos.bin` antes de abrir la partida. Los movimientos modernos se buscan por ID para respetar los filtros incluso con huecos en el catálogo. Archivos del cambio en `pokemon/random`, `app/pokemon_randomizer.cpp`, `pokemon/src/gen5.cpp`, CLI y pruebas. Consultar [matriz](MATRIZ_EXPANSION.md) y [evidencias](TESTS.md).

Siguiente paso técnico: comprobar numeración nacional en la ficha de datos y eliminar la lectura fuera del índice regional para especies nuevas. Referencia `ref-pokebw2/src/app/p_status/p_sta_info.c` (`PStaInfo_PrintInfo`). La Pokédex completa necesita un cambio de guardado independiente. La fase 02 sigue con los accesos al ID de habilidad de 8 bits y el almacén de forma. Las mentas requieren guardar la naturaleza de estadísticas aparte de la natural. Las decisiones de Rotom, tienda de megas y bosses siguen abiertas.

Compilación: `. .\tools\entorno-gen5.ps1` en el launcher. `cmake --build build-pokemon` y `ctest --test-dir build-pokemon --output-on-failure`. En `gen5-recomp`, `cargo test --release --locked -- --test-threads=1` y `cargo build --release --locked`. Tras cambiar un gancho, ejecutar `gen5 update <instalación de QA> --cc=<MinGW> --json` sin replays activos sobre ese DLL. Las instalaciones españolas y los checkpoints están bajo `build-pokemon/qa-randomizer-relevo`.

### Relevo Codex · ficha nacional · 26/11/2026

Última tarea completada: `6f95702` integra los objetos del launcher; `8364ad6` recupera los iconos del runtime; `5064cbe` incorpora `SummaryDexNumber` y `SummaryDexDigits` en `src/recomp/hle.rs`, `src/recomp/codegen.rs` y `src/nds/threads.rs`. Gen5 declara capacidad 7. Compilar y actualizar el DLL de cada instalación de QA con la receta anterior. Ambas fichas muestran Pecharunt n.º 1025. Ferroseed mantiene su número regional en el control. Ver [TESTS](TESTS.md) y [FUENTES_CATALOGO](../../../pokemon/random/FUENTES_CATALOGO.md).

Tarea siguiente: inventariar todos los accesos a habilidad de un byte en `src/system/poke_tool.c`, `src/system/poke_personal.c` y `src/battle/btl_pokeparam.c` de `ref-pokebw2`. Confirmar copia PC/equipo y checksum de los bits libres del bloque B con un guardado desechable antes de elegir representación de IDs >255. En paralelo, usar `formFile` y `formCount` para prototipar asignación estable en formas de Rotom ya existentes, manteniendo el comportamiento de los electrodomésticos. La Pokédex completa requiere registro persistente independiente. Pendientes de aprobación según el workflow: reglas de Rotom, tienda y bosses, fusiones/regresiones permanentes y evoluciones adaptadas sin referencia de Añil.

### Relevo Codex · mentas persistentes · 26/11/2026

Gen5 `b811e03` declara capacidad 8. G5IT v2 separa modificador y naturaleza. El launcher genera el formato nuevo, comprueba su versión y mantiene lectura de v1. Los 16 bits altos de `PKM_PARAM_SPARE_WORD` son la marca `0x4735`, el byte bajo guarda naturaleza efectiva más uno y el byte intermedio se conserva. El juego recalcula con su propia rutina y escribe el checksum. Ver [pruebas de uso, guardado y recarga](TESTS.md). CTest 5/5. Cargo release 184 correctas, 6 omitidas.

Los fixtures de mentas están en `build-pokemon/qa-randomizer-relevo/mentas-qa`, con herramientas locales para comparar ambos bancos por checksum. Para repetir, generar G5RP v2, actualizar las dos instalaciones de QA con gen5 capacidad 8 y ejecutar los replays registrados en TESTS. Falta prueba de ida y vuelta por PC y comprobación de crianza. Se conserva el bloque B validado como candidato para guardar el byte alto de habilidad.

### Relevo Codex · semillas por forma · 26/11/2026

Launcher `002823a` y runtime `b811e03` completan el hito de mentas. El siguiente hito corrige búsqueda por ID disperso de especie e introduce `wl-rand-gen5-7`. El catálogo de `pokemon/random/src/gen5.cpp` resuelve las filas propias de forma a partir de `formFile` y `formCount`. Las formas con filas propias reciben sus propios flujos de habilidad, movimientos y MT. [QA de Rotom](TESTS.md) con dos semillas por edición y traslado de filas. No se modifica la rutina de los electrodomésticos ni se añade peso por variante a los encuentros.

Siguiente paso: mapear las ramas de `PKM_PARAM_ABILITY` en el getter y setter del bloque descifrado. El hueco de almacenamiento probado para mentas permite explorar el byte intermedio para habilidad, manteniendo el byte bajo original de la estructura. Verificar combate, resumen, formas, PC y guardado con una habilidad de ID superior a 255 antes de cambiar el catálogo visible o eliminar exclusiones. Las variantes que comparten fila nativa todavía requieren datos propios.

### Relevo Codex · IDs de habilidad de 16 bits · 26/11/2026

Runtime `b87722f` con capacidad 9. En ambas ROM se verificó leer el ID 256 desde datos personales, asignarlo en juego con Parche Habilidad, guardar y recargar conservando el ID y el modificador de menta. Fixtures locales en `build-pokemon/qa-randomizer-relevo/ability-wide-qa`. El historial de este hito incluye `fb339d9` para las semillas por forma. Ver [contrato](DECISIONS.md) y [pruebas](TESTS.md). La generación normal conserva su mapa de un byte.

Se recuperaron los sprites estáticos de las 376 especies base con sus cuatro variantes. Las bases locales y la semilla `relevo-sprites` están en `build-pokemon/qa-randomizer-relevo/sprites-qa`. En ambos juegos se comprobó el primer combate con el sprite de Nickit. El validador versionado `tools/pokemon-qa-guardado.py` permite repetir la inspección de guardados sin modificarlos.

Siguiente paso técnico: conectar G5AB v2 con la validación del payload del launcher y el catálogo del generador, con una prueba real de batalla y de PC. Auditar `knownAbilities` y otras conversiones de un byte. Verificar los efectos modernos antes de activar esas habilidades en las semillas públicas. El fixture usa el rótulo de Gas Reactivo, sin activar su efecto. Las megas y el registro nacional de Pokédex siguen pendientes.

### Relevo Codex · ataques ampliados · 26/11/2026

Runtime `accd17d`, Gen5 capacidad 10. Resuelto el cierre de las dos ediciones que provocaba Pataleta durante el primer combate de `relevo-sprites`. Los parches anteriores siguen jugables con este runtime. Las bases nuevas eligen exclusivamente scripts de una fase. El adaptador verifica `expandedMoveAnimations` para los manifiestos que lo declaran. Se trasladaron las banderas nativas compatibles de los 275 movimientos y se verificaron contra la fuente fijada. [Límites](LIMITES_EXPANSION.md) · [Pruebas](TESTS.md)

Cambios en `pokemon/random/src/expansion.cpp`, `pokemon/random/src/gen5.cpp`, `pokemon/src/gen5.cpp` y `tests/pokemon_gen5_tests.cpp`. En el runtime, reconocimiento del overlay 168 en `src/recomp/hle.rs` y lectura de scripts en `src/nds/move_animations.rs`. Ramas locales `claude-markel/pokemon-bw2-randomizer` y `claude-markel/parche-rom`. Las copias, parches, replays y logs se mantienen en `build-pokemon/qa-randomizer-relevo`.

Reproducción en [BUILD](BUILD.md). Para el siguiente hito de movimientos, auditar el resultado de cada acción de turno en `ServerControl_ExecuteMove` y `BattleMon_SetPrevMove` para Pataleta. Preparar casos controlados para fallo, inmunidad, imposibilidad de actuar, Protección, cambio de Pokémon y turno de recarga. El contador de usos consecutivos solo se actualiza para movimientos registrados y por sí solo no cubre todos esos casos. [Implementación de referencia en Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/moves.ts)

Se extendió el replay hasta guardar y se reabrieron las dos partidas de QA. Los perfiles conservan a Nickit con sus dos movimientos ampliados tras el primer combate y la visita al Centro Pokémon. `tools/pokemon-qa-guardado.py` puede repetir la comprobación de la especie y de la presencia de un movimiento en ambos bancos. [Pruebas](TESTS.md)

El importador de movimientos ya usa el indicador de crítico garantizado del catálogo fijado. Se observó a Truco Floral en las dos ediciones, Golpe Oscuro en Negro 2 y los tres impactos de Azote Torrencial en Blanco 2. Los fixtures se reproducen con `WL_EXPAND_STARTER=827`, `WL_EXPAND_QA_MOVES=870,817,818,33` y `WL_EXPAND_QA_RIVAL=143,0,150` al ejecutar `expand`. [Pruebas](TESTS.md)

### Relevo Codex · potencia de Pataleta · 27/11/2026

Gen5 `10a8cda`, capacidad 11. El runtime registra los intentos del turno para cada Pokémon y consulta el turno inmediatamente anterior antes de aplicar los modificadores nativos de potencia. Los observadores de `src/recomp/hle.rs` se usan también al interpretar saltos a epílogos compartidos. Los estados se limpian al crear el combate o enviar al Pokémon al campo. Se comprobaron en los dos ports 150 tras el retroceso de Sorpresa y 75 después de Protección. [Pruebas](TESTS.md)

Siguiente prueba de combate. Usar Bola Sombra contra Snorlax y elegir Pataleta en el turno siguiente para verificar inmunidad. Añadir casos de recarga y sustitución, y revisar reflejos y movimientos encadenados en combates dobles. Los parches locales de la prueba actual están en `build-pokemon/qa-randomizer-relevo/pataleta-qa`. La prueba de Sorpresa usa `WL_EXPAND_QA_RIVAL=143,0,252` y la de Protección usa `143,0,182`. Ambas usan `WL_EXPAND_STARTER=827` y `WL_EXPAND_QA_MOVES=707,247,45,33`. Activar `GEN5_BATTLE_POWER_DEBUG=1` para ver la potencia justo antes de los eventos de daño.

### Relevo Codex · encuadre en combate · 27/11/2026

`pack_g5sp_sprite` calcula el cuadro de textura que usa MCSS. Los dos ports muestran a Nickit completo en ambas vistas en el fixture `*-nickit-encuadre.g5rp`. La comprobación local `pataleta-qa/validar-encuadre.py` recorre los 752 cuadros por edición. Se regeneraron las bases normales `{w2,b2}-expansion-encuadre.g5rp` y las semillas `{w2,b2}-relevo-sprites-encuadre.g5rp` en esa misma carpeta. Usar las bases de este checkpoint para reproducir el arreglo visual. [Pruebas](TESTS.md)

### Habilidades ampliadas y formas del 27/11/2026

- Launcher en `claude-markel/pokemon-bw2-randomizer`. Código del launcher en `51202a1`. Runtime en `claude-markel/parche-rom`, capacidad 12 desde `d9ac137` y ficha del PC en `330e987`. El manifiesto de una partida ancha requiere `abilitiesFormat: 2` y `abilitiesSha256` del archivo `random/habilidades.bin`.
- Resultado verificado en las revisiones españolas IRDS e IRES. Mandíbula Dragón entra en el sorteo y aplica ×1,5 a los ataques Dragón. Shellos del Mar Este se capturó y recargó con la forma 1 y el ID 263. El depósito y la retirada conservan ambos identificadores en los dos bancos. La ficha rápida muestra Mandíbula Dragón al cargar la caja.
- Código del launcher en `pokemon/random/src/expansion.cpp`, `pokemon/random/src/gen5.cpp`, `pokemon/src/gen5.cpp` y `app/pokemon_randomizer.cpp`. El runtime aplica el efecto en `src/nds/abilities.rs`. Las firmas verificadas para combate y PC están en `src/recomp/hle.rs`. El lector `tools/pokemon-qa-guardado.py` consulta los CRC del equipo, la caja y los registros cifrados.
- Evidencia local bajo `build-pokemon/qa-randomizer-relevo`. Los replays y capturas están referenciados en [Pruebas](TESTS.md#mandíbula-dragón-y-formas-compartidas). `dragon-qa/formas.py` comprueba las 58 filas separadas y genera el encuentro controlado. `dragon-qa/pc.py` prepara una copia de entrada al Centro Pokémon con el Pokémon capturado.
- Siguiente acción de habilidades. Ampliar los chequeos de `EventBattleReturn_PickupItems` y `EventBattleReturn_NaturalCure`. Las dos revisiones truncan al volver del getter en el overlay 166, desplazamientos `0x56e` y `0x692`. Verificar que 286 y 309 no se confundan con Cura Natural (30) y Recogida (53) antes de habilitar sus efectos. Auditar después la IA, el filtro del PC y los registros especiales.
- Siguiente acción de formas y megas. Levantar una prueba de cambio de forma en combate en una especie original y medir forma, habilidad, PS y estadísticas al cambiar y terminar. El cambio temporal debe actualizar el combatiente y preservar el par de forma y habilidad almacenado. El prototipo de mega necesita una forma con gráficos animados autorizados y un ID de megapiedra con datos funcionales.
- Se mantienen pendientes las decisiones sobre megapiedras, frecuencia de megas salvajes, bosses y el movimiento asociado a los electrodomésticos de Rotom. [Matriz](MATRIZ_EXPANSION.md) · [Límites](LIMITES_EXPANSION.md#dependencias-de-habilidades-y-formas-para-las-megas)

### Relevo Claude · habilidades de un byte · 27/11/2026

Gen5 `1b8cbbb` (capacidad 13). Seis llamadores que estrechaban la habilidad a un byte reciben 0, o 0xFF en los Pokémon intercambiados: Recogida/Recolección y Cura Natural tras el combate (ov166), líder de encuentros (ov036), Metro Batalla (ov033), IA (ov170) y `SetTradedPokemonData` (main, que solo corre en el intérprete; las guardas se consultan también allí). El launcher exige capacidad 13 para abrir partidas con habilidades anchas. Prueba real en las dos ediciones: Ferroseed envenenado con 286 sigue envenenado tras huir y con Cura Natural se cura. Inventario y pendientes en [Límites](LIMITES_EXPANSION.md); pruebas en [TESTS](TESTS.md).

Siguiente acción: Etapa B (infraestructura común de efectos por evento a partir de Mandíbula Dragón) y Etapa C: prueba de cambio de forma en combate con una especie original (Darmanitan Modo Daruma o Castform) midiendo forma, habilidad, tipos, PS y estadísticas almacenados frente a activos.

### Relevo Claude · formas temporales · 27/11/2026

Gen5 `31d755a` (capacidad 14). Un cambio de forma temporal en combate ya no reescribe la habilidad guardada (antes, un Meloetta que acababa en Danza se quedaba la habilidad de Danza). Probado en las dos ediciones contra el comportamiento original. El launcher exige capacidad 14 para crear o jugar partidas expandidas. Modelo y pendientes en [Límites](LIMITES_EXPANSION.md); pruebas en [TESTS](TESTS.md). Herramientas: `formas-combate-qa/run.ps1` (con `-Native`) y `equipo.py`.

Siguiente acción: prototipo de megaevolución sobre `ChangeForm` (Etapa D). Necesita: una fila de megaforma (forma nueva de la especie en el NARC personal con `formFile`/`formCount`), gráficos de la forma, una megapiedra (ID libre de G5IT), la acción del menú de combate y la regla de habilidad activa de la mega. Antes, completar las pruebas pendientes de Darmanitan, Castform y cambio de Pokémon con el mismo replay.

### Relevo Claude · megas permanentes · 27/11/2026

El generador añade las 97 megas de PokeAPI como formas persistentes de su especie (activado por defecto; `WL_EXPAND_MEGAS=0` las quita). Sin cambios en el runtime. Verificado en las dos ediciones: captura de Mega-Charizard X salvaje y guardado con forma 1 y Garra Dura; en Blanco 2 también combate contra una mega rival, recarga, icono y ficha. Las expansiones preparadas del launcher (`%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\*`) se regeneraron con megas. Diseño y pendientes en [Límites](LIMITES_EXPANSION.md); pruebas en [TESTS](TESTS.md). Opciones de QA nuevas de `expand`: `WL_EXPAND_QA_WILD=especie,forma,nivel`, cuarto valor (forma) en `WL_EXPAND_QA_RIVAL`.

Siguiente acción (MEGA-05 ya verificado en las dos ediciones): la Etapa E (megaevolución temporal): botón en el menú de combate, una por entrenador, megapiedra de G5IT, `ChangeForm` a la forma mega con la habilidad de la mega activa solo en combate, y restaurar con el camino ya corregido de la capacidad 14.

### Relevo Claude · megaevolución temporal · 27/11/2026

Gen5 `ac33bf4` (capacidad 15): prototipo de megaevolución temporal (automática al atacar con la megapiedra, una por bando) y corrección general de las llamadas del runtime al juego (retorno centinela; afectaba a cualquier función con epílogo interpretado). Launcher: Charizardita X (120) e Y (121) como megapiedras de prueba en la tienda de objetos equipables. Verificado en las dos ediciones contra un rival con Charizardita X. Detalle en [Límites](LIMITES_EXPANSION.md) y [TESTS](TESTS.md).

Hecho después (gen5 capacidad 16): el jugador arma la megaevolución manteniendo R al elegir el ataque (verificado en las dos ediciones con y sin R). Falta un aviso visual en el menú. Siguiente acción: limitar la IA a bosses cuando se apruebe la lista, y generar las 95 megapiedras restantes (necesitan más números libres de objeto: 122–133, 426–427, 528–531 y, después, ampliar la tabla de objetos).

### Relevo Claude · megapiedras · 27/11/2026

Gen5 `15ddd88`/`68f3780` (capacidad 17) y launcher (este commit): 92 megapiedras en números de objeto reutilizados, con bolsillo corregido por el runtime. El launcher exige capacidad 17 para la expansión. Expansiones preparadas regeneradas (118 objetos). Faltan los iconos propios de las piedras, la tienda y la restricción a bosses (decisiones pendientes) y el aviso visual de R en el menú de combate. Detalle en [Límites](LIMITES_EXPANSION.md) y [TESTS](TESTS.md).

### Relevo Claude · botón MEGA · 27/11/2026

Gen5 `837ac41` (capacidad 18) y launcher (este commit): botón MEGA en la pantalla de movimientos, como en Pokémon X/Y, en vez de solo R. El launcher genera cuatro mapas de botones con el botón (copia del MOVER de los triples, palabra MEGA en 12 casillas libres del archivo 358 de a/0/1/1) y guarda su número en la cabecera de G5IT (bytes 10–11). Verificado en las dos ediciones (tocar el botón megaevoluciona; no tocarlo, no). Pendiente: combates triples y rotación (usan otros mapas), iconos de las piedras, tienda y bosses.

### Relevo Codex · MEGA en triples y rotatorios · 27/11/2026

Punto de partida verificado. Las ramas estaban limpias en `837ac41` (runtime, capacidad 18) y `8cc3b7b` (launcher). Se reutilizan como evidencia histórica los replays de Claude de habilidad 286, Meloetta, Darmanitan y mega permanente. La nueva prueba de triples y rotación parte de sus G5RP con G5IT v2 y del guardado de QA anterior al primer rival.

Los G5IT de Blanco 2 y Negro 2 contienen 92 entradas de megapiedra con 92 pares distintos de especie y forma. El CSV fijado contiene 97 megaformas. Las filas sin correspondencia propia son Rayquaza, Magearna Color Vetusto, las dos formas no rizadas de Tatsugiri y Meowstic hembra. Magearna, Tatsugiri y Meowstic ya tienen una piedra para otra de sus formas. Rayquaza no tiene asociación a objeto en los datos utilizados. Ampliar los disparadores a formas originales alternativas sigue siendo una tarea separada.

El runtime identifica al propietario con el orden nativo de clientes. Los bloques 0–5, 6–11, 12–17 y 18–23 corresponden a los clientes 0, 2, 1 y 3. El contador anterior llamado «por bando» ya separaba estos bloques. Su suposición de jugador = bloque 0 se reemplazó por el ID nativo. Una intención se vincula al Pokémon confirmado y solo se consume cuando el servidor completa el cambio de forma.

Gen5 `85a6040`, capacidad 19. Los formatos G5RP y G5IT se conservan. Las bases con los mapas MEGA de la capacidad 18 ya incluyen las casillas gráficas que reutiliza el runtime. «Actualizar port» regenera los ganchos.

En ambas ediciones se verificaron las dos entradas (táctil y R) en triples y rotatorios, la cancelación y el límite del mismo entrenador con dos candidatos. El guardado después de los cuatro combates conserva la forma y habilidad originales de la temporal y mantiene la forma y habilidad de la permanente. También se verificó retirar la temporal y volver a enviarla con su megaforma y habilidad activa. Las cachés verificadas quedaron en `ready` y el adaptador del launcher habilitó las dos bases existentes. Los nombres de los replays, resultados y checksums están en [Pruebas](TESTS.md#mega-en-triples-y-rotatorios--capacidad-19).

Los puntos de entrada del runtime están en `src/recomp/hle.rs` (overlay 167), el estado y el control de MEGA en `src/nds/megas.rs` y la capacidad en `src/main.rs`. El launcher exige la capacidad en `pokemon/src/gen5.cpp`. Para recompilar, cargar `tools/entorno-gen5.ps1`, ejecutar `cargo build --release --locked` en el runtime y `cmake --build build-pokemon` en el launcher. Para las cachés QA usar `gen5 update <caché> --cc=<gcc> --json`. El binario local del launcher usa `WL_GEN5_EXE` de ese entorno.

Validación posterior en ambos ports. El Pokémon elegido se debilitó antes del ataque y su sustituto pudo activar MEGA. En el 2 contra 2 de aventura, el jugador y un aliado de la IA se transformaron en el mismo turno. Las trazas identifican al jugador como entrenador 0 y al aliado como entrenador 2. En triples, una temporal convivió con dos permanentes y los dos bancos del guardado conservaron las formas y habilidades esperadas. Las tres pruebas pasaron con el runtime de capacidad 19 y parches exclusivos de QA. [Pruebas](TESTS.md#debilitamiento-y-entrenadores-aliados)

La IA automática con megapiedra sigue en el prototipo de Claude a la espera de la lista de bosses. Tienda, precios y frecuencia de encuentros siguen en la matriz.

Estado de Git. El runtime está en `claude-markel/parche-rom` y el launcher en `claude-markel/pokemon-bw2-randomizer`. Los guardados, parches y capturas de QA están fuera de Git.

### Iconos propios de megapiedras · 27/11/2026

Runtime `4a3c477`, capacidad 20. El generador del launcher añade las 92 ilustraciones originales al banco `a/0/2/5` y emite G5IT v3. El runtime conserva el bolsillo de objetos equipables y la compatibilidad con G5IT v1/v2. Los patches de ambas ediciones se regeneraron en la carpeta aislada `mega-icon-qa`. [Pruebas](TESTS.md#iconos-propios-de-megapiedras--capacidad-20) · [Fuentes](CREDITOS_SPRITES.md#iconos-de-las-megapiedras)

Para usar los iconos, compilar el launcher y el runtime actual, actualizar el port de cada edición y volver a preparar la base con `tools/pokemon-preparar-expansion.ps1`. Los perfiles Randomlocke conservan su parche por partida. Los perfiles creados con la base nueva incluyen los iconos. La preparación de QA usa el mismo comando `wl_pokemon_rand expand` con salida aislada.

### Habilidades modernas · 27/11/2026

El runtime queda en `6f760bb` con capacidad 22. Antes quedaron los cambios de daño en `0f2d7fb` y `9865999`. El inventario de 150 habilidades y las pruebas de daño se incorporaron al launcher en `546230a` y `848fa16`. Se probaron cinco pasivas nuevas, Mandíbula Dragón y Puño Férreo. Alas Vendaval ya modifica el orden nativo para la forma activa al ordenar. La mega temporal sorteada ganó el efecto desde el turno siguiente al de su transformación. [Inventario](INVENTARIO_HABILIDADES.md) · [Pruebas](TESTS.md#alas-vendaval--capacidad-22)

El cálculo de potencia, daño y prioridad vive en `src/nds/abilities.rs`. Los ganchos verificados de Blanco 2 y Negro 2 están en `battle_outcome_hook` de `src/recomp/hle.rs`. El orden se calcula en `ServerEvent_GetMovePriority`. La mega temporal cambia de forma más adelante en el turno, en `src/nds/megas.rs`. Si se adapta la prioridad del turno de transformación, contrastar primero la elección de MEGA y la habilidad efectiva de la forma de destino. Repetir en ambas ediciones el caso `alas-temporal-semilla`, más la regresión de debilitamiento, cancelación y restauración al terminar.

Siguiente tarea dentro de las 56 sorteables iniciales. Implementar Antibalas (171). Usar como referencia el evento nativo de insonorización para el bloqueo y el aviso. El criterio de proyectil debe venir de las banderas contrastadas con el catálogo de movimientos, y Rompemoldes debe permitir el golpe. Probar un proyectil, un ataque sonoro ajeno a esa categoría y un ataque del rival con Rompemoldes antes de marcarla como verificada. Continuar con las demás filas ausentes. Las 35 provisionales y las 58 fuera del sorteo siguen en sus fases correspondientes.

Para reproducir el trabajo, seguir [Compilación](BUILD.md#pasivas-y-prioridad-de-habilidades-modernas). Las entradas, parches aislados, trazas y guardados están en `build-pokemon/qa-randomizer-relevo/modern-abilities-qa` y `runs`. Los replays de prioridad usan `megas-qa/<ed>-ver.inputs`, `sinboton.touches` y el estado `modern-abilities-qa/<ed>/alas-<caso>`. La prueba temporal sustituye el parche por `modern-abilities-qa/<ed>-177.g5rp`, conserva las tablas auxiliares de la base y usa `alas-temporal.inputs/.touches`. Los perfiles, guardados y ROM de usuario no se utilizaron en estos cambios.

### Lote pasivo de potencia y daño · 28/11/2026 (Claude)

Runtime `4e9bc90`, capacidad 23; launcher `ff6df3b`. Claude toma el relevo de Codex en `abilities.rs`, `hle.rs` y `expansion.cpp`. Doce habilidades pasivas tienen efecto propio en `src/nds/abilities.rs` (`power_modifier` y `damage_defense_modifier`, con las listas de banderas de Showdown para mordisco, pulso y corte). Verificadas: Pelaje Recio, Mandíbula Fuerte, Acero Templado, Guardia Espectro, Armadura Prisma, Transistor, Transportarrocas y Cortante. Parciales: Megadisparador (falta Pulso Cura), Pompa (falta la inmunidad a quemadura), Alma Acerada (falta el aliado) y Sal Purificadora (falta la inmunidad a estados). Las habilidades con efecto propio ya no reciben los manejadores del donante (`has_own_effect`). [Inventario](INVENTARIO_HABILIDADES.md) · [Pruebas](TESTS.md#lote-pasivo-de-potencia-y-daño--capacidad-23)

En el launcher, `kOwnWideAbilities` (en `expansion.h`) reúne las habilidades mayores de 255 con efecto propio: 262, 263, 272, 276 y 292. El mapa G5AB llega hasta la 292, esas IDs tienen nombre y descripción y entran en el sorteo. El adaptador exige la capacidad 23. Para sortear otra habilidad ancha, primero hay que darle efecto en el runtime y añadirla a esa lista.

`tools/pokemon-smoke.ps1` ya no se corta cuando gen5 escribe en stderr: con `ErrorActionPreference = 'Stop'`, PowerShell 5.1 convertía la primera línea de depuración en un error y la prueba acababa sin resumen. El informe pasa a UTF-8.

Antibalas (171), runtime `87f13a0`, capacidad 24. El generador le da como donante Insonorizar (43). El gancho `BattleSoundproofFlag` (`hle.rs`, ov167 + 0x26b02, tras `getMoveFlag(move, 8)` en `HandlerSoundproof`) cambia el resultado por la lista de bombas de Showdown si el defensor tiene la habilidad 171. El aviso, el mensaje «No afecta a…» y Rompemoldes son los nativos, porque el elemento de evento se registra con la ID del donante. Las instalaciones necesitan `gen5 update` (cambia el código generado). El adaptador exige la capacidad 24.

Pompa y Sal Purificadora, capacidad 25. Las habilidades de `NATIVE_DONOR` tienen daño propio y además conservan un donante: Pompa, Velo Agua (41); Sal Purificadora, Defensa Hoja (102). Los ganchos `BattleLeafGuardWeather` y `BattleLeafGuardYawnWeather` (ov167 + 0x252ec y 0x25326, tras `GetWeather`) responden sol si el Pokémon tiene la 272. En el launcher, `own_wide_donor` permite ese donante en el mapa G5AB de una habilidad ancha. El adaptador exige la capacidad 25.

Pieles, Voz Fluida y Primer Auxilio, capacidad 26. Piel Helada, Piel Feérica, Piel Celeste, Piel Eléctrica y Voz Fluida toman a Normalidad (96) como donante. `BattleMoveParamEntry` (ov167 + 0x1070c) guarda el movimiento, porque GET_MOVE_PARAM no lo lleva en una variable de evento. `BattleNormalizeEntry` y `BattleNormalizeType` (ov167 + 0x26088 y 0x2609a) eligen el tipo que escribe el manejador. Si la habilidad no convierte el movimiento, el tipo se reescribe con su propio valor. El 1,2 de las pieles se aplica en la fase de potencia cuando el tipo de los datos del movimiento era Normal. Primer Auxilio suma 3 en el gancho de prioridad de Alas Vendaval. El adaptador exige la capacidad 26.

Firmeza, Hidrorrefuerzo y Combustible, capacidad 27. Toman a Justiciero (154) como donante. `BattleJustifiedType` (ov167 + 0x28892) responde «Siniestro» cuando se cumple su condición. `BattleJustifiedStat` (ov167 + 0x288b4) escribe la estadística en el trabajo +4 y los niveles en +0xc antes de `PopWork`. El aviso y el mensaje son los nativos.

Pulso Cura con Megadisparador, capacidad 28. `BattleSimpleRecover` (ov167 + 0xd464) guarda el movimiento y el usuario. `BattleMoveHealEntry` y `BattleMoveHealRatio` (ov167 + 0x11c38 y + 0x11c48) cambian el porcentaje de 50 a 75.

Auras, capacidad 29. `field_abilities` busca con `BattleEvent_SeekItem` (ov167 + 0x2327c, factor 4) los objetos de evento de habilidad de los 24 Pokémon. Así se sabe quién está en el campo, descartando los rotados (bit 30). Las auras, Rompeaura y Alma Acerada toman a Más (57) como donante solo para tener ese objeto. Más solo actúa con un aliado Más o Menos. En la fase de potencia, los ataques Siniestro, Hada y Acero consultan el campo.

Pendiente: el aviso de entrada de las auras y una prueba en dobles del aliado de Alma Acerada.

### Checkpoint de la noche · 28/11/2026 (Claude)

Rama del runtime `claude-markel/parche-rom` y rama del launcher `claude-markel/pokemon-bw2-randomizer`, sin push. Último bloque cerrado: Geofagia, Cuerpo Horneado, Surcavientos y Termoconversión (capacidad 30). Los dos primeros quedan verificados y los dos últimos parciales. `BattleAbsorbType` (ov167 + 0x26810, entrada de `CommonDamageRecoverCheck`) cambia el tipo que comprueban Absorbe Elec, Electromotor y Herbívoro según la habilidad real. `BattleAbsorbRaise` (+ 0x268d4, `CommonTypeNoEffectRankUp`) da +2 Defensa a Cuerpo Horneado. El launcher añade las cuatro a `kOwnWideAbilities` con su donante en `own_wide_donor`. Los parches de rival de la QA se derivan ahora de una base generada con el generador actual (`pasivas-qa/<ed>-base.g5rp`, `WL_EXPAND_QA_WILD=129,0,5`). Usan su mapa G5AB sin retoques, y con ella el aviso muestra «Cuerpo Horneado de Ferroseed» en las dos ediciones. No quedan procesos activos.

Bloque de campo cerrado (capacidad 31). `battle_has` comprueba en memoria si alguna habilidad de `FIELD_ABILITIES` está en el combate; solo entonces se llama a `BattleEvent_SeekItem`. `field_power_modifier` añade Batería y Fuente Energía para un aliado del mismo bando. `ruin_modifier` aplica los cuatro Tesoros del Desastre en la fase de daño. Las cuatro habilidades Debacle (284–287) se sortean, con Más como donante de presencia. Fuente Energía deja de usar Compiescolta. Batería y Fuente Energía necesitan un combate doble para verificarse en el juego. Movimientos, capacidad 32. [Inventario de movimientos](INVENTARIO_MOVIMIENTOS.md), generado con `pasivas-qa/moves_ts.py` y `pasivas-qa/movedoc.py` (copias locales de QA). Sus fuentes son `moves.json` y `data/moves.ts` de Showdown. De los 275 movimientos nuevos, 138 usan la plantilla de datos sin lógica especial, 18 tienen donante nativo y 119 tienen lógica propia pendiente. `BattleMoveHandlers` (ov167 + 0x2c244, entrada de `MoveEvent_AddItem`) sustituye el movimiento por su donante de `MOVE_DONORS`. `native_move_template` (en `expansion.cpp`) copia los datos del mismo donante. Las capturas confirman Calamidad, Escudo Real y Triple Axel en las dos ediciones. Capacidad 33: ocho donantes más, y Nitrochoque y Electroderrape (`move_damage_modifier`). Recuento: 2 movimientos con lógica propia verificada, 3 con donante verificado, 23 con donante sin verificar, 138 con plantilla de datos y 109 pendientes. Capacidad 34: `BattleEffectivenessMove` (ov167 + 0x11094) y `BattleTypeEffectiveness` (+ 0x1131a, tras `GetTypeEffectiveness`) aplican `effectiveness_rule`. Liofilización está verificada; Plancha Voladora y Mil Flechas, sin verificación suficiente. Animaciones: `animation_donor` prefiere a los donantes de la misma forma (`kShapeFlags`). Sprites: según el informe de `expand`, solo Mega-Zygarde no tiene sprite convertido en la fuente fijada (PokeAPI/sprites `c0542f7c`) y usa el de la especie. Cambiar esa fuente es una decisión del usuario, porque está fijada.

Decisiones pendientes del usuario:
- ~~Granizo o nieve~~: resuelto el 28/11 con la regla de la Gen 9. Es nieve (capacidad 35).
- ~~Fuente del sprite de Mega-Zygarde~~: no hay ninguno en estilo BW con licencia de uso. Usa el de Zygarde Completo de la misma fuente fijada (28/11).
- Permiso de los autores para animaciones o sprites de Essentials, que no tienen licencia.

Cierre de la noche (28/11/2026). Runtime `claude-markel/parche-rom`, capacidad 34. Launcher `claude-markel/pokemon-bw2-randomizer`. Árboles limpios, sin push y sin procesos activos. Regresión final en TESTS. Para jugar con estos cambios hay que compilar el runtime y el launcher, actualizar el port de cada edición y volver a preparar la expansión con `tools/pokemon-preparar-expansion.ps1`. El launcher exige la capacidad 34. Los Randomlocke ya creados conservan su parche, y uno nuevo usa la base nueva. Siguiente: más lógica de movimientos de la lista pendiente (106) y habilidades sorteables sin efecto (38).

### Nieve de Gen IX · 28/11/2026 (Claude)

Markel dio autonomía total y fijó una regla: ante una duda de diseño, aplicar la Gen 9 o Champions. Runtime capacidad 35:
- `BattleWeatherDamage` (ov167 + 0xf038) quita el daño del granizo.
- La fase de daño aplica ×2/3 a los ataques que usan Defensa contra un Pokémon de tipo Hielo con granizo, mediante `GetWeather` (+ 0x12508) y `DoesMonHaveType` (+ 0x21754).
- `MoveWeather` (arm9, patrón de `GetMoveWeather`) hace que Paisaje Nevado y Fría Acogida invoquen el clima de Granizo.

El generador cambia los textos de combate a «nevar». Gélido, Manto Níveo y Ventisca conservan su regla de granizo, igual que con la nieve en Gen 9. Quitanieves usa como donante Nado Rápido, que pide nieve (capacidad 36). Capacidad 37: Baba, Rizos Rebeldes y Cólera usan el manejador de Justiciero (`reaction_raise`). Regia Presencia y Cuerpo Vívido usan el de Insonorizar (`priority_blocked`). Vigilante y Monotema van en la fase de potencia (`attack_modifier`). Se corrige el bando (`battle_side`: id < 12). Capacidad 38: `primal_effectiveness` en el gancho de eficacia, con el flujo guardado en `effectiveness_move`. El generador escribe en el mapa G5AB el donante de todas las habilidades de `similar_abilities`, aunque ninguna especie las tenga. Capacidad 39: Ensañamiento usa `BattleCriticalEntry` y `BattleCriticalRoll` (ov167 + 0x10e50 y + 0x10ee2) y lee el veneno en BattleMon + 0x30. Capacidad 40: Revés usa el manejador de Detonación (106) con `BattleAftermathContact` y `BattleAftermathAmount` (ov167 + 0x25eb4 y + 0x25eec). Pendiente: Velo Aurora y el cambio de Pokémon de Fría Acogida.

### Checkpoint · 28/11/2026, trabajo continuo (Claude)

Runtime en capacidad 42 (`6bcc352`) y launcher en `09d1c1e`, sin push. Bloques cerrados desde la noche:
- Nieve (35).
- Quitanieves (36).
- Reacciones y prioridad (37), con la corrección del bando.
- Climas primigenios y donantes de todo el mapa G5AB (38).
- Ensañamiento (39).
- Revés (40).
- Psicocolmillo (41).
- Electropico, Branquibocado, Prensa Metálica e Hidrovapor (42).

Recuentos de habilidades: 38 verificadas, 13 parciales, 4 implementadas sin verificación jugable, 24 provisionales y 71 pendientes. De las pendientes, 25 se sortean sin efecto y 46 están fuera del sorteo.

Recuentos de movimientos: 4 con lógica propia verificada, 4 sin verificación suficiente, 6 con donante verificado, 24 con donante sin verificar, 5 no aplicables, 136 con plantilla y 96 pendientes.

En marcha: la regresión completa de `lote-pasivas.ps1`. Siguiente: los campos (Electrogénesis y similares) exigen una mecánica nueva. Antes van las sorteables que pueden usar donantes nativos (Pelusa, Coraza Reflejo, Expulsarena, Cuerpo Mortal y Antibarrera) y la lógica de movimientos pendiente.

### Checkpoint · 28/11/2026, tarde (Claude)

Runtime en capacidad 48 (`ecf97f8`) y launcher en `e467f18`, sin push. Desde el checkpoint anterior:
- Pelusa (43).
- Fuerza G y Láser Veleidoso (44).
- Lariat Oscuro y Paso Dimensional (45).
- Plancha Corporal (46).
- Coraza Reflejo (parcial).
- `BattlePopWork` para Tenacidad, Espada Indómita, Escudo Recio y Ultraimpulso (47).
- Coránima y relinchos (48).
- Verificaciones con Magikarp de nivel 1 (`pasivas-qa/<ed>-nivel1.g5rp`, `ko.py`).
- La regresión de la capacidad 47 pasó: 294 replays.

Recuento de habilidades: 45 verificadas, 15 parciales, 4 implementadas sin verificación jugable, 19 provisionales y 67 pendientes. De las pendientes, 23 se sortean sin efecto y 44 están fuera del sorteo.

Recuento de movimientos: 7 con lógica propia verificada, 4 sin verificación suficiente, 16 con donante verificado, 16 con donante sin verificar, 5 no aplicables, 125 con plantilla y 102 pendientes.

Lo que falta depende sobre todo de mecánicas nuevas: campos (siete habilidades y unos doce movimientos), cambios de forma de especie (Cambio Táctico, Banco, Disfraz, Cara de Hielo, Tragamisil, Agrupamiento) y efectos de varios turnos.

### Checkpoint · 28/11/2026, campos (Claude)

Runtime en capacidad 50 y launcher sin push. Desde el checkpoint anterior:
- Golpe Fantasma, Cuchilla Solar y Cerco Dimensión (49).
- Campos (50): estado propio en el runtime (`TERRAIN`), textos 1000–1003, potencias y daños.
- Movimientos de campo: Voltiocambio, Vasta Fuerza, Psicohojas, Explosión Bruma, Pulso Campo, Fitoimpulso, Rodillo de Acero y Giro Helado.
- Electrogénesis, Psicogénesis, Nebulogénesis, Herbogénesis y Manto Frondoso.
- Cólera Ardiente con la regla de Pataleta.

Recuento de habilidades: 46 verificadas, 18 parciales, 5 implementadas sin verificación jugable, 19 provisionales y 62 pendientes. Recuento de movimientos: 17 con lógica propia verificada, 7 sin verificación suficiente, 19 con donante verificado, 16 con donante sin verificar, 8 no aplicables, 125 con plantilla y 83 pendientes.

Siguiente: Cola Surf y Mimetismo, que necesitan un gancho de velocidad o de tipo. También los efectos de estado de los campos, los cambios de forma de especie y los efectos de varios turnos.

### Checkpoint · 28/11/2026, noche (Claude)

Runtime confirmado en la capacidad 56 (`64eb566`) y launcher en `048f59d`, sin push. Desde el checkpoint de los campos:
- Cola Surf (51).
- Donantes nativos (52–53): Trueno Súbito, Palma Rauda, Limpieza General, Bálsamo Osado, Rayo Meteórico, Electrorrayo, Recogearena, Cambiapoder, Decalcomanía, Escaramuza, Cura Selvática y Plegaria Lunar.
- Homenaje Póstumo (54), Puño Furia (55) y Desahogo (56).

Sin confirmar (capacidad 57): el gancho `BattleConditionCheckFail` (ov167 + 0x0cd7e) impide los problemas de estado con Campo de Niebla y el sueño con Campo Eléctrico. Afecta a `abilities.rs`, `hle.rs`, `threads.rs`, `main.rs` y `gen5.cpp`. Falta compilar (`cargo build`), ejecutar `gen5 update` en las dos cachés y lanzar `lote-pasivas.ps1 -Filter 'nebulogenesis|electrogenesis-hipnosis|manto-frondoso-no-hipnosis'`. Antes, ejecutar `py -3 modern-abilities-qa/lote-pasivas.py` y `py -3 pasivas-qa/campos.py`. Cuando termine, comprobar en `regresion-c56.log` y en `runs/` la regresión completa de la capacidad 56, que estaba en marcha.

Pendiente: Líbero y Mutatipo (posible gancho en `HandlerTruant`, ov167 + 0x26c94, con `BTL_HANDLER_CHANGE_TYPE`) y Mimetismo. También la curación del Campo de Hierba, el bloqueo de prioridad del Campo Psíquico, los cambios de forma y los efectos de varios turnos.

### Checkpoint · 28/11/2026, capacidad 61 (Claude)

Runtime en `17e2d93` y launcher en `0feb7dc`, sin push. Desde el checkpoint anterior:
- 57: Campos de Niebla y Eléctrico impiden problemas de estado (`BattleConditionCheckFail`, ov167 + 0x0cd7e).
- 58: Mutatipo y Líbero. Cambio de tipo silencioso, una vez por entrada.
- 59: Mimetismo.
- 60: tipo de Danza Despertar y Pulso Campo (`BattleMoveParamType`, ov167 + 0x10780). Este gancho sirve para otros movimientos que cambian de tipo.
- 61: Campo Psíquico frente a movimientos con prioridad (`BattleNoEffectCheck`, ov167 + 0x0990a).

Regresión de la capacidad 61: 412 replays en PASS. Cinco replays de Negro 2 salieron sin traza porque no saltó el encuentro. Repetidos solos, todos dieron su traza.

Recuento de habilidades: 47 verificadas, 22 parciales, 4 sin verificación jugable, 19 provisionales y 58 pendientes (14 sorteables sin efecto). Recuento de movimientos: 21 con lógica propia verificada, 30 con donante verificado y 67 pendientes.

Pendiente: curación del Campo de Hierba; tipos por forma (Rueda Aural, Garrote Liana, Furia Taurina); cambios de forma; Expulsarena, Antibarrera, Cuerpo Mortal, Carrillo, Maduración, Remoto y Amor Filial; efectos de varios turnos.

### Intento descartado · curación del Campo de Hierba

Se probó un gancho en `ServerEvent_TurnCheck`, en ov167 + 0x0eb20, justo después de los manejadores con `TURN_CHECK_END`. El gancho llamaba a `BattleHandler_PushWork(flow, RECOVER_HP, id)`, y `PushWork` devolvía bien el parámetro. Pero al ejecutarlo, con `BattleHandler_PopWork` o con `Execute` (+ 0x12b98) seguido de `PopWork` del estado (+ 0x17128, `flow + 0x1d78`), el combate se cuelga en las dos ediciones con `undefined instruction ... at 0x3E`. Se revirtió el cambio. El parche está en `pasivas-qa/grassy-heal-intento.patch`. Hay que averiguar por qué falla llamar a `Execute` desde un gancho a mitad de función. Una opción es hacerlo desde un manejador de evento real, como el de Restos con un donante.

### Checkpoint · 28/11/2026, verificación de donantes (Claude)

Comprobados en pantalla: Furia Taurina, Clemencia, Furia Natural, Patada Hacha, Plegaria Lunar y Resarcimiento. Foco falla en combates individuales, como Señuelo, y Rueda Aural pasa a «no aplicable». Movimientos: 21 con lógica propia verificada, 36 con donante verificado, 11 con donante sin verificar y 66 pendientes. Los once restantes (Lariat Oscuro, Chulería, Viraje, Dracoenergía, Mil Púas Tóxicas, Marcha Espectral, Vendaval Gélido, Electormenta, Simún de Arena, Giro Mortífero y Foco) necesitan casos con estado o clima en el rival, o con una segunda criatura en el equipo.

### Checkpoint · 28/11/2026, capacidad 73 (Claude)

Runtime y launcher en commits locales, sin push. La regresión de la capacidad 70 dio 532 PASS.

Técnicas nuevas:
- `BattleNoEffectCheck` (ov167 + 0x0990a) sirve tanto para hacer fallar un movimiento por su condición como para aplicar efectos de movimientos de estado sin manejador nativo.
- `BattleMoveParamType` y `BattleMoveParamCategory` cambian el tipo y la categoría.
- `BattleProtectBreak` deja pasar ataques a través de la protección.
- Reescritura del trabajo de un donante en `pop_work` o `justified_stat`, a `CHANGE_WEATHER`, `REMOVE_SIDE_EFFECT` o `ADD_SIDE_EFFECT`. Solo es seguro con trabajos de `STAT_CHANGE`, que tienen el tamaño suficiente.
- Las condiciones se escriben directamente: Mal de Ojo, Bilis y Canto Mortal.
- El byte de curación negativo de los datos es el coste en PS.

Recuento de habilidades: 62 verificadas, 39 parciales, 5 sin verificación, 19 provisionales y 25 pendientes (10 sorteables sin efecto). Recuento de movimientos: 36 con lógica propia verificada, 30 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 22 pendientes.

Sigue sin resolverse la curación desde ganchos a mitad de función (`Execute` cuelga el combate). Por eso siguen pendientes Absorbefuerza, Purificación, Hora del Té, Atiborramiento, Salazón, Deslome, Estruendo Escama y la curación del Campo de Hierba.

### Checkpoint · 29/11/2026, capacidad 79 (Claude)

Runtime y launcher en commits locales, sin push. La regresión de la capacidad 79 dio 590 PASS.

Desde la capacidad 73:
- Estruendo Escama y Deslome (Tambor reescrito).
- Absorbefuerza y Purificación (Divide Dolor reescrito, con `CURE_CONDITION`).
- Megasol, Medicina Extraña, Unísono y Cerrojo Feérico.
- Maduración y Carrillo sobre los trabajos de las bayas.
- Gas Reactivo, Títere Tóxico, Receptor y Reacción Química.
- Amor Filial (`BattleMultihitMax`).
- Mutatipo y Líbero, ahora por ID de combate.

Lecciones:
- Los ganchos solo actúan al principio de un bloque, al volver de una llamada. Al moverlos hay que ejecutar `gen5 update`.
- El `BattleMon` que llega a `BattleMonAppeared` puede ser otra copia: hay que comparar por ID de combate (+0x19), no por puntero.
- Poner condiciones que dependen de un manejador de evento, como Acua Aro, no tiene efecto. Las que el motor procesa por sí solo, como Canto Mortal o Mal de Ojo, sí funcionan.

Tercer intento descartado de curar con el Campo de Hierba: prestar la condición de Acua Aro no cura, porque esa condición necesita su manejador.

Recuento de habilidades: 63 verificadas, 44 parciales, 9 sin verificación jugable, 19 provisionales y 15 pendientes. Las pendientes son:
- Cambios de forma: Agrupamiento, Mutapetito, Cambio Heroico y Comandar.
- Teracristal: Evocarrecuerdos, Teracambio, Teracaparazón y Teraformación 0.
- Solo en dobles: Hélice Caudal, Acérrimo y Hospitalidad.
- Otras: Remoto, Recogebolas, Rumia y Poder Fúngico.

Recuento de movimientos: 40 con lógica propia verificada, 31 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 17 pendientes. Los pendientes necesitan un tercer tipo, nuevos efectos de bando o de campo, curaciones fuera de un manejador, cambio de Pokémon o revivir.

### Cuarto intento descartado · curación del Campo de Hierba

Desde un gancho en `ServerEvent_TurnCheck`, en +0x0eb20 o en el retorno +0x0eb26, se llamó directamente a `BattleHandler_RecoverHP` (+0x12fac). Todos los combates con Campo de Hierba se cuelgan (`undefined instruction ... at 0x3E`), aunque la función del gancho vuelva enseguida. En cambio, llamar a `BattleHandler_AddSideEffect` desde `BattleNoEffectCheck` sí funciona (Hachazo Pétreo, capacidad 82). El problema parece estar en enganchar `ServerEvent_TurnCheck`, no en la curación. Se ha revertido. Una opción por probar es curar desde `BattleNoEffectCheck` o desde otro punto del flujo de fin de turno.

Quinto intento, también descartado: llamar a `BattleHandler_RecoverHP` desde el gancho de `BattleTurnEnd`, que ya funcionaba. Sí curó un PS (17 → 18), pero la llamada nunca volvió. Después de eso, el runtime dejó de ejecutar el resto de su lógica de fin de turno. La curación encola órdenes que esperan al cliente, así que no se puede llamar desde un gancho. Se ha revertido.

### Checkpoint · 29/11/2026, capacidad 84 (Claude)

Runtime y launcher en commits locales, sin push.

Desde la capacidad 79:
- Aguzar y Teracaparazón (80).
- Remoto, con un gancho en la entrada de getMoveFlag (81).
- Hachazo Pétreo y Tajo Metralla, con llamada directa a `BattleHandler_AddSideEffect` (82).
- Red Viscosa (83).
- Halloween y Condena Silvana (84).

Evocarrecuerdos, Teracambio y Teraformación 0 quedan como no aplicables, porque el encargo excluye la teracristalización.

Recuento de habilidades: 64 verificadas, 45 parciales, 9 sin verificación, 19 provisionales, 3 no aplicables y 10 pendientes. Recuento de movimientos: 43 con lógica propia verificada, 34 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 11 pendientes.

Lo que queda pendiente y por qué:
- Curar o quitar PS desde un gancho: la llamada a `RecoverHP` o `CureCondition` no vuelve o detiene el emulador. Afecta a la curación del Campo de Hierba, Salazón, Hora del Té, Atiborramiento, Aria Burbuja y Hospitalidad.
- Cambiar o revivir Pokémon: Plegaria Vital, Autotomía (Shed Tail) y Cambio Heroico.
- Formas en combate: Agrupamiento, Mutapetito y Comandar.
- Movimientos con efectos que el motor no tiene:
  - Pico Cañón y Coraza Trampa: carga con prioridad.
  - Mandato: repetir el movimiento de otro.
  - Cambio de Cancha: intercambiar las condiciones de bando.
  - Geocontrol: el donante de carga hace daño al usuario.
- Habilidades solo de dobles: Hélice Caudal, Acérrimo y Hospitalidad.
- Otras: Recogebolas (solo afecta a capturas) y Rumia y Poder Fúngico (por implementar).

### Checkpoint · 29/11/2026, capacidad 88 (Claude)

Runtime y launcher en commits locales, sin push. La regresión completa da 624 PASS.

Técnica nueva: el runtime no llama a las funciones del motor que muestran algo. Cambia el dato del servidor y escribe él mismo las órdenes en la cola (`BtlServerFlow` + 0xc, formato de `BtlServerCmdQueue_Put`). Otra opción es reescribir los trabajos que empuja el manejador de un donante.

Desde la capacidad 84:
- Curación del Campo de Hierba (85).
- Salazón (86).
- Aria Burbuja (87).
- Atiborramiento, Plegaria Vital y Poder Fúngico (88).

Recuento de habilidades: 64 verificadas, 46 parciales, 9 sin verificación, 19 provisionales, 3 no aplicables y 9 pendientes. Recuento de movimientos: 45 con lógica propia verificada, 36 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 7 pendientes.

Lo que queda pendiente y por qué:
- Comer bayas desde un gancho: `BattleHandler_ForceUseItem` detiene el juego. Afecta a Hora del Té y Rumia.
- Cambiar de Pokémon: Autotomía (Shed Tail) y Cambio Heroico.
- Formas en combate: Agrupamiento, Mutapetito y Comandar.
- Pico Cañón, Coraza Trampa, Mandato, Cambio de Cancha y Geocontrol.
- Solo de dobles: Hélice Caudal, Acérrimo y Hospitalidad.
- Recogebolas, que solo afecta a capturas.

### Checkpoint · 29/11/2026, capacidad 97 (Claude)

Runtime y launcher en commits locales, sin push. La regresión completa de la capacidad 96 da 642 PASS.

Desde la capacidad 88:
- Cambio de Cancha (89).
- Autotomía (90).
- Hora del Té (91).
- Rumia (92).
- Geocontrol (93).
- Pico Cañón y Coraza Trampa (94).
- Mutapetito (95).
- Cambio Heroico (96).
- Hospitalidad (97).

Técnicas que funcionan:
- Escribir órdenes en la cola del servidor.
- Reescribir en `BattlePopWork` los trabajos del manejador de un donante. Por ejemplo, Tambor se usa para comer bayas, Relevo para Autotomía e Impulso para Rumia.
- Tocar directamente `sSideEffects` de ov169 (0x0689e960).

Recuento de habilidades: 64 verificadas, 49 parciales, 10 sin verificación, 19 provisionales, 3 no aplicables y 5 pendientes. Recuento de movimientos: 50 con lógica propia verificada, 37 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 1 pendiente.

Lo que queda pendiente y por qué:
- **Mandato:** el motor no puede hacer que otro Pokémon repita su movimiento, y llamarlo desde un gancho se cuelga.
- **Agrupamiento:** no hay orden para cambiar los PS máximos del cliente.
- **Comandar:** solo de dobles; exige ocultar a Tatsugiri y gestionar sus turnos.
- **Hélice Caudal y Acérrimo:** solo de dobles; en individual no hay redirección, así que actúan igual que sin la habilidad.
- **Recogebolas:** solo afecta a las capturas.

### Checkpoint · 29/11/2026, capacidad 101 (Claude)

Runtime y launcher en commits locales, sin push. La regresión completa da 650 PASS.

Desde la capacidad 97 se han hecho:
- Agrupamiento (98), que también actualiza el máximo de la barra de PS.
- Hélice Caudal y Acérrimo (99), con el gancho `BattleBaitTarget`.
- Recogebolas (100), con el gancho `BattleBallCapture` y la variable de QA `GEN5_QA_BALL_MISS`.
- Comandar (101).

Recuento de habilidades: 64 verificadas, 51 parciales, 13 sin verificación jugable (las de dobles entre ellas), 19 provisionales, 3 no aplicables y ninguna pendiente. Recuento de movimientos: 50 con lógica propia verificada, 37 sin verificación suficiente, 38 con donante verificado, 11 con donante sin verificar, 13 no aplicables, 125 con plantilla y 1 pendiente.

Único pendiente: Mandato. El motor no puede hacer que otro Pokémon repita su movimiento, y llamar a la ejecución desde un gancho se cuelga.

Para seguir:
- Verificar en un combate doble lo que solo tiene efecto en dobles: Hospitalidad, Hélice Caudal, Acérrimo y Comandar.
- Añadir sprites de forma para Zygarde Completo, Palafin Heroico y Morpeko Voraz.

### Importación de recursos de Boundless · 29/11/2026

Checkpoint local `checkpoint/boundless-20261129` en runtime `faa0d7d` y launcher `745be67`. La copia de Boundless coincide con el SHA-256 oficial de v1.0.4. Las pruebas de esta etapa usan solo los perfiles aislados de QA.

`tools/wl_pokemon_rand.cpp` añade el inventario, el análisis de B2ST, la lectura de bancos de nombres y la aplicación de un paquete gráfico estándar. `tools/pokemon-mapear-boundless.py` obtiene las referencias del cargador y cruza nombres y formas con PokeAPI y Showdown. Las 376 altas y los 307 registros de formas se enlazan a bloques completos. `inventario-sprites.jsonl` permite recuperar la geometría y las secuencias de ambas vistas en 1 330 registros base o de forma. El caso visual de ambos ports usa una figura sintética. [Comandos](INVENTARIO_BOUNDLESS.md#reproducción) · [Pruebas](TESTS.md#importación-gráfica-aislada--29112026)

### Sprites animados de las especies base · Gen5 103

El runtime `ec4d2d2` reproduce las secuencias en las texturas que usa MCSS. El importador `boundless-sprite-overlay` verifica la identidad y los 20 hashes de cada bloque y prepara una pista por vista. El script `tools/pokemon-animar-expansion.ps1` repite la importación local para una base preparada. Las dos bases de QA con las 376 especies están bajo `build-pokemon/qa-boundless/expansiones-verificadas`. Los auxiliares de la base se copiaron junto a cada parche. [Comandos y actualización](BUILD.md#animaciones-locales-de-boundless)

Comprobado en ambas ediciones. Nickit aparece completo de frente y de espalda. Tyrantrum reproduce una pista v6 de espalda sin corrupción tras corregir el diccionario fijo y Koraidon reproduce la vista de 160 × 128 de frente. La semilla clásica de QA conserva los datos de combate y cambia únicamente Pokegra y los gráficos de selección del inicial. [Pruebas y capturas](TESTS.md)

Siguiente tarea. Validar visualmente las paletas variocolor, los cambios de forma y los combates múltiples. Para las formas alternativas, resolver identidades de origen y destino antes de ampliar el importador. Zygarde Completo y Mega-Zygarde ya tienen bloques distintos. Las dos variantes de Zygarde 10 % conservan candidatos ambiguos. Si se continúa con ataques, empezar por las referencias de scripts, partículas, texturas y sonido de Pataleta o Rueda Aural.

### Identidades de forma y parches de 950 pistas · Gen5 103

El importador de sprites admite formas canónicas y verifica la fila de especie y la de forma antes de decidir qué bloque reemplazar. Las dos expansiones de QA con 99 formas están en `qa-boundless/formas-verificadas`. Las 96 megas importadas tienen pista frontal y trasera. Falta el bloque separado de Mega-Magearna Color Vetusto. Las formas sin destino compatible están en `cobertura-formas-destino.jsonl`. [Inventario](INVENTARIO_ANIMACIONES.md#formas-y-megaevoluciones)

Confirmados los recorridos visuales de Mega-Charizard X salvaje y tras activar MEGA. El log de la secuencia triple registra hasta cinco texturas simultáneas. Quedan por ensayar la restauración visual al cerrar el combate, los colores variocolor y seis texturas simultáneas. Los recursos de ataque y el efecto de transición de MEGA requieren localizar y validar sus dependencias.

### Gritos y seis sprites en triples · Gen5 104

Runtime `85d9151`. Las compilaciones de QA de ambas ediciones incorporan las llamadas de resolución y carga de gritos. `pokemon-animar-expansion.ps1 -IncluirGritos` genera todo el lote con la misma ROM de Boundless y la expansión local correspondiente. Las dos bases están en `build-pokemon/qa-boundless/audio-verificado`. El catálogo importado incluye los 376 gritos base y el específico de Mega-Charizard X. Las semillas de control conservaron el banco. [Preparación local](BUILD.md#banco-local-de-gritos) · [Pruebas](TESTS.md#gritos-de-boundless--gen5-104)

Un segundo escenario triple usa dos megaformas permanentes en el equipo del jugador y registra las seis texturas activas en Blanco 2 y Negro 2. Quedan pendientes los sonidos de movimientos y de transformación, los recorridos de variocolor y rotatorios y la entrega de las bases animadas desde el propio launcher. El siguiente punto técnico es rastrear el despacho visual de Boundless para identificar Pataleta y Rueda Aural antes de remapear sus recursos.

### Compatibilidad de perfiles con recursos audiovisuales

Los manifiestos nuevos de Randomlocke declaran `minimumExpansion` si incorporan gráficos G5AF o gritos G5CR. El adaptador compara la capacidad comunicada por Gen5 antes de iniciar el juego. Si el perfil declara `palettesSha256`, también verifica su `iconos.bin`. Los manifiestos antiguos siguen admitidos. Las cuatro salidas de QA que fijan el contrato están en `build-pokemon/qa-boundless/semillas-auxiliares-verificadas`. [Pruebas](TESTS.md#compatibilidad-del-launcher-con-los-recursos-audiovisuales)

El runtime `eb620cd` permite medir un tramo concreto con `GEN5_PROFILE_FROM`. Se compararon ambas ediciones con seis sprites. El p95 del tramo animado fue inferior a 9,4 ms en las dos ediciones. El aumento de RAM y CPU y los límites de la medida están registrados en [TESTS](TESTS.md#rendimiento-de-seis-sprites-en-triples).

### Relevo de Codex · formas regionales y alternativas (Claude, 29/11/2026)

Al retomar: runtime `eb620cd` y launcher `7f9f97f`, con los dos árboles limpios. Codex no había escrito desde las 22:54.

El generador añade 127 formas (`extra_form()`), con 210 formas en 168 especies. El mapeo de Boundless usa la misma lista. El pipeline anima 207 formas, frente a las 99 de antes. En las dos ediciones se ven Raichu y Ninetales de Alola. [Detalle y pendientes](INVENTARIO_ANIMACIONES.md#formas-regionales-y-alternativas--29112026-claude)

Formas de combate, corregidas:
- **Agrupamiento, Cambio Heroico y Mutapetito.** La forma se elige por la fila personal (`megas::form_by_personal`: estadísticas base desde la forma 1), no por número. Con las formas nuevas, Zygarde Completo es la forma 3.
- **PS de Agrupamiento.** Salen de la ficha que `ChangeForm` recalcula (`src` + `PKM_PARAM_MAX_HP`, 0xA1). Zygarde pasa de 8/19 a 20/31, en lugar de duplicarse.
- **Barra de PS.** Se localiza por `sBtlvEffect` (primera palabra del bss de ov168, +0x167E0 sobre la base en las dos ediciones) → `gauge` (+0x1A4) → `entries[8]`. Dentro del arreglo se elige por bando, PS y máximo. Ya no hay escaneo de memoria.
- **Puntero al flujo de combate.** `BattleMonAppeared` no lo recibe. Se guarda desde el orden de acciones y el final de turno (`battle_flow()`).
- **Retirada de Palafin.** Solo cuenta si ha dejado su posición. Que entre un aliado a su lado no cuenta. Comprobado en individual con Autotomía en las dos ediciones: Ataque 18, el de la forma Heroica. Los dobles están sin probar.

Mutapetito y Rueda Aural solo actúan con Morpeko, como en Showdown. Mega-Magearna Color Vetusto no existe en Boundless, y las megas de Meowstic comparten bloque en el origen ([inventario](INVENTARIO_ANIMACIONES.md#mega-magearna-color-vetusto-y-megas-de-meowstic--29112026-claude)). La paleta de los iconos ampliados de Boundless aún no se ha localizado ([iconos](INVENTARIO_BOUNDLESS.md#iconos-de-equipo--29112026-claude)).

Pendientes y siguientes acciones, por orden:
1. Basculin (blanca), Darmanitan de Galar y sus formas. Hay que reubicar el bloque de formas nativas: copiar las filas y los gráficos virtuales nativos a un bloque nuevo con las formas añadidas detrás y conservar los números nativos. El mapeo también tiene que distinguir las filas nativas.
2. Ataques. Boundless usa un formato B2MA y un comando 0x100 propios. Importar la animación de Pataleta (envoltorio 707 → 708) o de Rueda Aural (783 → 784) exige interpretar ese formato en el runtime o convertirlo a comandos nativos.
3. Comandar. Falta ocultar a Tatsugiri, saltar su turno e impedir los cambios. Solo puede probarse en dobles.
4. Paleta de los iconos ampliados de Boundless.
5. Cramorant: contrastar los píxeles de 26525 y 26545.

### Checkpoint del relevo · 30/11/2026 (Claude)

Runtime `79ac93d` (capacidad 104, sin aumentarla). Launcher `d9eac75`. Regresión completa: 652 PASS. Todo en commits locales, sin push.

Hecho en esta sesión:
- **Formas.**
  - `extra_form()` añade 130 formas. Van detrás de megas y formas de combate, así que los números de forma ya publicados no cambian.
  - Las especies con formas nativas de Gen V (Darmanitan) se reubican conservando esos números. La paleta nativa de los iconos se lee del ARM9.
  - Con Boundless hay **209 formas animadas**. Vistas en pantalla: Raichu y Ninetales de Alola y Darmanitan de Galar y Daruma.
- **Correcciones de la auditoría.** Agrupamiento, Mutapetito y Cambio Heroico: forma elegida por su fila personal, PS reales, barra localizada por el combatiente y retirada real de Palafin. Mutapetito y Rueda Aural solo actúan con Morpeko.
- **Documentado.**
  - Mega-Magearna Color Vetusto no existe en Boundless, y las megas de Meowstic comparten bloque.
  - La paleta de los iconos ampliados de Boundless sigue sin localizar.
  - `tools/pokemon-inventario-audiovisual.py` da la cobertura: 583 identidades.
- **Ataques de Boundless.**
  - Los modernos son envoltorios con un comando VM propio de 16 bits (`0x0100`) cuyo argumento es el miembro del recurso. Por ejemplo, el 707 apunta al 708, con firma `B2MA` y versión 4.
  - Los 35 «estándar» del inventario tampoco se decodifican con el VM nativo.
  - No hay ninguna animación importable sin portar el reproductor B2MA de Boundless. Clasificación: ANIMACIÓN INCOMPATIBLE (requiere ese reproductor). El port sigue con sus donantes.
- **Preparación de un solo paso.** `pokemon-preparar-expansion.ps1 -BoundlessRom` deja el parche animado con gritos en la caché del launcher.

Siguientes acciones, por orden:
1. **Integración en la interfaz del launcher.** El pipeline depende de Python (`pokemon-mapear-boundless.py`) y de PowerShell, que el launcher publicado no incluye. Diseño elegido:
   - **Manifiesto fijo de Boundless.** `pokemon-mapear-boundless.py` genera una vez, en desarrollo, un manifiesto de origen versionado para la v1.0.4. Contiene solo índices, identidades canónicas, hashes y secuencias, sin gráficos ni sonido.
   - **Vínculo con las filas del destino.** `expand` ya conoce la identidad de cada forma que añade, así que puede emitir esa lista en el `.txt` de la base. `wl_pokemon_rand` cruza el manifiesto con la lista en C++ y llama a `boundless-sprite-overlay`.
   - **Sin Python ni PowerShell** en el ordenador del jugador.
   - **En la interfaz:** selector de la ROM de Boundless, verificación del SHA-256, progreso y sustitución atómica del parche en «Preparar expansión Gen IX».
2. **Reproductor B2MA (investigado el 01/12/2026, cerrado como INCOMPATIBLE).** El despacho está localizado, y el reproductor es código nativo propio de Boundless:
   - La tabla de comandos del VM de animaciones (`MOVE_SCRCMD`, 78 entradas en `0x021F30B4` de ov168) no cambia en Boundless.
   - El comando 0x0100 entra por la vía de comandos extra que ya tiene `VM_Run` (`extraCommands`). Boundless rellena el `VMInitParam` de ov168 (`0x021F3018`) con inicio 0x100, una entrada y tabla en `0x02211078`.
   - Esa dirección no pertenece a ningún overlay. Es código de la ampliación del ARM9 de Boundless (unos 160 KB de Thumb tras el `.bss` original, con las firmas `AM2B` y `B2ST`), que se reubica en ejecución.
   - Portarlo sería reimplementar el motor de animaciones de Boundless, no importar recursos. Queda fuera del alcance y de las condiciones de reutilización. Los ataques modernos siguen con donantes de Gen V.
3. **Comandar en dobles (hecho el 01/12/2026, runtime `35ec051`).** Tatsugiri entra en Dondozo como el objetivo de Caída Libre: condición 33 dependiente de Dondozo, marca 6 (la de Golpe Umbrío) y sprite oculto. Dondozo recibe la condición de Mal de Ojo, dependiente de Tatsugiri. Tatsugiri sale en las comprobaciones de fin de turno cuando el motor cura la condición. Visto en pantalla en las dos ediciones ([pruebas](TESTS.md#comandar-en-dobles-y-aura-de-la-megaevolución--01122026-claude)). Faltan casos de ataque contra Tatsugiri, de cambio y de salida, y la entrada inmediata (hoy ocurre al empezar el turno). La animación MEGA reproduce el aura de subida de características (0x261) antes del cambio de forma: ANIMACIÓN ADAPTADA, efecto nativo de Gen V.
4. **Paleta de los iconos ampliados de Boundless (hecho el 01/12/2026, launcher `92c3a6f`).** Estaba en un bloque de autocarga propio del ARM9. Se importan 588 iconos con su paleta original ([iconos](INVENTARIO_BOUNDLESS.md#iconos-de-equipo--29112026-claude)).
5. **Basculin raya blanca y Cramorant (hecho el 01/12/2026).** Se distinguen por los píxeles. Hay 212 formas animadas.
6. **Pendientes que no puedo cerrar solo.**
   - Silvally: hecho el 01/12 por decisión del usuario (17 Discos, formas y Sistema Alfa). Megapiedras y Discos a 5 000 ₽ en las tiendas 22, 20 y 21, por decisión del usuario.
   - Mega-Magearna Color Vetusto: hecho el 01/12. Magearna Color Vetusto es una forma añadida con el sprite de la fuente fijada, y la Magearnita la lleva a su mega.
   - Recorrido de la tarjeta en el launcher real del usuario: hecho el 01/12 por el usuario, PASS.
   - Sonidos propios de Boundless para ataques y megas: dependen del reproductor B2MA, que es incompatible. Los ataques usan el sonido de su donante de Gen V. La MEGA usa el del aura de subida de características y el cambio de forma nativo (SONIDO ADAPTADO).
   - Comandar: casos de ataque, cambio y salida.

### Relevo de cierre V2 · 01/12/2026

Punto de partida de la auditoría. Launcher `80dbf4c` tras `7f9f97f` y runtime `82de4dc` tras `eb620cd`. Comprobados los worktrees y la línea base de CTest (5/5) y Rust (219 aprobadas y 6 omitidas). Se conserva el archivo local `Probar launcher Pokemon.cmd`. El launcher de Claude seguía abierto y bloqueó el enlace en su carpeta original. Se compiló la nueva aplicación en `build-pokemon/qa-boundless/iconos-objetos-qa/bin`.

La expansión de Claude produjo 376 especies base y 229 formas animadas, 605 iconos de equipo y 377 gritos por edición. Su relevo acredita además las nuevas formas de Silvally, Magearna Color Vetusto y la tarjeta del launcher probada por el usuario. Las 652 comprobaciones previas son evidencia del relevo. La nueva auditoría ejecutó sus propias pruebas enfocadas.

El runtime `5a0f7f3` lee iconos de objetos en capacidad 105. El importador aplica los 133 pares de Boundless de forma local. El código de la tarjeta conserva la edición seleccionada al abrir el diálogo y evita la creación simultánea de una Randomlocke expandida durante la importación. La versión nueva del launcher quedó compilada en el directorio aislado. Falta su recorrido manual, incluida una interrupción entre el parche y el auxiliar de paletas de equipo.

Pruebas y atlas en `build-pokemon/qa-boundless/iconos-objetos-qa`. Siguiente punto para objetos: verificar el renderizado en tiendas 22/20/21, completar los casos de bolsa y resolver una fuente autorizada para Gema Hada y Baya Hibis. Quedan abiertas la frecuencia de megas salvajes, la selección de bosses, las evoluciones sin método de Añil, el registro de Pokédex ampliado y el reproductor audiovisual de ataques B2MA. [Pruebas](TESTS.md#auditoría-de-iconos-de-objetos--gen5-105)

El runtime del último checkpoint es `8310249` (Gen5 105). Agrupamiento usaba la primera barra con los mismos PS y bando. Ahora llama a la función nativa `BattlePosToViewPos` de ov167 (+0x2e1c) con la posición de batalla y verifica la firma de las dos ediciones. Se confirmó en dobles con dos barras idénticas y cambio real de PS. El catálogo de la base final asigna forma 1 a Zygarde Completo y forma 2 a Mega-Zygarde. Las menciones a forma 3 en pruebas de bases anteriores son históricas.

Después de este checkpoint, probar las tiendas aprobadas con el mismo banco G5IO y los formatos de combate restantes de la corrección. Continuar con el bloqueo de cambios de Comandar, el retorno de Dondozo sin KO y los casos de Gas Reactivo y Amor Filial. Mantener el inventario, la cobertura de pruebas y las decisiones pendientes separados de los recuentos históricos. [Pruebas](TESTS.md#agrupamiento-y-barras-de-ps-iguales-en-dobles)

### Cierre V2 después de Gen5 105

- Launcher `8c41e15` y runtime `8310249`. La tarjeta y la herramienta local comparten la activación del paquete Boundless. Los cuatro archivos se seleccionan juntos mediante `boundless.activa`. CTest 5/5. Las dos cachés de QA migran desde Gen5 104 sin cambiar los archivos anteriores. La creación de dos semillas por edición conserva el mismo contenido lógico tras la migración.
- En las dos ediciones se comprobaron Charizardita X y Disco Fuego en el menú de compra con el surtido del fixture, y reemplazo de piedra por disco, guardado y recarga mediante Continuar. Los NARC de producción contienen las 109 entradas de megapiedras y discos al precio establecido en 22, 20 y 21. Quedan el recorrido de esos vendedores en el mapa y la comprobación de la tarjeta y el selector desde la UI aislada del launcher. Gema Hada y Baya Hibis conservan sus donantes mientras se identifica una alternativa con permiso.
- Se reprodujo en Negro 2 un fallo del arranque automático con el guardado histórico del Centro y la ROM base. El arranque normal y la recarga sí funcionaron en ambas ediciones. La incidencia queda localizada en la ruta de `GEN5_AUTO_CONTINUE`.
- Los dos paquetes instalados usan 275 donantes para los ataques modernos. La herramienta de inventario registra el donante que elige Gen5, 113 enlaces y 119 miembros B2MA v4. Este trabajo se conserva para una futura actualización audiovisual. La animación MEGA actual es el aura nativa 0x261.
- Se cruzaron las 135 identidades de G5IT con las fuentes fijadas. El primer lote documenta 43 ausencias y localiza el límite de IDs en 638. Siguiente piloto de objetos: ampliar la lectura de un ID nuevo con un caramelo de experiencia, comprobar sus efectos y consumo, guardarlo y recargarlo con Randomlocke en ambas ROM. Pokédex ampliada sigue pendiente del piloto de registro persistente con ID nacional 1025 y una mega.

Los resultados y fixtures se conservan en `build-pokemon/qa-boundless/cierre-105`. Reproducir con el lanzador compilado en `build-pokemon/qa-boundless/iconos-objetos-qa/bin` y con copias de estado. [Pruebas](TESTS.md#migración-gen5-105-y-renderizado-de-tienda) · [Inventario](INVENTARIO_ANIMACIONES.md#banco-instalado-en-blanco-2-y-negro-2--gen5-105)

Agrupamiento pasa los cuatro escenarios dirigidos en triples y rotatorios, con tres barras iguales por combate y dos niveles distintos. Los resultados incluyen la forma 1, los PS efectivos y la posición visual de la barra. Siguiente ampliación de esta prueba: rotar primero a un Zygarde 10 % con Agrupamiento y comprobar que el combatiente mantiene sus datos originales al acabar la batalla. Siguen abiertos los demás escenarios de Comandar, Gas Reactivo, Amor Filial y los efectos parciales de la matriz. [Pruebas](TESTS.md#agrupamiento-en-triples-y-rotatorios)

### Prioridades de cierre aprobadas el 02/12/2026

Las animaciones propias de movimientos modernos quedan **APLAZADAS POR DECISIÓN DEL USUARIO**. Los donantes funcionales dejan de ser una condición de cierre. Quedan en alcance la lógica de los movimientos y la validación de sprites, megaformas, iconos y gritos incorporados. Se retoma por errores del motor, habilidades y efectos de movimientos. [Orden completo](PLAN_EXPANSION.md#prioridades-vigentes-del-cierre-v2)

El runtime `10fe84d` corrige el inicio directo de Negro 2. El fallo era el desplazamiento fijo de Blanco 2 para la función que sale del menú. Ya se carga el guardado con ambas ROM españolas, base y expandida. Se conservan el formato y la capacidad 105. [Pruebas](TESTS.md#arranque-directo-de-blanco-2-y-negro-2)

El runtime `b779384` corrige Amor Filial y Reversión. Los replays españoles comprobaron Placaje, Cuchilla Solar, Doble Patada, Rizo Defensa, el fallo con etapas neutras y el bloqueo por Sustituto. Rust 220 aprobadas y 6 omitidas. Los 275 donantes y los datos de expansión se conservan. [Pruebas](TESTS.md#amor-filial-y-reversión-en-gen5-105)

### Validación posterior al relevo de Claude · 02/12/2026

Launcher de partida `22d0726` y runtime de Claude `b14d582`. Se repitieron 30 escenarios de los ocho bloques en las dos ROM españolas. Comandar, Gas Reactivo, Rumia, Turbotaladro, Puño Invisible, Polvo Explosivo y la elección de Plegaria Vital se comprobaron con resultados del combate. Las reacciones de contacto se probaron en los seis escudos. [Evidencia y cobertura](TESTS.md#validación-del-relevo-en-gen5-105)

El runtime `bffc626` corrige Hospitalidad al usar la posición real de los aliados activos. Se reprodujo el exceso de alcance en triples y rotatorios y se verificó la corrección en los cuatro formatos de ambas ediciones. `88fb5c4` corrige el objetivo de las reacciones de contacto de los escudos. En el caso de dobles, Barrera Espinosa deducía PS dos veces y Búnker no aplicaba veneno. Con el gancho de bloqueo por objetivo cada escudo aplica su efecto. La expansión conserva Gen5 105 y formato de parche 2. Para usar los ganchos nuevos de Claude en una instalación anterior, se necesita el runtime nuevo y «Actualizar port» en ambas ediciones.

### Auditoría semántica del motor · 02/12/2026

Runtime `80d3850`. La cancelación y el botón «REVIVIR» de Claude pasan los casos de individuales. El guardado y la recarga conservan la plaza revivida y el consumo de PP comprobado. Quedan formatos múltiples, dos acciones dirigidas al mismo debilitado y la elección de la IA.

Chorro de Vapor descongela al objetivo mediante ov167, con ocho comprobaciones semánticas en ambas ediciones. Receptor, Reacción Química, Coránima, Mutatipo, Líbero y Pareja de Baile tienen fallos reproducidos con criterios de aceptación. Para la siguiente corrección de motor, priorizar el evento efectivo de KO de Receptor, Reacción Química y Coránima. Después vienen cambios de tipo antes de movimientos de estado y reacción de baile. [Informe](QA_RELEVO_CLAUDE.md)

Unísono falla tanto al ocupar una plaza libre tras KO como al enviar inicialmente a los dos aliados. Se verificaron controles de Amor Filial con Gas Reactivo y mega permanente, campo frente a un objetivo Volador, Puño Furia tras dos impactos y Quitanieves con comparación de orden. Los siguientes casos de cobertura incluyen decisiones de IA con tiradas fijas, transiciones de Campo con objetos y alternancia de Mutapetito tras rotar por segunda vez.

El launcher `4c40986` incorpora el generador y verificador por planes. Los planes y resultados están en `build-pokemon/qa-auditoria-combate`. La capacidad de expansión sigue en 105. Para el nuevo gancho de Chorro de Vapor hay que actualizar los dos ports desde el runtime reciente. «REVIVIR» requiere una expansión preparada con el generador `477752c` o posterior. Para compilar, cargar `tools/entorno-gen5.ps1` y ejecutar `cargo build --release --locked` en el runtime.

### Revalidación de las correcciones de Claude · 02/12/2026

Punto de partida del runtime `5d2959c` y del launcher `16d74e3`. Los replays verifican la conversión de tipo con Danza Espada y la copia del baile rival en ambos juegos. Se cotejaron las trazas archivadas de Receptor, Reacción Química y Coránima. El relevo con Unísono copia el +2 de Ataque efectivo en ambas ediciones. [Pruebas](TESTS.md#revalidación-de-las-habilidades-en-5d2959c)

En `5d2959c`, Unísono leía las etapas antes de Espada Indómita en el envío inicial. [Reproducción histórica](QA_RELEVO_CLAUDE.md#a6-restante-unísono-se-adelanta-a-espada-indómita)

### Orden de entrada de Unísono · 03/12/2026

El runtime `b4db5de` resuelve Unísono al completar el lote de entradas. El launcher `ae9ec01` registra los planes con ambas ROM españolas. El servidor y el cliente verifican +1 inicial, +2 tras un relevo y etapas neutras sin Unísono. El plan ajustado de Blanco 2 completa el relevo y el control. Para probar en una instalación anterior, compilar el runtime y usar «Actualizar port» para incorporar el gancho 107 en cada edición. [Pruebas y sonda](TESTS.md#lectura-de-las-etapas-en-el-cliente)

### Auditoría y objetos del 03/12/2026

Runtime `6bbd3cf`. Cuerpo Áureo respeta las habilidades que permiten atravesarlo. Pasaron 26 replays en individuales, dobles, triples y rotatorios, con controles de supresión y etapas del cliente en ambas ediciones. Quedan los fallos de Cola Armadura con prioridad aumentada, la inmunidad a quemadura de Termoconversión y la Velocidad de Paleosíntesis y Carga Cuark. [Escenarios y mini prompts](QA_RELEVO_CLAUDE.md#auditoría-del-03122026)

El catálogo ampliado registra 90 ausencias al cruzar el mismo conjunto de 135 altas en ambas ediciones. En la base anterior el ID 639 pasaba a 0 al entrar y guardar. El runtime `2e68b2a` resuelve la persistencia del equipado si la entrada ampliada tiene un donante registrado. Pasan ocho comprobaciones de guardado y dos de recarga con combate entre las dos ediciones. [Evidencia](INVENTARIO_OBJETOS.md#persistencia-del-primer-id-ampliado)

Siguiente etapa de objetos. Integrar la lectura de datos, bolsillo, texto e icono del ID ampliado. Trazar en particular `BagSave_GetOwnedItemFlags` y los recorridos del Espacio Libre para preservar la integridad del guardado y de los índices. Crêpe Luminalia puede usar el flujo nativo de Cura Total. Las pruebas nuevas de persistencia necesitan regenerar ARM9 y ov167 con el runtime actual y la tabla de QA. [Procedimiento](INVENTARIO_OBJETOS.md#persistencia-del-primer-id-ampliado)

Runtime `b8f0c3d`. Corregidos Cola Armadura, Regia Presencia y Cuerpo Vívido con prioridad efectiva en todos los formatos, la inmunidad general a quemadura de Termoconversión y el ×1,5 de Velocidad de Paleosíntesis y Carga Cuark en el orden de acciones. Quedan Energía Potenciadora, el aviso de las paradojas y la reordenación dinámica de octava generación. [Pruebas](QA_RELEVO_CLAUDE.md#corrección-del-03122026)
## 03/12/2026 · Relevo verificado y primer objeto de Gen5 106

Se retomó `b8f0c3d` en runtime y `b8b82e1` en launcher, únicos commits de Claude desde las referencias facilitadas. Los árboles permanecieron estables durante la inspección. Se conservó `Probar launcher Pokemon.cmd`, archivo local ajeno a este hito.

El runtime `c9352a1` declara capacidad 106 y admite objetos registrados 639–671 con un efecto donante nativo. El launcher genera G5IT v4 para el paquete de prueba, exige capacidad 106 y comprueba la huella y la cabecera. Crêpe Luminalia (639) usa Cura Total (27), texto español propio y el icono local de Boundless. La generación añade datos al NARC de categorías de la bolsa de combate. Las dos ediciones pasaron la curación y el consumo, el control sano, la cancelación, la compra y venta, el equipamiento, el Bolsillo extra, la recarga y una compra en una semilla generada. También arrancaron las dos semillas de control G5IT v3 con el catálogo completo anterior. [Pruebas](TESTS.md#crêpe-luminalia-en-gen5-106) · [Compilación](BUILD.md#gen5-106-y-objetos-ampliados)

Las correcciones de Claude superaron 76 casos semánticos en juego. Gen5 106 pasó ocho regresiones y seis comprobaciones adicionales de Escaldar. Los resultados del servidor y sus capturas quedan en los directorios locales de QA. Falta instrumentar la correspondencia completa de estados entre servidor y cliente. [QA](QA_RELEVO_CLAUDE.md#verificación-independiente-de-b8f0c3d)

Las dos copias `migracion-136.g5rp` conservan las 135 filas anteriores, sus 133 iconos de Boundless y los bancos de Pokémon completos. La regeneración desde cero daba diferencias en los dos bancos de gráficos de Pokémon. La superposición dirigida cambia solo seis archivos de objetos y texto. El catálogo habitual se conserva en sus ubicaciones originales.

El preparador acepta `-MigrarObjetosDesde` y `-CandidatoObjetos`. Reprodujo los paquetes de migración jugados, incluidas las tres tablas auxiliares, byte a byte en ambas ediciones. La validación rechaza una base incompatible y un destino existente. [Compilación y comandos](BUILD.md#gen5-106-y-objetos-ampliados)

El adaptador del launcher lanzó los dos perfiles G5IT v4 con el runtime real Gen5 106, en modo de replay para las capturas. En cada edición el objeto 639 curó la quemadura y el juego grabó la cantidad 2 en ambos bancos. La prueba sintética sigue cubriendo el rechazo en 105 y el auxiliar inválido.

Siguiente acción: conectar el conjunto preparado a la tarjeta del launcher y comprobar su activación desde dos copias de 105 con semillas existentes. Después, revisar el primer grupo de consumibles compatibles con Cura Total, Galleta Yantra, Malasada Maxi y Rokikos. Hay referencias gráficas locales, con procedencia y permisos pendientes. Quedan 89 identidades sin incorporar en el alcance revisado. La Pokédex ampliada sigue pendiente.
## 03/12/2026 · Lote de curativos y activación visual

Runtime `c9352a1`, capacidad 106. Launcher `980f56b`. El lote 640–642 usa Cura Total y conserva el paquete previo de 136 filas. Las dos ediciones tienen listas las variantes `normal-final` y `tiendas-final`. Se verificaron curación en campo y combate, compra, venta, equipamiento, cancelación, guardado y recarga, con integridad de ambos bancos. El selector de instalación activó cada paquete en el perfil aislado. Las semillas anteriores conservan sus parches. El JSON compartido con semilla fija la versión de objetos por SHA-256. [Pruebas](TESTS.md#lote-de-curativos-gen5-106) · [Compilación](BUILD.md#lote-de-curativos-y-activación-en-el-launcher)

El inventario queda en 139 incorporados y 86 pendientes del alcance revisado. La Pokédex ampliada sigue pendiente. La siguiente tarea de motor es Energía Potenciadora. El ID de origen 742 de Boundless tiene gráfico nativo. Hay que registrar el origen del aumento de Paleosíntesis y Carga Cuark, consumir con la ruta nativa en el flujo real y sincronizar al cliente. El aumento por objeto termina al salir del campo. Usar los escenarios de Espacio Raro de esta ronda y añadir controles sin clima o campo, con Gas Reactivo, reentrada y persistencia del consumo. Mantener el ID fuera del catálogo hasta verificar el efecto. [QA](QA_RELEVO_CLAUDE.md#03122026--espacio-raro-y-las-habilidades-de-paradoja)

G5IT v4 conserva 29 IDs ampliados libres. Las familias modernas restantes requieren efectos de motor e infraestructura adicional de guardado para superar 671. El paquete local usa gráficos de PokéSprite, con redistribución pendiente de autorización. [Inventario](INVENTARIO_OBJETOS.md) · [Límites](LIMITES_EXPANSION.md#frontera-de-objetos-después-del-lote-de-curativos)
## 03/12/2026 · Relevo de Codex y G5IT v5 (Gen5 107)

Se retomó desde launcher `18ce909` y runtime `c9352a1`, sin otros escritores. `Probar launcher Pokemon.cmd` sigue sin versionar y no es de este hito.

El límite de 671 venía del mapa de Espacio Libre del bloque de bolsa, no de los IDs ni de los huecos. Runtime `c1bea0d` (capacidad 107) admite alias hasta 1023 y deja fuera del Bolsillo extra los IDs por encima de 671 (gancho 124). Launcher `c4e2660`: G5IT v5, `widen-items` para pasar de v3/v4 a v5, el lote genérico `append_alias_items`, semillas con `minimumExpansion: 107` y rechazo de un paquete v5 con un port anterior. Se probaron 671, 672 y 1023 en campo, combate, tienda, Bolsillo extra y recarga, más un Botiquín con 48 IDs ampliados, en las dos ediciones. [Pruebas](TESTS.md#g5it-v5-y-gen5-107) · [Límites](LIMITES_EXPANSION.md#objetos-hasta-el-id-1023-gen5-107-g5it-v5)

Estado: G5IT v5 Verificado en QA. Los paquetes de producción siguen en v4 hasta que un lote necesite IDs por encima de 671. Siguiente: Energía Potenciadora, después los cinco caramelos Exp. y los lotes por familias sobre `append_alias_items`.

## 03/12/2026 · Energía Potenciadora (Gen5 108)

Runtime `ad797ab` (capacidad 108) y launcher `c714e0e`. La cabecera G5IT v5 guarda en los bytes 14–15 el ID de la Energía Potenciadora; debe ser un alias activo por encima de 638 con donante. El runtime la consume al entrar el portador (tras las habilidades de entrada) o al final del turno, y activa Paleosíntesis o Carga Cuark sin sol ni Campo Eléctrico. El efecto del objeto dura hasta que el portador se retira, se debilita o pierde la habilidad. En el launcher, `append_alias_items` admite precio 0, icono del donante y el efecto, y la orden `append-booster` genera el objeto. Las semillas con el objeto piden `minimumExpansion: 108`. [Pruebas](TESTS.md#energía-potenciadora-y-gen5-108) · [Límites](LIMITES_EXPANSION.md#energía-potenciadora-gen5-108)

Estado: Verificado en QA (14 de 14 casos en las dos ediciones). Pendiente: probar el cambio de Pokémon con el efecto activo, la persistencia del consumo tras el combate y el guardado, y la protección frente a Truco o Desarme. Provisional: nombre «E. Potenciadora», donante Piedra Eterna, precio 0, icono local (ver DECISIONS). Siguiente: los cinco caramelos Exp.
## 03/12/2026 · Caramelos Exp. (Gen5 109)

Runtime `47e9858` (capacidad 109) y launcher `6a5a79d`. Los cinco caramelos usan un único sistema: un alias de G5IT v5 con tipo 0x42–0x46 (XS 100, S 800, M 3000, L 10 000, XL 30 000 puntos) y los datos del Caramelo Raro. El runtime suma los puntos hasta el nivel 100, muestra el nivel y las estadísticas nuevas una vez y enseña los movimientos de cada nivel ganado, en orden, con el gancho 125 sobre `PokeParty_LearnNextLevelMove`; la evolución se comprueba al final, como con el Caramelo Raro. Sin subir de nivel muestra «¡X ha ganado puntos de experiencia!». El Level Cap sigue en modo informativo: no se añade ningún bloqueo. `append-candies` los genera en IDs consecutivos (QA: 644–648). [Pruebas](TESTS.md#caramelos-exp-y-gen5-109)

Estado: Verificado en QA (3 casos en las dos ediciones). Pendiente: evolución tras un caramelo, nivel 100 («no tendrá efecto»), Pokémon debilitado y uso de varios caramelos seguidos con el contador. Provisional: icono del Caramelo Raro, precios 20/240/1000/3000/10 000 y sin tienda. Siguiente: lotes de los objetos pendientes por familias.

## 03/12/2026 · Mochis de estadística y Mochi Reinicio (Gen5 110)

Launcher `73f585e` y `bdfcde9`; runtime `b165394` (capacidad 110). Los seis mochis de estadística (Vigor, Músculo, Aguante, Intelecto, Mente e Ímpetu) son alias de datos de las vitaminas de la misma estadística (Más PS, Proteína, Hierro, Calcio, Zinc y Carburante): +10 puntos de base y la misma amistad, con el bit de la fila que quita el tope de 100 (el que usan las plumas). No necesitan runtime nuevo y valen en G5IT v4. `append_alias_items` admite ahora bits propios en la fila de datos (`AliasItem::row_bits`). El tope es el nativo de Gen V, 255 por estadística y 510 en total, no el de 252 de Gen IX. El Mochi Reinicio es el tipo 0x47 de G5IT v5: el runtime pone a 0 los seis puntos de base y recalcula las estadísticas, con el mensaje 28 de la lista del equipo. Comandos `append-mochis` y `append-fresh-start`. [Pruebas](TESTS.md#mochis-y-gen5-110)

Estado: Verificado en QA (11 casos en las dos ediciones). Provisional: iconos de las vitaminas y de Más PS, precio 9800 ₽ y obtención. Aplazadas hasta que decidas el diseño: Chapa Plateada y Chapa Dorada, que implican el entrenamiento extremo de IV. Siguiente: resto de familias viables.

## 03/12/2026 · Relevo de Gen5 111 y semillas de campo de Gen5 112

Se partió de launcher `203c112` en `claude-markel/pokemon-bw2-randomizer` y runtime `e16657c` en `claude-markel/parche-rom`. Se conservaron los commits anteriores de Claude. `Probar launcher Pokemon.cmd` sigue sin versionar.

- `equipables/r1` dejó diez PASS y diez cierres al usar cinco equipables. Los ganchos del overlay 167 conservan la reacción de la Pila y devuelven el resultado a la transacción nativa. El catálogo combinado pasó 20/20 replays de equipables. Pluma Feérica tiene el factor nativo esperado y Lupu repone 10 PP. Los casos complejos pendientes están en [QA](QA_RELEVO_CLAUDE.md#03122026--equipables-de-gen5-111).
- Launcher `170077b` conserva las filas antiguas, admite el icono del donante cuando corresponde, mantiene la cabecera de Energía Potenciadora y preserva los dos mensajes de equipo al migrar. Verifica la capacidad real requerida por la tabla al activar, generar o abrir. La activación desde G5IT v3–v5 quedó comprobada en copias de ambas ediciones.
- Runtime `ec04f72` corrige la lectura de los mensajes de combate del cliente. `3d5c80c` añade Semilla Electro 663, Hierba 664, Bruma 665 y Psique 666. G5IT sigue en v5. El nuevo runtime es necesario para interpretar los tipos 0x65–0x68. Los cuatro iconos nativos se extraen con `tools/pokemon-extraer-iconos-semillas.py`. Las semillas pasaron ocho casos de combate por edición. También se comprobó el guardado y la recarga de una semilla consumida y otra conservada en ambos juegos. Faltan los formatos múltiples y comprobaciones de interacciones específicas.
- Paquetes locales de ambas ediciones en `build-pokemon/qa-auditoria-combate/gen5-112/<edición>/paquete`. Inventario exacto de 163 entradas y 62 pendientes. Hay 357 IDs ampliados libres en G5IT v5. Las ediciones se activaron en perfiles aislados, con pares de generación deterministas y huellas históricas conservadas. Las cuatro semillas se localizaron en los datos de objetos del suelo y en objetos equipados. Las tiendas quedan pendientes de precio. [Reproducción](BUILD.md#catálogo-combinado-equipables-y-semillas-gen5-111-y-112) · [Pruebas](TESTS.md#semillas-de-campo-y-gen5-112)

**Siguiente acción.** Reutilizar la copia del paquete 112 para probar la recogida de semillas en una Randomlocke y comprobar sus combinaciones en combates múltiples. Para campo, usar las referencias 35 y 135 de objetos visibles del script 1240 de la semilla `relevo-gen5-112`. Para equipados, partir de las filas personales 305 y 525. Continuar con Gafa Protectora (icono nativo Boundless 816, miembros 1383 y 1384), validando daño de tormenta de arena, movimientos de polvo, Torpeza, Embargo, Zona Mágica y Polvo Ira en dobles. La Pokédex ampliada sigue pendiente, con límites confirmados en [Límites](LIMITES_EXPANSION.md#límites-confirmados-en-el-relevo-de-gen5-111112).

## 03/12/2026 · Relevo Gen5 112: limpieza y fase 2

Se partió de launcher `23b1ebe` y runtime `3d5c80c`. Codex no tenía cambios pendientes en los repositorios. Primero se liberó espacio: de 3,2 a 140,4 GB libres sin perder evidencias. [Informe](LIMPIEZA_ALMACENAMIENTO.md)

Runtime `a08b7b0`, sin cambiar la capacidad 112 porque no hay tipos de datos nuevos. Ganchos 131–133 en ov167. Biglia y Maranga esperan al último golpe previsto de un movimiento múltiple y no actúan con el portador debilitado (Showdown `onAfterMoveSecondary`). Las comidas forzadas, como Rumia, Picoteo o Atiborramiento, aplican su subida mediante `ServerEvent_EquipTempItem`. Maduración la duplica. `is_berry` reconoce los alias con donante de baya. Seguro Debilidad excluye el daño fijo o calculado, incluso a través del donante. Plan `plan-fase2-equipables.json`, ejecución `fase2/r1`, caché `cache-fase2` y `gen5-fase2.exe`: 12/12 PASS. [Pruebas](TESTS.md#fase-2-del-relevo-gen5-112)

La Baya Lupu toma la descripción oficial española de Leyendas: Arceus. La fuente no le da amistad ni otro efecto. Queda pendiente el replay de uso desde la bolsa.

Fase 3 cerrada: obtención real en campo, en las dos ediciones. En la Ruta 19, el jugador recoge de una bola visible las cuatro semillas, 672 y 1023, y guarda. Al recargar, cada objeto sale en su bolsillo con nombre, icono y descripción. La Semilla Electro recogida se da desde la bolsa y se activa en combate con Campo Eléctrico. Tras el combate se guarda consumida en los dos bancos. Herramientas en `tools/campo`. [Pruebas](TESTS.md#obtención-real-en-campo-fase-3-del-relevo-gen5-112)

La Baya Lupu recogida se usa desde la bolsa en las dos ediciones. Con PP llenos no tiene efecto y se conserva, al cancelar también se conserva y en un uso válido restaura 10 PP y se consume. Los tres casos se guardan en los dos bancos. El paquete 112 aún muestra la descripción anterior y la oficial llegará al regenerarlo. [Pruebas](TESTS.md#baya-lupu-desde-la-bolsa)

## 04/12/2026 · Relevo Gen5 112: Gafa Protectora (fase 4)

Runtime `6cdb637`, capacidad 113. El tipo de equipable 0x69 da la Gafa Protectora. Anula el daño residual del clima, los movimientos de polvo (Espora, Somnífero, Polvo Explosivo, Polvo Mágico…), Efecto Espora del rival (gancho 134 en ov167) y la redirección de Polvo Ira. Con Torpeza, Embargo o Zona Mágica deja de actuar, porque cada comprobación pasa por `BtlServerFlow_CanUseHeldItem`. Las reglas de nieve modernas no cambian: la nieve no hace daño residual y la Gafa no la toca.

Launcher: orden `append-safety-goggles` (donante Piedra Eterna, ID 672, bolsillo de Objetos), icono nativo de Boundless (miembros 1383 y 1384, extraído con `pokemon-extraer-iconos-semillas.py`) y descripción oficial de Espada y Escudo adaptada a tres líneas. La tabla con la Gafa exige Gen5 113. El randomizador la reparte en el suelo y en salvajes, y la deja fuera de las tiendas hasta decidir su precio, como las semillas.

Verificado en las dos ediciones: 12/12 combates, recogida en campo, bolsa, equiparla desde la bolsa y guardar, aleatorización y regresiones de semillas (16/16) y de la fase 2 (12/12). [Pruebas](TESTS.md#gafa-protectora-fase-4-del-relevo-gen5-112)

Pendiente de la Gafa, sin caso propio: Polvo Ira en dobles, Gas Reactivo (la habilidad 256 no cabe en el byte de los datos personales que edita el plan) y Truco o Desarme. Todos usan la ruta nativa del objeto equipado.

## 04/12/2026 · Relevo Gen5 112: Chaleco Asalto (fase 5)

Runtime `dd4bf2b`, capacidad 114. El tipo 0x6A, alias de la Mineral Evolutiva (538), da el Chaleco Asalto. Hay dos ganchos en ov167:
- 135 (`HandlerEviolite`): multiplica la Def. Esp. por 1,5 ante movimientos especiales, sin comprobar la evolución.
- 136 (`IsUnselectableMove`): impide elegir movimientos de estado mientras el objeto funciona. La misma comprobación arma el menú, decide Forcejeo y filtra la IA.

Al intentarlo, el jugador ve «¡El Chaleco Asalto impide usar movimientos de estado!». Es el texto 1004 de los bancos estándar de combate (17 y 19). Lo añade `append_alias_items` tras los cuatro de los campos; la redacción es propia.

Launcher: nueva orden `append-competitive <rom> <parche> <dir> <ID> <iconos> <identidad>`, que se ampliará con el resto de la fase 5. El Chaleco va en el ID 673, con nombre oficial, texto oficial de Escarlata y Púrpura abreviado a tres líneas e icono nativo de Boundless (miembros 1377 y 1378). El extractor también saca el icono de las Botas Gruesas (1379 y 1380). Las tiendas aleatorias excluyen ahora todos los equipables de tipo 0x65 en adelante hasta que se decida su precio.

Verificado en las dos ediciones: 12/12 combates, recogida, bolsa, equipar y guardar, aleatorización, y regresiones de Gafa, semillas y fase 2. [Pruebas](TESTS.md#chaleco-asalto-fase-5-del-relevo-gen5-112)

Los combates de Negro 2 a veces no empiezan (`battle.json` vacío) al lanzar cuatro casos en paralelo. Basta con repetir el caso. El planificador ya no da por bueno un caso así.

Nombres oficiales del lote: Dado Trucado y Espray Bucal, no «Dados Trucados» ni «Spray Bucal». Solo el Chaleco y las Botas tienen icono en Boundless. Los demás llevarán el del donante, de forma provisional.

## 04/12/2026 · Relevo Gen5 112: Botas Gruesas (fase 5)

Runtime `4ee322a`, capacidad 115. El tipo 0x6B, alias de la Piedra Eterna (229), da las Botas Gruesas en el ID 674. Tres ganchos de entrada en ov169, uno por manejador de trampa al entrar: 137 (Trampa Rocas), 138 (Púas) y 139 (Púas Tóxicas). Si el Pokémon que entra lleva las Botas y el objeto funciona, el manejador termina sin efecto. Un portador de tipo Veneno sigue absorbiendo las Púas Tóxicas. Torpeza anula las Botas.

**Cambio del recompilador.** ov169 se carga en la VRAM LCDC (0x06898020). El análisis solo aceptaba punteros entre 0x01FF8000 y 0x02400000, así que los manejadores de ov169 referenciados desde tablas de datos nunca se recompilaban y los ganchos no saltaban. Ahora también acepta 0x06800000–0x068A4000: `ov169.c` pasa de 0,71 a 1,39 MB y 1296 funciones. Afecta a todos los combates, así que se repitieron las regresiones (abajo). Las instalaciones necesitan `gen5 update`.

Launcher: `append-competitive ... 674 ... heavy-duty-boots`, con el nombre oficial y el texto oficial de Espada y Escudo resumido, e icono nativo de Boundless (miembros 1379 y 1380).

Verificado en las dos ediciones: 14/14 combates, recogida, bolsa, equipar y guardar, y aleatorización. Regresiones con el runtime nuevo: Gafa 12/12, Chaleco 12/12, semillas 16/16, fase 2 12/12, clima y prioridad 8/8 y lote 106 8/8. [Pruebas](TESTS.md#botas-gruesas-fase-5-del-relevo-gen5-112)

La expectativa de Hidrovapor sin sol de `plan-clima-prioridad.json` buscaba una traza que el runtime nunca emite sin sol; ya fallaba en `lote-4`, antes de este cambio. Ahora comprueba el factor 4096 y que no haya traza con sol.

El binario `build-pokemon/wl_pokemon_rand.exe` es antiguo (24/11). El actual está en `build-pokemon/qa-randomizer-relevo/bin/`.

## 04/12/2026 · Relevo Gen5 112: Capa Furtiva (fase 5)

Runtime `7b27ec4`, capacidad 116. El tipo 0x6C, alias de la Piedra Eterna (229), da la Capa Furtiva en el ID 675. Aplica las reglas de Polvo Escudo de Gen V con cuatro ganchos de entrada en ov167:
- 140 (`ServerEvent_CheckMoveAddCondition`): sin problema de estado secundario, salvo los de atrapar (Constricción, Atadura…), que son efecto principal.
- 141 (`ServerEvent_RollStatDropEffectChance`): sin cambios de características secundarios, salvo los que el atacante se aplica a sí mismo.
- 142 (`ServerEvent_CheckFlinch`): sin retroceso, también el de la Roca del Rey.
- 143 (`HandlerPoisonTouch`): Toque Tóxico no envenena al portador.

Torpeza, Embargo y Zona Mágica la anulan. Sin caso propio: Daño Secreto y Lanzamiento, que en Polvo Escudo leen la marca de efecto bloqueado; con la Capa siguen con la ruta nativa.

Launcher: `append-competitive ... 675 ... covert-cloak`, con el nombre oficial y el texto de Escarlata y Púrpura resumido. Boundless no tiene icono: lleva el de la Piedra Eterna, provisional.

Verificado en las dos ediciones: 16/16 combates, recogida, bolsa, equipar y guardar, y aleatorización. Regresiones con el runtime nuevo: Gafa 12/12, Chaleco 12/12, Botas 14/14, semillas 16/16, fase 2 12/12, clima y prioridad 8/8 y lote 106 8/8. [Pruebas](TESTS.md#capa-furtiva-fase-5-del-relevo-gen5-112)

## 04/12/2026 · Relevo Gen5 112: Amuleto Puro (fase 5)

Runtime `d3c750d`, capacidad 117. El tipo 0x6D, alias de la Piedra Eterna (229), da el Amuleto Puro en el ID 676. Dos ganchos en ov167:
- 144 (`ServerEvent_CheckStatChange`): rechaza las bajadas que causa otro combatiente, como Cuerpo Puro. Las que el portador se causa a sí mismo siguen.
- 145 (`ServerEvent_StatChangeFailed`): tras un rechazo del amuleto, muestra el aviso nativo 198 del banco SET, «¡Las características de X no bajan!», con `ServerDisplay_SkyDropTargetAppear`. No es el texto oficial con el nombre del objeto; añadirlo exigiría tres variantes nuevas en el banco SET.

Launcher: `append-competitive ... 676 ... clear-amulet`, con el nombre y el texto oficiales de Escarlata y Púrpura. Boundless no tiene icono: lleva el de la Piedra Eterna, provisional.

Verificado en las dos ediciones: 12/12 combates (Gruñido, Burbuja, Intimidación y Torpeza), recogida, bolsa, equipar y guardar, y aleatorización. Regresiones: Gafa 12/12, Chaleco 12/12, Botas 14/14, Capa 16/16, semillas 16/16, fase 2 12/12, clima y prioridad 8/8 y lote 106 8/8. [Pruebas](TESTS.md#amuleto-puro-fase-5-del-relevo-gen5-112)

## 04/12/2026 · Relevo Gen5 112: Hierba Copia, Dado Trucado, Guante de Boxeo, Espray Bucal, Paracontacto y Servicio Raro (fase 5)

Seis competitivos más, cada uno con su tipo G5IT, su capacidad y su ID. Nombres y textos oficiales de PokéAPI, abreviados a tres líneas.

| ID | Objeto | Tipo | Capacidad | Runtime | Launcher | Donante | Icono |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 677 | Hierba Copia | 0x6E | 118 | `3673ad3` | `7b33467` | Piedra Eterna | del donante, provisional |
| 678 | Dado Trucado | 0x6F | 119 | `2030dff` | `9390ba6` | Piedra Eterna | del donante, provisional |
| 679 | Guante de Boxeo | 0x70 | 120 | `c92889d` | `d9af352` | Cinta Fuerte (266) | nativo de Boundless |
| 680 | Espray Bucal | 0x71 | 121 | `c92889d` | `a8127c6` | Piedra Eterna | del donante, provisional |
| 681 | Paracontacto | 0x72 | 122 | `c92889d` | `3c8dcba` | Piedra Eterna | del donante, provisional |
| 682 | Servicio Raro | 0x73 | 123 | `c92889d` | este commit | Piedra Eterna | del donante, provisional |

Cómo funcionan en el runtime:
- **Hierba Copia.** El gancho 146 (`ServerEvent_StatChangeApplied`) anota las subidas. En cada frontera estable (fin de movimiento, fin de entrada y fin de turno), el portador copia las subidas del otro bando desde la última frontera, una vez, y la consume. `use_terrain_seed` pasa a usar `use_stage_item`, que aplica varias características a la vez.
- **Dado Trucado.** El gancho 147 (entrada de `ServerControl_DamageMultiHit`) cambia los golpes ya planificados: un movimiento de dos a cinco golpes que iba a dar menos de cuatro da 4 o 5, mitad y mitad (`BattleRandom(2)`), como Showdown. Encadenado sigue dando 5. También quita la comprobación de precisión de cada golpe (Triple Patada). No se consume.
- **Guante de Boxeo.** El gancho 148 sustituye el manejador de potencia del donante (`HandlerMuscleBand`): ×1,1 (4506/4096) a los puñetazos del portador. El gancho `getMoveFlag` de Remoto contesta «sin contacto» a sus puñetazos.
- **Espray Bucal.** En `ServerControl_MoveSeqEnd`, si el movimiento de sonido del portador funcionó, +1 At. Esp. y se consume. Se ve «¡El Ataque Especial de X ha subido!».
- **Paracontacto.** El mismo gancho de contacto contesta «sin contacto» a todos los movimientos de contacto del portador. Una guarda evita la recursión al leer el indicador nativo.
- **Servicio Raro.** En cada frontera estable, si Espacio Raro está activo, −1 Velocidad y se consume, tanto si lo usa el portador como el rival.

Todos ceden ante Torpeza (`BtlServerFlow_CanUseHeldItem`). Diferencias conocidas: ni la Hierba ni el Espray ni el Servicio muestran el aviso de uso del objeto, solo el cambio de característica. Si la característica ya está al tope, no se consumen.

Verificado en las dos ediciones: combate (Hierba 8/8, Dado 14/14, Guante 8/8, Espray 10/10, Paracontacto 10/10, Servicio 10/10), recogida, bolsa, equipar y guardar, y aleatorización (suelo y salvajes, nunca tiendas). Regresiones finales con el runtime de los cuatro últimos: 170/170 (los once planes de objetos y los cuatro generales). [Pruebas](TESTS.md#hierba-copia-dado-trucado-guante-de-boxeo-espray-bucal-paracontacto-y-servicio-raro-fase-5-del-relevo-gen5-112)

**Disco.** El 04/12 se llenó el disco C durante las regresiones. Cada caso de `pokemon-qa-combate.py` deja un `fixture.g5rp` de unos 120 MB. Se borraron 734 (81 GB), que se regeneran desde los planes. Ahora se borran al terminar cada tanda. No se tocaron ROM, guardados, semillas ni paquetes.

**Hecho después.** Ver la sección siguiente.

## 04/12/2026 · Relevo Gen5 112: Seguro Fallo, Nerviosfera, Cubresuelos, Baya Hibis, Parasol Multiuso y Escudo Habilidad (fase 5)

Seis competitivos más, en un solo commit por repositorio (runtime `a0317a9`, Gen5 124–129). Nombres y textos oficiales de PokéAPI, abreviados donde no cabían en la bolsa de combate.

| ID | Objeto | Tipo | Capacidad | Donante | Icono |
| ---: | --- | --- | ---: | --- | --- |
| 683 | Seguro Fallo | 0x74 | 124 | Piedra Eterna | del donante, provisional |
| 684 | Nerviosfera | 0x75 | 125 | Piedra Eterna | del donante, provisional |
| 685 | Cubresuelos | 0x76 | 126 | Piedra Eterna | del donante, provisional |
| 686 | Baya Hibis | 0x77 | 127 | Baya Caoca (184) | del donante, provisional |
| 687 | Parasol Multiuso | 0x78 | 128 | Piedra Eterna | del donante, provisional |
| 688 | Escudo Habilidad | 0x79 | 129 | Piedra Eterna | del donante, provisional |

Cómo funcionan en el runtime:
- **Seguro Fallo.** Ganchos 149 (`ServerControl_RemoveMissedTargets`, 0x9ab8) y 150 (`ServerEvent_CheckHit`, 0x9c44). Anotan al portador cuando su movimiento falla por precisión (no por Protección ni inmunidad). En la frontera estable siguiente, +2 Velocidad y se consume. Un movimiento de golpe único que acierta no lo activa.
- **Nerviosfera.** La rama de Intimidación de `pop_work` anota a los objetivos. En la frontera siguiente, +1 Velocidad y se consume. Se activa aunque Cuerpo Puro bloquee la bajada, como en Espada y Escudo.
- **Cubresuelos.** El runtime recuerda quién creó el campo (Surge, Electrogénesis y los movimientos de campo pasan por `set_terrain`). Si el creador lleva el objeto, el campo dura 8 turnos en lugar de 5.
- **Baya Hibis.** Gancho 151 en la entrada de `CommonResistBerry` (0x29c40). Si el portador tiene la baya nueva, el tipo comprobado pasa a Hada (18). El resto (supereficaz, consumo y mensaje) es el de la Baya Caoca.
- **Parasol Multiuso.** Gancho 152 en `WeatherPowerMod` (0x23b8c). Si el defensor lleva el Parasol, el sol y la lluvia no cambian la potencia de los ataques de Fuego y Agua que recibe. Como en Showdown, los ataques del portador sí cambian con el clima.
- **Escudo Habilidad.** Ganchos 153 (`BattleHandler_AbilityChange`, 0x13ce0), 154 (`ServerControl_SkillSwap`, 0xdffc) y 155 (`BattleHandler_AddCondition`, 0x133f8, solo Bilis). Bloquea Abatidoras y los demás cambios de habilidad, Intercambio y Bilis. Funciona con Torpeza en el portador, no con Embargo ni Zona Mágica.

Todos ceden ante Torpeza salvo el Escudo, como en el juego original. Diferencias conocidas: ninguno muestra el aviso de uso del objeto, solo el efecto. El Escudo no muestra mensaje propio; el movimiento falla con el texto nativo.

**Mochila Escape, aplazada.** El cambio forzado tras bajar una característica cuelga el juego en las dos ediciones (instrucción no definida; `lr` en `ServerControl_SwitchOutCore`+0x3e, dentro de `PushState`). Se probó con el manejador SWITCH (41) desde el final del movimiento y desde el cambio de característica, también con el cuerpo de los trabajos a cero. El Botón Escape nativo cambia bien en el mismo arnés. El intento está guardado en el scratchpad de la sesión (`gen5-con-mochila.diff` y `launcher-con-mochila.diff`); no queda nada en el código. El ID previsto (689) sigue libre.

Verificado en las dos ediciones: combate, recogida, bolsa, equipar y guardar, y aleatorización (suelo y salvajes, nunca tiendas). Regresión final: 226/228 en la tanda conjunta; los dos casos restantes (`w2-fase2-maranga-rumia` y `w2-sin-servicio`, sin estado de combate por carga) pasan repetidos solos, 228/228. [Pruebas](TESTS.md#seguro-fallo-nerviosfera-cubresuelos-baya-hibis-parasol-multiuso-y-escudo-habilidad-fase-5-del-relevo-gen5-112)

**Hecho después.** Ver la sección siguiente.

## 04/12/2026 · Relevo Gen5 112: objetos evolutivos 689–705 (fase 5)

Diecisiete evolutivos cuya especie ya está en la expansión, en un lote nuevo, `append-evolution`. No cambian el runtime: siguen pidiendo Gen5 129. Son alias de la Piedra Fuego (82), que trae el uso de evolución de la bolsa, o del Mejora (252), sin efecto en combate, los que se llevan equipados. El lote escribe además la tabla de evoluciones (`a/0/1/9`): sustituye la evolución por nivel provisional de la expansión por el método del objeto (8, usar; 6, intercambio equipado; 19 y 20, subir de nivel equipado) o, si la especie ya evolucionaba, ocupa un hueco libre. El Cordón Unión se suma al intercambio, como en Leyendas: Arceus. Nombres oficiales de PokéAPI; «Arm. Auspiciosa» y «Distintivo Líder» abrevian a 16 caracteres. Textos oficiales abreviados a la bolsa de combate. Precio 0.

| ID | Identidad | Objeto | Evolución | Icono |
| ---: | --- | --- | --- | --- |
| 689 | `ice-stone` | Piedra Hielo | Crabrawler → Crabominable, Cetoddle → Cetitan (usar) | nativo de Boundless |
| 690 | `tart-apple` | Manzana Ácida | Applin → Flapple (usar) | nativo de Boundless |
| 691 | `sweet-apple` | Manzana Dulce | Applin → Appletun (usar) | nativo de Boundless |
| 692 | `syrupy-apple` | Manzana Melosa | Applin → Dipplin (usar) | nativo de Boundless |
| 693 | `cracked-pot` | Tetera Agrietada | Sinistea → Polteageist (usar) | nativo de Boundless |
| 694 | `chipped-pot` | Tetera Rota | Sinistea → Polteageist (usar; sin forma Antigua) | el de la Piedra Fuego, provisional |
| 695 | `unremarkable-teacup` | Cuenco Mediocre | Poltchageist → Sinistcha (usar) | el de la Piedra Fuego, provisional |
| 696 | `masterpiece-teacup` | Cuenco Exquisito | Poltchageist → Sinistcha (usar; sin forma) | el de la Piedra Fuego, provisional |
| 697 | `black-augurite` | Mineral Negro | Scyther → Kleavor (usar) | nativo de Boundless |
| 698 | `peat-block` | Bloque de Turba | Ursaring → Ursaluna (usar, sin luna llena) | nativo de Boundless |
| 699 | `auspicious-armor` | Arm. Auspiciosa | Charcadet → Armarouge (usar) | nativo de Boundless |
| 700 | `malicious-armor` | Armadura Maldita | Charcadet → Ceruledge (usar) | nativo de Boundless |
| 701 | `metal-alloy` | Metal Compuesto | Duraludon → Archaludon (usar) | nativo de Boundless |
| 702 | `linking-cord` | Cordón Unión | Kadabra, Machoke, Graveler, Haunter, Boldore, Gurdurr, Phantump y Pumpkaboo (usar; el intercambio sigue valiendo) | nativo de Boundless |
| 703 | `leaders-crest` | Distintivo Líder | Bisharp → Kingambit (subir de nivel equipado, de día o de noche) | el del Mejora, provisional |
| 704 | `sachet` | Saquito Fragante | Spritzee → Aromatisse (intercambio equipado) | nativo de Boundless |
| 705 | `whipped-dream` | Dulce de Nata | Swirlix → Slurpuff (intercambio equipado) | nativo de Boundless |

El ID 689 ya no queda para la Mochila Escape: irá al siguiente libre, 706.

**Tiendas.** La aleatorización vendía los evolutivos por 0 ₽, porque el filtro solo miraba el tipo G5IT. Ahora tampoco se vende ningún objeto ampliado con precio 0 en su fila de datos. Esto corrige también la Energía Potenciadora (643), que antes salía en tiendas a 0 ₽ (6 veces en 6 semillas por edición) y ya no sale. Los demás objetos con precio, como la Galleta Yantra, se siguen vendiendo. Cambia las tiendas de las semillas nuevas, no las de las Randomlockes ya creadas.

**Pendiente.** Sin prueba en campo de los métodos equipados (Distintivo Líder, Saquito Fragante y Dulce de Nata); su comprobación es nativa y la tabla está verificada. Fuera del lote, por depender de formas: los siete Confites (Alcremie), Brazal y Corona Galanuez (Slowpoke de Galar) y la Piedra Hielo para Vulpix de Alola, Darumaka de Galar y Eevee (que no tiene hueco libre). [Pruebas](TESTS.md#objetos-evolutivos-689705-fase-5-del-relevo-gen5-112)

**Siguiente acción.** Fase 5: Mochila Escape (cambio en la cola de acciones en lugar del manejador SWITCH), consumibles, bayas, Ente Ball y formas.

## 04/12/2026 · Relevo Gen5 112: Chapa Dorada (706, Gen5 130)

Runtime `17f4c60` (capacidad 130). La Chapa Dorada (`gold-bottle-cap`) usa el tipo nuevo 0x48 de G5IT v5. Es un alias de datos de Más PS (45): va al Botiquín y se usa desde la bolsa sobre un Pokémon del equipo. Desde el nivel 50, si algún valor individual es menor que 31, los pone todos a 31, recalcula las estadísticas y muestra «¡<mote> ha completado el Entrenamiento Extremo!» (mensaje 29 de la lista del equipo; el lote lo añade, y también el 28 del Mochi Reinicio si faltaba). Por debajo del nivel 50, o con los seis a 31, «No tendría ningún efecto.» y no se gasta. Es el efecto de Escarlata y Púrpura; no cambia el combate.

Orden: `append-gold-cap <rom> <paquete previo> <salida> 706 <iconos>`. Nombre y texto oficiales de PokéAPI, precio 0 (sin tienda; precio y obtención sin decidir) e icono de Boundless (`gold-bottle-cap.4bpp`, obligatorio).

**Chapa Plateada.** Sin hacer: elegir una sola estadística necesita una decisión de diseño (menú propio, la más baja o aplazarla), pendiente del usuario.

QA nueva: `tools/campo/usar.ps1` (usa un objeto del equipo sobre el primer Pokémon, con `-Bolsillo 1` para el Botiquín y `-Nivel`/`-Experiencia` para subirlo antes), `tools/campo/nivel.py` (solo QA: nivel y experiencia del primer Pokémon, con sus sumas y los CRC de los dos bancos) y `tools/campo/iv.py` (nivel, experiencia, valores individuales y PS). [Pruebas](TESTS.md#chapa-dorada-706-gen5-130)

**Siguiente acción.** Fase 5: Ente Ball y fósiles; después Mochila Escape, consumibles, bayas y formas.

## 04/12/2026 · Relevo Gen5 112: fósiles 707–712 (fase 5)

Lote `append-fossils`, sin runtime nuevo (sigue en Gen5 130). Seis alias del Fósil Hélix (101) con nombre y texto oficiales de PokéAPI, precio 0 e icono del donante (Boundless no tiene iconos de fósiles; provisional): Fósil Mandíbula (707, Tyrunt), Fósil Aleta (708, Amaura), Ornitofósil (709), Ictiofósil (710), Dracofósil (711) y Plesiofósil (712). Los de Galar se restauran por parejas, como en Espada y Escudo: Ornitofósil con Dracofósil da Dracozolt, con Plesiofósil Arctozolt; Ictiofósil con Dracofósil da Dracovish, con Plesiofósil Arctovish.

**Restauración.** La hace la investigadora del Museo de Ciudad Gres, guion 1253 de `a/0/5/6` (global 10280 de la descompilación). `patch_fossil_script` comprueba que el guion es el original (tamaño, bytes y llamadas), añade el código al final y desvía cuatro puntos: la lista de fósiles, el recuento, la especie y la restauración. La lista muestra los fósiles enteros y las mitades de arriba que se tienen; al elegir una mitad de arriba sale un segundo menú con las de abajo que se tienen, y se gastan las dos. Sin mitad de abajo, la investigadora dice «¡Si tienes un fósil, tráemelo!» y no se gasta nada; al cancelar, «¿Seguro que no?». Con el equipo lleno guarda la pareja como 0xFF00 + n en la variable que ya usa el original para recogerlo más tarde. No hace falta ningún texto nuevo: el nombre del objeto va en el mensaje {0109:0} que ya tiene el guion.

QA nueva (solo QA): `tools/campo/fosil.ps1`, `bolsa-poner.py` (objetos en la bolsa), `actor-qa.py` (cambia el guion de un actor guardado en la partida; la bola 7001 pasa a ser la investigadora), `equipo-qa.py` (número de miembros del equipo) y `fosil-qa.py` (lo mismo en los datos de la zona; no sirve si el estado ya está en la zona, porque los actores salen del guardado). [Pruebas](TESTS.md#fósiles-707712-fase-5-del-relevo-gen5-112)

**Chapa Plateada.** Aplazada por decisión del usuario (04/12/2026).

**Siguiente acción.** Fase 5: Ente Ball; después Mochila Escape, consumibles, bayas y formas.

## 04/12/2026 · Relevo Gen5 112: Ente Ball 713 (fase 5) y huecos del generador

**Ente Ball (713, Gen5 131).** Alias de la Poké Ball (4) con el tipo 0x49 de G5IT v5. Nombre y texto oficiales de PokéAPI (887), precio 0, icono del donante (Boundless no lo tiene; provisional). Gancho nuevo `BattleBallModifier` (156) en ov167 + 0x15eb8, justo después de que `CheckBallCapture` llame a `GetBallCaptureMod`: con la Ente Ball pone el multiplicador a ×5 (0x5000) si el objetivo es un Ultraente (nacional 793–799 y 803–806, índices internos 899–905 y 909–912) y a ×0,1 (410/4096) si no. El juego la registra como **Poké Ball**: `BattleMon_SetCaughtBall` convierte el objeto con `PML_ItemMonsBallConvID`, que da 0 para 713, y el juego pone 4. Una ball propia (número 26) necesitaría gráficos de ball en combate, resumen y caja: no se ha hecho.

**Huecos del generador.** Cada `append-*` reubicaba al final de la imagen los archivos que crecen (textos 349, datos de objetos 371) y dejaba las copias anteriores en el parche sin que nada las referenciara. Tras unas cuarenta ampliaciones, Negro 2 se quedó sin espacio («No hay espacio libre en la imagen»). `RomPatch` ahora quita del parche los rangos de un parche anterior que ni la FAT ni la cabecera referencian y usa esos huecos antes que el final de la imagen; la frontera NTR/TWL de la cabecera nunca retrocede. El paquete pasa de 236 a 54 MB. Comprobado archivo a archivo contra el paquete de los fósiles: cabecera igual y solo cambian los archivos 349, 371 y 575, en las dos ediciones.

**Fallo previo (no de la Ente Ball).** Capturar cualquier especie de la expansión acaba en «Se ha producido un error. Apaga la consola.» justo tras «Los datos de…» (registro en la Pokédex), en las dos ediciones: Nihilego con Poké Ball y el paquete de los fósiles, Nihilego y Chespin con Ente Ball. Las especies nativas se capturan bien. Corresponde a la fase de Pokédex; es lo siguiente que miro.

QA nueva (solo QA): `tools/campo/salvajes-qa.py` (encuentros de hierba de una zona; copia del paquete con una especie en los doce huecos y tasa 50), `bolsa-cambiar.py` (cambia un objeto de la bolsa por otro), `captura.ps1` (captura en la Ruta 19 con los toques de la QA de megas) y `GEN5_QA_BALL_CATCH` en gen5 (toda ball captura, con tres sacudidas). `correr.ps1` admite `-Seconds`. [Pruebas](TESTS.md#ente-ball-713-gen5-131)

**Siguiente acción.** El error al capturar especies de la expansión; después, Mochila Escape, Confites, Galanuez, máscaras y objetos de forma.

## 04/12/2026 · P0 de captura y Pokédex ampliada

- El relevo empezó en runtime `9ac9b32` (Gen5 131) y launcher `0b7aa2c`. El diff local de Claude está guardado en `build-pokemon/qa-auditoria-combate/ente/claude-captura-131.diff`. Devolvía «ya capturado» para evitar el registro. La captura de primera vez necesita seguir el flujo nativo.
- Causa reproducida en las dos ediciones. `PokedexInfo_LoadFootprint` (ov296, desplazamiento `0x1d28`) intenta leer la huella `especie + 5` de `a/1/6/5`. El archivo tiene 655 miembros y termina en la especie 649. El runtime usa el miembro 5 para las especies sin huella oficial disponible en el archivo. La prueba `20261204-225425-captura-huella-p0-pokemon-*` aisló el arreglo gráfico al capturar a Nihilego con Ente Ball y guardar en las dos ediciones.
- Runtime `79cc5b6`, capacidad 132. El registro `G5D1` guarda vistos y capturados con CRC en los últimos 1.024 bytes libres antes de Dream Radar. La ficha de primera captura traduce el número nacional y evita la tabla antigua de textos de formas. Verificados en juego ambas ediciones, primera captura y recaptura de Nihilego y Patrat, huida de Nihilego, Pecharunt al PC con equipo lleno, Lycanroc Nocturno, Rattata de Alola y Mega-Charizard X. La ficha abre y muestra `1025` con la Pokédex nacional habilitada. La lista nacional y la búsqueda siguen limitadas a las especies nativas. [Pruebas](TESTS.md#captura-y-registro-ampliado-gen5-132)
- Distintivo Líder: Bisharp evoluciona al nivel 51, gasta el objeto y Kingambit figura en G5D1 en los dos juegos. Los controles sin el Distintivo suben de nivel sin evolucionar.
- El launcher exige 132 al abrir una partida expandida y conserva su manifiesto previo. Actualizar con «Actualizar port». No hace falta regenerar el paquete de Ente Ball ni las semillas. El parche sigue en 54.343.508 bytes.
- La fase 5 continúa con las evoluciones por intercambio equipado y los objetos pendientes. Los néctares de Oricorio tienen ya candidatos de Boundless. La Pokédex nacional requiere revisar búferes y filtros de los overlays de lista y búsqueda. [Límites](LIMITES_EXPANSION.md#captura-y-registro-ampliado-gen5-132)

## 04/12/2026 · Gen5 133 y los cuatro néctares

- Runtime `43dd7c5`, capacidad 133. Los IDs 714–717 usan G5IT v5 y quedan 311 IDs libres. Los iconos se obtienen localmente de Boundless con las huellas ya inventariadas. Todos los estilos y los controles probaron los cambios de forma y consumo en los dos juegos. La semilla `nectar-regresion` verificó recogida y una habilidad de forma distinta en cada edición. Blanco 2 conservó el ID ampliado 271 tras la recarga. [Pruebas y replays](TESTS.md#néctares-de-oricorio-gen5-133)
- Se corrigió el agotamiento del espacio del paquete al reutilizar relleno comprobado y retirar copias obsoletas de archivos. Paquetes finales de QA en `build-pokemon/qa-auditoria-combate/nectares/<edición>/paquete-final`. Cada G5RP mide 48.425.924 bytes. Los parches, las ROM, los iconos y las partidas de pruebas quedan fuera de Git.
- Siguiente lote de la fase 5: Brazal y Corona Galanuez. `CheckEvolveSpecies` consulta por especie base. Para preservar las evoluciones de Slowpoke de Kanto, las dos nuevas rutas necesitan comprobar primero la forma de Galar. La evolución nativa conserva la forma en `setChangedPkmSpecies`. Los iconos `galarica-cuff` y `galarica-wreath` están inventariados en Boundless. Los siguientes IDs libres son 718 y 719.

## 05/12/2026 · Gen5 134 y evoluciones de Galanuez

- Runtime `b707b60` para las evoluciones, seguido por `de562bd` para el contador G5D1. Ambos cambios están comiteados en local.
- El orden real de Slowbro es Kanto, mega, Galar. Conservar el índice 1 de Slowpoke de Galar produciría Mega-Slowbro con el Brazal. El runtime 134 valida las formas por tipos y selecciona la de Slowbro de Galar (2) antes de calcular su habilidad y sus estadísticas. La forma de Slowking de Galar es la 1.
- `append-galarica` generó ambos paquetes de QA (48.428.744 bytes por edición). Reducidos a los cambios lógicos de los archivos 349, 371 y 372. Rust 237 + 3 aprobadas y 6 ignoradas en serie, CTest 5/5. La regeneración de `captura-regresion` a partir del paquete antiguo de Ente Ball conserva exactamente el mismo SHA-256 en las dos ediciones.
- El runtime de QA es `gen5-galanuez.exe`. Se recompiló ARM9 y se reutilizaron 260 archivos por edición. Brazal y Corona verificados en los dos juegos con consumo, guardado, recarga y registro G5D1. También se verificaron los controles de Kanto, nivel 37 y cancelación, y la recogida de la Corona en una semilla. [Pruebas](TESTS.md#brazal-y-corona-galanuez-gen5-134)
- Quedan 15 identidades del alcance revisado, con la Chapa Plateada aplazada. Las cuatro formas de Ogerpon y las coronadas de Zacian y Zamazenta están en las tablas. Alcremie carece de filas de forma en los dos paquetes. El guardado original tiene cinco bits de forma, por lo que un Confite no basta para cubrir la combinación de crema y decoración. El intercambio local con NPC copia el Pokémon y pasa a `FIELD_TRADE_STEP_FINISH` (`ref-pokebw2/src/communication/fld_trade.c`), de modo que no sirve por sí solo para probar Saquito Fragante y Dulce de Nata.
- Siguiente paso: resolver el disparador de Espada y Escudo Oxidados antes de las habilidades de entrada y verificar la restauración de forma en ambos juegos. Las máscaras deben respetar la exclusión de teracristalización. La Mochila Escape mantiene pendiente el cambio forzado y la Pokédex ampliada sigue necesitando su listado.

## 05/12/2026 · Gen5 135 y ficha de captura por forma

- Runtime `5a3d665`, Gen5 135. `ov296` valida las formas ampliadas contra la fila base antes de dibujar. El texto resuelve por separado la altura y el peso de la forma y comprueba el límite real antes de leer el banco. Un paquete anterior conserva los marcadores de medida desconocida.
- `tools/pokemon-medidas-pokedex.py` valida la identidad por el catálogo de formas existente y vincula las medidas a la huella de cada fila personal. `append-dex-measurements` añade 376 especies base y 214 formas a los bancos españoles. Quedan 77 filas de formas ampliadas sin correspondencia de medidas confirmada. La prueba binaria conserva los 733 mensajes originales de cada banco y modifica solo `a/0/0/2`.
- Blanco 2 y Negro 2 muestran las medidas de Patrat, el sprite y las medidas de Lycanroc Nocturno y la ficha de Pecharunt con número nacional 1025. Verificada también la ficha de Lycanroc con un paquete anterior. Los comandos de preparación y las evidencias están en [BUILD](BUILD.md#gen5-135-y-medidas-de-la-ficha-de-captura) y [TESTS](TESTS.md#medidas-de-la-ficha-de-captura-gen5-135).
- La lista nacional, la búsqueda, los textos descriptivos modernos y las huellas siguen pendientes. El registro de vistos y capturados conserva G5D1. El lote audiovisual de movimientos continúa aplazado.
- Objetos pendientes de la fase 5. Extraídos localmente y contrastados con las huellas del inventario de Boundless los seis iconos de Espada Oxidada, Escudo Oxidado y las cuatro máscaras (`build-pokemon/qa-auditoria-combate/formas-equipadas/iconos-locales`). Siguiente paso: conectar las formas coronadas antes de disparar las habilidades de entrada y comprobar movimiento, PP, retirada y recuperación de forma y habilidad en servidor y cliente. Mantener el comportamiento vigente de las formas permanentes. [Referencia oficial](https://www.pokemon.com/us/pokemon-news/get-shiny-zacian-and-shiny-zamazenta-at-gamestop)

## 05/12/2026 · Recompilación del cambio forzado

- Runtime `d169e8e`, Gen5 135. Corregida la detección de una tabla Thumb con dos límites. `BattleHandler_Execute` ahora resuelve el caso SWITCH 41 dentro de la función generada en las dos ediciones. La prueba unitaria de `recomp::analysis` verifica el límite superior y los tres destinos de una tabla mínima. Rust aprobó 242 pruebas, con 6 ignoradas.
- Reproducción del intento de Claude en un árbol de trabajo aislado `build-pokemon/qa-auditoria-combate/mochila/fuente-claude`. Base `c92889d`, diff `gen5-con-mochila.diff` del scratchpad de Claude y la nueva detección en `src/recomp/analysis.rs`. Se conservan el binario de prueba `gen5-mochila-tabla-qa.exe`, la caché `cache-mochila-tabla` y el plan `mochila/plan-tabla.json`. El paquete de producción conserva su catálogo actual.

- El prototipo ya completa el relevo. Gruñido consume 689 y Pikachu entra en ambas ediciones. Pasaron los ocho controles de reserva, bajada, Torpeza e Hierba Blanca. También pasaron Botón Escape y la ficha de Lycanroc Nocturno con el runtime actual y las bibliotecas regeneradas en `cache-captura-p0`. Se conservaron las bibliotecas, ROM locales de QA, guardados y evidencias. Se limpiaron los objetos compilados de la copia histórica, los parches de escenario regenerables y los duplicados de preparación.
- Siguiente tarea de implementación. Trasladar solo el comportamiento de Mochila Escape del diff recuperado al runtime actual, sin reintroducir sus cambios de otros objetos. Asignar un ID libre, incorporar el mensaje español del objeto y verificar los casos de ida y vuelta de los guardados, Lanzamiento y Última Palabra antes de incorporarlo al catálogo de Randomlocke. El precio y la obtención personalizados siguen pendientes. El icono de Boundless carece de coincidencia confirmada. La Pokédex ampliada continúa en la revisión de la estructura de `PokedexListWork` y sus tablas de búsqueda. [Referencia de efectos](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/items.ts)

## 05/12/2026 · Gen5 136 y Mochila Escape

- Runtime `34718eb` incorpora el cambio forzado y G5IT `0x7a`. `5fc6041` configura las pruebas de ROM locales y `12685b6` usa la fila 616 de Última Palabra para la exclusión de la Mochila Escape. La Mochila Escape usa el ID 720, alias de Piedra Eterna y mensaje propio del banco estándar. El runtime corrige el límite de un cambio por resolución y conserva la comprobación nativa del sustituto.
- Negro 2 y Blanco 2 verificaron recogida de una semilla, equipamiento desde la bolsa, persistencia al recargar, consumo efectivo, cambio y guardado tras el combate. Los controles de Torpeza, falta de sustituto y ausencia de bajada conservan el objeto. La regresión del Botón Escape y el Lanzamiento pasan en ambas ediciones. [Pruebas y rutas](TESTS.md#mochila-escape-gen5-136)
- Los paquetes locales con la Mochila Escape están en `build-pokemon/qa-auditoria-combate/mochila/<edición>/definitiva`. Quedan 13 objetos del catálogo. La lista nacional y la búsqueda siguen pendientes. Los seis casos Rust de entorno se ejecutaron de forma explícita y se mantienen optativos. [Preparación](BUILD.md#gen5-136-y-mochila-escape)

- Última Palabra en `mochila/ejecucion-136-ultima-control`. El movimiento ejecuta la fila 616. Su fila de datos carece del Ataque y Ataque Especial en los bytes de cambios de etapa. Los dos casos con el paquete actual fallan la comprobación de las bajadas. En una copia de QA con ambos cambios explícitos, las etapas bajan y el objeto se conserva como exige la regla de la Mochila. La prueba no verifica la retirada del usuario de Última Palabra.
- Siguiente lote de objetos. Usar los iconos locales confirmados para las formas de Zacian, Zamazenta y Ogerpon. Se debe resolver el cambio de forma equipable antes de las habilidades de entrada y respetar los IDs actuales de forma. Siguen pendientes los Confites y las dos evoluciones por intercambio equipado. [Relevo de combate](QA_RELEVO_CLAUDE.md#última-palabra-y-mochila-escape)

## 05/12/2026 · Recuperación de medidas de formas en Gen5 136

- Launcher 938715f incorpora Mochila Escape. Runtime 12685b6, capacidad 136 y formato G5IT v5 sin cambios. Rust 242 aprobadas en la batería y seis optativas aprobadas en ejecuciones separadas. CTest 5 de 5.
- Los dos paquetes con Mochila Escape y medidas recuperadas están en build-pokemon/qa-auditoria-combate/pokedex-p0/<edición>/medidas-con-nativas. Recuperadas 60 de las 77 filas pendientes a partir de las ROM españolas. Sawsbuck Verano se capturó en ambos juegos y su ficha muestra las medidas y el sprite. Quedan las 17 variantes de Silvally. Las semillas de los checkpoints 135 y 136 reproducen su SHA-256 con la base correspondiente. [Pruebas](TESTS.md#medidas-de-60-formas-nativas-en-gen5-136)
- El fallo previo de Última Palabra se reproduce en la fila de producción 616 en las dos ediciones. Sus dos etapas quedan intactas. En un parche aislado que repone ambas bajadas, la mochila se conserva. La reparación del movimiento debe incorporar el relevo del usuario y comprobar las dos etapas y la selección de sustituto. [QA](QA_RELEVO_CLAUDE.md#última-palabra-y-mochila-escape)
- Fase 5 en curso. Quedan los siete Confites, las cuatro máscaras y los dos objetos oxidados, además de las pruebas jugables pendientes de evolutivos equipados. La Chapa Plateada continúa aplazada.
- La lista nacional y los filtros siguen pendientes. Localizar los llamadores en el overlay español, cuantificar la reserva del heap de lista y probar la navegación con copias que contengan registro de Patrat, Pecharunt y Lycanroc Nocturno. La referencia revela una máscara de 10 bits en el buscador y dos reservas independientes limitadas a 649. [Límites](LIMITES_EXPANSION.md#capacidad-de-la-lista-nacional-y-sus-filtros)

## 05/12/2026 · Activación del paquete de Mochila Escape

La migración de objetos conserva la excepción de Lanzamiento 50 y genera el mismo aviso de combate que la preparación. El backend del launcher activó el paquete sobre copias de Gen5 135 en ambas ediciones. En las dos activaciones se rechazaron los candidatos cruzados y la potencia 49. Los replays confirmaron el mensaje, el cambio y el consumo. El selector gráfico queda pendiente de prueba con este lote. [Pruebas](TESTS.md#activación-de-la-mochila-escape-desde-gen5-135)

## 05/12/2026 · Medidas de captura completas para las 77 filas pendientes

- Launcher 6769eb1 corrige la activación del paquete de Mochila Escape. Paquete completo de pruebas en build-pokemon/qa-auditoria-combate/pokedex-p0/<edición>/medidas-silvally. Gen5 se mantiene en 136. Las 17 variantes de Silvally usan los datos verificados de Espada y Escudo. Silvally Hada se capturó en ambos juegos y su ficha muestra 2,3 m y 100,5 kg. [Preparación](BUILD.md#medidas-de-las-17-formas-de-silvally)
- Se localizaron en los dos overlays españoles las reservas de 649 filas y la máscara del buscador. El siguiente paso de Pokédex es dimensionar FrameList y sustituir el almacenamiento fijo de nombres de ov299 antes de entregar IDs modernos a la lista. La búsqueda de ov302 necesita preservar el ID interno y representar la forma en un campo separado. [Ubicaciones](LIMITES_EXPANSION.md#capacidad-de-la-lista-nacional-y-sus-filtros)
- El siguiente lote de fase 5 sigue siendo Espada Oxidada y Escudo Oxidado. El gancho existente de reentrada de megas y la función genérica de cambio de forma son puntos de partida. La prueba debe comprobar la forma equipada desde el primer envío, su habilidad aleatoria, Cabeza de Hierro convertida al movimiento correspondiente, restauración y las formas preexistentes.

## 05/12/2026 · Última Palabra y compatibilidad de semillas

- El generador escribe las dos etapas en la fila 616. El runtime corrige en ejecución los catálogos anteriores y reutiliza SWITCH para el relevo voluntario, incluida la ejecución reflejada. La prueba de datos usa los paquetes mínimos ultima-palabra/<edición>-generador.g5rp.
- Los replays en ultima-palabra/raiz-b2 y ultima-palabra/raiz-w2 confirman ambas bajadas con el paquete anterior, un PP gastado, ambas etapas reducidas en el control sin reserva y conservación de Mochila Escape. En el caso con reserva entra el segundo Pokémon. Los replays de interacciones validaron Amuleto Puro, Cuerpo Puro, Hierba Blanca, Respondón, Tenacidad, Protección y Sustituto.
- Se corrigió el segundo filtro de Sustituto para los movimientos que llevan su bandera nativa y la limpieza de la Mochila Escape ante Última Palabra reflejada. Están en marcha sus regresiones con el binario ultima-palabra/gen5-ultima-palabra.exe. El primer replay de Espejo Mágico tomaba la instantánea anterior al reflejo. La comprobación pasó en ambos ports al leer la entrada del sustituto y el turno ya resuelto.
- Las pruebas de recompilación de ambos ROM reutilizaron 259 unidades y compilaron ARM9 y ov167. La capacidad sigue en Gen5 136. Quedan los lotes de objetos y la lista y los filtros de Pokédex ampliada. La Chapa Plateada continúa aplazada.

### Cierre del bloque de combate de Gen5 136

- Runtime 9a57e92 y launcher ccce293. Pasaron 242 pruebas habituales de Rust, seis optativas y cinco suites de CTest. Ambas ediciones conservan los SHA-256 de las semillas anteriores al regenerarlas con su base y producen semillas nuevas reproducibles.
- Relevos y etapas comprobados en individuales y dobles. Los dos portadores reciben la bajada de Gruñido y el más rápido consume la Mochila y cede su plaza al sustituto. Rugido de Guerra activa la Mochila del aliado. El control sin reserva conserva el objeto. Las trazas, casos de Sustituto y regresiones están en [TESTS](TESTS.md#última-palabra-y-mochila-escape-en-gen5-136).
- Pendiente fase 5. El próximo lote es Espada y Escudo Oxidados. En ambos paquetes, Zacian 994 tiene su forma coronada en la fila 1341 y Zamazenta 995 en 1342. Cabeza de Hierro es 442 y sus movimientos de combate son 822 y 823, ambos con cinco PP base. La estructura BattleMoveWork separa el movimiento persistente del movimiento visible. Revisar la copia que limpia la superficie al entrar y el consumo enlazado para que el registro persistente conserve Cabeza de Hierro y sus PP correctos. Los hooks de reentrada existentes permiten comprobar la forma antes de las habilidades de entrada. [Referencia](https://bulbapedia.bulbagarden.net/wiki/Rusted_Sword)
- Quedan las cuatro máscaras, los siete Confites y la lista y los filtros de Pokédex ampliada. El paquete de medidas de Gen5 136 se conserva completo.

## 05/12/2026 · Gen5 137, formas coronadas, combate y Pokédex

- Runtime `a937d06`, Gen5 137, y launcher `94059db`. El lote añade Espada Oxidada (721) y Escudo Oxidado (722). Se comprobó el ataque propio y las etapas producidas por Intimidación de la fila coronada en ambos motores. Los guardados posteriores conservan las formas base, la habilidad original, los dos objetos y Cabeza de Hierro con sus PP restantes. Se probaron también los objetos cruzados, Truco y Lanzamiento. Los paquetes quedan en `formas-equipadas/<edición>/coronadas`. [Pruebas](TESTS.md#formas-coronadas-en-gen5-137)
- Los dos paquetes crecieron 2.780 bytes hasta 48.462.908 por edición. El mismo backend del launcher activó los candidatos sobre copias de Gen5 136. La semilla `coronadas-137` se reprodujo byte a byte por edición. Sus habilidades, learnsets y máscaras MT de ambas parejas de formas se verificaron directamente en los bancos. En cada edición se recogieron y equiparon los dos objetos desde la bolsa. Las cuatro recargas de esos Pokémon entraron en combate como la forma coronada correspondiente.
- El auditor compara 275 filas PML en cada edición con el Showdown fijado. Triple Flecha recupera los dos efectos de `secondaries` en `7c63041`. Cerco Dimensión y Vendaval Gélido recuperan sus bajadas propias en `15b13b0`. El runtime `c1771d1` reserva Cerco Dimensión a Hoopa Desatado y `97d6817` resuelve el tipo del Garrote Liana por la forma activa. Estos cambios tienen resultados de combate documentados en ambas ediciones. La generación nueva incorpora las correcciones de PML. Quedan 26 diferencias de objetivo y dos de etapas por contrastar con el runtime. [Resultado y límites](TESTS.md#auditoría-de-las-275-filas-de-movimientos)
- En triples y rotatorios, ambos juegos conservan la Mochila Escape con tres Pokémon y sin reserva. Con reserva, el portador consume una y entra el sustituto en la plaza adecuada. El otro portador conserva su Mochila. La rotación de Blanco 2 requiere observar el final del segundo turno en el plan actual. Quedan las combinaciones con aliados, Última Palabra y bajadas múltiples. [Pruebas](TESTS.md#mochila-escape-en-triples-y-rotatorios)
- Runtime `b09b499`. La lista nacional muestra Pecharunt en la entrada 1025, abre su ficha y recupera su selección al recargar las dos ediciones. El bit 22 del registro de último Pokémon evita que el ID interno 1131 se trunque a 107. G5D1 conserva su formato y la lista respeta vistos y capturados, incluida la vista de Lycanroc Nocturno. La recompilación de los ganchos afecta ARM9, ov299 y ov302. [Pruebas](TESTS.md#lista-nacional-y-ficha-hasta-el-1025)
- Runtime `0731020`. La búsqueda nacional por número encuentra a Pecharunt 1025 en ambas ediciones y abre la ficha desde los resultados. El filtro Veneno lo encuentra y el control Normal devuelve cero resultados. Quedan color, controles de modo regional y formas en resultados. Los filtros de inicial y silueta y los órdenes alternativos conservan los bancos originales. El siguiente paso en Pokédex es ampliar esos bancos de `a/0/9/7` con las identidades y datos del generador. [Pruebas](TESTS.md#búsqueda-nacional-por-número)
- Quedan once entradas del inventario de 225, siete Confites y cuatro máscaras. Los Confites requieren resolver las 63 combinaciones de Alcremie frente a las 32 representables por el campo de forma. La Máscara Turquesa es la forma de Ogerpon sin un objeto equipado. El objeto de la historia pertenece a una mecánica distinta que requiere una decisión de alcance. Las otras tres máscaras son equipables y pueden usar el mismo cambio de forma al entrar que las formas coronadas. Garrote Liana ya distingue sus tipos en combate. [Referencia de Ogerpon](https://bulbapedia.bulbagarden.net/wiki/Ogerpon)

## 06/12/2026 · Gen5 138 y máscaras de Ogerpon

- Runtime `20e4c38`, launcher `037dffd`. El paquete `formas-equipadas/<edición>/mascaras` añade Fuente, Horno y Cimiento en 723–725. Las tres se obtuvieron, se equiparon desde la bolsa y quedaron guardadas con la forma y la habilidad correspondientes en ambas ediciones. **Quitar** restaura Turquesa y la habilidad 128. En combate se verificó la razón de potencia 4915, el tipo de Garrote Liana y el bloqueo de Lanzamiento. El control de otra especie puede lanzar la máscara. Quedan los recorridos del PC y del selector gráfico y las interacciones con supresión de objetos. [Pruebas](TESTS.md#máscaras-de-ogerpon-en-gen5-138)
- Gen5 138 suma 217 objetos activos por edición y quedan 303 IDs libres. La migración de 137 desde el backend del launcher usa el selector de generación activa. Las semillas anteriores conservan sus propios catálogos. Las dos ROM españolas pasan sus casos de captura, objetos y combate documentados. El binario local está en `gen5-recomp/target/release/gen5.exe` y declara capacidad 138. [Compilación](BUILD.md#gen5-138-y-máscaras-de-ogerpon)
- La fase 5 sigue abierta. El siguiente bloque de objetos es Alcremie. Ambas bases contienen la fila 975 sin subformas y el inventario de Boundless aporta la base. Resolver la persistencia de 63 combinaciones sin reinterpretar formas, mentas ni habilidades guardadas. Se identificaron los campos y las pruebas de frontera. La Máscara Turquesa de la historia tiene alcance pendiente y la Chapa Plateada continúa aplazada. Quedan el filtro por inicial, los otros bancos de búsqueda y las combinaciones restantes de Mochila Escape. [Límites de Alcremie](LIMITES_EXPANSION.md#alcremie-y-los-siete-confites)

## Relevo Gen5 139

Runtime `fa22877`. Mantiene la base 138 `20e4c38` y habilita 63 formas persistentes de Alcremie. El launcher añade el importador, los siete Confites 726–732, la publicación de su generación y el acceso a la ruta larga de los auxiliares. Los siete objetos elevan el catálogo a 224 entradas activas en las dos ediciones. La Máscara Turquesa narrativa se excluye. Ogerpon conserva su forma predeterminada. La Chapa Plateada sigue aplazada.

El primer intento en el PC detectó los tiles desordenados y se corrigió en el generador. El paquete `confites-r2` ya tiene la corrección. La evolución a forma 62, el consumo de la Piedra Día y del Confite Lazo, el traslado por PC y la captura de la forma 30 se comprobaron en los dos juegos con CRC válidos. El perfil aislado fija Gen5 139 por edición. Ambas partidas abrieron desde el launcher y reaparecieron tras reiniciarlo. Sus semillas se usaron también en replays de evolución, guardado y recarga. Los resultados detallados están en [TESTS.md](TESTS.md#confites-y-alcremie-gen5-139). El procedimiento para reproducir el paquete está en [BUILD.md](BUILD.md#paquete-local-de-confites-y-alcremie-gen5-139).

Los siete Confites ya se recogieron y guardaron en cada edición. La fase 5 sigue abierta. Se verificaron depósito, retirada, equipamiento y desequipamiento directo de las tres máscaras de Ogerpon en el PC, además del traslado de Fuente entre cajas y su habilidad de semilla. Siguiente tarea: ampliar la búsqueda por nombre en la Pokédex Nacional. El banco nativo de iniciales es el miembro 1 de `a/0/9/7`, los nombres españoles están en el banco 90 de `a/0/0/2` y el gancho actual `DexSearchOrderBytes` evita ampliar la lista cuando se usa ese filtro. Después quedan siluetas, ordenaciones alternativas y navegación de variantes. Blanco y Gris ya tienen pruebas positivas y negativas con Alcremie. Los recursos, ROM, guardados y paquetes de QA se mantienen locales.


### Gen5 139 · Inicial de la Pokédex Nacional

Runtime `676e4c1`. Las dos ediciones verificaron A, B, F, A con Blanco y A con Gris en Gen5 139 y P con el paquete histórico 138. Todos los replays conservaron el guardado. Rust 245 habituales y seis optativas. CTest 5 de 5. No se regeneran los paquetes ni las semillas para este cambio. Una instalación anterior debe incorporar el ejecutable y recompilar ov302. [Pruebas](TESTS.md#búsqueda-nacional-por-inicial)

La fase 5 sigue abierta. Siguiente paso de Pokédex. El miembro 5 de `a/0/9/7` es el orden alfabético nativo de 649 especies. En las dos ROM españolas coincide con la ordenación de los nombres normalizados del banco 90 y con el ID como desempate. Reutilizar la lista de IDs completos para ampliarlo. Dejar los órdenes por medidas y el filtro de silueta en sus rutas originales hasta contar con sus datos y pruebas. Siguen pendientes los recorridos jugables de los evolutivos equipados y un encuentro fijo con variante de Alcremie superior a 31.


### Gen5 139 · Orden alfabético nacional

Runtime `a6fd65f`. Las dos ediciones devuelven Alcremie, Ferroseed y Paras en orden alfabético. El orden numérico conserva sus posiciones y el filtro A se puede combinar con «Alfabética». El control previo en Negro 2 devolvía solo Ferroseed y Paras. Para aplicar el bloque de búsqueda sobre una instalación previa hay que actualizar el runtime recompilando ov302. Los paquetes de expansión y sus semillas conservan su compatibilidad. [Pruebas](TESTS.md#orden-alfabético-nacional)

En el replay histórico `alcremie/runs/20261206-022135-captura-31-b2`, ov167 recibe a Alcremie con forma 38 y antes de registrar la captura reduce el valor a 6. El control de variante 30 llega intacto. `BattleMonCore::baseForm` ocupa cinco bits en 0x1b. `BattleMon_WriteToSrc`, `Clear_ForSwitch` y `Clear_ForFainted` recuperan esos cinco bits y pueden borrar el sexto del guardado. Siguiente tarea. Conservar el bit durante la vida del combatiente y volver a probar encuentros de rango alto en las dos ediciones.


### Gen5 139 · Captura de variantes altas de Alcremie

Runtime `fd0752f`. Corregida la escritura de la forma al capturar y al restaurarla en combate. Negro 2 capturó la 43 y Blanco 2 la 33. Se validaron la forma de equipo, la fila de Pokédex y los CRC en ambos bancos. Ambas ediciones verificaron el control de forma 30 y conservan la forma 62 al retirar al combatiente o al caer debilitado. Los paquetes de expansión y las semillas siguen en Gen5 139. Se recompilaron los overlays en las cachés aisladas, con las ROM y los estados de origen intactos. [Pruebas](TESTS.md#captura-y-retorno-de-las-formas-altas-de-alcremie) · [Actualización](BUILD.md#actualizar-la-búsqueda-nacional-y-la-forma-en-combate-dentro-de-gen5-139)

Fase 5 abierta. El siguiente bloque de Pokédex es el orden por altura y peso. Los bancos de medidas ampliados ya existen y los resultados nativos usan la medida de la forma mostrada. Inspeccionar la resolución de ese valor y la comprobación de capturado en ov302 antes de ampliar esos órdenes. Luego quedan siluetas y selector de variantes. En objetos quedan Saquito Fragante y Dulce de Nata por probar en un intercambio que realmente ejecute el método 6. El intercambio de NPC actual omite ese paso. El Distintivo Líder ya pasó ambas ediciones. La Chapa Plateada continúa aplazada.


## 06/12/2026 · Relevo de alcance 1.0

La fase 05 sigue activa sobre Gen5 139, runtime `fd0752f`. La versión 1.0 exige Randomlocke completa y combates privados por Internet en individuales y dobles, con los equipos de las partidas. El combate nativo tiene modo de comunicación en ARM9 y el ARM7 simulado del port carece de Wi-Fi. El prototipo de combate privado se incorpora tras la fase 05. Mantener el código y los documentos del Dualocke en el backlog. [Workflow vigente](PLAN_EXPANSION.md#workflow-vigente-de-la-versión-10) · [Investigación técnica](COMBATE_PRIVADO.md)


### Gen5 139 · Órdenes por altura y peso

Runtime `e1d229e`. La interfaz nacional muestra las especies modernas en los cuatro órdenes y conserva el criterio de capturado. Se probó también inicial A con «Ligero-Pesado» y la regresión del orden alfabético. Actualizar ov302 con el ejecutable local. El alcance 1.0 y la auditoría inalámbrica se fijaron en launcher `1e9a15f`.

El siguiente bloque de Pokédex es la silueta. Verificados el miembro 2 de `a/0/9/7` en la copia local de Boundless y la presencia de las 376 especies base por identidad canónica. Comprobar la cadena de formas del miembro 0 y los huecos antes de integrar ese filtro. Siguen pendientes el selector de variantes y los casos de intercambio equipado. Después de la fase 05, iniciar el prototipo de combate privado conforme al workflow. [Límites](LIMITES_EXPANSION.md#órdenes-ampliados-por-peso-y-altura) · [Pruebas](TESTS.md#altura-y-peso-en-la-pokédex-nacional)

### Gen5 139 · Filtro por silueta

Runtime `f526758`. El filtro de la Pokédex Nacional funciona con las especies modernas y los criterios nativos. Los controles jugables de Alcremie, Ferroseed e inicial combinada pasaron en ambos ports. El paquete conserva capacidad 139. Para aplicar el cambio, actualizar el runtime recompilando ov302. Las formas modernas heredan la categoría de su especie salvo una categoría propia contrastada. [Pruebas](TESTS.md#búsqueda-nacional-por-silueta)

### Gen5 139 · Selector de variantes en la interfaz nativa

Runtime `153ec79`. Se verificó el cambio entre dos formas altas de Alcremie en cada edición y la conservación de la elección al volver a «Datos» y reabrir «Forma» durante la sesión. La ficha obtiene los ejemplares registrados desde G5D1 y utiliza etiquetas numéricas para la mayoría de las formas modernas. La actualización incremental recompila ARM9 y ov298. Los paquetes siguen siendo compatibles.

Quedan la comprobación del registro exacto para la forma base en partidas mixtas, los variocolor modernos, descripciones y huellas, y los intercambios equipados para los objetos 704 y 705. El intercambio de NPC tiene un estado de evolución al que el flujo original no llega. Verificar los objetos mediante un flujo que efectivamente llame a `CheckEvolveSpecies` con el método de intercambio. [Pruebas](TESTS.md#selector-de-variantes-de-especies-modernas)

### Gen5 139 · Registro exacto de la forma base

Runtime `6f0d1a2`. Los dos ports capturaron la forma 0 de Alcremie, conservaron el registro en ambos bancos y lo reabrieron combinado con las dos variantes que se habían guardado en cada edición. Se verificaron tres formas en el selector. El agregado y el formato G5D1 se mantienen. Quedan observaciones modernas de variocolor y sexo, nombres de formas, descripciones y huellas. [Pruebas](TESTS.md#forma-base-con-variantes-registradas) · [Actualización](BUILD.md#siluetas-y-variantes-de-la-pokédex-en-gen5-139)

### Gen5 139 · Intercambio equipado con los objetos 704 y 705

Los ocho intercambios preparados pasaron en las dos ediciones. Se verificaron Aromatisse y Slurpuff, consumo, controles cruzados, CRC y recarga con la caché normal. `tools/campo/intercambio-evolutivo-qa.py` habilita el estado de evolución solo en el ov033 de prueba. El estado original de NPC acaba sin llamarlo y el transporte entre jugadores sigue pendiente. La capacidad del runtime y los paquetes permanecen en 139. [Pruebas](TESTS.md#saquito-fragante-y-dulce-de-nata-en-un-intercambio)

Fase 5 abierta. Resolver el registro de variocolor moderno y la obtención de iconos provisionales del catálogo con fuentes autorizadas. La puerta de combate privado sigue a continuación. Rust 248 habituales y seis optativas, CTest 5 de 5. Conservar los paquetes, guardados y evidencias en local.

### Gen5 139 · Alternativas de especies originales

Runtime `9c8cae8`. Ambas ediciones capturaron a Mega-Charizard X, guardaron la fila 1133 y abrieron su sprite e icono desde «Forma». Se acotó la selección al overlay de la ficha para que el registro de especies originales durante la captura conserve los bits de visualización que exige el motor. El selector acepta también los datos nativos de las formas originales y conserva la selección en la sesión. La regresión de Alcremie se mantiene. [Pruebas](TESTS.md#megaevoluciones-de-especies-originales-en-el-selector)

Siguiente acción de la fase 5. Revisar los iconos provisionales y cuantificar los registros adicionales que requiere variocolor antes de cambiar la persistencia. Para el prototipo posterior de combate, se localizaron la barrera de sincronización original, la elección de servidor, el estado del RNG y los comandos de consola en `BtlMain`, `BtlNet` y `BtlAdapter`. [Combate privado](COMBATE_PRIVADO.md#punto-de-entrada-del-primer-prototipo)

### Gen5 139 · Variocolor y primer enlace privado

Runtime `672dd37` para la Pokédex y `e224b04` para el enlace local. Las dos ediciones capturaron y recargaron Sprigatito, Alcremie forma 62 y Mega-Charizard X variocolor. Se comprobó la diferencia con el color normal, los CRC de los dos bancos y la navegación hasta la entrada 126. G5C1 ocupa un espacio separado de G5D1 y mantiene la compatibilidad con los registros anteriores. Actualizar el port para recompilar ov298. La capacidad sigue en 139. [Pruebas](TESTS.md#registro-variocolor-moderno)

El catálogo sigue en 224 entradas. Los 25 iconos provisionales auditados pasan al backlog estético. La fase 05 permanece abierta por la comprobación del acceso a las evoluciones equipadas desde una partida normal. El Cordón Unión aprobado todavía excluye Spritzee y Swirlix. Se conserva el método 6 verificado. [Inventario](INVENTARIO_OBJETOS.md#mejoras-visuales-aplazadas)

El enlace por bucle local intercambió equipos reales entre dos Negro 2 y entre dos Blanco 2, con guardados de QA intactos. Se rechazaron el cruce de ediciones y un bloque de equipo con CRC inválido. Siguiente acción exacta. Iniciar `EventColosseumBattle_Create` en dos copias y mantener el enlace activo para la negociación de `BtlNet`. Acreditar la primera orden y respuesta de `BtlAdapter` antes de extender a dobles o Internet. [Combate privado](COMBATE_PRIVADO.md#enlace-local-e-intercambio-de-copias-comprobados)

### Gen5 139 · Primeros combates privados

Runtime desde `e915e9a`. El puente entra en el Coliseo original y entrega los mensajes a la tabla registrada por `BtlNet`. Ambas ediciones completaron un individual con Pikachu y Rattata, un individual con Lycanroc Nocturno, Fuerza Lunar y Coránima, y unos dobles que ejecutan los dos Gruñidos rivales y Surf con el aliado inmune. Los motores coincidieron en RNG, PP, etapas, PS y ganador. Los procesos volvieron al campo con los equipos y guardados de aventura intactos. [Pruebas](TESTS.md#combate-privado-en-el-coliseo) · [Compilación y auditor](BUILD.md#pruebas-del-coliseo-local)

Runtime `d36d39f`. Se cerró al invitado durante el combate y el anfitrión regresó a su mapa en las dos ediciones. Se completó también un individual cruzado con Negro 2 de anfitrión y Blanco 2 de invitado. Ese modo de QA está habilitado para el catálogo base. La capacidad sigue en 139. Se recompiló una unidad ARM9 y se reutilizaron 260 por edición. Pasaron 249 pruebas habituales de Rust, seis optativas y cinco suites de CTest.

El acceso sigue acotado al guion de QA y al bucle local TCP. Siguiente acción en el Coliseo. Probar una mega permanente y una piedra equipada con y sin elección de MEGA. Comparar el estado de forma y habilidad en los dos procesos tras ejecutar la acción. La selección temporal del runtime se guarda por entrenador en cada proceso, y la ruta anterior trata el otro bando como IA. Seguir después con cambios, dos turnos consecutivos, recuperación de conexión y un acceso desde una partida normal.

Fase 05 abierta. Spritzee y Swirlix conservan sus objetos y el método 6. El transporte del Club Unión tiene su propio flujo de confirmación, persistencia y evolución. La siguiente tarea de esta fase es conectar ese flujo para un intercambio normal y verificar la obtención de ambos objetos en una semilla ordinaria. Los 25 iconos quedan oficialmente aplazados. [Ruta nativa y dependencias](COMBATE_PRIVADO.md#evoluciones-mediante-intercambio-equipado)

### Gen5 139 · Elección de MEGA y arranque desde el mapa

Runtime `1f4cdff` y `caad900`. Se corrigió la megaevolución involuntaria del invitado transmitiendo su decisión confirmada al motor. Pasaron los controles sin activación, la mega permanente, la activación del anfitrión en Negro 2 y la del invitado en Blanco 2. Ambos ports procesaron un relevo y tres turnos con coincidencia de las seis acciones. La entrada directa desde el campo funciona en dos procesos por edición, con el guion original y guardados de prueba intactos. Se activa solo en la sesión local habilitada. [Pruebas](TESTS.md#megaevolución-relevo-y-acceso-desde-el-campo)

La semilla histórica `alcremie-139` contiene Dulce de Nata en el guion 7080 y Saquito Fragante en 7381 en ambas ediciones. Los actores normales están en `mistralton_cave` y `dragonspiral_tower_6` respectivamente. La lectura de los NARC acredita ubicaciones generadas. Quedan la recogida jugando y el intercambio desde una Randomlocke normal. El código de intercambio del Club Unión conserva el método 6.

### Gen5 139 · Desincronización y latencia

Runtime `779db1b`. El comparador nativo detectó una simulación incompatible en ambas ediciones. Los dos procesos retornaron al campo sin ganador y mantuvieron los equipos y los SHA-256 de los guardados. Los controles positivos completaron un individual por edición con demora asimétrica simulada, una mega temporal en Negro 2 y un doble en Blanco 2. Pasaron 249 pruebas habituales de Rust, seis optativas en procesos separados y cinco suites de CTest. [Resultados](TESTS.md#discrepancias-y-latencia-del-enlace)

### Gen5 139 · Negociación de datos de combate

Runtime `d5b09d1`. Compara las tablas activas de especies y formas, movimientos y objetos y los auxiliares de objetos y habilidades antes de enviar equipos. Ambas ediciones rechazaron datos incompatibles. Pasó el combate cruzado del Negro 2 anfitrión contra Blanco 2 invitado con expansión equivalente, incluyendo Coránima y Fuerza Lunar. No fue necesario regenerar paquetes, semillas ni C del juego. [Pruebas](TESTS.md#negociación-de-reglas-y-combate-cruzado-con-expansión)

Siguiente tarea de la fase 5. Conservar las filas de método 6 y preparar una sesión aislada del Club Unión que ejecute `PoketradeSave_StepCheckEvolution`. La prueba jugable deberá partir de dos ejemplares y objetos conseguidos en las semillas normales. Acreditar la evolución y los dos guardados tras cancelar o completar el intercambio antes de habilitar persistencia. Siguiente tarea del Coliseo. Validar nuevas sesiones tras terminar o desconectar y conectar la selección del launcher a un transporte privado autenticado. El TCP experimental sigue limitado al bucle local.

### Gen5 139 · Recogida de Saquito Fragante y Dulce de Nata

Las semillas ordinarias `acceso-evolutivo-24` y `acceso-evolutivo-70` depositan respectivamente los IDs 704 y 705 en la bola 7323 de Ruta 19. Se recogieron ambos objetos, se guardó una unidad en los dos bancos y se reabrió la bolsa en los dos ports españoles. Las pruebas partieron de copias de un guardado creado por el juego y se realizaron mediante sus controles. Se comprobó el CRC de bolsa y tabla. [Trazas y capturas](TESTS.md#recogida-de-los-evolutivos-en-semillas-ordinarias)

La fase 05 continúa abierta por el intercambio normal. Conectar y probar primero el Club Unión sobre copias. Su ov194 registra la tabla `0xc00` y el guardado coordinado `NetSave` usa las barreras `0x71`–`0x74`. El siguiente control debe comprobar ambas copias al cancelar antes de escribir y al caer el enlace entre escritura parcial y confirmación. El combate privado sigue local; las pruebas de caída anteriores completan el retorno al mapa y no cubren la reconexión en el mismo proceso.

### Gen5 139 · Confirmación de los dos equipos en el campo

Runtime `389fd93`. Se actualizan las copias de equipo al confirmar desde el mapa y se abre el Coliseo cuando los dos jugadores han confirmado. Ambas ediciones completaron un combate con confirmación tardía y se quedaron en el mapa con confirmación unilateral. Pasaron los dobles desde el mapa en Negro 2 y el rechazo de catálogos incompatibles en Blanco 2. El guardado del encuentro se conserva en memoria. [Pruebas](TESTS.md#confirmación-por-separado-desde-el-mapa)

El siguiente bloque de combate es separar el control de una sesión y un nuevo encuentro para que el jugador pueda volver a invitar tras acabar o desconectarse. Probar también un cambio real del equipo antes de confirmar. Para pasar a Internet falta un enlace privado autenticado y una prueba con dos ordenadores, además de exponer la entrada desde el launcher. La fase 05 mantiene pendiente el intercambio equipado por la ruta normal del Club Unión.

### Gen5 139 · Revancha y reconexión

Runtime `5aa8344`. El anfitrión conserva su puerto local y ambos procesos vuelven a negociar fuera del hilo del juego al confirmar otra vez desde el campo. Las copias del equipo se envían después de la confirmación. Pasaron dos combates consecutivos y el caso de pérdida del primer enlace en cada edición española. La revancha cruzada de Blanco 2 contra Negro 2 con contenido moderno también pasó. Se recompiló el runtime y se reutilizaron las cachés, paquetes y semillas. [Pruebas](TESTS.md#revancha-y-reconexión-del-coliseo)

Siguiente paso del Coliseo. Probar un cambio real de equipo antes de confirmar y conectar un transporte privado autenticado al puerto de bucle local manteniendo aisladas las copias de las partidas. Probar después una invitación en el launcher con dos ordenadores. La fase 05 continúa por la entrada del Club Unión. ov194 necesita conservar el contexto de su tabla y los dos componentes del grupo de sincronización. Empezar con las confirmaciones y cancelaciones sobre copias de los guardados antes de introducir escrituras. [Puntos nativos](COMBATE_PRIVADO.md#evoluciones-mediante-intercambio-equipado)

### Gen5 139 · Equipo actualizado desde la bolsa

Runtime `a439fb1`. Abrir la bolsa cortaba la sesión inicial por falta de sondeo. Se corrigió el mantenimiento del enlace fuera del combate. Las dos ediciones completaron el encuentro con el Saquito Fragante equipado en el menú después de abrir la sesión. Los guardados quedaron intactos. Se conservaron las capturas con compresión sin pérdida y se reutilizaron cachés y paquetes. [Pruebas](TESTS.md#equipo-actual-y-menús-antes-de-confirmar)

Quedan la conexión autenticada entre ordenadores y la invitación gráfica para el Coliseo. Sigue abierto el acceso al método 6 en una partida normal mediante el Club Unión, una vez comprobada la reversión de sus escrituras con dos copias. Las evoluciones conservan sus objetos y métodos aprobados.

### 07/12/2026 · Coliseo por IP y puerto

La versión 1.0 usa conexión directa con puerto del anfitrión configurable e IP y puerto para unirse. Invitaciones desde el launcher, códigos de sala, amigos, servidores de matchmaking e intercambio de Pokémon entre jugadores quedan aplazados. La siguiente verificación exige dos ordenadores por LAN y por Internet. Los controles del método equipado de Spritzee y Swirlix y la investigación del Club Unión siguen disponibles. Queda por resolver el acceso a ambas evoluciones desde una partida normal con una vía compatible con el nuevo alcance. [Decisión](PLAN_EXPANSION.md#07122026--alcance-del-coliseo)

Runtime `704649f`. El anfitrión abre un puerto TCP configurable. El invitado se une por IP y puerto. Ambos confirman desde el mapa. El script `tools/pokemon-coliseo-directo.ps1` carga el guardado, el parche y los auxiliares de la Randomlocke desde el perfil. El Coliseo protege el equipo de aventura, el guardado y el firmware durante el modo de combate. Se conserva la capacidad 139 y la compatibilidad con los paquetes y semillas que ya existen.

Se verificaron los combates cruzados, la revancha, la reconexión tras corte, las megas y el rechazo de versiones, formatos y datos activos incompatibles. La prueba se realizó con dos procesos del motor en un ordenador. Pasaron 251 pruebas habituales de Rust, seis optativas y cinco CTest. Siguiente paso del Coliseo. Usar el mismo binario y perfiles aislados en dos ordenadores. Probar primero por LAN y después entre dos redes, registrar la salida y comparar las huellas de los guardados antes y después. El motor requiere tablas de combate compatibles, incluso con semillas distintas. [Pruebas](TESTS.md#coliseo-directo-por-ip-y-puerto) · [Comandos](BUILD.md#coliseo-directo-por-ip-y-puerto)

### 07/12/2026 · Candidata privada de QA

Runtime `2aa6f0a`, capacidad 139. Launcher `da2ab1a` permite activar el primer paquete desde la interfaz, además del Coliseo de `3583c92`. El archivo [BETA_TESTERS.md](BETA_TESTERS.md) registra el alcance P0/P1/P2, los errores pendientes y la instalación. La beta sigue en validación.

Las alternativas se añaden al banco de evoluciones al abrir el G5RP en ambas ediciones españolas. Las filas originales, las semillas y los guardados se conservan. Se cubrieron 26 replays de evolución con los dos bancos comprobados, incluidos Lickitung, Poipole con y sin Pulso Dragón, Spritzee sin objeto y Kadabra y Boldore sin Cordón Unión en Caos 24. Las semillas Caos 24 y 70 reproducen los hashes conocidos para ambas ROM. Se confirmó el resultado del primer rival en las cuatro combinaciones. Negro 2 con Caos 24 y Blanco 2 con Caos 70 guardaron y se reabrieron en el Centro Pokémon con la candidata. Se verificó el doble cruzado de semilla 24 en un PC. El ZIP extraído activó ambos paquetes desde la interfaz en un perfil sin base. En Negro 2 generó y abrió `beta-privada-ui-139` con el binario incluido. En Blanco 2 queda repetir la misma creación y arranque con el paquete ya activo. Desde el launcher se actualizó Negro 2, se probó abrir la Randomlocke como anfitrión e invitado y se negoció el enlace con Blanco 2 por bucle local. [Pruebas](TESTS.md#candidata-privada-de-gen5-expansion)

Siguiente acción de aceptación. Retomar Negro 2 Caos 24 desde `beta-privada/primera-medalla-b2-caos24` y continuar hacia Ciudad Hormigón. El usuario obtuvo la Medalla Base durante una partida normal de QA y el lector confirmó el bit y los CRC en ambos bancos. La copia de Blanco 2 Caos 70 de `beta-privada/ruta19-real` ya pasó el tutorial de Bel y guardó en Ruta 19. Puede seguir desde allí hasta la primera medalla. Completar los otros dos perfiles con sus semillas y conservar los guardados de cada hito. Encadenar las siguientes medallas, Equipo Plasma, Liga y postgame en cada edición. Probar el Coliseo desde la candidata en un segundo ordenador por LAN y por Internet. Revisar la entrega del tutor a Poipole y seguir las combinaciones P1 de combate y formas. [Workflow](PLAN_EXPANSION.md#preparación-de-la-beta-privada)


### 07/12/2026 · Regalos y premios de entrenadores

Launcher `dc5e732`, Gen5 139. La opción de regalos estaba deshabilitada en el catálogo, aunque Caos ya intentaba activarla. El algoritmo `wl-rand-gen5-8` sortea las entregas fijas verificadas en la ROM española. El guardia de Ruta 19 entregó el Disco Bicho en ambas ediciones y la bolsa conserva una unidad en los dos bancos. El Mapa y Vuelo conservan sus IDs de guion. El checkpoint original de la Medalla Base de Negro 2 conserva su SHA-256. Los premios calculados y los intercambios especiales quedan como tareas separadas. [Pruebas](TESTS.md#regalos-y-premios-de-entrenadores)

### 07/12/2026 · Beta 1 publicada en GitHub

Prerelease pública de descarga manual para Windows x64 autorizada por el usuario. Gen5 139, runtime `2aa6f0a` y launcher `dc5e732`. El ZIP contiene los dos ejecutables comprobados, instrucciones, licencias y versiones. Los usuarios aportan su ROM española y el G5RP local de su edición con sus auxiliares. La etiqueta apunta a la base pública `ac4aa3f`. Los commits de desarrollo siguen en local. [Prerelease y descargas](https://github.com/hernandezmarkel/wii-launcher/releases/tag/gen5-expansion-1.0-beta.1)

Se comprobó la integridad del ZIP y que la descarga pública devolvía HTTP 200. GitHub confirmó el SHA-256 `3019d65071143c891d5f41ba353c8df4b6c701b02fe4c8537faed09aa70fc2b3`. La prueba de campaña continúa desde la primera medalla de Negro 2 y desde Ruta 19 de Blanco 2. Falta validar el Coliseo entre dos ordenadores, primero por LAN y después entre dos redes.

### 07/12/2026 · La Beta 1 no encuentra el compilador

Launcher `66dfe01`, runtime de la Beta 1 sin cambios. Con el ZIP público y sin GCC en PATH, Gen5 devuelve `could not run gcc: program not found` en la respuesta JSON de instalación. El registro del launcher estaba vacío porque solo recibía stderr y el adaptador descartaba el diagnóstico de esa respuesta. El launcher reutiliza ahora el MinGW-w64 instalado por Mario Party 9 cuando falta una ruta configurada y conserva el error de Gen5 en el log local. El mensaje de pantalla mantiene las rutas privadas fuera del diagnóstico copiable.

La compilación corregida queda en `Downloads/Gen5-Expansion-1.0-beta.1-corregida`. Se comprobó que la interfaz invoca Gen5 con el GCC reutilizado y pasaron los cinco CTest. [Pruebas](TESTS.md#compilación-de-la-beta-1-y-registro-de-errores)

Negro 2 terminó la actualización desde la interfaz y abrió el juego. Blanco 2 pasó una instalación limpia y la prueba de arranque. Las dos cachés quedaron en estado `ready`. La corrección se mantiene en local.

### 07/12/2026 · Actualización del launcher 1.1.0-beta.1 preparada

La versión 1.1.0-beta.1 supera tanto a la beta 8 del canal general como al launcher 1.0.0 del ZIP de Pokémon Gen5 Expansion. El manifiesto de actualización conserva las rutas admitidas por el actualizador anterior. Gen5 139 se reutiliza si ya está instalado. Para una instalación nueva se preparó el ZIP complementario del runtime con sus licencias.

Compilación Windows Release con el modo de pruebas desactivado y cinco CTest aprobados. En un feed de staging firmado con una clave de pruebas, un cliente con versión 1.0.0-beta.8 descargó el ejecutable candidato, lo aplicó y registró `health = ok`. El guardado de prueba, el manifiesto de semilla y el runtime conservaron sus hashes. El manifiesto también pasó la verificación desde 1.0.0 en el canal beta. El canal estable rechazó la actualización.

Los archivos preparados están en `build-pokemon/publicacion-1.1.0-beta.1`. El lanzamiento requiere autorización de publicación, CI en la etiqueta y aprobación del entorno de firma. Adjuntar `Gen5-Recomp-139-Windows-x64.zip` y `SHA256-Gen5.txt` al borrador generado por CI antes de publicar. [Flujo de publicación](../../updater/04-publicacion.md)

### 07/12/2026 · Relevo de correcciones de Beta 1

La ampliación de contenido queda en pausa durante las correcciones. [Inventario y evidencias](QA_BETA_1.md). Primer bloque de código del launcher, conservar el generador histórico e incorporar opciones explícitas de progresión y extras. Distinguir las pruebas de datos de los combates jugados. Se reutilizan las instalaciones de QA existentes y se prueban ambas ediciones españolas.

El bloque B1-01 ya modifica el campo de premios del entrenador con el algoritmo nuevo. Negro 2 superó las 20 semillas de datos y el control desactivado. La prueba de Blanco 2 usa la misma herramienta. Escenario jugable pendiente, vencer a un Pokémon Ranger con premio nativo y comparar bolsa y recarga del guardado aislado. [Detalles](QA_BETA_1.md#b1-01--premios-normales-después-de-un-combate)

### 08/12/2026 · Beta 2 local preparada

Launcher `f77c13b` (1.1.0-beta.2) y runtime `8f4d062`. Los cinco hallazgos de la Beta 1 quedan corregidos y medidos. [Estado y evidencias](QA_BETA_1.md#estado-al-cerrar-las-correcciones-08122026)

El trabajo de Codex sin commit ya estaba en `8b4fac7`, `ac7d1be`, `62b50ff` (launcher) y `64f380a`, `8f4d062` (Gen5); solo faltaba su auditor de textos, ahora incluido. Se añadió un suelo de potencia a la progresión de salvajes porque el postgame salía más débil que sin progresión. Rust 252 pruebas, CTest 5 de 5.

ZIP local `build-pokemon/beta2/Gen5-Expansion-1.0-beta.2-Windows-x64.zip` (SHA-256 en `SHA256.txt`), con `versiones.json` y el LEEME de la Beta 2. Se extrajo y se comprobaron las huellas y la versión de Gen5. No se ha hecho push, etiqueta ni release.

Siguiente acción: con autorización, publicar la Beta 2 (rama, etiqueta y prerelease). Antes conviene una partida jugada con progresión y extras activados hasta el primer rival y el primer líder en cada edición, y la prueba de GCC en el otro PC.

### 08/12/2026 · Cuatro cambios antes de publicar la Beta 2 (en curso)

Markel no autoriza aún la Beta 2. Pide cuatro cambios conservando todas las correcciones; el candidato `build-pokemon/beta2` (launcher `9dded0a`, Gen5 `8f4d062`) queda como control de regresión.

1. Nombres largos de movimiento: hecho. Gen5 `f9eeee2` y `b990546` ajustan por anchura dibujada cualquier línea que no cabe en su mapa de bits; el randomizador cambia «Tormenta de Diam» por «Torm. Diamantes» en partidas nuevas. [QA y atlas](QA_NOMBRES_MOVIMIENTOS.md)
2. Instalación automática de GCC: hecho con pruebas sintéticas. GCC 15.2 de nuwen.net con huella fijada en `%LOCALAPPDATA%\WiiLauncher\toolchains`, compartido entre ports, con descarga que continúa, progreso, cancelación y limpieza de restos. Falta la descarga real, que necesita el permiso de Markel. [Detalle](TOOLCHAIN_AUTOMATICA.md)
3. Encuentros dinámicos (estilo Añil): hecho en launcher `b8a5ae2` y Gen5 `688d1cc`; simulaciones 10 000 por fase en las dos ediciones. Reales: W2 112, B2 23 de 50 (atasco en combate, ver ENCUENTROS_DINAMICOS.md). Pendiente: B2 hasta 50 y tramo 2 desde `build-pokemon/qa-dinamicos/estado-tramo2/w2` para la persistencia del contador.
4. Creador con paridad de ZX 4.6.1: EN CURSO, SIN COMMIT y aún sin compilar. Hecho: enum `Option` y tabla `fields` con las pestañas de ZX (model.h, random.cpp), opciones nuevas opcionales, validación, `gen5_zx_algorithm` (`wl-rand-gen5-10`) en gen5.h, y `pokemon/random/src/gen5_zx.{h,cpp}` (estadísticas, curvas, tipos, evoluciones, datos de movimiento, ratio de captura y listas propias). Falta: añadir gen5_zx.cpp a CMake; en gen5.cpp tratar `wl-rand-gen5-10` como Beta 2 (`beta2`), copiar el catálogo y llamar a gen5_zx tras `load_all`; entrenadores, salvajes, sets, MT, tutores, intercambios, estáticos, tiendas y ajustes varios; arreglar `wild_names` en app/pokemon_random.cpp (Wild llega a 4) y las categorías nuevas; importador de ZX; PARIDAD_RANDOMIZADOR_ZX.md; comprobar que una configuración de Beta 2 da el mismo parche.

Sin push, merge ni release.

### 08/12/2026 · Continuación: GCC automático, creador ZX e importador

Launcher `f0353e3`, `cf3f80e`, `f447005`, `a664bc1`, `4482019` sobre `4bdffd3`. Gen5 sigue en `688d1cc`.

1. Espacio: solo se borraron temporales y compilaciones regenerables. El compilador de Mario Party 9 se reutiliza para compilar el launcher.
2. GCC automático: implementado, compilado y probado con la descarga real autorizada (`mingw-20.0.exe` de nuwen.net, SHA-256 comprobado). «Instalar» instala primero GCC si falta. Hay comprobación de espacio y tres intentos que continúan la descarga. [Detalle](TOOLCHAIN_AUTOMATICA.md)
3. Creador ZX: nueve pestañas con los grupos de ZX 4.6.1, dependencias, modos sin soporte marcados y búsqueda. Generador `wl-rand-gen5-10` para salvajes, entrenadores, iniciales, MT, tutores, objetos y ajustes varios. Las configuraciones de Beta 2 dan el mismo parche que `4bdffd3` (byte a byte, tres presets en las dos ediciones y seis JSON). [Paridad opción por opción](PARIDAD_RANDOMIZADOR_ZX.md)
4. Importador de ajustes de ZX 4.6.1 (cadena o `.rnqs`) con lista de lo no importado. CTest 6 de 6.
5. Encuentros dinámicos: compatibles con «Sin legendarios» y «Potencia similar»; la validación rechaza los modos por hueco, zona, atrápalos a todos y zonas por tipo. Formas y megas salvajes sin implementar. [Estado](ENCUENTROS_DINAMICOS.md#estado-a-2026-12-08-candidata-beta-2)

Pruebas: solo las mínimas pedidas (compila, CTest, una generación por grupo de opciones, regresión de Beta 2, arranque del launcher). Nada de esto está verificado por beta testers.

Candidata local: `build-pokemon/beta2-candidata-2/Gen5-Expansion-1.0-beta.2-candidata-2-Windows-x64.zip` (SHA-256 `d8464c8b…f814c` en `SHA256.txt`), launcher 1.1.0-beta.2 `4482019` y Gen5 `688d1cc`. Se extrajo, las huellas coinciden con `versiones.json` y el launcher arrancó en un perfil aislado. [Instrucciones](BETA_TESTERS.md#beta-2-candidata-2-08122026)

Siguiente acción: probar la candidata con testers. Publicarla necesita la autorización de Markel.

### 08/12/2026 · Estáticos, intercambios y .rnqs (candidata 3)

Markel probó la instalación automática de GCC (funciona) y pidió estáticos, regalos, intercambios y archivos .rnqs. Launcher `5339aa8`.

- Estáticos: `find_statics` reconoce en los scripts los comandos de combate, regalo, huevo y fósil por su forma completa; salen 42 encuentros en cada edición española, los mismos sitios que usa ZX para la versión estadounidense. Gritos (0xAB) y comprobaciones de equipo (0x114) se enlazan: en el mismo script, y en cualquiera para los legendarios.
- Intercambios: a/1/6/3, 31 ofertas de 108 bytes (pokebw2 `FieldTradeOfferData`); la 25 en Negro 2 y la 24 en Blanco 2 no se usan. Motes y entrenadores en el banco 37 de a/0/0/2; los diálogos con la especie pedida se detectan por los dos nombres en un mismo mensaje.
- .rnqs: `export_zx_settings` escribe la cadena 322 y el archivo; el creador abre, guarda y copia. Prueba de ida y vuelta en `wl_pokemon_tests`.
- Regresión: los presets de Beta 2 en las dos ediciones y `b2-custom.json` dan el mismo parche que `4bdffd3`. CTest 6 de 6. Generación sin errores con los tres modos de estáticos y los dos de intercambios en las dos ediciones.

Candidata: `build-pokemon/beta2-candidata-3/…candidata-3-Windows-x64.zip`, extraída en `Downloads` y abierta para Markel. El GCC de Mario Party 9 sigue apartado (`mingw.apartado-pruebas`); para compilar se renombra a `mingw` y se vuelve a apartar.

Siguiente acción: pruebas de Markel. Sin probar en partida todavía: ningún estático ni intercambio.
### 08/12/2026 · MT, tutores y Recogida (candidata 4)

Markel vio que no dejaba crear la Randomlocke y que seguían opciones desactivadas.

- Creación bloqueada: los encuentros dinámicos estaban activos junto a «Por zona», «Por hueco», «Atrápalos a todos» o «Zonas por tipo», que el generador rechaza. El creador ahora desactiva esos modos con la nota «no se combina con los encuentros dinámicos» y corrige solo una configuración que ya los tuviera (launcher `e6e7bec`).
- Gen5 `dab816d`: `romPatch` 3. Un rango del G5RP con el bit 63 del desplazamiento lleva bytes del ARM9 en la dirección de RAM de sus 32 bits bajos; se aplican al binario al cargarlo. Los overlays no lo necesitan: el juego los carga por el cartucho.
- Tablas del código (`pokemon/random/src/gen5_code.cpp`), localizadas en las dos ediciones españolas:
  - Lista de MT: 101 u16 en el ARM9 (Negro 2 0x02090C54, Blanco 2 0x02090C80), MT01–MT92, MO01–MO06, MT93–MT95. Se sortean las MT (las MO nunca); la descripción de cada MT en la Bolsa (banco 63) pasa a ser la de su movimiento (banco 402).
  - Tutores: overlay 36, 60 entradas de 12 bytes (movimiento, coste en PB, hueco) en cuatro grupos de 13, 15, 15 y 17. La palabra de compatibilidad 0x3C+4·i de la ficha corresponde al grupo {1, 3, 0, 2}[i], bit = posición en el grupo; la 0x38 son los tutores especiales (Voto ×3, definitivos ×3 y Cometa Draco).
  - Recogida: overlay 166, 29 u16 (11 raros y 18 comunes).
  - Los overlays van sin comprimir en el parche y su entrada de la tabla de overlays pierde la marca de compresión.
- Nuevas opciones con soporte: movimientos de MT y de tutores con sus opciones, tutores prefiriendo el tipo, coherencia de tutores y nivel, Recogida y «sin objetos malos». El creador exige `romPatch` 3 para las MT y el manifest de la partida lo pide (`"romPatch": 3`).
- Corregido: los bancos de texto que cambian de tamaño (motes y diálogos de intercambios, descripciones de MT) se escribían en su sitio y podían pisar el banco siguiente. Ahora, si alguno cambia de tamaño, se escribe el NARC entero.
- Pruebas: regresión byte a byte de los tres presets de Beta 2 en las dos ediciones y `b2-custom.json` frente al generador anterior; generación con todas las opciones nuevas en las dos ediciones; overlays parcheados idénticos al original salvo las tablas; arranque de Blanco 2 con el parche hasta el mapa y el menú X, y lectura en RAM de la lista de MT sorteada.

Siguen sin soporte: «uniforme, historia principal», los ajustes que cambian el código del juego (texto instantáneo, tabla de tipos moderna, Pokédex Nacional, correr sin deportivas, modo difícil, música de PS bajos) y «Equilibrar precios» (decisión de Markel).

### 08/12/2026 · MO fijas y activación de la expansión (candidata 5)

Markel: «cuando activo la expansión no me deja crear» y «el .g5rp al activar la expansión dice que no es compatible».

- Causa: el launcher de Markel no tenía expansión activa. La copia de `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion` que veían las sesiones de Claude está en la carpeta virtualizada de la app de Claude (`%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache\Local\WiiLauncher`), que un launcher abierto desde el Explorador no ve. Sin paquete activo, el creador bloqueaba «Crear» con el mensaje del motor Randomlocke.
- El error «no compatible» se reproduce al reelegir el paquete activo: entraba en la migración de objetos (`La migración requiere… tablas compatibles`). Ahora reelegir los mismos bytes no hace nada y devuelve éxito.
- Mensajes nuevos: el creador dice dónde activar la expansión, y el activador explica que hay que elegir el `expansion.g5rp` completo de la misma edición, no el parche de una partida.
- Paquete Gen5 139 de las dos ediciones (copia del QA `activar-inicial-cli`) en `Downloads\Paquete-expansion-Gen5-139\<edición>`, fuera de AppData. Activación probada con el CLI `activate-items` contra copias, y generación con la config ZX real de Markel con y sin expansión.
- MO: en modo ZX los objetos 420–425 dejan de ser elegibles (`eligible_item`): no salen en suelo, tiendas, premios, objetos de entrenador ni Recogida, y una MO original no se sustituye. Los regalos de MO ya no se tocaban (bolsillo 2). Los presets de Beta 2 dan el mismo SHA (comprobado con Equilibrado + expansión).
- Candidata 5: launcher `2bb6e32`, mismo Gen5 `dab816d`. ZIP en `build-pokemon/beta2-candidata-5`, extraído en `Downloads`.
