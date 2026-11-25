# Mapa de límites de Blanco 2 / Negro 2 para la expansión (E2)

25/11/2026, Claude. Fuente: decompilación `fuddlesworth/pokebw2` (`cdfda02`, GPL-3.0; solo consultada para localizar estructuras, sin copiar código), datos de las ROM españolas y el catálogo de referencia. Cada límite indica dónde está y qué implica.

## Identificadores de especie

| Límite | Dónde | Efecto en la expansión |
|---|---|---|
| 1–649 especies reales | `generated/species.txt` (686 entradas) | El campo de especie es de 16 bits en todas partes: el número 1025 cabe. |
| 650 = Huevo, 651 = Huevo malo, 652–685 = atrezo del PokéStar | `constants/pokemon.h`, `musical_mcss.c`, `resonance_resort_data.c` | **Las especies 650–685 están ocupadas.** Las nuevas no pueden usar su número nacional directamente: hace falta una tabla de correspondencia número nacional ↔ índice interno (o mover el huevo y el atrezo, que toca muchos módulos). |
| Formas en 685+ del archivo personal | `a/0/1/6`, campo de forma en byte 28 | Las formas regionales nuevas se añaden detrás; el índice interno de forma ya es indirecto. |
| `species > 649` rechazado | `cygnus_flow.c` (C-Gear), `mystery_gift_data.h` | Funciones online y de regalos: quedan como límite documentado (no son necesarias para jugar). |
| Lista de la Pokédex de 649 nombres | `pokedex_list_main.h` (`POKEDEX_LIST_SPECIES_COUNT`), `pokedex_search_engine.c` (`NATIONAL_COUNT`) | Tamaño fijo de arrays de la pantalla de Pokédex: requiere código nuevo. |
| Tablas de 650 en el GTS | `worldtrade_deposit.c` | Online, fuera de alcance. |

## Guardado

| Límite | Dónde | Efecto |
|---|---|---|
| Pokédex: 0x54 bytes por lista (672 especies) | `pokedex_savedata.h`, bloque 0x36 | **1025 especies no caben en el bloque de Pokédex del guardado.** Hace falta un formato de guardado expandido, versionado y separado del vanilla. |
| `lastSpecies : 10` bits | mismo bloque | Máximo 1023: también requiere el formato expandido. |
| Idiomas de la Pokédex solo hasta la 493 | `POKEDEX_LANGUAGE_SPECIES_MAX` | Sin impacto para jugar. |
| Habilidad en los datos del Pokémon: 8 bits | estructura del Pokémon (Gen V) y archivo personal (bytes 24–26) | **Máximo 255 habilidades.** El catálogo Gen IX tiene 317 nombres (316 habilidades). Sin un formato de Pokémon ampliado, unas 60 habilidades de Gen VIII–IX no caben. |

## Tipos

| Límite | Dónde | Efecto |
|---|---|---|
| 17 tipos | `POKEDEX_SEARCH_TYPE_COUNT`, `PSTA_TYPE_COUNT` y la tabla de efectividad del combate | El tipo Hada (17) necesita tabla 18×18, iconos y paletas en resumen, combate, Pokédex y caja. El campo de tipo es de 8 bits: cabe. |

## Movimientos y objetos

| Límite | Dónde | Efecto |
|---|---|---|
| 559 movimientos | `a/0/2/1` y tablas de efectos del combate | Los identificadores son de 16 bits. Cada movimiento nuevo necesita datos, animación y su efecto en el código de combate. |
| 638 objetos | `generated/items.txt` | 16 bits; mentas, Cápsula y Parche necesitan efecto y pantalla de uso. |

## Conclusiones para el diseño

1. Las especies nuevas usarán **índices internos propios** (686+), con su número nacional en el catálogo. Así el huevo y el atrezo no se tocan.
2. La expansión necesita un **formato de guardado expandido** propio (Pokédex de 1025 y, si se quieren todas las habilidades, habilidad de 16 bits). Solo lo usan las partidas expandidas; las vanilla no se migran nunca.
3. Si no se amplía el formato de los datos del Pokémon, el máximo es 255 habilidades: habría que elegir cuáles entran. Es una decisión que se presentará con datos cuando llegue E4.
4. Pokédex, resumen, combate y cajas tienen tamaños fijos en su código: cada uno es un trabajo de código que gen5 recompila una vez por instalación expandida, no por semilla.
