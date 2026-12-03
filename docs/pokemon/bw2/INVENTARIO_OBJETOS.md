# Objetos modernos pendientes

La base instalada G5IT v3 contiene 135 identidades en las dos ediciones. El catálogo de PokéAPI fijado en `de6760be38b60a3024f1d9054330ff265f0dc619` aporta 91 candidatas en el alcance revisado, 44 de ellas en el primer lote. Una ya figura en la base instalada (Baya Hibis), una está en QA (Crêpe Luminalia) y quedan 89 sin incorporar. Las cifras siguientes reflejan las 90 ausencias de la instalación actual, incluida la entrada de QA. El catálogo definitivo requiere resolver las formas especiales y las reglas de obtención pendientes.

El paquete local de migración contiene 136 objetos en las dos ediciones. El ID 639 añade el par gráfico número 134 de origen Boundless. Los 135 objetos anteriores y sus 133 iconos locales se compararon byte a byte.

| Familia | Ausentes | Implementación a verificar |
| --- | ---: | --- |
| Competitivos | 18 | Eventos de combate, por ejemplo Seguro Debilidad, semillas de campo y Energía Potenciadora. |
| Equipables | 8 | Efectos pasivos, inmunidades y persistencia, por ejemplo Botas Gruesas y Amuleto Puro. |
| Consumibles | 4 | Uso desde la bolsa, curación de estados, consumo y mensajes. |
| Evolución | 26 | Especies, método, consumo y continuidad del objeto en guardado. |
| Caramelos de experiencia | 5 | Experiencia, aprendizaje, evolución y nivel máximo. |
| Entrenamiento | 9 | Siete mochis y dos chapas, con límites y recálculo de estadísticas. |
| Bayas | 3 | Activación, consumo, equipamiento y registro. |
| Poké Balls | 1 | Ente Ball, con efecto y registro de la pelota de captura. |
| Cambio de forma | 6 | Néctares y objetos de formas de Zacian y Zamazenta. |
| Máscaras | 4 | Formas de Ogerpon y requisitos de equipamiento. |
| Fósiles | 6 | Restauración y requisitos de especie. |

El generador excluye materiales, cocina, Teracristalización, Dinamax y cristales Z del alcance de cierre. Los nombres españoles y efectos descriptivos proceden del CSV fijado. El nombre de `hopo-berry` queda sin dato en esa versión. La dificultad y las dependencias son estimaciones por familia. La obtención en el port se deja pendiente para las identidades ausentes. La compatibilidad prevista con Randomlocke distingue consumibles, equipables, fósiles, evoluciones y Poké Balls.

### Regenerar el catálogo comparado

Ejecuta `tools/pokemon-inventariar-objetos.py <G5IT> <identidades> <items.csv> <salida.jsonl> --completo` con las dos tablas de `build-pokemon/qa-boundless/cierre-105`. Las identidades están en `build-pokemon/qa-boundless/inventario-objetos-prospectivo.jsonl`. El comando valida que cada ID de G5IT coincide con su identidad canónica y conserva la salida de 44 identidades cuando se omite `--completo`.

Los informes de esta ronda son `build-pokemon/qa-auditoria-combate/catalogo-objetos-cierre-b2.jsonl` y `catalogo-objetos-cierre-w2.jsonl`. Coinciden con SHA-256 `C21E4E8C417DA406108B00F66E2277337998509CDAF39B7931F6906BC3CB1A65`. Cada fila registra su nombre, identidad, descripción de efecto, referencia de icono, obtención, dependencias, dificultad y categoría prevista de Randomlocke. Las referencias gráficas requieren comprobar existencia, identidad y permisos antes de importar. [Categorías de la fuente fijada](https://raw.githubusercontent.com/PokeAPI/pokeapi/de6760be38b60a3024f1d9054330ff265f0dc619/data/v2/csv/item_categories.csv)

### Primera incorporación y frontera del motor

Crêpe Luminalia (`lumiose-galette`, PokéAPI 728, ID 639) usa los efectos nativos de Cura Total (ID 27). La fila de datos copia sus campos de uso y aplica un precio de compra de 350 ₽ en el escenario de QA. El nombre y la descripción vienen de los bancos de texto españoles. Su icono corresponde al objeto 1000 de Boundless v1.0.4 y a los miembros 1475 y 1476. Se valida localmente por huella y se inserta en G5IO. [Textos de la fuente fijada](https://github.com/PokeAPI/pokeapi/blob/de6760be38b60a3024f1d9054330ff265f0dc619/data/v2/csv/item_flavor_text.csv) · [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

Antes de capacidad 106, las funciones de datos, texto, gráficos y bolsillos de la referencia nativa limitaban los objetos a 638 o indexaban sus tablas con ese límite. La ampliación autoriza filas registradas entre 639 y 671, que corresponden a los bits libres de la estructura de guardado original. [Límites](LIMITES_EXPANSION.md)

La prueba de guardado de ambas ediciones escribe 639 en los dos bancos de una copia de QA y coteja sus checksums. Al entrar en combate la lectura efectiva devuelve 0 y el guardado posterior escribe 0 en ambos bancos. El control con ID 50 conserva el objeto. `poke_tool.c` filtra `PKM_PARAM_ITEM` a la lectura y a la escritura. `BattleMon_Create` aplica un segundo filtro y `BattleMon_WriteToSrc` vuelca su resultado al Pokémon. Los casos están en `cierre-objeto-frontera-ajustado`. [Pruebas](TESTS.md#auditoría-de-combate-y-frontera-de-objetos--03122026)

### Persistencia del primer ID ampliado

El runtime `2e68b2a` reconoce una entrada de G5IT con donante nativo en las tres comparaciones de objeto equipado. En ARM9 son las instrucciones `0201E0F6` y `0201E636` para Negro 2, y `0201E122` y `0201E662` para Blanco 2. En ov167 son `021BA59A` y `021BA5BA` respectivamente. Las firmas Thumb acotan los ganchos 108 y 109 a esas rutas.

El canario de QA registra 639 con donante 28 en G5IT. En ambas ediciones, el combate y los dos bancos guardados conservan 639. Los controles conservan el ID nativo 50 y descartan 639 y 640 cuando carecen de registro. Los ocho resultados se guardan en `objetos-639-b2` y `objetos-639-w2`. La entrada de prueba se genera localmente, en el desplazamiento `16 + 8 × 639` del auxiliar G5IT v3, con los bytes `00 00 1c 00 1c 00 00 00`. El plan `plan-objetos-639-registrado.json` usa copias de estado y dos variantes de la tabla.

El plan `plan-objetos-639-recarga-hierba.json` carga las dos partidas resultantes en otra ejecución y confirma el 639 en el siguiente combate, con el guardado intacto. Los primeros replays de recarga salieron de la hierba sin combatir. Se corrigieron los desplazamientos. Informes en `objetos-639-recarga` y `objetos-639-recarga-hierba`.

Gen5 106 incorpora el acceso a la bolsa, el Espacio Libre, los datos, el nombre, la descripción y el icono. La lista de combate lee su categoría de un NARC adicional, que se amplía con los bits de Cura Total. El paquete de QA verifica la compra, la curación, la cancelación, el control con un Pokémon sano, el guardado y la recarga. El lanzamiento del perfil exige G5IT v4 y capacidad 106. Quedan por completar las pruebas de obtención desde el launcher, el alcance definitivo del catálogo y la incorporación de las restantes familias. [Pruebas](TESTS.md#crêpe-luminalia-en-gen5-106)

Para las 90 ausencias de la instalación actual, se contrastaron los nombres ingleses de PokéAPI con el banco del juego de Boundless. Se localizaron y decodificaron 39 pares nativos, entre ellos el de Crêpe Luminalia. Hay 16 evolutivos, nueve competitivos, seis de cambio de forma, cuatro máscaras, dos de entrenamiento, un equipable y un consumible. Las 51 restantes no tuvieron coincidencia exacta de nombre. El inventario `crepe-luminalia-106/candidatos-boundless.jsonl` guarda referencias, límites y huellas. Los 38 pares restantes identificados quedan pendientes de integración y revisión individual de procedencia.
