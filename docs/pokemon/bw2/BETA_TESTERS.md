# Candidata privada de Pokémon Gen5 Expansion

## Beta 2, candidata 6 (08/12/2026)

ZIP local `build-pokemon/beta2-candidata-6/Gen5-Expansion-1.0-beta.2-candidata-6-Windows-x64.zip` (SHA-256 `0442bada…8ff491` en `SHA256.txt`). Launcher `f0cd267`, Gen5 `77867b8` (`randomExtras: 1`). Hay que sustituir los dos ejecutables y pulsar **Actualizar port** en cada edición. Paquete de expansión corregido en `Descargas\Paquete-expansion-Gen5-139b` (Mapa, Bloc amigos y los otros objetos de la historia, fuera de las megapiedras).

Novedades: cada Randomlocke nueva trae el Caramelo Infinito en Objetos clave y 60 huevos de especies distintas en las cajas 4 y 5 (objeto nativo, habilidad y tres movimientos aleatorios; 20 ciclos de eclosión como máximo). Verificado en partida en Blanco 2 con expansión: el caramelo sube de nivel dos veces seguidas sin gastarse, las cajas guardan los 60 huevos con objeto y el Bloc amigos vuelve a su nombre.

Qué probar además: eclosionar un huevo y comprobar habilidad, objeto y movimientos; activar el paquete 139b sobre el activo.
## Beta 2, candidata 5 (08/12/2026)

ZIP local `build-pokemon/beta2-candidata-5/Gen5-Expansion-1.0-beta.2-candidata-5-Windows-x64.zip` (SHA-256 `3933f38e…fd362` en `SHA256.txt`). Launcher `2bb6e32`, mismo Gen5 `dab816d` que la candidata 4: solo cambia `wii-launcher.exe` y no hace falta **Actualizar port** otra vez. Con las opciones de ZX, los objetos MO (420–425) quedan fuera de suelo, tiendas, premios, objetos de entrenador y Recogida; los presets de Beta 2 siguen idénticos. Reelegir el paquete de expansión activo ya no da error de migración, y los mensajes indican dónde activar la expansión.

Qué probar además: activar el paquete de expansión en cada edición y crear una Randomlocke con la expansión; recibir una MO en su sitio de la historia (MO01 Corte en Ciudad Engobe).

## Beta 2, candidata 4 (08/12/2026)

ZIP local `build-pokemon/beta2-candidata-4/Gen5-Expansion-1.0-beta.2-candidata-4-Windows-x64.zip` (SHA-256 `405ddc08…affb1` en `SHA256.txt`). Launcher `723d07d`, Gen5 `dab816d` (`romPatch: 3`). Añade movimientos de MT y de tutores, Recogida, tutores prefiriendo el tipo y coherencia de tutores y nivel; corrige la creación bloqueada con encuentros dinámicos y los textos de intercambios. Hay que sustituir los dos ejecutables y pulsar **Actualizar port** en cada edición.

Qué probar además: una MT comprada o recogida (movimiento y descripción en la Bolsa), el tutor de Ciudad Fayenza, un Pokémon con Recogida y un intercambio con mote.

## Beta 2, candidata 3 (08/12/2026)

ZIP local `build-pokemon/beta2-candidata-3/Gen5-Expansion-1.0-beta.2-candidata-3-Windows-x64.zip` (SHA-256 en `SHA256.txt`). Launcher `5339aa8`, mismo Gen5 que la candidata 2 (`688d1cc`). Añade estáticos y regalos, intercambios del juego y abrir, guardar y copiar ajustes de ZX (.rnqs). Se actualiza igual: sustituir los dos ejecutables y **Actualizar port**.

Qué probar además: un legendario (Cobalion, o los Regis y Regigigas), un regalo (Eevee en Ciudad Porcelana), un fósil, un intercambio con especie pedida y su diálogo, y guardar un .rnqs y abrirlo en ZX 4.6.1.
## Beta 2, candidata 2 (08/12/2026)

ZIP local `build-pokemon/beta2-candidata-2/Gen5-Expansion-1.0-beta.2-candidata-2-Windows-x64.zip` (SHA-256 en `SHA256.txt`). Launcher 1.1.0-beta.2 (`4482019`), runtime `0.1.0+688d1cccec` (Gen5 139, `romPatch: 2`, `dynamicEncounters: 1`). Sustituye a la primera Beta 2 local, que se conserva en `build-pokemon/beta2` como control.

Cambios: GCC automático (ya no hace falta `WL_GEN5_CC` ni PATH), creador con las opciones de ZX 4.6.1 ([paridad](PARIDAD_RANDOMIZADOR_ZX.md)), importador de ajustes de ZX, encuentros dinámicos ([estado](ENCUENTROS_DINAMICOS.md)) y nombres largos de movimiento.

Actualizar desde la Beta 1 o la primera Beta 2: copia de `%APPDATA%/WiiLauncher/pokemon/saves`, sustituir los dos ejecutables y **Actualizar port** en cada edición. Las Randomlockes existentes conservan su parche.

Qué probar, por orden:

1. Instalación limpia en un PC sin GCC: descarga, cancelación y reintento, compilación y arranque.
2. Randomlocke nueva con opciones de varias pestañas hasta el primer rival y el primer líder, en cada edición.
3. Encuentros dinámicos: guardar, recargar y comprobar que la secuencia se repite; huir en Negro 2.
4. Importar una cadena real de ZX 4.6.1 y revisar la lista de lo no importado.
5. Abrir una Randomlocke de la Beta 1 y otra de la primera Beta 2.

Las opciones nuevas están implementadas y compiladas, con una generación de comprobación por grupo. Ninguna está verificada en partida.

## Versión anterior

**Estado de la beta. Validación abierta.** Las compilaciones locales sirven para QA. La aceptación exige completar la aventura y el postgame con varias semillas en cada edición y comprobar el Coliseo entre dos ordenadores, por LAN y por Internet. La compilación de QA incluye Gen5 139, runtime `2aa6f0a` y launcher `dc5e732` con el sorteo de regalos. En las Randomlockes nuevas, **Objetos → Regalos y premios** viene activado. El parche conserva los objetos clave y las MO.

## Instalación y configuración

1. Extrae la candidata en una carpeta nueva. El launcher carga `pokemon/gen5/gen5.exe` junto a su ejecutable. Si apunta a otro runtime mediante `WL_GEN5_EXE`, ajusta la variable para usar el de la candidata.
2. Usa Windows x64, un compilador MinGW-w64 y tu propia ROM española de Blanco 2 (IRDS, EA70C572) o Negro 2 (IRES, 06CE7DD3). Si GCC no está en PATH, indica su ruta mediante `WL_GEN5_CC` antes de abrir el launcher.
3. Entra en **Pokémon → edición → Instalación**. Selecciona tu ROM e instala. Si el port ya está instalado, usa **Actualizar port** con el juego cerrado. Conserva una copia de la carpeta de guardados antes de actualizar. Está bajo `%APPDATA%/WiiLauncher/pokemon/saves`. La actualización recompila la caché en `%LOCALAPPDATA%/WiiLauncher/pokemon/cache`.
4. En **Instalación → Activar paquete de expansión**, selecciona el paquete Gen5 139 preparado localmente para esa misma edición. Deja `.objetos`, `.paletas` y `.habilidades` junto al G5RP. La candidata incluye los ejecutables de Windows y esta guía. Cada equipo prepara su propio G5RP, su ROM, la caché recompilada y los guardados. En este workspace, las bases de QA ya preparadas se llaman `confites-r2/expansion.g5rp` bajo `build-pokemon/qa-auditoria-combate/alcremie/<edición>`. [Preparación local](BUILD.md#paquete-local-de-confites-y-alcremie-gen5-139)
5. En **Partidas → Nueva partida → Randomlocke**, activa la expansión, elige el preset, conserva la semilla y crea la partida. Una Randomlocke existente conserva su parche, manifiesto y auxiliares en su carpeta `random`. Usa **Continuar partida** para abrirla con sus archivos.
6. Si necesitas cambiar los controles, F1 abre los ajustes del port. El **Level Cap** acordado es informativo. Los ocho niveles de referencia se guardan en el manifiesto.

Puedes usar un perfil de Windows separado para QA con `WL_LOCALAPPDATA` y `WL_APPDATA` apuntando a carpetas aisladas. Reabre y guarda dentro del juego para verificarlo. Una instalación anterior no necesita regenerar sus semillas para usar las alternativas de evolución.

## Coliseo por IP y puerto

1. Guarda en el mapa y cierra el port.
2. En **Partidas**, selecciona la partida activa y abre **Coliseo privado**.
3. El anfitrión elige **Alojar**, escribe un puerto TCP y pulsa **Escuchar**. El otro jugador elige **Unirse**, escribe la IP del anfitrión y el mismo puerto y pulsa **Conectar**. El puerto inicial es 47631.
4. Si queréis dobles, marcad la opción en los dos launchers. Usad el mismo Gen5 y catálogos de combate compatibles. Entre ediciones distintas se admiten las tablas compatibles de sus respectivos paquetes.
5. Cada jugador pulsa L+R+Select desde su mapa. Para la revancha o después de una caída, volved a confirmarlo desde el mapa. Cerrad el modo Coliseo y elegid **Continuar partida** para volver a guardar el progreso de la aventura.
6. En LAN se usa la IP local del anfitrión. Por Internet el puerto del anfitrión debe ser accesible desde la otra red. Consultad `<edición>-coliseo.log` en la carpeta local de logs ante un rechazo.

La entrada por PowerShell también está disponible. [Comandos y prueba entre dos ordenadores](BUILD.md#coliseo-directo-por-ip-y-puerto)

## Auditoría y errores conocidos

Las prioridades cubren el workflow maestro 00–12, el cierre V2 A–H y el alcance de Gen5 Expansion 1.0. Una verificación pendiente se identifica como tal. Los P2 quedan en el backlog.

| Prioridad | Fases | Pendientes y estado |
| --- | --- | --- |
| P0 | 00–02, 11–12 · Auditoría, motor y guardados | Las correcciones anteriores de captura moderna, Mochila Escape y Última Palabra tienen pruebas en ambos ports. La candidata repitió la captura de Alcremie forma 30 y Pecharunt enviado al PC con el equipo lleno. Las dos ediciones conservaron los dos bancos válidos. Falta la regresión con capturas y recargas encadenadas durante la aventura. |
| P0 | 10–12 · Progresión | Las semillas Caos `acceso-evolutivo-24` y `acceso-evolutivo-70` llegan a Ciudad Engobe en ambas ediciones. Desde copias previas al inicial, Caos 24 completó el combate con el rival en ambas ediciones. En Caos 70, Necrozma cae ante Eternatus en ambas ediciones. Con Caos 24 en Negro 2 y Caos 70 en Blanco 2 se guardó y recargó el Centro Pokémon. Ambas copias salieron al mapa y guardaron tras recibir el Mapa de Teselia. Quedan los ocho gimnasios, Equipo Plasma, Liga, campeón y postgame. Los checkpoints upstream disponibles son IRDO, por lo que sirven como referencia del port inglés. |
| P1 | 03, 07 · Especies y formas | Revisar casos funcionales de formas, recursos ausentes que afecten a su identificación, cambios persistentes y restauración en combate. El registro moderno y el variocolor tienen pruebas representativas hasta el límite nacional 1025. |
| P1 | 04, 06 · Movimientos, MT y habilidades | El inventario registra 275 movimientos. Hay 1 con lógica propia pendiente, 34 con lógica propia sin cobertura suficiente, 9 parciales y 10 donantes sin verificar. Sigue abierto Bastión Final y sus interacciones. Las 150 habilidades se clasifican en 67 propias, 55 parciales, 17 provisionales, 8 implementadas sin prueba jugable y 3 no aplicables. Priorizar efectos incompletos, exclusivas en especies incompatibles, turnos múltiples, supresión y persistencia. |
| P1 | 05 · Objetos | El catálogo contiene 224 entradas activas. La obtención, uso y persistencia se verificaron por familias y casos representativos. Queda repetir los casos pendientes de obtención normal y efectos de combinaciones de Randomlocke. |
| P1 | 08 · Megaevoluciones | Hay pruebas de megas salvajes permanentes, temporales, restauración y equipos en ambas ediciones. Los entrenadores compatibles aún pueden megaevolucionar con piedra fuera de la lista definitiva de bosses. Pendientes aprobación de esa lista, validación de tienda en el recorrido y frecuencia salvaje. |
| P1 | 09 · Evoluciones | Se localizaron 18 ramas que dependían del intercambio y 10 cuya condición por movimiento se pierde en las cuatro semillas auditadas. Sus alternativas se aplican en memoria en las partidas expandidas. Se mantienen los métodos anteriores. Poipole conserva Pulso Dragón mediante el tutor de Pueblo Chamota. También se añadieron ocho vías por nivel para las ramas de Cordón Unión cuando la semilla no entrega el objeto. Veintiséis replays en ambas ediciones comprobaron una muestra de las alternativas y sus guardados. Faltan la ruta del tutor en Pueblo Chamota, las fuentes de Roca del Rey bajo cada preset y las pruebas de los demás métodos especiales. |
| P1 | 10 · Randomizador y Level Cap | Las cuatro semillas se analizaron por datos. Las 814 filas de entrenadores por edición conservan referencias válidas y el manifiesto registra 13, 18, 24, 30, 33, 39, 48 y 51. Falta verificar esos hitos y el comportamiento de equipos y bosses al jugarlos. El bloqueo obligatorio de EXP queda fuera del alcance aprobado. |
| P1 | 10–12 · Coliseo y launcher | Replays nativos previos verificaron cruzados, dobles, desconexión y revancha con guardado intacto en un PC. El ZIP corregido permite activar el primer paquete en ambas ediciones. En Negro 2 se activó, generó y abrió una Randomlocke nueva desde la interfaz, con huellas verificadas. En Blanco 2 se comprobó la primera activación y quedan la creación y el arranque desde la interfaz de este ZIP. La ficha de partida pasa IP, puerto y formato al runtime. Negro 2 se actualizó y abrió el Coliseo desde la interfaz real como anfitrión y como invitado. Emparejó en ambos roles con Blanco 2 por bucle local sin alterar sus guardados. Otro ensayo completó dobles cruzados con la misma semilla Caos en dos procesos del mismo PC. Las semillas 24 y 70 difieren en las tablas de combate y el Coliseo las considera incompatibles. Falta el recorrido gráfico entre equipos distintos y la prueba por Internet. |
| P2 | 03–08, backlog | Iconos provisionales funcionales, animaciones propias de los movimientos, Chapa Plateada, Dualocke completo, SoulLink, ruleta, captura y rutas compartidas, invitaciones, códigos, amigos, matchmaking, intercambios y otros ports. |

[Inventario de habilidades](INVENTARIO_HABILIDADES.md) · [Inventario de movimientos](INVENTARIO_MOVIMIENTOS.md) · [Inventario de objetos](INVENTARIO_OBJETOS.md) · [Matriz de expansión](MATRIZ_EXPANSION.md) · [Plan 1.0](PLAN_EXPANSION.md)

## Continuar el recorrido de aceptación

En cada partida conserva por lo menos una semilla y el preset, la versión, la edición y la última ubicación funcional. Registra el inicial y el primer rival, cada medalla, PWT, las secuencias de Equipo Plasma, Liga, créditos y una actividad del postgame. Guarda y recarga entre tramos. Distingue las visitas, combates y desbloqueos realizados de un checkpoint abierto directamente.

## Cómo reportar un fallo

1. En la ficha de la edición, pulsa **Copiar diagnóstico local** y pégalo.
2. Copia este formulario:

```
Edición y versión del launcher:
Diagnóstico (pegado):
Dónde estabas (ciudad/ruta, medallas):
Qué hiciste justo antes:
Qué esperabas:
Qué pasó (cuelgue, cierre, gráfico, sonido, texto, guardado):
¿Se repite? ¿Cada cuánto?
Save antes del fallo adjunto (opcional, solo tuyo): sí / no
```

3. Si puedes, adjunta una copia de `save.bin` y `firmware.bin` de **antes** del fallo y el `*-run.log` de `%LOCALAPPDATA%\WiiLauncher\pokemon\logs`. Nada se sube solo: tú decides qué compartir.
