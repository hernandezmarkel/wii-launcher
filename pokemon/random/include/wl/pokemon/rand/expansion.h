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
inline constexpr int kGen5FairyType = 18;   // el 17 es «sin tipo» en Gen V
inline int expansion_index(int national) { return kExpansionFirstIndex + national - kExpansionFirstNational; }

struct ExpansionSources {
    ReferenceCatalog catalog;                 // import_showdown ya validado
    std::string learnsets_json;               // learnsets.json de Showdown
    std::filesystem::path pokeapi_csv;        // carpeta con los CSV de PokeAPI
    std::filesystem::path sprites;            // carpeta con <número>.g5sp (puede faltar alguno)
    bool fairy = true;                        // tipo Hada real (18); false: Hada → Normal
    std::filesystem::path ui;                 // carpeta con hada.idx y hada.pal (icono de tipo Hada); puede faltar
    int qa_starter = 0;                       // solo QA: número nacional que sustituye a los tres iniciales
};

struct ExpansionSpecies {
    int national = 0, index = 0;
    std::string name;            // nombre en el juego (español, recortado a 10 caracteres si hace falta)
    int moves = 0;               // movimientos por nivel que existen en Gen V
    bool sprite = false;         // false: usa el sprite provisional
    int icon_palette = 0;        // 0–2, para GEN5_ICON_PALETTES
};

struct ExpansionResult {
    std::vector<ExpansionSpecies> species;
    std::vector<std::string> warnings;
    Bytes patch;                 // G5RP
    Bytes icon_palettes;         // un byte por índice desde kExpansionFirstIndex
    int last_index = 0;          // para GEN5_SPECIES_LIMIT
    int fairy_tile_palette = 0;  // archivo de a/0/1/1 con la paleta de los botones Hada (GEN5_FAIRY_TILE_PALETTE)
};

// Genera las especies con número nacional en [first, last]. Devuelve false con un mensaje si la ROM o las
// fuentes no tienen lo esperado; los datos que no se pueden trasladar (habilidades o movimientos nuevos,
// evoluciones por métodos sin equivalente) se dejan fuera y se anotan en warnings.
bool build_expansion(const NdsRom& rom, const ExpansionSources& sources, int first, int last,
                     ExpansionResult& out, std::string& error);

// CSV sencillo (comas, comillas dobles): devuelve las filas sin la cabecera.
std::vector<std::vector<std::string>> read_csv(const std::string& text);

}  // namespace wl::pokemon::rand
