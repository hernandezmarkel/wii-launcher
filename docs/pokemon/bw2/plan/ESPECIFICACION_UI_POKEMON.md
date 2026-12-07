# Especificación funcional y visual Pokémon — V3

Fuente de verdad para Sol y para futuros agentes. Las decisiones 1–92 proceden del cuestionario del usuario; las decisiones restantes son recomendaciones delegadas. Los matices explícitamente indicados como propuestas técnicas o pendientes no son requisitos históricos confirmados. Esta especificación define la UI y contratos, no afirma que exista el motor. Prevalece sobre borradores V1/V2.

## Alcance y prioridades
- Launcher existente Windows, preservar Wii, login, mods, actualización y sincronización. No crear una app separada. Nueve juegos: Diamante/Perla, Platino (tarjeta individual), HeartGold/SoulSilver, Blanco/Negro, Blanco 2/Negro 2. B2/W2 piloto, siete siguientes Próximamente. Mantener instalaciones y guardados aislados por edición. No habilitar cross-family PvP.
- Sol implementa obligatoriamente UI de toda Update 1: dashboard, biblioteca, ficha, instalación/ajustes, partidas, expansión (selector), Randomlocke, Dualocke, perfiles y gestión de combates. Datos sintéticos solo en dev/tests; funcionalidades sin backend se etiquetan como pendientes en producción. No recompilar, modificar ROMs, implementar randomizador, expansión o red de combate en esta fase. Claude conecta port base después, luego expansión, randomizador y Dualocke en tareas separadas. No pedir a agentes jugar aventuras enteras.
- Update 2 conserva su orden: PKHeX integrado, 4 cajas de 30 huevos randomizados, tracker inteligente, Laboratorio con EVs configurables. SoulLink cronológico, ruleta, logros, fondos de cajas y demás ideas siguen futuras sin orden definitivo; no implementar sus pantallas completas ahora. No inferir que mega, tera, Z o Dynamax estén aprobadas. Solo permitir contenido validado para cada motor en producción.

## 1. Diseño general (1–10)
1. Identidad propia inspirada en Pokémon, coherente con el launcher, no un clon de una UI comercial.
2. Biblioteca por parejas; Platino independiente.
3. Solo colores principales por edición; fondos regionales son tema global, no una estética distinta por cada edición.
4. Barra lateral del módulo + ficha de juego; navegación clara y botón volver.
5. Dashboard con partidas, rival, progreso y biblioteca; no sobrecargar.
6. Animaciones elaboradas desactivables.
7. Juegos no porteados visibles como Próximamente, sin fecha inventada.
8. Sin música ambiental.
9. Minimalismo, detalles secundarios desplegables o en páginas aparte.
10. Tema claro, oscuro y regionales (Sinnoh, Johto, Teselia); tratar modo de luminosidad y tema regional como preferencias combinables si el stack lo permite.

## 2. Biblioteca (11–20)
11. Tarjeta grande por pareja dividida en dos zonas seleccionables, con identidad y estado independiente; Platino ocupa una tarjeta individual.
12. Página completa por edición: acción principal, partidas, estadísticas, historial pertinente y novedades verificadas (no inventar changelog); mods/ajustes accesibles.
13. Elegir modalidad al crear partida (normal, Randomlocke, Dualocke), luego jugar/continuar esa partida directamente.
14. Selector de archivo y drag/drop, detección automática edición/región/revisión; ROM propia local, rechazo claro para incompatibles. No compartir ni subir ROM.
15. Confirmación inicial de compilación, recordar preferencia revocable; no iniciar operaciones destructivas silenciosas.
16. Progreso, fase y ETA si datos fiables; indeterminado cuando no hay porcentaje, sin ETA inventada. Cancelar/reintentar solo si capacidad real.
17. Todas las distribuciones de pantallas DS personalizables (vertical, horizontal, principal grande/secundaria pequeña, etc. según runtime); vista previa y controles táctiles cuando proceda.
18. Ajustes globales con overrides por juego y restablecer a global. Controles teclado/mando según capacidades.
19. Estadísticas completas en apartado secundario; distinguir datos disponibles de datos futuros.
20. Actualizaciones automáticas antes de jugar; errores/estado offline visibles, preservar saves y configuración. No actualizar silenciosamente componentes incompatibles con una Dualocke; comprobar versiones y ofrecer resolución antes de jugar.

## 3. Randomizador (21–35)
21. Básico y avanzado; categorías Pokémon, encuentros, iniciales, entrenadores, habilidades, movimientos/MT, objetos, reglas, semilla. Básico con presets y resumen; avanzado con búsqueda/explicaciones.
22. Expansión Gen IX opcional en normal, Randomlocke y Dualocke. No confundir activar expansión con randomizar. Mostrar disponibilidad por juego y generación, no prometer las 1025 especies como implementadas.
23. Seleccionar generaciones, categorías y exclusiones individuales de especies.
24. Legendarios, singulares, Ultraentes por separado; límites BST y excepciones individuales; mostrar límites inclusivos/exclusivos explícitos y precedencia. No imponer un límite numérico universal no elegido. No resolver conflictos silenciosamente.
25. Salvajes: totalmente aleatorios o potencia similar, restricciones adicionales.
26. Iniciales: varios métodos, potencia y etapa evolutiva configurables.
27. Habilidades: completamente random cuando se activa; opción de banear Superguarda, habilidades ocultas, exclusiones individuales y comportamiento al evolucionar configurables. No asumir learnset original en una run randomizada.
28. Movimientos: potencia, precisión, tipos, STAB, ofensivos, exclusiones configurables. Prohibir OHKO (Guillotina, Perforador, Fisura, Frío Polar y equivalentes) para jugadores y entrenadores en randomización; aplicar a pools de aprendizaje/compatibilidad relevantes. No eliminar movimientos del juego base sin autorización.
29. Entrenadores: dificultad, cantidad de Pokémon, evolución y restricciones de jefes configurables.
30. Objetos: suelo, equipados, tiendas, regalos y MT independientes; proteger objetos clave/progresión de cambios que bloqueen la aventura.
31. Aclaración del usuario: randomizar habilidad, movimientos y compatibilidad de movimientos/MT; conservar estadísticas, tipos, evoluciones y demás rasgos originales por defecto, no crear switches adicionales de estadísticas/tipos/evoluciones en esta fase. Exclusión OHKO de ambos bandos y Superguarda opcional. Los métodos de evolución modernos de la expansión son una cuestión distinta.
32. Level Caps: informativo, bloqueo EXP o estricto. Mostrar cap vigente, siguiente hito y explicación; no inventar valores de cada edición; obtener datos de motor/tabla validada. Comportamiento estricto exacto pendiente de implementación del motor.
33. Reglas Nuzlocke: manual, asistido, estricto; dupes por familia evolutiva (incluidos muertos/cajas) no consumen captura; fallo de primer encuentro válido consume oportunidad. Tracker avanzado y enforcement completos pertenecen a Update 2 o posterior; no simular que la regla se comprueba automáticamente si no hay soporte.
34. Semilla generar/introducir/copiar/compartir con configuración y versión; reproducibilidad por edición/revisión/algoritmo/catálogo. No recompilar todo por semilla.
35. Presets oficiales del launcher (clásico, equilibrado, caos, como propuestas de UX; valores reales a validar), guardar/importar/exportar/compartir presets propios. Validación de esquema, sin ejecutar código desde presets. Separar semilla de reglas y versión del contenido.

## 4. Dualocke (36–50)
36. Crear por lista de amigos o código/invitación. Estado invitado, pendiente, aceptado, rechazado, expirado, offline, error; sin servicio real, deshabilitar envío.
37. Solo misma pareja validada (misma edición también válida); Platino consigo mismo cuando llegue. No mezclar BW1 con B2W2 ni distintas familias; comprobar versión de reglas, contenido y protocolo. No exigir ROM idéntica entre ediciones distintas, sino identidad de edición admitida y compatibilidad semántica.
38. Semilla compartida o independiente. Dos seeds distintas pueden ser válidas si reglas/versión/manifest compatibles. No sincronizar ni reemplazar la seed del otro sin acuerdo.
39. Creador propone, rival acepta antes de activar; resumen de reglas.
40. Cambios posteriores con aceptación de ambos, revisión/versionado y registro de vigencia. No permitir cambios que corrompan una partida existente; si requiere regeneración, explicar y bloquear en esa run.
41. Diferencia máxima de una medalla. Con 3 vs 2 no se permite la cuarta; explorar, recoger objetos y actividades sin adquirir la siguiente medalla sigue permitido. No bloquear toda la historia arbitrariamente. Offline aplicar último estado confirmado conservador; si no se puede verificar una acción restringida, indicar pendiente de sincronización, nunca conceder permiso ficticio.
42. Jugar sin rival conectado según reglas, respetar 41/73. Separar rival offline y usuario sin conexión.
43. Calendario configurable: gimnasios, eventos, voluntarios; distinguir oficiales de amistosos.
44. Pokémon debilitados en PvP no mueren permanentemente.
45. Rescate manual acordado: si se queda sin Pokémon utilizables en un combate de gimnasio puede usar huevos randomizados del PC a cuenta de capturas de rutas futuras; esas capturas se sacrifican. Los jugadores deciden durante partida cuántos huevos usar, no es obligatorio registrar cantidad/deuda ni automatizarla. No imponer relación 1:1 ni condiciones adicionales no acordadas; fuera del gimnasio/sin rutas, decisión entre jugadores pendiente. Generador de huevos Update 2; ahora solo nota de regla, sin botón que cree huevos.
46. Gana quien consiga más victorias oficiales contra rival. Empates y cierre exacto de temporada sin definir; mostrar empate, no inventar desempate.
47. Varias Dualockes activas incluso misma edición y rivales distintos (ver resolución de 79).
48. Comparar diferencias de versiones/mods/reglas; sincronizar con confirmación y comprobar de nuevo antes de conectar. Nunca bajar ni subir ROM/derivados; recuperar referencias de fuentes autorizadas; si incompatible bloquear PvP. No instalar cambios sin permiso.
49. Página propia: progreso, reglas, historial de combates/capturas, estadísticas, acceso a instrucciones/preparación de combate dentro del juego, no botón que inicie combate desde launcher.
50. Abandono: archivar, continuar como individual o sustituto si reglas permiten; conservar historial y consentimiento, no reasignar rival silenciosamente.

## 5. Perfiles y privacidad (51–63)
51. Equipo rival: seis tarjetas interactivas con slots vacíos, según privacidad.
52. Equipo propio: especie, apodo, nivel, tipos, vida, stats, habilidad, naturaleza, movimientos, objeto, IVs, EVs, amistad, origen/captura; solo lectura en Update 1, editor Laboratorio Update 2.
53. Entre amigos (predeterminado): especies, apodos, niveles y tipos; no habilidades, movimientos, objetos, IV/EV.
54. Cada jugador decide privacidad; visibilidad recíproca por campo, intersección de lo que ambos comparten. Competitivo oculta equipo y capturas; Transparente permite detalles; no saltarse reglas vía historial, logs, cache ni Discord. Propuesta técnica: medallas, victorias oficiales y estado necesario para reglas son datos compartidos mínimos; datos sensibles restantes respetan intersección. Backend futuro deberá filtrar y autorizar por cuenta, no solo CSS; UI mock con casos de reciprocidad.
55. Última captura e historial de capturas cuando disponible (no cronología general). Mostrar ruta si permitido.
56. Cementerio con bajas individuales según privacidad; no revelar especies si están ocultas. Muertes PvP excluidas.
57. Medallas iconos animados y fecha de obtención cuando exista.
58. Comparación de combates, capturas, bajas, tiempo y progreso; respetar privacidad, no inventar estadísticas.
59. Solo nombre de ruta/ciudad y estado combate; no mapa. Discord Rich Presence opcional, usuario controla publicación de ubicación/actividad, no mostrar equipo ni rival ni datos privados. Sin hooks reales, mostrar pendiente.
60. Actualización por eventos importantes y al guardar; timestamp y estado de datos desactualizados/offline; no polling agresivo.
61. Sin notificaciones de capturas, evoluciones, bajas o medallas del rival. Invitaciones/errores operativos son distintos.
62. Avatar entrenador, Pokémon favorito, fondo y tarjeta de entrenador personalizable; recursos autorizados y fallback.
63. Sin cronología general de eventos; sí historial específico de capturas y combates y estadísticas solicitadas.

## 6. Combates (64–78)
64. Iniciar dentro del juego original, no desde launcher. UI de reglas, calendario, compatibilidad y estado, con indicación de dónde iniciar; nada de Showdown como sustituto.
65. Individuales y dobles, no triples/rotatorios.
66. Igualar niveles al Level Cap actual durante PvP; no cambiar niveles guardados. Si caps difieren, contrato futuro debe resolver cap compartido con reglas acordadas; no inventar fórmula ni iniciar si indefinido.
67. Usar directamente equipo actual, no seleccionar desde cajas. Para tamaño inferior al equipo, mecanismo de selección/orden dentro del juego pendiente de validar; no truncar arbitrariamente.
68. Configurable 1–6 Pokémon por lado; validar mínimos de formato doble y cantidad disponible.
69. Vista previa configurable antes de cada combate; no revelar por UI información no autorizada fuera de combate.
70. Objetos consumidos restaurados al terminar; contrato debe contemplar interrupciones y no duplicación.
71. Exclusiones de habilidades, objetos, movimientos y especies configurables.
72. Oficiales puntuables vs amistosos claramente separados.
73. Si hay combate obligatorio pendiente después de medalla, explorar sí, siguiente medalla no hasta resolverlo. Aplicar también diferencia máxima de una.
74. Oficial no se repite salvo fallo técnico; revanchas amistosas. Evitar contabilizar un mismo resultado dos veces.
75. Intentar reconectar; si imposible, estado interrumpido y resolución según reglas (no derrota automática inventada). No declarar conexión real en mock.
76. Ruleta de recompensas futura, no implementar ni otorgar recompensas ahora.
77. Historial detallado de equipos y estadísticas por combate según datos y privacidad disponibles. No historial ficticio en producción.
78. Solo rival activo de Dualocke, no matchmaking, salas públicas ni PvP contra terceros.

## 7. Partidas y nube (79–92)
79. Usuario eligió una por modalidad; resolución delegada con 47/89: una normal activa y una Randomlocke activa por edición; varias Dualockes activas por edición con diferentes rivales; archivadas y copias no cuentan hasta activarse. Si slot ocupado, ofrecer archivar o mantener copia inactiva, nunca sobreescribir. IDs estables, no usar nombre como clave.
80. Nombre personalizado, icono y color.
81. Tarjeta: nombre, modalidad, medallas, horas. Detalle aparte.
82. Supabase al guardar dentro del juego y al cerrar si cambios pendientes; no leer/escribir archivos a medio guardar; cola local y reintentos.
83. Offline permitido con restricciones Dualocke; identificar estado no sincronizado y no certificar cambios pendientes como confirmados.
84. Conflictos local/nube: fechas, progreso, versión; elección explícita y backup de ambas versiones. No confiar solo en reloj ni en último escritor; propuesta técnica de revisiones/compare-and-swap.
85. Backups rotativos automáticos + manuales permanentes hasta eliminación explícita. Cuotas reales visibles, no inventar retención ni capacidad; priorizar saves sobre assets.
86. Restaurar Dualocke por corrupción/fallo técnico y aprobación del rival; solicitud y estado pendiente, sin rollback competitivo unilateral.
87. Importar saves de otros programas/emuladores compatibles: detectar, validar, convertir si soportado, copia antes; no escribir sobre juego abierto. Importar save no implica recuperar semilla original.
88. Exportar save, seed, configuración y referencias de mods; no ROM, ejecutable derivado, mod pesado, secreto ni datos privados de rival. Validar versión del formato.
89. Duplicar cualquier partida; copia Dualocke desvinculada, sin afectar original ni inventar invitación. Copia normal/random inactiva si slot ocupado.
90. Archivar o papelera temporal, restaurar si cabe, confirmar borrado definitivo. Duración de papelera configurable/documentada, no decidida todavía.
91. Otro PC: recuperar saves, config, seeds y referencias de mods; comprobar instalaciones faltantes; ROM/derivados se generan localmente, no nube. No descargar mod automáticamente sin autorización compatible con gestor existente.
92. Dashboard: última partida y favoritas fijadas, estados de instalación/sync claros.

## 8. Recomendaciones delegadas (93–106)
93. Premium moderno con pixel art DS, identidad propia; evitar copiar pantallas completas de juegos.
94. Sprites animados al interactuar (también foco equivalente), estáticos resto; fallback sin recursos.
95. Fondos según tema, discretos detrás de texto.
96. Transiciones Poké Ball/combate, breves; no bloquear navegación, reducir movimiento.
97. Entrada animada solo primera vez por sesión, omitir si desactivadas.
98. Alternar barras/gráfico hexagonal con valores numéricos accesibles; no usar escala engañosa.
99. Cementerio estilo cajas con sprites grises y etiquetas, sin depender solo del color.
100. Medallas con animaciones diferenciadas reutilizando un componente y variantes; sin notificación del rival ni reanimar cada render.
101. Sonidos discretos opcionales estilo Pokémon, volumen configurable, apagados inicialmente; sin música.
102. Temas regionales cambian color, fondo, iconos y variantes de animación mediante tokens compartidos.
103. Favorito y Pokémon regionales decorativos limitados, sin ocupar acciones principales.
104. Tarjetas modernas con elementos Pokémon, jerarquía clara, evitar exceso de bordes, sombras y tarjetas anidadas.
105. Carga por pareja, progreso real visible, sin spoilers ni espera artificial.
106. Escala general y compacto, DPI 100/125/150, contraste, foco y teclado. Respetar movimiento reducido del sistema y preferencia explícita. Recursos gráficos/sonoros autorizados; si no disponibles, elementos propios/placeholder neutro, no obtener copias protegidas sin permiso.

## 9. Recomendaciones delegadas de QoL
- Búsqueda de juegos, partidas y ajustes de randomizador; filtros ligeros. Ayuda contextual, glosario BST/STAB/OHKO, nombres españoles.
- Presets favoritos, import/export, borradores recuperables locales, resumen de reglas y validación antes de confirmar. Nunca persistir datos de fixtures en cuenta real.
- Accesibilidad y modo compacto, estados vacíos útiles, errores accionables y copia de diagnóstico local con redacción de secretos; no telemetría/upload automático.
- Discord Rich Presence opcional, preferencia de privacidad y capacidades, integración real solo en tarea posterior si no hay servicio. Carga diferida de assets, caché y animaciones eficientes; no añadir librerías pesadas si no necesarias.

## Ambigüedades que no bloquean UI
No inventar valores de presets, caps exactos por juego, resolución de caps diferentes, desempate PvP, formato de selección parcial del equipo, reglas de rescate fuera del gimnasio, duración de papelera o cuota/retención. Representar estado pendiente/validación en contrato y registrar decisiones técnicas propuestas en DECISIONS. El usuario delegó diseño restante, no autoriza implementar políticas de juego arbitrarias. No solicitar 25 preguntas extra: solo consultar al usuario cuando una decisión irreversible bloquee una implementación real posterior.
