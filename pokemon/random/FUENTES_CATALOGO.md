# Fuentes del catálogo de referencia Gen I–IX

El catálogo común (`pokemon/random/src/catalog.cpp`) se genera de forma determinista desde estos archivos, fijados por SHA-256. Los archivos y el catálogo generado se guardan en local (`%LOCALAPPDATA%\Gen5Toolchain\expansion\`), no en Git: se regeneran con el comando de abajo.

| Archivo | Origen | SHA-256 | Fecha |
|---|---|---|---|
| pokedex.json | https://play.pokemonshowdown.com/data/pokedex.json | e8fddabe34fb7b2c326893150059e6ec4d0741ea6b021e1b33f3f250abc36876 | 25/11/2026 |
| moves.json | https://play.pokemonshowdown.com/data/moves.json | 26909a321a7e4528d14a7dffd24173aa03a6845776cf41c39cc3d76f8e14616b | 25/11/2026 |
| learnsets.json | https://play.pokemonshowdown.com/data/learnsets.json | a7bc6573ddc02ceb27a06aace982e8c2f7b0928c3c31a9911c0ea8926152b484 | 25/11/2026 |

Los datos de especies y movimientos de Pokémon Showdown proceden de su repositorio de servidor (licencia MIT). Se usan como referencia de datos y comportamiento; el motor de combate sigue siendo el del juego.

```powershell
.\build-pokemon\qa-randomizer-relevo\bin\wl_pokemon_rand.exe import-catalog <carpeta-fuentes> <catalogo.json>
.\build-pokemon\qa-randomizer-relevo\bin\wl_pokemon_rand.exe compare-catalog <rom.nds> <carpeta-fuentes>
```

Si un hash no coincide, revisar el cambio antes de regenerar: el catálogo y sus estados dependen de esta versión.

## Inventario de las fuentes fijadas · 26/11/2026

`import-catalog` con salida local produjo el SHA de fuente `c1ce3e218523e9edd35b92476e2895582bd1fbfee17619983bff12a2bde09ae7`. El inventario describe esa revisión, con el filtro del importador.

| Área | Inventario reproducido | Cobertura en el port |
| --- | --- | --- |
| Especies | 1025 entradas base. De ellas, 376 posteriores a Gen V. | El generador añade las 376 bases. La auditoría de sprites y efectos permanece por entrada. |
| Formas | 352 alternativas. 91 megaformas: 82 `Mega`, 3 `Mega-X`, 3 `Mega-Y` y 3 `Mega-Z`. 61 entradas contienen Alola, Galar, Hisui o Paldea, incluidas subvariantes. | El catálogo ya las diferencia. Faltan índices de forma persistente, recursos, efectos y selección independiente. El recuento de megaformas no mide megapiedras. |
| Movimientos | 835 en el catálogo común, 276 con ID mayor que 559. | La compilación genera 275 nuevos. La diferencia en esta revisión es el 920, `Nihil Light`, que el catálogo marca `Future`. El generador todavía termina en 919. Ampliar el inventario con datos contrastados de Z-A y Megadimensión. |
| Habilidades | 317 nombres de Showdown, que incluyen variantes separadas de `Embody Aspect`. El CSV principal de PokeAPI fijado tiene 314 IDs, de los cuales 150 están por encima de 164. | Solo 165–255 tienen ID propio en juego. Nombres por forma e IDs de motor requieren un cruce explícito. |
| Objetos | 26 altas con G5IT v1. | El resto del inventario debe cruzar utilidad real con las exclusiones del workflow y validar cada objeto. |

En `abilities.csv` del commit `de6760be38b60a3024f1d9054330ff265f0dc619` aparecen `Piercing Drill`, `Dragonize`, `Mega Sol`, `Spicy Spray`, `Eelevate`, `Fire Mane` y `Aura Guard` (308–314). Son siete entradas de esa revisión. Confirmar por forma, versión de Champions y reglas de efecto antes de incorporarlas al port. Las fuentes distinguen las habilidades heredadas de las que debutan en Champions. [Anuncio oficial de Champions](https://press.pokemon.com/en-CA/Pokemon-Champions-Launches-June-17-on-iOS-and-Android-Devices-The-Poke) · [Datos de Champions en Showdown](https://github.com/smogon/pokemon-showdown/tree/master/data/mods/champions) · [Megadimensión](https://legends.pokemon.com/en-us/dlc)
