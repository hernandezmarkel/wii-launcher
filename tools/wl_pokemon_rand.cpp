// Herramienta local de diagnóstico del randomizador. Lee la ROM del usuario; nada de lo que imprime o
// escribe se versiona. Uso:
//   wl_pokemon_rand info <rom>                       código, tamaño, espacio libre
//   wl_pokemon_rand find-text <rom> <narc> <texto>  busca una cadena en un NARC de textos
//   wl_pokemon_rand text-poc <rom> <narc> <archivo> <índice> <texto> <salida.g5rp>
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/boundless_anim.h"
#include "wl/pokemon/rand/catalog.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/expansion_delta.h"
#include "wl/pokemon/rand/expansion_package.h"
#include "wl/update.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"
#include "wl/pokemon/rand/run_migration.h"
#include "wl/pokemon/rand/run_recipe.h"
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

static int boundless_anim_package(int argc, char** argv) {
    const auto usage = [] {
        std::cerr << "uso: wl_pokemon_rand boundless-anim-package --boundless <rom> "
                     "--edition negra2|blanca2 --narc-in <entrada> --narc-out <salida>\n";
        return 2;
    };
    if (argc != 10) return usage();
    std::map<std::string_view, std::string_view> options;
    for (int i = 2; i < argc; i += 2) {
        const std::string_view key = argv[i], value = argv[i + 1];
        if (value.empty() || value.substr(0, 2) == "--" ||
            (key != "--boundless" && key != "--edition" && key != "--narc-in" && key != "--narc-out") ||
            !options.emplace(key, value).second) return usage();
    }

    const auto edition_name = options.at("--edition");
    if (edition_name != "negra2" && edition_name != "blanca2") return usage();
    const auto edition = edition_name == "negra2" ? BoundlessAnimEdition::Negra2 : BoundlessAnimEdition::Blanca2;
    const auto destination = std::filesystem::u8path(options.at("--narc-out"));
    std::error_code ec;
    const auto status = std::filesystem::symlink_status(destination, ec);
    if (status.type() != std::filesystem::file_type::not_found) {
        std::cerr << "Se necesita una ruta de salida nueva y accesible.\n";
        return 1;
    }

    BoundlessAnimPackage package;
    std::string error;
    if (!load_boundless_anim_package(std::filesystem::u8path(options.at("--boundless")),
                                     std::filesystem::u8path(options.at("--narc-in")), edition, package, error)) {
        std::cerr << error << '\n';
        return 1;
    }
    std::ofstream out(destination, std::ios::binary);
    if (!out) {
        std::cerr << "No se pudo abrir el NARC de salida.\n";
        return 1;
    }
    out.write(reinterpret_cast<const char*>(package.narc.data()),
              static_cast<std::streamsize>(package.narc.size()));
    out.close();
    if (!out) {
        std::filesystem::remove(destination, ec);
        std::cerr << "No se pudo escribir el NARC de salida.\n";
        return 1;
    }
    for (const auto id : package.hybrids_without_wrapper)
        std::cerr << "Movimiento " << id << " sin envoltorio híbrido válido. Se conserva el donante.\n";
    std::cout << "Paquete de animaciones generado.\n";
    return 0;
}

// boundless-anim-patch <rom destino> <ROM Boundless> <entrada.g5rp> <salida.g5rp>
// Añade a un parche ya preparado el a/0/6/5 con el módulo y los B2MA de Boundless v1.0.4.
static int boundless_anim_patch(int argc, char** argv) {
    using namespace wl::pokemon::rand;
    if (argc != 6) {
        std::cerr << "uso: wl_pokemon_rand boundless-anim-patch <rom> <boundless> <entrada.g5rp> <salida.g5rp>\n";
        return 2;
    }
    const auto destination = std::filesystem::u8path(argv[5]);
    std::error_code ec;
    if (std::filesystem::symlink_status(destination, ec).type() != std::filesystem::file_type::not_found) {
        std::cerr << "Se necesita una ruta de salida nueva y accesible.\n";
        return 1;
    }
    std::string error;
    std::ifstream in(std::filesystem::u8path(argv[4]), std::ios::binary);
    const Bytes patch((std::istreambuf_iterator<char>(in)), {});
    NdsRom target, source;
    Bytes output;
    if (patch.empty() || !verify_boundless_rom(std::filesystem::u8path(argv[3]), error) ||
        !target.open(std::filesystem::u8path(argv[2]), error) || !target.apply_patch(patch, error) ||
        !source.open(std::filesystem::u8path(argv[3]), error) || !add_boundless_animations(target, source, output, error)) {
        std::cerr << (error.empty() ? "No se pudo leer el parche de entrada." : error) << '\n';
        return 1;
    }
    std::ofstream out(destination, std::ios::binary);
    out.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
    out.close();
    if (!out) { std::filesystem::remove(destination, ec); std::cerr << "No se pudo escribir la salida.\n"; return 1; }
    std::cout << "Parche con animaciones generado.\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 2 && std::string_view(argv[1]) == "boundless-anim-patch")
        return boundless_anim_patch(argc, argv);
    if (argc >= 2 && std::string_view(argv[1]) == "boundless-anim-package")
        return boundless_anim_package(argc, argv);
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
    // boundless-install <rom española> <Boundless.nds> <identidades> <iconos> <directorio-de-edición>
    if (cmd == "boundless-install" && argc == 7) {
        std::ifstream identities(std::filesystem::u8path(argv[4]), std::ios::binary);
        std::ifstream icons(std::filesystem::u8path(argv[5]), std::ios::binary);
        if (!identities || !icons) {
            std::cerr << "No se pudieron leer los manifiestos de Boundless.\n";
            return 1;
        }
        error = install_boundless_expansion(std::filesystem::u8path(argv[2]), std::filesystem::u8path(argv[3]),
                                            std::filesystem::u8path(argv[6]), identities, icons);
        if (!error.empty()) {
            std::cerr << error << '\n';
            return 1;
        }
        return 0;
    }
    // migrate-items <rom> <parche instalado> <candidato G5IT v4> <directorio nuevo>
    // activate-items <rom> <parche activo> <candidato G5IT v4/v5>
    // widen-items <rom> <parche G5IT v3/v4> <directorio nuevo>: convierte a G5IT v5 (Gen5 107) sin mover objetos
    if (cmd == "activate-items" && argc == 5) {
        const auto result = activate_expansion_items(std::filesystem::u8path(argv[2]), std::filesystem::u8path(argv[3]),
                                                    std::filesystem::u8path(argv[4]));
        if (result.empty()) return 0;
        std::cerr << result << '\n';
        return 1;
    }
    // append-medicines <rom> <parche 136> <csv PokeAPI> <iconos 4bpp> <directorio nuevo> [--qa-shop]
    const bool medicines = cmd == "append-medicines" && (argc == 7 || (argc == 8 && std::string(argv[7]) == "--qa-shop"));
    const bool widen = cmd == "widen-items" && argc == 5;
    const bool qa_alias = cmd == "qa-alias-items" && argc >= 7;
    // append-booster <rom> <parche G5IT v5> <directorio nuevo> <ID> <icono 4bpp>: Energía Potenciadora (Gen5 108)
    const bool booster = cmd == "append-booster" && argc == 7;
    // append-candies <rom> <parche G5IT v5> <directorio nuevo> <primer ID> [--qa-shop]: Caramelos Exp. XS–XL
    // en IDs consecutivos (Gen5 109)
    const bool candies = cmd == "append-candies" && (argc == 6 || (argc == 7 && std::string(argv[6]) == "--qa-shop"));
    // append-mochis <rom> <parche G5IT v4/v5> <directorio nuevo> <primer ID> [--qa-shop]: los seis mochis de
    // estadística en IDs consecutivos, como vitaminas sin el tope de 100 (sin runtime nuevo)
    const bool mochis = cmd == "append-mochis" && (argc == 6 || (argc == 7 && std::string(argv[6]) == "--qa-shop"));
    // append-fresh-start <rom> <parche G5IT v5> <directorio nuevo> <ID> [--qa-shop]: Mochi Reinicio (Gen5 110)
    const bool fresh = cmd == "append-fresh-start" && (argc == 6 || (argc == 7 && std::string(argv[6]) == "--qa-shop"));
    // append-held <rom> <parche G5IT v5> <directorio nuevo> <primer ID> [--qa-shop]: Bola de Nieve, Musgo Brillante,
    // Seguro Debilidad, Baya Biglia, Baya Maranga, Pluma Feérica y Baya Lupu en IDs consecutivos (Gen5 111)
    const bool held = cmd == "append-held" && (argc == 6 || (argc == 7 && std::string(argv[6]) == "--qa-shop"));
    // append-terrain-seeds <rom> <parche G5IT v5> <directorio nuevo> <primer ID> <directorio de iconos 4bpp>
    const bool seeds = cmd == "append-terrain-seeds" && argc == 7;
    // append-safety-goggles <rom> <parche G5IT v5> <directorio nuevo> <ID> <directorio de iconos 4bpp> (Gen5 113)
    const bool goggles = cmd == "append-safety-goggles" && argc == 7;
    // append-competitive <rom> <parche G5IT v5> <directorio nuevo> <ID> <directorio de iconos 4bpp> <identidad>:
    // un objeto competitivo de la fase 5 (assault-vest: Gen5 114; heavy-duty-boots: Gen5 115)
    const bool competitive = cmd == "append-competitive" && argc == 8;
    // append-evolution <rom> <parche G5IT v5> <directorio nuevo> <primer ID> <directorio de iconos 4bpp>: los 17
    // objetos evolutivos cuya especie ya está en la expansión (fase 5), con su entrada en la tabla de evoluciones.
    const bool evolution = cmd == "append-evolution" && argc == 7;
    // append-gold-cap <rom> <parche G5IT v5> <directorio nuevo> <ID> <directorio de iconos 4bpp>: Chapa Dorada (Gen5 130)
    const bool gold_cap = cmd == "append-gold-cap" && argc == 7;
    // append-fossils <rom> <parche G5IT v5> <directorio nuevo> <primer ID> <directorio de iconos 4bpp>: Fósil Mandíbula,
    // Fósil Aleta y los cuatro fósiles de Galar, restaurables en el Museo de Ciudad Gres (sin runtime nuevo).
    const bool fossils = cmd == "append-fossils" && argc == 7;
    // append-beast-ball <rom> <parche G5IT v5> <directorio nuevo> <ID> <directorio de iconos 4bpp>: Ente Ball (Gen5 131)
    const bool beast_ball = cmd == "append-beast-ball" && argc == 7;
    // append-nectars <rom> <parche G5IT v5> <directorio nuevo> <primer ID> <directorio de iconos 4bpp>
    const bool nectars = cmd == "append-nectars" && argc == 7;
    // append-galarica <rom> <parche G5IT v5> <directorio nuevo> <primer ID> <directorio de iconos 4bpp>
    const bool galarica = cmd == "append-galarica" && argc == 7;
    // append-dex-measurements <rom> <parche> <directorio nuevo> <CSV de medidas verificadas>
    const bool dex_measurements = cmd == "append-dex-measurements" && argc == 6;
    const bool alcremie_forms = cmd == "append-alcremie-forms" && argc == 6;
    const bool sweets = cmd == "append-sweets" && argc == 6;
    // fix-story-items <rom> <paquete> <directorio nuevo>: devuelve el Mapa, el Zahorí, etc. a la historia.
    const bool story = cmd == "fix-story-items" && argc == 5;
    if ((cmd == "migrate-items" && argc == 6) || medicines || widen || qa_alias || booster || candies || mochis ||
        fresh || held || seeds || goggles || competitive || evolution || gold_cap || fossils || beast_ball || nectars ||
        galarica || dex_measurements || alcremie_forms || sweets || story) {
        namespace fs = std::filesystem;
        const auto source = fs::u8path(argv[2]);
        const auto previous = fs::u8path(argv[3]);
        const auto root = fs::u8path(argv[medicines ? 6 : cmd == "migrate-items" ? 5 : 4]);
        const auto sidecar = [](fs::path path, const char* extension) { path += extension; return path; };
        const auto read_bytes = [&](const fs::path& path) {
            const auto payload = read_text(path);
            return Bytes(payload.begin(), payload.end());
        };
        auto palettes = read_bytes(sidecar(previous, ".paletas"));
        const auto abilities = read_bytes(sidecar(previous, ".habilidades"));
        const auto original = read_bytes(previous);
        NdsRom installed;
        Bytes patch, items;
        if (palettes.empty() || abilities.empty() ||
            (wl::pokemon::is_boundless_generation(previous.parent_path().filename().u8string()) &&
             !verify_boundless_generation(previous, original))) {
            std::cerr << "El conjunto anterior falta o está dañado.\n";
            return 1;
        }
        if (!installed.open(source, error) || !installed.apply_patch(original, error)) {
            std::cerr << error << '\n';
            return 1;
        }
        const auto old_items = read_bytes(sidecar(previous, ".objetos"));
        bool prepared;
        if (story) {
            NdsRom vanilla;
            prepared = vanilla.open(source, error) &&
                       relocate_story_item_stones(installed, vanilla, old_items, patch, items, error);
        } else if (booster) {
            // Nombre de PokéAPI (1696, español). La descripción abrevia la oficial para caber en tres líneas.
            // Donante: Piedra Eterna (229), sin efectos en combate; el efecto lo aplica gen5. Precio 0: no se vende.
            AliasItem energy{std::atoi(argv[5]), 229, 0, "E. Potenciadora",  // el nombre admite 16 caracteres
                             "Tanque lleno de energía. Potencia a un Pokémon con Paleosíntesis o Carga Cuark.",
                             std::string(argv[6]) == "-" ? Bytes{} : read_bytes(fs::u8path(argv[6])), -1, kAliasBoosterEnergy};
            prepared = append_alias_items(installed, old_items, {energy}, false, patch, items, error);
        } else if (candies) {
            // Un único sistema: el tamaño fija los puntos (gen5). Donante Caramelo Raro, con su icono por ahora.
            // Precios provisionales; sin tienda salvo en la QA.
            constexpr const char* sizes[kExpCandySizes] = {"XS", "S", "M", "L", "XL"};
            constexpr const char* points[kExpCandySizes] = {"100", "800", "3000", "10.000", "30.000"};
            constexpr int prices[kExpCandySizes] = {20, 240, 1000, 3000, 10000};
            std::vector<AliasItem> list;
            for (int s = 0; s < kExpCandySizes; ++s)
                list.push_back({std::atoi(argv[5]) + s, kRareCandy, prices[s], std::string("Caramelo Exp. ") + sizes[s],
                                std::string("Caramelo cargado de energía. Da ") + points[s] +
                                    " puntos de experiencia a un Pokémon.",
                                {}, -1, kAliasExpCandy + s});
            prepared = append_alias_items(installed, old_items, list, argc == 7, patch, items, error);
        } else if (mochis) {
            // Nombres de PokéAPI (2112–2117, español); descripción abreviada a tres líneas. Donantes: las vitaminas
            // de la misma estadística, con +10 puntos de base, su amistad y el bit sin límite de 100: el tope es
            // el nativo de Gen V (255 por estadística, 510 en total), no el de 252 de Gen IX. Precios provisionales.
            struct Mochi { const char* name; int donor; const char* stat; };
            constexpr Mochi list[] = {{"Mochi Vigor", 45, "los PS"},
                                      {"Mochi Músculo", 46, "el Ataque"},
                                      {"Mochi Aguante", 47, "la Defensa"},
                                      {"Mochi Intelecto", 49, "el Ataque Especial"},
                                      {"Mochi Mente", 52, "la Defensa Especial"},
                                      {"Mochi Ímpetu", 48, "la Velocidad"}};
            std::vector<AliasItem> aliases;
            for (std::size_t m = 0; m < std::size(list); ++m) {
                AliasItem item{std::atoi(argv[5]) + static_cast<int>(m), list[m].donor, 9800, list[m].name,
                               std::string("Mochi hecho con bayas. Aumenta ") + list[m].stat +
                                   " de base de un Pokémon."};
                item.row_bits = {{kItemRowNoEvLimit, kItemNoEvLimitBit}};
                aliases.push_back(std::move(item));
            }
            prepared = append_alias_items(installed, old_items, aliases, argc == 7, patch, items, error);
        } else if (fresh) {
            // Nombre de PokéAPI (2118, español). Donante Más PS (45): bolsillo, uso en la lista del equipo e icono
            // provisional; el efecto entero lo aplica gen5. Precio provisional.
            AliasItem item{std::atoi(argv[5]), 45, 9800, "Mochi Reinicio",
                           "Mochi hecho con bayas. Restablece todos los puntos de base de un Pokémon.", {}, -1,
                           kAliasFreshStart};
            prepared = append_alias_items(installed, old_items, {item}, argc == 7, patch, items, error);
        } else if (held) {
            // Nombres españoles de PokéAPI (689, 688, 682, 724, 725, 2105) y de la Baya Lupu (2278, sin traducción
            // en la fuente: nombre del juego de origen). Descripciones abreviadas a tres líneas. Iconos y precios de
            // los donantes, provisionales. El efecto lo aplica gen5 sobre los manejadores del donante.
            const int first = std::atoi(argv[5]);
            std::vector<AliasItem> list = {
                {first, kCellBattery, 200, "Bola de Nieve",
                 "Si lo alcanza un ataque de tipo Hielo, sube su Ataque. Se gasta al usarse."},
                {first + 1, kCellBattery, 200, "Musgo Brillante",
                 "Si lo alcanza un ataque de tipo Agua, sube su Def. Esp. Se gasta al usarse."},
                {first + 2, kCellBattery, 200, "Seguro Debilidad",
                 "Si recibe un ataque supereficaz, sube mucho su Ataque y su Ataque Especial."},
                {first + 3, kJabocaBerry, 200, "Baya Biglia",
                 "Si la lleva un Pokémon, aumenta su Defensa tras recibir un ataque físico."},
                {first + 4, kRowapBerry, 200, "Baya Maranga",
                 "Si la lleva un Pokémon, aumenta su Def. Esp. tras recibir un ataque especial."},
                {first + 5, 251, 1000, "Pluma Feérica",
                 "Pluma que potencia los movimientos de tipo Hada. Debe llevarla un Pokémon."},
                // Descripción española oficial de Leyendas Pokémon: Arceus (PokéAPI 2278). El juego de origen no
                // da amistad ni otro efecto; el donante, la Baya Zanama, repone 10 PP de un movimiento elegido.
                {first + 6, 154, 200, "Baya Lupu", "Restablece PP a un Pokémon si se le da de comer."}};
            list[0].held_kind = kHeldSnowball;
            list[1].held_kind = kHeldLuminousMoss;
            list[2].held_kind = kHeldWeaknessPolicy;
            list[3].held_kind = kHeldKeeBerry;
            list[4].held_kind = kHeldMarangaBerry;
            list[5].battle_type = 18 + 1;  // Hada
            prepared = append_alias_items(installed, old_items, list, argc == 7, patch, items, error);
        } else if (goggles) {
            // Texto oficial español de Espada y Escudo, Diamante Brillante y Leyendas: Arceus (PokéAPI 690) sin
            // «lanzado por los rivales», para caber en las tres líneas de la bolsa de combate, como Rokikos. El de
            // Escarlata y Púrpura es aún más largo. Icono nativo de Boundless.
            auto graphic = read_bytes(fs::u8path(argv[6]) / "safety-goggles.4bpp");
            if (graphic.size() != 544) {
                std::cerr << "Falta el icono nativo (544 bytes) de Gafa Protectora.\n";
                return 1;
            }
            AliasItem item{std::atoi(argv[5]), 229, 0, "Gafa Protectora",
                           "Gafa que protege de los efectos adversos del clima y del polvo.",
                           std::move(graphic)};
            item.held_kind = kHeldSafetyGoggles;
            std::vector<AliasItem> aliases;
            aliases.push_back(std::move(item));
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (competitive) {
            // Nombre y texto oficiales españoles de PokéAPI (fijado en de6760be), abreviados a las tres líneas de
            // la bolsa de combate. Icono nativo de Boundless si lo tiene; si no, el del donante, provisional.
            struct Competitive { const char* canonical; int donor; int kind; const char* name; const char* text; };
            static const Competitive list[] = {
                // 683, Escarlata y Púrpura: «Chaleco que aumenta la Defensa Especial del Pokémon que lo lleva, pero
                // le impide usar movimientos de estado».
                {"assault-vest", kEviolite, kHeldAssaultVest, "Chaleco Asalto",
                 "Aumenta la Def. Esp. del portador, pero le impide usar movimientos de estado."},
                // 1178, Espada y Escudo: «Anula los efectos de aquello que se coloca a los pies del Pokémon para
                // obstaculizarlo, como las trampas». Donante Piedra Eterna, sin efectos en combate.
                {"heavy-duty-boots", 229, kHeldHeavyDutyBoots, "Botas Gruesas",
                 "Anulan los efectos de las trampas que se colocan a los pies de su portador."},
                // 1701, Escarlata y Púrpura: «Capa con capucha que engaña al rival. Oculta a quien la lleve y lo
                // protege de los efectos secundarios de los movimientos de sus rivales». Donante Piedra Eterna.
                {"covert-cloak", 229, kHeldCovertCloak, "Capa Furtiva",
                 "Protege al portador de los efectos secundarios de los movimientos rivales."},
                // 1698, Escarlata y Púrpura: «Amuleto que protege al Pokémon que lo lleva. Impide que los movimientos
                // o habilidades de otros Pokémon reduzcan las características del Pokémon que lo lleva».
                {"clear-amulet", 229, kHeldClearAmulet, "Amuleto Puro",
                 "Impide que los movimientos o habilidades de otros Pokémon reduzcan sus características."},
                // 1699, Escarlata y Púrpura: «Si el rival aumenta sus características, permite al Pokémon que la lleva
                // imitarlo y aumentar las suyas también, pero solo una vez».
                {"mirror-herb", 229, kHeldMirrorHerb, "Hierba Copia",
                 "Si el rival aumenta sus características, el portador lo imita una vez."},
                // 1702, Escarlata y Púrpura: «Un dado que siempre cae favorablemente. Los movimientos de ataque múltiple
                // de quien lo lleve golpearán más veces».
                {"loaded-dice", 229, kHeldLoadedDice, "Dado Trucado",
                 "Los movimientos de ataque múltiple del portador golpean más veces."},
                // 1700, Escarlata y Púrpura: «Guante protector que aumenta la potencia de los movimientos con los puños del
                // Pokémon que lo lleve y evita que hagan contacto directo con el rival». Donante Cinta Fuerte (266),
                // cuyo manejador de potencia sustituye el runtime.
                {"punching-glove", 266, kHeldPunchingGlove, "Guante de Boxeo",
                 "Aumenta la potencia de los puñetazos del portador y evita que hagan contacto."},
                // 1176, Escarlata y Púrpura: «Aumenta el Ataque Especial al emplear un movimiento que usa sonido».
                // Donante Piedra Eterna.
                {"throat-spray", 229, kHeldThroatSpray, "Espray Bucal",
                 "Aumenta el Ataque Especial al emplear un movimiento que usa sonido. Se consume."},
                // 897, Escarlata y Púrpura: «Protege al Pokémon de los efectos que le produciría el contacto directo
                // en combate». Donante Piedra Eterna.
                {"protective-pads", 229, kHeldProtectivePads, "Paracontacto",
                 "Protege al portador de los efectos que le produciría el contacto directo."},
                // 1180, Escarlata y Púrpura: «Si lo lleva un Pokémon, reduce su Velocidad cuando se usa Espacio Raro».
                // Donante Piedra Eterna.
                {"room-service", 229, kHeldRoomService, "Servicio Raro",
                 "Si lo lleva un Pokémon, reduce su Velocidad cuando se usa Espacio Raro. Se consume."},
                // 1179, Escarlata y Púrpura: «Aumenta mucho la Velocidad cuando el Pokémon yerra el movimiento debido
                // a la precisión». Donante Piedra Eterna.
                {"blunder-policy", 229, kHeldBlunderPolicy, "Seguro Fallo",
                 "Aumenta mucho la Velocidad si el portador falla un ataque. Se consume."},
                // 883, Espada y Escudo: «Aumenta la Velocidad del portador si se siente intimidado». Donante
                // Piedra Eterna.
                {"adrenaline-orb", 229, kHeldAdrenalineOrb, "Nerviosfera",
                 "Aumenta la Velocidad del portador si se siente intimidado. Se consume."},
                // 896, Espada y Escudo: «Al llevarlo, prolonga la duración de los campos creados por el Pokémon
                // en el terreno de combate mediante movimientos o su habilidad». Donante Piedra Eterna.
                {"terrain-extender", 229, kHeldTerrainExtender, "Cubresuelos",
                 "Prolonga la duración de los campos que crea el portador."},
                // 723, Escarlata y Púrpura: «Si la lleva un Pokémon, debilita un ataque supereficaz de tipo Hada que
                // reciba». Donante Baya Caoca (184), cuyo tipo cambia el runtime.
                {"roseli-berry", 184, kHeldRoseliBerry, "Baya Hibis",
                 "Si la lleva un Pokémon, debilita un ataque supereficaz de tipo Hada que reciba."},
                // 1181, Escarlata y Púrpura: «El portador se vuelve invulnerable a los efectos de la lluvia y del
                // sol». Donante Piedra Eterna.
                {"utility-umbrella", 229, kHeldUtilityUmbrella, "Parasol Multiuso",
                 "El portador se vuelve invulnerable a los efectos de la lluvia y del sol."},
                // 1697, Escarlata y Púrpura: «Un escudo muy bonito de aspecto singular. Impide que otros Pokémon
                // cambien la habilidad del Pokémon que lo lleva». Donante Piedra Eterna.
                {"ability-shield", 229, kHeldAbilityShield, "Escudo Habilidad",
                 "Impide que otros Pokémon cambien la habilidad del Pokémon que lo lleva."},
                {"eject-pack", 229, kHeldEjectPack, "Mochila Escape",
                 "Si bajan sus características, el portador es sustituido por otro Pokémon del equipo."},
                {"rusted-sword", 229, kHeldRustedSword, "Espada Oxidada",
                 "Si la lleva Zacian, adopta en combate su forma Espada Suprema."},
                {"rusted-shield", 229, kHeldRustedShield, "Escudo Oxidado",
                 "Si lo lleva Zamazenta, adopta en combate su forma Escudo Supremo."},
                {"wellspring-mask", 229, kHeldWellspringMask, "Máscara Fuente",
                 "Si la lleva Ogerpon, adopta su forma Fuente y aumenta la potencia de sus movimientos."},
                {"hearthflame-mask", 229, kHeldHearthflameMask, "Máscara Horno",
                 "Si la lleva Ogerpon, adopta su forma Horno y aumenta la potencia de sus movimientos."},
                {"cornerstone-mask", 229, kHeldCornerstoneMask, "Máscara Cimiento",
                 "Si la lleva Ogerpon, adopta su forma Cimiento y aumenta la potencia de sus movimientos."},
            };
            const std::string wanted = argv[7];
            const auto found = std::find_if(std::begin(list), std::end(list),
                                            [&](const Competitive& c) { return wanted == c.canonical; });
            if (found == std::end(list)) {
                std::cerr << "Objeto competitivo desconocido: " << wanted << '\n';
                return 1;
            }
            const auto icon = fs::u8path(argv[6]) / (wanted + ".4bpp");
            auto graphic = fs::exists(icon) ? read_bytes(icon) : Bytes{};
            const bool needs_icon = found->kind >= kHeldEjectPack;
            if ((!graphic.empty() || needs_icon) && graphic.size() != 544) {
                std::cerr << "Se requiere el icono local en 4bpp de " << found->name << " (544 bytes).\n";
                return 1;
            }
            AliasItem item{std::atoi(argv[5]), found->donor, 0, found->name, found->text, std::move(graphic)};
            item.held_kind = found->kind;
            std::vector<AliasItem> aliases;
            aliases.push_back(std::move(item));
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (gold_cap) {
            // Nombre y texto oficiales españoles de PokéAPI (837), el texto abreviado a la bolsa de combate. Donante Más PS
            // (45): bolsillo y uso en la lista del equipo; el efecto entero lo aplica gen5. Icono nativo de
            // Boundless. Precio 0: no se vende.
            auto graphic = read_bytes(fs::u8path(argv[6]) / "gold-bottle-cap.4bpp");
            if (graphic.size() != 544) {
                std::cerr << "Falta el icono nativo (544 bytes) de la Chapa Dorada.\n";
                return 1;
            }
            AliasItem item{std::atoi(argv[5]), 45, 0, "Chapa Dorada",
                           "Bonita chapa dorada, menos común que la plateada. Hay gente que las aprecia mucho.",
                           std::move(graphic), -1, kAliasGoldBottleCap};
            std::vector<AliasItem> aliases;
            aliases.push_back(std::move(item));
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (beast_ball) {
            // Nombre y texto oficiales españoles de PokéAPI (887). Donante Poké Ball (4): bolsillo, lanzamiento y
            // registro como Poké Ball; gen5 cambia el multiplicador de captura. Boundless no tiene su icono: si
            // falta beast-ball.4bpp, usa el del donante (provisional). Precio 0: no se vende.
            const auto icon = fs::u8path(argv[6]) / "beast-ball.4bpp";
            auto graphic = fs::exists(icon) ? read_bytes(icon) : Bytes{};
            if (!graphic.empty() && graphic.size() != 544) {
                std::cerr << "El icono de la Ente Ball no mide 544 bytes.\n";
                return 1;
            }
            AliasItem item{std::atoi(argv[5]), kPokeBall, 0, "Ente Ball",
                           "Poké Ball algo distinta a las demás con la que resulta difícil capturar Pokémon.",
                           std::move(graphic), -1, kAliasBeastBall};
            std::vector<AliasItem> aliases;
            aliases.push_back(std::move(item));
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (nectars) {
            struct Nectar { const char* canonical; const char* name; const char* style; };
            constexpr Nectar list[] = {
                {"red-nectar", "Néctar Rojo", "Flamenco"},
                {"yellow-nectar", "Néctar Amarillo", "Animado"},
                {"pink-nectar", "Néctar Rosa", "Plácido"},
                {"purple-nectar", "Néctar Violeta", "Refinado"},
            };
            const int first = std::atoi(argv[5]);
            std::vector<AliasItem> aliases;
            for (int i = 0; i < kNectarCount; ++i) {
                const auto& nectar = list[i];
                auto graphic = read_bytes(fs::u8path(argv[6]) / (std::string(nectar.canonical) + ".4bpp"));
                if (graphic.size() != 544) {
                    std::cerr << "Falta el icono nativo (544 bytes) de " << nectar.name << ".\n";
                    return 1;
                }
                aliases.push_back({first + i, kRareCandy, 0, nectar.name,
                                   std::string("Cambia el estilo de Oricorio al estilo ") + nectar.style + ".",
                                   std::move(graphic), -1, kAliasNectar + i});
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (galarica) {
            constexpr std::array canonical{"galarica-cuff", "galarica-wreath"};
            constexpr std::array name{"Brazal Galanuez", "Corona Galanuez"};
            constexpr std::array description{
                "Brazal de Galanuez que hace evolucionar a Slowpoke de Galar en Slowbro.",
                "Corona de Galanuez que hace evolucionar a Slowpoke de Galar en Slowking.",
            };
            const int first = std::atoi(argv[5]);
            std::vector<AliasItem> aliases;
            for (int i = 0; i < kGalaricaCount; ++i) {
                auto graphic = read_bytes(fs::u8path(argv[6]) / (std::string(canonical[i]) + ".4bpp"));
                if (graphic.size() != 544) {
                    std::cerr << "Falta el icono nativo (544 bytes) de " << name[i] << ".\n";
                    return 1;
                }
                aliases.push_back({first + i, kGalaricaDonor, 0, name[i], description[i],
                                   std::move(graphic), -1, kAliasGalarica + i});
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (fossils) {
            // Nombres y textos oficiales españoles de PokéAPI (729, 730, 1163–1166); los de Galar sin «Su apariencia
            // sigue siendo una incógnita», que no cabe en la bolsa de combate. Donante Fósil Hélix (101): bolsillo y
            // sin uso. Iconos nativos de Boundless si los hay; si no, el del donante, provisional. Precio 0: no se
            // venden. Restauración como en Espada y Escudo para los de Galar: Ornitofósil o Ictiofósil (arriba) con
            // Dracofósil o Plesiofósil (abajo).
            const int first = std::atoi(argv[5]);
            const int bird = first + 2, fish = first + 3, drake = first + 4, dino = first + 5;
            struct Fossil { const char* canonical; const char* name; const char* text; std::vector<std::pair<int, int>> revival; };
            const std::vector<Fossil> list = {
                {"jaw-fossil", "Fósil Mandíbula", "Fósil de un Pokémon prehistórico terrestre. Parece parte de una enorme mandíbula.",
                 {{0, 696}}},  // Tyrunt
                {"sail-fossil", "Fósil Aleta", "Fósil de un Pokémon prehistórico terrestre. Parece la impresión de una aleta.",
                 {{0, 698}}},  // Amaura
                {"fossilized-bird", "Ornitofósil", "Parte del fósil de un Pokémon prehistórico que surcaba los cielos.",
                 {{drake, 880}, {dino, 881}}},  // Dracozolt, Arctozolt
                {"fossilized-fish", "Ictiofósil", "Parte del fósil de un Pokémon prehistórico que habitaba en el mar.",
                 {{drake, 882}, {dino, 883}}},  // Dracovish, Arctovish
                {"fossilized-drake", "Dracofósil", "Parte del fósil de un Pokémon prehistórico que habitaba en tierra firme.", {}},
                {"fossilized-dino", "Plesiofósil", "Parte del fósil de un Pokémon prehistórico que habitaba en el mar.", {}},
            };
            int id = first;
            std::vector<AliasItem> aliases;
            for (const auto& f : list) {
                const auto icon = fs::u8path(argv[6]) / (std::string(f.canonical) + ".4bpp");
                auto graphic = fs::exists(icon) ? read_bytes(icon) : Bytes{};
                if (!graphic.empty() && graphic.size() != 544) {
                    std::cerr << "El icono de " << f.name << " no mide 544 bytes.\n";
                    return 1;
                }
                AliasItem item{id++, 101, 0, f.name, f.text, std::move(graphic)};
                item.fossil = f.revival;
                aliases.push_back(std::move(item));
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (evolution) {
            // Nombres oficiales españoles de PokéAPI (fijado en de6760be); «Arm. Auspiciosa» y «Distintivo Líder»
            // abrevian los oficiales a 16 caracteres. Textos oficiales abreviados a las tres líneas de la bolsa.
            // Donantes: la Piedra Fuego (82) para los que se usan, que trae el uso de evolución de la bolsa; el
            // Mejora (252), sin efecto en combate, para los que se llevan equipados. Precio 0: no se venden.
            // Iconos nativos de Boundless donde los hay; si no, el del donante, provisional.
            constexpr int kFireStone = 82, kUpGrade = 252, kUse = 8, kTradeHeld = 6, kHeldDay = 19, kHeldNight = 20;
            struct Evolutive {
                const char* canonical; int donor; const char* name; const char* text;
                std::vector<ItemEvolution> evolutions;
            };
            const auto use = [](int from, int to, bool replace = true) { return ItemEvolution{from, to, kUse, replace}; };
            const std::vector<Evolutive> list = {
                // 885. Crabrawler y Cetoddle; Eevee no tiene hueco libre (siete evoluciones) y la Vulpix de Alola
                // y el Darumaka de Galar son formas, todavía no.
                {"ice-stone", kFireStone, "Piedra Hielo",
                 "Piedra que hace evolucionar a ciertos Pokémon. Tiene motivos de cristales de hielo.",
                 {use(739, 740), use(974, 975)}},
                {"tart-apple", kFireStone, "Manzana Ácida",  // 1175, Applin → Flapple
                 "Manzana muy ácida que hace evolucionar a cierta especie de Pokémon.", {use(840, 841)}},
                {"sweet-apple", kFireStone, "Manzana Dulce",  // 1174, Applin → Appletun
                 "Manzana muy dulce que hace evolucionar a cierta especie de Pokémon.", {use(840, 842)}},
                {"syrupy-apple", kFireStone, "Manzana Melosa",  // 2109, Applin → Dipplin
                 "Manzana muy melosa que hace evolucionar a cierta especie de Pokémon.", {use(840, 1011)}},
                // 1311 y 1312, Sinistea → Polteageist. Sin formas, las dos teteras dan la misma especie.
                {"cracked-pot", kFireStone, "Tetera Agrietada",
                 "Tetera agrietada que sirve un té exquisito. Hace evolucionar a cierto Pokémon.",
                 {use(854, 855)}},
                {"chipped-pot", kFireStone, "Tetera Rota",
                 "Tetera rota que sirve un té exquisito. Hace evolucionar a cierto Pokémon.",
                 {use(854, 855, false)}},
                // 2110 y 2111, Poltchageist → Sinistcha, igual que las teteras.
                {"unremarkable-teacup", kFireStone, "Cuenco Mediocre",
                 "Cuenco agrietado que mejora el sabor del té. Hace evolucionar a cierto Pokémon.",
                 {use(1012, 1013)}},
                {"masterpiece-teacup", kFireStone, "Cuenco Exquisito",
                 "Cuenco roto que mejora el sabor del té. Hace evolucionar a cierto Pokémon.",
                 {use(1012, 1013, false)}},
                {"black-augurite", kFireStone, "Mineral Negro",  // 2230, Scyther → Kleavor
                 "Piedra negra parecida al cristal, muy afilada. Le encanta a cierto Pokémon.",
                 {use(123, 900)}},
                {"peat-block", kFireStone, "Bloque de Turba",  // 2231, Ursaring → Ursaluna (sin la luna llena)
                 "Carbón parecido al lodo que sirve de combustible. Le encanta a cierto Pokémon.",
                 {use(217, 901)}},
                {"auspicious-armor", kFireStone, "Arm. Auspiciosa",  // 2045, Charcadet → Armarouge
                 "Armadura con sentimientos auspiciosos. Hace evolucionar a cierto Pokémon.",
                 {use(935, 936)}},
                {"malicious-armor", kFireStone, "Armadura Maldita",  // 1677, Charcadet → Ceruledge
                 "Armadura con sentimientos de rencor. Hace evolucionar a cierto Pokémon.",
                 {use(935, 937)}},
                {"metal-alloy", kFireStone, "Metal Compuesto",  // 2232, Duraludon → Archaludon
                 "Metal de distintas capas que hace evolucionar a cierta especie de Pokémon.", {use(884, 1018)}},
                // 2160. Como en Leyendas: Arceus, hace evolucionar a quien evoluciona por intercambio sin objeto,
                // además del intercambio: Kadabra, Machoke, Graveler, Haunter, Boldore, Gurdurr, Phantump y
                // Pumpkaboo.
                {"linking-cord", kFireStone, "Cordón Unión",
                 "Cordón que transmite una extraña sensación de conexión. Ciertos Pokémon lo adoran.",
                 {use(64, 65, false), use(67, 68, false), use(75, 76, false), use(93, 94, false),
                  use(525, 526, false), use(533, 534, false), use(708, 709, false), use(710, 711, false)}},
                // 2046. Bisharp → Kingambit al subir de nivel con él equipado, en lugar de vencer a tres Bisharp;
                // sustituye al nivel 62 provisional.
                {"leaders-crest", kUpGrade, "Distintivo Líder",
                 "Fragmento de cuchilla que solo llevan los Bisharp que lideran grupos de Pawniard.",
                 {{625, 983, kHeldDay, true}, {625, 983, kHeldNight, false}}},
                // 687 y 686: intercambio con el objeto equipado, como en el original.
                {"sachet", kUpGrade, "Saquito Fragante",
                 "Saquito aromático de perfume abrumador. Cierto Pokémon lo adora.",
                 {{682, 683, kTradeHeld, true}}},
                {"whipped-dream", kUpGrade, "Dulce de Nata",
                 "Dulce de suave y esponjosa nata montada. Cierto Pokémon lo adora.",
                 {{684, 685, kTradeHeld, true}}},
            };
            int id = std::atoi(argv[5]);
            std::vector<AliasItem> aliases;
            for (const auto& e : list) {
                const auto icon = fs::u8path(argv[6]) / (std::string(e.canonical) + ".4bpp");
                auto graphic = fs::exists(icon) ? read_bytes(icon) : Bytes{};
                if (!graphic.empty() && graphic.size() != 544) {
                    std::cerr << "El icono de " << e.name << " no mide 544 bytes.\n";
                    return 1;
                }
                AliasItem item{id++, e.donor, 0, e.name, e.text, std::move(graphic)};
                item.evolutions = e.evolutions;
                aliases.push_back(std::move(item));
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (seeds) {
            struct Seed { const char* canonical; const char* name; const char* field; const char* stat; int kind; };
            const Seed list[] = {
                {"electric-seed", "Semilla Electro", "Eléctrico", "Defensa", kHeldElectricSeed},
                {"grassy-seed", "Semilla Hierba", "de Hierba", "Defensa", kHeldGrassySeed},
                {"misty-seed", "Semilla Bruma", "de Niebla", "Defensa Especial", kHeldMistySeed},
                {"psychic-seed", "Semilla Psique", "Psíquico", "Defensa Especial", kHeldPsychicSeed},
            };
            int id = std::atoi(argv[5]);
            std::vector<AliasItem> aliases;
            for (const auto& seed : list) {
                auto graphic = read_bytes(fs::u8path(argv[6]) / (std::string(seed.canonical) + ".4bpp"));
                if (graphic.size() != 544) {
                    std::cerr << "Falta el icono nativo (544 bytes) de " << seed.name << ".\n";
                    return 1;
                }
                AliasItem item{id++, 229, 0, seed.name,
                               std::string("Si hay Campo ") + seed.field + ", aumenta la " + seed.stat +
                                   " del portador. Se consume.", std::move(graphic)};
                item.held_kind = seed.kind;
                aliases.push_back(std::move(item));
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (sweets) {
            Gen5Catalog catalog;
            if (!load_gen5_catalog(installed, catalog, error) ||
                std::count_if(catalog.forms.begin(), catalog.forms.end(), [](const auto& form) {
                    return form.species == kAlcremieIndex;
                }) != kAlcremieFormCount - 1) {
                std::cerr << "Prepara primero las 63 formas de Alcremie.\n";
                return 1;
            }
            struct Sweet { const char* canonical; const char* name; };
            // Canonical sprite order within each of the nine creams.
            constexpr Sweet list[] = {
                {"strawberry-sweet", "Confite Fresa"}, {"love-sweet", "Confite Corazón"},
                {"flower-sweet", "Confite Flor"}, {"star-sweet", "Confite Estrella"},
                {"clover-sweet", "Confite Trébol"}, {"berry-sweet", "Confite Fruto"},
                {"ribbon-sweet", "Confite Lazo"},
            };
            static_assert(std::size(list) == kHeldSweetLast - kHeldSweetFirst + 1);
            std::vector<AliasItem> aliases;
            for (std::size_t slot = 0; slot < std::size(list); ++slot) {
                const auto& sweet = list[slot];
                auto graphic = read_bytes(fs::u8path(argv[5]) / (std::string(sweet.canonical) + ".4bpp"));
                if (graphic.size() != 544) {
                    std::cerr << "Falta el icono nativo (544 bytes) de " << sweet.name << ".\n";
                    return 1;
                }
                AliasItem item{kAlcremieFirstSweet + static_cast<int>(slot), 229, 0, sweet.name,
                               "Al equiparlo a Milcery, decora a Alcremie al usar una Piedra Día.",
                               std::move(graphic)};
                item.held_kind = kHeldSweetFirst + static_cast<int>(slot);
                aliases.push_back(std::move(item));
            }
            prepared = append_alias_items(installed, old_items, aliases, false, patch, items, error);
        } else if (qa_alias) {
            // Solo QA: copias numeradas del objeto argv[5] (mismo donante e icono) en los IDs indicados.
            const int from = std::atoi(argv[5]);
            const int donor = from > 0 && from < 1024 && old_items.size() == 16 + 8 * 1024
                                  ? old_items[16 + 8 * from + 2] | old_items[16 + 8 * from + 3] << 8 : 0;
            std::vector<AliasItem> aliases;
            for (int a = 6; a < argc; ++a) {
                const auto id = std::string(argv[a]);
                aliases.push_back({std::atoi(argv[a]), donor, 100, "QA " + id,
                                   "Objeto de prueba " + id + ". Cura todos los problemas de estado de un Pokémon.", {}, from});
            }
            prepared = append_alias_items(installed, old_items, aliases, true, patch, items, error);
        } else if (dex_measurements) {
            prepared = append_dex_measurements(installed, fs::u8path(argv[5]), patch, error);
            items = old_items;
        } else if (alcremie_forms) {
            Bytes expanded_palettes;
            prepared = append_alcremie_forms(installed, fs::u8path(argv[5]), palettes, patch, expanded_palettes, error);
            palettes = std::move(expanded_palettes);
            items = old_items;
        } else if (widen) {
            prepared = widen_expansion_items(installed, old_items, patch, items, error);
        } else if (medicines) {
            prepared = append_status_medicine(installed, old_items, fs::u8path(argv[4]), fs::u8path(argv[5]),
                                               argc == 8, patch, items, error);
        } else {
            const auto next = fs::u8path(argv[4]);
            NdsRom candidate;
            prepared = candidate.open(source, error) && candidate.apply_patch(read_bytes(next), error) &&
                       migrate_expansion_items(installed, old_items, candidate, read_bytes(sidecar(next, ".objetos")),
                                               patch, items, error);
        }
        if (!prepared) {
            std::cerr << error << '\n';
            return 1;
        }
        std::error_code ec;
        if (!fs::create_directory(root, ec)) {
            std::cerr << "La migración requiere un directorio de salida nuevo.\n";
            return 1;
        }
        const auto save = [&](const char* name, const Bytes& bytes) {
            std::ofstream out(root / name, std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            out.close();
            return !!out;
        };
        if (!save("expansion.g5rp.objetos", items) || !save("expansion.g5rp.paletas", palettes) ||
            !save("expansion.g5rp.habilidades", abilities) || !save("expansion.g5rp", patch)) {
            std::cerr << "No se pudo guardar el conjunto migrado.\n";
            return 1;
        }
        auto capacity = wl::pokemon::item_table_minimum_capacity(
            std::string_view(reinterpret_cast<const char*>(items.data()), items.size()));
        if (dex_measurements) capacity = std::max(capacity, kDexMeasurementCapacity);
        if (alcremie_forms) capacity = std::max(capacity, kAlcremieCapacity);
        std::cout << "Paquete G5IT v" << int(items[4]) << " preparado. Requiere Gen5 "
                  << (capacity ? capacity : 106) << ".\n";
        return 0;
    }
    // migrate-moves <rom base> <run.g5rp> <run.json> <salida.g5rp>: migración de «Mejores movimientos» v1 → v2.
    if (cmd == "migrate-moves" && argc == 6) {
        const std::string patch_text = read_text(std::filesystem::u8path(argv[3]));
        const Bytes run(patch_text.begin(), patch_text.end());
        wl::mods::Json manifest;
        if (!wl::mods::parse_json(read_text(std::filesystem::u8path(argv[4])), manifest, error)) { std::cerr << "run.json: " << error << '\n'; return 1; }
        wl::pokemon::RandomConfig config;
        if (!wl::pokemon::import_random(manifest["config"].str(), config, error)) { std::cerr << "config: " << error << '\n'; return 1; }
        const auto algorithm = manifest["algorithm"].str();
        if (!needs_trainer_moves_migration(config, algorithm, static_cast<int>(manifest["trainerMovesMigration"].num()))) {
            std::cout << "{\"migrar\":false,\"algoritmo\":\"" << algorithm << "\"}\n";
            return 0;
        }
        TrainerMovesMigration out;
        if (!migrate_trainer_moves(std::filesystem::u8path(argv[2]), run, config, out, error)) { std::cerr << error << '\n'; return 1; }
        std::ofstream(std::filesystem::u8path(argv[5]), std::ios::binary).write(reinterpret_cast<const char*>(out.patch.data()), static_cast<std::streamsize>(out.patch.size()));
        std::cout << "{\"migrar\":true,\"pokemon\":" << out.mons << ",\"entrenadores\":" << out.trainers
                  << ",\"movimientos\":" << out.changed_moves << ",\"bytes\":" << out.allowed.size()
                  << ",\"sha256\":\"" << sha256_hex(out.patch.data(), out.patch.size()) << "\"}\n" << out.report << '\n';
        return 0;
    }
    // expansion-delta <rom base> <expansion.g5rp> <salida.g5rd>: receta del paquete sin datos de la ROM.
    if (cmd == "expansion-delta" && argc == 5) {
        const std::string text = read_text(std::filesystem::u8path(argv[3]));
        const Bytes target(text.begin(), text.end());
        Bytes delta;
        DeltaStats stats;
        if (!encode_expansion_delta(std::filesystem::u8path(argv[2]), target, delta, stats, error)) { std::cerr << error << '\n'; return 1; }
        std::ofstream(std::filesystem::u8path(argv[4]), std::ios::binary).write(reinterpret_cast<const char*>(delta.data()), static_cast<std::streamsize>(delta.size()));
        std::cout << "{\"salida\":" << stats.output << ",\"copiados\":" << stats.copied << ",\"añadidos\":" << stats.added
                  << ",\"copias\":" << stats.copies << ",\"bloques\":" << stats.adds << ",\"receta\":" << delta.size()
                  << ",\"sha256\":\"" << sha256_hex(delta.data(), delta.size()) << "\"}\n";
        return 0;
    }
    // expansion-undelta <rom base> <entrada.g5rd> <salida.g5rp>: lo que hace el launcher al instalar.
    if (cmd == "expansion-undelta" && argc == 5) {
        const std::string text = read_text(std::filesystem::u8path(argv[3]));
        const Bytes delta(text.begin(), text.end());
        Bytes out;
        if (!apply_expansion_delta(std::filesystem::u8path(argv[2]), delta, out, error)) { std::cerr << error << '\n'; return 2; }
        std::ofstream(std::filesystem::u8path(argv[4]), std::ios::binary).write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
        std::cout << "ok " << out.size() << " " << sha256_hex(out.data(), out.size()) << '\n';
        return 0;
    }
    // ecdsa-test-key <carpeta>: par de claves SOLO para pruebas locales (la clave de publicación no se toca).
    if (cmd == "ecdsa-test-key" && argc == 3) {
        std::string priv, pub;
        if (!wl::upd::ecdsa_generate(priv, pub)) return 1;
        std::ofstream(std::filesystem::u8path(argv[2]) / "prueba.privada") << priv;
        std::ofstream(std::filesystem::u8path(argv[2]) / "prueba.publica") << pub;
        std::cout << pub << '\n';
        return 0;
    }
    // expansion-index-sign <index.json> <archivo de clave privada>: escribe index.json.sig.
    if (cmd == "expansion-index-sign" && argc == 4) {
        const auto text = read_text(std::filesystem::u8path(argv[2]));
        std::string sig;
        if (!wl::upd::ecdsa_sign(read_text(std::filesystem::u8path(argv[3])), text, sig)) { std::cerr << "no se pudo firmar\n"; return 1; }
        std::ofstream(std::filesystem::u8path(std::string(argv[2]) + ".sig"), std::ios::binary) << sig;
        std::cout << "firmado\n";
        return 0;
    }
    // run-recipe <run.g5rp> <salida.g5rr> <rom> [<parche base>...]: receta G5RR de una Randomlocke (cuentas en la
    // nube) y cuánto ocupa comprimida. Solo diagnóstico: no toca la partida.
    if (cmd == "run-recipe" && argc >= 5) {
        std::vector<RecipeBase> bases;
        std::string error;
        for (int k = 4; k < argc; ++k) {
            RecipeBase base;
            if (!describe_recipe_base(std::filesystem::u8path(argv[k]), k == 4 ? RecipeBaseKind::Rom : RecipeBaseKind::Patch,
                                      base, error)) {
                std::cerr << error << "\n";
                return 1;
            }
            bases.push_back(base);
        }
        const auto text = read_text(std::filesystem::u8path(argv[2]));
        const Bytes target(text.begin(), text.end());
        Bytes recipe;
        RecipeStats stats;
        const auto start = std::chrono::steady_clock::now();
        if (!encode_run_recipe(bases, target, recipe, stats, error)) {
            std::cerr << error << "\n";
            return 1;
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        uLongf packed = compressBound(static_cast<uLong>(recipe.size()));
        Bytes z(packed);
        compress2(z.data(), &packed, recipe.data(), static_cast<uLong>(recipe.size()), 9);
        std::ofstream(std::filesystem::u8path(argv[3]), std::ios::binary)
            .write(reinterpret_cast<const char*>(recipe.data()), static_cast<std::streamsize>(recipe.size()));
        std::cout << "salida " << stats.output << " copiados " << stats.copied << " (" << stats.copies << " copias) añadidos "
                  << stats.added << " (" << stats.adds << ") receta " << recipe.size() << " zlib " << packed << " ms " << ms << "\n";
        return 0;
    }
    // expansion-package <rom> <expansion.g5rp> <carpeta salida> [<expansion.g5rp anterior>]: receta y tablas con su
    // huella como nombre, y la entrada del índice (sin url) en entrada.json. Con la anterior, también la diferencial.
    if (cmd == "expansion-package" && (argc == 5 || argc == 6)) {
        const auto rom_path = std::filesystem::u8path(argv[2]);
        const auto patch_path = std::filesystem::u8path(argv[3]);
        const auto out_dir = std::filesystem::u8path(argv[4]);
        std::filesystem::create_directories(out_dir);
        const auto text = read_text(patch_path);
        const Bytes target(text.begin(), text.end());
        const auto put = [&](const Bytes& data, const char* label) {
            const auto sha = sha256_hex(data.data(), data.size());
            std::ofstream(out_dir / sha, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            wl::mods::Json f = wl::mods::Json::object();
            f.set("sha256", sha);
            f.set("size", static_cast<std::uint64_t>(data.size()));
            f.set("url", "https://REEMPLAZAR/" + sha);
            std::cout << label << ": " << data.size() << " bytes\n";
            return f;
        };
        Bytes delta;
        DeltaStats stats;
        if (!encode_expansion_delta(rom_path, target, delta, stats, error)) { std::cerr << error << '\n'; return 1; }
        std::cout << "copiados de la ROM " << stats.copied << ", propios " << stats.added << '\n';
        wl::mods::Json files = wl::mods::Json::object();
        files.set("receta", put(delta, "receta"));
        for (const auto& [suffix, key] : {std::pair{".objetos", "objetos"}, std::pair{".habilidades", "habilidades"}, std::pair{".paletas", "paletas"}}) {
            const auto aux = read_text(std::filesystem::u8path(std::string(argv[3]) + suffix));
            files.set(key, put(Bytes(aux.begin(), aux.end()), key));
        }
        wl::mods::Json entry = wl::mods::Json::object();
        NdsRom image;
        if (!image.open(rom_path, error)) { std::cerr << error << '\n'; return 1; }
        char crc[9];
        std::snprintf(crc, sizeof crc, "%08X", crc32_of_file(rom_path));
        entry.set("gameCode", image.game_code());
        entry.set("romCrc32", std::string(crc));
        entry.set("files", files);
        entry.set("itemsSha256", files["objetos"]["sha256"].str());
        wl::mods::Json output = wl::mods::Json::object();
        output.set("size", static_cast<std::uint64_t>(target.size()));
        output.set("sha256", sha256_hex(target.data(), target.size()));
        entry.set("output", output);
        if (argc == 6) {
            Bytes diff;
            DeltaStats ds;
            if (!encode_expansion_delta(std::filesystem::u8path(argv[5]), target, diff, ds, error)) { std::cerr << error << '\n'; return 1; }
            std::cout << "diferencial: copiados " << ds.copied << ", propios " << ds.added << '\n';
            wl::mods::Json d = wl::mods::Json::object();
            d.set("desde", sha256_hex(read_text(std::filesystem::u8path(argv[5]))));
            d.set("receta", put(diff, "diferencial"));
            wl::mods::Json list = wl::mods::Json::array();
            list.push(d);
            entry.set("diferenciales", list);
        }
        std::ofstream(out_dir / "entrada.json") << entry.pretty();
        return 0;
    }
    // expansion-status|expansion-install <índice> <clave pública> <edición> <rom> <carpeta de expansión de la edición>
    //   <capacidad Gen5> <versión del launcher> [<carpeta de trabajo> <carpeta con los archivos del paquete>]
    // Lo mismo que hace el launcher; la descarga se sustituye por una copia desde la carpeta local (pruebas).
    if ((cmd == "expansion-status" && argc == 9) || (cmd == "expansion-install" && argc == 11)) {
        const auto index_text = read_text(std::filesystem::u8path(argv[2]));
        const auto sig = read_text(std::filesystem::u8path(std::string(argv[2]) + ".sig"));
        const auto pub = read_text(std::filesystem::u8path(argv[3]));
        ExpansionIndex index;
        if (!parse_expansion_index(index_text, sig, [&](const std::string& d, const std::string& s) { return wl::upd::ecdsa_verify(pub, d, s); }, index, error)) {
            std::cerr << error << '\n';
            return 2;
        }
        const auto rom_path = std::filesystem::u8path(argv[5]);
        NdsRom image;
        if (!image.open(rom_path, error)) { std::cerr << error << '\n'; return 1; }
        const auto active = wl::pokemon::active_expansion_file(std::filesystem::u8path(argv[6]));
        const auto installed = inspect_installed_expansion(active);
        const auto status = expansion_status(index, argv[4], image.game_code(), crc32_of_file(rom_path), std::atoi(argv[7]), argv[8], installed,
                                             [](const std::string& a, const std::string& b) { return wl::upd::compare_versions(a, b); });
        std::cout << "estado " << static_cast<int>(status.state) << " instalado=" << (status.installed_id.empty() ? "-" : status.installed_id)
                  << " oferta=" << (status.offer ? status.offer->id : "-") << ": " << status.text << '\n';
        if (cmd == "expansion-status") return 0;
        if (!status.offer) return 2;
        const auto local = std::filesystem::u8path(argv[10]);
        std::atomic<bool> cancel{false};
        const auto result = install_expansion_package(*status.offer, rom_path, active, std::filesystem::u8path(argv[9]),
            [&](const std::string& url, const std::filesystem::path& part, std::uint64_t offset, const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& err) {
                const auto name = url.substr(url.rfind('/') + 1);
                std::ifstream in(local / name, std::ios::binary);
                if (!in) { err = "falta " + name; return false; }
                in.seekg(static_cast<std::streamoff>(offset));
                std::ofstream out(part, std::ios::binary | (offset ? std::ios::app : std::ios::trunc));
                out << in.rdbuf();
                return progress(std::filesystem::file_size(local / name) - offset, 0);
            },
            [](const PackageProgress&) {}, cancel);
        std::cout << (result.ok ? "instalado" : "error: " + result.error) << (result.differential ? " (diferencial)" : "") << '\n';
        const auto after = inspect_installed_expansion(wl::pokemon::active_expansion_file(std::filesystem::u8path(argv[6])));
        std::cout << "activa " << after.patch_sha256 << " paquete=" << (after.package_id.empty() ? "-" : after.package_id) << '\n';
        return result.ok ? 0 : 2;
    }
    // prepare-run <carpeta random> <rom base>: lo mismo que hace el launcher antes de jugar (para pruebas con copias).
    if (cmd == "prepare-run" && argc == 4) {
        std::string message;
        const bool ok = wl::prepare_random_run(std::filesystem::u8path(argv[2]), std::filesystem::u8path(argv[3]), message);
        std::cout << (ok ? "jugar" : "rechazar") << (message.empty() ? "" : ": ") << message << '\n';
        return ok ? 0 : 2;
    }
    // repair-story-items <carpeta random> <rom base>: reparación opcional del Mapa (paquetes anteriores a 139b).
    if (cmd == "repair-story-items" && argc == 4) {
        const auto dir = std::filesystem::u8path(argv[2]);
        const auto problem = wl::story_items_problem(dir);
        std::cout << "antes: " << (problem.empty() ? "sin colisiones" : problem) << "\n";
        std::string message;
        const bool ok = wl::repair_story_items(dir, std::filesystem::u8path(argv[3]), message);
        std::cout << (ok ? "ok: " : "error: ") << message << "\n";
        return ok ? 0 : 2;
    }
    // trainer-moves <rom base> <run.g5rp>: movimientos de los entrenadores de una partida (para comparar).
    // wild-stages <rom> <parche>: por cada hueco salvaje de la primera estación, nivel máximo, especie y clase de etapa
    // (0 primera etapa que evoluciona, 1 etapa intermedia, 2 etapa final, 3 sin evolución).
    if (cmd == "wild-stages" && argc == 4) {
        const std::string patch_text = read_text(std::filesystem::u8path(argv[3]));
        const Bytes run(patch_text.begin(), patch_text.end());
        NdsRom image;
        Gen5Catalog catalog;
        if (!image.open(std::filesystem::u8path(argv[2]), error)) { std::cerr << error << '\n'; return 1; }
        if (const char* base_env = std::getenv("WL_BASE_PATCH"); base_env && *base_env) {
            const std::string base_text = read_text(std::filesystem::u8path(base_env));
            if (!image.apply_patch(Bytes(base_text.begin(), base_text.end()), error)) { std::cerr << error << '\n'; return 1; }
        }
        if (!load_gen5_catalog(image, catalog, error) ||
            !image.apply_patch(run, error)) { std::cerr << error << '\n'; return 1; }
        Narc wild;
        Bytes b;
        if (!image.read_file(*image.file_id("a/1/2/7"), b) || !wild.parse(b)) { std::cerr << "ilegible\n"; return 1; }
        for (std::size_t file = 0; file < wild.files.size(); ++file) {
            const auto& f = wild.files[file];
            if (f.size() < 232) continue;
            for (std::size_t k = 0; k < 56; ++k) {
                const int id = u16(f, 8 + k * 4) & 0x7FF;
                if (!id) continue;
                int cls = -1;
                for (const auto& s : catalog.species)
                    if (s.id == id) cls = s.evolves ? (s.stage == 0 ? 0 : 1) : (s.stage == 0 ? 3 : 2);
                std::cout << file << '\t' << k << '\t' << std::max<int>(f[8 + k * 4 + 2], f[8 + k * 4 + 3]) << '\t' << id << '\t' << cls << '\n';
            }
        }
        return 0;
    }
    // apply-badge <rom> <carpeta random> [parche de expansión]: aplica la dificultad por medallas a una partida ya creada.
    if (cmd == "apply-badge" && (argc == 4 || argc == 5)) {
        std::string message;
        std::optional<std::filesystem::path> expansion;
        if (argc == 5) expansion = std::filesystem::u8path(argv[4]);
        const bool ok = wl::apply_badge_patch(std::filesystem::u8path(argv[3]), std::filesystem::u8path(argv[2]), expansion, message);
        std::cout << (ok ? "OK: " : "ERROR: ") << message << '\n';
        return ok ? 0 : 1;
    }
    // apply-wonder <rom> <carpeta random> [parche de expansión]: activa los intercambios prodigiosos en una partida ya creada.
    if (cmd == "apply-wonder" && (argc == 4 || argc == 5)) {
        std::string message;
        std::optional<std::filesystem::path> expansion;
        if (argc == 5) expansion = std::filesystem::u8path(argv[4]);
        const bool ok = wl::apply_wonder_patch(std::filesystem::u8path(argv[3]), std::filesystem::u8path(argv[2]), expansion, message);
        std::cout << (ok ? "OK: " : "ERROR: ") << message << '\n';
        return ok ? 0 : 1;
    }
    // compare-patches <rom> <a.g5rp> <b.g5rp>: cuenta los archivos que difieren entre dos parches aplicados a la misma ROM.
    if (cmd == "compare-patches" && argc == 5) {
        NdsRom x, y;
        const auto pa = read_text(std::filesystem::u8path(argv[3])), pb = read_text(std::filesystem::u8path(argv[4]));
        if (!x.open(std::filesystem::u8path(argv[2]), error) || !y.open(std::filesystem::u8path(argv[2]), error) ||
            !x.apply_patch(Bytes(pa.begin(), pa.end()), error) || !y.apply_patch(Bytes(pb.begin(), pb.end()), error)) { std::cerr << error << '\n'; return 1; }
        std::size_t different = 0;
        for (std::size_t id = 0; id < x.file_count(); ++id) {
            Bytes u, v;
            x.read_file(static_cast<std::uint16_t>(id), u);
            y.read_file(static_cast<std::uint16_t>(id), v);
            if (u != v) { ++different; std::cout << "distinto: " << id << '\n'; }
        }
        std::cout << "archivos distintos: " << different << " de " << x.file_count() << '\n';
        return different ? 1 : 0;
    }
    if (cmd == "trainer-moves" && argc == 4) {
        const std::string patch_text = read_text(std::filesystem::u8path(argv[3]));
        const Bytes run(patch_text.begin(), patch_text.end());
        NdsRom image;
        if (!image.open(std::filesystem::u8path(argv[2]), error) || !image.apply_patch(run, error)) { std::cerr << error << '\n'; return 1; }
        Narc trainers, mons, moves;
        Bytes b;
        if (!image.read_file(*image.file_id("a/0/9/1"), b) || !trainers.parse(b) || !image.read_file(*image.file_id("a/0/9/2"), b) ||
            !mons.parse(b) || !image.read_file(*image.file_id("a/0/2/1"), b) || !moves.parse(b)) { std::cerr << "ilegible\n"; return 1; }
        for (std::size_t t = 1; t < trainers.files.size() && t < mons.files.size(); ++t) {
            const auto& tr = trainers.files[t];
            if (tr.size() < 20 || !(tr[0] & 1)) continue;
            const std::size_t stride = 8 + (tr[0] & 2 ? 2 : 0) + 8, at_moves = 8 + (tr[0] & 2 ? 2 : 0);
            for (int k = 0; k < tr[3] && (static_cast<std::size_t>(k) + 1) * stride <= mons.files[t].size(); ++k) {
                const auto& raw = mons.files[t];
                const std::size_t at = static_cast<std::size_t>(k) * stride;
                std::cout << t << '\t' << k << '\t' << u16(raw, at + 4) << '\t' << u16(raw, at + 2);
                std::cout << '\t' << 'i' << (tr[0] & 2 ? static_cast<int>(u16(raw, at + 8)) : 0);
                for (int j = 0; j < 4; ++j) {
                    const int id = u16(raw, at + at_moves + static_cast<std::size_t>(j) * 2);
                    const auto& m = id > 0 && static_cast<std::size_t>(id) < moves.files.size() ? moves.files[static_cast<std::size_t>(id)] : Bytes{};
                    std::cout << '\t' << id << ':' << (m.size() > 4 ? static_cast<int>(m[3]) : 0);
                }
                std::cout << '\n';
            }
        }
        return 0;
    }
    NdsRom rom;
    if (!rom.open(std::filesystem::u8path(argv[2]), error)) { std::cerr << error << '\n'; return 1; }
    const char* base = std::getenv("WL_BASE_PATCH");
    if (base && *base) {
        // Parche base (p. ej. la expansión): lo que se genere después se superpone a él y lo incluye.
        const auto path = std::filesystem::u8path(base);
        const std::string text = read_text(path);
        const Bytes patch(text.begin(), text.end());
        if (wl::pokemon::is_boundless_generation(path.parent_path().filename().u8string()) &&
            !verify_boundless_generation(path, patch)) {
            std::cerr << "El conjunto activo de Boundless está dañado. Vuelve a importarlo.\n";
            return 1;
        }
        if (!rom.apply_patch(patch, error)) { std::cerr << error << '\n'; return 1; }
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
    // [--gritos] [--formas <base.txt>] [--paletas <base.paletas>]. Con --formas, el destino de cada forma sale
    // del informe de expand. Con --paletas importa también los iconos y escribe <salida>.paletas.
    // --iconos <manifiesto-objetos> aplica los iconos en el mismo parche.
    if (cmd == "boundless-sprite-overlay" && argc >= 6 && argc <= 14) {
        const auto destination = std::filesystem::u8path(argv[5]);
        std::optional<std::size_t> only;
        std::optional<FormIndex> form_index;
        std::optional<Bytes> icon_palettes;
        std::ifstream item_icons;
        bool include_cries = false, valid_args = true;
        for (int i = 6; i < argc; ++i) {
            if (std::string_view(argv[i]) == "--gritos" && !include_cries) include_cries = true;
            else if (std::string_view(argv[i]) == "--formas" && i + 1 < argc && !form_index) {
                std::ifstream report(std::filesystem::u8path(argv[++i]), std::ios::binary);
                form_index = read_form_index(report);
                if (form_index->empty()) valid_args = false;
            } else if (std::string_view(argv[i]) == "--paletas" && i + 1 < argc && !icon_palettes) {
                std::ifstream in(std::filesystem::u8path(argv[++i]), std::ios::binary);
                icon_palettes = Bytes(std::istreambuf_iterator<char>(in), {});
                if (icon_palettes->empty()) valid_args = false;
            } else if (std::string_view(argv[i]) == "--iconos" && i + 1 < argc && !item_icons.is_open()) {
                item_icons.open(std::filesystem::u8path(argv[++i]), std::ios::binary);
                if (!item_icons) valid_args = false;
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
                                       form_index ? &*form_index : nullptr, icon_palettes ? &*icon_palettes : nullptr,
                                       item_icons.is_open() ? &item_icons : nullptr)) {
            std::cerr << (error.empty() ? "No se pudo abrir el inventario gráfico." : error) << '\n';
            return 1;
        }
        std::ofstream file(destination, std::ios::binary);
        file.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
        file.close();
        if (icon_palettes) {
            auto path = destination;
            path += ".paletas";
            std::ofstream palettes(path, std::ios::binary);
            palettes.write(reinterpret_cast<const char*>(icon_palettes->data()), static_cast<std::streamsize>(icon_palettes->size()));
            if (!palettes) return 1;
        }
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
        if (std::getenv("WL_EXPAND_QA_WIDE_ITEMS")) sources.qa_wide_items = true;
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
        if (const char* wonder = std::getenv("WL_RAND_WONDER")) {  // QA: «+» añade la opción; si no, solo ella
            if (std::string(wonder) != "+")
                for (const auto& f : wl::pokemon::fields) config[f.option] = 0;
            config[wl::pokemon::Option::WonderTrades] = 1;
        }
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
        if (!randomize_gen5(rom, catalog, config, a, error, {}, item_table, ability_table, palette_table, std::getenv("WL_LEGACY_ITEMS") != nullptr) ||
            !randomize_gen5(rom, catalog, config, b, error, {}, item_table, ability_table, palette_table, std::getenv("WL_LEGACY_ITEMS") != nullptr)) {
            std::cerr << error << '\n';
            return 1;
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count() / 2;
        std::cout << "parche " << a.patch.size() << " bytes sha " << a.patch_sha256 << " en " << ms << " ms\n";
        if (a.patch != b.patch || a.manifest != b.manifest || a.encounters != b.encounters || a.extras != b.extras || a.wonder != b.wonder) { std::cerr << "La generación no fue determinista.\n"; return 1; }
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
            // «Solo Metrónomo» (ZX) lo pone a propósito en movimientos por nivel y de entrenador.
            (config[wl::pokemon::Option::Moves] != 3 && (scan.metronome_learnset || scan.metronome_trainer)) ||
            scan.metronome_egg || scan.metronome_facilities ||
            (config[wl::pokemon::Option::Abilities] && config[wl::pokemon::Option::WonderGuard] && scan.wonder_guard)) {
            std::cerr << "El parche conserva movimientos o habilidades vetados.\n";
            return 1;
        }
        if (argc >= 7) {
            std::ofstream(std::filesystem::u8path(argv[6]), std::ios::binary).write(reinterpret_cast<const char*>(a.patch.data()), static_cast<std::streamsize>(a.patch.size()));
            std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".json"), std::ios::binary) << a.manifest;
            if (!a.encounters.empty())
                std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".encuentros"), std::ios::binary)
                    .write(reinterpret_cast<const char*>(a.encounters.data()), static_cast<std::streamsize>(a.encounters.size()));
            if (!a.wonder.empty())
                std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".intercambios"), std::ios::binary)
                    .write(reinterpret_cast<const char*>(a.wonder.data()), static_cast<std::streamsize>(a.wonder.size()));
            if (!a.extras.empty())
                std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".extras"), std::ios::binary)
                    .write(reinterpret_cast<const char*>(a.extras.data()), static_cast<std::streamsize>(a.extras.size()));
        }
        return 0;
    }
    if (cmd == "leader-rules" && argc == 5) {
        // leader-rules <rom> <parche.g5rp> <objetos.bin>: comprueba en el juego ya parcheado las reglas de los ocho líderes
        // y sus revanchas con «Dificultad por medallas»: sin tipo temático, completamente evolucionados desde el nivel 36 y
        // un único Pokémon megaevolucionable con su piedra.
        NdsRom patched;
        Bytes patch, items;
        {
            const auto read_all = [&](const char* path, Bytes& out) {
                std::ifstream f(std::filesystem::u8path(path), std::ios::binary);
                out.assign(std::istreambuf_iterator<char>(f), {});
                return !out.empty();
            };
            if (!read_all(argv[3], patch) || !read_all(argv[4], items)) { std::cerr << "No se pudo leer el parche o los objetos.\n"; return 1; }
        }
        if (!patched.open(std::filesystem::u8path(argv[2]), error) || !patched.apply_patch(patch, error)) { std::cerr << error << '\n'; return 1; }
        const auto load = [&](const char* path, Narc& narc) {
            Bytes data;
            const auto id = patched.file_id(path);
            return id && patched.read_file(*id, data) && narc.parse(data);
        };
        Narc trainers, mons, evolutions, personal;
        if (!load("a/0/9/1", trainers) || !load("a/0/9/2", mons) || !load("a/0/1/9", evolutions) || !load("a/0/1/6", personal)) {
            std::cerr << "No se pudieron leer los datos de entrenadores.\n";
            return 1;
        }
        std::map<int, int> stones;  // especie -> piedra
        if (items.size() == 16 + 1024 * 8)
            for (int id = 0; id < 1024; ++id) {
                const std::size_t e = 16 + 8 * static_cast<std::size_t>(id);
                if (items[e] == 0x50 && items[e + 1] != 0) stones.emplace(int(u16(items, e + 2)), id);
            }
        std::set<int> stone_items;
        for (const auto& [species, item] : stones) stone_items.insert(item);
        static const int bosses[] = {0x9c, 0x2fc, 0x9d, 0x2fd, 0x9a, 0x2fe, 0x99, 0x2ff, 0x9e, 0x300, 0x9b, 0x301, 0x9f, 0x302, 0xa0, 0x303};
        int failures = 0, themed = 0, teams = 0;
        for (int t : bosses) {
            const auto& tr = trainers.files[static_cast<std::size_t>(t)];
            const auto& raw = mons.files[static_cast<std::size_t>(t)];
            const std::size_t stride = 8 + ((tr[0] & 2) ? 2 : 0) + ((tr[0] & 1) ? 8 : 0), count = tr[3];
            if (raw.size() < stride * count || count == 0) { std::cerr << "Equipo ilegible " << t << '\n'; ++failures; continue; }
            int common = -1, holders = 0, stone_species = 0;
            for (std::size_t k = 0; k < count; ++k) {
                const int species = int(u16(raw, k * stride + 4)), level = int(u16(raw, k * stride + 2));
                const int item = (tr[0] & 2) ? int(u16(raw, k * stride + 8)) : 0;
                if (stone_items.count(item)) { ++holders; if (stones.count(species) && stones[species] == item) ++stone_species; }
                else if (stones.count(species)) { std::cerr << "Líder " << t << ": megaevolucionable sin su piedra (especie " << species << ")\n"; ++failures; }
                if (level >= 36 && std::size_t(species) < evolutions.files.size()) {
                    const auto& e = evolutions.files[std::size_t(species)];
                    for (int k2 = 0; k2 < 7 && k2 * 6 + 6 <= int(e.size()); ++k2)
                        if (u16(e, std::size_t(k2) * 6) && u16(e, std::size_t(k2) * 6 + 4) && u16(e, std::size_t(k2) * 6 + 4) < evolutions.files.size()) {
                            std::cerr << "Líder " << t << ": especie " << species << " nivel " << level << " aún evoluciona a " << u16(e, std::size_t(k2) * 6 + 4) << "\n";
                            ++failures;
                            break;
                        }
                }
                if (std::size_t(species) < personal.files.size() && personal.files[std::size_t(species)].size() > 7) {
                    const int a = personal.files[std::size_t(species)][6], b = personal.files[std::size_t(species)][7];
                    if (k == 0) common = a; else if (common != a && common != b) common = -2;
                    (void)b;
                }
            }
            if (holders != 1 || stone_species != 1) { std::cerr << "Líder " << t << ": " << holders << " piedras, " << stone_species << " con su especie\n"; ++failures; }
            if (count >= 4 && common >= 0) ++themed;  // aproximación: todos comparten el primer tipo del primero
            ++teams;
        }
        std::cout << "equipos " << teams << " fallos " << failures << " con tipo común " << themed << '\n';
        if (themed > 3) { std::cerr << "Demasiados equipos con un mismo tipo (" << themed << ").\n"; return 1; }
        return failures ? 1 : 0;
    }
    std::cerr << "orden desconocida\n";
    return 2;
}
