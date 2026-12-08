# Paridad del creador con Universal Pokémon Randomizer ZX 4.6.1

Referencia: clon de solo lectura `..\upr-zx-referencia` (`7f00eb8`, 4.6.1), usado solo para conocer opciones, disposición y el formato de los ajustes. Ningún código de ZX (GPL-3) está copiado: generador, interfaz e importador son propios.

Estados:

- **Implementado**: escrito, compilado y con una generación de comprobación sin errores en Negro 2 (`wl_pokemon_rand generate`, una semilla por grupo).
- **Sin soporte**: visible en el creador, desactivado y marcado. Falta localizar datos o cambiar el código del juego.
- **No aplica**: la opción de ZX no existe para Blanco 2 / Negro 2 en ZX.

Nada de esta lista está verificado por beta testers todavía.

## Algoritmo y compatibilidad

- Las opciones nuevas usan el algoritmo `wl-rand-gen5-10`. Se activa solo si alguna opción de ZX cambia su valor inicial o una opción antigua usa un modo nuevo.
- Las configuraciones de Beta 2 siguen con `wl-rand-gen5-9` y dan el mismo parche que antes: comprobado byte a byte contra `4bdffd3` con los tres presets en las dos ediciones y seis configuraciones guardadas.
- Cada opción nueva usa su propio flujo de la semilla (`zx/...`): apagar una no cambia las demás.
- Las partidas existentes conservan su parche y sus reglas. No se regenera nada.

## Interfaz

Nueve pestañas: las ocho de ZX (Rasgos de los Pokémon; Iniciales, estáticos e intercambios; Movimientos y movesets; Pokémon rivales; Pokémon salvajes; MT/MO y tutores; Objetos; Ajustes varios) y «Opciones propias».

- Cada pestaña muestra los grupos de ZX como paneles.
- Los modos se eligen con botones de opción, los porcentajes con deslizador y la ayuda sale en el tooltip.
- Las subopciones se desactivan sin su opción principal, como en ZX.
- La búsqueda encuentra cualquier ajuste por nombre o ayuda.

## Opciones

| Pestaña | Opción de ZX | Estado |
|---|---|---|
| Rasgos | Estadísticas base: sin cambios, barajar, aleatorias; seguir evoluciones; sortear lo que suma la evolución | Implementado |
| Rasgos | Unificar curvas de EXP (legendarios, legendarios fuertes, todos) y curva elegida | Implementado |
| Rasgos | Actualizar estadísticas base a otra generación | No aplica (no se importa) |
| Rasgos | Tipos: siguen la evolución, totalmente aleatorios; forzar dos tipos | Implementado |
| Rasgos | Habilidades: aleatorias, permitir Superguarda, seguir evoluciones, vetar atrapadoras, negativas y malas, asegurar dos, agrupar duplicadas | Implementado |
| Rasgos | Evoluciones: aleatorias, en cada nivel, potencia similar, mismo tipo, máximo tres etapas, forzar cambio | Implementado |
| Rasgos | Cambiar evoluciones imposibles, más fáciles, sin evoluciones por hora | Implementado |
| Iniciales | Personalizados, totalmente aleatorios, básicos con dos evoluciones | Implementado |
| Iniciales | Objetos equipados de los iniciales | No aplica en Gen V |
| Iniciales | Estáticos y regalos (intercambiar legendarios y normales, aleatorios, potencia similar, limitar legendarios, BST 600, niveles) | Implementado: 42 encuentros en cada edición (legendarios, regalos, huevo de Happiny, fósiles, Foongus y Amoonguss falsos), con sus gritos y la comprobación de los Regis |
| Iniciales | Intercambios del juego (el que dan, el que piden, motes, EO, IV, objetos) | Implementado: 30 ofertas (24 de Yancy/Curtis, que aceptan cualquier Pokémon, y 6 con especie pedida); los diálogos de esas 6 cambian los nombres |
| Movimientos | Potencia, precisión, PP, tipo y categoría de los movimientos | Implementado |
| Movimientos | Movesets: prefiriendo el tipo, totalmente aleatorios, solo Metrónomo | Implementado |
| Movimientos | Asegurar 2–4 movimientos a nivel 1, reordenar los de daño, sin movimientos que rompen el juego, porcentaje de buenos de daño | Implementado |
| Rivales | Aleatorios, distribución uniforme, por tipo, por tipo en gimnasios y Alto Mando | Implementado |
| Rivales | Uniforme solo en la historia principal | Sin soporte: falta saber qué combates son del postgame |
| Rivales | Potencia similar, pesar tipos, sin legendarios, sin Superguarda temprana, evolución completa desde un nivel, porcentaje de nivel, únicos de la Liga | Implementado |
| Rivales | Pokémon adicionales para jefes, importantes y normales (máximo 6 por equipo) | Implementado |
| Rivales | Objetos para jefes, importantes y normales; consumibles; con sentido; solo el de más nivel | Implementado |
| Rivales | Combates dobles, mejores movimientos | Implementado |
| Rivales | Nombres y nombres de clase aleatorios | Implementado (bancos de texto 382 y 383, verificados en la ROM española) |
| Rivales | El rival lleva su inicial | Siempre activo en este launcher |
| Rivales | Probabilidad de shiny, megas de entrenadores | No aplica en Gen V |
| Salvajes | Aleatorios por hueco, correspondencia por zona, correspondencia global | Implementado |
| Salvajes | Restricción: potencia similar, atrápalos a todos, zonas por tipo | Implementado |
| Salvajes | Por estación, sin legendarios, ratio de captura mínimo (1–5), objetos aleatorios, sin objetos malos, equilibrar la hierba que se mueve, porcentaje de nivel | Implementado |
| MT y tutores | Compatibilidad con MT: aleatoria, prefiriendo el tipo, totalmente aleatoria, total; MO totales; coherencia con el nivel; seguir evoluciones | Implementado |
| MT y tutores | Movimientos de las MT, conservar las de campo, buenos de daño, sin movimientos que rompen el juego | Implementado: la lista del ARM9 va como rango del ARM9 del G5RP (gen5 con `romPatch` 3); la descripción de cada MT en la Bolsa pasa a ser la de su movimiento |
| MT y tutores | Compatibilidad con tutores: totalmente aleatoria, total; seguir evoluciones | Implementado |
| MT y tutores | Tutores prefiriendo el tipo, coherencia con el nivel, movimientos de los tutores y sus opciones | Implementado: tabla de 60 entradas del overlay 36, que el parche sustituye sin comprimir; los tutores no repiten movimientos de MT ni MO |
| Objetos | Suelo: aleatorios, barajar, distribución uniforme, sin objetos malos | Implementado |
| Objetos | Tiendas: aleatorias, barajar, vetar fuertes, malos y normales, asegurar objetos de evolución y X | Implementado |
| Objetos | Equilibrar precios | Sin soporte a propósito: los precios son decisión de Markel |
| Objetos | Recogida aleatoria, sin objetos malos | Implementado: 29 objetos (11 raros y 18 comunes) del overlay 166, sin comprimir en el parche |
| Varios | Prohibir Huevo Suerte, sin Huevo Suerte de regalo, prohibir objetos para vender | Implementado |
| Varios | Texto instantáneo, tabla de tipos moderna, Pokédex Nacional, correr sin deportivas, forzar modo difícil, sin música de PS bajos | Sin soporte: cambian el código del juego (necesitan un gancho del runtime) |

## Opciones propias que se conservan

Progresión de especies, encuentros dinámicos, Level Cap, filtros de BST y excepciones, especies, habilidades y movimientos excluidos, generaciones, legendarios, singulares y ultraentes, expansión Gen IX (megas, megas permanentes, habilidades y movimientos por forma, compatibilidad con MT por forma), premios de combate y objetos modernos, extras para jefes. Están en la pestaña «Opciones propias» y siguen funcionando con las opciones de ZX.

## Importar y exportar ajustes de ZX (.rnqs)

En «Borradores, presets e intercambio → Ajustes de Universal Pokémon Randomizer ZX 4.6.1 (.rnqs)»:

- **Abrir archivo .rnqs**, **Guardar como .rnqs** y **Copiar cadena de ZX** (la que ZX acepta en «Cargar desde cadena»). La exportación lista las opciones propias que ZX no tiene.

- Acepta la cadena de ajustes (empieza por `322`) o la ruta de un archivo `.rnqs`.
- Comprueba la versión (solo 4.6.1) y la suma CRC32.
- Traduce cada ajuste al esquema propio y lista los que no se importan: sin equivalente, sin soporte en Blanco 2 / Negro 2 o pendientes de decisión.
- No promete el mismo resultado que ZX con la misma semilla: solo se trasladan las reglas.
- La importación y exportación propias en JSON no cambian.

Pruebas: `wl_pokemon_tests` construye una cadena con el formato de 4.6.1, comprueba el mapeo de varios bytes, rechaza una cadena dañada y otra versión, y exporta e importa de nuevo (cadena y archivo) conservando las reglas. No se ha probado todavía con ZX real.

Al cargar un ajuste con «Sin objetos malos» en salvajes, ZX compara la suma de su lista de nombres: la exportación usa la de la lista que trae ZX 4.6.1. Si se editó esa lista en ZX, avisará de que no coincide.

## Limitaciones conocidas

- Las opciones marcadas «Sin soporte» no hacen nada y no se pueden activar.
- «Por tipo» da un tipo por entrenador (o solo a los jefes). Los entrenadores de cada gimnasio no comparten el tipo de su líder, porque no hay una lista de qué entrenadores son de cada gimnasio.
- Las clases «importantes» salen de `generated/trainer_classes.txt` de pokebw2: rivales, N, Plasma (sin soldados), Colress, Cheren, Bel y campeones de otras regiones.
- «Mejores movimientos» usa movimientos por nivel, huevo y MT compatibles, no tutores.
- Estáticos: la forma del sustituto es siempre la 0. Los diálogos que nombran al legendario o al regalo no cambian.
- Intercambios: los gritos del guion del intercambio conservan la especie original.
- Combates dobles: se pasa a doble todo combate individual con dos o más Pokémon. No se ha probado en partida.
