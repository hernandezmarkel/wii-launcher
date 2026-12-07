#include "wl/pokemon/rand/catalog.h"

#include "wl/mods/json.h"
#include "wl/pokemon/rand/core.h"

#include <algorithm>
#include <set>

namespace wl::pokemon::rand {

using mods::Json;

const char* status_name(EntryStatus s) {
    switch (s) {
        case EntryStatus::DataOnly: return "DATA_ONLY";
        case EntryStatus::Implemented: return "IMPLEMENTED";
        case EntryStatus::Verified: return "VERIFIED";
        case EntryStatus::Blocked: return "BLOCKED";
        case EntryStatus::Unsupported: return "UNSUPPORTED";
    }
    return "?";
}

int type_index(std::string_view name) {
    for (std::size_t i = 0; i < type_names.size(); ++i) if (name == type_names[i]) return static_cast<int>(i);
    return -1;
}

int ReferenceCatalog::base_species() const {
    return static_cast<int>(std::count_if(species.begin(), species.end(), [](const auto& s) { return s.form.empty(); }));
}

namespace {

std::string to_id(std::string_view name) {
    // Como toID de Showdown: solo [a-z0-9]; la é (Flabébé) pasa a e y el resto de símbolos desaparece.
    std::string id;
    for (std::size_t i = 0; i < name.size(); ++i) {
        const auto u = static_cast<unsigned char>(name[i]);
        if (std::isalnum(u)) id += static_cast<char>(std::tolower(u));
        else if (u == 0xC3 && i + 1 < name.size() && (static_cast<unsigned char>(name[i + 1]) == 0xA9 || static_cast<unsigned char>(name[i + 1]) == 0x89)) {
            id += 'e';
            ++i;
        }
    }
    return id;
}

// Formas que solo existen con mecánicas aplazadas en esta etapa.
std::string blocked_form(const std::string& form) {
    for (const auto* key : {"Mega", "Gmax", "Primal", "Eternamax", "Terastal", "Stellar"})
        if (form.find(key) != std::string::npos) return key;
    return {};
}

bool excluded(const Json& e) {
    const auto ns = e["isNonstandard"].str();
    return ns == "CAP" || ns == "Custom" || ns == "LGPE";
}

}  // namespace

bool import_showdown(std::string_view pokedex_json, std::string_view moves_json, ReferenceCatalog& out,
                     std::vector<std::string>& errors) {
    out = {};
    errors.clear();
    Json dex, moves;
    std::string parse_error;
    const mods::JsonLimits limits{4u << 20, 10, 64 * 1024, 600000, true};
    if (!mods::parse_json(std::string(pokedex_json), dex, parse_error, limits) || !dex.is_object()) {
        errors.push_back("pokedex.json: " + parse_error);
        return false;
    }
    if (!mods::parse_json(std::string(moves_json), moves, parse_error, limits) || !moves.is_object()) {
        errors.push_back("moves.json: " + parse_error);
        return false;
    }
    out.source = "Pokémon Showdown (cliente, data/pokedex.json y data/moves.json, licencia MIT)";
    out.source_sha256 = sha256_hex(std::string(pokedex_json) + std::string(moves_json));

    std::set<std::string> ability_names;
    std::set<std::string> species_ids;
    for (const auto& [key, e] : dex.items()) {
        const auto num = e["num"].num();
        if (num < 1 || excluded(e)) continue;
        CatalogSpecies s;
        s.id = key;
        s.num = static_cast<int>(num);
        s.name = e["name"].str();
        s.form = e["forme"].str();
        s.base = e["baseSpecies"].str(s.name);
        s.generation = generation_of(s.num);
        for (std::size_t t = 0; t < 2 && t < e["types"].size(); ++t) {
            s.types[t] = type_index(e["types"][t].str());
            if (s.types[t] < 0) errors.push_back(key + ": tipo desconocido " + e["types"][t].str());
        }
        if (s.types[0] < 0) errors.push_back(key + ": sin tipo");
        const char* stat_keys[] = {"hp", "atk", "def", "spa", "spd", "spe"};
        for (int k = 0; k < 6; ++k) {
            s.stats[static_cast<std::size_t>(k)] = static_cast<int>(e["baseStats"][stat_keys[k]].num());
            if (s.stats[static_cast<std::size_t>(k)] < 1 || s.stats[static_cast<std::size_t>(k)] > 255)
                errors.push_back(key + ": estadística fuera de rango");
        }
        s.abilities = {e["abilities"]["0"].str(), e["abilities"]["1"].str(), e["abilities"]["H"].str()};
        if (s.abilities[0].empty()) errors.push_back(key + ": sin habilidad principal");
        for (const auto& a : s.abilities) if (!a.empty()) ability_names.insert(a);
        s.prevo = to_id(e["prevo"].str());
        s.evo_type = e["evoType"].str(e["prevo"].is_string() ? "level" : "");
        s.evo_level = static_cast<int>(e["evoLevel"].num());
        s.evo_detail = e["evoItem"].str(e["evoCondition"].str(e["evoMove"].str()));
        s.legendary = is_legendary(s.num);
        s.mythical = is_mythical(s.num);
        s.ultra = is_ultra_beast(s.num);
        s.blocked_by = blocked_form(s.form);
        if (!s.blocked_by.empty()) s.status = EntryStatus::Blocked;
        species_ids.insert(s.id);
        out.species.push_back(std::move(s));
    }
    std::sort(out.species.begin(), out.species.end(), [](const auto& a, const auto& b) {
        return a.num != b.num ? a.num < b.num : (a.form.empty() != b.form.empty() ? a.form.empty() : a.id < b.id);
    });
    // Validación: una especie base por número, sin huecos y con preevoluciones existentes.
    std::map<int, int> bases;
    for (const auto& s : out.species) if (s.form.empty()) ++bases[s.num];
    const int top = bases.empty() ? 0 : bases.rbegin()->first;
    for (int n = 1; n <= top; ++n) {
        if (!bases.count(n)) errors.push_back("Falta la especie base #" + std::to_string(n));
        else if (bases[n] > 1) errors.push_back("Especie base duplicada #" + std::to_string(n));
    }
    for (const auto& s : out.species)
        if (!s.prevo.empty() && !species_ids.count(s.prevo)) errors.push_back(s.id + ": preevolución inexistente " + s.prevo);

    for (const auto& [key, m] : moves.items()) {
        const auto num = m["num"].num();
        // realMove/placeholderFor: variantes de un mismo movimiento (Poder Oculto de cada tipo); se queda el original.
        if (num < 1 || excluded(m) || m.has("realMove") || m.has("placeholderFor") || m["isZ"].is_string() || m["isMax"].is_string() || m["isMax"].boolean()) continue;
        CatalogMove mv;
        mv.id = key;
        mv.num = static_cast<int>(num);
        mv.name = m["name"].str();
        mv.type = type_index(m["type"].str());
        if (mv.type < 0 && m["type"].str() != "???") errors.push_back(key + ": tipo de movimiento desconocido");
        mv.category = m["category"].str();
        mv.power = static_cast<int>(m["basePower"].num());
        mv.accuracy = m["accuracy"].is_bool() ? 101 : static_cast<int>(m["accuracy"].num());  // true = no falla
        mv.pp = static_cast<int>(m["pp"].num());
        mv.priority = static_cast<int>(m["priority"].num());
        mv.ohko = m.has("ohko");
        mv.metronome_callable = m["flags"].has("metronome");
        if (m["isNonstandard"].str() == "Gmax") { mv.status = EntryStatus::Blocked; mv.blocked_by = "Gmax"; }
        if (mv.name.rfind("Tera ", 0) == 0) { mv.status = EntryStatus::Blocked; mv.blocked_by = "Terastal"; }
        out.moves.push_back(std::move(mv));
    }
    std::sort(out.moves.begin(), out.moves.end(), [](const auto& a, const auto& b) { return a.num != b.num ? a.num < b.num : a.id < b.id; });
    for (std::size_t i = 1; i < out.moves.size(); ++i)
        if (out.moves[i].num == out.moves[i - 1].num) errors.push_back("Movimiento duplicado #" + std::to_string(out.moves[i].num));
    out.abilities.assign(ability_names.begin(), ability_names.end());
    return errors.empty();
}

std::string dump_catalog(const ReferenceCatalog& c) {
    Json root = Json::object();
    root.set("kind", "wii-launcher.pokemon.catalog");
    root.set("schema", 1);
    root.set("source", c.source);
    root.set("sourceSha256", c.source_sha256);
    auto species = Json::array();
    for (const auto& s : c.species) {
        Json o = Json::object();
        o.set("id", s.id);
        o.set("num", s.num);
        o.set("name", s.name);
        if (!s.form.empty()) { o.set("form", s.form); o.set("base", s.base); }
        o.set("generation", s.generation);
        auto types = Json::array();
        for (int t : s.types) if (t >= 0) types.push(type_names[static_cast<std::size_t>(t)]);
        o.set("types", std::move(types));
        auto stats = Json::array();
        for (int v : s.stats) stats.push(v);
        o.set("stats", std::move(stats));
        auto ab = Json::array();
        for (const auto& a : s.abilities) ab.push(a);
        o.set("abilities", std::move(ab));
        if (!s.prevo.empty()) {
            o.set("prevo", s.prevo);
            o.set("evoType", s.evo_type);
            if (s.evo_level) o.set("evoLevel", s.evo_level);
            if (!s.evo_detail.empty()) o.set("evoDetail", s.evo_detail);
        }
        if (s.legendary) o.set("legendary", true);
        if (s.mythical) o.set("mythical", true);
        if (s.ultra) o.set("ultraBeast", true);
        o.set("status", status_name(s.status));
        if (!s.blocked_by.empty()) o.set("blockedBy", s.blocked_by);
        species.push(std::move(o));
    }
    root.set("species", std::move(species));
    auto moves = Json::array();
    for (const auto& m : c.moves) {
        Json o = Json::object();
        o.set("id", m.id);
        o.set("num", m.num);
        o.set("name", m.name);
        o.set("type", m.type >= 0 ? type_names[static_cast<std::size_t>(m.type)] : "???");
        o.set("category", m.category);
        o.set("power", m.power);
        o.set("accuracy", m.accuracy);
        o.set("pp", m.pp);
        o.set("priority", m.priority);
        if (m.ohko) o.set("ohko", true);
        if (m.metronome_callable) o.set("metronome", true);
        o.set("status", status_name(m.status));
        if (!m.blocked_by.empty()) o.set("blockedBy", m.blocked_by);
        moves.push(std::move(o));
    }
    root.set("moves", std::move(moves));
    auto ab = Json::array();
    for (const auto& a : c.abilities) ab.push(a);
    root.set("abilities", std::move(ab));
    return root.pretty();
}

}  // namespace wl::pokemon::rand
