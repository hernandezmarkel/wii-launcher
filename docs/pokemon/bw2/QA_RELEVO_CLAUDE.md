# Auditoría del motor de combate · Gen5 105

## Auditoría del 03/12/2026

Punto de partida del launcher `058fb91` y runtime `b4db5de`. Los escenarios nuevos usan Blanco 2 y Negro 2 españoles, equipos de QA y parches locales. Las trazas `gen5-qa` registran el servidor. Las líneas `gen5-client-qa` leen el cliente visible y las capturas muestran sus mensajes y estados. Los planes e informes están en `build-pokemon/qa-auditoria-combate`.

`cobertura-cierre-2026-12-03.json` cruza las 150 habilidades, los 275 movimientos y las 135 altas de objetos con la matriz. En las habilidades quedan 59 parciales, 17 provisionales y ocho sin prueba jugable. En movimientos hay 180 fichas que requieren implementar o validar el efecto. El resultado identifica cada ficha con su ID y su ubicación en el inventario.

### Paleosíntesis y Carga Cuark omiten el aumento de Velocidad

- **Esperado.** Con sol o Campo Eléctrico respectivamente, la Velocidad más alta recibe ×1,5 y determina el orden. El portador con Velocidad 17 debe actuar antes de Magikarp con 19–22. En los controles gana Magikarp.
- **Observado.** Magikarp (ID de combate 12) actúa primero en los cuatro casos activos, igual que en los ocho controles. Squirtle tiene `stats=[5,6,7,8,17]`. B2 y W2. Gravedad media. Falta la implementación de Velocidad, descrita como pendiente en el inventario.
- **Reproducción.** `plan-cierre-velocidad-rival-fijado.json`. Squirtle con 281 o 282 usa Salpicadura de prioridad 0. Magikarp usa Placaje y fija el campo con Sequía o Motor Hadrónico. El parche sitúa su Velocidad base en 160 para que su Velocidad efectiva normal quede entre 17 y 25 en los fixtures.
- **Evidencia y ruta.** `cierre-velocidad-rival-fijado/*/battle.json`, eventos `entrada` y primera `accion`. `src/nds/abilities.rs` del runtime aplica las variantes ofensivas y defensivas en `modern_damage_ratio`. La Velocidad se resuelve en la ruta de orden de acciones.

> Aplica ×1,5 a la Velocidad efectiva cuando Paleosíntesis o Carga Cuark elijan esa estadística. Usa el cálculo de orden de acciones y verifica que el aumento se active y cese con el clima o campo. Debe ganar Squirtle en los cuatro casos activos y Magikarp en los ocho controles. Comprueba también empates, supresión y la conservación de los aumentos de Ataque y Defensa. [Referencia de Carga Cuark y Paleosíntesis](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### Termoconversión permite la quemadura de Chorro de Vapor

- **Esperado.** Chorro de Vapor sigue infligiendo daño de tipo Agua. Termoconversión y Velo Agua impiden la quemadura. El control ordinario recibe la quemadura. Ascuas sin quemadura sube un nivel el Ataque con Termoconversión.
- **Observado.** Chorro deja a Squirtle en 39/40 PS y con estado 4 de quemadura tanto con Termoconversión como con la habilidad de control. Con Velo Agua queda sin estado. Ascuas conserva la subida de Ataque de etapa 6 a 7. B2 y W2. Gravedad media. Falta la inmunidad de la habilidad.
- **Reproducción.** `plan-cierre-combate-lote-1.json`, casos `vapor-*` y `ascuas-*`. El fixture conserva el tipo y efecto de Chorro y fija al 100 % su tirada de quemadura. El caso Ascuas fija la tirada en 0 para aislar la subida de Ataque.
- **Evidencia y ruta.** `cierre-lote1-b4db5de/*-vapor-*/battle.json` y `screens/frame-14400.png`. El cliente de ambas ediciones muestra «QUE» con Termoconversión. Ver `hit_raise`, `justified_type` y los eventos de estado en `src/nds/abilities.rs`.

> Incorpora la inmunidad a quemadura de Termoconversión por la ruta nativa de condiciones. Conserva el daño y la subida al recibir ataques de Fuego. Verifica Chorro de Vapor, Fuego Fatuo, Ascuas, habilidades suprimidas y el control con Velo Agua. En ambos juegos, confirma estado efectivo del servidor y marcador del cliente. [Referencia de Termoconversión](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### Cola Armadura deja pasar la prioridad de Alas Vendaval

- **Esperado.** El Picotazo de un rival sano con Alas Vendaval tiene prioridad +1 y Cola Armadura lo bloquea. Picotazo sin aumento acierta y Ataque Rápido sigue bloqueado.
- **Observado.** Alas Vendaval registra `priority 7->8` y Cola Armadura registra `blocked false`. El objetivo baja de 40 a 39 PS en B2 y de 40 a 36 PS en W2 en la pasada auditada. El cliente conserva esos PS al abrir el menú. Ataque Rápido y los controles pasan. Gravedad media. Fallo del motor.
- **Reproducción.** `plan-cierre-combate-lote-1.json`, casos `armadura-prioridad-alas`, `armadura-prioridad-nativa`, `armadura-sin-prioridad` y `armadura-control-alas`. Magikarp con Alas Vendaval y Picotazo es una combinación admisible de Randomlocke.
- **Evidencia y ruta.** `cierre-lote1-b4db5de/*-armadura-*/report.txt` y `battle.json`. `src/nds/abilities.rs`, `soundproof_flag` lee la prioridad del registro del movimiento. El cálculo efectivo se registra en `move_priority`.

> Haz que Cola Armadura, Regia Presencia y Majestad compartan la prioridad efectiva de la acción y comprueben que el objetivo pertenece al bando protegido. Conserva la distinción entre prioridad de un movimiento y adelantamientos de orden como Garra Rápida. Prueba Picotazo con Alas Vendaval y sin ella, Ataque Rápido y ataques a un aliado del portador en dobles y triples. Comprueba el daño, el mensaje y los PS del cliente. [Referencia de Cola Armadura](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### Cuerpo Áureo bloqueaba Fuego Fatuo con Rompemoldes

- **Esperado.** Cuerpo Áureo bloquea Fuego Fatuo de un rival con una habilidad ordinaria. Rompemoldes permite que Fuego Fatuo queme al objetivo.
- **Observado en `b4db5de`.** El estado sigue vacío al terminar la acción del rival con Rompemoldes en ambos juegos. El control sin Cuerpo Áureo recibe estado 4. Gravedad media. Fallo del motor corregido en `6bbd3cf`.
- **Reproducción y ruta.** `plan-cierre-combate-lote-2.json`, casos `aureo-fatuo`, `aureo-rompemoldes` y `fatuo-control`. `src/nds/abilities.rs`, `move_condition_fails` aplicaba un bloqueo ajeno a la supresión nativa de habilidades.
- **Evidencia y aceptación.** Doce casos pasan con el runtime corregido en `cierre-aureo-regresion`. Rompemoldes, Turbollama, Terravoltaje y Micelio permiten la quemadura. El atacante ordinario sigue bloqueado y el control sin Cuerpo Áureo se quema. `screens/frame-14400.png` confirma «QUE» con Rompemoldes y su ausencia en el control con Cuerpo Áureo.
- **Control múltiple.** En cuatro replays de dobles de `cierre-aureo-dobles`, dos Gruñidos rivales dejan al aliado en etapa 4. El portador de Cuerpo Áureo queda en 6 frente a rivales ordinarios y en 4 con Rompemoldes. Las etapas coinciden en servidor y cliente en ambos juegos.
- **Supresión y tres plazas.** Bilis anula Rompemoldes y Fuego Fatuo vuelve a bloquearse. En triples, el combatiente central conserva la etapa 6 con Cuerpo Áureo y el control cae a 3 tras tres Gruñidos. En rotatorios, la plaza 1 rota al frente, conserva la etapa 6 con Cuerpo Áureo y cae a 5 sin la habilidad. Se comprobaron las etapas del cliente en ambas ediciones. Ver `cierre-aureo-suprimido` y `cierre-aureo-tres-plazas`.

> Si reaparece, revisa que el bloqueo de Cuerpo Áureo respete la habilidad activa del usuario. Repite Fuego Fatuo con Rompemoldes activo y suprimido por Bilis y los controles dirigidos de Gruñido en dobles, triples y rotatorios. Coteja el estado o las etapas en servidor y cliente en ambas ediciones. [Referencia de Cuerpo Áureo](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### Incidencias de las pruebas y cobertura restante

- **Fallo de la herramienta.** El patrón de Desahogo omitía la frase `power ratio`. Se corrigió el plan y se reevaluaron las cuatro trazas originales. Gruñido deja el Ataque en etapa 5 y duplica la potencia. Respondón deja la etapa en 7 y mantiene el factor base. El cliente muestra las etapas correspondientes al abrir el siguiente menú. Ver `cierre-lote2-b4db5de/desahogo-recomprobado.json`.
- **Prueba inconclusa original.** El primer fixture de Carga Cuark en Blanco 2 dejó a Magikarp en Velocidad 11 en una variante. Su rival con 12 ya podía ganar sin aumento. El rango revisado deja al rival por encima de 17 y por debajo del umbral con ×1,5. Solo esta tanda sustenta el defecto de Velocidad.
- **Fallo de la herramienta y límite confirmado.** El primer plan del ID 639 carecía del campo `item` y también falló su control. Tras insertarlo y decodificar los dos bancos antes del replay, el 50 se conserva y el 639 se convierte en 0. La lectura, escritura e inicialización de combate tienen límites independientes. [Frontera](INVENTARIO_OBJETOS.md#primera-incorporación-y-frontera-del-motor)
- **Combinaciones verificadas.** Dinamo y Baya Aranja en Squirtle. Placaje activa la carga, consume una sola Aranja y deja 30 PS en servidor y cliente. Impactrueno aplica ×2. Los controles con Gruñido o Pistola Agua conservan el factor base. Homenaje Póstumo ejecuta el golpe y consume un PP con cero, uno y dos debilitados. Se observaron factores ×1, ×2 y ×3 respectivamente. Rueda Aural de Morpeko alcanza dos veces y cambia de Eléctrico a Siniestro después de Mutapetito. Pikachu con la misma habilidad no cambia de forma ni inflige daño con ese movimiento.
- **Cobertura abierta.** Quedan Plegaria Vital en múltiples, cambios de forma durante rotaciones consecutivas, acumulación de Puño Furia tras cambios, activación y cese de campos, reacciones de contacto y reglas que copian habilidades. Los inventarios conservan los estados de las mecánicas que todavía carecen de su implementación definitiva.

## Corrección del 03/12/2026

Runtime `b8f0c3d` sobre `2e68b2a`. Launcher con los planes de ChatGPT y los de Claude en `build-pokemon/qa-auditoria-combate`. El plan nuevo `plan-claude-prioridad-estados-velocidad.json` tiene 45 casos por edición y aprobó 90 de 90 en `claude-pev-2`. Un caso de Negro 2 terminó sin combate por un fallo de arranque y pasó al repetirlo en `claude-pev-2r`.

- **Cola Armadura.** Causa: `soundproof_flag` leía la prioridad base del movimiento y la protección de aliados no existía. En dobles, además, los movimientos de área no consultan el manejador donante, así que el portador quedaba sin protección. Solución: `effective_priority` toma la prioridad que el motor calculó para la acción. `ally_priority_guard`, llamada en la comprobación de «no afecta» de cada objetivo, protege al portador y a su bando para Cola Armadura, Regia Presencia y Cuerpo Vívido. Rompemoldes, Turbollama, Terravoltaje y Gas Reactivo la anulan. Pruebas: Picotazo con Alas Vendaval, Ataque Rápido, Velocidad Extrema y Absorber con Triaje se bloquean. Gruñido con Bromista no baja el Ataque en individuales, dobles (portador y aliado), triples (aliado lateral) ni rotatorio. Los controles bajan a 5, 4/4, 3 y 5. Gruñido sin prioridad, Absorber sin Triaje, Placaje y Rompemoldes aciertan. Campo Psíquico bloquea Ataque Rápido y Gruñido con Bromista, no Placaje.
- **Termoconversión.** Causa: no había inmunidad, solo la subida de Ataque. Solución: `ability_blocks_condition` en `terrain_condition`, la comprobación común de `ServerControl_AddConditionCheckFail` para cualquier fuente. `condition_ability_cure` cura al portador quemado al entrar, al cerrar cada movimiento y al final del turno. Pruebas: Chorro de Vapor y Fuego Fatuo no queman, Ascuas da +1 una vez y el control se quema. Con Rompemoldes la quemadura entra y se cura al terminar la acción. Velo Agua sigue igual. El portador que entra quemado se cura y el control conserva el estado 4. El cliente no muestra «QUE» (`claude-pev-2/w2-termo-fuego-fatuo/.../frame-14400.png`).
- **Paleosíntesis y Carga Cuark.** Causa: la Velocidad no tenía ruta y la elección de estadística se repetía en cada cálculo. Solución: `paradox_stat` fija la estadística más alta con etapas al activarse; en empate gana la primera en el orden Ataque, Defensa, At. Esp., Def. Esp., Velocidad. Cesa sin sol o campo, al debilitarse, al cambiar o con la habilidad suprimida. `paradox_speed` aplica ×1,5 en el cálculo de Velocidad (gancho 110). El daño sigue con ×1,3 en `modern_damage_ratio`, sin etapas. Pruebas: con Velocidad 17 contra el rival de base 160 gana Squirtle y el control pierde. Con Ataque 30 o empate de Ataque o Defensa con Velocidad no hay aceleración. La parálisis anula la ventaja. Pañuelo Elegido con Velocidad 11 solo gana con la habilidad. Carga Cuark aplica ×1,5 tras fijar el rival el campo y no acelera sin campo.
- **Planes de ChatGPT y regresiones.** `plan-cierre-velocidad-rival-fijado` pasa 12/12. `plan-cierre-combate-lote-1` pasa 28/30 con todos los casos de Chorro, Ascuas y Cola Armadura. Fallan dos controles de Paleosíntesis en Blanco 2 porque el rival sin fijar sacó Velocidad 11 contra 12, como el fixture ya descartado. En la pasada anterior ese defecto apareció en los controles de Carga Cuark de Negro 2. Cuerpo Áureo pasa 26/26 en sus cuatro planes y `plan-regresiones-5d2959c` pasa 8/8. Todo está en `claude-reg`.
- **Inconclusos.** Espacio Raro, Viento Afín y el fin del clima o campo con la habilidad activa no tienen replay propio; la ruta queda cubierta por el cálculo nativo de Velocidad. Alas Vendaval con PS reducidos no se probó porque el fixture no fija los PS del rival. Llama Corporal no se probó por su tirada del 30 %; usa la misma comprobación común que Fuego Fatuo. Mano Rápida no tiene replay nuevo.

## Revalidación de 5d2959c

Se recompiló el runtime `5d2959c`, que incluye `e17a6c0`, y se reutilizaron los overlays españoles con los ganchos 105 y 106. El launcher `16d74e3` registra los primeros resultados del relevo.

- **Mutatipo y Líbero.** Danza Espada convierte a Charizard en Normal y consume un PP en ambas ediciones. Las pruebas nuevas de `regresiones-5d2959c` verifican el estado al cerrar la acción.
- **Pareja de Baile.** El portador copia la Danza Espada del rival y gana +2 de Ataque en ambas ediciones. Salpicadura consume su PP habitual y el baile copiado no consume otro. El control sin la habilidad conserva el Ataque neutro.
- **Receptor, Reacción Química y Coránima.** Se cotejaron las trazas archivadas de Claude del KO aliado en ambas ediciones. Receptor y Reacción Química reciben Potencia. El control de Receptor con Superguarda conserva la habilidad. Coránima pasa de etapa 6 a 7 de Ataque Especial.
- **Unísono tras un relevo.** En ambos juegos, Pikachu usa Danza Espada y el segundo aliado se debilita con Autodestrucción de potencia 1. El portador pasa de la reserva a la plaza 2 y queda con +2 de Ataque. El control sin Unísono entra en la misma plaza con Ataque neutro. Las pruebas están en `unisono-5d2959c` para Blanco 2 y `unisono-relevo-b2-5d2959c` para Negro 2.

### A6 restante. Unísono se adelanta a Espada Indómita

El fallo de esta sección corresponde a `5d2959c`. En `b4db5de` se corrigió el orden de entrada. Los planes de `ae9ec01` confirman las etapas del servidor y una lectura posterior de la memoria confirma las del cliente en ambos juegos. [Resultados](TESTS.md#lectura-de-las-etapas-en-el-cliente)

- **Escenario y gravedad.** Dobles al iniciar el combate en Blanco 2 y Negro 2 españoles. Media. Sale un Pikachu rápido con Espada Indómita junto a un Charizard más lento con Unísono. Se confirma Salpicadura con los dos.
- **Esperado.** Al comenzar la primera acción ambos tienen +1 de Ataque. El control con Mar Llamas conserva a Charizard en la etapa neutra.
- **Observado.** En ambos juegos Pikachu llega a etapa 7 y Charizard sigue en 6, igual que el control. La traza `ability 294 mon 1 copies ally 0 stages [6, 6, 6, 6, 6, 6, 6]` precede a `ability 234 mon 0 stat 3->1`.
- **Ruta y evidencia.** `after_switch_in` llama a `costar` antes de que se procese la mejora de Espada Indómita. Ambos están en `src/nds/abilities.rs` del runtime. Los cuatro casos de `unisono-orden-5d2959c` conservan la traza, capturas y copia del guardado. `plan-unisono-orden-5d2959c.json` reutiliza el plan de envío inicial, con 53 500 fotogramas para alcanzar la primera acción.

> Ajusta el orden de Unísono al resolver el lote de entradas. Debe copiar las etapas efectivas después de Espada Indómita y enviar las mismas etapas al cliente antes de la primera acción. Conserva la copia de un aliado ya activo tras un relevo. Verifica +1 de Ataque para ambos en el envío inicial, +2 copiado después de Danza Espada en el relevo y etapa neutra en los controles sin Unísono, en Blanco 2 y Negro 2. [Prioridad de Unísono en Pokémon Showdown](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

## Auditoría semántica · 02/12/2026

Punto de partida del runtime `036c502` y del launcher `477752c`. Las fichas siguientes distinguen el resultado de combate del estado de ejecución del replay. Las ROM españolas se leyeron desde las cachés de QA y cada ejecución usó una copia de la partida. Los resultados nuevos están en `build-pokemon/qa-auditoria-combate`. El informe histórico permanece al final.

### Plegaria Vital (904)

En Negro 2 y Blanco 2, el selector se abre antes de ejecutar el movimiento y muestra «REVIVIR». Confirmar la segunda plaza debilitada revive a esa plaza a 9/19 PS y reduce los PP de Plegaria Vital de 15 a 14. La otra plaza sigue debilitada. El botón Atrás del selector permite volver a movimientos y elegir Salpicadura. Con las teclas DS, tras entrar mediante un toque, la primera pulsación de B muestra el cursor y la segunda cancela. El control de teclado registra Salpicadura con 39 PP y Plegaria Vital conserva sus 15 PP. En los guardados confirmados la plaza revivida conserva 10/20 PS tras el recálculo del equipo fuera del combate. Se validaron los checksums en ambos bancos.

Evidencia en `plegaria` para la etiqueta visual, `plegaria-dirigida` para trazas, PP y guardado y `plegaria-recarga-menu-2` para la reapertura del equipo. Las capturas `frame-06000.png` de ambos juegos muestran 10/20 PS en el Pokémon revivido y 0/20 en el otro debilitado. El caso usa una expansión preparada con el índice de texto «REVIVIR» en los bytes 12–13 de G5IT. Las expansiones preparadas anteriores necesitan regenerarse para recibir el mensaje y el índice.

### A1. Mutatipo (168) y Líbero (236) omiten movimientos de estado

- **Esperado.** Charizard cambia de Fuego/Volador a Normal al ejecutar Danza Espada como su primer movimiento de tipo distinto. El siguiente ataque de tipo diferente mantiene Normal durante esa entrada.
- **Observado.** Danza Espada se ejecuta y consume 1 PP. Los tipos al finalizar la acción siguen siendo `[9, 2]`. Los controles con Pistola Agua convierten el tipo correctamente a `[10, 10]` para ambas habilidades.
- **Reproducción.** `plan-inicial.json`, casos `mutatipo-estado`, `libero-estado`, `mutatipo-dano` y `libero-dano`. Individual, Charizard nivel 5 frente al rival de Salpicadura, con una asignación de habilidad posible en Randomlocke.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Media.
- **Archivos y evidencia.** `src/nds/abilities.rs` aplica el cambio solo en la ruta de potencia. `lote-1/*-estado/battle.json` registra tipos, PP y etapas al finalizar la acción.
- **Aceptación.** Verificar un solo cambio efectivo por entrada, reinicio tras volver al campo, tipo correcto antes del cálculo de daño y de la acción rival, habilidad suprimida y acciones impedidas. Cubrir individuales y un combate múltiple.

> Lleva Mutatipo y Líbero a un punto común de ejecución de movimientos de daño y de estado. Sincroniza los tipos del servidor y el cliente y respeta las excepciones de movimientos llamados, reflejados o robados. Conserva el orden de daño y la regla de una activación por entrada. Reproduce Danza Espada y Pistola Agua con los controles de A1 en las dos ediciones. [Referencia de Mutatipo](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

### A2. Receptor (222) y Reacción Química (223) pierden el primer KO

- **Esperado.** Al caer el aliado con Garra Dura, el portador en campo adquiere el ID 181. Con Multitipo (121), conserva su habilidad.
- **Observado.** Autodestrucción deja al aliado en 0 PS en el primer turno. El superviviente conserva 222 o 223 al terminar el turno. El control con Multitipo conserva la habilidad esperada.
- **Reproducción.** `plan-inicial.json`, casos `receptor-transferible`, `quimica-transferible` y los dos `restringida`. Dobles, con potencia 1 en Autodestrucción para que solo caiga el aliado que la usa.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Alta para las dos habilidades.
- **Archivos y evidencia.** `src/nds/abilities.rs`, `receiver_turn_end` y `TURN_HP` comparan con una captura de fin de turno que todavía está vacía durante el primer KO. `lote-1/*-transferible/battle.json` registra el KO y la habilidad efectiva.
- **Aceptación.** Transferir desde el primer KO válido y desde uno posterior. Comprobar el efecto real de Garra Dura en el siguiente movimiento, donante prohibido, rival abatido, portador en reserva y restauración de la habilidad guardada.

> Implementa Receptor y Reacción Química en el evento efectivo de debilitamiento del aliado. Actualiza el registro de manejadores y la copia del cliente al adquirir la habilidad. Valida donantes permitidos y prohibidos, el orden dentro del turno y los portadores fuera de campo. Repite el fixture A2 en ambas ediciones. [Referencia de habilidades](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

### A3. Coránima (220) omite el KO de un aliado

- **Esperado.** El portador activo gana un nivel de Ataque Especial cuando otro Pokémon se debilita.
- **Observado.** Un aliado acaba en 0 PS por Autodestrucción y el portador de Coránima conserva todos los niveles en 6, valor neutro, hasta terminar el turno.
- **Reproducción.** `plan-inicial.json`, caso `coranima-transferible`, combate doble con Pikachu al que se asigna Coránima y aliado que se debilita por Autodestrucción.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Media.
- **Archivos y evidencia.** `src/nds/abilities.rs`, tratamiento de `SOUL_HEART` en la transformación de trabajos y donante Autoestima. Ver `lote-1/*-coranima-transferible/battle.json`, eventos tras la acción y al final del turno.
- **Aceptación.** Una subida por cada KO de otro combatiente, por daño directo, autodebilitamiento o residual. Verificar varios KO, límite de etapas, portador debilitado o en reserva y regresión de Autoestima.

> Dispara Coránima desde el evento real de debilitamiento para cada portador activo y elegible. El registro de KO propio de Autoestima debe seguir aplicándose solo a esa familia. Comprueba el nivel de Ataque Especial tras el KO del aliado y tras dos KO en un movimiento de área, con controles de reserva y supresión en las dos ediciones. [Referencia de Coránima](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

### A4. Chorro de Vapor (633) dejaba congelado al objetivo · Corregido

- **Esperado.** Al acertar, Chorro de Vapor descongela al objetivo y conserva su tipo Agua. También descongela al usuario que lo ejecuta.
- **Observado en `036c502`.** Rayo Hielo deja a Magikarp congelado. Chorro de Vapor reduce sus PS y el estado continúa en la traza posterior a la acción. Pistola Agua sirve de control.
- **Reproducción.** `plan-vapor.json`, casos `vapor-objetivo`, `agua-objetivo`, `vapor-usuario` y `ascuas-objetivo`. Los ajustes de precisión, potencia y prioridad de Rayo Hielo en el fixture aseguran congelación y orden en el primer turno.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Media.
- **Archivos y evidencia.** `src/recomp/hle.rs` y `src/nds/abilities.rs`. El gancho 104 en ov167 reutiliza la descongelación que aplica Fuego. Las trazas en `vapor-verificacion` muestran que Magikarp queda descongelado con Chorro de Vapor o Ascuas y congelado con Pistola Agua.
- **Aceptación comprobada.** Usuario congelado vuelve a actuar, consume un PP y pierde el estado. Objetivo congelado recibe daño y pierde el estado tras Chorro o Ascuas. Pistola Agua daña al objetivo y conserva el estado. Ocho verificaciones semánticas pasan en los dos overlays regenerados.

> Si reaparece, revisa el gancho `BattleTargetThaw` y las firmas españolas de ov167. Mantén el tipo Agua del movimiento y usa la lista nativa de blancos alcanzados. Repite los cuatro casos en ambos juegos. [Referencia de Chorro de Vapor](https://github.com/smogon/pokemon-showdown/blob/master/data/moves.ts)

### A5. Pareja de Baile (216) conserva la conducta de Ritmo Propio

- **Esperado.** Charizard con Pareja de Baile repite de inmediato la Danza Espada del rival, con +2 de Ataque y sin consumir PP adicionales.
- **Observado.** El rival llega a etapa 8 tras Danza Espada. Charizard con Pareja de Baile conserva el Ataque en etapa 6, igual que el control sin la habilidad. Su acción normal de Salpicadura sí consume un PP.
- **Reproducción.** `plan-formas-danza.json`, casos `pareja-baile-espada` y `no-pareja-baile-espada`. Danza Espada se fija en los movimientos del rival y el portador usa Salpicadura.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Media.
- **Archivos y evidencia.** Donante 20 en `pokemon/random/src/expansion.cpp` e inventario de habilidades. Orden, etapas y PP en `lote-3/*-pareja-baile-espada/battle.json`.
- **Aceptación.** El portador gana +2, no gasta PP extra, responde a bailes de aliados y rivales, ignora ataques sin la bandera de baile y evita recursión con dos portadores. Probar también el blanco de un baile de daño.

> Sustituye el donante de Pareja de Baile por una reacción posterior al baile efectivo, con resolución de blanco, orden y protección frente a recursión. Añade Danza Espada, un baile de daño, un ataque sin baile y dos portadores en dobles como regresiones en ambas ediciones. [Referencia de Pareja de Baile](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

### A6. Unísono (294) registra la copia y el combatiente entra con etapas neutras

- **Esperado.** Al cubrir la segunda plaza en dobles, el portador copia el +2 de Ataque del único aliado activo.
- **Observado.** En el relevo, la traza del manejador lee `ally 0 stages [8, 6, 6, 6, 6, 6, 6]`. Al terminar el envío, el portador de Unísono ocupa la plaza 2 con Ataque en etapa 6. En el envío inicial, Espada Indómita deja al aliado en etapa 7 y el portador sigue en 6. Ambos controles con Mar Llamas conservan la etapa 6.
- **Reproducción.** `plan-unisono.json`, casos `unisono-entrada-con-danza` y `no-unisono-entrada-con-danza`. En el primer turno, Pikachu usa Danza Espada y el segundo aliado cae con Autodestrucción de potencia 1. Se elige al Pokémon de reserva para ocupar la plaza libre. `plan-unisono-inicial.json` cubre el envío inicial con Espada Indómita y el auxiliar de habilidades actualizado.
- **Ediciones y gravedad.** Blanco 2 y Negro 2. Media.
- **Archivos y evidencia.** `src/nds/abilities.rs`, `mon_appeared` y `TURN_STAGES`. `unisono-relevo/*/battle.json` y `unisono-inicial/*/battle.json` prueban la posición, PS y etapas de los combatientes vivos. La traza del manejador incluye además una plaza de reserva, un indicio que conviene comprobar en selección de aliado.
- **Aceptación.** Envío con el +2 efectivo antes de atacar y estado sincronizado en el cliente. Probar etapas negativas, ausencia de aliado, aliado en reserva, supresión y orden de entrada inicial. Validar las condiciones de crítico que admita este port.

> Resuelve Unísono usando el aliado activo en el evento de entrada del servidor, después de que se inicialice el combatiente. Sincroniza las etapas con el cliente y conserva el orden frente a otras habilidades de entrada. Repite el relevo de A6 y amplíalo con etapas negativas, aliados en reserva y controles de supresión en las dos ediciones. [Referencia de Unísono](https://github.com/smogon/pokemon-showdown/blob/master/data/abilities.ts)

### Automatización y alcance

`tools/pokemon-qa-combate.py` genera variantes de equipo, habilidad, forma, PP, estadísticas y objetivos a partir de un plan JSON. Inserta los cambios de datos en un G5RP separado. Ejecuta las dos cachés españolas, archiva capturas y compara trazas de las acciones reales mediante `GEN5_BATTLE_STATE_DEBUG`. Valida los checksums al comprobar un guardado. `tools/pokemon-inventario-combate.py` genera `cobertura.json` con las 150 fichas de habilidades, 275 movimientos, 135 identidades de objetos cotejadas con G5IT en las dos ediciones y las filas numeradas de la matriz.

| Bloque | Controles semánticos en ambas ediciones |
| --- | --- |
| Amor Filial | En Pikachu con Golpe Roca, una bajada por impacto con la probabilidad del fixture fijada al 100 %. La Defensa rival acaba en etapa 4 con Amor Filial y en 5 con un único impacto en el control. |
| Puño Furia | Tras recibir Placaje el factor pasa de 4096 a 8192. El rival que solo usa Salpicadura deja el factor en 4096. |
| Campo Psíquico | Génesis Psíquica protege a Pikachu a ras de suelo de Ataque Rápido. El control con Mar Llamas recibe el golpe. |
| Objeto equipado | Baya Lichi pasa de equipada a consumida en ambas versiones. Da +2 de Ataque con Maduración y +1 con Mar Llamas. |
| Cambio Heroico | Palafin vuelve con forma 1 tras retirarse mediante Relevo. Squirtle con Cambio Heroico repite las mismas entradas y permanece en forma 0. |
| Mutapetito | En triples solo alterna Morpeko con Mutapetito. En rotatorios, la traza de posiciones confirma que el Morpeko con Mutapetito alterna cuando rota al frente y conserva la forma cuando queda en una posición lateral durante el primer turno. |
| Alas Vendaval | Un Pikachu con Ataque Ala y 19/19 PS actúa antes que el rival más rápido. Con 18/19, actúa después. Prioridad 7→8 y 7→7, respectivamente. |
| Clima e Hidrovapor | Con Sequía aparece el factor 4096→12288, que compensa la penalización nativa de Agua bajo sol antes de dar la bonificación. Sin sol, se registra el golpe sin factor adicional. Los replays conservaron la variación de daño del juego. |
| Combinaciones de Randomlocke | Con Amor Filial, Pikachu y Mega-Charizard X permanente bajan dos etapas de Defensa con Golpe Roca. Gas Reactivo en Magikarp deja solo una bajada. Magikarp con Amor Filial conecta dos impactos de Placaje y el Puño Furia del rival alcanza 12288/4096. |
| Campo y tipo Volador | Charizard con Génesis Psíquica recibe Ataque Rápido. En el control anterior Pikachu, a ras de suelo en el mismo campo, queda protegido. |
| Quitanieves | Pikachu con Velocidad 12 actúa antes de Magikarp bajo nieve y después en el control sin nieve. La consulta del donante recibe 3→2 con nieve y 0→255 en el control. |
| Gema Hada | Se consume con Viento Feérico y con Placaje convertido a Hada por Piel Feérica. Pistola Agua conserva el objeto. Se repitió Viento Feérico en Blanco 2 con el encuentro de tasa alta después de un replay que no llegó a combatir. |
| IA de entrenadores | Con Pistola Agua e Impactrueno disponibles, ambos rivales evitan Impactrueno contra dos Sandshrew. Contra dos Squirtle se observa Impactrueno en ambos juegos. En Negro 2 uno de los dos rivales elige Pistola Agua en el escenario probado, por lo que la preferencia del selector requiere más tiradas. |

Los casos rotatorios se interpretaron por la posición real de turno. Su replay rota a la segunda plaza antes de ejecutar el movimiento. La hipótesis inicial usaba el índice del equipo. Para Hidrovapor sin sol, la rama normal omite la traza de modificación y se cotejó el golpe y la ausencia del factor activo. El primer intento de Unísono usó un donante antiguo de Espada Indómita. Los dos casos válidos aportan la evidencia de A6. El primer replay de Cambio Heroico acababa antes de que Palafin volviese. La repetición incluye ambos relevos.

Evidencia adicional en `cruces-randomlocke/results.json`, `ia-entrenadores`, `gema-equipada`, `gema-repeticion` y `reanalisis.json`. En este último se comprueban las posiciones reales en rotatorios y el daño con potencia base en el control sin sol.

Se archivaron 133 ejecuciones con las ROM españolas, incluidas las repeticiones y los ensayos inconclusos. El smoke terminó en verde 132 veces. La otra ejecución alcanzó el fotograma previsto y falló el requisito de escritura del guardado. La prueba dirigida posterior guardó y validó ambos bancos. El estado semántico de cada ensayo se registra por separado. CTest del launcher aprobó 5/5 y Rust aprobó 220 pruebas con 6 omitidas.

La cobertura documentada al inicio del lote comprendía 18 habilidades provisionales, 54 parciales y 11 implementadas sin validación jugable completa. El inventario actualizado enumera la cobertura individual. En movimientos quedan 124 filas de plantilla verificadas por muestreo, 11 donantes sin verificar, 35 lógicas propias sin cobertura suficiente, 9 parciales y 1 pendiente. El primer catálogo V2 detecta 43 objetos ausentes de 44 identidades contrastadas. Las 135 filas activas permiten planificar la comprobación individual de efecto, obtención y persistencia. [Objetos y límites](LIMITES_EXPANSION.md#capacidad-de-objetos-y-catálogo-v2)

Ejemplo para volver a ejecutar una parte del lote. La ruta de salida se crea en cada corrida.

```powershell
py -3 tools/pokemon-qa-combate.py build-pokemon/qa-auditoria-combate/plan-inicial.json --out build-pokemon/qa-auditoria-combate/repeticion --cache build-pokemon/qa-randomizer-relevo/cache --gen5 ../gen5-recomp/target/release/gen5.exe --case receptor
```

## Informe histórico del relevo anterior

02/12/2026. Runtime `b779384`, launcher `065c75f`. Se ejecutaron 46 replays con las ROM españolas (IRES e IRDS) en el runtime real, con guardados de prueba aislados. Todos terminaron la ejecución con el guardado intacto. Los resultados de combate de abajo se comprobaron por capturas, estado o trazas. Rust pasó 220 pruebas con 6 omitidas por requisitos de ROM inglesa o GPU. CTest del launcher pasó 5/5.

## Contexto para pegar en Claude

> Trabaja en el runtime Gen5 105 desde `b779384` y conserva los avances posteriores si los hay. Usa los fixtures y replays de este informe con las ROM españolas de Blanco 2 y Negro 2. Preserva los formatos de guardado y las semillas. Mantén los 275 donantes de Gen V, los sprites, megaformas, iconos y gritos. Comprueba el efecto en el juego con un control negativo y un commit local por bloque. El alcance es el cierre V2 de la expansión de ambos ports.

## Habilidades

### 1. Hospitalidad no cura en el envío inicial de dobles

**Reproducción en ambas ediciones.** Entra en dobles con dos Zygarde a 8/19 PS y Hospitalidad (ID interno 301) en la segunda plaza. El aliado válido sigue a 8/19 tras el envío inicial. La curación esperada es de 4 PS, hasta 12/19. Las capturas muestran el apodo del fixture, «Ferroseed».

**Mini prompt**

> Corrige Hospitalidad en el evento de entrada del servidor. Obtén el contexto del combate antes de enviar a los iniciales y evita procesar dos veces las copias del cliente. Comprueba en Blanco 2 y Negro 2 un aliado adyacente a 8/19→12/19, un aliado sano, uno fuera de alcance y un cambio posterior.

Evidencia `*-hospitalidad`, captura `frame-50000.png` y traza sin curación. Punto de partida [hospitality](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:2097). [Regla de Hospitalidad](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### 2. Gas Reactivo empieza a suprimir tras el primer ataque

**Reproducción en ambas ediciones.** Envía al portador de Gas Reactivo (256) contra Magikarp con Intimidación. El registro muestra `suppresses 0 battlers` en la entrada, luego el primer Placaje y después `suppresses mon 12`. La supresión se instala una vez que ya ha actuado el rival.

**Mini prompt**

> Aplica Gas Reactivo al resolver la entrada, antes de las habilidades suprimibles que deban quedar anuladas. Verifica Intimidación al comienzo, cambio o KO de la fuente, dos fuentes y una habilidad inmune. Conserva los estados de supresión independientes al retirarse Gas Reactivo.

Evidencia `*-gas-reactivo/report.txt`. Punto de partida [neutralizing_gas_entry](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:1459).

### 3. Comandar se activa después de seleccionar la primera acción

**Reproducción en ambas ediciones.** Abre dobles con Tatsugiri (279) y Dondozo elegibles. Ambos siguen visibles y se puede abrir el selector de movimientos de Tatsugiri antes de la activación. La traza posterior confirma que el enlace sí se crea. En el control con Dondozo a 1 PS, Tatsugiri sale cuando cae Dondozo.

**Mini prompt**

> Activa Comandar cuando coincidan los dos aliados elegibles, antes de dar acciones a Tatsugiri. Verifica que Dondozo reciba las cinco subidas, el menú impida actuar o cambiar al combatiente correspondiente y Tatsugiri reaparezca al caer Dondozo. Repite con otra especie que reciba Comandar en Randomlocke y con la pareja en orden invertido.

Evidencia `*-comandar/screens/frame-48800.png` y `*-comandar-salida/report.txt`. Punto de partida [commander](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:1960).

### 4. Rumia se retrasa cuando la baya se consume al entrar

**Reproducción en ambas ediciones.** Entra con Rumia (291), Baya Aranja y PS bajos. La primera curación ocurre antes del primer ataque. La traza encadena dos Placajes del rival antes de volver a consumir la baya.

**Mini prompt**

> Programa Rumia desde el evento real de consumo y ejecuta la repetición al final del turno siguiente según el momento del consumo. Cubre baya comida al entrar, durante un turno y tras daño residual. Garantiza un solo consumo repetido y comprueba cambio, KO y supresión.

Evidencia `*-rumia/report.txt`, líneas `defender hit 1`, `defender hit 2` y `chews item 155`. Punto de partida [CUD_CHEW](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:2661). [Regla de Rumia](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/abilities.ts)

### 5. Turbotaladro atraviesa Protección con demasiado daño

**Reproducción en ambas ediciones.** Placaje con Turbotaladro (308) atraviesa Protección. La primera pérdida estable de la barra de 48 píxeles es de 11 en Negro 2 y 15 en Blanco 2. Los controles sin Protección pierden 14 y 12 píxeles, respectivamente. Son medidas visuales con variación natural del daño. El golpe protegido conserva un daño comparable al normal, frente al cuarto de daño definido en el catálogo del proyecto.

**Mini prompt**

> Limita al 25 % el daño de contacto que Turbotaladro deja pasar a través de una protección activa. Mantén el daño normal si el objetivo no está protegido. Prueba los mismos atacantes y defensores con la tirada fijada. Añade controles para contacto, ataque a distancia y Puño Invisible.

Evidencia `*-turbotaladro*`, `medir-barra.ps1` y traza `breaks protection with move 33`. Punto de partida [protect_break](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:153).

## Movimientos

### 6. Seis protecciones pierden su reacción de contacto

**Reproducción en ambas ediciones.** Cada movimiento usa los manejadores de Protección (182) y bloquea Placaje de Magikarp. La reacción propia falta en el turno probado. El atacante conserva su barra completa en Barrera Espinosa y carece de los estados que corresponderían con Búnker y Muralla Espinosa. Las bajadas de estadísticas también faltan en la ruta implementada del runtime.

| Movimiento | Mini prompt |
|---|---|
| Escudo Real (629) | Aplica la bajada de Ataque de la generación de referencia cuando Escudo Real bloquee contacto. Confirma la etapa y usa un ataque sin contacto de control. |
| Barrera Espinosa (637) | Quita al atacante 1/8 de sus PS máximos al bloquear contacto. Comprueba PS y un golpe sin contacto. |
| Búnker (702) | Envenena al atacante elegible cuando Búnker bloquee contacto. Comprueba icono, daño residual y un atacante inmune. |
| Obstrucción (833) | Reduce dos niveles la Defensa del atacante cuando Obstrucción bloquee contacto. Comprueba la etapa y los golpes sin contacto. |
| Telatrampa (893) | Reduce un nivel la Velocidad del atacante cuando Telatrampa bloquee contacto. Comprueba la etapa y el orden del turno siguiente. |
| Muralla Espinosa (949) | Quema al atacante elegible cuando Muralla Espinosa bloquee contacto. Comprueba estado y daño residual con un control inmune. |

Conservar los requisitos de categoría, el turno y el agotamiento de cada protección. Probar también el bloqueo de un ataque sin contacto. Evidencia `*-escudo-real`, `*-barrera-espinosa`, `*-bunker`, `*-obstruccion`, `*-telatrampa` y `*-muralla-espinosa`. Las capturas alrededor de 12540 muestran el resultado del primer Placaje. Punto de partida [move_handlers](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:3113). [Reglas de los movimientos](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/moves.ts)

### 7. Polvo Explosivo cancela Ascuas sin causar la explosión

**Reproducción en ambas ediciones.** Usa Polvo Explosivo (641) contra Magikarp con Ascuas. La traza indica `move 52 condition fails true` y la barra del rival se mantiene llena durante los intentos.

**Mini prompt**

> Conserva la cancelación del movimiento de Fuego y aplica al Pokémon cubierto por Polvo Explosivo el daño correspondiente a un cuarto de sus PS máximos. Prueba que ocurra una sola vez en el turno y añade controles con otro tipo de movimiento y un objetivo inmune al polvo.

Evidencia `*-polvo-explosivo` y `medir-barra.ps1`. Punto de partida [move_condition_fails](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:3282). [Regla de Polvo Explosivo](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/moves.ts)

### 8. Plegaria Vital elige automáticamente al primer debilitado

**Reproducción en ambas ediciones.** Usa Plegaria Vital (904) con dos plazas debilitadas. Con las entradas de mando detenidas tras elegir el movimiento, el runtime revive al combatiente 1 a 9 PS. El jugador carece de un selector de objetivo.

**Mini prompt**

> Añade selección del aliado debilitado para Plegaria Vital. El jugador debe poder elegir la segunda opción o cancelar. Aplica la mitad de PS al elegido, sincroniza el equipo y conserva el fallo con cero debilitados. Verifica PP, menú, guardado y recarga.

Evidencia `*-revivir-dos/report.txt` y el fixture generado por `preparar-controles.py`. Punto de partida [REVIVAL_BLESSING](C:/Users/herna/Documents/GitHub/gen5-recomp/src/nds/abilities.rs:3484).

## Controles y alcance

- **Escudo Tatami (602).** Con un usuario más rápido que el rival, la traza confirma que el primer turno pasa la condición y el uso posterior la rechaza en ambas ediciones. El defecto de primer turno que describía el inventario histórico quedó descartado en este escenario. Queda por probar la cobertura de todo el bando en dobles.
- **Chorro de Vapor (633).** Se comprobó que golpea. El fixture de congelación inicial fue inconcluso y requiere conseguir congelación visible antes de golpear. La revisión de la ruta nativa identifica que la función de descongelación de objetivos consulta el tipo Fuego.
- **Cobertura.** Se probaron los escenarios dirigidos de este informe. Quedan fuera de esta tanda las combinaciones completas de habilidades, formas y megas, la Pokédex ampliada, el catálogo restante de objetos y la progresión completa.

## Evidencia local y reproducción

Directorio `build-pokemon/qa-relevo-claude-105` en el launcher. Cada carpeta de `runs` guarda `report.txt`, `summary.json`, `replay.inputs` y capturas. Los fixtures y parches residen en la caché local de pruebas.

```powershell
& .\build-pokemon\qa-relevo-claude-105\reproducir.ps1 -Repo (Get-Location).Path -Gen5 'C:/Users/herna/Documents/GitHub/gen5-recomp/target/release/gen5.exe'
& .\build-pokemon\qa-relevo-claude-105\reproducir-controles.ps1 -Repo (Get-Location).Path -Gen5 'C:/Users/herna/Documents/GitHub/gen5-recomp/target/release/gen5.exe'
```
## Verificación independiente de b8f0c3d

Se compiló la revisión exacta de Claude `b8f0c3d`, con la caché española de cada edición recompilada con el gancho de Velocidad 110. La primera tanda dio 52 PASS semánticos. Los 24 casos adicionales cubrieron Gas Reactivo, Rompemoldes, protección lateral en triples, rotatorios, la ausencia de Carga Cuark sin campo y la elección de Ataque en Paleosíntesis. El total fue de 76 PASS, 38 por edición. La regresión con Gen5 106 añadió ocho PASS, cuatro por edición. Los 84 replays conservaron el guardado de entrada. Los planes están en `build-pokemon/qa-auditoria-combate` junto a `relevo-b8f0c3d`, `relevo-b8f0c3d-formatos` y `regresion-106`.

| Mecánica | Resultado semántico de la primera tanda en las dos ediciones |
| --- | --- |
| Cola Armadura | Bloqueó Ataque Rápido, Picotazo con Alas Vendaval, Gruñido con Bromista y Absorber con Triaje. El control sin prioridad pasó. Se comprobó la cobertura de un aliado en dobles y controles con Regia Presencia, Cuerpo Vívido y Campo Psíquico. |
| Termoconversión | Impidió la quemadura de Chorro de Vapor y Fuego Fatuo. Ascuas recibió el control de daño y aumentó el Ataque con la habilidad. Se comprobó la curación de un Pokémon que entra quemado y la interacción con Rompemoldes. |
| Paleosíntesis | Con Velocidad 17 y sol, el portador actuó antes que el rival más rápido. Los controles sin sol o sin habilidad conservaron el orden anterior. Pasaron los controles con parálisis y Pañuelo Elegido. |
| Carga Cuark | Con Velocidad 17 y campo eléctrico, el portador pasó a actuar primero. Los controles sin fuente de campo o sin la habilidad actuaron después. |

Gen5 106 superó además seis escenarios de Escaldar. Con la probabilidad de QA al 100 %, quema en el control y ambas habilidades, Velo Agua y Termoconversión, impiden el estado en las dos ediciones. En conjunto se obtuvieron 90 PASS con guardados de entrada intactos.

Las aserciones leen el servidor. Las capturas son evidencia de la interfaz y del curso del combate. La igualdad de todos los campos entre servidor y cliente requiere una sonda independiente de PS, etapas y estados. Quedan por ampliar Espacio Raro y los cambios de clima o campo de varios turnos. Energía Potenciadora sigue como mecánica pendiente.

## 03/12/2026 · La bolsa de combate omitía Crêpe Luminalia

- **Mecánica y gravedad.** El ID 639 era utilizable fuera de combate y faltaba en Curación de estados en las dos ediciones. Impedía usar el objeto durante cualquier combate de la expansión de QA.
- **Reproducción.** Cargar la copia de `estado-quemadura` con tres Crêpes, entrar en un combate salvaje y abrir Bolsa → Curación de estados. El replay `crepe-lista-combate` muestra solo Revivir con el primer paquete 106.
- **Causa y corrección.** `BBagItem_MakePocketLists` lee la categoría desde el miembro 0 de `a/2/2/8`. Se amplía la tabla junto con los datos del objeto y se toma la categoría de Cura Total. Los huecos se mantienen a cero. [Implementación](../../../pokemon/random/src/expansion.cpp)
- **Evidencia.** Con el paquete corregido, `crepe-usar-combate` muestra nombre, icono, descripción y cantidad. `crepe-confirmar-combate` muestra la quemadura antes de elegir el Pokémon y su desaparición tras usar el objeto. En las dos ediciones, `crepe-consumo-combate` abre de nuevo la bolsa y muestra dos unidades, con el Pokémon curado.
- **Criterio para futuras altas.** Enviar al campo un Pokémon con un estado válido, comprobar la categoría, confirmar un uso, constatar el cambio de estado y que se consume una sola unidad. El control sano y la cancelación deben conservar la cantidad.
## 03/12/2026 · Espacio Raro y las habilidades de paradoja

Ocho casos semánticos aprobados en combates individuales, cuatro por edición. Squirtle usa Espacio Raro en el primer turno y Salpicadura en el segundo. Magikarp tiene Placaje y fija el sol o el Campo Eléctrico. Con un portador de Paleosíntesis o Carga Cuark, el aumento de Velocidad hace que actúe después del rival bajo Espacio Raro. El control sin la habilidad invierte el orden. Las trazas del servidor registran las acciones de ambos turnos y PP 4/4. Los guardados de entrada quedaron intactos.

Dos primeras ejecuciones de Paleosíntesis en Negro 2 no iniciaron el combate. Se repitieron con el mismo plan y pasaron. Se registran como replays inconclusos. Quedan por comprobar el estado interno del cliente, Espacio Raro en formatos múltiples y la transición de fuente ambiental al objeto. `plan-objetos-espacio-raro.json`, `objetos-espacio-raro` y `objetos-espacio-raro-reintento` están bajo `build-pokemon/qa-auditoria-combate`.

## 03/12/2026 · Equipables de Gen5 111

**Corregido en ambas ediciones.** Un golpe válido sobre cualquiera de los cinco equipables de estadísticas detenía el combate en `equipables/r1`. Las trazas llegan a `hit true usable true` o `reacted true` y terminan con instrucción indefinida o llamada BIOS no implementada. La entrada interceptada reentraba en el flujo nativo de trabajo del objeto. La corrección conserva la reacción nativa y le devuelve el resultado de uso. La reproducción usa `plan-equipables-consolidado.json` y verifica dos turnos en `equipables/codex-consolidado`. [Pruebas](TESTS.md#equipables-y-activación-en-gen5-111)

**Corregido en el backend del launcher.** La migración no admitía todos los alias del donante, omitía la cabecera de Energía Potenciadora y perdía los textos del equipo. Las fuentes y capturas previas quedan ligadas a sus catálogos. Se activó el paquete combinado desde las tres versiones de tabla en Negro 2 y Blanco 2.

**Corregido en el cliente, `ec04f72`.** Las capturas anteriores de Bola de Nieve y Seguro Debilidad mostraban «Huevo malo» y podían mostrar otra estadística, pese a que las etapas del servidor eran correctas. Un control con Danza Espada confirmó el nombre válido del Pokémon. El identificador de mensaje 93 leía el primer argumento como un sonido y desplazaba los demás. El identificador nativo 91 preserva todos los argumentos. Las capturas nuevas de `equipables/codex-texto` muestran el nombre del combatiente y la estadística correcta. Las regresiones semánticas de esos dos equipables, Semilla Electro con y sin Respondón y Coránima pasaron en ambas ediciones.

| Pendiente | Tipo y evidencia | Mini prompt y aceptación |
| --- | --- | --- |
| Biglia, Maranga y Rumia | Cobertura parcial. En ambas ediciones pasan los golpes físicos/especiales de un solo impacto. El donante usa la reacción de Jaboca o Rowap y la detección de bayas de Rumia solo cubre los IDs nativos. | «Clasifica los alias de bayas a partir de su identidad en G5IT y aplica Biglia/Maranga al comerlas, después del movimiento completo. Prueba Recurrente y un ataque especial de varios golpes, más Rumia, Reciclaje, Sustituto, Protección y Nerviosismo. Aceptación: una subida por consumo, ninguna en el control ni antes del último impacto, y repetición válida con Rumia en ambas ediciones». Archivos `held_items.rs`, `abilities.rs` y los manejadores de objeto del ov167. |
| Seguro Debilidad con daño fijo | Control moderno pendiente. El predicado implementado mira eficacia, y la referencia excluye movimientos de daño fijo. El positivo y el golpe neutro sí pasan. | «Prueba Seguro Debilidad frente a un golpe supereficaz de daño fijo y un golpe equivalente de daño normal. Si la ruta de daño fijo dispara el objeto, exclúyela en `held_items.rs` usando los datos del movimiento activo. Aceptación: sin consumo contra daño fijo y +2 a Ataque y At. Esp. solo con daño supereficaz normal». [Referencia](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/items.ts) |
| Baya Lupu | Efecto parcial en ambas ediciones. Se verifican 10 PP restaurados y consumo por el donante. Amistad, uso de bolsa y equivalencia con el juego de origen carecen de prueba completa. | «Contrasta la Baya Lupu en una fuente del juego de origen, completa su uso desde bolsa y documenta cómo se adapta el efecto de amistad. Conserva el ID 662. Comprueba objetivo válido, PP llenos, amistad alta, cancelación, consumo y ambos bancos tras recarga». |

**Estado tras el relevo de Claude, runtime `a08b7b0`.** [Pruebas](TESTS.md#fase-2-del-relevo-gen5-112)

- **Biglia y Maranga: corregido y verificado.** Se reconoce cualquier alias con donante de baya, también para Rumia, Eructo y Atiborramiento. Con Doble Patada, la baya se come tras el último golpe y sube una sola vez. Rumia la vuelve a masticar y sube otra etapa. Maduración duplica la subida. Pasan en las dos ediciones. Sustituto, Protección, Nerviosismo y Reciclaje siguen la ruta nativa del donante y no tienen caso propio. Un movimiento múltiple que acaba antes de lo previsto no come la baya, a diferencia de Showdown; es un caso marginal.
- **Seguro Debilidad con daño fijo: corregido y verificado.** Movimiento Sísmico contra un Pokémon de tipo Normal no lo activa, y Golpe Kárate sí, en las dos ediciones. La exclusión cubre los doce movimientos nativos de daño fijo o calculado y los de la expansión que los usan como donante (Furia Natural, Calamidad y Resarcimiento).
- **Baya Lupu: descripción corregida.** Pasa a ser la oficial española de Leyendas Pokémon: Arceus («Restablece PP a un Pokémon si se le da de comer»). La fuente no le da amistad ni otro efecto, así que no hay amistad que adaptar. El uso desde la bolsa está verificado en las dos ediciones: sin efecto con PP llenos, cancelar y uso válido, con guardado. [Pruebas](TESTS.md#baya-lupu-desde-la-bolsa)
- **Semillas de campo: obtención real verificada.** En la Ruta 19, el jugador recoge las cuatro semillas, 672 y 1023 de una bola visible y guarda. Tras recargar, salen en la bolsa con nombre, icono y descripción. La Semilla Electro recogida se da desde la bolsa y se activa en combate con Campo Eléctrico. Después del combate se guarda consumida. Todo en las dos ediciones. [Pruebas](TESTS.md#obtención-real-en-campo-fase-3-del-relevo-gen5-112)
- **Gafa Protectora (672): verificada.** Runtime `6cdb637`, capacidad 113. Anula el clima residual, los polvos, Efecto Espora y Polvo Ira, y cede ante Torpeza. Recogida, bolsa, equipar y guardar en campo. Aleatorizada en suelo y salvajes, fuera de tiendas hasta fijar precio. Sin caso propio: Polvo Ira en dobles, Gas Reactivo, Truco y Desarme. [Pruebas](TESTS.md#gafa-protectora-fase-4-del-relevo-gen5-112)
- **Chaleco Asalto (673): verificado.** Runtime `dd4bf2b`, capacidad 114. Def. Esp. ×1,5 ante ataques especiales y bloqueo de movimientos de estado con aviso en pantalla y Forcejeo. Cede ante Torpeza. Recogida, bolsa, equipar y guardar en campo. Aleatorizado en suelo y salvajes, fuera de tiendas hasta fijar precio. [Pruebas](TESTS.md#chaleco-asalto-fase-5-del-relevo-gen5-112)
- **Botas Gruesas (674): verificadas.** Runtime `4ee322a`, capacidad 115. Anulan Trampa Rocas, Púas y Púas Tóxicas al entrar; un portador de tipo Veneno sigue absorbiendo las Púas Tóxicas. Ceden ante Torpeza. Recogida, bolsa, equipar y guardar en campo. Aleatorizadas en suelo y salvajes, fuera de tiendas hasta fijar precio. [Pruebas](TESTS.md#botas-gruesas-fase-5-del-relevo-gen5-112)
- **Capa Furtiva (675): verificada.** Runtime `7b27ec4`, capacidad 116. Bloquea los problemas de estado, cambios de características y retroceso secundarios de los movimientos rivales, y Toque Tóxico, como Polvo Escudo. Cede ante Torpeza. Recogida, bolsa, equipar y guardar en campo. Aleatorizada en suelo y salvajes, fuera de tiendas hasta fijar precio. Icono del donante, provisional. Sin caso propio: Daño Secreto y Lanzamiento. [Pruebas](TESTS.md#capa-furtiva-fase-5-del-relevo-gen5-112)
- **Amuleto Puro (676): verificado.** Runtime `d3c750d`, capacidad 117. Impide las bajadas de características que causan otros, por movimiento o habilidad, con el aviso nativo «no bajan». Cede ante Torpeza. Recogida, bolsa, equipar y guardar en campo. Aleatorizado en suelo y salvajes, fuera de tiendas hasta fijar precio. Icono del donante, provisional. [Pruebas](TESTS.md#amuleto-puro-fase-5-del-relevo-gen5-112)
- **Hierba Copia (677), Dado Trucado (678), Guante de Boxeo (679), Espray Bucal (680), Paracontacto (681) y Servicio Raro (682): verificados.** Capacidades 118–123. Combate, pantalla, campo, aleatorización (sin tiendas hasta fijar precio) y Torpeza en las dos ediciones. El Guante lleva icono nativo de Boundless; los demás, el del donante, provisional. Sin caso propio: la Hierba en dobles, el Servicio al entrar con Espacio Raro activo y el Paracontacto contra Casco Dentado. [Pruebas](TESTS.md#hierba-copia-dado-trucado-guante-de-boxeo-espray-bucal-paracontacto-y-servicio-raro-fase-5-del-relevo-gen5-112)
- **Seguro Fallo (683), Nerviosfera (684), Cubresuelos (685), Baya Hibis (686), Parasol Multiuso (687) y Escudo Habilidad (688): verificados.** Capacidades 124–129. Combate, campo, aleatorización (sin tiendas) y Torpeza en las dos ediciones. Iconos del donante, provisionales. Sin caso propio: Nerviosfera en dobles, Cubresuelos con Semilla y Parasol con Hidrovapor. Mochila Escape queda pendiente por un cuelgue en el cambio forzado. [Pruebas](TESTS.md#seguro-fallo-nerviosfera-cubresuelos-baya-hibis-parasol-multiuso-y-escudo-habilidad-fase-5-del-relevo-gen5-112)
- **Objetos evolutivos 689–705: verificados.** Tabla de evoluciones, uso desde la bolsa con evolución y guardado (Manzana Ácida y Cordón Unión) y aleatorización sin tiendas, en las dos ediciones. Sin prueba en campo los métodos equipados (Distintivo Líder, Saquito Fragante y Dulce de Nata). [Pruebas](TESTS.md#objetos-evolutivos-689705-fase-5-del-relevo-gen5-112)
- **Chapa Dorada (706): verificada.** Capacidad 130. Sin efecto y sin gastarse a nivel 4; a nivel 60 pone los seis valores individuales a 31 y recalcula las estadísticas, en las dos ediciones. Sin tiendas en la aleatorización. [Pruebas](TESTS.md#chapa-dorada-706-gen5-130)
- **Fósiles 707–712: verificados.** Restauración en el guion del Museo de Ciudad Gres, con las parejas de Galar. Tyrunt, Dracozolt y Arctovish en las dos ediciones; sin gasto si falta la mitad de abajo o se cancela. Sin tiendas en la aleatorización. Iconos del donante, provisionales. [Pruebas](TESTS.md#fósiles-707712-fase-5-del-relevo-gen5-112)
- **Ente Ball 713: verificada (Gen5 131).** ×5 contra Ultraentes y ×0,1 contra el resto; se guarda como Poké Ball. Icono del donante, provisional. Al probarla salió un fallo previo: capturar especies de la expansión da la pantalla de error al registrarlas en la Pokédex. [Pruebas](TESTS.md#ente-ball-713-gen5-131)

**Pluma Feérica verificada por potencia.** El factor nativo fue 4915 con Hada y objeto, y 4096 en el control sin objeto de ambas ediciones. El mismo movimiento con tipo Agua o Normal mantuvo 4096 llevando la Pluma. Las comprobaciones de daño bruto de la primera tanda eran inconclusas. La última tanda tuvo un control Agua sin objeto de Blanco 2 inconcluso por ausencia de acción. Los siete controles que ejecutaron el ataque registraron 4096. [Resultados](TESTS.md#equipables-y-activación-en-gen5-111)

## 05/12/2026 · Verificación posterior al relevo Gen5 131

- El cierre después de capturar una especie moderna se corrigió en Gen5 132. La captura de Nihilego con Ente Ball comprueba su multiplicador y el registro en ambas ediciones. La navegación a especies modernas sigue pendiente. [Pruebas](TESTS.md#captura-y-registro-ampliado-gen5-132)
- Distintivo Líder lleva a Kingambit en los dos juegos y se consume. Saquito Fragante y Dulce de Nata siguen verificados solo por datos. El intercambio con NPC omite el estado `FIELD_TRADE_STEP_CHECK_EVOLUTION`, por lo que se requiere otra ruta de prueba.
- Los cuatro néctares, Brazal y Corona Galanuez se probaron en ambas ediciones con sus controles. Se verificaron también dos recogidas en Randomlocke y el SHA-256 de una semilla anterior a los lotes. [Néctares](TESTS.md#néctares-de-oricorio-gen5-133) · [Galanuez](TESTS.md#brazal-y-corona-galanuez-gen5-134)

## 05/12/2026 · Cambio forzado de la Mochila Escape

- **Error del recompilador, corregido.** El prototipo se detenía tras Gruñido con un retorno de pila incorrecto. `src/recomp/analysis.rs` del runtime `d169e8e` reconoce el límite superior real del salto de ov167. La misma prueba con la corrección deja a Charizard fuera del campo, conserva el registro de consumo 689 y coloca a Pikachu en posición 0 en Blanco 2 y Negro 2.
- **Prototipo pendiente de integración.** La ficha que pide el sustituto muestra «Botón Escape». La copia de QA usa 689, que está ocupado por Piedra Hielo en el catálogo actual. El inventario de Boundless carece de una coincidencia por nombre para el icono. La integración debe asignar un ID libre, usar un mensaje propio, completar las reglas de activación y validar el objeto en el catálogo actual antes de habilitarlo en Randomlocke.
- **Corrección de expectativas de QA.** El informe del replay contiene `=== stopped: reached frame` al finalizar normalmente. La ausencia se comprueba sobre «undefined instruction», el límite del intérprete y los retornos de pila incorrectos. El cambio se verifica en la segunda instantánea `entrada` y en `fin-turno`, con el consumo en el servidor y el nuevo sprite en pantalla. El primer replay abría la lista de sustitutos y el toque caía fuera de la tarjeta. [Pruebas](TESTS.md#cambio-forzado-de-la-mochila-escape)

## Última Palabra y Mochila Escape

Con el ID interno correcto 616, los dos ports alcanzan el final de la acción de Última Palabra. La traza del objetivo conserva Ataque y Ataque Especial en etapa 6. El archivo `a/0/2/1`, miembro 616, tiene efecto 18 como Gruñido y deja vacíos los campos `statChangeStats` y `statChangeStages`. `ServerControl_ApplyMoveStatChanges` depende de esos campos. No se observó retirada del usuario.

La prueba `mochila/plan-136-ultima-control.json` compara los datos actuales con una copia que declara ambos cambios en el mismo movimiento. La copia prueba que la Mochila conserva el objeto aun cuando ambas etapas bajan. El movimiento de producción sigue pendiente. Completar la definición de objetivo único, aplicar ambas bajadas con las defensas nativas y solicitar el relevo del usuario solo cuando corresponda. Criterios de aceptación en ambos ports incluyen inmunidades, movimientos reflejados, falta de sustituto y conservación de la mochila del objetivo. [Comportamiento de referencia](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/items.ts)

### Causa confirmada de Última Palabra

El conversor gen5_move_data lee los campos declarativos de Showdown. El movimiento 575 define su doble bajada en onHit, fuera de esos campos. El sustituto de datos de Gen V era Gruñido, con las posiciones 21–29 puestas a cero. La ruta nativa ServerControl_ApplyMoveStatChanges admite tres cambios por fila y ejecuta cada uno. El nuevo catálogo genera 01 03 00 ff ff 00 para las estadísticas y sus etapas. Se regeneró un paquete mínimo por edición y se comprobó directamente la fila. [Datos de Showdown](https://raw.githubusercontent.com/smogon/pokemon-showdown/master/data/moves.ts) · [Reglas del movimiento](https://bulbapedia.bulbagarden.net/wiki/Parting_Shot)

La comparación de las dos expansiones anteriores con el catálogo fijado revisó 13 movimientos modernos con varias etapas declarativas. Once filas registran todos sus cambios. Estruendo Escama y Bastión Final superan los tres cambios representables por la fila y ya tienen lógica propia para las cinco subidas. Sigue registrada la falta del efecto de atrapamiento de Bastión Final. Esta diferencia es independiente de la fila vacía de Última Palabra.

El motor también repetía la comprobación de Sustituto dentro de StatChangeCore, después de que el filtrado inicial aceptara el bit bypasssub. El nuevo gancho usa la bandera nativa en las llamadas directas de ApplyMoveStatChanges. Se conserva la comprobación de Sustituto para las demás rutas de cambios de características.

## 09/12/2026 · Beta 2 Hotfix 1

Auditoría de los movimientos que cambiaban etapas escribiendo directamente, sin mensajes ni interacciones. Robasombra, Bastión Final, Trampa Venenosa, Fertilizante, Defensa Floral, Aura Magnética y Piñón Auxiliar pasan al trabajo nativo `STAT_CHANGE`:

- HANDEX 14;
- manejador `0x134d0` del overlay 167;
- `push` en `0x12b24`;
- `ACTION_STATE_POP` en `0x17128`;
- prólogos iguales en las dos ediciones.

Están compilados, pero no se han probado en combate: es lo primero que conviene verificar en la próxima sesión con trazas. Detalle en [INVENTARIO_MOVIMIENTOS](INVENTARIO_MOVIMIENTOS.md#auditoría-de-movimientos-incompletos-con-cambios-de-características) y [QA_BETA_2_HOTFIX](QA_BETA_2_HOTFIX.md).
