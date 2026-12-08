#pragma once
// Lectura de ROMs de Nintendo DS (cabecera, FNT, FAT), archivos NARC, textos de Gen V y el parche G5RP
// que el runtime gen5 superpone a las lecturas del cartucho (GEN5_ROM_PATCH). Núcleo compartido: no sabe
// nada de ningún juego concreto. Los datos leídos de la ROM nunca se escriben en Git ni salen del equipo.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon::rand {

using Bytes = std::vector<std::uint8_t>;

inline std::uint16_t u16(const Bytes& b, std::size_t at) { return static_cast<std::uint16_t>(b.at(at) | b.at(at + 1) << 8); }
inline std::uint32_t u32(const Bytes& b, std::size_t at) { return u16(b, at) | static_cast<std::uint32_t>(u16(b, at + 2)) << 16; }
inline void put16(Bytes& b, std::size_t at, std::uint32_t v) { b.at(at) = v & 0xFF; b.at(at + 1) = (v >> 8) & 0xFF; }
inline void put32(Bytes& b, std::size_t at, std::uint32_t v) { put16(b, at, v & 0xFFFF); put16(b, at + 2, v >> 16); }

class NdsRom {
public:
    bool open(const std::filesystem::path& path, std::string& error);
    std::string game_code() const { return code_; }
    std::uint64_t size() const { return size_; }
    std::optional<std::uint16_t> file_id(std::string_view path) const;  // "a/0/1/6"
    const std::map<std::string, std::uint16_t>& paths() const { return paths_; }
    bool read_file(std::uint16_t id, Bytes& out) const;
    bool read_original_file(std::uint16_t id, Bytes& out) const;
    std::uint32_t fat_offset() const { return fat_offset_; }
    std::pair<std::uint32_t, std::uint32_t> file_range(std::uint16_t id) const { return fat_.at(id); }
    std::size_t file_count() const { return fat_.size(); }
    // Huecos libres (rellenos de 0xFF o 0x00) entre el final de los datos NTR y la región DSi.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> free_space() const;
    // Lo que la cabecera o la FAT (con el parche superpuesto) referencian, ordenado.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> used_space() const;
    // Relleno comprobado entre archivos reubicados, después del final lógico de la ROM original.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> tail_padding_gaps() const;
    bool read(std::uint64_t at, std::size_t n, Bytes& out) const;
    // Superpone un parche G5RP ya generado (p. ej. la expansión): las lecturas y la FAT lo ven, el espacio
    // libre empieza tras sus datos y un RomPatch creado después lo incluye al serializar.
    bool apply_patch(const Bytes& g5rp, std::string& error);
    const std::map<std::uint64_t, Bytes>& overlay() const { return overlay_; }
    // Inicio de la región TWL (juegos mejorados para DSi) o 0: el SDK no lee del cartucho a partir de ahí
    // cuando el juego corre como DS, salvo que el parche mueva esa frontera en la cabecera.
    std::uint64_t twl_start() const;

private:
    bool read_original(std::uint64_t at, std::size_t n, Bytes& out) const;
    mutable std::ifstream file_;
    std::string code_;
    std::uint64_t size_ = 0;
    Bytes header_;
    std::uint32_t fat_offset_ = 0;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> fat_;
    std::map<std::string, std::uint16_t> paths_;
    std::map<std::uint64_t, Bytes> overlay_;
};

struct Narc {
    std::vector<Bytes> files;
    Bytes names;  // sección BTNF tal cual
    std::vector<std::size_t> source_offsets;  // posición de cada miembro en el NARC leído
    bool parse(const Bytes& data);
    Bytes build() const;
};

// Textos de Gen V (formato cifrado de una sección). Las cadenas se devuelven en UTF-8; los códigos de
// control se omiten al leer. Para escribir se trabaja con los caracteres crudos (incluidos los códigos de
// control), para no perder variables ni formato.
std::vector<std::string> decode_gen5_text(const Bytes& data);
std::vector<std::vector<std::uint16_t>> decode_gen5_raw(const Bytes& data);
Bytes encode_gen5_raw(const std::vector<std::vector<std::uint16_t>>& strings, const Bytes& original = {});
std::vector<std::uint16_t> to_gen5_chars(std::string_view text);  // UTF-8 → caracteres con terminador

// Compresión LZ de Nintendo (0x10 y 0x11): devuelve vacío si los datos no son válidos.
Bytes lz_decompress(const Bytes& in);
Bytes lz_compress(const Bytes& in);  // LZ10
// Parche de lecturas del cartucho: reemplazos de archivos en su sitio o en el espacio libre de la ROM.
class RomPatch {
public:
    explicit RomPatch(const NdsRom& rom);
    bool replace_file(std::uint16_t id, const Bytes& data, std::string& error);
    bool replace_file_slice(std::uint16_t id, std::size_t offset, const Bytes& data, std::string& error);
    // Bytes sueltos de la ROM fuera de NitroFS (p. ej. una entrada de la tabla de overlays).
    bool replace_bytes(std::uint64_t at, const Bytes& data, std::string& error);
    // Bytes del binario ARM9 en su dirección de RAM (gen5 con «romPatch» 3): tablas que el juego no lee del
    // cartucho, como la lista de MT.
    void patch_arm9(std::uint32_t address, const Bytes& data);
    static constexpr std::uint64_t kArm9Range = std::uint64_t{1} << 63;
    Bytes serialize() const;
    std::size_t ranges() const { return ranges_.size(); }
    // El parche usa el espacio tras la región TWL: necesita gen5 con «romPatch» 2 (frontera en la cabecera).
    bool moves_twl_boundary() const { return boundary_ != 0; }
    // Huecos recuperados de rangos de un parche anterior que ya nada referencia.
    std::size_t reclaimed() const { return reclaimed_; }

private:
    std::size_t reclaimed_ = 0;
    const NdsRom& rom_;
    std::map<std::uint64_t, Bytes> ranges_;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> free_;
    bool checked_tail_padding_ = false;
    std::uint64_t boundary_ = 0;  // nueva frontera NTR/TWL (múltiplo de 512 KiB) o 0
};

}  // namespace wl::pokemon::rand
