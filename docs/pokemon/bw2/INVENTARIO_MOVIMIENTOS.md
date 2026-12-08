# Inventario de movimientos nuevos

Generado el 28/11/2026 desde `moves.json` y `data/moves.ts` de Showdown, en las versiones fijadas por `tools/pokemon-preparar-expansion.ps1`. Abarca 275 movimientos (números 560–919, sin Z ni Dinamax), en los índices internos 601 + (n − 560). Todos tienen datos, nombre, descripción y una animación donante de Gen V. Las animaciones propias están **APLAZADAS POR DECISIÓN DEL USUARIO**. El informe `.txt` de `expand` lista cada asignación. Esta tabla describe la lógica de combate de forma independiente. [Decisión](DECISIONS.md#02122026--animaciones-de-movimientos-y-prioridades-de-cierre)

- **Lógica de Showdown no aplicable:** su función depende de una mecánica u objeto que no existe en este juego (por ejemplo teracristalización o dinero). La plantilla ya hace lo que el combate puede hacer. 11.
- **Lógica propia verificada:** el runtime implementa su función de Showdown y se ha comprobado en las dos ediciones. 51.
- **Lógica propia parcialmente verificada:** probada en al menos un caso de combate y con interacciones o controles específicos pendientes. 9.
- **Lógica propia sin verificación suficiente:** implementada en el runtime, con prueba unitaria o traza, pero sin un caso que la distinga en combate. 34.
- **Donante nativo verificado:** el runtime (capacidad 32, `MOVE_DONORS` en `abilities.rs`) les da los manejadores de combate de un movimiento de Gen V con la misma mecánica, y el generador copia sus datos como plantilla. Se ha probado en combate en las dos ediciones. 31.
- **Donante nativo sin verificar:** como el anterior, con la traza del gancho pero sin una prueba visible de su efecto. 10.
- **Plantilla de datos:** en Showdown no tienen funciones propias. Daño, estados, cambios de características, drenaje, retroceso, golpes múltiples, prioridad, críticos y retroceso por miedo vienen de los datos. Se verifican por muestreo, no uno a uno. 121.
- **Efectos verificados con cobertura específica:** siete filas describen individualmente las pruebas y efectos pendientes, incluidos los cambios de Última Palabra y las correcciones de Gen5 137.
- **Lógica propia pendiente:** Showdown les da funciones (se listan) que la plantilla no reproduce. Funcionan como un ataque o estado genérico hasta implementarlas. 1.

| N.º | Índice | Movimiento | Estado | Detalle |
| ---: | ---: | --- | --- | --- |
| 560 | 601 | Plancha Voladora | Lógica propia sin verificación suficiente | runtime: eficacia de Lucha × Volador; traza 3 → 3 contra Agua (neutra, correcta), sin prueba contra un tipo donde difiera |
| 561 | 602 | Escudo Tatami | Donante nativo sin verificar | manejadores del movimiento 182; protege como Protección; la regla de solo el primer turno está en el runtime, pero su comprobación no se ejecuta con los movimientos de protección, así que funciona en cualquier turno |
| 562 | 603 | Eructo | Lógica propia verificada | runtime: falla si el usuario no ha consumido una baya (`consumedItem`); sin baya, `condition fails true` en las dos ediciones |
| 563 | 604 | Fertilizante | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): +1 Ataque y At. Esp. a los de tipo Planta con el trabajo nativo (mensajes del juego) |
| 564 | 605 | Red Viscosa | Lógica propia sin verificación suficiente | runtime: marca el bando del objetivo; al entrar un Pokémon que toca el suelo en ese bando, −1 Velocidad sin texto; la marca da traza en las dos ediciones, la bajada al entrar requiere un cambio de Pokémon y no se ha probado |
| 565 | 606 | Aguijón Letal | Lógica propia sin verificación suficiente | runtime: si el objetivo queda debilitado, +3 Ataque al final del turno; contra Magikarp salvaje el combate acaba antes del final del turno y no se pudo comprobar |
| 566 | 607 | Golpe Fantasma | Donante nativo verificado | manejadores del movimiento 467; Blanco 2 y Negro 2: Blanco 2 y Negro 2: «ha desaparecido en un abrir y cerrar de ojos» y el Placaje rival falla; el turno de carga usa la animación del ataque |
| 567 | 608 | Halloween | Lógica propia sin verificación suficiente | runtime: sin tercer tipo en Gen V, un objetivo de un solo tipo pasa a tener Fantasma como segundo tipo; con dos tipos no cambia; traza en las dos ediciones |
| 568 | 609 | Rugido de Guerra | Efecto verificado en ambas ediciones | Ataque y At. Esp. −1. Atraviesa Sustituto y activa la Mochila Escape de un aliado en dobles. [Pruebas](TESTS.md#última-palabra-y-mochila-escape-en-gen5-136) |
| 569 | 610 | Cortina Plasma | Lógica propia verificada | runtime: los movimientos Normales pasan a Eléctricos el resto del turno; el Placaje de Magikarp tras la Cortina Plasma da `type 0->12`, en las dos ediciones |
| 570 | 611 | Carga Parábola | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 571 | 612 | Condena Silvana | Lógica propia sin verificación suficiente | runtime: como Halloween, con Planta como segundo tipo de un objetivo de un solo tipo |
| 572 | 613 | Tormenta Floral | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 573 | 614 | Liofilización | Lógica propia verificada | runtime: supereficaz contra Agua; Blanco 2 y Negro 2: «¡Es muy eficaz!» contra Magikarp, Rayo Hielo como control «No es muy eficaz» |
| 574 | 615 | Voz Cautivadora | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 575 | 616 | Última Palabra | Lógica verificada en ambas ediciones | Gen5 136 con runtime 9a57e92. Baja Ataque y At. Esp. y cambia al usuario si hay reserva y el efecto modifica alguna etapa. Paquetes anteriores compatibles. Verificados en ambas ediciones Sustituto, Espejo Mágico, Amuleto Puro, Cuerpo Puro, Hierba Blanca, Respondón, Competitivo, Tenacidad, Protección y los límites de etapas. [Pruebas](TESTS.md#última-palabra-y-mochila-escape-en-gen5-136) |
| 576 | 617 | Reversión | Lógica propia parcialmente verificada | Invierte los siete niveles del objetivo y actualiza las copias del cliente por la cola nativa. Falla si todos los niveles son neutros. En ambas ediciones, tras Rizo Defensa, la Defensa de Magikarp pasa de +1 a −1. Sustituto bloquea la inversión. Falta validar el mensaje propio y las interacciones con redirección y reflejo. |
| 577 | 618 | Beso Drenaje | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 578 | 619 | Truco Defensa | Lógica propia verificada | runtime: protege su bando de los movimientos de estado rivales ese turno; Onda Trueno de Magikarp da `move 86 condition fails true` en las dos ediciones |
| 579 | 620 | Defensa Floral | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): +1 Defensa a los de tipo Planta con el trabajo nativo |
| 580 | 621 | Campo de Hierba | Lógica propia verificada | manejadores de Salpicadura; campo 5 turnos, «¡El terreno de combate se ha cubierto de hierba!» en las dos ediciones; Terratemblor contra Magikarp 4096 → 2048 y Fitoimpulso de Blastoise 4096 → 5325; sin la curación al final del turno |
| 581 | 622 | Campo de Niebla | Lógica propia verificada | manejadores de Salpicadura; campo 5 turnos; Dragoaliento contra Magikarp en el suelo 4096 → 2048 en las dos ediciones; sin la protección contra problemas de estado |
| 582 | 623 | Electrificación | Lógica propia verificada | runtime: el objetivo electrificado usa sus movimientos como Eléctricos ese turno (BattleMoveParamType); Magikarp electrifica a Charizard y su Placaje da `move 33 type 0->12`, en las dos ediciones |
| 583 | 624 | Carantoña | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 584 | 625 | Viento Feérico | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 585 | 626 | Fuerza Lunar | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 586 | 627 | Estruendo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 587 | 628 | Cerrojo Feérico | Lógica propia sin verificación suficiente | runtime: el usuario y el objetivo quedan atrapados (Mal de Ojo de 2 turnos); traza en las dos ediciones; sin probar el bloqueo del cambio |
| 588 | 629 | Escudo Real | Lógica propia parcialmente verificada | Protección nativa y bajada de Ataque de un nivel implementada tras bloquear contacto. Traza de reacción en Blanco 2 y Negro 2. Pendientes las interacciones con inmunidades y la cobertura completa de ataques de estado. |
| 589 | 630 | Camaradería | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 590 | 631 | Confidencia | Efecto verificado con Sustituto | At. Esp. −1 tras atravesar Sustituto en ambas ediciones. [Pruebas](TESTS.md#última-palabra-y-mochila-escape-en-gen5-136) |
| 591 | 632 | Tormenta de Diamantes | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 592 | 633 | Chorro de Vapor | Lógica propia verificada | Agua y 30 % de quemadura en el registro real. En ambas ediciones descongela al usuario y al objetivo. Con tirada garantizada en QA aplica quemadura y Velo Agua la bloquea. [Pruebas](TESTS.md#auditoría-de-combate-y-frontera-de-objetos--03122026) |
| 593 | 634 | Paso Dimensional | Donante nativo verificado | manejadores del movimiento 364; atraviesa protecciones como Amago; Blanco 2 y Negro 2: Blanco 2 y Negro 2: tras la Protección del rival, «el Magikarp salvaje se ha dejado engañar»; Calamidad como control queda bloqueada |
| 594 | 635 | Shuriken de Agua | Lógica de Showdown no aplicable | su función solo cambia a Greninja Ash, que no existe aquí |
| 595 | 636 | Llama Embrujada | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 596 | 637 | Barrera Espinosa | Lógica propia parcialmente verificada | Protección nativa y daño de 1/8 de los PS máximos al atacante que entra en contacto. Traza de reacción en ambas ediciones. |
| 597 | 638 | Niebla Aromática | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 598 | 639 | Onda Anómala | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 599 | 640 | Trampa Venenosa | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): −1 Ataque, At. Esp. y Velocidad con el trabajo nativo y el usuario como causante, así que Cuerpo Puro, Humo Blanco, Corte Fuerte (Ataque) y Neblina se aplican |
| 600 | 641 | Polvo Explosivo | Lógica propia verificada | Ascuas falla y la explosión resta un cuarto de los PS máximos de Magikarp. Negro 2: 17→13/17. Blanco 2: 18→14/18. |
| 601 | 642 | Geocontrol | Lógica propia verificada | datos de subidas propias (+2 At. Esp., Def. Esp. y Velocidad) con el bit de carga (MOVE_FLAG_CHARGE) y los manejadores de Viento Cortante (13) para el turno de carga, cuyo texto apaga el runtime; Negro 2: el primer turno sale «¡Ferroseed ha usado Geocontrol!» sin subidas, el segundo turno actúa solo y sube las tres características dos niveles; Blanco 2: trazas de los manejadores en las dos ediciones |
| 602 | 643 | Aura Magnética | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): +1 Defensa y Def. Esp. con Más o Menos, con el trabajo nativo; sin aliados aún |
| 603 | 644 | Paga Extra | Lógica de Showdown no aplicable | su efecto es dinero tras el combate |
| 604 | 645 | Campo Eléctrico | Lógica propia verificada | manejadores de Salpicadura; el runtime pone el campo 5 turnos y muestra «¡Se ha formado un campo de electricidad!»; Blanco 2 y Negro 2: Impactrueno de Blastoise 4096 → 5325 |
| 605 | 646 | Brillo Mágico | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 606 | 647 | Celebración | Lógica de Showdown no aplicable | sin efecto en combate |
| 607 | 648 | Manos Juntas | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 608 | 649 | Ojitos Tiernos | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 609 | 650 | Moflete Estático | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 610 | 651 | Clemencia | Donante nativo verificado | manejadores del movimiento 206; Blanco 2 y Negro 2: contra Magikarp de nivel 1 (`pasivas-qa/<ed>-nivel1.g5rp`) lo deja con 1 PS y no lo debilita en varios turnos; manejador conectado (traza) |
| 611 | 652 | Acoso | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 612 | 653 | Puño Incremento | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 613 | 654 | Ala Mortífera | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 614 | 655 | Mil Flechas | Lógica propia sin verificación suficiente | runtime: Tierra neutra contra Volador; sin prueba en combate y sin derribar a Levitación |
| 615 | 656 | Mil Temblores | Lógica propia sin verificación suficiente | runtime: al golpear atrapa al objetivo (condición de Mal de Ojo dependiente del usuario); traza en las dos ediciones; no se ha probado el bloqueo de la huida |
| 616 | 657 | Fuerza Telúrica | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 617 | 658 | Luz Aniquiladora | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 618 | 659 | Pulso Primigenio | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 619 | 660 | Filo del Abismo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 620 | 661 | Ascenso Draco | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 621 | 662 | Cerco Dimensión | Efectos verificados con la fila nueva | Hoopa Desatado reduce su Defensa y causa daño a través de Protección. Hoopa Contenido y otra especie gastan un PP sin causar daño ni reducir su Defensa. Probado en ambos juegos. El aviso de Protección conserva el nombre del donante Amago. [Pruebas](TESTS.md#cerco-dimensión-y-vendaval-gélido) |
| 659 | 700 | Recogearena | Donante nativo verificado | manejadores del movimiento 105; cura la mitad (dato añadido por el generador); sin el extra con tormenta de arena; Blanco 2 y Negro 2: «¡Ferroseed ha recuperado PS!» tras el Placaje |
| 660 | 701 | Escaramuza | Donante nativo verificado | manejadores del movimiento 252; Blanco 2 y Negro 2: golpea en el primer turno (PS de Magikarp bajan antes del Placaje); en el segundo, «¡Pero ha fallado!» |
| 661 | 702 | Búnker | Lógica propia parcialmente verificada | Protección nativa y veneno al bloquear contacto. Traza en las dos ediciones y estado visto en combate. Quedan controles adicionales de inmunidades. |
| 662 | 703 | Puntada Sombría | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 663 | 704 | Lariat Oscuro | Donante nativo sin verificar | manejadores del movimiento 498; ignora los niveles de Defensa y Evasión del objetivo |
| 664 | 705 | Aria Burbuja | Lógica propia sin verificación suficiente | runtime: si el objetivo ya estaba quemado al recibir el golpe, la quemadura se cura al empezar las comprobaciones del turno, antes de su daño (SC_OP_CURE_CONDITION, icono de estado y texto 0x108 escritos en la cola); traza `move 705 cures the burn of mon 12` en las dos ediciones; el texto no se ha capturado en pantalla |
| 665 | 706 | Martillo Hielo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 666 | 707 | Cura Floral | Donante nativo verificado | manejadores del movimiento 505; sin el aumento en campo de hierba; Blanco 2 y Negro 2: traza en las dos ediciones; en Blanco 2, «los PS del Magikarp salvaje están al máximo» |
| 667 | 708 | Fuerza Equina | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 668 | 709 | Absorbefuerza | Lógica propia verificada | manejadores de Divide Dolor reescritos: cura tanto como el Ataque del objetivo (con su nivel) y le baja un nivel; Charizard 17 → 19 en Blanco 2, trazas en las dos ediciones; sin texto propio |
| 669 | 710 | Cuchilla Solar | Donante nativo verificado | manejadores del movimiento 76; Blanco 2 y Negro 2: sin sol carga («ha absorbido luz solar»); con sol ataca en el mismo turno; el turno de carga usa la animación del ataque |
| 670 | 711 | Follaje | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 671 | 712 | Foco | Donante nativo sin verificar | manejadores del movimiento 266; atrae como Señuelo, sin elegir objetivo; en combates individuales muestra «¡Pero ha fallado!», como Señuelo |
| 672 | 713 | Hilo Venenoso | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 673 | 714 | Aguzar | Lógica propia verificada | runtime: el siguiente ataque del usuario hasta el final del turno siguiente es crítico (gancho BattleAlwaysCrit); Magikarp con Aguzar y Placaje, `critical hit for mon 12` en Negro 2 |
| 674 | 715 | Piñón Auxiliar | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): +1 Ataque y At. Esp. con Más o Menos, con el trabajo nativo; sin aliados aún |
| 675 | 716 | Golpe Mordaza | Lógica propia verificada | runtime: el objetivo no puede usar movimientos de sonido durante dos turnos; tras el golpe, Gruñido de Magikarp da `move 45 condition fails true`, en las dos ediciones |
| 676 | 717 | Bola de Polen | Lógica de Showdown no aplicable | en combates individuales solo ataca al rival, como la plantilla; curar a un aliado solo existe en dobles |
| 677 | 718 | Anclaje | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 678 | 719 | Campo Psíquico | Lógica propia verificada | manejadores de Salpicadura; campo 5 turnos; Confusión de Blastoise 4096 → 5325 en las dos ediciones; sin el bloqueo de movimientos con prioridad |
| 679 | 720 | Plancha | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 680 | 721 | Látigo Ígneo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 681 | 722 | Chulería | Donante nativo sin verificar | manejadores del movimiento 500 |
| 682 | 723 | Llama Final | Lógica propia verificada | runtime: falla si el usuario no es de tipo Fuego; al acabar el turno pierde ese tipo (si era el único pasa a Normal); Charizard 9/2 → 2/2 y el segundo uso falla, en las dos ediciones |
| 683 | 724 | Cambiavelocidad | Lógica propia sin verificación suficiente | runtime (BattleNoEffectCheck, flujo real): intercambia la Velocidad de usuario y objetivo; traza en las dos ediciones; sin texto propio |
| 684 | 725 | Cuerno Certero | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 685 | 726 | Purificación | Lógica propia verificada | manejadores de Divide Dolor reescritos: con el objetivo con problema de estado, cura la mitad de PS y el mensaje pasa a CURE_CONDITION; Blanco 2: «¡El Magikarp salvaje se ha curado del envenenamiento!» y Charizard 15 → 19; trazas en las dos ediciones |
| 686 | 727 | Danza Despertar | Lógica propia verificada | runtime: toma el primer tipo del usuario (gancho BattleMoveParamType, ov167 + 0x10780); Charizard, traza `move 727 type 0->9` en las dos ediciones |
| 687 | 728 | Núcleo Castigo | Lógica propia sin verificación suficiente | runtime: si el objetivo ya actuó este turno, suprime su habilidad (Bilis permanente); traza en las dos ediciones; sin probar con una habilidad visible |
| 688 | 729 | Patada Tropical | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 689 | 730 | Mandato | Lógica propia pendiente | onHit |
| 690 | 731 | Pico Cañón | Lógica propia verificada | runtime: desde que el turno ordena las acciones hasta que usa el movimiento, quien lo toque con un movimiento de contacto se quema (condición, icono, efecto y «se ha quemado», escritos en la cola); no quema a los de tipo Fuego, a los que ya tienen un problema de estado ni a los que tienen Velo Agua; sin el texto de calentar el pico; Blanco 2 y Negro 2: el Placaje de Magikarp lo quema (traza `move 731 burns mon 12`); en Blanco 2, el icono de quemadura y «¡El Magikarp salvaje se resiente de la quemadura!» |
| 691 | 732 | Fragor Escamas | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 692 | 733 | Martillo Dragón | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 693 | 734 | Giro Vil | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 694 | 735 | Velo Aurora | Donante nativo sin verificar | manejadores del movimiento 115; reduce como Reflejo solo el daño físico y no exige nieve; manejador conectado (traza) en las dos ediciones |
| 704 | 745 | Coraza Trampa | Lógica propia sin verificación suficiente | runtime: la trampa se pone al ordenar las acciones; si un ataque físico golpea al usuario antes de que actúe, el movimiento sale; si no, falla; actúa en su turno con prioridad -3, no justo después del golpe; Blanco 2 y Negro 2: con el Placaje de Magikarp, traza `trap triggered by move 33` y no falla; con Salpicadura falla siempre |
| 705 | 746 | Cañón Floral | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 706 | 747 | Psicocolmillo | Donante nativo verificado | manejadores del movimiento 280; Blanco 2 y Negro 2: «El efecto de Reflejo en el equipo enemigo se ha disipado» |
| 707 | 748 | Pataleta | Lógica propia verificada | runtime (battle_outcomes.rs, relevo Codex 10a8cda): ×2 si el turno anterior falló; Blanco 2 y Negro 2: 150 tras el retroceso de Sorpresa y 75 tras Protección |
| 708 | 749 | Hueso Sombrío | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 709 | 750 | Roca Veloz | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 710 | 751 | Hidroariete | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 711 | 752 | Láser Prisma | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 712 | 753 | Robasombra | Compilado, pendiente de beta | Hotfix 1 (`61b9ff2`): antes del daño pone a +6 como máximo las mejoras del objetivo, las quita (sin pasar por Cuerpo Puro ni Humo Blanco, que no protegen de un robo) y las suma al usuario con el trabajo nativo de cambio de etapas (HANDEX 14): Simple duplica, Respondón invierte, límite ±6 y mensajes del juego. Las bajadas del objetivo se quedan. Diferencia con Gen VII: Gen V no tiene «atraviesa Sustituto», así que el robo ocurre pero el daño lo recibe el sustituto. Protección lo bloquea entero. Antes copiaba las etapas sin texto, sin Simple ni Respondón. Sin probar en combate |
| 713 | 754 | Meteoimpacto | Lógica propia sin verificación suficiente | runtime: ignora solo las habilidades defensivas que implementa el runtime (Pelaje Recio, Peluche, Escamas de Hielo…), no las nativas de Gen V |
| 714 | 755 | Rayo Umbrío | Lógica propia sin verificación suficiente | runtime: ignora solo las habilidades defensivas que implementa el runtime, no las nativas de Gen V |
| 715 | 756 | Ojos Llorosos | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 716 | 757 | Electropunzada | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 717 | 758 | Furia Natural | Donante nativo verificado | manejadores del movimiento 162; Blanco 2 y Negro 2: deja a Magikarp a la mitad de PS y luego a un cuarto |
| 718 | 759 | Multiataque | Lógica propia parcialmente verificada | Tipo del Disco que lleva Silvally. Normal sin Disco y Fuego con Disco Fuego en las dos ediciones (01/12). |
| 720 | 761 | Cabeza Sorpresa | Lógica propia sin verificación suficiente | datos del generador: coste del 50 % de los PS máximos tras el golpe, como Metaláser; sin el daño a todos ni el coste al fallar |
| 721 | 762 | Puños Plasma | Lógica propia verificada | runtime: tras el golpe, los movimientos Normales pasan a Eléctricos el resto del turno; el Placaje de Charizard tras los Puños Plasma de Magikarp da `type 0->12`, en las dos ediciones |
| 722 | 763 | Géiser Fotónico | Lógica propia verificada | runtime: categoría física si el Ataque (con su nivel) supera al At. Esp. (gancho BattleMoveParamCategory, ov167 + 0x10790); Charizard, traza `category 2->1` en las dos ediciones; sin ignorar habilidades |
| 742 | 783 | Ferropuño Doble | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 744 | 785 | Cañón Dinamax | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 745 | 786 | Disparo Certero | Lógica de Showdown no aplicable | solo ignora redirecciones, que no existen en combates individuales |
| 746 | 787 | Presa Maxilar | Lógica propia sin verificación suficiente | runtime: al golpear atrapa a los dos; traza en las dos ediciones; no se ha probado el bloqueo de la huida |
| 747 | 788 | Atiborramiento | Lógica propia verificada | runtime: toma los manejadores de Tambor (187) y el runtime reescribe sus trabajos: el coste de PS pasa a ser comer la baya propia (FORCE_USE_ITEM, como Picoteo, con la baya consumida) y la subida, +2 de Defensa, sin el texto de Tambor; falla sin baya; como Tambor, también falla con la mitad de los PS o menos; Blanco 2 y Negro 2: traza `move 788 mon 0 eats item 155`; en Negro 2, «¡Ferroseed ha restaurado…!», 12 → 19/19 PS y la animación de subida |
| 748 | 789 | Bastión Final | Compilado, pendiente de beta | Hotfix 1 (`3a0cd82`): las cinco subidas usan el trabajo nativo de cambio de etapas (mensajes, Simple, Respondón, límite). Antes, lógica propia verificada con escritura directa; el segundo uso sigue fallando |
| 749 | 790 | Alquitranazo | Lógica propia sin verificación suficiente | runtime: marca al objetivo y su debilidad al Fuego duplica el daño de esos movimientos; la marca da traza en las dos ediciones, la debilidad no se ha probado; la bajada de Velocidad viene de los datos |
| 750 | 791 | Polvo Mágico | Lógica propia sin verificación suficiente | runtime: el objetivo pasa a tipo Psíquico; traza en las dos ediciones; sin texto propio |
| 751 | 792 | Dracoflechas | Lógica de Showdown no aplicable | en combates individuales golpea dos veces al objetivo, como la plantilla |
| 752 | 793 | Hora del Té | Lógica propia verificada | runtime: toma los manejadores de Tambor (187); sus dos primeros trabajos pasan a ser que cada combatiente en el campo coma su baya (FORCE_USE_ITEM, con la baya consumida) y el que no tiene baya queda sin efecto; falla si nadie tiene baya; como Tambor, también falla con la mitad de los PS o menos; Blanco 2 y Negro 2: traza `mon 0 eats item 155`; en Blanco 2, «¡Ferroseed ha restaurado…!» y 12 → 19/19 PS; la baya del rival no se ha probado |
| 753 | 794 | Octopresa | Lógica propia verificada | runtime: atrapa al objetivo (Mal de Ojo dependiente del usuario), le baja Defensa y Def. Esp. al final de cada turno y falla si ya está atrapado; trazas en las dos ediciones; sin texto propio |
| 754 | 795 | Electropico | Lógica propia verificada | runtime ×2 si el objetivo no ha actuado: Blanco 2 contra Magikarp de nivel 1 que aún no ha actuado, 4096 → 8192; Negro 2, con Magikarp actuando antes, ×1 |
| 755 | 796 | Branquibocado | Lógica propia sin verificación suficiente | runtime ×2 si el objetivo no ha actuado; sin prueba en combate |
| 756 | 797 | Cambio de Cancha | Lógica propia verificada | runtime: intercambia entre los bandos las ranuras de `sSideEffects` de ov169 (0x0689e960) y cambia de bando su objeto de evento; cambia Reflejo, Pantalla de Luz, Velo Sagrado, Neblina, Viento Afín, Púas, Púas Tóxicas, Trampa Rocas, los tres efectos de Voto y Red Viscosa; no cambia Conjuro, Vastaguardia ni Anticipo; Blanco 2 y Negro 2: el Reflejo de Magikarp pasa al bando del jugador (traza `swaps side effect 0 layers 0<->1`) y el siguiente Reflejo de Magikarp ya no falla (`1<->1`) |
| 775 | 816 | Estruendo Escama | Lógica propia verificada | manejadores de Tambor reescritos por el runtime: cuesta 1/3 de los PS máximos y sube +1 todo; Charizard 19 → 13 en Blanco 2, trazas `rewrites work 8/14` en las dos ediciones; sin texto propio |
| 776 | 817 | Plancha Corporal | Lógica propia verificada | runtime: la estadística de ataque se escala por Defensa/Ataque del usuario con sus niveles; traza 4096 → 5585 (Negro 2) y 6144 (Blanco 2) según las estadísticas de cada guardado |
| 777 | 818 | Decoración | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 778 | 819 | Batería Asalto | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 779 | 820 | Cepo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 780 | 821 | Balón Ígneo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 781 | 822 | Tajo Supremo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 782 | 823 | Embate Supremo | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 783 | 824 | Rueda Aural | Lógica de Showdown no aplicable | Mutapetito no se sortea, así que Morpeko siempre está en forma Saciada y Rueda Aural es de tipo Eléctrico como en la plantilla |
| 784 | 825 | Vasto Impacto | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 785 | 826 | Punzada Rama | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 786 | 827 | Amplificador | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 787 | 828 | Ácido Málico | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 788 | 829 | Fuerza G | Lógica propia verificada | runtime ×1,5 con Gravedad; traza 4096 → 6144 tras la Gravedad del rival y sin cambio sin ella, en las dos ediciones |
| 789 | 830 | Choque Anímico | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 790 | 831 | Cautivapor | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 791 | 832 | Gota Vital | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 792 | 833 | Obstrucción | Lógica propia parcialmente verificada | Protección nativa y bajada de Defensa de dos niveles implementada al contacto. Traza de reacción en las dos ediciones. Quedan las interacciones con habilidades que impiden, reflejan o invierten bajadas. |
| 793 | 834 | Irreverencia | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 794 | 835 | Asalto Estelar | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 795 | 836 | Rayo Infinito | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 796 | 837 | Metaláser | Lógica propia verificada | datos del generador: coste del 50 % de los PS máximos (byte de curación negativo, MOVE_PARAM_HP_COST) tras el golpe; Charizard 19 → 9 en Blanco 2; si falla no cobra el coste |
| 797 | 838 | Vasta Fuerza | Lógica propia verificada | runtime ×1,5 con Campo Psíquico y usuario en el suelo (con el ×1,3 del campo, 4096 → 7987) en las dos ediciones; sin el golpe a todos en dobles |
| 798 | 839 | Allanador Férreo | Lógica propia verificada | runtime: quita el campo al golpear (traza «clears terrain 1») y falla sin campo (`condition fails true`), en las dos ediciones |
| 799 | 840 | Ráfaga Escamas | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 800 | 841 | Rayo Meteórico | Donante nativo verificado | manejadores del movimiento 13; carga como Viento Cortante; sin la subida de At. Esp. al cargar; Blanco 2 y Negro 2: carga un turno y golpea en el siguiente sin volver al menú |
| 801 | 842 | Moluscañón | Lógica propia sin verificación suficiente | runtime: categoría física si el Ataque supera al At. Esp. del usuario (Showdown compara el daño contra el objetivo); traza `category 2->1` en las dos ediciones |
| 802 | 843 | Bruma Explosiva | Donante nativo verificado | manejadores del movimiento 153; el runtime suma ×1,5 en Campo de Niebla, sin prueba; Blanco 2 y Negro 2: traza en las dos ediciones; en Negro 2, el usuario se debilita tras el golpe |
| 803 | 844 | Fitoimpulso | Lógica propia verificada | runtime: +1 de prioridad con Campo de Hierba; traza «priority 7->8» y Fitoimpulso golpea antes que Magikarp en el segundo turno, en las dos ediciones |
| 804 | 845 | Alto Voltaje | Lógica propia verificada | runtime ×2 con Campo Eléctrico y objetivo en el suelo; traza 4096 → 8192 en las dos ediciones |
| 805 | 846 | Pulso de Campo | Lógica propia verificada | runtime ×2 con campo y usuario en el suelo, y tipo del campo (gancho BattleMoveParamType); con Campo de Niebla, traza `type 0->18` y 4096 → 8192 en las dos ediciones |
| 806 | 847 | Golpe Rastrero | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 807 | 848 | Envidia Ardiente | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 808 | 849 | Desahogo | Lógica propia verificada | ×2 tras Gruñido y etapa inferior a la de referencia. Con Respondón, Gruñido sube la etapa del Ataque y se mantiene el factor base. Probado en ambas ediciones. |
| 809 | 850 | Poltergeist | Lógica propia verificada | runtime: falla si el objetivo no lleva objeto (gancho BattleNoEffectCheck); contra Magikarp salvaje, `move 850 condition fails true` en las dos ediciones |
| 810 | 851 | Gas Corrosivo | Lógica propia sin verificación suficiente | runtime: quita el objeto del objetivo; traza en las dos ediciones; sin texto propio ni la excepción de objetos fijos |
| 811 | 852 | Motivación | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 812 | 853 | Viraje | Donante nativo sin verificar | manejadores del movimiento 369 |
| 813 | 854 | Triple Axel | Donante nativo verificado | manejadores del movimiento 167; Blanco 2 y Negro 2: «N.º de golpes: 3» |
| 814 | 855 | Ala Bis | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 815 | 856 | Arenas Ardientes | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla; no descongela al objetivo |
| 816 | 857 | Cura Selvática | Donante nativo verificado | manejadores del movimiento 105; cura un cuarto al usuario (datos del generador); no cura problemas de estado ni a los aliados; Blanco 2 y Negro 2: «¡Ferroseed ha recuperado PS!» tras el Placaje |
| 817 | 858 | Golpe Oscuro | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 818 | 859 | Azote Torrencial | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 819 | 860 | Electrojaula | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 820 | 861 | Dracoenergía | Donante nativo verificado | manejadores del movimiento 284; Blanco 2 y Negro 2: con los PS llenos deja a Magikarp en rojo; con 3/19 PS apenas le quita vida (`dracoenergia-entero` y `-herido`); manejador conectado (traza); potencia no medida |
| 821 | 862 | Mirada Heladora | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 822 | 863 | Furia Candente | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 823 | 864 | Patada Relámpago | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 824 | 865 | Lanza Glacial | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 825 | 866 | Orbes Espectro | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 826 | 867 | Conjuro Funesto | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 827 | 868 | Garra Nociva | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 828 | 869 | Asalto Barrera | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 829 | 870 | Cambiapoder | Donante nativo verificado | manejadores del movimiento 379; intercambia Ataque y Defensa como Truco Fuerza, sin el intercambio especial; Blanco 2 y Negro 2: «¡Ferroseed ha cambiado su Ataque por su Defensa!» |
| 830 | 871 | Hachazo Pétreo | Lógica propia verificada | runtime: al usarse deja Trampa Rocas en el bando del objetivo (BattleHandler_AddSideEffect llamado sobre un trabajo propio); Blanco 2: «¡El equipo enemigo está rodeado de piedras puntiagudas!»; trazas en las dos ediciones; se pone antes del golpe |
| 831 | 872 | Ciclón Primavera | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 832 | 873 | Poder Místico | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 833 | 874 | Erupción de Ira | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 834 | 875 | Envite Acuático | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 835 | 876 | Clorofiláser | Lógica propia sin verificación suficiente | datos del generador: coste del 50 % de los PS máximos tras el golpe, como Metaláser |
| 836 | 877 | Viento Carámbano | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 837 | 878 | Danza Triunfal | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 838 | 879 | Arremetida | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 839 | 880 | Mil Púas Tóxicas | Donante nativo verificado | manejadores del movimiento 474; sin el 50 % de veneno; Blanco 2 y Negro 2: Charizard con Punto Tóxico: cuando el Placaje de Magikarp lo envenena, la traza de potencia pasa de 4096 a 8192 (Blanco 2); en Negro 2 no llegó a envenenarse |
| 840 | 881 | Ala Aural | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 841 | 882 | Rencor Reprimido | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 842 | 883 | Retracción | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 843 | 884 | Triple Flecha | Efectos nativos verificados con la fila nueva | El generador escribe 50% para la bajada de Defensa y 30% para el retroceso. En ambas ediciones se observaron activaciones y controles sin efecto en el juego. Los paquetes anteriores conservan la fila histórica. [Pruebas](TESTS.md#auditoría-de-las-275-filas-de-movimientos) |
| 844 | 885 | Marcha Espectral | Donante nativo sin verificar | manejadores del movimiento 506; sin el 30 % de quemadura |
| 845 | 886 | Tajo Metralla | Lógica propia verificada | runtime: al usarse deja una capa de Púas en el bando del objetivo; trazas `hazard 6 on side 1 added 1` en las dos ediciones; se pone antes del golpe |
| 846 | 887 | Vendaval Gélido | Efecto de Velocidad verificado con la fila nueva | Baja la Velocidad al 30% y quita de la fila la confusión heredada de Vendaval. Probados aciertos con y sin bajada en ambos juegos. Queda el comportamiento con climas. [Pruebas](TESTS.md#cerco-dimensión-y-vendaval-gélido) |
| 847 | 888 | Electormenta | Donante nativo sin verificar | manejadores del movimiento 87; manejador conectado (traza) |
| 848 | 889 | Simún de Arena | Donante nativo sin verificar | manejadores del movimiento 542 |
| 849 | 890 | Plegaria Lunar | Donante nativo verificado | manejadores del movimiento 105; cura un cuarto al usuario (datos del generador); no cura problemas de estado ni a los aliados; Blanco 2 y Negro 2: «¡Ferroseed ha recuperado PS!» tras el Placaje; manejador conectado (traza); mismos datos y donante que Cura Selvática |
| 850 | 891 | Bálsamo Osado | Donante nativo verificado | manejadores del movimiento 347; sube At. Esp. y Def. Esp. (datos añadidos por el generador); no cura el problema de estado; Blanco 2 y Negro 2: «¡El Ataque Especial de Ferroseed ha subido!» y «¡La Defensa Especial de Ferroseed ha subido!» |
| 851 | 892 | Teraexplosión | Lógica de Showdown no aplicable | sin teracristalización, siempre Normal |
| 852 | 893 | Telatrampa | Lógica propia parcialmente verificada | Protección nativa y bajada de Velocidad de un nivel implementada al contacto. Traza de reacción en las dos ediciones. Falta validar las restricciones de la protección y las interacciones con habilidades. |
| 853 | 894 | Patada Hacha | Donante nativo verificado | manejadores del movimiento 136; sin el 30 % de confusión; Blanco 2 y Negro 2: contra Protección, «se ha protegido» y Charizard pierde PS (19 → 10); al fallar, «¡Ferroseed ha fallado y se ha caído!» |
| 854 | 895 | Homenaje Póstumo | Lógica propia verificada | En ambas ediciones, 0, 1 y 2 aliados debilitados producen ×1, ×2 y ×3, con golpe y consumo de PP. Queda probar que los debilitamientos seguidos de reanimación se cuenten correctamente. |
| 855 | 896 | Fotocolisión | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 856 | 897 | Oído Cocina | Lógica de Showdown no aplicable | necesita a Tatsugiri con Comandar en dobles |
| 857 | 898 | Puño Jet | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 858 | 899 | Extracto Picante | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 859 | 900 | Quemarrueda | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 860 | 901 | Proliferación | Lógica propia sin verificación suficiente | datos del generador: de 1 a 10 golpes al azar; contra Magikarp lo debilita sin que se viera el recuento de golpes |
| 861 | 902 | Pirueta Helada | Lógica propia sin verificación suficiente | runtime: quita el campo al golpear, con el mismo código que Rodillo de Acero; sin prueba propia |
| 862 | 903 | Asalto Espadón | Lógica propia verificada | runtime: el usuario recibe el doble de daño hasta el final del turno siguiente; el Placaje de Magikarp da `target takes double ratio 4096->8192` en las dos ediciones; sin el fallo seguro de precisión |
| 863 | 904 | Plegaria Vital | Lógica propia parcialmente verificada | Selector antes de ejecutar, «REVIVIR» con G5IT actualizado y cancelación comprobada. En ambas ediciones confirmar el objetivo le restaura 9 PS y consume 1 PP. Cancelar permite usar otro movimiento y conserva los PP. Los dos bancos del guardado conservan el resultado. Pendientes formatos múltiples y selección de la IA. [Pruebas](QA_RELEVO_CLAUDE.md#plegaria-vital-904) |
| 864 | 905 | Salazón | Lógica propia verificada | runtime: el objetivo queda salado hasta que sale del campo y pierde 1/8 de sus PS cada turno (1/4 si es Agua o Acero); el daño se escribe en la cola del servidor en `ServerEvent_CheckWeatherDamage`, antes de `ServerControl_CheckFainted`; Blanco 2 y Negro 2: trazas `move 905 hurts mon 12`, la barra de Magikarp baja y el motor lo debilita |
| 865 | 906 | Triple Inmersión | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 866 | 907 | Giro Mortífero | Donante nativo sin verificar | manejadores del movimiento 229; quita trampas; sin el veneno |
| 867 | 908 | Decalcomanía | Donante nativo verificado | manejadores del movimiento 272; Blanco 2 y Negro 2: aviso «Herbogénesis de Ferroseed» y «¡Ferroseed ha copiado Herbogénesis!»; al repetirlo, «¡Pero ha fallado!» |
| 868 | 909 | Deslome | Lógica propia verificada | manejadores de Tambor reescritos: cuesta la mitad de PS y sube +2 Ataque, At. Esp. y Velocidad; trazas `rewrites work 14/4` en las dos ediciones; sin texto propio |
| 869 | 910 | Genufendiente | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 870 | 911 | Truco Floral | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 871 | 912 | Canto Ardiente | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 872 | 913 | Danza Acuática | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 873 | 914 | Furia Taurina | Donante nativo verificado | manejadores del movimiento 280; rompe pantallas como Demolición; sin el tipo por forma; Blanco 2 y Negro 2: contra el Reflejo de Magikarp, «El efecto de Reflejo en el equipo enemigo se ha disipado» |
| 874 | 915 | Fiebre Dorada | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 875 | 916 | Psicohojas | Lógica propia sin verificación suficiente | runtime ×1,5 con Campo Eléctrico; sin prueba en combate |
| 876 | 917 | Hidrovapor | Lógica propia verificada | runtime ×1,5 con sol en lugar de ×0,5; traza 4096 → 12288 con Sequía en las dos ediciones |
| 877 | 918 | Calamidad | Donante nativo verificado | manejadores del movimiento 162; Blanco 2 y Negro 2: Magikarp a la mitad de PS |
| 878 | 919 | Nitrochoque | Lógica propia verificada | runtime ×4/3 en supereficaz; Blanco 2 y Negro 2: neutro contra Magikarp, sin cambio |
| 879 | 920 | Electroderrape | Lógica propia verificada | runtime ×4/3 en supereficaz; Blanco 2 y Negro 2: 4096 → 5461 contra Magikarp |
| 880 | 921 | Autotomía | Lógica propia verificada | runtime: toma los manejadores de Relevo (226); antes de su efecto de posición, el runtime cobra la mitad de los PS, crea un sustituto de un cuarto (como `ServerControl_Substitute`, con «¡… ha creado un sustituto!») y deja las características a 0, así que al relevo solo pasa el sustituto; falla con la mitad de los PS o menos o sin otro Pokémon; Blanco 2 y Negro 2: traza `pays 10 HP for a substitute of 4`; en Negro 2, Charizard 19 → 9 PS, el jugador elige el relevo y el segundo Pokémon sale con el muñeco del sustituto |
| 881 | 922 | Fría Acogida | Donante nativo verificado | manejadores del movimiento 258; invoca la nieve; sin el cambio de Pokémon; Blanco 2 y Negro 2: traza en las dos ediciones; en Blanco 2, «¡Ha empezado a nevar!» |
| 882 | 923 | Limpieza General | Donante nativo verificado | manejadores del movimiento 349; sube Ataque y Velocidad (datos añadidos por el generador); no retira trampas ni sustitutos; Blanco 2 y Negro 2: «¡El Ataque de Ferroseed ha subido!» y la Velocidad |
| 883 | 924 | Paisaje Nevado | Donante nativo verificado | manejadores del movimiento 258; Blanco 2 y Negro 2: «¡Ha empezado a nevar!» y sin daño por clima |
| 884 | 925 | Brinco | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 885 | 926 | Abrecaminos | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 886 | 927 | Agua Fría | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 887 | 928 | Hipertaladro | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 888 | 929 | Láser Doble | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 889 | 930 | Puño Furia | Lógica propia verificada | runtime: ×(1 + golpes recibidos en el combate, máximo 6); trazas 4096 → 8192 tras un Placaje y 12288 tras dos (Negro 2); contra Salpicadura, 4096 en las dos ediciones |
| 890 | 931 | Cañón Armadura | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 891 | 932 | Espada Lamento | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 892 | 933 | Electropalmas | Lógica propia verificada | runtime: falla si el usuario no es de tipo Eléctrico y lo pierde al acabar el turno; Charizard falla siempre, en las dos ediciones |
| 893 | 934 | Martillo Colosal | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 894 | 935 | Resarcimiento | Donante nativo verificado | manejadores del movimiento 368; Blanco 2 y Negro 2: Blastoise, más lento, recibe el Placaje (19 → 17) y devuelve daño a Magikarp |
| 895 | 936 | Tajo Acuático | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 896 | 937 | Pirochoque | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 897 | 938 | Ominochoque | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 898 | 939 | Ponzochoque | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 899 | 940 | Pugnachoque | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 900 | 941 | Feerichoque | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 901 | 942 | Luna Roja | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 902 | 943 | Cañón Batidor | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla; no descongela al objetivo |
| 903 | 944 | Bomba Caramelo | Lógica propia sin verificación suficiente | runtime: −1 Velocidad al objetivo al final de tres turnos; traza `speed 6->5` en las dos ediciones; sin texto propio |
| 904 | 945 | Garrote Liana | Tipo por forma verificado | Agua en Fuente, Fuego en Horno y Roca en Cimiento. Planta en Turquesa y en otra especie. Probado con las formas existentes y controles de inmunidad en ambos juegos. Las máscaras equipables siguen pendientes. [Pruebas](TESTS.md#garrote-liana-por-forma) |
| 905 | 946 | Electrorrayo | Donante nativo verificado | manejadores del movimiento 13; carga como Viento Cortante; sin la subida de At. Esp. ni el ataque inmediato con lluvia; Blanco 2 y Negro 2: carga un turno y golpea en el siguiente |
| 906 | 947 | Teraclúster | Lógica de Showdown no aplicable | sin Terapagos teracristalizado, siempre Normal |
| 907 | 948 | Láser Veleidoso | Lógica propia sin verificación suficiente | runtime: 30 % de doble potencia con BattleRandom, solo fuera de la simulación de la IA; en la prueba no salió el doble |
| 908 | 949 | Llama Protectora | Lógica propia parcialmente verificada | Protección nativa y quemadura al bloquear contacto. Traza de reacción en ambas ediciones. Quedan pruebas de inmunidad y de ataques que la protección debe dejar pasar. |
| 909 | 950 | Relámpago Súbito | Donante nativo verificado | manejadores del movimiento 389; Blanco 2 y Negro 2: contra Placaje golpea primero; contra Salpicadura «¡Pero ha fallado!» |
| 910 | 951 | Filo Potente | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 911 | 952 | Tajo Taquión | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 912 | 953 | Prensa Metálica | Donante nativo verificado | manejadores del movimiento 378; Blanco 2 y Negro 2: traza: manejador de Estrujón y potencia × 100/120 (4096 → 3413) |
| 913 | 954 | Bramido Dragón | Lógica de Showdown no aplicable | solo afecta a aliados; en combates individuales no tiene objetivo |
| 914 | 955 | Canto Encantador | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 915 | 956 | Cólera Ardiente | Lógica propia sin verificación suficiente | runtime: misma regla que Pataleta (×2 si el turno anterior falló); sin prueba en combate |
| 916 | 957 | Plancha Voltaica | Donante nativo verificado | manejadores del movimiento 136; sin la parálisis del 30 %; Blanco 2 y Negro 2: traza en las dos ediciones; en Negro 2, «¡Es muy eficaz!» y Magikarp se debilita |
| 917 | 958 | Psicorruido | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
| 918 | 959 | Palma Rauda | Donante nativo verificado | manejadores del movimiento 389; falla si el objetivo no ataca, sin exigir que use prioridad; el 100 % de retroceso viene de los datos; Blanco 2 y Negro 2: contra Salpicadura «¡Pero ha fallado!» |
| 919 | 960 | Cadena Virulenta | Plantilla de datos | sin lógica especial en Showdown; datos, banderas y efectos secundarios en la plantilla |
### Control de Chorro de Vapor en el relevo de Gen5 105

Chorro de Vapor (633) tiene quemadura como efecto secundario. Las dos ediciones aplican la quemadura al control y conservan al objetivo sin estado con Velo Agua o Termoconversión. El caso usa una probabilidad de QA del 100 % para forzar la comprobación. La descongelación como efecto distinto queda pendiente de una prueba semántica. Las animaciones donantes siguen vigentes. [Pruebas](QA_RELEVO_CLAUDE.md#verificación-independiente-de-b8f0c3d)

### Controles de objetos en Gen5 111–112

Viento Feérico (625) registró potencia 4915/4096 con Pluma Feérica. En las copias de QA con tipo Agua o Normal, se conservó 4096/4096 con el mismo equipable. Campo Eléctrico (645) activó Semilla Electro antes del ataque rival en los replays de ambas ediciones y respetó Torpeza y Respondón. Quedan los respectivos controles con cambios y formatos múltiples. Las animaciones donantes se conservan. [Pruebas](TESTS.md#semillas-de-campo-y-gen5-112)

## Clasificación de Beta 2 Hotfix 1 (09/12/2026)

Correspondencia de los estados de la tabla con las seis clases que pide el hotfix. Este hotfix no añade animaciones propias de movimientos ni toca B2MA.

| Clase | Estados de la tabla | Movimientos |
| --- | --- | ---: |
| Completo | Lógica propia verificada, Donante nativo verificado, Efecto o Lógica verificada en ambas ediciones, Lógica de Showdown no aplicable | 51 − 1 + 31 + 7 + 11 = 99 |
| Parcial | Lógica propia parcialmente verificada, Donante nativo sin verificar | 9 + 10 = 19 |
| Pendiente | Lógica propia pendiente | 1 |
| Compilado, pendiente de beta | Las siete filas cambiadas en el hotfix (Robasombra, Bastión Final, Trampa Venenosa, Fertilizante, Defensa Floral, Aura Magnética, Piñón Auxiliar) | 7 |
| Verificado antes | Plantilla de datos, verificada por muestreo en betas anteriores | 121 |
| Pendiente de beta | Lógica propia sin verificación suficiente (implementada, con traza, sin un caso que la distinga en combate) | 34 − 6 = 28 |

Total: 275. Las cuentas parten de los totales de la cabecera. Bastión Final salía de «verificada» y las otras seis de «sin verificación suficiente».

### Auditoría de movimientos incompletos con cambios de características

Se revisaron los movimientos con lógica propia que escribían las etapas directamente, sin el trabajo nativo. Esos no daban mensaje y no respetaban Simple, Respondón, Cuerpo Puro, Humo Blanco, Corte Fuerte, Neblina ni Sustituto. Los siete de arriba ya usan `change_stage` (`src/nds/abilities.rs`), que crea el trabajo HANDEX 14 (STAT_CHANGE) y lo procesa con el manejador nativo del overlay 167 (`0x134d0`), igual en las dos ediciones.

Sigue pendiente de beta:

- comprobar cada uno en combate individual, doble, triple, rotación y Coliseo;
- los aliados de Aura Magnética y Piñón Auxiliar;
- el mensaje de Robasombra cuando el objetivo no tiene mejoras.
