# Estado del módulo Pokémon

Actualizado el 24/11/2026. Etapa **PORT**, agente Claude. Rama local `claude-markel/pokemon-bw2-port`, creada desde `codex/pokemon-ui-v3` (`81e5c11`, entrega UI de Sol). Instrucciones activas: [plan-claude](plan-claude/PROMPT_MAESTRO_CLAUDE.md) (paquete «solo ports»). El paquete V3 de [plan](plan/README.md) queda como referencia de la fase UI.

## Fases del port (WORKFLOW de Claude)

| Fase | Estado |
|---|---|
| F0 | Hecha. Inventario, toolchain local, upstream fijado, riesgos. Ver [BUILD](BUILD.md) y [DECISIONS](DECISIONS.md). |
| F1 | Parcial. gen5 compila (A01 PASS) y pasa sus pruebas sin ROM. Inspección e instalación de las dos ediciones **BLOCKED**: falta la confirmación del usuario sobre el origen de las ROM. |
| F2 | No iniciada. Reutilizará `debug boot`, `GEN5_INPUT` y los replays upstream. |
| F3/F4 | No iniciadas (dependen de F1). |
| F5 | Adapter real implementado y probado contra un gen5 sintético (U01 parcial). Falta la prueba con el gen5 real y ROM. |
| F6/F7 | No iniciadas. |

## Por edición

| Edición | ROM local | Código | Soporte upstream | Estado |
|---|---|---|---|---|
| Blanco 2 | Española, 512 MiB | (esperado `IRDS`, sin inspeccionar) | experimental | BLOCKED |
| Negro 2 | Española, 512 MiB | (esperado `IRES`, sin inspeccionar) | experimental | BLOCKED |

Upstream solo marca como `supported` las inglesas (`IRDO`/`IREO`). Los checkpoints de `debug/checkpoints/white2/` exigen el CRC de la ROM inglesa, así que no sirven directamente con las españolas.

## Bloqueo actual

Junto a cada ROM hay un `Vimm's Lair.txt`, indicio de descarga y no de volcado propio. El paquete y Gen5 Recomp exigen copia del cartucho propio. Pregunta hecha al usuario; hasta su respuesta no se lee ninguna ROM.

## Siguiente tarea exacta

Con la confirmación: `gen5 inspect` de ambas ROM (A02), instalación desde el launcher con `WL_GEN5_EXE` (A04/L01), arranque headless con `gen5 boot` y captura por edición (G01). Sin ella: seguir con F2 (harness sin ROM) y empaquetado del runtime.
