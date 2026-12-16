// «Copias y nube» de la biblioteca de Pokémon: la cuenta de Erronka Ports guarda las partidas de Blanco 2 / Negro 2
// (docs/account-sync/POKEMON_NUBE.md). Sin cuenta se juega igual; con cuenta, cada partida vinculada se sube sola al
// guardar y al cerrar el juego, y antes de jugar se comprueba si otro PC la avanzó.
#include "pokemon_view.h"

#include "wl/account/service.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/run_recipe.h"
#include "wl/update.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iterator>
#include <utility>

namespace wl {
using namespace pokemon;
namespace fs = std::filesystem;
using cloud::LinkState;
using cloud::PlayGate;

namespace {
void wake_cloud() {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}

std::string slots_signature(const std::vector<SaveSlot>& slots) {
    std::string s;
    for (const auto& x : slots)
        s += x.id + '|' + x.edition + '|' + x.name + '|' + std::to_string(static_cast<int>(x.mode)) + '|' +
             std::to_string(x.icon) + '|' + std::to_string(x.color) + '|' + (x.expansion ? "1" : "0") + '|' +
             std::to_string(x.config_json.size()) + '\n';
    return s;
}

// Recetas G5RR de los paquetes de expansión: se rehacen con la ROM del jugador (no llevan datos del cartucho).
constexpr const char* kExpansionRecipes = "https://github.com/hernandezmarkel/wii-launcher/releases/download/gen5-expansion-recetas/";

std::optional<fs::path> fetch_expansion(const fs::path& cache_root, const std::string& edition, const fs::path& rom,
                                        const std::string& sha256, std::uint64_t size, std::string& message) {
    namespace rand = pokemon::rand;
    if (sha256.size() != 64 || sha256.find_first_not_of("0123456789abcdef") != std::string::npos) {
        message = "Huella de expansión no válida.";
        return std::nullopt;
    }
    std::error_code ec;
    const auto dir = cache_root / "expansion-nube" / edition;
    fs::create_directories(dir, ec);
    const auto target = dir / (sha256 + ".g5rp");
    if (fs::file_size(target, ec) == size && !ec) {
        rand::RecipeBase have;
        std::string error;
        if (rand::describe_recipe_base(target, rand::RecipeBaseKind::Patch, have, error) && have.sha256 == sha256) return target;
    }
    const auto part = dir / (sha256 + ".g5rr.part");
    auto http = upd::make_winhttp_client();
    upd::HttpRequest req;
    req.url = std::string(kExpansionRecipes) + sha256 + ".g5rr";
    req.to_file = part;
    req.max_bytes = 256ull * 1024 * 1024;
    const auto r = upd::fetch(*http, req);
    if (r.status != 200) {
        fs::remove(part, ec);
        message = r.status == 404
                      ? "La expansión con la que se creó la partida (" + sha256.substr(0, 12) +
                            ") no está publicada. Cópiala desde el PC donde se creó."
                      : "No se pudo descargar la expansión de la partida" + (r.error.empty() ? std::string(".") : ": " + r.error);
        return std::nullopt;
    }
    rand::Bytes recipe;
    {
        std::ifstream in(part, std::ios::binary);
        recipe.assign(std::istreambuf_iterator<char>(in), {});
    }
    fs::remove(part, ec);
    rand::RecipeHeader header;
    if (!rand::read_run_recipe_header(recipe, header, message)) return std::nullopt;
    if (header.output_sha256 != sha256 || header.output_size != size) {
        message = "La expansión descargada no es la que pide la partida.";
        return std::nullopt;
    }
    rand::RecipeBase base;
    if (!rand::describe_recipe_base(rom, rand::RecipeBaseKind::Rom, base, message)) return std::nullopt;
    std::vector<rand::RecipeBase> matched;
    if (!rand::match_recipe_bases(header, {base}, matched, message)) return std::nullopt;
    rand::Bytes output;
    if (!rand::apply_run_recipe(matched, recipe, output, message)) return std::nullopt;
    if (rand::sha256_hex(output.data(), output.size()) != sha256) {
        message = "La expansión rehecha no coincide con su huella. No se usa.";
        return std::nullopt;
    }
    const auto tmp = dir / (sha256 + ".g5rp.tmp");
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size())) || !out.flush()) {
            fs::remove(tmp, ec);
            message = "No se pudo guardar la expansión descargada.";
            return std::nullopt;
        }
    }
    fs::rename(tmp, target, ec);
    if (ec) {
        fs::remove(tmp, ec);
        message = "No se pudo guardar la expansión descargada.";
        return std::nullopt;
    }
    return target;
}

bool cloud_edition(const std::string& edition) { return edition == "pokemon-black-2" || edition == "pokemon-white-2"; }

std::string local_time(std::int64_t unix) {
    if (unix <= 0) return "nunca";
    const std::time_t t = static_cast<std::time_t>(unix);
    std::tm tm{};
    localtime_s(&tm, &t);
    char text[32];
    std::strftime(text, sizeof text, "%d/%m/%Y %H:%M", &tm);
    return text;
}

// «2026-12-10T18:12:06.123+00:00» → hora local legible.
std::string server_time(const std::string& iso) {
    std::tm tm{};
    if (iso.size() < 19 || std::sscanf(iso.c_str(), "%d-%d-%dT%d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour,
                                       &tm.tm_min, &tm.tm_sec) != 6)
        return iso;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    return local_time(static_cast<std::int64_t>(_mkgmtime(&tm)));
}

const char* state_text(LinkState state) {
    switch (state) {
    case LinkState::Unlinked: return "Solo en este PC";
    case LinkState::OtherAccount: return "Vinculada a otra cuenta";
    case LinkState::Checking: return "Comprobando…";
    case LinkState::Synced: return "Sincronizada";
    case LinkState::Pending: return "Pendiente de subir";
    case LinkState::Conflict: return "Conflicto: elige versión";
    case LinkState::RemoteNewer: return "Hay un avance de otro PC";
    case LinkState::Error: return "Error de sincronización";
    }
    return "";
}

const char* edition_name(const std::string& id) {
    const auto* e = find_edition(id);
    return e ? e->name : id.c_str();
}
}  // namespace

void PokemonUi::set_accounts(account::AccountService* accounts) {
    view_->accounts = accounts;
    view_->start_cloud();
}

void PokemonUi::shutdown_cloud() { view_->cloud.reset(); }

void PokemonUi::View::start_cloud() {
    if (cloud || !accounts || !real_slots || mock_active() || !port) return;
    cloud_refresh_roms();
    cloud::Environment env;
    env.state_root = store.root;
    const auto roms = cloud_roms;
    env.rom = [roms](const std::string& edition) -> std::optional<fs::path> {
        std::lock_guard lock(roms->mutex);
        const auto it = roms->by_edition.find(edition);
        if (it == roms->by_edition.end() || it->second.first.empty()) return std::nullopt;
        return it->second.first;
    };
    env.rom_identity = [roms](const std::string& edition) {
        std::lock_guard lock(roms->mutex);
        const auto it = roms->by_edition.find(edition);
        return it == roms->by_edition.end() ? std::string{} : it->second.second;
    };
    const auto cache = cache_root;
    env.patches = [cache](const std::string& edition) { return cloud::find_patch_bases(cache, edition); };
    env.fetch_expansion = [cache](const std::string& edition, const fs::path& rom, const std::string& sha256,
                                  std::uint64_t size, std::string& message) {
        return fetch_expansion(cache, edition, rom, sha256, size, message);
    };
    cloud = std::make_unique<cloud::PokemonCloud>(*accounts, std::move(env), [] { wake_cloud(); });
    cloud_slots_sig = slots_signature(slots);
    cloud->set_slots(slots);
}

// ROM instalada e identidad de cada edición (se leen aquí, en el hilo de la interfaz, y la nube usa la copia).
void PokemonUi::View::cloud_refresh_roms() {
    if (!port) return;
    std::map<std::string, std::pair<fs::path, std::string>> found;
    for (const auto& install : installs) {
        if (!cloud_edition(install.edition)) continue;
        const auto rom = port->rom_image(install.edition);
        if (!rom || !install.rom) continue;
        found[install.edition] = {*rom, cloud::rom_identity(*rom, install.rom->crc32)};
    }
    std::lock_guard lock(cloud_roms->mutex);
    cloud_roms->by_edition = std::move(found);
}

void PokemonUi::View::cloud_tick() {
    if (!cloud) {
        start_cloud();
        if (!cloud) return;
    }
    if (ImGui::GetTime() >= cloud_next_roms) {
        cloud_next_roms = ImGui::GetTime() + 5.0;
        cloud_refresh_roms();
    }
    // Partidas recuperadas de la nube: se añaden a la lista (inactivas, para no chocar con la activa de la edición).
    auto recovered = cloud->take_new_slots();
    if (!recovered.empty()) {
        for (auto& s : recovered) {
            if (std::any_of(slots.begin(), slots.end(), [&](const SaveSlot& x) { return x.id == s.id; })) continue;
            if (can_activate(slots, s)) s.state = SlotState::Active;
            slots.push_back(std::move(s));
        }
        persist_slots();
    }
    const auto sig = slots_signature(slots);
    if (sig != cloud_slots_sig) {
        cloud_slots_sig = sig;
        cloud->set_slots(slots);
    }
    // Antes de jugar: la comprobación terminó.
    if (!pending_play.empty()) {
        const auto v = cloud->view();
        if (v.gate_slot == pending_play && v.gate != PlayGate::Checking && v.gate != PlayGate::None) {
            const auto id = std::exchange(pending_play, {});
            const auto gate = v.gate;
            cloud->clear_gate();
            const auto it = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& s) { return s.id == id; });
            if (it != slots.end()) {
                if (gate == PlayGate::Ready) {
                    play_slot(*it);
                    if (!v.gate_message.empty()) notice = v.gate_message;
                } else if (gate == PlayGate::Conflict) {
                    notice = v.gate_message;
                    save_filter = 4;
                } else {
                    gate_failed = id;
                    notice = v.gate_message.empty() ? "No se pudo comprobar la nube." : v.gate_message;
                }
            }
        }
    }
}

void PokemonUi::View::cloud_exited(const std::string& edition) {
    const auto it = playing.find(edition);
    if (it == playing.end()) return;
    if (cloud) cloud->game_closed(it->second);
    playing.erase(it);
}

bool PokemonUi::View::cloud_gates(const SaveSlot& slot) const {
    if (!cloud || !cloud_edition(slot.edition)) return false;
    const auto v = cloud->view();
    if (!v.signed_in) return false;
    const auto it = v.slots.find(slot.id);
    return it != v.slots.end() && it->second.state != LinkState::Unlinked && it->second.state != LinkState::OtherAccount;
}

void PokemonUi::View::play_slot(const SaveSlot& slot) {
    const auto* edition = find_edition(slot.edition);
    if (!edition) return;
    edition_index = static_cast<std::size_t>(edition - editions.data());
    notice.clear();
    gate_failed.clear();
    if (submit(PortAction::Play, real_slots ? slot_folder(slot) : slot.id, slot.mode == Mode::Randomlocke)) {
        last_slot = slot.id;
        playing[slot.edition] = slot.id;
        if (cloud) cloud->set_running(slot.id, true);
    }
}

void PokemonUi::View::continue_slot(const SaveSlot& slot) {
    if (cloud_gates(slot)) {
        pending_play = slot.id;
        cloud->prepare_play(slot.id);
    } else {
        play_slot(slot);
    }
}

void PokemonUi::View::continue_button(const SaveSlot& slot, std::size_t index) {
    const bool ready = installs[index].state == PortState::Ready && !installs[index].operation;
    const bool checking = !pending_play.empty();
    if (button(checking && pending_play == slot.id ? "Comprobando la nube…" : "Continuar partida", true, ready && !checking)) {
        gate_failed.clear();
        if (badge_needed(slot)) {
            // Randomlocke sin el parche de dificultad: se avisa antes de jugar.
            badge_prompt = slot.id;
            ImGui::OpenPopup("Parche de dificultad");
        } else {
            continue_slot(slot);
        }
    }
    badge_prompt_popup(slot, editions[index]);
    if (gate_failed == slot.id) {
        ImGui::SameLine();
        if (button("Jugar con la copia de este PC", false, ready)) play_slot(slot);
    }
}

// ---------------------------------------------------------------- pestaña «Copias y nube»

void PokemonUi::View::saves_cloud_real() {
    section("Copias y nube", "Tu cuenta de Erronka Ports guarda tus partidas de Blanco 2 y Negro 2 para seguirlas en otro PC. "
                             "Sin cuenta se juega igual; la cuenta solo hace falta para la nube.");
    if (!cloud) {
        body("La nube no está disponible: instala el port de Blanco 2 o Negro 2 primero.");
        return;
    }
    const auto v = cloud->view();
    if (!v.configured) {
        body("Esta versión del launcher no tiene la nube configurada. Tus partidas siguen guardadas en este PC.");
        return;
    }
    if (!v.signed_in) {
        body("Inicia sesión en Ajustes del launcher → Cuenta para sincronizar tus partidas. Puedes seguir jugando sin cuenta.");
        if (v.busy && !v.activity.empty()) status(v.activity.c_str());
        return;
    }
    // Estado de la cuenta.
    caption(("Cuenta: " + (v.alias.empty() ? std::string("sin nombre de usuario") : v.alias) + " · " +
             (v.online ? "En línea" : "Sin conexión: los cambios esperan en este PC") + " · Última sincronización: " +
             local_time(v.last_sync)).c_str());
    if (button("Sincronizar ahora", true, !v.busy)) cloud->sync_now();
    ImGui::SameLine();
    if (button("Actualizar lista de la nube", false, !v.busy)) cloud->refresh_games();
    if (!v.activity.empty()) status(v.activity.c_str());
    if (!v.message.empty()) status(v.message.c_str(), v.warning);

    // Partidas de este PC.
    section("Partidas de este PC");
    // Primero las vinculadas, después las que tienen guardado y al final las que aún no se han guardado nunca.
    std::vector<std::pair<int, const SaveSlot*>> order;
    for (const auto& slot : slots) {
        if (!cloud_edition(slot.edition) || slot.state == SlotState::Trash) continue;
        const auto it = v.slots.find(slot.id);
        const bool linked = it != v.slots.end() && it->second.state != LinkState::Unlinked && it->second.state != LinkState::OtherAccount;
        std::error_code ec;
        const bool saved = fs::exists(store.folder(slot) / "save.bin", ec);
        order.push_back({linked ? 0 : saved ? 1 : 2, &slot});
    }
    std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const bool any = !order.empty();
    for (const auto& [rank, slot_ptr] : order) {
        const auto& slot = *slot_ptr;
        const auto it = v.slots.find(slot.id);
        const auto st = it == v.slots.end() ? cloud::SlotStatus{} : it->second;
        ImGui::PushID(slot.id.c_str());
        const std::string edition = edition_name(slot.edition);
        body((slot.name.find(edition) == std::string::npos ? slot.name + " · " + edition : slot.name).c_str(), false);
        if (rank == 2) {
            caption("Aún sin guardado: guarda una vez en el juego para poder vincularla.");
            ImGui::Separator();
            ImGui::PopID();
            continue;
        }
        std::string line = state_text(st.state);
        if (st.last_sync) line += " · " + local_time(st.last_sync);
        status(line.c_str(), st.state == LinkState::Conflict || st.state == LinkState::Error);
        if (!st.message.empty() && st.state != LinkState::Synced) body(st.message.c_str());
        const bool open = playing.count(slot.edition) != 0;
        switch (st.state) {
        case LinkState::Unlinked:
            if (button("Vincular a mi cuenta", false, !v.busy && !open)) cloud_confirm = slot.id;
            break;
        case LinkState::OtherAccount:
            break;
        case LinkState::Conflict:
            body("La partida avanzó en otro PC y también en este. Las dos versiones están guardadas en la nube; la que no "
                 "elijas queda en el historial y la de este PC, además, en una copia local.");
            if (button("Seguir con la de este PC", true, !v.busy && !open)) cloud->resolve_conflict(slot.id, true);
            ImGui::SameLine();
            if (button("Seguir con la del otro PC", false, !v.busy && !open)) cloud->resolve_conflict(slot.id, false);
            break;
        default:
            if (button("Sincronizar", false, !v.busy)) cloud->sync_now(slot.id);
            ImGui::SameLine();
            if (button("Historial", false, !v.busy && !st.game_uuid.empty())) cloud->load_history(st.game_uuid);
            ImGui::SameLine();
            if (button("Dejar de sincronizar aquí", false, !v.busy)) cloud_unlink = slot.id;
            break;
        }
        if (cloud_confirm == slot.id) {
            body("Se hará antes una copia completa de la partida en este PC y no se modificará nada. Después se sube a tu "
                 "cuenta y se comprueba que la copia de la nube rehace exactamente esta partida. En las Randomlockes se sube "
                 "una receta pequeña: el otro PC necesita la misma ROM y la misma expansión.");
            if (button("Vincular", true, !v.busy)) {
                cloud->link(slot.id);
                cloud_confirm.clear();
            }
            ImGui::SameLine();
            if (button("Cancelar")) cloud_confirm.clear();
        }
        if (cloud_unlink == slot.id) {
            body("Este PC dejará de subir esta partida. La nube conserva todas sus copias y la partida sigue en este PC.");
            if (button("Dejar de sincronizar", true)) {
                cloud->unlink(slot.id);
                cloud_unlink.clear();
            }
            ImGui::SameLine();
            if (button("Cancelar")) cloud_unlink.clear();
        }
        ImGui::Separator();
        ImGui::PopID();
    }
    if (!any) body("No hay partidas de Blanco 2 ni Negro 2 en este PC.");

    // Partidas de la nube.
    section("Partidas en tu cuenta");
    if (!v.games_loaded) body(v.online ? "Cargando…" : "Sin conexión: la lista de la nube no está disponible.");
    else if (v.games.empty()) body("Aún no has subido ninguna partida.");
    for (const auto& game : v.games) {
        ImGui::PushID(game.game_uuid.c_str());
        const std::string game_edition = edition_name(game.edition);
        body((game.name.find(game_edition) == std::string::npos ? game.name + " · " + game_edition : game.name).c_str(), false);
        caption(("Último avance subido: " + server_time(game.updated_at) +
                 (game.local_slot.empty() ? " · No está en este PC" : " · También en este PC")).c_str());
        if (game.local_slot.empty() && button("Descargar a este PC", true, !v.busy && !playing.count(game.edition)))
            cloud->download(game.game_uuid);
        if (!game.local_slot.empty() && button("Historial", false, !v.busy)) cloud->load_history(game.game_uuid);
        if (v.history_uuid == game.game_uuid) {
            if (v.history.empty()) body("Sin copias en el historial.");
            for (const auto& rev : v.history) {
                ImGui::PushID(rev.id.c_str());
                caption((server_time(rev.created_at) + " · " + std::to_string(rev.byte_size / 1024) + " KB" +
                         (rev.device.empty() ? "" : " · equipo " + rev.device.substr(0, 8))).c_str());
                ImGui::SameLine();
                if (button("Recuperar esta", false, !v.busy && !playing.count(game.edition))) {
                    cloud_pick_uuid = game.game_uuid;
                    cloud_pick_rev = rev.id;
                }
                if (cloud_pick_rev == rev.id) {
                    body("La partida de este PC se aparta entera en una copia local (.respaldos-nube) y se sustituye por esta "
                         "versión. Si no estaba en este PC, se añade como partida nueva.");
                    if (button("Recuperar", true, !v.busy)) {
                        cloud->download(cloud_pick_uuid, cloud_pick_rev);
                        cloud_pick_rev.clear();
                    }
                    ImGui::SameLine();
                    if (button("Cancelar")) cloud_pick_rev.clear();
                }
                ImGui::PopID();
            }
        }
        ImGui::Separator();
        ImGui::PopID();
    }

    // Copias locales que hizo la nube antes de vincular o de sustituir una partida.
    if (ImGui::CollapsingHeader("Copias de seguridad de este PC")) {
        if (button("Actualizar", false, !v.busy)) cloud->refresh_backups();
        if (v.backups.empty()) body("No hay copias. Se crean al vincular una partida y antes de sustituirla por otra versión.");
        for (const auto& b : v.backups) {
            ImGui::PushID(b.path.u8string().c_str());
            caption((std::string(edition_name(b.edition)) + " · " + b.name).c_str());
            ImGui::SameLine();
            if (button("Abrir carpeta")) SDL_OpenURL(("file:///" + b.path.generic_u8string()).c_str());
            ImGui::PopID();
        }
    }
}

}  // namespace wl
