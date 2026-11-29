# Identidades de recursos de Boundless

El banco 90 de `a/0/0/2` identifica las especies por nombre en inglés. Se resolvieron 349 de las 376 altas por nombre y 27 por abreviatura documentada y coincidencia de las seis estadísticas base. Las estadísticas se usan para contrastar identidades.

En esta versión, un salto de ARM9 en `0x02033BB4` pasa por `0x02200EB8` y llega al cargador de gráficos en `0x021FD164`. Este resuelve las especies ampliadas de IDs 710–1085 desde el miembro 15 065, con grupos consecutivos de 20. El buscador `0x021FD090` consulta 307 registros de 14 bytes por clave `(especie interna, forma)`. La tercera palabra corta contiene el comienzo efectivo del grupo. Los valores se extrajeron del bloque autoload de la copia. El script exige el SHA-256 de esta versión para interpretar esas direcciones.

| Identidad | Nacional | ID Boundless | Miembro inicial de la forma base |
| --- | ---: | ---: | ---: |
| Charizard | 6 | 6 | 120 |
| Lucario | 448 | 448 | 8 960 |
| Unfezant, caso de dimorfismo | 521 | 521 | 10 420 |
| Greninja | 658 | 712 | 15 105 |
| Zygarde | 718 | 1 008 | 21 025 |
| Rowlet | 722 | 977 | 20 405 |
| Grookey | 810 | 985 | 20 565 |
| Nickit | 827 | 758 | 16 025 |
| Morpeko | 877 | 890 | 18 665 |
| Sprigatito | 906 | 991 | 20 685 |
| Palafin | 964 | 938 | 19 625 |

Se comprobó la estructura completa de los bloques. El cargador de Boundless usa la variante común en la ruta ampliada. Los miembros de género opcionales del NARC se cuentan por separado cuando existen.

## Formas del piloto

| Especie | Forma de Boundless | Identidad cotejada | Inicio |
| --- | ---: | --- | ---: |
| Charizard | 1 | Mega-Charizard X | 22 625 |
| Charizard | 2 | Mega-Charizard Y | 22 645 |
| Lucario | 1 | Mega-Lucario | 25 145 |
| Lucario | 2 | Mega-Lucario Z | 25 165 |
| Zygarde | 1 y 3 | Dos entradas de Zygarde 10 %. Las estadísticas por sí solas dejan ambigua la variante. | 28 305 y 28 345 |
| Zygarde | 2 | Zygarde 50 % con Agrupamiento | 28 325 |
| Zygarde | 4 | Zygarde Completo | 28 365 |
| Zygarde | 5 | Mega-Zygarde | 28 385 |
| Morpeko | 1 | Morpeko Voraz | 27 105 |
| Palafin | 1 | Palafin Heroico | 27 525 |

175 de los 307 registros gráficos devuelven una sola coincidencia de estadísticas en las formas no predeterminadas de PokeAPI, 37 devuelven varias y 95 precisan otro dato. Una coincidencia produce un candidato de identidad. La importación de formas necesita cotejar el nombre o el recurso con su procedencia antes de enlazarlo a la versión concreta del destino. El importador piloto admite especies base ampliadas.
