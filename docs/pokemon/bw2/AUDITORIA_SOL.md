# Auditoría del trabajo de Sol (randomizador) — E0

25/11/2026, Claude. Rama `claude-markel/pokemon-bw2-randomizer`, HEAD de Sol `1925a1f` (9 commits desde `3bca09f`, 833 líneas añadidas). Runtime `gen5-recomp` `claude-markel/parche-rom`.

## Relevo

Codex (Sol) seguía abierto en el PC pero sin escrituras: último commit 13:15, árbol limpio y ningún archivo del repo modificado en la hora previa. No se hizo reset, clean ni stash.

## Qué hizo Sol (verificado contra código y evidencia local)

| Área | Cambio | Valoración |
|---|---|---|
| Arranque seguro | `requires_random` y `PlayRejected`: una Randomlocke sin parche válido no abre la aventura vanilla ni crea guardado. | Correcto y necesario. |
| Selector de iniciales | Sustituye también el nombre y el tipo del selector (`a/0/0/3` banco 169) y los diálogos de Ciudad Engobe (offsets adicionales del script 854), en su sitio. | Correcto. Corrige un fallo real mío (sprite nuevo con nombre vanilla). |
| Veto OHKO | Amplía el veto a los equipos fijos del Torneo Mundial, Metro y otras instalaciones; añade Metrónomo como vía indirecta. | Correcto; Metrónomo vetado es una decisión razonable (documentada). |
| Filtros | Errores explícitos si un pool queda vacío o una exclusión no existe; sin relajar filtros en silencio. | Correcto (C03, T17). |
| Rival | Ajuste del primer rival según el inicial. | Comprobado en datos y en juego por Sol. |
| UI | Repintado al terminar trabajos de fondo; aviso de rechazo en Partidas. | Correcto. |
| QA real | Ambas ediciones: inicial aleatorio, primer combate, guardado y recarga, encuentro en Ruta 19 y captura. Evidencia en `build-pokemon/qa-randomizer-relevo/runs`. | Evidencia presente y coherente. |

## Comprobaciones propias de esta auditoría

| Prueba | Resultado |
|---|---|
| Build incremental y ctest | PASS 5/5. |
| Determinismo (2 semillas × 2 presets × 2 ediciones, motor `wl-rand-gen5-5`) | PASS: mismo parche y manifest en dos generaciones; semillas distintas, parches distintos. 110–133 ms por semilla. |
| Escaneo del parche aplicado | PASS: 0 OHKO en movimientos por nivel, huevo, entrenadores y equipos fijos; 0 Metrónomo; 0 Superguarda con el veto. |
| Continuar Randomlocke (guardado de Ruta 19 de Sol + parche v5) | PASS en Blanco 2 y Negro 2: carga en la ruta, sin regenerar. |
| Vanilla sin parche | PASS en ambas: introducción original («¡Hooola! ¿Qué tal?»). |
| ROM de la instalación | SHA-256 igual al original (verificado por Sol y antes por Claude). |

## Defectos encontrados y corregidos

1. **Detección frágil del soporte de parches** (`pokemon/src/gen5.cpp`, `bootstrap`): solo reconocía la versión exacta `0.1.0+7b6e94e268`. Cualquier nueva compilación del fork habría apagado el randomizador. Corrección en el runtime: `gen5 version --json` anuncia `"romPatch": 1` (`gen5-recomp` `434bdb8`). El adapter ya leía ese campo; la comparación de versión queda solo como compatibilidad. Las instalaciones de QA se actualizaron (`update`, 40 s las dos). Las del usuario mostrarán «Actualizar port».

## Pendientes no críticos (sin cambios)

- Regalos y estáticos deshabilitados (C10 parcial). Level Caps solo informativo; Nuzlocke solo manual. Correcto que estén deshabilitados.
- Sin prueba en juego de MT, efectos de habilidad concretos, jefes ni equipos especiales: faltan guardados avanzados.
- `CMAKE_RUNTIME_OUTPUT_DIRECTORY` de `build-pokemon` apunta a `qa-randomizer-relevo/bin` (lo cambió Sol para no bloquear el exe en uso). Los binarios nuevos salen ahí; `build-pokemon/wii-launcher.exe` es una copia anterior.

## Gate E0

Superado: ambas ediciones con smoke documentado, sin corrupción de guardados ni carga fallida; el único defecto relevante está corregido.
