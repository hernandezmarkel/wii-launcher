#include "pokemon_view.h"
#include <SDL3/SDL.h>
#include <cstdlib>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <windows.h>
#include <mmsystem.h>

namespace wl {

namespace {
constexpr ImU32 color(unsigned rgb) { return IM_COL32(rgb >> 16, (rgb >> 8) & 255, rgb & 255, 255); }
ImVec4 tint(ImU32 value) { return ImGui::ColorConvertU32ToFloat4(value); }
constexpr const char* regional[] = {"Teselia", "Sinnoh", "Johto"};
constexpr int sample_count = 960;
constexpr int wave_header = 44;
using Chime = std::array<unsigned char, wave_header + sample_count * 2>;

Chime make_chime(int volume) {
    Chime bytes{};
    const auto text = [&](int offset, const char* name) { std::memcpy(bytes.data() + offset, name, 4); };
    const auto number = [&](int offset, unsigned value, int count) {
        for (int i = 0; i < count; ++i) bytes[offset + i] = (value >> (8 * i)) & 0xffu;
    };
    text(0, "RIFF");
    number(4, static_cast<unsigned>(bytes.size() - 8), 4);
    text(8, "WAVE");
    text(12, "fmt ");
    number(16, 16, 4);
    number(20, 1, 2);
    number(22, 1, 2);
    number(24, 16000, 4);
    number(28, 32000, 4);
    number(32, 2, 2);
    number(34, 16, 2);
    text(36, "data");
    number(40, sample_count * 2, 4);
    for (int i = 0; i < sample_count; ++i) {
        const float t = static_cast<float>(i) / 16000.f;
        const float envelope = std::min(1.f, t * 400.f) * std::pow(1.f - static_cast<float>(i) / sample_count, 2.f);
        const float tone = 0.64f * std::sin(6.2831853f * 735.f * t) + 0.26f * std::sin(6.2831853f * 1110.f * t);
        const auto sample = static_cast<std::int16_t>(tone * envelope * volume * 1150.f);
        number(wave_header + 2 * i, static_cast<std::uint16_t>(sample), 2);
    }
    return bytes;
}

std::string search_text(std::string_view text) {
    std::string normalized;
    normalized.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto ch = static_cast<unsigned char>(text[i]);
        if (ch == 0xc3 && i + 1 < text.size()) {
            const auto next = static_cast<unsigned char>(text[i+1]) | 0x20u;
            const char matched = next == 0xa1 ? 'a' : next == 0xa9 ? 'e' : next == 0xad ? 'i' :
                next == 0xb3 ? 'o' : (next == 0xba || next == 0xbc) ? 'u' : next == 0xb1 ? 'n' : 0;
            if (matched) {
                normalized += matched;
                ++i;
                continue;
            }
        }
        normalized += ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : text[i];
    }
    return normalized;
}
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
        ImGui::GetTime() < view_->settle_until ||
        (!view_->reduced && !view_->system_reduced && ImGui::GetTime() < view_->animate_until) ||
        std::any_of(view_->installs.begin(), view_->installs.end(), [](const auto& install) { return install.operation != 0; });
}

std::vector<PokemonUi::NavEntry> PokemonUi::nav_entries() const {
    using S = View::Screen;
    const auto& v = *view_;
    std::vector<NavEntry> out{
        {0, "Inicio", "jugar", v.screen == S::Home},
        {1, "Biblioteca", "ediciones", v.screen == S::Library},
        {2, "Partidas", "partidas", v.screen == S::Saves || v.screen == S::NewGame || v.screen == S::Random || v.screen == S::Dual},
        {3, "PKHeX", "editar", v.screen == S::Editor},
        {4, "Perfil", "perfil", v.screen == S::Profile},
        {5, "Apariencia", "apariencia", v.screen == S::Appearance}};
    if (v.screen == S::Edition && v.game().pilot) {
        out.push_back({10, "Instalación", "instalar", v.detail_tab == 0});
        out.push_back({11, "Pantallas y controles", "opciones", v.detail_tab == 1});
        out.push_back({12, "Estadísticas", "torre", v.detail_tab == 3});
        out.push_back({13, "Novedades", "bandera", v.detail_tab == 4});
    }
    return out;
}
void PokemonUi::nav_go(int id) {
    using S = View::Screen;
    auto& v = *view_;
    switch (id) {
        case 0: v.go(S::Home); break;
        case 1: v.go(S::Library); break;
        case 2: v.go(S::Saves); break;
        case 3: v.go(S::Editor); break;
        case 4: v.go(S::Profile); break;
        case 5: v.go(S::Appearance); break;
        case 10: case 11: case 12: case 13:
            v.detail_tab = id == 10 ? 0 : id == 11 ? 1 : id == 12 ? 3 : 4;
            v.notice.clear();
            break;
    }
}
std::string PokemonUi::title() const {
    using S = View::Screen;
    const auto& v = *view_;
    switch (v.screen) {
        case S::Library: return "Biblioteca";
        case S::Edition: return v.game().name;
        case S::Appearance: return "Apariencia";
        case S::Saves: return "Mis partidas";
        case S::NewGame: return "Nueva partida";
        case S::Random: return "Randomlocke";
        case S::Dual: return "Dualocke";
        case S::Profile: return "Perfil";
        case S::Editor: return "PKHeX";
        default: return "Pokémon";
    }
}
std::string PokemonUi::subtitle() const { return "Nintendo DS"; }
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
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(scaled(22), scaled(10)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(scaled(10), scaled(compact ? 5 : 7)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaled(8), scaled(compact ? 5 : 8)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, scaled(18));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, scaled(12));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, scaled(1));
}

PokemonUi::View::Style::~Style() {
    ImGui::PopStyleVar(6);
    ImGui::PopStyleColor(23);
}
PokemonUi::View::Colors PokemonUi::View::palette() const {
    Colors c = light ? Colors{color(0xeaf0f5),color(0xfafcfe),color(0xe2ebf3),color(0xc5d3e0),
        color(0x152639),color(0x475e74),color(0x145e88),color(0xffffff),color(0xd0e5f4),color(0x9f2937)}
      : Colors{color(0x0d1018),color(0x191f2d),color(0x222a3b),color(0x2a3345),
        color(0xf0f4fa),color(0x9aa6bb),color(0x6cf1cf),color(0x08110f),color(0x1b3336),color(0xffaaae)};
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
    // Las tarjetas de altura automática se miden en el fotograma que las abre.
    // El bucle en reposo debe dibujarlas otra vez con la altura calculada.
    settle_until = std::max(settle_until, ImGui::GetTime() + 0.10);
    notice.clear();
}
void PokemonUi::View::status(const char* text, bool attention) { caption(text, attention ? colors.danger : colors.accent); }
void PokemonUi::View::card(const char* id, float height, const std::function<void()>& content, float width) {
    const ImGuiChildFlags flags = ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened |
        (height == 0 ? ImGuiChildFlags_AutoResizeY : 0);
    if (ImGui::BeginChild(id, ImVec2(width, height == 0 ? 0 : px(height)), flags)) content();
    ImGui::EndChild();
}
void PokemonUi::View::tick_sound() const {
    if (!sounds) return;
    static const std::array<Chime, 4> levels{make_chime(1), make_chime(2), make_chime(3), make_chime(4)};
    PlaySoundA(reinterpret_cast<const char*>(levels[volume].data()), nullptr, SND_ASYNC | SND_MEMORY | SND_NODEFAULT);
}

bool PokemonUi::View::matches(std::string_view text, std::string_view query) {
    return search_text(text).find(search_text(query)) != std::string::npos;
}

void PokemonUi::View::init(Prefs& p, SDL_Window* sdl_window, const char* stage) {
    prefs = &p;
    window = sdl_window;
    light = p.get("pokemon.light") == "1";
    reduced = p.get("pokemon.reduced") == "1";
    compact = p.get("pokemon.compact") == "1";
    sounds = p.get("pokemon.sounds") == "1";
    const auto volume_text = p.get("pokemon.volume");
    if (volume_text.size() == 1 && volume_text[0] >= '0' && volume_text[0] <= '3') volume = volume_text[0] - '0';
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
    init_profile();
    init_dual();
    // QA de capturas del editor: WL_PKHEX_QA=<save.bin> abre ese guardado (solo lectura) y WL_PKHEX_TAB la pestaña.
    if (const char* qa = SDL_getenv("WL_PKHEX_QA")) {
        pkhex_qa(qa, SDL_getenv("WL_PKHEX_TAB") ? std::atoi(SDL_getenv("WL_PKHEX_TAB")) : 0);
    }
}

void PokemonUi::View::draw() {
    tick_library();
    colors = palette();
    Style style(colors, compact, scale);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.bg);
    const bool visible = ImGui::BeginChild("##pokemon", ImVec2(-px(14), 0), ImGuiChildFlags_AlwaysUseWindowPadding,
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
                case Screen::Dual: dual_page(); break;
                case Screen::Profile: profile_page(); break;
                case Screen::Editor: pkhex_page(); break;
                default: home(); break;
            }
        }
        ImGui::EndChild();
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void PokemonUi::View::header() {
#ifdef WL_POKEMON_DEV
    if (mock) caption("DEMOSTRACIÓN LOCAL");
#endif
    ImGui::Dummy(ImVec2(0, px(2)));
}void PokemonUi::View::choose_edition(std::size_t index) {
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
    bool any = continue_card();
    for (std::size_t i = 0; i < favorites.size(); ++i) {
        if (!favorites[i]) continue;
        any = true;
        ImGui::PushID(static_cast<int>(i));
        if (button(pokemon::editions[i].name)) choose_edition(i);
        ImGui::PopID();
    }
    for (const auto& slot : slots) {
        if (!slot.pinned || slot.state != pokemon::SlotState::Active || slot.id == last_slot) continue;
        ImGui::PushID(slot.id.c_str());
        if (button(slot.name.c_str())) {
            slot_id = slot.id;
            save_filter = 0;
            go(Screen::Saves);
        }
        ImGui::PopID();
        any = true;
    }
    if (!any) body("Aquí aparecerán las partidas que puedas continuar y las ediciones que fijes.");
    if (button("Abrir Dualocke")) {
        if (!game().pilot) edition_index = 0;
        open_dual();
    }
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
        card("##edition-card", compact ? 68.f : 76.f, [&] {
            const ImVec2 start = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##abrir-edicion", false, ImGuiSelectableFlags_None, ImVec2(0, px(compact ? 39 : 43)))) {
                tick_sound();
                choose_edition(i);
            }
            const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
            auto* draw = ImGui::GetWindowDrawList();
            const float x = start.x + px(7), y = start.y + px(6);
            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + px(34), y + px(34)), colors.selection, px(6));
            const auto accent = color(edition.color);
            float shift = 0.f;
            if (!reduced && !system_reduced) {
                const double now = ImGui::GetTime();
                if (tile_focus[i] != hovered) {
                    tile_focus[i] = hovered;
                    tile_motion[i] = now;
                    animate_until = now + 0.16;
                }
                if (tile_motion[i] > 0.0) {
                    const float t = std::clamp(static_cast<float>((now - tile_motion[i]) / 0.14), 0.f, 1.f);
                    const float ease = (1.f - t) * (1.f - t);
                    shift = std::round(px(3) * (hovered ? 1.f - ease : ease));
                }
            }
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
    ImGui::InputTextWithHint("##buscar-edicion", "Buscar edición o región", edition_search.data(), edition_search.size());
    ImGui::Spacing();
    bool any = false;
    const auto group = [&](std::size_t first, std::size_t count, const char* label) {
        const auto from = pokemon::editions.begin() + static_cast<std::ptrdiff_t>(first);
        const auto to = from + static_cast<std::ptrdiff_t>(count);
        if (std::any_of(from, to, [&](const auto& edition) {
            return matches(std::string(edition.name) + " " + edition.region, edition_search.data());
        })) {
            tiles(first, count, label);
            any = true;
        }
    };
    group(0, 2, "Teselia · Blanco 2 y Negro 2");
    group(2, 2, "Sinnoh · Diamante y Perla");
    group(4, 1, "Sinnoh · Platino");
    group(5, 2, "Johto · HeartGold y SoulSilver");
    group(7, 2, "Teselia · Negro y Blanco");
    if (!any) body("No hay ediciones que coincidan con la búsqueda.");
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
        if (ImGui::Checkbox("Sonidos de interfaz", &sounds)) prefs->set("pokemon.sounds", sounds ? "1" : "0");
        const char* levels[] = {"25 %", "50 %", "75 %", "100 %"};
        ImGui::BeginDisabled(!sounds);
        ImGui::SetNextItemWidth(px(112));
        if (ImGui::Combo("Volumen", &volume, levels, 4)) prefs->set("pokemon.volume", std::to_string(volume));
        ImGui::SameLine();
        button("Probar sonido");
        ImGui::EndDisabled();
    });
}
}  // namespace wl
