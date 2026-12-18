#pragma once
// Intercambios prodigiosos de Gen V: el runtime (gen5-recomp, src/nds/wonder_trade.rs, GEN5_WONDER_TRADE) sortea en
// cada intercambio con un personaje el Pokémon que da y acepta cualquiera; aquí se prepara su lista de especies
// (intercambios.bin, G5WT v1) y se reescriben los diálogos para que solo sugieran la sorpresa.
#include "wl/pokemon/rand/nds.h"

#include <cstdint>
#include <functional>
#include <set>
#include <vector>

namespace wl::pokemon::rand {

struct WonderCandidate {
    int species = 0;
    int stage = 0;  // lugar en la cadena evolutiva (0, 1, 2…)
    int bst = 0;
};

// Tope fijo de estadísticas base totales de las especies que un intercambio prodigioso puede dar.
constexpr int kWonderMaxBst = 600;

// G5WT v1: «G5WT» u8 versión (1) u8 banderas u16 nº de especies u32 ofertas (bit n: la oferta n es prodigiosa) u64 clave,
// y por especie u16 número, u8 nivel mínimo, u8 0. Vacío si hay menos de dos especies o alguna fuera de 1–2047.
inline constexpr std::uint32_t kWonderAllOffers = 0x7FFFFFFFu;
Bytes wonder_trade_table(const std::vector<WonderCandidate>& candidates, std::uint64_t key,
                         std::uint32_t offers = kWonderAllOffers, bool pc_boxes = false);

// Diálogos de los intercambios del juego (ediciones españolas). Cada personaje se reconoce por los nombres de sus dos
// Pokémon en un mensaje ancla; sus mensajes pasan a un texto que no nombra ninguna especie. `name` da el nombre
// crudo de una especie (sin terminador). Devuelve cuántos mensajes se reescribieron y anota los bancos tocados.
int wonder_story_dialogues(std::vector<Bytes>& banks, const std::function<std::vector<std::uint16_t>(int)>& name,
                           std::set<std::size_t>& changed);

// Texto con «\n» (salto de línea) y «{vXXXX:a,b}» (código de control con argumentos, en hexadecimal el primero) a caracteres crudos.
std::vector<std::uint16_t> wonder_chars(std::string_view text);

}  // namespace wl::pokemon::rand
