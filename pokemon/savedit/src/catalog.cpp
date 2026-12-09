#include "wl/pokemon/savedit/catalog.h"

#include "wl/pokemon/rand/nds.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>

namespace wl::pokemon::savedit {

namespace fs = std::filesystem;
using rand::Narc;
using rand::NdsRom;

namespace {

constexpr const char* kPersonalFile = "a/0/1/6";
constexpr const char* kMoveFile = "a/0/2/1";
constexpr const char* kItemFile = "a/0/2/4";
constexpr const char* kTextFile = "a/0/0/2";
constexpr std::size_t kSpeciesNames = 90, kMoveNames = 403, kMoveDescriptions = 402, kAbilityNames = 374,
                      kAbilityDescriptions = 375, kItemNames = 64, kItemDescriptions = 63, kTypeNames = 398;
constexpr int kNativeSpecies = 649, kReserved = 106, kFirstExpansion = 756, kLastNative = 638;
constexpr std::size_t kPersonalSize = 76;
constexpr std::uint8_t kMegaStoneKind = 0x50;

bool read_file(const fs::path& path, Bytes& out, std::size_t limit = 256u << 20) {
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size > limit) return false;
    std::ifstream in(path, std::ios::binary);
    out.resize(static_cast<std::size_t>(size));
    return static_cast<bool>(in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size())));
}

bool load_narc(const NdsRom& rom, const char* path, Narc& out, std::string& error) {
    const auto id = rom.file_id(path);
    Bytes bytes;
    if (!id || !rom.read_file(*id, bytes) || !out.parse(bytes)) {
        error = std::string("No se pudo leer ") + path + " de la ROM de la instalación.";
        return false;
    }
    return true;
}

std::vector<std::string> bank(const Narc& text, std::size_t index) {
    if (index >= text.files.size()) return {};
    return rand::decode_gen5_text(text.files[index]);
}

std::string json_string(const std::string& text, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    auto at = text.find(needle);
    if (at == std::string::npos) return {};
    at = text.find(':', at + needle.size());
    if (at == std::string::npos) return {};
    ++at;
    while (at < text.size() && (text[at] == ' ' || text[at] == '\n' || text[at] == '\r' || text[at] == '\t')) ++at;
    if (at >= text.size()) return {};
    if (text[at] == '"') {
        const auto end = text.find('"', at + 1);
        return end == std::string::npos ? std::string{} : text.substr(at + 1, end - at - 1);
    }
    auto end = at;
    while (end < text.size() && text[end] != ',' && text[end] != '}' && text[end] != '\n') ++end;
    auto value = text.substr(at, end - at);
    while (!value.empty() && (value.back() == ' ' || value.back() == '\r')) value.pop_back();
    return value;
}

int json_int(const std::string& text, const char* key) {
    const auto v = json_string(text, key);
    if (v.empty() || v == "true") return v == "true" ? 1 : 0;
    try { return std::stoi(v); } catch (...) { return 0; }
}

// Formas que el juego o el runtime revierten al terminar el combate (por número nacional y forma). Las del
// runtime se identifican por sus estadísticas, como hace él (Zygarde Completo, Palafin Heroico).
bool battle_only_form(int national, int form, const PersonalRow& row) {
    if (form <= 0) return false;
    switch (national) {
    case 351: return true;               // Castform: formas del clima
    case 421: return true;               // Cherrim soleado
    case 555: return form % 2 == 1;      // Darmanitan Daruma (normal y de Galar)
    case 648: return true;               // Meloetta Danza
    case 681: return true;               // Aegislash Filo
    case 746: return true;               // Wishiwashi Banco
    case 778: return true;               // Mimikyu descubierto
    case 845: return true;               // Cramorant tragón / glotón
    case 875: return true;               // Eiscue cara deshielo
    case 877: return true;               // Morpeko voraz
    case 888: case 889: return true;     // Zacian y Zamazenta coronados (dependen del objeto)
    case 1017: return form >= 4;         // Ogerpon teracristalizado
    default: break;
    }
    static constexpr std::array<int, 6> zygarde_complete{216, 100, 121, 85, 91, 95};
    static constexpr std::array<int, 6> palafin_hero{100, 160, 97, 100, 106, 87};
    if (national == 718) return row.base == zygarde_complete;
    if (national == 964) return row.base == palafin_hero;
    return false;
}

}  // namespace

int Catalog::national(int internal) {
    if (internal <= kNativeSpecies) return internal;
    if (internal >= kFirstExpansion) return internal - kReserved;
    return 0;
}

bool Catalog::valid_species(int id) const {
    return std::binary_search(species.begin(), species.end(), id);
}

std::string Catalog::species_name(int id) const {
    if (id > 0 && id < static_cast<int>(species_names.size()) && !species_names[static_cast<std::size_t>(id)].empty())
        return species_names[static_cast<std::size_t>(id)];
    return "Especie #" + std::to_string(id);
}
std::string Catalog::move_name(int id) const {
    if (id == 0) return "—";
    return valid_move(id) ? moves[static_cast<std::size_t>(id)].name : "Movimiento #" + std::to_string(id);
}
std::string Catalog::ability_name(int id) const {
    return valid_ability(id) ? ability_names[static_cast<std::size_t>(id)] : "Habilidad #" + std::to_string(id);
}
std::string Catalog::item_name(int id) const {
    if (id == 0) return "Ninguno";
    return valid_item(id) ? items[static_cast<std::size_t>(id)].name : "Objeto #" + std::to_string(id);
}
std::string Catalog::type_name(int id) const {
    if (id >= 0 && id < static_cast<int>(type_names.size()) && !type_names[static_cast<std::size_t>(id)].empty())
        return type_names[static_cast<std::size_t>(id)];
    return id == 18 ? "Hada" : "Tipo #" + std::to_string(id);
}

int Catalog::row(int sp, int form) const {
    if (sp <= 0 || sp >= static_cast<int>(personal.size())) return 0;
    const auto& base = personal[static_cast<std::size_t>(sp)];
    if (form > 0 && base.form_file > 0 && form < base.form_count) {
        const int r = base.form_file + form - 1;
        if (r > 0 && r < static_cast<int>(personal.size()) && personal[static_cast<std::size_t>(r)].valid) return r;
    }
    return sp;
}

const PersonalRow* Catalog::personal_of(int sp, int form) const {
    const int r = row(sp, form);
    return r > 0 && personal[static_cast<std::size_t>(r)].valid ? &personal[static_cast<std::size_t>(r)] : nullptr;
}

int Catalog::max_form(int sp) const {
    if (sp <= 0 || sp >= static_cast<int>(personal.size())) return 0;
    return std::max(0, personal[static_cast<std::size_t>(sp)].form_count - 1);
}

std::vector<FormInfo> Catalog::forms(int sp) const {
    std::vector<FormInfo> out;
    if (!valid_species(sp)) return out;
    const int count = std::max(1, personal[static_cast<std::size_t>(sp)].form_count);
    for (int f = 0; f < count; ++f) {
        FormInfo info;
        info.form = f;
        info.row = row(sp, f);
        info.label = f == 0 ? "Forma normal" : "Forma " + std::to_string(f);
        for (const auto& item : items)
            if (item.mega_stone && item.mega_species == sp && item.mega_form == f) {
                info.mega = true;
                info.label = "Mega (forma " + std::to_string(f) + ")";
            }
        const auto* row_data = personal_of(sp, f);
        info.battle_only = !info.mega && row_data && battle_only_form(national(sp), f, *row_data);
        if (info.battle_only) info.label += " · de combate";
        out.push_back(std::move(info));
    }
    return out;
}

bool load_catalog(const SaveSource& source, Catalog& c, std::string& error) {
    c = {};
    c.edition = source.edition;
    NdsRom rom;
    if (!rom.open(source.rom, error)) {
        if (error.empty()) error = "No se pudo abrir la ROM de la instalación.";
        return false;
    }
    c.game_code = rom.game_code();
    if (c.game_code.size() != 4 || (c.game_code.compare(0, 3, "IRE") && c.game_code.compare(0, 3, "IRD"))) {
        error = "La instalación no es de Blanco 2 / Negro 2.";
        return false;
    }
    std::error_code ec;
    Bytes item_table, ability_table, extras;
    if (!source.random_dir.empty() && fs::exists(source.random_dir / "run.g5rp", ec)) {
        Bytes manifest_bytes, patch;
        if (!read_file(source.random_dir / "run.json", manifest_bytes, 1u << 20) || !read_file(source.random_dir / "run.g5rp", patch)) {
            error = "No se pudieron leer el parche o el manifiesto de la Randomlocke.";
            return false;
        }
        const std::string manifest(manifest_bytes.begin(), manifest_bytes.end());
        if (json_string(manifest, "kind") != "wii-launcher.pokemon.randomrun" || json_string(manifest, "edition") != source.edition) {
            error = "El manifiesto de la Randomlocke no corresponde a esta edición.";
            return false;
        }
        if (json_string(manifest, "gameCode") != c.game_code) {
            error = "La Randomlocke se creó con otra ROM (" + json_string(manifest, "gameCode") + ").";
            return false;
        }
        if (!rom.apply_patch(patch, error)) {
            error = "El parche de la Randomlocke no se puede aplicar: " + error;
            return false;
        }
        c.randomlocke = true;
        c.algorithm = json_string(manifest, "algorithm");
        c.catalog_id = json_string(manifest, "catalog");
        c.patch_sha256 = json_string(manifest, "patchSha256");
        c.minimum_expansion = json_int(manifest, "minimumExpansion");
        c.species_limit = std::max(649, json_int(manifest, "speciesLimit"));
        c.items_format = json_int(manifest, "itemsFormat");
        c.abilities_format = json_int(manifest, "abilitiesFormat");
        // La configuración va como texto JSON escapado dentro del manifiesto.
        const auto rev = manifest.find("romRevision");
        if (rev != std::string::npos) {
            const auto start = manifest.find("\\\"", rev + 12);
            const auto end = start == std::string::npos ? start : manifest.find("\\\"", start + 2);
            if (end != std::string::npos) c.rom_revision = manifest.substr(start + 2, end - start - 2);
        }
        const auto seed = manifest.find("\\\"seed\\\"");
        if (seed != std::string::npos) {
            const auto start = manifest.find("\\\"", seed + 8);
            const auto end = start == std::string::npos ? start : manifest.find("\\\"", start + 2);
            if (end != std::string::npos) c.seed = manifest.substr(start + 2, end - start - 2);
        }
        c.expansion = c.species_limit > 649;
        read_file(source.random_dir / "objetos.bin", item_table, 1u << 20);
        read_file(source.random_dir / "habilidades.bin", ability_table, 1u << 20);
        read_file(source.random_dir / "extras.bin", extras, 1u << 20);
    }
    c.wide_abilities = ability_table.size() > 8 && std::memcmp(ability_table.data(), "G5AB\x02\0\0\0", 8) == 0;

    Narc personal, moves, item_data, text;
    if (!load_narc(rom, kPersonalFile, personal, error) || !load_narc(rom, kMoveFile, moves, error) ||
        !load_narc(rom, kItemFile, item_data, error) || !load_narc(rom, kTextFile, text, error))
        return false;

    c.species_names = bank(text, kSpeciesNames);
    c.type_names = bank(text, kTypeNames);
    c.ability_names = bank(text, kAbilityNames);
    c.ability_descriptions = bank(text, kAbilityDescriptions);
    for (auto& name : c.ability_names)
        if (name == "-" || name == "---") name.clear();

    c.personal.resize(personal.files.size());
    for (std::size_t i = 0; i < personal.files.size(); ++i) {
        const auto& p = personal.files[i];
        auto& r = c.personal[i];
        if (p.size() < kPersonalSize) continue;
        int sum = 0;
        for (int k = 0; k < 6; ++k) {
            r.base[static_cast<std::size_t>(k)] = p[static_cast<std::size_t>(k)];
            sum += p[static_cast<std::size_t>(k)];
        }
        r.valid = sum > 0;
        r.type1 = p[6];
        r.type2 = p[7];
        r.gender_ratio = p[18];
        r.egg_cycles = p[19];
        r.base_friendship = p[20];
        r.growth = p[21];
        for (int k = 0; k < 3; ++k) {
            r.abilities[static_cast<std::size_t>(k)] = p[24 + static_cast<std::size_t>(k)];
            if (c.wide_abilities) r.abilities[static_cast<std::size_t>(k)] |= p[53 + static_cast<std::size_t>(k)] << 8;
        }
        r.form_file = p[28] | p[29] << 8;
        r.form_count = std::max<int>(1, p[32]);
    }
    // Especies seleccionables: las nativas con datos y las de la expansión hasta el límite de la partida.
    for (int i = 1; i <= kNativeSpecies && i < static_cast<int>(c.personal.size()); ++i)
        if (c.personal[static_cast<std::size_t>(i)].valid && c.personal[static_cast<std::size_t>(i)].abilities[0]) c.species.push_back(i);
    if (c.expansion)
        for (int i = kFirstExpansion; i <= c.species_limit && i < static_cast<int>(c.personal.size()); ++i)
            if (c.personal[static_cast<std::size_t>(i)].valid && c.personal[static_cast<std::size_t>(i)].abilities[0]) c.species.push_back(i);

    const auto move_names = bank(text, kMoveNames);
    const auto move_descriptions = bank(text, kMoveDescriptions);
    c.moves.resize(moves.files.size());
    for (std::size_t i = 1; i < moves.files.size(); ++i) {
        const auto& m = moves.files[i];
        if (m.size() < 18 || i >= move_names.size()) continue;
        const auto& name = move_names[i];
        // Huecos 560–600 (animaciones de estados) y rellenos sin nombre: no son movimientos.
        if (name.empty() || name == "-" || name == "---" || (i >= 560 && i < 601)) continue;
        auto& e = c.moves[i];
        e.id = static_cast<int>(i);
        e.name = name;
        e.description = i < move_descriptions.size() ? move_descriptions[i] : std::string{};
        e.type = m[0];
        e.category = m[2];
        e.power = m[3];
        e.accuracy = m[4];
        e.pp = m[5];
        e.modern = i >= 601;
    }

    const auto item_names = bank(text, kItemNames);
    const auto item_descriptions = bank(text, kItemDescriptions);
    const bool table_ok = item_table.size() >= 16 + 1024 * 8 && std::memcmp(item_table.data(), "G5IT", 4) == 0;
    c.items.resize(std::max<std::size_t>(item_data.files.size(), table_ok ? 1024 : 0));
    const auto pocket_of = [&](int id) {
        if (id <= 0 || static_cast<std::size_t>(id) >= item_data.files.size() || item_data.files[static_cast<std::size_t>(id)].size() < 10)
            return Pocket::None;
        return static_cast<Pocket>((rd16(item_data.files[static_cast<std::size_t>(id)].data() + 8) >> 7) & 15);
    };
    for (std::size_t i = 1; i < c.items.size(); ++i) {
        auto& it = c.items[i];
        it.id = static_cast<int>(i);
        if (i < item_names.size()) it.name = item_names[i];
        if (i < item_descriptions.size()) it.description = item_descriptions[i];
        it.pocket = pocket_of(static_cast<int>(i));
        if (table_ok) {
            const std::uint8_t* row = item_table.data() + 16 + i * 8;
            it.kind = row[0];
            it.donor = rd16(row + 2);
            if (it.kind == kMegaStoneKind) {
                it.mega_stone = true;
                it.mega_species = it.donor;
                it.mega_form = row[1];
            }
            if (static_cast<int>(i) > kLastNative && (row[0] || row[1] || rd16(row + 2) || rd16(row + 4) || rd16(row + 6))) {
                it.alias = true;
                // Los alias van al bolsillo de su donante.
                if (it.donor > 0 && it.donor <= kLastNative && !it.mega_stone) it.pocket = pocket_of(it.donor);
            }
        }
        it.exists = !it.name.empty() && it.name != "???" && it.name != "-" && it.pocket != Pocket::None &&
                    (static_cast<int>(i) <= kLastNative || it.alias || static_cast<std::size_t>(i) < item_data.files.size());
    }
    if (extras.size() >= 16 && std::memcmp(extras.data(), "G5RX", 4) == 0) {
        c.extras_first_box = extras[5];
        c.infinite_candy = rd16(extras.data() + 6);
        c.extras_egg_count = rd16(extras.data() + 10);
    } else if (c.randomlocke) {
        // Partidas sin extras.bin: el caramelo es la fila añadida tras el último objeto, si existe.
        for (std::size_t i = kLastNative + 1; i < c.items.size(); ++i)
            if (c.items[i].exists && c.items[i].pocket == Pocket::Key && !c.items[i].alias) c.infinite_candy = static_cast<int>(i);
    }
    if (c.infinite_candy > 0 && c.infinite_candy < static_cast<int>(c.items.size())) {
        auto& candy = c.items[static_cast<std::size_t>(c.infinite_candy)];
        candy.infinite_candy = true;
        candy.exists = true;
        candy.pocket = Pocket::Key;
    }
    if (!c.randomlocke) c.notes.push_back("Partida original: catálogo de la ROM sin parche (649 especies).");
    else if (c.expansion) c.notes.push_back("Randomlocke con expansión: catálogo propio de la partida (" + std::to_string(c.species.size()) + " especies).");
    else c.notes.push_back("Randomlocke sin expansión: catálogo de la partida.");
    return true;
}

const std::array<const char*, 25>& nature_names() {
    static const std::array<const char*, 25> names{
        "Fuerte", "Huraña", "Audaz", "Firme", "Pícara", "Osada", "Dócil", "Plácida", "Agitada", "Floja",
        "Miedosa", "Activa", "Seria", "Alegre", "Ingenua", "Modesta", "Afable", "Mansa", "Tímida", "Alocada",
        "Serena", "Amable", "Grosera", "Cauta", "Rara"};
    return names;
}

const char* language_name(int id) {
    switch (id) {
    case 1: return "Japonés";
    case 2: return "Inglés";
    case 3: return "Francés";
    case 4: return "Italiano";
    case 5: return "Alemán";
    case 7: return "Español";
    case 8: return "Coreano";
    default: return "Desconocido";
    }
}

const char* origin_game_name(int id) {
    switch (id) {
    case 1: return "Zafiro";
    case 2: return "Rubí";
    case 3: return "Esmeralda";
    case 4: return "Rojo Fuego";
    case 5: return "Verde Hoja";
    case 7: return "Oro HeartGold";
    case 8: return "Plata SoulSilver";
    case 10: return "Diamante";
    case 11: return "Perla";
    case 12: return "Platino";
    case 15: return "Colosseum / XD";
    case 20: return "Blanco";
    case 21: return "Negro";
    case 22: return "Blanco 2";
    case 23: return "Negro 2";
    default: return "Desconocido";
    }
}

}  // namespace wl::pokemon::savedit
