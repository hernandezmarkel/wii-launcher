#pragma once
// Tablas de Blanco 2 / Negro 2 que viven en el código y no en NitroFS: la lista de MT (ARM9), los tutores de
// movimientos (overlay 36) y los objetos de Recogida (overlay 166). Implementación propia a partir de los datos
// de la ROM: ningún código de ZX (GPL-3).
//
// Los overlays los carga el juego por el cartucho, así que el parche G5RP los sustituye enteros (sin comprimir,
// con su entrada de la tabla de overlays actualizada). El ARM9 lo carga el runtime de la instalación: sus bytes
// van como rangos del ARM9 (gen5 con «romPatch» 3).
#include "wl/pokemon/rand/nds.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace wl::pokemon::rand::code {

inline constexpr int kTutorOverlay = 36, kPickupOverlay = 166;
inline constexpr std::size_t kTutorCount = 60, kTutorEntrySize = 12, kPickupCount = 29;

struct Overlay {
    int id = -1;
    std::uint64_t entry_at = 0;  // entrada de 32 bytes en la tabla de overlays de la ROM
    std::uint16_t file = 0;      // archivo de la FAT
    std::uint32_t ram = 0;
    std::uint32_t flags = 0;     // byte alto del último campo: bit 0, comprimido
    Bytes image;                 // descomprimido, tal como queda en RAM
};

bool load_overlay(const NdsRom& rom, int id, Overlay& out);
// Sustituye el overlay por `image` sin comprimir y quita la marca de compresión de su entrada.
bool write_overlay(RomPatch& patch, const NdsRom& rom, const Overlay& overlay, const Bytes& image, std::string& error);

struct Arm9 {
    std::uint32_t load = 0;
    Bytes image;  // descomprimido
};
bool load_arm9(const NdsRom& rom, Arm9& out);

// Posiciones de las tablas originales; nullopt si la ROM no tiene la forma esperada.
struct Tables {
    std::optional<std::uint32_t> tm_address;  // RAM: 101 u16 (MT01–MT92, MO01–MO06, MT93–MT95)
    std::optional<std::size_t> tutor_at;      // overlay 36: 60 entradas de 12 bytes (movimiento, coste, hueco)
    std::optional<std::size_t> pickup_at;     // overlay 166: 29 u16 (11 raros y 18 comunes)
};
Tables find_tables(const NdsRom& rom);

// Movimientos de los tutores en el orden de la tabla del overlay 36 (Humilau 13, Driftveil 15, Lentimas 15,
// Nacrene 17) y los objetos originales de Recogida.
const std::array<int, kTutorCount>& original_tutor_moves();
const std::array<int, kPickupCount>& original_pickup_items();

// Bit de compatibilidad (palabra 0–4 desde el byte 0x38 de la ficha, bit) → índice en la tabla de tutores, o -1
// para la palabra 0 (tutores especiales: Voto, Anillo Ígneo… y Cometa Draco), que tiene su lista fija.
int tutor_index(int word, int bit);
int special_tutor_move(int bit);  // palabra 0; 0 si no existe
int tutor_bits(int word);         // bits válidos de cada palabra

}  // namespace wl::pokemon::rand::code
