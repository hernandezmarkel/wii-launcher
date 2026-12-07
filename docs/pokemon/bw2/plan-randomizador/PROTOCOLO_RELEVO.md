# Protocolo de relevo — Randomizador Claude ↔ Sol

## Principio
La fuente de verdad es el repositorio local, no el chat de Claude. Ambos agentes deben poder reconstruir el estado sin leer toda la conversación. No se garantiza un cambio automático de agente: el usuario abre Codex localmente, selecciona GPT-6.2 Sol si está disponible y entrega el prompt de continuación. Mantener el mismo workspace cuando Claude haya parado; usar un worktree separado solo para trabajos realmente independientes. No ejecutar dos escritores en la misma rama/directorio simultáneamente. Un rechazo por permisos o política no es un agotamiento de cuota: resolverlo antes de continuar, no usar otro modelo para eludirlo.

## Orden de trabajo y propiedad
- Sol en Codex ya ha desarrollado la UI según el usuario. Claude verifica su commit, contrato y handoff si existen y desarrolla el runtime y adapter real. Sol puede volver como relevo técnico o resolver posteriormente cambios de UI.
- Registrar etapa RANDOMIZER, agente propietario, rama, ticket y estado del adapter (MOCK/REAL/UNVERIFIED). No ejecutar dos agentes escritores a la vez; cualquier rama paralela independiente requiere acordar propiedad y revisar integración. El usuario efectúa el relevo manual.
- No trasladar una negativa por permisos o política a otro modelo. Solo relevar por cuota, disponibilidad o reparto legítimo.

## Archivos persistentes
Crear `docs/pokemon/bw2/` (adaptar al repo), con:
- `STATUS.md`: fase, objetivo actual, última revisión comprobada, progreso por edición/región, problemas bloqueantes, siguiente tarea exacta.
- `HANDOFF.md`: ficha de continuación (plantilla de abajo), actualizar desde el comienzo, antes de una operación costosa y después de cada hito o fallo relevante.
- `TASKS.md`: IDs, dependencia, dueño, criterios, estado TODO/DOING/BLOCKED/DONE. DONE exige evidencia.
- `TESTS.md`: tabla de resultados PASS/FAIL/BLOCKED/NOT RUN, commit, comandos, entorno y ruta local de evidencia.
- `DECISIONS.md`: decisiones y razones, alternativas descartadas, licencias y compatibilidad.
- `BUILD.md`: toolchain, versiones, instrucciones, rutas relativas/variables (sin secretos), comandos de setup, build rápido, build limpio, smoke, validación y rollback.

Añadir `CONTRATO_UI_PORT.md` (contrato versionado que crea Sol, ejemplos sintéticos, mapping a CLI verificado, decisiones abiertas, adapter/mock, eventos, errores, capacidades y pruebas), `ENTREGA_UI.md` (rutas, comandos, evidencia, pendientes), y `BETA_TESTERS.md` (escenarios humanos y reporte local, creado por Claude). Mantener el contrato actualizado con cada cambio incompatible.

Los ficheros de instrucciones raíz `CLAUDE.md` y `AGENTS.md` deben apuntar a estos documentos. Si ya existen, añadir una referencia breve sin sobrescribir reglas anteriores. Mantener los documentos neutrales: nada que dependa de memoria de un agente o una sesión concreta. Los logs extensos, checkpoints de guardados, datos derivados y perfiles privados se quedan en un directorio local ignorado por Git. Los documentos públicos solo incluyen información que sea apropiado distribuir.

## Checkpoints de trabajo
1. Antes de tocar archivos: `git status --short`, rama, `git rev-parse HEAD`, identificar trabajo ajeno y escribir el ticket actual y el plan breve.
2. Después de cada cambio funcional o prueba: actualizar STATUS/TESTS/HANDOFF, señalar la revisión sobre la que se ejecutó la prueba. Commit local pequeño si el estado es coherente; nunca hacer push ni merge sin aprobación. Evitar `git add .`: seleccionar archivos revisados y comprobar el diff staged.
3. Si una prueba tarda, escribir primero comando, escenario, expectativas, ruta local del log y cómo saber si terminó. Los scripts deben devolver códigos de salida. Si se interrumpe, el siguiente agente puede inspeccionar el proceso y los archivos parciales sin confundirlos con resultados.
4. En caso de agotamiento súbito de cuota, no exigir un resumen de Claude en ese momento: el último checkpoint y el diff son suficientes para retomar. No limpiar ni resetear. El usuario puede consultar `git status` y abrir Codex en el mismo directorio tras parar el agente previo.
5. Codex verifica documentos vs HEAD y cambios no comiteados. Si hay discrepancia, documentarla y reconciliarla. Repetir únicamente el smoke relevante para comprobar continuidad, no toda la auditoría ni todas las pruebas costosas. No declarar completada una tarea sin validar el estado actual.
6. Si vuelve Claude, seguir el mismo protocolo en sentido inverso. Cambiar de modelo no cambia los criterios de aceptación.

## Plantilla de HANDOFF.md
```markdown
# Handoff — [fecha/hora]
Agente: [Claude/Codex; modelo si conocido]
Rama/worktree: ...
HEAD al checkpoint: ...
Upstream fijado: ...
Último commit funcional verificado: ...
Etapa RANDOMIZER / fase / ticket / estado: ...
Contrato UI (versión/ruta): ...
Adapter MOCK/REAL/UNVERIFIED: ...
Siguiente agente / propiedad de archivos: ...

## Objetivo actual (una frase)
...
## Hecho y evidencias
- [cambio] — [archivo/símbolo] — [test/resultado/revisión]
## En curso
- [archivo / hipótesis / decisión aún no cerrada]
- [cambios sin comitear que deben conservarse]
## Reproducción exacta
- Requisitos y configuración de entorno: ...
- Comando (sin secretos ni rutas privadas innecesarias): ...
- Fixture local y precondición: ...
- Esperado / observado: ...
- Log local: ...
## Pruebas
- PASS: ...
- FAIL: ...
- BLOCKED / NOT RUN: ...
## Siguiente acción exacta
1. ...
## Riesgos y límites
...
## Qué NO debe hacerse
...
```

## Relevo inicial UI → port
Sol entrega commit local coherente, comandos de UI, tests de estados y regresión Wii, contrato y ejemplos, rutas del mock/adapter, lista de limitaciones y primer ticket de integración. El usuario revisa visualmente y acepta la entrega o solicita cambios. Claude verifica solo smoke UI y contrato; no vuelve a diseñar. Si falta una parte del contrato, continuar runtime independiente y resolver el punto mínimo pendiente.

## Política de presupuesto compartida
Reusar logs, replays y builds incrementales válidos. Antes de una operación larga registrar coste aproximado si conocido, timeout razonable y condición de parada. No jugar recorridos completos: usar fixtures legítimos y pruebas aisladas; H01/H02 quedan a cargo de testers humanos. No repetir matrices completas por corrección pequeña. No confundir cambios de interfaz con pruebas del port real.

## Preparación para un cambio de agente
El usuario debe conservar archivos ignorados útiles en el mismo PC; no enviar copias de ROM, saves, claves o ejecutables derivados a la nube ni a GitHub. Si usa otro PC, repetir importación local y reconstruir herramientas con versiones fijadas. No depender de un token de API de Anthropic/OpenAI dentro del código. Elegir el modelo de Codex en la aplicación; no asumir acceso ilimitado. Las tareas grandes se dividen por escenario para que el consumo de contexto sea controlable. Usar subagentes para diagnósticos de solo lectura si resulta rentable; no duplicar análisis sin razón.

## Alcance del relevo actual
Claude y Codex con Sol continúan exclusivamente el randomizador integrado de Blanco 2/Negro 2. La interfaz y los ports ya existen según el usuario. El handoff debe añadir versión de contrato UI/randomizador, configuración y seed de fixture, manifest/hash, categoría en curso, estado de tests y siguiente acción. Guardar los seis documentos de estado desde R0; conservar los anteriores y separar etapa/tickets para no confundir port con randomizador. No comenzar expansión, PvP u otras tareas. El usuario abre Codex localmente cuando Claude se detiene; leer workflow y estado, conservar cambios, comprobar únicamente el smoke relevante, continuar. Relevo inverso igual.
