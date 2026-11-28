# Inventario de habilidades modernas

Base del inventario. Gen5 `4a3c477`, launcher `ec23b28`. Alcance de 150 IDs (165–314) del CSV fijado de PokeAPI. Se leyó el mismo G5AB v2 en Blanco 2 y Negro 2 con SHA-256 `4eca0d6327c4703763f8c0daea478a37c9ca382acea509065ad7d31232311d6c`. El sorteo se cotejó en `pokemon/random/src/gen5.cpp`. La lista de nombres españoles conserva los del catálogo y distingue las dos variantes de Unidad Ecuestre.

Primer grupo de las 56 sorteables sin manejador, Gen5 `0f2d7fb`. 3 verificadas, 0 parciales, 35 provisionales y 112 pendientes. De las pendientes, 54 se sortean sin efecto y 58 siguen fuera del sorteo. Las pruebas de identificación aisladas se documentan en la fila correspondiente. [Pruebas](TESTS.md#garra-dura-y-fuerza-cerebral--capacidad-21)

Segundo grupo, Gen5 `9865999`. 6 verificadas, 0 parciales, 35 provisionales y 109 pendientes. De las pendientes, 51 se sortean sin efecto y 58 siguen fuera del sorteo. [Pruebas](TESTS.md#peluche-punk-rock-y-escama-de-hielo--capacidad-21)

Grupo de prioridad, Gen5 `6f760bb`. 6 verificadas, 1 parcial, 35 provisionales y 108 pendientes. De las pendientes, 50 se sortean sin efecto y 58 siguen fuera del sorteo. [Pruebas](TESTS.md#alas-vendaval--capacidad-22)

Lote pasivo de potencia y daño, Gen5 `4e9bc90` (capacidad 23) y launcher `ff6df3b`. 14 verificadas, 5 parciales, 29 provisionales y 102 pendientes. De las pendientes, 48 se sortean sin efecto y 54 siguen fuera del sorteo. Transistor, Sal Purificadora, Transportarrocas y Cortante pasan a sortearse. La persistencia de estas IDs es la del mecanismo de IDs anchos ya probado; no se repitió guardado y recarga por habilidad. [Pruebas](TESTS.md#lote-pasivo-de-potencia-y-daño--capacidad-23)

Antibalas, Gen5 `87f13a0` (capacidad 24) y launcher con donante Insonorizar. 15 verificadas, 5 parciales, 29 provisionales y 101 pendientes. De las pendientes, 47 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#antibalas--capacidad-24)

Inmunidades de Pompa y Sal Purificadora, Gen5 capacidad 25. 17 verificadas, 3 parciales, 29 provisionales y 101 pendientes. De las pendientes, 47 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#inmunidades-de-pompa-y-sal-purificadora--capacidad-25)

Pieles, Voz Fluida y Primer Auxilio, Gen5 capacidad 26. 23 verificadas, 3 parciales, 29 provisionales y 95 pendientes. De las pendientes, 41 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#pieles-voz-fluida-y-primer-auxilio--capacidad-26)

Subidas al recibir golpe, Gen5 capacidad 27. 26 verificadas, 3 parciales, 29 provisionales y 92 pendientes. De las pendientes, 38 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#firmeza-hidrorrefuerzo-y-combustible--capacidad-27)

Pulso Cura de Megadisparador, Gen5 capacidad 28. 27 verificadas, 2 parciales, 29 provisionales y 92 pendientes. De las pendientes, 38 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#pulso-cura-con-megadisparador--capacidad-28)

Auras, Gen5 capacidad 29. 27 verificadas, 5 parciales, 26 provisionales y 92 pendientes. De las pendientes, 38 se sortean sin efecto y 54 siguen fuera del sorteo. [Pruebas](TESTS.md#auras-y-rompeaura--capacidad-29)

Absorciones anchas, Gen5 capacidad 30. 29 verificadas, 7 parciales, 26 provisionales y 88 pendientes. De las pendientes, 38 se sortean sin efecto y 50 siguen fuera del sorteo. [Pruebas](TESTS.md#geofagia-cuerpo-horneado-surcavientos-y-termoconversión--capacidad-30)

Habilidades de campo, Gen5 capacidad 31. Categorías sin solapamiento: 33 verificadas, 7 parciales, 2 implementadas sin verificación jugable (Batería y Fuente Energía, de dobles), 24 provisionales y 84 pendientes. De las pendientes, 38 se sortean sin efecto y 46 siguen fuera del sorteo. [Pruebas](TESTS.md#tesoros-del-desastre-batería-y-fuente-energía--capacidad-31)

Nieve y Quitanieves, Gen5 capacidad 36. 33 verificadas, 7 parciales, 3 implementadas sin verificación jugable, 24 provisionales y 83 pendientes. De las pendientes, 37 se sortean sin efecto y 46 siguen fuera del sorteo. [Pruebas](TESTS.md#quitanieves--capacidad-36)

Para el efecto esperado se contrastaron las descripciones y eventos de Showdown. Las diferencias de generación se indican donde afectan al diseño. Las reglas modernas del motor que requieran aprobación se mantienen como referencia hasta decidirlas. Los Pokémon incompatibles con una mecánica de especie o forma permanecen inactivos para esa habilidad. El criterio de salida para cada habilidad incluye efecto real, controles negativos, sorteo y persistencia en ambos ports.

- **S** · Sin anuncio ni gráfico específico del efecto pasivo. Se usa la animación normal del movimiento cuando procede.
- **A** · Aviso contextual en el cuadro nativo de combate, con la acción descrita en su fila. Reutiliza la presentación estándar.
- **R** · Aviso contextual y recurso nativo de subida, bajada, daño, estado o cura indicado. Se reutiliza el recurso que corresponda.
- **T** · Aviso del cambio observable y actualización de tipo en datos y menú. Los conversores de movimientos usan el efecto normal del ataque.
- **F** · Aviso y cambio de forma nativo, con los recursos exigidos por cada forma. Una fila en datos o un sprite estático todavía deja pendiente la presentación en combate.
- **C** · Aviso y visualización del clima o del campo. Si el campo carece de representación nativa, se prueba aparte su soporte y presentación.
- **—** · Sin prueba documentada del efecto en esa edición.
- **ID** · Prueba de identificador o persistencia. **Efecto** · La ejecución real y los controles figuran en el informe enlazado.

Para evaluar un donante se compara el evento, el origen y destino, y las excepciones. Se contabilizan 35 entradas provisionales conectadas en G5AB y cero homologadas por equivalencia exacta. Por ejemplo, Velo Aroma usa Despiste y pierde la protección de los aliados. Guardia Metálica, Guardia Espectro y Armadura Prisma difieren de sus donantes en su modo de interactuar con habilidades que ignoran otras habilidades.

Referencias de datos y comportamiento. [PokeAPI fijado](https://github.com/PokeAPI/pokeapi/tree/de6760be38b60a3024f1d9054330ff265f0dc619/data/v2/csv) · [Eventos de Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts) · [Descripciones de Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/text/abilities.ts) · [Pruebas de Mandíbula Dragón](TESTS.md#mandíbula-dragón-y-formas-compartidas) · [Pruebas de IDs anchos](TESTS.md#habilidades-anchas-sin-colisión-de-un-byte--gen5-capacidad-13)

| ID | Habilidad | Sorteo | Efecto esperado | Implementación actual | Aviso y recursos | Blanco 2 | Negro 2 |
| ---: | --- | :---: | --- | --- | --- | --- | --- |
| 165 | Velo Aroma | Sí | Protege al portador y aliados de Enamoramiento, Anulación, Otra Vez, Anticura, Mofa y Tormento procedentes de movimientos. | Provisional · Despiste (12) | A bloqueo | — | — |
| 166 | Velo Flor | Sí | Protege a los Pokémon Planta aliados de reducciones de estadísticas y estados principales provocados por otros Pokémon. | Provisional · Don Floral (122) | A bloqueo | — | — |
| 167 | Carrillo | Sí | Al comer una baya, recupera además un tercio de los PS máximos. | Ausente | R curación | — | — |
| 168 | Mutatipo | Sí | Cambia al tipo del movimiento antes de usarlo. La referencia moderna limita el cambio a una vez por entrada al campo. | Ausente | T tipo | — | — |
| 169 | Pelaje Recio | Sí | Duplica la Defensa efectiva frente a ataques que consultan Defensa. | Propia · multiplica el daño por 0,5 en golpes físicos y en Psicocarga, Onda Mental y Sable Místico | S | Físico, control especial, Psicocarga y Rompemoldes | Físico, control especial, Psicocarga y Rompemoldes |
| 170 | Prestidigitador | Sí | Roba el objeto del objetivo al acertar un ataque si el portador está sin objeto y el objeto puede transferirse. | Provisional · Hurto (124) | A robo | — | — |
| 171 | Antibalas | Sí | Bloquea los movimientos marcados como bolas o bombas. | Propia · manejadores nativos de Insonorizar con la lista de bombas | A inmunidad | Bomba Lodo bloqueada con aviso, Eco Voz y Placaje sin bloquear, Rompemoldes atraviesa; Insonorizar sigue bloqueando sonidos y no bombas | Bomba Lodo bloqueada con aviso, Eco Voz y Placaje sin bloquear, Rompemoldes atraviesa; Insonorizar sigue bloqueando sonidos y no bombas |
| 172 | Tenacidad | Sí | Sube dos niveles el Ataque Especial cuando un rival le reduce una estadística. | Provisional · Competitivo (128) | R subida | — | — |
| 173 | Mandíbula Fuerte | Sí | Aumenta un 50 % la potencia de los movimientos de mordisco. | Propia | S | Mordisco y control sin mordisco | Mordisco y control sin mordisco |
| 174 | Piel Helada | Sí | Convierte los movimientos Normal elegibles a Hielo. La referencia moderna potencia en un 20 % los convertidos. | Propia · manejador de Normalidad con tipo Hielo y 1,2 sobre la potencia | T tipo | Placaje convertido a Hielo con 1,2 | Placaje convertido a Hielo con 1,2 |
| 175 | Velo Dulce | Sí | Impide que el portador y sus aliados se duerman, incluso con Descanso o Bostezo. El sueño anterior se conserva. | Provisional · Insomnio (15) | A inmunidad | — | — |
| 176 | Cambio Táctico | Sí | Aegislash adopta Filo al atacar o Escudo con Escudo Real. Respeta las condiciones de la acción. | Provisional · Armadura Batalla (4) | F Aegislash | — | — |
| 177 | Alas Vendaval | Sí | Añade +1 de prioridad a movimientos Volador con PS completos según la referencia moderna. | Parcial · cálculo propio, se usa la forma activa al ordenar | S | Orden efectivo, dos controles, sorteo, guardado y recarga. En mega temporal aplica desde el turno siguiente. | Orden efectivo, dos controles, sorteo, guardado y recarga. En mega temporal aplica desde el turno siguiente. |
| 178 | Megadisparador | Sí | Aumenta un 50 % la potencia de pulsos y auras. Pulso Cura recupera tres cuartos de los PS máximos. | Propia · pulsos ×1,5 y Pulso Cura al 75 % | S | Hidropulso y control sin pulso; Pulso Cura de un rival con Megadisparador cura de 5 a 19 PS, sin ella hasta 15 | Hidropulso y control sin pulso; Pulso Cura de un rival con Megadisparador cura de 5 a 19 PS, sin ella hasta 15 |
| 179 | Manto Frondoso | Sí | Multiplica por 1,5 la Defensa mientras haya campo de hierba. | Ausente | S | — | — |
| 180 | Simbiosis | Sí | Tras el consumo del objeto de un aliado elegible, le transfiere el propio. | Provisional · Alma Cura (131) | A transferencia | — | — |
| 181 | Garra Dura | Sí | Aumenta un 30 % la potencia de los movimientos que tengan la bandera de contacto. | Propia | S | Contacto, control sin contacto, dos tipos de mega, guardado y recarga | Contacto, control sin contacto, dos tipos de mega, guardado y recarga |
| 182 | Piel Feérica | Sí | Convierte los movimientos Normal elegibles a Hada y potencia en un 20 % los convertidos según la referencia moderna. | Propia · manejador de Normalidad con tipo Hada y 1,2 sobre la potencia | T tipo | Placaje convertido a Hada con 1,2 y control con Ascuas | Placaje convertido a Hada con 1,2 y control con Ascuas |
| 183 | Baba | Sí | Baja un nivel la Velocidad del atacante cuando un golpe suyo hace contacto. | Ausente | R bajada | — | — |
| 184 | Piel Celeste | Sí | Convierte los movimientos Normal elegibles a Volador y potencia en un 20 % los convertidos según la referencia moderna. | Propia · manejador de Normalidad con tipo Volador y 1,2 sobre la potencia | T tipo | Placaje convertido a Volador con 1,2 | Placaje convertido a Volador con 1,2 |
| 185 | Amor Filial | Sí | Los ataques elegibles golpean dos veces. El segundo golpe tiene un cuarto del daño según la referencia moderna y sus propias interacciones por impacto. | Ausente | A segundo golpe y repetición del impacto | — | — |
| 186 | Aura Oscura | Sí | Aumenta en aproximadamente un tercio la potencia de los ataques Siniestro de todos los combatientes mientras el aura está activa. | Parcial · efecto propio (×1,33, ×0,75 con Rompeaura); donante Más solo para estar en el campo; falta el aviso de entrada | A entrada | Mordisco de ambos bandos ×1,33 con el aura propia o rival, ×0,75 con Rompeaura | Mordisco de ambos bandos ×1,33 con el aura propia o rival, ×0,75 con Rompeaura |
| 187 | Aura Feérica | Sí | Aumenta en aproximadamente un tercio la potencia de los ataques Hada de todos los combatientes mientras el aura está activa. | Parcial · efecto propio como Aura Oscura para Hada; falta el aviso de entrada | A entrada | Prueba unitaria; sin combate con un ataque Hada | Prueba unitaria; sin combate con un ataque Hada |
| 188 | Rompeaura | Sí | Invierte Aura Oscura y Aura Feérica. Los ataques afectados pasan de recibir un aumento a multiplicarse por 0,75. | Parcial · invierte las auras; falta el aviso de entrada | A entrada | Mordisco con Aura Oscura rival ×0,75 | Mordisco con Aura Oscura rival ×0,75 |
| 189 | Mar del Albor | Sí | Activa lluvia intensa que impide los ataques Fuego y limita los cambios de clima mientras se mantenga su fuente. | Ausente | C lluvia intensa | — | — |
| 190 | Tierra del Ocaso | Sí | Activa sol abrasador que impide los ataques Agua y limita los cambios de clima mientras se mantenga su fuente. | Ausente | C sol abrasador | — | — |
| 191 | Ráfaga Delta | Sí | Activa corrientes que neutralizan debilidades debidas al tipo Volador y limitan los cambios de clima mientras se mantenga su fuente. | Ausente | C corrientes | — | — |
| 192 | Firmeza | Sí | Sube un nivel la Defensa tras recibir un golpe de un ataque. | Propia · manejador de Justiciero; +1 Defensa con cualquier golpe | R subida | Placaje sube la Defensa con aviso | Placaje sube la Defensa con aviso |
| 193 | Huida | Sí | Al quedar a la mitad de PS o menos desde por encima del umbral, cambia o escapa si el combate y las condiciones lo permiten. | Provisional · Fuga (50) | A retirada | — | — |
| 194 | Retirada | Sí | Al quedar a la mitad de PS o menos desde por encima del umbral, cambia o escapa si el combate y las condiciones lo permiten. | Provisional · Fuga (50) | A retirada | — | — |
| 195 | Hidrorrefuerzo | Sí | Sube dos niveles la Defensa cuando recibe un ataque Agua que le alcanza. | Propia · manejador de Justiciero; +2 Defensa con ataques Agua | R subida | Pistola Agua: aviso y «ha subido mucho»; Placaje como control | Pistola Agua: aviso y «ha subido mucho»; Placaje como control |
| 196 | Ensañamiento | Sí | Los ataques contra un objetivo envenenado son críticos si el movimiento admite críticos y el objetivo carece de protección contra ellos. | Ausente | S | — | — |
| 197 | Escudo Limitado | Sí | Minior cambia de forma por su umbral de PS. En forma Meteoro se protege de estados principales según las reglas de la forma. | Provisional · Caparazón (75) | F Minior | — | — |
| 198 | Vigilante | Sí | Duplica la estadística ofensiva usada al atacar a un objetivo que acaba de entrar por un cambio durante ese turno. | Ausente | S | — | — |
| 199 | Pompa | Sí | Duplica la estadística ofensiva usada para ataques Agua propios, reduce a la mitad la del rival al recibir ataques Fuego e impide o cura la quemadura. | Propia · daño propio; quemadura con los manejadores de Velo Agua | R inmunidad y cura | Agua emitido, Fuego recibido, Llamasfera bloqueada en Blastoise y control con Torrente | Agua emitido, Fuego recibido, Llamasfera bloqueada en Blastoise y control con Torrente |
| 200 | Acero Templado | Sí | Aumenta un 50 % el daño de sus movimientos Acero mediante el modificador ofensivo. | Propia | S | Cabeza de Hierro | Cabeza de Hierro |
| 201 | Cólera | Sí | Al cruzar la mitad de PS desde arriba por daño de un ataque, sube un nivel el Ataque Especial. | Ausente | R subida | — | — |
| 202 | Quitanieves | Sí | Duplica la Velocidad mientras nieva (nieve de Gen IX en lugar del granizo). | Implementada sin verificación jugable · manejador de Nado Rápido; el runtime le hace pedir nieve en vez de lluvia | S | Traza `weather 3->2` con nieve; el orden no cambia porque el Charizard de prueba sigue siendo más lento al doble | Traza `weather 3->2` con nieve; el orden no cambia porque el Charizard de prueba sigue siendo más lento al doble |
| 203 | Remoto | Sí | Sus ataques dejan de establecer contacto efectivo para las reacciones por contacto. | Ausente | S | — | — |
| 204 | Voz Fluida | Sí | Convierte sus movimientos sonoros elegibles a Agua. | Propia · manejador de Normalidad; los sonoros pasan a Agua | T tipo | Eco Voz convertido a Agua | Eco Voz convertido a Agua |
| 205 | Primer Auxilio | Sí | Añade +3 de prioridad a los movimientos con la propiedad de curación. | Propia · +3 de prioridad en movimientos con bandera de curación | S | Gigadrenado actúa antes que el rival más rápido; Placaje como control | Gigadrenado actúa antes que el rival más rápido; Placaje como control |
| 206 | Piel Eléctrica | Sí | Convierte los movimientos Normal elegibles a Eléctrico y potencia en un 20 % los convertidos. | Propia · manejador de Normalidad con tipo Eléctrico y 1,2 sobre la potencia | T tipo | Placaje convertido a Eléctrico con 1,2 | Placaje convertido a Eléctrico con 1,2 |
| 207 | Cola Surf | Sí | Duplica la Velocidad bajo campo eléctrico. | Ausente | S | — | — |
| 208 | Banco | Sí | Wishiwashi a partir del nivel 20 adopta la forma Banco por encima de un cuarto de PS. Revierte en el umbral inferior. | Provisional · Nado Rápido (33) | F Wishiwashi | — | — |
| 209 | Disfraz | Sí | El primer golpe que alcanza al Mimikyu disfrazado rompe el disfraz. La referencia moderna le resta además un octavo de sus PS máximos. | Provisional · Robustez (5) | F Mimikyu y rotura | — | — |
| 210 | Fuerte Afecto | Sí | Greninja recibe una mejora tras debilitar a un objetivo. La referencia actual sube Ataque, Ataque Especial y Velocidad una vez. La transformación histórica requiere decisión aparte. | Ausente | R subida o forma según regla aprobada | — | — |
| 211 | Agrupamiento | Sí | Zygarde elegible adopta la forma Completa al llegar a la mitad de PS o menos, con el ajuste de PS que corresponde a la nueva forma. | Ausente | F Zygarde | — | — |
| 212 | Corrosión | Sí | Permite al portador envenenar a objetivos Acero o Veneno. Conserva las demás inmunidades de movimiento y estado. | Provisional · Toque Tóxico (143) | S | — | — |
| 213 | Letargo Perenne | Sí | Cuenta como dormido para efectos que consultan ese estado, puede actuar y no recibe estados principales. | Provisional · Insomnio (15) | A inmunidad | — | — |
| 214 | Regia Presencia | Sí | Bloquea movimientos de prioridad aumentada del rival dirigidos al bando que protege. | Ausente | A bloqueo | — | — |
| 215 | Revés | Sí | Al caer por un ataque, resta al atacante tantos PS como perdió el portador en el golpe que lo debilitó. | Ausente | R daño | — | — |
| 216 | Pareja de Baile | Sí | Tras un movimiento de baile ajeno que se ejecuta, intenta repetirlo de inmediato sin gastar sus PP. | Provisional · Ritmo Propio (20) | A y animación del movimiento repetido | — | — |
| 217 | Batería | Sí | Aumenta un 30 % la potencia de los ataques especiales de los aliados. | Implementada sin verificación jugable · ×1,3 a los ataques especiales de un aliado en el campo; donante Más solo para la presencia | S | Prueba unitaria; requiere combate doble | Prueba unitaria; requiere combate doble |
| 218 | Peluche | Sí | Reduce a la mitad el daño de golpes de contacto y duplica el daño de Fuego recibido. Los factores se combinan. | Propia | S | Contacto, Fuego, ambas condiciones, guardado y recarga | Contacto, Fuego, ambas condiciones, guardado y recarga |
| 219 | Cuerpo Vívido | Sí | Bloquea movimientos de prioridad aumentada del rival dirigidos al bando que protege. | Ausente | A bloqueo | — | — |
| 220 | Coránima | Sí | Sube un nivel su Ataque Especial cuando otro Pokémon se debilita. | Provisional · Autoestima (153) | R subida | — | — |
| 221 | Rizos Rebeldes | Sí | Baja un nivel la Velocidad del atacante cuando un golpe suyo hace contacto. | Ausente | R bajada | — | — |
| 222 | Receptor | Sí | Adopta una habilidad transferible del aliado que se debilita. | Ausente | A habilidad adquirida | — | — |
| 223 | Reacción Química | Sí | Adopta una habilidad transferible del aliado que se debilita. | Ausente | A habilidad adquirida | — | — |
| 224 | Ultraimpulso | Sí | Después de debilitar a un Pokémon con un ataque propio, sube un nivel su estadística más alta, sin contar PS ni niveles de combate. | Provisional · Autoestima (153) | R subida | — | — |
| 225 | Sistema Alfa | Sí | Silvally toma el tipo del disco compatible que lleva equipado. | Provisional · Adaptable (91) | T Silvally y recurso de forma si cambia su aspecto | — | — |
| 226 | Electrogénesis | Sí | Activa campo eléctrico al entrar. | Ausente | C campo eléctrico | — | — |
| 227 | Psicogénesis | Sí | Activa campo psíquico al entrar. | Ausente | C campo psíquico | — | — |
| 228 | Nebulogénesis | Sí | Activa campo de niebla al entrar. | Ausente | C campo de niebla | — | — |
| 229 | Herbogénesis | Sí | Activa campo de hierba al entrar. | Ausente | C campo de hierba | — | — |
| 230 | Guardia Metálica | Sí | Impide reducciones de estadísticas por rivales, incluso cuando el ataque ignora habilidades ordinarias. | Provisional · Cuerpo Puro (29) | A bloqueo | — | — |
| 231 | Guardia Espectro | Sí | Con PS completos recibe la mitad del daño de los ataques, incluso si el atacante ignora habilidades ordinarias. | Propia · no la anula Rompemoldes | S | PS completos con y sin Rompemoldes | PS completos con y sin Rompemoldes |
| 232 | Armadura Prisma | Sí | Reduce al 75 % el daño supereficaz recibido, incluso si el atacante ignora habilidades ordinarias. | Propia · no la anula Rompemoldes | S | Supereficaz con y sin Rompemoldes y control neutro | Supereficaz con y sin Rompemoldes y control neutro |
| 233 | Fuerza Cerebral | Sí | Potencia un 25 % los ataques que resulten supereficaces. | Propia | S | Supereficaz, control neutro, guardado y recarga | Supereficaz, control neutro, guardado y recarga |
| 234 | Espada Indómita | Sí | Al entrar, sube un nivel el Ataque. La referencia moderna limita la activación a una vez por combate. | Provisional · Autoestima (153) | R subida | — | — |
| 235 | Escudo Recio | Sí | Al entrar, sube un nivel la Defensa. La referencia moderna limita la activación a una vez por combate. | Provisional · Armadura Batalla (4) | R subida | — | — |
| 236 | Líbero | Sí | Cambia al tipo del movimiento antes de usarlo. La referencia moderna limita el cambio a una vez por entrada al campo. | Ausente | T tipo | — | — |
| 237 | Recogebolas | Sí | Recoge la primera Poké Ball que falla una captura si el usuario puede sostenerla. Requiere el evento de captura fallida, incluso si después cambia el estado del combate. | Ausente | A objeto recuperado | — | — |
| 238 | Pelusa | Sí | Al recibir un ataque, baja un nivel la Velocidad de los demás combatientes afectados. | Ausente | R bajada | — | — |
| 239 | Hélice Caudal | Sí | Sus movimientos ignoran la redirección de objetivos por movimientos y habilidades. | Ausente | S | — | — |
| 240 | Coraza Reflejo | Sí | Refleja al causante las reducciones de estadísticas dirigidas al portador, cuando es posible devolverlas. | Ausente | R reflejo y bajada | — | — |
| 241 | Tragamisil | Sí | Cramorant adopta una forma con presa mediante Surf o Buceo y la lanza al recibir un golpe. Daño y efecto adicional dependen de la presa. | Provisional · Nado Rápido (33) | F Cramorant y disparo de presa | — | — |
| 242 | Acérrimo | Sí | Sus movimientos ignoran la redirección de objetivos por movimientos y habilidades. | Ausente | S | — | — |
| 243 | Combustible | Sí | Sube seis niveles la Velocidad al recibir un ataque que le alcance de Fuego o Agua. | Propia · manejador de Justiciero; +6 Velocidad con Fuego o Agua | R subida | Ascuas: aviso y «ha subido muchísimo»; Placaje como control | Ascuas: aviso y «ha subido muchísimo»; Placaje como control |
| 244 | Punk Rock | Sí | Potencia un 30 % sus ataques sonoros y reduce a la mitad el daño sonoro recibido. | Propia | S | Sonido emitido y recibido, controles sin sonido y con Rompemoldes, guardado y recarga | Sonido emitido y recibido, controles sin sonido y con Rompemoldes, guardado y recarga |
| 245 | Expulsarena | Sí | Levanta tormenta de arena al recibir un ataque. | Ausente | C arena | — | — |
| 246 | Escama de Hielo | Sí | Reduce a la mitad el daño recibido de ataques de categoría especial. | Propia | S | Daño especial y físico, guardado y recarga | Daño especial y físico, guardado y recarga |
| 247 | Maduración | Sí | Duplica los efectos cuantitativos compatibles de las bayas que come. | Ausente | R consumo de baya cuando cambia su efecto visible | — | — |
| 248 | Cara de Hielo | Sí | Eiscue absorbe el primer golpe físico con su Cara de Hielo y cambia de forma. Puede recuperar la protección con clima invernal según las reglas aprobadas. | Provisional · Gélido (115) | F Eiscue y rotura/restauración | — | — |
| 249 | Fuente Energía | Sí | Aumenta un 30 % la potencia de los ataques de aliados adyacentes. | Implementada sin verificación jugable · ×1,3 a los ataques de un aliado en el campo; donante Más (antes Compiescolta, que protegía a los aliados) | S | Prueba unitaria; requiere combate doble | Prueba unitaria; requiere combate doble |
| 250 | Mimetismo | Sí | Cambia el tipo del usuario al del campo y recupera su tipo al acabarse el campo. | Ausente | T tipo y retorno | — | — |
| 251 | Antibarrera | Sí | Al entrar elimina Reflejo, Pantalla Luz y Velo Aurora de los dos bandos. | Ausente | A retirada de barreras | — | — |
| 252 | Alma Acerada | Sí | Aumenta un 50 % la potencia de ataques Acero del portador y de sus aliados. | Parcial · portador y aliado en campo ×1,5 en Acero; el aliado no se ha probado en dobles | S | Cabeza de Hierro del portador | Cabeza de Hierro del portador |
| 253 | Cuerpo Mortal | Sí | Al recibir contacto, aplica el contador de Canto Mortal al atacante y al portador si son elegibles. | Ausente | A cuenta mortal | — | — |
| 254 | Alma Errante | Sí | Intercambia la habilidad con el atacante de contacto si ambas pueden intercambiarse. | Provisional · Cuerpo Maldito (130) | A intercambio | — | — |
| 255 | Monotema | Sí | Aumenta el Ataque en un 50 % y bloquea al usuario en el primer movimiento elegido mientras se mantenga en campo. | Ausente | S | — | — |
| 256 | Gas Reactivo | No | Suprime las habilidades suprimibles de los demás mientras la fuente esté activa y las restaura al desaparecer. | Ausente | A supresión y retorno | ID · guardado/recarga de QA | ID · guardado/recarga de QA |
| 257 | Velo Pastel | No | Evita que el portador y sus aliados se envenenen y cura a sus aliados envenenados al entrar. | Ausente | R inmunidad y cura | — | — |
| 258 | Mutapetito | No | Morpeko alterna sus formas al final del turno. Su forma altera el tipo de Rueda Aural. | Ausente | F Morpeko | — | — |
| 259 | Mano Rápida | No | Da un 30 % de probabilidad de actuar primero dentro de la prioridad del movimiento de daño. | Ausente | A adelanto | — | — |
| 260 | Puño Invisible | No | Los movimientos de contacto atraviesan las protecciones compatibles. | Ausente | S | — | — |
| 261 | Medicina Extraña | No | Al entrar, pone a cero los cambios de niveles de estadísticas de los aliados afectados. | Ausente | R reinicio | — | — |
| 262 | Transistor | Sí | Potencia el uso de ataques Eléctrico a través de la estadística ofensiva. La referencia moderna aplica un 30 %, frente al 50 % histórico. | Propia · 1,3 sobre la potencia | S | Impactrueno, control sin tipo Eléctrico y sorteo | Impactrueno, control sin tipo Eléctrico y sorteo |
| 263 | Mandíbula Dragón | Sí | Multiplica por 1,5 la estadística ofensiva usada por sus ataques Dragón mientras la habilidad esté activa. | Propia | S | Efecto, sorteo y persistencia | Efecto, sorteo y persistencia |
| 264 | Relincho Blanco | No | Sube un nivel el Ataque después de debilitar a un objetivo con un ataque propio. | Ausente | R subida | — | — |
| 265 | Relincho Negro | No | Sube un nivel el Ataque Especial después de debilitar a un objetivo con un ataque propio. | Ausente | R subida | — | — |
| 266 | Unidad Ecuestre (Glastrier) | No | Impide a los rivales comer bayas y sube el Ataque tras un KO causado por un ataque propio. | Ausente | A entrada y subida | — | — |
| 267 | Unidad Ecuestre (Spectrier) | No | Impide a los rivales comer bayas y sube el Ataque Especial tras un KO causado por un ataque propio. | Ausente | A entrada y subida | — | — |
| 268 | Olor Persistente | No | Un atacante de contacto adquiere Olor Persistente si su habilidad puede sustituirse. | Ausente | A habilidad adquirida | — | — |
| 269 | Disemillar | No | Activa campo de hierba después de recibir un ataque que le alcance. | Ausente | C campo de hierba | — | — |
| 270 | Termoconversión | Sí | Impide la quemadura y sube un nivel el Ataque al recibir un ataque Fuego. | Parcial · +1 Ataque con golpes Fuego (manejador de Justiciero); falta la inmunidad a quemadura | R inmunidad y subida | Ascuas sube el Ataque; Placaje como control | Ascuas sube el Ataque; Placaje como control |
| 271 | Coraza Ira | No | Al cruzar la mitad de PS por un ataque, suben Ataque, Ataque Especial y Velocidad y bajan Defensa y Defensa Especial. | Ausente | R cambios de niveles | — | — |
| 272 | Sal Purificadora | Sí | Impide estados principales y reduce a la mitad el daño de los ataques Fantasma. | Propia · daño propio; estados con los manejadores de Defensa Hoja sin requerir sol | A inmunidad a estado | Fantasma, Onda Trueno y Toxisfera bloqueadas, Rompemoldes atraviesa, controles y llegada de la habilidad sorteada | Fantasma, Onda Trueno y Toxisfera bloqueadas, Rompemoldes atraviesa, controles y llegada de la habilidad sorteada |
| 273 | Cuerpo Horneado | Sí | Da inmunidad a ataques Fuego y sube dos niveles la Defensa al bloquearlos. | Propia · manejador de Electromotor con tipo Fuego y +2 Defensa | R inmunidad y subida | Ascuas bloqueada con aviso y «la Defensa ha subido mucho»; Rompemoldes la atraviesa; control con Torrente | Ascuas bloqueada con aviso y «la Defensa ha subido mucho»; Rompemoldes la atraviesa; control con Torrente |
| 274 | Surcavientos | Sí | Da inmunidad a ataques de viento y sube el Ataque al bloquear uno o al recibir Viento Afín del propio bando. | Parcial · manejador de Herbívoro con los movimientos de viento; falta la subida con Viento Afín | R inmunidad y subida | Tornado bloqueado con aviso y +1 Ataque; Placaje como control | Tornado bloqueado con aviso y +1 Ataque; Placaje como control |
| 275 | Perro Guardián | No | Impide cambios forzados por el rival y convierte la bajada de Ataque de Intimidación en una subida. | Ausente | R bloqueo y subida | — | — |
| 276 | Transportarrocas | Sí | Potencia en un 50 % sus ataques Roca a través de la estadística ofensiva. | Propia | S | Lanzarrocas, control sin tipo Roca y sorteo | Lanzarrocas, control sin tipo Roca y sorteo |
| 277 | Energía Eólica | No | Carga al Pokémon cuando recibe un movimiento de viento o cuando se establece Viento Afín en su bando. La carga potencia su siguiente ataque Eléctrico elegible. | Ausente | A carga | — | — |
| 278 | Cambio Heroico | No | Palafin pasa a forma Heroica tras retirarse del campo según las reglas de cambio. | Ausente | F Palafin | — | — |
| 279 | Comandar | No | Tatsugiri entra en un Dondozo aliado elegible. Dondozo recibe +2 en las cinco estadísticas y el motor gestiona el turno y la salida de Tatsugiri. | Ausente | F Tatsugiri y Dondozo, animación de entrada/salida y subida | — | — |
| 280 | Dinamo | No | Carga al Pokémon tras recibir un ataque que le alcance. La carga potencia su siguiente ataque Eléctrico elegible. | Ausente | A carga | — | — |
| 281 | Paleosíntesis | No | En sol o con Energía Potenciadora, aumenta la estadística más alta sin contar PS. La Velocidad recibe un aumento distinto. | Ausente | A activación y desactivación | — | — |
| 282 | Carga Cuark | No | Con campo eléctrico o Energía Potenciadora, aumenta la estadística más alta sin contar PS. La Velocidad recibe un aumento distinto. | Ausente | A activación y desactivación | — | — |
| 283 | Cuerpo Áureo | No | Bloquea movimientos de estado dirigidos al portador por otros Pokémon. Respeta las excepciones globales y de bando. | Ausente | A bloqueo | — | — |
| 284 | Caldero Debacle | Sí | Reduce al 75 % el Ataque Especial de los otros Pokémon afectados, sin acumular copias del mismo efecto. | Propia · ×0,75 a los ataques especiales de los demás, como factor de daño, igual al cambio de estadística salvo el redondeo del motor | A entrada | Pistola Agua rival ×0,75; el portador no se afecta a sí mismo | Pistola Agua rival ×0,75; el portador no se afecta a sí mismo |
| 285 | Espada Debacle | Sí | Reduce al 75 % la Defensa de los otros Pokémon afectados, sin acumular copias del mismo efecto. | Propia · ×4/3 al daño que usa la Defensa de los demás, como factor de daño, igual al cambio de estadística salvo el redondeo del motor | A entrada | Placaje del portador ×4/3 contra Charizard | Placaje del portador ×4/3 contra Charizard |
| 286 | Tablilla Debacle | Sí | Reduce al 75 % el Ataque de los otros Pokémon afectados, sin acumular copias del mismo efecto. | Propia · ×0,75 a los ataques físicos de los demás, como factor de daño, igual al cambio de estadística salvo el redondeo del motor | A entrada | Placaje rival ×0,75; Ascuas sin cambio; el Placaje del portador no se afecta | Placaje rival ×0,75; Ascuas sin cambio; el Placaje del portador no se afecta |
| 287 | Abalorio Debacle | Sí | Reduce al 75 % la Defensa Especial de los otros Pokémon afectados, sin acumular copias del mismo efecto. | Propia · ×4/3 al daño especial contra los demás, como factor de daño, igual al cambio de estadística salvo el redondeo del motor | A entrada | Pistola Agua del portador ×4/3 contra Charizard | Pistola Agua del portador ×4/3 contra Charizard |
| 288 | Latido Oricalco | No | Invoca sol al entrar y aumenta el Ataque del portador mientras le afecta el sol. | Ausente | C sol y anuncio | — | — |
| 289 | Motor Hadrónico | No | Invoca campo eléctrico al entrar y aumenta el Ataque Especial del portador mientras le afecta el campo. | Ausente | C campo eléctrico y anuncio | — | — |
| 290 | Oportunista | No | Copia las subidas de niveles de estadísticas realizadas por Pokémon rivales elegibles. | Ausente | R subida copiada | — | — |
| 291 | Rumia | No | Vuelve a aplicar la baya consumida al final del turno siguiente, si se mantienen las condiciones. | Ausente | R consumo | — | — |
| 292 | Cortante | Sí | Potencia un 50 % los movimientos marcados como cortantes. | Propia | S | Corte, control sin corte y sorteo | Corte, control sin corte y sorteo |
| 293 | General Supremo | No | Potencia sus ataques un 10 % por aliado previamente debilitado del equipo, hasta cinco. | Ausente | A entrada y recuento | — | — |
| 294 | Unísono | No | Al entrar en presencia de un aliado, copia los niveles de estadísticas de ese aliado según las reglas de elección. | Ausente | R copia | — | — |
| 295 | Capa Tóxica | No | Coloca Púas Tóxicas en el lado rival al recibir un ataque físico que alcance al portador. | Ausente | R peligro de campo | — | — |
| 296 | Cola Armadura | No | Bloquea movimientos de prioridad aumentada del rival dirigidos al bando que protege. | Ausente | A bloqueo | — | — |
| 297 | Geofagia | Sí | Da inmunidad a ataques Tierra elegibles y cura un cuarto de los PS máximos al bloquearlos. | Propia · manejador de Absorbe Elec con tipo Tierra | R inmunidad y curación | Bofetón Lodo bloqueado y cura un cuarto (5 → 9 PS); Placaje como control | Bofetón Lodo bloqueado y cura un cuarto (5 → 9 PS); Placaje como control |
| 298 | Poder Fúngico | No | Sus movimientos de estado actúan más tarde dentro de su prioridad e ignoran las habilidades pertinentes del objetivo. | Ausente | S | — | — |
| 299 | Ojo Mental | No | Normal y Lucha pueden alcanzar a Fantasma. Impide bajar su Precisión e ignora los niveles de Evasión del objetivo. | Ausente | S | — | — |
| 300 | Néctar Dulce | No | Al entrar por primera vez, reduce un nivel la Evasión de los rivales afectados. | Ausente | R bajada | — | — |
| 301 | Hospitalidad | No | Al entrar, cura un cuarto de los PS máximos a un aliado adyacente elegible. | Ausente | R curación | — | — |
| 302 | Cadena Tóxica | No | Los ataques que alcancen al rival pueden causarle envenenamiento grave con un 30 % de probabilidad. | Ausente | R intoxicación | — | — |
| 303 | Evocarrecuerdos | No | Ogerpon teracristalizada sube una estadística según su máscara. Requiere dicha mecánica y una forma compatible. | Ausente | F Ogerpon, subida e identidad visual de máscara | — | — |
| 304 | Teracambio | No | Terapagos pasa de la forma Normal a Teracristal al entrar. | Ausente | F Terapagos | — | — |
| 305 | Teracaparazón | No | Terapagos en forma compatible y con PS completos recibe como poco eficaces los ataques que le alcancen según las reglas de la habilidad. | Ausente | S y compatibilidad Terapagos | — | — |
| 306 | Teraformación 0 | No | Terapagos al adoptar la forma Astral por teracristalización elimina el clima y el campo. | Ausente | F Terapagos y retirada del entorno | — | — |
| 307 | Títere Tóxico | No | En Pecharunt, el envenenamiento que causa a un rival también lo confunde, si el objetivo puede confundirse. | Ausente | R confusión | — | — |
| 308 | Turbotaladro | No | Los ataques de contacto atraviesan la protección y hacen un cuarto del daño habitual bajo esa protección. | Ausente | A protección perforada | — | — |
| 309 | Piel Dragontina | No | Convierte movimientos Normal elegibles a Dragón y potencia un 20 % los convertidos. | Ausente | T tipo | — | — |
| 310 | Megasolar | No | Los movimientos se resuelven como si los afectara el sol, sin imponer ese clima a los demás combatientes. | Ausente | S | — | — |
| 311 | Salpicante | No | Quema al atacante que golpea al portador cuando se puede aplicar la quemadura. | Ausente | R quemadura | — | — |
| 312 | Impulso Anguila | No | Otorga las inmunidades de Levitación y aumenta un nivel la estadística más alta tras un KO causado por un ataque propio. | Ausente | R subida e inmunidad Tierra | — | — |
| 313 | Crin de Fuego | No | Multiplica por 1,5 la estadística ofensiva usada por los ataques Fuego del portador. | Ausente | S | — | — |
| 314 | Aura Protectora | No | Reduce a la mitad el daño de los movimientos de contacto recibidos. | Ausente | S | — | — |
