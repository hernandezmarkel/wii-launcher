# Migración de movimientos de entrenadores

Beta 2 Hotfix 1, 08–09/12/2026. Código:

- `pokemon/random/src/trainer_moves.cpp` (generador v2);
- `pokemon/random/src/run_migration.cpp` (migración y reparación);
- `pokemon/src/gen5.cpp` (`Gen5Config::prepare_random`, se llama antes de jugar).

Commits del launcher: `7fe3ae5` (migración) y `3fd2be0` (Reparar el Mapa).

**Estado:** implementado y comprobado con copias de partidas reales. La parte de combate, es decir, que los movimientos nuevos tengan sentido jugando, está pendiente de beta.

## Qué cambia

La v1 de «Mejores movimientos» (`wl-rand-gen5-10`) tomaba siempre los tres movimientos más fuertes de tipos distintos. Elegía entre todo lo que la especie aprende por nivel, por huevo y por cualquier MT compatible, sin azar y sin mirar el nivel. Por eso un Pokémon de nivel 7 llevaba Hiperrayo o Gigaimpacto.

La v2 (`wl-rand-gen5-11`) sortea cada hueco de forma ponderada y determinista con la semilla de la partida:

- por defecto usa la selección normal, es decir, movimientos de nivel recientes y adecuados al nivel;
- con la probabilidad de la banda de nivel, usa una selección que favorece la calidad (nivel, MT y huevo):

  | Banda | Nivel | Probabilidad |
  |---|---|---|
  | Inicio | ≤ 12 | 10 % |
  | Primeros gimnasios | ≤ 25 | 15 % |
  | Mitad | ≤ 38 | 20 % |
  | Últimos gimnasios | ≤ 50 | 25 % |
  | Liga y postgame | > 50 | 30 % |

- lleva como mucho un ataque de potencia 100 o más por debajo del nivel 30, y dos a partir de ahí;
- lleva al menos un ataque ofensivo si existe, y los movimientos de estado siguen disponibles;
- las MO no entran.

Descripción nueva de la opción: «Los entrenadores mejoran algunos movimientos con opciones de nivel, MT y huevo. La mejora es moderada y crece con la aventura, sin repetir siempre los más fuertes.»

## Qué partidas se migran

Solo se migran las Randomlockes que cumplen las tres condiciones:

- creadas con `wl-rand-gen5-10`;
- con «Mejores movimientos» activado y sin Metrónomo;
- sin `trainerMovesMigration` ≥ 1 en `run.json`.

Las partidas de otros algoritmos y las que no tienen la opción no se tocan. Nunca se regenera nada: el resto de la partida es byte a byte lo que era.

## Cómo se aplica

Se hace en `prepare_random_run` antes de lanzar el juego. Es idempotente, versionada (`kTrainerMovesMigration = 1`), atómica y verificada.

1. Se comprueba que el SHA-256 del `run.g5rp` es el del manifiesto. Si el parche está dañado, el aviso es otro y no se migra.
2. Se comprueba que hay espacio libre: tres veces el parche más 16 MB.
3. Se hace una copia de seguridad una sola vez en `random/respaldo-movimientos-v1/` (`run.g5rp` y `run.json`), y se comprueba su huella.
4. `migrate_trainer_moves` lee la partida (ROM base más parche), vuelve a sortear con la v2 y **solo escribe los cuatro movimientos de cada Pokémon de entrenador**.
5. `verify_trainer_moves_migration` comprueba que:
   - los rangos y la cabecera son los mismos y solo cambia un rango;
   - todos los archivos son idénticos salvo los equipos (`a/0/9/2`);
   - dentro de los equipos, solo cambian campos de movimiento.
6. Se escriben `run.g5rp.nuevo` y `run.json.nuevo`. El `run.json` nuevo lleva `trainerMovesMigration`, `trainerMovesAlgorithm`, `trainerMovesOriginalSha256` y el `patchSha256` nuevo.
7. Se hace una segunda verificación desde el disco.
8. Se renombra primero `run.json` y después `run.g5rp`. Si el proceso se corta entre los dos, la siguiente apertura lo termina. Si solo quedan los `.nuevo`, se descartan.
9. Se apunta en el registro de la partida el SHA-256 del guardado antes y después, que tiene que ser idéntico.

Si algo falla, la partida se juega con los movimientos anteriores. El jugador ve el motivo y se vuelve a intentar en la siguiente apertura. Si sale bien, el launcher muestra este aviso:

> Randomlocke actualizada: los entrenadores usan la corrección de «Mejores movimientos» (N movimientos en M Pokémon). Lo demás no cambia. Copia anterior en random/respaldo-movimientos-v1.

## Pruebas (copias, `build-hotfix/qa-migracion/t`)

Ninguna se hizo sobre el guardado real.

| Caso | Resultado | Guardado |
|---|---|---|
| a · B2 real copiada, primera apertura | Migrada: 7407 movimientos en 1896 Pokémon; 661 de 662 archivos idénticos | Idéntico |
| a · segunda apertura | Sin cambios (idempotente) | Idéntico |
| b · sin «Mejores movimientos» | No se toca | Idéntico |
| c1 · cortada tras renombrar `run.json` | Se completa en la siguiente apertura | Idéntico |
| c2 · solo `.nuevo` presentes | Se descartan y se migra de nuevo | Idéntico |
| d · ROM equivocada | Rechazada; archivos sin cambios; copia de seguridad creada | Idéntico |
| w2 · Blanco 2 con expansión (binario Beta 2) | Migrada; SHA `10bbb0cb…` igual que una generación nueva con la v11 | Idéntico |

CTest 6 de 6.

## Reparar el Mapa

Es una reparación opcional para las Randomlockes creadas con paquetes anteriores a 139b, en las que la niña da la Floettita en lugar del Mapa.

**Nunca es automática.** Se pide en Partidas → la Randomlocke → «Reparar el Mapa», con una confirmación que explica los efectos. También existe la orden `repair-story-items` de la herramienta.

Qué hace:

- comprueba el SHA del parche y de la tabla de objetos contra el manifiesto;
- mueve las megapiedras de los números de objetos de la historia a 466 y 492–497, como el paquete 139b;
- verifica que, salvo `a/0/2/4`, `a/0/0/2`, `a/2/2/8`, `a/2/8/2` y `a/0/2/5`, todos los archivos y los rangos de ARM9 son idénticos;
- hace una copia en `random/respaldo-objetos-historia`;
- escribe `.nuevo` y renombra (primero el json, después los objetos, después el parche), con recuperación si se interrumpe.

El guardado no se toca. Un objeto con ese número que ya esté en la Bolsa pasa a ser el objeto de la historia: la Floettita que dio la niña pasa a ser el Mapa.

Probado en la copia `t/m` de la Randomlocke B2 `random-1796741503`:

- desaparecen las colisiones;
- el guardado queda idéntico;
- la segunda vez no cambia nada;
- `prepare-run` funciona después.

## Compatibilidad con Erronka Ports (09/12/2026)

La migración no cambia. Erronka Ports sigue leyendo las partidas de `%APPDATA%\WiiLauncher\pokemon\saves` y llama al mismo `prepare_random_run` antes de jugar (`Gen5Config::prepare_random`, `app/pokemon_library.cpp`), con el runtime enlazado o con un `gen5.exe` externo.

Comprobado en la prueba de transición (TR-40, [resultados](resultados-transicion-erronka.md)) sobre una copia de las partidas reales, después de actualizar de la Beta 2 a Erronka Ports con el updater antiguo:

- de las tres Randomlockes, la única pendiente (`wl-rand-gen5-10` con «Mejores movimientos») se encontró y migró: 7 407 movimientos en 1 896 Pokémon, igual que en las pruebas del hotfix;
- el guardado tiene el mismo SHA-256 antes y después;
- la segunda apertura no cambia nada;
- las otras dos (sin la opción) no se tocan: mismo `run.g5rp` y sin marca de migración.
