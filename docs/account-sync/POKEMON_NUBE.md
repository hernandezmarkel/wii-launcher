# Cuentas de Erronka Ports y nube de partidas de Pokémon

Estado a 10/12/2026, rama `claude-markel/cuentas-nube` (sin publicar ni fusionar).

## 1. Qué dejó hecho ChatGPT/Codex

Codex construyó el sistema de cuentas el 24/11/2026 en la rama `codex/account-cloud-sync` (worktree
`wii-launcher-account-sync`). Esa historia ya estaba dentro de `claude-markel/hotfix-2` y `claude-markel/editor-partidas`.

| Pieza | Estado que encontré | Qué se ha hecho con ella |
| --- | --- | --- |
| `account/src/auth.cpp`: registro, inicio de sesión, renovación, cierre, recuperación por código, alias | Funcionaba contra Supabase local | Reutilizado. Añadido: recuperación con el **enlace** del correo (la plantilla por defecto del plan gratuito no trae código), reenviar la confirmación, errores en español, URL y clave publicable integrables al compilar |
| `vault_win.cpp`: sesión cifrada con DPAPI y ligada al origen | Funcionaba | Reutilizado sin cambios |
| `service.cpp`: hilo de cuenta, renovación del token 60 s antes de caducar, reanudar al abrir | Funcionaba | Reutilizado; expone la sesión a la nube de Pokémon y marca «confirma tu correo» |
| `cloud.cpp`, `queue_win.cpp`: revisiones con CAS, cola persistente, conflictos que conservan las dos copias | Solo para MP9/Wii Party | Ampliado a Pokémon (`push_v2`, blobs, historial, poda, fichas de partida) |
| `save_win.cpp`, `location_win.cpp`: NAND por cuenta de MP9/Wii Party | Funcionaba | Sin cambios |
| Migraciones `20261124000100..300` | Probadas en local | Sin cambios; la nueva migración es incremental |
| «Copias y nube» de Pokémon | Solo demostración | Sustituida por la pestaña real (la demo sigue en el modo de desarrollo) |
| Proyecto Supabase real | **No existía**: solo un Supabase local en Docker y una URL de ejemplo | Pendiente: hace falta que lo crees o me des acceso (sección 6) |

## 2. Diseño

- **Cuenta común** a todos los juegos de Erronka Ports. Sin cuenta se juega igual; la cuenta solo hace falta para la nube.
- **Identificador permanente**: al vincular una partida se le asigna un UUID que viaja con ella a cualquier PC.
- **Qué se sube** (paquete `WLPZ`, zlib): `save.bin` (con lo editado con PKHeX), `firmware.bin`, `random/run.json` (semilla,
  configuración, edición, versión del algoritmo y del catálogo, huellas, migraciones aplicadas), las tablas propias de la
  partida (`encuentros.bin` con el estado de encuentros dinámicos, `habilidades.bin`, `objetos.bin`, `iconos.bin`), el
  registro de migraciones y una ficha `partida.json` (nombre, modo, edición, icono, color, expansión, configuración).
- **Qué no se sube**: la ROM, ejecutables, compiladores, la expansión ni ningún recurso de terceros. El `run.g5rp` de una
  Randomlocke (10–52 MB, datos de la ROM y gráficos de la expansión) **no se sube**: se sube una **receta G5RR** de 200–550 KB
  que lo rehace exacto a partir de la ROM y la expansión del otro PC, con SHA-256 comprobado. Nunca se vuelve a generar la
  Randomlocke con otra versión del generador: si falta la base exacta, se avisa y no se activa nada.
- **Cuándo se sincroniza**: al guardar en el juego (se vigila `save.bin` y se espera a que lleve 8 s quieto y sin
  `save.bin.tmp`), al cerrar el juego, tras guardar con PKHeX, al iniciar sesión, antes de jugar («Continuar partida»
  comprueba la nube primero), al recuperar la conexión (reintentos de 15 s a 5 min) y con «Sincronizar ahora».
- **Seguridad de los datos**: revisiones encadenadas con padre, huellas SHA-256, cola persistente en disco, CAS en el
  servidor, escrituras atómicas, cambio de carpeta con diario (si el launcher se cierra a medias, al abrir se termina o se
  deshace), copia completa antes de vincular y antes de sustituir una partida (`<edición>\.respaldos-nube`). Una subida
  solo cuenta como hecha cuando el servidor confirma la revisión como la última.
- **Conflictos**: nunca se decide por fecha. Si los dos PC avanzaron, la nube guarda las dos revisiones y el jugador
  elige «Seguir con la de este PC» o «Seguir con la del otro PC»; la otra queda en el historial (y la local, además, en
  `.respaldos-nube`).
- **Partidas existentes** (los 4 probadores): el launcher las muestra como «Solo en este PC». «Vincular a mi cuenta» pide
  confirmación, copia la carpeta entera, sube y **comprueba la ida y vuelta**: descarga lo subido, rehace el `run.g5rp`
  y compara todo byte a byte con la partida local. La partida no se modifica.
- **Varias cuentas en un PC**: los vínculos se guardan por cuenta. Una partida vinculada a otra cuenta aparece como tal y
  no se sincroniza con la tuya. Al cambiar de cuenta no se muestra nada de la anterior.
- **Plan gratuito**: la receta se guarda una sola vez (por contenido); cada revisión ocupa ~150–400 KB; se conservan las
  30 últimas por partida (más las puntas de rama de un conflicto) y la cuota es de 256 MB por cuenta.

## 3. Supabase

Migración nueva `supabase/migrations/20261210000100_pokemon_cloud_saves.sql` (incremental, no borra nada):

- `account_save_revisions` admite `game_id = 'pokemon'` (con `slot_id` UUID), `data_sha256` y `pruned_at`.
- `account_save_blobs` (recetas por contenido) y `account_pokemon_games` (lista de partidas de la cuenta, límite 200 por
  disparador).
- RLS: cada tabla solo deja leer y escribir filas propias; columnas concedidas una a una.
- Storage: bucket privado `wiiports-saves`; rutas `<uid>/pokemon/<partida>/<revisión>` y `<uid>/blobs/<sha256>`; borrar solo
  objetos propios de revisiones podadas.
- Funciones: `account_commit_save_v2` (CAS y conflictos), `account_register_blob` (comprueba que el objeto existe y la
  cuota), `account_prune_saves`, `account_save_usage`.

## 4. Pruebas

Locales (sin red, `wl_pokemon_cloud_tests`): paquete y ficha, paquete alterado rechazado, receta exacta de las tres
Randomlockes reales (B2 con expansión 51 MB → 309 KB, B2 9,9 MB → 555 KB, W2 30 MB → 225 KB), escritura verificada, cambio
de carpeta con diario y recuperación de un cierre a medias.

Contra **Supabase local** (Docker, `wl_pokemon_cloud_tests --live` y `wl_account_tests --live`), con copias de las
partidas reales de Negro 2 y Blanco 2 en carpetas temporales:

1. Vincular 4 partidas (3 Randomlockes y la aventura normal de Blanco 2) con copia previa y comprobación de ida y vuelta.
2. Instalación limpia en un segundo «PC» aislado: iniciar sesión, ver las 4 partidas y recuperarlas idénticas byte a
   byte (incluido el `run.g5rp` rehecho).
3. Avance en un PC (guardado con sumas de control correctas, como el juego y PKHeX) → sube solo → «Continuar» en el otro lo
   descarga antes de abrir.
4. Conflicto con las dos resoluciones.
5. Sesión persistente al reabrir, renovación del token, cambio de cuenta (la otra cuenta no ve ni vincula nada).
6. Seguridad entre cuentas por HTTP: otra cuenta no lee filas ni objetos, no sobrescribe ni borra; sin sesión no se lee nada.
7. Corte de conexión (parando el contenedor de la API): se juega igual, la copia espera en la cola y sube al volver.
8. Recuperación de contraseña con el enlace del correo (plantilla por defecto) y registro, login y logout.
9. Al final se comprueba que las partidas reales siguen byte a byte iguales.

Todas pasan. **Ninguna prueba se ha hecho todavía contra el proyecto Supabase real** (no existe aún).

Cómo repetirlas (desde `build-cuentas`, con el Supabase local arrancado):

```powershell
.\wl_pokemon_cloud_tests.exe
$env:WL_SUPABASE_URL="http://127.0.0.1:54321"; $env:WL_SUPABASE_PUBLISHABLE_KEY="<clave publicable local>"
$env:WL_TEST_KONG_CONTAINER="supabase_kong_wiiports_account_local"; .\wl_pokemon_cloud_tests.exe --live
```

Contra el proyecto real: las mismas, con su URL y clave y `WL_TEST_ALLOW_REMOTE=1` (crea cuentas sintéticas; requiere la
confirmación de correo desactivada mientras se prueba).

## 5. Probar en dos PC físicos

1. En los dos PC: instala la beta y el port de la misma edición con **la misma ROM** (mismo idioma y revisión). Si la
   Randomlocke usa la expansión o Boundless, instala la misma versión en los dos.
2. PC 1: Ajustes del launcher → Cuenta → crea la cuenta (confirma el correo) e inicia sesión.
3. PC 1: Pokémon → Partidas → Vista «Copias y nube» → «Vincular a mi cuenta» en la Randomlocke → espera «Partida vinculada y
   comprobada».
4. PC 1: juega, guarda en el juego y cierra. La partida pasa a «Sincronizada» con la hora.
5. PC 2: inicia sesión con la misma cuenta → «Copias y nube» → «Partidas en tu cuenta» → «Descargar a este PC».
6. PC 2: la partida aparece en la lista (activa si el hueco de la edición está libre). «Continuar partida» y comprueba que
   estás donde lo dejaste.
7. Para el conflicto: sin conexión en un PC, avanza en los dos, vuelve a conectar y «Continuar»: el launcher pide elegir.

## 6. Lo que falta para usarlo de verdad

1. **Proyecto Supabase real**: crearlo en el plan gratuito (o darme acceso con el conector de Supabase) y aplicar las
   cuatro migraciones de `supabase/migrations` en orden. No hay que crear el bucket a mano: lo crea la migración de Codex.
2. Pasarme la **URL** (`https://<ref>.supabase.co`) y la **clave publicable** (`sb_publishable_…`). Nunca la secreta. Se
   compilan con `-DWL_SUPABASE_URL=… -DWL_SUPABASE_PUBLISHABLE_KEY=…`.
3. **Correo**: sin SMTP propio, Supabase solo envía correos a los miembros del equipo del proyecto y 2 por hora. Para los 4
   probadores: añadirlos como miembros, o configurar un SMTP gratuito (p. ej. Resend o Brevo), o desactivar la confirmación de
   correo mientras dure la beta.
4. Repetir las pruebas `--live` contra el proyecto real.

## 7. Limitaciones conocidas

- El otro PC necesita la misma ROM y, si se usó, la misma expansión o Boundless: sin ellas la Randomlocke no se puede rehacer
  y se avisa (no se sustituye por otra). Las recetas con más de 8 MB de datos propios se rechazan (indicaría que la expansión
  no está instalada).
- Las dos carpetas de Negro 2 `random-1796732557` y `random-1796741503` de este PC no están en `slots.json`; la interfaz
  solo muestra las partidas de la lista.
- Si el editor PKHeX tiene una partida abierta con cambios sin guardar y se descarga otra versión de esa partida, el editor
  se negará a guardar (protección propia del editor); no se corrompe nada, pero esos cambios se pierden.
- La nube no sustituye una partida mientras su edición está abierta; la descarga se pospone hasta cerrar el juego.
- Proyecto gratuito: se pausa tras una semana sin uso (se reactiva desde el panel).
- Dualocke, ruleta, amigos e invitaciones quedan fuera de este trabajo.
