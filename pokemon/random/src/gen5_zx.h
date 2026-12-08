#pragma once
// Opciones del creador con paridad de Universal Pokémon Randomizer ZX 4.6.1 que cambian datos de especies y de
// movimientos (rasgos, evoluciones y datos de movimiento). Implementación propia: ningún código de ZX (GPL-3).
// Cada opción usa su propio flujo de la semilla, así una opción apagada no cambia el resto de la partida.
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace wl::pokemon::rand::zx {

inline constexpr int kGrowthAt = 21, kCatchRateAt = 8, kStatsAt = 0, kTypesAt = 6;
inline constexpr int kShedinja = 292;
inline constexpr int kEvoEntries = 7, kEvoSize = 6;

// Tipos de Gen V (0–16) y el Hada de la expansión (18).
std::vector<int> type_ids(const RandomConfig& cfg);

// Vuelve a calcular BST, tipos, familias, etapas y si evoluciona a partir de los NARC (tras cambiar rasgos o
// evoluciones), con las mismas reglas que load_gen5_catalog.
void refresh_catalog(Gen5Catalog& c, const Narc& personal, const Narc& evolutions);

void base_stats(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary);
void exp_curves(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary);
void types(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary);
bool evolutions(Narc& evolutions, const Gen5Catalog& c, const RandomConfig& cfg, const std::vector<int>& eligible,
                std::vector<std::string>& summary, std::string& error);
void evolution_fixes(Narc& evolutions, const RandomConfig& cfg, std::vector<std::string>& summary);
// Datos de movimiento (potencia, precisión, PP, tipo y categoría); actualiza el catálogo.
void move_data(Narc& moves, Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary);
void catch_rates(Narc& personal, const RandomConfig& cfg, std::vector<std::string>& summary);

// Listas propias de la paridad.
bool trapping_ability(int id);
bool negative_ability(int id);
bool bad_ability(int id);
int ability_group(int id);  // grupo de habilidades con el mismo efecto, o el propio id
bool game_breaking_move(int id);
bool good_damaging(const MoveEntry& m);
bool bad_item(int id);
bool consumable_item(int id);
bool overpowered_item(int id);
bool regular_shop_item(int id);
bool evolution_item(int id);
bool x_item(int id);
bool big_maniac_item(int id);
inline constexpr int kLuckyEgg = 231;

// Compatibilidad con MT y MO (101 bits) y con tutores.
inline constexpr int kMachineBits = 101;
int machine_move(int bit);           // movimiento que enseña el bit, 0 si no existe (con las MT de la partida)
int original_machine_move(int bit);  // el de la ROM original
bool hm_bit(int bit);
// Movimiento del bit de compatibilidad con tutores (palabra 0–4 desde el byte 0x38 de la ficha), 0 si no existe.
int tutor_move(int word, int bit);
// Mientras existe, machine_move y tutor_move devuelven los movimientos sorteados de la partida.
class MachineMoves {
public:
    MachineMoves(const std::array<int, kMachineBits>& machines, const std::array<int, 60>& tutors);
    ~MachineMoves();
    MachineMoves(const MachineMoves&) = delete;
    MachineMoves& operator=(const MachineMoves&) = delete;

private:
    const std::array<int, kMachineBits>* machines_;
    const std::array<int, 60>* tutors_;
};
void tm_compatibility(Narc& personal, const Gen5Catalog& c, const Narc& learnsets, const Narc& evolutions,
                      const RandomConfig& cfg, std::vector<std::string>& summary);
void tutor_compatibility(Narc& personal, const Gen5Catalog& c, const Narc& learnsets, const Narc& evolutions,
                         const RandomConfig& cfg, std::vector<std::string>& summary);
// Mejores movimientos que conoce una especie a un nivel: por nivel, huevo y MT compatibles; hasta tres ofensivos de
// tipos distintos y después lo mejor que quede.
std::array<int, 4> best_moves(const Narc& learnsets, const Narc& eggs, const Narc& personal, const Gen5Catalog& c,
                              int species, int level, const std::function<bool(int)>& allowed);

}  // namespace wl::pokemon::rand::zx
