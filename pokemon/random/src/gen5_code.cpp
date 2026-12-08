#include "gen5_code.h"

#include "gen5_zx.h"
#include "wl/pokemon/rand/expansion.h"  // blz_decompress

#include <algorithm>

namespace wl::pokemon::rand::code {

namespace {

constexpr std::array<int, kTutorCount> kTutorMoves = {
    // Bulevar Arcoíris (Humilau): 13
    20, 173, 282, 235, 257, 272, 215, 366, 143, 220, 202, 409, 355,
    // Ciudad Fayenza (Driftveil): 15
    450, 343, 162, 530, 324, 442, 402, 529, 340, 67, 441, 253, 9, 7, 8,
    // Ciudad Lentimas: 15
    380, 388, 180, 495, 270, 271, 478, 472, 283, 200, 278, 289, 446, 214, 285,
    // Ciudad Esmalte (Nacrene): 17
    277, 335, 414, 492, 356, 393, 334, 387, 276, 527, 196, 401, 399, 428, 406, 304, 231};
// Primera entrada y tamaño de cada grupo de la tabla, y grupo de cada palabra de la ficha (1–4).
constexpr std::array<int, 4> kGroupStart = {0, 13, 28, 43};
constexpr std::array<int, 4> kGroupSize = {13, 15, 15, 17};
constexpr std::array<int, 4> kWordGroup = {1, 3, 0, 2};
constexpr std::array<int, 7> kSpecialTutors = {520, 519, 518, 338, 307, 308, 434};

constexpr std::array<int, kPickupCount> kPickupItems = {
    25, 92, 221, 23, 38, 278, 537, 40, 537, 234, 537,                          // raros
    17, 18, 26, 3, 79, 78, 27, 25, 2, 28, 50, 80, 81, 93, 23, 29, 51, 41};     // comunes

constexpr std::uint32_t kNitroCode = 0x2106C0DE;

std::optional<std::size_t> find_unique(const Bytes& data, const Bytes& pattern, std::size_t align) {
    std::optional<std::size_t> found;
    for (auto it = std::search(data.begin(), data.end(), pattern.begin(), pattern.end()); it != data.end();
         it = std::search(it + 1, data.end(), pattern.begin(), pattern.end())) {
        const auto at = static_cast<std::size_t>(it - data.begin());
        if (at % align) continue;
        if (found) return std::nullopt;  // ambiguo
        found = at;
    }
    return found;
}

}  // namespace

const std::array<int, kTutorCount>& original_tutor_moves() { return kTutorMoves; }
const std::array<int, kPickupCount>& original_pickup_items() { return kPickupItems; }

int tutor_index(int word, int bit) {
    if (word < 1 || word > 4 || bit < 0) return -1;
    const int group = kWordGroup[static_cast<std::size_t>(word - 1)];
    return bit < kGroupSize[static_cast<std::size_t>(group)] ? kGroupStart[static_cast<std::size_t>(group)] + bit : -1;
}

int special_tutor_move(int bit) {
    return bit >= 0 && bit < static_cast<int>(kSpecialTutors.size()) ? kSpecialTutors[static_cast<std::size_t>(bit)] : 0;
}

int tutor_bits(int word) {
    if (word == 0) return static_cast<int>(kSpecialTutors.size());
    if (word < 1 || word > 4) return 0;
    return kGroupSize[static_cast<std::size_t>(kWordGroup[static_cast<std::size_t>(word - 1)])];
}

bool load_overlay(const NdsRom& rom, int id, Overlay& out) {
    Bytes header;
    if (!rom.read(0, 0x60, header)) return false;
    const std::uint32_t table = u32(header, 0x50), size = u32(header, 0x54);
    Bytes entries;
    if (!rom.read(table, size, entries)) return false;
    for (std::size_t at = 0; at + 32 <= entries.size(); at += 32) {
        if (static_cast<int>(u32(entries, at)) != id) continue;
        out.id = id;
        out.entry_at = table + at;
        out.ram = u32(entries, at + 4);
        const std::uint32_t ram_size = u32(entries, at + 8);
        out.file = static_cast<std::uint16_t>(u32(entries, at + 24));
        const std::uint32_t last = u32(entries, at + 28);
        out.flags = last >> 24;
        Bytes file;
        if (!rom.read_file(out.file, file)) return false;
        out.image = out.flags & 1 ? blz_decompress(file) : file;
        return !out.image.empty() && out.image.size() == ram_size;
    }
    return false;
}

bool write_overlay(RomPatch& patch, const NdsRom& rom, const Overlay& overlay, const Bytes& image, std::string& error) {
    if (image.size() != overlay.image.size()) { error = "El overlay cambia de tamaño."; return false; }
    if (!patch.replace_file(overlay.file, image, error)) return false;
    Bytes last(4);
    put32(last, 0, (overlay.flags & ~1u) << 24 | static_cast<std::uint32_t>(image.size()));
    (void)rom;
    return patch.replace_bytes(overlay.entry_at + 28, last, error);
}

bool load_arm9(const NdsRom& rom, Arm9& out) {
    Bytes header;
    if (!rom.read(0, 0x60, header)) return false;
    const std::uint32_t offset = u32(header, 0x20), load = u32(header, 0x28), size = u32(header, 0x2C);
    Bytes binary;
    if (!rom.read(offset, size, binary)) return false;
    // Parámetros del módulo: justo antes de la marca «nitrocode» del SDK; el sexto campo es el final de la parte
    // comprimida (0 si el binario ya está descomprimido).
    Bytes magic(8);
    put32(magic, 0, 0xDEC00621);
    put32(magic, 4, kNitroCode);
    const auto it = std::search(binary.begin(), binary.end(), magic.begin(), magic.end());
    if (it == binary.end() || it - binary.begin() < 0x1C) return false;
    const auto params = static_cast<std::size_t>(it - binary.begin()) - 0x1C;
    const std::uint32_t compressed_end = u32(binary, params + 0x14);
    out.load = load;
    if (!compressed_end) {
        out.image = std::move(binary);
        return true;
    }
    if (compressed_end <= load || compressed_end - load > binary.size()) return false;
    const std::size_t length = compressed_end - load;
    out.image = blz_decompress(Bytes(binary.begin(), binary.begin() + static_cast<std::ptrdiff_t>(length)));
    if (out.image.empty()) return false;
    out.image.insert(out.image.end(), binary.begin() + static_cast<std::ptrdiff_t>(length), binary.end());
    return true;
}

Tables find_tables(const NdsRom& rom) {
    Tables t;
    Arm9 arm9;
    if (load_arm9(rom, arm9)) {
        Bytes pattern;
        for (int bit = 0; bit < zx::kMachineBits; ++bit) {
            pattern.push_back(static_cast<std::uint8_t>(zx::original_machine_move(bit) & 0xFF));
            pattern.push_back(static_cast<std::uint8_t>(zx::original_machine_move(bit) >> 8));
        }
        if (const auto at = find_unique(arm9.image, pattern, 2)) t.tm_address = arm9.load + static_cast<std::uint32_t>(*at);
    }
    Overlay tutors;
    if (load_overlay(rom, kTutorOverlay, tutors)) {
        Bytes first(4);
        put32(first, 0, static_cast<std::uint32_t>(kTutorMoves[0]));
        // Cada entrada lleva el movimiento, su coste en PB y su hueco: se comprueban los 60 movimientos y que los
        // huecos de cada grupo sean una permutación.
        for (auto it = std::search(tutors.image.begin(), tutors.image.end(), first.begin(), first.end());
             it != tutors.image.end(); it = std::search(it + 1, tutors.image.end(), first.begin(), first.end())) {
            const auto at = static_cast<std::size_t>(it - tutors.image.begin());
            if (at % 4 || at + kTutorCount * kTutorEntrySize > tutors.image.size()) continue;
            bool ok = true;
            for (std::size_t k = 0; k < kTutorCount && ok; ++k)
                ok = u32(tutors.image, at + k * kTutorEntrySize) == static_cast<std::uint32_t>(kTutorMoves[k]);
            for (std::size_t g = 0; g < kGroupStart.size() && ok; ++g) {
                std::vector<bool> seen(static_cast<std::size_t>(kGroupSize[g]));
                for (int k = 0; k < kGroupSize[g] && ok; ++k) {
                    const auto slot = u32(tutors.image, at + static_cast<std::size_t>(kGroupStart[g] + k) * kTutorEntrySize + 8);
                    ok = slot < seen.size() && !seen[slot];
                    if (ok) seen[slot] = true;
                }
            }
            if (ok) { t.tutor_at = at; break; }
        }
    }
    Overlay pickup;
    if (load_overlay(rom, kPickupOverlay, pickup)) {
        Bytes pattern;
        for (int item : kPickupItems) {
            pattern.push_back(static_cast<std::uint8_t>(item & 0xFF));
            pattern.push_back(static_cast<std::uint8_t>(item >> 8));
        }
        t.pickup_at = find_unique(pickup.image, pattern, 2);
    }
    return t;
}

}  // namespace wl::pokemon::rand::code
