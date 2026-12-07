#pragma once
// Catálogo común de referencia (Gen I–IX) para la expansión: datos canónicos independientes de cualquier
// motor, con estado por entrada. Se importa de forma determinista desde fuentes fijadas por hash (datos de
// Pokémon Showdown, licencia MIT) y se valida antes de usarse. Los adaptadores de cada port (B2/W2 hoy)
// deciden qué entradas pueden pasar de DATA_ONLY a VERIFIED.
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon::rand {

// DATA_ONLY: datos importados; IMPLEMENTED: soportado por un adaptador; VERIFIED: probado en juego;
// BLOCKED: depende de una mecánica aplazada (Mega, Z, Dynamax, Tera…); UNSUPPORTED: fuera de alcance.
enum class EntryStatus { DataOnly, Implemented, Verified, Blocked, Unsupported };
const char* status_name(EntryStatus s);

inline constexpr std::array<const char*, 18> type_names{"Normal", "Fighting", "Flying", "Poison", "Ground", "Rock",
    "Bug", "Ghost", "Steel", "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon", "Dark", "Fairy"};
int type_index(std::string_view name);  // -1 si no es uno de los 18

struct CatalogSpecies {
    std::string id, name, base, form;   // id canónico (minúsculas), nombre inglés, especie base y forma
    int num = 0, generation = 0;
    std::array<int, 2> types{-1, -1};
    std::array<int, 6> stats{};         // PS, Ataque, Defensa, At. Esp., Def. Esp., Velocidad
    std::array<std::string, 3> abilities;  // slot 1, slot 2, oculta
    std::string prevo, evo_type, evo_detail;
    int evo_level = 0;
    bool legendary = false, mythical = false, ultra = false;
    EntryStatus status = EntryStatus::DataOnly;
    std::string blocked_by;             // mecánica de la que depende si está bloqueada
    int bst() const { int t = 0; for (int s : stats) t += s; return t; }
};
struct CatalogMove {
    std::string id, name;
    int num = 0, type = -1, power = 0, accuracy = 0, pp = 0, priority = 0;
    std::string category;  // Physical, Special, Status
    bool ohko = false, metronome_callable = false;
    EntryStatus status = EntryStatus::DataOnly;
    std::string blocked_by;
};
struct ReferenceCatalog {
    std::string source, source_sha256;  // origen y huella de los archivos importados
    std::vector<CatalogSpecies> species;  // ordenadas por número y después por id
    std::vector<CatalogMove> moves;       // ordenadas por número
    std::vector<std::string> abilities;   // nombres únicos ordenados
    int base_species() const;             // especies sin forma
};

// Importa pokedex.json y moves.json (formato de datos del cliente de Showdown). Devuelve errores de
// validación sin corregir nada: referencias huérfanas, números duplicados, tipos o stats fuera de rango.
bool import_showdown(std::string_view pokedex_json, std::string_view moves_json, ReferenceCatalog& out,
                     std::vector<std::string>& errors);
std::string dump_catalog(const ReferenceCatalog& c);  // JSON canónico (determinista)

}  // namespace wl::pokemon::rand
