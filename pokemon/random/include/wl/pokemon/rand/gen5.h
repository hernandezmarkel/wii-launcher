#pragma once
// Adaptador del randomizador para la familia Gen V de DS (Blanco 2 / Negro 2). Lee los datos de la ROM
// local, construye el catálogo real de la instalación y genera el parche G5RP de una partida.
#include "wl/pokemon/model.h"
#include "wl/pokemon/rand/nds.h"

#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace wl::pokemon::rand {

inline constexpr const char* gen5_algorithm = "wl-rand-gen5-5";
inline constexpr const char* gen5_expansion_algorithm = "wl-rand-gen5-7";
inline constexpr const char* gen5_rewards_algorithm = "wl-rand-gen5-8";
inline constexpr const char* gen5_beta2_algorithm = "wl-rand-gen5-9";
// Creador con paridad de ZX 4.6.1: cualquier opción nueva o modo nuevo de una opción anterior.
inline constexpr const char* gen5_zx_algorithm = "wl-rand-gen5-10";
inline bool gen5_uses_zx(const RandomConfig& config) {
    for (int i = static_cast<int>(Option::BaseStats); i < static_cast<int>(Option::Count); ++i)
        if (config.options[static_cast<std::size_t>(i)] != fields[static_cast<std::size_t>(i)].initial) return true;
    return config[Option::Wild] > 2 || config[Option::Starter] > 2 || config[Option::TrainerDifficulty] > 2 ||
           config[Option::Moves] > 1 || config[Option::TmCompatibility] > 1 || config[Option::Ground] > 1 ||
           config[Option::Shops] > 1;
}
inline const char* gen5_algorithm_for(const RandomConfig& config) {
    if (gen5_uses_zx(config)) return gen5_zx_algorithm;
    if (!config[Option::Progressive] && !config[Option::TrainerExtras] && !config[Option::WildDynamic] &&
        (config.algorithm == gen5_rewards_algorithm || config.algorithm == gen5_expansion_algorithm ||
         config.algorithm == gen5_algorithm)) {
        if (config[Option::Gifts]) return gen5_rewards_algorithm;
        return config.expansion ? gen5_expansion_algorithm : gen5_algorithm;
    }
    return gen5_beta2_algorithm;
}

struct SpeciesEntry {
    int id = 0, generation = 0, bst = 0, stage = 0, family = 0;
    int types[2]{};
    bool legendary = false, mythical = false, ultra = false, evolves = false;
    std::string name;
};
struct MoveEntry {
    int id = 0, type = 0, category = 0, power = 0, accuracy = 0, effect = 0;
    bool ohko = false;
    std::string name;
};
struct NamedId { int id = 0; std::string name; };
struct Gen5FormEntry {
    int species = 0;   // especie base interna
    int form = 0;      // número de forma guardado por el juego
    int personal = 0;  // fila del NARC con sus datos propios
};

struct Gen5Catalog {
    std::string game_code, hash;  // hash: SHA-256 de los NARC que usa el randomizador
    std::string items_sha256;     // edición del catálogo G5IT v4 que lee el launcher
    int base_species = 0;          // especies base (sin formas), deducido de los datos
    std::vector<SpeciesEntry> species;
    std::vector<Gen5FormEntry> forms;   // formas con fila propia, ordenadas por índice personal
    std::vector<MoveEntry> moves;
    std::vector<NamedId> abilities;
    std::vector<int> ohko_moves;       // por efecto, no solo por nombre
    std::set<Option> supported;        // opciones con efecto real en esta ROM
    std::map<Option, std::set<int>> unsupported_values;  // modos concretos sin soporte de una opción admitida
    std::vector<std::string> notes;    // limitaciones detectadas (p. ej. desplazamientos no verificados)
};

bool load_gen5_catalog(const NdsRom& rom, Gen5Catalog& out, std::string& error);

struct Gen5Result {
    Bytes patch;
    std::string manifest;              // JSON, sin rutas ni datos privados
    std::vector<std::string> summary;  // resumen sin spoilers (recuentos)
    std::string patch_sha256;
    int starters[3]{};
    // encuentros.bin (G5EN v1, GEN5_ENCOUNTERS): listas de candidatos por especie original; vacío sin encuentros dinámicos.
    Bytes encounters;
    // extras.bin (G5RX v1, GEN5_EXTRAS): el Caramelo Infinito y los huevos de las cajas 4 y 5.
    Bytes extras;
};
// `config` debe estar validada. Determinista: misma ROM, catálogo, algoritmo, configuración y semilla → mismo parche.
bool randomize_gen5(const NdsRom& rom, const Gen5Catalog& catalog, const RandomConfig& config,
                    Gen5Result& out, std::string& error, std::string_view rom_crc = {},
                    const Bytes& expansion_items = {}, const Bytes& expansion_abilities = {},
                    const Bytes& expansion_palettes = {});

// Comprobaciones de un parche aplicado (para pruebas): ¿quedan movimientos OHKO en los datos de jugador/NPC?
struct Gen5Scan {
    int ohko_learnset = 0, ohko_egg = 0, ohko_trainer = 0, ohko_facilities = 0;
    int metronome_learnset = 0, metronome_egg = 0, metronome_trainer = 0, metronome_facilities = 0;
    int wonder_guard = 0, wild_slots = 0, trainer_mons = 0;
    std::array<int, 3> first_rival{};
};
bool scan_gen5(const NdsRom& rom, const Bytes& patch, const Gen5Catalog& catalog, Gen5Scan& out, std::string& error, bool wide_abilities = false);

}  // namespace wl::pokemon::rand
