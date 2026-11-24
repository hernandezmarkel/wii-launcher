# Decisiones

## D01. Módulo independiente en el launcher

Separar los modelos de Pokémon de los manifiestos e instaladores Wii. Reutilizar SDL, ImGui, preferencias y el parser JSON existente. La biblioteca del módulo ofrecerá tipos consumibles sin SDL por el adapter y las pruebas.

## D02. Recursos originales

Crear ilustraciones pixeladas y sonidos de interfaz propios. Los nombres de las ediciones sirven para identificarlas. El repositorio recibe únicamente código y Markdown, sin volcados, guardados ni recursos del juego.

## D03. Demostración local separada

Compilar la demostración de interfaz mediante una opción explícita y mantenerla apagada por defecto. El contrato de producción parte de capacidades no disponibles hasta que exista un proveedor verificado.

## D04. Apoyo a QA

Skill oficial screenshot instalada desde openai/skills@49f948faa9258a0c61caceaf225e179651397431. El script Windows usa System.Drawing y escritura local. Sin ejecución durante instalación. Para QA, preferir las capturas del propio launcher.

## D05. Base del port: Gen5 Recomp a0ede91 (Claude)

Se usa `danicenador/gen5-recomp` en `a0ede91dc62dd8c6d94fab81938e0214306e3d6f`, el SHA que fijó Sol, que coincidía con `master` el 24/11/2026. MIT o Apache-2.0, solo código propio. Alternativas (pokebw2, GPL-3.0; Frigate) no se compilan: no hay evidencia de que superen la cobertura de gen5 y mezclar runtimes está prohibido. El clon vive fuera del repo del launcher; el launcher solo consume `gen5.exe`.

## D06. Toolchain local, sin cambios globales

Rust 1.100.0 con rustup en `%LOCALAPPDATA%\Gen5Toolchain` (`--no-modify-path`, host `x86_64-pc-windows-gnu`, como el CI de upstream). `rustup-init.exe` oficial verificado con su `.sha256`. MinGW 15.2 reutilizado del toolchain de MP9. Upstream usa UCRT64 en CI; la diferencia queda anotada por si aparece un problema de enlace.

## D07. Cambios mínimos al contrato UI v1

- `EventKind::Snapshot` y `PortEvent::state`: el proveedor real informa del estado inicial (operación 0). `Installation::apply` solo lo acepta sin operación en curso y con estados estables. El mock no lo usa.
- `Inspected` con soporte `Experimental` pasa a `NotInstalled` (antes `Incompatible`), con un mensaje que dice «experimental». Sin esto las ROM españolas del usuario no se podrían instalar. `Unsupported` y edición distinta siguen en `Incompatible`.
- Errores mostrados: textos propios en español; nunca el `message` ni el stderr de gen5, que pueden contener rutas. El stderr va a `%LOCALAPPDATA%\WiiLauncher\pokemon\logs\<edición>-<operación>.log`.
- Rutas: caché en `%LOCALAPPDATA%\WiiLauncher\pokemon\cache`, guardado en `%APPDATA%\WiiLauncher\pokemon\saves\<edición>\<perfil>\` (`GEN5_STATE_DIR`) y `pc-settings.json` por edición (`GEN5_SETTINGS_FILE`). Reinstalar o actualizar no toca el guardado.
- Capacidades activas solo tras `gen5 version --json` correcto: inspeccionar, instalar, actualizar, cancelar y jugar. `settings`, `saves`, `cloud` y las de Randomlocke/Dualocke siguen apagadas.

## D08. Identidad de la ROM y runtime distribuible

- El adapter calcula el SHA-256 local (CNG) al inspeccionar y lo expone en `RomIdentity::sha256`, que no sale del equipo. `install` se rechaza si el archivo ya no coincide con el inspeccionado: nunca se instala una ROM distinta de la verificada.
- El runtime distribuible es solo `pokemon\gen5\gen5.exe` con LICENSE-MIT, LICENSE-APACHE y `VERSION.txt` (SHA upstream y hash del binario), más un MinGW-w64 opcional en `pokemon\gen5\mingw`. `tools/preparar-runtime-pokemon.ps1` lo arma y falla si aparece un `.nds`, `.bin`, `.sav`, `game.dll` o un manifest de instalación. Publicarlo en el ZIP o en una release lo decide el usuario.

## D09. Pantallas y controles del launcher → pc-settings.json

`PortRequest::settings` (opcional, solo en Play) lleva los ajustes efectivos de la edición (personalizados o globales). Antes de abrir el juego, el adapter reescribe de forma atómica solo cuatro claves de primer nivel del `pc-settings.json` de la edición: `layout` (Única → `Single`, Apilada → `Stacked`, Ventanas separadas → `Split`; «Del runtime» no lo toca), `scale` (Automática → `null`, 1×–4×), `fullscreen` y `auto_continue`. El resto (velocidad, zona muerta, asignaciones) se conserva línea a línea; si el archivo no tiene el formato de serde_json no se toca. Esquema comprobado en `src/runtime/settings.rs` y `screen.rs` de a0ede91. «Entrada táctil» no tiene equivalente (el ratón siempre es el lápiz) y las asignaciones del launcher usan otros nombres: se remapean con F1 dentro del juego. `auto_continue` solo actúa en las versiones inglesas según upstream. Capacidad `settings` activada con el proveedor real.

## D10. Cambios locales sobre gen5-recomp

Las correcciones del runtime se hacen en el clon `..\gen5-recomp`, rama `claude-markel/teclado-mote` sobre `a0ede91`, con commits pequeños y pruebas (licencia MIT/Apache del upstream). Primer cambio, `d8f4c73`: en pantalla única con «Smart», el teclado de nombres fuera de la introducción (mote del inicial, capturas) cambia las pantallas (motor A abajo) sin la superposición 280 o con la del mapa cargada; ahora ese intercambio sube la pantalla inferior. Causa: `scene_wants_panel` solo miraba el intercambio en la escena `Opening`. No se ha podido reproducir en headless (no hay replay hasta el inicial en español); lo confirma el usuario. Cambiar `version` de gen5 marca las instalaciones como `outdated`: «Actualizar port» las pone al día sin tocar el guardado.
