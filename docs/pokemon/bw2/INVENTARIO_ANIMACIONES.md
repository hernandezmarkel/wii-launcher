# Animaciones y dependencias de Boundless

## Sprites de batalla

La estructura de un grupo combina RGCN, RLCN, RECN, RNAN, RCMN, RAMN y la geometría MCSS de las dos vistas. Las dos paletas del grupo representan la variante normal y variocolor. El análisis conserva los índices y hashes de cada bloque.

En los recursos ampliados, los miembros de geometría `+8` y `+17` tienen una extensión `B2ST` tras el prefijo MCSS de 64 bytes. Contiene un índice de fotogramas y una secuencia de reproducción con pares de índice y duración. Los finales de los fotogramas son relativos al inicio de B2ST. La versión 5 guarda cada plano en LZ11. La versión 6 comprime cada fotograma con DEFLATE bruto usando el mismo plano inicial como diccionario. El inventario descomprime los planos, comprueba sus tamaños y calcula sus SHA-256.

Nickit, por ejemplo, tiene 11 fotogramas y 12 pasos de frente y 6 fotogramas y 10 pasos de espaldas. AnimaEngine describe la ruta Pokegra estándar y sirve de referencia para NCGR, NCLR, NCER, NANR, NMCR y NMAR. Su selector de especies debe ampliarse con las referencias de Boundless y su documentación no define B2ST ni el banco de animaciones de ataques. [AnimaEngine](https://killdawill.github.io/AnimaEngine/)

La comprobación estructural pasó en los **1 366 miembros B2ST**, 1 310 de versión 5 y 56 de versión 6. Se decodificaron **27 812 fotogramas**. Nickit acumula 72 unidades de duración de frente y 60 de espaldas. Estas unidades pertenecen a los datos de la pista.

La comprobación de cabecera en ARM9, alrededor de `0x020A1090`, contrasta el tamaño del plano con ancho × alto ÷ 2 y limita la pista a 256 pasos y el índice a 256 fotogramas. Se observaron diez resoluciones entre 96 × 96 y 248 × 128. Las vistas máximas pertenecen al bloque 26 205, cuya identidad de forma aún precisa contraste. Para el adaptador del port, las dimensiones y los tiempos se leen de cada vista en `inventario-sprites.jsonl`.

### Reproducción en el port

Gen5 con capacidad 103 reproduce las 752 pistas de las 376 especies base añadidas. El importador valida los 20 hashes del bloque de origen y prepara una pista zlib `G5AF` por vista. Cada pista conserva el orden, la duración, el plano 4bpp de cada fotograma y la geometría MCSS de origen. Las 752 paletas normal y variocolor conservan sus bytes. El marcador `G5AN` indica en qué miembro del NARC está la pista.

El runtime actualiza el slot de textura de cada sprite justo antes de `MCSSSys_Draw`. El juego aplica la paleta, posición, escala y demás transformaciones de combate. Las especies base reúnen 728 pistas B2ST v5 y 24 B2ST v6. [Preparación local](BUILD.md#animaciones-locales-de-boundless)

### Formas y megaevoluciones

La expansión preparada con Gen5 103 contiene 376 especies base y 99 formas importadas, con 950 pistas de combate en cada edición. Las 99 formas son 96 megaformas y Zygarde Completo, Palafin Heroico y Morpeko Voraz. Los datos de Mega-Zygarde y Zygarde Completo tienen filas y gráficos distintos en origen y destino. Las dos formas del 10 % se identifican por Rompeaura o Agrupamiento y quedan inventariadas sin un destino habilitado.

Las dos megas de Meowstic tienen los 20 miembros idénticos entre sí. Las de Tatsugiri se contrastaron por el Pokémon central con corona. Boundless tiene un bloque identificado de Mega-Magearna normal. En el gráfico se ven los aros rojos y el armazón inferior oscuro. Mega-Magearna Color Vetusto conserva el recurso de la base local. [Créditos de los recursos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

El inventario `cobertura-formas-destino.jsonl` indica 99 identidades asignadas, 140 candidatas sin destino identificado y 24 identidades de destino sin bloque adicional identificado, incluidas las de Rotom. Los electrodomésticos de Rotom conservan sus animaciones nativas. Formas regionales, estéticas y de combate sin fila habilitada mantienen sus candidatos en el inventario de origen. Las paletas normal y variocolor de los bloques importados coinciden con sus huellas de origen. Las formas B2ST de este lote carecen de un archivo gráfico femenino separado.

### Formas regionales y alternativas · 29/11/2026 (Claude)

`expand` añade 127 formas nuevas como filas de su especie, en el mismo bloque que las megas y en el orden de `pokemon.csv`. Son las formas de Alola, Galar, Hisui y Paldea y las alternativas, de combate y de objeto, según la lista `extra_form()` de `pokemon/random/src/expansion.cpp`. En total hay 210 formas en 168 especies. Tener la fila no hace obtenible una forma: los encuentros, los objetos que la activan y los cambios de forma son aparte.

`tools/pokemon-mapear-boundless.py` lee esa misma lista para reproducir el orden de destino. Tiene dos cambios:
- Descarta las identidades Gigamax y totémicas cuando queda otra candidata, porque Boundless no tiene esos bloques. Así se resuelven Raticate y Marowak de Alola, Mimikyu destapado, Toxtricity Grave y Urshifu Fluido.
- Identifica los núcleos de Minior y los plumajes de Squawkabilly por el color dominante de su paleta normal, que sigue el orden de PokeAPI.

Con la ROM de Boundless v1.0.4, el pipeline prepara **209 formas animadas**: 96 megas y 113 formas más, con 1 170 pistas por edición. Las bases de QA están en `build-pokemon/qa-boundless/formas-completas/<edición>` y se reconstruyen con `formas-completas.ps1`.

Siguen sin destino:
- **Darmanitan de Galar (normal y Daruma), resuelto el 29/11.** `expand` reubica el bloque de formas de una especie con formas nativas de Gen V. Copia las filas, los gráficos virtuales y los iconos nativos al principio de un bloque nuevo, con los mismos números de forma, y añade las formas nuevas detrás. La paleta de los iconos copiados sale de la tabla nativa del ARM9 (descomprimido con BLZ, `native_icon_palettes()`). Esa misma tabla da a una forma sin sprite propio la paleta de su especie. El mapeo salta las filas nativas. Comprobado en las dos ediciones: Darmanitan de Galar salvaje de frente y Darmanitan Daruma nativo del jugador de espaldas, con la forma 1 intacta.
- **Basculin raya blanca, resuelto el 01/12.** La raya azul es la forma nativa 1 de Gen V. El único bloque de forma de Boundless (25465) no tiene ningún píxel azul y añade blancos y grises en la raya, así que es la raya blanca.
- **Cramorant Engulletodo y Tragatodo, resuelto el 01/12.** Comparan los píxeles del sprite de frente: 26545 tiene 359 píxeles del amarillo de Pikachu (240,200,80) y es Tragatodo; 26525 tiene 20 y es Engulletodo.
  - Las dos identidades están en `VISUAL_FORMS` y en el manifiesto, que pasa a 212 formas.
  - Comprobado en las dos ediciones: Basculin raya blanca salvaje de frente y Cramorant Tragatodo del jugador de espaldas (`formas-manifiesto.ps1`, `runs/20261201-1220*-formas-cramorant2`).
- **Silvally, resuelto el 01/12.** Por decisión del usuario se añaden los 17 Discos. Las formas se sintetizan con el tipo de cada Disco, y Boundless aporta sus 17 bloques (resueltos por tipo de disco). Sistema Alfa y Multiataque ya son reales. [Pruebas](TESTS.md#silvally-discos-y-sistema-alfa--01122026-claude)
- **Terapagos.** Sus formas dependen de la teracristalización, que está excluida.
- **Gigamax y totémicas.** No se añaden.

Comprobado en pantalla en las dos ediciones: Raichu de Alola salvaje de frente y Ninetales de Alola del jugador de espaldas (`formas-regionales.ps1`).

### Mega-Magearna Color Vetusto y megas de Meowstic · 29/11/2026 (Claude)

- **Mega-Magearna Color Vetusto.** Boundless v1.0.4 no tiene este recurso.
  - La fila personal de Magearna en la copia (índice 907) no declara formas: archivo de forma 0 y una forma.
  - La tabla de formas del cargador de Boundless solo tiene una entrada para Magearna, la mega normal (fila 1532, bloque 28425).
  - No hay un bloque ni una paleta de Color Vetusto que reutilizar.
  - Inventar una paleta sería inventar colores, así que la forma conserva el recurso de la base local. Queda pendiente de una fuente externa fiable.
- **Megas de Meowstic.** Boundless asocia las dos formas de la tabla (filas 1440 y 1441) a bloques con los 20 miembros idénticos, también las paletas. Lo comparte a propósito. No es un error del mapeo: cada identidad apunta a su propia fila de origen y ambas filas llevan al mismo gráfico. El port reproduce ese reparto. Una mega hembra con colores propios necesitaría otra fuente.
- **Mega-Zygarde y Zygarde Completo.** Tienen bloques y filas distintos en origen y en destino. Con las formas nuevas, Zygarde Completo es la forma 3 del destino. El runtime ya no depende del número de forma.

### Cobertura audiovisual · 29/11/2026

`tools/pokemon-inventario-audiovisual.py <carpeta .boundless-local> <salida.jsonl>` escribe una línea por identidad. Cada línea recoge la fuente, el bloque de origen, el destino, los hashes de los 20 miembros, el estado de importación de la animación, de la variocolor, del grito y del icono, la validación en pantalla y los permisos. Las cifras salen de `formas-completas/pokemon-black-2`. «Importada» significa que el pipeline la prepara en el parche, no que se haya revisado.

| Categoría | Identidades | Animación frontal y trasera | Variocolor | Grito propio | Vistas en pantalla |
| --- | ---: | ---: | ---: | ---: | ---: |
| Especie base (650–1025) | 376 | 376 | 376 | 376 | 3 |
| Megaevolución | 96 | 96 | 96 | 1 | 1 |
| Forma regional | 56 | 56 | 56 | 0 | 2 |
| Forma alternativa o de combate | 55 | 55 | 55 | 0 | 3 |

- **Sin bloque o sin destino: 49 identidades.**
  - 24 son formas de Gen V con gráficos nativos, como Rotom y Kyurem.
  - Terapagos no tiene destino. Darmanitan de Galar, Basculin raya blanca, Cramorant y Silvally ya lo tienen (29/11 y 01/12).
  - Las Gigamax y las totémicas no se añaden.
- **Gritos.** Las formas usan el grito de su especie, salvo Mega-Charizard X.
- **Iconos.** Ninguno sale aún de Boundless.
- **Animaciones de ataques y de transformación.** Ninguna está importada todavía.

## Movimientos

**APLAZADAS POR DECISIÓN DEL USUARIO · 02/12/2026.** La primera versión conserva los 275 donantes de Gen V funcionales. Se conserva lo que sigue como referencia para una futura actualización audiovisual. [Decisión](DECISIONS.md#02122026--animaciones-de-movimientos-y-prioridades-de-cierre)

Cruce de los 275 movimientos del inventario del port contra los nombres de Boundless, el NARC de scripts `a/0/6/5` y las huellas de Negro 2 español.

| Estado comprobado | Movimientos |
| --- | ---: |
| Coincide con un script original y se pudieron leer sus dependencias | 24 |
| Índice asociado a un envoltorio con el comando 0x100 de Boundless | 31 |
| Índice asociado a un miembro de datos B2MA | 30 |
| Script candidato con decodificación parcial | 5 |
| Sin enlace a un script en el cruce por nombre e índice | 185 |

`pokemon-inventariar-ataques-boundless.py` recorre los comandos alcanzables del VM estándar. Registra subefectos, partículas con huella, sonidos, fondos, paletas, actores de celda, órdenes de cámara y esperas. El banco `a/0/6/5` tiene 119 miembros con firma B2MA y 113 envoltorios. Los bancos y los comandos indican dependencias candidatas. Faltan los tiempos efectivos en juego, la resolución completa de modelos, texturas y sonidos y el intérprete del formato extendido.

Liofilización coincide con un script original. El envoltorio de Pataleta en 707 apunta a 708 y el de Rueda Aural en 783 apunta a 784. El miembro 706 coincide con el índice de nombre de Psicocolmillo y es el recurso al que apunta el envoltorio 705, que coincide con Cañón Floral. Este cruce no permite atribuir el miembro 706 a Psicocolmillo. Truco Floral figura en el banco de nombres con el índice 870, fuera de los 855 miembros inspeccionados. Los candidatos requieren el despacho real de la versión de Boundless antes de importarlos.

Para reproducir el listado local, ejecutar desde el repositorio del launcher con el inventario y el mapeo generados previamente. El lector de referencia se carga desde el clon independiente de `pokebw2` en el commit `cdfda02c6`.

```powershell
py -B -X utf8 tools/pokemon-inventariar-ataques-boundless.py <copia-v104.nds> <inventario-nitro.jsonl> <mapeo-movimientos.jsonl> <clon-ref-pokebw2> <dependencias-ataques.jsonl>
```

La secuencia visual de megaevolución, los efectos de campos y climas y las dependencias de las transformaciones siguen pendientes de localizar y validar en el motor. Los créditos atribuyen la secuencia visual de MEGA al Deluxe Battle Kit de Lucidious89 y el sonido a PRSFX. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

## Gritos y sonido

Boundless v1.0.4 guarda los archivos de onda en `swan_sound_data.sdat`. Su tabla INFO compacta contiene 2 774 índices lógicos y omite 309 valores a partir de 691. Los 24 bits inferiores señalan directamente la FAT del banco sonoro. El selector ARM9 usa `id+1580` para el intervalo interno 710–1085 y consulta el sexto campo de cada registro de forma. El único registro con una onda propia entre las formas importadas corresponde a Mega-Charizard X.

El importador sigue las ondas 2290–2666 hasta sus SWAR y conserva frecuencia, divisor y PCM8. Cada paquete contiene 376 entradas de especie y una entrada específica de forma, con 376 muestras distintas. Gen5 104 entrega cada muestra al mezclador nativo. Si el banco carece de una onda específica de forma, se consulta la de la especie. Las formas y especies con gritos originales siguen usando la ruta del juego cuando el banco no contiene una muestra aplicable. Los gritos se almacenan en `G5CR`, un miembro de Pokegra dentro del parche. El banco SDAT del port conserva su contenido original.

Los efectos de movimientos, los sonidos de transformación y el sonido específico de MEGA siguen pendientes. [Pruebas de audio](TESTS.md#gritos-de-boundless--gen5-104)

### Revisión de las 24 coincidencias con scripts originales · 29/11/2026 (Claude)

Las 24 entradas «script idéntico al original» de `dependencias-ataques.jsonl` no son animaciones de esos movimientos. Liofilización es un ejemplo: el miembro 573 de Boundless coincide byte a byte con el 573 de Negro 2 español, que pertenece al bloque 560–600 de animaciones de estado, no de ataques. El cruce por número nacional cae en esos miembros. El parámetro `miembros_base_identicos` lo delata, porque incluye todo el intervalo 560–600.

Boundless no guarda sus ataques modernos en el índice nacional de `a/0/6/5`. El despacho real ya está resuelto (01/12/2026): el comando 0x100 de los envoltorios entra por los `extraCommands` del VM, que Boundless apunta a código nativo propio de su ampliación del ARM9. Los miembros B2MA solo se reproducen con ese código, así que se clasifican como ANIMACIÓN INCOMPATIBLE. Estas 24 entradas deben contarse como «animación no disponible», no como «animación propia». Importarlas cambiaría la animación de un ataque por la de un estado. El port mantiene los donantes de Gen V, que el generador elige por tipo, categoría y forma del ataque.

Siguiente paso técnico: leer en los overlays de combate de Boundless (`boundless-ov167.bin` y `boundless-ov168.bin`) la rutina que resuelve el número de animación de un ataque y el intérprete del comando 0x100. Con eso se podrán atribuir los envoltorios 707 → 708 (Pataleta) y 783 → 784 (Rueda Aural).

### Banco instalado en Blanco 2 y Negro 2 · Gen5 105

El inventario acepta `--port "Negro 2" <rom> <parche>` y `--port "Blanco 2" <rom> <parche>`. Añade el estado, la huella y todos los donantes nativos idénticos por identidad canónica e indica cuál elige el selector de Gen5. Excluye el bloque de escena 560–600 del conjunto de donantes de ataque.

| Clasificación del banco instalado | Blanco 2 | Negro 2 |
| --- | ---: | ---: |
| Donante de Gen V con script idéntico | 275 | 275 |
| Animación propia verificada | 0 | 0 |
| Animación propia sin verificar o adaptada | 0 | 0 |
| Animación ausente o de origen indeterminado | 0 | 0 |

Resultado de datos obtenido sobre los parches activos y guardado en `build-pokemon/qa-boundless/cierre-105/animaciones-port.jsonl`. El estado de la animación se registra de forma independiente del efecto de combate. Los 61 índices candidatos en el formato de Boundless corresponden a 31 envoltorios y 30 miembros B2MA en el cruce previo. Falta atribuir cada candidato mediante el despacho del juego. En la megaevolución temporal permanece el aura nativa `0x261`, implementada por Claude. Siguen pendientes la secuencia y el sonido propios de Boundless y la auditoría audiovisual de las demás transformaciones. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)

El paquete alternativo de Eevee Expo se instala en Pokémon Essentials. Para usarlo en el VM de Gen V haría falta traducir el formato y confirmar permisos por recurso con los autores que acredita el paquete. [Essentials V22 Gen 9 Move Animations Pack](https://www.eeveeexpo.com/resources/2048/)

La opción `--b2ma <b2ma.jsonl>` verifica las 119 cabeceras v4 del banco y registra el tamaño, la huella y ocho campos de desplazamiento de cada miembro. Los 113 envoltorios 0x100 forman 113 enlaces distintos a recursos B2MA válidos. Los miembros 606, 680, 754, 812, 835 y 836 carecen de un enlace desde esos envoltorios. Dos controles sintéticos rechazan la cabecera truncada y un desplazamiento que apunta justo fuera del recurso. Queda por resolver el significado de las secciones y seguir el despacho visual desde el movimiento en el juego.

