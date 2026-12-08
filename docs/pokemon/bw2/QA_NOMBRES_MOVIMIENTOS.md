# QA de nombres de movimiento largos

08/12/2026. Gen5 `f9eeee2` y `b990546` (rama `claude-markel/parche-rom`), launcher en `claude-markel/pokemon-bw2-randomizer`.

## Resultado

Los 834 nombres caben en todas las pantallas auditadas de Negro 2 y Blanco 2. No se abrevia ningún nombre. Los más anchos se dibujan con menos espacio entre letras, solo donde no cabrían. La única excepción de texto es Tormenta de Diamantes: el paquete la guardaba cortada como «Tormenta de Diam». Las partidas nuevas usan «Torm. Diamantes», la forma abreviada de los juegos oficiales en español.

## Cómo se mide

- **Por anchura dibujada, no por letras.** `tools/pokemon-fuente-nftr.py` lee la fuente del juego (`a/0/2/3`, archivo 0) con el formato de anchuras de Game Freak (`gf_font.c`). Se comprobó que el avance de cada glifo coincide con la tabla de anchuras en los 5065 glifos de las tres fuentes principales.
- **Medidas de partida.**
  - Los nombres originales llegan a 72 px (Poderreserva).
  - Los modernos llegan a 94 px: Canto Encantador, Homenaje Póstumo y Estruendo Escama.
- **Pantallas y anchuras.** Cada pantalla que muestra un nombre de movimiento se localizó en la descompilación de referencia (`ref-pokebw2`). De cada una se tomó el ancho de la ventana o del mapa de bits, la x de inicio y la alineación. El detalle está en `SCREENS` de `tools/pokemon-atlas-nombres.py`.

## Corrección general en el motor de texto

Gen5 engancha `GFL_TextRndDrawString` justo después de que el renderizador avanza la x de cada carácter. Ese punto está en `0x02021FAA` en Negro 2 y en `0x02021FD6` en Blanco 2, y se reconoce por firma.

1. Mide el resto de la línea con las anchuras de la propia fuente. Se salta los códigos de control `0xF000` y se para en el salto de línea o en el final.
2. Si el texto pasaría del borde derecho del mapa de bits, retrocede x en el exceso repartido entre los huecos que quedan, redondeado y como mucho 2 px por hueco.
3. Las líneas que caben no cambian.

La corrección no depende de cada pantalla: sirve igual en el resumen, la ficha de combate, el tutor, la caja y en cualquier mensaje que llegue al borde. Está en `src/nds/text_fit.rs` y requiere «Actualizar port».

## Atlas

`docs/pokemon/bw2/atlas-nombres/` contiene los archivos de cada edición: `IRES-*` para Negro 2 e `IRDS-*` para Blanco 2.

- **`<edición>-atlas.json`:** medida de los 834 nombres en cada pantalla.
- **`<edición>-<pantalla>.png`:** los nombres que necesitan ajuste, dibujados con la fuente del juego a 2×. Cada nombre ocupa dos filas: arriba sin ajuste, recortado donde lo recortaría el juego, y abajo con el ajuste del runtime. La raya roja es el borde de la ventana.
- **`capturas/`:** capturas reales de la pantalla inferior, antes con el runtime de la Beta 2 (`8f4d062`) y después con el nuevo.

| Pantalla | Origen | Espacio | Caben | Ajustados | Recortados |
|---|---|---|---|---|---|
| Datos del Pokémon, placas de ataque | `p_sta_skill`, mapa de 88 px, x = 3 | 85 px | 797 | 37 | 0 |
| Combate, Pokémon > Movimientos > ataque | `b_plist_bmp`, ventana de 88 px | 88 px | 815 | 19 | 0 |
| Tutor y recordador, ataques que ya sabe | `move_tutor_main`, ventana de 88 px | 88 px | 815 | 19 | 0 |
| Caja, ataques del Pokémon | `box2_bmp`, ventana de 88 px | 88 px | 815 | 19 | 0 |
| Bolsa, fila de MT | `itemmenu_disp`, mapa de 96 px | 96 px | 834 | 0 | 0 |
| PC del Salón de la Fama | dos columnas de 96 px | 96 px | 834 | 0 | 0 |
| Intercambio, resumen ancho y lateral | `pokemontrade_message`, x = 152 y x = 16 | 96 y 112 px | 834 | 0 | 0 |
| Combate, lista de ataques del equipo | `b_plist_bmp`, centrado en 112 px | 112 px | 834 | 0 | 0 |
| Combate, botones de ataque | `btlv_input`, centrado en 128 px | 128 px | 834 | 0 | 0 |

Las dos ediciones dan las mismas cifras porque comparten fuente y nombres.

Ajustar como mucho 2 px por hueco basta con margen: el peor caso pide 9 px repartidos en 15 huecos. En los nombres ajustados, algunos píxeles de letra llegan a tocar la letra vecina: hasta 27 en el resumen y 19 en las ventanas de 88 px. Se leen bien en las capturas reales.

### Capturas reales

| | Antes (Beta 2, `8f4d062`) | Después |
|---|---|---|
| Ficha del ataque en combate, Negro 2 | ![](atlas-nombres/capturas/b2-combate-ficha-antes.png) «Canto Encantado» | ![](atlas-nombres/capturas/b2-combate-ficha-despues.png) |
| Resumen, Negro 2 | ![](atlas-nombres/capturas/b2-resumen-antes.png) «Homenaje Póstum», «Estruendo Escam», «Azote Torrencia» | ![](atlas-nombres/capturas/b2-resumen-despues.png) |
| Ficha del ataque en combate, Blanco 2 | | ![](atlas-nombres/capturas/w2-combate-ficha-despues.png) |
| Resumen, Blanco 2 | | ![](atlas-nombres/capturas/w2-resumen-despues.png) |

Las capturas son de Pikachu con Canto Encantador, Homenaje Póstumo, Estruendo Escama y Azote Torrencial. Se tomaron sobre copias del guardado de QA: `tools/pokemon-qa-combate.py`, `build-pokemon/qa-nombres/plan-nombres.json` y las entradas `build-pokemon/qa-nombres/<ed>-menu.inputs`. Las cuatro ejecuciones dieron PASS y el guardado de origen quedó intacto.

## Tamaño de los búferes

Antes de la Beta 2, un nombre de 16 caracteres salía vacío porque `GFL_StrBufCopy` no copia si el destino es pequeño. Ahora el nombre más largo tiene 16 caracteres.

- Los caminos de nombres de movimiento pasan por `WordSet`, con búferes de 32.
- Gen5 `64f380a` reserva 32 en los botones de ataque y en la lista del equipo en combate.
- La caja usa búferes de 20.
- Los búferes de 16 de `plist_sys` solo formatean niveles y PS.

«Torm. Diamantes» mide 15 caracteres. No se usó «Tormenta de Diamantes» completo, de 21 caracteres, porque no cabría en los búferes de 20 de la caja.

## Tormenta de Diamantes (632)

El paquete de expansión trae el nombre, las mayúsculas y los tres mensajes de uso cortados en «Tormenta de Diam». Al generar una partida, el randomizador los cambia por «Torm. Diamantes», que es la abreviatura de los juegos oficiales en español. El banco conserva su tamaño. La función es `restore_truncated_move_names` en `pokemon/random/src/gen5.cpp`. Las partidas ya creadas no se regeneran y conservan el texto anterior.

## Límites conocidos

- **Tienda de MT.** Cada fila lleva «MTxx nombre» y el precio alineado a la derecha en el mismo mapa de 152 px, así que el ajuste por borde no protege la columna del precio. Hoy las MT conservan sus movimientos originales, que caben. Si el creador nuevo sortea los movimientos de las MT, hay que medir esa fila con el atlas antes de activarlo.
- **Mensajes de combate.** No hay recorte por pantalla: el ajuste solo actúa si una línea llega al borde de la ventana.

## Cómo repetirlo

```powershell
py -3 tools/pokemon-atlas-nombres.py <rom.nds> <expansion.g5rp> docs/pokemon/bw2/atlas-nombres --nombres <partida.g5rp>
```

```powershell
py -3 tools/pokemon-qa-combate.py build-pokemon/qa-nombres/plan-nombres.json --out <salida> --cache <caché con gen5 nuevo> --gen5 <gen5.exe>
```
