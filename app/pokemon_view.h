#pragma once

#include "pokemon_ui.h"
#include "prefs.h"

#include "imgui.h"

#include <cfloat>
#include <functional>

#ifdef WL_POKEMON_DEV
#include "mock.h"
#endif

namespace wl {

struct PokemonUi::View {
    enum class Screen { Home, Library, Edition, Appearance, Saves, NewGame, Random, Dual, Profile };
    struct Colors {
        ImU32 bg, surface, raised, edge, ink, muted, accent, accent_ink, selection, danger;
        ImU32 sky = 0, hills = 0, trees = 0, water = 0, light = 0;
    };
    struct Style {
        explicit Style(const Colors& colors, bool compact, float scale);
        ~Style();
    };

    Prefs* prefs = nullptr;
    SDL_Window* window = nullptr;
    ImFont* regular = nullptr;
    ImFont* strong = nullptr;
    float scale = 1.f;
    Colors colors{};
    Screen screen = Screen::Home;
    std::size_t edition_index = 0;
    std::array<bool, 9> favorites{};
    int region = 0, detail_tab = 0;
    bool light = false, reduced = false, system_reduced = false, compact = false, sounds = false;
    bool first_entry = true, focus_screen = true;
    double intro = -1.0;
    std::string preview;
    std::string notice;

    const pokemon::Edition& game() const;
    float px(float logical) const;
    void heading(const char* title, float size = 25.f);
    void body(const char* text, bool muted = true);
    void caption(const char* text, ImU32 color = 0);
    void section(const char* title, const char* description = nullptr);
    bool button(const char* label, bool primary = false, bool enabled = true, float width = 0);
    void nav(const char* label, Screen destination);
    void go(Screen destination);
    void status(const char* text, bool attention = false);
    void card(const char* id, float height, const std::function<void()>& content, float width = 0);
    void tiles(std::size_t first, std::size_t count, const char* label);
    void pixel_scene(ImDrawList* draw, ImVec2 pos, ImVec2 size, bool small, int variant = 0);
    void init(Prefs& preferences, SDL_Window* sdl_window, const char* stage);
    void draw();
    void header();
    void home();
    void library();
    void edition();
    void appearance();
    void choose_edition(std::size_t index);
    void tick_sound() const;
    Colors palette() const;

#ifdef WL_POKEMON_DEV
    std::unique_ptr<pokemon::dev::Mock> mock;
#endif
};

}  // namespace wl
