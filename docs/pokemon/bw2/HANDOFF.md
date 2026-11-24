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
