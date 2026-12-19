# Cambios del launcher

Formato: una sección `## [x.y.z]` por versión, con viñetas `- ` (son las «Novedades» que ve el usuario en el
launcher; `tools/notas-version.sh` las copia al manifiesto firmado). Versionado SemVer. Un commit no es una versión:
solo una etiqueta `vX.Y.Z` aprobada publica algo.

## [Sin publicar]

## [1.1.0-beta.3.6.28] - 2026-12-19

- Nuevo diseño del launcher: barra lateral por secciones, cabecera con la sesión, biblioteca y fichas de juego, salas, ajustes, cuenta, mods, avisos y portada e inicio de Pokémon. Mismas funciones que antes.
- Pokémon con el nuevo diseño: Perfil, Dualocke, Randomlocke avanzado (con Restablecer sección, Cancelar y Aplicar cambios), PKHeX (cabecera, pie con Guardar partida, Cerrar partida en la barra lateral), Copias y nube con barra propia y temas claro y regionales. Los iconos de Pokémon de Gen V se leen de la ROM del propio usuario, solo en memoria.

## [1.1.0-beta.3.6.27] - 2026-12-18

- Arreglo: al elegir un Pokémon de las cajas en un intercambio con NPC, la pantalla se quedaba en blanco y el juego se bloqueaba. Ahora el campo se recupera y el intercambio sigue.
- Los intercambios prodigiosos aceptan cualquier sexo en la comprobación del juego. Probado en emulador (Negro 2 y Blanco 2, ES); sin probar con NPC reales. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.26] - 2026-12-18

- Arreglo: las partidas que ya tenían intercambios prodigiosos no podían activar la elección desde las cajas. Ahora su ficha muestra el botón «Activar elegir desde las cajas del PC».
- Sin probar con NPC reales. Mismo motor que la 3.6.25. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.25] - 2026-12-18

- Nueva opción «Elegir el Pokémon desde las cajas del PC» en los intercambios prodigiosos (solo Blanco 2 y Negro 2 en español). Desmarcada por defecto; requiere intercambios prodigiosos activos. En partidas ya creadas, usa el botón de activación.
- Probado en emulador con guion forzado en Blanco 2 y Negro 2 (ES); NO probado con NPC reales ni jugando.
- Incluye todo lo de la 3.6.24. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.24] - 2026-12-18

- Dificultad por medallas: los 8 líderes de gimnasio (y revanchas) llevan equipo aleatorio sin tipo temático, completamente evolucionado desde el nivel 36 y un Pokémon con megapiedra. Solo en partidas NUEVAS; las megas de la IA en combate no están confirmadas.
- Probado: reglas de equipos con ROM real y expansión (4 semillas). Sin probar jugando.
- Incluye intercambios prodigiosos (tope 600) y animaciones de Boundless (sin probar en la interfaz). Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.23] - 2026-12-18

- Intercambios prodigiosos: el Pokémon que recibes se sortea entre todas las especies posibles, sin depender del que entregas, y con tope fijo de 600 de estadísticas base. Probado en emulador con un NPC y partida de prueba.
- Las partidas que ya activaron la opción conservan su lista anterior (sin el tope de 600).
- Incluye las animaciones de Boundless de la 3.6.22. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.22] - 2026-12-18

- Animaciones de movimientos de Boundless Black 2 (~110 movimientos), opcionales (casilla marcada por defecto): «Incluir animaciones de movimientos de Boundless» al importar tu ROM de Boundless v1.0.4. Sin sonido; rayas en algunos efectos. Sin probar en la interfaz.
- Incluye los intercambios prodigiosos de la 3.6.21 (sin probar en partida real; hay un fallo reportado con un NPC de Ciudad Marga, en investigación). Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.21] - 2026-12-18

- Intercambios prodigiosos (Negra 2 / Blanca 2 en español): nueva opción en el Randomlocke que cambia los intercambios con personajes por intercambios prodigiosos; el diálogo solo insinúa que es uno y el Pokémon recibido es aleatorio. Apagada por defecto.
- Botón «Activar intercambios prodigiosos» para aplicarlo a partidas ya creadas (como el parche de dificultad por medallas). Requiere el runtime incluido en esta versión.
- SIN PROBAR en una partida real: hay que comprobarlo jugando.
- Incluye todo lo de la 3.6.20. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.20] - 2026-12-17

- Electrorrayo y Rayo Meteórico: en el turno de carga suben el Ataque Especial con animación y texto del juego (antes la subida era silenciosa y no se veía). Sin probar en combate real.
- Incluye todo lo de la 3.6.19. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.19] - 2026-12-17

- Habilidades: fusión de las ramas Alta y Media (Gas Reactivo, climas primigenios, Mente Gorila, Oportunista, Perro Guardián, Tera Caparazón, Escudo Habilidad, Limpiador, Señor Supremo, entre otras). Sin probar en combate real.
- Movimientos: arreglos de Giro Mortífero, Furia Taurina, Bálsamo Osado, Fría Acogida, Purificación, Recogearena, Cura Floral, campos y más; varios con TODO pendiente de probar.
- Randomizador: los líderes (desde el 3.º), Alto Mando y campeón llevan un solo Pokémon megaevolucionable y siempre con su megapiedra. Solo en partidas nuevas, con la expansión actualizada.
- Incluye todo lo de la 3.6.18. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.18] - 2026-12-16

- Megaevolución: todas las megas del turno ocurren antes de que se mueva nadie, también si el gancho de inicio de turno no está en el port; antes, en ese caso, la mega salía en el turno de cada Pokémon.
- Incluye todo lo de la 3.6.17. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.17] - 2026-12-16

- Megaevolución: corregido que, en combates dobles, la mega solo se activaba cuando llegaba el turno del Pokémon. Ahora ocurre al inicio del turno, antes de que se mueva nadie, y por orden de velocidad.
- Incluye todo lo de la 3.6.16. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.16] - 2026-12-16

- Combates: dos partidas creadas con versiones distintas de la expansión ya pueden combatir entre sí (objetos, habilidades y Booster Energy se mezclan igual en los dos juegos).
- Se rechaza el combate, con el motivo en pantalla, si un objeto o una habilidad significa cosas distintas en las dos partidas, o si solo una tiene Hada.
- Incluye todo lo de la 3.6.15. Tras actualizar, pulsa «Actualizar port». Hace falta que los dos jugadores tengan esta versión.

## [1.1.0-beta.3.6.15] - 2026-12-16

- Multiataque: ahora cambia de tipo según el disco que lleve equipado el Pokémon que lo usa (antes salía siempre Normal si no era un Silvally con Sistema Alfa). No cuenta con Zoquete, Embargo ni Sala Mágica.
- Incluye todo lo de la 3.6.14 (megaevolución al inicio del turno y habilidad de la mega). Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.14] - 2026-12-16

- Megaevolución: ahora ocurre siempre al inicio del turno, antes de cualquier movimiento o cambio, y si megaevolucionan varios Pokémon el mismo turno lo hacen por orden de velocidad.
- Megaevolución: la habilidad de la forma mega ahora se activa al megaevolucionar (por ejemplo, Latido Oricalco pone el sol y las de clima o terreno actúan).
- Incluye todo lo de la 3.6.13. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.13] - 2026-12-16

- Con la dificultad por medallas, los líderes desde el 3.º, el Alto Mando y el campeón llevan una megapiedra en un Pokémon y megaevolucionan en combate. Solo con la expansión instalada.
- Las partidas con el parche anterior vuelven a mostrar el botón de actualización (wl-rand-gen5-18).
- Incluye todo lo de la 3.6.12. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.12] - 2026-12-16

- Los salvajes de las zonas hasta el último líder suben un 10 % menos de nivel (por ejemplo, de 44-49 a 40-44 en las zonas de la 5.ª y 6.ª medalla).
- Las partidas con el parche anterior vuelven a mostrar el botón de actualización (wl-rand-gen5-17).
- Incluye todo lo de la 3.6.11. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.11] - 2026-12-16

- Corregido: con encuentros dinámicos los niveles de los salvajes no llegaban a escribirse y el +15 % no hacía nada.
- Los salvajes suben el 15 % y además lo mismo que los entrenadores de la partida (Nivel de entrenadores); por encima del último líder, solo el 15 %.
- Las partidas con el parche anterior vuelven a mostrar el botón de actualización (wl-rand-gen5-16).
- Incluye todo lo de la 3.6.10. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.10] - 2026-12-16

- Con la dificultad por medallas, ningún salvaje de las zonas de la 5.ª medalla en adelante sale por debajo del nivel 38.
- Las partidas con el parche anterior vuelven a mostrar el botón de actualización (wl-rand-gen5-15).

## [1.1.0-beta.3.6.9] - 2026-12-16

- Con la dificultad por medallas, todos los salvajes de la ROM suben un 15 % de nivel.
- Desde la 5.ª medalla: 15 % segundas etapas, 75 % última etapa y 10 % especies sin evolución de hasta 600 de BST.
- Las partidas con el parche anterior vuelven a mostrar el botón de actualización (wl-rand-gen5-14).

## [1.1.0-beta.3.6.8] - 2026-12-16

- Salvajes desde la 5.ª medalla: 20 % segundas etapas, 75 % última etapa de su línea y 5 % especies sin evolución de hasta 600 de BST. Ya no salen primeras etapas.
- Los entrenadores normales que quedan justo por debajo del nivel de un líder (como el Monte Reversia) suben al nivel máximo de ese líder.
- Las partidas que ya tenían el parche vuelven a mostrar el botón para actualizarlo (algoritmo wl-rand-gen5-13).

## [1.1.0-beta.3.6.7] - 2026-12-16

- El parche de dificultad ya funciona en partidas creadas con una expansión distinta de la instalada, y en las que ya tenían reparaciones o migraciones. Parte de la ROM original y de las tablas guardadas en la partida.
- Solo cambia los jefes (líderes desde el 3.º, Alto Mando, campeón) y los encuentros salvajes; el resto de equipos de la partida queda igual.
- No hace falta «Actualizar port»: el botón aparece al seleccionar la partida y al pulsar «Continuar partida».

## [1.1.0-beta.3.6.6] - 2026-12-16

- El parche de dificultad ya no depende de la expansión instalada: usa las tablas guardadas en la partida y, si hace falta, otras generaciones de la expansión de la caché.
- Ya no sale «La semilla pertenece a otro catálogo de objetos» al aplicarlo tras actualizar la expansión. Admite partidas creadas con paquetes anteriores a 139b.
- Incluye todo lo de la 3.6.5. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.5] - 2026-12-16

- Las Randomlockes ya creadas tienen el botón «Aplicar parche de dificultad y progresión de random» en la ficha de la partida.
- Solo cambia los salvajes y los equipos de líderes, Alto Mando y campeón. El guardado no se toca y queda copia en random/respaldo-dificultad-v1.
- Al pulsar «Continuar partida» sin el parche sale un aviso con «Sí» o «Instalar actualización».
- Incluye todo lo de la 3.6.4. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.4] - 2026-12-16

- Nueva opción «Dificultad por medallas» (Progresión y reglas; el ajuste equilibrado la trae activada): los Pokémon salvajes dependen de la zona. Hasta la 2.ª medalla solo salen primeras etapas, hasta la 4.ª como mucho segundas y desde la 5.ª casi solo segundas y terceras.
- Con esa opción, los líderes (desde el 3.º), el Alto Mando y el campeón llevan seis Pokémon, sin repetir especie y del tipo del jefe. Sus movimientos son decentes (al menos tres ataques) y cada uno lleva un objeto a juego con su equipo.
- Las partidas y recetas anteriores no cambian: la opción usa su propio algoritmo (wl-rand-gen5-12).
- Incluye todo lo de la 3.6.3. Para probarlo, crea una partida nueva con «Dificultad por medallas» activada.

## [1.1.0-beta.3.6.3] - 2026-12-15

- Jellicent, Mandibuzz y Braviary vuelven a aparecer su día de la semana y se reinician cada semana en Blanco 2 y Negro 2.
- El calendario del juego usa la hora local de Windows.
- Incluye todo lo de la 3.6.2. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.2] - 2026-12-15

- Corregida la copia en la nube de las Randomlockes cuando hay varias expansiones antiguas guardadas en el PC.
- Incluye todo lo de la 3.6.1. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6.1] - 2026-12-15

- Corregida la configuración de la cuenta y la nube del launcher, que se había quedado sin los datos del proyecto en la 3.6.
- Incluye todo lo de la 3.6. Tras actualizar, pulsa «Actualizar port».

## [1.1.0-beta.3.6] - 2026-12-15

- Rueda Aural y Cerco Dimensión se pueden usar con cualquier especie.
- Las megapiedras ya no chocan con los IDs nativos y se abren los encuentros semanales.
- Corregido el día del calendario de Jellicent en las dos ediciones.
- Grutas Ocultas con flujo aleatorio propio (desactivado por defecto) que respeta los filtros de salvajes.
- Si el Coliseo no empieza, el launcher explica el motivo en español.
- Los registros de partida conservan solo los cinco últimos.
- Tras actualizar el launcher, pulsa «Actualizar port». Puedes seguir en la misma partida y con la misma semilla.

## [1.1.0-beta.3.5] - 2026-12-13

- La ficha de combate muestra la habilidad que tiene el Pokémon tras megaevolucionar, con su nombre y descripción.
- Tras actualizar el launcher, pulsa «Actualizar port». Puedes seguir en la misma partida y con la misma semilla.

## [1.1.0-beta.3.4] - 2026-12-12

- Corregido el cierre al entrar en la arena del Torneo Fayenza en Pokémon Negro 2 y Blanco 2.
- Puedes continuar tu Randomlocke con la misma partida y la misma semilla.
- Tras actualizar el launcher, pulsa «Actualizar port» en las ediciones que utilices.

## [1.1.0-beta.3.3] - 2026-12-10

- Coliseo privado entre dos Randomlockes distintas: cada Pokémon combate con sus propios datos, también los tipos si la especie se repite. Solo un movimiento repetido con datos distintos usa los del anfitrión.
- Los dos jugadores necesitan esta versión y la misma expansión.
- Tras actualizar, pulsa «Actualizar port» en Negro 2 y Blanco 2 (unos minutos).

## [1.1.0-beta.3.2] - 2026-12-10

- Al recuperar de la nube una Randomlocke creada con otra versión de la expansión, el launcher la descarga solo y la rehace con tu ROM. Ya no hace falta copiarla a mano desde el otro PC.

## [1.1.0-beta.3.1] - 2026-12-10

- Cuenta de Erronka Ports para tus partidas de Pokémon: en Partidas → «Copias y nube» vincula tus partidas de Blanco 2 y Negro 2 y continúalas en otro PC. Se sincronizan solas al guardar y al cerrar el juego.
- Si una partida avanzó en dos PC, se guardan las dos versiones y eliges con cuál seguir. Antes de vincular o sustituir una partida se hace una copia completa.
- Nuevo editor «PKHeX» para partidas de Blanco 2 y Negro 2: botón «Editar con PKHeX» en la ficha de la partida. Guarda solo al pulsar «Guardar», con copia previa.

## [1.1.0-beta.3] - 2026-12-10

- Nuevo editor de partidas «PKHeX» dentro de Pokémon: equipo, cajas, cada Pokémon, bolsa, entrenador, Pokédex y copias de seguridad. Sirve para partidas originales y Randomlockes, también con la expansión.
- Pulsa «Editar con PKHeX» en la ficha de una partida de Blanco 2 o Negro 2. Abrirla no cambia nada: se guarda solo al pulsar «Guardar», con el juego cerrado y una copia de seguridad previa.

## [1.1.0-beta.2.4] - 2026-12-10

- Las descripciones de los movimientos y habilidades nuevos ya caben enteras en sus ventanas. Las Randomlockes que ya tienes se corrigen solas al abrirlas (con copia previa; el guardado no se toca).
- Activar a mano el paquete de expansión 139b desde una expansión anterior a la 139 ya no da «La migración requiere dos paquetes…»: se activa el paquete entero.

## [1.1.0-beta.2.3] - 2026-12-10

- Corregida la pantalla negra antes del barco tras la segunda medalla con el C-Gear encendido: la partida empieza siempre con él apagado. Requiere «Actualizar port». No enciendas el C-Gear durante la partida.
- Coliseo directo: la ventana avisa mientras espera al otro jugador y, si no conecta, el launcher dice qué comprobar (IP, puerto y cortafuegos).

## [1.1.0-beta.2.2] - 2026-12-09

- Corregido el cierre o cuelgue del juego al evolucionar un Pokémon y elegir no aprender el movimiento nuevo (tanto «Conservar movimientos antiguos» como «Olvidar» y luego cancelar). Requiere «Actualizar port».

## [1.1.0-beta.2.1] - 2026-12-09

- WiiLauncher pasa a llamarse Erronka Ports. Ahora hay un solo programa, erronka-ports.exe: el runtime de Pokémon va dentro y ya no hace falta gen5.exe. Tus partidas, instalaciones, ajustes y mods siguen donde estaban, y los accesos directos se actualizan solos.
- Si el juego se cierra por un error, el launcher sigue abierto, lo explica y guarda un informe. En Instalación puedes exportarlo a Descargas sin tus rutas personales.
- Esc en Pokémon abre «¿Quieres salir del juego?» con «Volver al juego» seleccionado, en vez de cerrar de golpe.
- Robasombra, Bastión Final, Trampa Venenosa, Fertilizante, Defensa Floral, Aura Magnética y Piñón Auxiliar usan el sistema de cambios de características del propio juego.
- «Mejores movimientos» es más moderado. Tus Randomlockes con esa opción se actualizan una vez al jugar: solo cambian los movimientos de los entrenadores, con copia de seguridad y sin tocar el guardado.
- «Reparar el Mapa» (opcional) para las Randomlockes antiguas en las que la niña da la Floettita.
- La expansión hasta Gen IX se instala, actualiza y repara desde Instalación, comprobando antes el espacio libre y reintentando las descargas cortadas. Puedes dejar que se instalen solas las actualizaciones recomendadas.
- Los movimientos de tipo Hada vuelven a tener su recuadro rosa en combate.
- El launcher puede instalar GCC por su cuenta: un botón descarga el compilador de nuwen.net, comprueba su huella, muestra el progreso y permite cancelar y continuar después. No necesita administrador ni cambia el PATH.
- Los nombres de movimiento que no caben se juntan un poco en vez de cortarse, en todas las pantallas. Requiere «Actualizar port».

## [1.1.0-beta.2] - 2026-12-08

- Los premios de los entrenadores tras el combate se sortean con «Regalos y premios». Se conservan los objetos clave, las MO y la opción aparte de MT.
- Los movimientos con nombres largos, como Azote Torrencial, ya muestran su nombre en combate. Requiere «Actualizar port».
- Nueva opción de progresión de especies: iniciales de primera etapa y potencia baja, y salvajes y entrenadores ajustados a la etapa y la potencia de cada hueco original.
- Nueva opción de Pokémon extra para rivales y jefes, hasta un máximo de seis. El límite normal del equipo ya no añade miembros por su cuenta.
- La instalación comprueba el compilador antes de importar la ROM y permite reintentar tras configurar GCC.

## [1.1.0-beta.1] - 2026-12-07

- Pokémon Blanco 2 y Negro 2 en español llegan en beta al launcher, con Randomlocke y soporte para paquetes locales Gen5 139.
- Se corrige la detección de GCC cuando el compilador de Mario Party 9 ya está instalado. Los errores de Gen5 se conservan en el registro local de compilación.
- Las nuevas Randomlockes incluyen la opción de aleatorizar regalos y premios fijos. Los objetos clave y las MO se conservan.
- El Coliseo privado por IP y puerto se ha probado con dos instancias en un PC. Las pruebas entre dos ordenadores, de campaña completa y de postgame siguen pendientes.
- El runtime de Pokémon se instala aparte en instalaciones nuevas. Las partidas, semillas y paquetes locales existentes se conservan al actualizar el launcher.

## [1.0.0-beta.8] - 2026-11-24

- Cuenta en pruebas: registro, inicio de sesión, recuperación por código y alias. Para habilitarla, configura un proyecto Supabase compatible mediante WL_SUPABASE_URL y WL_SUPABASE_PUBLISHABLE_KEY. La instalación estándar permite jugar como invitado.
- Mario Party 9 y Wii Party pueden usar un guardado separado por cuenta al jugar sin conexión. La cola reintenta las subidas y conserva ambas revisiones si dos equipos avanzan por separado.
- Desde Cuenta puedes consultar el historial, recuperar una revisión con respaldo, exportar una copia local y comparar referencias de mods entre instalaciones.

## [1.0.0-beta.7] - 2026-11-23

- Mario Party 9 abre el juego para el anfitrión al pulsar «Empezar» desde la sala, con o sin mods.
- Un solo clic en «Unirse» deja la solicitud en cola mientras se comprueban los mods. En Mario Party 9 el launcher reintenta automáticamente los cortes antes de entrar.
- Mario Party 9 conserva la orden de inicio y los motivos de rechazo aunque lleguen justo antes de que se cierre la conexión.

## [1.0.0-beta.6] - 2026-11-23

- Mario Party 9 admite mods de datos mediante archivos de reemplazo y paquetes Riivolution de solo archivos. Puedes importarlos como ZIP o carpeta y gestionarlos con perfiles.
- El catálogo de GameBanana indica qué mods tienes instalados. Al actualizar uno, se conserva la versión anterior y se mantienen el orden, la activación y las opciones compatibles del perfil.
- El launcher compara los mods al unirte a una sala. Puede descargar los paquetes exactos que te falten desde GameBanana, con tu permiso. Verifica los archivos antes de marcar Listo y restaura tu perfil al salir.
- Los paquetes pueden declarar dependencias. El launcher muestra los requisitos e identifica qué mod y versión debes activar.

## [1.0.0-beta.5] - 2026-11-19

- Online: al empezar la partida desde la sala, la ventana del juego pasa al frente (o se minimiza el launcher).
- Mario Party 9 y Wii Party: el launcher usa la carpeta de instalación que eligieras en el instalador de cada juego.
- Instaladores de Mario Party 9 y Wii Party: comprueban que puedes escribir en la carpeta elegida antes de empezar. No hace falta recompilar los juegos y las salas siguen siendo compatibles.
- Servidor de Mario Kart Wii LAN: si queda en marcha una copia anterior del servidor, se apaga antes de arrancar la nueva, y un primer arranque interrumpido se repara solo.

## [1.0.0] - pendiente de aprobación

- El launcher se actualiza solo: comprueba al abrir (como mucho cada 6 horas) y te avisa sin interrumpir.
- Nueva sección «Ajustes del launcher»: versión instalada, buscar actualizaciones, novedades y canal beta opcional.
- Las actualizaciones van firmadas y se verifican antes de instalarse; si algo falla, vuelve sola la versión anterior.
- Solo se actualiza el launcher: juegos, partidas, salas y ajustes no se tocan.

## [1.0.0-beta.4] - 2026-11-19

- Nueva página «Mods» en Wii Party: importa mods (ZIP o carpeta, también arrastrándolos), revísalos antes de instalar, actívalos o desactívalos, ordénalos y guarda perfiles. Tu disco y tus partidas no se tocan.
- «Explorar» busca mods de Wii Party en GameBanana y te dice si funcionan con tu disco antes de descargar nada; los que llevan código, ejecutables o discos enteros se rechazan con el motivo.
- «Actualizaciones» de mods bajo demanda: la versión anterior queda instalada para volver a ella.
- Online con mods: solo entran en una sala quienes tengan exactamente los mismos mods. «Comparar mods» explica qué te falta y ofrece usar un perfil temporal igual al del anfitrión o descargar lo que falte (con tu permiso). Al salir vuelve tu perfil de siempre.
- Mario Party 9: parche de estabilidad del online. El launcher descarga solo el instalador nuevo; después pulsa «Instalar o actualizar» en Mario Party 9. Todos los jugadores de una sala deben tenerlo.
- El launcher ya puede actualizar solo los instaladores de Mario Party 9 y Wii Party.
- Descarga más ligera: el paquete completo pasa de 401 a unos 290 MB y cada actualización de unos 9 a unos 6 MB.

## [1.0.0-beta.3] - 2026-11-19 (no publicada: sustituida por la beta.4)

- Descarga más ligera: el paquete completo pasa de 401 a unos 285 MB y cada actualización de unos 9 a unos 6 MB.
- El instalador de Mario Kart Wii ocupa 400 MB menos en disco: solo lleva el compilador para PCs de 64 bits.

## [1.0.0-beta.2] - 2026-11-18

- Nueva descarga completa WiiPorts-<versión>.zip: trae los instaladores de Wii Party, Mario Party 9 y Mario Kart Wii (beta) y el servidor LAN de Mario Kart, para instalar desde tu WBFS sin bajar nada más.
- «Instalar» ya no pide un .exe si falta el instalador: explica qué descargar.
- Mario Kart Wii LAN: dos PCs reales entraron en el servidor y se añadieron como amigos; una carrera completa aún no está confirmada.

## [1.0.0-beta.1] - 2026-11-18

- Primera beta con actualizaciones automáticas: para probar en dos o tres PCs antes de la 1.0.0.

- El launcher se actualiza solo: comprueba al abrir (como mucho cada 6 horas) y te avisa sin interrumpir.
- Nueva sección «Ajustes del launcher»: versión instalada, buscar actualizaciones, novedades y canal beta opcional.
- Las actualizaciones van firmadas y se verifican antes de instalarse; si algo falla, vuelve sola la versión anterior.
- Solo se actualiza el launcher: juegos, partidas, salas y ajustes no se tocan.

## [0.1.0-clase] - 2026-11-18

- Versión repartida en clase en `WiiPorts-clase.zip`, sin actualizaciones automáticas.
