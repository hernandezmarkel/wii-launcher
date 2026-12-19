#include "ui_assets.h"
#include "pokemon_view.h"

#include "wl/adapter.h"
#include "wl/mods/json.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/toolchain.h"
#include "wl/pokemon/rand/run_migration.h"
#include "wl/update.h"
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>
#include <thread>
#include <utility>

namespace wl {
using namespace pokemon;
namespace {

constexpr const char* modes[] = {"Normal", "Randomlocke", "Dualocke"};
constexpr const char* slot_states[] = {"Activa", "Inactiva", "Archivada", "Papelera"};
constexpr const char* layouts[] = {"Preferencia del port", "Pantalla única", "Vertical", "Ventanas separadas",
    "Horizontal · pendiente", "Principal grande · pendiente"};
constexpr const char* controls[] = {"Arriba", "Abajo", "Izquierda", "Derecha", "A", "B", "X", "Y", "L", "R", "Start", "Select"};

const char* state_text(PortState state) {
    switch (state) {
        case PortState::Unavailable: return "Port pendiente de integración";
        case PortState::MissingRom: return "Sin ROM seleccionada";
        case PortState::Inspecting: return "Comprobando edición";
        case PortState::Incompatible: return "ROM incompatible";
        case PortState::NotInstalled: return "ROM verificada · falta instalación";
        case PortState::Installing: return "Instalando";
        case PortState::Cancelling: return "Cancelación solicitada";
        case PortState::Error: return "La operación falló";
        case PortState::Ready: return "Listo para jugar";
        case PortState::UpdateAvailable: return "Actualización disponible";
        case PortState::Updating: return "Actualizando";
        case PortState::Running: return "En ejecución";
        case PortState::Closing: return "Cerrando";
    }
    return "";
}
std::string encode_settings(const DsSettings& s) {
    auto j = mods::Json::object();
    j.set("layout", static_cast<int>(s.layout));
    j.set("resolution", s.resolution);
    j.set("fullscreen", s.fullscreen);
    j.set("touch", s.touch);
    j.set("continue", s.continue_saved);
    auto keyboard = mods::Json::array(), gamepad = mods::Json::array();
    for (const auto& value : s.keyboard) keyboard.push(value);
    for (const auto& value : s.gamepad) gamepad.push(value);
    j.set("keyboard", std::move(keyboard));
    j.set("gamepad", std::move(gamepad));
    return j.dump();
}

std::optional<DsSettings> decode_settings(const std::string& input) {
    mods::Json j;
    std::string error;
    if (input.empty() || !mods::parse_json(input, j, error, {4096, 4, 40, 50}) || !j.is_object()) return {};
    DsSettings state;
    auto layout = j["layout"].num();
    auto resolution = j["resolution"].num();
    if (layout < 0 || layout > static_cast<int>(ScreenLayout::Separate) || resolution < 0 || resolution > 4) return {};
    state.layout = static_cast<ScreenLayout>(layout);
    state.resolution = static_cast<int>(resolution);
    state.fullscreen = j["fullscreen"].boolean(state.fullscreen);
    state.touch = j["touch"].boolean(state.touch);
    state.continue_saved = j["continue"].boolean();
    for (std::size_t i = 0; i < state.keyboard.size(); ++i) {
        state.keyboard[i] = j["keyboard"][i].str();
        state.gamepad[i] = j["gamepad"][i].str();
    }
    return validate(state).empty() ? std::optional{state} : std::nullopt;
}
// Runtime Gen5 Recomp: WL_GEN5_EXE / WL_GEN5_CC (desarrollo) o la carpeta pokemon/gen5 junto al launcher,
// o %LOCALAPPDATA%\WiiLauncher\pokemon\runtime. Sin gen5.exe no hay proveedor y las capacidades siguen apagadas.
std::optional<Gen5Config> gen5_config() {
    namespace fs = std::filesystem;
    std::vector<fs::path> roots;
    if (const char* base = SDL_GetBasePath()) roots.push_back(fs::u8path(base) / "pokemon" / "gen5");
    const auto local = local_app_data() / "WiiLauncher" / "pokemon";
    roots.push_back(local / "runtime");
    Gen5Config c;
    std::error_code ec;
    if (const char* exe = std::getenv("WL_GEN5_EXE")) c.gen5 = fs::u8path(exe);  // desarrollo: un gen5.exe aparte
#ifdef WL_EMBED_GEN5
    // Erronka Ports lleva Gen5 enlazado: el juego es este mismo ejecutable en otro proceso (--runtime gen5).
    else {
        c.gen5 = upd::self_executable();
        c.gen5_args = {L"--runtime", L"gen5"};
    }
#else
    else for (const auto& r : roots) if (fs::is_regular_file(r / "gen5.exe", ec)) { c.gen5 = r / "gen5.exe"; break; }
#endif
    if (c.gen5.empty() || !fs::is_regular_file(c.gen5, ec)) return std::nullopt;
    if (const char* cc = std::getenv("WL_GEN5_CC")) c.cc = fs::u8path(cc);
    else for (const auto& r : roots) if (fs::is_regular_file(r / "mingw" / "bin" / "gcc.exe", ec)) { c.cc = r / "mingw" / "bin" / "gcc.exe"; break; }
    // El GCC portátil que instala el propio launcher (compartido entre ports).
    if (c.cc.empty()) c.cc = GccToolchain().installed_gcc();
    // Reutiliza el compilador que puede haber instalado el launcher de Mario Party 9.
    if (c.cc.empty()) {
        if (const char* appdata = std::getenv("LOCALAPPDATA")) {
            auto shared = fs::u8path(appdata) / "MarioParty9Online" / "build" / "deps" / "toolchain" /
                          "mingw" / "MinGW" / "bin" / "gcc.exe";
            if (fs::is_regular_file(shared, ec)) c.cc = std::move(shared);
        }
    }
    if (c.cc.empty()) {
        const auto msys = [&](const fs::path& root) {
            for (const char* subsystem : {"ucrt64", "mingw64"}) {
                const auto path = root / subsystem / "bin" / "gcc.exe";
                if (fs::is_regular_file(path, ec)) return path;
            }
            return fs::path{};
        };
        if (const char* root = std::getenv("MSYS2_ROOT"); root && *root) c.cc = msys(fs::u8path(root));
        if (c.cc.empty()) {
            if (const char* drive = std::getenv("SystemDrive"); drive && *drive)
                c.cc = msys(fs::u8path(std::string(drive) + "/msys64"));
        }
    }
    c.data_dir = local / "cache";
    c.log_dir = local / "logs";
    c.state_root = roaming_app_data() / "WiiLauncher" / "pokemon" / "saves";
    // Antes de jugar una Randomlocke: migración de «Mejores movimientos» (solo los movimientos de los entrenadores).
    c.prepare_random = [](const std::filesystem::path& dir, const std::filesystem::path& rom, std::string& message) {
        if (!prepare_random_run(dir, rom, message)) return false;
        // Partidas creadas con un paquete anterior a 139b: se avisa; la reparación es opcional (ficha de la partida).
        if (!story_items_problem(dir).empty())
            message += std::string(message.empty() ? "" : " ") + "Esta Randomlocke se creó con un paquete anterior a "
                       "Gen5 139b y la niña puede dar la Floettita en lugar del Mapa. Puedes repararla con «Reparar el "
                       "Mapa» en la ficha de la partida.";
        return true;
    };
    c.crash_context = "launcher=" + upd::current_version();
    return c;
}

// Quita la carpeta del usuario de un texto: el informe no lleva su nombre de cuenta de Windows.
std::string without_user_paths(std::string text) {
    for (const char* var : {"USERPROFILE", "LOCALAPPDATA", "APPDATA"}) {
        const char* value = std::getenv(var);
        if (!value || !*value) continue;
        for (std::string path : {std::string(value), [&] { std::string s = value; std::replace(s.begin(), s.end(), '\\', '/'); return s; }()}) {
            for (std::size_t at; (at = text.find(path)) != std::string::npos;) text.replace(at, path.size(), std::string("%") + var + "%");
        }
    }
    return text;
}

std::string tail_of(const std::filesystem::path& file, std::size_t max_bytes) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return {};
    std::string text((std::istreambuf_iterator<char>(f)), {});
    if (text.size() > max_bytes) text = "[…]" + text.substr(text.size() - max_bytes);
    return text;
}

// Junta en un .txt de Descargas los últimos informes de crash del juego y los registros de la última partida
// y la anterior. Sin guardados, ROM ni rutas personales. Devuelve el archivo o vacío si no había nada.
std::filesystem::path export_error_report(const Gen5Config& config, const std::string& edition, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    std::vector<fs::path> crashes;
    for (const auto& entry : fs::directory_iterator(config.log_dir / "crash", ec))
        if (entry.path().extension() == ".txt") crashes.push_back(entry.path());
    std::sort(crashes.begin(), crashes.end());  // Nombre con fecha y hora: el último es el más reciente.
    if (crashes.size() > 3) crashes.erase(crashes.begin(), crashes.end() - 3);
    std::string text = "Informe de errores de Pokémon (Erronka Ports " + upd::current_version() + ")\nEdición: " + edition + "\n";
    for (const auto& c : crashes) text += "\n===== " + c.filename().string() + " =====\n" + tail_of(c, 256 * 1024);
    bool any = !crashes.empty();
    // La última partida y las anteriores que conserva rotate_run_logs, de la más reciente a la más antigua.
    std::vector<fs::path> logs;
    for (const char* kind : {"-run.log", "-coliseo.log"}) {
        const auto log = config.log_dir / (edition + kind);
        logs.push_back(log);
        for (std::size_t k = 1; k <= gen5_previous_logs_kept; ++k) logs.push_back(previous_run_log(log, k));
    }
    for (const auto& log : logs) {
        if (!fs::exists(log, ec)) continue;
        any = true;
        text += "\n===== " + log.filename().string() + " (final) =====\n" + tail_of(log, 64 * 1024);
    }
    if (!any) {
        error = "No hay informes de errores ni registros de partida de esta edición.";
        return {};
    }
    fs::path folder = config.log_dir;
    if (const char* home = std::getenv("USERPROFILE"); home && fs::is_directory(fs::u8path(home) / "Downloads", ec))
        folder = fs::u8path(home) / "Downloads";
    char stamp[32];
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", std::localtime(&now));
    const auto out = folder / ("informe-errores-pokemon-" + edition + "-" + stamp + ".txt");
    std::ofstream f(out, std::ios::binary | std::ios::trunc);
    f << without_user_paths(text);
    if (!f.flush()) {
        error = "No se pudo escribir el informe en " + folder.filename().string() + ".";
        return {};
    }
    return out;
}
}  // namespace

void PokemonUi::View::init_library() {
    confirm_build = prefs->get("pokemon.confirmBuild") != "0";
    ds_global = decode_settings(prefs->get("pokemon.ds.global")).value_or(DsSettings{});
    for (std::size_t i = 0; i < editions.size(); ++i) {
        installs.emplace_back(editions[i]);
        ds_override[i] = decode_settings(prefs->get(std::string("pokemon.ds.") + editions[i].id));
    }
#ifdef WL_POKEMON_DEV
    if (!mock)
#endif
        if (auto config = gen5_config()) {
            // Partidas reales: la lista vive junto a los guardados; «principal» es la partida normal de siempre.
            store.root = config->state_root;
            std::string error;
            if (store.load(error)) {
                std::vector<std::string> pilots;
                for (const auto& e : editions) if (e.pilot) pilots.push_back(e.id);
                store.ensure_main(pilots);
                slots = store.slots;
                real_slots = true;
                if (!slots.empty()) last_slot = slots.front().id;
                // Capturas y pruebas: abrir directamente «Partidas → Copias y nube».
                if (const char* start = std::getenv("WL_POKEMON_START"); start && std::string(start) == "copias") {
                    screen = Screen::Saves;
                    save_filter = 4;
                }
            } else {
                notice = "No se pudo leer la lista de partidas: " + error;
            }
            cache_root = config->data_dir;
            port = make_gen5_adapter(std::move(*config));
        }
#ifdef WL_POKEMON_DEV
    if (mock) {
        slots = dev::saves();
        last_slot = slots.front().id;
        for (auto& install : installs) {
            if (find_edition(install.edition)->pilot) install.state = PortState::MissingRom;
        }
        if (preview == "saves") screen = Screen::Saves;
        if (preview == "slot" && !slots.empty()) { screen = Screen::Saves; slot_id = slots.front().id; }
        if (preview == "new") screen = Screen::NewGame;
        if (preview == "random" || preview == "random-advanced") {
            open_random();
            random_advanced = preview == "random-advanced";
        }
        if (preview == "ds") { screen = Screen::Edition; detail_tab = 1; }
        if (preview == "conflict") { screen = Screen::Saves; save_filter = 4; }
        if (preview == "cloud" || preview == "cloud-conflict") {
            screen = Screen::Saves;
            save_filter = 4;
            pokemon::cloud::CloudView demo;
            demo.configured = demo.signed_in = true;
            demo.alias = "MaukyH";
            demo.last_sync = 1766000000;
            demo.games_loaded = true;
            std::size_t n = 0;
            for (const auto& slot : slots) {
                pokemon::cloud::SlotStatus st;
                st.slot_id = slot.id;
                st.game_uuid = "uuid-" + slot.id;
                st.state = n == 0 ? (preview == "cloud-conflict" ? pokemon::cloud::LinkState::Conflict : pokemon::cloud::LinkState::Synced) : pokemon::cloud::LinkState::Unlinked;
                st.last_sync = 1766000000;
                demo.slots[slot.id] = st;
                if (++n == 3) break;
            }
            if (!slots.empty()) demo.games.push_back({"uuid-x", "pokemon-black-2", "Faro", "2026-12-17T19:42:06.000+00:00", "", "", pokemon::Mode::Randomlocke});
            cloud_demo = demo;
        }
    }
#endif
}

PortAdapter* PokemonUi::View::adapter() {
#ifdef WL_POKEMON_DEV
    if (mock) return mock.get();
#endif
    return port.get();
}
Capabilities PokemonUi::View::capabilities() const {
#ifdef WL_POKEMON_DEV
    if (mock) return mock->capabilities(game());
#endif
    if (port) return port->capabilities(game());
    return {};
}
void PokemonUi::View::tick_library() {
    tick_random();
    if (!mock_active()) cloud_tick();
    std::optional<FileSelection> found;
    {
        std::lock_guard lock(picker->mutex);
        found = std::exchange(picker->selection, {});
        if (std::exchange(picker->error, false)) notice = "El selector de archivos no está disponible. Prueba arrastrando el archivo.";
    }
    if (found && found->compiler) {
        std::error_code ec;
        auto name = found->path.filename().u8string();
        for (auto& ch : name) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        if ((name != "gcc.exe" && name != "x86_64-w64-mingw32-gcc.exe") ||
            !std::filesystem::is_regular_file(found->path, ec)) {
            notice = "Selecciona gcc.exe de una instalación MinGW-w64 x64.";
        } else {
            prefs->set("pokemon.compiler", found->path.u8string());
            notice = "Compilador configurado. Se comprobará al instalar o actualizar el port.";
        }
    } else if (found) inspect(std::move(*found));
    if (after_toolchain) {
        bool running, done, failed;
        std::string message;
        {
            std::lock_guard lock(toolchain->mutex);
            running = toolchain->running;
            done = toolchain->done;
            failed = toolchain->error;
            message = toolchain->message;
        }
        if (!running) {
            const auto [edition, action] = *after_toolchain;
            after_toolchain.reset();
            if (done && edition == edition_index) submit(action);
            else if (!done) notice = (failed ? "No se pudo instalar el compilador: " : "") + message;
        }
    }
    tick_boundless();
#ifdef WL_POKEMON_DEV
    if (mock && ImGui::GetTime() >= next_tick) {
        next_tick = ImGui::GetTime() + 0.32;
        mock->advance();
    }
#endif
    if (auto* p = adapter()) {
        for (const auto& event : p->drain()) {
            auto iter = std::find_if(installs.begin(), installs.end(), [&](const auto& i) { return i.edition == event.edition; });
            if (iter != installs.end() && iter->apply(event)) {
                settle_until = ImGui::GetTime() + 0.10;  // Da a las tarjetas autoredimensionables otro fotograma.
                if (event.kind == EventKind::Ready) {
                    const auto index = static_cast<std::size_t>(iter - installs.begin());
                    rom_paths[index].clear();
                    if (std::exchange(expansion_after_install[index], false)) {
                        const auto current = std::exchange(edition_index, index);
                        refresh_expansion(true);
                        edition_index = current;
                        notice = "Port instalado. Ahora se instala la expansión: puedes seguir su progreso en Instalación.";
                    }
                }
                if (event.kind == EventKind::Failed || event.kind == EventKind::Cancelled) expansion_after_install[static_cast<std::size_t>(iter - installs.begin())] = false;
                if (event.kind == EventKind::PlayRejected) notice = event.message;
                // Aviso de la migración de «Mejores movimientos» y cierres inesperados: quedan a la vista.
                if (event.kind == EventKind::Phase && (event.message.find("«Mejores movimientos»") != std::string::npos ||
                                                       event.message.find("«Reparar el Mapa»") != std::string::npos))
                    notice = event.message;
                if (event.kind == EventKind::Exited && event.message.rfind("El juego ", 0) == 0) notice = event.message;
                if (event.kind == EventKind::Exited) cloud_exited(event.edition);
            }
        }
    }
}
bool PokemonUi::View::submit(PortAction action, std::string_view profile_id, bool requires_random,
                              std::optional<ColiseumOptions> coliseum) {
    auto* p = adapter();
    if (!p) return false;
    auto& i = installs[edition_index];
    auto proposed = i;
    const auto op = next_operation++;
    if (!proposed.begin(action, op)) return false;
    const auto path = action == PortAction::Inspect || action == PortAction::Install ? rom_paths[edition_index] : std::filesystem::path{};
    std::optional<DsSettings> settings;
    if (action == PortAction::Play) settings = ds_override[edition_index].value_or(ds_global);
    std::filesystem::path compiler;
    if (action == PortAction::Install || action == PortAction::Update) {
        compiler = std::filesystem::u8path(prefs->get("pokemon.compiler"));
        if (compiler.empty())
            if (const auto config = gen5_config()) compiler = config->cc;
        // Sin ningún GCC (propio, de Mario Party 9, de MSYS2 o elegido): se instala solo y la operación sigue después.
        if (compiler.empty() && !mock_active()) {
            after_toolchain = std::make_pair(edition_index, action);
            start_toolchain();
            notice = "Falta el compilador: el launcher lo está descargando e instalando. La instalación seguirá sola.";
            return true;
        }
    }
    if (!p->submit({i.edition, op, action, path, std::string(profile_id), settings, requires_random,
                    std::move(coliseum), std::move(compiler)})) {
        notice = "No se pudo iniciar la operación. Vuelve a intentarlo.";
        return false;
    }
    i = std::move(proposed);
    next_tick = ImGui::GetTime() + 0.32;
    return true;
}

void PokemonUi::View::file_picked(void* data, const char* const* files, int) {
    using Request = std::pair<std::shared_ptr<Picker>, FileSelection>;
    std::unique_ptr<Request> req(static_cast<Request*>(data));
    {
        std::lock_guard lock(req->first->mutex);
        req->first->pending = false;
        req->first->error = !files;
        if (files && *files) {
            req->second.path = std::filesystem::u8path(*files);
            req->first->selection = std::move(req->second);
        }
    }
    SDL_Event event{};
    event.type = SDL_EVENT_USER;  // El launcher vuelve a dibujar al recibir el resultado del selector.
    SDL_PushEvent(&event);
}
void PokemonUi::View::choose_install_file(bool compiler) {
    if (!capabilities().inspect) return;
    {
        std::lock_guard lock(picker->mutex);
        if (picker->pending) return;
        picker->pending = true;
    }
    static constexpr SDL_DialogFileFilter rom_filter{"ROM Nintendo DS", "nds"};
    static constexpr SDL_DialogFileFilter gcc_filter{"Compilador MinGW-w64", "exe"};
    using Request = std::pair<std::shared_ptr<Picker>, FileSelection>;
    SDL_ShowOpenFileDialog(file_picked, new Request{picker, {edition_index, {}, compiler}}, window,
                           compiler ? &gcc_filter : &rom_filter, 1, nullptr, false);
}
void PokemonUi::View::inspect(FileSelection file) {
    auto* p = adapter();
    if (!p || file.edition >= editions.size() || !p->capabilities(editions[file.edition]).inspect) return;
    auto ext = file.path.extension().u8string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (ext != ".nds") {
        notice = "Selecciona una copia de tu cartucho en formato .nds.";
        return;
    }
    const auto current = edition_index;
    edition_index = file.edition;
    auto previous = std::exchange(rom_paths[file.edition], std::move(file.path));
    if (!submit(PortAction::Inspect)) rom_paths[file.edition] = std::move(previous);
    edition_index = current;
}
void PokemonUi::View::toggle_favorite() {
    auto& favorite = favorites[edition_index];
    favorite = !favorite;
    prefs->set(std::string("pokemon.favorite.") + game().id, favorite ? "1" : "0");
}

void PokemonUi::View::edition() {
    caption(game().region, colors.accent);
    if (button(favorites[edition_index] ? "Quitar de favoritas" : "Fijar en inicio")) toggle_favorite();
    if (!game().pilot) {
        section("Próximamente", "Esta edición aún no tiene un port disponible en el launcher.");
        return;
    }
    const char* tabs[] = {"Instalación", "Pantallas y controles", "Partidas", "Estadísticas", "Novedades"};
    const bool horizontal = ImGui::GetContentRegionAvail().x >= px(498);
    for (int tab = 0; tab < IM_ARRAYSIZE(tabs); ++tab) {
        if (tab && horizontal) ImGui::SameLine();
        if (button(tabs[tab], detail_tab == tab)) { detail_tab = tab; notice.clear(); }
    }
    ImGui::Separator();
    if (detail_tab == 0) {
        installation_page();
        expansion_card();
    }
    if (detail_tab == 1) ds_page();
    if (detail_tab == 2) saves();
    if (detail_tab == 3) show_stats();
    if (detail_tab == 4) {
        section("Novedades", "Cuando se integre el port, aquí aparecerán cambios y versiones verificados.");
        body("Las referencias de mods se guardarán por partida cuando exista un proveedor compatible.");
        button("Gestionar mods de la edición", false, false);
    }
}

void PokemonUi::View::installation_page() {
    const auto cap = capabilities();
    auto& i = installs[edition_index];
    card("##install", 0, [&] {
        caption("INSTALACIÓN LOCAL");
        heading(state_text(i.state), 21.f);
        if (i.state == PortState::Unavailable) body("Instalar y jugar estarán disponibles cuando el launcher pueda verificar el runtime de esta edición.");
        else if (i.state == PortState::MissingRom) body("Selecciona o arrastra un archivo .nds de tu propio cartucho.");
        if (i.rom) {
            body(("Revisión " + std::to_string(i.rom->revision) + " · " + i.rom->region + " · " + i.rom->code).c_str());
        }
        if (!i.message.empty()) body(i.message.c_str(), i.state != PortState::Error);
        if (!notice.empty()) status(notice.c_str(), true);
        if (i.state == PortState::Inspecting || i.state == PortState::Installing ||
            i.state == PortState::Updating || i.state == PortState::Cancelling) {
            const auto progress = i.progress.value_or(static_cast<float>(-ImGui::GetTime()));
            if (i.progress || (!reduced && !system_reduced))
                ImGui::ProgressBar(progress, ImVec2(-FLT_MIN, 0), i.progress ? nullptr : "Progreso indeterminado");
            else body("Progreso indeterminado");
        }
        const bool can_pick = cap.inspect && !i.operation && i.state != PortState::Ready && i.state != PortState::UpdateAvailable;
        if (button("Seleccionar ROM", i.state == PortState::MissingRom, can_pick)) choose_install_file();
        if (i.state == PortState::Unavailable || i.state == PortState::Ready) {
            ImGui::SameLine();
            if (button("Jugar", i.state == PortState::Ready, cap.play && i.state == PortState::Ready && !i.operation)) {
                // La partida normal activa de esta edición (la «principal» si no hay otra activa).
                const auto active = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& s) {
                    return s.edition == game().id && s.mode == Mode::Normal && s.state == SlotState::Active;
                });
                if (real_slots && active != slots.end()) {
                    if (submit(PortAction::Play, slot_folder(*active), false)) last_slot = active->id;
                } else {
                    submit(PortAction::Play);
                }
            }
        }
        const bool retry_update = i.state == PortState::Error && rom_paths[edition_index].empty() &&
                                  port && port->rom_image(i.edition).has_value();
        const bool bw2 = i.rom && (i.rom->code == "IRES" || i.rom->code == "IRDS");
        if (!retry_update && i.rom && !i.operation && (i.state == PortState::NotInstalled || i.state == PortState::Error)) {
            if (bw2) ImGui::Checkbox("Instalar también la expansión hasta Gen IX (opcional, recomendada)", &install_expansion_too);
            ImGui::SameLine();
            if (button(i.state == PortState::Error ? "Reintentar" : "Instalar", true, cap.install)) {
                if (confirm_build) { no_confirm = false; ImGui::OpenPopup("Confirmar instalación"); }
                else if (submit(PortAction::Install)) expansion_after_install[edition_index] = bw2 && install_expansion_too;
            }
        }
        if (cap.update && !i.operation && (i.state == PortState::UpdateAvailable || retry_update))
            if (button("Actualizar port", true)) submit(PortAction::Update);
        if (auto* port = adapter(); port && (i.state == PortState::Installing || i.state == PortState::Updating))
            if (button("Cancelar operación", false, cap.cancel) && port->cancel(i.edition, i.operation)) i.request_cancel();
        ImGui::SetNextWindowSize(ImVec2(px(418), 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Confirmar instalación", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            body("La instalación se genera en este equipo a partir de tu ROM y puede tardar varios minutos. El guardado usa su propio directorio.");
            if (!mock_active()) ImGui::Checkbox("Recordar mi elección", &no_confirm);
            if (button("Compilar e instalar", true, cap.install)) {
                if (no_confirm) { confirm_build = false; prefs->set("pokemon.confirmBuild", "0"); }
                if (submit(PortAction::Install)) expansion_after_install[edition_index] = bw2 && install_expansion_too;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (button("Volver")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    });
#ifdef WL_POKEMON_DEV
    if (mock && ImGui::CollapsingHeader("Escenarios del fixture local")) {
        int scenario = static_cast<int>(mock->scenario);
        const char* cases[] = {"Correcto", "Edición distinta", "Error de build"};
        if (ImGui::Combo("Resultado siguiente", &scenario, cases, 3)) mock->scenario = static_cast<dev::Scenario>(scenario);
        if (button("Inspeccionar muestra", false, !i.operation && i.state != PortState::Ready && i.state != PortState::UpdateAvailable))
            inspect({edition_index, "fixture.nds"});
        if (i.state == PortState::Ready && button("Mostrar actualización pendiente")) i.state = PortState::UpdateAvailable;
        if (i.state == PortState::Error && i.rom && button("Volver al estado de actualización")) i.state = PortState::UpdateAvailable;
    }
#endif
    section("Compilador", "La instalación necesita GCC de MinGW-w64 para Windows x64. El launcher puede instalarlo solo, o puedes elegir tu gcc.exe sin modificar el PATH.");
    toolchain_card(static_cast<bool>(i.operation));
    if (button("Elegir gcc.exe", false, cap.inspect && !i.operation)) choose_install_file(true);
    if (!prefs->get("pokemon.compiler").empty() && button("Usar detección automática", false, !i.operation)) {
        prefs->set("pokemon.compiler", "");
        notice = "Detección automática activada.";
    }
    if (button("Instalar GCC con MSYS2")) SDL_OpenURL("https://www.msys2.org/");
    section("Requisitos", "Windows x64 y gráficos compatibles con Direct3D 12 o Vulkan.");
    if (button("Copiar diagnóstico local")) {
        // Sin rutas, cuenta ni contenido del guardado: solo lo necesario para reproducir.
        auto report = "Pokémon UI / v1.1\nEdición: " + i.edition + "\nEstado: " + state_text(i.state) +
            "\nCapacidades activas: " + (cap.play ? "port Gen5 Recomp" : cap.inspect ? "inspección" : "ninguna");
        if (i.rom) {
            const char* support = i.rom->support == RomIdentity::Support::Supported ? "probada" :
                i.rom->support == RomIdentity::Support::Experimental ? "experimental" : "no compatible";
            report += "\nROM: " + i.rom->code + " rev. " + std::to_string(i.rom->revision) + " · CRC32 " + i.rom->crc32 +
                " · " + i.rom->region + " (" + support + ")";
        }
        if (!i.message.empty()) report += "\nÚltimo mensaje: " + i.message;
        if (port) report += "\nRegistros locales: %LOCALAPPDATA%\\WiiLauncher\\pokemon\\logs";
        ImGui::SetClipboardText(report.c_str());
        notice = "Diagnóstico copiado al portapapeles.";
    }
    if (port && button("Exportar informe de errores")) {
        std::string error;
        if (const auto config = gen5_config()) {
            const auto file = export_error_report(*config, i.edition, error);
            notice = file.empty() ? error : "Informe guardado en Descargas: " + file.filename().string() +
                ". Envíalo al equipo; no lleva guardados, ROM ni el nombre de tu cuenta.";
        }
    }
}

// Reparación opcional del Mapa en una Randomlocke creada con un paquete anterior a Gen5 139b. Solo con la
// confirmación del jugador; trabaja en segundo plano y nunca toca el guardado.
void PokemonUi::View::story_repair_card(const SaveSlot& slot, const Edition& edition) {
    struct Repair {
        std::mutex m;
        std::string slot, problem, result;
        bool running = false, checked = false;
    };
    static const auto shared = std::make_shared<Repair>();
    const auto state = shared;
    const auto config = gen5_config();
    auto* port = adapter();
    if (!config || !port) return;
    const auto dir = config->state_root / slot.edition / pokemon::profile_folder(slot_folder(slot)) / "random";
    std::string problem, result;
    bool running;
    {
        std::lock_guard lock(state->m);
        if (state->slot != slot.id) {
            state->slot = slot.id;
            state->checked = false;
            state->result.clear();
        }
        if (!state->checked && !state->running) {
            state->problem = story_items_problem(dir);
            state->checked = true;
        }
        problem = state->problem;
        result = state->result;
        running = state->running;
    }
    if (!result.empty()) body(result.c_str());
    if (problem.empty()) return;
    body("Esta Randomlocke se creó con un paquete de expansión anterior a Gen5 139b: la niña de Ciudad Aspertia puede "
         "dar la Floettita en lugar del Mapa.");
    const auto rom = port->rom_image(edition.id);
    if (button("Reparar el Mapa", false, !running && rom.has_value())) ImGui::OpenPopup("Reparar el Mapa");
    if (ImGui::BeginPopupModal("Reparar el Mapa", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("Se moverán las megapiedras que ocupan los números del Mapa, Zahorí, Cámara Lucha, Piedra Magma, Pluma "
             "Lunar, Caramelo Furia y Bloc amigos a sus números nuevos, como en el paquete 139b.");
        body("El guardado, la semilla y el resto de la partida no cambian. Se guarda una copia en "
             "random/respaldo-objetos-historia.");
        body("Un objeto con esos números que ya tengas pasa a ser el objeto de la historia: la Floettita que te dio la "
             "niña se convierte en el Mapa. Si conseguiste una de esas megapiedras de otra forma, también cambiará.");
        if (button("Reparar", true)) {
            {
                std::lock_guard lock(state->m);
                state->running = true;
                state->result = "Reparando la partida…";
            }
            std::thread([state, dir, rom = *rom, id = slot.id] {
                std::string message;
                repair_story_items(dir, rom, message);
                const auto after = story_items_problem(dir);
                std::lock_guard lock(state->m);
                state->running = false;
                if (state->slot == id) {
                    state->result = message;
                    state->problem = after;
                }
            }).detach();
            ImGui::CloseCurrentPopup();
        }
        if (button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// ---------------------------------------------------------------- parche de dificultad por medallas

namespace {
struct BadgeJob {
    std::mutex m;
    std::map<std::string, bool> needed;  // caché por partida: ¿le falta el parche?
    std::string running, result_slot, result, config;
};
BadgeJob& badge_job() {
    static BadgeJob job;
    return job;
}
std::optional<std::filesystem::path> badge_dir(const SaveSlot& slot, const std::string& profile) {
    const auto config = gen5_config();
    if (!config) return std::nullopt;
    return config->state_root / slot.edition / pokemon::profile_folder(profile) / "random";
}
}  // namespace

// ¿Esta Randomlocke de Blanco 2 / Negro 2 se creó sin la dificultad por medallas?
bool PokemonUi::View::badge_needed(const SaveSlot& slot) {
    if (!real_slots || mock_active() || slot.mode != Mode::Randomlocke || slot.state != SlotState::Active) return false;
    if (slot.edition != "pokemon-black-2" && slot.edition != "pokemon-white-2") return false;
    auto& job = badge_job();
    {
        std::lock_guard lock(job.m);
        if (const auto it = job.needed.find(slot.id); it != job.needed.end()) return it->second;
    }
    const auto dir = badge_dir(slot, slot_folder(slot));
    const bool needed = dir && badge_patch_needed(*dir);
    std::lock_guard lock(job.m);
    job.needed[slot.id] = needed;
    return needed;
}

void PokemonUi::View::badge_apply(const SaveSlot& slot, const Edition& edition) {
    auto* port = adapter();
    const auto rom = port ? port->rom_image(edition.id) : std::nullopt;
    const auto dir = badge_dir(slot, slot_folder(slot));
    if (!port || !rom || !dir) { notice = "No se encontró la ROM de esta edición."; return; }
    auto& job = badge_job();
    {
        std::lock_guard lock(job.m);
        if (!job.running.empty()) return;
        job.running = slot.id;
        job.result_slot = slot.id;
        job.result = "Aplicando el parche de dificultad…";
    }
    std::thread([id = slot.id, dir = *dir, rom = *rom, expansion = port->expansion_patch(edition.id)] {
        std::string message;
        apply_badge_patch(dir, rom, expansion, message);
        std::string config;
        mods::Json manifest;
        std::string error;
        if (std::ifstream in(dir / "run.json", std::ios::binary); in) {
            const std::string json((std::istreambuf_iterator<char>(in)), {});
            if (mods::parse_json(json, manifest, error, {256 * 1024, 6, 128 * 1024, 4096})) config = manifest["config"].str();
        }
        const bool still = badge_patch_needed(dir);
        auto& job = badge_job();
        std::lock_guard lock(job.m);
        job.needed[id] = still;
        job.running.clear();
        job.result_slot = id;
        job.result = message;
        job.config = config;
    }).detach();
}

// Aviso de «Continuar partida» en una Randomlocke sin el parche. «Sí» sigue adelante; «Instalar actualización» lo aplica.
void PokemonUi::View::badge_prompt_popup(const SaveSlot& slot, const Edition& edition) {
    if (ImGui::BeginPopupModal("Parche de dificultad", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("No has activado el parche de dificultad ni el random progresivo. ¿Estás seguro de que quieres continuar?");
        if (button("Sí", false)) {
            ImGui::CloseCurrentPopup();
            if (badge_prompt == slot.id) continue_slot(slot);
            badge_prompt.clear();
        }
        ImGui::SameLine();
        if (button("Instalar actualización", true)) {
            ImGui::CloseCurrentPopup();
            if (badge_prompt == slot.id) badge_apply(slot, edition);
            badge_prompt.clear();
        }
        ImGui::EndPopup();
    }
}

// Botón de la ficha de la partida: aplica la dificultad por medallas a una Randomlocke ya creada.
void PokemonUi::View::badge_card(SaveSlot& slot, const Edition& edition) {
    auto& job = badge_job();
    std::string result, config;
    bool running = false;
    {
        std::lock_guard lock(job.m);
        running = job.running == slot.id;
        if (job.result_slot == slot.id) result = job.result;
        if (job.result_slot == slot.id && !job.config.empty()) {
            config = std::move(job.config);
            job.config.clear();
        }
    }
    if (!config.empty()) slot.config_json = config;
    if (!result.empty()) body(result.c_str());
    if (running || !badge_needed(slot)) return;
    body("Esta partida se creó sin el parche de dificultad y progresión de random: los salvajes no dependen de la medalla "
         "y los jefes tienen los equipos de siempre.");
    auto* port = adapter();
    const auto rom = port ? port->rom_image(edition.id) : std::nullopt;
    if (button("Aplicar parche de dificultad y progresión de random", false, rom.has_value())) ImGui::OpenPopup("Aplicar parche de dificultad");
    if (ImGui::BeginPopupModal("Aplicar parche de dificultad", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("Los Pokémon salvajes pasan a depender de la medalla: hasta la 2.ª solo primeras etapas, hasta la 4.ª como "
             "mucho segundas y desde la 5.ª casi solo segundas y terceras.");
        body("Los líderes (desde el 3.º), el Alto Mando y el campeón tendrán seis Pokémon de su tipo, movimientos decentes "
             "y objetos a juego.");
        body("Tu guardado, tu equipo y tus capturas no cambian, pero los Pokémon de las rutas serán otros. Se guarda una copia "
             "en random/respaldo-dificultad-v1. Si algo no coincide, no se toca nada.");
        if (button("Aplicar", true)) {
            ImGui::CloseCurrentPopup();
            badge_apply(slot, edition);
        }
        ImGui::SameLine();
        if (button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// ---------------------------------------------------------------- intercambios prodigiosos en una partida creada

namespace {
struct WonderJob {
    std::mutex m;
    std::map<std::string, bool> needed;  // caché por partida: ¿le faltan los intercambios prodigiosos?
    std::map<std::string, bool> boxes_needed;  // ¿tiene intercambios prodigiosos pero no la elección desde las cajas?
    std::string running, result_slot, result, config;
};
WonderJob& wonder_job() {
    static WonderJob job;
    return job;
}
}  // namespace

// Botón de la ficha de la partida: activa los intercambios prodigiosos en una Randomlocke ya creada (como el parche de dificultad).
void PokemonUi::View::wonder_card(SaveSlot& slot, const Edition& edition) {
    if (slot.state != SlotState::Active || (slot.edition != "pokemon-black-2" && slot.edition != "pokemon-white-2")) return;
    auto& job = wonder_job();
    std::string result, config;
    bool running = false, known = false, needed = false;
    {
        std::lock_guard lock(job.m);
        running = job.running == slot.id;
        if (job.result_slot == slot.id) result = job.result;
        if (job.result_slot == slot.id && !job.config.empty()) {
            config = std::move(job.config);
            job.config.clear();
        }
        if (const auto it = job.needed.find(slot.id); it != job.needed.end()) { known = true; needed = it->second; }
    }
    if (!config.empty()) slot.config_json = config;
    if (!result.empty()) body(result.c_str());
    const auto dir = badge_dir(slot, slot_folder(slot));
    if (!known) {
        needed = dir && wonder_patch_needed(*dir);
        std::lock_guard lock(job.m);
        job.needed[slot.id] = needed;
    }
    if (running || !dir) return;
    if (!needed) {
        // La partida ya tiene intercambios prodigiosos: ofrece solo la elección desde las cajas del PC.
        bool boxes_known = false, boxes_needed = false;
        {
            std::lock_guard lock(job.m);
            if (const auto it = job.boxes_needed.find(slot.id); it != job.boxes_needed.end()) { boxes_known = true; boxes_needed = it->second; }
        }
        if (!boxes_known) {
            boxes_needed = wonder_boxes_needed(*dir);
            std::lock_guard lock(job.m);
            job.boxes_needed[slot.id] = boxes_needed;
        }
        if (!boxes_needed) return;
        auto* box_port = adapter();
        const auto box_runtime = box_port ? box_port->capabilities(edition) : Capabilities{};
        const bool box_ok = box_runtime.supports_wonder_trade_pc_boxes();
        if (!box_ok) body("Elegir desde las cajas necesita un Gen5 actualizado.");
        if (button("Activar elegir desde las cajas del PC", false, box_ok)) {
            {
                std::lock_guard lock(job.m);
                if (job.running.empty()) {
                    job.running = slot.id;
                    job.result_slot = slot.id;
                    job.result = "Activando la elección desde las cajas…";
                }
            }
            std::thread([id = slot.id, dir = *dir] {
                std::string message;
                apply_wonder_boxes_patch(dir, message);
                std::string config;
                mods::Json manifest;
                std::string error;
                if (std::ifstream in(dir / "run.json", std::ios::binary); in) {
                    const std::string json((std::istreambuf_iterator<char>(in)), {});
                    if (mods::parse_json(json, manifest, error, {256 * 1024, 6, 128 * 1024, 4096})) config = manifest["config"].str();
                }
                const bool still = wonder_boxes_needed(dir);
                auto& done = wonder_job();
                std::lock_guard lock(done.m);
                done.boxes_needed[id] = still;
                done.running.clear();
                done.result_slot = id;
                done.result = message;
                done.config = config;
            }).detach();
        }
        return;
    }
    auto* port = adapter();
    const auto rom = port ? port->rom_image(edition.id) : std::nullopt;
    const auto runtime = port ? port->capabilities(edition) : Capabilities{};
    const bool runtime_ok = runtime.wonder_trade >= 1;
    const bool boxes_available = runtime.supports_wonder_trade_pc_boxes();
    const bool can_activate = rom.has_value() && runtime_ok;
    if (!runtime_ok) body("Los intercambios prodigiosos necesitan un Gen5 actualizado.");
    static bool pc_boxes = false;
    if (button("Activar intercambios prodigiosos", false, can_activate)) {
        pc_boxes = false;
        ImGui::OpenPopup("Activar intercambios prodigiosos");
    }
    if (ImGui::BeginPopupModal("Activar intercambios prodigiosos", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("Los personajes que piden un intercambio (y Julián y Belinda) pasan a aceptar cualquier Pokémon y a darte otro al azar, "
             "de nivel parecido al tuyo y sin legendarios. Sus diálogos solo sugieren la sorpresa. Solo en las ediciones españolas.");
        body("Tu guardado, tu equipo y tus capturas no cambian. Se guarda una copia en random/respaldo-intercambios-v1. "
             "Si algo no coincide, no se toca nada.");
        ImGui::BeginDisabled(!boxes_available);
        ImGui::Checkbox(fields[static_cast<std::size_t>(Option::WonderTradePcBoxes)].name, &pc_boxes);
        ImGui::EndDisabled();
        if (!boxes_available) body("Requiere una version mas reciente del motor");
        if (button("Activar", true, can_activate)) {
            ImGui::CloseCurrentPopup();
            {
                std::lock_guard lock(job.m);
                if (job.running.empty()) {
                    job.running = slot.id;
                    job.result_slot = slot.id;
                    job.result = "Activando los intercambios prodigiosos…";
                }
            }
            std::thread([id = slot.id, dir = *dir, rom = *rom, expansion = port->expansion_patch(edition.id),
                         pc_boxes = boxes_available && pc_boxes] {
                std::string message;
                apply_wonder_patch(dir, rom, expansion, message, pc_boxes);
                std::string config;
                mods::Json manifest;
                std::string error;
                if (std::ifstream in(dir / "run.json", std::ios::binary); in) {
                    const std::string json((std::istreambuf_iterator<char>(in)), {});
                    if (mods::parse_json(json, manifest, error, {256 * 1024, 6, 128 * 1024, 4096})) config = manifest["config"].str();
                }
                const bool still = wonder_patch_needed(dir);
                auto& done = wonder_job();
                std::lock_guard lock(done.m);
                done.needed[id] = still;
                done.running.clear();
                done.result_slot = id;
                done.result = message;
                done.config = config;
            }).detach();
        }
        ImGui::SameLine();
        if (button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

void PokemonUi::View::ds_page() {
    section("Pantallas y controles", "Ajustes del launcher para aplicar cuando el port confirme las capacidades. Puedes mantener valores globales o elegir otros por edición.");
    auto& override = ds_override[edition_index];
    bool custom = override.has_value();
    const auto key = std::string("pokemon.ds.") + game().id;
    if (ImGui::Checkbox("Personalizar esta edición", &custom)) {
        if (custom) override = ds_global;
        else {
            override.reset();
            if (!mock_active()) prefs->set(key, "");
        }
    }
    auto& values = custom ? *override : ds_global;
    int layout = static_cast<int>(values.layout);
    if (ImGui::BeginCombo("Distribución DS", layouts[layout])) {
        for (int index = 0; index < static_cast<int>(ScreenLayout::LargePrimary) + 1; ++index) {
            const bool available = index <= static_cast<int>(ScreenLayout::Separate);
            ImGui::BeginDisabled(!available);
            if (ImGui::Selectable(layouts[index], layout == index)) values.layout = static_cast<ScreenLayout>(index);
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    const auto pos = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    const float w = px(122), h = px(62);
    ImGui::Dummy(ImVec2(px(262), px(138)));
    draw->AddRectFilled(pos, pos + ImVec2(px(262), px(135)), colors.surface, px(8));
    const auto screen_box = [&](float x, float y, bool upper) {
        const auto at = pos + ImVec2(px(x), px(y));
        draw->AddRectFilled(at, at + ImVec2(w, h), upper ? colors.selection : colors.raised, px(4));
        draw->AddText(at + ImVec2(px(12), px(23)), colors.ink, upper ? "Superior" : "Inferior · táctil");
    };
    if (values.layout == ScreenLayout::Separate) { screen_box(4,36,true); screen_box(136,36,false); }
    else if (values.layout == ScreenLayout::Stacked) { screen_box(70,3,true); screen_box(70,68,false); }
    else { screen_box(70,18,true); draw->AddText(pos + ImVec2(px(46),px(100)), colors.muted, "Espacio / LT para la pantalla inferior"); }
    const char* resolutions[] = {"Automática", "1×", "2×", "3×", "4×"};
    ImGui::Combo("Escala de resolución", &values.resolution, resolutions, 5);
    ImGui::Checkbox("Pantalla completa", &values.fullscreen);
    ImGui::Checkbox("Entrada táctil", &values.touch);
    ImGui::Checkbox("Continuar desde el guardado al iniciar", &values.continue_saved);
    if (ImGui::CollapsingHeader("Asignaciones de teclado y mando")) {
        body("F1 o pulsar el stick izquierdo abre los ajustes del runtime cuando exista un port. Los nombres de asignaciones son un borrador local.");
        if (ImGui::BeginTable("##bindings", 3)) {
            ImGui::TableSetupColumn("Acción", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Teclado");
            ImGui::TableSetupColumn("Mando");
            ImGui::TableHeadersRow();
            for (std::size_t n = 0; n < values.keyboard.size(); ++n) {
                ImGui::PushID(static_cast<int>(n));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(controls[n]);
                for (auto* binding : {&values.keyboard[n], &values.gamepad[n]}) {
                    ImGui::TableNextColumn();
                    ImGui::SetNextItemWidth(-FLT_MIN);
                    char field[40]{};
                    std::snprintf(field, sizeof field, "%s", binding->c_str());
                    if (ImGui::InputText(binding == &values.keyboard[n] ? "##key" : "##pad", field, sizeof field))
                        *binding = field;
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }
    const auto errors = validate(values);
    for (const auto& error : errors) status(error.c_str(), true);
    if (button("Guardar preferencias", true, errors.empty())) {
        if (!mock_active()) prefs->set(custom ? key : "pokemon.ds.global", encode_settings(values));
        notice = "Preferencias guardadas para el launcher.";
    }
    if (!notice.empty()) status(notice.c_str());
    if (button("Volver a pedir confirmación de compilación", false, !confirm_build)) {
        confirm_build = true;
        prefs->set("pokemon.confirmBuild", "1");
    }
}

bool PokemonUi::View::continue_card() {
    auto it = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& s) { return s.id == last_slot && s.state == SlotState::Active; });
    if (it == slots.end()) return false;
    card("##continue", 0, [&] {
        heading(it->name.c_str(), 18);
        body((std::string(modes[static_cast<int>(it->mode)]) + " · " + std::to_string(it->medals) + " medallas").c_str());
        if (button("Ver última partida", true)) {
            const auto* e = find_edition(it->edition);
            if (!e) return;
            edition_index = static_cast<std::size_t>(e - editions.data());
            slot_id = it->id;
            save_filter = 0;
            go(Screen::Saves);
        }
    });
    return true;
}

void PokemonUi::View::show_stats() {
    section("Estadísticas de la edición");
    if (slots.empty()) { body("No hay estadísticas verificadas de esta edición."); return; }
    for (const auto& slot : slots) if (slot.edition == game().id)
        body((slot.name + " · " + std::to_string(slot.medals) + " medallas · " + std::to_string(slot.minutes) + " min").c_str(), false);
}

bool PokemonUi::View::create_slot(Mode mode, const std::string& rival) {
    if (real_slots && !mock_active()) {
        if (!capabilities().saves || mode == Mode::Dualocke) return false;
        if (mode == Mode::Randomlocke) {
            // La partida aparece cuando el parche está generado y verificado (ver tick_random).
            start_random_slot();
            return false;
        }
        SaveSlot slot{store.new_id("normal"), game().id, new_name.data(), "", Mode::Normal, SlotState::Active, new_icon, new_color, 0, 0, {}};
        if (slot.name.empty()) slot.name = "Nueva partida";
        if (!can_activate(slots, slot)) {
            slot.state = SlotState::Inactive;
            notice = "Ya hay una aventura normal activa en esta edición. La nueva queda inactiva hasta que la actives.";
        } else last_slot = slot.id;
        slot_id = slot.id;
        slots.push_back(std::move(slot));
        persist_slots();
        return true;
    }
    if (!mock_active() || !capabilities().saves) return false;
    SaveSlot slot{"fixture-created-" + std::to_string(next_slot++), game().id, new_name.data(), rival,
        mode, SlotState::Active, new_icon, new_color, 0, 0, {}};
    if (slot.name.empty()) slot.name = "Nueva partida";
    slot.expansion = mode == Mode::Randomlocke ? random.expansion : new_expansion;
    if (mode == Mode::Randomlocke) slot.config_json = export_random(random, true);
    if (!can_activate(slots, slot)) {
        slot.state = SlotState::Inactive;
        notice = "El hueco está ocupado. Se conserva como borrador inactivo.";
    } else last_slot = slot.id;
    slot_id = slot.id;
    slots.push_back(std::move(slot));
    return true;
}

bool PokemonUi::View::action_row(const char* icon, const char* title, const char* action) {
    const float w = ImGui::GetContentRegionAvail().x;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float h = px(66.f);
    ImGui::PushID(title);
    const bool clicked = ImGui::InvisibleButton("##accion", ImVec2(w, h));
    ImGui::PopID();
    auto* d = ImGui::GetWindowDrawList();
    const bool hot = ImGui::IsItemHovered();
    d->AddRectFilled(p, ImVec2(p.x + w, p.y + h), hot ? colors.raised : colors.surface, px(18));
    d->AddRect(p, ImVec2(p.x + w, p.y + h), colors.edge, px(18), px(1));
    const float cy = p.y + h * 0.5f;
    d->AddRectFilled(ImVec2(p.x + px(16), cy - px(20)), ImVec2(p.x + px(56), cy + px(20)), colors.selection, px(12));
    ui::icon(d, icon, ImVec2(p.x + px(36), cy), px(22), colors.accent);
    ImGui::PushFont(strong, 18.f);
    d->AddText(ImVec2(p.x + px(72), cy - ImGui::GetFontSize() * 0.5f), colors.ink, title);
    ImGui::PopFont();
    ImGui::PushFont(regular, 16.f);
    const ImVec2 ts = ImGui::CalcTextSize(action);
    d->AddText(ImVec2(p.x + w - px(54) - ts.x, cy - ts.y * 0.5f), colors.muted, action);
    ImGui::PopFont();
    ui::icon(d, "derecha", ImVec2(p.x + w - px(30), cy), px(20), colors.muted);
    if (clicked) tick_sound();
    return clicked;
}

void PokemonUi::View::saves() {
    const bool edition_only = screen == Screen::Edition;
    const bool detail_open = save_filter != 4 && std::any_of(slots.begin(), slots.end(), [this, edition_only](const auto& slot) {
        return slot.id == slot_id && static_cast<int>(slot.state) == save_filter && (!edition_only || slot.edition == game().id);
    });
    if (!detail_open) {
    if (save_filter == 4 && !edition_only) { saves_cloud(); return; }
    body("Un hueco normal y otro Randomlocke activo por edición. Cada Dualocke activa tiene su propio rival.");
    if (button("Nueva partida", true, !edition_only || game().pilot)) {
        if (!game().pilot) edition_index = 0;
        if (edition_only) save_filter = 0;
        go(Screen::NewGame);
    }
    if (!notice.empty() && save_filter != 4) body(notice.c_str());
    const char* filters[] = {"Activas", "Inactivas", "Archivadas", "Papelera", "Copias y nube"};
    if (edition_only) ImGui::Combo("Vista", &save_filter, filters, 5);
    if (save_filter == 4) {
        saves_cloud();
        return;
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##buscar-partida", "Buscar partida", save_search.data(), save_search.size());
    bool has_slot = false;
    for (const auto& slot : slots) {
        if ((edition_only && slot.edition != game().id) || static_cast<int>(slot.state) != save_filter ||
            !matches(slot.name, save_search.data())) continue;
        has_slot = true;
        ImGui::PushID(slot.id.c_str());
        {
            // Fila de partida del diseño: nombre, resumen y flecha.
            const float w = ImGui::GetContentRegionAvail().x;
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const float h = px(76.f);
            const bool chosen = slot_id == slot.id;
            if (ImGui::InvisibleButton("##slot", ImVec2(w, h))) { slot_id = slot.id; tick_sound(); }
            auto* d = ImGui::GetWindowDrawList();
            const bool hot = ImGui::IsItemHovered();
            d->AddRectFilled(p, ImVec2(p.x + w, p.y + h), chosen ? colors.selection : hot ? colors.raised : colors.surface, px(18));
            d->AddRect(p, ImVec2(p.x + w, p.y + h), chosen ? colors.accent : colors.edge, px(18), px(1));
            const auto* e = find_edition(slot.edition);
            ImGui::PushFont(strong, 20.f);
            d->AddText(ImVec2(p.x + px(24), p.y + px(12)), colors.ink, slot.name.c_str());
            ImGui::PopFont();
            ImGui::PushFont(regular, 15.f);
            const std::string line = std::string(e ? e->name : "") + "  ·  " + modes[static_cast<int>(slot.mode)] + "  ·  " + std::to_string(slot.medals) +
                " medallas  ·  " + std::to_string(slot.minutes / 60) + " h " + std::to_string(slot.minutes % 60) + " min";
            d->AddText(ImVec2(p.x + px(24), p.y + px(42)), colors.muted, line.c_str());
            ImGui::PopFont();
            ui::icon(d, "derecha", ImVec2(p.x + w - px(28), p.y + h * 0.5f), px(22), colors.muted);
        }
        ImGui::PopID();
    }
    if (!has_slot) body(capabilities().saves ? "No hay partidas en esta vista." : "Los guardados de Pokémon estarán disponibles al integrar un proveedor.");
    }
    auto found = std::find_if(slots.begin(), slots.end(), [this, edition_only](const auto& slot) {
        return slot.id == slot_id && static_cast<int>(slot.state) == save_filter && (!edition_only || slot.edition == game().id);
    });
    if (found == slots.end()) return;
    auto& slot = *found;
    const auto* edition = find_edition(slot.edition);
    if (!edition) return;
    {
        // Cabecera de la partida abierta, como en el diseño.
        auto* d = ImGui::GetWindowDrawList();
        const float w = ImGui::GetContentRegionAvail().x;
        const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + w, p.y + px(96.f));
        d->AddRectFilled(p, q, IM_COL32(18, 52, 56, 255), px(20));
        ui::draw_cover(d, ui::image("banner_day"), ImVec2(p.x + w * 0.35f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 150));
        d->AddRect(p, q, IM_COL32(48, 100, 96, 255), px(20), px(1));
        ImGui::PushFont(strong, 30.f);
        const std::string head = std::string(edition->name) + "  ·  " + modes[static_cast<int>(slot.mode)];
        d->AddText(ImVec2(p.x + px(24), p.y + px(14)), colors.ink, head.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 17.f);
        const std::string sub = std::to_string(slot.medals) + " medallas  ·  " + std::to_string(slot.minutes / 60) + " h " + std::to_string(slot.minutes % 60) + " min  ·  " + slot_states[static_cast<int>(slot.state)];
        d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(230, 240, 245, 255), sub.c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(w, px(106.f)));
    }
    if (button("Volver a la lista")) { slot_id.clear(); return; }
    if (slot.state == SlotState::Active) {
        const auto index = static_cast<std::size_t>(edition - editions.data());
        const auto& install = installs[index];
        const bool spanish_bw2 = install.rom && (install.rom->code == "IRDS" || install.rom->code == "IRES");
        continue_button(slot, index);
        if (real_slots && !mock_active() && slot.mode != Mode::Dualocke && port
            && port->capabilities(*edition).direct_coliseum && spanish_bw2) {
            if (button("Coliseo privado", false, install.state == PortState::Ready && !install.operation))
                ImGui::OpenPopup("Coliseo privado");
            coliseum_popup(slot, index);
        }
        if (real_slots && !mock_active() && slot.mode == Mode::Randomlocke) badge_card(slot, *edition);
        if (real_slots && !mock_active() && slot.mode == Mode::Randomlocke && spanish_bw2) wonder_card(slot, *edition);
        if (real_slots && !mock_active() && slot.mode == Mode::Randomlocke) story_repair_card(slot, *edition);
        if (real_slots && !mock_active() && (slot.edition == "pokemon-black-2" || slot.edition == "pokemon-white-2") &&
            action_row("editar", "Editar con PKHeX", "Abrir editor")) open_pkhex(slot);
        if (action_row("fijar", slot.pinned ? "Quitar de Inicio" : "Fijar en inicio", slot.pinned ? "Fijada" : "Fijar")) slot.pinned = !slot.pinned;
        if (action_row("archivo", "Archivar partida", "Archivar")) { slot.state = SlotState::Archived; slot.pinned = false; }
    } else if (slot.state != SlotState::Trash) {
        const bool activable = can_activate(slots, slot);
        if (button("Activar", false, activable)) slot.state = SlotState::Active;
        if (!activable)
            body("Ya hay otra partida activa de esta edición y modalidad. Archívala primero para activar esta.");
    }
    if (slot.mode == Mode::Dualocke && !slot.rival_id.empty() && slot.state != SlotState::Trash &&
        button("Ver Dualocke de demostración")) {
        edition_index = static_cast<std::size_t>(edition - editions.data());
        load_dual(slot);
        go(Screen::Dual);
    }
    if (slot.state != SlotState::Trash) {
        if (action_row("papelera", "Mover a la papelera", "Mover")) { slot.state = SlotState::Trash; slot.pinned = false; }
        if (real_slots && !mock_active() && action_row("duplicar", "Duplicar como copia inactiva", "Duplicar")) {
            // Copia real de la carpeta (guardado y, si la hay, la partida aleatoria) como partida inactiva.
            SaveSlot copy;
            std::string error;
            store.slots = slots;
            if (store.duplicate(slot, copy, error)) {
                slots = store.slots;
                slot_id = copy.id;
                save_filter = 1;
                persist_slots();
            } else notice = error;
            return;
        }
        if (!real_slots && action_row("duplicar", "Duplicar como copia inactiva", "Duplicar")) {
            auto duplicate = inactive_copy(slot, "fixture-copy-" + std::to_string(next_slot++));
            slot_id = duplicate.id;
            slots.push_back(std::move(duplicate));
            save_filter = 1;
            return;
        }
    } else {
        if (button("Restaurar como inactiva")) slot.state = SlotState::Inactive;
        if (real_slots && !mock_active()) {
            body("Las partidas de la papelera conservan su guardado en este PC. Puedes restaurarlas cuando quieras.");
            return;
        }
        if (button("Borrar definitivamente")) ImGui::OpenPopup("Borrar partida de demostración");
        ImGui::SetNextWindowSize(ImVec2(px(418), 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Borrar partida de demostración", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            body("Esta acción elimina el fixture seleccionado de la sesión.");
            if (button("Borrar fixture", true)) { slots.erase(found); slot_id.clear(); ImGui::CloseCurrentPopup(); }
            ImGui::SameLine();
            if (button("Volver")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
}

void PokemonUi::View::coliseum_popup(const SaveSlot& slot, std::size_t edition) {
    ImGui::SetNextWindowSize(ImVec2(px(400), 0), ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal("Coliseo privado", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    if (ImGui::RadioButton("Alojar", !coliseum_guest)) coliseum_guest = false;
    ImGui::SameLine();
    if (ImGui::RadioButton("Unirse", coliseum_guest)) coliseum_guest = true;
    if (coliseum_guest) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##coliseo-ip", "IP del anfitrión", coliseum_address.data(), coliseum_address.size());
    }
    ImGui::InputInt("Puerto TCP", &coliseum_port, 0);
    ImGui::Checkbox("Combate doble", &coliseum_doubles);
    body("Usa una partida guardada. Ambos jugadores confirman con L+R+Select desde el mapa. El guardado queda protegido durante la sesión.");
    const bool valid = coliseum_port > 0 && coliseum_port <= 65535
        && (!coliseum_guest || coliseum_address[0] != '\0');
    if (!valid) status("Escribe un puerto entre 1 y 65535 y la IP si te unes.", true);
    if (button(coliseum_guest ? "Conectar" : "Escuchar", true, valid)) {
        ColiseumOptions config;
        config.port = coliseum_port;
        config.doubles = coliseum_doubles;
        if (coliseum_guest) config.host_address = coliseum_address.data();
        edition_index = edition;
        notice.clear();
        if (submit(PortAction::Play, slot_folder(slot), slot.mode == Mode::Randomlocke, std::move(config))) {
            last_slot = slot.id;
            playing[slot.edition] = slot.id;
            if (cloud) cloud->set_running(slot.id, true);
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::SameLine();
    if (button("Volver")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

void PokemonUi::View::saves_cloud() {
    if (!mock_active() || cloud_demo) {
        saves_cloud_real();
        if (!notice.empty()) status(notice.c_str());
        return;
    }
    section("Copias y sincronización");
    body("El guardado local se sincronizará al guardar y al cerrar. Los archivos en uso requieren una copia consistente.");
    if (!mock_active()) {
        button("Crear copia manual", false, false);
        ImGui::SameLine();
        button("Importar guardado", false, false);
        ImGui::SameLine();
        button("Exportar guardado y configuración", false, false);
        body("La importación, exportación y recuperación en otro PC requieren el servicio de guardados de Pokémon. La nube solo recibe guardados y referencias autorizadas.");
    }
#ifdef WL_POKEMON_DEV
    if (mock) {
        ImGui::Checkbox("Simular sin conexión", &cloud_offline);
        status(cloud_offline ? "Cambios en cola (demo)" : "Servicio disponible (demo)");
        const SaveSlot* source = nullptr;
        if (!slots.empty()) {
            backup_target = std::min(backup_target, slots.size() - 1);
            if (ImGui::BeginCombo("Partida de prueba", slots[backup_target].name.c_str())) {
                for (std::size_t index = 0; index < slots.size(); ++index) {
                    ImGui::PushID(slots[index].id.c_str());
                    if (ImGui::Selectable(slots[index].name.c_str(), index == backup_target)) backup_target = index;
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            source = &slots[backup_target];
        }
        if (button("Crear copia manual (demo)", false, source && backups.size() < 20)) {
            const std::string id = "backup-fixture-" + std::to_string(next_slot++);
            backups.push_back({{id, {}, "24/11/2026 · 19:30", "fixture-v1", source->medals, source->minutes},
                source->id, source->name, source->mode == Mode::Dualocke, true});
            notice = "Copia de demostración creada.";
        }
        if (button("Importar guardado de muestra", false, source != nullptr)) ImGui::OpenPopup("Importar guardado");
        ImGui::SetNextWindowSize(ImVec2(px(418), 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Importar guardado", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            body("La muestra de demostración se conserva como copia inactiva. Un guardado importado no recupera la semilla original.");
            if (button("Crear copia inactiva (demo)", true, source != nullptr)) {
                auto copy = inactive_copy(*source, "fixture-import-" + std::to_string(next_slot++));
                copy.config_json.clear();
                slots.push_back(std::move(copy));
                source = &slots[backup_target];
                notice = "Se añadió una copia inactiva de demostración.";
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (button("Volver")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        if (ImGui::CollapsingHeader("Exportación y cambio de PC")) {
            body("La exportación incluye el guardado, configuración, semilla disponible y referencias de mods del titular. En otro PC se vuelve a identificar la ROM local.");
            if (button("Copiar manifiesto de ejemplo", false, source != nullptr)) {
                auto data = mods::Json::object();
                data.set("schema", schema_version);
                data.set("kind", "wii-launcher.pokemon.save-fixture");
                data.set("edition", source->edition);
                data.set("medals", source->medals);
                data.set("modRefs", mods::Json::array());
                ImGui::SetClipboardText(data.dump().c_str());
                notice = "Manifiesto sintético copiado. La muestra no contiene archivos de guardado.";
            }
            if (button("Comprobar requisitos en otro PC (demo)", false, !cloud_offline))
                notice = "Fixture recuperable. Comprueba la ROM local y el runtime de la edición antes de jugar.";
        }
        if (!backups.empty() && ImGui::CollapsingHeader("Copias disponibles", ImGuiTreeNodeFlags_DefaultOpen)) {
            for (const auto& backup : backups) {
                ImGui::PushID(backup.revision.id.c_str());
                body((backup.profile_name + " · " + backup.revision.date + (backup.manual ? " · Manual" : " · Automática")).c_str());
                if (button("Preparar restauración (demo)")) {
                    restore_version = backup.revision.id;
                    restore_requested = restore_approved = false;
                }
                if (restore_version == backup.revision.id) {
                    if (backup.dual) {
                        if (button("Solicitar aprobación (demo)", false, !restore_requested && !cloud_offline)) restore_requested = true;
                        if (restore_requested && !restore_approved) {
                            status("Pendiente de aprobación del rival");
                            if (button("Aprobar como rival (demo)", false, !cloud_offline)) restore_approved = true;
                        }
                    }
                    if (button("Restaurar copia (demo)", true, !backup.dual || restore_approved)) {
                        restore_version.clear();
                        notice = "Restauración simulada. Las revisiones anteriores se conservan.";
                    }
                }
                ImGui::PopID();
            }
        }
        section("Demostración de conflicto");
        if (ImGui::CollapsingHeader("Comparar revisiones local y nube", ImGuiTreeNodeFlags_DefaultOpen)) {
            const SaveConflict conflict{"fixture-normal",{"r-4","r-3","24/11/2026 · 19:05","fixture-v1",2,224},
                {"r-5","r-3","24/11/2026 · 19:28","fixture-v1",3,249},false,false};
            if (ImGui::BeginTable("##revisions", 2, ImGuiTableFlags_BordersInnerV)) {
                for (const auto* rev : {&conflict.local, &conflict.cloud}) {
                    ImGui::TableNextColumn();
                    heading(rev == &conflict.local ? "Local" : "Nube", 17);
                    body((rev->date + " · " + rev->runtime).c_str());
                    body((std::to_string(rev->medals) + " medallas · " + std::to_string(rev->minutes) + " min").c_str());
                }
                ImGui::EndTable();
            }
            if (button("Simular copia de ambas versiones", false, !conflict_backup)) {
                backups.push_back({conflict.local, conflict.profile_id, "Revisión local", false, false});
                backups.push_back({conflict.cloud, conflict.profile_id, "Revisión nube", false, false});
                conflict_backup = true;
            }
            if (button("Conservar local (demo)", true, conflict_backup)) notice = "Conflicto simulado resuelto a favor de la copia local.";
            ImGui::SameLine();
            if (button("Conservar nube (demo)", false, conflict_backup)) notice = "Conflicto simulado resuelto a favor de la nube.";
            body("Restaurar una Dualocke requiere la aprobación del rival.");
        }
    }
#endif
    if (!notice.empty()) status(notice.c_str());
}

bool PokemonUi::View::mock_active() const {
#ifdef WL_POKEMON_DEV
    return mock != nullptr;
#else
    return false;
#endif
}


void PokemonUi::View::new_game() {
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const ImU32 info_bg = IM_COL32(20, 38, 59, 255), info = IM_COL32(120, 182, 255, 255);
    // Aviso según la modalidad.
    const char* tip_title = new_mode == Mode::Normal ? "Aventura original" : new_mode == Mode::Randomlocke ? "Aventura aleatoria" : "Aventura compartida";
    const char* tip = new_mode == Mode::Normal ? "Un espacio normal por edición. Podrás crear una Randomlocke aparte."
                    : new_mode == Mode::Randomlocke ? "Configura las reglas y el parche se genera antes de empezar."
                                                    : "Elige un rival y acuerda las reglas de vuestro desafío.";
    d->AddRectFilled(o, ImVec2(o.x + width, o.y + px(83)), info_bg, px(20));
    ui::icon(d, "partidas", ImVec2(o.x + px(36), o.y + px(41)), px(26), info);
    ImGui::PushFont(strong, 18.5f);
    d->AddText(ImVec2(o.x + px(66), o.y + px(15)), info, tip_title);
    ImGui::PopFont();
    ImGui::PushFont(regular, 15.5f);
    d->AddText(ImVec2(o.x + px(66), o.y + px(44)), colors.ink, tip);
    ImGui::PopFont();
    const bool show_exp = new_mode != Mode::Normal;
    const int rows = 5 + (show_exp ? 1 : 0);
    const float rh = 68.f;
    const ImVec2 c0(o.x, o.y + px(105));
    d->AddRectFilled(c0, ImVec2(c0.x + width, c0.y + px(rh) * rows), colors.surface, px(20));
    d->AddRect(c0, ImVec2(c0.x + width, c0.y + px(rh) * rows), colors.edge, px(20), px(1));
    int row = 0;
    const auto label = [&](const char* text) {
        const ImVec2 p(c0.x, c0.y + px(rh) * row);
        ImGui::PushFont(strong, 18.f);
        d->AddText(ImVec2(p.x + px(28), p.y + px(rh) * 0.5f - ImGui::GetFontSize() * 0.5f), colors.ink, text);
        ImGui::PopFont();
        if (row < rows - 1) d->AddLine(ImVec2(p.x + px(20), p.y + px(rh)), ImVec2(p.x + width - px(20), p.y + px(rh)), colors.edge);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 240), p.y + (px(rh) - px(44)) * 0.5f));
        ImGui::SetNextItemWidth(px(240));
        ++row;
    };
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(16), px(11)));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(12));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    ImGui::PushStyleColor(ImGuiCol_Border, colors.edge);
    ImGui::PushFont(regular, 17.f);
    const char* pilots[] = {editions[0].name, editions[1].name};
    int game_index = static_cast<int>(std::min(edition_index, static_cast<std::size_t>(1)));
    label("Edición");
    if (ImGui::Combo("##edicion", &game_index, pilots, 2)) edition_index = static_cast<std::size_t>(game_index);
    int mode = static_cast<int>(new_mode);
    label("Modalidad");
    ImGui::Combo("##modalidad", &mode, modes, 3);
    new_mode = static_cast<Mode>(mode);
    label("Nombre");
    ImGui::InputTextWithHint("##nombre", "Nombre de tu aventura", new_name.data(), new_name.size());
    const char* icons[] = {"Faro", "Brújula", "Montaña"}, *hues[] = {"Azul", "Ámbar", "Verde"};
    label("Icono");
    ImGui::Combo("##icono", &new_icon, icons, 3);
    label("Color");
    ImGui::Combo("##color", &new_color, hues, 3);
    // La expansión llega a la partida en el parche de la Randomlocke; una partida normal no lleva parche.
    if (new_mode == Mode::Normal) new_expansion = false;
    if (show_exp) {
        label("Expansión de especies");
        ImGui::Checkbox("Hasta Gen IX", &new_expansion);
    }
    ImGui::PopFont();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
    ImGui::SetCursorScreenPos(ImVec2(o.x, c0.y + px(rh) * rows + px(14)));
    if (show_exp) {
        body(capabilities().expansion
                 ? "La partida usará la expansión preparada para esta edición, con las animaciones de Boundless si ya las aplicaste en Instalación."
                 : "No disponible en esta edición: hace falta instalarla y preparar su expansión Gen IX con un motor compatible.");
    }
    if (new_mode == Mode::Normal && !capabilities().saves) body("Crear y jugar requiere el servicio de partidas de Pokémon.");
    // Pie
    const float fy = std::max(ImGui::GetCursorScreenPos().y + px(20), ImGui::GetWindowPos().y + ImGui::GetWindowHeight() - px(89));
    d->AddLine(ImVec2(o.x, fy), ImVec2(o.x + width, fy), colors.edge);
    const char* main_label = new_mode == Mode::Randomlocke ? "Configurar Randomlocke" : new_mode == Mode::Dualocke ? "Configurar Dualocke" : "Crear partida";
    const float mw = px(new_mode == Mode::Normal ? 190.f : 270.f);
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - mw, fy + px(18)));
    if (new_mode == Mode::Randomlocke) {
        if (button(main_label, true, true, mw)) open_random();
    } else if (new_mode == Mode::Dualocke) {
        if (button(main_label, true, true, mw)) begin_dual();
    } else if (button(main_label, true, capabilities().saves && (!new_expansion || capabilities().expansion), mw) && create_slot(new_mode)) {
        save_filter = static_cast<int>(slots.back().state);
        go(Screen::Saves);
    }
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - mw - px(10 + 140), fy + px(18)));
    if (button("Volver", false, true, px(140))) go(Screen::Saves);
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
}
// (el espacio de nombres anidado se cierra al final del archivo)

void PokemonUi::View::info_banner(const char* icon, const char* title, const char* text) {
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(0, px(14)));
    const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(83.f));
    d->AddRectFilled(p, q, IM_COL32(22, 38, 58, 255), px(20));
    ui::icon(d, icon, ImVec2(p.x + px(40), p.y + px(41)), px(30), IM_COL32(140, 200, 255, 255));
    ImGui::PushFont(strong, 21.f);
    d->AddText(ImVec2(p.x + px(72), p.y + px(12)), IM_COL32(140, 200, 255, 255), title);
    ImGui::PopFont();
    ImGui::PushFont(regular, 16.f);
    d->AddText(ImVec2(p.x + px(72), p.y + px(46)), colors.ink, text);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(width, px(99.f)));
}

bool PokemonUi::View::toggle_row(const char* label, bool* value) {
    const float w = ImGui::GetContentRegionAvail().x;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float h = px(60.f);
    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##interruptor", ImVec2(w, h));
    ImGui::PopID();
    auto* d = ImGui::GetWindowDrawList();
    const float cy = p.y + h * 0.5f;
    ImGui::PushFont(strong, 18.f);
    d->AddText(ImVec2(p.x + px(8), cy - ImGui::GetFontSize() * 0.5f), colors.ink, label);
    ImGui::PopFont();
    const float tw = px(46), th = px(26), x1 = p.x + w - px(8);
    d->AddRectFilled(ImVec2(x1 - tw, cy - th * 0.5f), ImVec2(x1, cy + th * 0.5f), *value ? colors.accent : colors.raised, th * 0.5f);
    d->AddCircleFilled(ImVec2(*value ? x1 - th * 0.5f : x1 - tw + th * 0.5f, cy), px(10), *value ? colors.accent_ink : colors.ink);
    d->AddLine(ImVec2(p.x, p.y + h), ImVec2(p.x + w, p.y + h), colors.edge);
    if (clicked) { *value = !*value; tick_sound(); }
    return clicked;
}
}  // namespace wl

namespace wl {
void PokemonUi::View::form_row_begin(const char* label, const char* hint) {
    form_row_y = ImGui::GetCursorScreenPos().y;
    const float x = ImGui::GetCursorScreenPos().x, w = ImGui::GetContentRegionAvail().x;
    auto* d = ImGui::GetWindowDrawList();
    const float h = px(hint ? 76.f : 64.f);
    ImGui::PushFont(strong, 18.f);
    d->AddText(ImVec2(x + px(8), form_row_y + (hint ? px(12) : h * 0.5f - ImGui::GetFontSize() * 0.5f)), colors.ink, label);
    ImGui::PopFont();
    if (hint) {
        ImGui::PushFont(regular, 15.f);
        d->AddText(ImVec2(x + px(8), form_row_y + px(40)), colors.muted, hint);
        ImGui::PopFont();
    }
    form_row_h = h;
    const float cw = px(250.f);
    ImGui::SetCursorScreenPos(ImVec2(x + w - cw - px(8), form_row_y + (h - ImGui::GetFrameHeight()) * 0.5f));
    ImGui::SetNextItemWidth(cw);
}

void PokemonUi::View::form_row_end() {
    const float x = ImGui::GetWindowPos().x;
    (void)x;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    (void)p;
    const float left = ImGui::GetCursorStartPos().x + ImGui::GetWindowPos().x - ImGui::GetScrollX();
    const float w = ImGui::GetContentRegionAvail().x;
    auto* d = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(ImVec2(left, form_row_y + form_row_h));
    d->AddLine(ImVec2(left, form_row_y + form_row_h), ImVec2(left + w, form_row_y + form_row_h), colors.edge);
    ImGui::Dummy(ImVec2(w, 0));
}

int PokemonUi::View::step_footer(const char* back, const char* next, bool next_enabled) {
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(0, px(10)));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), colors.edge);
    ImGui::Dummy(ImVec2(0, px(12)));
    const float nw = px(190.f), bw = px(110.f), y = ImGui::GetCursorScreenPos().y;
    int result = 0;
    ImGui::SetCursorScreenPos(ImVec2(p.x + w - nw - bw - px(10), y));
    if (back && button(back, false, true, bw)) result = -1;
    ImGui::SetCursorScreenPos(ImVec2(p.x + w - nw, y));
    if (next && button(next, true, next_enabled, nw)) result = 1;
    ImGui::Dummy(ImVec2(w, px(8)));
    return result;
}
}  // namespace wl
