# BUG-06 · Habilidad que muestra la ficha de combate

## Reproducción y causa

Última prerelease comprobada al iniciar el trabajo: `1.1.0-beta.3.4`, Gen5 `39ba835657babbeff2e03a34547ac59b742ca46e`. Se conservó su hotfix del PWT. Punto de partida del launcher local: `800e0e0`, que registra la publicación del paquete preparado en `e3d3fb3`.

En las ROM españolas IRES rev. 0 (CRC32 `06CE7DD3`) e IRDS rev. 0 (CRC32 `EA70C572`), activar MEGA con Charizard y Charizardita X, ejecutar Protección y abrir **Pokémon → Charizard → Datos**. El servidor pasa de forma 0 con Mar Llamas (66) a Mega-Charizard X con Herbívoro (157), la asignación del catálogo histórico probado. La beta.3.4 sigue mostrando Mar Llamas y su descripción. Se reprodujo con el ejecutable de publicación y copias de estado y paquetes.

1. `fight_start` cambia `BattleMon::ability` del servidor, registra la mega temporal y encola `SC_CHANGE_FORM`. En el cliente ese comando cambia la forma y el sprite. La habilidad del cliente se queda con el valor anterior.
2. `BPlistMain_SetPokemon` en ov287 copia la habilidad persistente de `PartyPkm` en `BPlistPokemon::ability`. El nombre y la descripción de **Datos** usan ese mismo valor. El lector de la ficha ignora las modificaciones de combate incluso si el cliente ya las recibió.
3. Con la identidad ampliada 263 en la fila y el motor, la descripción de Mandíbula Dragón era visible. El nombre salía vacío porque `BPlistBmp_PrintAbility` reserva 16 unidades UTF-16 y necesita también el terminador.

## Cambios Gen5

Commit `f76dcd3bfc5a7dd83e2700fa5b0e7ccbe425b8a0`, rama local `codex/hotfix-mega-ability-display`.

- `src/nds/megas.rs`: sincroniza la habilidad de la mega temporal con `SC_OP_CHANGE_ABILITY`, comando nativo que actualiza el `BattleMon` del cliente sin abrir una ventana adicional.
- `src/nds/abilities.rs` y `src/nds/threads.rs`: al abrir o redibujar Datos, se localiza el combatiente del cliente por el puntero al Pokémon de esa fila. El nombre y la descripción usan la identidad de habilidad de 16 bits. La anulación temporal de efectos pertenece a la lógica de combate y se conserva la identidad de la habilidad. Se conserva la selección de equipos del menú nativo.
- `src/recomp/hle.rs` y `src/recomp/codegen.rs`: se comprueba la firma de `BPlistBmp_DrawStatusPage` en ov287, desplazamiento `0x2B90` (IRES `0x021F6F90`, IRDS `0x021F6FB0`). Los tres llamadores de `BPlistMain_Start` en ov167 pasan `BtlvCore + 0x10C`, que permite acceder a la estructura del cliente. El buffer de nombre en `BPlistBmp_PrintAbility` se amplía a 32 unidades en el `bl` con firma verificada, desplazamiento `0x1294` (IRES `0x021F5694`, IRDS `0x021F56B4`).

La corrección se aplica al runtime y al C generado de ov287 al ejecutar **Actualizar port**. El formato de guardado, G5AB, G5IT y las recetas mantienen su compatibilidad. Ningún texto del catálogo de habilidades forma parte de este parche.

## Evidencia jugable

Las rutas de evidencia son relativas a `qa/`, junto a ambos worktrees. Las pruebas partieron de copias de dos perfiles históricos. El runner `mega-replay.py` verifica los hashes del estado fuente y de todos los archivos de la semilla. Los escenarios con una habilidad elegida o un rival controlado solo alteran copias de QA.

| Prueba | Resultado |
|---|---|
| Forma temporal con habilidad aleatorizada | En las dos ediciones, la ficha final muestra Herbívoro y su descripción tras MEGA (66 → 157 en el cliente y en la traza de combate). Comparar `fallo-*` y `fijo-*`. |
| Habilidad mayor de 255 | `nombre-final-b2` y `nombre-final-w2`, fotograma 17500, muestran «Mandíbula Dragón» y «Potencia ataques de tipo Dragón». El servidor usa 263. `amplio-*` registra el multiplicador de Garra Dragón, de 4096 a 6144 (×1,5), en las dos ediciones. |
| Mega permanente y efecto | `permanente-w2` muestra Garra Dura en una mega permanente sin objeto. `permanente-efecto-b2` registra el ×1,5 de Mandíbula Dragón al actuar en forma 1 sin piedra. |
| Control sin MEGA y copia de habilidad | `normal-b2` conserva Mar Llamas, ID 66. En `rastro-b2`, Rastro copia Encadenado (36 → 92) y la ficha muestra el nombre y la descripción copiados. |
| Sustitución mediante movimiento | En `sustitucion-b2`, el movimiento 388 sustituye la habilidad por Insomnio (15) después de MEGA. Se ve el nombre y la descripción de Insomnio en la ficha. |
| Anulación temporal | En Blanco 2, Bilis bloquea el multiplicador de Mandíbula Dragón (4096 → 4096 en `bilis-efecto-w2/boot.log`). En el control visual `anulacion-final-w2`, la ficha conserva la identidad 263 y su descripción. |
| Retirada, reentrada y coexistencia | En `cambio-final-b2` entra la mega permanente del equipo y después vuelve la temporal. Las trazas del servidor y del cliente coinciden en forma 1 y habilidad 157 al reenviarla. |
| Pokémon debilitado | `ficha-ko-b2`: Magikarp agota los PS de la mega temporal. Al elegir «Usar otro Pokémon», Datos muestra al Charizard ya revertido y su habilidad Mar Llamas (66), con PS 0. |
| Fin del combate, guardado y recarga | `fin-b2`, `fin-w2` y `recarga-*`: el juego vuelve al campo, guarda y carga en un proceso nuevo. Ambos bancos conservan a Charizard temporal en forma 0 con Mar Llamas y Charizardita X; el permanente queda en forma 1, con habilidad 263 y sin objeto. `verificar-megas-save.py` valida el bloque del equipo, tabla de CRC y primera caja. |
| Depósito y retirada del PC | En `pc-confirmado-*`, la mega permanente conserva forma 1 y Garra Dura (181) en Caja 1 tras guardar. En procesos nuevos, `pc-retirar-*` la devuelve a la plaza 2 del equipo y guarda. Ambas ediciones conservan los mismos valores en ambos bancos. |
| Formatos múltiples | `ficha-doble` (Negro 2) y `ficha-triple` (Blanco 2) muestran Herbívoro en la temporal, con una permanente en el campo. En `ficha-rotatorio` (Negro 2), con una permanente en el campo, la fila en posición distinta del ID de combatiente muestra Elec. Estát. (ID 9 del combatiente 2). `rotatorio-temporal-b2` confirma la transformación y acciones posteriores del combatiente 1 en forma 1. El combate ya había terminado al intentar abrir su ficha; queda pendiente esa comprobación visual en rotatorio. |

## Compilación y coordinación

- `gen5 update` terminó con estado `ready` para IRES e IRDS en cachés copiadas. El C de ov287 incluye el gancho de ficha y la nueva reserva, y la ejecución ejercita ambas rutas. `cargo test --release --locked`: 259 aprobadas y 6 ignoradas. CTest del launcher: 7/7.
- Candidata local `1.1.0-beta.3.5` (Windows x64, Gen5 `0.1.0+f76dcd3bfc`, capacidad 140, RomPatch 3). Construida con MinGW, SDL3 y el runtime estático, `WL_UPDATER_TESTING=OFF`. Las diez entradas de `update.txt` coinciden con el contenido del ZIP. Se verificó el manifiesto firmado público de la beta.3.4 con la clave anclada en la candidata. El manifiesto de la beta.3.5 queda preparado para firma y publicación cuando se autorice.
- ZIP local `qa/candidata/ErronkaPorts-1.1.0-beta.3.5-actualizacion.zip`. SHA-256 `5cbb89f32f535641d2325f9b03f17ba75b53c60288178a4f434367919eb48785`.
- Regresión del PWT con el ejecutable extraído del ZIP: el checkpoint de Negro 2 de la beta.3.4 vuelve a entrar en la arena y muestra el cuadro del Torneo Fayenza. Evidencia `hotfix-pwt-crash/qa/mega-candidata-pwt`.
- BUG-05 puede continuar con los bancos de descripciones. Si esa rama amplía la reserva de la etiqueta en ov287, conservar un único cambio en el `bl` de `BPlistBmp_PrintAbility`. Al integrar, comprobar que el ID HLE 227 sigue libre y que se mantiene su despacho. BUG-07 y la corrección del PWT se mantienen en el despachador de overlays. Este cambio no modifica `src/nds/machine.rs`.

El cambio de ficha mantiene el límite visual de líneas por descripción. Por ejemplo, la descripción larga de Garra Dura sigue cortada en el recuadro; se conserva como cobertura de BUG-05. Las pruebas con los guardados concretos de los testers quedan pendientes.

Para integrar el runtime en una rama con sus propios cambios, comprobar primero `git status --short` y aplicar `git cherry-pick f76dcd3bfc5a7dd83e2700fa5b0e7ccbe425b8a0` si el commit está disponible. Con el archivo exportado, usar `git am --3way <parche-runtime>`. Aplicar las notas del launcher como un parche separado. Tras instalar el binario, usar **Actualizar port** y abrir la misma ranura de Randomlocke.

## Publicación

La [prerelease 1.1.0-beta.3.5](https://github.com/hernandezmarkel/wii-launcher/releases/tag/v1.1.0-beta.3.5) quedó publicada el 13/12/2026 a las 15:51 (Madrid). Se verificaron los hashes y tamaños de los 18 archivos en GitHub. Se descargaron de las URL públicas el ZIP y los dos manifiestos con sus firmas y se verificaron de nuevo. Los instaladores se reutilizaron de la beta.3.4 con las mismas huellas.

La etiqueta apunta a `ac4aa3ffa9a2a7266441e780626e5aa032d2ae07`, la referencia pública empleada en la beta.3.4. Las revisiones efectivas del paquete son el launcher `6536517d70c8f8497f9e79141567da1c2a5a3e3d` y Gen5 `f76dcd3bfc5a7dd83e2700fa5b0e7ccbe425b8a0`. Las ramas de trabajo se conservan en local.
