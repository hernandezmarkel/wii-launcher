# Objetos modernos pendientes

La base de referencia G5IT v3 contiene 135 identidades. El paquete local G5IT v4 contiene 139 para cada edición. El catálogo de PokéAPI fijado en `de6760be38b60a3024f1d9054330ff265f0dc619` aporta 91 candidatas en el alcance revisado. Cinco ya figuran en el paquete (Baya Hibis y los cuatro curativos) y quedan 86 sin incorporar. Las cifras corresponden al paquete local. El catálogo definitivo requiere resolver formas especiales y reglas de obtención pendientes.

Crêpe Luminalia (639) añade el par gráfico número 134 de origen Boundless. Los tres curativos siguientes incorporan sus tres pares gráficos en el mismo atlas. Se conservan las 136 identidades y los recursos anteriores.

| Familia | Ausentes | Implementación a verificar |
| --- | ---: | --- |
| Competitivos | 18 | Eventos de combate, por ejemplo Seguro Debilidad, semillas de campo y Energía Potenciadora. |
| Equipables | 8 | Efectos pasivos, inmunidades y persistencia, por ejemplo Botas Gruesas y Amuleto Puro. |
| Consumibles | 0 | Los cuatro curativos del alcance revisado usan el efecto nativo de Cura Total. |
| Evolución | 26 | Especies, método, consumo y continuidad del objeto en guardado. |
| Caramelos de experiencia | 5 | Experiencia, aprendizaje, evolución y nivel máximo. |
| Entrenamiento | 9 | Siete mochis y dos chapas, con límites y recálculo de estadísticas. |
| Bayas | 3 | Activación, consumo, equipamiento y registro. |
| Poké Balls | 1 | Ente Ball, con efecto y registro de la pelota de captura. |
| Cambio de forma | 6 | Néctares y objetos de formas de Zacian y Zamazenta. |
| Máscaras | 4 | Formas de Ogerpon y requisitos de equipamiento. |
| Fósiles | 6 | Restauración y requisitos de especie. |

El generador excluye materiales, cocina, Teracristalización, Dinamax y cristales Z del alcance de cierre. Los nombres españoles y efectos descriptivos proceden del CSV fijado. Esa versión omite la traducción de `hopo-berry`. El juego de origen la muestra como **Baya Lupu** y describe la recuperación de PP. Falta trasladar a Gen V la interacción con la amistad y comprobar las condiciones de uso y equipamiento. La dificultad y las dependencias son estimaciones por familia. La obtención en el port se deja pendiente para las identidades ausentes. [Captura del juego en español](https://vandal.elespanol.com/guias/guia-leyendas-pokemon-arceus-trucos-consejos-y-secretos/bayas#baya-lupu) · [Referencia de efecto y amistad](https://www.wikidex.net/wiki/Baya_Lupu)

### Regenerar el catálogo comparado

Ejecuta `tools/pokemon-inventariar-objetos.py <G5IT> <identidades> <items.csv> <salida.jsonl> --completo` con las dos tablas de `build-pokemon/qa-boundless/cierre-105`. Las identidades están en `build-pokemon/qa-boundless/inventario-objetos-prospectivo.jsonl`. El comando valida que cada ID de G5IT coincide con su identidad canónica y conserva la salida de 44 identidades cuando se omite `--completo`.

Los informes de referencia de G5IT v3 son `catalogo-objetos-cierre-b2.jsonl` y `catalogo-objetos-cierre-w2.jsonl`. Los de G5IT v4 están en `build-pokemon/qa-auditoria-combate/lote-curativos-106/<edición>/inventario.jsonl`, con `identidades.jsonl` en la carpeta común. Cada fila registra nombre, identidad, descripción de efecto, referencia de icono, obtención, dependencias, dificultad y categoría prevista de Randomlocke. [Categorías de la fuente fijada](https://raw.githubusercontent.com/PokeAPI/pokeapi/de6760be38b60a3024f1d9054330ff265f0dc619/data/v2/csv/item_categories.csv)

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

### Consumibles restantes del alcance revisado

| ID del port | Identidad | Nombre español | Compra en QA |
| --- | --- | --- | ---: |
| 640 | `shalour-sable` (765) | Galleta Yantra | 350 ₽ |
| 641 | `big-malasada` (888) | Malasada Maxi | 350 ₽ |
| 642 | `pewter-crunchies` (1039) | Rokikos | 250 ₽ |

Los tres usan la categoría y los parámetros nativos de Cura Total. Pueden entrar en los grupos de objetos de nuevas Randomlockes. La variante de tiendas de QA añade las altas al final del surtido para poder probar la compra. Los vendedores de producción se conservan. Se conserva la descripción funcional completa de Rokikos en tres líneas con una redacción más breve. [Datos de PokeAPI](https://github.com/PokeAPI/pokeapi/blob/de6760be38b60a3024f1d9054330ff265f0dc619/data/v2/csv/item_flavor_text.csv) · [Pruebas](TESTS.md#lote-de-curativos-gen5-106)

De los registros nuevos entre 639 y 671, cuatro están ocupados y quedan 29 libres. El alcance de 86 pendientes supera esa capacidad. Energía Potenciadora tiene un par gráfico identificado en Boundless, con ID de origen 742. Requiere lógica propia de activación y consumo. Los cinco caramelos Exp. requieren sumar experiencia por curva, conservar el proceso de aprendizaje y evolución y respetar los controles nativos de nivel.

### Capacidad tras G5IT v5 (Gen5 107)

Los registros ampliados llegan ahora hasta 1023. Siguen ocupados 639–642 y quedan 381 IDs libres: 29 entre 643 y 671, que pueden usar el Bolsillo extra, y 352 entre 672 y 1023, que no. Los IDs existentes no se renumeran. Las altas nuevas se asignan en orden tras el último activo con `append_alias_items`, que reutiliza el efecto, la categoría de combate y el icono de un donante o un gráfico propio. [Límites](LIMITES_EXPANSION.md#objetos-hasta-el-id-1023-gen5-107-g5it-v5) · [Pruebas](TESTS.md#g5it-v5-y-gen5-107)

### Energía Potenciadora (ID 643)

Alias de Piedra Eterna (229) en el ID 643, con efecto por la cabecera G5IT y capacidad 108. Quedan 380 IDs libres: 28 entre 644 y 671 y 352 entre 672 y 1023. Estado: Verificado en QA; nombre, precio e icono Provisionales.

### Caramelos Exp. (IDs de QA 644–648)

Cinco alias del Caramelo Raro (50) con tipo 0x42–0x46 y capacidad 109. En la QA ocupan 644–648 tras la Energía Potenciadora; el ID definitivo lo fija el lote de producción. Estado: Verificado en QA; icono, precios y obtención Provisionales.

### Mochis (IDs de QA 649–655)

Seis alias de datos de las vitaminas (649–654) y el Mochi Reinicio (655, tipo 0x47, capacidad 110). Estado: Verificado en QA; iconos, precio y obtención Provisionales. Chapa Plateada y Chapa Dorada: Aplazadas hasta la decisión del usuario sobre el entrenamiento extremo.
