# AGENTS.md (Codex)

Launcher de ports de Wii en C++17 (SDL3, ImGui, CMake/Ninja, MinGW). Lee `CLAUDE.md` para carpetas y reglas.

- Toca solo los archivos que nombre la tarea. Nada en `build/`, `dist/`, `%APPDATA%` ni `%LOCALAPPDATA%`.
- Compila en `build-<tema>` y pasa `wl_tests.exe` y `wl_account_tests.exe` antes de dar algo por hecho.
- No hagas push a `main`, ni etiquetas, ni releases.
- Al acabar: qué cambiaste, archivos, resultado de los tests. Máximo 15 líneas.
