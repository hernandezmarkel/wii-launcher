# Estado del módulo Pokémon

- 24/11/2026. S0 iniciada en `codex/pokemon-ui-v3`, a partir de `ac4aa3ffa9a2a7266441e780626e5aa032d2ae07` de `main`.
- Leídos los siete documentos de UI y el workflow y QA del port. Copia íntegra de los once Markdown V3 en [plan](plan/README.md). Las instrucciones de Claude se reservan para el relevo.
- El launcher usa C++17, SDL3 y Dear ImGui. `app/main.cpp` controla las páginas y los eventos SDL, `Prefs` conserva preferencias simples y `wl_core` ofrece adaptadores Wii. `wl_mods` contiene el lector JSON y `wl_account` gestiona las cuentas y guardados Wii.
- El nuevo catálogo y los estados tendrán un módulo propio. La integración compartida tendrá puntos de entrada en navegación, render y arrastre, con preferencias prefijadas. No se comparte el pipeline de compilación, actualización ni slots de los juegos Wii.
- Entorno Windows x64 con Intel Iris Xe. El toolchain existente y SDL local permiten compilar el launcher y ejecutar pruebas sin ROM, servicio externo ni credenciales.
- El upstream consultado es `danicenador/gen5-recomp@a0ede91dc62dd8c6d94fab81938e0214306e3d6f`. Su documentación distingue las revisiones inglesas piloto de otras regiones y reconoce una cobertura desigual por edición. [Interfaz upstream](https://github.com/danicenador/gen5-recomp/blob/a0ede91dc62dd8c6d94fab81938e0214306e3d6f/docs/launcher.md)

Siguiente ticket S1. Fijar el contrato y construir los estados y fixtures sintéticos.

S1 completada. El modelo, el fixture y el contrato están versionados. CTest: 3/3. Siguiente S2, catálogo y navegación nativa.

S2 y S3a/b. Navegación y catálogo integrados. La compilación normal incluye fichas, instalación, ajustes DS, partidas y editor Randomlocke. Captura inicial revisada a 100 %. Fixture de UI en compilación. Siguiente S3c, asistente y gestión Dualocke.

S3c/d. Implementados el asistente y gestión Dualocke, perfil, privacidad, calendario y preparación PvP, más sonidos opcionales y copias de demostración. Primera revisión de ventanas completada. En S4 se verifica la corrección de altura y redibujado de la ficha, y se actualiza la matriz.
