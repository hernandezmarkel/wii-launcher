# Handoff — 24/11/2026
Agente: Claude (Claude Code)
Rama/worktree: `claude-markel/pokemon-bw2-port` en `Documents\GitHub\wii-launcher-pokemon` (worktree del repo wii-launcher)
HEAD al checkpoint: ver `git log -1`; commit funcional `3db889c`
Upstream fijado: `danicenador/gen5-recomp` `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`, clon en `Documents\GitHub\gen5-recomp` sin cambios locales
Último commit funcional verificado: `3db889c` (adapter real + pruebas, ctest 4/4)
Etapa / fase / ticket / estado: PORT / F1 + F5 / P-F1-ROM BLOCKED, P-F5-ADAPTER DOING
Contrato UI: [CONTRATO_UI_PORT.md](CONTRATO_UI_PORT.md) v1 + cambios mínimos de [DECISIONS](DECISIONS.md) D05–D07
Adapter: REAL (implementado), UNVERIFIED con gen5 real y ROM
Siguiente agente / propiedad: un único escritor en esta rama. Archivos del port: `pokemon/src/gen5.cpp`, `pokemon/include/wl/pokemon/gen5.h`, `tests/*gen5*`, `docs/pokemon/bw2/*`. No tocar la UI de Sol salvo el cableado de `app/pokemon_library.cpp`.

## Objetivo actual
Verificar con las ROM del usuario la inspección, instalación y arranque de Blanco 2 y Negro 2 desde el launcher.

## Hecho y evidencias
- Toolchain: Rust 1.100.0 local en `%LOCALAPPDATA%\Gen5Toolchain`, MinGW 15.2 del toolchain de MP9 — [BUILD](BUILD.md).
- `cargo build --release --locked` de gen5: exit 0, 231 s en frío — log `%LOCALAPPDATA%\Gen5Toolchain\logs\build-release.log`.
- `cargo test --release --locked -- --test-threads=1`: 172 PASS, 6 ignorados (requieren ROM inglesa) — `test-release.log`.
- Adapter `Gen5Adapter` — `pokemon/src/gen5.cpp` — `wl_pokemon_gen5_tests` contra `fake_gen5` PASS (protocolo, snapshot, inspección, edición distinta, ROM inválida, español experimental, cancelación, fallo sin filtrar rutas, Unicode y espacios, update, guardado por perfil intacto).
- Regresión del launcher: `ctest --test-dir build-pokemon` 4/4 PASS.

## En curso
- Esperando respuesta del usuario sobre el origen de las ROM (pregunta en el hilo del proyecto).
- Sin cambios sin comitear salvo los documentos de relevo de este checkpoint (se comitean a continuación).

## Reproducción exacta
- Entorno: `. .\tools\entorno-gen5.ps1` (define RUSTUP_HOME, CARGO_HOME, PATH, `WL_GEN5_EXE`, `WL_GEN5_CC`).
- gen5: `cd $env:GEN5_SRC; cargo build --release --locked`.
- Launcher: ver [BUILD](BUILD.md); `.\build-pokemon\wii-launcher.exe --pokemon` con `WL_GEN5_EXE` definido.
- Pruebas: `ctest --test-dir build-pokemon --output-on-failure`.

## Pruebas
- PASS: A01, U01 (contrato con gen5 sintético).
- BLOCKED: A02–A06, G01–G07, L01, S01–S04, I01 (falta confirmación de ROM).
- NOT RUN: resto de la matriz.

## Siguiente acción exacta
1. Si el usuario confirma: `gen5 inspect <rom> --json` para cada ROM y anotar código, CRC32 y `support` en TESTS.
2. Instalar cada edición desde el launcher en un perfil aislado (`WL_LOCALAPPDATA`/`WL_APPDATA` temporales), medir duración y tamaño.
3. `gen5 boot <install> <frames> <dir>` headless por edición y comprobar título e introducción (G01).

## Riesgos y límites
- Las ROM españolas son `experimental` upstream: posibles diferencias de overlays o de detección de funciones; el observador de opciones de `hle.rs` está limitado a la versión inglesa.
- No hay empaquetado del runtime en el ZIP del launcher todavía: el adapter busca `pokemon\gen5\gen5.exe` junto al exe o `%LOCALAPPDATA%\WiiLauncher\pokemon\runtime`.
- El lanzamiento de un juego con el launcher abierto no se detiene al cerrar el launcher (a propósito).

## Qué NO debe hacerse
- No copiar ROMs, `.gen5-cache`, `game.dll`, C generado ni guardados a Git, CI, releases ni Supabase.
- No push, merge ni release sin autorización del usuario.
- No implementar randomizador, expansión, Dualocke ni otras ediciones.
- No relajar la comprobación de CRC de los checkpoints ni editar flags para avanzar.
