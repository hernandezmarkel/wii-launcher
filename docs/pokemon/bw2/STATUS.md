# Estado del módulo Pokémon

Actualizado el 24/11/2026. Etapa **PORT**, agente Claude. Rama local `claude-markel/pokemon-bw2-port` desde `codex/pokemon-ui-v3` (`81e5c11`, entrega UI de Sol). Instrucciones activas: [plan-claude](plan-claude/PROMPT_MAESTRO_CLAUDE.md). El paquete V3 de [plan](plan/README.md) queda como referencia de la fase UI.

## Fases del port

| Fase | Estado |
|---|---|
| F0 | Hecha. Toolchain local, upstream `a0ede91`, riesgos y relevo. |
| F1 | Hecha para lo accesible: build y pruebas upstream, inspección e instalación de ambas ROM españolas, arranque headless. |
| F2 | Parcial: `tools/pokemon-smoke.ps1` (estado aislado, watchdog, informe, código de salida) y `tools/pokemon-replays/` (intro en español, Continuar). Sin assertions semánticas automáticas: las capturas se revisan a mano. |
| F3 | Sin defectos atribuibles todavía. Abierto: bucle de diálogo con el checkpoint inglés antes del primer combate (ver TESTS G02). |
| F4 | Bloqueada en G02+ por falta de saves del usuario en español. |
| F5 | Adapter real probado con gen5 real y ambas ROM (inspección, instalación con SHA-256, snapshot, jugar con ajustes DS). Falta recorrido manual en la UI. |
| F6 | No iniciada (solo tiempos de build e instalación). |
| F7 | Parcial: runtime distribuible en local, diagnóstico y guía de beta. Publicación sin autorizar. |

## Por edición

| Edición | ROM | Instalación | Smoke |
|---|---|---|---|
| Blanco 2 | IRDS rev 0, CRC EA70C572 (experimental upstream) | OK, 303 s, 1,2 GB | Título, intro, nombre y Ciudad Engobe OK. Checkpoint inglés carga. |
| Negro 2 | IRES rev 0, CRC 06CE7DD3 (experimental upstream) | OK, 321 s, 1,2 GB | Título, intro, nombre y Ciudad Engobe OK. |

## Siguiente tarea exacta

1. Pedir al usuario saves en español de cada edición en puntos concretos (justo antes del combate con el rival, Ruta 20, primer gimnasio, Ciudad Porcelana) para G02–G04, S01 y B01–B03.
2. Recorrido manual de la UI con el proveedor real (L01 visual) y revisión en ventana de dos pantallas, mando y audio (R02–R04).
3. Hecho: SHA-256 de ROM, ajustes DS → `pc-settings.json`, diagnóstico y [BETA_TESTERS](BETA_TESTERS.md). Pendiente de autorización: meter `pokemongen5` (`tools/preparar-runtime-pokemon.ps1`) en el ZIP y la release.
