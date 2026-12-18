#include "wl/pokemon/gen5.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/boundless_anim.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/gen5.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iterator>
#include <mutex>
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
bool matches_edition(const fs::path& directory, const NdsRom& target) {
    const auto edition = directory.filename();
    return (edition != "pokemon-black-2" || target.game_code() == "IRES") &&
           (edition != "pokemon-white-2" || target.game_code() == "IRDS");
}

std::string publish_generation(const fs::path& directory, const fs::path& previous, const Bytes& output,
                               const Bytes& icons, const Bytes& items, const Bytes& abilities) {
    static std::mutex publication;
    std::lock_guard lock(publication);
    std::error_code ec;
    const std::array files{
        std::pair{"expansion.g5rp", &output},
        std::pair{"expansion.g5rp.paletas", &icons},
        std::pair{"expansion.g5rp.objetos", &items},
        std::pair{"expansion.g5rp.habilidades", &abilities},
    };
    fs::create_directories(directory, ec);
    if (ec) return "No se pudo crear la carpeta de expansión de la edición.";
    const auto generation = generation_id(output, icons, items, abilities);
    const auto destination = directory / generation;
    // Un proceso interrumpido puede dejar una carpeta temporal sin referencia.
    const std::string ticket = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto staging = directory / ("boundless.tmp-" + ticket);
    if (!fs::create_directory(staging, ec))
        return "No se pudo preparar una carpeta temporal de Boundless.";

    const auto prepared = staging / "datos";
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
    if (active_expansion_file(directory) != previous)
        return finish("La expansión activa cambió durante la preparación. Vuelve a seleccionar el paquete.");
    fs::rename(staging / "activa", directory / boundless_active_file, ec);
    return finish(ec ? "No se pudo activar el conjunto de Boundless: " + ec.message() : std::string{});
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
                                        std::istream& item_icons, bool animations) {
    const auto previous = active_expansion_file(directory);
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

    Bytes active_items;
    if (previous != legacy && read_all(auxiliary(previous, ".objetos"), active_items) &&
        active_items.size() >= 5 && active_items[4] >= 4 && active_items != items)
        return "Esta edición tiene un paquete de objetos ampliado activo. Repara sus archivos desde la importación de objetos.";

    std::string error;
    NdsRom target, source;
    if (!target.open(rom_path, error)) return error;
    if (!matches_edition(directory, target))
        return "La ROM española no corresponde a la edición que se está actualizando.";
    if (!target.apply_patch(base_patch, error) ||
        !source.open(boundless_path, error) ||
        !overlay_boundless_sprites(target, source, identities, std::nullopt, true, output, error,
                                   &forms, &icons, &item_icons))
        return error.empty() ? "No se pudo aplicar Boundless a esta edición." : error;
    if (animations) {
        // Opcional: módulo SCN1 y B2MA de la ROM del jugador (Boundless v1.0.4, verificada por SHA-256).
        Bytes animated;
        if (!verify_boundless_rom(boundless_path, error) || !target.apply_patch(output, error) ||
            !add_boundless_animations(target, source, animated, error))
            return error.empty() ? "No se pudieron preparar las animaciones de movimientos." : error;
        output = std::move(animated);
    }
    return publish_generation(directory, previous, output, icons, items, abilities);
}

std::string activate_expansion_items(const fs::path& rom_path, const fs::path& active, const fs::path& candidate,
                                     bool replace) {
    auto directory = active.parent_path();
    const bool versioned = is_boundless_generation(directory.filename().u8string());
    if (versioned) directory = directory.parent_path();
    if (active_expansion_file(directory) != active) return "Selecciona la expansión activa de esta edición.";
    Bytes patch, items, icons, abilities;
    if (!read_all(candidate, patch)) return "No se pudo leer el archivo de expansión G5RP seleccionado.";
    for (const auto& [suffix, destination] : {std::pair{".objetos", &items},
                                             std::pair{".paletas", &icons},
                                             std::pair{".habilidades", &abilities}}) {
        if (!read_all(auxiliary(candidate, suffix), *destination))
            return std::string("Falta o no se pudo leer el archivo G5RP") + suffix + " junto al paquete seleccionado.";
    }
    // Paquetes anteriores a 139b: objetos de la historia ocupados por megapiedras (Mapa → Floettita).
    if (const auto collision = story_item_collision_message(items); !collision.empty()) return collision;
    if (is_boundless_generation(candidate.parent_path().filename().u8string()) &&
        generation_id(patch, icons, items, abilities) != candidate.parent_path().filename().u8string())
        return "Los archivos del paquete no coinciden con la huella de su generación.";

    std::string error;
    NdsRom installed, proposed;
    if (!installed.open(rom_path, error) || !matches_edition(directory, installed) ||
        !proposed.open(rom_path, error) || !proposed.apply_patch(patch, error))
        return error.empty() ? "La ROM no corresponde a la edición activa." : error;
    std::error_code ec;
    const bool has_active = fs::exists(active, ec);
    if (ec) return "No se pudo consultar la expansión activa.";
    // Paquete completo de esta edición: se activa entero. Las Randomlockes ya creadas llevan su propio parche y la
    // expansión activa solo se usa al crear partidas nuevas, así que sustituirla no cambia ninguna partida.
    const auto replace_whole = [&]() -> std::string {
        Gen5Catalog catalog;
        std::vector<int> item_ids;
        if (proposed.overlay().empty() || !load_gen5_catalog(proposed, catalog, error) ||
            catalog.species.size() <= static_cast<std::size_t>(catalog.base_species) ||
            !expansion_item_ids(items, item_ids) || item_ids.empty() ||
            expansion_ability_format(abilities) < 1 ||
            std::any_of(icons.begin(), icons.end(), [](auto palette) { return palette > 2; }))
            return error.empty() ? "El archivo no es un paquete de expansión completo de esta edición. Elige el expansion.g5rp de la "
                                   "misma edición (Blanco 2 o Negro 2), no el parche de una partida." : error;
        return publish_generation(directory, active, patch, icons, items, abilities);
    };
    if (!has_active || replace) return replace_whole();
    if (versioned && active.parent_path().filename().u8string() == generation_id(patch, icons, items, abilities))
        return publish_generation(directory, active, patch, icons, items, abilities);

    Bytes old_patch, old_items, old_icons, old_abilities, merged, merged_items;
    if (!read_all(active, old_patch) || !read_all(auxiliary(active, ".objetos"), old_items) ||
        !read_all(auxiliary(active, ".paletas"), old_icons) || !read_all(auxiliary(active, ".habilidades"), old_abilities) ||
        (versioned && !verify_boundless_generation(active, old_patch)))
        return "La expansión activa está dañada. Selecciona una copia válida del paquete activo para repararla.";
    // Volver a elegir el paquete que ya está activo no es una migración: no hay nada que cambiar.
    if (patch == old_patch && items == old_items && icons == old_icons && abilities == old_abilities) return {};
    // El mismo paquete con los objetos de la historia devueltos a su sitio (Mapa, Zahorí…) sustituye al activo
    // entero: no añade objetos que migrar.
    if (icons == old_icons && abilities == old_abilities && items.size() == old_items.size() && items != old_items) {
        Bytes relocated = old_items;
        constexpr std::size_t header = 16, entry = 8;
        for (const auto& [story, stone] : kStoryItemStones) {
            const auto from = header + static_cast<std::size_t>(story) * entry;
            const auto to = header + static_cast<std::size_t>(stone) * entry;
            if (to + entry > relocated.size() || relocated[from] == 0 ||
                std::any_of(relocated.begin() + static_cast<std::ptrdiff_t>(to),
                            relocated.begin() + static_cast<std::ptrdiff_t>(to + entry), [](auto b) { return b != 0; }))
                continue;
            std::copy_n(relocated.begin() + static_cast<std::ptrdiff_t>(from), entry,
                        relocated.begin() + static_cast<std::ptrdiff_t>(to));
            std::fill_n(relocated.begin() + static_cast<std::ptrdiff_t>(from), entry, 0);
        }
        if (relocated == items) return publish_generation(directory, active, patch, icons, items, abilities);
    }
    const bool alcremie = icons != old_icons &&
        item_table_minimum_capacity(std::string_view(reinterpret_cast<const char*>(items.data()), items.size())) ==
            kAlcremieCapacity &&
        icons.size() >= old_icons.size() + kAlcremieFormCount - 1 &&
        std::equal(old_icons.begin(), old_icons.end(), icons.begin()) &&
        std::all_of(icons.begin() + old_icons.size(), icons.end() - (kAlcremieFormCount - 1),
                    [](auto value) { return value == 0; }) &&
        std::all_of(icons.end() - (kAlcremieFormCount - 1), icons.end(), [](auto value) { return value < 3; });
    // Si el paquete no es una ampliación directa de la activa (por ejemplo, una expansión anterior a la 139 con
    // megapiedras en los números del Mapa), no se puede migrar objeto a objeto: se activa el paquete entero.
    if ((icons != old_icons && !alcremie) || abilities != old_abilities) return replace_whole();
    if (!installed.apply_patch(old_patch, error)) return error;
    if (!migrate_expansion_items(installed, old_items, proposed, items, merged, merged_items, error, alcremie)) {
        error.clear();
        return replace_whole();
    }
    return publish_generation(directory, active, merged, icons, merged_items, abilities);
}

}  // namespace wl::pokemon::rand
