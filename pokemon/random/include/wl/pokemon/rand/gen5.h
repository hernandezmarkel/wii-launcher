#pragma once
// Adaptador del randomizador para la familia Gen V de DS (Blanco 2 / Negro 2). Lee los datos de la ROM
// local, construye el catálogo real de la instalación y genera el parche G5RP de una partida.
#include "wl/pokemon/model.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/nds.h"

#include <array>
#include <filesystem>
#include <functional>
#include <string_view>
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
// Igual que la 10, con «Mejores movimientos» de entrenadores moderado y aleatorio (trainer_moves.cpp).
inline constexpr const char* gen5_moves_algorithm = "wl-rand-gen5-11";
// Versión de la migración de movimientos de entrenadores de las partidas wl-rand-gen5-10 con «Mejores
// movimientos». También forma parte del flujo de azar, así que la 11 produce lo mismo que una partida migrada.
inline constexpr int kTrainerMovesMigration = 1;
// Dificultad por medallas: etapas salvajes por nivel de la zona y jefes (líderes, Alto Mando y campeón) con seis Pokémon,
// movimientos y objetos con sentido. Solo se usa con la opción BadgeScaling; las partidas anteriores no cambian.
inline constexpr const char* gen5_badge_algorithm = "wl-rand-gen5-18";
inline bool gen5_uses_zx(const RandomConfig& config) {
    for (int i = static_cast<int>(Option::BaseStats); i < static_cast<int>(Option::Count); ++i) {
        const auto option = static_cast<Option>(i);
        if (option == Option::BadgeScaling || option == Option::WonderTrades || option == Option::WonderTradePcBoxes) continue;
        if (config[option] != fields[static_cast<std::size_t>(i)].initial) return true;
    }
    return config[Option::Wild] > 2 || config[Option::Starter] > 2 || config[Option::TrainerDifficulty] > 2 ||
           config[Option::Moves] > 1 || config[Option::TmCompatibility] > 1 || config[Option::Ground] > 1 ||
           config[Option::Shops] > 1;
}
inline const char* gen5_algorithm_for(const RandomConfig& config) {
    if (config[Option::BadgeScaling]) return gen5_badge_algorithm;
    if (gen5_uses_zx(config))
        return config[Option::BetterMovesets] && config[Option::Moves] != 3 ? gen5_moves_algorithm : gen5_zx_algorithm;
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
    // intercambios.bin (G5WT v1, GEN5_WONDER_TRADE): especies que sortea el runtime en los intercambios prodigiosos.
    Bytes wonder;
};
// `config` debe estar validada. Determinista: misma ROM, catálogo, algoritmo, configuración y semilla → mismo parche.
bool randomize_gen5(const NdsRom& rom, const Gen5Catalog& catalog, const RandomConfig& config,
                    Gen5Result& out, std::string& error, std::string_view rom_crc = {},
                    const Bytes& expansion_items = {}, const Bytes& expansion_abilities = {},
                    const Bytes& expansion_palettes = {}, bool legacy_story_items = false);
// `legacy_story_items`: solo para reproducir una partida ya creada con un paquete anterior a 139b (no se crean partidas así).

// Comprobaciones de un parche aplicado (para pruebas): ¿quedan movimientos OHKO en los datos de jugador/NPC?
struct Gen5Scan {
    int ohko_learnset = 0, ohko_egg = 0, ohko_trainer = 0, ohko_facilities = 0;
    int metronome_learnset = 0, metronome_egg = 0, metronome_trainer = 0, metronome_facilities = 0;
    int wonder_guard = 0, wild_slots = 0, trainer_mons = 0;
    std::array<int, 3> first_rival{};
};
bool scan_gen5(const NdsRom& rom, const Bytes& patch, const Gen5Catalog& catalog, Gen5Scan& out, std::string& error, bool wide_abilities = false);

// ---- «Mejores movimientos» v2 y migración de partidas existentes (trainer_moves.cpp) ----
// Datos de la partida que usa el sorteo: aprendizaje, huevo, fichas (compatibilidad con MT), datos de movimiento
// y los movimientos de las MT de la partida.
struct TrainerMovesData {
    const Narc& learnsets;
    const Narc& eggs;
    const Narc& personal;
    const Narc& moves;
    const std::array<int, 101>& machines;
    std::string seed, edition;
    std::function<bool(int)> allowed;  // sin OHKO, Metrónomo ni movimientos excluidos
};
int trainer_moves_percent(int level);  // intensidad de mejora de la banda del nivel (10–30)
// `percent_override` > 0 sustituye la intensidad de la banda de nivel (los jefes de la dificultad por medallas usan más).
std::array<int, 4> trainer_moves_v2(const TrainerMovesData& data, int species, int level, int trainer, int slot,
                                    int percent_override = 0);
// Reescribe solo los cuatro movimientos de los Pokémon de entrenador que llevan movimientos propios. Devuelve
// cuántos Pokémon se procesaron.
// Con `only`, solo esos entrenadores.
int apply_trainer_moves_v2(const TrainerMovesData& data, const Narc& trainers, Narc& mons, const std::set<int>* only = nullptr,
                           int percent_override = 0);

struct TrainerMovesMigration {
    Bytes patch;                         // run.g5rp migrado (mismo tamaño y rangos)
    std::vector<std::uint64_t> allowed;  // posiciones de la ROM cambiadas (solo movimientos)
    int trainers = 0, mons = 0, changed_moves = 0;
    std::string report;                  // comprobación de integridad, legible
};
// ¿Necesita la partida la migración? Solo wl-rand-gen5-10 con «Mejores movimientos» y sin Metrónomo, y si no se
// aplicó ya esta versión.
bool needs_trainer_moves_migration(const RandomConfig& config, std::string_view manifest_algorithm, int applied_version);
// Lee la partida (ROM base + run.g5rp), sortea de nuevo los movimientos de entrenadores con la versión 2 y escribe
// solo esos bytes en una copia del parche. Comprueba la integridad antes de devolver.
bool migrate_trainer_moves(const std::filesystem::path& base_rom, const Bytes& run_patch, const RandomConfig& config,
                           TrainerMovesMigration& out, std::string& error);
// Integridad: mismos rangos y cabecera, un único rango distinto, todos los archivos idénticos salvo los equipos y,
// en los equipos, solo campos de movimiento distintos.
bool verify_trainer_moves_migration(const std::filesystem::path& base_rom, const Bytes& before, const Bytes& after,
                                    std::string& report, std::string& error);

// Grutas Ocultas de Negro 2 / Blanco 2 (BUG-03). Tabla propia, fuera de a/1/2/7: por eso el randomizador no las
// tocaba. Ruta y formato según recuerdo del Universal Pokémon Randomizer ZX («Hidden Hollows»), SIN VERIFICAR con una ROM:
// un archivo por gruta, un bloque de 78 bytes por edición (0 = Negro 2, 1 = Blanco 2) con tres rarezas de 26 bytes,
// y en cada rareza las especies de los cuatro grupos como u16 al principio. Solo se cambian esas especies; los
// bytes de forma, nivel y sexo no se tocan (pendiente: confirmar con la ROM que una forma distinta de 0 no pasa a
// la especie nueva).
inline constexpr const char* kHiddenGrottos = "a/2/7/3";
inline constexpr std::size_t kGrottoVersionBlock = 78, kGrottoRaritySlot = 26, kGrottoRarities = 3, kGrottoGroups = 4;
// Flujo aleatorio propio («grottos»): sortearlas no consume números de ningún otro flujo, así que el resto de
// encuentros de una semilla no cambia.
inline constexpr const char* kGrottoStream = "grottos";
// Cambia las especies del bloque de `version` en cada gruta con `choose(original)`. Una gruta cuyo bloque no tenga
// el tamaño o alguna especie fuera de 1..`max_species` no se toca y se cuenta en `skipped` (protege de un formato
// distinto al esperado). Devuelve los huecos cambiados.
int randomize_hidden_grottos(Narc& grottos, int version, int max_species, const std::function<int(int)>& choose,
                             int& skipped);
// Las grutas solo se sortean con encuentros salvajes fijos (no dinámicos) y WL_RAND_GROTTOS=1. Sin la variable,
// randomize_gen5 no carga a/2/7/3 ni crea el flujo «grottos»: la semilla sale igual que antes.
bool hidden_grottos_enabled(const RandomConfig& cfg);
// Sustituta de una especie de gruta con las reglas de los salvajes que tienen sentido para una especie suelta:
// solo Gen V (1..649), sin legendarios, singulares ni ultraentes con «WildNoLegendaries», misma etapa y evolución
// con «WildRestricted», progresión con el mismo suelo que los salvajes (75 %, o 90 % con «similar») y potencia
// similar en los modos «similar». `pool` son las especies permitidas (exclusiones y generaciones ya aplicadas).
// Devuelve 0 si no hay especie original o ninguna candidata cumple: el llamador deja la original.
// Pendiente (necesita la ROM): formas, megas salvajes y niveles de las grutas no se tocan; si una forma guardada
// distinta de 0 pasa a la especie nueva está sin comprobar.
int choose_grotto_species(Rng& rng, const std::vector<const SpeciesEntry*>& pool, const SpeciesEntry* original,
                          const RandomConfig& cfg);

}  // namespace wl::pokemon::rand
