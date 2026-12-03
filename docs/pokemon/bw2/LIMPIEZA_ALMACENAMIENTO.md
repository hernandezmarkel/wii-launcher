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
