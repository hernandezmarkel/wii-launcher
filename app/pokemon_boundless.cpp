// Animaciones y gritos de Boundless Black 2 v1.0.4 desde el launcher: el jugador elige su copia local de la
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
__asm__(".section .rdata,\"dr\"\n"
        ".global wl_boundless_manifest_start\n"
        "wl_boundless_manifest_start:\n"
        ".incbin \"" WL_BOUNDLESS_MANIFEST "\"\n"
        ".global wl_boundless_manifest_end\n"
        "wl_boundless_manifest_end:\n"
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
    if (!fs::exists(base, ec)) {
        fs::path report = patch;
        report += ".txt";
        fs::path base_report = base;
        base_report += ".txt";
        if (!fs::copy_file(patch, base, ec) || !fs::copy_file(report, base_report, fs::copy_options::overwrite_existing, ec))
            return "No se pudo conservar la expansión sin animar.";
    }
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
    if (!overlay_boundless_sprites(target, source, manifest, std::nullopt, true, output, error, &forms))
        return error.empty() ? "La ROM no es Boundless Black 2 v1.0.4." : error;
    fs::path temporary = patch;
    temporary += ".nuevo";
    {
        std::ofstream file(temporary, std::ios::binary);
        file.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
        if (!file) return "No se pudo escribir el parche animado.";
    }
    fs::rename(temporary, patch, ec);
    if (ec) return "No se pudo sustituir el parche: " + ec.message();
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
    {
        std::lock_guard lock(boundless->mutex);
        if (boundless->pending_pick || boundless->running) return;
        boundless->pending_pick = true;
    }
    static constexpr SDL_DialogFileFilter filter{"Boundless Black 2 (.nds)", "nds"};
    SDL_ShowOpenFileDialog(boundless_picked, new std::shared_ptr<BoundlessJob>(boundless), window, &filter, 1, nullptr, false);
}

void PokemonUi::View::tick_boundless() {
    std::optional<fs::path> picked;
    {
        std::lock_guard lock(boundless->mutex);
        picked = std::exchange(boundless->picked, {});
    }
    if (!picked) return;
    auto* port = adapter();
    const auto patch = port ? port->expansion_patch(game().id) : std::nullopt;
    const auto rom = rom_paths[edition_index];
    std::lock_guard lock(boundless->mutex);
    if (!patch || rom.empty()) {
        boundless->error = true;
        boundless->message = "Primero instala la edición y prepara su expansión Gen IX.";
        return;
    }
    boundless->running = true;
    boundless->error = false;
    boundless->message = "Aplicando animaciones y gritos de Boundless…";
    std::thread([job = boundless, rom, source = *picked, target = *patch] {
        const auto error = prepare(rom, source, target);
        std::lock_guard lock(job->mutex);
        job->running = false;
        job->error = !error.empty();
        job->message = job->error ? error
                                  : "Listo. Las nuevas Randomlockes con expansión usarán las animaciones y los gritos. "
                                    "Las partidas existentes conservan su parche.";
        SDL_Event event{};
        event.type = SDL_EVENT_USER;
        SDL_PushEvent(&event);
    }).detach();
}

void PokemonUi::View::boundless_card() {
    auto* port = adapter();
    if (!port || !port->expansion_patch(game().id)) return;
    bool running = false, error = false;
    std::string message;
    {
        std::lock_guard lock(boundless->mutex);
        running = boundless->running || boundless->pending_pick;
        error = boundless->error;
        message = boundless->message;
    }
    card("##boundless", 0, [&] {
        caption("ANIMACIONES DE BOUNDLESS");
        body("Con tu copia de Boundless Black 2 v1.0.4, la expansión usa sus sprites animados (especies, megas y "
             "formas) y sus gritos. Todo se genera en este equipo; la ROM no se copia ni se envía.");
        if (!message.empty()) body(message.c_str(), !error);
        if (running && boundless->running) {
            if (!reduced && !system_reduced)
                ImGui::ProgressBar(static_cast<float>(-ImGui::GetTime()), ImVec2(-FLT_MIN, 0), "Progreso indeterminado");
            else body("Progreso indeterminado");
        }
        if (button("Seleccionar ROM de Boundless", false, !running)) choose_boundless_rom();
    });
}

}  // namespace wl
