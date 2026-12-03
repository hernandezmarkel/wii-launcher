# Objetos modernos pendientes

Se cruzaron las 135 identidades de G5IT v3 con el catálogo de PokéAPI fijado en `de6760be38b60a3024f1d9054330ff265f0dc619`. Blanco 2 y Negro 2 devuelven el mismo inventario. El primer lote conserva sus 43 ausencias de 44 identidades. El alcance ampliado incluye 91 candidatas contando el primer lote. Baya Hibis ya está incorporada y las otras 90 siguen ausentes. La cifra se obtiene de las familias enumeradas en el generador. El cierre definitivo requiere resolver los objetos de formas especiales y los que dependen de reglas de obtención.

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

El primer candidato es Crêpe Luminalia (`lumiose-galette`, PokéAPI 728). Cura los problemas de estado y puede usar el flujo nativo de Cura Total. Sus pruebas deben cubrir un Pokémon con estado, uno sano y la conservación de la cantidad al cancelar, guardar y recargar. El icono está localizado como referencia y su reutilización queda por comprobar. [Icono de Crêpe Luminalia](https://github.com/PokeAPI/sprites/blob/master/sprites/items/lumiose-galette.png)

Asignar un ID nuevo exige resolver primero la frontera 638. `expansion_item_ids` en `pokemon/random/src/expansion.cpp` rechaza IDs superiores. `GetItemGraphicsDatID`, `PML_ItemArcHandleReadFile`, `PML_ItemReadDataFile` y las funciones de nombre y descripción en la referencia nativa sustituyen esos IDs por `ITEM_NONE`. Los bolsillos e iconos tienen tablas indexadas por ID y `src/nds/items.rs` limita su escritura a 638.

La prueba de guardado de ambas ediciones escribe 639 en los dos bancos de una copia de QA y coteja sus checksums. Al entrar en combate la lectura efectiva devuelve 0 y el guardado posterior escribe 0 en ambos bancos. El control con ID 50 conserva el objeto. `poke_tool.c` filtra `PKM_PARAM_ITEM` a la lectura y a la escritura. `BattleMon_Create` aplica un segundo filtro y `BattleMon_WriteToSrc` vuelca su resultado al Pokémon. Los casos están en `cierre-objeto-frontera-ajustado`. [Pruebas](TESTS.md#auditoría-de-combate-y-frontera-de-objetos--03122026)

### Persistencia del primer ID ampliado

El runtime `2e68b2a` reconoce una entrada de G5IT con donante nativo en las tres comparaciones de objeto equipado. En ARM9 son las instrucciones `0201E0F6` y `0201E636` para Negro 2, y `0201E122` y `0201E662` para Blanco 2. En ov167 son `021BA59A` y `021BA5BA` respectivamente. Las firmas Thumb acotan los ganchos 108 y 109 a esas rutas.

El canario de QA registra 639 con donante 28 en G5IT. En ambas ediciones, el combate y los dos bancos guardados conservan 639. Los controles conservan el ID nativo 50 y descartan 639 y 640 cuando carecen de registro. Los ocho resultados se guardan en `objetos-639-b2` y `objetos-639-w2`. La entrada de prueba se genera localmente, en el desplazamiento `16 + 8 × 639` del auxiliar G5IT v3, con los bytes `00 00 1c 00 1c 00 00 00`. El plan `plan-objetos-639-registrado.json` usa copias de estado y dos variantes de la tabla.

El plan `plan-objetos-639-recarga-hierba.json` carga las dos partidas resultantes en otra ejecución y confirma el 639 en el siguiente combate, con el guardado intacto. Los primeros replays de recarga salieron de la hierba sin combatir. Se corrigieron los desplazamientos. Informes en `objetos-639-recarga` y `objetos-639-recarga-hierba`.

La integración de Crêpe Luminalia sigue en desarrollo. Además de datos, nombre e icono, se deben adaptar `sItemPockets`, `sItemNameOrder` y la tabla `inBag` que llena `BagSave_GetOwnedItemFlags`. El Espacio Libre tiene 21 palabras de 32 bits en el guardado y varios recorridos terminan en 638. La ampliación debe tener en cuenta el tamaño de esas estructuras. Después se podrá validar obtención, uso, consumo y recarga desde bolsa y tienda en ambas ediciones.
