# Entrega de la interfaz Pokémon · Update 1

El módulo forma parte de `wii-launcher` en la rama local `codex/pokemon-ui-v3`, desde `ac4aa3f` de main. El cambio de código verificado termina en `12b99f9`. La compilación normal presenta el catálogo y los editores, y deja las acciones que requieren motor en estado pendiente. La compilación de QA, activada expresamente, incluye escenarios sintéticos.

## Rutas en el launcher

| Acceso | Vistas |
|---|---|
| Barra lateral → Pokémon → Inicio / Biblioteca | Ediciones por pareja, Platino individual, búsqueda, favoritos y última partida si el proveedor da datos |
| Biblioteca → Blanco 2 o Negro 2 | Estado local, fuente ROM, confirmación, progreso, cancelación, actualización, jugar, ajustes DS, estadísticas y novedades |
| Partidas → Nueva partida | Edición, modalidad y personalización, expansión opcional e independiente |
| Nueva partida → Randomlocke | Presets base y propios, editor por categorías, filtros y exclusiones, semilla, borradores y JSON validado |
| Inicio → Dualocke o Nueva partida → Dualocke | Amigo/código, reglas y calendario, revisión y aceptación, progreso, compatibilidad, instrucciones PvP, historial y rival |
| Partidas → Copias y nube | Archivo/papelera, copias e importación, recuperación en otro PC y comparación de revisiones |
| Perfil | Equipo, cartas, capturas, cementerio, privacidad recíproca y preferencias Discord |
| Apariencia | Modos claro/oscuro, Teselia/Sinnoh/Johto, densidad, movimiento reducido y sonido opcional |

## Dónde conectar el motor

- `app/main.cpp` añade la sección y reenvía arrastres. Los flujos Wii, cuenta, mods y actualizador conservan sus puntos de entrada.
- `app/pokemon_ui.*` y `app/pokemon_view.h` contienen el contenedor, navegación, tokens, ilustración y sonido originales, render y preferencias. `app/pokemon_library.cpp` contiene estados y acciones de la ficha, guardados y DS. `app/pokemon_random.cpp`, `app/pokemon_dual.cpp` y `app/pokemon_profile.cpp` contienen las vistas de cada dominio.
- `pokemon/include/wl/pokemon/model.h` y `pokemon/src/` definen catálogo, capacidades, estados, contratos, guardas y formato JSON. El UI no debe invocar el proceso directamente. El futuro proveedor se inyecta en `PokemonUi::View::adapter()` junto a su snapshot inicial y capacidades verificadas.
- `pokemon/dev/mock.*` es el proveedor de QA y contiene especies y datos sintéticos. `tests/pokemon_tests.cpp` prueba transiciones, comparativa de reglas y privacidad. La compilación normal carece del mock y de la opción de inicio del fixture.
- [CONTRATO_UI_PORT.md](CONTRATO_UI_PORT.md) fija el contrato interno v1 y compara comandos y campos con Gen5 Recomp `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`. [Documentación upstream](https://github.com/danicenador/gen5-recomp/blob/a0ede91dc62dd8c6d94fab81938e0214306e3d6f/docs/launcher.md)

## Validación y límites del relevo

La matriz [TESTS.md](TESTS.md) distingue modelos, render local y operación real. Se verificó la compilación de ambos ejecutables, CTest por separado y el smoke en Windows con escalas del launcher 100 %, 125 % y 150 %. Las pruebas con fixtures no acreditan revisión ROM, guardados en uso, permisos server-side ni conectividad. La ejecución del juego, la asociación de ajustes al port, las invitaciones reales, los motores Randomlocke y expansión, PvP y nube de Pokémon dependen de implementaciones posteriores. Tampoco se ha comprobado todavía el movimiento con las animaciones del sistema activadas ni un mando físico.

Los presets son propuestas editables. Los caps, el comportamiento estricto, la cuota de backups, el desempate y la igualación de caps divergentes requieren decisiones del motor. La elección de semilla, exclusiones, settings y privacidad guarda solo preferencias o borradores locales donde se indica. Las sesiones y partidas de demostración viven en memoria.

La revisión visual del usuario queda pendiente. Tras su aprobación, Claude puede reproducir F0/F1 del [workflow del port](plan/WORKFLOW.md) con dumps propios y conectar el adapter en F5. Necesitará verificar la revisión por edición, el esquema de settings y el límite de escritura de guardados. [Comandos y modo QA](BUILD.md)
