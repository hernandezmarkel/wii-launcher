# Fuentes del catálogo de referencia Gen I–IX

El catálogo común (`pokemon/random/src/catalog.cpp`) se genera de forma determinista desde estos archivos, fijados por SHA-256. Los archivos y el catálogo generado se guardan en local (`%LOCALAPPDATA%\Gen5Toolchain\expansion\`), no en Git: se regeneran con el comando de abajo.

| Archivo | Origen | SHA-256 | Fecha |
|---|---|---|---|
| pokedex.json | https://play.pokemonshowdown.com/data/pokedex.json | e8fddabe34fb7b2c326893150059e6ec4d0741ea6b021e1b33f3f250abc36876 | 25/11/2026 |
| moves.json | https://play.pokemonshowdown.com/data/moves.json | 26909a321a7e4528d14a7dffd24173aa03a6845776cf41c39cc3d76f8e14616b | 25/11/2026 |

Los datos de especies y movimientos de Pokémon Showdown proceden de su repositorio de servidor (licencia MIT). Se usan como referencia de datos y comportamiento; el motor de combate sigue siendo el del juego.

```powershell
.\build-pokemon\qa-randomizer-relevo\bin\wl_pokemon_rand.exe import-catalog <carpeta-fuentes> <catalogo.json>
.\build-pokemon\qa-randomizer-relevo\bin\wl_pokemon_rand.exe compare-catalog <rom.nds> <carpeta-fuentes>
```

Si un hash no coincide, revisar el cambio antes de regenerar: el catálogo y sus estados dependen de esta versión.
