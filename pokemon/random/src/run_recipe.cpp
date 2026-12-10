// G5RR v1: receta del run.g5rp de una Randomlocke a partir de las bases locales (run_recipe.h).
#include "wl/pokemon/rand/run_recipe.h"

#include "wl/pokemon/rand/core.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>

namespace wl::pokemon::rand {
namespace fs = std::filesystem;

namespace {

constexpr std::size_t kBlock = 32;
constexpr std::uint8_t kEnd = 0, kCopy = 1, kAdd = 2;
constexpr std::size_t kMaxBases = 8;
constexpr std::uint64_t kMaxOutput = 1ull << 31;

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

bool read_all(const fs::path& path, Bytes& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size > (1ull << 32)) return false;
    out.resize(static_cast<std::size_t>(size));
    return size == 0 || static_cast<bool>(in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size)));
}

std::string hex_of(const std::uint8_t* raw, std::size_t n) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (std::size_t k = 0; k < n; ++k) {
        out.push_back(digits[raw[k] >> 4]);
        out.push_back(digits[raw[k] & 15]);
    }
    return out;
}

bool put_hex(Bytes& out, const std::string& hex) {
    if (hex.size() != 64 || hex.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
    for (std::size_t k = 0; k < 64; k += 2) out.push_back(static_cast<std::uint8_t>(std::stoi(hex.substr(k, 2), nullptr, 16)));
    return true;
}

bool fail(std::string& error, const char* why) {
    error = why;
    return false;
}

}  // namespace

bool describe_recipe_base(const fs::path& file, RecipeBaseKind kind, RecipeBase& out, std::string& error) {
    Bytes data;
    if (!read_all(file, data) || data.empty()) return fail(error, "No se pudo leer un archivo base de la partida.");
    if (kind == RecipeBaseKind::Patch && (data.size() < 12 || std::memcmp(data.data(), "G5RP", 4) != 0))
        return fail(error, "Un parche base no tiene formato G5RP.");
    out = {file, kind, sha256_hex(data.data(), data.size()), data.size()};
    return true;
}

bool encode_run_recipe(const std::vector<RecipeBase>& bases, const Bytes& target, Bytes& recipe, RecipeStats& stats,
                       std::string& error) {
    recipe.clear();
    stats = {};
    if (bases.empty() || bases.size() > kMaxBases || bases.front().kind != RecipeBaseKind::Rom)
        return fail(error, "La receta necesita la ROM como primera base.");
    if (target.empty() || target.size() > kMaxOutput) return fail(error, "El parche de la partida no tiene un tamaño válido.");
    std::vector<Bytes> data(bases.size());
    // Índice de bloques alineados de cada base, sin los de relleno (un solo valor repetido).
    std::vector<std::pair<std::uint64_t, std::uint64_t>> index;
    for (std::size_t b = 0; b < bases.size(); ++b) {
        if (!read_all(bases[b].path, data[b]) || data[b].size() != bases[b].size ||
            sha256_hex(data[b].data(), data[b].size()) != bases[b].sha256)
            return fail(error, "Un archivo base cambió mientras se preparaba la receta.");
        const auto& base = data[b];
        for (std::size_t at = 0; at + kBlock <= base.size(); at += kBlock) {
            const auto* p = base.data() + at;
            if (std::all_of(p, p + kBlock, [p](std::uint8_t v) { return v == p[0]; })) continue;
            index.push_back({block_hash(p), (std::uint64_t{b} << 56) | at});
        }
    }
    std::sort(index.begin(), index.end());

    recipe.insert(recipe.end(), {'G', '5', 'R', 'R', 1, 0, 0, 0});
    recipe.push_back(static_cast<std::uint8_t>(bases.size()));
    for (const auto& base : bases) {
        if (!put_hex(recipe, base.sha256)) return fail(error, "Huella de base no válida.");
        put_le(recipe, base.size, 8);
        recipe.push_back(static_cast<std::uint8_t>(base.kind));
    }
    put_le(recipe, target.size(), 8);
    const auto sha = sha256_hex(target.data(), target.size());
    put_hex(recipe, sha);

    stats.output = target.size();
    std::size_t literal = 0;
    const auto flush = [&](std::size_t end) {
        if (end <= literal) return;
        recipe.push_back(kAdd);
        put_varint(recipe, end - literal);
        recipe.insert(recipe.end(), target.begin() + static_cast<std::ptrdiff_t>(literal), target.begin() + static_cast<std::ptrdiff_t>(end));
        stats.added += end - literal;
        ++stats.adds;
    };
    std::size_t i = 0;
    while (i + kBlock <= target.size()) {
        const auto h = block_hash(target.data() + i);
        auto it = std::lower_bound(index.begin(), index.end(), std::pair{h, std::uint64_t{0}});
        std::size_t best_len = 0, best_src = 0, best_back = 0, best_base = 0;
        for (int tries = 0; it != index.end() && it->first == h && tries < 8; ++it, ++tries) {
            const std::size_t b = static_cast<std::size_t>(it->second >> 56);
            const std::size_t src = static_cast<std::size_t>(it->second & ((std::uint64_t{1} << 56) - 1));
            const auto& base = data[b];
            if (std::memcmp(base.data() + src, target.data() + i, kBlock) != 0) continue;
            std::size_t len = kBlock;
            while (i + len < target.size() && src + len < base.size() && target[i + len] == base[src + len]) ++len;
            std::size_t back = 0;
            while (i - back > literal && src > back && target[i - back - 1] == base[src - back - 1]) ++back;
            if (len + back > best_len + best_back) best_len = len, best_src = src, best_back = back, best_base = b;
        }
        if (best_len == 0) {
            ++i;
            continue;
        }
        const std::size_t start = i - best_back;
        flush(start);
        recipe.push_back(kCopy);
        put_varint(recipe, best_base);
        put_varint(recipe, best_src - best_back);
        put_varint(recipe, best_len + best_back);
        stats.copied += best_len + best_back;
        ++stats.copies;
        i = start + best_len + best_back;
        literal = i;
    }
    flush(target.size());
    recipe.push_back(kEnd);

    // La receta solo debe pedir las bases que usa: otro PC no necesita tener las demás.
    std::vector<bool> used(bases.size());
    used[0] = true;
    {
        std::size_t at = 9 + bases.size() * 41 + 40;
        for (std::uint64_t a = 0, b = 0, c = 0;;) {
            const auto op = recipe[at++];
            if (op == kEnd) break;
            if (op == kCopy) {
                get_varint(recipe, at, a), get_varint(recipe, at, b), get_varint(recipe, at, c);
                used[static_cast<std::size_t>(a)] = true;
            } else {
                get_varint(recipe, at, a);
                at += static_cast<std::size_t>(a);
            }
        }
    }
    if (std::find(used.begin(), used.end(), false) != used.end()) {
        std::vector<RecipeBase> subset;
        for (std::size_t b = 0; b < bases.size(); ++b)
            if (used[b]) subset.push_back(bases[b]);
        return encode_run_recipe(subset, target, recipe, stats, error);
    }

    // Comprobación: la receta rehace exactamente el parche con estas bases.
    Bytes again;
    std::string why;
    if (!apply_run_recipe(bases, recipe, again, why) || again != target) {
        recipe.clear();
        return fail(error, "La receta de la partida no se pudo verificar.");
    }
    return true;
}

bool read_run_recipe_header(const Bytes& recipe, RecipeHeader& header, std::string& error) {
    header = {};
    if (recipe.size() < 9 || std::memcmp(recipe.data(), "G5RR", 4) != 0 || recipe[4] != 1)
        return fail(error, "La receta de la partida no tiene un formato válido.");
    const std::size_t count = recipe[8];
    std::size_t at = 9;
    if (count == 0 || count > kMaxBases || recipe.size() < at + count * 41 + 40 + 1)
        return fail(error, "La receta de la partida está incompleta.");
    for (std::size_t b = 0; b < count; ++b) {
        RecipeBase base;
        base.sha256 = hex_of(recipe.data() + at, 32);
        base.size = get_le(recipe, at + 32, 8);
        const auto kind = recipe[at + 40];
        if (kind > 1) return fail(error, "La receta de la partida pide una base desconocida.");
        base.kind = static_cast<RecipeBaseKind>(kind);
        header.bases.push_back(std::move(base));
        at += 41;
    }
    header.output_size = get_le(recipe, at, 8);
    header.output_sha256 = hex_of(recipe.data() + at + 8, 32);
    if (header.output_size == 0 || header.output_size > kMaxOutput || header.bases.front().kind != RecipeBaseKind::Rom)
        return fail(error, "La receta de la partida no es válida.");
    return true;
}

bool apply_run_recipe(const std::vector<RecipeBase>& bases, const Bytes& recipe, Bytes& output, std::string& error) {
    output.clear();
    RecipeHeader header;
    if (!read_run_recipe_header(recipe, header, error)) return false;
    if (bases.size() != header.bases.size()) return fail(error, "Faltan archivos base para rehacer la partida.");
    std::vector<std::ifstream> files;
    for (std::size_t b = 0; b < bases.size(); ++b) {
        if (bases[b].sha256 != header.bases[b].sha256 || bases[b].size != header.bases[b].size)
            return fail(error, "Un archivo base no es el que pide la receta.");
        files.emplace_back(bases[b].path, std::ios::binary);
        if (!files.back()) return fail(error, "No se pudo abrir un archivo base.");
    }
    output.reserve(static_cast<std::size_t>(header.output_size));
    std::size_t at = 9 + header.bases.size() * 41 + 40;
    for (;;) {
        if (at >= recipe.size()) return fail(error, "La receta de la partida está incompleta.");
        const auto op = recipe[at++];
        if (op == kEnd) break;
        std::uint64_t a = 0, b = 0, c = 0;
        if (op == kCopy) {
            if (!get_varint(recipe, at, a) || !get_varint(recipe, at, b) || !get_varint(recipe, at, c) ||
                a >= bases.size() || b > bases[a].size || c > bases[a].size - b || output.size() + c > header.output_size)
                return fail(error, "La receta de la partida está dañada.");
            const auto old = output.size();
            output.resize(old + static_cast<std::size_t>(c));
            auto& in = files[static_cast<std::size_t>(a)];
            in.clear();
            if (!in.seekg(static_cast<std::streamoff>(b)).read(reinterpret_cast<char*>(output.data() + old),
                                                                static_cast<std::streamsize>(c)))
                return fail(error, "No se pudo leer un archivo base.");
        } else if (op == kAdd) {
            if (!get_varint(recipe, at, a) || a > recipe.size() - at || output.size() + a > header.output_size)
                return fail(error, "La receta de la partida está dañada.");
            output.insert(output.end(), recipe.begin() + static_cast<std::ptrdiff_t>(at),
                          recipe.begin() + static_cast<std::ptrdiff_t>(at + a));
            at += static_cast<std::size_t>(a);
        } else {
            return fail(error, "La receta de la partida está dañada.");
        }
    }
    if (at != recipe.size() || output.size() != header.output_size ||
        sha256_hex(output.data(), output.size()) != header.output_sha256) {
        output.clear();
        return fail(error, "El parche rehecho no coincide con el de la partida original.");
    }
    return true;
}

bool match_recipe_bases(const RecipeHeader& header, const std::vector<RecipeBase>& candidates,
                        std::vector<RecipeBase>& matched, std::string& missing) {
    matched.clear();
    missing.clear();
    for (const auto& want : header.bases) {
        const auto found = std::find_if(candidates.begin(), candidates.end(), [&](const RecipeBase& c) {
            return c.kind == want.kind && c.sha256 == want.sha256 && c.size == want.size;
        });
        if (found != candidates.end()) {
            matched.push_back(*found);
            continue;
        }
        if (!missing.empty()) missing += " ";
        missing += want.kind == RecipeBaseKind::Rom
                       ? "Falta la ROM exacta con la que se creó la partida (misma edición, idioma y revisión)."
                       : "Falta la versión del paquete de expansión con la que se creó la partida (" +
                             want.sha256.substr(0, 12) + ").";
    }
    return missing.empty();
}

}  // namespace wl::pokemon::rand
