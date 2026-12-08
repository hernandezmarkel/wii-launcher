#include "wl/pokemon/rand/nds.h"

#include <algorithm>
#include <iterator>

namespace wl::pokemon::rand {

bool NdsRom::read_original(std::uint64_t at, std::size_t n, Bytes& out) const {
    if (at > size_ || n > size_ - at) return false;
    out.resize(n);
    file_.clear();
    file_.seekg(static_cast<std::streamoff>(at));
    file_.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(n));
    return static_cast<std::size_t>(file_.gcount()) == n;
}

bool NdsRom::read(std::uint64_t at, std::size_t n, Bytes& out) const {
    if (!read_original(at, n, out)) return false;
    // Parche superpuesto: mismos rangos que gen5 aplica a las lecturas del cartucho.
    for (auto it = overlay_.upper_bound(at + n); it != overlay_.begin();) {
        --it;
        const std::uint64_t start = it->first, end = start + it->second.size();
        if (end <= at) break;  // rangos ordenados y sin solapes: los anteriores acaban antes
        const std::uint64_t from = std::max(start, at), to = std::min(end, at + n);
        if (from < to)
            std::copy(it->second.begin() + static_cast<std::ptrdiff_t>(from - start), it->second.begin() + static_cast<std::ptrdiff_t>(to - start),
                      out.begin() + static_cast<std::ptrdiff_t>(from - at));
    }
    return true;
}

bool NdsRom::apply_patch(const Bytes& g5rp, std::string& error) {
    if (g5rp.size() < 12 || std::string(g5rp.begin(), g5rp.begin() + 4) != "G5RP" || u32(g5rp, 4) != 1) { error = "Parche G5RP no válido."; return false; }
    std::map<std::uint64_t, Bytes> ranges;
    std::size_t at = 12;
    for (std::uint32_t k = 0; k < u32(g5rp, 8); ++k) {
        if (at + 12 > g5rp.size()) { error = "Parche G5RP truncado."; return false; }
        const std::uint64_t offset = u32(g5rp, at) | static_cast<std::uint64_t>(u32(g5rp, at + 4)) << 32;
        const std::size_t length = u32(g5rp, at + 8);
        at += 12;
        if (at + length > g5rp.size()) { error = "Parche G5RP truncado."; return false; }
        ranges[offset] = Bytes(g5rp.begin() + static_cast<std::ptrdiff_t>(at), g5rp.begin() + static_cast<std::ptrdiff_t>(at + length));
        at += length;
    }
    overlay_ = std::move(ranges);
    // La FAT puede haber cambiado (archivos reubicados).
    Bytes table;
    if (!read(fat_offset_, fat_.size() * 8, table)) { error = "FAT ilegible tras el parche."; return false; }
    for (std::size_t i = 0; i < fat_.size(); ++i) fat_[i] = {u32(table, i * 8), u32(table, i * 8 + 4)};
    return true;
}

bool NdsRom::open(const std::filesystem::path& path, std::string& error) {
    file_.open(path, std::ios::binary);
    std::error_code ec;
    size_ = std::filesystem::file_size(path, ec);
    if (!file_ || ec || size_ < 0x4000) { error = "No se puede leer la ROM."; return false; }
    if (!read(0, 0x1000, header_)) { error = "Cabecera de ROM incompleta."; return false; }
    code_.assign(reinterpret_cast<const char*>(&header_[0x0C]), 4);
    const auto fnt = u32(header_, 0x40), fnt_size = u32(header_, 0x44);
    fat_offset_ = u32(header_, 0x48);
    const auto fat_size = u32(header_, 0x4C);
    Bytes table, names;
    if (fat_size % 8 || fat_size / 8 > 65536 || fnt_size < 8 ||
        !read(fat_offset_, fat_size, table) || !read(fnt, fnt_size, names)) {
        error = "Tablas de archivos dañadas.";
        return false;
    }
    for (std::size_t i = 0; i < fat_size; i += 8) fat_.push_back({u32(table, i), u32(table, i + 4)});
    // FNT: tabla principal de directorios (8 bytes cada uno) y subtablas de nombres.
    const std::size_t dirs = u16(names, 6);
    if (dirs == 0 || dirs * 8 > names.size()) { error = "Tabla de nombres dañada."; return false; }
    struct Pending { std::uint16_t dir; std::string prefix; };
    std::vector<Pending> stack{{0xF000, ""}};
    std::vector<bool> visited(dirs);
    while (!stack.empty()) {
        auto [dir, prefix] = stack.back();
        stack.pop_back();
        const std::size_t index = dir & 0x0FFF;
        if ((dir & 0xF000) != 0xF000 || index >= dirs || visited[index]) {
            error = "Directorio fuera de rango o repetido.";
            return false;
        }
        visited[index] = true;
        std::size_t at = u32(names, index * 8);
        std::size_t file = u16(names, index * 8 + 4);
        while (at < names.size()) {
            const std::uint8_t type = names[at++];
            if (type == 0) break;
            const std::size_t len = type & 0x7F;
            if (at + len > names.size()) { error = "Nombre fuera de rango."; return false; }
            std::string name(reinterpret_cast<const char*>(&names[at]), len);
            at += len;
            if (type & 0x80) {
                if (at + 2 > names.size()) { error = "Referencia de directorio truncada."; return false; }
                stack.push_back({u16(names, at), prefix + name + "/"});
                at += 2;
            } else {
                if (file >= fat_.size()) { error = "ID de archivo fuera de la FAT."; return false; }
                paths_[prefix + name] = static_cast<std::uint16_t>(file++);
            }
        }
    }
    return true;
}

std::optional<std::uint16_t> NdsRom::file_id(std::string_view path) const {
    const auto it = paths_.find(std::string(path));
    if (it == paths_.end()) return std::nullopt;
    return it->second;
}

bool NdsRom::read_file(std::uint16_t id, Bytes& out) const {
    if (id >= fat_.size() || fat_[id].second < fat_[id].first) return false;
    return read(fat_[id].first, fat_[id].second - fat_[id].first, out);
}

bool NdsRom::read_original_file(std::uint16_t id, Bytes& out) const {
    Bytes entry;
    if (id >= fat_.size() || !read_original(fat_offset_ + static_cast<std::uint64_t>(id) * 8, 8, entry)) return false;
    const auto start = u32(entry, 0), end = u32(entry, 4);
    return end >= start && read_original(start, end - start, out);
}

std::uint64_t NdsRom::twl_start() const {
    if (header_.size() < 0x94 || !(header_[0x12] & 0x02)) return 0;
    return static_cast<std::uint64_t>(u16(header_, 0x92)) * 0x80000;
}

std::vector<std::pair<std::uint64_t, std::uint64_t>> NdsRom::used_space() const {
    std::vector<std::pair<std::uint64_t, std::uint64_t>> used{{0, 0x8000}};
    for (const auto& [start, end] : fat_) if (end > start) used.push_back({start, end});
    for (std::size_t at : {0x20u, 0x30u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 0xC)});
    for (std::size_t at : {0x40u, 0x48u, 0x50u, 0x58u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 4)});
    if (u32(header_, 0x68)) used.push_back({u32(header_, 0x68), u32(header_, 0x68) + 0x2400});
    if (header_[0x12] & 0x02) {
        for (std::size_t at : {0x1C0u, 0x1D0u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 0xC)});
        for (std::size_t at : {0x1E0u, 0x1E8u, 0x1F0u, 0x1F8u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 4)});
    }
    std::sort(used.begin(), used.end());
    return used;
}

std::vector<std::pair<std::uint64_t, std::uint64_t>> NdsRom::free_space() const {
    // Todo lo que la cabecera o la FAT referencian está ocupado.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> used{{0, 0x8000}};
    for (const auto& [start, end] : fat_) if (end > start) used.push_back({start, end});
    for (std::size_t at : {0x20u, 0x30u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 0xC)});
    for (std::size_t at : {0x40u, 0x48u, 0x50u, 0x58u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 4)});
    if (u32(header_, 0x68)) used.push_back({u32(header_, 0x68), u32(header_, 0x68) + 0x2400});
    std::uint64_t limit = size_;
    const bool twl = header_[0x12] & 0x02;
    if (twl) {
        // Juego mejorado para DSi: no tocar la región TWL ni sus tablas.
        for (std::size_t at : {0x1C0u, 0x1D0u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 0xC)});
        for (std::size_t at : {0x1E0u, 0x1E8u, 0x1F0u, 0x1F8u}) used.push_back({u32(header_, at), u32(header_, at) + u32(header_, at + 4)});
        const std::uint64_t twl_start = static_cast<std::uint64_t>(u16(header_, 0x92)) * 0x80000;
        if (twl_start) limit = std::min(limit, twl_start);
    }
    std::sort(used.begin(), used.end());
    std::uint64_t cursor = 0;
    for (const auto& [start, end] : used) {
        if (start >= limit) break;
        cursor = std::max<std::uint64_t>(cursor, end);
    }
    // Solo el hueco tras el último dato NTR, y solo si está realmente vacío.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> out;
    cursor = (cursor + 0x1FF) & ~std::uint64_t{0x1FF};
    if (cursor >= limit) return out;
    Bytes probe;
    std::uint64_t end = cursor;
    const std::uint8_t fill = read(cursor, 1, probe) ? probe[0] : 0;
    if (fill != 0xFF && fill != 0x00) return out;
    while (end < limit) {
        const std::size_t n = static_cast<std::size_t>(std::min<std::uint64_t>(1 << 20, limit - end));
        if (!read(end, n, probe)) break;
        const auto bad = std::find_if(probe.begin(), probe.end(), [fill](std::uint8_t b) { return b != fill; });
        end += static_cast<std::uint64_t>(bad - probe.begin());
        if (bad != probe.end()) break;
    }
    if (end > cursor) out.push_back({cursor, end & ~std::uint64_t{0x1FF}});
    // Tras el final de la región TWL (o del NTR en juegos solo DS) queda el relleno hasta la capacidad.
    std::uint64_t tail = twl && u32(header_, 0x210) ? u32(header_, 0x210) : u32(header_, 0x80);
    for (const auto& [start, data] : overlay_) if (start >= tail) tail = std::max<std::uint64_t>(tail, start + data.size());  // tras el parche superpuesto
    if (tail > cursor && tail < size_) {
        std::uint64_t from = (tail + 0x1FF) & ~std::uint64_t{0x1FF}, to = from;
        if (read(from, 1, probe) && (probe[0] == 0xFF || probe[0] == 0x00)) {
            const std::uint8_t pad = probe[0];
            while (to < size_ && to - from < (std::uint64_t{64} << 20)) {  // basta con 64 MiB comprobados
                const std::size_t n = static_cast<std::size_t>(std::min<std::uint64_t>(1 << 20, size_ - to));
                if (!read(to, n, probe)) break;
                const auto bad = std::find_if(probe.begin(), probe.end(), [pad](std::uint8_t b) { return b != pad; });
                to += static_cast<std::uint64_t>(bad - probe.begin());
                if (bad != probe.end()) break;
            }
            if (to > from) out.push_back({from, to & ~std::uint64_t{0x1FF}});
        }
    }
    return out;
}

std::vector<std::pair<std::uint64_t, std::uint64_t>> NdsRom::tail_padding_gaps() const {
    const auto tail = twl_start() && u32(header_, 0x210) ? u32(header_, 0x210) : u32(header_, 0x80);
    if (tail < 0x8000 || tail >= size_) return {};
    auto used = used_space();
    // También se conservan los rangos superpuestos que no sean archivos de la FAT.
    for (const auto& [start, data] : overlay_) {
        if (!data.empty()) used.emplace_back(start, start + data.size());
    }
    std::sort(used.begin(), used.end());
    const auto aligned = [](std::uint64_t n) { return (n + 0x1ff) & ~std::uint64_t{0x1ff}; };
    std::vector<std::pair<std::uint64_t, std::uint64_t>> out;
    std::uint64_t cursor = aligned(tail);
    Bytes probe;
    for (const auto& [start, end] : used) {
        if (start >= size_) break;
        // El espacio posterior al último rango ya lo considera free_space().
        const auto limit = std::min(start & ~std::uint64_t{0x1ff}, cursor + (std::uint64_t{64} << 20));
        auto free_end = cursor;
        if (limit > cursor && read(cursor, 1, probe) && (probe[0] == 0xff || probe[0] == 0)) {
            const auto pad = probe[0];
            while (free_end < limit) {
                const auto n = static_cast<std::size_t>(std::min<std::uint64_t>(1 << 20, limit - free_end));
                if (!read(free_end, n, probe)) break;
                const auto mismatch = std::find_if(probe.begin(), probe.end(), [pad](std::uint8_t b) { return b != pad; });
                free_end += static_cast<std::uint64_t>(mismatch - probe.begin());
                if (mismatch != probe.end()) break;
            }
            free_end &= ~std::uint64_t{0x1ff};
            if (free_end > cursor) out.emplace_back(cursor, free_end);
        }
        cursor = std::max(cursor, aligned(end));
    }
    return out;
}

bool Narc::parse(const Bytes& d) {
    files.clear();
    names.clear();
    source_offsets.clear();
    if (d.size() < 16 || d[0] != 'N' || d[1] != 'A' || d[2] != 'R' || d[3] != 'C') return false;
    std::size_t at = u16(d, 12);
    if (at + 12 > d.size() || d[at] != 'B' || d[at + 1] != 'T' || d[at + 2] != 'A' || d[at + 3] != 'F') return false;
    const std::uint32_t fat_size = u32(d, at + 4), count = u16(d, at + 8);
    const std::size_t entries = at + 12;
    const std::size_t fnt = at + fat_size;
    if (fat_size < 12 + static_cast<std::size_t>(count) * 8 || fnt + 8 > d.size() || d[fnt] != 'B' || d[fnt + 1] != 'T' || d[fnt + 2] != 'N' || d[fnt + 3] != 'F') return false;
    const auto fnt_size = u32(d, fnt + 4);
    const std::size_t img = fnt + fnt_size;
    if (fnt_size < 8 || img + 8 > d.size() || d[img] != 'G' || d[img + 1] != 'M' || d[img + 2] != 'I' || d[img + 3] != 'F') return false;
    names.assign(d.begin() + static_cast<std::ptrdiff_t>(fnt), d.begin() + static_cast<std::ptrdiff_t>(img));
    const std::size_t base = img + 8;
    for (std::size_t i = 0; i < count; ++i) {
        const auto start = u32(d, entries + i * 8), end = u32(d, entries + i * 8 + 4);
        if (end < start || base + end > d.size()) return false;
        source_offsets.push_back(base + start);
        files.emplace_back(d.begin() + static_cast<std::ptrdiff_t>(base + start), d.begin() + static_cast<std::ptrdiff_t>(base + end));
    }
    return true;
}

Bytes Narc::build() const {
    Bytes gmif;
    Bytes fat(12 + files.size() * 8);
    fat[0] = 'B'; fat[1] = 'T'; fat[2] = 'A'; fat[3] = 'F';
    put32(fat, 4, static_cast<std::uint32_t>(fat.size()));
    put16(fat, 8, static_cast<std::uint32_t>(files.size()));
    for (std::size_t i = 0; i < files.size(); ++i) {
        put32(fat, 12 + i * 8, static_cast<std::uint32_t>(gmif.size()));
        gmif.insert(gmif.end(), files[i].begin(), files[i].end());
        put32(fat, 16 + i * 8, static_cast<std::uint32_t>(gmif.size()));
        while (gmif.size() % 4) gmif.push_back(0xFF);
    }
    Bytes out(16);
    out[0] = 'N'; out[1] = 'A'; out[2] = 'R'; out[3] = 'C';
    put16(out, 4, 0xFFFE);
    put16(out, 6, 0x0100);
    put16(out, 12, 16);
    put16(out, 14, 3);
    out.insert(out.end(), fat.begin(), fat.end());
    out.insert(out.end(), names.begin(), names.end());
    Bytes head(8);
    head[0] = 'G'; head[1] = 'M'; head[2] = 'I'; head[3] = 'F';
    put32(head, 4, static_cast<std::uint32_t>(gmif.size() + 8));
    out.insert(out.end(), head.begin(), head.end());
    out.insert(out.end(), gmif.begin(), gmif.end());
    put32(out, 8, static_cast<std::uint32_t>(out.size()));
    return out;
}

namespace {
void utf8(std::string& out, std::uint32_t c) {
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) { out += static_cast<char>(0xC0 | c >> 6); out += static_cast<char>(0x80 | (c & 0x3F)); }
    else { out += static_cast<char>(0xE0 | c >> 12); out += static_cast<char>(0x80 | ((c >> 6) & 0x3F)); out += static_cast<char>(0x80 | (c & 0x3F)); }
}
std::vector<std::uint16_t> utf16(std::string_view s) {
    std::vector<std::uint16_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<std::uint8_t>(s[i]);
        if (c < 0x80) { out.push_back(c); ++i; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { out.push_back(static_cast<std::uint16_t>((c & 0x1F) << 6 | (s[i + 1] & 0x3F))); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
            out.push_back(static_cast<std::uint16_t>((c & 0x0F) << 12 | (s[i + 1] & 0x3F) << 6 | (s[i + 2] & 0x3F)));
            i += 3;
        } else { out.push_back('?'); ++i; }
    }
    return out;
}
std::uint16_t rotl3(std::uint16_t k) { return static_cast<std::uint16_t>(k << 3 | k >> 13); }
std::uint16_t rotr3(std::uint16_t k) { return static_cast<std::uint16_t>(k >> 3 | k << 13); }
}  // namespace

std::vector<std::vector<std::uint16_t>> decode_gen5_raw(const Bytes& d) {
    std::vector<std::vector<std::uint16_t>> out;
    if (d.size() < 16 || u16(d, 0) < 1) return out;
    const std::size_t count = u16(d, 2), section = u32(d, 12);
    if (section + 4 + count * 8 > d.size()) return out;
    for (std::size_t j = 0; j < count; ++j) {
        const std::size_t entry = section + 4 + j * 8;
        const std::size_t at = section + u32(d, entry), chars = u16(d, entry + 4);
        std::vector<std::uint16_t> plain(chars);
        if (chars && at + chars * 2 <= d.size()) {
            std::uint16_t key = static_cast<std::uint16_t>(u16(d, at + (chars - 1) * 2) ^ 0xFFFF);
            for (std::size_t k = chars; k-- > 0;) {
                plain[k] = static_cast<std::uint16_t>(u16(d, at + k * 2) ^ key);
                key = rotr3(key);
            }
        } else plain.clear();
        out.push_back(std::move(plain));
    }
    return out;
}

std::vector<std::string> decode_gen5_text(const Bytes& d) {
    std::vector<std::string> out;
    for (const auto& plain : decode_gen5_raw(d)) {
        std::string text;
        if (!plain.empty() && plain[0] != 0xF100) {  // 0xF100: comprimido, no se usa en estas ediciones
            for (std::size_t k = 0; k < plain.size(); ++k) {
                const auto c = plain[k];
                if (c == 0xFFFF) break;
                if (c == 0xF000 && k + 2 < plain.size()) { k += 2 + plain[k + 2]; continue; }  // control: tipo, nº de args, args
                if (c == 0xFFFE) { text += '\n'; continue; }
                if (c > 20 && c < 0xF000) utf8(text, c);
            }
        }
        out.push_back(std::move(text));
    }
    return out;
}

Bytes encode_gen5_raw(const std::vector<std::vector<std::uint16_t>>& strings, const Bytes& original) {
    // Las entradas que ya existían conservan su clave y su campo desconocido aunque se añadan más.
    const bool has_original = original.size() >= 16 && u16(original, 0) >= 1;
    const std::size_t original_count = has_original ? u16(original, 2) : 0;
    const std::size_t original_section = has_original ? u32(original, 12) : 0;
    Bytes table(4 + strings.size() * 8), data;
    for (std::size_t j = 0; j < strings.size(); ++j) {
        auto chars = strings[j];
        if (chars.empty() || chars.back() != 0xFFFF) chars.push_back(0xFFFF);
        // El juego descifra hacia delante desde una clave inicial por entrada: se reutiliza la del original
        // (se obtiene descifrando hacia atrás desde el terminador) o la fórmula de Gen V.
        std::uint16_t key = static_cast<std::uint16_t>(0x7C89 + j * 0x2983);
        const bool keep = j < original_count;
        if (keep) {
            const std::size_t entry = original_section + 4 + j * 8;
            const std::size_t at = original_section + u32(original, entry), n = u16(original, entry + 4);
            if (n && at + n * 2 <= original.size()) {
                key = static_cast<std::uint16_t>(u16(original, at + (n - 1) * 2) ^ 0xFFFF);
                for (std::size_t k = n; k-- > 1;) key = rotr3(key);
            }
        }
        put32(table, 4 + j * 8, static_cast<std::uint32_t>(table.size() + data.size()));
        put16(table, 8 + j * 8, static_cast<std::uint32_t>(chars.size()));
        put16(table, 10 + j * 8, keep ? u16(original, original_section + 4 + j * 8 + 6) : 0);
        for (const auto c : chars) {
            const auto v = static_cast<std::uint16_t>(c ^ key);
            data.push_back(v & 0xFF);
            data.push_back(v >> 8);
            key = rotl3(key);
        }
    }
    while ((table.size() + data.size()) % 4) data.push_back(0);
    put32(table, 0, static_cast<std::uint32_t>(table.size() + data.size()));
    Bytes out(16);
    put16(out, 0, 1);
    put16(out, 2, static_cast<std::uint32_t>(strings.size()));
    put32(out, 4, static_cast<std::uint32_t>(table.size() + data.size()));
    put32(out, 8, has_original ? u32(original, 8) : 0);
    put32(out, 12, 16);
    out.insert(out.end(), table.begin(), table.end());
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

std::vector<std::uint16_t> to_gen5_chars(std::string_view text) {
    auto chars = utf16(text);
    for (auto& c : chars) if (c == '\n') c = 0xFFFE;
    chars.push_back(0xFFFF);
    return chars;
}

Bytes lz_decompress(const Bytes& in) {
    Bytes out;
    if (in.size() < 4 || (in[0] != 0x10 && in[0] != 0x11)) return out;
    const bool lz11 = in[0] == 0x11;
    const std::size_t size = in[1] | in[2] << 8 | in[3] << 16;
    std::size_t at = 4;
    while (out.size() < size && at < in.size()) {
        const std::uint8_t flags = in[at++];
        for (int bit = 7; bit >= 0 && out.size() < size && at < in.size(); --bit) {
            if (!(flags >> bit & 1)) { out.push_back(in[at++]); continue; }
            if (at + 1 >= in.size()) return {};
            std::size_t len, disp;
            if (!lz11) {
                len = (in[at] >> 4) + 3;
                disp = ((in[at] & 0xF) << 8 | in[at + 1]) + 1;
                at += 2;
            } else {
                const int ind = in[at] >> 4;
                if (ind == 0) {
                    if (at + 2 >= in.size()) return {};
                    len = ((in[at] & 0xF) << 4 | in[at + 1] >> 4) + 0x11;
                    disp = ((in[at + 1] & 0xF) << 8 | in[at + 2]) + 1;
                    at += 3;
                } else if (ind == 1) {
                    if (at + 3 >= in.size()) return {};
                    len = ((in[at] & 0xF) << 12 | in[at + 1] << 4 | in[at + 2] >> 4) + 0x111;
                    disp = ((in[at + 2] & 0xF) << 8 | in[at + 3]) + 1;
                    at += 4;
                } else {
                    len = ind + 1;
                    disp = ((in[at] & 0xF) << 8 | in[at + 1]) + 1;
                    at += 2;
                }
            }
            if (disp > out.size()) return {};
            for (std::size_t i = 0; i < len && out.size() < size; ++i) out.push_back(out[out.size() - disp]);
        }
    }
    return out.size() == size ? out : Bytes{};
}
Bytes lz_compress(const Bytes& in) {
    // LZ10 voraz: busca la coincidencia más larga (3-18 bytes) en los 4096 anteriores.
    Bytes out{0x10, static_cast<std::uint8_t>(in.size()), static_cast<std::uint8_t>(in.size() >> 8), static_cast<std::uint8_t>(in.size() >> 16)};
    std::size_t at = 0;
    while (at < in.size()) {
        const std::size_t flags_at = out.size();
        out.push_back(0);
        for (int bit = 7; bit >= 0 && at < in.size(); --bit) {
            std::size_t best = 0, best_disp = 0;
            const std::size_t from = at > 4096 ? at - 4096 : 0;
            for (std::size_t s = from; s < at; ++s) {
                std::size_t len = 0;
                while (len < 18 && at + len < in.size() && in[s + len] == in[at + len]) ++len;
                if (len > best) { best = len; best_disp = at - s; if (len == 18) break; }
            }
            if (best >= 3) {
                out[flags_at] |= static_cast<std::uint8_t>(1 << bit);
                const std::size_t disp = best_disp - 1;
                out.push_back(static_cast<std::uint8_t>((best - 3) << 4 | disp >> 8));
                out.push_back(static_cast<std::uint8_t>(disp));
                at += best;
            } else {
                out.push_back(in[at++]);
            }
        }
    }
    while (out.size() % 4) out.push_back(0);
    return out;
}

RomPatch::RomPatch(const NdsRom& rom) : rom_(rom), ranges_(rom.overlay()), free_(rom.free_space()) {
    // Un archivo que un parche anterior reubicó y otro volvió a mover deja su rango sin referencia: ni la FAT ni
    // la cabecera lo nombran. Se quita del parche y su sitio vuelve a estar libre (las ampliaciones encadenadas,
    // de un objeto en cada paso, agotaban la imagen de Negro 2).
    const auto used = rom.used_space();
    std::vector<std::pair<std::uint64_t, std::uint64_t>> dead;
    for (auto it = ranges_.begin(); it != ranges_.end();) {
        const std::uint64_t start = it->first, end = start + it->second.size();
        const bool referenced = start < 0x8000 || (start & kArm9Range) || it->second.empty() ||
            std::any_of(used.begin(), used.end(), [&](const auto& u) { return u.first < end && u.second > start; });
        if (referenced || start % 0x200) { ++it; continue; }
        dead.push_back({start, (end + 0x1FF) & ~std::uint64_t{0x1FF}});
        it = ranges_.erase(it);
    }
    // Los huecos contiguos se unen; ninguno llega a un dato que siga en uso ni a otro rango del parche.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> merged;
    for (const auto& gap : dead) {
        if (!merged.empty() && merged.back().second >= gap.first) merged.back().second = std::max(merged.back().second, gap.second);
        else merged.push_back(gap);
    }
    // Van delante del espacio que queda al final, que se guarda para los archivos que no quepan en ellos.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> holes;
    for (auto& [start, end] : merged) {
        for (const auto& u : used) if (u.first >= start && u.first < end) end = u.first & ~std::uint64_t{0x1FF};
        if (auto next = ranges_.lower_bound(start); next != ranges_.end() && next->first < end) end = next->first & ~std::uint64_t{0x1FF};
        if (end > start) holes.push_back({start, end});
    }
    free_.insert(free_.begin(), holes.begin(), holes.end());
    reclaimed_ = merged.size();
}

bool RomPatch::replace_file(std::uint16_t id, const Bytes& data, std::string& error) {
    if (id >= rom_.file_count()) { error = "Archivo fuera de rango."; return false; }
    auto [start, end] = rom_.file_range(id);
    std::uint64_t at = start;
    if (data.size() > end - start) {
        // No cabe en su sitio: al primer hueco libre suficiente, alineado a 0x200.
        const auto fits = [&](const auto& gap) { return gap.second - gap.first >= data.size(); };
        auto it = std::find_if(free_.begin(), free_.end(), fits);
        if (it == free_.end() && !checked_tail_padding_) {
            checked_tail_padding_ = true;
            const auto padding = rom_.tail_padding_gaps();
            free_.insert(free_.end(), padding.begin(), padding.end());
            it = std::find_if(free_.begin(), free_.end(), fits);
        }
        if (it == free_.end()) {
            error = "No hay espacio libre para el archivo " + std::to_string(id) + " (" +
                    std::to_string(data.size()) + " bytes).";
            return false;
        }
        at = it->first;
        it->first = (at + data.size() + 0x1FF) & ~std::uint64_t{0x1FF};
        if (it->first >= it->second) free_.erase(it);
        // Tras la región TWL el SDK no lee si el juego corre como DS: la frontera se mueve detrás del
        // archivo (verificado en Blanco 2: sin moverla el juego no llega a leerlo y no arranca).
        const std::uint64_t twl = rom_.twl_start();
        if (twl && at + data.size() > twl)
            boundary_ = std::max(boundary_, (at + data.size() + 0x7FFFF) & ~std::uint64_t{0x7FFFF});

        // Si el parche traía el archivo entero como rango propio, su copia
        // anterior queda sobrante al moverlo. Las referencias compartidas se conservan.
        const auto old = ranges_.find(start);
        if (old != ranges_.end() && old->second.size() == end - start) {
            const auto used = rom_.used_space();
            const auto references = std::count_if(used.begin(), used.end(), [&](const auto& range) {
                return range.first < end && range.second > start;
            });
            if (references == 1) ranges_.erase(old);
        }
    }
    ranges_[at] = data;
    Bytes entry(8);
    put32(entry, 0, static_cast<std::uint32_t>(at));
    put32(entry, 4, static_cast<std::uint32_t>(at + data.size()));
    ranges_[rom_.fat_offset() + std::uint64_t{id} * 8] = entry;
    return true;
}

bool RomPatch::replace_file_slice(std::uint16_t id, std::size_t offset, const Bytes& data, std::string& error) {
    if (id >= rom_.file_count()) { error = "Archivo fuera de rango."; return false; }
    const auto [start, end] = rom_.file_range(id);
    if (end < start || offset > end - start || data.size() > end - start - offset || data.empty()) {
        error = "La sección parcheada queda fuera del archivo.";
        return false;
    }
    return replace_bytes(start + offset, data, error);
}

void RomPatch::patch_arm9(std::uint32_t address, const Bytes& data) { ranges_[kArm9Range | address] = data; }

bool RomPatch::replace_bytes(std::uint64_t at, const Bytes& data, std::string& error) {
    if (data.empty() || at + data.size() > rom_.size()) { error = "Rango fuera de la ROM."; return false; }
    // Dentro de un rango ya existente (p. ej. un archivo que la expansión reubicó): se escribe en él.
    if (auto host = ranges_.upper_bound(at); host != ranges_.begin()) {
        --host;
        if (host->first <= at && at + data.size() <= host->first + host->second.size()) {
            std::copy(data.begin(), data.end(), host->second.begin() + static_cast<std::ptrdiff_t>(at - host->first));
            return true;
        }
    }
    const auto next = ranges_.lower_bound(at);
    if ((next != ranges_.end() && at + data.size() > next->first) ||
        (next != ranges_.begin() && std::prev(next)->first + std::prev(next)->second.size() > at)) {
        error = "La sección parcheada se superpone con otro rango.";
        return false;
    }
    ranges_.emplace(at, data);
    return true;
}

Bytes RomPatch::serialize() const {
    Bytes out{'G', '5', 'R', 'P', 1, 0, 0, 0, 0, 0, 0, 0};
    auto ranges = ranges_;
    if (boundary_) {
        // Cabecera 0x90 (fin de la región NTR) y 0x92 (inicio de la TWL), en unidades de 512 KiB. Un hueco
        // recuperado puede quedar antes de la frontera que ya movió un parche anterior: nunca se retrocede.
        std::uint32_t units = static_cast<std::uint32_t>(boundary_ / 0x80000);
        if (const auto old = ranges.find(0x90); old != ranges.end() && old->second.size() == 4)
            units = std::max<std::uint32_t>(units, u16(old->second, 2));
        Bytes edge(4);
        put16(edge, 0, units);
        put16(edge, 2, units);
        ranges[0x90] = edge;
    }
    put32(out, 8, static_cast<std::uint32_t>(ranges.size()));
    for (const auto& [at, data] : ranges) {
        Bytes head(12);
        put32(head, 0, static_cast<std::uint32_t>(at));
        put32(head, 4, static_cast<std::uint32_t>(at >> 32));
        put32(head, 8, static_cast<std::uint32_t>(data.size()));
        out.insert(out.end(), head.begin(), head.end());
        out.insert(out.end(), data.begin(), data.end());
    }
    return out;
}

}  // namespace wl::pokemon::rand
