# Intercambios prodigiosos (Gen V, ediciones españolas)

Opción del randomizador «Intercambios prodigiosos» (`wonderTrades`, apagada por defecto). Con ella, los personajes que piden
un intercambio dan un Pokémon sorteado en el momento y aceptan cualquiera.

## Qué cubre
- Los 6 intercambios con nombre: Petilil/Cottonee (uno por edición), Gigalith/Emolga, Tangrowth/Mantine, Rotom/Ditto,
  Ambipom/Excadrill y Alakazam/Hippowdon.
- Julián y Belinda (los amigos del Videomisor, 24 ofertas).

## Cómo funciona
- **Runtime** (`gen5-recomp`, `src/nds/wonder_trade.rs`, `GEN5_WONDER_TRADE`, capacidad `wonderTrade: 1`): tres ganchos en
  los overlays 33 y 36. Uno acepta cualquier especie en `FieldTradeCheck`; otro reescribe en memoria la oferta con la
  especie sorteada y el nivel del Pokémon entregado; el tercero restaura el apodo (nombre de la especie). La ROM y las
  partidas guardadas no se tocan; sin el archivo, los ganchos no hacen nada.
- **Sorteo**: reloj del sistema, así que cada intercambio es distinto (`GEN5_WONDER_SEED` lo fija para pruebas). Especie
  distinta a la entregada y con nivel mínimo ≤ nivel del Pokémon (etapa y fuerza); el nivel recibido es el del entregado.
  IVs, naturaleza, sexo y habilidad al azar; sin objeto. Se conservan el nombre y el ID del entrenador original del NPC,
  por lo que la obediencia por nivel funciona como en el juego.
- **Launcher**: `intercambios.bin` (G5WT v1) con las especies de la partida (respeta expansión, generaciones y filtros),
  sin legendarios, singulares ni ultraentes. Los diálogos (bancos de historia 193, 529, 537, 555, 594, 628 y 673) se
  reescriben y solo sugieren la sorpresa. Con esta opción los cambios de nombre de «Intercambios» no se aplican.
- Manifiesto: `wonderTradeFormat=1` y `wonderTradeSha256`; el launcher rechaza un runtime sin la capacidad.

## Decisión de diseño
Opción del launcher, no siempre activa: necesita un puerto actualizado y no cambia los perfiles ni las partidas existentes.
Solo ediciones españolas (Negra 2 `IRES` y Blanca 2 `IRDS`), porque los ganchos y textos dependen de esas ROM.

## Pendiente de comprobar en emulador
Los ganchos están verificados por pruebas unitarias y desensamblado estático de las dos ROM; no se ha jugado un
intercambio real de principio a fin.
