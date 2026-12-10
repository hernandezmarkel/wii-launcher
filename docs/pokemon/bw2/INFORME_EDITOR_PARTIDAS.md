# Informe final: editor de partidas «PKHeX» en Erronka Ports (10/12/2026)

Estados: **Implementado** (el código existe), **Compilado** (entra en la build), **Comprobado** (autoprueba técnica
en copias, sin jugar), **Beta** (pendiente de que lo pruebe Markel jugando).

1. **Arquitectura elegida.** Reimplementación propia en C++20 dentro de `erronka-ports.exe` (opción C/D): biblioteca
   `wl_pokemon_savedit` (`pokemon/savedit/`: `Sav5`, `Pk5`, catálogo por partida y `Session`) y la UI ImGui
   `app/pokemon_pkhex.cpp`. La UI solo habla con `Session`, y `Sav5`/`Pk5` son el adaptador de B2/N2. Detalle en
   [INTEGRACION_PKHEX](INTEGRACION_PKHEX.md). Implementado, compilado.
2. **Versión de PKHeX utilizada.** Solo como referencia de lectura: `26.12.02`, commit
   `2a98ea6c4effad00c8db8100ebc4505e0fa2ae34`. No se ejecuta ni se distribuye.
3. **Código reutilizado.** Ninguno de PKHeX: ni copiado ni enlazado. Se reutiliza código propio del launcher
   (`wl_pokemon_rand`: lector de ROM/NARC, parche G5RP, tablas G5IT/G5AB/G5RX). Las estructuras se tomaron de la
   descompilación `ref-pokebw2` y de los formatos del runtime Gen5.
4. **Adaptaciones del formato Gen5.** Bancos y 74 bloques con CRC16 y espejo de la tabla; PK5 de 136/220 bytes con
   cifrado; palabra ampliada `0x4735xxxx` para especie/habilidad/objeto por encima de los límites nativos; registros
   G5D1 (Pokédex ampliada) y G5C1 resellados al guardar. Formato en
   [FORMATO_GUARDADO_EXPANDIDO](FORMATO_GUARDADO_EXPANDIDO.md). Comprobado.
5. **Especies modernas.** Nativas 1–649 y expansión 756…límite de la partida, leídas de la ROM de la instalación con
   el `run.g5rp` de cada partida. Comprobado (Chespin interno 756 creado y conservado).
6. **Formas y megas.** Formas del catálogo de la partida; las de combate no se pueden elegir, las megas permanentes sí
   (megapiedras G5IT tipo 0x50). Comprobado (Venusaur forma 1).
7. **Habilidades modernas.** Cualquiera del catálogo, con byte alto si la partida usa G5AB. Comprobado (Aura
   Protectora, 314).
8. **Movimientos modernos.** Con tipo, categoría, potencia, precisión, PP y descripción de la partida. Comprobado
   (Cadena Virulenta).
9. **Objetos modernos.** Alias G5IT por encima de 638 en la bolsa y equipados, con el bolsillo del donante.
   Comprobado en Negro 2 con expansión (Crêpe Luminalia). Las Randomlockes antiguas sin alias no los muestran, como
   debe ser.
10. **Funcionalidades del editor implementadas.** Sección PKHeX con 8 pestañas (Equipo, Cajas del PC, Editor
    Pokémon, Objetos, Entrenador, Pokédex, Herramientas, Copias de seguridad), botón «Editar con PKHeX» en la ficha
    de cada partida y «Abrir guardado externo…». Edición completa del Pokémon, mover/copiar/clonar/crear (también
    huevos), búsqueda, bolsa, entrenador, Pokédex ampliada, deshacer (64 pasos), lista de cambios pendientes y
    validación en tres niveles. Implementado, compilado; la UI se revisó con capturas, no a mano con el ratón.
11. **Funcionalidades de PKHeX pendientes.** Editor de cintas (se conservan), bits nativos de formas, variocolor e
    idiomas de la Pokédex (se conservan), listas con nombre de lugar y juego de origen (hoy por ID), sprites, Showdown
    en inglés, y el resto de herramientas de PKHeX (base de datos, eventos, batch editor, etc.).
12. **Importación y exportación.** `.ekpk5` (JSON versionado sin pérdidas), `.pk5` estándar (solo si cabe en B2/N2
    originales; si no, explica qué se perdería), Showdown en español y caja completa `.ekbox`. Implementado,
    compilado; el intercambio entre partidas queda para la beta.
13. **Copias de seguridad.** Antes de cada guardado: `copias-pkhex/save-AAAAMMDD-HHMMSS.bin` con su `.sha256`, junto
    a la partida. La pestaña de copias las lista y restaura (valida la copia, respalda el estado actual y sustituye de
    forma atómica). Nunca se borran solas. Comprobado (restaurar deja el SHA-256 original).
14. **Resultados de integridad.** Primera QA (09/12): 124 comprobaciones correctas y 0 fallos en cuatro copias, con
    los originales sin cambios de SHA-256 ([QA_EDITOR_PARTIDAS](QA_EDITOR_PARTIDAS.md)). Repetida el 10/12 con la build
    de la candidata sobre una copia de tu Randomlocke nueva de Negro 2 (`random-1796754227`): 0 fallos, 46/46 bloques
    no editados idénticos, G5D1/G5C1 conservados, rechazo de archivos inválidos y de la otra edición, bloqueo con el
    juego abierto, y la copia original con el mismo SHA-256 antes y después.
15. **Limitaciones de licencia.** PKHeX es GPL-3.0. Como no se copia ni se enlaza su código, la licencia de Erronka
    Ports no cambia. Incrustar PKHeX.Core obligaría a pasar el ejecutable a GPL-3.0 y a llevar .NET: es decisión
    tuya y no se ha hecho.
16. **Dependencias adicionales.** Ninguna nueva. Solo bibliotecas de Windows que ya trae el sistema (`bcrypt`,
    `ntdll`).
17. **Versión de Erronka Ports.** `1.1.0-beta.3` (candidata, sin firmar ni publicar). Incluye los hotfixes
    1.1.0-beta.2.2 y 2.3 ya publicados.
18. **Versión y capacidad de Gen5.** `0.1.0+dbb66add8a`; capacidades: expansión 140, `romPatch` 3, encuentros
    dinámicos 1, extras 1, Coliseo directo. El editor no necesita cambios en Gen5.
19. **Commits.** Launcher, rama `claude-markel/editor-partidas`: `129a96c` (biblioteca y herramienta de QA),
    `3e6b23d` (UI y botón), `d06eae8` (documentación, QA y CHANGELOG), `52a44fc` (fusión de los hotfixes y notas más
    cortas) y el commit de este informe. Gen5, rama `claude-markel/parche-rom`: `c81653c`, `9bc725e`, `98d7bd5`,
    `dbb66ad` (hotfixes; nada del editor). Nada subido a GitHub.
20. **Ruta de la candidata.**
    `C:\Users\herna\Documents\GitHub\wii-launcher-pokemon\build-pokemon\erronka-ports-beta3-candidata\ErronkaPorts-1.1.0-beta.3-completo.zip`
    (copia en `Descargas\ErronkaPorts-1.1.0-beta.3-completo.zip`). Al lado está `ErronkaPorts-1.1.0-beta.3-actualizacion.zip`.
21. **Instrucciones de uso.** Descomprime el zip completo en una carpeta nueva y abre `erronka-ports.exe`. En
    Pokémon → Partidas, pulsa «Editar con PKHeX» en la partida que quieras (o entra en la sección PKHeX). Edita,
    revisa la lista de cambios pendientes y pulsa «Guardar» con el juego cerrado. Para volver atrás, usa la pestaña
    Copias de seguridad. Recomendado: prueba primero con una copia de la partida.
22. **Qué debéis probar (beta).** Jugar con una partida editada: Pokémon modernos, megas, habilidades, movimientos y
    objetos ampliados, y huevos. Una Randomlocke `wl-rand-gen5-11` con cajas de huevos y Caramelo Infinito. Una
    partida original de Negro 2. Importar y exportar `.ekpk5`, `.pk5` y Showdown entre partidas. La UI a mano:
    arrastrar y soltar, diálogos de archivo, confirmaciones y edición campo a campo. Restaurar una copia desde la
    pestaña.
