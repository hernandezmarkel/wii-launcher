# Paquete v3 — Pokémon B2/W2: UI primero, port después
Sustituye los documentos de planificación v1; conserva el código, commits y resultados existentes. No mezclar matrices o prompts de las dos versiones. La investigación previa se conserva como referencia fechada, no se ha vuelto a comprobar ni ejecutar el port.

## Orden de uso
1. Extrae `pokemon_bw2_port/` dentro del workspace del launcher (p. ej. `docs/pokemon/bw2/plan/`). Si ya existe v1 o v2, archívala fuera de las instrucciones activas; conserva notas de trabajo reales. No sobrescribas AGENTS.md/CLAUDE.md ni estado de desarrollo.
2. Cuando estén terminados mods/login (o esté documentado su estado), abre Codex localmente, selecciona GPT-6.2 Sol si disponible y pega `PROMPT_MAESTRO_SOL_INTERFAZ.md`. Sol sigue `WORKFLOW_SOL_INTERFAZ.md`, `ESPECIFICACION_UI_POKEMON.md` y `MATRIZ_QA_UI.md`; crea contrato, UI completa de Update 1 (Randomlocke y Dualocke obligatorias), adapter simulado y pruebas. No tiene que recompilar los juegos.
3. Revisa la UI ejecutándola localmente. Sol entrega commit local, CONTRATO_UI_PORT.md y ENTREGA_UI.md. Acepta el diseño antes de pasar a Claude; las limitaciones se anotan.
4. Detén Sol y abre Claude Code en el mismo workspace, selecciona Opus 5.5 Medium si disponible. Pega `PROMPT_MAESTRO_CLAUDE.md`. Proporciona copias legítimas locales. Claude sigue `WORKFLOW.md`: motor, adapter real, pruebas breves y preview privada. No rehace la UI ni juega historias completas.
5. Si Claude agota cuota, detén su sesión, conserva cambios y abre Codex local con GPT-6.2 Sol si disponible. Pega `PROMPT_RELEVO_CODEX.md`. El relevo se hace por Git y documentos, no automáticamente. Al recuperar cuota, aplicar el mismo protocolo en sentido inverso.
6. Prueba con tus amigos ambas aventuras y reporta errores mediante el diagnóstico local. Las IA corrigen reproducciones concretas. No publicar sin autorización ni distribuir ROMs o derivados protegidos.

## Archivos incluidos (11)
- ESPECIFICACION_UI_POKEMON.md — respuestas 1–92, recomendaciones delegadas 93–106 y QoL; fuente de verdad funcional y visual.
- MATRIZ_QA_UI.md — pruebas adicionales de toda la UI de Update 1.
- INVESTIGACION_TECNICA.md — investigación original con QA adaptada a v3.
- WORKFLOW_SOL_INTERFAZ.md y PROMPT_MAESTRO_SOL_INTERFAZ.md — fase UI inicial.
- WORKFLOW.md y PROMPT_MAESTRO_CLAUDE.md — fase de port nativo.
- MATRIZ_QA.md — pruebas técnicas y beta humana, puertas separadas.
- PROTOCOLO_RELEVO.md y PROMPT_RELEVO_CODEX.md — continuidad entre agentes.
- README.md — este archivo.

Los archivos STATUS, HANDOFF, TASKS, TESTS, DECISIONS, BUILD, CONTRATO_UI_PORT, ENTREGA_UI y BETA_TESTERS los crean los agentes en el repo real. No contienen resultados preinventados. El alcance actual es UI de toda Update 1 y port base B2/W2; la lógica de expansión, randomizador y Dualocke sigue siendo parte posterior de Update 1; Update 2 y futuros planes intactos. Ningún port ha sido compilado ni UI ejecutada durante la preparación de este paquete.
