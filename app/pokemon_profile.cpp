#include "pokemon_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace wl {
using namespace pokemon;
namespace {
constexpr const char* stat_names[] = {"PS", "Ataque", "Defensa", "At. Esp.", "Def. Esp.", "Velocidad"};
constexpr const char* avatars[] = {"Brújula", "Faro", "Montaña"};
constexpr const char* backgrounds[] = {"Horizonte", "Noche", "Bosque"};
constexpr std::array<std::pair<Visibility, const char*>, 9> privacy_fields{{
    {Visibility::Identity,"Especie, apodo, nivel y tipos"}, {Visibility::Stats,"PS, estadísticas y amistad"},
    {Visibility::Build,"Habilidad, naturaleza, movimientos y objeto"}, {Visibility::Genetics,"IVs y EVs"},
    {Visibility::Origin,"Origen de equipo y capturas"}, {Visibility::Captures,"Capturas"},
    {Visibility::Losses,"Cementerio"}, {Visibility::Location,"Ruta, ciudad y actividad"}, {Visibility::Time,"Tiempo jugado"}
}};
int lookup_number(const std::string& value, int fallback, int min, int max) {
    if (value.empty()) return fallback;
    try {
        std::size_t end = 0;
        const int number = std::stoi(value, &end);
        if (end == value.size() && number >= min && number <= max) return number;
    } catch (const std::exception&) {}
    return fallback;
}
}

void PokemonUi::View::init_profile() {
    own_visibility = static_cast<Permissions>(lookup_number(prefs->get("pokemon.privacy"), friends, 0, transparent));
    avatar_index = lookup_number(prefs->get("pokemon.avatar"), 0, 0, IM_ARRAYSIZE(avatars)-1);
    background_index = lookup_number(prefs->get("pokemon.background"), 0, 0, IM_ARRAYSIZE(backgrounds)-1);
    const auto favorite = prefs->get("pokemon.favoriteSpecies");
    std::snprintf(favorite_species.data(), favorite_species.size(), "%s", favorite.c_str());
    presence.consent = prefs->get("pokemon.presence") == "1";
    presence.share_location = prefs->get("pokemon.presenceLocation") == "1";
    presence.share_activity = prefs->get("pokemon.presenceActivity") == "1";
}

void PokemonUi::View::profile_page() {
    heading("Perfil de entrenador", 30);
    const char* tabs[] = {"Equipo", "Capturas", "Cementerio", "Privacidad", "Tarjeta"};
    const bool horizontal = ImGui::GetContentRegionAvail().x >= px(480);
    for (int i = 0; i < IM_ARRAYSIZE(tabs); ++i) {
        if (i && (horizontal || i != 3)) ImGui::SameLine();
        if (button(tabs[i], profile_tab == i)) profile_tab = i;
    }
    ImGui::Separator();
    switch (profile_tab) {
        case 0:
            team_page(own_profile, false, transparent);
            medals(own_profile);
            break;
        case 1:
        case 2:
            journal_page(own_profile, profile_tab == 2);
            break;
        case 3:
            profile_settings();
            break;
        case 4:
            card("##trainer-card", 0, [&] {
                caption(backgrounds[background_index], colors.accent);
                heading(own_profile.alias.empty() ? "Tu tarjeta" : own_profile.alias.c_str(), 23);
                body((std::string("Avatar ") + avatars[avatar_index] +
                    (favorite_species[0] ? std::string(" · Favorito: ") + favorite_species.data() : "")).c_str());
                if (ImGui::Combo("Avatar", &avatar_index, avatars, IM_ARRAYSIZE(avatars)) && !mock_active())
                    prefs->set("pokemon.avatar", std::to_string(avatar_index));
                if (ImGui::Combo("Fondo", &background_index, backgrounds, IM_ARRAYSIZE(backgrounds)) && !mock_active())
                    prefs->set("pokemon.background", std::to_string(background_index));
                if (ImGui::InputTextWithHint("Pokémon favorito", "Nombre que verás en la tarjeta", favorite_species.data(), favorite_species.size()) &&
                    !mock_active()) prefs->set("pokemon.favoriteSpecies", favorite_species.data());
            });
            break;
    }
}

void PokemonUi::View::profile_settings() {
    section("Visibilidad recíproca", "Solo se intercambian los campos que ambos aceptáis compartir.");
    const char* labels[] = {"Entre amigos", "Competitivo", "Transparente"};
    const Permissions presets[] = {friends, 0, transparent};
    bool changed = false;
    for (int i = 0; i < IM_ARRAYSIZE(labels); ++i) {
        if (i) ImGui::SameLine();
        if (button(labels[i], own_visibility == presets[i])) { own_visibility = presets[i]; changed = true; }
    }
    if (ImGui::CollapsingHeader("Ajustar campos compartidos")) {
        for (const auto& [key, label] : privacy_fields) {
            bool share = allowed(own_visibility, key);
            if (ImGui::Checkbox(label, &share)) {
                const auto bit = static_cast<Permissions>(key);
                if (share) own_visibility |= bit;
                else own_visibility &= ~bit;
                changed = true;
            }
        }
        body("La identidad de un Pokémon también debe ser visible para mostrar detalles de equipo, capturas o bajas.");
    }
    if (changed && !mock_active()) prefs->set("pokemon.privacy", std::to_string(own_visibility));
    body("Por defecto, Entre amigos comparte especie, apodo, nivel y tipos. Las medallas y victorias oficiales se usan para el desafío.");
    if (mock_active()) {
        int simulated = rival_visibility == 0 ? 1 : rival_visibility == transparent ? 2 : 0;
        if (ImGui::Combo("Privacidad del rival (demo)", &simulated, labels, IM_ARRAYSIZE(labels))) rival_visibility = presets[simulated];
        const auto shared = rival_view(rival_profile, own_visibility, rival_visibility);
        const auto mask = reciprocal(own_visibility, rival_visibility);
        if (ImGui::CollapsingHeader("Comprobar qué puedo ver del rival")) {
            team_page(shared, true, mask);
            journal_page(shared, false);
            journal_page(shared, true);
        }
    }
    section("Discord Rich Presence", "La integración está pendiente. Si se habilita, solo compartirá los textos que autorices.");
    if (ImGui::Checkbox("Consentir la publicación de actividad", &presence.consent) && !mock_active())
        prefs->set("pokemon.presence", presence.consent ? "1" : "0");
    ImGui::BeginDisabled(!presence.consent);
    if (ImGui::Checkbox("Compartir ruta o ciudad", &presence.share_location) && !mock_active())
        prefs->set("pokemon.presenceLocation", presence.share_location ? "1" : "0");
    if (ImGui::Checkbox("Compartir actividad actual", &presence.share_activity) && !mock_active())
        prefs->set("pokemon.presenceActivity", presence.share_activity ? "1" : "0");
    ImGui::EndDisabled();
    if (mock_active()) {
        const auto text = presence_text(presence, own_profile);
        if (!text.location.empty() || !text.activity.empty())
            body(("Vista previa local: " + text.location + (text.location.empty() || text.activity.empty() ? "" : " · ") + text.activity).c_str());
    }
}

void PokemonUi::View::team_page(const ProfileSnapshot& profile, bool rival, Permissions view) {
    ImGui::PushID(rival ? "equipo-rival" : "equipo-propio");
    section(rival ? "Equipo del rival" : "Equipo actual");
    if (profile.alias.empty()) body("No hay un equipo verificado disponible.");
    else {
        body((profile.alias + " · " + (profile.stale ? "Datos desactualizados" : profile.updated_at)).c_str(), false);
        if (!profile.location.empty()) body((profile.location + " · " + profile.activity).c_str());
        if (!profile.favorite.empty()) body(("Favorito: " + profile.favorite).c_str());
    }
    auto& selected = rival ? rival_member : own_member;
    const bool visible = !rival || allowed(view, Visibility::Identity);
    if (rival && !visible) body("Equipo oculto por privacidad.");
    else {
        const int columns = ImGui::GetContentRegionAvail().x > px(560) ? 3 : 2;
        if (ImGui::BeginTable("##team", columns, ImGuiTableFlags_SizingStretchSame)) {
            for (std::size_t i = 0; i < profile.team.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                ImGui::TableNextColumn();
                const auto& member = profile.team[i];
                card("##member-slot", 0, [&] {
                    caption(("Hueco " + std::to_string(i + 1)).c_str());
                    const auto width = ImGui::GetContentRegionAvail().x;
                    if (button(member ? member->species.c_str() : "Vacío", selected == static_cast<int>(i), member.has_value(), width))
                        selected = static_cast<int>(i);
                    if (member) {
                        if (!member->nickname.empty()) body(member->nickname.c_str(), false);
                        body(("Nv. " + std::to_string(member->level) + " · " + member->types).c_str());
                    }
                });
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (selected >= 0 && selected < 6) {
            const auto& member = profile.team[static_cast<std::size_t>(selected)];
            if (member) {
                section(member->species.c_str());
                if (allowed(view, Visibility::Stats)) {
                    body(("PS " + std::to_string(member->hp) + " / " + std::to_string(member->max_hp) +
                        " · Amistad " + std::to_string(member->friendship)).c_str());
                    stat_chart(member->stats);
                }
                if (allowed(view, Visibility::Build)) {
                    body(("Habilidad: " + member->ability + " · Naturaleza: " + member->nature + " · Objeto: " + member->held).c_str());
                    for (const auto& move : member->moves) if (!move.empty()) ImGui::BulletText("%s", move.c_str());
                }
                if (allowed(view, Visibility::Genetics)) {
                    if (ImGui::BeginTable("##genes", 3)) {
                        ImGui::TableSetupColumn("Estadística");
                        ImGui::TableSetupColumn("IV");
                        ImGui::TableSetupColumn("EV");
                        ImGui::TableHeadersRow();
                        for (int j = 0; j < 6; ++j) {
                            ImGui::TableNextColumn(); ImGui::TextUnformatted(stat_names[j]);
                            ImGui::TableNextColumn(); ImGui::Text("%d", member->iv[j]);
                            ImGui::TableNextColumn(); ImGui::Text("%d", member->ev[j]);
                        }
                        ImGui::EndTable();
                    }
                }
                if (allowed(view, Visibility::Origin) && !member->origin.empty()) body(("Origen: " + member->origin).c_str());
            }
        }
    }
    ImGui::PopID();
}

void PokemonUi::View::stat_chart(const std::array<int,6>& stats) {
    ImGui::Checkbox("Mostrar gráfico hexagonal", &radar);
    const int limit = std::max(100, *std::max_element(stats.begin(), stats.end()));
    ImGui::TextDisabled("Escala de 0 a %d", limit);
    if (radar) {
        const auto pos = ImGui::GetCursorScreenPos();
        const auto center = pos + ImVec2(px(84), px(82));
        const float radius = px(69);
        std::array<ImVec2, 6> frame, data;
        auto* draw = ImGui::GetWindowDrawList();
        for (std::size_t i = 0; i < stats.size(); ++i) {
            const float angle = -1.5707963f + static_cast<float>(i) * 1.04719755f;
            const auto direction = ImVec2(std::cos(angle), std::sin(angle));
            frame[i] = center + direction * radius;
            data[i] = center + direction * (radius * std::clamp(static_cast<float>(stats[i]) / limit, 0.f, 1.f));
            draw->AddLine(center, frame[i], colors.edge);
        }
        draw->AddPolyline(frame.data(), 6, colors.muted, px(1), ImDrawFlags_Closed);
        draw->AddConvexPolyFilled(data.data(), 6, (colors.accent & 0x00ffffffu) | 0x5a000000u);
        draw->AddPolyline(data.data(), 6, colors.accent, px(2), ImDrawFlags_Closed);
        ImGui::Dummy(ImVec2(px(172), px(166)));
    }
    for (std::size_t i = 0; i < stats.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (radar) ImGui::Text("%s  %d", stat_names[i], stats[i]);
        else {
            const auto label = std::string(stat_names[i]) + "  " + std::to_string(stats[i]);
            ImGui::ProgressBar(std::clamp(static_cast<float>(stats[i]) / limit, 0.f, 1.f),
                ImVec2(std::min(px(270), ImGui::GetContentRegionAvail().x), 0), label.c_str());
        }
        ImGui::PopID();
    }
}

void PokemonUi::View::medals(const ProfileSnapshot& profile) {
    section("Medallas");
    if (profile.medal_dates.empty()) {
        body("El port todavía no ha proporcionado datos.");
        return;
    }
    const int columns = ImGui::GetContentRegionAvail().x >= px(590) ? 8 : 4;
    for (std::size_t i = 0; i < profile.medal_dates.size(); ++i) {
        if (i % columns) ImGui::SameLine();
        ImGui::PushID(static_cast<int>(i));
        const bool earned = profile.medal_dates[i].has_value();
        const auto slot = std::to_string(i + 1);
        const auto label = earned ? "Ganada##medal" : "Pendiente##medal";
        button(label, false, earned, px(68));
        const auto start = ImGui::GetItemRectMin();
        const bool lit = earned && (ImGui::IsItemHovered() || ImGui::IsItemFocused());
        const auto accent = earned ? colors.accent : colors.muted;
        auto* draw = ImGui::GetWindowDrawList();
        const float y = start.y + px(8) - ((!reduced && !system_reduced && lit) ? px(2) : 0);
        const float x = start.x + px(4);
        if (i % 2 == 0)
            draw->AddQuadFilled(ImVec2(x+px(3),y), ImVec2(x+px(6),y+px(3)), ImVec2(x+px(3),y+px(6)), ImVec2(x,y+px(3)), accent);
        else draw->AddRectFilled(ImVec2(x,y), ImVec2(x+px(5),y+px(5)), accent);
        if (lit) ImGui::SetTooltip("Medalla %s · %s", slot.c_str(), profile.medal_dates[i]->c_str());
        ImGui::PopID();
    }
}

void PokemonUi::View::journal_page(const ProfileSnapshot& profile, bool cemetery) {
    ImGui::PushID(cemetery ? "journal-loss" : "journal-capture");
    section(cemetery ? "Cementerio" : "Historial de capturas");
    std::vector<const Capture*> list;
    for (const auto& item : profile.captures)
        if (!item.pvp && item.fainted == cemetery) list.push_back(&item);
    if (list.empty()) body(cemetery ? "No hay bajas visibles." : "No hay capturas visibles.");
    if (!cemetery && !list.empty()) caption(("Última captura · " + list.front()->species).c_str(), colors.accent);
    const int columns = ImGui::GetContentRegionAvail().x > px(490) ? 3 : 2;
    if (ImGui::BeginTable("##journal", columns, ImGuiTableFlags_SizingStretchSame)) {
        for (std::size_t index = 0; index < list.size(); ++index) {
            const auto* item = list[index];
            ImGui::PushID(static_cast<int>(index));
            ImGui::TableNextColumn();
            card("##entry", 0, [&] {
                caption(cemetery ? "Baja" : "Captura");
                body(item->species.c_str(), !cemetery);
                body(item->date.c_str());
                if (!item->origin.empty()) body(item->origin.c_str());
            });
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PopID();
}

}  // namespace wl
