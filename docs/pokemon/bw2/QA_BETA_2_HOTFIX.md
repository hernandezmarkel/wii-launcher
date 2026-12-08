# QA · Beta 2 Hotfix 1

09/12/2026. Candidato local `build-pokemon/beta2-hotfix1/Gen5-Expansion-1.0-beta.2-hotfix.1-Windows-x64.zip`. El SHA-256 está en `SHA256.txt` de esa carpeta.

| Componente | Versión | Commit |
|---|---|---|
| Launcher | 1.1.0-beta.2.1 | `ab3e53a` (`claude-markel/pokemon-bw2-randomizer`) |
| Gen5 | 0.1.0+3a0cd82321, capacidad 140 | `3a0cd82` (`claude-markel/parche-rom`) |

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
| 2 | Esc: página «QUIT THE GAME?» con «Back to game» seleccionado; sin diálogo nativo (la causa era la reentrada de winit) | Sí (`d92d394`) | Sí | No consta una prueba jugada en este hotfix | Pulsaciones accidentales en distintas pantallas. El texto de la página está en inglés |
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

## Updater

Se generó `update.txt` con `wl_release pack` para 1.1.0-beta.2.1 y se firmó con una clave de prueba. `wl_release verify` dio:

| Instalada | Resultado |
|---|---|
| 1.1.0-beta.1 | OK |
| 1.1.0-beta.2 | OK |
| 1.1.0-beta.2.1 | Rechazado (no es más nueva) |
| 1.1.0-beta.3 | Rechazado |

Hay dos límites:

- **El updater solo lleva los archivos del launcher**, siete en este caso. `pokemon/gen5/gen5.exe` no forma parte del manifiesto, así que quien actualice por el updater tiene que sustituir `gen5.exe` a mano, como dice el LEEME.
- El canal beta solo ve las etiquetas `v…`. La prerelease `gen5-expansion-1.0-beta.2` no la ve el updater. Para que lo detecte, el hotfix tendría que publicarse además como `v1.1.0-beta.2.1`. Esa decisión es de Markel.

## Qué deben probar los testers

Está en el LEEME del ZIP («Qué probar»). Además:

1. Con una Randomlocke de la Beta 2 con «Mejores movimientos» (haz copia de `saves`):
   - abrirla y ver el aviso;
   - comprobar que el combate contra el primer entrenador es razonable;
   - cerrar y volver a abrir: no debe repetirse el aviso.
2. Robasombra en Coliseo y en un combate doble con un aliado con Simple.
3. Esc en el menú, en combate y durante un diálogo.
