# Contrato UI y port · versión 1

El código C++17 de referencia vive en `pokemon/include/wl/pokemon/model.h`. Los identificadores de edición son estables y se agrupan por familia. El proveedor de producción de esta fase queda pendiente. Sin proveedor, las capacidades están desactivadas y las ediciones piloto muestran «Port pendiente de integración». Las siete restantes aparecen como «Próximamente».

## API del launcher

- `PortAdapter::capabilities(Edition)` devuelve capacidades independientes por edición. Probar y verificar el runtime y su versión antes de anunciarlas.
- `submit(PortRequest)` copia el trabajo a una cola y devuelve aceptación, sin bloquear el hilo gráfico. Lleva edición, acción, id de operación monotónico, id de perfil (si procede) y ruta local de ROM solo para inspección e instalación. El renderer conserva identidad normalizada, nunca la ruta en un evento.
- `cancel(edición, operación)` solicita cancelación. Solo disponible para instalación y actualización. «Cancelando» es distinto de «Cancelada». Una finalización concurrente válida gana si quedó lista de forma comprobada. No cancelar otro proceso ni asumir el resultado por la solicitud.
- `drain()` entrega eventos en orden por operación, en el hilo de UI. Progreso opcional 0…1 para la fase actual, sin extrapolar ETA. Evento terminal una vez. `Installation` ignora eventos de otra edición/id y estados incompatibles. IDs nunca se reutilizan en la sesión.
- Estado de edición al arrancar mediante una lectura inicial de `status`, con proveedor real y comprobación del perfil. A futuro emitir un snapshot de estado inicial antes de aceptar comandos. `Unavailable` → `MissingRom` → `Inspecting` → `Incompatible` o `NotInstalled` → `Installing` → `Ready` o `Error`. Desde listo: `UpdateAvailable` → `Updating` → listo/error, o Play aceptado → `Running` → `Closing` → listo/error. `Cancelling` retorna al estado previo al build si se confirma.
- Error accionable y local, redactado con mensajes controlados. La ruta, la salida stderr libre, la identidad de la cuenta, los secretos, seeds y datos privados quedan fuera del diagnóstico exportable. Mantener trazas locales por fase/código de proceso y sin volcar stdout/stderr íntegros.
- En Windows, invocar proceso con ejecutable resuelto y argumentos Unicode, sin shell. Poner un límite a línea/salida/espera, descargar trabajo del hilo gráfico, mantener stderr y JSONL separados y usar un Job Object para cierre controlado del árbol si se necesita. No emitir `Ready` hasta verificar exit 0, evento terminal, identidad, versión, rutas del caché y estado postoperación. Controlar espacio, permisos y reintentos por instalación.

## Correspondencia con Gen5 Recomp

Referencia fijada el 24/11/2026 a `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`. Consultados README y documentación de CLI y uso. Su licencia MIT/Apache-2.0 cubre el código del upstream. [Interfaz del launcher](https://github.com/danicenador/gen5-recomp/blob/a0ede91dc62dd8c6d94fab81938e0214306e3d6f/docs/launcher.md)

| Operación | CLI documentada | Adaptación prevista |
|---|---|---|
| Versión | `gen5 version --json` | `version` es opaco, incluye revisión de la herramienta |
| Inspección | `gen5 inspect <rom> --json` | `game`, `game_code`, `revision`, `rom_crc32`, `support`. Omitir `path` del evento. La región exacta requiere una tabla de revisiones validada, pues no existe un campo `region`. |
| Instalar | `gen5 install <rom> --data-dir=<directorio> [--cc=<ruta>] --json` | `step` import/analyze/codegen/build y progreso build `done/total` si total positivo. Termina `finished`, `failed` o `cancelled` con exit 0/1/2 respectivamente. |
| Estado | `gen5 status <install> --json` | `missing`, `not-built`, `outdated`, `ready`. Contrastar `built_with`, `current`, `has_rom` e identidad con el caché esperado. |
| Actualizar | `gen5 update <install> [--cc=<ruta>] --json` | Mismos eventos con posible omisión de importación. Preservar el estado del perfil fuera del caché. |
| Cancelar | Escribir `cancel\n` a stdin de la operación | Esperar confirmación del proceso. Reintento compatible puede reutilizar objetos compilados. |
| Jugar | `gen5 run <install> [--continue] [--single-screen \| --split-screens] [--fps=…]` | Supervisar el proceso desde apertura a cierre. No hay salida JSON de gameplay ni evento de guardado en este contrato. |

`supported` significa revisiones inglesas piloto B2/W2 en upstream. `experimental` no equivale a soporte del launcher. `unsupported`, imagen inválida y edición distinta tienen diagnósticos separados al integrar. La referencia upstream describe las revisiones y el soporte, y la prueba del adaptador real queda para F1/F5.

`GEN5_STATE_DIR` separa `save.bin` y `firmware.bin` por perfil. `GEN5_SETTINGS_FILE` aísla `pc-settings.json`. El runtime documenta disposición única, apilada y ventanas separadas, fullscreen, remapeo, pantalla táctil y ajustes in-game con F1. La disposición horizontal y principal grande aparecen en UI como futuras hasta validar soporte. No inventar banderas para apilada, escala o controles. Claude verifica el esquema de settings y redacta las escrituras atómicas, migración y conmutación global/override. [Ajustes y controles](https://github.com/danicenador/gen5-recomp/blob/a0ede91dc62dd8c6d94fab81938e0214306e3d6f/docs/playing.md)

## Contratos propuestos para motores posteriores

| Dominio v1 | Datos y guardas |
|---|---|
| Partida | ID opaco, edición exacta, modalidad, nombre/icono/color, estado, rival (si aplica), referencias de mods y progreso. Normal/random activas por edición. Dual activas por edición y rival. Duplicar crea un nuevo ID inactivo sin vínculo de rival. IDs sin semántica de ruta. |
| Randomlocke | JSON `wii-launcher.pokemon.random` schema 1. Opciones del modelo, generaciones, expansión independiente, listas por ID, seed opcional y metadatos algoritmo/catálogo/revisión. Presets del launcher provisionales. La seed solo es reproducible con identidad de contenido completa. El motor valida pools y aplica los invariantes OHKO en ambos bandos y protección de objetos clave. |
| Dualocke | Sesión con miembros, invitación, manifests, rules/revision y aceptaciones versionadas. La revisión activa solo se sustituye tras doble aceptación, compatibilidad y comprobación de que no requiere regenerar. Semillas independientes no se sobrescriben ni se comparten por conveniencia. Identidades ROM distintas admitidas en una misma familia validada. |
| Progreso | Snapshot de medallas, combate oficial pendiente, conexión local, conexión del rival y caducidad. La UI informa de la restricción de la siguiente medalla de forma conservadora. Explorar puede seguir permitido según reglas. El backend futuro verifica vigencia y aplica restricciones, idempotencia y autorizaciones. |
| Perfil | Snapshot de equipo de seis slots, stats, capturas/bajas, timestamps, fecha por medalla, victorias y ubicación textual. En el flujo real el servidor autoriza por cuenta y filtra intersección recíproca antes de responder. Perfil, capturas, cementerio y payload de detalle PvP pasan por el mismo criterio. Sin eventos privados persistidos en logs o cachés compartidas. |
| PvP | Calendario oficial/amistoso, tamaño 1–6 (dobles ≥ 2), equipo actual y reglas de exclusión/preview. El juego inicia el combate. Resultado con ID estable, tipo, estado y datos filtrados. Solo resultado resuelto es computable una vez. Reconexión y aborto técnico sin derrota inventada, recuperación idempotente de consumibles y sin bajas permanentes. La regla de igualar caps divergentes queda pendiente. |
| Guardados | Revisiones opacas local/remota con padre, versión y metadatos. CAS en nube y copia verificada de ambas versiones antes de resolver conflicto. Restore Dualocke exige aprobación. Generar snapshot al confirmar guardado estable o al cerrar si pendiente, jamás mientras se escribe. Import/export con copia y validación antes de escribir. Los exports excluyen ROM, caché, secretos y datos del rival. |
| Discord | Consentimiento por cuenta, apagado inicial, alcance solo ubicación/actividad. Omitir datos caducados. Nunca exportar avatar del rival, equipo, seeds ni datos privados. |

## Prueba y relevo

`pokemon/dev/mock.*` avanza en pasos deterministas y no lee rutas, archivos ni datos de la cuenta. El target `wl_pokemon_tests` comprueba ambos IDs, op IDs, cancelación, fallo y reintento, validación e importación del Randomlocke, medallas, compatibilidad, privacidad, slots e idempotencia. El binario normal deja fuera el código de demostración. La opción `WL_POKEMON_DEV` es exclusiva de verificación local.

Integrar el proveedor real por separado tras aprobación de la interfaz. F1/F5 deben verificar la CLI con dumps legítimos por edición, diagnosticar errores de revisión real, validar escritura safe de settings y establecer el snapshot status con recibo de build. Ajustes, partidas, juego y motores no se deducen del fixture.

## Cambios del port (Claude, v1.1)

Compatibles con el mock y la UI de Sol; detalle en [DECISIONS](DECISIONS.md) D07–D09.

- `EventKind::Snapshot` + `PortEvent::state`: estado inicial del proveedor real (operación 0).
- `Inspected` con soporte `Experimental` → `NotInstalled` con aviso (ROM españolas).
- `RomIdentity::sha256`: hash local; `install` exige la misma ROM que se inspeccionó.
- `PortRequest::settings`: ajustes DS efectivos en Play, aplicados a `pc-settings.json`.
- Proveedor real: `pokemon/include/wl/pokemon/gen5.h` (`make_gen5_adapter`). Capacidades: inspect, install, update, cancel, play y settings. `saves`, `cloud`, Randomlocke, expansión y Dualocke siguen apagadas.

### Relevo Randomlocke

`PortRequest::requires_random` declara que el perfil depende de G5RP, incluso si el ID se creó al duplicar una partida. `PlayRejected` finaliza el intento y conserva `Ready` de la instalación. Antes de escribir ajustes o crear la carpeta de guardado se exige un runtime con soporte, el payload y el manifiesto de la partida, su edición/código y su SHA-256. El fork fijado `0.1.0+7b6e94e268` se reconoce explícitamente. Otros runtimes pueden anunciar `romPatch: 1` en el JSON de versión.
