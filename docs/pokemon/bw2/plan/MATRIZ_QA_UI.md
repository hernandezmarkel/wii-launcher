# Matriz QA adicional — UI Pokémon V3
Complementa UI01–UI10 de WORKFLOW_SOL_INTERFAZ.md. Todos los casos comienzan NOT RUN. Usar fixtures sintéticos deterministas, tests de componentes/contratos y smoke gráfico; no jugar ni recompilar Pokémon o Wii. Registrar comando, SHA, evidencia, PASS/FAIL/BLOCKED/NOT RUN, entorno y si mock o real. No enviar datos a Supabase ni Discord reales desde fixtures.

| ID | Escenario | Criterio de aceptación |
|---|---|---|
| U11 | Dashboard y catálogo | Parejas divididas, Platino individual, 9 juegos, favoritos, continuar, siete Próximamente; ficha detallada y datos secundarios separados |
| U12 | Nueva partida y slots | Modalidad elegida al crear; 1 normal y 1 random activa por edición, múltiples Dualockes con rivales distintos; copias inactivas/archivadas sin sobreescritura; estados honestos si no hay servicio |
| U13 | Randomlocke básico/avanzado | Categorías completas de especificación, ayuda y buscador, seed/presets, import/export validado, resumen y borradores, navegación teclado |
| U14 | Catálogo y filtros | Generaciones, categorías, especies, BST y excepciones; exclusiones Superguarda opcional y OHKO ambos bandos; detectar conjunto vacío e incompatibilidades; no habilitar contenido no soportado |
| U15 | Creación de Dualocke | Amigos/código, mismo par compatible, seed compartida/independiente, reglas propuestas y aceptación, estados expirado/rechazado/offline; cambio de reglas con doble aceptación |
| U16 | Progreso y calendario | Caso 2 vs 2 permite avanzar, 3 vs 2 bloquea cuarta medalla; combate obligatorio pendiente impide siguiente medalla, exploración permitida; estado offline/stale conservador; UI no afirma enforcement real |
| U17 | Preparación PvP | Solo instrucciones de inicio in-game, individuales/dobles, 1–6 y validaciones, equipo actual, Level Cap, preview, reglas/exclusiones; oficiales/amistosos, revanchas, recuperación de objetos, interrupción, sin muerte PvP; no iniciar combate simulado en producción |
| U18 | Perfiles y privacidad | Equipo propio completo, Entre amigos predeterminado, Competitivo/Transparente, reciprocidad por campo, historial/cementerio respetan permisos, datos ocultos no aparecen por rutas alternas, datos de prueba no salen del mock |
| U19 | Capturas, medallas, estadísticas | Última captura/historial específico, cementerio, medallas y fechas, comparativa, ubicación texto, no timeline general ni notificaciones de progreso, ruleta futura sin recompensa ficticia |
| U20 | Compatibilidad y sincronización | Manifest con diferencias y confirmación, revalidación; seeds independientes admitidas, ROMs distintas dentro de pareja no se confunden; sync en save/cierre, offline y conflictos con backup de ambas, sin escribir saves reales durante mock |
| U21 | Backups y cambio de PC | Archivo/papelera, copia desvinculada, restauración Dualocke con aprobación, importación/exportación y referencias, recuperación de configuración sin ROM/derivados; acciones no soportadas deshabilitadas |
| U22 | Temas y animaciones | Claro/oscuro/regionales, colores por edición, sprites al interactuar, entrada una vez, sonidos opcionales sin música, movimiento reducido, estadísticas barras/radar, compacto, DPI y teclado; sin demoras artificiales |
| U23 | Rich Presence y seguridad | Solo ruta/ciudad/actividad con consentimiento, apagable, no publicar datos reales en tests, sin secretos en diagnósticos, no mocks ni recursos sin autorización en producción |
| U24 | Relevo | Contratos versionados, mapeo upstream verificado o pendiente, árbol de rutas, fixtures y comandos, registro de decisiones, checks de Wii existentes, entrega clara para Claude; sin port ni motores futuros implementados |

Puerta: pruebas de UI aplicables superadas, bloqueos explícitos, evidencia representativa por flujo, aprobación visual del usuario. Pruebas de reglas en mocks validan presentación y contrato solamente; enforcement de juego, permisos backend, sincronización real y estabilidad del motor requieren pruebas posteriores. No contar el mismo test como evidencia de ambos niveles.
