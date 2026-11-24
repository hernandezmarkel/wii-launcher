# Compilación local

Ejecutar desde la raíz del worktree en PowerShell. El entorno existente activa MinGW, CMake, Ninja y zlib. El override de SDL usa una copia local del mismo tag ya instalado.

```powershell
. .\tools\entorno-mods.ps1
cmake -S . -B build-pokemon -G Ninja -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_SDL3=C:/Users/herna/Documents/GitHub/mp9-recomp/build/launcher/_deps/sdl3-src -DWL_INTER_DIR=C:/Users/herna/Documents/GitHub/wii-launcher/build-beta7/fuentes-origen
cmake --build build-pokemon --parallel 5
ctest --test-dir build-pokemon --output-on-failure
```

Sin checkout local de SDL, omitir `FETCHCONTENT_SOURCE_DIR_SDL3` para usar la versión y el hash fijados por el launcher. Inter es opcional para compilar. El proceso compila el launcher y sus pruebas sin compilar juegos.
