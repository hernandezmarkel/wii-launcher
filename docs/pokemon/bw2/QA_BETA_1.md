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
