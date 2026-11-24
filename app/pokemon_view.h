#pragma once

#include "pokemon_ui.h"
#include "prefs.h"

#include "imgui.h"

#include <cfloat>
#include <functional>
#include <mutex>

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
    struct FileSelection { std::size_t edition; std::filesystem::path path; };
    struct Picker {
        std::mutex mutex;
        std::optional<FileSelection> selection;
        bool pending = false, error = false;
    };
    std::shared_ptr<Picker> picker = std::make_shared<Picker>();
    std::vector<pokemon::Installation> installs;
    std::array<std::filesystem::path, 9> rom_paths;
    std::uint64_t next_operation = 1;
    double next_tick = 0;
    bool confirm_build = true, no_confirm = false;
    pokemon::DsSettings ds_global;
    std::array<std::optional<pokemon::DsSettings>, 9> ds_override;
    std::vector<pokemon::SaveSlot> slots;
    std::string slot_id;
    int save_filter = 0;
    bool active_save = false;
    std::array<char, 80> save_search{};
    std::array<char, 80> new_name{};
    int new_color = 0, new_icon = 0;
    pokemon::Mode new_mode = pokemon::Mode::Normal;
    bool new_expansion = false;
    std::string last_slot;
    std::uint64_t next_slot = 1;
    pokemon::RandomConfig random;
    bool random_advanced = false;
    int random_category = 0, preset_slot = 0;
    std::array<char, 65> seed_buffer{};
    std::array<char, 100> random_search{};
    std::array<char, 65537> random_json{};
    int list_id = 0;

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
    void init_library();
    void tick_library();
    void installation_page();
    void ds_page();
    void saves();
    void saves_cloud();
    void open_random();
    void random_page();
    void random_advanced_page();
    void random_seed();
    void random_exchange();
    void random_lists(const char* title, std::vector<int>& ids, bool species = false);
    void sync_seed();
    void open_dual();
    bool mock_active() const;
    bool conflict_backup = false;
    void new_game();
    void show_stats();
    void continue_card();
    void choose_rom();
    void inspect(FileSelection selection);
    pokemon::Capabilities capabilities() const;
    pokemon::PortAdapter* adapter();
    bool submit(pokemon::PortAction action);
    void toggle_favorite();
    bool create_slot(pokemon::Mode mode, const std::string& rival = {});
    static void file_picked(void* data, const char* const* files, int filter);
    void appearance();
    void choose_edition(std::size_t index);
    void tick_sound() const;
    Colors palette() const;

#ifdef WL_POKEMON_DEV
    std::unique_ptr<pokemon::dev::Mock> mock;
#endif
};

}  // namespace wl
