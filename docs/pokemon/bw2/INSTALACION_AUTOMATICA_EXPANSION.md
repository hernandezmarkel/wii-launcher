# Instalación automática de la expansión Gen5

Beta 2 Hotfix 1, 09/12/2026. Código: `pokemon/random/src/expansion_delta.cpp`, `pokemon/random/src/expansion_package.cpp`, `app/pokemon_expansion.cpp`. Commits `2c95289`, `ab3e53a` y `ec945a0` (Erronka Ports) del launcher.

**Estado:** implementado, compilado y comprobado con copias desde la herramienta. La interfaz está compilada y el launcher arranca, pero su flujo no se ha probado de punta a punta: no hay ningún índice publicado. **No se ha subido ni publicado nada.**

## Qué ve el jugador

- **Instalación de Blanco 2 / Negro 2.** La casilla «Instalar también la expansión hasta Gen IX (opcional, recomendada)» está marcada por defecto. Si sigue marcada, cuando el port termina de instalarse se consulta el índice y se instala el paquete ofrecido.
- **Instalación → Expansión hasta Gen IX.** La tarjeta muestra:
  - el estado, la versión instalada y las novedades del paquete;
  - los botones **Instalar expansión**, **Actualizar expansión** o **Reparar expansión**, y **Buscar actualizaciones**;
  - una confirmación con el tamaño de la descarga;
  - el progreso por fases (descarga, huella, reconstrucción y activación) y un botón para cancelar.
- **Instalar solas las actualizaciones recomendadas u obligatorias** (casilla, preferencia `pokemon.expansionAuto`, apagada por defecto). Con ella marcada, al consultar el índice se instalan esas actualizaciones sin preguntar. La primera instalación y las opcionales siempre las decide el jugador. Sin marcar, se avisa y se espera al botón.
- **Instalación original o con expansión.** La casilla de la instalación permite elegir el juego original; la expansión se puede instalar después desde esta tarjeta.
- **Opciones avanzadas de la expansión** (plegable). Aquí sigue la activación manual de un `.g5rp` y la importación de recursos de Boundless desde la ROM del jugador.
- **Creador de Randomlockes.** Si la expansión no está instalada, el botón **Instalar la expansión** lleva a Instalación y lanza la consulta.

## Licencias: qué se distribuye y qué no

Un `expansion.g5rp` contiene archivos NARC enteros. En ellos se mezclan los datos del cartucho con los nuevos. Por eso el paquete descargable es una **receta G5RD**, no el `.g5rp`.

La receta tiene dos tipos de operación:

- «copia N bytes de tu ROM desde la posición P»;
- «añade estos bytes».

El launcher la reconstruye con la ROM que el jugador ya tiene y comprueba el tamaño y el SHA-256 del resultado. Con otra ROM (otra edición, idioma o revisión) la huella no coincide y no se activa nada.

Medido con 139b en Negro 2:

| Contenido | Bytes |
|---|---|
| Salida reconstruida | 49 111 812 |
| Copiado de la ROM del jugador | 23 978 445 |
| Propio de la receta | 25 133 367 |

Reparto de los bytes propios por archivo (`delta_stats.py` del scratchpad):

| Archivo | Bytes | % |
|---|---|---|
| `a/0/0/4` (gráficos de combate de los Pokémon) | 24 001 567 | 95,5 |
| `a/0/0/7` | 499 373 | 2,0 |
| `a/0/0/2` | 391 836 | 1,6 |
| Resto | Menos de 100 KB por archivo | |
| Cabecera, ARM9 y FAT | 5 KB | |

`a/0/0/4` pasa de 8,26 MB y 15 065 miembros a 32,56 MB y 29 760 miembros. Los gráficos originales se copian de la ROM. Lo propio son los gráficos nuevos de especies. Blanco 2 da cifras equivalentes (25 151 268 bytes propios).

Lo que la receta sí contiene es material de terceros. No es del cartucho, pero tampoco es nuestro:

- los gráficos nuevos de las especies, que salen de los recursos de Boundless y de juegos posteriores de Nintendo / Game Freak (ver [CREDITOS_SPRITES](CREDITOS_SPRITES.md));
- los textos y datos de los movimientos, habilidades y objetos nuevos.

Las tablas auxiliares (`.objetos`, `.habilidades`, `.paletas`) son pequeñas y propias del proyecto.

**Conclusión: no hay datos del cartucho, pero publicar la receta sigue siendo distribuir recursos de terceros.** Decidirlo corresponde a Markel. No se ha alojado nada, ni en público ni en privado. Las alternativas que respetan las licencias son:

1. no publicar los paquetes y mantener la activación manual con un paquete que el jugador prepare;
2. publicar solo lo propio y que el gráfico salga de la ROM de Boundless del jugador, como ya hace «Seleccionar ROM de Boundless». Esto no sería automático del todo.

### Inventario de procedencia (139b, Negro 2, 09/12/2026)

Medido con `inventario.py` (scratchpad `inv/`): se aplica el parche a la ROM base y se compara cada miembro nuevo o cambiado de los NARC con la ROM base y con la ROM de Boundless Black 2 v1.0.4.

| Origen | Miembros | MB | Qué es |
|---|---|---|---|
| Cartucho (ya en la ROM del jugador) | 5 388 | 0,38 | Se copia de la ROM; no es material de la receta |
| Boundless, byte a byte | 9 515 | 3,98 | Sobre todo `a/0/0/4` (3,18 MB) y `a/0/0/7` (0,62 MB) |
| Otros | 5 332 | 20,98 | `a/0/0/4` 19,79 MB: sprites animados reempaquetados desde Boundless (no coinciden byte a byte porque se reempaquetan los planos), sprites de PokeAPI/Smogon convertidos y Alcremie de Añil. El resto (1,2 MB) son textos, datos, iconos y tablas |

Clasificación de los gráficos:

| Grupo | Contenido | Licencia | ¿Redistribuible? |
|---|---|---|---|
| Propio | Iconos de megapiedras, tablas `.objetos` / `.habilidades` / `.paletas`, textos y datos de movimientos y habilidades | Del proyecto | Sí |
| Boundless | Sprites animados de las especies nuevas y formas, megas de Leyendas Z-A | Atribuidos en sus créditos a Caruban, Lucidious89, Smogon y otros; sin licencia de redistribución publicada | **No confirmado** |
| Comunidad Smogon (vía PokeAPI/sprites) | Sprites estáticos 650–1025 | `NOASSERTION`; el proyecto X/Y pide uso no comercial con atribución | **No confirmado** |
| Juegos oficiales | Diseños de especies, gritos (vía PokéAPI en Boundless) | Nintendo / Game Freak / The Pokémon Company | No |
| Otros proyectos | Alcremie y Confites (Añil); icono Hada (smogon/sprites, pide consultar) | Sin permiso | No |
| Con permiso expreso | Ninguno | | |

**Separación posible.** La receta se puede partir en una parte de datos propia (unos 1,2 MB) que sí podría publicarse, y una parte gráfica que el launcher genera en el equipo del jugador a partir de su ROM de Boundless (ya existe «Seleccionar ROM de Boundless» y `pokemon-animar-expansion.ps1`) y de las descargas locales de PokeAPI (como ya hace el generador). Los sprites animados no empeoran: salen de la misma fuente. El coste es que el jugador necesita su copia de Boundless para la parte gráfica. No está implementado: depende de la decisión de Markel y no bloquea el hotfix. **No se ha publicado ninguna receta ni se ha usado alojamiento privado.**

## Formatos

### Receta G5RD v1 (`expansion_delta.h`)

| Campo | Tamaño |
|---|---|
| `"G5RD"` | 4 |
| versión (1) y 3 bytes a cero | 4 |
| código de juego de la base | 4 |
| CRC32 de la base | 4 |
| tamaño de la salida (u64 LE) | 8 |
| SHA-256 de la salida | 32 |
| Operaciones hasta FIN: `0x01 COPY varint pos, varint len`, `0x02 ADD varint len, bytes`, `0x00 FIN` | variable |

El codificador indexa la base en bloques de 64 bytes alineados, sin contar los de relleno. Prueba cada posición del destino y extiende las coincidencias hacia delante y hacia atrás. Tarda unos 20 s por edición.

**Actualización diferencial.** Si la base es un `expansion.g5rp` (empieza por `G5RP`), el código de juego queda como `G5RP` y el CRC32 debe coincidir con la expansión instalada. De 139 a 139b la diferencial ocupa **11 454 bytes**, frente a 25 MB de la receta completa.

### Índice firmado

El índice es `expansion-index.json` y su firma va en `expansion-index.json.sig`. Se firma con ECDSA P-256 y la misma clave anclada que el updater (`upd::public_key_hex`). El índice ocupa como máximo 256 KB.

```json
{
 "format": 1, "app": "wii-launcher-expansion", "published": "2026-12-08",
 "packages": [{
   "id": "gen5-expansion-b2-139b", "version": "1.0 Beta 2 Hotfix 1", "serial": 140, "date": "2026-12-08",
   "edition": "pokemon-black-2", "gameCode": "IRES", "romCrc32": "06CE7DD3",
   "minLauncher": "1.0.0-beta.2", "minCapacity": 116,
   "kind": "optional | recommended | required | incompatible",
   "supersedes": ["gen5-expansion-b2-139"], "changelog": ["…"],
   "itemsSha256": "…",
   "files": {"receta": {"url","size","sha256"}, "objetos": {…}, "habilidades": {…}, "paletas": {…}},
   "output": {"size": 49111812, "sha256": "…"},
   "diferenciales": [{"desde": "<sha256 del expansion.g5rp instalado>", "receta": {…}}]
 }],
 "known": [{"id": "paquete 139", "edition": "…", "itemsSha256": "…", "obsolete": true, "note": "…"}]
}
```

- Las URL tienen que ser `https://`, o `http://127.0.0.1:` en las builds de prueba. El launcher además solo descarga de los orígenes que permite el updater (GitHub).
- Cada archivo ocupa como máximo 128 MB.
- La ruta por defecto es el recurso `expansion-index.json` de la Release `gen5-expansion` del repositorio del updater. La preferencia `pokemon.expansionIndex` permite usar otro índice en pruebas. **Esa Release no existe todavía.**
- La herramienta solo genera una entrada (`expansion-package`). Componer el índice y firmarlo con la clave real es trabajo de publicación.

## Flujo de instalación (`install_expansion_package`)

1. Se comprueba que el CRC32 de la ROM es el del paquete.
2. Si el SHA-256 de la expansión activa coincide con una entrada `diferenciales`, se usa la receta diferencial con la expansión instalada como base.
3. Antes de descargar nada se comprueba el espacio libre: lo que falta por bajar, dos veces la salida y las tablas (carpeta temporal y generación nueva) y 64 MB de margen. Si no cabe, el error dice cuántos MB hacen falta y cuántos hay; lo ya descargado se conserva.
4. Se descargan la receta y las tres tablas a `%LOCALAPPDATA%\WiiLauncher\pokemon\descargas-expansion\<id>`:
   - hasta tres intentos por archivo, con esperas de 4 y 6 s cancelables; un archivo dañado se borra y el siguiente intento empieza de cero;
   - la descarga es reanudable (`.part` y la cabecera Range);
   - se comprueban el tamaño y el SHA-256 de cada archivo;
   - lo que ya está descargado y verificado no se vuelve a bajar.
5. Se reconstruye la expansión en memoria y se comprueban el tamaño y el SHA-256 de la salida.
6. Se prepara la carpeta temporal `preparado/` con los cuatro archivos y se vuelve a comprobar la huella.
7. Se activa con `activate_expansion_items(rom, activa, preparado, replace=true)`:
   - comprueba la edición, las colisiones de objetos de la historia y que el paquete esté completo;
   - lo publica como **generación nueva** (`boundless-<huella>`) y cambia la referencia `boundless.activa` con un renombrado;
   - las generaciones anteriores y los archivos de la raíz se conservan.
8. Se comprueba la expansión activa y se escribe `paquete-automatico.json` (id, serie, versión y huellas). Después se borra la carpeta de descargas.

Si se cancela o algo falla antes del paso 7, la expansión anterior sigue activa.

## Estados y tipos de actualización

| Estado | Cuándo |
|---|---|
| Sin paquete | No hay paquete para el código de juego y el CRC32 de esa ROM |
| No instalada | Hay paquete y no hay expansión activa |
| Al día | La expansión activa es la del paquete, por el registro o por la huella |
| Actualización | La activa es un paquete conocido más antiguo. Se muestra el tipo: opcional, recomendada u obligatoria |
| Paquete con problema | La tabla de objetos activa tiene colisiones con objetos de la historia (anterior a 139b), o la huella está marcada `obsolete` en `known` |
| Desconocida | Activada a mano y no reconocida. Se ofrece sustituirla y la anterior se conserva |
| Incompatible | El paquete pide más capacidad de Gen5 o un launcher más nuevo |

Las entradas de tipo `incompatible` nunca se ofrecen.

## Partidas y catálogos históricos

- Las Randomlockes llevan su propio `run.g5rp` y `objetos.bin`, y nunca leen la expansión activa. Cambiar el paquete no reinterpreta ningún objeto de una partida existente.
- Las partidas normales no usan la expansión.
- Para las Randomlockes antiguas con la Floettita está **Reparar el Mapa**, que es opcional ([MIGRACION_MOVIMIENTOS_ENTRENADORES](MIGRACION_MOVIMIENTOS_ENTRENADORES.md#reparar-el-mapa)).
- Los catálogos anteriores se quedan en su carpeta de generación y en la raíz de la edición. No se borra nada.

## Comprobaciones hechas con copias

Las pruebas se hicieron en `build-hotfix/qa-expansion`, con la herramienta `wl_pokemon_rand`, una clave de prueba y la ROM de la caché de QA:

| Caso | Resultado |
|---|---|
| Receta 139b B2 y W2: reconstrucción | SHA idéntico al `.g5rp` original (79d60da6… y 4de00d2b…) |
| B2 sin expansión → instalar → estado | Instalada; «al día»; marcador escrito |
| W2 sin expansión → instalar → estado | Instalada; «al día» |
| Copia de la expansión anterior a 139 de este PC | «Paquete con problema» (siete objetos); instalada 139b como generación nueva; raíz conservada |
| 139 colocado a mano → actualizar | Detectado como 139; **actualización diferencial** de 11 KB; resultado idéntico a 139b |
| Intentar activar 139 por el flujo automático | Rechazado por la colisión del Bloc amigos |
| ROM de W2 con edición B2 | «Sin paquete» |
| Capacidad 110 o launcher 1.0.0-beta.1 | «Incompatible», con el motivo |
| Índice modificado tras firmar | Rechazado: «no tiene una firma válida» |
| Receta con un byte cambiado | Rechazada por SHA-256; nada activado ni escrito en la edición |
| Descarga interrumpida (10 MB en `.part`) | Reanudada e instalada |

## Pendiente

Hecho en Erronka Ports (commit `ec945a0`): comprobación previa de espacio, reintentos limitados con espera cancelable y la preferencia de actualización automática. Compilado y con CTest en verde; el flujo de la interfaz con un índice servido sigue sin probarse de punta a punta.

- Decisión de Markel sobre si se publican las recetas y dónde ([Licencias](#licencias-qué-se-distribuye-y-qué-no)).
- Probar la interfaz con un índice servido desde una build de prueba (`WL_UPDATER_TESTING`), con cancelación y reintento.
- Beta testers: instalación limpia con la casilla marcada en un PC sin expansión.
