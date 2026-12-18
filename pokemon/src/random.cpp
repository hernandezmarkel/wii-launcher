#include "wl/pokemon/model.h"
#include "wl/mods/json.h"

#include <algorithm>
#include <set>

namespace wl::pokemon {

using C = Category;
using O = Option;
const std::array<Field, static_cast<std::size_t>(O::Count)> fields{{
    {O::Legendary,C::Own,"legendary","Incluir legendarios","Permite legendarios en el catálogo elegible.",0,1,0,nullptr},
    {O::Mythical,C::Own,"mythical","Incluir singulares","Permite singulares en el catálogo elegible.",0,1,0,nullptr},
    {O::Ultra,C::Own,"ultra","Incluir Ultraentes","Requiere generaciones y catálogo compatibles.",0,1,0,nullptr},
    {O::BstMin,C::Own,"bstMin","BST mínimo","0 deja el límite inferior sin fijar.",0,9999,0,nullptr},
    {O::BstMax,C::Own,"bstMax","BST máximo","0 deja el límite superior sin fijar.",0,9999,0,nullptr},
    {O::BstMinExclusive,C::Own,"bstMinExclusive","Excluir el valor mínimo","El límite inferior es inclusivo por defecto.",0,1,0,nullptr},
    {O::BstMaxExclusive,C::Own,"bstMaxExclusive","Excluir el valor máximo","El límite superior es inclusivo por defecto.",0,1,0,nullptr},
    {O::Wild,C::Wild,"wild","Pokémon salvajes","Correspondencia global: cada especie original pasa a ser siempre la misma. Aleatorios: cada hueco por separado. Por zona: una correspondencia distinta en cada zona.",0,4,1,"Sin cambios\0Correspondencia global (potencia similar)\0Correspondencia global\0Aleatorios\0Correspondencia por zona\0"},
    {O::WildRestricted,C::Own,"wildRestricted","Limitar salvajes por etapa","El sustituto tiene la misma etapa evolutiva y la misma capacidad de evolucionar.",0,1,0,nullptr},
    {O::Starter,C::Starters,"starter","Pokémon iniciales","«Según potencia y etapa» usa los ajustes propios de iniciales.",0,4,1,"Sin cambios\0Aleatorios (totalmente)\0Según potencia y etapa\0Personalizados\0Aleatorios (básicos con dos evoluciones)\0"},
    {O::StarterPower,C::Own,"starterPower","Potencia de los iniciales","Con «Según potencia y etapa».",0,2,0,"Sin límite\0Similar\0Baja\0"},
    {O::StarterStage,C::Own,"starterStage","Etapa de los iniciales","Con «Según potencia y etapa».",0,2,0,"Cualquiera\0Primera etapa\0Sin evolución\0"},
    {O::TrainerDifficulty,C::Foes,"trainerDifficulty","Pokémon de los entrenadores","«Similar» y «Alta» son los modos propios: potencia parecida o algo mayor que la original.",0,7,1,"Sin cambios\0Similar\0Alta\0Aleatorios\0Aleatorios (distribución uniforme)\0Aleatorios (uniforme, historia principal)\0Por tipo\0Por tipo (gimnasios y Alto Mando)\0"},
    {O::TrainerSize,C::Own,"trainerSize","Límite normal del equipo","0 conserva el tamaño original. Los Pokémon extra se suman aparte.",0,6,0,nullptr},
    {O::TrainerEvolution,C::Own,"trainerEvolution","Ajustar etapa por nivel","Los Pokémon de los entrenadores evolucionan si su nivel lo permite.",0,1,0,nullptr},
    {O::TrainerBosses,C::Own,"trainerBosses","Restringir jefes","Los jefes conservan el tamaño de su equipo y no suben de dificultad.",0,1,1,nullptr},
    {O::Abilities,C::Traits,"abilities","Habilidades","Sortea las dos habilidades normales de cada especie.",0,1,1,"Sin cambios\0Aleatorias\0"},
    {O::WonderGuard,C::Traits,"banWonderGuard","Excluir Superguarda","ZX lo llama «Permitir Superguarda» (al revés).",0,1,1,nullptr},
    {O::Hidden,C::Own,"hidden","Sortear también la habilidad oculta","ZX no la cambia.",0,1,0,nullptr},
    {O::EvolveAbility,C::Traits,"evolveAbility","Al evolucionar","«Conservar» equivale a «Seguir evoluciones» de ZX.",0,1,0,"Conservar habilidad\0Sortear otra habilidad\0"},
    {O::Moves,C::Moves,"moves","Movimientos por nivel","«Aleatorios» usa los ajustes propios de potencia, precisión, tipo y STAB.",0,3,1,"Sin cambios\0Aleatorios (prefiriendo el tipo)\0Aleatorios (totalmente)\0Solo Metrónomo\0"},
    {O::Power,C::Own,"power","Potencia de los movimientos sorteados","Respecto al movimiento original del hueco.",0,2,1,"Original\0Similar\0Libre\0"},
    {O::Accuracy,C::Own,"accuracy","Precisión mínima","0 deja la precisión sin filtro.",0,100,0,nullptr},
    {O::Type,C::Own,"type","Tipo del movimiento sorteado","Criterio del conjunto de movimientos, no del tipo de la especie.",0,2,0,"Cualquiera\0Mismo tipo que el original\0Del tipo del Pokémon\0"},
    {O::Stab,C::Own,"stab","Priorizar STAB","Prioriza movimientos del tipo del Pokémon.",0,1,1,nullptr},
    {O::Offensive,C::Own,"offensive","Reservar un movimiento ofensivo","El primer movimiento de cada especie hace daño.",0,1,1,nullptr},
    {O::TmCompatibility,C::Machines,"tmCompatibility","Compatibilidad con MT y MO","Las MO se conservan salvo con «Total». «Aleatoria» mantiene la cantidad original de cada especie.",0,4,1,"Sin cambios\0Aleatoria\0Aleatoria (prefiriendo el tipo)\0Aleatoria (totalmente)\0Total\0"},
    {O::Ground,C::Items,"ground","Objetos del suelo","Los objetos clave, las MT y las MO no cambian.",0,3,0,"Sin cambios\0Aleatorios\0Barajar\0Aleatorios (distribución uniforme)\0"},
    {O::Held,C::Own,"held","Objetos equipados (salvajes y entrenadores)","Opción propia anterior a la paridad con ZX.",0,1,0,nullptr},
    {O::Shops,C::Items,"shops","Objetos de las tiendas","Las tiendas de MT y las básicas no cambian.",0,2,0,"Sin cambios\0Aleatorios\0Barajar\0"},
    {O::Gifts,C::Own,"gifts","Regalos y premios","Sortea los objetos normales que entregan entrenadores y otros personajes. Conserva los objetos clave.",0,1,1,nullptr},
    {O::Tms,C::Own,"tms","Barajar las MT como objetos","Las MT del suelo y de los regalos cambian de sitio entre sí.",0,1,0,nullptr},
    {O::LevelCap,C::Own,"levelCap","Level Caps","El cap vigente y el siguiente hito los proporciona el motor.",0,2,0,"Informativo\0Bloqueo EXP\0Estricto\0"},
    {O::Nuzlocke,C::Own,"nuzlocke","Seguimiento Nuzlocke","Los dupes por familia no consumen captura. Fallar el primer encuentro válido la consume.",0,2,0,"Manual\0Asistido\0Estricto\0"},
    {O::Progressive,C::Own,"progressive","Progresión de especies","Iniciales de primera etapa y potencia baja. Los Pokémon elegidos para un hueco se ajustan a su potencia y etapa originales.",0,1,0,nullptr},
    {O::TrainerExtras,C::Own,"trainerExtras","Pokémon extra de rivales y jefes","Añade miembros a rivales y jefes verificados hasta un máximo de seis.",0,5,0,nullptr},
    {O::WildDynamic,C::Own,"wildDynamic","Encuentros dinámicos (estilo Añil)","Cada encuentro se sortea en el momento entre todas las especies elegibles, con los filtros y la progresión. Conserva niveles y formas de encuentro.",0,1,0,nullptr},
    // --- Rasgos de los Pokémon ---
    {O::BaseStats,C::Traits,"baseStats","Estadísticas base","Barajar cambia el orden de las seis. Aleatorias reparte de nuevo el total, que no cambia.",0,2,0,"Sin cambios\0Barajar\0Aleatorias\0"},
    {O::BaseStatsFollow,C::Traits,"baseStatsFollow","Seguir evoluciones","Las evoluciones conservan el reparto de su preevolución.",0,1,0,nullptr},
    {O::BaseStatsEvoRandom,C::Traits,"baseStatsEvoRandom","Sortear lo que suma la evolución","Con «Seguir evoluciones», lo que gana el Pokémon al evolucionar se reparte al azar.",0,1,0,nullptr},
    {O::ExpCurves,C::Traits,"expCurves","Unificar curvas de experiencia","Los legendarios quedan en «Lenta» en las dos primeras.",0,3,0,"No\0Legendarios: lenta\0Legendarios fuertes: lenta\0Todos los Pokémon\0"},
    {O::ExpCurve,C::Traits,"expCurve","Curva de experiencia","La que reciben los demás Pokémon.",0,5,0,"Medio rápida\0Errática\0Fluctuante\0Medio lenta\0Rápida\0Lenta\0"},
    {O::Types,C::Traits,"types","Tipos de los Pokémon","«Siguen la evolución» conserva el tipo dentro de cada familia.",0,2,0,"Sin cambios\0Aleatorios (siguen la evolución)\0Aleatorios (totalmente)\0"},
    {O::ForceDualTypes,C::Traits,"forceDualTypes","Forzar dos tipos","Todos los Pokémon tienen dos tipos distintos.",0,1,0,nullptr},
    {O::BanTrapping,C::Traits,"banTrapping","Prohibir habilidades de atrapar","Sombra Trampa, Trampa Arena e Imán.",0,1,0,nullptr},
    {O::BanNegative,C::Traits,"banNegative","Prohibir habilidades negativas","Ausente, Flaqueza, Pereza, Indeciso, Gula… (lista propia).",0,1,0,nullptr},
    {O::BanBad,C::Traits,"banBad","Prohibir habilidades malas","Las que casi nunca tienen efecto en combate (lista propia).",0,1,0,nullptr},
    {O::EnsureTwoAbilities,C::Traits,"ensureTwoAbilities","Asegurar dos habilidades","Las dos habilidades normales son distintas.",0,1,0,nullptr},
    {O::CombineAbilities,C::Traits,"combineAbilities","Agrupar habilidades parecidas","Las habilidades con el mismo efecto cuentan como una en el sorteo (Espesura, Mar Llamas, Torrente…).",0,1,0,nullptr},
    {O::Evolutions,C::Traits,"evolutions","Evoluciones","«En cada nivel»: cada Pokémon evoluciona al subir un nivel.",0,2,0,"Sin cambios\0Aleatorias\0Aleatorias en cada nivel\0"},
    {O::EvoSimilar,C::Traits,"evoSimilar","Evoluciones de potencia similar","El BST de la evolución se parece al de la original.",0,1,0,nullptr},
    {O::EvoSameType,C::Traits,"evoSameType","Evoluciones del mismo tipo","La evolución comparte al menos un tipo con la preevolución.",0,1,0,nullptr},
    {O::EvoMaxThree,C::Traits,"evoMaxThree","Como mucho tres etapas","Ninguna cadena pasa de tres Pokémon.",0,1,0,nullptr},
    {O::EvoForceChange,C::Traits,"evoForceChange","Forzar el cambio","Ninguna evolución sorteada coincide con la original.",0,1,0,nullptr},
    {O::EvoImpossible,C::Traits,"evoImpossible","Cambiar evoluciones imposibles","Las de intercambio pasan a ser por nivel o por objeto.",0,1,0,nullptr},
    {O::EvoEasier,C::Traits,"evoEasier","Evoluciones más fáciles","Las de nivel alto y las de amistad evolucionan antes.",0,1,0,nullptr},
    {O::EvoNoTime,C::Traits,"evoNoTime","Quitar evoluciones por hora","Las de día o de noche funcionan a cualquier hora.",0,1,0,nullptr},
    // --- Iniciales, estáticos e intercambios ---
    {O::StarterCustom1,C::Starters,"starterCustom1","Inicial personalizado 1","Número de especie (con «Personalizados»).",0,1131,0,nullptr},
    {O::StarterCustom2,C::Starters,"starterCustom2","Inicial personalizado 2","Número de especie (con «Personalizados»).",0,1131,0,nullptr},
    {O::StarterCustom3,C::Starters,"starterCustom3","Inicial personalizado 3","Número de especie (con «Personalizados»).",0,1131,0,nullptr},
    {O::Statics,C::Starters,"statics","Pokémon estáticos","Legendarios del juego, regalos y Pokémon que esperan en el mapa.",0,3,0,"Sin cambios\0Intercambiar legendarios y normales\0Aleatorios (totalmente)\0Aleatorios (potencia similar)\0"},
    {O::StaticLimitLegendaries,C::Starters,"staticLimitLegendaries","Limitar legendarios de la historia","Los legendarios de la historia se sustituyen por legendarios.",0,1,0,nullptr},
    {O::Static600,C::Starters,"static600","Sortear también los de BST 600 o más","Con «Intercambiar legendarios y normales».",0,1,0,nullptr},
    {O::StaticLevels,C::Starters,"staticLevels","Modificar el nivel de los estáticos (%)","De −50 a 50. 0 no cambia.",-50,50,0,nullptr},
    {O::Trades,C::Starters,"trades","Intercambios del juego","Los Pokémon que dan y piden los personajes.",0,2,0,"Sin cambios\0Solo el que te dan\0El que te dan y el que piden\0"},
    {O::TradeNicknames,C::Starters,"tradeNicknames","Motes aleatorios","Para los Pokémon de los intercambios.",0,1,0,nullptr},
    {O::TradeOts,C::Starters,"tradeOts","Entrenadores originales aleatorios","Para los Pokémon de los intercambios.",0,1,0,nullptr},
    {O::TradeIvs,C::Starters,"tradeIvs","IV aleatorios","Para los Pokémon de los intercambios.",0,1,0,nullptr},
    {O::TradeItems,C::Starters,"tradeItems","Objetos aleatorios","Para los Pokémon de los intercambios.",0,1,0,nullptr},
    // --- Movimientos y sets ---
    {O::MovePower,C::Moves,"movePower","Potencia de los movimientos","Cambia los datos del movimiento en todo el juego.",0,1,0,nullptr},
    {O::MoveAccuracy,C::Moves,"moveAccuracy","Precisión de los movimientos","Cambia los datos del movimiento en todo el juego.",0,1,0,nullptr},
    {O::MovePp,C::Moves,"movePp","PP de los movimientos","Cambia los datos del movimiento en todo el juego.",0,1,0,nullptr},
    {O::MoveTypes,C::Moves,"moveTypes","Tipo de los movimientos","Cambia los datos del movimiento en todo el juego.",0,1,0,nullptr},
    {O::MoveCategory,C::Moves,"moveCategory","Categoría de los movimientos","Físico o especial, en los movimientos que hacen daño.",0,1,0,nullptr},
    {O::GuaranteedMoves,C::Moves,"guaranteedMoves","Movimientos asegurados a nivel 1","0 desactiva; de 2 a 4 movimientos.",0,4,0,nullptr},
    {O::ReorderDamaging,C::Moves,"reorderDamaging","Ordenar los movimientos de daño","Los de más potencia se aprenden más tarde.",0,1,0,nullptr},
    {O::NoGameBreaking,C::Moves,"noGameBreaking","Sin movimientos que rompen el juego","Bomsónico y Furia Dragón (lista propia). Los OHKO ya están siempre fuera.",0,1,0,nullptr},
    {O::GoodDamaging,C::Moves,"goodDamaging","Porcentaje de buenos movimientos de daño","0 desactiva. Potencia 75 o más y precisión 85 o más.",0,100,0,nullptr},
    // --- Pokémon rivales ---
    {O::TrainerSimilar,C::Foes,"trainerSimilar","Intentar potencia similar","Con los modos aleatorios y por tipo.",0,1,0,nullptr},
    {O::TrainerTypeWeight,C::Foes,"trainerTypeWeight","Pesar los tipos por número de Pokémon","Con «Por tipo».",0,1,0,nullptr},
    {O::TrainerNoLegendaries,C::Foes,"trainerNoLegendaries","Sin legendarios","Los entrenadores no reciben legendarios.",0,1,0,nullptr},
    {O::TrainerNoEarlyWonderGuard,C::Foes,"trainerNoEarlyWonderGuard","Sin Superguarda al principio","Hasta el nivel 20.",0,1,0,nullptr},
    {O::TrainerNames,C::Foes,"trainerNames","Nombres de entrenador aleatorios","Mezcla los nombres de los entrenadores normales.",0,1,0,nullptr},
    {O::TrainerClassNames,C::Foes,"trainerClassNames","Nombres de clase aleatorios","Mezcla los nombres de las clases de entrenador.",0,1,0,nullptr},
    {O::TrainerFullyEvolved,C::Foes,"trainerFullyEvolved","Evolución completa desde el nivel","0 desactiva. Desde ese nivel, todos están en su última etapa.",0,100,0,nullptr},
    {O::TrainerLevels,C::Foes,"trainerLevels","Modificar el nivel (%)","De −50 a 50. 0 no cambia.",-50,50,0,nullptr},
    {O::LeagueUnique,C::Foes,"leagueUnique","Pokémon únicos en la Liga","Cuántos Pokémon de cada miembro de la Liga no salen en ningún otro entrenador.",0,2,0,nullptr},
    {O::ExtrasBoss,C::Foes,"extrasBoss","Pokémon extra para jefes","Líderes, Alto Mando y campeón. Hasta seis en total.",0,5,0,nullptr},
    {O::ExtrasImportant,C::Foes,"extrasImportant","Pokémon extra para entrenadores importantes","Rivales y Equipo Plasma. Hasta seis en total.",0,5,0,nullptr},
    {O::ExtrasRegular,C::Foes,"extrasRegular","Pokémon extra para entrenadores normales","Hasta seis en total.",0,5,0,nullptr},
    {O::ItemsBoss,C::Foes,"itemsBoss","Objetos para jefes","Cada Pokémon lleva un objeto.",0,1,0,nullptr},
    {O::ItemsImportant,C::Foes,"itemsImportant","Objetos para entrenadores importantes","Cada Pokémon lleva un objeto.",0,1,0,nullptr},
    {O::ItemsRegular,C::Foes,"itemsRegular","Objetos para entrenadores normales","Cada Pokémon lleva un objeto.",0,1,0,nullptr},
    {O::ItemsConsumable,C::Foes,"itemsConsumable","Solo consumibles","Bayas y objetos de un uso.",0,1,0,nullptr},
    {O::ItemsSensible,C::Foes,"itemsSensible","Objetos con sentido","Sin objetos que perjudican a quien los lleva.",0,1,0,nullptr},
    {O::ItemsHighest,C::Foes,"itemsHighest","Solo el de nivel más alto","Solo el Pokémon de más nivel lleva objeto.",0,1,0,nullptr},
    {O::DoubleBattles,C::Foes,"doubleBattles","Combates dobles","Los entrenadores con dos o más Pokémon combaten en doble.",0,1,0,nullptr},
    {O::BetterMovesets,C::Foes,"betterMovesets","Mejores movimientos","Los entrenadores mejoran algunos movimientos con opciones de nivel, MT y huevo. La mejora es moderada y crece con la aventura, sin repetir siempre los más fuertes.",0,1,0,nullptr},
    // --- Pokémon salvajes ---
    {O::WildRestriction,C::Wild,"wildRestriction","Restricción","«Atrápalos a todos» reparte todas las especies antes de repetir.",0,3,0,"Ninguna\0Potencia similar\0Atrápalos a todos\0Zonas por tipo\0"},
    {O::WildTimeBased,C::Wild,"wildTimeBased","Encuentros por estación","Cada estación del año se sortea por separado.",0,1,0,nullptr},
    {O::WildNoLegendaries,C::Wild,"wildNoLegendaries","Sin legendarios","Los salvajes no son legendarios.",0,1,0,nullptr},
    {O::WildCatchRate,C::Wild,"wildCatchRate","Ratio de captura mínimo","0 desactiva. Del 1 (un poco más fácil) al 5 (captura casi segura).",0,5,0,nullptr},
    {O::WildItems,C::Wild,"wildItems","Objetos de los salvajes aleatorios","Los objetos que pueden llevar los Pokémon salvajes.",0,1,0,nullptr},
    {O::WildBanBadItems,C::Wild,"wildBanBadItems","Prohibir objetos malos","Para los objetos de los salvajes.",0,1,0,nullptr},
    {O::WildShaking,C::Wild,"wildShaking","Equilibrar la hierba que se mueve","Los Pokémon de la hierba que se mueve se eligen con la potencia del hueco.",0,1,0,nullptr},
    {O::WildLevels,C::Wild,"wildLevels","Modificar el nivel (%)","De −50 a 50. 0 no cambia.",-50,50,0,nullptr},
    // --- MT, MO y tutores ---
    {O::TmMoves,C::Machines,"tmMoves","Movimientos de las MT","Las MO no cambian.",0,1,0,"Sin cambios\0Aleatorios\0"},
    {O::TmFullHm,C::Machines,"tmFullHm","Compatibilidad total con MO","Todos pueden aprender todas las MO.",0,1,0,nullptr},
    {O::TmSanity,C::Machines,"tmSanity","Coherencia de MT y nivel","Si un Pokémon aprende por nivel el movimiento de una MT, también es compatible con ella.",0,1,0,nullptr},
    {O::TmKeepField,C::Machines,"tmKeepField","Conservar las MT de campo","Las MT con uso fuera de combate no cambian.",0,1,0,nullptr},
    {O::TmGoodDamaging,C::Machines,"tmGoodDamaging","Porcentaje de buenos movimientos de daño","0 desactiva.",0,100,0,nullptr},
    {O::TmNoGameBreaking,C::Machines,"tmNoGameBreaking","Sin movimientos que rompen el juego","Para las MT.",0,1,0,nullptr},
    {O::TmFollow,C::Machines,"tmFollow","Seguir evoluciones","Las evoluciones conservan la compatibilidad de su preevolución.",0,1,0,nullptr},
    {O::Tutors,C::Machines,"tutors","Movimientos de los tutores","Los cuatro tutores de movimientos de Blanco 2 y Negro 2.",0,1,0,"Sin cambios\0Aleatorios\0"},
    {O::TutorSanity,C::Machines,"tutorSanity","Coherencia de tutores y nivel","Si un Pokémon aprende por nivel un movimiento de tutor, también es compatible.",0,1,0,nullptr},
    {O::TutorKeepField,C::Machines,"tutorKeepField","Conservar los tutores de campo","Los movimientos con uso fuera de combate no cambian.",0,1,0,nullptr},
    {O::TutorGoodDamaging,C::Machines,"tutorGoodDamaging","Porcentaje de buenos movimientos de daño","0 desactiva.",0,100,0,nullptr},
    {O::TutorNoGameBreaking,C::Machines,"tutorNoGameBreaking","Sin movimientos que rompen el juego","Para los tutores.",0,1,0,nullptr},
    {O::TutorFollow,C::Machines,"tutorFollow","Seguir evoluciones","Para la compatibilidad con tutores.",0,1,0,nullptr},
    {O::TutorCompatibility,C::Machines,"tutorCompatibility","Compatibilidad con tutores","",0,3,0,"Sin cambios\0Aleatoria (prefiriendo el tipo)\0Aleatoria (totalmente)\0Total\0"},
    // --- Objetos ---
    {O::GroundBanBad,C::Items,"groundBanBad","Prohibir objetos malos","Para los objetos del suelo.",0,1,0,nullptr},
    {O::ShopBanOp,C::Items,"shopBanOp","Prohibir objetos demasiado fuertes","Caramelos Raros, Huevo Suerte, Restos… (lista propia).",0,1,0,nullptr},
    {O::ShopBanBad,C::Items,"shopBanBad","Prohibir objetos malos","Para las tiendas.",0,1,0,nullptr},
    {O::ShopBanRegular,C::Items,"shopBanRegular","Prohibir los objetos normales de tienda","Poké Balls, pociones y curas básicas.",0,1,0,nullptr},
    {O::ShopBalancePrices,C::Items,"shopBalancePrices","Equilibrar precios","Pendiente de decisión: los precios son tuyos.",0,1,0,nullptr},
    {O::ShopEvolution,C::Items,"shopEvolution","Asegurar objetos de evolución","Piedras y objetos de evolución en alguna tienda.",0,1,0,nullptr},
    {O::ShopXItems,C::Items,"shopXItems","Asegurar objetos X","Ataque X, Defensa X… en alguna tienda.",0,1,0,nullptr},
    {O::Pickup,C::Items,"pickup","Objetos de Recogida","Lo que encuentran los Pokémon con Recogida.",0,1,0,"Sin cambios\0Aleatorios\0"},
    {O::PickupBanBad,C::Items,"pickupBanBad","Prohibir objetos malos","Para Recogida.",0,1,0,nullptr},
    // --- Ajustes varios ---
    {O::FastestText,C::Misc,"fastestText","Texto instantáneo","El texto aparece de golpe.",0,1,0,nullptr},
    {O::BanLuckyEgg,C::Misc,"banLuckyEgg","Prohibir el Huevo Suerte","No sale en objetos aleatorios.",0,1,0,nullptr},
    {O::NoFreeLuckyEgg,C::Misc,"noFreeLuckyEgg","Sin Huevo Suerte de regalo","El que regala el juego pasa a ser otro objeto.",0,1,0,nullptr},
    {O::BanBigManiac,C::Misc,"banBigManiac","Prohibir objetos para vender","Pepitas, Perlas y demás objetos que solo sirven para vender.",0,1,0,nullptr},
    {O::UpdateTypeChart,C::Misc,"updateTypeChart","Tabla de tipos moderna","Acero ya no resiste Fantasma ni Siniestro.",0,1,0,nullptr},
    {O::NationalDex,C::Misc,"nationalDex","Pokédex Nacional desde el principio","",0,1,0,nullptr},
    {O::RunningShoes,C::Misc,"runningShoes","Correr sin deportivas","Se puede correr desde el principio.",0,1,0,nullptr},
    {O::ChallengeMode,C::Misc,"challengeMode","Forzar el modo difícil","Los entrenadores usan el nivel del modo difícil.",0,1,0,nullptr},
    {O::NoLowHpMusic,C::Misc,"noLowHpMusic","Sin música de PS bajos","",0,1,0,nullptr},
    {O::BadgeScaling,C::Own,"badgeScaling","Dificultad por medallas","Los salvajes suben de etapa con el nivel de la zona: solo primeras etapas hasta la 2.ª medalla, segundas hasta la 5.ª y después sobre todo segundas y terceras. Líderes (desde el 3.º), Alto Mando y campeón llevan seis Pokémon de su tipo, movimientos decentes y objetos acordes a su equipo.",0,1,0,nullptr},
    {O::WonderTrades,C::Starters,"wonderTrades","Intercambios prodigiosos","Los personajes que piden un intercambio aceptan cualquier Pokémon y dan otro al azar en el momento (de nivel parecido, sin legendarios ni singulares). Sus diálogos solo sugieren la sorpresa. Requiere un Gen5 que lo admita.",0,1,0,nullptr},
    {O::WonderTradePcBoxes,C::Starters,"wonderTradePcBoxes","Elegir el Pokémon desde las cajas del PC","En los intercambios prodigiosos, elige en las cajas del PC el Pokémon que vas a entregar.",0,1,0,nullptr},
}};

RandomConfig::RandomConfig() {
    for (const auto& field : fields) (*this)[field.option] = field.initial;
}
void apply_preset(RandomConfig& config, std::string_view preset) {
    for (const auto& field : fields) config[field.option] = field.initial;
    config.preset = preset;
    config.algorithm.clear();
    config.species_exclude.clear();
    config.bst_exceptions.clear();
    config.ability_exclude.clear();
    config.move_exclude.clear();
    if (preset == "balanced") {
        config[O::Hidden] = 1;
        config[O::Ground] = 1;
        config[O::WildRestricted] = 1;
        config[O::Progressive] = 1;
        config[O::BadgeScaling] = 1;
    } else if (preset == "chaos") {
        config[O::Wild] = 2;
        config[O::Legendary] = 1;
        config[O::Mythical] = 1;
        config[O::Power] = 2;
        for (const auto item : {O::Ground, O::Held, O::Shops, O::Gifts, O::Tms}) config[item] = 1;
    }
}

namespace {
// Opciones añadidas después de Beta 1 (progresión, extras, encuentros dinámicos y las de paridad con ZX): a su valor
// inicial no se escriben, así las configuraciones antiguas no cambian y siguen dando la misma partida.
bool optional_option(O option) { return option >= O::Progressive; }
bool token(std::string_view value, std::size_t max_size) {
    return value.size() <= max_size && std::all_of(value.begin(), value.end(), [](char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
               (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '+';
    });
}
bool contains(const std::vector<int>& ids, int id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}
bool valid_ids(const std::vector<int>& ids) {
    return ids.size() <= 1025 && std::all_of(ids.begin(), ids.end(), [](int id) { return id > 0 && id <= 1000000; }) &&
           std::set<int>(ids.begin(), ids.end()).size() == ids.size();
}
bool in_bst(const RandomConfig& c, int bst) {
    const int low = c[O::BstMin], high = c[O::BstMax];
    return (!low || bst > low || (bst == low && !c[O::BstMinExclusive])) &&
           (!high || bst < high || (bst == high && !c[O::BstMaxExclusive]));
}
using mods::Json;
using List = std::vector<int> RandomConfig::*;
constexpr std::array<std::pair<const char*, List>, 4> lists{{
    {"speciesExclude", &RandomConfig::species_exclude}, {"bstExceptions", &RandomConfig::bst_exceptions},
    {"abilityExclude", &RandomConfig::ability_exclude}, {"moveExclude", &RandomConfig::move_exclude}
}};
}

std::vector<std::string> validate(const RandomConfig& c, const std::vector<Species>* catalog) {
    std::vector<std::string> errors;
    auto* edition = find_edition(c.edition);
    if (!edition) errors.emplace_back("Edición desconocida.");
    const auto possible = edition ? (1u << (c.expansion ? 9 : edition->generation)) - 1 : 0;
    if (!c.generations || (c.generations & ~possible)) errors.emplace_back("Selecciona generaciones válidas para la edición y expansión.");
    if (!token(c.seed, 64)) errors.emplace_back("Semilla inválida. Usa hasta 64 letras ASCII, números, puntos, guiones o +.");
    if (!token(c.algorithm, 64) || !token(c.catalog, 64) || !token(c.rom_revision, 64))
        errors.emplace_back("Identidad de algoritmo, catálogo o revisión inválida.");
    if (!c.items_sha256.empty() &&
        (!c.expansion || c.items_sha256.size() != 64 ||
         !std::all_of(c.items_sha256.begin(), c.items_sha256.end(), [](char ch) {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
         })))
        errors.emplace_back("Huella del catálogo de objetos inválida.");
    if (c.preset != "classic" && c.preset != "balanced" && c.preset != "chaos" && c.preset != "custom")
        errors.emplace_back("Preset desconocido.");
    for (const auto& field : fields)
        if (c[field.option] < field.minimum || c[field.option] > field.maximum)
            errors.emplace_back(std::string(field.name) + " fuera de rango.");
    const int low = c[O::BstMin], high = c[O::BstMax];
    if ((low && high && static_cast<std::int64_t>(low) + c[O::BstMinExclusive] > static_cast<std::int64_t>(high) - c[O::BstMaxExclusive]) ||
        (!low && c[O::BstMinExclusive]) || (!high && c[O::BstMaxExclusive]))
        errors.emplace_back("El intervalo BST es vacío o excluye un extremo sin fijar.");
    if (c[O::WildDynamic] && !c[O::Wild])
        errors.emplace_back("Los encuentros dinámicos necesitan que los encuentros salvajes no sean los originales.");
    if (c[O::GuaranteedMoves] == 1) errors.emplace_back("Movimientos asegurados a nivel 1: elige 0 o de 2 a 4.");
    if (c[O::WildDynamic] && (c[O::WildRestriction] >= 2 || c[O::Wild] >= 3))
        errors.emplace_back("Encuentros dinámicos: cada encuentro ya se sortea en el momento; no se combinan con «Aleatorios por hueco», «Por zona», «Atrápalos a todos» ni «Zonas por tipo».");
    if (c[O::Starter] == 3) {
        const int a = c[O::StarterCustom1], b = c[O::StarterCustom2], d = c[O::StarterCustom3];
        if (!a || !b || !d || a == b || a == d || b == d)
            errors.emplace_back("Iniciales personalizados: indica tres especies distintas.");
    }
    for (const auto& [key, member] : lists)
        if (!valid_ids(c.*member)) errors.emplace_back(std::string("Lista de identificadores inválida: ") + key);
    for (int id : c.bst_exceptions)
        if (contains(c.species_exclude, id)) {
            errors.emplace_back("Una misma especie está excluida y marcada como excepción BST.");
            break;
        }
    if (catalog && std::none_of(catalog->begin(), catalog->end(), [&](const Species& s) {
        return s.generation >= 1 && s.generation <= 9 && (c.generations & (1u << (s.generation - 1))) &&
               (!s.legendary || c[O::Legendary]) && (!s.mythical || c[O::Mythical]) &&
               (!s.ultra || c[O::Ultra]) && !contains(c.species_exclude, s.id) &&
               (in_bst(c, s.bst) || contains(c.bst_exceptions, s.id));
    })) errors.emplace_back("Ninguna especie del catálogo seleccionado cumple los filtros.");
    return errors;
}

std::string export_random(const RandomConfig& c, bool include_seed) {
    Json json = Json::object(), options = Json::object();
    json.set("schema", schema_version);
    json.set("kind", "wii-launcher.pokemon.random");
    json.set("edition", c.edition);
    json.set("preset", c.preset);
    json.set("algorithm", c.algorithm);
    json.set("catalog", c.catalog);
    json.set("romRevision", c.rom_revision);
    json.set("expansion", c.expansion);
    json.set("generations", c.generations);
    if (include_seed) {
        json.set("seed", c.seed);
        if (!c.items_sha256.empty()) json.set("itemsSha256", c.items_sha256);
    }
    for (const auto& field : fields) {
        // Las configuraciones de Beta 1 carecen de estas claves. Si están a cero,
        // su ausencia conserva la representación de la configuración histórica.
        if (optional_option(field.option) && c[field.option] == field.initial) continue;
        options.set(field.key, c[field.option]);
    }
    json.set("options", std::move(options));
    for (const auto& [key, member] : lists) {
        auto values = c.*member;
        std::sort(values.begin(), values.end());
        auto array = Json::array();
        for (int id : values) array.push(id);
        json.set(key, std::move(array));
    }
    return json.dump();
}

bool import_random(std::string_view data, RandomConfig& settings, std::string& error) {
    if (data.size() > 64 * 1024) {
        error = "La configuración supera 64 KiB.";
        return false;
    }
    Json json;
    if (!mods::parse_json(std::string(data), json, error, {64 * 1024, 8, 240, 5000})) return false;
    const auto fail = [&error](const char* detail) { error = detail; return false; };
    if (!json.is_object() || json["schema"].num() != schema_version || json["kind"].str() != "wii-launcher.pokemon.random")
        return fail("Formato o versión de configuración no compatible.");
    if (json.size() != 14u + json.has("seed") + json.has("itemsSha256"))
        return fail("Campos desconocidos o ausentes en la configuración.");

    RandomConfig incoming;
    for (const auto* key : {"edition", "preset", "algorithm", "catalog", "romRevision"})
        if (!json[key].is_string()) return fail("Falta una identidad de configuración válida.");
    incoming.edition = json["edition"].str();
    incoming.preset = json["preset"].str();
    incoming.algorithm = json["algorithm"].str();
    incoming.catalog = json["catalog"].str();
    incoming.rom_revision = json["romRevision"].str();
    if (json.has("seed") && !json["seed"].is_string()) return fail("La semilla debe ser texto.");
    if (json.has("itemsSha256")) {
        if (!json.has("seed") || !json["itemsSha256"].is_string() || json["itemsSha256"].str().empty())
            return fail("La huella de objetos requiere una configuración con semilla.");
        incoming.items_sha256 = json["itemsSha256"].str();
    }
    incoming.seed = json["seed"].str();
    const auto generations = json["generations"].num(-1);
    if (!json["expansion"].is_bool() || generations < 1 || generations > 0x1ff)
        return fail("Expansión o generaciones inválidas.");
    incoming.expansion = json["expansion"].boolean();
    incoming.generations = static_cast<std::uint16_t>(generations);
    const auto& options = json["options"];
    std::size_t optional = 0, present = 0;
    for (const auto& field : fields)
        if (optional_option(field.option)) { ++optional; present += options.has(field.key); }
    if (!options.is_object() || options.size() != fields.size() - optional + present)
        return fail("Opciones incompletas o desconocidas.");
    for (const auto& field : fields) {
        if (optional_option(field.option) && !options.has(field.key)) continue;
        if (!options[field.key].is_int()) return fail("Opción desconocida o fuera de rango.");
        const auto value = options[field.key].num(-1);
        if (value < field.minimum || value > field.maximum) return fail("Opción desconocida o fuera de rango.");
        incoming[field.option] = static_cast<int>(value);
    }
    for (const auto& [key, member] : lists) {
        if (!json[key].is_array() || json[key].size() > 1025) return fail("Lista de exclusiones inválida.");
        for (const auto& entry : json[key].elements()) {
            const auto id = entry.num(-1);
            if (id <= 0 || id > 1000000) return fail("Identificador inválido.");
            (incoming.*member).push_back(static_cast<int>(id));
        }
    }
    const auto errors = validate(incoming);
    if (!errors.empty()) return fail(errors.front().c_str());
    if (!json.has("seed")) incoming.seed = settings.seed;
    settings = std::move(incoming);
    error.clear();
    return true;
}

}  // namespace wl::pokemon
