# Dificultad por medallas (wl-rand-gen5-18)

Versión 17: los salvajes de las zonas hasta el último líder suben un 10 % menos que en la 16 (el 15 % más «Nivel de entrenadores», multiplicado por 0,9): un grupo que salía en 44-49 pasa a 40-44.

Versión 16: los niveles de los salvajes se escriben también con encuentros dinámicos (antes no) y suben el 15 % más el porcentaje de «Nivel de entrenadores»; sobre el último líder solo el 15 %.

Versión 15: nivel mínimo 38 para los salvajes de las zonas de la 5.ª medalla en adelante.

Versión 14: salvajes +15 % de nivel en toda la ROM y reparto 15/75/10 (segunda etapa / última etapa / sin evolución ≤ 600 BST) desde la 5.ª medalla.

Versión 13: desde la 5.ª medalla los salvajes salen 20 % segunda etapa, 75 % última etapa y 5 % sin evolución (BST ≤ 600), sin primeras etapas. Los entrenadores normales cuyo mejor Pokémon queda entre el 91 % y el nivel máximo de un líder suben a ese nivel (equipo entero, con el nivel de entrenadores de ZX ya aplicado).

Opción `badgeScaling` («Dificultad por medallas», pestaña Propias → Progresión y reglas). Apagada por defecto; el ajuste
`balanced` la enciende. Con ella el algoritmo de la partida es `wl-rand-gen5-12`; sin ella no cambia ningún resultado
(comprobado: mismo parche, byte a byte, que antes con la misma semilla y configuración).

## Salvajes por zona

- La medalla de un hueco se deduce de su nivel máximo y del nivel del equipo de cada líder en la ROM
  (`leader_caps`, `badges_at`: un hueco a dos niveles o menos de un líder ya cuenta como zona posterior a él).
- Tramos: 0–2 medallas, 3–4, 5–6 y 7–8.
  - **0–2:** solo primeras etapas que evolucionan y especies sin evolución flojas (BST ≤ 430).
  - **3–4:** como mucho segundas etapas; un 25 % de primeras etapas.
  - **5–6:** todas; solo un 12 % de primeras etapas.
  - **7–8:** todas; un 4 % de primeras etapas.
- La potencia de referencia sube con el tramo (mínimo 340, 400 y 440), así que un hueco tardío cuyo original es débil
  no vuelve a dar un Pokémon débil.
- Sustituye a «Limitar por etapa» y a la parte de etapa de «Progresión de especies» en los salvajes. «Potencia similar»
  se conserva (±15 % del objetivo; ±30 % si no es «similar»).
- Modo fijo: la clave del sorteo incluye el tramo, así que un mismo Pokémon original da especies distintas según la zona.
- Encuentros dinámicos: el runtime solo conoce la especie original del hueco, así que se usa la mediana de los niveles
  en que aparece esa especie en la ROM. Limitación conocida: una especie que sale en zonas muy distintas comparte lista.

## Jefes (líderes, Alto Mando y campeón)

- Seis Pokémon, salvo el primer y el segundo líder. Los añadidos van uno o dos niveles por debajo del as.
- Sin especies repetidas. Líderes y Alto Mando: tres de cada cuatro Pokémon del tipo que más aparece en su equipo original.
- Movimientos: el sorteo de «Mejores movimientos» con intensidad 55 %, favoreciendo STAB y como mínimo tres ataques.
- Objetos (`assign_boss_items`): según estadísticas y movimientos finales. Objeto de tipo del mejor ataque, bayas y gemas,
  Restos en robustos, Vidasfera en atacantes, objetos Elegidos solo con cuatro ataques, Banda Focus en frágiles veloces,
  Mineral Evolutivo en no evolucionados resistentes. Los objetos fuertes solo desde el nivel 40. Sin objetos repetidos.
- Megaevolución: desde el 3.er líder (incluido), cada combate de líder, Alto Mando y campeón (también revanchas) lleva una
  megapiedra en un Pokémon. Si nadie del equipo tiene megaforma, el segundo de más nivel pasa a una especie con megapiedra
  (no legendaria, potencia 80–130 % y tipo parecido). Solo con la expansión instalada (las piedras salen de `objetos.bin`);
  sin ella no cambia nada. Solo uno por equipo: cualquier otra especie que admita megapiedra se cambia por una que no,
  y los dos primeros líderes no llevan ninguna. También se aplica sin la dificultad por medallas en cuanto se tocan los
  equipos de entrenador (los equipos sin hueco de objeto lo reciben). La IA rival megaevoluciona sola con la piedra equipada (`megas.rs`), sin tocar el runtime.
- Con «Solo Metrónomo» (ZX) los jefes conservan sus movimientos y reciben solo el equipo de seis.

## Pendiente

- Nivel mínimo de los entrenadores normales tras cada líder: falta un orden de historia fiable por entrenador.
