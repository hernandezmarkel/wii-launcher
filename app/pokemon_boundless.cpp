// Recursos gráficos y gritos de Boundless Black 2 v1.0.4 desde el launcher: el jugador elige su copia local de la
// ROM y el launcher aplica las pistas a la expansión ya preparada de la edición, sin Python ni scripts.
// El manifiesto de identidades (pokemon/random/data/boundless-v104-identidades.jsonl) va dentro del
// ejecutable; solo contiene índices y hashes, ningún recurso.
#include "pokemon_view.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/nds.h"
#include <SDL3/SDL.h>
#include <fstream>
#include <sstream>
#include <system_error>
#include <thread>

extern "C" const char wl_boundless_manifest_start[];
extern "C" const char wl_boundless_manifest_end[];
extern "C" const char wl_boundless_items_start[];
extern "C" const char wl_boundless_items_end[];
__asm__(".section .rdata,\"dr\"\n"
        ".global wl_boundless_manifest_start\n"
        "wl_boundless_manifest_start:\n"
        ".incbin \"" WL_BOUNDLESS_MANIFEST "\"\n"
        ".global wl_boundless_manifest_end\n"
        "wl_boundless_manifest_end:\n"
        ".byte 0\n"
        ".global wl_boundless_items_start\n"
        "wl_boundless_items_start:\n"
        ".incbin \"" WL_BOUNDLESS_ITEMS "\"\n"
        ".global wl_boundless_items_end\n"
        "wl_boundless_items_end:\n"
        ".byte 0\n"
        ".text\n");

namespace wl {
namespace fs = std::filesystem;

namespace {
bool read_all(const fs::path& path, pokemon::rand::Bytes& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), {});
    return true;
}

// Aplica las pistas sobre la base sin animar y sustituye el parche solo si todo sale bien.
std::string prepare(const fs::path& rom_path, const fs::path& boundless_path, const fs::path& patch) {
    using namespace pokemon::rand;
    std::error_code ec;
    fs::path base = patch;
    base.replace_filename("expansion-base.g5rp");
    // La primera vez, el parche de la caché es la base sin animar: se conserva para repetir el proceso.
    const auto with = [](fs::path path, const char* suffix) { return path += suffix; };
    if (!fs::exists(base, ec)) {
        if (!fs::copy_file(patch, base, ec) ||
            !fs::copy_file(with(patch, ".txt"), with(base, ".txt"), fs::copy_options::overwrite_existing, ec))
            return "No se pudo conservar la expansión sin animar.";
    }
    // Paletas de los iconos de la base (GEN5_ICON_PALETTES); los iconos de Boundless traen las suyas.
    if (!fs::exists(with(base, ".paletas"), ec) &&
        !fs::copy_file(with(patch, ".paletas"), with(base, ".paletas"), fs::copy_options::overwrite_existing, ec))
        return "No se pudo conservar la tabla de paletas de los iconos.";
    Bytes icon_palettes;
    if (!read_all(with(base, ".paletas"), icon_palettes) || icon_palettes.empty())
        return "Falta la tabla de paletas de los iconos de la expansión.";
    fs::path base_report = base;
    base_report += ".txt";
    std::ifstream report(base_report, std::ios::binary);
    const auto forms = read_form_index(report);
    if (forms.empty()) return "La expansión es anterior a este importador. Vuelve a prepararla antes de añadir Boundless.";
    Bytes base_patch, output;
    std::string error;
    NdsRom target, source;
    if (!read_all(base, base_patch) || !target.open(rom_path, error) || !target.apply_patch(base_patch, error))
        return error.empty() ? "No se pudo abrir la ROM de la edición con su expansión." : error;
    if (!source.open(boundless_path, error)) return error;
    std::istringstream manifest(std::string(wl_boundless_manifest_start, wl_boundless_manifest_end));
    std::istringstream item_icons(std::string(wl_boundless_items_start, wl_boundless_items_end));
    if (!overlay_boundless_sprites(target, source, manifest, std::nullopt, true, output, error,
                                   &forms, &icon_palettes, &item_icons))
        return error.empty() ? "La ROM no es Boundless Black 2 v1.0.4." : error;
    const auto write = [](const fs::path& path, const Bytes& bytes) {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return static_cast<bool>(file);
    };
    if (!write(with(patch, ".nuevo"), output) || !write(with(patch, ".paletas.nuevo"), icon_palettes))
        return "No se pudo escribir el parche animado.";
    // El parche primero: con las paletas antiguas, un icono nuevo solo saldría con otro color.
    fs::rename(with(patch, ".nuevo"), patch, ec);
    if (ec) return "No se pudo sustituir el parche: " + ec.message();
    fs::rename(with(patch, ".paletas.nuevo"), with(patch, ".paletas"), ec);
    if (ec) return "No se pudo sustituir la tabla de paletas: " + ec.message();
    return {};
}

void boundless_picked(void* data, const char* const* files, int) {
    auto* job = static_cast<std::shared_ptr<BoundlessJob>*>(data);
    {
        std::lock_guard lock((*job)->mutex);
        (*job)->pending_pick = false;
        if (files && *files) (*job)->picked = fs::u8path(*files);
    }
    delete job;
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}
}  // namespace

void PokemonUi::View::choose_boundless_rom() {
    auto* port = adapter();
    const auto patch = port ? port->expansion_patch(game().id) : std::nullopt;
    const auto rom = port ? port->rom_image(game().id) : std::nullopt;
    {
        std::lock_guard lock(boundless->mutex);
        if (boundless->pending_pick || boundless->picked || boundless->running) return;
        if (random_job && !random_job->done) {
            boundless->error = true;
            boundless->message = "Espera a que termine la creación de la Randomlocke.";
            return;
        }
        if (!patch || !rom) {
            boundless->error = true;
            boundless->message = "Primero instala la edición y prepara su expansión Gen IX.";
            return;
        }
        boundless->rom = *rom;
        boundless->patch = *patch;
        boundless->pending_pick = true;
    }
    static constexpr SDL_DialogFileFilter filter{"Boundless Black 2 (.nds)", "nds"};
    SDL_ShowOpenFileDialog(boundless_picked, new std::shared_ptr<BoundlessJob>(boundless), window, &filter, 1, nullptr, false);
}

void PokemonUi::View::tick_boundless() {
    std::optional<fs::path> picked;
    fs::path rom, patch;
    {
        std::lock_guard lock(boundless->mutex);
        picked = std::exchange(boundless->picked, {});
        if (!picked) return;
        rom = boundless->rom;
        patch = boundless->patch;
        boundless->running = true;
        boundless->error = false;
        boundless->message = "Aplicando animaciones, iconos y gritos de Boundless…";
    }
    std::thread([job = boundless, rom, source = *picked, target = patch] {
        const auto error = prepare(rom, source, target);
        std::lock_guard lock(job->mutex);
        job->running = false;
        job->error = !error.empty();
        job->message = job->error ? error
                                  : "Listo. Las nuevas Randomlockes con expansión usarán las animaciones, los iconos y los gritos. "
                                    "Las partidas existentes conservan su parche.";
        SDL_Event event{};
        event.type = SDL_EVENT_USER;
        SDL_PushEvent(&event);
    }).detach();
}

void PokemonUi::View::boundless_card() {
    auto* port = adapter();
    if (!port || !port->expansion_patch(game().id)) return;
    bool busy = false, applying = false, error = false;
    std::string message;
    {
        std::lock_guard lock(boundless->mutex);
        applying = boundless->running;
        busy = applying || boundless->pending_pick || boundless->picked.has_value();
        error = boundless->error;
        message = boundless->message;
    }
    card("##boundless", 0, [&] {
        caption("ANIMACIONES DE BOUNDLESS");
        body("Con tu copia de Boundless Black 2 v1.0.4, la expansión usa sus sprites animados (especies, megas y "
             "formas), los iconos de objetos y los gritos. Para los iconos de objetos se necesita Gen5 105.");
        if (!message.empty()) body(message.c_str(), !error);
        if (applying) {
            if (!reduced && !system_reduced)
                ImGui::ProgressBar(static_cast<float>(-ImGui::GetTime()), ImVec2(-FLT_MIN, 0), "Progreso indeterminado");
            else body("Progreso indeterminado");
        }
        if (button("Seleccionar ROM de Boundless", false, !busy && !(random_job && !random_job->done)))
            choose_boundless_rom();
    });
}

}  // namespace wl
