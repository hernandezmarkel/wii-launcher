# Créditos de los sprites de la expansión

Los sprites de las especies añadidas (650–1025) en estilo Blanco/Negro proceden del repositorio [PokeAPI/sprites](https://github.com/PokeAPI/sprites), carpeta `sprites/pokemon/versions/generation-v/black-white`, fijado en el commit `c0542f7c51215d9672439012838c99f520596cbd`.

Según el propio repositorio, los sprites con número mayor que 650 **no son oficiales**: los han dibujado artistas de la comunidad [Smogon](https://www.smogon.com/) dentro del [Sword & Shield Sprite Project](https://www.smogon.com/forums/threads/sword-shield-sprite-project.3647722/), con la lista de autores por sprite en su [hoja de cálculo](https://docs.google.com/spreadsheets/d/1acgzAjh0dnFRQnjZu8kSjS177rKCzpFfEHRLtwuuXRU/edit#gid=0). Gracias a todos los spriters por su trabajo y su tiempo.

Uso en el launcher:

- Los PNG se descargan solo en el equipo del usuario (`%LOCALAPPDATA%\Gen5Toolchain\expansion\sprites\<commit>`) y se convierten allí al formato de la DS. Ni los PNG ni los archivos convertidos se guardan en Git, en las versiones publicadas ni en ningún servidor.
- Estos créditos se mostrarán también dentro del launcher, en la pantalla de la expansión.
- El repositorio PokeAPI/sprites no declara una licencia (`NOASSERTION` en GitHub); los sprites oficiales siguen siendo de Nintendo/Game Freak/The Pokémon Company.

Mega-Zygarde no tiene sprite en la fuente fijada ni en la rama principal de PokeAPI/sprites (comprobado el 28/11/2026). Usa el de Zygarde Completo (id 10120) del mismo commit, que es la forma más parecida.

Formas de combate (29/11/2026): Zygarde Completo (10120), Palafin Heroico (10256) y Morpeko Voraz (10187) salen de la misma fuente y el mismo commit, con sus cuatro variantes. El generador las añade como formas de su especie. El runtime las activa con Agrupamiento, Cambio Heroico y Mutapetito.

Revisión local del 26/11/2026: los números 650–1025 tienen entrada frontal, trasera, frontal variocolor y trasera variocolor en la fuente fijada. Se comprobó la firma de los 1504 PNG y la estructura de los 376 G5SP generados. El recuento acredita las cuatro variantes de sprites base. Las animaciones, gritos y variantes de forma se verifican por separado.

## Icono del tipo Hada

El icono de tipo Hada en estilo Gen 5 procede de [smogon/sprites](https://github.com/smogon/sprites) (`src/_uncategorized/noncanonical/ui/types/gen5/Fairy.png`, commit `685f60c81d955d056fc018e51292fa069cddbb19`), elegido por el usuario. Es un recurso comunitario no oficial; el README de ese repositorio pide consultar con ellos antes de usar sus sprites comunitarios, así que se descarga solo en el equipo del usuario (`%LOCALAPPDATA%\Gen5Toolchain\expansion\ui`) con `tools/pokemon-icono-hada.ps1` y no se distribuye. Gracias a sus autores.

## Iconos de las megapiedras

Los 92 iconos son diseños originales generados en `pokemon/random/src/expansion.cpp`. La silueta y el facetado se asignan de forma estable por número de objeto. La paleta toma los tipos que ya contiene la fila de la megaforma. El generador usa las cabeceras del banco gráfico de la ROM importada para empaquetar los píxeles nuevos.

PokéSprite documenta que su licencia MIT cubre el código y que las imágenes pertenecen a sus titulares originales. PokeAPI/sprites y pokeemerald-expansion se revisaron como referencias de cobertura y atribución. El banco de las megapiedras se genera exclusivamente con los diseños del proyecto. [Licencia de PokéSprite](https://github.com/msikma/pokesprite#license) · [PokeAPI/sprites](https://github.com/PokeAPI/sprites) · [Créditos de pokeemerald-expansion](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/README.md#credits)

## Recursos inventariados en Boundless Black 2

Los créditos de magickappy atribuyen recursos gráficos a Caruban, Lucidious89, los proyectos de sprites de Smogon y varios autores de Gen IX y Leyendas Z-A. Atribuyen los gritos a PokéAPI y el sonido de MEGA a PRSFX. El proyecto X/Y de Smogon ofrece uso no comercial con atribución de sus sprites. La correspondencia entre cada bloque convertido de Boundless y su archivo de origen sigue pendiente de acreditar. Los registros de esta ronda contienen metadatos, huellas y ubicaciones dentro de la copia local. [Créditos oficiales](https://magickappy.github.io/boundless-black-2/credits/) · [Condiciones del proyecto X/Y](https://www.smogon.com/forums/threads/x-y-sprite-project.3486712/)

`pokemon-animar-expansion.ps1` lee los bloques gráficos de la copia local de Boundless Black 2 v1.0.4. Conserva la paleta y la geometría y reempaqueta los planos de B2ST para Gen5 Recomp. Los parches resultantes contienen recursos procedentes de esa copia y quedan en el equipo del usuario. La atribución individual y el permiso para redistribuir cada recurso permanecen pendientes.

El lote de formas sigue el mismo proceso e incluye las megas de Leyendas Z-A acreditadas a Caruban, ace_stryfe, KingOfThe-X-Roads, camiloveso y Mak, según los créditos de Boundless. El inventario guarda una huella por componente para comprobar las correspondencias si se localiza su fuente original. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

El importador opcional de gritos lee las ondas del SDAT de la ROM local de Boundless. Los créditos de su proyecto atribuyen los gritos a PokéAPI. Se conserva el audio PCM8 original del archivo suministrado. La autorización de redistribución de los archivos generados sigue pendiente. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

## Revisión de iconos de objetos · 01/12/2026

Los 133 gráficos sustituidos se generan a partir de la ROM local de Boundless y conservan la paleta y los bytes de sus pares nativos. Los créditos de Boundless citan a BluRosie y a los colaboradores de hg-engine y PokéSprite para iconos de objetos. La licencia MIT de PokéSprite cubre el código, y su documentación atribuye los sprites a Nintendo, Creatures y GAME FREAK. El manifiesto de Git solo contiene metadatos. Los atlas, gráficos extraídos y parches derivados quedan en el equipo. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/) · [Licencia de PokéSprite](https://github.com/msikma/pokesprite#license)

Referencias externas de Baya Hibis y Gema Hada, con uso gráfico aún por autorizar. [Baya Hibis en PokéSprite](https://github.com/msikma/pokesprite/blob/master/items/berry/roseli.png) · [Gema Hada y su sprite documentado](https://bulbapedia.bulbagarden.net/wiki/Fairy_Gem)

La búsqueda de alternativas revisó PokéSprite, los créditos de hg-engine y los recursos de pokeemerald-expansion. PokéSprite cataloga gráficos de los juegos y los créditos de los proyectos listan múltiples autores. La reutilización de cada uno de los dos iconos sigue pendiente de una atribución y un permiso identificables. Ambos conservan su icono donante en Gen5 105. [PokéSprite](https://github.com/msikma/pokesprite) · [Créditos de hg-engine](https://github.com/BluRosie/hg-engine/blob/main/CREDITS.md) · [pokeemerald-expansion](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/README.md)

Crêpe Luminalia (639) añade el par 134 al candidato 106. Su fuente local es el ID 1000 de Boundless v1.0.4, miembros NCGR y NCLR 1475 y 1476. El manifiesto fija ambas huellas y los datos se cotejaron en bolsa, tienda y combate. La documentación de Boundless reúne los créditos de iconos sin una atribución individual para este miembro. Su autorización de redistribución sigue pendiente. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)


## Iconos del lote de curativos

Galleta Yantra, Malasada Maxi y Rokikos proceden del directorio `items/medicine` de PokéSprite, fijado en `dad61149ca2d21a9323323958792ff2a383640cb`. Se mantienen en el área local de QA. El repositorio incluye únicamente el código que convierte las copias proporcionadas. La licencia del código de PokéSprite distingue los gráficos y los derechos que corresponden a sus autores. [Inventario y créditos](https://msikma.github.io/pokesprite/overview/inventory.html) · [Licencia](https://msikma.github.io/pokesprite/index.html#license)

## Objeto 720, Mochila Escape

Se usa localmente el icono `eject-pack.png` de PokéAPI. La conversión centra la silueta en 32×32 y produce los caracteres y la paleta BGR555 que requiere G5IO. El código de conversión se versiona. El PNG y el recurso convertido son archivos locales de entrada y salida. PokéAPI atribuye el arte de Pokémon a The Pokémon Company. [Icono de origen](https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/items/eject-pack.png) · [Licencia del repositorio](https://github.com/PokeAPI/sprites/blob/master/LICENCE.txt)
### Espada y Escudo Oxidados

Iconos locales de Boundless Black 2 v1.0.4. Espada Oxidada usa el miembro 1299 del banco de iconos y Escudo Oxidado el 1301. El extractor de candidatos verifica las huellas NCGR y NCLR y guarda un archivo local de 544 bytes por objeto. Ambos se incorporan al atlas mediante `append-competitive`. El procedimiento se documenta en [BUILD](BUILD.md#gen5-137-y-formas-coronadas). Las fuentes y colaboradores figuran en los [créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/).

## Máscaras de Ogerpon

Fuente, Horno y Cimiento usan los iconos nativos de Boundless Black 2 v1.0.4. Los miembros de caracteres de `a/0/2/5` son 1303, 1305 y 1307. El extractor comprueba las huellas de caracteres y paleta y deja 544 bytes por icono. Los archivos extraídos permanecen fuera de Git y se generan desde la ROM local del usuario. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

## Alcremie y Confites (Gen5 139)

Boundless v1.0.4 aporta la forma base que ya estaba integrada. Las 62 variantes toman el primer fotograma de las tiras frontal y trasera de la copia local de Pokémon Añil aportada al proyecto, junto con sus paletas variocolor. Los siete iconos de Confites también proceden de esa copia. El conversor utiliza los nombres y los índices de esa edición local. Los recursos y el paquete resultante se generan localmente. Su atribución individual y permisos de redistribución siguen pendientes. [Pokémon Añil](https://wikipokemonanil.com/) · [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)
