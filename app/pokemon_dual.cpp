#include "pokemon_view.h"
#include "ui_assets.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace wl {
using namespace pokemon;
namespace {
const char* invitation_text(Invitation status) {
    switch (status) {
        case Invitation::Draft: return "Borrador";
        case Invitation::Invited: return "Invitado";
        case Invitation::Pending: return "Pendiente de aceptación";
        case Invitation::Accepted: return "Aceptada";
        case Invitation::Rejected: return "Rechazada";
        case Invitation::Expired: return "Expirada";
        case Invitation::Offline: return "Sin conexión";
        case Invitation::Error: return "Error de invitación";
    }
    return "";
}
const char* stage_text(StageKind kind) {
    switch (kind) {
        case StageKind::Gym: return "Gimnasio";
        case StageKind::Event: return "Evento";
        case StageKind::Voluntary: return "Voluntario";
    }
    return "";
}
bool valid_code(std::string_view code) {
    return code.size() >= 6 && code.size() <= 24 && std::all_of(code.begin(), code.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-';
    });
}
}

void PokemonUi::View::init_dual() {
#ifdef WL_POKEMON_DEV
    if (mock) {
        own_profile = dev::profile(false);
        rival_profile = dev::profile(true);
        if (preview == "dual" || preview == "dual-rules") {
            open_dual();
            if (preview == "dual-rules") dual_step = 1;
        }
        if (preview == "dual-session" || preview == "pvp" || preview == "dual-compat" || preview == "dual-rival" || preview == "dual-rules-tab" || preview == "dual-combat") {
            const auto found = std::find_if(slots.begin(), slots.end(), [](const SaveSlot& slot) { return slot.mode == Mode::Dualocke; });
            if (found != slots.end()) load_dual(*found);
            screen = Screen::Dual;
            if (preview == "pvp") dual_tab = 2;
            if (preview == "dual-compat") dual_tab = 3;
            if (preview == "dual-rival") dual_tab = 4;
            if (preview == "dual-rules-tab") dual_tab = 1;
            if (preview == "dual-combat") dual_tab = 2;
        }
        if (preview == "profile") screen = Screen::Profile;
        if (preview == "profile-captures") { screen = Screen::Profile; profile_tab = 1; }
        if (preview == "profile-privacy") { screen = Screen::Profile; profile_tab = 3; }
        if (preview == "profile-card") { screen = Screen::Profile; profile_tab = 4; }
        if (preview == "profile-graves") { screen = Screen::Profile; profile_tab = 2; }
    }
#endif
}

void PokemonUi::View::open_dual() {
    if (!dual_manage) {
        if (dual.player.edition != game().id && dual.invitation == Invitation::Draft) {
            dual.player.edition = game().id;
            dual.rival.edition = game().id;
        }
    }
    go(Screen::Dual);
}

void PokemonUi::View::begin_dual() {
    remember_dual();
    dual = {};
    proposal = {};
    dual_progress = {};
    battles.clear();
    current_dual_slot.clear();
    dual_manage = dual_archived = manifest_checked = proposal_regenerates = false;
    dual_step = dual_tab = 0;
    invitation_code[0] = dual_seed[0] = 0;
    open_dual();
}

void PokemonUi::View::remember_dual() {
    if (!current_dual_slot.empty() && dual_manage)
        dual_slots[current_dual_slot] = {dual, dual_progress, battles, manifest_checked, dual_archived};
}

void PokemonUi::View::load_dual(const SaveSlot& slot) {
    if (!mock_active()) return;
    if (current_dual_slot != slot.id) {
        remember_dual();
        current_dual_slot = slot.id;
        const auto found = dual_slots.find(slot.id);
        if (found != dual_slots.end()) {
            dual = found->second.session;
            dual_progress = found->second.progress;
            battles = found->second.results;
            manifest_checked = found->second.validated;
        } else {
            dual = {};
            seed_dual_fixture();
            dual.id = slot.id;
            dual.rival_id = slot.rival_id;
            dual.player.edition = slot.edition;
            manifest_checked = false;
        }
        proposal = {};
        proposal_regenerates = false;
        pvp_fixture = 0;
        dual_tab = 0;
    }
    dual_archived = slot.state != SlotState::Active;
    dual_manage = true;
#ifdef WL_POKEMON_DEV
    rival_profile = dev::profile(true);
    if (dual.rival_id == "fixture-lumen") rival_profile.alias = "Lumen";
#endif
}

void PokemonUi::View::seed_dual_fixture() {
#ifdef WL_POKEMON_DEV
    if (!mock) return;
    dual.id = "dual-fixture";
    dual.player_id = "fixture-niebla";
    dual.rival_id = "fixture-ambar";
    dual.player.edition = editions[1].id;
    dual.rival.edition = editions[0].id;
    dual.player.rules = dual.player.content = dual.player.runtime = dual.player.algorithm = dual.player.catalog = "fixture-v1";
    dual.player.rom_revision = "fixture-b2";
    dual.player.seed = "demo-niebla";
    dual.rival = dual.player;
    dual.rival.edition = editions[0].id;
    dual.rival.rom_revision = "fixture-w2";
    dual.rival.seed = dual.rules.shared_seed ? dual.player.seed : "demo-ambar";
    dual.invitation = Invitation::Accepted;
    dual.accepted_player = dual.accepted_rival = dual.rules.revision;
    if (dual.rules.calendar.empty()) dual.rules.calendar.push_back({"fixture-gym", "Primer gimnasio", StageKind::Gym, ResultKind::Official, true});
    dual_progress = {2,2,true,false,false,true};
    battles = {{"fixture-combat-1", "Niebla", "24/11/2026", ResultKind::Official, BattleStatus::Resolved},
        {"fixture-combat-2", "", "", ResultKind::Friendly, BattleStatus::Interrupted}};
    dual_manage = true;
#endif
}

void PokemonUi::View::dual_page() {
    if (!dual_manage) {
        if (dual_step >= 0) dual_create();
        else dual_dashboard();
    } else {
        if (dual_archived) body("Sesión archivada.");
        dual_dashboard();
    }
}
void PokemonUi::View::dual_create() {
    {
        static const char* step_name[] = {"Rival", "Reglas", "Confirmación"};
        static const char* step_text[] = {"Elige con quién jugarás y su edición.", "Acordad las condiciones antes de generar la partida.", "Revisa la propuesta y envía la invitación."};
        const int s = std::clamp(dual_step, 0, 2);
        const auto head = "Paso " + std::to_string(s + 1) + " de 3  ·  " + step_name[s];
        info_banner(s == 1 ? "opciones" : "grupo", head.c_str(), step_text[s]);
    }
    if (dual_step == 0) {
        auto* d = ImGui::GetWindowDrawList();
        const ImVec2 top = ImGui::GetCursorScreenPos();
        (void)top;
        const char* source[] = {"Amigos", "Código de invitación"};
        form_row_begin("Invitar mediante");
        ImGui::Combo("##via", &invitation_type, source, 2);
        form_row_end();
        if (invitation_type == 0) {
            if (mock_active()) {
                const char* options[] = {"Ámbar (fixture)", "Lumen (fixture)"};
                form_row_begin("Amigo");
                ImGui::Combo("##amigo", &friend_index, options, 2);
                form_row_end();
            } else {
                form_row_begin("Lista de amigos", "Aparecerá cuando exista un servicio de invitaciones.");
                form_row_end();
            }
        } else {
            form_row_begin("Código", "Entre 6 y 24 letras, números o guiones.");
            ImGui::InputTextWithHint("##codigo", "6–24 letras, números o guiones", invitation_code.data(), invitation_code.size());
            form_row_end();
            if (invitation_code[0] && !valid_code(invitation_code.data())) status("Código con formato inválido.", true);
            toggle_row("Usar código recibido", &stranger_code);
        }
        const auto* selected = find_edition(dual.rival.edition);
        form_row_begin("Edición del rival");
        if (ImGui::BeginCombo("##edicion", selected ? selected->name : "Seleccionar")) {
            for (const auto& item : editions) {
                if (!compatible_editions(game().id, item.id)) continue;
                if (ImGui::Selectable(item.name, selected == &item)) dual.rival.edition = item.id;
            }
            ImGui::EndCombo();
        }
        form_row_end();
        (void)d;
        body("La misma edición y las ediciones de la misma pareja pueden ser compatibles. Se comprueban sus revisiones y contenido.");
        const int r = step_footer("Volver", "Siguiente");
        if (r == 1) dual_step = 1;
        if (r == -1) go(Screen::Saves);
    } else if (dual_step == 1) {
        dual_rules(dual.rules);
        const int r1 = step_footer("Volver", "Revisar propuesta", validate(dual.rules.battle).empty());
        if (r1 == 1) dual_step = 2;
        if (r1 == -1) dual_step = 0;
    } else {
        const auto* rival = find_edition(dual.rival.edition);
        body((std::string(game().name) + " / " + (rival ? rival->name : "Edición por decidir")).c_str(), false);
        body(dual.rules.shared_seed ? "Semilla compartida. Se confirma con ambos participantes." :
            "Semillas independientes. Cada participante conserva la suya.");
        body(("Revisión " + std::to_string(dual.rules.revision) + " · " +
            std::to_string(dual.rules.calendar.size()) + " hitos de calendario · máximo una medalla de diferencia").c_str());
        ImGui::BeginDisabled(dual.invitation == Invitation::Pending || dual.invitation == Invitation::Invited);
        ImGui::SetNextItemWidth(std::min(px(250), ImGui::GetContentRegionAvail().x * .48f));
        ImGui::InputTextWithHint(dual.rules.shared_seed ? "Semilla compartida" : "Mi semilla",
            "Hasta 64 caracteres", dual_seed.data(), dual_seed.size());
        ImGui::SameLine();
        if (button("Generar semilla"))
            std::snprintf(dual_seed.data(), dual_seed.size(), "%s", generate_seed().c_str());
        ImGui::EndDisabled();
        status(invitation_text(dual.invitation), dual.invitation == Invitation::Error || dual.invitation == Invitation::Offline);
        const bool invite_ok = (invitation_type == 0 || valid_code(invitation_code.data())) &&
            compatible_editions(game().id, dual.rival.edition) && validate(dual.rules.battle).empty();
        RandomConfig seed_check;
        seed_check.seed = dual_seed.data();
        const bool seed_ok = dual_seed[0] && validate(seed_check).empty();
        if (!seed_ok) body("Introduce o genera una semilla válida para tu partida.");
        const char* invite_label = invitation_type == 1 && stranger_code ? "Revisar código recibido" : "Enviar invitación";
        if (button(invite_label, true, capabilities().dual && invite_ok && seed_ok &&
            dual.invitation != Invitation::Pending && dual.invitation != Invitation::Invited && dual.invitation != Invitation::Accepted)) {
            dual.invitation = stranger_code && invitation_type == 1 ? Invitation::Invited : Invitation::Pending;
            dual.accepted_player = dual.invitation == Invitation::Pending ? dual.rules.revision : 0;
            dual.accepted_rival = 0;
            dual.player.seed = dual_seed.data();
        }
        if (!capabilities().dual) body("Enviar y aceptar invitaciones requiere el servicio Dualocke.");
#ifdef WL_POKEMON_DEV
        if (mock && (dual.invitation == Invitation::Pending || dual.invitation == Invitation::Invited)) {
            if (button("Aceptar ambas partes (demo)", true)) {
                const auto rival_edition = dual.rival.edition;
                const auto player_seed = dual.player.seed;
                seed_dual_fixture();
                dual.player.edition = game().id;
                dual.rival.edition = rival_edition;
                dual.rival_id = friend_index == 0 ? "fixture-ambar" : "fixture-lumen";
                dual.player.seed = player_seed;
                if (dual.rules.shared_seed) dual.rival.seed = player_seed;
                if (create_slot(Mode::Dualocke, dual.rival_id)) {
                    current_dual_slot = slots.back().id;
                    dual.id = current_dual_slot;
                    dual_archived = slots.back().state != SlotState::Active;
                    dual_progress = {0,0,true,false,false,true};
                    battles.clear();
                    if (dual.rival_id == "fixture-lumen") rival_profile.alias = "Lumen";
                }
            }
            if (button("Rechazar (demo)")) dual.invitation = Invitation::Rejected;
            ImGui::SameLine();
            if (button("Expirar (demo)")) dual.invitation = Invitation::Expired;
            ImGui::SameLine();
            if (button("Sin conexión (demo)")) dual.invitation = Invitation::Offline;
            ImGui::SameLine();
            if (button("Error (demo)")) dual.invitation = Invitation::Error;
        }
#endif
    }
}

void PokemonUi::View::dual_rules(DualRules& rules) {
    toggle_row("Semilla compartida", &rules.shared_seed);
    toggle_row("Jugar con el rival sin conexión", &rules.offline_play);
    toggle_row("Rescate manual en gimnasios", &rules.rescue);
    if (rules.rescue) body("Si te quedas sin equipo utilizable en un gimnasio, podéis acordar huevos a cuenta de capturas futuras. Los detalles se acuerdan durante la partida.");
    toggle_row("Permitir sustituto con aprobación", &rules.substitute);
    section("Calendario", "Marca cuándo se juega un combate oficial. Los amistosos quedan fuera de la puntuación.");
    const char* stages[] = {"Gimnasio", "Evento", "Voluntario"};
    form_row_begin("Nombre");
    ImGui::InputTextWithHint("##hito", "Nombre del gimnasio o evento", stage_name.data(), stage_name.size());
    form_row_end();
    form_row_begin("Tipo de hito");
    ImGui::Combo("##tipo-hito", &calendar_kind, stages, 3);
    form_row_end();
    toggle_row("Combate oficial", &calendar_official);
    if (calendar_official) toggle_row("Bloquear la siguiente medalla hasta resolverlo", &calendar_required);
    if (button("Añadir al calendario", true, stage_name[0] && rules.calendar.size() < 64)) {
        rules.calendar.push_back({"stage-" + std::to_string(next_calendar++), stage_name.data(),
            static_cast<StageKind>(calendar_kind), calendar_official ? ResultKind::Official : ResultKind::Friendly,
            calendar_official && calendar_required});
        stage_name[0] = 0;
    }
    for (std::size_t i = 0; i < rules.calendar.size(); ++i) {
        const auto& stage = rules.calendar[i];
        ImGui::PushID(stage.id.c_str());
        body((stage.label + " · " + stage_text(stage.kind) + " · " +
            (stage.scoring == ResultKind::Official ? "Oficial" : "Amistoso") + (stage.required ? " · Obligatorio" : "")).c_str(), false);
        if (button("Quitar hito")) {
            rules.calendar.erase(rules.calendar.begin() + static_cast<std::ptrdiff_t>(i));
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }
    section("Reglas de combate");
    auto& battle = rules.battle;
    int format = static_cast<int>(battle.format);
    const char* formats[] = {"Individual", "Dobles"};
    form_row_begin("Formato");
    if (ImGui::Combo("##formato", &format, formats, 2)) battle.format = static_cast<BattleFormat>(format);
    form_row_end();
    form_row_begin("Pokémon por lado");
    ImGui::SliderInt("##por-lado", &battle.team_size, 1, 6);
    form_row_end();
    toggle_row("Vista previa de equipo en el juego", &battle.preview);
    random_lists("Excluir especies", battle.species, true);
    random_lists("Excluir habilidades", battle.abilities);
    random_lists("Excluir objetos", battle.items);
    random_lists("Excluir movimientos", battle.moves);
    for (const auto& error : validate(battle)) status(error.c_str(), true);
    body("El equipo actual entra según las reglas acordadas. El motor debe resolver el Level Cap de combate cuando difiera entre participantes.");
}

void PokemonUi::View::dual_dashboard() {
    if (dual_tab == 0) dual_progress_page();
    if (dual_tab == 1) dual_agreement();
    if (dual_tab == 2) dual_battle_page();
    if (dual_tab == 3) dual_manifest_page();
    if (dual_tab == 4) {
        const auto mask = reciprocal(own_visibility, rival_visibility);
        const auto filtered = rival_view(rival_profile, own_visibility, rival_visibility);
        team_page(filtered, true, mask);
        if (ImGui::CollapsingHeader("Capturas del rival")) journal_page(filtered, false);
        if (ImGui::CollapsingHeader("Cementerio del rival")) journal_page(filtered, true);
        if (button("Revisar mi privacidad")) { profile_tab = 3; go(Screen::Profile); }
    }
}

void PokemonUi::View::dual_progress_page() {
    if (dual_manage) {
        auto* d = ImGui::GetWindowDrawList();
        const float width = ImGui::GetContentRegionAvail().x;
        ImGui::Dummy(ImVec2(0, px(14)));
        const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(96.f));
        d->AddRectFilled(p, q, IM_COL32(40, 24, 52, 255), px(20));
        ui::draw_cover(d, ui::image("banner_sunset"), ImVec2(p.x + width * 0.4f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 170));
        d->AddRect(p, q, IM_COL32(90, 56, 100, 255), px(20), px(1));
        const auto rival_name = rival_profile.alias.empty() ? std::string("Rival") : rival_profile.alias;
        const auto head = (own_profile.alias.empty() ? std::string("Tú") : own_profile.alias) + "   " +
            std::to_string(dual_progress.player_medals.value_or(0)) + " – " + std::to_string(dual_progress.rival_medals.value_or(0)) + "   " + rival_name;
        ImGui::PushFont(strong, 30.f);
        d->AddText(ImVec2(p.x + px(24), p.y + px(14)), IM_COL32(240, 244, 250, 255), head.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 16.f);
        d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(235, 230, 240, 255),
            dual_progress.online && !dual_progress.stale ? "Medallas  ·  Estado actualizado" : "Medallas  ·  Último progreso confirmado");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(width, px(110.f)));
    } else section("Progreso y calendario");
    if (dual_manage) {
        caption(dual_progress.rival_online ? "Rival conectado (fixture)" : "Rival desconectado (fixture)");
        caption(dual_progress.online && !dual_progress.stale ? "Estado de demostración actualizado" : "Último estado confirmado · sin conexión local");
        switch (next_medal(dual_progress)) {
            case MedalGate::Allowed: status("Siguiente medalla permitida según el último estado."); break;
            case MedalGate::Gap: status("Siguiente medalla bloqueada por diferencia de medallas.", true); break;
            case MedalGate::OfficialPending: status("Resuelve primero el combate oficial pendiente.", true); break;
            case MedalGate::AwaitingSync: status("Confirma el progreso antes de intentar la siguiente medalla.", true); break;
        }
        if (mock_active() && ImGui::CollapsingHeader("Casos de progreso (demo)")) {
            if (button("2 frente a 2")) dual_progress = {2,2,true,false,false,true};
            ImGui::SameLine();
            if (button("3 frente a 2")) dual_progress = {3,2,true,false,false,false};
            toggle_row("Combate oficial pendiente", &dual_progress.official_pending);
            toggle_row("Conexión local", &dual_progress.online);
            toggle_row("Datos desactualizados", &dual_progress.stale);
            toggle_row("Rival conectado", &dual_progress.rival_online);
        }
    } else body("El progreso validado aparecerá cuando haya una sesión activa.");
    body("Explorar y recoger objetos puede seguir disponible. La regla limita la adquisición de la próxima medalla y la aplica el motor del juego.");
    if (dual.rules.calendar.empty()) body("No hay hitos acordados.");
    if (!dual.rules.calendar.empty()) {
        auto* d = ImGui::GetWindowDrawList();
        const float width = ImGui::GetContentRegionAvail().x, rh = px(76.f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float total = rh * static_cast<float>(dual.rules.calendar.size());
        d->AddRectFilled(p, ImVec2(p.x + width, p.y + total), colors.surface, px(20));
        d->AddRect(p, ImVec2(p.x + width, p.y + total), colors.edge, px(20), px(1));
        std::size_t i = 0;
        for (const auto& stage : dual.rules.calendar) {
            const ImVec2 r(p.x, p.y + rh * static_cast<float>(i));
            if (i) d->AddLine(ImVec2(r.x + px(18), r.y), ImVec2(r.x + width - px(18), r.y), colors.edge);
            d->AddRectFilled(ImVec2(r.x + px(18), r.y + px(16)), ImVec2(r.x + px(62), r.y + px(60)), colors.raised, px(12));
            ui::icon(d, stage.scoring == ResultKind::Official ? "medalla" : "bandera", ImVec2(r.x + px(40), r.y + px(38)), px(24),
                stage.scoring == ResultKind::Official ? colors.accent : colors.muted);
            ImGui::PushFont(strong, 19.f);
            d->AddText(ImVec2(r.x + px(78), r.y + px(12)), colors.ink, stage.label.c_str());
            ImGui::PopFont();
            ImGui::PushFont(regular, 15.f);
            const std::string sub = std::string(stage_text(stage.kind)) + "  ·  " + (stage.scoring == ResultKind::Official ? "Oficial" : "Amistoso");
            d->AddText(ImVec2(r.x + px(78), r.y + px(42)), colors.muted, sub.c_str());
            if (stage.required) {
                const char* tag = "Obligatorio";
                const ImVec2 ts = ImGui::CalcTextSize(tag);
                d->AddText(ImVec2(r.x + width - px(24) - ts.x, r.y + px(38) - ts.y * 0.5f), IM_COL32(255, 200, 100, 255), tag);
            }
            ImGui::PopFont();
            ++i;
        }
        ImGui::Dummy(ImVec2(width, total + px(8)));
    }
    if (dual_manage) {
        section("Comparativa");
        const auto visible = rival_view(rival_profile, own_visibility, rival_visibility);
        const auto times = "Tiempo: " + (own_profile.minutes ? std::to_string(*own_profile.minutes) + " min" : "sin datos") +
            " / " + (visible.minutes ? std::to_string(*visible.minutes) + " min" : "oculto");
        body(times.c_str());
        const auto wins = [&](const std::string& alias) {
            return std::count_if(battles.begin(), battles.end(), [&](const BattleResult& battle) {
                return battle.kind == ResultKind::Official && battle.status == BattleStatus::Resolved && battle.winner == alias;
            });
        };
        const auto local_wins = wins(own_profile.alias), rival_wins = wins(visible.alias);
        body(("Victorias oficiales: " + std::to_string(local_wins) + " / " + std::to_string(rival_wins)).c_str());
        auto count = [](const auto& captures, bool lost) {
            return std::count_if(captures.begin(), captures.end(), [lost](const auto& item) { return item.fainted == lost && !item.pvp; });
        };
        const auto mask = reciprocal(own_visibility, rival_visibility);
        for (const bool lost : {false, true}) {
            const bool rival_allowed = allowed(mask, Visibility::Identity) && allowed(mask, lost ? Visibility::Losses : Visibility::Captures);
            body(((lost ? "Bajas: " : "Capturas: ") + std::to_string(count(own_profile.captures, lost)) + " / " +
                (rival_allowed ? std::to_string(count(visible.captures, lost)) : "oculto")).c_str());
        }
        if (local_wins == rival_wins) body("Empate en victorias oficiales. El cierre de temporada queda por acordar.");
        if (ImGui::CollapsingHeader("Archivo y abandono")) {
            if (button("Archivar sesión", false, !dual_archived)) ImGui::OpenPopup("Archivar Dualocke");
            ImGui::SetNextWindowSize(ImVec2(px(418), 0), ImGuiCond_Appearing);
            if (ImGui::BeginPopupModal("Archivar Dualocke", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                body("Se conserva el historial de la sesión de demostración.");
                if (button("Confirmar archivo", true)) {
                    auto found = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& slot) { return slot.id == current_dual_slot; });
                    if (found != slots.end()) { found->state = SlotState::Archived; found->pinned = false; }
                    dual_archived = true;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (button("Cancelar")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            if (button("Preparar copia individual (demo)", false, !current_dual_slot.empty())) {
                const auto found = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& slot) { return slot.id == current_dual_slot; });
                if (found != slots.end()) {
                    auto detached = inactive_copy(*found, "fixture-copy-" + std::to_string(next_slot++));
                    detached.mode = Mode::Randomlocke;
                    slot_id = detached.id;
                    slots.push_back(std::move(detached));
                    save_filter = 1;
                    go(Screen::Saves);
                }
            }
            button("Solicitar sustituto", false, false);
            body("Separar una copia y sustituir al rival requieren soporte de guardados y consentimiento.");
        }
    }
}

void PokemonUi::View::dual_agreement() {
    info_banner("opciones", "Acuerdo de reglas", "Las reglas vigentes y las revisiones que ambos participantes deben aprobar.");
    body(("Revisión vigente " + std::to_string(dual.rules.revision) +
        (rules_accepted(dual) ? " · Aceptada por ambos" : " · Pendiente de aceptación")).c_str(), false);
    body("Para activar una revisión nueva, ambos participantes deben aprobarla. Los cambios que exigen regenerar se bloquean en esta partida.");
    if (!dual_manage || dual_archived) return;
    if (ImGui::CollapsingHeader("Preparar una nueva revisión")) {
        if (proposal.revision <= dual.rules.revision) {
            proposal = dual.rules;
            ++proposal.revision;
        }
        {
            const bool submitted = dual.pending_rules.has_value();
            ImGui::BeginDisabled(submitted);
            dual_rules(proposal);
            toggle_row("El cambio requiere regenerar la partida (fixture)", &proposal_regenerates);
            if (button("Proponer revisión", true, !proposal_regenerates && validate(proposal.battle).empty())) {
                dual.pending_rules = proposal;
                dual.pending_player = true;
                dual.pending_rival = false;
            }
            ImGui::EndDisabled();
        }
        if (dual.pending_rules) {
            body(("Revisión " + std::to_string(dual.pending_rules->revision) + " · Tu aceptación registrada · Pendiente del rival").c_str());
            if (button("Aceptar como rival (demo)", true)) {
                dual.pending_rival = true;
                if (apply_proposal(dual, proposal_regenerates)) {
                    manifest_checked = false;
                    notice = "Revisión aplicada en la demostración.";
                }
            }
            if (button("Retirar propuesta")) {
                dual.pending_rules.reset();
                dual.pending_player = dual.pending_rival = false;
            }
        }
    }
    if (!notice.empty()) status(notice.c_str());
}

void PokemonUi::View::dual_battle_page() {
    info_banner("medalla", "Preparación del combate", "Inicia el combate frente al rival activo dentro del juego.");
    const auto& rules = dual.rules.battle;
    const auto format = rules.format == BattleFormat::Doubles ? "Dobles" : "Individual";
    body((std::string(format) + " · " + std::to_string(rules.team_size) + " por lado · " +
        (rules.preview ? "Vista previa en juego" : "Sin vista previa")).c_str(), false);
    body("El equipo actual entra al combate. El motor igualará los niveles al Level Cap acordado durante el combate y conservará los niveles del guardado.");
    const auto team_count = [](const ProfileSnapshot& p) {
        return static_cast<int>(std::count_if(p.team.begin(), p.team.end(), [](const auto& i) { return i.has_value(); }));
    };
    for (const auto& error : validate(rules, dual_manage ? std::optional{team_count(own_profile)} : std::nullopt))
        status(error.c_str(), true);
    body("La disponibilidad del equipo del rival se confirma dentro del juego.");
    if (!dual_manage || !manifest_checked) status("Compatibilidad y Level Cap compartido pendientes.", true);
    body("Los oficiales cuentan en la clasificación. Las revanchas son amistosas salvo fallo técnico registrado. El PvP restaura consumibles y no provoca muertes permanentes.");
    if (dual_manage && mock_active()) {
        const char* states[] = {"Preparación", "Reconectando (demo)", "Interrumpido (demo)"};
        PK_ROW(Combo, "Estado de combate", &pvp_fixture, states, 3);
        if (pvp_fixture == 1) body("Reconexión pendiente. Los consumibles se restaurarán cuando se cierre la sesión.");
        if (pvp_fixture == 2) status("Sin resultado. La interrupción requiere resolución según las reglas.", true);
    }
    section("Historial de combates");
    if (battles.empty()) body("Aún no hay resultados confirmados.");
    const auto mask = reciprocal(own_visibility, rival_visibility);
    for (const auto& battle : battles) {
        ImGui::PushID(battle.id.c_str());
        const bool ended = battle.status == BattleStatus::Resolved;
        const auto title = std::string(battle.kind == ResultKind::Official ? "Oficial" : "Amistoso") +
            (ended ? " · " + battle.date : " · Interrumpido") + "##match";
        if (ImGui::CollapsingHeader(title.c_str())) {
            if (ended) body(("Ganador: " + battle.winner).c_str(), false);
            else body("Sin resultado puntuable.");
            if (!allowed(mask, Visibility::Identity)) body("Detalles del equipo del rival ocultos por privacidad.");
#ifdef WL_POKEMON_DEV
            if (mock && ended && ImGui::CollapsingHeader("Equipos del combate (demo)")) {
                team_page(dev::battle_profile(false), false, transparent);
                team_page(rival_view(dev::battle_profile(true), own_visibility, rival_visibility), true, mask);
            }
#endif
        }
        ImGui::PopID();
    }
}

void PokemonUi::View::dual_manifest_page() {
    info_banner("hecho", "Compatibilidad", "Antes de conectar, confirma edición, reglas, runtime, catálogo y mods de ambos participantes.");
    if (!dual_manage) {
        body("Necesitas una sesión aceptada para comparar versiones.");
        button("Revalidar", false, false);
        return;
    }
    if (ImGui::BeginTable("##manifest-pair", 2, ImGuiTableFlags_BordersInnerV)) {
        for (const auto* m : {&dual.player, &dual.rival}) {
            ImGui::TableNextColumn();
            heading(m == &dual.player ? "Tú" : "Rival", 17);
            const auto* edition = find_edition(m->edition);
            body(edition ? edition->name : "Edición desconocida", false);
            body(("Runtime " + m->runtime + " · Revisión " + m->rom_revision).c_str());
            body(("Contenido " + m->content + " · Reglas " + m->rules).c_str());
            body(("Catálogo " + m->catalog + " · Protocolo " + std::to_string(m->protocol)).c_str());
        }
        ImGui::EndTable();
    }
    for (auto& difference : compare(dual.player, dual.rival, dual.rules.shared_seed)) status(difference.c_str(), true);
    if (mock_active()) {
        if (button("Variar versión del rival (demo)")) {
            dual.rival.content = dual.rival.content == dual.player.content ? "fixture-otro" : dual.player.content;
            manifest_checked = false;
        }
        if (button("Confirmar y revalidar (demo)", true)) {
            manifest_checked = compare(dual.player, dual.rival, dual.rules.shared_seed).empty();
            notice = manifest_checked ? "Los manifests de demostración son compatibles." : "Resuelve las diferencias indicadas antes de conectar.";
        }
    }
    button("Recuperar referencias de mods", false, false);
    body("La sincronización de contenido requiere autorización explícita y fuentes admitidas. Cada jugador usa su propia ROM.");
    if (!notice.empty()) status(notice.c_str());
}
}  // namespace wl
