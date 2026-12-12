# Cierre al entrar en la arena del Torneo Fayenza

## Reproducción del 12/12/2026

La beta pública más reciente es [1.1.0-beta.3.3](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.3.3). El ejecutable oficial, extraído del ZIP con SHA-256 `2f42aabd38f994c6476b4e569716544ff53e7984f9d6ff86a68eefcf54bf7185`, declara Gen5 `0.1.0+f55188a2a6`, capacidad 140 y G5RP v3. La etiqueta pública apunta al commit `ac4aa3ffa9a2a7266441e780626e5aa032d2ae07`. El desarrollo local parte de `f1187fdd9a81477dd68195e31fc6afe790e501af`, que contiene las fuentes de la Beta 3.3, el editor y la nube de Pokémon.

Cargar una copia del checkpoint `debug/checkpoints/white2/PWT` en la ROM española correspondiente. Hablar con la recepcionista del mostrador izquierdo, seleccionar Torneo Fayenza, inscribir tres Pokémon y confirmar. La recepcionista da paso a la arena y el proceso termina con código 70 antes de mostrar el recinto. No se editaron flags ni scripts. La prueba usa una copia de QA del guardado de Blanco 2 inglés, cuyo formato y posición permiten ejecutar la transición en las dos ediciones españolas.

| Escenario | Runtime | Resultado |
|---|---|---|
| Negro 2 español con Randomlocke expandida | `f55188a2a6` | `undefined instruction 0x0000F8D5 at 0x021F01E8`, fotograma 5082 |
| Negro 2 español, ROM sin parche y caché de la beta.3.3 | `f55188a2a6` | Mismo error y código 70, fotograma 5258 |
| Blanco 2 español, ROM sin parche | `f55188a2a6` | `undefined instruction 0x0000F8C5 at 0x021F0208`, fotograma 5258 |

### Causa

Los overlays ARM9 94 y 134 de Negro 2 español comparten la dirección base `0x021EEC40` y los primeros 16 bytes. La RAM de la prueba contiene el overlay 134. Su instrucción en `0x021EEC5A` reserva `0x30` bytes mientras que el 94 reserva `0x48`. El despachador verificaba solo los primeros 16 bytes y elegía el primer candidato coincidente, el 94. El código del overlay equivocado llama desde `0x021EECA2` a `0x021F01E8`, que en el 134 contiene la segunda mitad de un `bl`. El intérprete recibe esa mitad como punto de entrada y detiene el juego. La misma colisión aparece desplazada en Blanco 2 español.

El randomizador utiliza tablas especiales `a/2/5/{0,3,6,7}` para el PWT. El control sin parche falla en la misma transición antes del primer combate, por lo que las tablas de rivales, las restricciones de los equipos y los IDs ampliados quedan fuera de la corrección.

### Corrección y pruebas jugables

Ramas locales `codex/hotfix-pwt-crash` en ambos repositorios. Gen5 `39ba835657babbeff2e03a34547ac59b742ca46e` reutiliza en `src/nds/machine.rs` las firmas distribuidas por el overlay para desempatar las entradas ambiguas. Si ninguna firma permite identificar un destino único, el intérprete lee directamente el código de la RAM. Las llamadas estáticas y las entradas con un único candidato conservan su ruta habitual.

| Comprobación | Negro 2 español | Blanco 2 español |
|---|---|---|
| Binario publicado 1.1.0-beta.3.3 | Cierre reproducido con expansión | Cierre reproducido sin parche |
| Runtime corregido, checkpoint original | Selección, validación y cuadro del torneo | Selección, validación y cuadro del torneo |
| Partida histórica de Randomlocke con equipo ampliado de QA | Tres rondas, victoria, premio y regreso al vestíbulo | Tres rondas, victoria, premio y regreso al vestíbulo |
| Eventos posteriores | Escena de Equipo Plasma al salir | Escena de Equipo Plasma al salir |
| Equipo del PWT en la traza semántica | Mega-Charizard X, Greninja y Alcremie forma 32 | Mega-Charizard X, Greninja y Alcremie forma 32 |
| Movimiento y estado real | Golpe Mordaza gastó PP y redujo los PS de rivales a cero | Golpe Mordaza gastó PP y redujo los PS de rivales a cero |

El equipo de QA se preparó sobre una copia para completar las rondas en pocos turnos. Las dos ejecuciones usaron archivos de Randomlockes ya generadas. Se volvieron a calcular los hashes de los originales después de cada ejecución. El equipo conserva sus formas y habilidades en la traza de combate. Los objetos equipados 679, 674 y 681 constaron en la traza de Blanco 2. En la semilla probada de Negro 2 el PWT mostró los tres objetos como `0` durante las rondas. Se registra esta diferencia para comprobar las reglas del torneo aparte del cierre.

Se guardó desde el menú del juego al terminar el torneo y se eligió **Continuar** en un proceso nuevo en ambas ediciones. Tras recargar volvieron al vestíbulo. Se validaron la tabla de checksums, el bloque del mapa, el equipo, la bolsa y las 24 cajas en ambos bancos. El equipo guardado conservó las formas, habilidades, movimientos y objetos 679, 674 y 681 en las dos ediciones. En Negro 2 también se comprobó el Caramelo Infinito. El fixture no representa la partida de ninguno de los cuatro testers.

Se jugaron también la semifinal y la final de Fayenza. Al intentar una inscripción posterior desde el guardado recargado, la recepcionista siguió bloqueando el torneo por los eventos de historia posteriores. Los torneos opcionales después del desbloqueo quedan pendientes de una partida en ese punto.

### Cómo repetir la transición

Ejecutar desde el worktree del launcher con el ejecutable Gen5 y las cachés españolas locales. Elegir un directorio de QA nuevo. `GEN5_STATE_DIR` separa las escrituras del juego de la caché y de las partidas reales.

```powershell
New-Item -ItemType Directory -Path $qaState
Copy-Item "$runtimeSource/debug/checkpoints/white2/PWT/*.bin" $qaState
$env:GEN5_STATE_DIR = $qaState
$env:GEN5_INPUT_FILE = (Resolve-Path tools/pokemon-replays/pwt-fayenza.inputs).Path
$env:GEN5_SCREEN_EVERY = '200'
& $gen5 boot $cache "$cache/rom.nds" 7200 "$qaState/screens"
```

Para el ejecutable integrado, reemplazar `& $gen5 boot` por `& $launcher --runtime gen5 boot`. Con una semilla que ya haya inscrito al primer Pokémon al entrar en el selector, omitir los pulsos de los fotogramas 4370 y 4410 en una copia del replay. La prueba exige ver el cuadro del torneo y los rivales. Quedarse en el selector también puede devolver código 0.

### Compatibilidad y coordinación

No hay migración de guardados, semillas, recetas ni catálogos. El runtime sigue anunciando capacidad 140, G5RP v3 y Coliseo directo. La corrección funciona con la biblioteca del juego ya generada. El launcher mantiene la comprobación habitual de versión de la instalación y pide **Actualizar port** al pasar a la candidata.

Kai puede incorporar solo el commit del runtime, desde su propia rama y con el objeto Git disponible localmente. Si ya está en su historia, omitir el paso.

```powershell
git status --short
git merge-base --is-ancestor 39ba835657babbeff2e03a34547ac59b742ca46e HEAD
if ($LASTEXITCODE -eq 1) { git cherry-pick 39ba835657babbeff2e03a34547ac59b742ca46e }
```

El cambio no toca descripciones, Coliseo, Grutas, huevos ni interfaz de megas. Si Kai encuentra en BUG-07 una traza con una llamada a una dirección compartida por overlays, puede contrastar la RAM con ambos binarios. La evidencia actual vincula la colisión al PWT.

Si Kai trabaja en otro PC, puede aplicar el parche local exportado con `git format-patch -1 39ba835657babbeff2e03a34547ac59b742ca46e` mediante `git am --3way <archivo.patch>` en su rama. Revisar primero `git status --short`. La actualización del launcher se puede construir desde su rama enlazando el `libgen5.a` con ese commit incorporado. Los cambios de documentación y changelog se pueden aplicar por separado.

### Candidata y comprobaciones de compilación

- Launcher 1.1.0-beta.3.4 desde las fuentes de `f1187fdd9a81477dd68195e31fc6afe790e501af`, con las notas del hotfix, enlazado a Gen5 `0.1.0+39ba835657`. Windows x64, MinGW 15.2, SDL3 3.4.16, `WL_UPDATER_TESTING=OFF`.
- `cargo test --release --locked` con el runtime definitivo dio 259 aprobadas y 6 ignoradas. CTest aprobó las 7 suites del launcher, incluidas las de Randomlocke, integración Gen5, cuentas y updater.
- `tools/empaquetar.sh` generó el ZIP local y el manifiesto beta. Las 10 entradas de `update.txt` coinciden en tamaño, SHA-256 y contenido con el ZIP. El ZIP de actualización pesa 10.707.090 bytes y su SHA-256 es `b0b661d979646a59e194d58bbeb51af2f620d95d096891ea15d2ea2277710dd0`.
- `wl_release verify` aceptó el manifiesto publicado de la beta.3.3 con la misma clave pública que usa la candidata. El manifiesto de la candidata queda pendiente de firma de publicación. La carpeta local de entrega está en `qa/candidata`, junto a ambos worktrees.
- Se ejecutó `gen5 update` sobre copias de las cachés españolas. Pasaron a `ready` con `0.1.0+39ba835657`. El ejecutable extraído del ZIP llegó al cuadro del torneo con las dos cachés actualizadas y los mismos archivos de Randomlocke. Queda pendiente comprobar las partidas concretas de los testers cuando instalen el hotfix.

### Publicación

La [prerelease 1.1.0-beta.3.4](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.3.4) quedó publicada el 12/12/2026 a las 22:21 (Madrid). Se firmaron `update.txt` e `instaladores.txt` con la clave anclada del updater. Los dos instaladores son los mismos que en la beta.3.3. GitHub confirmó tamaño y SHA-256 de los 18 archivos y se comprobaron de nuevo las dos firmas y la huella del ZIP desde las URL públicas.

La etiqueta apunta a `ac4aa3ffa9a2a7266441e780626e5aa032d2ae07`, el mismo commit de referencia público que la beta.3.3. Las revisiones efectivas del paquete son el launcher `e3d3fb3e5d86a629d0ac6dd6a68eb784a5cea584` y Gen5 `39ba835657babbeff2e03a34547ac59b742ca46e` de los worktrees locales. El ejecutable usa las fuentes del launcher de `f1187fdd9a81477dd68195e31fc6afe790e501af`; el commit del hotfix añade las notas y el QA. Las ramas de trabajo se conservan en local. El ZIP de actualización se puede usar sobre una instalación anterior.
