// Expansión Gen5 automática desde Instalación (INSTALACION_AUTOMATICA_EXPANSION.md): consulta el índice firmado,
// muestra versión, tipo de actualización y novedades, e instala, actualiza o repara con progreso y cancelación.
// La lógica (firma, receta, verificación y activación) está en wl/pokemon/rand/expansion_package.h.
#include "pokemon_view.h"
#include "wl/pokemon/rand/expansion_delta.h"
#include "wl/update.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <fstream>
#include <thread>

namespace wl {
namespace fs = std::filesystem;
namespace rand = pokemon::rand;

namespace {

void wake() {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}

// El índice se publica como recurso de una Release del repositorio del launcher (ninguna publicación automática).
std::string index_url(const std::string& override_url) {
    if (!override_url.empty()) return override_url;
    const auto repo = upd::update_repo();
    return repo.empty() ? std::string{} : "https://github.com/" + repo + "/releases/download/gen5-expansion/expansion-index.json";
}

bool fetch_text(const std::string& url, std::string& out, std::string& error) {
    if (url.empty() || !upd::allowed_url(url)) {
        error = "Este launcher no tiene configurado un origen de paquetes de expansión.";
        return false;
    }
    auto http = upd::make_winhttp_client();
    upd::HttpRequest req;
    req.url = url;
    req.max_bytes = 256 * 1024;
    const auto r = upd::fetch(*http, req);
    if (r.status != 200) {
        error = r.status == 404 ? "Todavía no hay paquetes de expansión publicados para el launcher."
              : !r.error.empty() ? r.error
              : "El servidor de paquetes respondió " + std::to_string(r.status) + ".";
        return false;
    }
    out = r.body;
    return true;
}

bool download(const std::string& url, const fs::path& part, std::uint64_t offset,
              const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& error) {
    if (!upd::allowed_url(url)) {
        error = "Origen del paquete no permitido.";
        return false;
    }
    auto http = upd::make_winhttp_client();
    upd::HttpRequest req;
    req.url = url;
    req.to_file = part;
    req.max_bytes = 128ull * 1024 * 1024;
    if (offset) req.headers.emplace_back("Range", "bytes=" + std::to_string(offset) + "-");
    req.progress = [&](std::uint64_t got, std::uint64_t total) { return progress(got, total); };
    const auto r = upd::fetch(*http, req);
    if (r.status == 416 && offset) return true;  // ya estaba completa; la huella decide
    if (r.status != 200 && r.status != 206) {
        error = r.cancelled ? "Descarga cancelada."
              : !r.error.empty() ? r.error
              : "El servidor de paquetes respondió " + std::to_string(r.status) + ".";
        return false;
    }
    return true;
}

std::string megabytes(std::uint64_t bytes) {
    char text[32];
    std::snprintf(text, sizeof text, "%.1f MB", static_cast<double>(bytes) / 1048576.0);
    return text;
}

}  // namespace

// Comprueba el índice, la ROM y la expansión activa de la edición en otro hilo. Con install, instala después
// el paquete ofrecido (casilla de la instalación de Blanco 2 / Negro 2).
void PokemonUi::View::refresh_expansion(bool install) {
    auto* port = adapter();
    if (!port) return;
    const auto rom = port->rom_image(game().id);
    const auto active = port->expansion_install_path(game().id);
    if (!rom || !active) return;
    const auto edition = std::string(game().id);
    const int capacity = capabilities().expansion_capacity;
    const auto url = index_url(prefs->get("pokemon.expansionIndex"));
    // Preferencia del jugador: instalar solas las actualizaciones recomendadas u obligatorias (nunca la primera
    // instalación ni las opcionales, que siempre las decide él).
    const bool auto_updates = prefs->get("pokemon.expansionAuto") == "1";
    {
        std::lock_guard lock(expansion_job->mutex);
        if (expansion_job->running || expansion_job->checking) return;
        expansion_job->checking = true;
        expansion_job->edition = edition;
        expansion_job->error = false;
        expansion_job->message = "Comprobando los paquetes de expansión…";
    }
    expansion_job->cancel = false;
    std::thread([job = expansion_job, edition, rom = *rom, active = *active, capacity, url, install, auto_updates] {
        std::string text, signature, error;
        rand::ExpansionIndex index;
        const bool ok = fetch_text(url, text, error) && fetch_text(url + ".sig", signature, error) &&
                        rand::parse_expansion_index(text, signature, [](const std::string& data, const std::string& sig) {
                            return upd::ecdsa_verify(upd::public_key_hex(), data, sig);
                        }, index, error);
        const auto crc = rand::crc32_of_file(rom);
        const auto installed = rand::inspect_installed_expansion(active);
        char code[5]{};
        if (std::ifstream in(rom, std::ios::binary); !in || !in.seekg(0x0C).read(code, 4)) code[0] = 0;
        rand::ExpansionStatus status;
        if (ok)
            status = rand::expansion_status(index, edition, code, crc, capacity, upd::current_version(), installed,
                                            [](const std::string& a, const std::string& b) { return upd::compare_versions(a, b); });
        std::optional<rand::ExpansionPackage> offer;
        if (status.offer) offer = *status.offer;
        {
            std::lock_guard lock(job->mutex);
            job->checking = false;
            job->checked_edition = edition;
            job->index_error = ok ? std::string{} : error;
            job->state = status.state;
            job->status_text = status.text;
            job->installed_id = status.installed_id;
            job->installed_present = installed.present;
            job->offer = offer;
            job->message.clear();
        }
        wake();
        const bool installable = offer && status.state != rand::ExpansionState::Incompatible &&
                                 status.state != rand::ExpansionState::NoPackage &&
                                 (status.state != rand::ExpansionState::UpToDate || install);
        const bool automatic = !install && auto_updates && installable &&
                               (status.state == rand::ExpansionState::UpdateAvailable || status.state == rand::ExpansionState::Obsolete) &&
                               offer->kind != rand::PackageKind::Optional;
        if (automatic) {
            std::lock_guard lock(job->mutex);
            job->message = "Instalando la actualización " + std::string(rand::package_kind_text(offer->kind)) +
                           " de la expansión (preferencia «Instalar solas las actualizaciones»).";
        }
        if ((!install && !automatic) || !installable) {
            if (install) {
                std::lock_guard lock(job->mutex);
                job->error = !ok || !installable;
                job->message = !ok ? "No se pudo instalar la expansión: " + error : status.text;
            }
            return;
        }
        {
            std::lock_guard lock(job->mutex);
            job->running = true;
            job->phase = 0;
            job->progress = job->total = 0;
        }
        const auto work = upd::updates_dir().parent_path() / "pokemon" / "descargas-expansion" / offer->id;
        const auto result = rand::install_expansion_package(*offer, rom, active, work, download, [&](const rand::PackageProgress& p) {
            std::lock_guard lock(job->mutex);
            job->phase = static_cast<int>(p.phase);
            job->progress = p.done;
            job->total = p.total;
            wake();
        }, job->cancel);
        const auto after = rand::inspect_installed_expansion(active);
        std::lock_guard lock(job->mutex);
        job->running = false;
        job->error = !result.ok && !result.cancelled;
        job->message = result.ok ? "Expansión " + offer->version + " instalada" + (result.differential ? " (actualización diferencial)" : "") +
                                       ". Las Randomlockes nuevas la usarán; las existentes conservan la suya."
                                 : result.error;
        if (result.ok) {
            job->state = rand::ExpansionState::UpToDate;
            job->status_text = "Expansión " + offer->version + " instalada y al día.";
            job->installed_id = offer->id;
            job->installed_present = after.present;
        }
        wake();
    }).detach();
}

void PokemonUi::View::expansion_card() {
    auto* port = adapter();
    const auto& installation = installs[edition_index];
    if (!port || installation.state != pokemon::PortState::Ready || !installation.rom ||
        (installation.rom->code != "IRES" && installation.rom->code != "IRDS"))
        return;
    bool checking, running, running_here, error, checked;
    int phase;
    std::uint64_t progress, total;
    std::string message, status_text, index_error, installed_id;
    rand::ExpansionState state;
    std::optional<rand::ExpansionPackage> offer;
    bool installed_present;
    {
        std::lock_guard lock(expansion_job->mutex);
        const bool mine = expansion_job->edition == game().id;
        checking = mine && expansion_job->checking;
        running = expansion_job->running;
        running_here = running && mine;
        error = mine && expansion_job->error;
        message = mine ? expansion_job->message : std::string{};
        checked = expansion_job->checked_edition == game().id;
        phase = expansion_job->phase;
        progress = expansion_job->progress;
        total = expansion_job->total;
        status_text = expansion_job->status_text;
        index_error = expansion_job->index_error;
        installed_id = expansion_job->installed_id;
        state = expansion_job->state;
        offer = expansion_job->offer;
        installed_present = expansion_job->installed_present;
    }
    // Primera visita a la pestaña: se consulta solo (sin instalar nada).
    if (!checked && !checking && !running && expansion_checked_once.insert(std::string(game().id)).second) refresh_expansion(false);
    card("##expansion", 0, [&] {
        caption("EXPANSIÓN HASTA GEN IX");
        if (running_here) {
            static const char* phases[] = {"Descargando", "Comprobando la huella", "Reconstruyendo con tu ROM", "Activando", "Terminado"};
            const auto name = phases[phase < 0 || phase > 4 ? 4 : phase];
            std::string line = name;
            if (total && phase <= 2) line += ": " + megabytes(progress) + " de " + megabytes(total);
            body(line.c_str());
            const float fraction = total && phase <= 2 ? static_cast<float>(progress) / static_cast<float>(total)
                                 : -1.f * static_cast<float>(ImGui::GetTime());
            ImGui::ProgressBar(fraction, ImVec2(-FLT_MIN, 0));
            if (button("Cancelar", false, !expansion_job->cancel.load())) expansion_job->cancel = true;
            return;
        }
        if (checking) {
            body("Comprobando los paquetes de expansión…");
            return;
        }
        if (checked && !index_error.empty()) {
            body(index_error.c_str(), false);
            body("Puedes activar un paquete a mano en «Opciones avanzadas de la expansión».");
        } else if (checked) {
            body(status_text.c_str(), state == rand::ExpansionState::UpToDate || state == rand::ExpansionState::NotInstalled);
            body(("Instalada: " + (installed_id.empty() ? std::string(installed_present ? "paquete activado a mano" : "ninguna")
                                                       : installed_id)).c_str());
            if (offer && !offer->changelog.empty() && ImGui::TreeNode("Novedades del paquete")) {
                for (const auto& line : offer->changelog) ImGui::BulletText("%s", line.c_str());
                ImGui::TreePop();
            }
        }
        if (!message.empty()) body(message.c_str(), !error);
        const bool can = checked && offer && index_error.empty() && state != rand::ExpansionState::Incompatible &&
                         state != rand::ExpansionState::NoPackage && !running && !(random_job && !random_job->done);
        const char* action = state == rand::ExpansionState::NotInstalled ? "Instalar expansión"
                           : state == rand::ExpansionState::UpToDate     ? "Reparar expansión"
                                                                         : "Actualizar expansión";
        if (can && button(action, state != rand::ExpansionState::UpToDate)) ImGui::OpenPopup("Instalar expansión");
        if (can) ImGui::SameLine();
        if (button("Buscar actualizaciones", false, !running && !checking)) refresh_expansion(false);
        bool auto_updates = prefs->get("pokemon.expansionAuto") == "1";
        if (ImGui::Checkbox("Instalar solas las actualizaciones recomendadas u obligatorias", &auto_updates))
            prefs->set("pokemon.expansionAuto", auto_updates ? "1" : "0");
        ImGui::SetNextWindowSize(ImVec2(px(460), 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Instalar expansión", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            const auto size = offer ? offer->recipe.size + offer->items.size + offer->abilities.size + offer->palettes.size : 0;
            const std::string text = "Se descargará la expansión " + (offer ? offer->version : std::string{}) + " (hasta " +
                megabytes(size) + "; menos si es una actualización pequeña) y se comprobará su firma y su huella. El paquete no "
                "contiene datos de tu cartucho: el launcher lo reconstruye con tu ROM en este equipo y no envía nada. La "
                "expansión anterior se conserva y las Randomlockes que ya tienes no cambian. Puedes cancelar.";
            body(text.c_str(), false);
            if (button(action, true)) {
                refresh_expansion(true);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (button("Volver")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    });
    if (ImGui::CollapsingHeader("Opciones avanzadas de la expansión")) boundless_card();
}

}  // namespace wl
