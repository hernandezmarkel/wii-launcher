# Workflow — randomizador integrado B2W2

Alcance: ports nativos Blanco 2 y Negro 2 existentes, UI Sol existente. No asumir que se ha verificado todo el port por el mero hecho de que el usuario confirme su porteo. Tarea actual autorizada: randomizador, no expansión ni PvP. Mantener compatibilidad futura con nueve juegos DS. Español. Preservar el trabajo de otros agentes. No publicar sin autorización.

## R0 — Recuperación y baseline
- Leer instrucciones del repo, entrega de Sol, contrato UI, handoff de ports y ESPECIFICACION_RANDOMIZADOR.md. Revisar `git status`, HEAD, rama y cambios locales; no resetear ni limpiar. Identificar toolchain, comandos reales, datos locales, política de permisos/licencias y rutas de pruebas. Revisar skills existentes y buscar solo las necesarias para formato DS/NARC, Rust/C o stack real, testing y RNG reproducible; verificar procedencia antes de instalar.
- Localizar ambas instalaciones, confirmar edición/revisión/región y hacer smoke de juego normal, guardar/cargar con guardado de prueba. No jugar historias completas. Si hay fallos del port, documentar y corregir únicamente bloqueantes del randomizador.
- Inventariar cada control existente de UI y mapearlo a contrato; detectar mocks, capacidades y estado de guardados. No rediseñar.
- Entrega: ticket, baseline medido, comandos, inventario de capacidades y checkpoint.

## R1 — Investigación y prueba de viabilidad barata
- Leer REFERENCIAS_TECNICAS.md. Revisar el fork real del port y su flujo de importación, archivos extraídos, carga de recursos, overlays y código generado. Identificar cuáles se consumen como datos en ejecución y cuáles quedan compilados. No asumir que cambiar un NARC basta.
- Revisar ZX y sus formatos/opciones/licencia. Preferir una solución de datos por partida con adaptador específico B2W2 y núcleo determinista independiente; usar ZX como referencia de formatos/algoritmos y, si procede, herramienta separada. No copiar código GPL al núcleo sin resolver obligaciones. No automatizar una GUI externa ni depender de clicks.
- PoC pequeña: una modificación de encuentro, una habilidad/movimiento o inicial verificable. Comparar datos leídos por motor antes/después, ejecutar juego, confirmar origen efectivo. Verificar que instalación y partida normal mantienen sus hashes. Probar ambas ediciones y revisiones disponibles.
- Si algún cambio necesita parche de código, diseñar soporte genérico instalado una vez y parametrizado por partida, no recompilación por semilla. Si no hay vía segura, medir y documentar bloqueo, no falsear soporte. Generar decisión técnica comparando rutas, esfuerzo, compatibilidad y licencia.
- Gate: al menos una modificación consumida por port real, sin recompilación íntegra por seed, o bloqueo explícito documentado.

## R2 — Núcleo y contrato de datos
- Catálogo obtenido de instalación autorizada: IDs reales, formas, categorías, BST, tipos, familias, flags de progreso y capacidades. No fijar 649 ni listas máximas como límite de arquitectura. En base Gen V solo ofrecer contenido válido. Validar referencias, tamaños, rangos, identificadores de revisión.
- Modelo versionado de configuración con categorías independientes, semilla explícita, algoritmo estable, manifest de instalación/contenido y versión. Normalización determinista, orden estable, PRNG especificado y substreams por categoría; evitar dependencia de iteraciones hash, reloj, concurrencia o locale. Semillas textuales/numéricas con encoding estable y límites. Misma entrada completa = mismas salidas semánticas. No prometer resultados idénticos entre ediciones o versiones distintas.
- Validar pools vacíos, restricciones contradictorias, límites, capacidades y estados de UI. Nunca relajar bans silenciosamente; devolver motivo y sugerencia. Diseñar pruebas sintéticas sin recursos propietarios.
- Preparar manifest local: runId, gameId, región/revisión, versión port y randomizador, hash base, hash catálogo, configuración normalizada/hash, seed, mod stack compatible, hashes de payload. No incluir datos sensibles ni archivos protegidos en exportación.
- Gate: tests unitarios deterministas, schema y contrato UI documentados.

## R3 — Randomización por familias de datos
- R3a: encuentros, iniciales y estáticos/regalos según alcance. Cubrir estaciones, métodos, formas válidas, scripts especiales, rival NPC y encuentros obligatorios. No modificar historia/mapas.
- R3b: habilidades aleatorias y ocultas, Superguarda opcionalmente excluida, exclusiones y política de evolución. Validar slots, habilidades inválidas y datos que el motor realmente usa.
- R3c: learnsets, movimientos, MT y compatibilidad, tutores/otros orígenes soportados; OHKO excluidos de pools y de sets de combate de jugadores y NPC en runs randomizadas. Preservar acciones de campo necesarias. Garantizar movimientos ofensivos según opción y validar interacciones. No alterar definición de potencia/precisión/tipo del movimiento salvo autorización: filtros de selección.
- R3d: entrenadores y objetos: niveles/composición según configuración, jefes, combates especiales, regalos y tiendas; preservar objetos clave, scripts y progresión. No alterar BST/tipos/evoluciones originales.
- Cada categoría tiene prueba de datos, prueba de uso por runtime y regresión vanilla. Activación independiente; no declarar funcional un control solo porque se serialice.

## R4 — Integración nativa y aislamiento
- Crear payload local por run y manifest atómico; preferir overlays/recursos de solo lectura con copy-on-write y loader verificado. No tocar ROM original, cache compartida ni guardados existentes; staging, validación, commit atómico, rollback, cancelación, control de concurrencia. Paths validados, sin traversal/symlinks fuera de scope. No ejecutar código desde presets.
- Vincular el runId a save propio y manifiesto fijado. Guardar/continuar conserva exactamente su semilla y contenido. No regenerar una run iniciada silenciosamente; nueva semilla = nueva partida/duplicado conforme a límites. Actualizaciones no cambian reglas en curso. No modificar archivos con juego abierto.
- Mapeo UI real: generar seed, configuración básica/avanzada, presets, exclusiones, validación, progreso y cancelación si disponible, errores, crear/jugar/continuar. Estados pendientes explícitos. Logs no spoilean equipos futuros por defecto. No abrir UPR como aplicación visible.
- Sync existente: reutilizar cuentas, sync saves y metadata/referencias permitidas, no subir ROM/cache/derivados. Regenerar localmente con misma versión y catálogo y verificar hashes; bloquear si faltan. Offline local; evitar conflictos de save, preservar backups. No desarrollar nuevo backend Dualocke.

## R5 — Reglas y pruebas de integración
- Level cap informativo con tabla verificada y contrato; bloqueo EXP/estricto solo si hooks fiables y pruebas específicas; si no, pendiente visible. Manual/asistido/estricto Nuzlocke no deben aparentar enforcement inexistente. Tracker avanzado, árbitro completo y huevos fuera de alcance. No automatizar rescate. Proteger progresión sin inventar reglas de gameplay.
- Ejecutar MATRIZ_QA_RANDOMIZADOR.md, primero tests rápidos y luego smoke focalizado en ambas ediciones; builds incrementales, headless y replays si existen. Probar varios seeds con fixtures sintéticos y pocas ejecuciones reales representativas. Comparar mismo seed y diferente seed, mods, restauración, inicio/continuación. Prueba real en Windows de la UI ya existente; no retocar estética salvo bug necesario.
- No recorrer la aventura completa: testers humanos validarán progresión extensa. Los resultados pendientes se declaran pendientes. Si problema conocido de port no está ligado a randomizador, registrar aparte.

## R6 — Entrega y parada
- Reportar tabla control UI -> backend -> edición/revisión -> prueba -> estado PASS/FAIL/BLOCKED/NOT RUN. Incluir pasos de uso, versiones, timings medidos, riesgos y problemas no resueltos. Actualizar estado y contrato, commits locales pequeños.
- Criterios: ambas ediciones generan y ejecutan partidas reales con opciones probadas; vanilla intacto; reproducibilidad y aislamiento; ningún OHKO en alcance probado; Superguarda ban opcional efectivo; presets validados; no recompilar todo por seed; no funcionalidades ficticias. Si alguna capacidad no se cumple, etiquetar entrega parcial, no declarar completa.
- Parar al acabar. No comenzar expansión, Dualocke, PKHeX, tracker, huevos, laboratorio, SoulLink ni otros ports. No push, merge o release sin permiso.
