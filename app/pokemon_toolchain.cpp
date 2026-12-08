// Instalación del GCC portátil desde el launcher: el jugador lo pide con un botón, ve el progreso y puede cancelar.
// Va a %LOCALAPPDATA%\WiiLauncher\toolchains, sin administrador, sin PATH y sin consola (wl/pokemon/toolchain.h).
#include "pokemon_view.h"
#include "wl/pokemon/toolchain.h"
#include "wl/update.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <thread>

namespace wl {
namespace fs = std::filesystem;

namespace {

// Solo HTTPS al servidor de la versión fijada; la huella se comprueba después en cualquier caso.
bool toolchain_url_allowed(const std::string& url) {
    return url.rfind("https://nuwen.net/", 0) == 0;
}

bool download(const std::string& url, const fs::path& part, std::uint64_t offset,
              const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& error) {
    if (!toolchain_url_allowed(url)) {
        error = "Origen del compilador no permitido.";
        return false;
    }
    auto http = upd::make_winhttp_client();
    upd::HttpRequest req;
    req.url = url;
    req.to_file = part;
    req.max_bytes = 512ull * 1024 * 1024;
    if (offset) req.headers.emplace_back("Range", "bytes=" + std::to_string(offset) + "-");
    std::uint64_t base = offset;
    req.progress = [&](std::uint64_t got, std::uint64_t total) {
        return progress(base + got, total ? base + total : 0);
    };
    auto r = http->get(req);
    if (r.status == 200 && offset) base = 0;  // el servidor no reanuda: se empezó de cero
    if (r.status == 416 && offset) {
        // Rango fuera del archivo: la parte guardada ya está completa o no sirve; la verificación decide.
        return true;
    }
    if (r.status != 200 && r.status != 206) {
        error = r.cancelled ? "Descarga cancelada."
              : !r.error.empty() ? r.error
              : "El servidor del compilador respondió " + std::to_string(r.status) + ".";
        return false;
    }
    return true;
}

}  // namespace

void PokemonUi::View::start_toolchain() {
    {
        std::lock_guard lock(toolchain->mutex);
        if (toolchain->running) return;
        toolchain->running = true;
        toolchain->error = toolchain->done = false;
        toolchain->progress = toolchain->total = 0;
        toolchain->phase = 0;
        toolchain->message = "Preparando…";
    }
    toolchain->cancel = false;
    std::thread([job = toolchain] {
        pokemon::GccToolchain gcc;
        auto result = gcc.install(download, [&](const pokemon::ToolchainProgress& p) {
            std::lock_guard lock(job->mutex);
            job->phase = static_cast<int>(p.phase);
            job->progress = p.done;
            job->total = p.total;
            SDL_Event event{};
            event.type = SDL_EVENT_USER;
            SDL_PushEvent(&event);
        }, job->cancel);
        std::lock_guard lock(job->mutex);
        job->running = false;
        job->done = result.ok;
        job->error = !result.ok && !result.cancelled;
        job->message = result.ok ? "Compilador listo. Ya puedes instalar o actualizar el port." : result.error;
        SDL_Event event{};
        event.type = SDL_EVENT_USER;
        SDL_PushEvent(&event);
    }).detach();
}

void PokemonUi::View::toolchain_card(bool busy) {
    const auto& spec = pokemon::default_gcc_toolchain();
    bool running, error, done;
    int phase;
    std::uint64_t progress, total;
    std::string message;
    {
        std::lock_guard lock(toolchain->mutex);
        running = toolchain->running;
        error = toolchain->error;
        done = toolchain->done;
        phase = toolchain->phase;
        progress = toolchain->progress;
        total = toolchain->total;
        message = toolchain->message;
    }
    if (!running && !done && !pokemon::GccToolchain().installed_gcc().empty()) done = true;
    if (running) {
        static const char* phases[] = {"Descargando", "Comprobando la huella", "Descomprimiendo", "Probando el compilador",
                                       "Terminado"};
        char line[160];
        if (phase == 0 && total)
            std::snprintf(line, sizeof line, "%s: %.1f de %.1f MB", phases[0], progress / 1048576.0, total / 1048576.0);
        else if (phase == 2)
            std::snprintf(line, sizeof line, "%s: %.0f MB escritos", phases[2], progress / 1048576.0);
        else
            std::snprintf(line, sizeof line, "%s…", phases[phase < 0 || phase > 4 ? 4 : phase]);
        body(line);
        const float fraction = phase == 0 && total ? static_cast<float>(progress) / static_cast<float>(total)
                             : phase >= 4 ? 1.f : -1.f * static_cast<float>(ImGui::GetTime());
        ImGui::ProgressBar(fraction, ImVec2(px(320), 0));
        if (button("Cancelar", false, !toolchain->cancel.load())) toolchain->cancel = true;
        return;
    }
    if (done) {
        body("GCC automático instalado (MinGW-w64 GCC 15.2). Se usa si no eliges otro gcc.exe.");
        return;
    }
    if (!message.empty()) body(message.c_str(), !error);
    if (button("Instalar GCC automáticamente", true, !busy)) ImGui::OpenPopup("Instalar GCC");
    ImGui::SetNextWindowSize(ImVec2(px(440), 0), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal("Instalar GCC", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const std::string text = "Se descargará " + spec.name + " desde nuwen.net (" + spec.file +
            ", unos 66 MB) y se comprobará su huella SHA-256 antes de usarlo. Ocupa unos 700 MB en "
            "%LOCALAPPDATA%\\WiiLauncher\\toolchains y lo comparten los ports. No necesita permisos de administrador "
            "ni cambia el PATH. Puedes cancelar: la descarga continúa donde se quedó.";
        body(text.c_str(), false);
        if (button("Descargar e instalar", true)) {
            start_toolchain();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (button("Volver")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

}  // namespace wl
