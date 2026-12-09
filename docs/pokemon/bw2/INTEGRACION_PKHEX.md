# Editor de partidas «PKHeX» integrado en Erronka Ports

Estado (09/12/2026): **implementado, compilado y comprobado técnicamente en copias; pendiente de beta testing de jugabilidad.**
Rama local `claude-markel/editor-partidas` (desde `claude-markel/pokemon-bw2-randomizer`). Sin push, merge, etiqueta ni release.

## Qué es

Una sección **PKHeX** dentro de Pokémon (junto a Inicio, Biblioteca, Apariencia, Partidas y Perfil) y un botón
**«Editar con PKHeX»** en la ficha de cada partida activa de Blanco 2 / Negro 2. Edita partidas originales y
Randomlockes (también las de la expansión 139b) dentro de `erronka-ports.exe`: no hay `PKHeX.exe`, ni .NET, ni hay
que buscar `save.bin`. También abre un guardado externo («Abrir guardado externo…»); si junto al archivo hay una
carpeta `random/` con `run.json` y `run.g5rp`, usa el catálogo de esa Randomlocke.

Pestañas: Equipo · Cajas del PC · Editor Pokémon · Objetos · Entrenador · Pokédex · Herramientas · Copias de seguridad.

## Licencia y referencia de PKHeX

- PKHeX es GPL-3.0. **No se ha copiado ni enlazado código de PKHeX.** Se usó solo como referencia de lectura del
  formato, fijada en la versión `26.12.02`, commit `2a98ea6c4effad00c8db8100ebc4505e0fa2ae34`
  (`SAV5B2W2.cs`, `SAV5.cs`, `PK5.cs`, `SaveBlockAccessor5B2W2.cs`, `BlockInfoNDS.cs`).
- La fuente estructural principal es la descompilación `ref-pokebw2` (`poke_party.h`, `save/*.h`,
  `pokedex_savedata.h`) y el propio runtime Gen5 (formatos G5D1, G5C1, G5AB, G5IT, G5RX).
- Opciones estudiadas: A) lanzar PKHeX.exe aparte (rechazada: segundo programa, .NET, y separar procesos no quita
  obligaciones si se distribuye); B) incrustar PKHeX.Core (obligaría a GPL-3.0 en todo el exe y a llevar .NET);
  C) reimplementación propia en C++ del formato; D) C con diseño de adaptadores para otros ports.
  **Elegida C/D.** La licencia de Erronka Ports no cambia. Si algún día se quisiera reutilizar código de PKHeX,
  es una decisión de Markel (implica GPL-3.0).

## Arquitectura

```
app/pokemon_pkhex.cpp           UI (ImGui) de la sección y sus 8 pestañas
pokemon/savedit/                biblioteca wl_pokemon_savedit (C++20, sin dependencias nuevas)
  sav5.{h,cpp}                  guardado B2/N2: bancos, 74 bloques, CRC16, G5D1/G5C1, reconstrucción mínima
  pk5.{h,cpp}                   registro PK5 136/220 B, cifrado, palabra ampliada 0x4735xxxx
  catalog.{h,cpp}               catálogo DE CADA PARTIDA: ROM de la instalación + run.g5rp + tablas de la partida
  editor.{h,cpp}                Session (edición en memoria, deshacer, guardar), bolsa, entrenador, Pokédex,
                                validación, copias, escritura atómica, detección del juego, importar/exportar
tools/wl_pokemon_savedit.cpp    herramienta de QA (info, selftest en copias, running)
```

`Sav5`/`Pk5` son el adaptador de B2/N2. La UI solo habla con `Session`; otro port (B/N, DPPt) necesitaría su propio
par de clases y catálogo, sin tocar la UI más que para registrarlo. No se ha implementado ninguno más.

### Catálogo dinámico por partida

`load_catalog` lee la ROM base de la instalación (`<caché>/rom.nds`), aplica el parche `random/run.g5rp` de la
partida y lee sus `objetos.bin` (G5IT), `habilidades.bin` (G5AB) y `extras.bin` (G5RX). Así una Randomlocke anterior
a 139b se interpreta con sus propios datos (no se migra) y **nunca** con el catálogo más reciente del launcher.
De ahí salen especies (nativas 1–649 + expansión 756…límite), filas personales (estadísticas base aleatorias,
tipos, habilidades con byte alto), formas, movimientos (tipo, categoría, potencia, precisión, PP, descripción),
habilidades, objetos con su bolsillo real (los alias >638 heredan el del donante), megapiedras (G5IT tipo 0x50) y
el Caramelo Infinito. Se carga en segundo plano y se reutiliza mientras el launcher esté abierto.

### Flujo de guardado (lo que garantiza no perder datos)

1. Abrir lee el archivo **una vez** y no escribe nada (SHA-256 igual comprobado).
2. Todo se edita en memoria; «Deshacer» (64 pasos), «Descartar» y la lista legible de cambios pendientes.
3. Al pulsar **Guardar**: juego cerrado (operación «Jugar» del launcher o proceso `--runtime gen5 … run` /
   `gen5*.exe run`; nunca se fuerza el cierre) → el archivo en disco sigue siendo el que se abrió (SHA-256) →
   imagen nueva con solo los bloques tocados, CRC de bloque, espejo de la tabla, CRC de la tabla y resellado de
   G5D1/G5C1 → validación de la imagen (se recarga, mismo banco activo, solo cambian los bloques esperados, cada
   Pokémon modificado supera su checksum y su especie existe) → espacio libre (8 MB) → **copia** del guardado actual
   en `copias-pkhex/save-AAAAMMDD-HHMMSS.bin` (+ `.sha256`) → segunda comprobación del juego → temporal +
   `FlushFileBuffers` + relectura → `MoveFileEx(REPLACE_EXISTING|WRITE_THROUGH)` → relectura final.
4. Si algo falla, el original queda intacto. Sin cambios no se escribe nada (mismo SHA-256).
5. «Copias de seguridad» lista y restaura copias (valida la copia y su huella, respalda el estado actual y sustituye
   de forma atómica). Las copias nunca se borran solas.

Se conservan intactos: bloques no tocados, el otro banco cuando no era igual al activo, zonas fuera de los bancos,
datos de la Randomlocke (`random/`), encuentros dinámicos, Coliseo, semillas, parches y metadatos. El editor no
ejecuta el randomizador, no regenera las cajas de huevos ni los entrenadores y no cambia tablas globales.

## Qué se puede editar

- **Pokémon:** especie, forma (las de combate no se pueden elegir; las megas permanentes sí), mote, sexo, nivel y
  experiencia, naturaleza y menta, habilidad (cualquiera del catálogo; individual, con byte alto si la partida usa
  G5AB), marca de habilidad oculta, objeto, amistad o ciclos de huevo, idioma, variocolor (cambia solo los 16 bits
  altos del PID), huevo, Pokérus, IV/EV con estadísticas calculadas con las bases de la partida, 4 movimientos con
  tipo/categoría/potencia/precisión/PP/descripción, PP y Más PP, entrenador original, TID/SID, lugar, nivel y
  fecha de encuentro, huevo, ball, juego de origen y encuentro fatídico. Los campos no editados (cintas, concursos,
  bytes desconocidos) se conservan byte a byte.
- **Equipo y cajas:** mover, intercambiar (también arrastrando), copiar, pegar, clonar, borrar, crear (también
  huevos), subir en el equipo; búsqueda por especie/mote, tipo, habilidad, objeto, variocolor y huevo. Máximo 6 en
  el equipo y siempre uno que no sea huevo. La conversión PC↔equipo rellena los datos de combate y usa el correo
  vacío de un miembro actual. Nunca se borra un Pokémon por ser ilegal; un registro dañado se conserva y no se edita.
- **Bolsa:** los cinco bolsillos, cantidades, añadir (solo objetos de ese bolsillo según el catálogo), quitar,
  descripciones. Objetos clave solo con la casilla avanzada. El Caramelo Infinito no se puede quitar ni cambiar
  (si faltara, el runtime lo volvería a dar y rellenaría las cajas de huevos). Límites reales: 999, MT/MO 1.
- **Entrenador:** nombre, dinero (≤9.999.999), PB (≤9999), tiempo de juego. TID, SID, sexo y medallas solo en
  avanzado, con aviso; las medallas no cambian el progreso.
- **Pokédex:** visto/capturado de todas las especies del catálogo, también las posteriores a la 649 (registro
  ampliado G5D1, filas de especie, de forma base y de formas alternativas). Formas nativas, variocolor e idiomas
  se conservan como estén.
- **Herramientas:** validar todo, importar Showdown, copiar el equipo como Showdown, exportar una caja (`.ekbox`),
  curar el equipo.
- **Importar/exportar un Pokémon:** `.ekpk5` (JSON versionado sin pérdidas: registro completo, catálogo de origen,
  nombres para avisar si los IDs significan otra cosa en la partida de destino), `.pk5` estándar (solo si todo cabe
  en B2/N2 originales; si no, explica qué se perdería) y Showdown (nombres en español de la partida). Exportar
  nunca sobrescribe sin la confirmación del diálogo de Windows; importar carga el Pokémon en el editor y solo se
  aplica con «Aplicar cambios».

## Validación

- **Modo original** (partida sin Randomlocke) y **modo Randomlocke/Expansión**.
- Tres niveles: A) no legal en los juegos oficiales (informativo; en una Randomlocke se marca como válido para
  ella); B) válido para esta Randomlocke; C) problema técnico (especie/movimiento/objeto/habilidad inexistente,
  forma de combate, PP por encima del máximo, movimiento repetido, sin movimientos…). C exige marcar «Entiendo el
  riesgo». No hay restricciones antitrampas ni nada pensado para servicios de Nintendo.

## Limitaciones conocidas (pendientes)

- Pokédex: no se editan los bits nativos de formas, variocolor ni idiomas (se conservan).
- Cintas: se conservan pero no hay editor de cintas.
- Lugar de encuentro y juego de origen se editan por ID (sin lista de nombres).
- Showdown solo reconoce nombres en español.
- No hay sprites en la UI (texto).
- No se ha probado una partida `wl-rand-gen5-11` con cajas de huevos y Caramelo Infinito reales (no había ninguna en
  este PC): el código respeta G5RX, pero falta comprobarlo en beta.
- No había ningún guardado original de Negro 2 en este PC: el modo original se comprobó con Blanco 2.

Ver también [FORMATO_GUARDADO_EXPANDIDO](FORMATO_GUARDADO_EXPANDIDO.md) y [QA_EDITOR_PARTIDAS](QA_EDITOR_PARTIDAS.md).
