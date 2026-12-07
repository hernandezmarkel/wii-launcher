# Matriz QA — randomizador B2W2

Estados: PASS/FAIL/BLOCKED/NOT RUN. Cada resultado lleva commit, edición/revisión, seed/config hash, comando, esperado/observado, log local. S = sintético/unitario; D = datos locales; R = ejecución real focalizada; U = UI. No afirmar que se han ejecutado estas pruebas antes de hacerlo. En R usar Blanco 2 referencia y Negro 2 smoke/diferencias; ambos con ROMs legítimas del usuario. No jugar aventuras completas.

| ID | Tipo | Prueba / aceptación |
|---|---|---|
| T01 | R | Vanilla antes/después en ambas ediciones: inicio, guardado y recarga; hashes intactos. |
| T02 | S/D | Misma entrada completa y seed en dos ejecuciones independientes: mismos datos/hash semántico. |
| T03 | S/D | Seeds distintas producen cambios representativos; no exigir diferencia en pool de un elemento. |
| T04 | S | Orden de catálogos, locale, proceso y concurrencia no cambian resultado canónico. |
| T05 | D/R | Iniciales reales en ambas ediciones; elección, combate inicial, rival NPC coherente. |
| T06 | D/R | Salvajes: pools, BST, métodos/estaciones; encuentro real y captura. |
| T07 | D/R | Habilidades asignadas y efecto observable, slots válidos. |
| T08 | S/D | Superguarda excluida cuando ban activo, elegible cuando permitido; exclusiones y ocultas. |
| T09 | D/R | Evolución conserva política elegida, sin cambiar método/especie original. |
| T10 | D/R | Learnsets, movimiento al subir nivel, uso efectivo en combate. |
| T11 | D/R | MT y compatibilidad aleatoria, aprendizaje real, HM/progreso preservados. |
| T12 | D | Escaneo exhaustivo de pools/sets soportados: ningún OHKO; detectar vías de sets originales. |
| T13 | R | Validar combates jugador y NPC, ausencia de OHKO en escenarios construidos y comportamiento de filtros indirectos documentado. |
| T14 | D/R | Entrenadores normales y jefe, composición legal y niveles previstos. |
| T15 | D/R | Objetos suelo/equipados/tienda/regalos/MT; clave e inventario válido. |
| T16 | S/D | Stats base/tipos/evoluciones inalterados; cambio de una opción no activa categorías ajenas. |
| T17 | S | Pools vacíos, exclusiones contradictorias, BST límite, ID inválido: errores sin fallback oculto. |
| T18 | S/U | Gen VI–IX no disponibles en base; fixture sintético >649 demuestra arquitectura, no contenido real. |
| T19 | U | Básico/avanzado y presets, persistencia, validación, resumen, copiar seed. |
| T20 | S/U | Import de preset corrupto/desconocido, migración segura, sin ejecución de código ni rutas arbitrarias. |
| T21 | R/U | Crear partida real desde UI, ejecutar y continuar sin abrir GUI externa. |
| T22 | R | Dos runs distintas y normal: saves y payload aislados; verificar tras reinicio. |
| T23 | S/R | Cancelación, crash, falta de disco/permiso: rollback, sin run parcial ni pérdida de datos. |
| T24 | R | Intento de generar/editar durante juego abierto: bloqueo o aislamiento seguro; no writes al save activo. |
| T25 | D/R | Generar varias seeds: timings medidos y sin recompilación integral; logs/cache evidencian ruta. |
| T26 | U/R | Actualizar launcher/runtime no cambia seed ni datos existentes; incompatibilidad visible. |
| T27 | S/U | Metadata sync/export sin ROM, cache, recursos ni secretos; regeneración local solo con versiones compatibles. |
| T28 | S/U | Conflicto de save y restauración: preserve copias, confirmar; no sobrescritura. |
| T29 | R/U | Level cap informativo verificado; bloqueo/estricto únicamente si implementados, tests de EXP/rare candy según contrato. |
| T30 | U | Reglas Nuzlocke pendientes no aparentan enforcement; manual utilizable. |
| T31 | U | Funcionalidades futuras deshabilitadas, sin mocks en producción. |
| T32 | R/U | Smoke regresión launcher Wii, login y mods sin cambios destructivos. |
| T33 | D/R | Mods compatibles: orden/hashes, conflictos rechazados antes de lanzar; no mezclar recursos silenciosamente. |
| T34 | R | ROM española de cada edición si disponible; otras revisiones no probadas se etiquetan. |
| T35 | R/U | Logs accionables sin spoilers por defecto ni datos privados; copiar diagnóstico. |

Pruebas humanas posteriores: jugar varias rutas, gimnasios y zonas avanzadas con seeds representativas, reportar runId, edición, versiones, config y reproducción local. No son condición para declarar que una función aislada pasó, sí para afirmar estabilidad de aventura completa. No etiquetar como validación total una beta técnica.
