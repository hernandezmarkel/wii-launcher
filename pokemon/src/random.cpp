#include "wl/pokemon/model.h"
#include "wl/mods/json.h"

#include <algorithm>
#include <set>

namespace wl::pokemon {

using C = Category;
using O = Option;
const std::array<Field, static_cast<std::size_t>(O::Count)> fields{{
    {O::Legendary,C::Species,"legendary","Incluir legendarios","Permite legendarios en el catálogo elegible.",0,1,0,nullptr},
    {O::Mythical,C::Species,"mythical","Incluir singulares","Permite singulares en el catálogo elegible.",0,1,0,nullptr},
    {O::Ultra,C::Species,"ultra","Incluir Ultraentes","Requiere generaciones y catálogo compatibles.",0,1,0,nullptr},
    {O::BstMin,C::Species,"bstMin","BST mínimo","0 deja el límite inferior sin fijar.",0,9999,0,nullptr},
    {O::BstMax,C::Species,"bstMax","BST máximo","0 deja el límite superior sin fijar.",0,9999,0,nullptr},
    {O::BstMinExclusive,C::Species,"bstMinExclusive","Excluir el valor mínimo","El límite inferior es inclusivo por defecto.",0,1,0,nullptr},
    {O::BstMaxExclusive,C::Species,"bstMaxExclusive","Excluir el valor máximo","El límite superior es inclusivo por defecto.",0,1,0,nullptr},
    {O::Wild,C::Encounters,"wild","Encuentros salvajes","Define cómo se elige la potencia del encuentro.",0,2,1,"Originales\0Potencia similar\0Totalmente aleatorios\0"},
    {O::WildRestricted,C::Encounters,"wildRestricted","Limitar por etapa","Restringe la etapa del encuentro según datos del motor.",0,1,0,nullptr},
    {O::Starter,C::Starters,"starter","Método de iniciales","Elección propuesta para el motor.",0,2,1,"Originales\0Aleatorios\0Según potencia y etapa\0"},
    {O::StarterPower,C::Starters,"starterPower","Potencia inicial","Usa el catálogo compatible con la edición.",0,2,0,"Sin límite\0Similar\0Baja\0"},
    {O::StarterStage,C::Starters,"starterStage","Etapa evolutiva","Aplica solo al conjunto de iniciales.",0,2,0,"Cualquiera\0Primera etapa\0Sin evolución\0"},
    {O::TrainerDifficulty,C::Trainers,"trainerDifficulty","Dificultad","Mantener o proponer una curva de dificultad.",0,2,1,"Original\0Similar\0Alta\0"},
    {O::TrainerSize,C::Trainers,"trainerSize","Límite normal del equipo","0 conserva el tamaño original. Los Pokémon extra se suman aparte.",0,6,0,nullptr},
    {O::TrainerEvolution,C::Trainers,"trainerEvolution","Ajustar etapa por nivel","Afecta a equipos rivales, no a la evolución base.",0,1,0,nullptr},
    {O::TrainerBosses,C::Trainers,"trainerBosses","Restringir jefes","Conservar restricciones para combates de jefe.",0,1,1,nullptr},
    {O::Abilities,C::Abilities,"abilities","Aleatorizar habilidades","Elección completamente aleatoria al activarla.",0,1,1,nullptr},
    {O::WonderGuard,C::Abilities,"banWonderGuard","Excluir Superguarda","Exclusión opcional para el conjunto aleatorio.",0,1,1,nullptr},
    {O::Hidden,C::Abilities,"hidden","Incluir habilidades ocultas","Sujeto a las capacidades del catálogo.",0,1,0,nullptr},
    {O::EvolveAbility,C::Abilities,"evolveAbility","Al evolucionar","Determina si se sortea otra habilidad al evolucionar.",0,1,0,"Conservar habilidad\0Sortear otra habilidad\0"},
    {O::Moves,C::Moves,"moves","Aleatorizar movimientos","Guillotina, Perforador, Fisura, Frío Polar y equivalentes se excluyen en ambos bandos.",0,1,1,nullptr},
    {O::Power,C::Moves,"power","Potencia de los movimientos","Ajusta el criterio de selección, no los datos del movimiento base.",0,2,1,"Original\0Similar\0Libre\0"},
    {O::Accuracy,C::Moves,"accuracy","Precisión mínima","0 deja la precisión sin filtro.",0,100,0,nullptr},
    {O::Type,C::Moves,"type","Tipo del movimiento","Criterio del conjunto de movimientos, no del tipo de la especie.",0,2,0,"Cualquiera\0Mismo tipo que el original\0Del tipo del Pokémon\0"},
    {O::Stab,C::Moves,"stab","Priorizar STAB","Priorizar movimientos que coincidan con el tipo del Pokémon.",0,1,1,nullptr},
    {O::Offensive,C::Moves,"offensive","Reservar un movimiento ofensivo","Propuesta para los conjuntos válidos.",0,1,1,nullptr},
    {O::TmCompatibility,C::Moves,"tmCompatibility","Aleatorizar compatibilidad de movimientos y MT","La prohibición de OHKO también se aplica a estos conjuntos.",0,1,1,nullptr},
    {O::Ground,C::Items,"ground","Objetos del suelo","Los objetos clave y de progreso quedan protegidos.",0,1,0,nullptr},
    {O::Held,C::Items,"held","Objetos equipados","Independiente del resto de objetos.",0,1,0,nullptr},
    {O::Shops,C::Items,"shops","Tiendas","Mantiene objetos necesarios para avanzar.",0,1,0,nullptr},
    {O::Gifts,C::Items,"gifts","Regalos y premios","Sortea los objetos normales que entregan entrenadores y otros personajes. Conserva los objetos clave.",0,1,1,nullptr},
    {O::Tms,C::Items,"tms","MT como objetos","Independiente de la compatibilidad de MT.",0,1,0,nullptr},
    {O::LevelCap,C::Rules,"levelCap","Level Caps","El cap vigente y el siguiente hito los proporciona el motor.",0,2,0,"Informativo\0Bloqueo EXP\0Estricto\0"},
    {O::Nuzlocke,C::Rules,"nuzlocke","Seguimiento Nuzlocke","Los dupes por familia no consumen captura. Fallar el primer encuentro válido la consume.",0,2,0,"Manual\0Asistido\0Estricto\0"},
    {O::Progressive,C::Species,"progressive","Progresión de especies","Iniciales de primera etapa y potencia baja. Los Pokémon elegidos para un hueco se ajustan a su potencia y etapa originales.",0,1,0,nullptr},
    {O::TrainerExtras,C::Trainers,"trainerExtras","Pokémon extra de entrenadores importantes","Añade miembros a rivales y jefes verificados hasta un máximo de seis.",0,5,0,nullptr},
    {O::WildDynamic,C::Encounters,"wildDynamic","Encuentros dinámicos (estilo Añil)","Cada encuentro se sortea en el momento entre todas las especies elegibles, con los filtros y la progresión. Conserva niveles y formas de encuentro.",0,1,0,nullptr}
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
    } else if (preset == "chaos") {
        config[O::Wild] = 2;
        config[O::Legendary] = 1;
        config[O::Mythical] = 1;
        config[O::Power] = 2;
        for (const auto item : {O::Ground, O::Held, O::Shops, O::Gifts, O::Tms}) config[item] = 1;
    }
}

namespace {
// Opciones añadidas después de Beta 1: a cero no se escriben, así las configuraciones antiguas no cambian.
bool optional_option(O option) {
    return option == O::Progressive || option == O::TrainerExtras || option == O::WildDynamic;
}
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
        if (optional_option(field.option) && !c[field.option]) continue;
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
