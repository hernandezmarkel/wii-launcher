# Compilación local

Desde la raíz del worktree, el entorno existente activa MinGW 15.2, CMake 4.4.3, Ninja y zlib. El override de SDL3 apunta a una copia local del mismo tag fijado por el launcher.

```powershell
. .\tools\entorno-mods.ps1
$sdl = 'C:/Users/herna/Documents/GitHub/mp9-recomp/build/launcher/_deps/sdl3-src'
$fonts = 'C:/Users/herna/Documents/GitHub/wii-launcher/build-beta7/fuentes-origen'
cmake -S . -B build-pokemon -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_POKEMON_DEV=OFF "-DFETCHCONTENT_SOURCE_DIR_SDL3=$sdl" "-DWL_INTER_DIR=$fonts"
cmake --build build-pokemon --parallel 5
ctest --test-dir build-pokemon --output-on-failure
```

El ejecutable es `build-pokemon/wii-launcher.exe`. Abre Pokémon desde la barra lateral o con `--pokemon`. Sin checkout local de SDL3, omitir su override para usar la versión y el hash de CMake. Inter es opcional para compilar. El build compila el launcher y sus pruebas.

## Demostración y QA

```powershell
cmake -S . -B build-pokemon-dev -G Ninja -DCMAKE_BUILD_TYPE=Release -DWL_POKEMON_DEV=ON "-DFETCHCONTENT_SOURCE_DIR_SDL3=$sdl" "-DWL_INTER_DIR=$fonts"
cmake --build build-pokemon-dev --parallel 5
ctest --test-dir build-pokemon-dev --output-on-failure
.\tools\prueba-pokemon-ui.ps1
```

Ejecutar las dos suites CTest por separado. Las pruebas existentes de salas y mods comparten puertos y directorios temporales. Los PNG y BMP de smoke se guardan en una carpeta propia en `build-pokemon/qa/`, con datos locales y roaming aislados por proceso. El caso de ventana mínima usa `WL_POKEMON_QA_MIN_WINDOW` en la compilación de QA.

Para un recorrido interactivo, crear directorios de prueba y definir `WL_LOCALAPPDATA` y `WL_APPDATA` antes de abrir `build-pokemon-dev/wii-launcher.exe --pokemon-preview home`. Los accesos `library`, `edition`, `ds`, `new`, `saves`, `conflict`, `random`, `random-advanced`, `dual`, `dual-rules`, `dual-session`, `pvp` y `profile` abren vistas concretas. El proceso de prueba desactiva la consulta automática de actualizaciones y los escenarios se reinician al cerrarlo.
