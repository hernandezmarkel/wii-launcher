# Encuentros dinámicos (estilo Añil)

Estado: implementado en el randomizador y en el runtime. Pasan las simulaciones de las dos ediciones. Prueba real: Blanco 2 cumple (112 encuentros); Negro 2 lleva 23 de 50.

## Qué hace

Con **Encuentros salvajes → Encuentros dinámicos (estilo Añil)**, cada Pokémon salvaje se sortea en el momento del encuentro. El sorteo elige entre todas las especies elegibles del catálogo. Ya no hay una sustitución fija por especie, como en el modo normal, donde todo Patrat de la partida pasa a ser la misma especie.

- **Filtros.** Se respetan generaciones, legendarios, singulares y ultraentes, BST mínimo y máximo, exclusiones y excepciones.
- **Reglas del modo normal.** También se aplican las de siempre:
  - «Potencia similar»: ±10 %, ampliando hasta tener tres candidatos.
  - «Limitar por etapa»: misma etapa y misma capacidad de evolucionar.
  - «Progresión de especies»: etapa no mayor que la del hueco, BST como mucho el 110 % del original y preferencia por el 75 % o más.
- **Lo que no cambia.** Se conservan:
  - el nivel, que el juego calcula como siempre;
  - la probabilidad de cada hueco;
  - Presión, Entusiasmo y Espíritu Vital (que suben el nivel);
  - Repelente, Imán y Electricidad Estática.
- **Formas de encuentro cubiertas.** Hierba, hierba oscura (también en combate doble), hierba que se mueve, polvo de las cuevas, surf, agua que burbujea, pesca, pesca en burbujas y concentraciones (enjambres).
- **Lo que queda fuera.** Tienen su propio camino en el juego y conservan su especie:
  - Pokémon estáticos y de regalo;
  - los de N;
  - los errantes;
  - los de los Claros Ocultos.

La opción necesita que «Encuentros salvajes» no esté en «Originales». Solo existe para las ediciones españolas (IRES e IRDS), porque el gancho está en su overlay 36. También pide un Gen5 que anuncie `dynamicEncounters: 1`; con uno anterior, el launcher no deja jugar la partida y la conserva.

## Cómo funciona

### Randomizador

- El randomizador no toca la tabla de encuentros de la ROM (`a/1/2/7`).
- Calcula, para cada especie original que aparece en un hueco, su lista de candidatos (la caché de candidatos). Incluye las 23 especies de las concentraciones, que están en el overlay y no en la tabla.
- Las listas iguales se comparten. En la partida de prueba de Negro 2 quedan 261 especies originales con 126 listas y 35 571 entradas (unos 74 KB).
- Las escribe en `encuentros.bin`, formato G5EN v1:
  - cabecera `G5EN`, versión 1, número de especies y clave de 64 bits sacada de la semilla (SHA-256 de `wl-encuentros-dinamicos|<edición>|<semilla>`);
  - un desplazamiento por especie original;
  - las listas de especies.
- El manifiesto de la partida guarda `encountersFormat: 1` y `encountersSha256`. El launcher comprueba la huella antes de jugar y pasa la tabla en `GEN5_ENCOUNTERS`.

### Runtime

- Gen5 añade el gancho `DynamicEncounter` (222) al volver de `FieldEncount_GenWildPokeParam`, en el overlay 36:
  - Negro 2: `0x021A143C`.
  - Blanco 2: `0x021A145C`.
  - Firma: `mov r0, r5; mov r1, r4; mov r2, r7; bl CheckApplyHighLevelWilds; pop`.
- Todas las formas de encuentro de la lista pasan por esa función (referencia: `ref-pokebw2`, `enc_pokeset.c`). En ese punto el juego ya eligió el hueco y el nivel.
- El gancho cambia la especie del parámetro y pone la forma 0.
- Especie: `lista[mezcla(clave ^ contador·φ ^ especie original<<32 ^ nivel<<48 ^ tipo<<56) mod n]`, con el finalizador de SplitMix64.

### Contador

- El contador de 16 bits vive en el propio guardado. Usa los dos bytes de relleno al final del bloque de encuentros (`EncountSave`, bloque 0x37): sus campos terminan en 0x32 y el bloque mide 0x34.
- Se guarda, se carga y se copia con la partida. Una partida nueva empieza en 0.
- Cada encuentro lo sube en uno.
- Volver a cargar un guardado repite los mismos encuentros en el mismo orden. Esto también impide «resetear» un encuentro sin consecuencias.

## Por qué el postgame salía por debajo de la fase avanzada (384 frente a 400)

No es un fallo de la progresión. Las fases de la auditoría se definen por el nivel máximo del hueco: inicio ≤ 13, intermedio ≤ 39, avanzado ≤ 59 y postgame ≥ 60. Con esa definición, los huecos de nivel 60 o más del juego original ya son más débiles:

| Fase (Negro 2) | Huecos | BST original medio | De ellos, pesca |
|---|---|---|---|
| Avanzado | 2 044 | 438,1 | 12 |
| Postgame | 1 172 | 407,9 | 718 |

El 61 % de los huecos «postgame» son de pesca y burbujas. Son especies sin evolucionar a nivel alto: Poliwag (300), Barboach (288), Goldeen, Dratini (300), Luvdisc, Basculin…

La progresión limita cada hueco a su propia potencia original, como pide la opción. La media esperada con las reglas actuales, calculada hueco a hueco, sale 403,6 en la fase avanzada y 383,6 en el postgame. Es lo mismo que midieron las 30 semillas de Beta 2 (400 y 384).

La diferencia viene del juego original y no se ha corregido a mano. Subir el postgame sería una restricción de equilibrio nueva («No introduzcas restricciones artificiales de balance»). Si se quiere, es una decisión para Markel: por ejemplo, un suelo por fase o tratar la pesca de alto nivel según su nivel y no según su especie.

## Pruebas

### Simulaciones (10 000 por fase y edición)

`tools/pokemon-simular-encuentros.py` lee la partida generada y la tabla, y sortea como el runtime:

- elige un hueco con las probabilidades del juego (20/20/10/…, 60/30/5/4/1 y 40/40/15/4/1);
- elige un nivel dentro del intervalo y un contador al azar.

En cada sorteo comprueba:

- que la especie es elegible (sin legendarios, singulares ni ultraentes en esta configuración);
- que no supera la etapa ni el 110 % del BST del hueco;
- que el mismo contador da la misma especie;
- que la ROM conserva la tabla original;
- que todos los huecos tienen lista.

Configuración: preset Caos con progresión, `wild: 2` y semilla `dinamico-1`.

| Fase | B2 BST original | B2 BST dinámico | B2 especies distintas | W2 BST original | W2 BST dinámico | W2 especies distintas |
|---|---|---|---|---|---|---|
| Inicio | 331,8 | 312,8 | 402 | 331,2 | 311,7 | 402 |
| Intermedio | 374,9 | 350,0 | 775 | 374,6 | 350,2 | 769 |
| Avanzado | 423,0 | 389,7 | 791 | 421,9 | 388,5 | 783 |
| Postgame | 396,6 | 372,8 | 743 | 396,3 | 373,0 | 742 |

En cada fase, la especie más repetida no pasa del 0,81 % de los encuentros. Las medias aquí van ponderadas por la probabilidad real de cada hueco; la auditoría de Beta 2 contaba huecos sin ponderar. Informes: `build-pokemon/qa-dinamicos/simulacion-{b2,w2}.json`.

### Encuentros reales

Partida Caos con progresión, semilla `dinamico-1`, desde un guardado en la hierba de la Ruta 19, con `GEN5_ENCOUNTERS_DEBUG=1`. Planes en `build-pokemon/qa-dinamicos/plan-tramo1.json` y `plan-tramo2.json`.

- Blanco 2: 112 encuentros, contadores 0 a 111 seguidos, 77 especies distintas, ninguna igual a la original. La partida guardó al final.
- Negro 2: 23 encuentros (contadores 0 a 22). El tramo se quedó en un combate contra Tympole: «Huir» no lo sacó y no llegó a guardar. Falta repetir hasta 50.
- Falta el tramo 2 desde el guardado de Blanco 2 (`estado-tramo2/w2`) para comprobar que el contador sigue en 112.

## Estado a 2026-12-08 (candidata Beta 2)

- **Implementado, compilado y probado en simulación**: sorteo con todo el catálogo elegible, persistencia del contador en el guardado, filtros, progresión y reglas del modo normal.
- **Opciones de ZX**: los candidatos respetan «Sin legendarios» y «Potencia similar» de la pestaña de salvajes. Con «Por hueco», «Por zona», «Atrápalos a todos» o «Zonas por tipo», la validación rechaza la configuración: esos modos reparten especies en la tabla fija, que los dinámicos no usan.
- **Huir en Negro 2**: no hay pruebas de un fallo del juego ni del gancho. El tramo automático se quedó en el menú de combate y la entrada no llegó a «Huir». No se cambia nada sin un caso reproducible de un tester.
- **Pendiente para los testers**: guardar, cerrar, volver a cargar y comprobar que los encuentros siguen la misma secuencia; jugar un tramo largo en las dos ediciones.
- **Sin implementar**:
  - Formas alternativas en los encuentros dinámicos. El runtime pone siempre la forma 0 y la caché solo guarda especies.
  - Megas salvajes. Las formas con fila propia no llevan marca de mega en el catálogo del randomizador. Hacen falta esa marca, la forma en G5EN (versión 2) y el gancho del runtime escribiendo la forma.

## Limitaciones

- El Pokédex (zona de hábitat) muestra las especies originales de la ruta, porque la tabla de la ROM no cambia.
- Los Claros Ocultos, los estáticos, los de regalo, los de N y los errantes conservan su especie.
- La forma del Pokémon sorteado es siempre la 0.
- El contador es de 16 bits: tras 65 536 encuentros vuelve a empezar, pero con otras combinaciones de especie, nivel y tipo.
