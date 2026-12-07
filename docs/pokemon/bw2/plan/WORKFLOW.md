# Workflow — Port nativo B2/W2 (v3: Claude, tras la fase UI de Sol)

Objetivo de esta tarea: ambas aventuras base nativas, estables e integradas. El resto de Update 1 (expansión, randomizador, Dualocke) se abordará por separado. No iniciar Update 2 ni otros juegos. Windows x64 primero; español a validar. Los criterios de calidad son objetivos, no resultados actuales. Prerrequisito: ejecutar WORKFLOW_SOL_INTERFAZ.md y aprobar su puerta de entrega UI. Si la UI no está terminada, documentar el bloqueo y continuar únicamente con trabajo independiente del runtime. Claude no rediseña la interfaz; consume el contrato entregado. No se exige a ninguna IA jugar una aventura completa.

## F0 — Preparación y presupuesto
- Leer AGENTS.md/CLAUDE.md existentes, documentos del launcher y este paquete. Identificar arquitectura real, acceso a repos, commits y cambios sin guardar. No resetear ni limpiar trabajo ajeno.
- Revisar skills instaladas y buscar solo las necesarias: Rust/C, C ABI, ARM/Thumb, rendering wgpu, Windows, profiling, debugging, testing, Git. Auditar contenido y origen antes de instalar. Evitar dependencia innecesaria de skills específicas de un agente.
- Crear rama/worktree exclusiva y directorio de trabajo local sin ROMs versionadas. Definir propietarios de archivos; un único agente escritor por tarea. Inicializar STATUS, HANDOFF, TESTS, ADR y backlog.
- Comprobar toolchain, GPU, disco, rutas, licencias, y copias aportadas por usuario. No adquirir ROMs ni SDK privados ni redistribuir derivados. Revisar upstream y registrar SHA. No alterar sistema sin consentimiento.
Salida: inventario, riesgos, instrucciones reproducibles y tarea siguiente.

- Leer CONTRATO_UI_PORT.md generado por Sol, su handoff y pruebas del mock. Revisar el SHA y esquema de CLI; negociar diferencias de contrato mediante ADR y cambios mínimos. Identificar el adapter real y el mock, prohibido publicar este último como funcionalidad real.

## F1 — Baseline upstream verificable
- Compilar Gen5 Recomp sin modificaciones con toolchain documentada y lockfile. Registrar versión exacta, logs, duración, requisitos y binario de herramientas.
- Instalar y ejecutar Blanco 2 y Negro 2 por separado. Identificar soporte real de idioma/revisión, sin convertir experimental en estable. Si otro port ofrece mejor cobertura, reproducirlo por separado antes de cambiar decisión.
- Ejecutar pruebas existentes y replays iniciales. Registrar resultados y defectos upstream versus locales.
Salida: comando reproducible por edición, baseline de compilación/arranque y mapa de pruebas. Si falta un dump legítimo, continuar trabajo independiente y dejar esa validación bloqueada.

## F2 — Harness QA y observabilidad
- Crear ejecutor de escenarios con estado aislado, timeout, logs estructurados, captura local, código de salida y assertions semánticas. Instrumentar excepciones, overlays, fallback, memoria, GPU, audio, scheduler y saves sin registrar datos privados.
- Registrar frame/tick, edición, región, commit, identificador de escenario y último evento; medir p50/p95/p99, RAM, CPU y estabilidad.
- Construir pruebas rápidas de arranque, nueva partida, selección inicial, primera batalla, guardar/recargar. Reutilizar replays existentes; añadir variante Negro 2. Cada fixture generado se queda local.
Salida: comando smoke y reportes distinguibles de PASS/FAIL/BLOCKED/NOT RUN. Reproducir fallos antes de editar.

## F3 — Fidelidad y correcciones del runtime
- Priorizar crashes, hangs, errores de lógica y guardados antes que apariencia. Separar bugs de generador, runtime y renderer. Usar logs de módulos, pruebas sintéticas y comparación con original legítimo.
- Completar efectos 2D/3D que afecten aventura, audio, inputs y temporización; probar CPU/GPU y diferentes layouts. No ocultar errores mediante stubs que simulen éxito. No cambiar RNG o velocidad lógica para mejorar FPS.
- Cada ticket: repro mínimo, causa, prueba, parche, comparación ambas ediciones, commit, actualización de handoff. No mezclar una refactorización masiva con una reparación.
Salida: sin bloqueos conocidos en escenarios cubiertos, lista de limitaciones restante.

## F4 — QA dirigida y cobertura de versiones (presupuesto limitado)
- Blanco 2 es referencia provisional del motor compartido por su mayor cobertura upstream; confirmar mediante baseline. Negro 2 necesita smoke propio de instalación, arranque, batalla, guardado/carga y escenarios exclusivos; reutilizar pruebas comunes cuando haya evidencia de que ejercitan la misma ruta.
- Usar replays cortos, pruebas headless y fixtures locales legítimos aportados por el usuario en puntos avanzados: Ciudad Porcelana, mitad de historia, Liga, créditos y postgame. Probar solo eventos concretos y sus invariantes. No editar flags para ocultar fallos ni inventar resultados; un checkpoint no demuestra que se pueda llegar a él desde el inicio.
- Priorizar riesgos que bloquean progresión o corrompen datos, cambios de mapas, combate, inventario y guardados; probar sistemas por familias. Si falta un save, dejar escenario BLOCKED o NOT RUN y pedir al usuario el fixture concreto en el informe. No gastar horas de IA generándolo mediante gameplay.
- Probar español con dumps legítimos compatibles: identificación, fuentes, diálogos y escenarios representativos; no prometer soporte de revisiones no probadas.
- Los recorridos completos de ambas historias y el postgame quedan para el usuario y amigos. No son requisito de entrega de la preview técnica, sí evidencia para proclamar cobertura completa de historia. Capturar bugs mediante informe local y save voluntario, crear repro mínimo, corregir, repetir pruebas afectadas.
Salida: matriz con smoke por edición, escenarios representativos, lista de riesgos y checklist humana. No detener toda la implementación por un recorrido humano pendiente.

## F5 — Adaptador del launcher
- Analizar contratos actuales de juegos Wii, catálogo, instalación y updater. Reutilizar categoría Pokémon y selector de edición entregados por Sol; no cambiar su diseño sin justificación. Implementar el adapter real y conectar los componentes existentes. Mantener ejecutables independientes. No modificar netcode Wii.
- Consumir CLI JSONL del port con proceso asíncrono conforme a CONTRATO_UI_PORT.md, verificando el esquema real del SHA fijado. Detectar edición/revisión; mostrar dependencias, progreso real y estados. Soportar cancelar/reintentar, logs y mensajes de error, directorios Unicode, actualización incremental y recuperación ante fallo. El launcher no recompila juegos en su propio build ni en cada arranque.
- Aislar guardados por cuenta/juego/perfil; integrar servicio existente solo si existe y está probado. No crear cuentas duplicadas; aplicar sincronización antes/después de proceso cerrado, copias, conflictos y control de estado. Supabase solo guarda guardados autorizados y metadatos, nunca ROMs ni binarios derivados. Guardado local funciona sin red.
Salida: instalar y jugar ambos desde UI; restaurar/cancelar sin corrupción; Wiis siguen funcionando.

## F6 — Rendimiento y robustez
- Medir build frío/caliente, startup, frame pacing, uso CPU/GPU/RAM, audio; repetir escenarios y condiciones. Dev incremental y Release optimizado solo tras A/B; medir impacto de fallbacks. No prometer FPS concretos sin hardware.
- Validar resolución y dos pantallas, ratón/touch, mando, desconexión del mando, alt-tab, ventana y fullscreen. Pruebas de cierre abrupto, disco insuficiente, permisos, proceso simultáneo, saves dañados. Migración con staging y rollback.
Salida: benchmarks comparables y sin regresiones mayores. No sacrificar exactitud por velocidad. Ejecutar lotes automáticos acotados; dejar sesiones largas desatendidas al usuario/harness, no a la IA jugando. Registrar límites de tiempo, evitar builds limpios repetidos y usar incremental cuando sea válido.

## F7 — Release candidate y futuro
- Auditoría de contenido publicado, licencias, .gitignore, artefactos y secretos; CI con pruebas sintéticas sin ROM. No subir derivados ni logs privados. No push/merge/release sin autorización explícita.
- Congelar baseline, ejecutar la parte técnica obligatoria de MATRIZ_QA, revisar cambios, documentar cobertura pendiente y preparar una preview privada para pruebas humanas. Cumplir sus puertas separadas de entrega técnica y estabilidad. El usuario autoriza cualquier publicación.
- Diseñar contratos mínimos, no implementaciones, para futuras expansiones, randomizador y Dualocke: registro de capacidades/identidad de ROM, configuración por run, API de datos y eventos, formato de guardado y pruebas de compatibilidad. No anticipar una expansión que altere el port base.
Salida: preview técnica verificable, manifest de versiones, checklist de beta humana y handoff. Solo elevar a candidato estable después de las evidencias de la matriz, incluidas pruebas humanas de progresión. En otro caso indicar PREVIEW/EXPERIMENTAL y no prometer estabilidad.

## Compatibilidad con especificación V3
Leer ESPECIFICACION_UI_POKEMON.md y MATRIZ_QA_UI.md para preservar contratos y decisiones de la interfaz completa de Update 1. Las pantallas de Randomlocke y Dualocke son obligatorias para Sol; su lógica sigue fuera de la tarea de port base. Claude no debe rehacerlas. Si faltan capacidades reales, mantener los estados pendientes y documentar la futura conexión sin modificar el roadmap.
