# Matriz de implementación de la expansión

Relevo del 27/11/2026. Alcance vigente hasta Leyendas Z-A, Megadimensión y las habilidades publicadas en Champions. Los dos ports comparten Gen5 Recomp. [Plan](PLAN_EXPANSION.md) · [Límites](LIMITES_EXPANSION.md) · [Pruebas](TESTS.md) · [Relevo](HANDOFF.md)

| Fase | Área | Estado | Evidencia y trabajo restante |
| --- | --- | --- | --- |
| 00 | Auditoría y recuperación de Claude | COMPLETADO Y VERIFICADO | Launcher desde `02db758` y runtime desde `1d2180a`. Recuperados los seis cambios locales del launcher y uno del runtime. Hay línea base de compilación y pruebas en ambos repositorios. |
| 01 | Límites del motor | PARCIALMENTE IMPLEMENTADO | Anchos y colisiones principales confirmados. Faltan el mapa de escrituras de habilidad y forma y las dependencias completas de guardados, gráficos y combate. |
| 02 | Preparación del motor | PARCIALMENTE IMPLEMENTADO | G5RP en memoria, frontera NTR/TWL y gancho de límite de especie operativos. Datos personales y guardado verificados con un ID de habilidad de 16 bits. Formas generales, Pokédex y tablas de objetos ampliadas pendientes. |
| 02 | Número nacional en la ficha | COMPLETADO Y VERIFICADO | Gen5 capacidad 7. Pecharunt muestra 1025 en ambos ports; el control de Ferroseed conserva el 175 regional. Es un cambio de ficha, el registro de Pokédex sigue pendiente. |
| 03 | Especies y recursos | PARCIALMENTE IMPLEMENTADO | 376 especies nuevas, nacionales 650–1025, internas 756–1131. Se generaron las dos bases con los 376 sprites estáticos y sus cuatro variantes. Pendientes auditoría por entrada, nombres completos, animaciones, gritos y formas. |
| 03 | Encuadre de los sprites ampliados | COMPLETADO Y VERIFICADO | 752 vistas por edición cubren toda la silueta. Nickit se ve completo de frente y de espaldas en ambas ROM. |
| 04 | Movimientos | PARCIALMENTE IMPLEMENTADO | 275 altas de las fuentes fijadas. Animaciones y efectos heredados requieren revisión individual. Queda por contrastar el inventario con Z-A y su DLC. |
| 04 | Cierre al atacar con un ID ampliado | COMPLETADO Y VERIFICADO | El runtime con capacidad 10 envía el script visual a la ruta de ataques. La semilla `relevo-sprites` completa en ambas ediciones el combate que antes se detenía tras usar Pataleta. Los 275 scripts de la base nueva son nativos de una fase. |
| 04 | Banderas nativas de los ataques ampliados | IMPLEMENTADO SIN VERIFICAR | Las 12 banderas de los 275 registros coinciden con el catálogo. Faltan pruebas individuales de Protección, Sustituto, Puño Férreo y las demás interacciones. |
| 04 | Potencia condicional de Pataleta | PARCIALMENTE IMPLEMENTADO | Potencia 150 tras Sorpresa y 75 tras Protección verificadas en ambos ports. Pendientes inmunidad, recarga, cambio y reacciones complejas en juego. |
| 05 | Objetos en Randomlocke | COMPLETADO Y VERIFICADO | Las 26 entradas de G5IT se sortean en partidas nuevas. Dos semillas por edición y análisis de los NARC resultantes. Hash de la tabla en el manifiesto. |
| 05 | Mentas con modificadores persistentes | COMPLETADO Y VERIFICADO | Con G5IT v2, Menta Firme conserva naturaleza real, modifica estadísticas de Ferroseed y permanece tras guardar y recargar en las dos ediciones. El perfil G5IT v1 conserva su comportamiento anterior. |
| 05 | Efectos de objetos | PARCIALMENTE IMPLEMENTADO | Gema Hada activa una vez por combate con Viento Feérico en Blanco 2 y Negro 2. Asignación de habilidad oculta observada en Blanco 2. Faltan iconos propios, catálogo y validación completa de efectos. |
| 06 | Habilidades | PARCIALMENTE IMPLEMENTADO | Los IDs 165–255 conservan los manejadores provisionales heredados. Capacidad 9 verificó la persistencia del ID 256 con una partida de QA. Capacidad 12 permite generar el 263 con efecto propio y valida la tabla al abrir la partida. Quedan las demás habilidades y los usos de 8 bits en la búsqueda del PC, la IA y el resultado del combate. |
| 06 | Mandíbula Dragón (263) | PARCIALMENTE IMPLEMENTADO | El ID 263 se sortea en el preset Caos, aplica ×1,5 a Garra Dragón y Dragoaliento, y persiste tras guardar, recargar, depositar y retirar en ambas ediciones. La cobertura por llamador figura en [Pruebas](TESTS.md#mandíbula-dragón-y-formas-compartidas). |
| 07 | Sistema de formas | PARCIALMENTE IMPLEMENTADO | Las 24 filas originales y 58 nuevas filas de formas antes compartidas se pueden sortear por identidad de especie y forma. Cada nueva fila conserva datos base, referencia gráfica y número de forma. Datos y determinismo comprobados en las dos ROM. Shellos del Mar Este conserva la forma en captura, recarga, caja y retirada. Faltan las altas modernas, la integración en partida de cambios de forma y la separación de estado permanente y temporal. |
| 08 | Megas permanentes y temporales | PENDIENTE | Requieren identidad de forma, combate, capturas, persistencia e integración con el randomizador. |
| 08 | Progresión de tienda y bosses | BLOQUEADO | Precio, ubicación, desbloqueo y lista definitiva de bosses pendientes de decisión. |
| 09 | Métodos de evolución y MT modernas | PARCIALMENTE IMPLEMENTADO | Hay evoluciones sustitutas por nivel y MT de Gen V. Contrastar con Añil antes de dar por definitivos los métodos. |
| 10 | Parche expandido y semillas | PARCIALMENTE IMPLEMENTADO | Generación determinista en ambas ediciones con Mandíbula Dragón elegible y 82 formas con datos propios. Una especie que se vuelve a sortear a sí misma conserva su forma. Quedan los encuentros de formas nuevas y las reglas de megas salvajes. |
| 11 | Infraestructura QA | PARCIALMENTE IMPLEMENTADO | CTest, Cargo, escaneo de parches y replays con guardados aislados. Faltan validadores de combate y persistencia para todos los efectos. |
| 12 | Persistencia tras el primer combate expandido | COMPLETADO Y VERIFICADO | Las dos ediciones guardan la partida tras ganar y recargan a Nickit con Pataleta y Vendaval Gélido. Checksums de Pokémon y equipo válidos en los dos bancos. |
| 12 | Validación completa de ambos ports | PENDIENTE | Las dos instalaciones de QA compilan. La expansión final sigue pendiente de las verificaciones de esta matriz. |

## Fuentes y herramientas

- Catálogo de Showdown fijado por SHA-256 y CSV de PokeAPI por commit. Los hashes descargados coincidieron con los valores del proyecto. [Fuentes del catálogo](../../../pokemon/random/FUENTES_CATALOGO.md)
- Referencias locales `ref-pokebw2` (`cdfda02c6`, GPL-3.0), `ref-white2upgrade` y `upr-zx-referencia`. Se consultaron estructuras en la primera. [Fuentes previas](PLAN_EXPANSION.md)
- Sprites e icono Hada de uso local con atribución. Los fixtures de diagnóstico iniciales usaron donantes. Las bases regeneradas bajo `sprites-qa` ya incluyen los 376 recursos estáticos convertidos. [Créditos de sprites](CREDITOS_SPRITES.md)
- El inventario con `find-skills` encontró guías generales de CTest y análisis de binarios. Se usan MinGW, CMake, CTest, Git, Python, replays y las referencias ARM existentes. Se recuperó el Rust GNU x64 local con Rustup oficial y checksum verificado. [Instalación oficial de Rustup](https://rust-lang.github.io/rustup/installation/other.html)
