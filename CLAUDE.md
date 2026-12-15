# wii-launcher (Erronka Ports / Wii Ports)

Launcher unificado de los ports de Wii: C++17, SDL3 + Dear ImGui, CMake/Ninja, MinGW g++ 15.2. Sin Roblox ni Blender: no hacen falta sus skills ni sus MCP.

## Carpetas
- `app/` UI · `core/` contrato · `adapters/` juegos · `updater/` · `mods/` · `account/` + `supabase/` (cuentas)
- `tests/` (`tests.cpp`, `updater_tests.cpp`, `mods_tests.cpp`, `account_tests.cpp`, `e2e/*.ps1`)
- `tools/` scripts de CI y empaquetado · `packaging/` instaladores · `docs/<área>/` diseño y estado
- No hay `tasks/`: el estado vive en `docs/mods/estado_y_bloqueos.md`, `docs/account-sync/NEXT_STEPS.md` y los PR.

## Compilar y validar
Usa una carpeta propia (`build-<tema>`), nunca `build/` ni `dist/` (los usan otros hilos).
```
cmake -S . -B build-x -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_INTER_DIR=$PWD/_fonts
cmake --build build-x
./build-x/wl_tests.exe ; ./build-x/wl_account_tests.exe
bash tools/comprobar-publicable.sh
```
Configurar tarda 2-4 min; `-DWL_BUILD_APP=OFF` si solo hacen falta tests. E2E: `tests/e2e/staging-e2e.ps1`. Lo mismo que CI: `.github/workflows/ci.yml`.

## Reglas
- Ramas `claude-markel/...` desde `origin/main`; no fusionar en `main`, ni push de etiquetas, ni publicar releases sin Markel.
- Hay worktrees de Codex en `~/.codex/worktrees/` y `../wii-launcher-*`: no edites su rama.
- Claves de firma fuera del repo (`%USERPROFILE%\.wii-launcher-claves`). Nada en `%APPDATA%`/`%LOCALAPPDATA%`.
- Versión en `CMakeLists.txt` + sección exacta en `CHANGELOG.md`.
