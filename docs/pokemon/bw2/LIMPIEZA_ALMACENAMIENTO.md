# Limpieza del almacenamiento · 08/12/2026

Hecha tras publicar la Beta 2 de Gen5 Expansion, con el disco C: lleno. A partir de ahora el beta testing lo hacen Markel y su equipo, así que la QA automática antigua ya no hace falta. Solo se borraron archivos regenerables. No se tocó ninguna ROM original, partida real, semilla, código, documentación, credencial, clave de firma ni archivo personal. No se vació la papelera, no se desinstaló nada y no se usó `git clean`, `git reset` ni `git gc`.

## Resultado

| | C: (único disco) |
| --- | --- |
| Libre antes | 0 GB (0 bytes) |
| Libre después | 131,4 GB |
| Recuperado | 131,4 GB |

## Por categoría

Todo en `wii-launcher-pokemon/build-pokemon`. Lista completa de lo borrado (350 640 entradas, categoría, bytes y ruta) en `build-pokemon/limpieza-20261208-borrados.tsv`.

| Categoría | Qué se borró | Tamaño |
| --- | --- | --- |
| Parches de QA (`.g5rp`) | Copias de paquetes de expansión (`expansion.g5rp`) y parches de cada caso o lote ya ejecutado (`fixture.g5rp`, `semilla-*.g5rp`, bases de relevo). Se regeneran con `wl_pokemon_rand expand` o el ejecutor. Se conservaron sus auxiliares pequeños (`.habilidades`, `.objetos`, `.paletas`, `.json`, `.txt`) y todo lo que está bajo carpetas `paquete` o `aleatorio`. | 48,0 GB |
| Instalaciones de QA | 42 instalaciones Gen5 recompiladas (`cache-*` de cada lote, `formas-equipadas/cache-gen5-137-*`, `intercambio-evolutivo/cache-*`, `cache-diag`, `alcremie/ui-qa`, la de la raíz de `qa-auditoria-combate`). Cada una tenía una copia de la ROM, código C generado y su compilación. Se regeneran con `gen5 update <caché> --cc=<gcc>` a partir de la ROM original. | 45,4 GB |
| Capturas de replays (`.png`, `.bmp`) | Fotogramas de las tandas de QA ya cerradas. | 36,8 GB |
| Trazas | `report.txt`, `report.txt.gz`, `runtime.log` y logs de más de 5 MB. | 5,4 GB |
| Runtimes antiguos | Los `gen5*.exe` sueltos de `qa-auditoria-combate` (versiones superadas; se recompilan desde git). | ~1 GB |
| Candidatas superadas | `beta2-candidata-2` a `beta2-candidata-5`. | 0,2 GB |

## Conservado a propósito

| Qué | Motivo |
| --- | --- |
| `build-pokemon/beta2` y `publicacion-gen5-beta.2` | Beta 2 publicada. |
| `build-pokemon/beta2-candidata-6` | Última candidata. |
| `build-pokemon/paquete-gen5-139-objetos-historia` | Paquete de expansión vigente (privado). |
| `qa-auditoria-combate/beta2-auditoria` | Evidencias de los hallazgos B1-01..05 de `QA_BETA_1.md`, aún abiertos. |
| `qa-auditoria-combate/beta-privada` completa | Contiene `partida-usuario-b2-caos24-…` y `primera-medalla-b2-caos24` (partida real de Markel) y el ZIP de la candidata privada. |
| `qa-auditoria-combate/campo/estados`, `save.bin`, planes, `.inputs`, `.touches` y scripts | Estados de partida para seguir desarrollando y trabajo propio de Claude y Codex. |
| `qa-auditoria-combate/cache-fase2` y `cache-mochila-tabla` | Una instalación por edición para `tools/campo` y para actualizar en incremental. |
| `qa-randomizer-relevo/bin` y `qa-randomizer-relevo/cache` | Ejecutables buenos del randomizador y caché base. |
| `qa-boundless` (11 GB) | ROM de Boundless Black 2 y recursos extraídos. Prohibido borrarlos. |
| `qa-dinamicos` y `qa-nombres` | Trabajo del 08/12 en encuentros dinámicos y nombres largos. |
| ROM originales en `Descargas` | Las cuatro `.nds` (Blanco 2, Negro 2 españolas, Negro 2 USA y Boundless) siguen en su sitio; las copias de `WiiLauncher\pokemon\cache` y `Gen5Toolchain\qa\cache` coinciden en SHA-1. |
| `%LOCALAPPDATA%\WiiLauncher\toolchains` (`mingw-20.0` y `downloads`) y el MinGW de `MarioParty9Online` | Instalación automática de GCC en curso. |
| `Gen5Toolchain` (`cargo`, `rustup`, `dl`, `expansion`, `qa\cache`, `qa\fixtures`, `qa\saves`) | Toolchain de Rust y fuentes fijadas de la expansión. |

## Pendiente (bloqueado por los permisos de borrado de este PC)

El filtro de seguridad de Claude bloqueó el resto de borrados a mitad de la limpieza. Quedan identificados, sin borrar:

| Qué | Tamaño aprox. | Por qué se puede borrar |
| --- | --- | --- |
| `%LOCALAPPDATA%\WiiLauncherBench` (en realidad dentro de `Packages\Claude_…\LocalCache`) | 4,0 GB | Instalación de banco de pruebas de MP9 del 17/11 con su propio toolchain y ccache; duplica `MarioParty9Online`. Sin partidas ni imágenes de disco. |
| `Gen5Toolchain\qa\g111-*`, `g112-*`, `boundless-curativos-170051`, `ui-objetos-164917` | 5,2 GB | Perfiles y cachés de QA del 03/12, superados. |
| `build-pokemon\pokemon-black-2` | 0,8 GB | Instalación de QA del 29/11. |
| `build-pokemon\publicacion-1.1.0-beta.1` y `wii-launcher-anterior.exe` | 0,1 GB | Paquete del launcher 1.1.0-beta.1, ya publicado en GitHub y superado. |

## Otras oportunidades (no tocadas)

- `Descargas` (38,8 GB): archivos `.7z` de ROMs junto a su carpeta extraída (unos 4,4 GB). Son las ROM originales, así que no se tocan sin tu visto bueno expreso. Office e ISOs son personales.
- `Documents\GitHub\mp9-recomp` (6,0 GB) y `wii-launcher` (5,5 GB): directorios de compilación de otros ports; se pueden reconstruir, pero se usan para compilar en incremental.
- `%LOCALAPPDATA%\Docker` (8,8 GB): disco de WSL de Docker, no es del launcher.

## Comprobaciones

- `git status` de los 19 repos antes de borrar: nada de lo borrado estaba versionado (`build-*/` está en `.gitignore`). Ramas, stashes, worktrees y commits intactos. Los cambios sin commit previos siguen ahí (`wii-launcher-pokemon`: `Probar launcher Pokemon.cmd`; `mp9-recomp`, `wiiparty-recomp`, `RNGDLE-Roblox`, `Roblox-Nigibis`).
- No se hicieron pruebas de jugabilidad.

## Por qué se llenó otra vez el disco

Entre el 03/12 y el 08/12 se volvieron a llenar 140 GB: cada lote de QA creaba su propia caché recompilada de las dos ediciones (2,3 GB), copiaba el paquete de expansión entero (~190 MB por edición) a cada carpeta de lote y guardaba fotogramas PNG sin comprimir.

## Medidas para que no vuelva a pasar

- Una sola instalación Gen5 por edición para QA (`cache-fase2`), actualizada con `gen5 update` en incremental; no crear `cache-<lote>` nuevas.
- Apuntar al paquete de expansión vigente en lugar de copiarlo a cada lote.
- Al cerrar una tanda: borrar `fixture.g5rp`, `report.txt` y capturas (o `tools/limpieza/pngz.py`).
- Solo la última candidata y la versión publicada en `build-pokemon`; borrar `beta*-candidata-N` anteriores al crear una nueva.
- Comprobar el espacio libre antes de compilar o lanzar una tanda (parar por debajo de 20 GB).
- El beta testing lo hace ahora el equipo: no generar instalaciones de QA, replays ni compilaciones de prueba masivas.


---

# Limpieza del almacenamiento · 03/12/2026

Hecha antes de retomar el checkpoint Gen5 112. Solo se tocaron archivos regenerables o se recomprimieron sin pérdida. No se borró ninguna ROM original, partida del usuario, semilla, código, documentación ni archivo personal. No se vació la papelera ni se desinstaló nada.

## Resultado

| | C: |
| --- | --- |
| Libre antes | 3,2 GB |
| Libre después | 140,4 GB |
| Recuperado | 137,2 GB (neto, ya descontados los 2,3 GB de la caché y las ejecuciones de la fase 2 creadas durante la limpieza) |

`build-pokemon` pasó de 203,4 GB a 68,3 GB.

## Por categoría

| Categoría | Qué se hizo | Recuperado |
| --- | --- | --- |
| Capturas PNG de los replays (236 696 archivos en `build-pokemon`) | Se guardaban sin comprimir (393 698 bytes cada una). Se reescribieron con zlib 9 y los mismos chunks; antes de sustituir cada archivo se comprobó que los píxeles descomprimidos eran idénticos. Cero errores. Todas las capturas siguen disponibles. | 82,9 GB |
| Trazas `report.txt` de más de 1 MB (14 797) | Comprimidas a `report.txt.gz` con verificación byte a byte antes de borrar el texto. Se respetaron las tandas vigentes (`gen5-112`, `equipables`, `fase2`). Se leen con `gzip -dc` o `py -c "import gzip,sys;sys.stdout.write(gzip.open(sys.argv[1],'rt',encoding='utf-8-sig').read())" <ruta>`. | 25,3 GB |
| `fixture.g5rp` de casos ya ejecutados (582) | Copias del paquete base con las ediciones del plan, que el ejecutor regenera al repetir el caso. Se conservaron sus auxiliares (`.habilidades`, `.objetos`, `.paletas`), los planes y los paquetes base. Se conservaron también los 126 fixtures de `gen5-112` y `equipables`. Lista completa en `build-pokemon/limpieza-20261203-fixtures-borrados.tsv`. | 19,7 GB |
| Cachés recompiladas antiguas | `cache-107`, `cache-vapor`, `cache-objeto-639`, `cache-bolsa-106` y `cache-cliente-unisono` de `qa-auditoria-combate`, correspondientes a ejecutables ya superados. Se regeneran con `gen5 update <caché> --cc=…`. `caramelos-exp/usar.ps1` apunta ahora a `cache-fase2`. | 11,2 GB |
| Temporales de Windows de más de 7 días (`%TEMP%`, 262 archivos sin bloqueo) | Borrados; se omitieron los que estaban en uso y la carpeta de Claude. | 1,7 GB |
| Caché de npm | `npm cache clean --force`; se regenera sola. | 1,2 GB |

Las tres herramientas usadas están en `tools/limpieza` (`pngz.py`, `trazas.py` y `fixtures.py`) para repetir la limpieza más adelante.

## Conservado a propósito

| Directorio | Tamaño | Motivo |
| --- | --- | --- |
| `build-pokemon/qa-randomizer-relevo` | 24,7 GB | Instalaciones de QA, partidas de prueba (`modern-abilities-qa`, de donde salen los estados de combate) y la caché base. Lo usan los planes vigentes. |
| `build-pokemon/qa-auditoria-combate` | 30,7 GB | Paquetes base de cada lote, estados de QA, evidencias de errores pendientes (`equipables`, `gen5-112`), `cache-111` y `cache-fase2` (la vigente). |
| `build-pokemon/qa-boundless` | 11,0 GB | ROMs de Boundless Black 2 y recursos extraídos para el futuro (B2MA, animaciones). Prohibido borrarlos. |
| `gen5-recomp/target` | 3,1 GB | Compilación incremental actual del runtime. |
| `%LOCALAPPDATA%\Gen5Toolchain` | 8,8 GB | Toolchain de Rust y C, instalaciones de QA históricas y `g111-fixed-cache` del relevo. |
| `%LOCALAPPDATA%\WiiLauncher` | 5,0 GB | Instalaciones funcionales y partidas del launcher. |
| `%LOCALAPPDATA%\Packages\Claude…` y `Claude-Data` | 25,6 GB | Datos de las aplicaciones de Claude. No son nuestros para limpiar. |
| `%LOCALAPPDATA%\Docker` | 8,8 GB | Disco de WSL de Docker. Desinstalar o compactar requiere tu autorización. |
| `mkwii-recomp`, `mp9-recomp`, `wii-launcher/dist`, `WiiPartyOnline`, `MarioParty9Online`, `MKWiiLAN`, `WiiLauncherBench` | unos 40 GB | Otros proyectos y sus compilaciones. Fuera del alcance de esta limpieza. |

## Requieren tu autorización

En `Descargas` (37 GB) hay archivos personales que no he tocado. Algunos parecen duplicados de un archivo comprimido y su carpeta ya extraída:

- `Mario Kart Wii (USA) (En,Fr,Es).7z` (2,6 GB), junto a la carpeta extraída.
- `Office2021.zip` (1,8 GB), junto a la carpeta `Office2021`.
- `Wii Party (Europe) (…).7z` (1,0 GB), junto a la carpeta extraída.
- `Mario Party 9 (USA, Asia) (En,Fr,Es).7z` (0,8 GB), junto a la carpeta extraída.
- `Office 2016 64 bits.iso` (3,8 GB) y `Super Smash Bros. Brawl (USA) (Rev 2).iso` (7,9 GB).

Si lo apruebas, se podrían recuperar unos 6 GB con los cuatro comprimidos duplicados. La papelera tampoco se ha vaciado.

## Comprobaciones

- `wii-launcher-pokemon` y `gen5-recomp` sin cambios fuera de los del trabajo en curso; historial intacto.
- Las ROMs de la caché del launcher (`%LOCALAPPDATA%\WiiLauncher\pokemon\cache\…\rom.nds`), las de Boundless y las partidas de QA siguen en su sitio.
- Tras la limpieza, la tanda de la fase 2 se ejecutó con 12 PASS en las dos ediciones, sobre los estados y paquetes conservados.

## Control durante el resto del desarrollo

- Las capturas nuevas también salen sin comprimir. Tras cada tanda grande se ejecuta `py -3 tools/limpieza/pngz.py <carpeta de la tanda>`.
- Se reutiliza una única caché recompilada por runtime vigente y se borra la anterior cuando la nueva pasa sus pruebas.
- Antes de cada lote grande se comprueba el espacio libre.
