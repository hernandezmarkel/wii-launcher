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
std::string prepare(const fs::path& rom, const fs::path& donor, const fs::path& patch, bool animations) {
    auto directory = patch.parent_path();
    if (pokemon::is_boundless_generation(directory.filename().u8string()))
        directory = directory.parent_path();
    std::istringstream identities(std::string(wl_boundless_manifest_start, wl_boundless_manifest_end));
    std::istringstream items(std::string(wl_boundless_items_start, wl_boundless_items_end));
    return pokemon::rand::install_boundless_expansion(rom, donor, directory, identities, items, animations);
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
    const auto patch = port ? (items ? port->expansion_install_path(game().id) : port->expansion_patch(game().id))
                            : std::nullopt;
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
    bool items, animations;
    {
        std::lock_guard lock(boundless->mutex);
        picked = std::exchange(boundless->picked, {});
        if (!picked) return;
        rom = boundless->rom;
        patch = boundless->patch;
        items = boundless->import_items;
        animations = boundless->animations;
        boundless->running = true;
        boundless->error = false;
        boundless->message = items ? "Comprobando los objetos y sus archivos auxiliares…"
                                  : "Aplicando animaciones, iconos y gritos de Boundless…";
    }
    const auto cap = capabilities();
    std::thread([job = boundless, rom, source = *picked, target = patch, items, cap, animations] {
        std::string error;
        if (items) {
            auto table = source;
            table += ".objetos";
            std::ifstream in(table, std::ios::binary);
            std::string bytes(16 + 1024 * 8, '\0');
            if (in.read(bytes.data(), bytes.size()) && in.peek() == std::char_traits<char>::eof()) {
                const int minimum = pokemon::item_table_minimum_capacity(bytes);
                if (minimum > cap.expansion_capacity)
                    error = "Este paquete requiere Gen5 " + std::to_string(minimum) + ". Pulsa Actualizar port.";
            }
        }
        if (error.empty())
            error = items ? pokemon::rand::activate_expansion_items(rom, target, source) : prepare(rom, source, target, animations && cap.b2ma >= 1);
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
    const auto& installation = installs[edition_index];
    if (!port || installation.state != pokemon::PortState::Ready || !installation.rom ||
        (installation.rom->code != "IRES" && installation.rom->code != "IRDS")) return;
    const bool active = port->expansion_patch(game().id).has_value();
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
        body(active ? "Selecciona un paquete compatible para actualizar la expansión de esta edición."
                    : "Activa un paquete de esta edición para crear Randomlockes con la expansión.");
        if (!message.empty()) body(message.c_str(), !error);
        if (applying) {
            if (!reduced && !system_reduced)
                ImGui::ProgressBar(static_cast<float>(-ImGui::GetTime()), ImVec2(-FLT_MIN, 0), "Progreso indeterminado");
            else body("Progreso indeterminado");
        }
        const bool available = !busy && !(random_job && !random_job->done);
        if (button("Activar paquete de expansión", false, available && expanded_items)) choose_expansion_source(true);
        if (active && capabilities().b2ma >= 1) {
            std::lock_guard lock(boundless->mutex);
            ImGui::Checkbox("Incluir animaciones de movimientos de Boundless", &boundless->animations);
        } else if (active) {
            body("Actualizar port para importar las animaciones de movimientos de Boundless.");
        }
        if (active && button("Seleccionar ROM de Boundless", false, available)) choose_expansion_source(false);
        if (!expanded_items) body("Actualizar port a Gen5 106 para activar paquetes de objetos.");
    });
}

}  // namespace wl
