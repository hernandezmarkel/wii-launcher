# Transición WiiLauncher -> Erronka Ports (feed local)

09/12/2026, `tests/e2e/transicion-erronka.ps1` con la Beta 2 (`f0cd267`) y Erronka Ports 1.1.0-beta.2.1 y 1.1.0-beta.2.2 compilados en modo pruebas. Datos: copias de `%APPDATA%\WiiLauncher` (27 archivos: las partidas reales copiadas), de la instalación de Negro 2 y la expansión, y copias mínimas de Wii Party, MP9 y MKWii. Ningún dato real se usó directamente. 19 de 19.

| Id | Escenario | Estado | Observado |
|---|---|---|---|
| TR-01 | Beta 2 -> Erronka Ports con el updater antiguo | PASS | done y salud en 7.1 s; erronka-ports.exe = 1.1.0-beta.2.1: True |
| TR-02 | wii-launcher.exe retirado tras la transición | PASS | wii-launcher.exe presente: False |
| TR-03 | Acceso directo redirigido a erronka-ports.exe | PASS | destino: <trabajo>\tr01\instalacion\erronka-ports.exe |
| TR-04 | Copia de seguridad de la Beta 2 conservada | PASS | backup: True |
| TR-05 | Partidas y datos de %APPDATA%\WiiLauncher idénticos (SHA-256 de cada archivo) | PASS | 27 archivos antes, 27 después |
| TR-06 | Instalaciones y expansión de %LOCALAPPDATA%\WiiLauncher\pokemon idénticas | PASS | 2929 archivos |
| TR-07 | Preferencias conservadas | PASS | prefs.ini con online_name |
| TR-08 | El gen5.exe suelto de la Beta 2 no se usa ni se borra | PASS | pokemon\gen5\gen5.exe intacto |
| TR-09 | Registro del puente y de la retirada | PASS | 2026-12-09T11:47:02Z [21788] puente: erronka-ports.exe colocado / 2026-12-09T11:47:03Z [21788] puente: Erronka Ports arrancó bien / 2026-12-09T11:47:05Z [14116] retirado wii-launcher.exe; 1 accesos directos redirigidos |
| TR-10 | Reabrir Erronka Ports con el mismo feed: al día, sin bucle | PASS | consulta el feed: True; diario sin cambios: True; wii-launcher.exe no reaparece |
| TR-13 | Ports existentes detectados tras la transición (ver capturas tr10 y tr13) | PASS | copias mínimas de: MarioParty9Online, MKWiiLAN, WiiPartyOnline; Pokémon con su instalación copiada |
| TR-11 | Erronka 1.1.0-beta.2.1 -> 1.1.0-beta.2.2 con el updater nuevo | PASS | done en 3.3 s; exe nuevo en su sitio; sin wii-launcher.exe |
| TR-12 | Partidas idénticas tras dos actualizaciones | PASS | 27 archivos |
| TR-40 | Migración de «Mejores movimientos» encontrada y aplicada tras la transición | PASS | 1 de 3 Randomlockes pendientes. pokemon-black-2/random-1796732557: pendiente, migrada=True guardado idéntico=True segunda vez sin cambios=True (jugar: Randomlocke actualizada: los entrenadores usan la corrección de «Mejores movimientos» (7407 movimientos en 1896 Pokémon). Lo demás no cambia. Copia anterior en random/respaldo-movimientos-v1.) // pokemon-black-2/random-1796741503: no aplica, sin tocar=True guardado idéntico=True segunda vez sin cambios=True (jugar) // pokemon-white-2/random-1796159670: no aplica, sin tocar=True guardado idéntico=True segunda vez sin cambios=True (jugar) |
| TR-20 | Erronka no arranca: el updater de la Beta 2 vuelve atrás | PASS | rolled_back en 60.4 s; Beta 2 restaurada: True; sin erronka-ports.exe: True |
| TR-23 | Tras la vuelta atrás, la Beta 2 reabierta avisa y no reintenta sola (sin bucle) | PASS | aplicador lanzado 1 vez/veces; la Beta 2 solo reinstala si el usuario pulsa Instalar |
| TR-21 | Partidas idénticas tras la vuelta atrás | PASS | 27 archivos |
| TR-22 | Acceso directo sigue apuntando a wii-launcher.exe | PASS | destino: <trabajo>\tr20\instalacion\wii-launcher.exe |
| TR-30 | Puente sin actualización: no sustituye un erronka-ports.exe existente | PASS | erronka-ports.exe conservado (1.1.0-beta.2.2) |
