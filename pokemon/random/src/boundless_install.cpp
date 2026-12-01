#include "wl/pokemon/gen5.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"

#include <array>
#include <chrono>
#include <fstream>
#include <iterator>
#include <system_error>

namespace wl::pokemon::rand {
namespace fs = std::filesystem;

namespace {
bool read_all(const fs::path& path, Bytes& bytes) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    bytes.assign(std::istreambuf_iterator<char>(file), {});
    return !file.bad() && !bytes.empty();
}

bool write_all(const fs::path& path, const Bytes& bytes) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    file.close();
    return static_cast<bool>(file);
}

fs::path auxiliary(fs::path path, const char* suffix) {
    return path.concat(suffix);
}

std::string generation_id(const Bytes& patch, const Bytes& palettes, const Bytes& items, const Bytes& abilities) {
    std::string digests;
    for (const auto* bytes : {&patch, &palettes, &items, &abilities})
        digests += sha256_hex(bytes->data(), bytes->size());
    return "boundless-" + sha256_hex(digests);
}
}  // namespace

bool verify_boundless_generation(const fs::path& patch, const Bytes& patch_bytes) {
    const auto generation = patch.parent_path().filename().u8string();
    Bytes palettes, items, abilities;
    return read_all(auxiliary(patch, ".paletas"), palettes) &&
           read_all(auxiliary(patch, ".objetos"), items) &&
           read_all(auxiliary(patch, ".habilidades"), abilities) &&
           generation == generation_id(patch_bytes, palettes, items, abilities);
}

std::string install_boundless_expansion(const fs::path& rom_path, const fs::path& boundless_path,
                                        const fs::path& directory, std::istream& identities,
                                        std::istream& item_icons) {
    const auto legacy = directory / "expansion.g5rp";
    const auto saved_base = directory / "expansion-base.g5rp";
    std::error_code ec;
    const auto base = fs::is_regular_file(saved_base, ec) ? saved_base : legacy;
    std::ifstream report(auxiliary(base, ".txt"), std::ios::binary);
    const auto forms = read_form_index(report);
    if (forms.empty()) return "La base de esta edición debe prepararse antes de importar Boundless.";

    Bytes base_patch, icons, items, abilities, output;
    if (!read_all(base, base_patch) || !read_all(auxiliary(base, ".paletas"), icons) ||
        !read_all(auxiliary(legacy, ".objetos"), items) || !read_all(auxiliary(legacy, ".habilidades"), abilities))
        return "Falta el parche base o alguna tabla de la expansión.";

    std::string error;
    NdsRom target, source;
    if (!target.open(rom_path, error)) return error;
    const auto edition = directory.filename();
    if ((edition == "pokemon-black-2" && target.game_code() != "IRES") ||
        (edition == "pokemon-white-2" && target.game_code() != "IRDS"))
        return "La ROM española no corresponde a la edición que se está actualizando.";
    if (!target.apply_patch(base_patch, error) ||
        !source.open(boundless_path, error) ||
        !overlay_boundless_sprites(target, source, identities, std::nullopt, true, output, error,
                                   &forms, &icons, &item_icons))
        return error.empty() ? "No se pudo aplicar Boundless a esta edición." : error;

    const std::array files{
        std::pair{"expansion.g5rp", &output},
        std::pair{"expansion.g5rp.paletas", &icons},
        std::pair{"expansion.g5rp.objetos", &items},
        std::pair{"expansion.g5rp.habilidades", &abilities},
    };
    const auto generation = generation_id(output, icons, items, abilities);
    const auto destination = directory / generation;
    // Un proceso interrumpido puede dejar una carpeta temporal sin referencia.
    const std::string ticket = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto staging = directory / ("boundless.tmp-" + ticket);
    if (!fs::create_directory(staging, ec))
        return "No se pudo preparar una carpeta temporal de Boundless.";

    const auto prepared = staging / generation;
    const auto finish = [&](std::string message) {
        for (const auto& file : files) fs::remove(prepared / file.first, ec);
        fs::remove(prepared, ec);
        fs::remove(staging / "activa", ec);
        fs::remove(staging, ec);
        return message;
    };
    if (!fs::create_directory(prepared, ec))
        return finish("No se pudo preparar la generación de Boundless.");
    if (fs::is_directory(destination, ec)) {
        for (const auto& [name, expected] : files) {
            Bytes present;
            if (read_all(destination / name, present) && present == *expected) continue;
            // Una reparación solo restaura los bytes representados por esta misma huella.
            if (!write_all(prepared / name, *expected))
                return finish("No se pudo preparar la reparación de una tabla de Boundless.");
            fs::rename(prepared / name, destination / name, ec);
            if (ec) return finish("No se pudo reparar una tabla de Boundless.");
        }
    } else {
        for (const auto& [name, bytes] : files)
            if (!write_all(prepared / name, *bytes))
                return finish("No se pudo guardar una tabla de Boundless.");
        fs::rename(prepared, destination, ec);
        if (ec) return finish("No se pudo guardar el conjunto de Boundless.");
    }
    if (!write_all(staging / "activa", Bytes(generation.begin(), generation.end())))
        return finish("No se pudo escribir la referencia de Boundless.");
    fs::rename(staging / "activa", directory / boundless_active_file, ec);
    return finish(ec ? "No se pudo activar el conjunto de Boundless: " + ec.message() : std::string{});
}

}  // namespace wl::pokemon::rand
