# Estado del módulo Pokémon

24/11/2026. Rama local `codex/pokemon-ui-v3` sobre `ac4aa3ffa9a2a7266441e780626e5aa032d2ae07`. Los checkouts originales del launcher y cuentas se conservan. El código verificado termina en `12b99f9`.

| Fase | Estado |
|---|---|
| S0 | Auditoría, worktree y paquete V3 íntegro. Commit `5ba7938`. |
| S1 | Contrato v1, fixtures de estados y pruebas. Commit `99f5d48`. |
| S2 | Biblioteca, temas y render SDL3/ImGui dentro del launcher. Commit `2b1eebd`. |
| S3a/b | Fichas, flujo ROM, ajustes DS, partidas y Randomlocke. Commit `3b37b1e`. |
| S3c/d | Dualocke, perfil, PvP en juego, copias sintéticas, sonido y accesibilidad. Commit `cd5c89c`. |
| S4 | Verificación local de contratos y UI. Los límites y resultados están en [TESTS.md](TESTS.md). |
| S5 | [Entrega técnica](ENTREGA_UI.md) y [relevo](HANDOFF.md) preparados. Aprobación visual pendiente. |

La aplicación usa C++17, SDL3 y Dear ImGui. Pokémon conserva un modelo independiente de los instaladores Wii. La arquitectura y capacidades pendientes están en [CONTRATO_UI_PORT.md](CONTRATO_UI_PORT.md).

Siguiente punto de decisión. Revisión visual del usuario. Después, Claude confirma el baseline del port Gen5 Recomp y su integración en F5.
