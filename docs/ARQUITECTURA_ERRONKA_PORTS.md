# Arquitectura de Erronka Ports

09/12/2026. Erronka Ports es el launcher que antes se llamaba WiiLauncher. Reúne Mario Party 9, Wii Party, Mario Kart Wii (en preparación), Pokémon Blanco 2 / Negro 2 y los ports que vengan. Commits: launcher `1ccfebd`, `ec945a0` y siguientes (rama `claude-markel/pokemon-bw2-randomizer`); Gen5 `6ab34cf`, `82fee6f` y `ffd4f44` (rama `claude-markel/parche-rom` de gen5-recomp).

El repositorio de GitHub sigue llamándose `wii-launcher` y las URL públicas no cambian (ver [Compatibilidad](#compatibilidad-y-lo-que-no-cambia)).

## Antes y ahora

| | Beta 2 (WiiLauncher) | Erronka Ports |
|---|---|---|
| Ejecutables que ve el usuario | `wii-launcher.exe` y `pokemon\gen5\gen5.exe` | Solo `erronka-ports.exe` |
| Runtime de Pokémon | `gen5.exe` aparte, con su propia versión | Gen5 enlazado como biblioteca estática dentro de `erronka-ports.exe` |
| Proceso del juego Pokémon | `gen5.exe run …` | `erronka-ports.exe --runtime gen5 run …` (otro proceso del mismo exe) |
| Wii Party / MP9 | `bin\wiiparty.exe`, `bin\mp9.exe` de cada instalación | Igual |
| Datos | `%LOCALAPPDATA%\WiiLauncher`, `%APPDATA%\WiiLauncher` | **Igual, sin mover nada** |
| Updater | Manifiesto firmado, aplicador con diario y vuelta atrás | El mismo formato, más el puente desde la Beta 2 |

## Integración de Gen5: opciones estudiadas

| Opción | Qué es | Resultado |
|---|---|---|
| A · Gen5 como biblioteca dentro del launcher, juego en otro proceso del mismo exe | `libgen5.a` (Rust, `cargo rustc --crate-type staticlib`) enlazada con MinGW; `gen5_main` como punto de entrada | **Elegida.** Un solo exe y aislamiento por proceso |
| B · Gen5 dentro del proceso del launcher | Llamar al runtime en un hilo | Descartada: un fallo del juego cerraría el launcher |
| C · `gen5.exe` incrustado como recurso y extraído al arrancar | Un exe que suelta otro | Descartada: sigue habiendo un segundo exe, que el antivirus mira con lupa, y duplica espacio |
| D · Seguir con `gen5.exe` aparte gestionado por el updater | Como la Beta 2 | Descartada: el usuario seguía viendo y manteniendo dos versiones |

Límites medidos de la opción A:

- Rust (`x86_64-pc-windows-gnu`) y el launcher (MinGW g++ 15.2, msvcrt) usan el mismo ABI de C. El enlace necesita `windows.0.52.0` (lo trae `CARGO_HOME`), `ntdll`, `userenv`, `ws2_32`, `dbghelp` y `synchronization`.
- El exe pasa de unos 10 MB a unos 24 MB.
- El exe es de subsistema GUI. Las herramientas de consola que lanza Gen5 (gcc) necesitan `CREATE_NO_WINDOW`; sin eso, `main.c` fallaba sin mensaje (gen5 `ffd4f44`).
- **El `game.dll` de cada instalación sigue existiendo y no puede ir dentro del exe**: se compila en el equipo del jugador a partir de su ROM (no se puede distribuir). Es un componente interno, no un ejecutable que el usuario gestione: vive en `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\<edición>\<CRC>\` y lo reconstruye el launcher cuando cambia el runtime.

## Procesos

```
erronka-ports.exe                      interfaz (SDL3 + ImGui), updater, cuentas, salas, mods
 ├─ erronka-ports.exe --runtime gen5 …  Gen5: instalar/actualizar/compilar, o jugar (supervisor)
 │   ├─ gcc.exe (MinGW compartido)      compila game.dll al instalar o actualizar
 │   └─ erronka-ports.exe --runtime gen5 … (proceso del juego, relanzado por el supervisor con `self_command`)
 ├─ bin\wiiparty.exe / bin\mp9.exe      ports de wii_recomp, cada uno en su instalación
 └─ updates\aplicador.exe               copia temporal del exe para aplicar una actualización
```

Si el juego se cuelga o se cierra con error, el launcher sigue abierto y muestra el informe (`pokemon_library.cpp`). El supervisor de Gen5 se relanza a sí mismo con el prefijo `--runtime gen5` (`gen5::self_command`), así el reinicio suave y la depuración no dependen de un `gen5.exe`.

## Adaptadores

Cada port tiene un adaptador interno; la interfaz no sabe cómo se instala ni se lanza cada juego.

| Port | Adaptador | Detección | Lanzamiento |
|---|---|---|---|
| Wii Party | `adapters/wiiparty_adapter.cpp` (`RecompAdapter`) | `%LOCALAPPDATA%\WiiPartyOnline`: exe, `.launcher-revision`, `boot.bin` del disco | `bin\wiiparty.exe` |
| Mario Party 9 | `adapters/mp9_adapter.cpp` | `%LOCALAPPDATA%\MarioParty9Online` | `bin\mp9.exe` |
| Mario Kart Wii | `adapters/mkwii_adapter.cpp` | `%LOCALAPPDATA%\MKWiiLAN` | En preparación |
| Pokémon B2/W2 | `pokemon/src/gen5.cpp` (`Gen5Config`) | registros `.install` en `pokemon\cache` | `erronka-ports.exe --runtime gen5` (o `WL_GEN5_EXE` en desarrollo) |

`Gen5Config::gen5_args` lleva el prefijo del runtime; con un `gen5.exe` de desarrollo queda vacío. `Gen5Config::prepare_random` llama a la migración de «Mejores movimientos» antes de jugar ([MIGRACION_MOVIMIENTOS_ENTRENADORES](pokemon/bw2/MIGRACION_MOVIMIENTOS_ENTRENADORES.md)).

Un port nuevo necesita: un manifiesto en `manifests/` (`install_folder`, `executable`, `disc_ids`…), un adaptador (`RecompAdapter` si es de wii_recomp) y, si su runtime es una biblioteca, un modo `--runtime <nombre>` como el de Gen5.

## Componentes internos

| Componente | Dónde | Quién lo gestiona |
|---|---|---|
| `erronka-ports.exe` | Carpeta de instalación | Updater |
| `manifests\*.toml`, `fonts\*.ttf`, `LEEME.txt`, `LICENCIAS.txt`, `CHANGELOG.md` | Carpeta de instalación | Updater |
| `game.dll` y recompilación de cada edición | `%LOCALAPPDATA%\WiiLauncher\pokemon\cache\…` | Gen5 (al instalar o cambiar de runtime) |
| Expansión (generaciones `boundless-<huella>`) | `pokemon\cache\expansion` | Instalador de la expansión |
| GCC/MinGW compartido | `%LOCALAPPDATA%\WiiLauncher\toolchains\mingw-<versión>` | `GccToolchain`; si no está, reutiliza el de MP9 |
| Partidas | `%APPDATA%\WiiLauncher\pokemon\saves` | Nunca las toca el updater |

**Dependencias compartidas.** GCC se busca en este orden: `WL_GEN5_CC`, una `mingw\bin\gcc.exe` junto al runtime, el GCC que instala el launcher (`toolchains\mingw-<versión>`, una carpeta por versión, así conviven varias), el de MP9 (`MarioParty9Online\build\deps\toolchain\mingw`) y MSYS2. No se descarga un segundo GCC si ya hay uno válido.

**Editor de partidas «PKHeX».** Va dentro del mismo exe (`wl_pokemon_savedit`, `app/pokemon_pkhex.cpp`): no hay
`PKHeX.exe` ni .NET. Lee el catálogo de cada partida desde la ROM de la caché y la carpeta `random/` de la partida, y
deja sus copias en `saves\<edición>\<partida>\copias-pkhex`. Antes de escribir comprueba que no haya un proceso
`--runtime gen5 … run`. Ver [INTEGRACION_PKHEX](pokemon/bw2/INTEGRACION_PKHEX.md).

## Updater

Igual que en la Beta 2 (manifiesto formato 1, firma Ed25519 con la clave de producción, aplicador con diario y señal de salud):

- Solo se descargan los archivos cuyo SHA-256 cambia. Cambiar `erronka-ports.exe` no obliga a recompilar los juegos: cada caché guarda en `build.json` la versión de Gen5 que la compiló (`0.1.0+<commit>`). Si el commit de Gen5 no cambia, la instalación sigue «lista». Si cambia, «actualizar» vuelve a generar el C, pero solo reescribe los archivos cuyo contenido cambia y solo recompila sus objetos.
- Recuperación: descarga cortada (reanuda), archivo dañado (se rechaza por SHA-256), firma mala (se rechaza el manifiesto), poco espacio (se comprueba antes), exe nuevo que no arranca (el aplicador vuelve atrás en 60 s), corte a mitad (el diario se deshace al abrir).
- **Nombre del exe.** En el manifiesto la ruta `wii-launcher.exe` significa siempre «el ejecutable principal», porque el updater de la Beta 2 solo acepta esa ruta. El updater nuevo la escribe como `erronka-ports.exe` (`installed_file`) y pasa `--exe` al aplicador para el diario y la vuelta atrás. `wl_release pack` empaqueta `erronka-ports.exe` con esa ruta.
- Sin rebajas: el updater solo instala versiones mayores que la actual (`highest_seen`).

## Transición desde la Beta 2

El updater de la Beta 2 no se puede cambiar: es el que el usuario tiene instalado. Lo que hace es escribir el binario nuevo como `wii-launcher.exe`, arrancarlo con `--post-update <diario>` y esperar `health = ok` 60 s.

1. El binario de Erronka Ports, cuando se ejecuta con el nombre `wii-launcher.exe`, hace de **puente** (`updater/src/legacy.cpp`): copia su propio contenido como `erronka-ports.exe` (comprobando la huella), lo arranca con los mismos argumentos y espera a que Erronka Ports escriba la señal de salud en el diario. El aplicador antiguo da la actualización por buena.
2. Si Erronka Ports no arranca, el puente quita el `erronka-ports.exe` que colocó y sale con error: el aplicador antiguo restaura la Beta 2. La Beta 2 avisa y no reintenta sola (solo instala si el usuario pulsa Instalar), así que no hay bucle.
3. Ya arrancado, Erronka Ports redirige los accesos directos del usuario que apuntaban a `wii-launcher.exe` (escritorio, menú Inicio, anclados a la barra de tareas) y borra `wii-launcher.exe` cuando ningún proceso lo usa y no hay actualización en curso. Si algún acceso directo no se puede cambiar (p. ej. el escritorio público sin permisos), conserva `wii-launcher.exe` para no dejarlo roto: seguirá funcionando como puente.
4. Si alguien abre un `wii-launcher.exe` viejo junto a un `erronka-ports.exe` existente, el puente no lo sustituye: arranca el que hay (sin rebaja).
5. El `pokemon\gen5\gen5.exe` de la Beta 2 deja de usarse. No se borra automáticamente (lo hace la limpieza normal de la carpeta de Pokémon cuando se confirma que la caché nueva funciona).

No hace falta ningún paso manual. Si el puente no puede escribir en la carpeta (permisos), sigue funcionando como launcher completo con el nombre antiguo y lo anota en `updater.log`.

Probado sobre copias aisladas: `tests/e2e/transicion-erronka.ps1`, 19 de 19 ([TESTS](pokemon/bw2/TESTS.md#transición-a-erronka-ports)).

## Compatibilidad y lo que no cambia

- Carpetas de datos: `%LOCALAPPDATA%\WiiLauncher` y `%APPDATA%\WiiLauncher`. Se mantiene el nombre para no mover partidas, ROM, instalaciones, configuraciones, mods, expansiones ni GCC.
- `kAppId` del updater (`wii-launcher`), repositorio y URL de las Releases: sin cambios. Cambiar el nombre del repositorio en GitHub lo decide Markel (GitHub redirige las URL antiguas, pero hay que comprobar el feed antes).
- Instalaciones de Wii Party y MP9: las mismas carpetas, online, mods, sesión y salas.
- Coliseo y combates privados: mismo runtime, mismos argumentos.

## Compilar

Ver [BUILD](pokemon/bw2/BUILD.md#erronka-ports). En resumen: `cargo rustc --release --locked --lib --crate-type staticlib --target-dir target/embed` en gen5-recomp y `-DWL_GEN5_STATICLIB=<ruta>\libgen5.a` en CMake. Sin esa opción sale un `erronka-ports.exe` que usa un `gen5.exe` externo (desarrollo).

## Próximos juegos

Un port de wii_recomp solo necesita manifiesto y adaptador. Un runtime nuevo en Rust o C puede seguir el patrón de Gen5: biblioteca estática con un `xxx_main`, modo `--runtime xxx` en `main.cpp` y adaptador que lance el propio exe con ese prefijo. Así sigue habiendo un solo exe y cada juego corre en su proceso.
