# Especificación — randomizador nativo B2W2

Derivada de las decisiones de usuario recogidas en V3, bloque 3 y aclaración 31. No reemplaza la UI existente ni las demás reglas del proyecto. La etapa actual se adelanta a la expansión; no se presupone que ésta exista. Mantener un catálogo por instalación y capacidades reales. Las recomendaciones técnicas siguientes no constituyen nuevas reglas competitivas.

| ID | Requisito |
|---|---|
| C01 | Modo básico/avanzado por categorías. Básico con presets; avanzado con búsqueda y ayuda. Preservar diseño de Sol. |
| C02 | Expansión opcional en todas las modalidades cuando exista; mostrar generaciones realmente soportadas. Base Gen V: no seleccionar Gen VI–IX como funcionales. |
| C03 | Selección de generaciones, categorías y exclusiones por especie; distinguir formas y familias, leyendas/singulares/Ultraentes; reglas por categoría, BST y excepciones. Límites inclusivos/exclusivos explícitos, precedencia documentada; ningún umbral universal inventado. |
| C04 | Salvajes aleatorios o fuerza similar; restricciones adicionales. Conservar métodos/slots, niveles originales por defecto y condiciones especiales; no cambiar mapas. |
| C05 | Iniciales: métodos configurables, etapa evolutiva, BST, exclusiones. Respetar elección y eventos del rival NPC. |
| C06 | Habilidades completamente aleatorias, opción de prohibir Superguarda, exclusiones individuales, ocultas y política al evolucionar. No asignar habilidades no soportadas. Mantener naturaleza y rasgos originales salvo opciones acordadas. |
| C07 | Movimientos aprendidos y compatibilidad con MT aleatorias. Filtros por potencia, precisión, tipo, STAB, mínimos ofensivos y exclusiones; filtros, no edición de los stats del movimiento. Respetar HM y otras acciones necesarias para progresar. |
| C08 | OHKO siempre prohibidos en randomización de jugadores y entrenadores: Guillotina, Perforador, Fisura, Frío Polar y futuros equivalentes identificados por efecto, no solo nombre. Revisar learnsets, MT/compatibilidad, tutores, egg moves si se generan, sets explícitos NPC y encuentros/regalos que tengan movesets fijados. Verificar que no se cuelan por sets heredados ni vías secundarias; si el runtime permite invocarlos indirectamente (p. ej. selección de movimientos por otro movimiento), documentar y decidir filtro seguro en run, sin alterar vanilla. No modificar el juego original. |
| C09 | Entrenadores: dificultad, número de Pokémon, evoluciones y restricciones de jefes. Validar formato de combate y composición (1–6 salvo reglas reales); no sobreescribir eventos especiales. |
| C10 | Objetos por categoría independiente: suelo, equipados, tiendas, regalos y MT; proteger objetos clave, regalos requeridos, acciones de campo y scripts de progreso. Proteger tablas/tiendas especiales hasta verificarlas. |
| C11 | Conservar estadísticas base, tipos, evoluciones y demás rasgos originales. No añadir randomización de stats/tipos/evoluciones como switches nuevos. |
| C12 | Level Caps informativo, bloqueo de EXP o estricto. No inventar valores ni semántica exacta del modo estricto; si el motor no permite enforcement fiable, mostrar pendiente. |
| C13 | Reglas Nuzlocke manual, asistido, estricto; duplicados por familia incl. muertos/caja, encuentro duplicado no consume ruta, fallo válido sí. En esta etapa no construir tracker completo/árbitro; guardar opciones y exponer únicamente capacidades verificadas. |
| C14 | Generar/introducir/copiar/compartir semilla con config y versión. Reproducibilidad con misma edición/revisión, catálogo, algoritmo y config. |
| C15 | Presets propios y oficiales (clásico, equilibrado, caos como nombres propuestos; valores no fijados por usuario). Importar, exportar, guardar, favoritos, borradores y resumen; validación, sin código ejecutable. |
| C16 | Una aventura normal y una Randomlocke activa por edición; archivo y duplicación según reglas previas, varias Dualockes futuras. No reemplazar guardados sin confirmación y backup. |
| C17 | Modo aventura normal no afectado. No recompilar todo por semilla; payload local aislado, integridad, rollback. |
| C18 | Sync existente de saves y configuración cuando se soporte: al guardar/cerrar, offline y conflictos; no subir archivos protegidos, seeds no bastan sin versiones. |

## Contrato recomendado, adaptar al código real
- `capabilities(gameInstallId)` devuelve edición, región, revisión, versión port, catálogo, features y razones de no soporte.
- `validate(config, capabilities)` devuelve config canónica, errores con paths y advertencias sin corregir silenciosamente.
- `generate(runId, config, seed)` prepara staging, manifest, payload, valida y publica de forma atómica; eventos de estado, error o cancelación según capacidad.
- `launch(runId)` usa manifest y save específico, comprueba hashes. `continue` jamás genera nueva seed. `exportPreset`/`importPreset` son solo metadata y schema.
- Los nombres son propuestas, no API existente. Registrar contrato real y pruebas. Mantener separación entre RNG de generación y RNG del juego durante combate.

## Fuera de alcance
Expansión Gen IX, nuevo contenido, combates Dualocke, perfiles/privacidad nuevos, SoulLink, PKHeX, huevos, tracker, laboratorio, ruleta, nuevos ports, rediseño UI. No inventar reglas exactas pendientes. La UI existente puede mostrar controles futuros deshabilitados. Preparar interfaces de datos, no implementar sistemas futuros.
