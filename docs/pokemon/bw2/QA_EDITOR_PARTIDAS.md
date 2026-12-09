# QA técnica del editor de partidas (09/12/2026)

Solo comprobaciones mínimas de integridad, **siempre en copias aisladas** (`selftest` copia el guardado a una carpeta
de trabajo y se niega a trabajar en la carpeta del original). La jugabilidad la prueba Markel en el beta testing:
nada de aquí afirma que una partida editada se juegue bien.

## Cómo repetirlo

```powershell
build-erronka\wl_pokemon_savedit.exe selftest <copia>\save.bin --rom <caché>\rom.nds --edition pokemon-black-2 `
  --random <copia>\random --work <carpeta de trabajo> --other-rom <rom de Blanco 2> --other-edition pokemon-white-2
build-erronka\wl_pokemon_savedit.exe info <copia>\save.bin --rom <rom> --edition <id> [--random <dir>]
build-erronka\wl_pokemon_savedit.exe running     # ABIERTO/CERRADO: detección del juego
```

Capturas de la UI sin tocar nada (solo lectura): `WL_APPDATA=<carpeta vacía>`, `WL_PKHEX_QA=<copia>\save.bin`,
`WL_PKHEX_TAB=0..7`, `WL_SCREENSHOT_FRAMES=120` y `erronka-ports.exe --pokemon --screenshot <bmp>`.

## Partidas usadas (copias de las de este PC)

| Copia | Edición | Tipo | Notas |
|---|---|---|---|
| random-1796741503 | Negro 2 | Randomlocke con expansión (`wl-rand-gen5-10`, G5IT v5, G5AB) | tiene G5D1 y G5C1 válidos |
| random-1796732557 | Negro 2 | Randomlocke sin expansión | guardado anterior a elegir inicial (equipo vacío, sin nombre) |
| random-1796159670 | Blanco 2 | Randomlocke antigua (`wl-rand-gen5-7`) en ROM con expansión | sin G5D1 |
| principal | Blanco 2 | partida original | |

No había ninguna Randomlocke `wl-rand-gen5-11` con cajas de huevos ni un guardado original de Negro 2.

## Resultado: 124 comprobaciones correctas, 0 fallos; los cuatro originales con el mismo SHA-256 después

| # | Comprobación pedida | Cómo se comprobó | Resultado |
|---|---|---|---|
| 1 | Abrir partida original | W2 `principal` | OK |
| 2 | Abrir Randomlocke expandida | B2 `random-1796741503`, W2 `random-1796159670` | OK |
| 3 | Abrir y cerrar sin cambios | SHA-256 igual tras abrir; «Guardar» sin cambios no escribe; la imagen reconstruida es idéntica al archivo; descifrar y recifrar cada registro da los mismos bytes | OK (4/4) |
| 4 | Editar un Pokémon original | mote y EV del primero del equipo, guardar y reabrir | OK (4/4) |
| 5 | Pokémon moderno | crear Chespin (interno 756) en el PC | OK en las dos con expansión |
| 6 | Mega permanente | Venusaur forma 1 (megapiedra del catálogo) | OK en las dos con expansión |
| 7 | Habilidad moderna | Aura Protectora (ID 314, byte alto en la palabra ampliada) | OK en las dos con expansión |
| 8 | Movimiento moderno | Cadena Virulenta | OK en las dos con expansión |
| 9 | Objeto ampliado | Crêpe Luminalia (alias G5IT) en la bolsa y equipado | OK en B2 con expansión; la W2 antigua no tiene alias >638 |
| 10 | Mover equipo ↔ PC | Pokémon moderno PC → equipo → PC; el equipo no puede quedarse sin Pokémon | OK |
| 11 | Editar un huevo | no había huevos: se creó uno en el PC y se comprobó tras guardar | OK (crear); editar huevos de G5RX pendiente de beta |
| 12 | Objeto de la bolsa | añadir Poción ×5; Caramelo Infinito no se puede quitar (no había en estas partidas) | OK |
| 13 | Guardar y reabrir | estructura y checksums válidos al reabrir; cambios conservados; 46/46 bloques no editados idénticos; G5D1 y G5C1 iguales; zonas fuera de los bancos idénticas | OK (4/4) |
| 14 | Restaurar copia | la copia previa deja el archivo con el SHA-256 original | OK (4/4) |
| 15 | Rechazar guardado incompatible | archivo de basura de 512 KiB, archivo de 1000 B, y guardado de una edición con la instalación de la otra | OK (4/4) |
| 16 | Bloquear con el juego abierto | `save()` con el juego simulado abierto no escribe; detección real: un proceso `gen5.exe run …` y otro `erronka-ports.exe --runtime gen5 run …` se detectan, un `erronka-ports.exe` sin juego no | OK |

Otros: deshacer, TID solo en avanzado, cambiar el dinero; CTest 6/6 en `build-erronka-pruebas` y `build-erronka`.
Las partidas reales de `%APPDATA%\WiiLauncher\pokemon\saves` no se han abierto con el editor para escribir y conservan
sus fechas y huellas.

## UI

Capturas revisadas de las 8 pestañas con la copia de Negro 2 expandida (el archivo conserva su SHA-256). No se
probó a mano con ratón: arrastrar y soltar, diálogos de archivo, popups de confirmación y la edición campo a campo
quedan para el beta testing.

## Pendiente de beta testing (Markel)

- Jugar con una partida editada: Pokémon modernos, megas, habilidades ampliadas, objetos ampliados, huevos.
- Randomlocke `wl-rand-gen5-11` con cajas de huevos y Caramelo Infinito.
- Partida original de Negro 2.
- Importar/exportar `.ekpk5`, `.pk5` y Showdown entre partidas.
