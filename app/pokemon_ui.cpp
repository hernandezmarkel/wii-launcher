#include "pokemon_view.h"
#include "ui_assets.h"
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
    std::vector<NavEntry> out;
    if (v.screen == S::Edition && v.game().pilot) {
        out = {{0, "Inicio", "jugar", false},
               {1, "Biblioteca", "ediciones", false},
               {10, "Instalación", "instalar", v.detail_tab == 0},
               {11, "Pantallas y controles", "opciones", v.detail_tab == 1},
               {2, "Partidas", "partidas", v.detail_tab == 2},
               {12, "Estadísticas", "torre", v.detail_tab == 3},
               {13, "Novedades", "bandera", v.detail_tab == 4},
               {5, "Apariencia", "apariencia", false}};
        return out;
    }
    if (v.screen == S::Profile) {
        static const char* labels[] = {"Equipo", "Capturas", "Cementerio", "Privacidad", "Tarjeta"};
        static const char* icons[] = {"grupo", "archivo", "semilla", "opciones", "perfil"};
        for (int i = 0; i < 5; ++i) out.push_back({40 + i, labels[i], icons[i], v.profile_tab == i});
        return out;
    }
    if (v.screen == S::Editor && v.pkhex_nav_tab() >= 0) {
        static const char* labels[] = {"Equipo", "Cajas del PC", "Editor Pokémon", "Objetos", "Entrenador", "Pokédex", "Herramientas", "Copias de seguridad"};
        static const char* icons[] = {"grupo", "paquete", "editar", "cartucho", "perfil", "archivo", "opciones", "nube"};
        for (int i = 0; i < 8; ++i) out.push_back({60 + i, labels[i], icons[i], v.pkhex_nav_tab() == i});
        out.push_back({68, "Cerrar partida", "cerrar", false});
        return out;
    }
    if (v.screen == S::Dual) {
        static const char* labels[] = {"Progreso", "Reglas", "Combates", "Compatibilidad", "Rival"};
        static const char* icons[] = {"torre", "opciones", "medalla", "hecho", "cuenta"};
        const bool dash = v.dual_step < 0 || v.dual_manage;
        out.push_back({50, "Crear o aceptar", "mas", !dash});
        for (int i = 0; i < 5; ++i) out.push_back({51 + i, labels[i], icons[i], dash && v.dual_tab == i});
        return out;
    }
    if (v.screen == S::Random && v.random_advanced) {
        static const char* labels[] = {"Rasgos y evolución", "Iniciales e intercambios", "Movimientos", "Entrenadores", "Pokémon salvajes",
                                       "MT, MO y tutores", "Objetos y tiendas", "Otros ajustes", "Reglas del reto"};
        static const char* icons[] = {"torre", "aleatorio", "jugar", "grupo", "semilla", "cartucho", "paquete", "opciones", "medalla"};
        for (int i = 0; i < 9; ++i) out.push_back({30 + i, labels[i], icons[i], v.random_category == i});
        return out;
    }    if (v.screen == S::Saves && v.save_filter == 4) {
        static const char* labels[] = {"Este PC", "En mi cuenta", "Copias de este PC"};
        static const char* icons[] = {"cartucho", "nube", "archivo"};
        for (int i = 0; i < 3; ++i) out.push_back({70 + i, labels[i], icons[i], v.cloud_section == i});
        return out;
    }
    if (v.screen == S::Saves || v.screen == S::NewGame) {
        out = {{20, "Activas", "jugar", v.save_filter == 0 && v.screen == S::Saves}, {21, "Inactivas", "duplicar", v.save_filter == 1},
               {22, "Archivadas", "archivo", v.save_filter == 2}, {23, "Papelera", "papelera", v.save_filter == 3},
               {24, "Copias y nube", "nube", v.save_filter == 4}, {0, "Inicio", "jugar", false}};
        return out;
    }
    out = {
        {0, "Inicio", "jugar", v.screen == S::Home},
        {1, "Biblioteca", "ediciones", v.screen == S::Library || v.screen == S::Edition},
        {2, "Partidas", "partidas", v.screen == S::Saves || v.screen == S::NewGame || v.screen == S::Random || v.screen == S::Dual},
        {3, "PKHeX", "editar", v.screen == S::Editor},
        {4, "Perfil", "perfil", v.screen == S::Profile},
        {5, "Apariencia", "apariencia", v.screen == S::Appearance}};
    return out;
}
void PokemonUi::nav_go(int id) {
    using S = View::Screen;
    auto& v = *view_;
    if (v.screen == S::Random && (id < 30 || id >= 40)) v.random_leave();
    switch (id) {
        case 0: v.go(S::Home); break;
        case 1: v.go(S::Library); break;
        case 2:
            if (v.screen == S::Edition) { v.detail_tab = 2; v.notice.clear(); }
            else v.go(S::Saves);
            break;
        case 3: v.go(S::Editor); break;
        case 4: v.go(S::Profile); break;
        case 5: v.go(S::Appearance); break;
        case 30: case 31: case 32: case 33: case 34: case 35: case 36: case 37: case 38:
            v.random_category = id - 30;
            v.random_search[0] = 0;
            break;
        case 99: v.random_advanced = false; break;
        case 68: v.pkhex_nav_close(); break;
        case 70: case 71: case 72: v.cloud_section = id - 70; break;
        case 60: case 61: case 62: case 63: case 64: case 65: case 66: case 67:
            v.pkhex_nav_set(id - 60);
            break;
        case 50: if (!v.dual_manage) v.dual_step = std::max(v.dual_step, 0); v.notice.clear(); break;
        case 51: case 52: case 53: case 54: case 55:
            if (!v.dual_manage) v.dual_step = -1;
            v.dual_tab = id - 51;
            v.notice.clear();
            break;
        case 40: case 41: case 42: case 43: case 44: v.profile_tab = id - 40; break;
        case 20: case 21: case 22: case 23: case 24:
            v.save_filter = id - 20;
            v.slot_id.clear();
            v.go(S::Saves);
            v.notice.clear();
            break;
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
        case S::NewGame: return "Nueva partida";
        case S::Saves: {
            const auto found = std::find_if(v.slots.begin(), v.slots.end(), [&](const auto& s) { return s.id == v.slot_id && static_cast<int>(s.state) == v.save_filter; });
            if (v.save_filter == 4) return std::string("Copias y nube");
            return found != v.slots.end() ? found->name : std::string("Mis partidas");
        }
        case S::Random: return v.random_advanced ? std::string(v.random_category_label()) : std::string("Randomlocke");
        case S::Dual: if (v.dual_step < 0 || v.dual_manage) { static const char* dt[] = {"Progreso y calendario", "Acuerdo de reglas", "Combates", "Compatibilidad", "Rival"}; return std::string(dt[std::clamp(v.dual_tab, 0, 4)]); } return v.dual_step >= 0 && !v.dual_manage ? std::string(v.dual_step == 0 ? "Elige un rival" : v.dual_step == 1 ? "Reglas del desafío" : "Revisa la propuesta") : std::string("Dualocke");
        case S::Profile: return std::string("Perfil de entrenador");
        case S::Editor: return "PKHeX";
        default: return "Pokémon";
    }
}
std::string PokemonUi::subtitle() const { return (view_->screen == View::Screen::Random && view_->random_advanced) ? view_->game().name + std::string("  ·  ") + "Randomlocke" : (view_->screen == View::Screen::Saves || view_->screen == View::Screen::NewGame) ? "Blanco 2 y Negro 2" : view_->screen == View::Screen::Dual ? "Aventura compartida" : "Nintendo DS"; }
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
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(scaled(12), scaled(compact ? 5 : 7)));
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
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(18), px(compact ? 8 : 12)));
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::Button(label, ImVec2(width, 0));
    ImGui::PopStyleVar();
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
#ifdef WL_POKEMON_DEV
    if (const char* q = std::getenv("WL_POKEMON_LIGHT")) light = q[0] == '1';
    if (const char* q = std::getenv("WL_POKEMON_REGION")) region = std::atoi(q) % 3;
#endif
    BOOL animated = TRUE;
    system_reduced = SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animated, 0) && !animated;
    for (std::size_t i = 0; i != favorites.size(); ++i)
        favorites[i] = p.get(std::string("pokemon.favorite.") + pokemon::editions[i].id) == "1";
    if (stage) preview = stage;
#ifdef WL_POKEMON_DEV
    if (!preview.empty()) mock = std::make_unique<pokemon::dev::Mock>();
    if (preview == "library") screen = Screen::Library;
    if (preview == "editor") screen = Screen::Editor;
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
#ifdef WL_POKEMON_DEV
        if (SDL_getenv("WL_POKEMON_SCROLL")) ImGui::SetNextWindowScroll(ImVec2(0, static_cast<float>(std::atof(SDL_getenv("WL_POKEMON_SCROLL")))));
        else
#endif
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

static const char* game_of(const std::string& id) {
    const auto* e = pokemon::find_edition(id);
    return e ? e->name : "";
}

void PokemonUi::View::home() {
    using namespace pokemon;
    auto* draw = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    const auto last = std::find_if(slots.begin(), slots.end(), [&](const SaveSlot& s) { return s.id == last_slot && s.state == SlotState::Active; });
    const bool has_last = last != slots.end();
    // Héroe: portada con degradado a la izquierda, etiqueta, título y acciones.
    const float hero_h = px(compact ? 230.f : 267.f);
    const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + width, a.y + hero_h);
    draw->AddRectFilled(a, b, IM_COL32(9, 19, 42, 255), px(22));
    ui::draw_cover(draw, ui::image("cover_pokemon"), a, b, px(22), 1.0f);
    draw->AddRect(a, b, IM_COL32(48, 60, 92, 255), px(22), px(1));
    ui::icon(draw, "bandera", ImVec2(a.x + px(46), a.y + px(36)), px(20), IM_COL32(108, 241, 207, 255));
    ImGui::PushFont(strong, 15.f);
    draw->AddText(ImVec2(a.x + px(66), a.y + px(27)), IM_COL32(108, 241, 207, 255), has_last ? "ÚLTIMA PARTIDA" : "NINTENDO DS");
    ImGui::PopFont();
    ImGui::PushFont(strong, 46.f);
    draw->AddText(ImVec2(a.x + px(32), a.y + px(54)), IM_COL32(240, 244, 250, 255), has_last ? last->name.c_str() : "Pokémon");
    ImGui::PopFont();
    ImGui::PushFont(regular, 19.f);
    const std::string sub = has_last ? std::string(game_of(last->edition)) + "  ·  " + (last->mode == Mode::Randomlocke ? "Randomlocke" : last->mode == Mode::Dualocke ? "Dualocke" : "Normal") +
                                           "  ·  " + std::to_string(last->medals) + " medallas"
                                     : std::string("Tu biblioteca de aventuras de Nintendo DS.");
    draw->AddText(ImVec2(a.x + px(32), a.y + px(116)), IM_COL32(230, 235, 245, 255), sub.c_str());
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(ImVec2(a.x + px(32), a.y + hero_h - px(78)));
    if (has_last) {
        if (button("Continuar", true, true, px(150))) {
            if (const auto* e = find_edition(last->edition)) {
                edition_index = static_cast<std::size_t>(e - editions.data());
                slot_id = last->id;
                save_filter = 0;
                go(Screen::Saves);
            }
        }
        ImGui::SameLine();
        if (button("Nueva partida", false, true, px(170))) {
            if (!game().pilot) edition_index = 0;
            go(Screen::NewGame);
        }
    } else if (button("Ver biblioteca", true, true, px(190))) {
        go(Screen::Library);
    }
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
    ImGui::Dummy(ImVec2(width, px(18)));

    // Partidas fijadas y ediciones favoritas (misma lógica de siempre).
    bool any_pinned = false;
    for (std::size_t i = 0; i < favorites.size(); ++i) {
        if (!favorites[i]) continue;
        if (!any_pinned) { heading("Tus partidas", 25.f); any_pinned = true; }
        ImGui::PushID(static_cast<int>(i));
        if (button(pokemon::editions[i].name)) choose_edition(i);
        ImGui::PopID();
        ImGui::SameLine();
    }
    for (const auto& slot : slots) {
        if (!slot.pinned || slot.state != SlotState::Active || slot.id == last_slot) continue;
        if (!any_pinned) { heading("Tus partidas", 25.f); any_pinned = true; }
        ImGui::PushID(slot.id.c_str());
        if (button(slot.name.c_str())) {
            slot_id = slot.id;
            save_filter = 0;
            go(Screen::Saves);
        }
        ImGui::PopID();
        ImGui::SameLine();
    }
    if (any_pinned) ImGui::NewLine();

    // Ediciones
    const ImVec2 hp = ImGui::GetCursorScreenPos();
    heading("Ediciones", 25.f);
    {
        ImGui::PushFont(strong, 17.f);
        const char* label = "Ver todas";
        const float tw = ImGui::CalcTextSize(label).x + px(30);
        ImGui::SetCursorScreenPos(ImVec2(hp.x + width - tw, hp.y + px(5)));
        ImGui::PushStyleColor(ImGuiCol_Text, colors.accent);
        ImGui::TextUnformatted(label);
        ImGui::PopStyleColor();
        ui::icon(draw, "ir", ImVec2(hp.x + width - px(10), hp.y + px(17)), px(20), colors.accent);
        ImGui::SetCursorScreenPos(ImVec2(hp.x + width - tw, hp.y));
        if (ImGui::InvisibleButton("##ver-todas", ImVec2(tw, px(34)))) go(Screen::Library);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(hp.x, hp.y + px(40)));
    }
    tiles(0, 2, nullptr);

    // Accesos
    ImGui::Dummy(ImVec2(0, px(14)));
    const ImVec2 lp = ImGui::GetCursorScreenPos();
    draw->AddLine(lp, ImVec2(lp.x + width, lp.y), colors.edge);
    struct Link { const char* label; const char* icon; };
    const Link links[] = {{"Mis partidas", "partidas"}, {"Perfil", "perfil"}, {"PKHeX", "editar"}, {"Dualocke", "grupo"}};
    const float lw = width / 4.f;
    for (int i = 0; i < 4; ++i) {
        const ImVec2 p(lp.x + lw * (float)i, lp.y + px(10));
        ImGui::SetCursorScreenPos(p);
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##link", ImVec2(lw, px(52)))) {
            tick_sound();
            if (i == 0) go(Screen::Saves);
            else if (i == 1) go(Screen::Profile);
            else if (i == 2) go(Screen::Editor);
            else {
                if (!game().pilot) edition_index = 0;
                open_dual();
            }
        }
        ImGui::PopID();
        const float cy = p.y + px(26);
        ui::icon(draw, links[i].icon, ImVec2(p.x + px(22), cy), px(24), i == 0 ? colors.accent : IM_COL32(120, 182, 255, 255));
        ImGui::PushFont(strong, 18.f);
        draw->AddText(ImVec2(p.x + px(44), cy - ImGui::GetFontSize() * 0.5f), ImGui::IsItemHovered() ? colors.accent : colors.ink, links[i].label);
        ImGui::PopFont();
        ui::icon(draw, "derecha", ImVec2(p.x + lw - px(26), cy), px(20), colors.muted);
        if (i) draw->AddLine(ImVec2(p.x, p.y + px(8)), ImVec2(p.x, p.y + px(44)), colors.edge);
    }
    ImGui::SetCursorScreenPos(ImVec2(lp.x, lp.y + px(70)));
    ImGui::Dummy(ImVec2(width, px(4)));
}

static const char* first_word(const char* region) { return region; }

void PokemonUi::View::tiles(std::size_t first, std::size_t count, const char* label) {
    // Cuadrícula del diseño: grandes (con estado) para las ediciones disponibles, pequeñas para las próximas.
    static const char* carts[] = {"cart_blanco_2", "cart_negro_2", "cart_diamante", "cart_perla", "cart_platino", "cart_oro", "cart_plata", "cart_negro", "cart_blanco"};
    const bool big = pokemon::editions[first].pilot;
    const std::size_t columns = big ? 2 : 3;
    if (label && *label) caption(label);
    const float available = ImGui::GetContentRegionAvail().x;
    const float gap = px(big ? 32.f : 14.f);
    const float width = (available - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    const float height = big ? 94.f : 68.f;
    for (std::size_t i = first; i < first + count; ++i) {
        const std::size_t k = i - first;
        if (k % columns) ImGui::SameLine(0, gap);
        const auto& edition = pokemon::editions[i];
        ImGui::PushID(edition.id);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        card("##edition-card", height, [&] {
            const ImVec2 origin = ImGui::GetWindowPos();
            ImGui::SetCursorScreenPos(origin);
            if (ImGui::InvisibleButton("##abrir-edicion", ImVec2(width, px(height)))) {
                tick_sound();
                choose_edition(i);
            }
            const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
            auto* draw = ImGui::GetWindowDrawList();
            if (hovered) draw->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + px(height)), IM_COL32(255, 255, 255, 8), px(18));
            const float cy = origin.y + px(height) * 0.5f;
            const float cart = px(big ? 74.f : 44.f);
            if (const ui::Image* img = ui::image(carts[i])) {
                const float h = cart, w = cart * ((float)img->w / (float)img->h);
                ui::draw(draw, img, ImVec2(origin.x + px(big ? 36.f : 28.f), cy - h * 0.5f), ImVec2(origin.x + px(big ? 36.f : 28.f) + w, cy + h * 0.5f));
            }
            const float tx = origin.x + px(big ? 114.f : 88.f);
            ImGui::PushFont(strong, big ? 24.f : 19.f);
            const float th = ImGui::GetFontSize();
            draw->AddText(ImVec2(tx, cy - th - px(2)), colors.ink, edition.name);
            ImGui::PopFont();
            const char* sub = edition.pilot ? "Listo para jugar" : first_word(edition.region);
            ImGui::PushFont(regular, big ? 18.f : 15.f);
            draw->AddText(ImVec2(tx, cy + px(3)), edition.pilot ? colors.accent : colors.muted, sub);
            ImGui::PopFont();
            ui::icon(draw, "derecha", ImVec2(origin.x + width - px(30), cy), px(22), colors.muted);
        }, width);
        ImGui::PopStyleVar();
        ImGui::PopID();
    }
}

void PokemonUi::View::library() {
    {
        const float x = ImGui::GetCursorScreenPos().x;
        const float w = ImGui::GetContentRegionAvail().x;
        ImGui::PushStyleColor(ImGuiCol_FrameBg, colors.surface);
        ImGui::PushStyleColor(ImGuiCol_Border, colors.edge);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(54), px(15)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(16));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
        ImGui::PushFont(regular, 18.f);
        ImGui::SetNextItemWidth(w);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::InputTextWithHint("##buscar-edicion", "Buscar edición o región", edition_search.data(), edition_search.size());
        const float h = ImGui::GetItemRectSize().y;
        ImGui::PopFont();
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
        ui::icon(ImGui::GetWindowDrawList(), "buscar", ImVec2(x + px(30), p.y + h * 0.5f), px(24), colors.muted);
    }
    ImGui::Dummy(ImVec2(0, px(10)));
    bool any = false;
    const auto matching = [&](std::size_t first, std::size_t count) {
        return std::any_of(pokemon::editions.begin() + static_cast<std::ptrdiff_t>(first), pokemon::editions.begin() + static_cast<std::ptrdiff_t>(first + count),
            [&](const auto& edition) { return matches(std::string(edition.name) + " " + edition.region, edition_search.data()); });
    };
    if (matching(0, 2)) {
        const ImVec2 hp = ImGui::GetCursorScreenPos();
        heading("Disponibles", 25.f);
        {
            ImGui::PushFont(strong, 18.f);
            const char* reg = regional[region];
            ImGui::GetWindowDrawList()->AddText(ImVec2(hp.x + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(reg).x, hp.y + px(6)), colors.accent, reg);
            ImGui::PopFont();
        }
        tiles(0, 2, nullptr);
        any = true;
    }
    if (matching(2, 7)) {
        ImGui::Dummy(ImVec2(0, px(14)));
        heading("Próximamente", 25.f);
        for (std::size_t first = 2; first < 9; first += 3) {
            const std::size_t count = std::min<std::size_t>(3, 9 - first);
            tiles(first, count, nullptr);
            any = true;
        }
    }
    if (!any) body("No hay ediciones que coincidan con la búsqueda.");
}

void PokemonUi::View::appearance() {
    heading("Apariencia");
    body("Elige una región y combínala con tema claro u oscuro.");
    card("##theme", 0, [&] {
        ImGui::SetNextItemWidth(std::min(px(220), ImGui::GetContentRegionAvail().x));
        if (PK_ROW(Combo, "Región", &region, regional, IM_ARRAYSIZE(regional))) prefs->set("pokemon.region", std::to_string(region));
        if (toggle_row("Tema claro", &light)) prefs->set("pokemon.light", light ? "1" : "0");
        if (toggle_row("Movimiento reducido", &reduced)) prefs->set("pokemon.reduced", reduced ? "1" : "0");
        if (system_reduced) body("Windows tiene las animaciones desactivadas.");
        if (toggle_row("Modo compacto", &compact)) prefs->set("pokemon.compact", compact ? "1" : "0");
        if (toggle_row("Sonidos de interfaz", &sounds)) prefs->set("pokemon.sounds", sounds ? "1" : "0");
        const char* levels[] = {"25 %", "50 %", "75 %", "100 %"};
        ImGui::BeginDisabled(!sounds);
        ImGui::SetNextItemWidth(px(112));
        if (PK_ROW(Combo, "Volumen", &volume, levels, 4)) prefs->set("pokemon.volume", std::to_string(volume));
        ImGui::SameLine();
        button("Probar sonido");
        ImGui::EndDisabled();
    });
}
}  // namespace wl
