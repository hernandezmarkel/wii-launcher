# Punto de relevo

S0. Base limpia del launcher en `codex/pokemon-ui-v3`. Los checkouts anterior y de cuentas se conservan. Los requisitos de la interfaz están en [la especificación V3](plan/ESPECIFICACION_UI_POKEMON.md).

Codex implementa la interfaz de Update 1, incluidos Randomlocke y Dualocke. Empieza por el catálogo y el contrato de capacidades. La prueba del port, la implementación de los motores y la aprobación visual del usuario se registrarán cuando tengan evidencia propia.

Consultar [tareas](TASKS.md), [decisiones](DECISIONS.md), [compilación](BUILD.md) y [QA](TESTS.md).

S1. Consulta [el contrato versión 1](CONTRATO_UI_PORT.md) y pokemon/include/wl/pokemon/model.h. Las tres suites CTest pasan en Windows. El adaptador real conserva el estado pendiente.

S3a/b. Las vistas de biblioteca, fichas y guardados viven en app/pokemon_library.cpp. Randomlocke y sus borradores versionados están en app/pokemon_random.cpp. La compilación normal es correcta. Falta validar los recorridos gráficos completos y añadir Dualocke.

S3c/d. Dualocke se implementa en app/pokemon_dual.cpp. Las vistas de equipo, historial y privacidad se implementan en app/pokemon_profile.cpp. Los fixtures permanecen aislados bajo WL_POKEMON_DEV y usan preferencias de prueba separadas. Siguiente S4, pruebas y capturas finales.
