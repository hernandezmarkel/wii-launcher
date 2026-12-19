#include "ui_assets.h"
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

static ImU32 type_color(const std::string& types) {
    struct T { const char* name; ImU32 color; };
    static const T table[] = {{"Eléctrico", IM_COL32(246, 214, 72, 255)}, {"Agua", IM_COL32(104, 176, 255, 255)}, {"Fuego", IM_COL32(255, 140, 90, 255)},
        {"Fantasma", IM_COL32(176, 140, 255, 255)}, {"Bicho", IM_COL32(170, 220, 90, 255)}, {"Planta", IM_COL32(110, 220, 120, 255)},
        {"Hada", IM_COL32(255, 150, 200, 255)}, {"Hielo", IM_COL32(140, 230, 240, 255)}, {"Normal", IM_COL32(190, 196, 210, 255)},
        {"Lucha", IM_COL32(230, 110, 90, 255)}, {"Veneno", IM_COL32(190, 110, 220, 255)}, {"Tierra", IM_COL32(220, 180, 100, 255)},
        {"Volador", IM_COL32(150, 180, 250, 255)}, {"Psíquico", IM_COL32(255, 120, 160, 255)}, {"Roca", IM_COL32(200, 180, 130, 255)},
        {"Dragón", IM_COL32(120, 130, 250, 255)}, {"Siniestro", IM_COL32(160, 130, 120, 255)}, {"Acero", IM_COL32(170, 190, 210, 255)}};
    for (const auto& t : table) if (types.rfind(t.name, 0) == 0) return t.color;
    return IM_COL32(190, 196, 210, 255);
}

void PokemonUi::View::team_page(const ProfileSnapshot& profile, bool rival, Permissions view) {
    ImGui::PushID(rival ? "equipo-rival" : "equipo-propio");
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    {
        // Cabecera con banner: título, alias, medallas y tiempo.
        const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(96.f));
        d->AddRectFilled(p, q, IM_COL32(18, 52, 56, 255), px(20));
        ui::draw_cover(d, ui::image("banner_day"), ImVec2(p.x + width * 0.35f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 150));
        d->AddRect(p, q, IM_COL32(48, 100, 96, 255), px(20), px(1));
        ImGui::PushFont(strong, 30.f);
        d->AddText(ImVec2(p.x + px(24), p.y + px(14)), colors.ink, rival ? "Equipo del rival" : "Equipo actual");
        ImGui::PopFont();
        std::string sub = profile.alias.empty() ? std::string("No hay un equipo verificado disponible.")
                                                : profile.alias + "  ·  " + (profile.stale ? "Datos desactualizados" : profile.updated_at);
        if (!profile.location.empty()) sub += "  ·  " + profile.location + "  ·  " + profile.activity;
        ImGui::PushFont(regular, 16.f);
        d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(230, 240, 245, 255), sub.c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(width, px(106.f)));
    }
    if (!profile.favorite.empty()) body(("Favorito: " + profile.favorite).c_str());
    auto& selected = rival ? rival_member : own_member;
    const bool visible = !rival || allowed(view, Visibility::Identity);
    if (rival && !visible) body("Equipo oculto por privacidad.");
    else {
        const float gap = px(16.f);
        const float cw = (width - gap) * 0.5f, ch = px(112.f);
        for (std::size_t i = 0; i < profile.team.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            if (i % 2) ImGui::SameLine(0, gap);
            const auto& member = profile.team[i];
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::BeginDisabled(!member.has_value());
            if (ImGui::Selectable("##miembro", false, ImGuiSelectableFlags_None, ImVec2(cw, ch))) { selected = static_cast<int>(i); tick_sound(); }
            ImGui::EndDisabled();
            const bool chosen = selected == static_cast<int>(i) && member;
            const bool hot = ImGui::IsItemHovered() && member;
            d->AddRectFilled(p, ImVec2(p.x + cw, p.y + ch), chosen ? colors.selection : hot ? colors.raised : colors.surface, px(18));
            d->AddRect(p, ImVec2(p.x + cw, p.y + ch), chosen ? colors.accent : colors.edge, px(18), px(1));
            const float cy = p.y + ch * 0.5f;
            const ImU32 tone = member ? type_color(member->types) : colors.muted;
            d->AddRectFilled(ImVec2(p.x + px(18), cy - px(30)), ImVec2(p.x + px(78), cy + px(30)), (tone & 0x00ffffffu) | (40u << 24), px(16));
            d->AddCircleFilled(ImVec2(p.x + px(48), cy), px(11), tone);
            if (!member) {
                ImGui::PushFont(regular, 18.f);
                d->AddText(ImVec2(p.x + px(96), cy - ImGui::GetFontSize() * 0.5f), colors.muted, ("Hueco " + std::to_string(i + 1) + "  ·  Vacío").c_str());
                ImGui::PopFont();
                ImGui::PopID();
                continue;
            }
            ImGui::PushFont(strong, 21.f);
            d->AddText(ImVec2(p.x + px(96), p.y + px(14)), colors.ink, (member->nickname.empty() ? member->species : member->nickname).c_str());
            ImGui::PopFont();
            ImGui::PushFont(regular, 15.f);
            d->AddText(ImVec2(p.x + px(96), p.y + px(42)), tone, (member->types + "  ·  Nv. " + std::to_string(member->level)).c_str());
            const float bx0 = p.x + px(96), bx1 = p.x + cw - px(120);
            const float frac = member->max_hp ? std::clamp(static_cast<float>(member->hp) / static_cast<float>(member->max_hp), 0.f, 1.f) : 0.f;
            d->AddRectFilled(ImVec2(bx0, p.y + px(80)), ImVec2(bx1, p.y + px(88)), colors.raised, px(4));
            d->AddRectFilled(ImVec2(bx0, p.y + px(80)), ImVec2(bx0 + (bx1 - bx0) * frac, p.y + px(88)), colors.accent, px(4));
            d->AddText(ImVec2(bx1 + px(12), p.y + px(76)), colors.muted, (std::to_string(member->hp) + " / " + std::to_string(member->max_hp) + " PS").c_str());
            ImGui::PopFont();
            ui::icon(d, "derecha", ImVec2(p.x + cw - px(28), p.y + px(26)), px(20), colors.muted);
            ImGui::PopID();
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
