#include "pokemon_view.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <windows.h>

namespace wl {

namespace {
constexpr ImU32 color(unsigned rgb) { return IM_COL32(rgb >> 16, (rgb >> 8) & 255, rgb & 255, 255); }
ImVec4 tint(ImU32 value) { return ImGui::ColorConvertU32ToFloat4(value); }
constexpr const char* regional[] = {"Teselia", "Sinnoh", "Johto"};
}

PokemonUi::PokemonUi() : view_(std::make_unique<View>()) {}
PokemonUi::~PokemonUi() = default;
void PokemonUi::init(Prefs& prefs, SDL_Window* window, const char* preview) { view_->init(prefs, window, preview); }

void PokemonUi::open() {
    if (view_->first_entry) {
        view_->first_entry = false;
        view_->intro = ImGui::GetTime();
    }
    view_->focus_screen = true;
}
void PokemonUi::draw(ImFont* normal, ImFont* strong, float scale) {
    view_->regular = normal;
    view_->strong = strong;
    view_->scale = scale;
    view_->draw();
}
void PokemonUi::drop(const char* path) {
    if (path && view_->screen == View::Screen::Edition && view_->detail_tab == 0)
        view_->inspect({view_->edition_index, std::filesystem::u8path(path)});
}
bool PokemonUi::busy() const {
    return (view_->intro >= 0 && !view_->reduced && !view_->system_reduced && ImGui::GetTime() - view_->intro < 0.42) ||
        std::any_of(view_->installs.begin(), view_->installs.end(), [](const auto& install) { return install.operation != 0; });
}

PokemonUi::View::Style::Style(const Colors& c, bool compact, float scale) {
    const auto scaled = [scale](float v) { return v * scale; };
    for (const auto& [slot, value] : {
        std::pair{ImGuiCol_Text, c.ink}, {ImGuiCol_TextDisabled, c.muted},
        {ImGuiCol_ChildBg, c.surface}, {ImGuiCol_WindowBg, c.surface}, {ImGuiCol_PopupBg, c.raised},
        {ImGuiCol_Border, c.edge}, {ImGuiCol_Separator, c.edge}, {ImGuiCol_Button, c.surface},
        {ImGuiCol_ButtonHovered, c.raised}, {ImGuiCol_ButtonActive, c.selection},
        {ImGuiCol_Tab, c.surface}, {ImGuiCol_TabHovered, c.raised}, {ImGuiCol_TabSelected, c.selection},
        {ImGuiCol_Header, c.selection}, {ImGuiCol_HeaderHovered, c.raised}, {ImGuiCol_HeaderActive, c.selection},
        {ImGuiCol_FrameBg, c.raised}, {ImGuiCol_FrameBgHovered, c.selection}, {ImGuiCol_FrameBgActive, c.selection},
        {ImGuiCol_CheckMark, c.accent}, {ImGuiCol_NavCursor, c.accent}, {ImGuiCol_SliderGrab, c.accent},
        {ImGuiCol_PlotHistogram, c.accent}}) ImGui::PushStyleColor(slot, tint(value));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(scaled(18), scaled(16)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(scaled(10), scaled(compact ? 5 : 7)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaled(8), scaled(compact ? 5 : 8)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, scaled(12));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, scaled(6));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, scaled(1));
}

PokemonUi::View::Style::~Style() {
    ImGui::PopStyleVar(6);
    ImGui::PopStyleColor(23);
}
PokemonUi::View::Colors PokemonUi::View::palette() const {
    Colors c = light ? Colors{color(0xeaf0f5),color(0xfafcfe),color(0xe2ebf3),color(0xc5d3e0),
        color(0x152639),color(0x475e74),color(0x145e88),color(0xffffff),color(0xd0e5f4),color(0x9f2937)}
      : Colors{color(0x111a27),color(0x172333),color(0x223247),color(0x2d4058),
        color(0xf0f5fa),color(0xa7b9cc),color(0x99d7f4),color(0x112333),color(0x294560),color(0xffaaae)};
    if (region == 1) {
        c.accent = color(light ? 0x544387 : 0xc8b5ff);
        c.selection = color(light ? 0xe6dcf7 : 0x3e365c);
        c.sky = color(light ? 0xc9d5ee : 0x22294f);
        c.hills = color(light ? 0x9da9d7 : 0x414a77);
        c.trees = color(light ? 0x6480ad : 0x2b537d);
        c.water = color(light ? 0x7794c5 : 0x263e69);
        c.light = color(light ? 0xffecd2 : 0xddc3ff);
    } else if (region == 2) {
        c.accent = color(light ? 0x385d34 : 0xbfe2a5);
        c.selection = color(light ? 0xdeead8 : 0x324b3e);
        c.sky = color(light ? 0xe2dec0 : 0x233d3b);
        c.hills = color(light ? 0xb3c698 : 0x44654d);
        c.trees = color(light ? 0x629479 : 0x2c564b);
        c.water = color(light ? 0x89b7a4 : 0x1e4850);
        c.light = color(light ? 0xffe8a8 : 0xfbe3a3);
    } else {
        c.sky = color(light ? 0xd2e9f7 : 0x1b3154);
        c.hills = color(light ? 0x99c5e1 : 0x315a81);
        c.trees = color(light ? 0x6eaa9e : 0x296b6b);
        c.water = color(light ? 0x83b5c6 : 0x1c465e);
        c.light = color(light ? 0xffecb5 : 0xffda9b);
    }
    return c;
}

const pokemon::Edition& PokemonUi::View::game() const { return pokemon::editions[edition_index]; }
float PokemonUi::View::px(float logical) const { return logical * scale; }
void PokemonUi::View::heading(const char* title, float size) {
    ImGui::PushFont(strong, size);
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
}
void PokemonUi::View::body(const char* text, bool muted) {
    if (muted) ImGui::PushStyleColor(ImGuiCol_Text, colors.muted);
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    if (muted) ImGui::PopStyleColor();
}
void PokemonUi::View::caption(const char* text, ImU32 color_value) {
    ImGui::PushFont(strong, 12.f);
    ImGui::PushStyleColor(ImGuiCol_Text, color_value ? color_value : colors.muted);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    ImGui::PopFont();
}
void PokemonUi::View::section(const char* title, const char* description) {
    ImGui::Spacing();
    heading(title, 20.f);
    if (description) body(description);
}
bool PokemonUi::View::button(const char* label, bool primary, bool enabled, float width) {
    if (primary) {
        ImGui::PushStyleColor(ImGuiCol_Text, colors.accent_ink);
        ImGui::PushStyleColor(ImGuiCol_Button, colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, colors.accent);
    }
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::Button(label, ImVec2(width, 0));
    ImGui::EndDisabled();
    if (primary) ImGui::PopStyleColor(4);
    if (clicked) tick_sound();
    return clicked;
}
void PokemonUi::View::nav(const char* label, Screen target) {
    if (ImGui::CalcTextSize(label).x + px(20) < ImGui::GetContentRegionAvail().x || ImGui::GetCursorPosX() <= px(20)) {
        if (button(label, screen == target)) go(target);
    } else {
        ImGui::NewLine();
        if (button(label, screen == target)) go(target);
    }
}
void PokemonUi::View::go(Screen destination) {
    if (screen == destination) return;
    screen = destination;
    focus_screen = true;
    notice.clear();
}
void PokemonUi::View::status(const char* text, bool attention) { caption(text, attention ? colors.danger : colors.accent); }
void PokemonUi::View::card(const char* id, float height, const std::function<void()>& content, float width) {
    const ImGuiChildFlags flags = ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened |
        (height == 0 ? ImGuiChildFlags_AutoResizeY : 0);
    if (ImGui::BeginChild(id, ImVec2(width, height == 0 ? 0 : px(height)), flags)) content();
    ImGui::EndChild();
}
void PokemonUi::View::tick_sound() const {}

void PokemonUi::View::init(Prefs& p, SDL_Window* sdl_window, const char* stage) {
    prefs = &p;
    window = sdl_window;
    light = p.get("pokemon.light") == "1";
    reduced = p.get("pokemon.reduced") == "1";
    compact = p.get("pokemon.compact") == "1";
    const auto token = p.get("pokemon.region");
    region = token == "1" ? 1 : token == "2" ? 2 : 0;
    BOOL animated = TRUE;
    system_reduced = SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animated, 0) && !animated;
    for (std::size_t i = 0; i != favorites.size(); ++i)
        favorites[i] = p.get(std::string("pokemon.favorite.") + pokemon::editions[i].id) == "1";
    if (stage) preview = stage;
#ifdef WL_POKEMON_DEV
    if (!preview.empty()) mock = std::make_unique<pokemon::dev::Mock>();
    if (preview == "library") screen = Screen::Library;
    if (preview == "edition") screen = Screen::Edition;
    if (preview == "appearance") screen = Screen::Appearance;
#endif
    init_library();
}

void PokemonUi::View::draw() {
    tick_library();
    colors = palette();
    Style style(colors, compact, scale);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.bg);
    const bool visible = ImGui::BeginChild("##pokemon", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding,
        ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor();
    if (visible) {
        header();
        ImGui::PushID(static_cast<int>(screen));
        if (focus_screen) ImGui::SetNextWindowScroll(ImVec2(0, 0));
        if (ImGui::BeginChild("##pokemon-body", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground)) {
            if (focus_screen) {
                ImGui::SetKeyboardFocusHere();
                focus_screen = false;
            }
            switch (screen) {
                case Screen::Library: library(); break;
                case Screen::Edition: edition(); break;
                case Screen::Appearance: appearance(); break;
                case Screen::Saves: saves(); break;
                case Screen::NewGame: new_game(); break;
                case Screen::Random: random_page(); break;
                case Screen::Dual:
                    if (button("Volver a nueva partida")) go(Screen::NewGame);
                    heading("Configurar desafío");
                    body("Este asistente está pendiente de integración.");
                    break;
                default: home(); break;
            }
        }
        ImGui::EndChild();
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void PokemonUi::View::header() {
    caption("POKÉMON  /  NINTENDO DS", colors.accent);
#ifdef WL_POKEMON_DEV
    if (mock) {
        ImGui::SameLine();
        caption("·  DEMOSTRACIÓN LOCAL");
    }
#endif
    nav("Inicio", Screen::Home);
    ImGui::SameLine();
    nav("Biblioteca", Screen::Library);
    ImGui::SameLine();
    nav("Apariencia", Screen::Appearance);
    ImGui::SameLine();
    nav("Partidas", Screen::Saves);
    ImGui::Separator();
}
void PokemonUi::View::choose_edition(std::size_t index) {
    edition_index = index;
    detail_tab = 0;
    go(Screen::Edition);
}

void PokemonUi::View::pixel_scene(ImDrawList* draw, ImVec2 pos, ImVec2 size, bool small, int variant) {
    constexpr int columns = 40, rows = 17;
    const float cell = std::max(1.f, std::ceil(std::max(size.x / columns, size.y / rows)));
    const float left = std::floor(pos.x + size.x - columns * cell);
    const float top = std::floor(pos.y + size.y - rows * cell);
    const auto rect = [&](int x, int y, int w, int h, ImU32 fill) {
        draw->AddRectFilled(ImVec2(left + x * cell, top + y * cell), ImVec2(left + (x + w) * cell, top + (y + h) * cell), fill);
    };
    draw->PushClipRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), true);
    rect(0, 0, columns, rows, colors.sky);
    int sun_x = variant ? 22 : 27;
    for (int y = -4; y <= 4; ++y) {
        const int span = std::abs(y) == 4 ? 2 : std::abs(y) == 3 ? 3 : 4;
        rect(sun_x - span, 6 + y, 2 * span + 1, 1, colors.light);
    }
    for (int x = 0; x < columns; ++x) {
        const int ridge = 11 - std::max(0, 5 - std::abs(x - 10) / 2) - std::max(0, 4 - std::abs(x - 36) / 2);
        rect(x, ridge, 1, 13 - ridge, colors.hills);
    }
    rect(0, 12, columns, 5, colors.water);
    for (int y = 13; y < rows; ++y) {
        rect(sun_x - (y - 11) + y % 2, y, (y - 11) * 2, 1, y == 14 ? colors.hills : (colors.light & 0x00ffffffu) | 0x60000000u);
        rect(0, y, 18 - (y - 13) * 3, 1, colors.trees);
    }
    rect(9, 8, 3, 5, colors.raised);
    rect(9, 9, 3, 1, colors.light);
    rect(10, 7, 1, 1, colors.light);
    rect(8, 13, 5, 1, colors.raised);
    if (!small) {
        const float t = reduced || system_reduced || intro < 0 ? 1.f :
            std::clamp(static_cast<float>((ImGui::GetTime() - intro) / 0.38), 0.f, 1.f);
        const float eased = 1.f - std::pow(1.f - t, 3.f);
        for (int i = 0; i < 9; ++i) {
            const int x = 15 + (i * 13) % 24;
            const int y = 1 + (i * 5 + i / 2) % 7;
            rect(x, y + static_cast<int>(2.f * (1.f - eased)), 1, 1,
                (colors.light & 0x00ffffffu) | (static_cast<unsigned>(115.f * eased) << 24));
        }
    }
    draw->PopClipRect();
}

void PokemonUi::View::home() {
    const float width = ImGui::GetContentRegionAvail().x;
    card("##hero", compact ? 155.f : 185.f, [&] {
        const auto pos = ImGui::GetCursorScreenPos() - ImGui::GetStyle().WindowPadding;
        const auto size = ImGui::GetWindowSize();
        const float art_width = std::min(size.x * .44f, px(362.f));
        pixel_scene(ImGui::GetWindowDrawList(), ImVec2(pos.x + size.x - art_width, pos.y), ImVec2(art_width, size.y), false);
        ImGui::GetWindowDrawList()->AddRectFilledMultiColor(ImVec2(pos.x + size.x - art_width, pos.y),
            ImVec2(pos.x + size.x - art_width + px(36), pos.y + size.y), colors.surface,
            colors.surface & 0x00ffffffu, colors.surface & 0x00ffffffu, colors.surface);
        caption(regional[region], colors.accent);
        heading("Pokémon", 34);
        body("Tu biblioteca de aventuras de Nintendo DS.");
        ImGui::Spacing();
        if (button("Ver biblioteca", true)) go(Screen::Library);
    }, width);
    section("Tus partidas");
    continue_card();
    bool any = false;
    for (std::size_t i = 0; i < favorites.size(); ++i) {
        if (!favorites[i]) continue;
        any = true;
        ImGui::PushID(static_cast<int>(i));
        if (button(pokemon::editions[i].name)) choose_edition(i);
        ImGui::PopID();
    }
    if (!any) body("Aquí aparecerán las partidas que puedas continuar y las ediciones que fijes.");
    section("Ediciones piloto");
    tiles(0, 2, "Teselia · Segunda aventura");
}

void PokemonUi::View::tiles(std::size_t first, std::size_t count, const char* label) {
    caption(label);
    const float available = ImGui::GetContentRegionAvail().x;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float width = (available - gap * static_cast<float>(count - 1)) / static_cast<float>(count);
    for (std::size_t i = first; i < first + count; ++i) {
        if (i != first) ImGui::SameLine();
        const auto& edition = pokemon::editions[i];
        ImGui::PushID(edition.id);
        card("##edition-card", compact ? 76.f : 91.f, [&] {
            const ImVec2 start = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##abrir-edicion", false, ImGuiSelectableFlags_None, ImVec2(0, px(compact ? 44 : 54)))) {
                tick_sound();
                choose_edition(i);
            }
            const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
            auto* draw = ImGui::GetWindowDrawList();
            const float x = start.x + px(7), y = start.y + px(6);
            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + px(34), y + px(34)), colors.selection, px(6));
            const auto accent = color(edition.color);
            const float shift = hovered && !reduced && !system_reduced ? px(2) : 0.f;
            draw->AddRectFilled(ImVec2(x + px(10), y + px(10) - shift), ImVec2(x + px(24), y + px(24) - shift), accent);
            draw->AddRectFilled(ImVec2(x + px(14), y + px(6) - shift), ImVec2(x + px(20), y + px(28) - shift), accent);
            draw->AddRectFilled(ImVec2(x + px(17), y + px(12) - shift), ImVec2(x + px(23), y + px(17) - shift), colors.surface);
            ImGui::PushFont(strong, 17.f);
            draw->AddText(ImVec2(start.x + px(52), start.y + px(3)), colors.ink, edition.name);
            ImGui::PopFont();
            ImGui::PushFont(regular, 12.f);
            draw->AddText(ImVec2(start.x + px(52), start.y + px(25)), edition.pilot ? colors.accent : colors.muted,
                edition.pilot ? "Edición piloto" : "Próximamente");
            ImGui::PopFont();
        }, width);
        ImGui::PopID();
    }
}

void PokemonUi::View::library() {
    heading("Biblioteca");
    body("Nueve ediciones principales de Nintendo DS, agrupadas por aventura.");
    ImGui::Spacing();
    tiles(0, 2, "Teselia · Blanco 2 y Negro 2");
    tiles(2, 2, "Sinnoh · Diamante y Perla");
    tiles(4, 1, "Sinnoh · Platino");
    tiles(5, 2, "Johto · HeartGold y SoulSilver");
    tiles(7, 2, "Teselia · Negro y Blanco");
}

void PokemonUi::View::appearance() {
    heading("Apariencia");
    body("Elige una región y combínala con tema claro u oscuro.");
    card("##theme", 0, [&] {
        ImGui::SetNextItemWidth(std::min(px(220), ImGui::GetContentRegionAvail().x));
        if (ImGui::Combo("Región", &region, regional, IM_ARRAYSIZE(regional))) prefs->set("pokemon.region", std::to_string(region));
        if (ImGui::Checkbox("Tema claro", &light)) prefs->set("pokemon.light", light ? "1" : "0");
        if (ImGui::Checkbox("Movimiento reducido", &reduced)) prefs->set("pokemon.reduced", reduced ? "1" : "0");
        if (system_reduced) body("Windows tiene las animaciones desactivadas.");
        if (ImGui::Checkbox("Modo compacto", &compact)) prefs->set("pokemon.compact", compact ? "1" : "0");
    });
}
}  // namespace wl
