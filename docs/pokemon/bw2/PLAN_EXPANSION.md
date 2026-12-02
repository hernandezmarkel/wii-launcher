# Plan de la expansión Gen IX — E1 (evidencia y decisión pendiente)

25/11/2026, Claude. Estado: vía C elegida por el usuario el 25/11/2026.

## Workflow vigente · relevo del 26/11/2026

La [matriz vigente](MATRIZ_EXPANSION.md) conserva las fases 00–12 del workflow maestro y recoge el alcance hasta Leyendas Z-A, Megadimensión y habilidades oficiales de Champions. El orden de ejecución del cierre V2 se actualizó el 02/12/2026. Se validan cambios en ambas ROM españolas y por capas, desde datos y compilación hasta combate y persistencia.

### Prioridades vigentes del cierre V2

1. Corrección de errores del motor.
2. Habilidades modernas.
3. Efectos de movimientos modernos.
4. Objetos modernos restantes.
5. Formas alternativas.
6. Megaevoluciones.
7. Métodos evolutivos de Pokémon Añil.
8. MT modernas.
9. Pokédex ampliada.
10. Modernización del combate.
11. Compatibilidad con Randomlocke.
12. Integración con el launcher.
13. Validación integral de ambos ports.

Las animaciones propias de los movimientos modernos están **APLAZADAS POR DECISIÓN DEL USUARIO**. Se deja el trabajo con B2MA y la búsqueda, conversión e importación de animaciones propias para una futura actualización audiovisual. Los donantes de Gen V funcionales son válidos para el cierre inicial. La QA comprueba sus regresiones visuales y sigue exigiendo los efectos completos de los movimientos. [Decisión](DECISIONS.md#02122026--animaciones-de-movimientos-y-prioridades-de-cierre)

## Cómo funciona el port (base del plan del 25/11)

- gen5 traduce a C el código ARM9 y los overlays **de la ROM al instalar** y lo compila una vez (`game.dll`). Los datos (NARC) se leen en ejecución, por eso el randomizador puede cambiarlos con un parche por partida sin recompilar.
- Añadir especies por encima de 649, el tipo Hada, habilidades o movimientos nuevos **no es solo datos**: cambia tablas de tamaño fijo, bucles y efectos dentro del código (combate, Pokédex, cajas, guardado). Eso exige código nuevo que gen5 compile.
- Consecuencia: una expansión real necesita una **instalación «expandida» propia** (una ROM modificada a nivel de código, recompilada una vez), separada de la vanilla. Encima de ella el randomizador seguiría funcionando con parches por partida.

## Fuentes revisadas

| Fuente | Commit | Hallazgo |
|---|---|---|
| White2Upgrade (`ds-pokemon-hacking`) | `882df3f` (05/05/2025) | Solo hasta 721 especies y tipo Hada; se declara «heavy work in progress». Construye sobre **Blanco 2 inglés (`IRDO`)**; no Negro 2 ni español. Inyecta su código como una DLL que el juego carga en tiempo de ejecución (PMC/CTRMap), no como código de la ROM: gen5 no la recompila y dependería del intérprete de respaldo, sin probar. **Sin archivo de licencia**: no se puede reutilizar su código ni sus sprites sin permiso de los autores. |
| pokebw2 | — | Decompilación de B2/W2 inglesas; útil para entender estructuras. Licencia GPL-3.0 (revisar compatibilidad antes de copiar). |
| hg-engine, pokeemerald-expansion | — | Otros motores (HGSS, GBA): referencia de comportamiento, no código trasladable. |
| Pokémon Showdown | — | Referencia de datos y efectos Gen IX (MIT); válida como oráculo de pruebas, no como motor. |

Recursos gráficos: los sprites de Gen VI–IX en estilo DS que existen son obras de fans o de Nintendo; ninguno de los repos revisados declara permiso de reutilización.

## Opciones

| Opción | Qué implica | Problemas |
|---|---|---|
| A. Adaptar White2Upgrade | Aplicarlo a una ROM, instalarla con gen5 y comprobar si su DLL funciona por el intérprete. | Requiere Blanco 2 **inglés** (no lo tienes), solo llega a 721, solo Blanco 2, sin licencia: hay que pedir permiso a sus autores. |
| B. Expansión propia sobre gen5 | Ampliar tablas y lógica directamente en el código C generado/runtime, con catálogo común y datos de Showdown. | Trabajo de meses: combate (Hada, cientos de efectos), Pokédex, guardado, gráficos. Hace falta una fuente de sprites con permiso. |
| C. Expansión por fases empezando por lo que es dato | Primero lo que no necesita código nuevo: mentas, Cápsula/Parche Habilidad si el motor lo permite, movimientos/habilidades existentes en nuevos learnsets. Después la parte de código. | La parte llamativa (especies nuevas, Hada) llega al final. |

## Recomendación

Opción C, empezando por un microprototipo de límites (leer un registro de especie > 649 en el runtime sin romper vanilla) y por el catálogo común con estados DATA_ONLY / VERIFIED. Paralelamente, si quieres la vía A, hace falta: Blanco 2 inglés propio y permiso de los autores de White2Upgrade.

## Qué necesito de ti

1. Elegir vía: A, B o C.
2. Para cualquier especie nueva visible: una fuente de sprites/iconos que podamos usar con permiso.
