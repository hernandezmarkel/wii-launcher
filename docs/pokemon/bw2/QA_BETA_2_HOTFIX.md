# QA · Erronka Ports — Gen5 Expansion Beta 2 Hotfix 1

09/12/2026. Candidato local `build-pokemon/erronka-ports-beta2-hotfix1/Erronka-Ports-1.1.0-beta.2.1-Gen5-Expansion-Beta-2-Hotfix-1-Windows-x64.zip`. El SHA-256 está en `SHA256.txt` de esa carpeta. El candidato anterior (`build-pokemon/beta2-hotfix1`, con `gen5.exe` aparte) se conserva.

| Componente | Versión | Commit |
|---|---|---|
| Erronka Ports (launcher) | 1.1.0-beta.2.1 | `6ce13f2` (`claude-markel/pokemon-bw2-randomizer`) |
| Gen5, enlazado en `erronka-ports.exe` | 0.1.0+ffd4f44d12, capacidad 140 | `ffd4f44` (`claude-markel/parche-rom`) |

**Sin push, merge, etiqueta ni release.**

Cada fila dice hasta dónde llega lo comprobado:

- **Implementado:** el código está escrito.
- **Compilado:** compila sin errores ni avisos.
- **Comprobado técnicamente:** se ejecutó con copias, trazas o la herramienta.
- **Pendiente de beta:** necesita una partida jugada por una persona.

| # | Área | Implementado | Compilado | Comprobado técnicamente | Pendiente de beta |
|---|---|---|---|---|---|
| 1 | Informes de errores: versiones, capacidad, edición, expansión, ranura, modo, código de salida, excepción con módulo y desplazamiento, pila, fotograma, overlays, últimas notas. Máximo 10 informes de 256 KB | Sí | Sí | Los códigos 70/71 y su texto en el launcher; exportación con rutas ocultas | Un cierre real con informe enviado por un tester |
| 1 | «Exportar informe de errores» (Instalación) en Descargas | Sí | Sí | Formato y rutas ocultas | Sí |
| 2 | Esc: página «¿Quieres salir del juego?» con «Volver al juego» seleccionado y «Salir del juego»; sin diálogo nativo (la causa era la reentrada de winit) | Sí (`d92d394`, español en `82fee6f`) | Sí | Arranque sin interfaz del runtime enlazado; la página no se ha visto jugando | Pulsaciones accidentales en distintas pantallas |
| 3 | Robasombra con el trabajo nativo de cambio de etapas (Simple, Respondón, límite ±6, mensajes) | Sí (`61b9ff2`) | Sí | No | Sí: individual, dobles, triples, rotación y Coliseo |
| 3 | Bastión Final, Trampa Venenosa, Fertilizante, Defensa Floral, Aura Magnética y Piñón Auxiliar con el trabajo nativo | Sí (`3a0cd82`) | Sí | No | Sí |
| 4 | Colisiones de objetos de la historia: generación y activación rechazadas | Sí | Sí | Con los paquetes 139, 139b y la expansión de este PC | No |
| 4 | Reparar el Mapa (opcional) | Sí | Sí | Copia `t/m`: guardado idéntico e idempotente | Una partida real con la Floettita |
| 5 | «Mejores movimientos» v2 y su descripción | Sí | Sí | Generación determinista | Sí: que los equipos sean razonables |
| 6 | Migración de partidas existentes | Sí | Sí | Siete casos con copias ([detalle](MIGRACION_MOVIMIENTOS_ENTRENADORES.md#pruebas-copias-build-hotfixqa-migraciont)) | Aviso visible en el launcher |
| 7 | Recuadro rosa de los movimientos Hada (paleta buscada por contenido) | Sí (`d2f0f04`) | Sí | Copia `t/m`: 576 → 572, idempotente | Combate, ficha, MT, aprender movimiento, Coliseo y selección de objetivo |
| 8 | Instalación automática de la expansión | Sí | Sí | Once casos con copias ([detalle](INSTALACION_AUTOMATICA_EXPANSION.md#comprobaciones-hechas-con-copias)) | Interfaz de punta a punta con un índice servido |
| 9 | Actualizaciones: tipos, novedades, paquetes obsoletos, diferencial | Sí | Sí | 139 → 139b diferencial de 11 KB; obsoletos detectados | Sí |
| 10 | Candidato local | Sí | Sí | El ZIP se extrajo, las huellas coinciden y `gen5 version` es correcta; el launcher arranca en un perfil aislado; el updater lo acepta sobre 1.1.0-beta.2 | — |
| 11 | Erronka Ports: un solo exe con Gen5 enlazado, juego en otro proceso | Sí (`1ccfebd`, gen5 `6ab34cf`, `ffd4f44`) | Sí, CTest 6/6 | `--runtime gen5 version` correcto desde el ZIP extraído; Wii Party, MP9 y partidas Pokémon detectados en una copia | Instalar, actualizar y jugar Pokémon desde el exe único; un cierre del juego con el launcher abierto |
| 12 | Transición desde la Beta 2 con su updater | Sí | Sí | 19 de 19 en copias aisladas ([TESTS](TESTS.md#transición-a-erronka-ports)) | Accesos directos reales (escritorio, menú Inicio, barra de tareas) |
| 13 | Expansión: espacio previo, reintentos, preferencia automática | Sí (`ec945a0`) | Sí | No (sin índice servido) | Sí |

## Updater

Se generó `update.txt` con `wl_release pack` para 1.1.0-beta.2.1 y se firmó con una clave de prueba. `wl_release verify` dio:

| Instalada | Resultado |
|---|---|
| 1.1.0-beta.1 | OK |
| 1.1.0-beta.2 | OK |
| 1.1.0-beta.2.1 | Rechazado (no es más nueva) |
| 1.1.0-beta.3 | Rechazado |

Límites de la Beta 2 Hotfix 1 y cómo quedan con Erronka Ports:

- ~~`gen5.exe` fuera del manifiesto~~: resuelto. Gen5 va dentro de `erronka-ports.exe`, que sí viaja por el updater (con la ruta `wii-launcher.exe` que entiende la Beta 2). No hay ningún paso manual.
- El canal beta solo ve las etiquetas `v…`: para que la Beta 2 lo detecte, hay que publicar `v1.1.0-beta.2.1`. Decisión de Markel.
- El workflow de release no compila Gen5 (ver [HANDOFF](HANDOFF.md)).

## Qué deben probar los testers

Está en el LEEME del ZIP («Qué probar»). Además:

1. Con una Randomlocke de la Beta 2 con «Mejores movimientos» (haz copia de `saves`):
   - abrirla y ver el aviso;
   - comprobar que el combate contra el primer entrenador es razonable;
   - cerrar y volver a abrir: no debe repetirse el aviso.
2. Robasombra en Coliseo y en un combate doble con un aliado con Simple.
3. Esc en el menú, en combate y durante un diálogo (ahora en español).
4. Actualizar desde la Beta 2 con el actualizador: que el acceso directo abra Erronka Ports y que las partidas sigan.
5. Wii Party y Mario Party 9 desde Erronka Ports: jugar, crear sala y unirse.
