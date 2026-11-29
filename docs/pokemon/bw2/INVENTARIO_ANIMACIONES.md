# Animaciones y dependencias de Boundless

## Sprites de batalla

La estructura de un grupo combina RGCN, RLCN, RECN, RNAN, RCMN, RAMN y la geometría MCSS de las dos vistas. Las dos paletas del grupo representan la variante normal y variocolor. El análisis conserva los índices y hashes de cada bloque.

En los recursos ampliados, los miembros de geometría `+8` y `+17` tienen una extensión `B2ST` tras el prefijo MCSS de 64 bytes. Contiene un índice de fotogramas y una secuencia de reproducción con pares de índice y duración. Los finales de los fotogramas son relativos al inicio de B2ST. La versión 5 guarda cada plano en LZ11. La versión 6 guarda un plano inicial y comprime cada fotograma con DEFLATE bruto usando como diccionario el plano anterior. El inventario descomprime los planos, comprueba sus tamaños y calcula sus SHA-256.

Nickit, por ejemplo, tiene 11 fotogramas y 12 pasos de frente y 6 fotogramas y 10 pasos de espaldas. El importador de geometría estándar requiere la adaptación de B2ST antes de poder reproducir esos fotogramas en los ports. AnimaEngine describe la ruta Pokegra estándar y sirve de referencia para NCGR, NCLR, NCER, NANR, NMCR y NMAR. Su selector de especies debe ampliarse con las referencias de Boundless y su documentación no define B2ST ni el banco de animaciones de ataques. [AnimaEngine](https://killdawill.github.io/AnimaEngine/)

La comprobación de datos pasó en los **1 366 miembros B2ST**, 1 310 de versión 5 y 56 de versión 6. Se decodificaron **27 812 fotogramas**, de los que 27 351 tienen un plano distinto según su SHA-256. Nickit acumula 72 unidades de duración de frente y 60 de espaldas. Estas unidades pertenecen a los datos de la pista.

La comprobación de cabecera en ARM9, alrededor de `0x0209D090`, contrasta el tamaño del plano con ancho × alto ÷ 2 y limita la pista a 256 pasos y el índice a 256 fotogramas. Se observaron diez resoluciones entre 96 × 96 y 248 × 128. Las vistas máximas pertenecen al bloque 26 205, cuya identidad de forma aún precisa contraste. Para el adaptador del port, las dimensiones y los tiempos se leen de cada vista en `inventario-sprites.jsonl`.

## Movimientos

Cruce de los 275 movimientos del inventario del port contra los nombres de Boundless, el NARC de scripts `a/0/6/5` y las huellas de Negro 2 español.

| Estado del script | Movimientos |
| --- | ---: |
| Distinto del original y con dependencias por resolver | 66 |
| Idéntico byte a byte a un script original | 24 |
| Sin script localizado en el cruce de nombre y banco | 185 |

Liofilización coincide con un script original. Pataleta, Psicocolmillo y Rueda Aural tienen scripts distintos. Truco Floral tiene nombre identificado y su índice queda fuera de ese banco. El cruce no resuelve aún texturas, partículas, sonidos, cámara, duración, ni recursos que el hack cargue mediante código. La columna de resultados describe cada script y se guarda en `mapeo-movimientos.jsonl`.

La secuencia visual de megaevolución, los efectos de campos y climas y las dependencias de las transformaciones siguen pendientes de localizar y validar en el motor. Los créditos atribuyen la secuencia visual de MEGA al Deluxe Battle Kit de Lucidious89 y el sonido a PRSFX. [Créditos de Boundless](https://magickappy.github.io/boundless-black-2/credits/)
