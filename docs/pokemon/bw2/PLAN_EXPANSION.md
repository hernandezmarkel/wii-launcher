# Plan de la expansión Gen IX — E1 (evidencia y decisión pendiente)

25/11/2026, Claude. Estado: vía C elegida por el usuario el 25/11/2026.

## Workflow vigente de la versión 1.0

El objetivo es completar una Randomlocke con toda la expansión en Blanco 2 y Negro 2 españoles y combatir por Internet contra un amigo desde el juego. La fase 05 conserva sus validaciones de objetos. La conexión del Coliseo tiene un alcance propio fijado para la 1.0. La numeración conserva el workflow maestro de Pokémon Gen5 Expansion. El cierre V2 detallaba los criterios de auditoría, motor, recursos, catálogos, randomización, instalación y QA que siguen aplicando.

| Fase del workflow maestro | Clasificación | Entrega pendiente para la 1.0 |
| --- | --- | --- |
| 00 y 01. Auditoría y límites | Obligatoria | Actualizar la matriz y comprobar rutas de IDs, guardados, progresión y combate antes de modificar sistemas compartidos. |
| 02. Motor | Obligatoria | Estabilidad, compatibilidad de guardados anteriores, Pokédex ampliada con vistos, capturados, formas y búsqueda, y mensajes de error verificables. |
| 03. Especies y recursos | Obligatoria | Las 376 especies añadidas y todas las formas admitidas. Completar auditoría de identidad, iconos, animaciones de especies y gritos. |
| 04. Movimientos | Obligatoria para efectos y MT | Completar lógica, efectos, compatibilidad de MT y regresión de los donantes de Gen V. Las animaciones propias de los movimientos pasan al backlog. |
| 05. Objetos | Obligatoria y en ejecución | Catálogo de 224 entradas. Variocolor, siluetas y variantes tienen pruebas de juego en las dos ediciones. Se recogieron y recargaron Saquito Fragante y Dulce de Nata en semillas ordinarias de ambas ediciones. Se conserva la prueba del método nativo equipado. El intercambio entre jugadores pasa al backlog. Se añadieron y probaron vías de evolución al subir de nivel. Queda verificar la obtención de los ejemplares y su evolución en un mismo recorrido de aventura. Los iconos donantes funcionales pasan al backlog estético. [Relevo](HANDOFF.md) |
| 06. Habilidades | Obligatoria | Completar efectos reales, incompatibilidades intencionadas y persistencia de identificadores. |
| 07 y 08. Formas y megas | Obligatoria | Formas independientes, megas temporales y permanentes, restauración y bosses autorizados. Conservar las decisiones de diseño abiertas. |
| 09. Evoluciones | Obligatoria | Métodos compatibles con el motor, la progresión y las semillas. La candidata añade rutas por nivel para las ocho ramas de Cordón Unión cuando el ítem falta en una semilla. Kadabra y Boldore tienen pruebas en ambas ediciones. Continuar con las evoluciones especiales, el tutor de Pueblo Chamota y las fuentes de Roca del Rey por semilla. |
| 10. Randomizador | Obligatoria | Generación completa, Level Cap, entrenadores y bosses, persistencia, semillas deterministas e integración gráfica. Conservar el modo informativo aprobado de Level Cap hasta acordar cualquier restricción. |
| Combate privado | Obligatoria y en ejecución | Coliseo por TCP directo con anfitrión, puerto configurable e invitado por IP y puerto. Individuales y dobles, cruce Blanco 2/Negro 2 con tablas compatibles, contenido moderno, rechazo de versiones incompatibles, desconexiones, revanchas y guardados protegidos. La aceptación exige pruebas entre dos ordenadores, por LAN y por Internet. [Pruebas](TESTS.md#combate-privado-en-el-coliseo) |
| 11 y 12. QA y cierre | Obligatoria | Validar ambos ports, actualización e integración gráfica, conexión entre redes distintas, desconexiones y recorridos completos desde el inicio hasta el postgame con varias semillas. |
| Optimización y presentación fuera de los criterios de estabilidad | Opcional | Telemetría adicional y mejoras visuales y de rendimiento cuando no afecten el cierre. Rankings, matchmaking público y espectadores quedan fuera de 1.0. |

### 07/12/2026 · Alcance del Coliseo

La única entrada de red de la 1.0 es la conexión directa por IP y puerto. El anfitrión abre el puerto TCP elegido y el invitado escribe la dirección y el puerto. Cada jugador confirma en el mapa con su equipo actual. El protocolo compara versión y datos de combate. La aventura, la expansión y la integración del Randomlocke con el launcher conservan su propio flujo de instalación y verificación.

### Backlog posterior a la 1.0

| Tarea aplazada | Trabajo que se conserva |
| --- | --- |
| Dualocke completo y reglas multijugador automáticas | Pantallas, modelos, contratos y herramientas existentes. |
| Sincronización de capturas, SoulLink y rutas compartidas | Diseño, pruebas y documentación existentes. |
| Visualización en tiempo real del equipo del rival y ruleta de recompensas | Interfaz y contratos ya desarrollados. |
| Animaciones propias de los movimientos | Donantes funcionales activos. Se conservan 119 recursos B2MA, 113 enlaces, extractores e inventarios. |
| Chapa Plateada | Requisitos, inventario y decisión de alcance vigentes. |
| Iconos provisionales de objetos | Se mantienen los 25 donantes funcionales identificados hasta disponer de recursos definitivos reutilizables. |
| Invitaciones desde el launcher, códigos de salas privadas, sistema de amigos y servidores de matchmaking | Se conserva el diseño existente para una futura versión. |
| Intercambio de Pokémon entre jugadores | Aplazado en la 1.0. Se conservan las pruebas del método equipado, su consumo y la investigación del Club Unión. |

### Preparación de la beta privada

Trabajar los P0 que comprometen motor, guardados o progreso y los P1 necesarios para jugar una Randomlocke con la expansión. La lista separa errores reproducidos, mecánicas incompletas y pruebas pendientes. Los P2 quedan en el backlog. [Candidata, prioridades y recorrido de aceptación](BETA_TESTERS.md)

### Puerta de cierre de la 1.0

La aventura completa y el postgame se recorren por edición con varias semillas. Registrar los tramos cubiertos por ejecución real o automatizada y los checkpoints, incluidos rivales, gimnasios, Equipo Plasma, Alto Mando y campeón. Queda abierta la versión mientras haya fallos críticos de progresión, captura, evolución, forma, guardado o combate. El online se acredita por IP y puerto con dos partidas reales en ordenadores distintos, primero en LAN y después entre redes distintas. Cada ejecución comprueba versiones, formato, salida normal y desconexiones. La verificación cubre individuales, dobles y el cruce entre ediciones. Los dos guardados originales deben conservar sus hashes y seguir abriendo. [Investigación de combate privado](COMBATE_PRIVADO.md) · [Pruebas](TESTS.md)

## Prioridades históricas · relevo del 26/11/2026

La [matriz vigente](MATRIZ_EXPANSION.md) conserva las fases 00–12 del workflow maestro y recoge el alcance hasta Leyendas Z-A, Megadimensión y habilidades oficiales de Champions. El orden de ejecución del cierre V2 se actualizó el 02/12/2026. Se validan cambios en ambas ROM españolas y por capas, desde datos y compilación hasta combate y persistencia.

### Prioridades del cierre V2 del 02/12/2026

1. Corrección de errores del motor.
2. Habilidades modernas.
3. Efectos de movimientos modernos.
4. Objetos modernos restantes.
5. Formas alternativas.
6. Megaevoluciones.
7. Métodos evolutivos de Pokémon Añil.
8. MT modernas.
9. Pokédex ampliada.
10. Modernización del combate.
11. Compatibilidad con Randomlocke.
12. Integración con el launcher.
13. Validación integral de ambos ports.

Las animaciones propias de los movimientos modernos están **APLAZADAS POR DECISIÓN DEL USUARIO**. Se deja el trabajo con B2MA y la búsqueda, conversión e importación de animaciones propias para una futura actualización audiovisual. Los donantes de Gen V funcionales son válidos para el cierre inicial. La QA comprueba sus regresiones visuales y sigue exigiendo los efectos completos de los movimientos. [Decisión](DECISIONS.md#02122026--animaciones-de-movimientos-y-prioridades-de-cierre)

## Cómo funciona el port (base del plan del 25/11)

- gen5 traduce a C el código ARM9 y los overlays **de la ROM al instalar** y lo compila una vez (`game.dll`). Los datos (NARC) se leen en ejecución, por eso el randomizador puede cambiarlos con un parche por partida sin recompilar.
- Añadir especies por encima de 649, el tipo Hada, habilidades o movimientos nuevos **no es solo datos**: cambia tablas de tamaño fijo, bucles y efectos dentro del código (combate, Pokédex, cajas, guardado). Eso exige código nuevo que gen5 compile.
- Consecuencia: una expansión real necesita una **instalación «expandida» propia** (una ROM modificada a nivel de código, recompilada una vez), separada de la vanilla. Encima de ella el randomizador seguiría funcionando con parches por partida.

## Fuentes revisadas

| Fuente | Commit | Hallazgo |
|---|---|---|
| White2Upgrade (`ds-pokemon-hacking`) | `882df3f` (05/05/2025) | Solo hasta 721 especies y tipo Hada; se declara «heavy work in progress». Construye sobre **Blanco 2 inglés (`IRDO`)**; no Negro 2 ni español. Inyecta su código como una DLL que el juego carga en tiempo de ejecución (PMC/CTRMap), no como código de la ROM: gen5 no la recompila y dependería del intérprete de respaldo, sin probar. **Sin archivo de licencia**: no se puede reutilizar su código ni sus sprites sin permiso de los autores. |
| pokebw2 | — | Decompilación de B2/W2 inglesas; útil para entender estructuras. Licencia GPL-3.0 (revisar compatibilidad antes de copiar). |
| hg-engine, pokeemerald-expansion | — | Otros motores (HGSS, GBA): referencia de comportamiento, no código trasladable. |
| Pokémon Showdown | — | Referencia de datos y efectos Gen IX (MIT); válida como oráculo de pruebas, no como motor. |

Recursos gráficos: los sprites de Gen VI–IX en estilo DS que existen son obras de fans o de Nintendo; ninguno de los repos revisados declara permiso de reutilización.

## Opciones

| Opción | Qué implica | Problemas |
|---|---|---|
| A. Adaptar White2Upgrade | Aplicarlo a una ROM, instalarla con gen5 y comprobar si su DLL funciona por el intérprete. | Requiere Blanco 2 **inglés** (no lo tienes), solo llega a 721, solo Blanco 2, sin licencia: hay que pedir permiso a sus autores. |
| B. Expansión propia sobre gen5 | Ampliar tablas y lógica directamente en el código C generado/runtime, con catálogo común y datos de Showdown. | Trabajo de meses: combate (Hada, cientos de efectos), Pokédex, guardado, gráficos. Hace falta una fuente de sprites con permiso. |
| C. Expansión por fases empezando por lo que es dato | Primero lo que no necesita código nuevo: mentas, Cápsula/Parche Habilidad si el motor lo permite, movimientos/habilidades existentes en nuevos learnsets. Después la parte de código. | La parte llamativa (especies nuevas, Hada) llega al final. |

## Recomendación

Opción C, empezando por un microprototipo de límites (leer un registro de especie > 649 en el runtime sin romper vanilla) y por el catálogo común con estados DATA_ONLY / VERIFIED. Paralelamente, si quieres la vía A, hace falta: Blanco 2 inglés propio y permiso de los autores de White2Upgrade.

## Qué necesito de ti

1. Elegir vía: A, B o C.
2. Para cualquier especie nueva visible: una fuente de sprites/iconos que podamos usar con permiso.
