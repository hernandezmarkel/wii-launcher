#pragma once
// Catálogo de una partida concreta: se lee de la ROM de la instalación con el parche G5RP de esa partida y sus
// tablas (objetos.bin, habilidades.bin, extras.bin). Nunca usa el catálogo más reciente del launcher: una
// Randomlocke anterior a 139b se interpreta con sus propios datos y no se migra.
#include "wl/pokemon/savedit/sav5.h"

#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace wl::pokemon::savedit {

struct PersonalRow {
    bool valid = false;
    std::array<int, 6> base{};       // PS, Atq, Def, Vel, AtE, DfE (orden de los datos personales)
    int type1 = 0, type2 = 0;
    int gender_ratio = 0;            // 0 macho, 254 hembra, 255 sin sexo
    int egg_cycles = 0, growth = 0, base_friendship = 0;
    std::array<int, 3> abilities{};  // con el byte alto ampliado si la partida usa G5AB
    int form_file = 0, form_count = 1;
};

struct MoveInfo {
    int id = 0;
    std::string name, description;
    int type = 0, category = 0, power = 0, accuracy = 0, pp = 0;
    bool modern = false;  // índice interno de la expansión (≥ 601)
};

enum class Pocket { Items = 0, Medicine = 1, Machines = 2, Berries = 3, Key = 4, None = 15 };

struct ItemInfo {
    int id = 0;
    std::string name, description;
    Pocket pocket = Pocket::None;
    bool exists = false;     // tiene datos y nombre en esta partida
    bool alias = false;      // fila añadida de G5IT (por encima de 638)
    int kind = 0, donor = 0; // G5IT
    bool mega_stone = false;
    int mega_species = 0, mega_form = 0;
    bool infinite_candy = false;
};

struct FormInfo {
    int form = 0;
    int row = 0;             // fila personal efectiva
    std::string label;
    bool mega = false;       // forma mega (permanente si se guarda)
    bool battle_only = false;// el juego la revierte al salir del combate o del equipo
};

struct SaveSource {
    std::string edition;                 // pokemon-black-2 / pokemon-white-2
    std::filesystem::path rom;           // rom.nds de la instalación (caché)
    std::filesystem::path random_dir;    // carpeta random/ de la partida, vacía si es una partida original
};

struct Catalog {
    std::string edition, game_code;
    bool randomlocke = false, expansion = false;
    std::string algorithm, catalog_id, patch_sha256, rom_revision, seed;
    int minimum_expansion = 0, species_limit = 649, items_format = 0, abilities_format = 0;
    bool wide_abilities = false;
    std::vector<std::string> notes;

    std::vector<std::string> species_names;  // por ID interno
    std::vector<PersonalRow> personal;       // por fila
    std::vector<int> species;                // IDs internos seleccionables (base, sin filas de forma)
    std::vector<MoveInfo> moves;             // por ID (vacío = no existe)
    std::vector<std::string> ability_names, ability_descriptions;
    std::vector<ItemInfo> items;             // por ID
    std::vector<std::string> type_names;
    int infinite_candy = 0;
    int extras_first_box = 0, extras_egg_count = 0;

    bool valid_species(int id) const;
    bool valid_move(int id) const { return id > 0 && id < static_cast<int>(moves.size()) && !moves[static_cast<std::size_t>(id)].name.empty(); }
    bool valid_ability(int id) const { return id > 0 && id < static_cast<int>(ability_names.size()) && !ability_names[static_cast<std::size_t>(id)].empty(); }
    bool valid_item(int id) const { return id > 0 && id < static_cast<int>(items.size()) && items[static_cast<std::size_t>(id)].exists; }
    std::string species_name(int id) const;
    std::string move_name(int id) const;
    std::string ability_name(int id) const;
    std::string item_name(int id) const;
    std::string type_name(int id) const;
    static int national(int internal);   // número nacional (las especies de la expansión empiezan en 756 → 650)
    int row(int species, int form) const;  // fila personal de una especie y forma
    const PersonalRow* personal_of(int species, int form) const;
    std::vector<FormInfo> forms(int species) const;
    int max_form(int species) const;
};

bool load_catalog(const SaveSource& source, Catalog& out, std::string& error);

const std::array<const char*, 25>& nature_names();
const char* language_name(int id);
const char* origin_game_name(int id);

}  // namespace wl::pokemon::savedit
