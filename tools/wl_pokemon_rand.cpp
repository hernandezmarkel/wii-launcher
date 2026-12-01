// Herramienta local de diagnóstico del randomizador. Lee la ROM del usuario; nada de lo que imprime o
// escribe se versiona. Uso:
//   wl_pokemon_rand info <rom>                       código, tamaño, espacio libre
//   wl_pokemon_rand find-text <rom> <narc> <texto>  busca una cadena en un NARC de textos
//   wl_pokemon_rand text-poc <rom> <narc> <archivo> <índice> <texto> <salida.g5rp>
#include "wl/pokemon/rand/catalog.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"
#include "wl/mods/json.h"
#include <zlib.h>

#include <algorithm>
#include <chrono>

#include <cstdio>
#include <charconv>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>

using namespace wl::pokemon::rand;
using wl::mods::Json;
constexpr std::size_t kPersonalRecordSize = 76;

static Json json_row(std::initializer_list<std::pair<const char*, Json>> fields) {
    auto row = Json::object();
    for (const auto& [key, value] : fields) row.set(key, value);
    return row;
}

static std::optional<std::size_t> numeric_argument(std::string_view arg) {
    std::size_t value = 0;
    const auto result = std::from_chars(arg.data(), arg.data() + arg.size(), value);
    return result.ec == std::errc{} && result.ptr == arg.data() + arg.size()
        ? std::optional<std::size_t>(value) : std::nullopt;
}

static std::string nitro_format(const Bytes& data) {
    if (data.empty()) return "vacío";
    if (data.size() < 4) return "binario";
    const std::string_view magic(reinterpret_cast<const char*>(data.data()), 4);
    static constexpr std::string_view formats[] = {
        "NARC", "SDAT", "SSEQ", "SWAR", "SBNK", "SSAR", "STRM",
        "RGCN", "RLCN", "RECN", "RNAN", "RCMN", "RAMN", "RCSN", "BMD0", "BTX0", "BCA0", " SPA"};
    return std::find(std::begin(formats), std::end(formats), magic) == std::end(formats)
        ? "binario" : std::string(magic);
}

static void nitro_metadata(Json& row, const Bytes& bytes) {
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

struct SpriteTimeline {
    std::uint16_t width;
    std::uint16_t height;
    std::uint16_t count;
    Bytes planes;
    std::vector<std::pair<std::uint16_t, std::uint16_t>> steps;
};

static std::optional<SpriteTimeline> decode_boundless_timeline(const Bytes& bytes) {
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

static void boundless_timeline(Json& row, const Bytes& bytes) {
    if (bytes.size() < 104 || u32(bytes, 64) != 0x54533242) return;
    row.set("extension", "B2ST");
    row.set("version_b2st", u16(bytes, 68));
    row.set("fotogramas_b2st", u16(bytes, 70));
    row.set("pasos_b2st", static_cast<std::uint64_t>(u32(bytes, 88)));
    const auto frame_bytes = static_cast<std::size_t>(u32(bytes, 72));
    row.set("bytes_fotograma_b2st", frame_bytes);
    row.set("ancho_fotograma_b2st", u16(bytes, 4));
    row.set("alto_fotograma_b2st", u16(bytes, 6));
    const auto clip = decode_boundless_timeline(bytes);
    row.set("estructura_b2st_valida", clip.has_value());
    if (!clip) return;
    auto frame_hashes = Json::array();
    auto sequence = Json::array();
    std::uint64_t ticks = 0;
    for (std::size_t frame = 0; frame < clip->count; ++frame) {
        frame_hashes.push(sha256_hex(clip->planes.data() + frame * frame_bytes, frame_bytes));
    }
    for (const auto& [frame, duration] : clip->steps) {
        sequence.push(json_row({{"fotograma", frame}, {"duracion", duration}}));
        ticks += duration;
    }
    row.set("duracion_b2st_unidades", ticks);
    row.set("sha256_fotogramas_b2st", std::move(frame_hashes));
    row.set("secuencia_b2st", std::move(sequence));
}

static bool sdat_inventory(const Bytes& bytes, const std::string& path) {
    if (bytes.size() < 0x28) return false;
    const auto info = static_cast<std::size_t>(u32(bytes, 0x18));
    const auto info_size = static_cast<std::size_t>(u32(bytes, 0x1c));
    const auto fat = static_cast<std::size_t>(u32(bytes, 0x20));
    const auto fat_size = static_cast<std::size_t>(u32(bytes, 0x24));
    if (info_size < 40 || info + info_size > bytes.size() || fat_size < 12 ||
        fat + fat_size > bytes.size() || u32(bytes, info) != 0x4f464e49 ||
        u32(bytes, fat) != 0x20544146) return false;  // INFO y FAT

    const auto file_count = u32(bytes, fat + 8);
    if (file_count > (fat_size - 12) / 16) return false;
    auto bank = json_row({{"clase", "banco_sdat"}, {"ruta", path},
        {"archivos", static_cast<std::uint64_t>(file_count)}});
    static const char* kinds[] = {"secuencias", "archivos_secuencias", "bancos", "archivos_ondas",
                                 "reproductores", "grupos", "reproductores_stream", "streams"};
    for (std::size_t i = 0; i < std::size(kinds); ++i) {
        const auto offset = static_cast<std::size_t>(u32(bytes, info + 8 + i * 4));
        if (offset && offset + 4 > info_size) return false;
        const auto count = offset ? u32(bytes, info + offset) : 0;
        if (offset && count > (info_size - offset - 4) / 4)
            bank.set(std::string(kinds[i]) + "_contador_fuera_de_limite", true);
        bank.set(kinds[i], static_cast<std::uint64_t>(count));
    }
    std::cout << bank.dump() << '\n';
    for (std::uint32_t id = 0; id < file_count; ++id) {
        const auto entry = fat + 12 + 16 * id;
        const auto offset = static_cast<std::size_t>(u32(bytes, entry));
        const auto size = static_cast<std::size_t>(u32(bytes, entry + 4));
        if (offset + size > bytes.size()) return false;
        auto row = json_row({{"clase", "sonido"}, {"ruta", path},
            {"id", static_cast<std::uint64_t>(id)}, {"offset_en_archivo", offset}});
        const Bytes file(bytes.begin() + offset, bytes.begin() + offset + size);
        nitro_metadata(row, file);
        std::cout << row.dump() << '\n';
    }
    return true;
}

static int nitro_inventory(const NdsRom& rom, const std::string_view filter) {
    std::map<std::size_t, std::string> paths;
    for (const auto& [path, id] : rom.paths()) paths.emplace(id, path);
    const auto metadata = json_row({
        {"clase", "rom"}, {"codigo", rom.game_code()}, {"bytes", rom.size()},
        {"fat_entradas", rom.file_count()}, {"fnt_rutas", rom.paths().size()}});
    std::cout << metadata.dump() << '\n';

    Bytes header;
    if (!rom.read(0, 0x60, header)) return 1;
    if (filter.empty()) {
        for (const std::size_t table : {0x50, 0x58}) {
            const std::uint32_t offset = u32(header, table), size = u32(header, table + 4);
            Bytes overlays;
            if (size % 32 || !rom.read(offset, size, overlays)) return 1;
            for (std::size_t at = 0; at < overlays.size(); at += 32) {
                const auto row = json_row({
                    {"clase", "overlay"}, {"cpu", table == 0x50 ? "ARM9" : "ARM7"},
                    {"id", static_cast<std::uint64_t>(u32(overlays, at))},
                    {"ram", static_cast<std::uint64_t>(u32(overlays, at + 4))},
                    {"bytes_ram", static_cast<std::uint64_t>(u32(overlays, at + 8))},
                    {"archivo", static_cast<std::uint64_t>(u32(overlays, at + 24))}});
                std::cout << row.dump() << '\n';
            }
        }
    }

    Bytes data;
    for (std::size_t id = 0; id < rom.file_count(); ++id) {
        const auto name = paths.find(id);
        const std::string path = name != paths.end() ? name->second : "";
        if (!filter.empty() && path != filter) continue;
        if (!rom.read_file(static_cast<std::uint16_t>(id), data)) {
            std::cerr << "Archivo FAT ilegible: " << id << '\n';
            return 1;
        }
        auto row = json_row({{"clase", "archivo"}, {"ruta", path}, {"id", id},
            {"offset", static_cast<std::uint64_t>(rom.file_range(static_cast<std::uint16_t>(id)).first)}});
        nitro_metadata(row, data);
        Narc archive;
        if (row["formato"].str() == "NARC") {
            if (!archive.parse(data)) { std::cerr << "NARC no válido: " << path << '\n'; return 1; }
            row.set("miembros", archive.files.size());
        }
        std::cout << row.dump() << '\n';
        if (row["formato"].str() == "SDAT" && !sdat_inventory(data, path)) {
            std::cerr << "SDAT no válido: " << path << '\n';
            return 1;
        }
        for (std::size_t member = 0; member < archive.files.size(); ++member) {
            auto item = json_row({{"clase", "miembro"}, {"ruta", path}, {"archivo", id},
                {"id", member}, {"offset_en_archivo", archive.source_offsets.at(member)}});
            const auto& bytes = archive.files[member];
            nitro_metadata(item, bytes);
            if (path == "a/0/0/4") boundless_timeline(item, bytes);
            if (path == "a/0/1/6" && bytes.size() == kPersonalRecordSize) {
                item.set("fila_formas", static_cast<int>(u16(bytes, kPersonalFormFile)));
                item.set("desplazamiento_sprite", static_cast<int>(u16(bytes, kPersonalFormFile + 2)));
                item.set("numero_formas", bytes[kPersonalFormCount]);
                item.set("formas_solo_paleta", (bytes[33] & 0x80) != 0);
                auto stats = Json::array();
                for (std::size_t offset = 0; offset < 6; ++offset) stats.push(bytes[offset]);
                item.set("estadisticas_base", std::move(stats));
                auto types = Json::array();
                types.push(bytes[6]);
                types.push(bytes[7]);
                item.set("tipos", std::move(types));
                auto abilities = Json::array();
                for (std::size_t offset = 24; offset < 27; ++offset) abilities.push(bytes[offset]);
                item.set("habilidades_byte_bajo", std::move(abilities));
                item.set("altura", u16(bytes, 36));
                item.set("peso", u16(bytes, 38));
            }
            std::cout << item.dump() << '\n';
        }
    }
    return std::cout ? 0 : 1;
}

static bool native_sprite_bundle(const Narc& bundle) {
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

static bool overlay_base_sprite(const NdsRom& rom, int national, const std::string& expected_name,
                                const Bytes& pack, Bytes& output, std::string& error) {
    if (national < kExpansionFirstNational || national > kExpansionLastNational || rom.overlay().empty()) {
        error = "Se necesita una base de expansión con la especie nacional 650–1025.";
        return false;
    }
    const int species = expansion_index(national);
    const auto text_id = rom.file_id("a/0/0/2"), gfx_id = rom.file_id("a/0/0/4");
    Narc text, gfx, bundle;
    Bytes data;
    if (!text_id || !gfx_id || !rom.read_file(*text_id, data) || !text.parse(data) || text.files.size() <= 90 ||
        !rom.read_file(*gfx_id, data) || !gfx.parse(data)) {
        error = "No se pudieron leer el banco de nombres y Pokegra de destino.";
        return false;
    }
    const auto names = decode_gen5_text(text.files[90]);
    if (expected_name.empty() || static_cast<std::size_t>(species) >= names.size() || names[species] != expected_name) {
        error = "El nombre de destino no coincide con la especie nacional en la expansión.";
        return false;
    }
    const auto first = static_cast<std::size_t>(species - 2) * 20;
    if (first + 20 > gfx.files.size() || !bundle.parse(pack) || !native_sprite_bundle(bundle)) {
        error = "El destino o el paquete Pokegra de 20 miembros no es compatible.";
        return false;
    }
    std::move(bundle.files.begin(), bundle.files.end(), gfx.files.begin() + first);
    RomPatch patch(rom);
    if (!patch.replace_file(*gfx_id, gfx.build(), error)) return false;
    output = patch.serialize();
    return true;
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
using FormIndex = std::map<std::string, std::pair<std::int64_t, std::int64_t>>;

static FormIndex read_form_index(std::istream& report) {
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

static bool overlay_boundless_sprites(const NdsRom& target, const NdsRom& source, std::istream& identities,
                                      std::optional<std::size_t> only, bool include_cries,
                                      Bytes& output, std::string& error, const FormIndex* form_index = nullptr) {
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
    output = patch.serialize();
    std::cout << bases << " especies base, " << forms << " formas y " << 2 * slots.size() << " secuencias preparadas.\n";
    if (cries) std::cout << cries << " gritos PCM8 preparados para Gen5 104.\n";
    return true;
}

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "uso: wl_pokemon_rand info|nitro-inventory|narc-text|find-text|text-poc <rom> ...\n"; return 2; }
    const std::string cmd = argv[1];
    std::string error;
    const auto read_text = [](const std::filesystem::path& p) {
        std::ifstream in(p, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), {});
    };
    // import-catalog <carpeta con pokedex.json y moves.json> <salida.json>
    if (cmd == "import-catalog" && argc == 4) {
        const auto dir = std::filesystem::u8path(argv[2]);
        ReferenceCatalog catalog;
        std::vector<std::string> errors;
        const bool ok = import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), catalog, errors);
        for (const auto& e : errors) std::cerr << "error: " << e << '\n';
        if (!ok) return 1;
        std::map<int, std::pair<int, int>> by_gen;  // generación → (especies base, formas)
        int blocked = 0;
        for (const auto& s : catalog.species) {
            (s.form.empty() ? by_gen[s.generation].first : by_gen[s.generation].second)++;
            blocked += s.status == EntryStatus::Blocked;
        }
        for (const auto& [g, n] : by_gen) std::cout << "gen " << g << ": " << n.first << " especies, " << n.second << " formas\n";
        std::cout << "especies base " << catalog.base_species() << ", entradas " << catalog.species.size() << " (bloqueadas " << blocked
                  << "), movimientos " << catalog.moves.size() << ", habilidades " << catalog.abilities.size() << '\n';
        std::ofstream(std::filesystem::u8path(argv[3]), std::ios::binary) << dump_catalog(catalog);
        std::cout << "fuente sha256 " << catalog.source_sha256 << '\n';
        return 0;
    }
    NdsRom rom;
    if (!rom.open(std::filesystem::u8path(argv[2]), error)) { std::cerr << error << '\n'; return 1; }
    const char* base = std::getenv("WL_BASE_PATCH");
    if (base && *base) {
        // Parche base (p. ej. la expansión): lo que se genere después se superpone a él y lo incluye.
        const std::string text = read_text(std::filesystem::u8path(base));
        if (!rom.apply_patch(Bytes(text.begin(), text.end()), error)) { std::cerr << error << '\n'; return 1; }
    }
    // nitro-inventory <rom> [ruta exacta]: índices y huellas JSONL.
    if (cmd == "nitro-inventory" && (argc == 3 || argc == 4)) {
        if (argc == 4 && !rom.file_id(argv[3])) { std::cerr << "Ruta ausente en NitroFS.\n"; return 1; }
        return nitro_inventory(rom, argc == 4 ? argv[3] : "");
    }
    // narc-slice <rom> <ruta> <primer miembro> <cantidad> <salida nueva.narc>.
    if (cmd == "narc-slice" && argc == 7) {
        const auto id = rom.file_id(argv[3]);
        const auto first = numeric_argument(argv[4]), count = numeric_argument(argv[5]);
        const auto destination = std::filesystem::u8path(argv[6]);
        Narc archive;
        Bytes data;
        if (!first || !count || *count == 0 || destination.extension() != ".narc" ||
            std::filesystem::exists(destination) || !id || !rom.read_file(*id, data) ||
            !archive.parse(data) || *first >= archive.files.size() || *count > archive.files.size() - *first) {
            std::cerr << "Se necesita un intervalo válido y una ruta nueva con extensión .narc.\n";
            return 1;
        }
        Narc subset;
        subset.names = {'B', 'T', 'N', 'F', 16, 0, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0};
        subset.files.assign(std::make_move_iterator(archive.files.begin() + *first),
                            std::make_move_iterator(archive.files.begin() + *first + *count));
        const auto packed = subset.build();
        std::ofstream file(destination, std::ios::binary);
        file.write(reinterpret_cast<const char*>(packed.data()), static_cast<std::streamsize>(packed.size()));
        file.close();
        return file ? 0 : 1;
    }
    // boundless-sprite-overlay <rom destino> <rom Boundless> <inventario o manifiesto> <salida.g5rp> [nacional]
    // [--gritos] [--formas <base.txt>]. Con --formas, el destino de cada forma sale del informe de expand.
    if (cmd == "boundless-sprite-overlay" && argc >= 6 && argc <= 10) {
        const auto destination = std::filesystem::u8path(argv[5]);
        std::optional<std::size_t> only;
        std::optional<FormIndex> form_index;
        bool include_cries = false, valid_args = true;
        for (int i = 6; i < argc; ++i) {
            if (std::string_view(argv[i]) == "--gritos" && !include_cries) include_cries = true;
            else if (std::string_view(argv[i]) == "--formas" && i + 1 < argc && !form_index) {
                std::ifstream report(std::filesystem::u8path(argv[++i]), std::ios::binary);
                form_index = read_form_index(report);
                if (form_index->empty()) valid_args = false;
            } else if (!only) {
                only = numeric_argument(argv[i]);
                if (!only || *only < 1 || *only > kExpansionLastNational) valid_args = false;
            } else valid_args = false;
        }
        if (destination.extension() != ".g5rp" || std::filesystem::exists(destination) || !valid_args) {
            std::cerr << "Se necesita una ruta nueva .g5rp y, si se indica, un nacional válido.\n";
            return 1;
        }
        NdsRom donor;
        std::ifstream identities(std::filesystem::u8path(argv[4]), std::ios::binary);
        Bytes output;
        if (!identities || !donor.open(std::filesystem::u8path(argv[3]), error) ||
            !overlay_boundless_sprites(rom, donor, identities, only, include_cries, output, error,
                                       form_index ? &*form_index : nullptr)) {
            std::cerr << (error.empty() ? "No se pudo abrir el inventario gráfico." : error) << '\n';
            return 1;
        }
        std::ofstream file(destination, std::ios::binary);
        file.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
        file.close();
        return file ? 0 : 1;
    }
    // native-sprite-overlay <rom> <nacional> <nombre en la base> <narc de 20 archivos> <salida nueva.g5rp>.
    if (cmd == "native-sprite-overlay" && argc == 7) {
        const std::string_view arg(argv[3]);
        int national = 0;
        const auto parsed = std::from_chars(arg.data(), arg.data() + arg.size(), national);
        const auto destination = std::filesystem::u8path(argv[6]);
        if (parsed.ec != std::errc{} || parsed.ptr != arg.data() + arg.size() ||
            destination.extension() != ".g5rp" || std::filesystem::exists(destination)) {
            std::cerr << "Se necesita un número nacional y una ruta nueva con extensión .g5rp.\n";
            return 1;
        }
        const auto pack = read_text(std::filesystem::u8path(argv[5]));
        Bytes output;
        if (!overlay_base_sprite(rom, national, argv[4], Bytes(pack.begin(), pack.end()), output, error)) {
            std::cerr << error << '\n';
            return 1;
        }
        std::ofstream file(destination, std::ios::binary);
        file.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
        file.close();
        return file ? 0 : 1;
    }
    // narc-text <rom> <narc> <miembro>: banco de nombres Gen V en JSONL.
    if (cmd == "narc-text" && argc == 5) {
        Narc archive;
        Bytes data;
        const auto id = rom.file_id(argv[3]);
        const auto member = numeric_argument(argv[4]);
        if (!id || !member || !rom.read_file(*id, data) || !archive.parse(data) ||
            *member >= archive.files.size()) {
            std::cerr << "Banco de nombres no encontrado.\n";
            return 1;
        }
        const auto names = decode_gen5_text(archive.files[*member]);
        if (names.empty()) { std::cerr << "Banco de nombres vacío o inválido.\n"; return 1; }
        for (std::size_t i = 0; i < names.size(); ++i)
            std::cout << json_row({{"id", i}, {"nombre", names[i]}}).dump() << '\n';
        return std::cout ? 0 : 1;
    }
    // proto-species <rom> <especie origen> <salida.g5rp>: microprototipo E2. Añade una copia de la especie al
    // final de los archivos indexados por especie (personal, movimientos, evolución, gráficos, nombres) y pone
    // esa entrada nueva en todos los huecos salvajes, para ver qué partes del juego aceptan un índice > 685.
    // expand <rom> <fuentes> <csv-pokeapi> <sprites> <salida.g5rp> [primera última]: especies nuevas desde el
    // catálogo. Escribe además <salida>.paletas (GEN5_ICON_PALETTES) y <salida>.txt (índices y avisos).
    if (cmd == "expand" && (argc == 7 || argc == 9)) {
        const auto dir = std::filesystem::u8path(argv[3]);
        ExpansionSources sources;
        std::vector<std::string> errors;
        if (!import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), sources.catalog, errors)) {
            for (const auto& e : errors) std::cerr << "error: " << e << '\n';
            return 1;
        }
        sources.learnsets_json = read_text(dir / "learnsets.json");
        sources.moves_json = read_text(dir / "moves.json");
        sources.items_js = read_text(dir / "items.js");
        if (std::getenv("WL_EXPAND_NO_MOVES")) sources.new_moves = false;
        sources.pokeapi_csv = std::filesystem::u8path(argv[4]);
        sources.sprites = std::filesystem::u8path(argv[5]);
        if (const char* starter = std::getenv("WL_EXPAND_STARTER")) sources.qa_starter = std::atoi(starter);
        if (const char* list = std::getenv("WL_EXPAND_QA_MOVES")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_moves.push_back(std::atoi(t.c_str())); }
        if (std::getenv("WL_EXPAND_QA_SHOP")) sources.qa_shop = true;
        if (const char* megas = std::getenv("WL_EXPAND_MEGAS")) sources.megas = std::string(megas) == "1";
        if (const char* list = std::getenv("WL_EXPAND_QA_RIVAL")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_rival.push_back(std::atoi(t.c_str())); }
        if (const char* list = std::getenv("WL_EXPAND_QA_WILD")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_wild.push_back(std::atoi(t.c_str())); }
        if (const char* list = std::getenv("WL_EXPAND_QA_FORM_ABILITY")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_form_ability.push_back(std::atoi(t.c_str())); }
        sources.ui = sources.sprites.parent_path().parent_path() / "ui";  // carpeta ui junto a sprites/ (Gen5Toolchain/expansion/ui)
        const int first = argc == 9 ? std::atoi(argv[7]) : kExpansionFirstNational, last = argc == 9 ? std::atoi(argv[8]) : 1025;
        ExpansionResult result;
        if (!build_expansion(rom, sources, first, last, result, error)) { std::cerr << error << '\n'; return 1; }
        const std::string out = argv[6];
        std::ofstream(std::filesystem::u8path(out), std::ios::binary).write(reinterpret_cast<const char*>(result.patch.data()), static_cast<std::streamsize>(result.patch.size()));
        std::ofstream(std::filesystem::u8path(out + ".paletas"), std::ios::binary).write(reinterpret_cast<const char*>(result.icon_palettes.data()), static_cast<std::streamsize>(result.icon_palettes.size()));
        std::ofstream(std::filesystem::u8path(out + ".habilidades"), std::ios::binary).write(reinterpret_cast<const char*>(result.ability_map.data()), static_cast<std::streamsize>(result.ability_map.size()));
        if (!result.item_table.empty()) std::ofstream(std::filesystem::u8path(out + ".objetos"), std::ios::binary).write(reinterpret_cast<const char*>(result.item_table.data()), static_cast<std::streamsize>(result.item_table.size()));
        std::ofstream report(std::filesystem::u8path(out + ".txt"), std::ios::binary);
        int sprites = 0;
        for (const auto& s : result.species) {
            report << s.national << '\t' << s.index << '\t' << s.name << '\t' << s.moves << " mov" << (s.sprite ? "" : "\tsin sprite") << '\n';
            sprites += s.sprite;
        }
        // Identidad de cada forma añadida: nacional, forma, fila personal e identificador de PokeAPI.
        for (const auto& f : result.forms)
            report << "forma\t" << f.national << '\t' << f.form << '\t' << f.row << '\t' << f.identifier << '\n';
        for (const auto& w : result.warnings) report << "aviso: " << w << '\n';
        std::cout << "movimientos nuevos " << result.moves_added << " (último índice " << result.last_move << ")\n";
        std::cout << "especies " << result.species.size() << " (con sprite " << sprites << "), avisos " << result.warnings.size()
                  << ", último índice " << result.last_index << ", parche " << result.patch.size() << " bytes\n";
        return 0;
    }
    // gfx-info <rom> <especie>: formato de los 20 archivos de sprite de una especie (a/0/0/4).
    // gfx-cells <rom>: especies cuyo sprite animado tiene pocas celdas (candidatas a donante de estructura).
    if (cmd == "gfx-cells" && argc == 3) {
        Narc gfx;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/4"), b) || !gfx.parse(b)) return 1;
        for (std::size_t s = 1; s <= 649; ++s) {
            const Bytes recn = gfx.files.at(s * 20 + 4);
            if (recn.size() < 0x30 || std::string(recn.begin(), recn.begin() + 4) != "RECN") continue;
            const std::size_t cells = u16(recn, 0x18);
            if (cells > 2) continue;
            const std::size_t table = 0x18 + u32(recn, 0x1C), attr = u16(recn, 0x1A), entry = attr & 1 ? 16 : 8;
            const std::size_t oam_base = table + cells * entry;
            std::cout << s << ": " << cells << " celdas";
            for (std::size_t c = 0; c < cells; ++c) {
                const std::size_t e = table + c * entry, n = u16(recn, e), off = u32(recn, e + 4);
                std::cout << " [" << n << " OAM:";
                for (std::size_t o = 0; o < n; ++o) {
                    const std::size_t a = oam_base + off + o * 6;
                    const int y = static_cast<std::int8_t>(recn.at(a)), shape = recn.at(a + 1) >> 6;
                    const int x = (u16(recn, a + 2) & 0x1FF) >= 0x100 ? (u16(recn, a + 2) & 0x1FF) - 0x200 : (u16(recn, a + 2) & 0x1FF);
                    const int size = recn.at(a + 3) >> 6;
                    std::cout << " (" << x << "," << y << " s" << shape << size << " t" << (u16(recn, a + 4) & 0x3FF) << ")";
                }
                std::cout << "]";
            }
            std::cout << " anims " << u16(lz_decompress(gfx.files.at(s * 20 + 5)), 0x18) << '\n';
        }
        return 0;
    }
    // narc-dump <rom> <narc> <primero> <último> <carpeta>: archivos de un NARC (descomprimidos si son LZ).
    if (cmd == "narc-dump" && argc == 7) {
        Narc n;
        Bytes b;
        if (!rom.read_file(*rom.file_id(argv[3]), b) || !n.parse(b)) return 1;
        std::cout << n.files.size() << " archivos\n";
        for (int k = std::atoi(argv[4]); k <= std::atoi(argv[5]) && k < static_cast<int>(n.files.size()); ++k) {
            const auto& f = n.files.at(static_cast<std::size_t>(k));
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11) && !lz_decompress(f).empty();
            const Bytes d = lz ? lz_decompress(f) : f;
            std::cout << k << ": " << f.size() << (lz ? " lz" : "") << " -> " << d.size() << " '" << (d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-") << "'\n";
            std::ofstream(std::filesystem::u8path(std::string(argv[6]) + "/" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
        }
        return 0;
    }
    // wild-count <rom>: huecos salvajes por rango de especie (útil con WL_BASE_PATCH).
    if (cmd == "wild-count" && argc == 3) {
        Narc wild;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/1/2/7"), b) || !wild.parse(b)) return 1;
        int original = 0, expanded = 0;
        std::set<int> distinct;
        for (const auto& f : wild.files)
            for (std::size_t s = 0; s + 232 <= f.size(); s += 232)
                for (std::size_t k = 0; k < 56; ++k) {
                    const int id = u16(f, s + 8 + k * 4) & 0x7FF;
                    if (!id) continue;
                    (id >= kExpansionFirstIndex ? expanded : original)++;
                    if (id >= kExpansionFirstIndex) distinct.insert(id);
                }
        std::cout << "huecos originales " << original << ", de la expansión " << expanded << " (" << distinct.size() << " especies)\n";
        return 0;
    }
    // icon-info <rom> <especie>: formato del icono (a/0/0/7, 8 + 2·especie) y de los archivos comunes.
    if (cmd == "icon-info" && argc == 4) {
        Narc icons;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/7"), b) || !icons.parse(b)) return 1;
        const std::size_t s = static_cast<std::size_t>(std::stoi(argv[3]));
        for (std::size_t k : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{3}, 8 + s * 2, 9 + s * 2}) {
            const auto& f = icons.files.at(k);
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11);
            const Bytes d = lz ? lz_decompress(f) : f;
            std::cout << k << ": " << f.size() << (lz ? " lz" : "") << " -> " << d.size() << " '" << (d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-") << "'";
            if (d.size() >= 0x30 && std::string(d.begin(), d.begin() + 4) == "RGCN") std::cout << " alto " << u16(d, 0x18) << " ancho " << u16(d, 0x1A) << " lineal " << u32(d, 0x24);
            if (const char* dump = std::getenv("WL_GFX_DUMP")) std::ofstream(std::filesystem::u8path(std::string(dump) + "/icon" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
            std::cout << '\n';
        }
        return 0;
    }
    if (cmd == "gfx-info" && argc == 4) {
        const int species = std::stoi(argv[3]);
        Narc gfx;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/4"), b) || !gfx.parse(b)) { std::cerr << "sin a/0/0/4\n"; return 1; }
        const std::size_t base = static_cast<std::size_t>(species > 651 ? species - 2 : species) * 20;
        for (std::size_t k = 0; k < 20; ++k) {
            const auto& f = gfx.files.at(base + k);
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11);
            const Bytes d = lz ? lz_decompress(f) : f;
            std::string magic = d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-";
            if (const char* dump = std::getenv("WL_GFX_DUMP")) std::ofstream(std::filesystem::u8path(std::string(dump) + "/" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
            std::cout << k << ": " << f.size() << " bytes" << (lz ? " lz" : "") << " -> " << d.size() << " '" << magic << "'";
            if (magic == "RGCN" && d.size() >= 0x30) std::cout << " alto " << u16(d, 0x18) << " ancho " << u16(d, 0x1A) << " prof " << u32(d, 0x1C) << " datos " << u32(d, 0x28);
            std::cout << '\n';
        }
        return 0;
    }
    if (cmd == "proto-species" && argc == 5) {
        const int source = std::stoi(argv[3]);
        RomPatch patch(rom);
        Narc personal, learn, evo, gfx, text, wild, icons;
        Bytes b;
        const auto load = [&](const char* path, Narc& n) { return rom.read_file(*rom.file_id(path), b) && n.parse(b); };
        if (!load("a/0/1/6", personal) || !load("a/0/1/8", learn) || !load("a/0/1/9", evo) || !load("a/0/0/4", gfx) ||
            !load("a/0/0/2", text) || !load("a/1/2/7", wild) || !load("a/0/0/7", icons)) { std::cerr << "no se pudieron leer los NARC\n"; return 1; }
        // WL_PROTO_INDEX: índice interno de la especie nueva (por defecto, el primero libre del archivo personal).
        const int index = std::getenv("WL_PROTO_INDEX") ? std::stoi(std::getenv("WL_PROTO_INDEX")) : static_cast<int>(personal.files.size());
        if (index < static_cast<int>(personal.files.size())) { std::cerr << "el índice ya existe\n"; return 1; }
        std::cout << "personal " << personal.files.size() << " learnsets " << learn.files.size() << " evoluciones " << evo.files.size()
                  << " gráficos " << gfx.files.size() << " (" << gfx.files.size() / 20 << " especies)\n";
        const auto grow = [&](Narc& n, std::size_t count, const std::vector<Bytes>& copy) {
            while (n.files.size() < count) n.files.push_back(copy.at(n.files.size() % copy.size()));
        };
        {
            // El archivo 709 del NARC personal es la tabla de número regional por especie (u16, 999 = no está):
            // se amplía hasta el índice nuevo para que la pantalla de datos no lea fuera de ella.
            auto& regional = personal.files.at(709);
            std::cout << "tabla regional " << regional.size() / 2 << " entradas\n";
            while (regional.size() < (static_cast<std::size_t>(index) + 1) * 2) { regional.push_back(999 & 0xFF); regional.push_back(999 >> 8); }
        }
        grow(personal, static_cast<std::size_t>(index), {personal.files.at(0)});  // huecos: entrada vacía
        personal.files.push_back(personal.files.at(static_cast<std::size_t>(source)));
        grow(learn, static_cast<std::size_t>(index), {Bytes{0xFF, 0xFF, 0xFF, 0xFF}});
        learn.files.push_back(learn.files.at(static_cast<std::size_t>(source)));
        grow(evo, static_cast<std::size_t>(index), {Bytes(42, 0)});
        evo.files.push_back(Bytes(evo.files.at(static_cast<std::size_t>(source)).size(), 0));  // sin evolución
        std::vector<Bytes> sprite(gfx.files.begin() + source * 20, gfx.files.begin() + source * 20 + 20);
        // El juego busca el sprite de la especie s > 651 en el archivo (s - 2) · 20 (no hay sprites de huevo).
        // Hasta el 15065 están los de las formas y sus paletas: una especie nueva debe usar s >= 756.
        const std::size_t slot = index > 651 ? static_cast<std::size_t>(index) - 2 : static_cast<std::size_t>(index);
        while (gfx.files.size() < (slot + 1) * 20) gfx.files.push_back(gfx.files.at(0));
        std::copy(sprite.begin(), sprite.end(), gfx.files.begin() + static_cast<std::ptrdiff_t>(slot * 20));
        if (const char* sprite_path = std::getenv("WL_PROTO_SPRITE")) {
            // Sprite propio (G5SP de tools/pokemon-sprite-indices.ps1): dibujos de una sola celda (frente 0/1,
            // espalda 9/10) y paletas normal y variocolor (18/19). Los de combate animado (2-8, 11-17) siguen
            // siendo los del donante.
            std::ifstream in(std::filesystem::u8path(sprite_path), std::ios::binary);
            const Bytes g5sp((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (g5sp.size() != 8 + 64 + 2 * 9216 || std::string(g5sp.begin(), g5sp.begin() + 4) != "G5SP") { std::cerr << "G5SP no válido\n"; return 1; }
            const auto single_cell = [&](std::size_t file, std::size_t image) {
                Bytes chars = lz_decompress(gfx.files.at(slot * 20 + file));
                if (chars.size() != 0x30 + 4608) { std::cerr << "dibujo de una celda inesperado\n"; return false; }
                for (std::size_t ty = 0; ty < 12; ++ty)
                    for (std::size_t tx = 0; tx < 12; ++tx)
                        for (std::size_t y = 0; y < 8; ++y)
                            for (std::size_t x = 0; x < 8; x += 2) {
                                const std::size_t p = 8 + 64 + image * 9216 + (ty * 8 + y) * 96 + tx * 8 + x;
                                chars[0x30 + (ty * 12 + tx) * 32 + y * 4 + x / 2] = static_cast<std::uint8_t>((g5sp[p] & 15) | (g5sp[p + 1] & 15) << 4);
                            }
                gfx.files.at(slot * 20 + file) = lz_compress(chars);
                return true;
            };
            if (!single_cell(0, 0) || !single_cell(1, 0) || !single_cell(9, 1) || !single_cell(10, 1)) return 1;
            // Sprite animado (combate y pantalla de datos): estructura de Metapod (especie 11, una sola parte) con
            // la celda 0 reescrita para dibujar los 96x96 completos y las demás celdas vacías. La hoja de dibujos
            // es un mapa de bits lineal de 256x128 a 4 bits; la imagen va en su esquina superior izquierda.
            constexpr std::size_t donor = 11;
            for (std::size_t k = 2; k <= 8; ++k) {
                gfx.files.at(slot * 20 + k) = gfx.files.at(donor * 20 + k);
                // La espalda usa la misma estructura de una celda que el frente (la de Metapod tiene tres celdas).
                gfx.files.at(slot * 20 + 9 + k) = gfx.files.at(donor * 20 + k);
            }
            const auto animated = [&](std::size_t chars_file, std::size_t cells_file, std::size_t image, int dy) {
                Bytes chars = lz_decompress(gfx.files.at(slot * 20 + chars_file));
                if (chars.size() < 0x30 + 16384 || u32(chars, 0x24) != 1) { std::cerr << "hoja de dibujos inesperada\n"; return false; }
                std::fill(chars.begin() + 0x30, chars.begin() + 0x30 + 16384, 0);
                // dy > 0 sube el dibujo dentro de su lienzo (las filas de arriba transparentes se descartan).
                std::size_t empty = 0;
                while (empty < 96 && std::all_of(g5sp.begin() + static_cast<std::ptrdiff_t>(8 + 64 + image * 9216 + empty * 96),
                                                 g5sp.begin() + static_cast<std::ptrdiff_t>(8 + 64 + image * 9216 + empty * 96 + 96),
                                                 [](std::uint8_t v) { return v == 0; })) ++empty;
                const std::size_t shift = std::min<std::size_t>(empty, static_cast<std::size_t>(std::max(dy, 0)));
                for (std::size_t y = 0; y + shift < 96; ++y)
                    for (std::size_t x = 0; x < 96; x += 2) {
                        const std::size_t p = 8 + 64 + image * 9216 + (y + shift) * 96 + x;
                        chars[0x30 + y * 128 + x / 2] = static_cast<std::uint8_t>((g5sp[p] & 15) | (g5sp[p + 1] & 15) << 4);
                    }
                gfx.files.at(slot * 20 + chars_file) = lz_compress(chars);
                Bytes cells = gfx.files.at(slot * 20 + cells_file);
                if (cells.size() < 0x30 || std::string(cells.begin(), cells.begin() + 4) != "RECN" || (u16(cells, 0x1A) & 1)) { std::cerr << "celdas inesperadas\n"; return false; }
                const std::size_t count = u16(cells, 0x18), table = 0x18 + u32(cells, 0x1C), section_end = 0x10 + u32(cells, 0x14);
                // Nueva sección: misma cabecera, celda 0 con 4 OAM (64x64, 32x64, 64x32, 32x32) y el resto vacías.
                Bytes section(cells.begin() + 0x10, cells.begin() + static_cast<std::ptrdiff_t>(table));
                const auto y = [](int base, std::uint16_t high) { return static_cast<std::uint16_t>(high | (base & 0xFF)); };
                const std::uint16_t oams[4][3] = {{y(-48, 0x0300), 0xC1D0, 0}, {y(-48, 0x8300), 0xC010, 8}, {y(16, 0x4300), 0xC1D0, 256}, {y(16, 0x0300), 0x8010, 264}};
                for (std::size_t c = 0; c < count; ++c) {
                    Bytes entry(8, 0);
                    put16(entry, 0, c == 0 ? 4 : 0);
                    put16(entry, 2, u16(cells, table + c * 8 + 2));
                    section.insert(section.end(), entry.begin(), entry.end());
                }
                for (const auto& oam : oams)
                    for (std::uint16_t v : oam) { section.push_back(static_cast<std::uint8_t>(v)); section.push_back(static_cast<std::uint8_t>(v >> 8)); }
                while (section.size() % 4) section.push_back(0);
                put32(section, 4, static_cast<std::uint32_t>(section.size()));
                Bytes rebuilt(cells.begin(), cells.begin() + 0x10);
                rebuilt.insert(rebuilt.end(), section.begin(), section.end());
                rebuilt.insert(rebuilt.end(), cells.begin() + static_cast<std::ptrdiff_t>(section_end), cells.end());
                put32(rebuilt, 8, static_cast<std::uint32_t>(rebuilt.size()));
                gfx.files.at(slot * 20 + cells_file) = rebuilt;
                return true;
            };
            const int back_dy = std::getenv("WL_PROTO_BACK_DY") ? std::atoi(std::getenv("WL_PROTO_BACK_DY")) : 40;
            if (!animated(2, 4, 0, 0) || !animated(11, 13, 1, back_dy)) return 1;
            gfx.files.at(slot * 20 + 3).clear();
            gfx.files.at(slot * 20 + 12).clear();
            for (std::size_t p = 0; p < 2; ++p) {
                auto& palette = gfx.files.at(slot * 20 + 18 + p);
                std::copy(g5sp.begin() + 8 + static_cast<std::ptrdiff_t>(p * 32), g5sp.begin() + 8 + static_cast<std::ptrdiff_t>(p * 32 + 32), palette.end() - 32);
            }
            std::cout << "sprite propio " << u16(g5sp, 4) << " (" << u16(g5sp, 6) << " colores)\n";
        }
        {
            // ¿Las claves del original siguen la fórmula 0x7C89 + j·0x2983? (las entradas nuevas la usan)
            const auto& f = text.files.at(90);
            const std::size_t section = u32(f, 12), count = u16(f, 2);
            std::size_t same = 0;
            for (std::size_t j = 0; j < count; ++j) {
                const std::size_t e = section + 4 + j * 8, at = section + u32(f, e), n = u16(f, e + 4);
                std::uint16_t key = static_cast<std::uint16_t>(u16(f, at + (n - 1) * 2) ^ 0xFFFF);
                for (std::size_t k = n; k-- > 1;) key = static_cast<std::uint16_t>(key >> 3 | key << 13);
                same += key == static_cast<std::uint16_t>(0x7C89 + j * 0x2983);
            }
            std::cout << "claves con la fórmula " << same << "/" << count << " (desconocido de cabecera " << u32(f, 8) << ")\n";
        }
        // Iconos (a/0/0/7): 8 archivos de paletas y animaciones, luego 2 por especie (macho y hembra); el juego
        // usa 8 + s·2 sin el desplazamiento de los sprites.
        std::cout << "iconos " << icons.files.size() << '\n';
        while (icons.files.size() < 8 + (static_cast<std::size_t>(index) + 1) * 2) icons.files.push_back(icons.files.at(8));
        icons.files.at(8 + static_cast<std::size_t>(index) * 2) = icons.files.at(8 + static_cast<std::size_t>(source) * 2);
        icons.files.at(9 + static_cast<std::size_t>(index) * 2) = icons.files.at(9 + static_cast<std::size_t>(source) * 2);
        auto names = decode_gen5_raw(text.files.at(90));
        const auto pad = to_gen5_chars("-");
        while (names.size() < static_cast<std::size_t>(index)) names.push_back(pad);
        names.push_back(to_gen5_chars("Prototipo"));
        std::cout << "nombres " << names.size() << '\n';
        text.files.at(90) = encode_gen5_raw(names, text.files.at(90));
        int slots = 0;
        for (auto& f : wild.files)
            for (std::size_t s = 0; s + 232 <= f.size(); s += 232)
                for (std::size_t k = 0; k < 56; ++k) { put16(f, s + 8 + k * 4, static_cast<std::uint32_t>(index)); ++slots; }
        // WL_PROTO_SKIP: lista de rutas que no se parchean (para aislar qué archivo rompe el arranque).
        const std::string skip = std::getenv("WL_PROTO_SKIP") ? std::getenv("WL_PROTO_SKIP") : "";
        for (const auto& [path, n] : {std::pair{"a/0/1/6", &personal}, {"a/0/1/8", &learn}, {"a/0/1/9", &evo}, {"a/0/0/4", &gfx}, {"a/0/0/2", &text}, {"a/1/2/7", &wild}, {"a/0/0/7", &icons}})
            if (skip.find(path) == std::string::npos)
            if (!patch.replace_file(*rom.file_id(path), n->build(), error)) { std::cerr << error << '\n'; return 1; }
        if (std::getenv("WL_PROTO_STARTER")) {
            // QA: los tres iniciales del script 854 pasan a ser la especie nueva (equipo, resumen y primer combate).
            constexpr int offsets[] = {0x58B, 0x590, 0x595, 0x7D0, 0xB6F, 0xEB0, 0x106F, 0x5C0, 0x5C5, 0x5CA, 0x7EE,
                                       0xB33, 0xECE, 0x108D, 0x5E2, 0x5E7, 0x5EC, 0x7F9, 0xB51, 0xED9, 0x1098};
            Narc scripts;
            if (!load("a/0/5/6", scripts)) { std::cerr << "sin scripts\n"; return 1; }
            const int starter = std::atoi(std::getenv("WL_PROTO_STARTER")) > 1 ? std::atoi(std::getenv("WL_PROTO_STARTER")) : index;
            for (int at : offsets) put16(scripts.files.at(854), static_cast<std::size_t>(at), static_cast<std::uint32_t>(starter));
            if (!patch.replace_file(*rom.file_id("a/0/5/6"), scripts.build(), error)) { std::cerr << error << '\n'; return 1; }
        }
        const auto out = patch.serialize();
        std::ofstream(std::filesystem::u8path(argv[4]), std::ios::binary).write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
        std::cout << "índice nuevo " << index << " (copia de " << source << "), huecos salvajes " << slots << ", parche " << out.size() << " bytes\n";
        return 0;
    }
    // compare-catalog <rom> <carpeta de fuentes>: diferencias entre la ROM y la referencia Gen IX.
    if (cmd == "compare-catalog" && argc == 4) {
        const auto dir = std::filesystem::u8path(argv[3]);
        ReferenceCatalog ref;
        std::vector<std::string> errors;
        Gen5Catalog rom_catalog;
        if (!import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), ref, errors) ||
            !load_gen5_catalog(rom, rom_catalog, error)) { std::cerr << "no se pudo cargar\n"; return 1; }
        std::map<int, const CatalogSpecies*> base;
        for (const auto& s : ref.species) if (s.form.empty()) base[s.num] = &s;
        int fairy = 0, retype = 0, bst = 0;
        std::string fairy_list;
        for (const auto& s : rom_catalog.species) {
            const auto* r = base.count(s.id) ? base[s.id] : nullptr;
            if (!r) continue;
            const bool same_types = r->types[0] == s.types[0] && (r->types[1] == s.types[1] || (r->types[1] < 0 && s.types[1] == s.types[0]));
            if (!same_types) {
                ++retype;
                if (r->types[0] == 17 || r->types[1] == 17) { ++fairy; if (fairy <= 12) fairy_list += r->name + " "; }
            }
            bst += r->bst() != s.bst;
        }
        std::map<int, const CatalogMove*> moves;
        for (const auto& m : ref.moves) moves[m.num] = &m;
        int move_power = 0, move_acc = 0, move_type = 0;
        for (const auto& m : rom_catalog.moves) {
            const auto* r = moves.count(m.id) ? moves[m.id] : nullptr;
            if (!r) continue;
            move_power += r->power != m.power;
            move_acc += r->accuracy != m.accuracy && !(r->accuracy == 101 && m.accuracy == 101);
            move_type += r->type != m.type;
        }
        std::cout << "especies de la ROM " << rom_catalog.base_species << ": " << retype << " con otros tipos en Gen IX (" << fairy
                  << " ahora Hada: " << fairy_list << "...), " << bst << " con BST distinto\n";
        std::cout << "movimientos de la ROM " << rom_catalog.moves.size() << ": potencia distinta " << move_power << ", precisión " << move_acc
                  << ", tipo " << move_type << '\n';
        return 0;
    }
    if (cmd == "info") {
        std::cout << "codigo " << rom.game_code() << " tamano " << rom.size() << " archivos " << rom.file_count() << '\n';
        for (const auto& [a, b] : rom.free_space()) std::printf("libre 0x%08llX-0x%08llX (%llu KiB)\n", (unsigned long long)a, (unsigned long long)b, (unsigned long long)((b - a) / 1024));
        return 0;
    }
    if ((cmd == "find-text" && argc == 5) || (cmd == "text-poc" && argc == 8)) {
        const auto id = rom.file_id(argv[3]);
        Bytes data;
        Narc narc;
        if (!id || !rom.read_file(*id, data) || !narc.parse(data)) { std::cerr << "NARC no encontrado\n"; return 1; }
        if (cmd == "find-text") {
            for (std::size_t f = 0; f < narc.files.size(); ++f) {
                const auto strings = decode_gen5_text(narc.files[f]);
                for (std::size_t s = 0; s < strings.size(); ++s)
                    if (strings[s].find(argv[4]) != std::string::npos) std::cout << f << ':' << s << ' ' << strings[s] << '\n';
            }
            return 0;
        }
        const auto file = std::stoul(argv[4]), index = std::stoul(argv[5]);
        {
            // Comprobación: decodificar y recodificar sin cambios debe dar las mismas cadenas y, salvo el
            // relleno final, los mismos bytes cifrados.
            const auto& original = narc.files.at(file);
            std::cout << "cabecera:";
            for (std::size_t k = 0; k < 20 && k < original.size(); ++k) std::printf(" %02X", original[k]);
            std::cout << " (tamaño " << original.size() << ")\n";
            const auto again = encode_gen5_raw(decode_gen5_raw(original), original);
            std::size_t same = 0;
            while (same < again.size() && same < original.size() && again[same] == original[same]) ++same;
            std::cout << "recodificado: " << again.size() << " frente a " << original.size() << " bytes, iguales hasta " << same << '\n';
        }
        auto strings = decode_gen5_raw(narc.files.at(file));
        std::cout << "original:";
        for (auto c : strings.at(index)) std::printf(" %04X", c);
        std::cout << '\n';
        strings.at(index) = to_gen5_chars(argv[6]);
        if (!std::getenv("WL_POC_NOWAIT")) strings.at(index).insert(strings.at(index).end() - 1, {0xF000, 0xBE01, 0x0000});  // esperar a un botón
        if (const char* extra = std::getenv("WL_POC_APPEND")) for (int k = std::atoi(extra); k > 0; --k) strings.push_back(to_gen5_chars("-"));  // entradas añadidas
        narc.files[file] = encode_gen5_raw(strings, narc.files[file]);
        RomPatch patch(rom);
        if (!patch.replace_file(*id, narc.build(), error)) { std::cerr << error << '\n'; return 1; }
        const auto bytes = patch.serialize();
        std::ofstream(std::filesystem::u8path(argv[7]), std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        std::cout << "parche " << bytes.size() << " bytes, " << patch.ranges() << " rangos\n";
        return 0;
    }
    if (cmd == "generate" && argc >= 6) {
        // generate <rom> <edición> <semilla> <preset> [salida.g5rp] [config.json]
        Gen5Catalog catalog;
        if (!load_gen5_catalog(rom, catalog, error)) { std::cerr << error << '\n'; return 1; }
        std::cout << "catalogo " << catalog.hash << " especies " << catalog.base_species << " movimientos " << catalog.moves.size()
                  << " habilidades " << catalog.abilities.size() << " formas con datos propios " << catalog.forms.size()
                  << " OHKO " << catalog.ohko_moves.size() << '\n';
        for (const auto& note : catalog.notes) std::cout << "nota: " << note << '\n';
        wl::pokemon::RandomConfig config;
        wl::pokemon::apply_preset(config, argv[5]);
        if (argc >= 8) {
            std::ifstream in(std::filesystem::u8path(argv[7]), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), {});
            if (!wl::pokemon::import_random(text, config, error)) { std::cerr << "config: " << error << '\n'; return 1; }
        }
        config.edition = argv[3];
        config.seed = argv[4];
        if (std::getenv("WL_RAND_EXPANSION")) { config.expansion = true; config.generations = 0x1FF; }  // QA: generaciones I–IX
        if (argc < 8)
            for (const auto& f : wl::pokemon::fields)
                if (!catalog.supported.count(f.option)) config[f.option] = 0;
        if (std::getenv("WL_RAND_DEBUG")) {
            Narc p; Bytes b; rom.read_file(*rom.file_id("a/0/1/6"), b); p.parse(b);
            std::cout << "personal " << p.files.size() << '\n';
            for (std::size_t i = 1; i < p.files.size(); ++i) if (p.files[i].size() >= 76 && p.files[i][32] > 1) std::cout << i << ":" << int(p.files[i][32]) << "@" << u16(p.files[i], 28) << " ";
            std::cout << '\n';
        }
        for (const auto& e : wl::pokemon::validate(config)) { std::cerr << "config: " << e << '\n'; return 1; }
        const auto start = std::chrono::steady_clock::now();
        Gen5Result a, b;
        Bytes item_table, ability_table, palette_table;
        if (base && *base && config.expansion) {
            const auto read_side = [&](const char* suffix, Bytes& table) {
                auto path = std::filesystem::u8path(base);
                path += suffix;
                std::error_code ec;
                if (std::filesystem::exists(path, ec)) {
                    const auto data = read_text(path);
                    table.assign(data.begin(), data.end());
                    return !table.empty();
                }
                return !ec;
            };
            if (!read_side(".objetos", item_table) || !read_side(".habilidades", ability_table) ||
                !read_side(".paletas", palette_table)) {
                std::cerr << "No se pudo leer una tabla de habilidades, objetos o paletas de la expansión.\n";
                return 1;
            }
        }
        if (!randomize_gen5(rom, catalog, config, a, error, {}, item_table, ability_table, palette_table) ||
            !randomize_gen5(rom, catalog, config, b, error, {}, item_table, ability_table, palette_table)) {
            std::cerr << error << '\n';
            return 1;
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count() / 2;
        std::cout << "parche " << a.patch.size() << " bytes sha " << a.patch_sha256 << " en " << ms << " ms\n";
        if (a.patch != b.patch || a.manifest != b.manifest) { std::cerr << "La generación no fue determinista.\n"; return 1; }
        std::cout << "determinista SI\n";
        for (const auto& line : a.summary) std::cout << "  " << line << '\n';
        Gen5Scan scan;
        if (!scan_gen5(rom, a.patch, catalog, scan, error, expansion_ability_format(ability_table) == 2)) { std::cerr << error << '\n'; return 1; }
        std::cout << "scan OHKO nivel " << scan.ohko_learnset << " huevo " << scan.ohko_egg << " entrenadores " << scan.ohko_trainer
                  << " equipos fijos " << scan.ohko_facilities << " metronomo " << scan.metronome_learnset << '/'
                  << scan.metronome_egg << '/' << scan.metronome_trainer << '/' << scan.metronome_facilities
                  << " superguarda " << scan.wonder_guard << " huecos salvajes " << scan.wild_slots << " pokemon entrenador " << scan.trainer_mons << '\n';
        if (a.starters[0]) {
            std::array<int, 3> starters{a.starters[0], a.starters[1], a.starters[2]};
            std::sort(starters.begin(), starters.end());
            std::sort(scan.first_rival.begin(), scan.first_rival.end());
            if (starters != scan.first_rival) {
                std::cerr << "El primer rival no conserva las variantes de iniciales.\n";
                return 1;
            }
            if (std::getenv("WL_RAND_DEBUG"))
                std::cout << "iniciales (orden de caja): " << a.starters[0] << ' ' << a.starters[1] << ' ' << a.starters[2] << '\n';
        }
        if (scan.ohko_learnset || scan.ohko_egg || scan.ohko_trainer || scan.ohko_facilities ||
            scan.metronome_learnset || scan.metronome_egg || scan.metronome_trainer || scan.metronome_facilities ||
            (config[wl::pokemon::Option::Abilities] && config[wl::pokemon::Option::WonderGuard] && scan.wonder_guard)) {
            std::cerr << "El parche conserva movimientos o habilidades vetados.\n";
            return 1;
        }
        if (argc >= 7) {
            std::ofstream(std::filesystem::u8path(argv[6]), std::ios::binary).write(reinterpret_cast<const char*>(a.patch.data()), static_cast<std::streamsize>(a.patch.size()));
            std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".json"), std::ios::binary) << a.manifest;
        }
        return 0;
    }
    std::cerr << "orden desconocida\n";
    return 2;
}
