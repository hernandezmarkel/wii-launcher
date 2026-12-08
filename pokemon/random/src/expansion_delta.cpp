// G5RD v1: receta de un expansion.g5rp a partir de la ROM del jugador (expansion_delta.h).
#include "wl/pokemon/rand/expansion_delta.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace wl::pokemon::rand {
namespace fs = std::filesystem;

namespace {

constexpr std::size_t kBlock = 64;
constexpr std::size_t kHeader = 4 + 4 + 4 + 4 + 8 + 32;
constexpr std::uint8_t kEnd = 0, kCopy = 1, kAdd = 2;

std::uint64_t block_hash(const std::uint8_t* p) {
    std::uint64_t h = 0x9E3779B97F4A7C15ull;
    for (std::size_t k = 0; k < kBlock; k += 8) {
        std::uint64_t v;
        std::memcpy(&v, p + k, 8);
        h = (h ^ v) * 0xFF51AFD7ED558CCDull;
        h ^= h >> 29;
    }
    return h;
}

void put_varint(Bytes& out, std::uint64_t v) {
    while (v >= 0x80) {
        out.push_back(static_cast<std::uint8_t>(v | 0x80));
        v >>= 7;
    }
    out.push_back(static_cast<std::uint8_t>(v));
}

bool get_varint(const Bytes& in, std::size_t& at, std::uint64_t& v) {
    v = 0;
    for (int shift = 0; shift < 64; shift += 7) {
        if (at >= in.size()) return false;
        const auto b = in[at++];
        v |= std::uint64_t{b & 0x7Fu} << shift;
        if (!(b & 0x80)) return true;
    }
    return false;
}

void put_le(Bytes& out, std::uint64_t v, int bytes) {
    for (int k = 0; k < bytes; ++k) out.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
}

std::uint64_t get_le(const Bytes& in, std::size_t at, int bytes) {
    std::uint64_t v = 0;
    for (int k = 0; k < bytes; ++k) v |= std::uint64_t{in[at + static_cast<std::size_t>(k)]} << (8 * k);
    return v;
}

const std::array<std::uint32_t, 256>& crc_table() {
    static const auto table = [] {
        std::array<std::uint32_t, 256> t{};
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    return table;
}

bool read_all(const fs::path& path, Bytes& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), {});
    return true;
}

std::string hex_of(const Bytes& raw) {
    static const char* digits = "0123456789abcdef";
    std::string s;
    for (auto b : raw) {
        s += digits[b >> 4];
        s += digits[b & 15];
    }
    return s;
}

}  // namespace

std::uint32_t crc32_of_file(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::uint32_t c = 0xFFFFFFFFu;
    std::vector<char> buffer(1 << 20);
    const auto& t = crc_table();
    while (in) {
        in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        for (std::streamsize k = 0; k < in.gcount(); ++k)
            c = t[(c ^ static_cast<std::uint8_t>(buffer[static_cast<std::size_t>(k)])) & 0xFF] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

bool encode_expansion_delta(const fs::path& base_rom, const Bytes& target, Bytes& delta, DeltaStats& stats,
                            std::string& error) {
    Bytes base;
    if (!read_all(base_rom, base) || base.size() < 0x200) {
        error = "No se puede leer la ROM base.";
        return false;
    }
    // Índice de bloques alineados de la ROM (sin los de relleno: un solo valor repetido).
    std::vector<std::pair<std::uint64_t, std::uint32_t>> index;
    index.reserve(base.size() / kBlock);
    for (std::size_t at = 0; at + kBlock <= base.size(); at += kBlock) {
        const auto* p = base.data() + at;
        if (std::all_of(p, p + kBlock, [p](std::uint8_t b) { return b == p[0]; })) continue;
        index.push_back({block_hash(p), static_cast<std::uint32_t>(at)});
    }
    std::sort(index.begin(), index.end());

    stats = {};
    stats.output = target.size();
    delta.clear();
    delta.insert(delta.end(), {'G', '5', 'R', 'D', 1, 0, 0, 0});
    // Base = ROM (código de juego en 0x0C) o, en las actualizaciones diferenciales, el expansion.g5rp anterior.
    const std::size_t code_at = std::memcmp(base.data(), "G5RP", 4) == 0 ? 0 : 0x0C;
    delta.insert(delta.end(), base.begin() + static_cast<std::ptrdiff_t>(code_at), base.begin() + static_cast<std::ptrdiff_t>(code_at + 4));
    const auto& t = crc_table();
    std::uint32_t crc = 0xFFFFFFFFu;
    for (auto b : base) crc = t[(crc ^ b) & 0xFF] ^ (crc >> 8);
    put_le(delta, crc ^ 0xFFFFFFFFu, 4);
    put_le(delta, target.size(), 8);
    const auto sha = sha256_hex(target.data(), target.size());
    for (std::size_t k = 0; k < 64; k += 2) delta.push_back(static_cast<std::uint8_t>(std::stoi(sha.substr(k, 2), nullptr, 16)));

    std::size_t literal = 0;  // inicio de los bytes pendientes de ADD
    const auto flush = [&](std::size_t end) {
        if (end <= literal) return;
        delta.push_back(kAdd);
        put_varint(delta, end - literal);
        delta.insert(delta.end(), target.begin() + static_cast<std::ptrdiff_t>(literal), target.begin() + static_cast<std::ptrdiff_t>(end));
        stats.added += end - literal;
        ++stats.adds;
    };
    std::size_t i = 0;
    while (i + kBlock <= target.size()) {
        const auto h = block_hash(target.data() + i);
        auto it = std::lower_bound(index.begin(), index.end(), std::pair{h, std::uint32_t{0}});
        std::size_t best_len = 0, best_src = 0, best_back = 0;
        for (int tries = 0; it != index.end() && it->first == h && tries < 8; ++it, ++tries) {
            const std::size_t src = it->second;
            if (std::memcmp(base.data() + src, target.data() + i, kBlock) != 0) continue;
            std::size_t len = kBlock;
            while (i + len < target.size() && src + len < base.size() && target[i + len] == base[src + len]) ++len;
            std::size_t back = 0;
            while (i - back > literal && src > back && target[i - back - 1] == base[src - back - 1]) ++back;
            if (len + back > best_len + best_back) best_len = len, best_src = src, best_back = back;
        }
        if (best_len == 0) {
            ++i;
            continue;
        }
        const std::size_t start = i - best_back;
        flush(start);
        delta.push_back(kCopy);
        put_varint(delta, best_src - best_back);
        put_varint(delta, best_len + best_back);
        stats.copied += best_len + best_back;
        ++stats.copies;
        i = start + best_len + best_back;
        literal = i;
    }
    flush(target.size());
    delta.push_back(kEnd);
    return true;
}

bool read_delta_header(const Bytes& delta, DeltaHeader& header, std::string& error) {
    if (delta.size() < kHeader + 1 || std::memcmp(delta.data(), "G5RD", 4) != 0 || delta[4] != 1) {
        error = "El paquete de expansión descargado no tiene un formato válido.";
        return false;
    }
    header.game_code.assign(delta.begin() + 8, delta.begin() + 12);
    header.base_crc32 = static_cast<std::uint32_t>(get_le(delta, 12, 4));
    header.output_size = get_le(delta, 16, 8);
    header.output_sha256 = hex_of(Bytes(delta.begin() + 24, delta.begin() + 56));
    return true;
}

bool apply_expansion_delta(const fs::path& base_rom, const Bytes& delta, Bytes& output, std::string& error,
                           const std::function<bool(std::uint64_t, std::uint64_t)>& progress) {
    DeltaHeader header;
    if (!read_delta_header(delta, header, error)) return false;
    if (header.output_size > (1ull << 31)) {
        error = "El paquete de expansión es demasiado grande.";
        return false;
    }
    std::ifstream rom(base_rom, std::ios::binary);
    std::error_code ec;
    const auto rom_size = fs::file_size(base_rom, ec);
    char code[4]{};
    const bool differential = header.game_code == "G5RP";
    if (!rom || ec || !rom.seekg(differential ? 0 : 0x0C).read(code, 4) || std::string(code, 4) != header.game_code) {
        error = "La ROM instalada no es la edición de este paquete de expansión.";
        return false;
    }
    if (differential && crc32_of_file(base_rom) != header.base_crc32) {
        error = "La expansión instalada no es la versión de la que parte esta actualización.";
        return false;
    }
    output.clear();
    output.reserve(static_cast<std::size_t>(header.output_size));
    std::size_t at = kHeader;
    for (;;) {
        if (at >= delta.size()) {
            error = "El paquete de expansión está incompleto.";
            return false;
        }
        const auto op = delta[at++];
        if (op == kEnd) break;
        std::uint64_t a = 0, b = 0;
        if (op == kCopy) {
            if (!get_varint(delta, at, a) || !get_varint(delta, at, b) || a + b > rom_size ||
                output.size() + b > header.output_size) {
                error = "El paquete de expansión está dañado.";
                return false;
            }
            const auto old = output.size();
            output.resize(old + static_cast<std::size_t>(b));
            if (!rom.seekg(static_cast<std::streamoff>(a)).read(reinterpret_cast<char*>(output.data() + old), static_cast<std::streamsize>(b))) {
                error = "No se pudo leer la ROM instalada.";
                return false;
            }
        } else if (op == kAdd) {
            if (!get_varint(delta, at, a) || a > delta.size() - at || output.size() + a > header.output_size) {
                error = "El paquete de expansión está dañado.";
                return false;
            }
            output.insert(output.end(), delta.begin() + static_cast<std::ptrdiff_t>(at), delta.begin() + static_cast<std::ptrdiff_t>(at + a));
            at += static_cast<std::size_t>(a);
        } else {
            error = "El paquete de expansión está dañado.";
            return false;
        }
        if (progress && !progress(output.size(), header.output_size)) {
            error = "Cancelado.";
            return false;
        }
    }
    if (output.size() != header.output_size || sha256_hex(output.data(), output.size()) != header.output_sha256) {
        error = "La expansión reconstruida no coincide con la esperada: la ROM no es la versión compatible (edición, "
                "idioma o revisión) o el paquete está dañado.";
        output.clear();
        return false;
    }
    return true;
}

}  // namespace wl::pokemon::rand
