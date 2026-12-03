#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/mods/json.h"
#include <zlib.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <set>
#include <sstream>

namespace wl::pokemon::rand {
namespace {
constexpr std::size_t kPersonalRecordSize = 76;
}  // namespace
using wl::mods::Json;

std::string nitro_format(const Bytes& data) {
    if (data.empty()) return "vacío";
    if (data.size() < 4) return "binario";
    const std::string_view magic(reinterpret_cast<const char*>(data.data()), 4);
    static constexpr std::string_view formats[] = {
        "NARC", "SDAT", "SSEQ", "SWAR", "SBNK", "SSAR", "STRM",
        "RGCN", "RLCN", "RECN", "RNAN", "RCMN", "RAMN", "RCSN", "BMD0", "BTX0", "BCA0", " SPA"};
    return std::find(std::begin(formats), std::end(formats), magic) == std::end(formats)
        ? "binario" : std::string(magic);
}

void nitro_metadata(Json& row, const Bytes& bytes) {
    const auto format = nitro_format(bytes);
    row.set("bytes", bytes.size());
    row.set("formato", format);
    row.set("sha256", sha256_hex(bytes.data(), bytes.size()));
    if (bytes.size() < 4 || (bytes[0] != 0x10 && bytes[0] != 0x11)) return;
    const auto unpacked_size = u16(bytes, 1) + (static_cast<unsigned>(bytes[3]) << 16);
    if (unpacked_size == 0 || unpacked_size > 16 * 1024 * 1024) return;
    const auto unpacked = lz_decompress(bytes);
    if (unpacked.size() != unpacked_size) return;
    const auto unpacked_format = nitro_format(unpacked);
    if (unpacked_format != "binario") {
        row.set("compresion", bytes[0] == 0x10 ? "LZ10" : "LZ11");
        row.set("formato", unpacked_format);
        row.set("bytes_decodificados", unpacked.size());
    }
}

bool native_sprite_bundle(const Narc& bundle) {
    static constexpr std::string_view required[] = {
        "RGCN", "", "RGCN", "", "RECN", "RNAN", "RCMN", "RAMN", "",
        "RGCN", "", "RGCN", "", "RECN", "RNAN", "RCMN", "RAMN", "", "RLCN", "RLCN"};
    if (bundle.files.size() != std::size(required)) return false;
    for (std::size_t i = 0; i < bundle.files.size(); ++i) {
        const auto& file = bundle.files[i];
        if (i == 8 || i == 17) {
            // Geometría MCSS estándar. Las variantes con otra tabla requieren
            // un adaptador y se quedan fuera de este primer importador.
            if (file.size() < 64 || (file.size() - 16) % 48 ||
                u32(file, 0) != (file.size() - 16) / 48) return false;
            continue;
        }
        if (required[i].empty() && file.empty()) continue;  // variante de sexo opcional
        auto entry = Json::object();
        nitro_metadata(entry, file);
        const auto format = required[i].empty() ? "RGCN" : required[i];
        if (entry["formato"].str() != format) return false;
    }
    return true;
}


static Bytes inflate_sprite_frame(Bytes& source, const Bytes& dictionary) {
    Bytes frame(dictionary.size());
    z_stream decoder{};
    if (inflateInit2(&decoder, -MAX_WBITS) != Z_OK) return {};
    decoder.next_in = source.data();
    decoder.avail_in = static_cast<uInt>(source.size());
    decoder.next_out = frame.data();
    decoder.avail_out = static_cast<uInt>(frame.size());
    const int ready = inflateSetDictionary(&decoder, dictionary.data(), static_cast<uInt>(dictionary.size()));
    const bool decoded = ready == Z_OK && inflate(&decoder, Z_FINISH) == Z_STREAM_END &&
                         decoder.total_out == frame.size() && decoder.avail_in == 0;
    inflateEnd(&decoder);
    return decoded ? std::move(frame) : Bytes{};
}


std::optional<SpriteTimeline> decode_boundless_timeline(const Bytes& bytes) {
    // Extensión de geometría del sprite. El prefijo sigue siendo un registro
    // MCSS normal de 64 bytes. Lo restante lo consume el cargador de Boundless.
    if (bytes.size() < 104 || u32(bytes, 64) != 0x54533242) return {};  // B2ST
    const int version = u16(bytes, 68);
    const auto frames = static_cast<std::size_t>(u16(bytes, 70));
    const auto steps = static_cast<std::size_t>(u32(bytes, 88));
    const auto timeline = static_cast<std::size_t>(u32(bytes, 96));
    const auto payload = static_cast<std::size_t>(u32(bytes, 100));
    const auto stream_end = static_cast<std::size_t>(u32(bytes, 84));
    const auto frame_bytes = u32(bytes, 72);
    const auto width = u16(bytes, 4);
    const auto height = u16(bytes, 6);
    if (frames == 0 || frames > 256 || steps == 0 || steps > 256 ||
        timeline != 40 + 4 * frames) return {};
    const auto timeline_end = timeline + 4 * steps;
    const auto initial_dictionary = version == 6 ? frame_bytes : 0;
    if ((version != 5 && version != 6) || width < 8 || width > 256 || width % 8 != 0 ||
        height < 8 || height > 128 || frame_bytes != width * height / 2u ||
        payload != timeline_end + initial_dictionary || payload > stream_end ||
        stream_end > bytes.size() - 64 || u32(bytes, 76) != bytes.size() - 64) return {};
    SpriteTimeline result{width, height, static_cast<std::uint16_t>(frames), {}, {}};
    result.planes.reserve(frames * frame_bytes);
    // Cada fotograma de v6 puede seleccionarse directamente. El diccionario
    // de DEFLATE es el plano inicial del bloque para todos los fotogramas.
    const Bytes dictionary(bytes.begin() + 64 + timeline_end, bytes.begin() + 64 + payload);
    std::size_t previous = payload;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const auto end = u32(bytes, 104 + 4 * frame);
        if (end <= previous || end > stream_end) return {};
        Bytes compressed(bytes.begin() + 64 + previous, bytes.begin() + 64 + end);
        auto decoded = version == 5 ? lz_decompress(compressed) : inflate_sprite_frame(compressed, dictionary);
        if (decoded.size() != frame_bytes) return {};
        result.planes.insert(result.planes.end(), decoded.begin(), decoded.end());
        previous = end;
    }
    for (std::size_t step = 0; step < steps; ++step) {
        const auto at = 64 + timeline + 4 * step;
        const auto frame = u16(bytes, at);
        const auto duration = u16(bytes, at + 2);
        if (frame >= frames || duration == 0) return {};
        result.steps.emplace_back(frame, duration);
    }
    return result;
}


static Bytes sprite_clip_payload(const SpriteTimeline& clip) {
    Bytes data(12 + 4 * clip.steps.size(), 0);
    std::copy_n("G5AF", 4, data.begin());
    put16(data, 4, clip.width);
    put16(data, 6, clip.height);
    put16(data, 8, clip.count);
    put16(data, 10, static_cast<std::uint16_t>(clip.steps.size()));
    std::size_t at = 12;
    for (const auto& [frame, ticks] : clip.steps) {
        put16(data, at, frame);
        put16(data, at + 2, ticks);
        at += 4;
    }
    auto compressed_size = compressBound(static_cast<uLong>(clip.planes.size()));
    data.resize(at + compressed_size);
    if (compress2(data.data() + at, &compressed_size, clip.planes.data(),
                  static_cast<uLong>(clip.planes.size()), Z_DEFAULT_COMPRESSION) != Z_OK) return {};
    data.resize(at + compressed_size);
    return data;
}

static std::optional<std::size_t> target_sprite_form(const Narc& personal, int national, const Json& binding) {
    const auto species = static_cast<std::size_t>(national <= 649 ? national : expansion_index(national));
    const auto form = binding["forma_destino"].num();
    if (species >= personal.files.size() || binding["especie_destino"].num() != static_cast<std::int64_t>(species))
        return {};
    const auto& base = personal.files[species];
    if (base.size() != kPersonalRecordSize || form < 1 || form >= base[kPersonalFormCount] || (base[33] & 0x80) ||
        binding["sha256_base_destino"].str() != sha256_hex(base.data(), base.size())) return {};
    const auto row_start = u16(base, kPersonalFormFile);
    const auto row = row_start + static_cast<std::size_t>(form - 1);
    if (!row_start || row >= personal.files.size()) return {};
    const auto& record = personal.files[row];
    if (record.size() != kPersonalRecordSize ||
        binding["sha256_forma_destino"].str() != sha256_hex(record.data(), record.size())) return {};
    const auto offset = u16(base, kPersonalFormFile + 2);
    return 13700 + (offset + static_cast<std::size_t>(form - 1)) * 20;
}

struct BoundlessSoundIndex {
    std::size_t wave_table, fat, fat_count;
};

static std::optional<BoundlessSoundIndex> boundless_sound_index(const Bytes& sound) {
    if (sound.size() < 0x28 || u32(sound, 0) != 0x54414453) return {};
    const std::size_t info = u32(sound, 0x18), info_size = u32(sound, 0x1c);
    const std::size_t fat = u32(sound, 0x20), fat_size = u32(sound, 0x24);
    if (info_size < 40 || info + info_size > sound.size() || fat_size < 12 || fat + fat_size > sound.size() ||
        u32(sound, info) != 0x4f464e49 || u32(sound, fat) != 0x20544146) return {};
    const std::size_t wave_table = info + u32(sound, info + 0x14);
    const std::size_t following_table = info + u32(sound, info + 0x18);
    const std::size_t fat_count = u32(sound, fat + 8);
    // v1.0.4 usa entradas directas de 24 bits y omite las ondas 691–999.
    if (wave_table + 8 > following_table || following_table > info + info_size ||
        u32(sound, wave_table) != 2774 || u16(sound, wave_table + 4) != 691 ||
        u16(sound, wave_table + 6) != 309 ||
        wave_table + 8 + (2774 - 309) * 4 != following_table ||
        fat_count > (fat_size - 12) / 16) return {};
    return BoundlessSoundIndex{wave_table, fat, fat_count};
}

static bool pack_boundless_cry(const Bytes& sound, const BoundlessSoundIndex& index, std::size_t wave,
                               int species, std::size_t form, Bytes& bank) {
    if (wave < 1000 || wave >= 2774 || form >= 32) return false;
    const auto file = u32(sound, index.wave_table + 8 + (wave - 309) * 4) & 0xFFFFFFu;
    if (file >= index.fat_count) return false;
    const auto entry = index.fat + 12 + static_cast<std::size_t>(file) * 16;
    const std::size_t start = u32(sound, entry), file_size = u32(sound, entry + 4);
    if (file_size < 0x48 || start + file_size > sound.size() || u32(sound, start) != 0x52415753 ||
        u32(sound, start + 8) != file_size || u32(sound, start + 16) != 0x41544144 ||
        u32(sound, start + 56) != 1) return false;
    const std::size_t wave_header = u32(sound, start + 60);
    if (wave_header < 64 || wave_header + 12 > file_size) return false;
    const auto position = start + wave_header;
    const auto samples = file_size - wave_header - 12;
    const auto rate = u16(sound, position + 2), timer = u16(sound, position + 4);
    if (sound[position] || sound[position + 1] || !rate || !timer || !samples ||
        samples > 0x5c30 || samples % 4 || u16(sound, position + 6) ||
        u32(sound, position + 8) != samples / 4) return false;
    const auto at = bank.size();
    bank.resize(at + 12);
    put16(bank, at, static_cast<std::uint32_t>(species));
    put16(bank, at + 2, static_cast<std::uint32_t>(form));
    put16(bank, at + 4, rate);
    put16(bank, at + 6, timer);
    put32(bank, at + 8, static_cast<std::uint32_t>(samples));
    bank.insert(bank.end(), sound.begin() + position + 12, sound.begin() + start + file_size);
    return true;
}

// Identidad de las formas que expand añadió a la base (líneas «forma» de <base>.txt): identificador de
// PokeAPI → (nacional, número de forma).

FormIndex read_form_index(std::istream& report) {
    FormIndex forms;
    for (std::string line; std::getline(report, line);) {
        if (line.rfind("forma\t", 0) != 0) continue;
        std::istringstream fields(line.substr(6));
        std::int64_t national = 0, form = 0, row = 0;
        std::string identifier;
        if (fields >> national >> form >> row >> identifier) forms[identifier] = {national, form};
    }
    return forms;
}

// Ranura gráfica de una forma de destino conocida por su número (sin huellas de destino: la identidad
// viene del propio informe de la base).
static std::optional<std::size_t> target_form_slot(const Narc& personal, std::int64_t national, std::int64_t form) {
    const auto species = static_cast<std::size_t>(national <= 649 ? national : expansion_index(static_cast<int>(national)));
    if (species >= personal.files.size() || form < 1) return {};
    const auto& base = personal.files[species];
    if (base.size() != kPersonalRecordSize || form >= base[kPersonalFormCount] || (base[33] & 0x80) ||
        !u16(base, kPersonalFormFile)) return {};
    return 13700 + (u16(base, kPersonalFormFile + 2) + static_cast<std::size_t>(form - 1)) * 20;
}

namespace {
// Paletas de los iconos de Boundless v1.0.4. Su ARM9 desvía PokeIcon_GetPalette a código propio de un
// bloque de autocarga (0x021FD080, en el ARM9 descomprimido desde + 0x9ABC0) con dos tablas:
// - especies 710–1085 (u16: nacional en los 14 bits bajos, paleta en los 2 altos);
// - formas, 307 filas de 14 bytes: especie interna, forma, sprite, icono (+6) y paleta (+8).
// Los iconos de especie están en 2 · (id − 710 + 0x2F3) de a/0/0/7.
constexpr std::size_t kBoundlessRegion = 0x9ABC0;
constexpr std::size_t kBoundlessSpeciesIcons = kBoundlessRegion + (0x022062E2 - 0x021FD080);
constexpr std::size_t kBoundlessFormIcons = kBoundlessRegion + (0x02204E58 - 0x021FD080);
constexpr std::size_t kBoundlessFormIconRows = 307;

struct BoundlessIcon {
    std::size_t file;
    int palette;
};

bool boundless_icon_tables(const NdsRom& source, Bytes& arm9) {
    Bytes header, code;
    if (!source.read(0, 0x30, header) || !source.read(u32(header, 0x20), u32(header, 0x2C), code)) return false;
    arm9 = blz_decompress(code);
    if (arm9.size() < kBoundlessFormIcons + 14 * kBoundlessFormIconRows || arm9.size() < kBoundlessSpeciesIcons + 2 * 376)
        return false;
    // Huellas: Chespin (809) es el nacional 650 y la primera forma es Mega-Venusaur (3, 1, icono 2262).
    return (u16(arm9, kBoundlessSpeciesIcons + 2 * (809 - 710)) & 0x3FFF) == 650 && u16(arm9, kBoundlessFormIcons) == 3 &&
           u16(arm9, kBoundlessFormIcons + 2) == 1 && u16(arm9, kBoundlessFormIcons + 6) == 2262;
}

std::optional<BoundlessIcon> boundless_icon(const Bytes& arm9, std::int64_t id, std::int64_t form) {
    if (form == 0) {
        if (id < 710 || id > 1085) return {};
        const auto value = u16(arm9, kBoundlessSpeciesIcons + 2 * static_cast<std::size_t>(id - 710));
        return BoundlessIcon{static_cast<std::size_t>(2 * (id - 710 + 0x2F3)), value >> 14};
    }
    for (std::size_t row = 0; row < kBoundlessFormIconRows; ++row) {
        const auto at = kBoundlessFormIcons + 14 * row;
        if (u16(arm9, at) == id && u16(arm9, at + 2) == form)
            return BoundlessIcon{u16(arm9, at + 6), u16(arm9, at + 8) & 3};
    }
    return {};
}
bool import_item_icons(const NdsRom& target, const NdsRom& source, std::istream& identities,
                       RomPatch& patch, std::string& error) {
    constexpr char graphics[] = "a/0/2/5";
    const auto target_file = target.file_id(graphics);
    const auto source_file = source.file_id(graphics);
    const auto text_file = target.file_id("a/0/0/2");
    Narc bank, donor, text;
    Bytes data;
    if (!target_file || !source_file || !text_file ||
        !target.read_file(*target_file, data) || !bank.parse(data) ||
        !source.read_file(*source_file, data) || !donor.parse(data) ||
        !target.read_file(*text_file, data) || !text.parse(data) || text.files.size() <= 64 ||
        bank.files.empty() ||
        (bank.files.back().size() >= 4 && std::memcmp(bank.files.back().data(), "G5IO", 4) == 0)) {
        error = "Se necesita el banco gráfico y de nombres de una expansión sin iconos de Boundless.";
        return false;
    }
    const auto names = decode_gen5_raw(text.files.at(64));
    if (names.size() < 639) {
        error = "El banco de nombres de los objetos está incompleto.";
        return false;
    }
    Bytes map{'G', '5', 'I', 'O', 1, 0, 0, 0};
    std::set<std::size_t> mapped;
    std::set<std::string> canonical;
    std::map<std::size_t, std::size_t> copied;
    for (std::string line; std::getline(identities, line);) {
        Json row;
        if (!wl::mods::parse_json(line, row, error)) return false;
        const auto key = row["canonico"].str();
        const auto spanish = row["nombre_es"].str();
        const auto member = row["miembro"].num(-1);
        if (key.empty() || spanish.empty() || !canonical.insert(key).second ||
            member < 1025 || member >= static_cast<std::int64_t>(donor.files.size()) - 1) {
            error = "Referencia inválida al icono de Boundless de " + key + ".";
            return false;
        }
        const auto& chars = donor.files[static_cast<std::size_t>(member)];
        const auto& palette = donor.files[static_cast<std::size_t>(member) + 1];
        if (chars.size() != 0x230 || palette.size() != 0x228 ||
            std::memcmp(chars.data(), "RGCN", 4) || std::memcmp(palette.data(), "RLCN", 4) ||
            u32(chars, 0x1c) != 3 || u32(palette, 0x18) != 3 ||
            sha256_hex(chars.data(), chars.size()) != row["sha256_grafico"].str() ||
            sha256_hex(palette.data(), palette.size()) != row["sha256_paleta"].str()) {
            error = "El gráfico de " + key + " no coincide con Boundless v1.0.4.";
            return false;
        }
        const auto label = to_gen5_chars(spanish);
        const auto end = names.begin() + std::min<std::size_t>(names.size(), 21 * 32);
        const auto found = std::find(names.begin() + 1, end, label);
        if (found == end) continue;  // La base puede ser anterior a este objeto.
        const auto id = static_cast<std::size_t>(found - names.begin());
        if (std::find(found + 1, end, label) != end || !mapped.insert(id).second ||
            bank.files.size() > 65532) {
            error = "El objeto " + key + " tiene un destino ambiguo o no cabe en el banco.";
            return false;
        }
        const auto [file, inserted] = copied.emplace(static_cast<std::size_t>(member), bank.files.size());
        if (inserted) {
            bank.files.push_back(chars);
            bank.files.push_back(palette);
        }
        const auto offset = map.size();
        map.resize(offset + 6);
        put16(map, offset, static_cast<std::uint32_t>(id));
        put16(map, offset + 2, static_cast<std::uint32_t>(file->second));
        put16(map, offset + 4, static_cast<std::uint32_t>(file->second + 1));
    }
    if (canonical.empty() || mapped.empty()) {
        error = "No se localizaron iconos de objetos para la expansión instalada.";
        return false;
    }
    put16(map, 6, static_cast<std::uint32_t>(mapped.size()));
    bank.files.push_back(std::move(map));
    if (!patch.replace_file(*target_file, bank.build(), error)) return false;
    const auto capability = *mapped.rbegin() > 671 ? 107 : *mapped.rbegin() > 638 ? 106 : 105;
    std::cout << mapped.size() << " iconos de objetos de Boundless (Gen5 " << capability << ").\n";
    return true;
}
}  // namespace

bool overlay_boundless_sprites(const NdsRom& target, const NdsRom& source, std::istream& identities,
                                      std::optional<std::size_t> only, bool include_cries,
                                      Bytes& output, std::string& error, const FormIndex* form_index,
                                      Bytes* icon_palettes, std::istream* item_icons) {
    if (source.game_code() != "IMWE" || source.size() != 0x20000000 ||
        target.overlay().empty() || (target.game_code() != "IRDS" && target.game_code() != "IRES")) {
        error = "Se necesita Boundless IMWE y una expansión española de Blanco 2 o Negro 2.";
        return false;
    }
    const auto target_id = target.file_id("a/0/0/4"), source_id = source.file_id("a/0/0/4");
    const auto personal_id = target.file_id("a/0/1/6");
    Narc original, patched, personal;
    Bytes data;
    if (!source_id || !target_id || !source.read_file(*source_id, data) || !original.parse(data) ||
        !target.read_file(*target_id, data) || !patched.parse(data) ||
        !personal_id || !target.read_file(*personal_id, data) || !personal.parse(data)) {
        error = "No se pudieron leer los archivos gráficos de origen y destino.";
        return false;
    }
    // Iconos de equipo (a/0/0/7): mismo NCGR de 1072 bytes en los dos juegos.
    Bytes source_arm9;
    Narc source_icons, target_icons;
    const auto icons_id = target.file_id("a/0/0/7"), source_icons_id = source.file_id("a/0/0/7");
    if (icon_palettes &&
        (!icons_id || !source_icons_id || !boundless_icon_tables(source, source_arm9) ||
         !source.read_file(*source_icons_id, data) || !source_icons.parse(data) ||
         !target.read_file(*icons_id, data) || !target_icons.parse(data))) {
        error = "No se pudieron leer los iconos ni sus paletas de Boundless v1.0.4.";
        return false;
    }
    std::size_t icon_count = 0;
    std::set<std::size_t> slots;
    std::size_t bases = 0, forms = 0;
    Bytes sound, bank{'G', '5', 'C', 'R', 1, 0, 0, 0};
    std::optional<BoundlessSoundIndex> sound_index;
    std::uint16_t cries = 0;
    if (include_cries) {
        const auto file = source.file_id("swan_sound_data.sdat");
        if (file && source.read_file(*file, sound)) sound_index = boundless_sound_index(sound);
        if (!sound_index) {
            error = "El índice compacto de sonidos de Boundless no coincide con v1.0.4.";
            return false;
        }
    }
    for (std::string line; std::getline(identities, line);) {
        Json row;
        if (!wl::mods::parse_json(line, row, error)) return false;
        if (row["manifiesto"].is_string()) continue;  // cabecera del manifiesto fijo
        const auto national = row["nacional"].num();
        if (national < 1 || national > kExpansionLastNational ||
            (only && national != static_cast<std::int64_t>(*only))) continue;
        const auto form = row["forma_boundless"].num(-1);
        const auto id = row["id_boundless"].num();
        const auto start = row["miembro_inicial"].num();
        const auto name = row["canonico"].str();
        const auto state = row["estado_identidad"].str();
        const auto& hashes = row["registrados"];
        std::optional<std::size_t> first;
        std::int64_t destination_form = 0;
        if (form == 0) {
            if (national < kExpansionFirstNational) continue;
            if (id >= 710 && id <= 1085 && start == 15065 + (id - 710) * 20 && state.rfind("confirmado", 0) == 0)
                first = static_cast<std::size_t>(expansion_index(static_cast<int>(national)) - 2) * 20;
        } else {
            const auto& candidates = row["identidades_candidatas"];
            const bool identified = form > 0 && start >= 22585 && (start - 22585) % 20 == 0 &&
                                    candidates.size() == 1 && candidates[0].str() == name;
            if (form_index) {
                const auto found = form_index->find(name);
                if (found == form_index->end() || found->second.first != national) continue;  // forma sin fila en esta base
                destination_form = found->second.second;
                if (identified) first = target_form_slot(personal, national, destination_form);
            } else {
                if (!row["destino"].is_object()) continue;
                destination_form = row["destino"]["forma_destino"].num();
                if (identified) first = target_sprite_form(personal, static_cast<int>(national), row["destino"]);
            }
        }
        if (!first || name.empty() || hashes.size() != 20 || patched.files.size() < *first + 20 ||
            !slots.insert(*first).second) {
            error = "Identidad gráfica inválida o duplicada para el nacional " + std::to_string(national);
            return false;
        }
        const auto wave = row["grito_boundless"].num();
        if (sound_index && (form == 0 || wave != 0)) {
            const auto species = static_cast<int>(national <= 649 ? national : expansion_index(static_cast<int>(national)));
            if ((form == 0 && wave != id + 1580) || wave < 1000 ||
                !pack_boundless_cry(sound, *sound_index, static_cast<std::size_t>(wave), species,
                                    static_cast<std::size_t>(destination_form), bank)) {
                error = "El grito de " + name + " no es compatible.";
                return false;
            }
            ++cries;
        }
        const auto offset = static_cast<std::size_t>(start);
        if (original.files.size() < offset + 20 || patched.files.size() >= 65534) {
            error = "Los recursos gráficos quedan fuera del archivo.";
            return false;
        }
        Narc bundle;
        for (std::size_t j = 0; j < 20; ++j) {
            const auto& member = original.files[offset + j];
            if (sha256_hex(member.data(), member.size()) != hashes[j].str()) {
                error = "Una huella del bloque no coincide para " + name;
                return false;
            }
            bundle.files.push_back(member);
        }
        std::vector<std::pair<std::size_t, Bytes>> clips;
        for (std::size_t view : {8u, 17u}) {
            auto& geometry = bundle.files[view];
            auto clip = decode_boundless_timeline(geometry);
            if (!clip) {
                error = "Secuencia B2ST incompleta para " + name;
                return false;
            }
            auto payload = sprite_clip_payload(*clip);
            if (payload.empty()) {
                error = "No se pudo comprimir la secuencia de " + name;
                return false;
            }
            geometry.resize(64);
            clips.emplace_back(view, std::move(payload));
        }
        if (!native_sprite_bundle(bundle)) {
            error = "Los componentes gráficos no son compatibles para " + name;
            return false;
        }
        for (auto& [view, clip] : clips) {
            auto& geometry = bundle.files[view];
            geometry.resize(72);
            std::copy_n("G5AN", 4, geometry.begin() + 64);
            put32(geometry, 68, static_cast<std::uint32_t>(patched.files.size()));
            patched.files.push_back(std::move(clip));
        }
        std::move(bundle.files.begin(), bundle.files.end(), patched.files.begin() + *first);
        if (icon_palettes) {
            // Destino: especie s (sprite en s − 2) → icono 8 + 2s, paleta s − 756; especie virtual v de forma
            // (sprite en v) → icono 8 + 2v, paleta v + 2 − 756.
            const std::size_t block = *first / 20;
            const std::size_t species = form == 0 ? block + 2 : block;
            const std::size_t entry = species + (form == 0 ? 0 : 2) - static_cast<std::size_t>(kExpansionFirstIndex);
            const auto icon = boundless_icon(source_arm9, id, form);
            if (icon && icon->file + 1 < source_icons.files.size() && source_icons.files[icon->file].size() == 1072 &&
                std::equal(source_icons.files[icon->file].begin(), source_icons.files[icon->file].begin() + 4, "RGCN") &&
                9 + 2 * species < target_icons.files.size() && species >= static_cast<std::size_t>(kExpansionFirstIndex) - 2) {
                target_icons.files[8 + 2 * species] = source_icons.files[icon->file];
                target_icons.files[9 + 2 * species] = source_icons.files[icon->file + 1];
                if (icon_palettes->size() <= entry) icon_palettes->resize(entry + 1, 0);
                (*icon_palettes)[entry] = static_cast<std::uint8_t>(icon->palette);
                ++icon_count;
            }
        }
        if (form == 0) ++bases;
        else ++forms;
    }
    const std::size_t count = only ? static_cast<std::size_t>(*only >= kExpansionFirstNational)
                                   : kExpansionLastNational - kExpansionFirstNational + 1;
    if (bases != count || slots.empty()) {
        error = "El mapa no cubre todas las especies solicitadas (" + std::to_string(bases) +
                "/" + std::to_string(count) + ").";
        return false;
    }
    if (cries) {
        if (patched.files.size() >= 65535) {
            error = "No hay espacio en el índice Pokegra para el banco de gritos.";
            return false;
        }
        put16(bank, 6, cries);
        patched.files.push_back(std::move(bank));
    }
    RomPatch patch(target);
    if (!patch.replace_file(*target_id, patched.build(), error)) return false;
    if (icon_count && !patch.replace_file(*icons_id, target_icons.build(), error)) return false;
    if (item_icons && !only && !import_item_icons(target, source, *item_icons, patch, error)) return false;
    output = patch.serialize();
    if (icon_palettes) std::cout << icon_count << " iconos de equipo con su paleta de Boundless.\n";
    std::cout << bases << " especies base, " << forms << " formas y " << 2 * slots.size() << " secuencias preparadas.\n";
    if (cries) std::cout << cries << " gritos PCM8 preparados para Gen5 104.\n";
    return true;
}


}  // namespace wl::pokemon::rand
