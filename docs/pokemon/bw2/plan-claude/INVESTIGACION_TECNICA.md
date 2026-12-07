# Blanco 2 / Negro 2 — Investigación técnica para un port PC estable
Fecha de consulta original: 24/11/2026. Referencias conservadas sin nueva verificación web en v3; contrastar con upstream antes de implementar. Destino inicial: Windows x64 y launcher existente. Alcance de esta investigación: port base e integración. La UI V3 incluye expansión, Randomlocke y Dualocke; sus motores no se implementan todavía. El objetivo futuro abarca los nueve juegos principales de DS; no generalizar el soporte de B2/W2 a otras ediciones.

## 1. Fuentes y selección de base

La selección provisional es [Gen5 Recomp](https://github.com/danicenador/gen5-recomp): herramienta de recompilación estática de ARM9 a C y runtime Rust. Su README declara progreso de Blanco 2 hasta Ciudad Porcelana, partidas guardadas y audio, pero advierte de defectos visuales y menor cobertura de Negro 2. No hay evidencia de una partida completa ni de que todas las ROMs regionales funcionen. La documentación indica Windows como plataforma actual. Fuente: [README](https://github.com/danicenador/gen5-recomp/blob/master/README.md).

Alternativas y referencias:
- [Pokebw2](https://github.com/fuddlesworth/pokebw2): reconstruye las dos ediciones inglesas de referencia bit a bit, según su README; el código común permite localizar diferencias entre ediciones. Un build de ROM idéntico no demuestra que exista un port PC completo. [Organización](https://github.com/fuddlesworth/pokebw2/blob/main/docs/code-organization.md), [notas de port](https://github.com/fuddlesworth/pokebw2/blob/main/docs/porting-notes.md), [contribución](https://github.com/fuddlesworth/pokebw2/blob/main/CONTRIBUTING.md). GPL-3.0 según repositorio: evaluar obligaciones antes de incorporar código; no trasladarlo sin revisión a un componente con licencia incompatible.
- [Frigate](https://github.com/CallanCampos/Frigate): port de fuente alternativo. El repositorio principal no pudo abrirse durante la investigación; [descripción secundaria](https://githubhelp.com/Yvonne-Aizawa/Frigate) documenta arranque, audio y campo inicial. No asumir madurez ni compatibilidad Windows. Comparar si se encuentra una versión mantenida y reproducible; no mezclar dos runtimes.
- [Paper White 2](https://github.com/bjayers/paperwhite2): herramientas/modificaciones sobre la decompilación, investigar posteriormente.
- [White2Upgrade](https://github.com/ds-pokemon-hacking/White2Upgrade): futura expansión, NO instalar en esta etapa. Primero baseline original. No se ha comprobado interoperabilidad con Gen5 Recomp.
- [Pokémon Showdown](https://github.com/smogon/pokemon-showdown) y [PKHeX](https://github.com/kwsch/PKHeX): referencias de futuras pruebas semánticas y guardados, no sustitutos del motor original. Revisar versiones y licencias.

Seleccionar un commit upstream concreto, documentar SHA, licencias, dependencias y cambios locales. Esta investigación se conserva del paquete V3 y no constituye una verificación nueva del upstream. No se ha descargado ni compilado el port en este estudio, ni se dispone del repositorio del launcher o de ROMs/guardados del usuario. Verificar los contratos contra el commit elegido. Si cambia la selección, registrar ADR (decisión arquitectónica) con evidencia comparativa de dos builds, progreso, calidad y coste de integración, no por popularidad.

## 2. Arquitectura y riesgos reales del runtime

Fuentes primarias: [recompilation.md](https://github.com/danicenador/gen5-recomp/blob/master/docs/recompilation.md), [runtime.md](https://github.com/danicenador/gen5-recomp/blob/master/docs/runtime.md), [playing.md](https://github.com/danicenador/gen5-recomp/blob/master/docs/playing.md).

La documentación describe 344 overlays ARM9 en las secuelas; son módulos que pueden ocupar las mismas direcciones invitadas en momentos distintos. El objetivo actual es modo DS, no ejecución completa de funciones exclusivas de DSi. La recompilación tiene rutas interpretadas de respaldo para código no traducido. Por tanto es un port híbrido con lógica principal recompilada, no una promesa de 100% código estático. Medir frecuencia y coste del fallback y comprobar corrección; nunca eliminarlo solo para mejorar una etiqueta comercial.

Diagnóstico propuesto (no afirmar que cada defecto exista):

| Área | Qué comprobar | Cómo demostrar mejora |
|---|---|---|
| Recompilador | ARM/Thumb, saltos indirectos, identificación de módulos y llamadas | Casos sintéticos, pruebas de regresión, trazas mínimas y comparaciones con referencia autorizada |
| Memoria | Alineación, endianness, enteros de ancho fijo, direcciones invitadas frente a punteros de PC | Pruebas de límites y sanitizadores compatibles, logs de acceso inválido |
| Temporización | DMA, IRQ, VBlank, callbacks y scheduler; no confundir refresco con tick lógico | Replays con FPS distintos, prueba de RTC y secuencias de guardado |
| Render | Composición 2D/3D, capas, niebla, sombras, clipping, display capture y precisión | Escenas de referencia en ambas pantallas; comparación CPU/GPU; tolerancias documentadas |
| Audio | Mezcla, tiempos, bucles, cambios de música, clipping | Capturas WAV, continuidad, prueba con y sin audio para aislar bloqueos |
| Input | Touch y coordenadas al redimensionar, teclado, mando, repetición, foco | Pruebas de menú, combates, C-Gear cuando proceda y alt-tab |
| Guardados | Lectura, escritura, checksums, slot activo, recuperación | Round trip, carga en otra instalación compatible, corrupción controlada y cierre abrupto |
| Funciones inalámbricas | Estado de C-Gear y servicios no disponibles | Mensaje explícito si no está soportado; nunca simular éxito. Dualocke se aborda después |

La documentación cita efectos de borde, antialiasing y polígonos de sombra pendientes y aproximaciones en aritmética gráfica. Convertirlos en tickets independientes. Evitar parches por escena, incrementos arbitrarios de temporizadores, desactivar asserts o inventar retornos de funciones para continuar. Un stub legítimo debe tener contrato, cobertura y limitación explícita. No proporcionar ni añadir mecanismos de elusión de protecciones; detener y revisar permisos si una ruta depende de ello.

## 3. Integración: contrato existente, no otro launcher

Fuente: [launcher.md](https://github.com/danicenador/gen5-recomp/blob/master/docs/launcher.md). Ejemplos de uso a verificar en el commit real:

```powershell
cargo build --locked --release
gen5 version --json
gen5 inspect "C:\ruta\copia-propia.nds" --json
gen5 install "C:\ruta\copia-propia.nds" --data-dir="C:\ruta\cache" --json
gen5 status "C:\ruta\instalacion" --json
gen5 update "C:\ruta\instalacion" --json
gen5 run "C:\ruta\instalacion"
```

El protocolo JSONL separa stdout (eventos) de stderr (diagnóstico); incluye identificación de ROM, instalación, actualización, estado y cancelación por stdin. Los estados documentados incluyen missing/not-built/outdated/ready. Confirmar esquemas y códigos de salida, tratar campos adicionales como compatibles si el contrato lo permite. Su documentación cita ~200 s de build en 14 hilos y ~1,2 GB por instalación como ejemplos del autor, no benchmarks de nuestro PC. Puede utilizar GCC/MinGW-w64 mediante ruta configurable. No bloquear el hilo de interfaz, ejecutar sin shell, manejar paths con espacios y Unicode, cancelar árbol de procesos si es imprescindible, no dejar un estado Ready parcial. No validar instalación solo por presencia de DLL.

Diseño recomendado: adaptador `PokemonGen5Adapter` (nombre ilustrativo) en el catálogo existente, con dos entradas de juego independientes. La interfaz de Sol ya existe según el usuario; Claude verifica su contrato y conecta el adapter real. Consultar los documentos y código de entrega existentes en el repositorio. Mantener separados runtime, caché derivada, ROM local, perfil de guardado y preferencias. El runtime documenta `GEN5_STATE_DIR` y `GEN5_SETTINGS_FILE` para redirigir los datos persistentes. Configurar rutas antes de iniciar el proceso; respaldar y verificar una migración existente, no trasladar archivos mientras está abierto el juego. Separar cachés por versión/revisión/hash de ROM, versión de recompilador y toolchain. No exponer rutas personales ni contenido del guardado en telemetría.

Regiones: `inspect` puede reconocer una edición sin garantizar jugabilidad. Inglés B2/W2 son el objetivo de pruebas declarado; otros idiomas/regiones son experimentales según documentación. El usuario español merece soporte español, pero solo mostrarlo como estable tras verificar ambos dumps, diálogos, fuentes, caracteres y progresión; detectar código de juego y revisión, verificar SHA-256 local además del CRC usado por upstream. No sustituir una ROM por otra automáticamente.

Configuración PC: conservar ambas pantallas y alternativa de pantalla principal con inferior accesible; no perder funcionalidad táctil. Distinguir FPS de presentación de simulación. Preferir configuración existente en lugar de reimplementar menú. Pruebas de equipo modesto y equipo potente, CPU/GPU, arranque frío/caliente, mando y teclado. Perfil Dev incremental frente a Release medido y reproducible; no activar fast-math a ciegas.

Actualizaciones: distribuir solamente código y herramientas cuya publicación esté autorizada. Los usuarios generan su instalación local desde copia propia; no publicar ROM, C generado, game.dll derivada, recursos extraídos, BIOS, firmware, saves o capturas privadas en GitHub, CI, artefactos, Supabase o auto-updater. La licencia MIT/Apache del runtime no cubre los juegos. Separar paquetes de herramientas de cachés; staging, comprobación de integridad, rollback y guardados intactos. No confundir uso personal con autorización automática. Revisar licencias y derechos de reutilización, incluida GPL; solicitar revisión si hay dudas. Respetar políticas de herramientas; no convertir el relevo en un intento de eludir una negativa.

## 4. Estrategia de pruebas y reparación

Fuente: [debugging.md](https://github.com/danicenador/gen5-recomp/blob/master/docs/debugging.md). Ya existen ejecuciones headless, inputs por frames, toques, replays PowerShell, sesiones de depuración y checkpoints locales. El port permite registrar audio y tiempos por frame. Reutilizarlos y agregar nuevos escenarios en vez de jugar toda la aventura después de cada commit. Llegar a un número de frames no equivale a superar el escenario: comprobar estado semántico, salida, render y guardado.

Ciclo por defecto: reproducir en la revisión base, comparar referencia legal y configuración, reducir a escenario, identificar capa causal, escribir prueba que falle antes y pase después, corregir fuente mantenible, compilar, repetir ambas ediciones, añadir checkpoint y commit. No editar C generado como solución definitiva. Si una corrección requiere una recreación de código protegido sin permiso claro, detener esa tarea y documentar el bloqueo.

Para comparar, el usuario puede ejecutar una referencia legítima de Nintendo DS o un emulador de pruebas autorizado, exclusivamente como oráculo de QA; no distribuirlo ni usarlo como motor del producto. Fijar condiciones de inicio, inputs, RTC y semilla cuando sea posible; de otro modo comparar invariantes de gameplay. Las comparaciones gráficas pueden automatizarse localmente sin incluir imágenes en los informes entregados al usuario. Los datos generados y saves de prueba derivados se mantienen localmente.

Puertas de calidad v3: matriz por edición, revisión e idioma; cero defectos críticos conocidos dentro del alcance probado. Entrega técnica mediante smoke y escenarios aislados, aprovechando guardados legítimos del usuario y replays. Los recorridos completos de ambas versiones y el postgame son validación humana posterior; ninguna IA tiene obligación de jugar la historia completa. Repetir arranques y guardados; sesiones largas mediante harness desatendido o jugadores. Ver MATRIZ_QA.md v3. Toda desviación conocida se enumera con severidad y evidencia. No afirmar «sin errores» como garantía absoluta: declarar exactamente qué se probó, dónde y en qué commit.

## 5. Relevo entre agentes

Documentación: [Codex workflows](https://developers.openai.com/cookbook/examples/codex/iterating-development-workflows-with-codex), [selección de modelos](https://developers.openai.com/api/docs/guides/model-selection), [Claude Code settings](https://code.claude.com/docs/en/settings). GPT-6.2 Sol está recomendado por OpenAI para tareas de Codex. La selección real depende de la disponibilidad en la cuenta. No hay transferencia automática garantizada entre conversaciones: la continuidad se implementa con Git y documentos compartidos. Ver WORKFLOW y PROTOCOLO_RELEVO.
