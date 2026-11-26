# Créditos de los sprites de la expansión

Los sprites de las especies añadidas (650–1025) en estilo Blanco/Negro proceden del repositorio [PokeAPI/sprites](https://github.com/PokeAPI/sprites), carpeta `sprites/pokemon/versions/generation-v/black-white`, fijado en el commit `c0542f7c51215d9672439012838c99f520596cbd`.

Según el propio repositorio, los sprites con número mayor que 650 **no son oficiales**: los han dibujado artistas de la comunidad [Smogon](https://www.smogon.com/) dentro del [Sword & Shield Sprite Project](https://www.smogon.com/forums/threads/sword-shield-sprite-project.3647722/), con la lista de autores por sprite en su [hoja de cálculo](https://docs.google.com/spreadsheets/d/1acgzAjh0dnFRQnjZu8kSjS177rKCzpFfEHRLtwuuXRU/edit#gid=0). Gracias a todos los spriters por su trabajo y su tiempo.

Uso en el launcher:

- Los PNG se descargan solo en el equipo del usuario (`%LOCALAPPDATA%\Gen5Toolchain\expansion\sprites\<commit>`) y se convierten allí al formato de la DS. Ni los PNG ni los archivos convertidos se guardan en Git, en las versiones publicadas ni en ningún servidor.
- Estos créditos se mostrarán también dentro del launcher, en la pantalla de la expansión.
- El repositorio PokeAPI/sprites no declara una licencia (`NOASSERTION` en GitHub); los sprites oficiales siguen siendo de Nintendo/Game Freak/The Pokémon Company.

## Icono del tipo Hada

El icono de tipo Hada en estilo Gen 5 procede de [smogon/sprites](https://github.com/smogon/sprites) (`src/_uncategorized/noncanonical/ui/types/gen5/Fairy.png`, commit `685f60c81d955d056fc018e51292fa069cddbb19`), elegido por el usuario. Es un recurso comunitario no oficial; el README de ese repositorio pide consultar con ellos antes de usar sus sprites comunitarios, así que se descarga solo en el equipo del usuario (`%LOCALAPPDATA%\Gen5Toolchain\expansion\ui`) con `tools/pokemon-icono-hada.ps1` y no se distribuye. Gracias a sus autores.
