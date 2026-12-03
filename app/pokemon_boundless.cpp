// Recursos gráficos y gritos de Boundless Black 2 v1.0.4 desde el launcher: el jugador elige su copia local de la
// ROM y el launcher aplica las pistas a la expansión ya preparada de la edición, sin Python ni scripts.
// El manifiesto de identidades (pokemon/random/data/boundless-v104-identidades.jsonl) va dentro del
// ejecutable; solo contiene índices y hashes, ningún recurso.
#include "pokemon_view.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/gen5.h"
#include <SDL3/SDL.h>
#include <fstream>
#include <sstream>
#include <string_view>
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

void PokemonUi::View::choose_expansion_source(bool items) {
    auto* port = adapter();
    const auto patch = port ? port->expansion_patch(game().id) : std::nullopt;
    const auto rom = port ? port->rom_image(game().id) : std::nullopt;
    {
        std::lock_guard lock(boundless->mutex);
        if (boundless->pending_pick || boundless->picked || boundless->running) return;
        boundless->edition = game().id;
        boundless->message.clear();
        boundless->error = false;
        if (random_job && !random_job->done) {
            boundless->error = true;
            boundless->message = "Espera a que termine la creación de la Randomlocke.";
            return;
        }
        if (items && !capabilities().expanded_items) {
            boundless->error = true;
            boundless->message = "Actualizar port para importar objetos. Se necesita Gen5 106 o posterior.";
            return;
        }
        if (!patch || !rom) {
            boundless->error = true;
            boundless->message = "Primero instala la edición y prepara su expansión Gen IX.";
            return;
        }
        boundless->rom = *rom;
        boundless->patch = *patch;
        boundless->import_items = items;
        boundless->pending_pick = true;
    }
    static constexpr SDL_DialogFileFilter rom_filter{"Boundless Black 2 (.nds)", "nds"};
    static constexpr SDL_DialogFileFilter item_filter{"Paquete de expansión (.g5rp)", "g5rp"};
    SDL_ShowOpenFileDialog(boundless_picked, new std::shared_ptr<BoundlessJob>(boundless), window,
                           items ? &item_filter : &rom_filter, 1, nullptr, false);
}

void PokemonUi::View::tick_boundless() {
    std::optional<fs::path> picked;
    fs::path rom, patch;
    bool items;
    {
        std::lock_guard lock(boundless->mutex);
        picked = std::exchange(boundless->picked, {});
        if (!picked) return;
        rom = boundless->rom;
        patch = boundless->patch;
        items = boundless->import_items;
        boundless->running = true;
        boundless->error = false;
        boundless->message = items ? "Comprobando los objetos y sus archivos auxiliares…"
                                  : "Aplicando animaciones, iconos y gritos de Boundless…";
    }
    const int items_format = capabilities().items_format;
    std::thread([job = boundless, rom, source = *picked, target = patch, items, items_format] {
        std::string error;
        if (items) {
            // Un paquete G5IT v5 (IDs por encima de 671) solo funciona con Gen5 107 o posterior.
            auto table = source;
            table += ".objetos";
            std::ifstream in(table, std::ios::binary);
            char header[5]{};
            if (in.read(header, sizeof header) && std::string_view(header, 4) == "G5IT" &&
                static_cast<unsigned char>(header[4]) > items_format)
                error = "Este paquete usa G5IT v" + std::to_string(static_cast<unsigned char>(header[4])) +
                        ". Pulsa Actualizar port para usar Gen5 107 o posterior.";
        }
        if (error.empty())
            error = items ? pokemon::rand::activate_expansion_items(rom, target, source) : prepare(rom, source, target);
        std::lock_guard lock(job->mutex);
        job->running = false;
        job->error = !error.empty();
        job->message = job->error ? error : items
                         ? "Paquete activo. Las nuevas Randomlockes con expansión pueden incluir estos objetos. "
                           "Las partidas existentes conservan su parche."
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
    const bool expanded_items = capabilities().expanded_items;
    {
        std::lock_guard lock(boundless->mutex);
        busy = boundless->running || boundless->pending_pick || boundless->picked.has_value();
        if (boundless->edition == game().id) {
            applying = boundless->running;
            error = boundless->error;
            message = boundless->message;
        }
    }
    card("##boundless", 0, [&] {
        caption("RECURSOS DE LA EXPANSIÓN");
        body("Con tu copia de Boundless Black 2 v1.0.4, la expansión usa sus sprites animados (especies, megas y "
             "formas), los iconos de objetos y los gritos. Para los iconos de objetos se necesita Gen5 105.");
        if (!message.empty()) body(message.c_str(), !error);
        if (applying) {
            if (!reduced && !system_reduced)
                ImGui::ProgressBar(static_cast<float>(-ImGui::GetTime()), ImVec2(-FLT_MIN, 0), "Progreso indeterminado");
            else body("Progreso indeterminado");
        }
        const bool available = !busy && !(random_job && !random_job->done);
        if (button("Seleccionar ROM de Boundless", false, available)) choose_expansion_source(false);
        if (button("Activar paquete de objetos", false, available && expanded_items)) choose_expansion_source(true);
        if (!expanded_items) body("Actualizar port a Gen5 106 para activar paquetes de objetos.");
    });
}

}  // namespace wl
