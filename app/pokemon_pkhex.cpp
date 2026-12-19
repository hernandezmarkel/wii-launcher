// Sección «PKHeX» de Pokémon: editor de partidas de Blanco 2 / Negro 2 integrado en Erronka Ports.
// Implementación propia (pokemon/savedit), sin código de PKHeX. Todo se edita en memoria y solo se escribe al
// pulsar «Guardar», con copia de seguridad, comprobación de que el juego está cerrado y sustitución atómica.
#include "pokemon_view.h"
#include "ui_assets.h"

#include "wl/adapter.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/savedit/editor.h"
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

namespace wl {
using namespace pokemon;
namespace se = pokemon::savedit;
namespace fs = std::filesystem;

namespace {

bool gen5_edition(std::string_view id) { return id == "pokemon-black-2" || id == "pokemon-white-2"; }
const char* edition_label(std::string_view id) { return id == "pokemon-black-2" ? "Negro 2" : id == "pokemon-white-2" ? "Blanco 2" : "?"; }

struct PickOption {
    int id = 0;
    std::string label, search;
};

std::string fold(std::string s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            const unsigned char d = static_cast<unsigned char>(s[++i]);
            const char* map = "aaaaaaaceeeeiiiidnooooo/ouuuuy";  // 0xA0..0xBD
            if (d >= 0x80 && d <= 0x9D) out += static_cast<char>(std::tolower(map[d - 0x80]));
            else if (d >= 0xA0 && d <= 0xBD) out += map[d - 0xA0];
            continue;
        }
        out += static_cast<char>(std::tolower(c));
    }
    return out;
}

std::string hours_text(int h, int m, int s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%d:%02d:%02d", h, m, s);
    return buf;
}

}  // namespace

// Estado del editor (vive mientras el launcher está abierto; la sesión se conserva al cambiar de pantalla).
struct PokemonUi::View::Pkhex {
    struct Job {
        std::mutex m;
        bool running = false, done = false, ok = false;
        std::string error;
        std::shared_ptr<const se::Catalog> catalog;
        std::string key;
    };
    struct Dialog {
        std::mutex m;
        std::optional<fs::path> picked;
        bool pending = false;
        int purpose = 0;  // 1 abrir guardado externo, 2 importar Pokémon, 3 exportar
    };
    // Origen de la sesión
    std::string label, edition, slot_id;
    fs::path save, random_dir, rom;
    bool external = false;
    se::Session session;
    std::map<std::string, std::shared_ptr<const se::Catalog>> catalogs;
    std::shared_ptr<Job> job;
    std::shared_ptr<Dialog> dialog = std::make_shared<Dialog>();
    std::string message;
    bool message_error = false;
    int tab = 0;
    // Listas para los selectores
    std::vector<PickOption> species, moves, abilities, items;
    std::array<char, 64> combo_filter{};
    // Selección y borrador
    se::SlotRef selected{-1, 0};
    std::optional<se::Pk5> draft;
    se::SlotRef draft_ref{-1, 0};
    bool draft_dirty = false, accept_risk = false;
    int box = 0;
    std::optional<se::Pk5> clipboard;
    int create_species = 1, create_level = 5;
    bool create_egg = false;
    // Búsqueda
    std::array<char, 64> search{};
    bool search_shiny = false, search_egg = false;
    int search_type = -1, search_ability = 0, search_item = 0;
    // Bolsa, entrenador y Pokédex
    int pocket = 0, add_item = 0, add_count = 1;
    bool key_items = false;
    se::Trainer trainer;
    bool trainer_loaded = false, trainer_advanced = false;
    std::array<char, 32> trainer_name{};
    std::array<char, 64> dex_filter{};
    bool dex_seen_only = false;
    int dex_selected = 0;
    // Herramientas
    std::array<char, 8192> showdown{};
    std::vector<std::string> report;
    std::string export_text;
    se::Bytes export_bytes;
    std::string export_name;
    // Juego abierto
    double next_scan = 0;
    bool game_open = false;
    std::string game_detail;
    std::shared_ptr<const se::Catalog> catalog;  // catálogo de la sesión abierta
    bool tab_request = false, close_request = false;
    int qa_tab = -1;
    // Diálogos de confirmación
    fs::path restore_target;
    bool want_close = false;
};

namespace {

}  // namespace

PokemonUi::View::Pkhex& PokemonUi::View::pk() {
    if (!pkhex) pkhex = std::make_shared<Pkhex>();
    return *pkhex;
}

void PokemonUi::View::pkhex_build_options(Pkhex& k) {
    const auto& c = k.session.catalog();
    k.species.clear();
    k.moves.clear();
    k.abilities.clear();
    k.items.clear();
    for (int sp : c.species) {
        const auto name = c.species_name(sp);
        k.species.push_back({sp, name + "  (#" + std::to_string(se::Catalog::national(sp)) + ")", fold(name)});
    }
    std::sort(k.species.begin(), k.species.end(), [&](const PickOption& a, const PickOption& b) {
        return se::Catalog::national(a.id) < se::Catalog::national(b.id);
    });
    k.moves.push_back({0, "—", ""});
    for (const auto& m : c.moves)
        if (m.id > 0 && !m.name.empty()) k.moves.push_back({m.id, m.name + "  (" + std::to_string(m.id) + ")", fold(m.name)});
    k.abilities.push_back({0, "—", ""});
    for (std::size_t i = 1; i < c.ability_names.size(); ++i)
        if (!c.ability_names[i].empty()) k.abilities.push_back({static_cast<int>(i), c.ability_names[i] + "  (" + std::to_string(i) + ")", fold(c.ability_names[i])});
    k.items.push_back({0, "Ninguno", ""});
    for (const auto& it : c.items)
        if (it.exists && it.id > 0) k.items.push_back({it.id, it.name + "  (" + std::to_string(it.id) + ")", fold(it.name)});
}


// Selector con búsqueda. Devuelve true si cambia el valor.
static bool pick(const char* label, int& value, const std::vector<PickOption>& options, std::array<char, 64>& filter,
                 const std::function<bool(int)>& allowed = {}) {
    std::string current = "—";
    for (const auto& o : options) if (o.id == value) { current = o.label; break; }
    bool changed = false;
    if (ImGui::BeginCombo(label, current.c_str(), ImGuiComboFlags_HeightLarge)) {
        if (ImGui::IsWindowAppearing()) {
            filter.fill(0);
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::InputTextWithHint("##filtro", "Buscar…", filter.data(), filter.size());
        const std::string f = fold(filter.data());
        ImGuiListClipper clipper;
        std::vector<const PickOption*> shown;
        for (const auto& o : options)
            if ((f.empty() || o.search.find(f) != std::string::npos || std::to_string(o.id) == f) && (!allowed || allowed(o.id)))
                shown.push_back(&o);
        clipper.Begin(static_cast<int>(shown.size()));
        while (clipper.Step())
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const auto* o = shown[static_cast<std::size_t>(i)];
                ImGui::PushID(o->id);
                if (ImGui::Selectable(o->label.c_str(), o->id == value)) {
                    value = o->id;
                    changed = true;
                }
                ImGui::PopID();
            }
        ImGui::EndCombo();
    }
    return changed;
}

static void push_redraw() {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}

// ¿Está el juego abierto? Operación «Jugar» del propio launcher o un proceso del runtime Gen5.
bool PokemonUi::View::pkhex_game_running(std::string& detail) {
    for (const auto& install : installs)
        if (gen5_edition(install.edition) && (install.state == PortState::Running || install.state == PortState::Closing)) {
            detail = "Erronka Ports tiene el juego abierto.";
            return true;
        }
    return se::game_process_running(&detail);
}

void PokemonUi::View::pkhex_load(const std::string& label, const std::string& edition, const fs::path& save, const fs::path& random_dir,
                                 const std::string& slot) {
    auto& k = pk();
    if (k.session.opened() && k.session.changed()) {
        k.message = "Guarda o descarta los cambios de la partida abierta antes de abrir otra.";
        k.message_error = true;
        go(Screen::Editor);
        return;
    }
    auto* p = adapter();
    std::optional<fs::path> rom = p ? p->rom_image(edition) : std::nullopt;
    if (!rom) {
        // El proveedor aún no ha leído sus instalaciones: índice de la caché (<edición>.install → carpeta con rom.nds).
        std::ifstream index(local_app_data() / "WiiLauncher" / "pokemon" / "cache" / (edition + ".install"));
        std::string line;
        std::error_code ec;
        if (std::getline(index, line)) {
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
            const auto candidate = fs::u8path(line) / "rom.nds";
            if (fs::is_regular_file(candidate, ec)) rom = candidate;
        }
    }
    k.message.clear();
    k.message_error = false;
    go(Screen::Editor);
    if (!rom) {
        k.message = std::string("Instala ") + edition_label(edition) + " en la Biblioteca: el editor necesita la ROM de la instalación para leer el catálogo.";
        k.message_error = true;
        return;
    }
    std::error_code ec;
    if (!fs::is_regular_file(save, ec)) {
        k.message = "Esta partida aún no tiene guardado: juega y guarda al menos una vez desde el juego.";
        k.message_error = true;
        return;
    }
    k.session = se::Session{};
    k.draft.reset();
    k.label = label;
    k.edition = edition;
    k.save = save;
    k.random_dir = random_dir;
    k.rom = *rom;
    k.slot_id = slot;
    k.external = slot.empty();
    k.trainer_loaded = false;
    k.selected = {-1, 0};
    const std::string key = edition + "|" + rom->u8string() + "|" + random_dir.u8string();
    auto job = std::make_shared<Pkhex::Job>();
    job->running = true;
    job->key = key;
    k.job = job;
    if (auto it = k.catalogs.find(key); it != k.catalogs.end()) {
        job->catalog = it->second;
        job->ok = job->done = true;
        job->running = false;
        return;
    }
    std::thread([job, edition, rom = *rom, random_dir] {
        auto c = std::make_shared<se::Catalog>();
        std::string error;
        const bool ok = se::load_catalog({edition, rom, random_dir}, *c, error);
        {
            std::lock_guard lock(job->m);
            job->ok = ok;
            job->error = error;
            if (ok) job->catalog = c;
            job->running = false;
            job->done = true;
        }
        push_redraw();
    }).detach();
}

void PokemonUi::View::open_pkhex(const SaveSlot& slot) {
    const auto dir = roaming_app_data() / "WiiLauncher" / "pokemon" / "saves" / slot.edition / profile_folder(slot_folder(slot));
    std::error_code ec;
    const auto random = dir / "random";
    pkhex_load(slot.name, slot.edition, dir / "save.bin", fs::exists(random / "run.json", ec) ? random : fs::path{}, slot.id);
}

void PokemonUi::View::pkhex_dialog_done(void* data, const char* const* files, int) {
    auto* holder = static_cast<std::shared_ptr<PokemonUi::View::Pkhex::Dialog>*>(data);
    {
        std::lock_guard lock((*holder)->m);
        (*holder)->pending = false;
        if (files && *files) (*holder)->picked = fs::u8path(*files);
    }
    delete holder;
    push_redraw();
}

void PokemonUi::View::pkhex_dialog(int purpose, bool save_dialog, const char* name, const char* pattern, const char* suggested) {
    auto& k = pk();
    {
        std::lock_guard lock(k.dialog->m);
        if (k.dialog->pending) return;
        k.dialog->pending = true;
        k.dialog->purpose = purpose;
        k.dialog->picked.reset();
    }
    const SDL_DialogFileFilter filter{name, pattern};
    auto* holder = new std::shared_ptr<Pkhex::Dialog>(k.dialog);
    std::string location;
    if (suggested) location = (fs::path(getenv("USERPROFILE") ? getenv("USERPROFILE") : "") / "Downloads" / suggested).u8string();
    if (save_dialog) SDL_ShowSaveFileDialog(pkhex_dialog_done, holder, window, &filter, 1, location.empty() ? nullptr : location.c_str());
    else SDL_ShowOpenFileDialog(pkhex_dialog_done, holder, window, &filter, 1, nullptr, false);
}

void PokemonUi::View::pkhex_tick() {
    auto& k = pk();
    if (k.job) {
        bool done, ok;
        std::string error;
        std::shared_ptr<const se::Catalog> catalog;
        {
            std::lock_guard lock(k.job->m);
            done = k.job->done;
            ok = k.job->ok;
            error = k.job->error;
            catalog = k.job->catalog;
        }
        if (done) {
            const auto key = k.job->key;
            k.job.reset();
            if (!ok) {
                k.message = "No se pudo leer el catálogo de la partida: " + error;
                k.message_error = true;
            } else {
                k.catalogs[key] = catalog;
                std::string open_error;
                k.catalog = catalog;
                if (!k.session.open(k.save, catalog, open_error)) {
                    k.message = "No se puede abrir el guardado: " + open_error;
                    k.message_error = true;
                } else {
                    pkhex_build_options(k);
                    if (k.qa_tab >= 0) {
                        pkhex_select({-1, 0});
                        k.tab = k.qa_tab;
                        k.tab_request = true;
                        k.qa_tab = -1;
                    }
                    k.message = "Partida abierta. El archivo no se ha modificado; los cambios quedan pendientes hasta pulsar «Guardar».";
                    k.message_error = false;
                    if (!k.session.sav().warnings().empty()) k.message += " Aviso: " + k.session.sav().warnings().front();
                }
            }
        }
    }
    std::optional<fs::path> picked;
    int purpose = 0;
    {
        std::lock_guard lock(k.dialog->m);
        if (k.dialog->picked) {
            picked = std::move(k.dialog->picked);
            k.dialog->picked.reset();
            purpose = k.dialog->purpose;
        }
    }
    if (picked) {
        std::string error;
        if (purpose == 1) {
            // Guardado externo: la edición sale del propio archivo y, si hay una carpeta random/ al lado, su catálogo.
            se::Bytes bytes;
            se::Sav5 probe;
            if (!se::read_whole_file(*picked, bytes, 1u << 20) || !probe.load(bytes, error)) {
                k.message = "Ese archivo no es un guardado compatible de Blanco 2 / Negro 2. " + error;
                k.message_error = true;
            } else {
                const int version = probe.block(se::kPlayer)[0x1F];
                const std::string edition = version == 22 ? "pokemon-white-2" : version == 23 ? "pokemon-black-2" : "";
                if (edition.empty()) {
                    k.message = "El guardado no es de Blanco 2 ni de Negro 2.";
                    k.message_error = true;
                } else {
                    std::error_code ec;
                    const auto random = picked->parent_path() / "random";
                    pkhex_load(picked->filename().u8string(), edition, *picked, fs::exists(random / "run.json", ec) ? random : fs::path{}, {});
                }
            }
        } else if (purpose == 2 && k.draft) {
            se::Bytes data;
            if (!se::read_whole_file(*picked, data, 1u << 20)) {
                k.message = "No se pudo leer el archivo.";
                k.message_error = true;
            } else {
                se::Pk5 pk;
                std::vector<std::string> warnings;
                const bool ekpk5 = picked->extension() == ".ekpk5";
                const bool ok = ekpk5 ? se::import_ekpk5(std::string(data.begin(), data.end()), k.session.catalog(), pk, warnings, error)
                                      : se::import_pk5(data, pk, error);
                if (!ok) {
                    k.message = "No se importa: " + error;
                    k.message_error = true;
                } else {
                    pk.set_party(k.draft_ref.party());
                    if (k.draft_ref.party()) k.session.refresh_party_stats(pk);
                    k.draft = pk;
                    k.draft_dirty = true;
                    k.tab = 2;
                    k.message = "Pokémon importado en el editor. Revísalo y pulsa «Aplicar cambios» para colocarlo en la plaza.";
                    for (const auto& w : warnings) k.message += " " + w;
                    k.message_error = !warnings.empty();
                }
            }
        } else if (purpose == 3) {
            se::Bytes out = k.export_bytes;
            if (out.empty()) out.assign(k.export_text.begin(), k.export_text.end());
            if (se::atomic_write(*picked, out, error)) {
                k.message = "Exportado en " + picked->u8string() + ".";
                k.message_error = false;
            } else {
                k.message = error;
                k.message_error = true;
            }
        }
    }
    const double now = ImGui::GetTime();
    if (k.session.opened() && now >= k.next_scan) {
        k.next_scan = now + 2.0;
        k.game_detail.clear();
        k.game_open = pkhex_game_running(k.game_detail);
    }
}

void PokemonUi::View::pkhex_qa(const char* save, int tab) {
    auto& k = pk();
    std::lock_guard lock(k.dialog->m);
    k.dialog->picked = fs::u8path(save);
    k.dialog->purpose = 1;
    k.qa_tab = tab;
    screen = Screen::Editor;
}

void PokemonUi::View::pkhex_select(se::SlotRef ref) {
    auto& k = *pkhex;
    k.selected = ref;
    k.draft_ref = ref;
    k.draft = k.session.get(ref);
    k.draft_dirty = false;
    k.accept_risk = false;
}

void PokemonUi::View::pkhex_note(const std::string& text, bool error) {
    pkhex->message = text;
    pkhex->message_error = error;
}

// ---------------------------------------------------------------- página

void PokemonUi::View::pkhex_page() {
    auto& k = pk();
    pkhex_tick();
    if (!k.message.empty()) info_banner(k.message_error ? "alerta" : "hecho", k.message_error ? "No se ha podido" : "Hecho", k.message.c_str());
    if (k.job) {
        status("Leyendo el catálogo de la partida (ROM y parche de la Randomlocke)…");
        animate_until = std::max(animate_until, ImGui::GetTime() + 0.3);
        return;
    }
    if (!k.session.opened()) {
        pkhex_chooser();
        return;
    }
    pkhex_toolbar();
    k.tab_request = false;
    switch (std::clamp(k.tab, 0, 7)) {
        case 0: pkhex_party(); break;
        case 1: pkhex_boxes(); break;
        case 2: pkhex_editor(); break;
        case 3: pkhex_bag(); break;
        case 4: pkhex_trainer(); break;
        case 5: pkhex_dex(); break;
        case 6: pkhex_tools(); break;
        default: pkhex_backups(); break;
    }
    pkhex_footer();
}

void PokemonUi::View::pkhex_open_tab(int tab) {
    pkhex->tab = tab;
    pkhex->tab_request = true;
}

void PokemonUi::View::pkhex_chooser() {
    auto& k = *pkhex;
    (void)k;
    info_banner("editar", "Elige la partida que quieres editar", "Abrir un guardado no lo modifica. El editor usa el catálogo de cada partida.");
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x, rh = px(88.f);
    std::vector<const pokemon::SaveSlot*> list;
    for (const auto& slot : slots)
        if (gen5_edition(slot.edition) && slot.state != SlotState::Trash) list.push_back(&slot);
    const std::size_t rows = list.size() + 1;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    d->AddRectFilled(p, ImVec2(p.x + width, p.y + rh * static_cast<float>(rows)), colors.surface, px(20));
    d->AddRect(p, ImVec2(p.x + width, p.y + rh * static_cast<float>(rows)), colors.edge, px(20), px(1));
    for (std::size_t i = 0; i < rows; ++i) {
        const bool external = i == list.size();
        const pokemon::SaveSlot* slot = external ? nullptr : list[i];
        ImGui::PushID(external ? "externo" : slot->id.c_str());
        const ImVec2 r(p.x, p.y + rh * static_cast<float>(i));
        if (i) d->AddLine(ImVec2(r.x + px(18), r.y), ImVec2(r.x + width - px(18), r.y), colors.edge);
        d->AddRectFilled(ImVec2(r.x + px(18), r.y + px(22)), ImVec2(r.x + px(62), r.y + px(66)), colors.raised, px(12));
        ui::icon(d, external ? "carpeta" : slot->mode == Mode::Randomlocke ? "aleatorio" : "partidas", ImVec2(r.x + px(40), r.y + px(44)), px(24),
            external ? colors.accent : slot->mode == Mode::Randomlocke ? IM_COL32(120, 190, 255, 255) : IM_COL32(190, 160, 255, 255));
        ImGui::PushFont(strong, 19.f);
        d->AddText(ImVec2(r.x + px(78), r.y + px(16)), colors.ink, external ? "Guardado externo" : slot->name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 15.f);
        const std::string sub = external ? std::string("Archivos .bin y .sav de Blanco 2 o Negro 2")
            : std::string(edition_label(slot->edition)) + "  ·  " + (slot->mode == Mode::Randomlocke ? "Randomlocke" : slot->mode == Mode::Dualocke ? "Dualocke" : "Normal") +
              (slot->state == SlotState::Active ? "  ·  activa" : "  ·  inactiva");
        d->AddText(ImVec2(r.x + px(78), r.y + px(46)), colors.muted, sub.c_str());
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(r.x + width - px(24 + 170), r.y + px(22)));
        if (external) {
            if (button("Elegir archivo", false, true, px(170))) pkhex_dialog(1, false, "Guardado de Blanco 2 / Negro 2", "bin;sav", nullptr);
        } else if (button("Abrir en PKHeX", false, real_slots && !mock_active(), px(170))) open_pkhex(*slot);
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + rh * static_cast<float>(rows) + px(12)));
    if (list.empty()) body("No hay partidas de Blanco 2 ni de Negro 2 en este PC.");
    caption("Si junto al archivo hay una carpeta «random» con run.json y run.g5rp, se usa el catálogo de esa Randomlocke.");
}
void PokemonUi::View::pkhex_toolbar() {
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    {
        heading(k.label.c_str(), 18.f);
        std::string kind = c.randomlocke ? (c.expansion ? "Randomlocke con expansión" : "Randomlocke") : (c.expansion ? "Partida con expansión" : "Partida original");
        caption((std::string(edition_label(k.edition)) + " · " + kind + (c.catalog_id.empty() ? "" : " · catálogo " + c.catalog_id) +
                 " · validación " + (k.session.mode() == se::ValidationMode::Randomlocke ? "Randomlocke/Expansión" : "original")).c_str());
        const auto changes = k.session.changes();
    }
}

void PokemonUi::View::pkhex_footer() {
    auto& k = *pkhex;
    {
        const auto changes = k.session.changes();
        const float fw = ImGui::GetContentRegionAvail().x;
        ImGui::Dummy(ImVec2(0, px(10)));
        const ImVec2 fp = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddLine(fp, ImVec2(fp.x + fw, fp.y), colors.edge);
        ImGui::Dummy(ImVec2(0, px(10)));
        if (changes.empty()) caption("Sin cambios pendientes.");
        else if (ImGui::TreeNode("##pend", "%d cambios pendientes", static_cast<int>(changes.size()))) {
            for (const auto& line : changes) ImGui::BulletText("%s", line.c_str());
            ImGui::TreePop();
        }
        if (button("Guardar partida", true, !changes.empty() && !k.game_open)) {
            const auto r = k.session.save([this](std::string& d) { return pkhex_game_running(d); });
            pkhex_note(r.message, !r.ok);
            if (r.written) {
                k.trainer_loaded = false;
                pkhex_select(k.selected);
            }
        }
        ImGui::SameLine();
        if (button("Deshacer", false, k.session.can_undo())) {
            k.session.undo();
            k.trainer_loaded = false;
            pkhex_select(k.selected);
        }
        ImGui::SameLine();
        if (button("Descartar cambios", false, !changes.empty())) ImGui::OpenPopup("Descartar cambios");
        if (k.close_request) { k.close_request = false; ImGui::OpenPopup("Cerrar con cambios"); }
        if (ImGui::BeginPopupModal("Descartar cambios", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            body("Se perderán todos los cambios pendientes. El archivo no se ha tocado.", false);
            if (button("Descartar", true)) {
                k.session.discard();
                k.trainer_loaded = false;
                pkhex_select(k.selected);
                pkhex_note("Cambios descartados.", false);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (button("Cancelar")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        if (ImGui::BeginPopupModal("Cerrar con cambios", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            body("Hay cambios sin guardar. ¿Qué quieres hacer?", false);
            if (button("Descartar y cerrar")) {
                k.session = se::Session{};
                k.draft.reset();
                k.message.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (button("Cancelar", true)) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
}

// Texto corto de una plaza.
std::string PokemonUi::View::pkhex_slot_label(se::SlotRef ref) const {
    const auto& k = *pkhex;
    if (k.session.damaged(ref)) return "Dañado";
    const auto pk = k.session.get(ref);
    if (!pk) return "";
    const auto& c = k.session.catalog();
    if (pk->is_egg()) return "Huevo";
    return c.species_name(pk->species()) + "\nNv " + std::to_string(k.session.level_of(*pk)) + (pk->shiny() ? " ★" : "");
}

void PokemonUi::View::pkhex_drag(se::SlotRef ref, bool filled) {
    auto& k = *pkhex;
    if (filled && ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("WL_PKSLOT", &ref, sizeof ref);
        ImGui::TextUnformatted(pkhex_slot_label(ref).c_str());
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("WL_PKSLOT")) {
            se::SlotRef from{};
            std::memcpy(&from, payload->Data, sizeof from);
            std::string error;
            k.session.checkpoint();
            if (!k.session.move(from, ref, error)) {
                k.session.undo();
                pkhex_note(error, true);
            } else pkhex_select(ref.party() ? se::SlotRef{-1, std::min(ref.slot, k.session.party_count() - 1)} : ref);
        }
        ImGui::EndDragDropTarget();
    }
}

void PokemonUi::View::pkhex_slot_actions(se::SlotRef ref) {
    auto& k = *pkhex;
    std::string error;
    const bool filled = !k.session.empty(ref) && !k.session.damaged(ref);
    auto run = [&](const std::function<bool()>& op, const char* ok) {
        k.session.checkpoint();
        if (!op()) {
            k.session.undo();
            pkhex_note(error, true);
            return false;
        }
        pkhex_note(ok, false);
        return true;
    };
    if (button("Editar", true, filled)) {
        pkhex_select(ref);
        pkhex_open_tab(2);
    }
    ImGui::SameLine();
    if (ref.party()) {
        if (button("Mover al PC", false, filled)) {
            se::SlotRef free{};
            bool found = false;
            for (int b = 0; b < se::kBoxCount && !found; ++b)
                for (int i = 0; i < se::kBoxSlots; ++i)
                    if (k.session.empty({b, i}) && !k.session.damaged({b, i})) { free = {b, i}; found = true; break; }
            if (!found) pkhex_note("El PC está lleno.", true);
            else if (run([&] { return k.session.move(ref, free, error); }, "Movido al PC.")) {
                k.box = free.box;
                pkhex_select({-1, std::min(ref.slot, k.session.party_count() - 1)});
            }
        }
    } else if (button("Mover al equipo", false, filled && k.session.party_count() < 6)) {
        const se::SlotRef to{-1, k.session.party_count()};
        if (run([&] { return k.session.move(ref, to, error); }, "Movido al equipo.")) pkhex_select(ref);
    }
    ImGui::SameLine();
    if (button("Copiar", false, filled)) {
        k.clipboard = k.session.get(ref);
        pkhex_note("Copiado. Usa «Pegar» en una plaza vacía.", false);
    }
    ImGui::SameLine();
    const bool can_paste = k.clipboard && k.session.empty(ref) && !k.session.damaged(ref) && (!ref.party() || ref.slot == k.session.party_count());
    if (button("Pegar", false, can_paste)) run([&] { return k.session.put(ref, *k.clipboard, error); }, "Pegado.");
    ImGui::SameLine();
    if (button("Clonar", false, filled)) {
        bool done = false;
        for (int b = 0; b < se::kBoxCount && !done; ++b)
            for (int i = 0; i < se::kBoxSlots && !done; ++i)
                if (k.session.empty({b, i}) && !k.session.damaged({b, i})) {
                    auto pk = *k.session.get(ref);
                    done = run([&] { return k.session.put({b, i}, pk, error); }, ("Clonado en la caja " + std::to_string(b + 1) + ", plaza " + std::to_string(i + 1) + ".").c_str());
                }
        if (!done) pkhex_note("El PC está lleno.", true);
    }
    ImGui::SameLine();
    if (button("Borrar", false, filled)) ImGui::OpenPopup("Borrar Pokémon");
    if (ImGui::BeginPopupModal("Borrar Pokémon", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("Se quitará de la plaza (queda pendiente hasta guardar; puedes deshacerlo).", false);
        if (button("Borrar", true)) {
            run([&] { return k.session.remove(ref, error); }, "Pokémon quitado.");
            pkhex_select(ref.party() ? se::SlotRef{-1, 0} : ref);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (k.session.empty(ref) && !k.session.damaged(ref) && (!ref.party() || ref.slot == k.session.party_count())) {
        ImGui::Spacing();
        caption("CREAR EN ESTA PLAZA");
        ImGui::SetNextItemWidth(px(260));
        pick("Especie##crear", k.create_species, k.species, k.combo_filter);
        ImGui::SetNextItemWidth(px(120));
        ImGui::InputInt("Nivel##crear", &k.create_level);
        k.create_level = std::clamp(k.create_level, 1, 100);
        toggle_row("Huevo##crear", &k.create_egg);
        if (button("Crear", true, k.session.catalog().valid_species(k.create_species))) {
            auto pk = k.session.create(k.create_species, k.create_level, k.create_egg);
            if (run([&] { return k.session.put(ref, pk, error); }, "Pokémon creado. Edítalo en «Editor Pokémon».")) pkhex_select(ref);
        }
    }
    if (k.session.damaged(ref)) body("Este registro no supera su checksum: se conserva tal cual y no se puede editar.");
}

void PokemonUi::View::pkhex_party() {
    sync_species_rom();
    auto& k = *pkhex;
    section("Equipo", "Hasta seis Pokémon. Arrastra entre el equipo y las cajas para moverlos o intercambiarlos.");
    if (k.session.party_count() == 0) body("La partida aún no tiene equipo (guardado anterior a elegir el primer Pokémon).");
    for (int i = 0; i < 6; ++i) {
        const se::SlotRef ref{-1, i};
        ImGui::PushID(i);
        auto* d = ImGui::GetWindowDrawList();
        const float cw = ImGui::GetContentRegionAvail().x, ch = px(64.f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool chosen = k.selected == ref;
        std::string title = "—", sub;
        bool filled = false;
        if (i < k.session.party_count()) {
            const auto pk = k.session.get(ref);
            const auto& c = k.session.catalog();
            filled = true;
            if (!pk) title = "Registro dañado";
            else {
                title = pk->is_egg() ? std::string("Huevo") : c.species_name(pk->species());
                if (pk->nicknamed() && !pk->is_egg()) title += "  «" + se::utf8(pk->nickname()) + "»";
                sub = "Nv " + std::to_string(k.session.level_of(*pk)) + "  ·  " + c.ability_name(pk->ability()) + "  ·  " + c.item_name(pk->held_item());
            }
        }
        ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(0, 0, 0, 0));
        if (ImGui::Selectable("##plaza", chosen, 0, ImVec2(0, ch))) pkhex_select(ref);
        ImGui::PopStyleColor(3);
        pkhex_drag(ref, i < k.session.party_count());
        const bool hot = ImGui::IsItemHovered();
        d->AddRectFilled(p, ImVec2(p.x + cw, p.y + ch), chosen ? colors.selection : hot ? colors.raised : colors.surface, px(16));
        d->AddRect(p, ImVec2(p.x + cw, p.y + ch), chosen ? colors.accent : colors.edge, px(16), px(1));
        d->AddRectFilled(ImVec2(p.x + px(12), p.y + px(12)), ImVec2(p.x + px(52), p.y + ch - px(12)), colors.raised, px(10));
        const std::string num = std::to_string(i + 1);
        const ui::Image* sprite = nullptr;
        if (const auto pk = i < k.session.party_count() ? k.session.get(ref) : std::nullopt; pk && !pk->is_egg()) sprite = ui::species_icon(pk->species());
        ImGui::PushFont(strong, 18.f);
        if (sprite) {
            const float side = std::min(px(44), ch - px(24));
            const ImVec2 c0(p.x + px(32) - side * 0.5f, p.y + ch * 0.5f - side * 0.5f);
            ui::draw(d, sprite, c0, ImVec2(c0.x + side, c0.y + side));
        } else
        d->AddText(ImVec2(p.x + px(32) - ImGui::CalcTextSize(num.c_str()).x * 0.5f, p.y + ch * 0.5f - ImGui::GetFontSize() * 0.5f), filled ? colors.accent : colors.muted, num.c_str());
        d->AddText(ImVec2(p.x + px(68), p.y + (sub.empty() ? ch * 0.5f - ImGui::GetFontSize() * 0.5f : px(8))), filled ? colors.ink : colors.muted, title.c_str());
        ImGui::PopFont();
        if (!sub.empty()) {
            ImGui::PushFont(regular, 15.f);
            d->AddText(ImVec2(p.x + px(68), p.y + px(35)), colors.muted, sub.c_str());
            ImGui::PopFont();
        }
        ImGui::PopID();
    }
    if (k.selected.party()) {
        ImGui::Spacing();
        pkhex_slot_actions(k.selected);
        if (k.selected.slot > 0 && k.selected.slot < k.session.party_count()) {
            if (button("Subir")) {
                std::string error;
                k.session.checkpoint();
                if (k.session.move(k.selected, {-1, k.selected.slot - 1}, error)) pkhex_select({-1, k.selected.slot - 1});
                else { k.session.undo(); pkhex_note(error, true); }
            }
        }
    }
}

void PokemonUi::View::pkhex_boxes() {
    sync_species_rom();
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    section("Cajas del PC", nullptr);
    if (button("<")) k.box = (k.box + se::kBoxCount - 1) % se::kBoxCount;
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(240));
    std::string current = std::to_string(k.box + 1) + ". " + se::utf8(k.session.box_name(k.box));
    if (ImGui::BeginCombo("##caja", current.c_str())) {
        for (int b = 0; b < se::kBoxCount; ++b) {
            int used = 0;
            for (int i = 0; i < se::kBoxSlots; ++i) used += !k.session.empty({b, i});
            if (ImGui::Selectable((std::to_string(b + 1) + ". " + se::utf8(k.session.box_name(b)) + "  (" + std::to_string(used) + "/30)").c_str(), b == k.box)) k.box = b;
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (button(">")) k.box = (k.box + 1) % se::kBoxCount;
    if (c.extras_egg_count && (k.box == c.extras_first_box - 1 || k.box == c.extras_first_box))
        caption("Caja de huevos de la Randomlocke: el editor nunca la regenera; solo cambia lo que edites.");
    const float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 5) / 6;
    for (int i = 0; i < se::kBoxSlots; ++i) {
        const se::SlotRef ref{k.box, i};
        ImGui::PushID(i);
        if (i % 6) ImGui::SameLine();
        const bool sel = k.selected == ref;
        if (sel) ImGui::PushStyleColor(ImGuiCol_Button, colors.selection);
        auto text = pkhex_slot_label(ref);
        const ui::Image* sprite = nullptr;
        if (!k.session.empty(ref) && !k.session.damaged(ref))
            if (const auto pk = k.session.get(ref); pk && !pk->is_egg()) sprite = ui::species_icon(pk->species());
        const ImVec2 cell = ImGui::GetCursorScreenPos();
        if (ImGui::Button(((sprite ? std::string() : text.empty() ? std::string("·") : text) + "##celda").c_str(), ImVec2(width, px(46)))) pkhex_select(ref);
        if (sprite) {
            const float side = px(40);
            const ImVec2 a(cell.x + (width - side) * 0.5f, cell.y + (px(46) - side) * 0.5f);
            ui::draw(ImGui::GetWindowDrawList(), sprite, a, ImVec2(a.x + side, a.y + side));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text.c_str());
        }
        if (sel) ImGui::PopStyleColor();
        pkhex_drag(ref, !k.session.empty(ref) && !k.session.damaged(ref));
        ImGui::PopID();
    }
    ImGui::Spacing();
    caption("EQUIPO (suelta aquí para mover al equipo)");
    for (int i = 0; i < 6; ++i) {
        ImGui::PushID(100 + i);
        if (i) ImGui::SameLine();
        const se::SlotRef ref{-1, i};
        auto text = i < k.session.party_count() ? pkhex_slot_label(ref) : std::string("·");
        if (ImGui::Button(text.c_str(), ImVec2(width, px(40)))) pkhex_select(ref);
        pkhex_drag(ref, i < k.session.party_count());
        ImGui::PopID();
    }
    if (!k.selected.party() && k.selected.box == k.box) {
        ImGui::Spacing();
        caption(("CAJA " + std::to_string(k.box + 1) + ", PLAZA " + std::to_string(k.selected.slot + 1)).c_str());
        pkhex_slot_actions(k.selected);
    }
    // Búsqueda en todo el PC y el equipo.
    section("Buscar", nullptr);
    ImGui::SetNextItemWidth(px(220));
    ImGui::InputTextWithHint("##buscar", "Especie o mote", k.search.data(), k.search.size());
    ImGui::SameLine();
    toggle_row("Variocolor", &k.search_shiny);
    ImGui::SameLine();
    toggle_row("Huevos", &k.search_egg);
    ImGui::SetNextItemWidth(px(160));
    const std::string type_label = k.search_type < 0 ? "Cualquier tipo" : c.type_name(k.search_type);
    if (ImGui::BeginCombo("##tipo", type_label.c_str())) {
        if (ImGui::Selectable("Cualquier tipo", k.search_type < 0)) k.search_type = -1;
        for (int t = 0; t < static_cast<int>(c.type_names.size()); ++t)
            if (!c.type_names[static_cast<std::size_t>(t)].empty() && ImGui::Selectable(c.type_names[static_cast<std::size_t>(t)].c_str(), t == k.search_type)) k.search_type = t;
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(200));
    pick("Habilidad##buscar", k.search_ability, k.abilities, k.combo_filter);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(200));
    pick("Objeto##buscar", k.search_item, k.items, k.combo_filter);
    const std::string q = fold(k.search.data());
    const bool active = !q.empty() || k.search_shiny || k.search_egg || k.search_type >= 0 || k.search_ability || k.search_item;
    if (!active) return;
    int hits = 0;
    for (int b = -1; b < se::kBoxCount; ++b)
        for (int i = 0; i < (b < 0 ? k.session.party_count() : se::kBoxSlots); ++i) {
            const se::SlotRef ref{b, i};
            const auto pk = k.session.get(ref);
            if (!pk) continue;
            const auto name = c.species_name(pk->species());
            if (!q.empty() && fold(name).find(q) == std::string::npos && fold(se::utf8(pk->nickname())).find(q) == std::string::npos) continue;
            if (k.search_shiny && !pk->shiny()) continue;
            if (k.search_egg && !pk->is_egg()) continue;
            if (k.search_ability && pk->ability() != k.search_ability) continue;
            if (k.search_item && pk->held_item() != k.search_item) continue;
            if (k.search_type >= 0) {
                const auto* row = c.personal_of(pk->species(), pk->form());
                if (!row || (row->type1 != k.search_type && row->type2 != k.search_type)) continue;
            }
            ++hits;
            ImGui::PushID(1000 + (b + 1) * 40 + i);
            const std::string where = b < 0 ? "Equipo " + std::to_string(i + 1) : "Caja " + std::to_string(b + 1) + ", plaza " + std::to_string(i + 1);
            if (ImGui::Selectable((where + "  ·  " + (pk->is_egg() ? "Huevo de " : "") + name + "  Nv " + std::to_string(k.session.level_of(*pk))).c_str(), k.selected == ref)) {
                pkhex_select(ref);
                if (b >= 0) k.box = b;
            }
            ImGui::PopID();
        }
    if (!hits) body("Sin resultados.");
}

void PokemonUi::View::pkhex_editor() {
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    if (!k.draft) {
        body("Elige un Pokémon en «Equipo» o «Cajas del PC» y pulsa «Editar».");
        return;
    }
    auto& pk = *k.draft;
    bool dirty = false;
    const std::string where = k.draft_ref.party() ? "Equipo, plaza " + std::to_string(k.draft_ref.slot + 1)
                                                  : "Caja " + std::to_string(k.draft_ref.box + 1) + ", plaza " + std::to_string(k.draft_ref.slot + 1);
    section((c.species_name(pk.species()) + "  ·  " + where).c_str(), nullptr);
    const auto* row = c.personal_of(pk.species(), pk.form());
    const float field = px(260);
    if (ImGui::CollapsingHeader("Datos básicos", ImGuiTreeNodeFlags_DefaultOpen)) {
        int sp = pk.species();
        ImGui::SetNextItemWidth(field);
        if (PK_PICK("Especie", sp, k.species, k.combo_filter)) {
            const bool default_name = !pk.nicknamed();
            pk.set_species(sp);
            if (pk.form() > c.max_form(sp)) pk.set_form(0);
            if (default_name && !pk.is_egg()) pk.set_nickname(se::utf16(c.species_name(sp)));
            dirty = true;
        }
        const auto forms = c.forms(pk.species());
        if (forms.size() > 1) {
            std::string label = "Forma " + std::to_string(pk.form());
            for (const auto& f : forms) if (f.form == pk.form()) label = f.label;
            ImGui::SetNextItemWidth(field);
            if (ImGui::BeginCombo("Forma", label.c_str())) {
                for (const auto& f : forms) {
                    ImGui::BeginDisabled(f.battle_only);
                    if (ImGui::Selectable(f.label.c_str(), f.form == pk.form())) {
                        if (pk.set_form(f.form)) dirty = true;
                        else pkhex_note("Esa forma no cabe en este registro.", true);
                    }
                    ImGui::EndDisabled();
                }
                ImGui::EndCombo();
            }
            caption("Las formas de combate (Zen, Escudo, Banco…) no se conservan fuera del combate y no se pueden elegir. Las megas de la expansión son permanentes.");
        }
        std::array<char, 48> nick{};
        std::snprintf(nick.data(), nick.size(), "%s", se::utf8(pk.nickname()).c_str());
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputText, "Mote", nick.data(), nick.size())) {
            auto s = se::utf16(nick.data());
            if (s.size() <= 10) {
                pk.set_nickname(s);
                pk.set_nicknamed(!pk.is_egg() && se::utf8(s) != c.species_name(pk.species()));
                dirty = true;
            }
        }
        int gender = pk.gender();
        const char* genders[] = {"Macho", "Hembra", "Sin sexo"};
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(Combo, "Sexo", &gender, genders, 3)) { pk.set_gender(gender); dirty = true; }
        if (row) {
            int level = k.session.level_of(pk);
            ImGui::SetNextItemWidth(field);
            if (PK_ROW(InputInt, "Nivel", &level)) {
                pk.set_exp(se::exp_for_level(row->growth, std::clamp(level, 1, 100)));
                dirty = true;
            }
        }
        std::uint32_t exp = pk.exp();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputScalar, "Experiencia", ImGuiDataType_U32, &exp)) {
            if (row) exp = std::min(exp, se::exp_for_level(row->growth, 100));
            pk.set_exp(exp);
            dirty = true;
        }
        int nature = pk.nature();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(Combo, "Naturaleza", &nature, se::nature_names().data(), 25)) { pk.set_nature(nature); dirty = true; }
        int mint = pk.mint() + 1;
        std::vector<const char*> mint_names{"Sin menta"};
        for (auto* n : se::nature_names()) mint_names.push_back(n);
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(Combo, "Menta", &mint, mint_names.data(), 26)) {
            if (mint > 0 && pk.ability() > 255 == false && !pk.owns_extended_word() && pk.extended_word() != 0) pkhex_note("La palabra ampliada tiene datos ajenos: no se puede añadir menta.", true);
            else { pk.set_mint(mint - 1); dirty = true; }
        }
        int ability = pk.ability();
        ImGui::SetNextItemWidth(field);
        if (PK_PICK("Habilidad", ability, k.abilities, k.combo_filter)) {
            if (ability > 255 && !c.wide_abilities) pkhex_note("Esta partida no admite habilidades por encima de 255.", true);
            else if (!pk.set_ability(ability)) pkhex_note("La habilidad no cabe en este registro (su palabra ampliada tiene otros datos).", true);
            else dirty = true;
        }
        if (row) caption(("Habilidades de la especie en esta partida: " + c.ability_name(row->abilities[0]) + " / " + c.ability_name(row->abilities[1]) + " / " +
                          c.ability_name(row->abilities[2]) + ". Se admite cualquier habilidad; es individual de este Pokémon y al evolucionar el juego "
                          "puede recalcularla según la ranura.").c_str());
        bool hidden = pk.hidden_ability();
        if (toggle_row("Habilidad oculta (marca)", &hidden)) { pk.set_hidden_ability(hidden); dirty = true; }
        int item = pk.held_item();
        ImGui::SetNextItemWidth(field);
        if (PK_PICK("Objeto", item, k.items, k.combo_filter)) { pk.set_held_item(item); dirty = true; }
        if (item && c.valid_item(item) && !c.items[static_cast<std::size_t>(item)].description.empty())
            caption(c.items[static_cast<std::size_t>(item)].description.c_str());
        int friendship = pk.friendship();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, pk.is_egg() ? "Ciclos para eclosionar" : "Amistad", &friendship)) { pk.set_friendship(std::clamp(friendship, 0, 255)); dirty = true; }
        int language = pk.language();
        ImGui::SetNextItemWidth(field);
        if (ImGui::BeginCombo("Idioma", se::language_name(language))) {
            for (int l : {1, 2, 3, 4, 5, 7, 8})
                if (ImGui::Selectable(se::language_name(l), l == language)) { pk.set_language(l); dirty = true; }
            ImGui::EndCombo();
        }
        bool shiny = pk.shiny();
        if (toggle_row("Variocolor", &shiny)) { pk.set_shiny(shiny); dirty = true; }
        ImGui::SameLine();
        bool egg = pk.is_egg();
        if (toggle_row("Huevo", &egg)) {
            pk.set_egg(egg);
            if (egg) {
                pk.set_nickname(u"Huevo");
                pk.set_nicknamed(true);
                pk.set_friendship(row ? row->egg_cycles : 20);
            } else {
                pk.set_nickname(se::utf16(c.species_name(pk.species())));
                pk.set_nicknamed(false);
                pk.set_friendship(row ? row->base_friendship : 70);
            }
            dirty = true;
        }
        int rus = pk.pokerus();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Pokérus (cepa×16 + días)", &rus)) { pk.set_pokerus(std::clamp(rus, 0, 255)); dirty = true; }
        caption(("PID " + [&] { char b[16]; std::snprintf(b, sizeof b, "%08X", pk.pid()); return std::string(b); }() +
                 (pk.n_pokemon() ? " · Pokémon de N" : "") + (pk.owns_extended_word() ? " · usa la palabra ampliada de la expansión" : "")).c_str());
    }
    if (ImGui::CollapsingHeader("Estadísticas", ImGuiTreeNodeFlags_DefaultOpen) && row) {
        const auto stats = k.session.stats_of(pk);
        const char* names[] = {"PS", "Ataque", "Defensa", "Velocidad", "At. Esp.", "Def. Esp."};
        if (ImGui::BeginTable("##stats", 5, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Estadística");
            ImGui::TableSetupColumn("Base");
            ImGui::TableSetupColumn("IV");
            ImGui::TableSetupColumn("EV");
            ImGui::TableSetupColumn("Calculada");
            ImGui::TableHeadersRow();
            int total = 0;
            for (int s = 0; s < 6; ++s) {
                const auto st = static_cast<se::Stat>(s);
                ImGui::PushID(s);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const int mod = s ? se::nature_modifier(pk.effective_nature(), st) : 0;
                ImGui::Text("%s%s", names[s], mod > 0 ? " +" : mod < 0 ? " −" : "");
                ImGui::TableNextColumn();
                ImGui::Text("%d", row->base[static_cast<std::size_t>(s)]);
                ImGui::TableNextColumn();
                int iv = pk.iv(st), ev = pk.ev(st);
                ImGui::SetNextItemWidth(px(90));
                if (ImGui::InputInt("##iv", &iv)) { pk.set_iv(st, std::clamp(iv, 0, 31)); dirty = true; }
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(px(100));
                if (ImGui::InputInt("##ev", &ev)) { pk.set_ev(st, std::clamp(ev, 0, 255)); dirty = true; }
                total += pk.ev(st);
                ImGui::TableNextColumn();
                ImGui::Text("%d", stats[static_cast<std::size_t>(s)]);
                ImGui::PopID();
            }
            ImGui::EndTable();
            caption(("EV totales: " + std::to_string(total) + " (los juegos oficiales permiten 510). Estadísticas base de esta partida (aleatorias si es una Randomlocke).").c_str());
        }
    }
    if (ImGui::CollapsingHeader("Movimientos", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* categories[] = {"Estado", "Físico", "Especial"};
        for (int i = 0; i < 4; ++i) {
            ImGui::PushID(i);
            int m = pk.move(i);
            ImGui::SetNextItemWidth(field);
            if (PK_PICK(("Movimiento " + std::to_string(i + 1)), m, k.moves, k.combo_filter)) {
                pk.set_move(i, m);
                pk.set_pp(i, k.session.max_pp(m, pk.pp_ups(i)));
                dirty = true;
            }
            if (m && c.valid_move(m)) {
                const auto& info = c.moves[static_cast<std::size_t>(m)];
                int pp = pk.pp(i), ups = pk.pp_ups(i);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(px(90));
                if (ImGui::InputInt("PP", &pp)) { pk.set_pp(i, std::clamp(pp, 0, k.session.max_pp(m, ups))); dirty = true; }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(px(90));
                if (ImGui::InputInt("Más PP", &ups)) { pk.set_pp_ups(i, std::clamp(ups, 0, 3)); dirty = true; }
                caption((c.type_name(info.type) + " · " + categories[std::clamp(info.category, 0, 2)] + " · potencia " +
                         (info.power ? std::to_string(info.power) : std::string("—")) + " · precisión " +
                         (info.accuracy && info.accuracy <= 100 ? std::to_string(info.accuracy) : std::string("—")) + " · PP máx. " +
                         std::to_string(k.session.max_pp(m, pk.pp_ups(i)))).c_str());
                if (!info.description.empty()) body(info.description.c_str());
            }
            ImGui::PopID();
        }
    }
    if (ImGui::CollapsingHeader("Origen")) {
        std::array<char, 32> ot{};
        std::snprintf(ot.data(), ot.size(), "%s", se::utf8(pk.ot_name()).c_str());
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputText, "Entrenador original", ot.data(), ot.size()) && se::utf16(ot.data()).size() <= 7) { pk.set_ot_name(se::utf16(ot.data())); dirty = true; }
        int ot_gender = pk.ot_gender();
        const char* og[] = {"Chico", "Chica"};
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(Combo, "Sexo del entrenador", &ot_gender, og, 2)) { pk.set_ot_gender(ot_gender); dirty = true; }
        std::uint16_t tid = pk.tid(), sid = pk.sid();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputScalar, "TID", ImGuiDataType_U16, &tid)) { pk.set_tid(tid); dirty = true; }
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputScalar, "SID", ImGuiDataType_U16, &sid)) { pk.set_sid(sid); dirty = true; }
        int met = pk.met_location(), met_level = pk.met_level(), egg_loc = pk.egg_location(), ball = pk.ball(), game = pk.origin_game();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Lugar de encuentro (ID)", &met)) { pk.set_met_location(std::clamp(met, 0, 65535)); dirty = true; }
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Nivel de encuentro", &met_level)) { pk.set_met_level(std::clamp(met_level, 0, 100)); dirty = true; }
        auto date = pk.met_date();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt3, "Fecha de encuentro (aa mm dd)", date.data())) { pk.set_met_date(date); dirty = true; }
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Lugar del huevo (ID)", &egg_loc)) { pk.set_egg_location(std::clamp(egg_loc, 0, 65535)); dirty = true; }
        auto egg_date = pk.egg_date();
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt3, "Fecha del huevo (aa mm dd)", egg_date.data())) { pk.set_egg_date(egg_date); dirty = true; }
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Ball", &ball)) { pk.set_ball(std::clamp(ball, 0, 255)); dirty = true; }
        ImGui::SameLine();
        ImGui::TextUnformatted(c.item_name(pk.ball()).c_str());
        ImGui::SetNextItemWidth(field);
        if (PK_ROW(InputInt, "Juego de origen", &game)) { pk.set_origin_game(std::clamp(game, 0, 255)); dirty = true; }
        ImGui::SameLine();
        ImGui::TextUnformatted(se::origin_game_name(pk.origin_game()));
        bool fateful = pk.fateful();
        if (toggle_row("Encuentro fatídico", &fateful)) { pk.set_fateful(fateful); dirty = true; }
        caption("Las cintas, los datos de concurso y el resto de campos del registro se conservan exactamente como están.");
    }
    if (dirty) {
        k.draft_dirty = true;
        if (k.draft_ref.party()) k.session.refresh_party_stats(pk);
    }
    // Validación
    const auto findings = k.session.validate(pk);
    bool technical = false;
    if (ImGui::CollapsingHeader("Validación", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (findings.empty()) status("Sin problemas: válido también según las reglas originales.");
        for (const auto& f : findings) {
            technical |= f.severity == se::Severity::Technical;
            const bool randomlocke = k.session.mode() == se::ValidationMode::Randomlocke;
            const std::string tag = f.severity == se::Severity::Technical ? "Problema técnico (puede causar errores): "
                                    : randomlocke ? "No legal en los juegos oficiales; válido en esta Randomlocke: "
                                                  : "No legal en los juegos oficiales (solo informativo): ";
            ImGui::PushStyleColor(ImGuiCol_Text, f.severity == se::Severity::Technical ? colors.danger : colors.muted);
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted((tag + f.text).c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopStyleColor();
        }
        if (technical) toggle_row("Entiendo el riesgo y quiero aplicarlo igualmente", &k.accept_risk);
    }
    ImGui::Spacing();
    if (button("Aplicar cambios", true, k.draft_dirty && (!technical || k.accept_risk) && c.valid_species(pk.species()))) {
        std::string error;
        k.session.checkpoint();
        if (k.session.put(k.draft_ref, pk, error)) {
            pkhex_note("Cambios aplicados a la partida (pendientes de guardar).", false);
            pkhex_select(k.draft_ref);
        } else {
            k.session.undo();
            pkhex_note(error, true);
        }
    }
    ImGui::SameLine();
    if (button("Revertir", false, k.draft_dirty)) pkhex_select(k.draft_ref);
    ImGui::Spacing();
    caption("IMPORTAR Y EXPORTAR");
    if (button("Exportar .ekpk5 (sin pérdidas)")) {
        k.export_bytes.clear();
        k.export_text = se::export_ekpk5(pk, c);
        pkhex_dialog(3, true, "Pokémon de Erronka Ports", "ekpk5", (c.species_name(pk.species()) + ".ekpk5").c_str());
    }
    ImGui::SameLine();
    if (button("Exportar .pk5")) {
        std::string reason;
        if (se::export_pk5(pk, c, k.export_bytes, reason)) pkhex_dialog(3, true, "Pokémon de quinta generación", "pk5", (c.species_name(pk.species()) + ".pk5").c_str());
        else pkhex_note(reason, true);
    }
    ImGui::SameLine();
    if (button("Copiar como Showdown")) {
        ImGui::SetClipboardText(se::export_showdown(pk, c, k.session.level_of(pk)).c_str());
        pkhex_note("Copiado al portapapeles en formato Showdown (nombres en español de esta partida).", false);
    }
    if (button("Importar .ekpk5 / .pk5 en esta plaza…")) pkhex_dialog(2, false, "Pokémon", "ekpk5;pk5", nullptr);
}

void PokemonUi::View::pkhex_bag() {
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    std::string error;
    info_banner("paquete", "Objetos", "Cantidades y objetos de cada bolsillo de la mochila.");
    for (int q = 0; q < 5; ++q) {
        if (q) ImGui::SameLine();
        if (button(se::bag_pockets()[static_cast<std::size_t>(q)].name, k.pocket == q)) { k.pocket = q; k.add_item = 0; }
    }
    ImGui::Spacing();
    {
        {
            const int p = std::clamp(k.pocket, 0, 4);
            const auto& pocket = se::bag_pockets()[static_cast<std::size_t>(p)];
            const bool key = pocket.kind == se::Pocket::Key;
            if (key) {
                toggle_row("Editar objetos clave (avanzado)", &k.key_items);
                if (k.key_items) status("Quitar o añadir objetos clave puede bloquear la historia. No cambia eventos ya ocurridos.", true);
            }
            const auto entries = k.session.bag(p);
            if (ImGui::BeginTable("##bolsa", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) {
                for (const auto& e : entries) {
                    ImGui::PushID(e.index);
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    const bool candy = e.item == c.infinite_candy && c.infinite_candy;
                    ImGui::TextUnformatted((c.item_name(e.item) + (candy ? "  (Caramelo Infinito: se conserva)" : "")).c_str());
                    if (ImGui::IsItemHovered() && c.valid_item(e.item) && !c.items[static_cast<std::size_t>(e.item)].description.empty())
                        ImGui::SetTooltip("%s", c.items[static_cast<std::size_t>(e.item)].description.c_str());
                    ImGui::TableNextColumn();
                    int count = e.count;
                    ImGui::SetNextItemWidth(px(120));
                    ImGui::BeginDisabled(candy || (key && !k.key_items) || pocket.max_count == 1);
                    if (ImGui::InputInt("##n", &count, 1, 10, ImGuiInputTextFlags_EnterReturnsTrue) || ImGui::IsItemDeactivatedAfterEdit()) {
                        count = std::clamp(count, 1, pocket.max_count);
                        if (count != e.count) {
                            k.session.checkpoint();
                            if (!k.session.set_bag_count(p, e.index, count, error)) { k.session.undo(); pkhex_note(error, true); }
                        }
                    }
                    ImGui::EndDisabled();
                    ImGui::TableNextColumn();
                    if (button("Quitar", false, !candy && (!key || k.key_items))) {
                        k.session.checkpoint();
                        if (!k.session.remove_bag_item(p, e.index, k.key_items, error)) { k.session.undo(); pkhex_note(error, true); }
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            if (entries.empty()) body("Bolsillo vacío.");
            if (!key || k.key_items) {
                ImGui::Spacing();
                caption("AÑADIR");
                ImGui::SetNextItemWidth(px(300));
                pick("Objeto##añadir", k.add_item, k.items, k.combo_filter, [&](int id) {
                    return id > 0 && c.valid_item(id) && c.items[static_cast<std::size_t>(id)].pocket == pocket.kind && !c.items[static_cast<std::size_t>(id)].infinite_candy;
                });
                ImGui::SameLine();
                ImGui::SetNextItemWidth(px(120));
                ImGui::InputInt("Cantidad", &k.add_count);
                k.add_count = std::clamp(k.add_count, 1, pocket.max_count);
                ImGui::SameLine();
                if (button("Añadir", true, k.add_item > 0)) {
                    k.session.checkpoint();
                    if (!k.session.add_bag_item(k.add_item, k.add_count, k.key_items, error)) { k.session.undo(); pkhex_note(error, true); }
                    else pkhex_note("Objeto añadido.", false);
                }
                if (k.add_item > 0 && c.items[static_cast<std::size_t>(k.add_item)].mega_stone)
                    caption("Megapiedra de la expansión: el Pokémon compatible megaevoluciona al llevarla.");
                if (k.add_item > 671) caption("Objeto ampliado: se guarda con su ID real; el registro de «espacio libre» del juego solo llega al 671.");
            }
        }
    }
}

void PokemonUi::View::pkhex_trainer() {
    auto& k = *pkhex;
    if (!k.trainer_loaded) {
        k.trainer = k.session.trainer();
        std::snprintf(k.trainer_name.data(), k.trainer_name.size(), "%s", se::utf8(k.trainer.name).c_str());
        k.trainer_loaded = true;
    }
    auto& t = k.trainer;
    const float field = px(240);
    section("Entrenador", nullptr);
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputText, "Nombre", k.trainer_name.data(), k.trainer_name.size());
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputScalar, "Dinero", ImGuiDataType_U32, &t.money);
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputInt, "Puntos de Batalla", &t.battle_points);
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputInt, "Horas", &t.hours);
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputInt, "Minutos", &t.minutes);
    ImGui::SetNextItemWidth(field);
    PK_ROW(InputInt, "Segundos", &t.seconds);
    caption((std::string("Versión del guardado: ") + (t.version == 22 ? "Blanco 2" : t.version == 23 ? "Negro 2" : "?")).c_str());
    if (ImGui::CollapsingHeader("Opciones avanzadas")) {
        toggle_row("Permitir cambiar TID, SID, sexo y medallas", &k.trainer_advanced);
        status("Cambiar el TID/SID afecta a qué Pokémon te obedecen y al variocolor. Las medallas no cambian el progreso de la historia.", true);
        ImGui::BeginDisabled(!k.trainer_advanced);
        ImGui::SetNextItemWidth(field);
        PK_ROW(InputScalar, "TID", ImGuiDataType_U16, &t.tid);
        ImGui::SetNextItemWidth(field);
        PK_ROW(InputScalar, "SID", ImGuiDataType_U16, &t.sid);
        const char* genders[] = {"Chico", "Chica"};
        ImGui::SetNextItemWidth(field);
        PK_ROW(Combo, "Sexo", &t.gender, genders, 2);
        for (int b = 0; b < 8; ++b) {
            if (b % 4) ImGui::SameLine();
            bool on = t.badges >> b & 1;
            if (ImGui::Checkbox(("Medalla " + std::to_string(b + 1)).c_str(), &on)) t.badges = on ? t.badges | 1u << b : t.badges & ~(1u << b);
        }
        ImGui::EndDisabled();
    }
    if (button("Aplicar", true)) {
        t.name = se::utf16(k.trainer_name.data());
        std::string error;
        k.session.checkpoint();
        if (k.session.set_trainer(t, k.trainer_advanced, error)) pkhex_note("Datos del entrenador aplicados (pendientes de guardar).", false);
        else { k.session.undo(); pkhex_note(error, true); }
        k.trainer_loaded = false;
    }
    ImGui::SameLine();
    if (button("Revertir")) k.trainer_loaded = false;
}

void PokemonUi::View::pkhex_dex() {
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    const auto entries = k.session.dex();
    int seen = 0, caught = 0;
    for (const auto& e : entries) { seen += e.seen; caught += e.caught; }
    section("Pokédex", ("Vistos " + std::to_string(seen) + " · capturados " + std::to_string(caught) + " de " + std::to_string(entries.size()) +
                        ". Las especies posteriores a la 649 se guardan en el registro ampliado de la expansión.").c_str());
    if (c.expansion && !k.session.dex_expanded_available())
        status("El hueco de la Pokédex ampliada tiene datos ajenos: las especies modernas no se pueden marcar.", true);
    ImGui::SetNextItemWidth(px(240));
    ImGui::InputTextWithHint("##dex", "Buscar especie", k.dex_filter.data(), k.dex_filter.size());
    ImGui::SameLine();
    toggle_row("Solo vistos", &k.dex_seen_only);
    std::vector<const se::DexEntry*> shown;
    const std::string f = fold(k.dex_filter.data());
    for (const auto& e : entries)
        if ((!k.dex_seen_only || e.seen) && (f.empty() || fold(c.species_name(e.species)).find(f) != std::string::npos)) shown.push_back(&e);
    std::sort(shown.begin(), shown.end(), [](auto* a, auto* b) { return se::Catalog::national(a->species) < se::Catalog::national(b->species); });
    std::string error;
    if (ImGui::BeginTable("##dex-table", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp, ImVec2(0, px(360)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Nº");
        ImGui::TableSetupColumn("Especie");
        ImGui::TableSetupColumn("Visto");
        ImGui::TableSetupColumn("Capturado");
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(shown.size()));
        while (clipper.Step())
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const auto& e = *shown[static_cast<std::size_t>(i)];
                ImGui::PushID(e.species);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%d", se::Catalog::national(e.species));
                ImGui::TableNextColumn();
                if (ImGui::Selectable(c.species_name(e.species).c_str(), k.dex_selected == e.species)) k.dex_selected = e.species;
                ImGui::TableNextColumn();
                bool s = e.seen, ca = e.caught;
                const bool editable = !e.modern || k.session.dex_expanded_available();
                ImGui::BeginDisabled(!editable);
                if (ImGui::Checkbox("##s", &s)) {
                    k.session.checkpoint();
                    if (!k.session.set_dex(e.species, s, s && ca, error)) { k.session.undo(); pkhex_note(error, true); }
                }
                ImGui::TableNextColumn();
                if (ImGui::Checkbox("##c", &ca)) {
                    k.session.checkpoint();
                    if (!k.session.set_dex(e.species, s || ca, ca, error)) { k.session.undo(); pkhex_note(error, true); }
                }
                ImGui::EndDisabled();
                ImGui::PopID();
            }
        ImGui::EndTable();
    }
    if (k.dex_selected) {
        const auto forms = k.session.dex_forms(k.dex_selected);
        if (!forms.empty()) {
            caption(("FORMAS DE " + c.species_name(k.dex_selected)).c_str());
            const auto labels = c.forms(k.dex_selected);
            for (const auto& fm : forms) {
                ImGui::PushID(fm.form);
                bool s = fm.seen, ca = fm.caught;
                std::string label = "Forma " + std::to_string(fm.form);
                for (const auto& l : labels) if (l.form == fm.form) label = l.label;
                ImGui::TextUnformatted(label.c_str());
                ImGui::SameLine(px(260));
                if (ImGui::Checkbox("Vista", &s) || (ImGui::SameLine(), ImGui::Checkbox("Capturada", &ca))) {
                    k.session.checkpoint();
                    if (!k.session.set_dex_form(k.dex_selected, fm.form, s || ca, ca, error)) { k.session.undo(); pkhex_note(error, true); }
                }
                ImGui::PopID();
            }
        }
        caption("Los registros nativos de formas, variocolor e idiomas se conservan tal como los dejó el juego.");
    }
}

void PokemonUi::View::pkhex_tools() {
    auto& k = *pkhex;
    const auto& c = k.session.catalog();
    std::string error;
    section("Validar la partida", "Revisa todos los Pokémon del equipo y del PC. Nunca borra ni cambia nada por sí sola.");
    if (button("Validar todo", true)) {
        k.report.clear();
        for (int b = -1; b < se::kBoxCount; ++b)
            for (int i = 0; i < (b < 0 ? k.session.party_count() : se::kBoxSlots); ++i) {
                const std::string where = b < 0 ? "Equipo " + std::to_string(i + 1) : "Caja " + std::to_string(b + 1) + ", plaza " + std::to_string(i + 1);
                if (k.session.damaged({b, i})) { k.report.push_back(where + ": registro dañado (se conserva sin tocar)."); continue; }
                const auto pk = k.session.get({b, i});
                if (!pk) continue;
                for (const auto& f : k.session.validate(*pk))
                    if (f.severity == se::Severity::Technical || k.session.mode() == se::ValidationMode::Original)
                        k.report.push_back(where + " (" + c.species_name(pk->species()) + "): " + f.text);
            }
        if (k.report.empty()) k.report.push_back("Sin problemas técnicos.");
    }
    for (const auto& line : k.report) ImGui::BulletText("%s", line.c_str());
    section("Showdown", "Importa conjuntos en formato Showdown con los nombres en español de esta partida (los nombres en inglés no se reconocen).");
    ImGui::InputTextMultiline("##showdown", k.showdown.data(), k.showdown.size(), ImVec2(-1, px(160)));
    if (button("Importar en plazas libres del PC")) {
        std::vector<se::Pk5> mons;
        std::vector<std::string> warnings;
        if (!se::import_showdown(k.showdown.data(), c, k.session, mons, warnings, error)) pkhex_note(error, true);
        else {
            k.session.checkpoint();
            int placed = 0;
            for (auto& pk : mons) {
                bool done = false;
                for (int b = 0; b < se::kBoxCount && !done; ++b)
                    for (int i = 0; i < se::kBoxSlots && !done; ++i)
                        if (k.session.empty({b, i}) && !k.session.damaged({b, i})) done = k.session.put({b, i}, pk, error);
                placed += done;
            }
            std::string text = "Importados " + std::to_string(placed) + " de " + std::to_string(mons.size()) + " Pokémon en el PC.";
            for (const auto& w : warnings) text += " " + w;
            pkhex_note(text, !warnings.empty() || placed < static_cast<int>(mons.size()));
        }
    }
    ImGui::SameLine();
    if (button("Copiar el equipo como Showdown")) {
        std::string text;
        for (int i = 0; i < k.session.party_count(); ++i)
            if (auto pk = k.session.get({-1, i}); pk && !pk->is_egg()) text += se::export_showdown(*pk, c, k.session.level_of(*pk)) + "\n";
        ImGui::SetClipboardText(text.c_str());
        pkhex_note("Equipo copiado al portapapeles.", false);
    }
    section("Exportar una caja", "Formato .ekbox: todos los registros de la caja sin pérdidas (para guardar o compartir).");
    if (button(("Exportar la caja " + std::to_string(k.box + 1)).c_str())) {
        std::string json = "{\n  \"format\": \"erronka-ports.box\",\n  \"version\": 1,\n  \"pokemon\": [\n";
        bool first = true;
        for (int i = 0; i < se::kBoxSlots; ++i)
            if (auto pk = k.session.get({k.box, i})) {
                json += std::string(first ? "" : ",\n") + "    " + se::export_ekpk5(*pk, c);
                first = false;
            }
        json += "\n  ]\n}\n";
        k.export_bytes.clear();
        k.export_text = json;
        pkhex_dialog(3, true, "Caja de Erronka Ports", "ekbox", ("caja-" + std::to_string(k.box + 1) + ".ekbox").c_str());
    }
    section("Curar el equipo", "Restaura PS, PP y estado del equipo (como un Centro Pokémon).");
    if (button("Curar")) {
        k.session.checkpoint();
        for (int i = 0; i < k.session.party_count(); ++i)
            if (auto pk = k.session.get({-1, i})) {
                pk->set_status(0);
                k.session.refresh_party_stats(*pk);
                pk->set_party_stat(0, pk->party_stat(1));
                for (int m = 0; m < 4; ++m) if (pk->move(m)) pk->set_pp(m, k.session.max_pp(pk->move(m), pk->pp_ups(m)));
                k.session.put({-1, i}, *pk, error);
            }
        pkhex_note("Equipo curado (pendiente de guardar).", false);
    }
}

void PokemonUi::View::pkhex_backups() {
    auto& k = *pkhex;
    section("Copias de seguridad", "Cada vez que guardas, el editor copia antes el guardado anterior en la carpeta «copias-pkhex» de la partida. Nunca se borran solas.");
    const auto list = se::list_backups(k.session.path());
    if (list.empty()) body("Aún no hay copias del editor para esta partida.");
    for (const auto& b : list) {
        ImGui::PushID(b.path.u8string().c_str());
        ImGui::TextUnformatted((b.when + "   ·   " + std::to_string(b.size / 1024) + " KiB").c_str());
        ImGui::SameLine();
        if (button("Restaurar", false, !k.game_open)) {
            k.restore_target = b.path;
            ImGui::OpenPopup("Restaurar copia");
        }
        ImGui::PopID();
    }
    if (button("Abrir la carpeta de copias")) {
        std::error_code ec;
        fs::create_directories(se::backup_dir(k.session.path()), ec);
        ShellExecuteW(nullptr, L"open", se::backup_dir(k.session.path()).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    if (ImGui::BeginPopupModal("Restaurar copia", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        body("El guardado actual se sustituirá por esta copia. Antes se hará otra copia del estado actual. Los cambios pendientes se pierden.", false);
        if (button("Restaurar", true)) {
            const auto r = se::restore_backup(k.session.path(), k.restore_target, [this](std::string& d) { return pkhex_game_running(d); });
            pkhex_note(r.message, !r.ok);
            if (r.ok) {
                const auto catalog = k.catalog;
                std::string error;
                const auto path = k.session.path();
                k.session = se::Session{};
                if (!catalog || !k.session.open(path, catalog, error)) pkhex_note("Copia restaurada, pero no se pudo volver a abrir: " + error, true);
                k.trainer_loaded = false;
                pkhex_select({-1, 0});
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

}  // namespace wl

namespace wl {
int PokemonUi::View::pkhex_nav_tab() const { return pkhex && pkhex->session.opened() && !pkhex->job ? pkhex->tab : -1; }
void PokemonUi::View::pkhex_nav_close() {
    if (!pkhex) return;
    if (pkhex->session.changes().empty()) { pkhex->session = se::Session{}; pkhex->draft.reset(); pkhex->message.clear(); }
    else pkhex->close_request = true;
}
void PokemonUi::View::pkhex_nav_set(int tab) { if (pkhex) { pkhex->tab = tab; pkhex->tab_request = true; } }
}  // namespace wl

namespace wl {
// Los iconos salen de la ROM instalada de la edición (o, en el build de desarrollo, de WL_ICON_ROM).
void PokemonUi::View::sync_species_rom() {
    if (const auto rom = port ? port->rom_image(game().id) : std::nullopt) ui::set_species_rom(rom->u8string());
#ifdef WL_POKEMON_DEV
    else if (const char* qa = std::getenv("WL_ICON_ROM")) ui::set_species_rom(qa);
#endif
}
}  // namespace wl
