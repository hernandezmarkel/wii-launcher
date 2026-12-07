# QA de la primera beta de Pokémon

Beta 1 de descarga manual `gen5-expansion-1.0-beta.1`, launcher `dc5e732`, runtime `2aa6f0a`, Gen5 139, Randomlocke con regalos `wl-rand-gen5-8`. La actualización general publicada `v1.1.0-beta.1` contiene el arreglo de GCC de `66dfe01` y conserva este generador. La validación se realiza con copias aisladas y reutiliza las cachés españolas.

| ID | Hallazgo de beta | Estado inicial |
|---|---|---|
| B1-01 | Entrenadores entregan los mismos objetos | Regalos literales españoles ya pasan la prueba de Ruta 19. Las MT fijas dependen del interruptor de MT. Premios indirectos pendientes de identificar. |
| B1-02 | Nombre vacío para un movimiento Agua de 5 PP | ID de la captura sin identificar. Los bancos españoles de nombres del paquete actual contienen los 834 nombres esperados. Auditar el acceso en combate. |
| B1-03 | Progresión e iniciales | Beta 1 ofrece límites de etapa y potencia aislados. No existe una opción que aplique progresión a iniciales, encuentros y entrenadores. |
| B1-04 | Extras de entrenadores importantes | Beta 1 no define ni serializa el valor adicional. La opción de tamaño existente también impone un mínimo no solicitado. |
| B1-05 | Instalación de GCC | Reproducido con el ZIP público sin GCC en PATH. El arreglo posterior detecta el GCC de MP9 y guarda el error. Pendiente el otro PC y rutas personalizadas. |

Inicio del relevo con unos 5,1 GB libres. El launcher parte de `cd4ddfe` y el runtime de `2aa6f0a`. Los procesos visibles de Claude pertenecen a la aplicación de escritorio. Los dos HEAD coinciden con el relevo anterior y solo existe un lanzador local sin seguimiento. Codex mantiene la escritura y las tres auditorías paralelas son de solo lectura.

## B1-01 · Premios normales después de un combate

La Beta 1 conserva las 148 recompensas de combate en las dos ROM españolas. El script común 1239 llama a `TrainerGetPrizeItem` y entrega una unidad con el guion 2805. El ID sale del campo de 16 bits en el byte 18 de `a/0/9/1`. El generador anterior solo inspeccionaba entregas literales de `a/0/5/6`.

`wl-rand-gen5-9` procesa esa tabla con un flujo RNG propio cuando se activan Regalos y premios. Conserva los objetos clave, las MO, los entrenadores sin premio y la opción independiente de MT. La herramienta `tools/pokemon-auditar-premios-beta.py` compara las tablas de las semillas, incluidos el control con la opción apagada y el determinismo que comprueba la CLI. Negro 2 presenta variación en los 148 entrenadores con premio en 20 semillas. La tanda equivalente de Blanco 2 está en marcha. Queda probar una entrega jugada y separar los premios de recintos y los intercambios especiales.

## Estado al cerrar las correcciones (08/12/2026)

Launcher `f77c13b` (1.1.0-beta.2) y runtime `8f4d062` (`0.1.0+8f4d0620f4`, capacidad 139). Evidencias en `build-pokemon/qa-auditoria-combate/beta2-auditoria`.

| ID | Estado | Evidencia |
|---|---|---|
| B1-01 | Corregido | `wl-rand-gen5-9` sortea el campo de premio de `a/0/9/1`. Los 148 entrenadores con premio cambian en 20 semillas por edición y el control apagado los conserva (`tanda-premios-b2.json`, `tanda-premios-w2.json`). Combates jugados contra un Pokémon Ranger y un líder en las dos ediciones: PASS, con el guardado de origen intacto (`combate-premios`). |
| B1-02 | Corregido | Era Azote Torrencial (859, Agua, 5 PP). Su nombre ocupa 16 caracteres y el búfer del combate reservaba 16 unidades con el terminador. Gen5 `64f380a` reserva 32 en los botones de ataque (ov168) y en la lista del equipo (ov287). Antes fallaba en Blanco 2 (`nombres-beta1`); después pasa en las dos (`nombres-reparados-r2`). El auditor `tools/pokemon-auditar-textos-movimientos.py` no encuentra nombres vacíos ni mensajes de uso incoherentes en las 834 entradas; hay 33 nombres de 16 caracteres, cubiertos por el búfer nuevo. Requiere «Actualizar port». |
| B1-03 | Corregido | Opción «Progresión de especies» (Pokémon). Iniciales de primera etapa con BST ≤ 350; salvajes y entrenadores con etapa ≤ la del hueco original y BST ≤ 110 %. Sin «similar», los salvajes prefieren al menos el 75 % de la potencia del hueco: sin ese suelo el postgame bajaba a BST 329 frente a 405 sin progresión. Con él, 30 semillas por edición dan 307, 354, 400 y 384 en inicio, intermedio, avanzado y postgame (`progresion-suelo-b2.json`, `progresion-suelo-w2.json`). |
| B1-04 | Corregido | Opción «Pokémon extra de entrenadores importantes» (0–5), solo en rivales y jefes de la lista verificada y hasta seis. El «Límite normal del equipo» ya solo recorta y no rellena. La auditoría de progresión comprueba el tamaño exacto de cada equipo en las dos ediciones. |
| B1-05 | Corregido en local | El launcher reutiliza el GCC de Mario Party 9 y permite reintentar; Gen5 `8f4d062` comprueba el compilador antes de importar la ROM (`gcc-ausente.log`, `gcc-valido.log`). Sigue pendiente probarlo en el otro PC y con rutas personalizadas. |

Conocido y no bloqueante: 632 se llama «Tormenta de Diam» en el banco de nombres del paquete (truncado en origen) y 937–941 no tienen descripción. Codex instaló y arrancó también una ROM Negro 2 estadounidense (IREO, CRC `D4427FD1`) con el runtime nuevo; el soporte oficial sigue siendo solo para las ROM españolas.
