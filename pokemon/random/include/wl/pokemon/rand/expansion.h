#pragma once
// Generador de la expansión de especies (Gen VI–IX) para Blanco 2 / Negro 2. Toma el catálogo común,
// los datos de PokeAPI (CSV fijados por commit) y los sprites convertidos (G5SP), y produce un parche G5RP
// con las especies nuevas en índices internos propios. Todo se genera en el equipo del usuario: ni las
// fuentes ni el resultado se versionan ni se publican.
#include "wl/pokemon/rand/catalog.h"
#include "wl/pokemon/rand/nds.h"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace wl::pokemon::rand {

// Primer índice interno libre de verdad: hasta (s - 2) · 20 = 15065 los gráficos son de formas y paletas.
inline constexpr int kExpansionFirstIndex = 756;
inline constexpr int kExpansionFirstNational = 650;
inline constexpr int kExpansionLastNational = 1025;
inline constexpr std::size_t kDexHeightMessages = 451, kDexWeightMessages = 471;
inline constexpr int kDexMeasurementCapacity = 135;
inline constexpr int kPersonalFormFile = 28, kPersonalFormCount = 32;
inline constexpr int kMaxStoredForms = 32;  // cinco bits, incluida la forma base
inline constexpr int kAlcremieIndex = 975;
inline constexpr int kAlcremieFormCount = 63;
inline constexpr int kAlcremieCapacity = 139;
inline constexpr int kAlcremieFirstSweet = 726;
inline constexpr int kDragonsMaw = 263;
// Habilidades por encima de 255 con efecto propio en el motor. Son las únicas mayores de 255 que se
// sortean: Transistor, Mandíbula Dragón, Sal Purificadora, Carga Rocosa y Cortante (capacidad 23);
// Termoconversión, Cuerpo Horneado, Surcavientos y Geofagia (capacidad 30); los cuatro Tesoros del
// Desastre (capacidad 31).
inline constexpr int kOwnWideAbilities[] = {256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
                                            280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 308,
                                            305, 307, 309, 310, 311, 312, 313, 314};
inline constexpr int kLastOwnWideAbility = 314;
// Donante nativo que conserva una habilidad ancha con efecto propio: Sal Purificadora usa Defensa
// Hoja (102), cuyo requisito de sol responde el runtime (capacidad 25).
// Termoconversión usa Justiciero (154); Cuerpo Horneado, Electromotor (78); Surcavientos, Herbívoro
// (157), y Geofagia, Absorbe Elec (10). El runtime cambia el tipo y la subida de cada donante.
inline int own_wide_donor(int id) {
    switch (id) {
    case 264: case 265: return 153;  // Autoestima (Relincho Blanco igual; Relincho Negro con Ataque Especial)
    case 270: return 154;
    case 272: return 102;
    case 273: return 78;
    case 274: return 157;
    case 284: case 285: case 286: case 287: return 57;  // Más: presencia en el campo
    case 297: return 10;
    // Capacidad 68: Velo Pastel (Inmunidad), Unidad Ecuestre (Autoestima), Latido Oricalco (Sequía),
    // Ojo Mental (Intrépido), Néctar Dulce (Intimidación), Cadena Tóxica (Toque Tóxico), Salpicante
    // (Cuerpo Llama) y Cola Armadura (Insonorizar, con la regla de Regia Presencia).
    case 257: return 17;
    case 266: case 267: return 153;
    case 288: return 70;
    case 296: return 43;
    case 299: return 113;
    case 300: return 22;
    case 302: return 143;
    case 311: return 49;
    // Capacidad 69: Disemillar, Dinamo, Energía Eólica y Coraza Ira (Justiciero, reescrito por el runtime);
    // Piel Dragontina (Normalidad, como las -ate).
    case 269: case 271: case 277: case 280: return 154;
    case 309: return 96;
    // Capacidad 70: Olor Persistente (Justiciero, contacto), Impulso Anguila (Levitación).
    case 268: return 154;
    case 291: return 3;    // Rumia: Impulso, reescrito por el runtime (capacidad 92)
    case 295: return 154;  // Capa Tóxica: Justiciero, reescrito por el runtime (capacidad 71)
    case 312: return 26;
    default: return 0;
    }
}
inline bool own_wide_ability(int id) {
    for (int a : kOwnWideAbilities)
        if (a == id) return true;
    return false;
}
inline constexpr std::size_t kAbilityMapHeader = 8;
inline constexpr int kGen5FairyType = 18;   // el 17 es «sin tipo» en Gen V
// Movimientos nuevos: número nacional 560–919 → índice interno 601 + (n − 560); 560–600 son animaciones
// de estados en a/0/6/5 y no pueden ser movimientos.
inline constexpr int kExpansionFirstMoveIndex = 601;
inline constexpr int kExpansionFirstMoveNumber = 560;
inline int expansion_move_index(int number) { return number < kExpansionFirstMoveNumber ? number : kExpansionFirstMoveIndex + number - kExpansionFirstMoveNumber; }
inline int expansion_index(int national) { return kExpansionFirstIndex + national - kExpansionFirstNational; }

struct ExpansionSources {
    ReferenceCatalog catalog;                 // import_showdown ya validado
    std::string learnsets_json;               // learnsets.json de Showdown
    std::string moves_json;                   // moves.json de Showdown (efectos de los movimientos nuevos)
    std::string items_js;                     // items.js de Showdown (megapiedras: «megaStone»); puede faltar
    bool new_moves = true;                    // añadir los movimientos posteriores a Gen V
    bool real_abilities = true;               // IDs modernos con texto propio y soporte del runtime
    std::filesystem::path pokeapi_csv;        // carpeta con los CSV de PokeAPI
    std::filesystem::path sprites;            // carpeta con <número>.g5sp (puede faltar alguno)
    bool fairy = true;                        // tipo Hada real (18); false: Hada → Normal
    std::filesystem::path ui;                 // carpeta con hada.idx y hada.pal (icono de tipo Hada); puede faltar
    int qa_starter = 0;                       // solo QA: número nacional que sustituye a los tres iniciales
    std::vector<int> qa_moves;                // solo QA: movimientos (número nacional) que aprende al nivel 1 el inicial de QA
    bool qa_shop = false;                     // solo QA: los objetos añadidos también en las tiendas 0–5 (Pokémarts por medallas) a 10 ₽
    bool qa_wide_items = false;               // solo QA: incorpora el primer objeto por encima de 638
    bool megas = true;                        // megaevoluciones como formas persistentes de su especie (WL_EXPAND_MEGAS=0 las quita)
    std::vector<int> qa_wild;                 // solo QA: especie, forma y nivel de todos los encuentros en hierba
    std::vector<int> qa_rival;                // solo QA: especie (número nacional), objeto, movimiento (número nacional) y, opcional, forma del primer rival
    std::vector<int> qa_form_ability;         // solo QA: tríos especie, forma (0 = la de la especie) y habilidad para las tres casillas de esa fila
};

struct ExpansionSpecies {
    int national = 0, index = 0;
    std::string name;            // nombre en el juego (español, recortado a 10 caracteres si hace falta)
    int moves = 0;               // movimientos por nivel que existen en Gen V
    bool sprite = false;         // false: usa el sprite provisional
    int icon_palette = 0;        // 0–2, para GEN5_ICON_PALETTES
};

struct ExpansionMega {
    int national = 0, form = 0, pokeapi = 0;
    std::string identifier;  // de PokeAPI, p. ej. «charizard-mega-x»
    int row = 0;             // fila del NARC personal
};

struct ExpansionResult {
    std::vector<ExpansionSpecies> species;
    std::vector<std::string> warnings;
    Bytes patch;                 // G5RP
    Bytes icon_palettes;         // un byte por índice desde kExpansionFirstIndex
    int last_index = 0;          // para GEN5_SPECIES_LIMIT
    int fairy_tile_palette = 0;  // archivo de a/0/1/1 con la paleta de los botones Hada (GEN5_FAIRY_TILE_PALETTE)
    int moves_added = 0, last_move = 0;  // movimientos nuevos y último índice interno de movimiento
    Bytes ability_map = Bytes(256, 0);  // mapa de manejadores heredados, opcionalmente en formato G5AB v2
    Bytes item_table;            // objetos.bin: objetos añadidos para gen5 (GEN5_ITEMS); vacío si no hay
    std::vector<int> items;      // números de los objetos añadidos
    std::vector<ExpansionMega> megas;  // formas mega añadidas
    std::vector<ExpansionMega> forms;  // todas las formas añadidas (megas, de combate y extra_form), por identidad
    int mega_button_maps = 0;          // primer mapa de a/0/1/1 con el botón MEGA (0 = ninguno)
};

// Genera las especies con número nacional en [first, last]. Devuelve false con un mensaje si la ROM o las
// fuentes no tienen lo esperado; los datos que no se pueden trasladar (habilidades o movimientos nuevos,
// evoluciones por métodos sin equivalente) se dejan fuera y se anotan en warnings.
bool build_expansion(const NdsRom& rom, const ExpansionSources& sources, int first, int last,
                     ExpansionResult& out, std::string& error);

// Empaqueta un G5SP en un hueco del NARC de gráficos que ya contiene una plantilla de la ROM.
bool pack_g5sp_sprite(Narc& gfx, std::size_t slot, const Bytes& g5sp, std::string& error);

// Descomprime un ARM9 con compresión BLZ («hacia atrás»). Devuelve la entrada si no está comprimido.
Bytes blz_decompress(const Bytes& in);

// Lee los IDs activos de G5IT v1–v5 en orden. Un icono por sí solo no acredita un efecto.
// v4 admite alias hasta 671 (último bit del Espacio Libre) y v5 hasta 1023 (Gen5 107).
bool expansion_item_ids(const Bytes& table, std::vector<int>& ids);

// Añade al parche instalado únicamente los objetos ampliados de la base candidata.
// Ambas ROM deben ser vistas del mismo cartucho con sus parches aplicados.
bool migrate_expansion_items(const NdsRom& installed, const Bytes& installed_items,
                             const NdsRom& candidate, const Bytes& candidate_items,
                             Bytes& patch, Bytes& items, std::string& error, bool import_alcremie = false);

// Añade los curativos modernos sobre la expansión preparada. Los iconos locales
// son planos 4bpp de 32×32 y 16 colores BGR555, empaquetados por el preparador.
bool append_status_medicine(const NdsRom& rom, const Bytes& current_items,
                            const std::filesystem::path& csv, const std::filesystem::path& icons, bool qa_shop,
                            Bytes& patch, Bytes& items, std::string& error);

bool append_dex_measurements(const NdsRom& rom, const std::filesystem::path& measurements,
                             Bytes& patch, std::string& error);
bool append_alcremie_forms(const NdsRom& rom, const std::filesystem::path& sprites,
                           const Bytes& previous_palettes, Bytes& patch, Bytes& palettes, std::string& error);

// Objeto ampliado que reutiliza el efecto nativo de su donante (1–638).
// Evolución que da un objeto nuevo (append-evolution): de la especie nacional `from` a `to` con el método nativo
// `method` (8, usar; 6, intercambio con el objeto; 19 y 20, subir de nivel equipado de día o de noche) y el ID
// del objeto como parámetro. `replace` sustituye la entrada de la tabla que ya lleva a `to` (la evolución
// sustituta por nivel de la expansión); si no, ocupa un hueco libre de los siete de la especie.
struct ItemEvolution {
    int from = 0, to = 0, method = 0;
    bool replace = false;
};

struct AliasItem {
    int id = 0, donor = 0, price = 0;
    std::string name, description;  // español; nombre de 16 caracteres como máximo y descripción de tres líneas
    Bytes graphic;                   // 4bpp 32×32 más 16 colores BGR555, o vacío para compartir el icono de icon_from
    int icon_from = -1;              // objeto con entrada G5IO cuyo icono se reutiliza
    int effect = 0;                  // efecto propio del runtime (kAliasBoosterEnergy, kAliasExpCandy…); 0 = solo el donante
    // Bits que se suman a la fila de datos del donante (desplazamiento 16–35, máscara): parámetros de uso propios
    // sin runtime nuevo, p. ej. el bit de límite 255 de las plumas en los mochis (byte 22, 0x02).
    std::vector<std::pair<int, std::uint8_t>> row_bits;
    int held_kind = 0;    // kHeldKindFirst…kHeldKindLast (G5IT v5); 0 = ninguno
    int battle_type = 0;  // tipo + 1 que comprueba el manejador del donante (G5IT v5); 0 = el del donante
    std::vector<ItemEvolution> evolutions;
    // Fósil que restaura la investigadora del Museo de Ciudad Gres (guion 1253 de a/0/5/6): pares (otra mitad,
    // especie nacional). Un fósil entero lleva {0, especie}; la mitad de arriba de un fósil de Galar, una pareja
    // por cada mitad de abajo, que no lleva lista propia. El primer lote de fósiles parte del guion original.
    std::vector<std::pair<int, int>> fossil;
};

// Mochis: alias de las vitaminas (45–49 y Zinc 52) con el bit sin límite de 100.
constexpr int kItemRowNoEvLimit = 22;
constexpr std::uint8_t kItemNoEvLimitBit = 0x02;

// Energía Potenciadora: la cabecera de G5IT (bytes 14-15) guarda su ID. Requiere Gen5 108.
constexpr int kAliasBoosterEnergy = 1;
// Caramelos Exp. XS, S, M, L y XL: kAliasExpCandy + 0…4. La fila del alias lleva el tipo 0x42–0x46, el
// donante es el Caramelo Raro y la lista del equipo recibe un mensaje propio. Requiere G5IT v5 y Gen5 109.
constexpr int kAliasExpCandy = 2, kExpCandySizes = 5, kExpCandyKind = 0x42, kRareCandy = 50;
// Mochi Reinicio: tipo 0x47 en G5IT v5; pone a 0 los puntos de base. Lleva el mensaje 28 de la lista del equipo,
// tras el de los caramelos (que se añade también si falta). Requiere Gen5 110.
constexpr int kAliasFreshStart = kAliasExpCandy + kExpCandySizes, kFreshStartKind = 0x47;
// Chapa Dorada: tipo 0x48 en G5IT v5; desde el nivel 50 pone a 31 los seis valores individuales (el
// Entrenamiento Extremo de Escarlata y Púrpura). Lleva el mensaje 29 de la lista del equipo, tras el del Mochi
// Reinicio (que se añade también si falta). Requiere Gen5 130.
constexpr int kAliasGoldBottleCap = kAliasFreshStart + 1, kGoldBottleCapKind = 0x48;
// Ente Ball: tipo 0x49 en G5IT v5, alias de la Poké Ball. El runtime multiplica la captura por 5 contra un Ultraente
// y por 0,1 contra cualquier otro (Sol y Luna en adelante). El juego la registra como Poké Ball: no tiene número de
// ball ni gráficos propios. Requiere Gen5 131.
constexpr int kAliasBeastBall = kAliasGoldBottleCap + 1, kBeastBallKind = 0x49, kPokeBall = 4;
constexpr int kAliasNectar = kAliasBeastBall + 1, kNectarKind = 0x4a, kNectarCount = 4;
constexpr int kAliasGalarica = kAliasNectar + kNectarCount, kGalaricaKind = 0x4e, kGalaricaCount = 2;
constexpr int kGalaricaDonor = 82;  // Piedra Fuego, menú nativo de evolución
// Objetos equipables con regla propia (G5IT v5, Gen5 111), sobre los manejadores del donante: Bola de Nieve,
// Musgo Brillante y Seguro Debilidad con la Pila (546); Baya Biglia con la Jaboca (211) y Maranga con la Rowap (212).
constexpr int kHeldSnowball = 0x60, kHeldLuminousMoss = 0x61, kHeldWeaknessPolicy = 0x62, kHeldKeeBerry = 0x63,
              kHeldMarangaBerry = 0x64, kHeldElectricSeed = 0x65, kHeldGrassySeed = 0x66, kHeldMistySeed = 0x67,
              kHeldPsychicSeed = 0x68, kHeldSafetyGoggles = 0x69, kHeldAssaultVest = 0x6a,
              kHeldHeavyDutyBoots = 0x6b, kHeldCovertCloak = 0x6c, kHeldClearAmulet = 0x6d,
              kHeldMirrorHerb = 0x6e, kHeldLoadedDice = 0x6f, kHeldPunchingGlove = 0x70,
              kHeldThroatSpray = 0x71, kHeldProtectivePads = 0x72,
              kHeldRoomService = 0x73, kHeldBlunderPolicy = 0x74,
              kHeldAdrenalineOrb = 0x75, kHeldTerrainExtender = 0x76,
              kHeldRoseliBerry = 0x77, kHeldUtilityUmbrella = 0x78,
              kHeldAbilityShield = 0x79, kHeldEjectPack = 0x7a, kHeldRustedSword = 0x7b, kHeldRustedShield = 0x7c,
              kHeldWellspringMask = 0x7d, kHeldHearthflameMask = 0x7e, kHeldCornerstoneMask = 0x7f,
              kHeldSweetFirst = 0x80, kHeldSweetLast = 0x86,
              kHeldKindFirst = kHeldSnowball, kHeldKindLast = kHeldSweetLast;
// Chaleco Asalto (Gen5 114): alias de la Mineral Evolutiva con su texto de combate en el índice 1004 de los
// bancos de textos estándar de combate, tras los cuatro de los campos.
constexpr int kEviolite = 538, kAssaultVestText = 1004;
constexpr int kCellBattery = 546, kJabocaBerry = 211, kRowapBerry = 212;

// Añade objetos con efecto donante tras el último ID activo, en orden creciente y sin mover los existentes.
// Admite huecos (las filas intermedias quedan sin objeto). Con qa_shop los pone en seis tiendas. Sin gráfico
// ni icon_from, el objeto muestra el icono nativo de su donante. Un precio 0 no se puede vender.
bool append_alias_items(const NdsRom& rom, const Bytes& current_items, const std::vector<AliasItem>& additions,
                        bool qa_shop, Bytes& patch, Bytes& items, std::string& error);

// Convierte una expansión G5IT v3/v4 en v5 sin mover ni cambiar objetos: solo amplía a 1024 IDs la tabla
// de bolsillos de combate y sube la versión. El resultado requiere Gen5 107.
bool widen_expansion_items(const NdsRom& rom, const Bytes& current_items, Bytes& patch, Bytes& items,
                           std::string& error);

// Objetos que la historia de Blanco 2 / Negro 2 entrega y que los paquetes hasta Gen5 139 usaban como megapiedras
// (Mapa, Pluma Lunar, Piedra Magma, Cámara Lucha, Zahorí, Caramelo Furia y Bloc amigos), con el número nuevo de
// su piedra. Los nuevos son la Gracídea y Bonguri Balls de Cuarta Generación, que estas ediciones no reparten.
// Los objetos clave que la bolsa usa en el campo (ItemMenu_Use* del overlay 142) quedan todos fuera de las piedras.
inline constexpr std::pair<int, int> kStoryItemStones[] = {{442, 466}, {453, 492}, {458, 493}, {465, 494},
                                                          {471, 495}, {504, 496}, {437, 497}};

// Archivo de a/0/1/1 con la paleta rosa de los botones de movimiento Hada (copia de la de Psíquico, 469, con su
// degradado cambiado), o 1 si la ROM no la tiene (el runtime usa entonces la de Psíquico). No es «el último
// archivo»: los paquetes posteriores añaden pantallas detrás de ella.
int fairy_tile_palette_file(const NdsRom& rom);

// Objetos de la historia (kStoryItemStones) que una tabla G5IT todavía usa como megapiedra o Disco: los paquetes
// anteriores a Gen5 139b. Con ellos la niña de Ciudad Aspertia entrega la Floettita en lugar del Mapa.
std::vector<int> story_item_collisions(const Bytes& items_table);
// Texto para el jugador con los objetos afectados (vacío si no hay colisiones).
std::string story_item_collision_message(const Bytes& items_table);

// Devuelve las piedras de kStoryItemStones a sus números nuevos y restaura los objetos de la historia con los
// datos, textos y bolsillo de combate de la ROM original. La tabla G5IT conserva su versión.
bool relocate_story_item_stones(const NdsRom& installed, const NdsRom& original, const Bytes& current_items,
                                Bytes& patch, Bytes& items, std::string& error);

// Descripciones de movimientos (3 líneas de 232 px) y habilidades nuevas (2 líneas de 143 px) repartidas por la
// anchura real de la fuente; las que no caben usan una versión corta. Trabaja sobre los archivos de a/0/0/2 y
// devuelve cuántas cambió. `unfit` recibe las que siguen sin caber (no se tocan).
int fit_descriptions(std::vector<Bytes>& text_files, std::vector<std::string>* unfit = nullptr);

// Textos de una habilidad moderna: descripción corta (banco 375, dos líneas de 22 caracteres) e informativa
// (banco 396, «Nombre: texto» en líneas de 32). `official` es el texto en español más reciente de PokeAPI.
// Si está vacío (PokeAPI de6760be no trae texto en español de 308–314), se usa el texto propio que describe
// lo que hace el runtime (INVENTARIO_HABILIDADES.md); si tampoco hay, `missing` es true y el llamador avisa.
struct AbilityTexts {
    std::string short_text, info_text;
    bool own_text = false, missing = false;
};
AbilityTexts ability_texts(int id, const std::string& name, const std::string& official);

// 1: mapa heredado; 2: G5AB v2; 0: ausente; -1: inválido.
int expansion_ability_format(const Bytes& table);

// Los 101 bits de MT terminan en el byte 52.
inline int personal_ability(const Bytes& row, std::size_t slot, bool wide) {
    return row[24 + slot] | (wide ? row[53 + slot] << 8 : 0);
}

inline void set_personal_ability(Bytes& row, std::size_t slot, int id, bool wide) {
    row[24 + slot] = static_cast<std::uint8_t>(id);
    if (wide) row[53 + slot] = static_cast<std::uint8_t>(id >> 8);
}

// CSV sencillo (comas, comillas dobles): devuelve las filas sin la cabecera.
std::vector<std::vector<std::string>> read_csv(const std::string& text);

}  // namespace wl::pokemon::rand
