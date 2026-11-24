# Matriz QA — Criterios de aceptación del port B2/W2

Versión 3. Separar smoke técnico por edición, escenarios del motor compartido y validación humana. Para declarar una edición estable se necesita evidencia suficiente de su cobertura; no exigir a las IAs recorridos completos. El coste se limita con replays y fixtures locales. Registrar qué filas prueban realmente ambas ediciones y cuáles son extrapolaciones pendientes. Añadir columnas de idioma, ROM hash local, revisión, herramienta, commit, SO/GPU, estado y evidencia. Resultados iniciales: NOT RUN. No distribuir fixtures derivados, imágenes ni guardados privados.

| ID | Escenario | Resultado exigido |
|---|---|---|
| A01 | Compilación limpia de herramientas | Versiones fijadas, exit 0, logs y dependencias reproducibles |
| A02 | Inspección ROM de ambas ediciones | Detecta correctamente juego, región y revisión; no confunde ediciones |
| A03 | ROM incompatible/truncada | Rechazo explícito y seguro, no altera otras instalaciones |
| A04 | Instalación desde ruta con espacios y Unicode | Progreso real, exit 0 y biblioteca ejecutable |
| A05 | Cancelación / reintento | Sin estado ready falso ni pérdida de guardado; reanuda si es compatible |
| A06 | Update y rebuild incremental | No recompila juegos Wii ni altera guardados; recuperación si falla |
| G01 | Arranque, título, nueva partida y nombres | Menús y textos correctos; intro completa |
| G02 | Ciudad Engobe, inicial, combate rival | Sin bloqueo; comandos, HP, EXP y transición correctos |
| G03 | Primer gimnasio, Ruta 20, Complejo Hormigón | Avance real, capturas y eventos normales |
| G04 | Ciudad Porcelana, alcantarillas y eventos | Scripts y escenas funcionales; niebla, iluminación y capas |
| G05 | Segundo tramo hasta Liga | Escenarios aislados con saves legítimos avanzados; cobertura completa asignada a testers humanos |
| G06 | Liga, campeón y créditos | Prueba puntual con fixture si existe; recorridos completos por jugadores en H01/H02 |
| G07 | Postgame representativo y contenido por edición | Escenarios elegidos y limitaciones explícitas; no confundir diferencias esperadas con bugs |
| B01 | Combates salvajes, entrenadores, dobles/triples/rotación si accesibles | Reglas, turnos, estados, movimientos, EXP y resultados correctos |
| B02 | Captura, huida, objetos, evolución y aprendizaje | Paridad semántica con referencia legítima en escenarios cubiertos |
| B03 | Cajas, equipo, mochila, Pokédex, tienda | Movimientos de datos persistentes, cantidades y visualización correctos |
| B04 | Escenas de clima, agua, sombra, partículas, transiciones | Efectos y capas correctos o diferencias documentadas sin afectar gameplay |
| R01 | Render software vs acelerado | Comparaciones reproducibles; ausencia de artefactos graves |
| R02 | Pantalla principal/inferior, touch, resize, fullscreen | Ambas pantallas accesibles; coordenadas correctas |
| R03 | Teclado, mando, remapeo, desconexión, alt-tab | Inputs correctos sin quedarse pulsados ni bloquearse |
| R04 | Audio y cambios de escena | Música/FX sincronizados, sin cortes persistentes ni cuelgues |
| R05 | FPS de presentación distintos | Lógica/timers intactos; frame pacing medido |
| S01 | Guardar/cerrar/cargar, múltiples repeticiones | Sin pérdida ni corrupción conocida; progreso idéntico esperado |
| S02 | Actualizar runtime, migrar directorio | Guardado intacto, respaldo recuperable |
| S03 | Cierre abrupto / disco lleno / permiso denegado | Error seguro, última copia válida recuperable |
| S04 | Dos perfiles, dos ediciones | Sin mezclar archivos, settings o progresos |
| S05 | Sin red y conflicto cloud si existe integración | Offline funcional, no sobreescribir sin resolución |
| L01 | Instalación y Play desde launcher | Ambos juegos abren con rutas/config correctas |
| L02 | Actualización cancelada o proceso fallido | Error real, no falso Ready; no bloquear UI |
| L03 | Regresión de Wii Party / Mario Party 9 / Mario Kart Wii | Arranque y controles previos conservados |
| L04 | Auditoría Git/CI/auto-updater | No ROMs, recursos, derivados, secretos, saves ni logs privados publicados |
| P01 | Builds frío/caliente y actualización parcial | Medidas antes/después y sin regresión grave |
| P02 | Sesión prolongada de exploración y combate | Sin fuga significativa o bloqueo reproducible; duración y entorno anotados |
| P03 | Dos equipos de características distintas | Resultados medidos o BLOCKED si no hay hardware |
| I01 | Español, si se dispone de ROM legítima compatible | Menús, fuentes, diálogos y progresión comprobados por edición |

| H01 | Recorrido Blanco 2 de inicio a créditos | Test humano, sin saltar eventos; registrar medallas, versión y problemas |
| H02 | Recorrido Negro 2 de inicio a créditos | Test humano, sin saltar eventos; registrar diferencias y problemas |
| H03 | Postgame representativo y sesiones largas | Test humano o harness desatendido; cobertura y tiempo documentados |
| U01 | Contrato UI / adapter real | Tests de contrato y smoke real, sin mock en producción |
| U02 | Diagnóstico y reporte de bug | Registro local redaccionado, versión, edición, escenario, reproducción y exportación voluntaria |

## Asignación de pruebas y control de coste
- T0 obligatorias para preview: A01–A06, G01/G02, B01/B02 (combate básico, captura), B03 (inventario/PC básicos accesibles), R02/R03/R04 (smoke), S01–S04, L01–L04, U01/U02; smoke mínimo de cada edición. S05 si existe cloud; si no, no activar integración inexistente y registrar alcance. Cada fila puede contener subcasos avanzados que quedan pendientes, documentar el detalle.
- T1 dirigidas: G03–G07, casos avanzados B01–B04, R01/R05, P01–P03 e I01. Ejecutar las de mayor riesgo accesibles con pruebas cortas, replays y fixtures. P01 al menos una medición reproducible antes/después para cambios de rendimiento. Si no hay fixture/hardware, BLOCKED o NOT RUN, nunca PASS. Español permanece experimental si falta evidencia.
- H01–H03: humanos o ejecución automática desatendida cuando proceda; las IA no juegan historias completas. H01/H02 son recorridos humanos. En F7 entregar instrucciones breves para aportar bugs: edición, revisión, versión del port, último evento, pasos, esperado/observado y save/log opcional local, sin secretos. No subir nada automáticamente.
- Usar resultados del motor compartido solo si se prueba la misma ruta de código y se anota la justificación; no sustituye el smoke de cada edición ni las diferencias exclusivas.

## Puerta de entrega técnica (preview)
- Cero crashes/hangs reproducibles bloqueantes, corrupción de guardado conocida y defectos graves de progreso en el alcance probado. Toda prueba fallida de estos tipos impide etiquetar estable.
- T0 superadas dentro del alcance declarado; errores críticos impiden recomendar la preview. T1 priorizadas con resultados y pendientes explícitos. No exigir recorridos completos como condición de esta entrega.
- Sesiones prolongadas y segundo equipo pueden quedar pendientes para beta humana. No declarar estabilidad universal.
- Las pruebas obligatorias de la preview deben ser PASS para sus capacidades anunciadas; cualquier capacidad excluida debe estar deshabilitada e indicada. Si faltan comprobaciones esenciales, entregar build experimental, no preview apta para usuarios. Revisar instalación limpia y actualización desde la revisión anterior.
- Pruebas rápidas automatizadas en CI sin datos propietarios; fixtures localmente. Revisión humana de UX y errores gráficos.
- Informe final con commit, toolchain, soportes y límites comprobados, lista de defectos y prioridad. No usar «0 bugs garantizados». No publicar sin autorización.

## Puerta posterior de estabilidad (beta humana)
- H01/H02 completados en ediciones y revisiones anunciadas, sin saltos que oculten bloqueos; H03 con postgame representativo, sesiones largas y métricas. Repetir puntos de riesgo para regiones adicionales anunciadas.
- Resolver defectos críticos y regresiones, reejecutar repros mínimos y registrar evidencia en la revisión candidata. No repetir toda la historia tras cada parche si la cobertura no se ve afectada.
- Toda limitación restante debe explicitarse; no afirmar soporte de regiones o contenido no comprobados. La autorización para publicar sigue siendo del usuario.
