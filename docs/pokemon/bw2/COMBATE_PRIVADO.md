# Combate privado de Gen5 Expansion 1.0

## Alcance vigente y funcionamiento

Desde el 07/12/2026, el anfitrión escucha en un puerto TCP configurable y el invitado conecta por IP y puerto. Los dos eligen el formato al arrancar y confirman con L+R+Select desde el mapa. El anfitrión conserva el puerto para disputar otro combate, también tras desconectar. El motor original recibe las órdenes mediante BtlNet. La sesión mantiene el guardado y el firmware en memoria.

El saludo comprueba la versión exacta del ejecutable, el formato y las tablas de combate efectivas de ambas instalaciones. Las partidas pueden diferir en encuentros y mapas. Si una semilla modifica de forma distinta las tablas de especies, formas, movimientos, objetos o sus auxiliares, el enlace se cierra antes de aceptar los equipos. Ambas ediciones españolas pasan el cruce con catálogos compatibles. El saludo comprueba compatibilidad y las dos personas confirman en el mapa tras conectar.

Quedan aplazados invitaciones desde el launcher, códigos de salas privadas, sistema de amigos, servidores de matchmaking e intercambio entre jugadores. El transporte se prueba desde dos ordenadores distintos por LAN y por Internet antes del cierre de 1.0. [Alcance](PLAN_EXPANSION.md#07122026--alcance-del-coliseo) · [Procedimiento](BUILD.md#coliseo-directo-por-ip-y-puerto) · [Evidencia](TESTS.md#coliseo-directo-por-ip-y-puerto)

## Frontera encontrada

Blanco 2 y Negro 2 separaban la comunicación inalámbrica local de Nintendo Wi-Fi Connection. En el código original, `WM_Initialize` en `lib/nitro/src/wm/wm_standard.c` y `WM_StartMP` en `lib/nitro/src/wm/wm_mp.c` conectan ARM9 con el servicio inalámbrico de ARM7. `src/communication/irc/ircbattlematch.c` registra los comandos de preparación de un combate por infrarrojos. `GetCommMode` en `src/battle/btl_main.c` y las rutas de fin de `src/battle/btl_server.c` y `btl_client.c` confirman que el motor original tiene un modo de comunicación propio. Nintendo discontinuó el servicio original de Internet el 20 de mayo de 2014. [Manual de Blanco 2](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF/DS_pokemon_white_2#page=8) · [Soporte de Nintendo](https://en-americas-support.nintendo.com/app/answers/detail/a_id/6026/)

En el runtime local `fd0752f`, `Machine::arm7_fifo` en `src/nds/machine.rs` hace de ARM7 para servicios concretos, como guardado, sonido, pantalla táctil y reloj. No atiende el servicio inalámbrico. La MAC de `src/nds/firmware.rs` sirve a la calibración del firmware. El launcher ya tiene una sala TCP en `adapters/wiiparty/room/lobby.cpp` para otro port y una interfaz de Dualocke en `app/pokemon_dual.cpp`. El adaptador de Gen5 abre partidas locales y carece de una entrada de combate entre dos puertos. Otro recompilador demuestra una ruta WFC con un ARM7 intercalado y Wi-Fi de melonDS en Mario Kart DS. Su modo inalámbrico local se acredita en localhost. [Gen5 Recomp](https://github.com/danicenador/gen5-recomp) · [ndsrecomp y su prueba de Wi-Fi](https://github.com/RetroPortingToolKit/ndsrecomp#networking-and-wiimmfi)

## Prototipo histórico previsto después de la fase 05

1. Localizar y trazar el intercambio de equipos, acciones, comandos visuales y desconexión del combate nativo. Ejecutar dos procesos sobre copias de QA y verificar el inicio y cierre de un combate original de comunicación en cada edición.
2. Priorizar reutilizar el motor de combate ARM9 y puentear su frontera de comunicación entre dos procesos. Comparar un anfitrión que resuelva el combate y distribuya los comandos existentes con la ejecución duplicada. Esta última exige comprobar el RNG y el estado de cada turno. Una ruta de compatibilidad completa con el servicio inalámbrico de ARM7 queda como alternativa si el puente de combate resulta inviable.
3. Probar primero transporte directo local y después entre dos redes. Una sala privada del launcher puede facilitar invitación y validación. Comprobar alcance detrás de NAT y, si el enlace directo no existe, evaluar túnel privado gratuito o retransmisión antes de fijar infraestructura. El TCP de Wii Party es una referencia de sala, sin dependencia para el protocolo de combate Pokémon.
4. Negociar versión de protocolo y reglas, formato de equipos y huellas de catálogos de combate. Comparar los IDs canónicos, formas, objetos, habilidades y movimientos usados. Las semillas de los dos jugadores pueden ser distintas. Conviene verificar los datos comunes y transportar los atributos efectivos de cada Pokémon, con validación de tamaños, rangos y reglas. Probar intercambio entre Negro 2 y Blanco 2 antes de declararlo compatible.
5. Cargar copias aisladas de los equipos con las modificaciones de batalla en memoria. Comprobar los hashes de los guardados antes, después y tras reabrir las partidas. Probar conexión con versiones distintas, cierre limpio y pérdida del enlace en selección, turno y salida. Las pruebas deben acreditar combate individual y doble con especies y formas modernas, equipo real de Randomlocke y megas temporales y permanentes.

### Punto de entrada del primer prototipo

La secuencia original `BtlMain_CommExchangeSyncData` negocia el servidor y copia el estado del RNG desde él. `BtlMain_CommExchangeParties` espera una barrera de sincronización antes de distribuir equipos copiados. `BtlAdapter` ya separa los comandos de consola que emite el servidor y las respuestas de cada cliente. `BtlNet` usa mensajes registrados en `NetHandle`, y `GFL_NetSendCommandToMachine` es un punto común de envío. El protocolo original anuncia el valor fijo 100. La compatibilidad de expansión, catálogo y reglas debe acreditarse en el port antes de abrir la sesión. Las estructuras internas confían en los tamaños y plazas que entrega el transporte. Validarlos antes de llamar a sus receptores. [Secuencia original](../../../../ref-pokebw2/src/battle/btl_main.c) · [Mensajes](../../../../ref-pokebw2/src/battle/btl_net.c)

El ensayo local usa dos procesos y un archivo de guardado aislado por proceso. La negociación del motor debe registrar la elección de servidor, la sincronización del RNG y el primer comando y respuesta. Reutilizar esos estados antes de fijar la capa de Internet.

### Enlace local e intercambio de copias comprobados

Runtime `e224b04`. Con `GEN5_LOCAL_BATTLE`, dos procesos `gen5 boot` negociaron versión y edición por TCP en `127.0.0.1`. Cada uno extrajo el equipo del banco activo de una copia de guardado, validó el bloque `0x18e00` contra su CRC y la tabla del banco e intercambió los `0x534` bytes de equipo. El otro proceso recibió el recuento y la huella esperados. Ambos llegaron al fotograma 1800 con sus copias intactas. En esta etapa el enlace termina después de intercambiar los equipos y el ARM9 arranca normalmente.

| Emparejamiento | Equipo de anfitrión | Equipo de invitado | Resultado |
| --- | --- | --- | --- |
| Dos Negro 2 españoles | Uno, CRC `d22e` | Dos, CRC `ad9e` | Cada proceso recibió el otro equipo |
| Dos Blanco 2 españoles | Uno, CRC `5b20` | Dos, CRC `1f84` | Cada proceso recibió el otro equipo |
| Negro 2 y Blanco 2 | — | — | Rechazo de edición durante la negociación |
| CRC inválido en el equipo de Negro 2 | — | — | El anfitrión rechazó la copia y el invitado agotó su espera |

Evidencia local en `build-pokemon/qa-auditoria-combate/enlace-local`, incluido `probar.ps1`. Para reproducir con dos procesos, dar a cada uno su propio `GEN5_STATE_DIR`, su caché correspondiente y el mismo puerto local. Configurar `GEN5_LOCAL_BATTLE=host:PORT` para el anfitrión y `GEN5_LOCAL_BATTLE=join:PORT` para el segundo. Usar copias de los estados indicados en las pruebas.

### Siguiente ensayo en el motor

El Coliseo ya crea `EventColosseumBattle` y llama a `BtlSetup_SetNet1v1Single` con el `NetHandle` local. El evento delega el combate en ov010 y el motor activa `BtlNet_Init` si la configuración es de comunicación. Preparar un guion de QA que llegue a ese evento con equipos aislados, mantener abierto el enlace y redirigir las operaciones de `NetHandle` que necesita la negociación. Comprobar el primer `BTL_NET_CMD_VERSION` en ambos procesos, la elección real del servidor, el RNG recibido y el primer comando y respuesta de `BtlAdapter`. [Evento del Coliseo](../../../../ref-pokebw2/src/field/event/event_colosseum_battle.c) · [Configuración del combate](../../../../ref-pokebw2/src/system/btl_setup.c)

Quedan por ejecutar el combate completo, la restauración de los equipos tras finalizar o desconectar, los dobles y la conexión entre ordenadores. El cruce de ediciones es un control de rechazo en el protocolo local actual.

### Combate individual y doble en el Coliseo nativo

El runtime `e915e9a` conecta el protocolo TCP de bucle local con los receptores del propio `BtlNet`. Un guion preparado abre el Coliseo sin modificar los guiones del juego base. El motor usa sus menús para recibir las órdenes, elige el servidor, intercambia equipos y sincroniza el RNG. El guardado del ensayo se abre en modo de memoria. El vídeo de combate queda desactivado durante esta sesión de QA.

Al comenzar el bloque, el envío `0x101` se rechazaba porque la referencia local describía un bloque menor. El código de ambas ROM españolas copia 32 bytes. Al corregir el tamaño también se reservó espacio suficiente en la pila invitada para entregarlo a su receptor. La vista del resultado funcionaba y el menú siguiente del vídeo mostraba la pantalla de error de la consola. La ruta aislada pasa del resultado a la limpieza nativa, con las escrituras del guardado desactivadas.

La orden `0x107` y la respuesta `0x108` se observaron en ambos juegos. Las trazas del servidor y del comprobador nativo del invitado coincidieron después de cada acción. Los dos procesos cruzaron la barrera final `0xca`, mostraron resultados opuestos y retornaron al mapa con los mismos equipos de aventura. [Resultados por edición](TESTS.md#combate-privado-en-el-coliseo)

El runtime `d36d39f` negocia el formato antes de iniciar el combate. En los dos ports se comprobó la vuelta al campo del anfitrión si el invitado se cierra tras la primera orden. Se completó también un individual con Negro 2 de anfitrión y Blanco 2 de invitado, optativo para el catálogo base. El enlace mantiene el rechazo por defecto de ediciones distintas. El cruce del contenido moderno requiere validar los catálogos de combate.

El runtime `caad900` añade una entrada explícita desde el mapa con L+R+Select en las sesiones locales habilitadas. Se completó un individual en cada edición desde el campo de la ROM original. El guardado de cada copia sigue en memoria durante el proceso de prueba. En el Coliseo se verificaron las megas temporales y permanentes, el relevo del invitado y tres turnos sincronizados. El auditor compara estados tras las acciones.

En `779db1b`, el aviso de `BattleServer_CheckCmdMismatch` cancela el enlace y permite que el juego devuelva a ambos al mapa sin resultado. Se reprodujo una discrepancia real al cargar un Placaje de 50 de potencia en el anfitrión y de 1 en el invitado. Las dos ediciones también completaron un combate con 70 ms de demora añadida en un sentido y 130 ms en el otro. Quedan nuevas sesiones dentro del mismo proceso, la conexión entre ordenadores y la integración del launcher.

En `d5b09d1`, el saludo compara los CRC de las tablas que ven ambos motores para especies y formas, movimientos y objetos, incluidos los cambios parciales y el contenido reubicado por G5RP. También compara los auxiliares de objetos y habilidades, el límite de especies y si está habilitado el tipo Hada. Se rechazan diferencias antes de compartir los equipos. Los cambios de mapas, encuentros y otros datos fuera de esas tablas pueden diferir entre jugadores. El cruce con el catálogo de expansión equivalente pasó de Negro 2 a Blanco 2.

Las semillas que difieran en las tablas comprobadas no pueden enfrentarse con este prototipo. Para admitirlas, hay que resolver cómo compartir las reglas del combate y las asignaciones de cada forma. Los CRC detectan diferencias accidentales en la prueba local. La futura conexión entre ordenadores necesita autenticación de la sesión.

En `389fd93`, al entrar desde el mapa cada jugador confirma el equipo que tiene en ese momento. El Coliseo espera los dos equipos. El chequeo al volver al campo compara contra el equipo activo que había justo antes del combate. Si un equipo cambia tras confirmarlo y antes de empezar, el enlace se cierra. Los ensayos de confirmación tardía y unilateral pasaron en las dos ediciones. El enlace de campo y el ensayo con actor distinguen su protocolo durante el saludo. [Pruebas](TESTS.md#confirmación-por-separado-desde-el-mapa)

En `5aa8344`, cada pareja puede volver a confirmar desde el mapa después de terminar o tras caerse la conexión. El anfitrión mantiene el puerto de bucle local. La nueva negociación se realiza fuera del hilo del juego y vuelve a comprobar versión, formato y datos de combate. Ambos equipos se envían al confirmar en el campo. Las barreras y órdenes se crean de nuevo para el siguiente combate. [Pruebas](TESTS.md#revancha-y-reconexión-del-coliseo)

En `a439fb1`, el runtime mantiene el sondeo durante los menús mientras espera un combate. El primer ensayo con la bolsa abierta hizo expirar el enlace. Tras el cambio, ambas ediciones intercambian el equipo actualizado al confirmar, y los motores registran el objeto que se acaba de equipar desde la bolsa. [Pruebas](TESTS.md#equipo-actual-y-menús-antes-de-confirmar)

### Evoluciones mediante intercambio equipado

El catálogo genera las filas de método 6 para Spritzee con Saquito Fragante y Swirlix con Dulce de Nata. Los dos objetos son elegibles en las fuentes que usan el catálogo general de la semilla. Las tiendas aleatorias los excluyen mientras carezcan de precio. El intercambio de NPC termina en `FIELD_TRADE_STEP_FINISH` después de copiar el Pokémon recibido. La ruta de jugadores del Club Unión llama a `PoketradeSave_StepCheckEvolution`, que entrega el recibido y el ejemplar enviado a `CheckEvolveSpecies`. `UnionCommand_Trade` encadena la animación evolutiva y vuelve a abrir el campo. Esta ruta conserva el método equipado para una futura actualización. La versión 1.0 aún debe resolver el acceso a ambas evoluciones sin ese transporte.

Los dos objetos ya se obtuvieron jugando en semillas ordinarias de ambas ediciones. El transporte de intercambio entre jugadores está aplazado. El Club Unión registra la tabla de ov194 desde `0xc00`. Los receptores de esa tabla usan el puntero `PokemonTradeWork` entregado en el cuarto argumento de `NetCommand_AddTable`. Selección, confirmación y escritura usan pares de sincronización. El piloto de BtlNet solo atiende el grupo de combate y necesita conservar ambos valores del par para ov194. `PoketradeSave_ApplyTradeResult` prepara copias de los bloques afectados antes de iniciar `NetSave`. Este coordina etapas de inicio, escritura parcial, espera y confirmación (`0x71` a `0x74`) y llama a `GameData_CancelSave` si falla la red. Verificar cancelación y desconexión antes, durante y después de esas etapas en copias aisladas antes de permitir que el port escriba un intercambio en la partida. [Obtención real](TESTS.md#recogida-de-los-evolutivos-en-semillas-ordinarias) [Detalles del inventario](INVENTARIO_OBJETOS.md#evolutivos-de-la-fase-5-689705)

## Combate entre versiones distintas de la expansión (16/12/2026)

Dos Randomlockes creadas con versiones distintas de la expansión pueden combatir. El saludo ya no compara por CRC la tabla de objetos (`GEN5_ITEMS`), el mapa de habilidades (`GEN5_ABILITY_MAP`) ni el límite de especies. Esos datos viajan con las tablas de especies y movimientos, y los dos motores los mezclan igual al empezar cada combate (`gen5-recomp`, rama `claude-markel/coliseo-expansiones`): cada fila de objeto y cada donante de habilidad sale de la partida del anfitrión y, si ahí está vacía, de la del invitado; el límite de especies es el mayor de los dos. Los números de objeto y de habilidad conservan su significado entre versiones, igual que las especies.

Se rechaza el combate, con el motivo en español, solo si un objeto o una habilidad que lleva algún Pokémon de un equipo significa cosas distintas en los dos juegos, o si el otro juego no tiene tabla para entenderlo. El saludo sigue exigiendo lo que no puede cambiar después del arranque: el formato de la tabla de especies, la tabla de movimientos, los datos nativos de objetos, los ganchos de habilidades (mapa ancho, daño moderno) y el tipo Hada. Con Hada solo en un juego, el otro no sabría dibujar el tipo 18.

Sin probar con dos ordenadores y dos expansiones reales: solo las pruebas unitarias de `battle_tables` (14, incluidas fusión determinista y conflicto de objeto o habilidad).
