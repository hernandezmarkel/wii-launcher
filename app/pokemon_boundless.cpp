// Recursos gráficos y gritos de Boundless Black 2 v1.0.4 desde el launcher: el jugador elige su copia local de la
// ROM y el launcher aplica las pistas a la expansión ya preparada de la edición, sin Python ni scripts.
// El manifiesto de identidades (pokemon/random/data/boundless-v104-identidades.jsonl) va dentro del
// ejecutable; solo contiene índices y hashes, ningún recurso.
#include "pokemon_view.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/gen5.h"
#include <SDL3/SDL.h>
#include <sstream>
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
std::string prepare(const fs::path& rom, const fs::path& donor, const fs::path& patch) {
    auto directory = patch.parent_path();
    if (pokemon::is_boundless_generation(directory.filename().u8string()))
        directory = directory.parent_path();
    std::istringstream identities(std::string(wl_boundless_manifest_start, wl_boundless_manifest_end));
    std::istringstream items(std::string(wl_boundless_items_start, wl_boundless_items_end));
    return pokemon::rand::install_boundless_expansion(rom, donor, directory, identities, items);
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
