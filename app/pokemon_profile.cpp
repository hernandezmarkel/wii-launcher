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
        case 4: {
            auto* d = ImGui::GetWindowDrawList();
            const float width = ImGui::GetContentRegionAvail().x;
            static const char* bg_images[] = {"banner_sunset", "banner_night", "banner_day"};
            static const ImU32 bg_tints[] = {IM_COL32(40, 24, 52, 255), IM_COL32(24, 26, 60, 255), IM_COL32(18, 52, 56, 255)};
            ImGui::Dummy(ImVec2(0, px(14)));
            const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(96.f));
            const int bi = std::clamp(background_index, 0, 2);
            d->AddRectFilled(p, q, bg_tints[bi], px(20));
            ui::draw_cover(d, ui::image(bg_images[bi]), ImVec2(p.x + width * 0.4f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 170));
            d->AddRect(p, q, colors.edge, px(20), px(1));
            ImGui::PushFont(strong, 30.f);
            d->AddText(ImVec2(p.x + px(24), p.y + px(14)), IM_COL32(240, 244, 250, 255), own_profile.alias.empty() ? "Tu tarjeta" : own_profile.alias.c_str());
            ImGui::PopFont();
            ImGui::PushFont(regular, 16.f);
            d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(235, 240, 245, 255),
                (std::string("Avatar ") + avatars[std::clamp(avatar_index, 0, 2)] +
                    (favorite_species[0] ? std::string("  ·  Favorito: ") + favorite_species.data() : std::string())).c_str());
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(width, px(110.f)));
            card("##trainer-card", 0, [&] {
                if (PK_ROW(Combo, "Avatar", &avatar_index, avatars, IM_ARRAYSIZE(avatars)) && !mock_active())
                    prefs->set("pokemon.avatar", std::to_string(avatar_index));
                if (PK_ROW(Combo, "Fondo", &background_index, backgrounds, IM_ARRAYSIZE(backgrounds)) && !mock_active())
                    prefs->set("pokemon.background", std::to_string(background_index));
                if (PK_ROW(InputTextWithHint, "Pokémon favorito", "Nombre que verás en la tarjeta", favorite_species.data(), favorite_species.size()) &&
                    !mock_active()) prefs->set("pokemon.favoriteSpecies", favorite_species.data());
            });
            break;
        }
    }
}
void PokemonUi::View::profile_settings() {
    {
        auto* d = ImGui::GetWindowDrawList();
        const float width = ImGui::GetContentRegionAvail().x;
        ImGui::Dummy(ImVec2(0, px(14)));
        const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(83.f));
        d->AddRectFilled(p, q, IM_COL32(22, 38, 58, 255), px(20));
        ui::icon(d, "perfil", ImVec2(p.x + px(40), p.y + px(41)), px(30), IM_COL32(140, 200, 255, 255));
        ImGui::PushFont(strong, 21.f);
        d->AddText(ImVec2(p.x + px(72), p.y + px(12)), IM_COL32(140, 200, 255, 255), "Visibilidad recíproca");
        ImGui::PopFont();
        ImGui::PushFont(regular, 16.f);
        d->AddText(ImVec2(p.x + px(72), p.y + px(46)), colors.ink, "Solo se intercambian los campos que ambos aceptáis compartir.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(width, px(99.f)));
    }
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
        if (PK_ROW(Combo, "Privacidad del rival (demo)", &simulated, labels, IM_ARRAYSIZE(labels))) rival_visibility = presets[simulated];
        const auto shared = rival_view(rival_profile, own_visibility, rival_visibility);
        const auto mask = reciprocal(own_visibility, rival_visibility);
        if (ImGui::CollapsingHeader("Comprobar qué puedo ver del rival")) {
            team_page(shared, true, mask);
            journal_page(shared, false);
            journal_page(shared, true);
        }
    }
    section("Discord Rich Presence", "La integración está pendiente. Si se habilita, solo compartirá los textos que autorices.");
    if (toggle_row("Consentir la publicación de actividad", &presence.consent) && !mock_active())
        prefs->set("pokemon.presence", presence.consent ? "1" : "0");
    ImGui::BeginDisabled(!presence.consent);
    if (toggle_row("Compartir ruta o ciudad", &presence.share_location) && !mock_active())
        prefs->set("pokemon.presenceLocation", presence.share_location ? "1" : "0");
    if (toggle_row("Compartir actividad actual", &presence.share_activity) && !mock_active())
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
    sync_species_rom();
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
        d->AddText(ImVec2(p.x + px(24), p.y + px(14)), IM_COL32(240, 244, 250, 255), rival ? "Equipo del rival" : "Equipo actual");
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
            if (const auto* sp = member && member->national > 0 ? ui::species_icon(member->national) : nullptr) ui::draw(d, sp, ImVec2(p.x + px(24), cy - px(24)), ImVec2(p.x + px(72), cy + px(24)));
            else d->AddCircleFilled(ImVec2(p.x + px(48), cy), px(11), tone);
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
            if (member->max_hp > 0) {
            const float frac = member->max_hp ? std::clamp(static_cast<float>(member->hp) / static_cast<float>(member->max_hp), 0.f, 1.f) : 0.f;
            d->AddRectFilled(ImVec2(bx0, p.y + px(80)), ImVec2(bx1, p.y + px(88)), colors.raised, px(4));
            d->AddRectFilled(ImVec2(bx0, p.y + px(80)), ImVec2(bx0 + (bx1 - bx0) * frac, p.y + px(88)), colors.accent, px(4));
            d->AddText(ImVec2(bx1 + px(12), p.y + px(76)), colors.muted, (std::to_string(member->hp) + " / " + std::to_string(member->max_hp) + " PS").c_str());
            }
            ImGui::PopFont();
            ui::icon(d, "derecha", ImVec2(p.x + cw - px(28), p.y + px(26)), px(20), colors.muted);
            ImGui::PopID();
        }
        if (selected >= 0 && selected < 6) {
            const auto& member = profile.team[static_cast<std::size_t>(selected)];
            if (member) {
                ImGui::Dummy(ImVec2(0, px(10)));
                const ImVec2 p = ImGui::GetCursorScreenPos();
                const ImU32 tone = type_color(member->types);
                // Cabecera de la ficha: nombre, nivel, tipo, PS y amistad.
                d->AddRectFilled(p, ImVec2(p.x + width, p.y + px(83)), (tone & 0x00ffffffu) | (30u << 24), px(20));
                d->AddRect(p, ImVec2(p.x + width, p.y + px(83)), (tone & 0x00ffffffu) | (60u << 24), px(20), px(1));
                if (const auto* sp = member->national > 0 ? ui::species_icon(member->national) : nullptr) ui::draw(d, sp, ImVec2(p.x + px(16), p.y + px(17)), ImVec2(p.x + px(64), p.y + px(65)));
                else d->AddCircleFilled(ImVec2(p.x + px(40), p.y + px(41)), px(13), tone);
                ImGui::PushFont(strong, 21.f);
                d->AddText(ImVec2(p.x + px(72), p.y + px(12)), tone, (member->species + "  ·  Nv. " + std::to_string(member->level)).c_str());
                ImGui::PopFont();
                ImGui::PushFont(regular, 16.f);
                d->AddText(ImVec2(p.x + px(72), p.y + px(46)), colors.ink,
                    (member->types + "  ·  " + std::to_string(member->hp) + " / " + std::to_string(member->max_hp) + " PS  ·  Amistad " + std::to_string(member->friendship)).c_str());
                ImGui::PopFont();
                ImGui::Dummy(ImVec2(width, px(83 + 16)));
                const ImVec2 c0 = ImGui::GetCursorScreenPos();
                const bool stats_ok = allowed(view, Visibility::Stats), build_ok = allowed(view, Visibility::Build);
                const float gap2 = px(16.f), lw = stats_ok ? (width - gap2) * 0.46f : 0.f, rw = stats_ok ? width - gap2 - lw : width;
                const float ch2 = px(330.f);
                if (stats_ok) {
                    d->AddRectFilled(c0, ImVec2(c0.x + lw, c0.y + ch2), colors.surface, px(20));
                    d->AddRect(c0, ImVec2(c0.x + lw, c0.y + ch2), colors.edge, px(20), px(1));
                    const auto& stats = member->stats;
                    const int limit = std::max(100, *std::max_element(stats.begin(), stats.end()));
                    if (radar) {
                        const ImVec2 center(c0.x + lw * 0.5f, c0.y + ch2 * 0.5f);
                        const float radius = std::min(lw * 0.3f, ch2 * 0.32f);
                        std::array<ImVec2, 6> data;
                        for (int ring = 1; ring <= 4; ++ring) {
                            std::array<ImVec2, 6> poly;
                            for (std::size_t i = 0; i < 6; ++i) {
                                const float a = -1.5707963f + static_cast<float>(i) * 1.04719755f;
                                poly[i] = ImVec2(center.x + std::cos(a) * radius * ring / 4.f, center.y + std::sin(a) * radius * ring / 4.f);
                            }
                            d->AddPolyline(poly.data(), 6, colors.edge, px(1), ImDrawFlags_Closed);
                        }
                        for (std::size_t i = 0; i < 6; ++i) {
                            const float a = -1.5707963f + static_cast<float>(i) * 1.04719755f;
                            const ImVec2 dir(std::cos(a), std::sin(a));
                            d->AddLine(center, ImVec2(center.x + dir.x * radius, center.y + dir.y * radius), colors.edge);
                            const float f = std::clamp(static_cast<float>(stats[i]) / static_cast<float>(limit), 0.f, 1.f);
                            data[i] = ImVec2(center.x + dir.x * radius * f, center.y + dir.y * radius * f);
                            ImGui::PushFont(regular, 15.f);
                            const ImVec2 ts = ImGui::CalcTextSize(stat_names[i]);
                            d->AddText(ImVec2(center.x + dir.x * (radius + px(30)) - ts.x * 0.5f, center.y + dir.y * (radius + px(24)) - ts.y * 0.5f), colors.muted, stat_names[i]);
                            ImGui::PopFont();
                        }
                        d->AddConvexPolyFilled(data.data(), 6, (colors.accent & 0x00ffffffu) | 0x50000000u);
                        d->AddPolyline(data.data(), 6, colors.accent, px(2), ImDrawFlags_Closed);
                        for (const auto& v : data) d->AddCircleFilled(v, px(4), colors.accent);
                    } else {
                        for (std::size_t i = 0; i < 6; ++i) {
                            const float y = c0.y + px(26.f) + static_cast<float>(i) * px(46.f);
                            ImGui::PushFont(regular, 16.f);
                            d->AddText(ImVec2(c0.x + px(24), y), colors.muted, stat_names[i]);
                            const std::string value = std::to_string(stats[i]);
                            d->AddText(ImVec2(c0.x + lw - px(24) - ImGui::CalcTextSize(value.c_str()).x, y), colors.ink, value.c_str());
                            ImGui::PopFont();
                            const float f = std::clamp(static_cast<float>(stats[i]) / static_cast<float>(limit), 0.f, 1.f);
                            d->AddRectFilled(ImVec2(c0.x + px(24), y + px(24)), ImVec2(c0.x + lw - px(24), y + px(30)), colors.raised, px(3));
                            d->AddRectFilled(ImVec2(c0.x + px(24), y + px(24)), ImVec2(c0.x + px(24) + (lw - px(48)) * f, y + px(30)), colors.accent, px(3));
                        }
                    }
                }
                {
                    const ImVec2 r0(c0.x + (stats_ok ? lw + gap2 : 0.f), c0.y);
                    d->AddRectFilled(r0, ImVec2(r0.x + rw, r0.y + ch2), colors.surface, px(20));
                    d->AddRect(r0, ImVec2(r0.x + rw, r0.y + ch2), colors.edge, px(20), px(1));
                    int rows = 0;
                    const auto row = [&](const char* label, std::string value) {
                        ImGui::PushFont(regular, 16.f);
                        if (ImGui::CalcTextSize(value.c_str()).x > rw - px(210)) {
                            while (value.size() > 1 && ImGui::CalcTextSize((value + "...").c_str()).x > rw - px(210)) value.pop_back();
                            value += "...";
                        }
                        ImGui::PopFont();
                        const float y = r0.y + px(55.f) * static_cast<float>(rows);
                        ImGui::PushFont(strong, 17.f);
                        d->AddText(ImVec2(r0.x + px(24), y + px(18)), colors.ink, label);
                        ImGui::PopFont();
                        ImGui::PushFont(regular, 16.f);
                        d->AddText(ImVec2(r0.x + rw - px(24) - ImGui::CalcTextSize(value.c_str()).x, y + px(19)), colors.muted, value.c_str());
                        ImGui::PopFont();
                        d->AddLine(ImVec2(r0.x + px(18), y + px(55)), ImVec2(r0.x + rw - px(18), y + px(55)), colors.edge);
                        ++rows;
                    };
                    if (build_ok) {
                        row("Habilidad", member->ability);
                        row("Naturaleza", member->nature);
                        row("Objeto", member->held.empty() ? std::string("Ninguno") : member->held);
                    }
                    if (allowed(view, Visibility::Origin) && !member->origin.empty()) row("Origen", member->origin);
                    if (build_ok) {
                        std::string moves;
                        for (const auto& move : member->moves) if (!move.empty()) moves += (moves.empty() ? "" : "  ·  ") + move;
                        row("Movimientos", moves);
                    }
                    if (stats_ok) {
                        const float y = r0.y + px(55.f) * static_cast<float>(rows);
                        ImGui::PushFont(strong, 17.f);
                        d->AddText(ImVec2(r0.x + px(24), y + px(18)), colors.ink, "Gráfico hexagonal");
                        ImGui::PopFont();
                        ImGui::SetCursorScreenPos(ImVec2(r0.x + rw - px(24 + 46), y + px(14)));
                        ImGui::PushID("radar");
                        if (ImGui::InvisibleButton("##radar", ImVec2(px(46), px(26)))) radar = !radar;
                        ImGui::PopID();
                        d->AddRectFilled(ImVec2(r0.x + rw - px(24 + 46), y + px(14)), ImVec2(r0.x + rw - px(24), y + px(40)), radar ? colors.accent : colors.raised, px(13));
                        d->AddCircleFilled(ImVec2(r0.x + rw - px(radar ? 24 + 13 : 24 + 33), y + px(27)), px(10), radar ? colors.accent_ink : colors.ink);
                    }
                }
                ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + ch2 + px(16.f)));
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
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(0, px(14)));
    const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(96.f));
    int earned_count = 0;
    for (const auto& date : profile.medal_dates) if (date) ++earned_count;
    d->AddRectFilled(p, q, IM_COL32(40, 24, 52, 255), px(20));
    ui::draw_cover(d, ui::image("banner_sunset"), ImVec2(p.x + width * 0.35f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 170));
    d->AddRect(p, q, IM_COL32(90, 56, 100, 255), px(20), px(1));
    ImGui::PushFont(strong, 30.f);
    const std::string head = profile.medal_dates.empty() ? std::string("Medallas") : std::to_string(earned_count) + " de " + std::to_string(profile.medal_dates.size()) + " medallas";
    d->AddText(ImVec2(p.x + px(24), p.y + px(14)), IM_COL32(240, 244, 250, 255), head.c_str());
    ImGui::PopFont();
    ImGui::PushFont(regular, 16.f);
    d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(235, 230, 240, 255), profile.medal_dates.empty() ? "El port todavía no ha proporcionado datos." : "Región de Teselia");
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(width, px(110.f)));
    if (profile.medal_dates.empty()) return;
    static const ImU32 tones[] = {IM_COL32(108, 241, 207, 255), IM_COL32(190, 160, 255, 255), IM_COL32(120, 190, 255, 255), IM_COL32(255, 200, 100, 255)};
    const int columns = 4;
    const float gap = px(16.f), cw = (width - gap * (columns - 1)) / columns, ch = px(150.f);
    for (std::size_t i = 0; i < profile.medal_dates.size(); ++i) {
        if (i % columns) ImGui::SameLine(0, gap);
        ImGui::PushID(static_cast<int>(i));
        const bool earned = profile.medal_dates[i].has_value();
        const ImVec2 c = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##medalla", ImVec2(cw, ch));
        const bool hot = ImGui::IsItemHovered();
        d->AddRectFilled(c, ImVec2(c.x + cw, c.y + ch), hot && earned ? colors.raised : colors.surface, px(18));
        d->AddRect(c, ImVec2(c.x + cw, c.y + ch), colors.edge, px(18), px(1));
        const ImU32 tone = earned ? tones[i % 4] : colors.edge;
        ui::icon(d, "medalla", ImVec2(c.x + cw * 0.5f, c.y + px(46)), px(46), tone);
        ImGui::PushFont(strong, 18.f);
        const std::string name = "Medalla " + std::to_string(i + 1);
        d->AddText(ImVec2(c.x + (cw - ImGui::CalcTextSize(name.c_str()).x) * 0.5f, c.y + px(86)), colors.ink, name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 15.f);
        const char* state = earned ? "Conseguida" : "Pendiente";
        d->AddText(ImVec2(c.x + (cw - ImGui::CalcTextSize(state).x) * 0.5f, c.y + px(114)), earned ? tone : colors.muted, state);
        ImGui::PopFont();
        if (hot && earned) ImGui::SetTooltip("Medalla %zu · %s", i + 1, profile.medal_dates[i]->c_str());
        ImGui::PopID();
    }
}
void PokemonUi::View::journal_page(const ProfileSnapshot& profile, bool cemetery) {
    ImGui::PushID(cemetery ? "journal-loss" : "journal-capture");
    std::vector<const Capture*> list;
    for (const auto& item : profile.captures)
        if (!item.pvp && item.fainted == cemetery) list.push_back(&item);
    auto* d = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(0, px(14)));
    {
        const ImVec2 p = ImGui::GetCursorScreenPos(), q(p.x + width, p.y + px(96.f));
        d->AddRectFilled(p, q, cemetery ? IM_COL32(24, 26, 60, 255) : IM_COL32(18, 52, 56, 255), px(20));
        ui::draw_cover(d, ui::image(cemetery ? "banner_night" : "banner_day"), ImVec2(p.x + width * 0.4f, p.y), q, px(20), 1.0f, IM_COL32(255, 255, 255, 170));
        d->AddRect(p, q, cemetery ? IM_COL32(60, 64, 120, 255) : IM_COL32(48, 100, 96, 255), px(20), px(1));
        ImGui::PushFont(strong, 30.f);
        const std::string head = cemetery ? std::string("Bajas de la partida")
            : list.empty() ? std::string("Historial de capturas") : "Última captura · " + list.front()->species;
        d->AddText(ImVec2(p.x + px(24), p.y + px(14)), IM_COL32(240, 244, 250, 255), head.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 16.f);
        d->AddText(ImVec2(p.x + px(24), p.y + px(58)), IM_COL32(235, 240, 245, 255),
            cemetery ? "Aquí se muestran los registros disponibles de tu aventura." : "Las capturas se ordenan de la más reciente a la más antigua.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(width, px(110.f)));
    }
    if (list.empty()) { body(cemetery ? "No hay bajas visibles." : "No hay capturas visibles."); ImGui::PopID(); return; }
    static const ImU32 tones[] = {IM_COL32(108, 241, 207, 255), IM_COL32(190, 160, 255, 255), IM_COL32(120, 190, 255, 255), IM_COL32(255, 200, 100, 255)};
    const float rh = px(88.f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    d->AddRectFilled(p, ImVec2(p.x + width, p.y + rh * static_cast<float>(list.size())), colors.surface, px(20));
    d->AddRect(p, ImVec2(p.x + width, p.y + rh * static_cast<float>(list.size())), colors.edge, px(20), px(1));
    for (std::size_t index = 0; index < list.size(); ++index) {
        const auto* item = list[index];
        ImGui::PushID(static_cast<int>(index));
        const ImVec2 r(p.x, p.y + rh * static_cast<float>(index));
        ImGui::SetCursorScreenPos(r);
        ImGui::Dummy(ImVec2(width, rh));
        if (index) d->AddLine(ImVec2(r.x + px(18), r.y), ImVec2(r.x + width - px(18), r.y), colors.edge);
        const ImU32 tone = tones[index % 4];
        d->AddRectFilled(ImVec2(r.x + px(18), r.y + px(22)), ImVec2(r.x + px(62), r.y + px(66)), colors.raised, px(12));
        ui::icon(d, "semilla", ImVec2(r.x + px(40), r.y + px(44)), px(24), tone);
        ImGui::PushFont(strong, 19.f);
        d->AddText(ImVec2(r.x + px(78), r.y + px(18)), colors.ink, item->species.c_str());
        ImGui::PopFont();
        ImGui::PushFont(regular, 15.f);
        std::string sub = item->origin;
        if (!item->date.empty()) sub += (sub.empty() ? "" : "  ·  ") + item->date;
        d->AddText(ImVec2(r.x + px(78), r.y + px(48)), colors.muted, sub.c_str());
        ImGui::PopFont();
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + rh * static_cast<float>(list.size())));
    ImGui::Dummy(ImVec2(width, px(8)));
    ImGui::PopID();
}
}  // namespace wl
