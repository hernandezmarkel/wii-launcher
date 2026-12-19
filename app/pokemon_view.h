#pragma once

#include "pokemon_ui.h"
#include "prefs.h"

#include "imgui.h"
#include "wl/pokemon/rand/expansion_package.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/slots.h"
#include "wl/pokemon/cloud_sync.h"

namespace wl::pokemon::savedit { struct SlotRef; }

#include <atomic>
#include <cfloat>
#include <functional>
#include <map>
#include <mutex>
#include <set>

#ifdef WL_POKEMON_DEV
#include "mock.h"
#endif

namespace wl {

// Estado compartido con el hilo que prepara los recursos de la expansión.
struct BoundlessJob {
    std::mutex mutex;
    std::optional<std::filesystem::path> picked;
    std::filesystem::path rom, patch;
    bool pending_pick = false, running = false, error = false, import_items = false, animations = true;
    std::string edition, message;
};

// Instalación del GCC portátil compartido (pokemon_toolchain.cpp).
struct ToolchainJob {
    std::mutex mutex;
    std::atomic<bool> cancel{false};
    bool running = false, error = false, done = false;
    int phase = 0;
    std::uint64_t progress = 0, total = 0;
    std::string message;
};

// Instalación automática de la expansión (pokemon_expansion.cpp).
struct ExpansionJob {
    std::mutex mutex;
    std::atomic<bool> cancel{false};
    bool checking = false, running = false, error = false, installed_present = false;
    std::string edition, checked_edition, message, status_text, index_error, installed_id;
    pokemon::rand::ExpansionState state = pokemon::rand::ExpansionState::NoPackage;
    std::optional<pokemon::rand::ExpansionPackage> offer;
    int phase = 0;
    std::uint64_t progress = 0, total = 0;
};

struct PokemonUi::View {
    enum class Screen { Home, Library, Edition, Appearance, Saves, NewGame, Random, Dual, Profile, Editor };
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
    int volume = 2;
    bool first_entry = true, focus_screen = true;
    double intro = -1.0, animate_until = 0.0;
    std::array<double, 9> tile_motion{};
    std::array<bool, 9> tile_focus{};
    std::string preview;
    std::string notice;
    struct FileSelection { std::size_t edition; std::filesystem::path path; bool compiler = false; };
    struct Picker {
        std::mutex mutex;
        std::optional<FileSelection> selection;
        bool pending = false, error = false;
    };
    std::shared_ptr<Picker> picker = std::make_shared<Picker>();
    // Preparación de las animaciones de Boundless (pokemon_boundless.cpp).
    std::shared_ptr<BoundlessJob> boundless = std::make_shared<BoundlessJob>();
    std::shared_ptr<ToolchainJob> toolchain = std::make_shared<ToolchainJob>();
    std::shared_ptr<ExpansionJob> expansion_job = std::make_shared<ExpansionJob>();
    std::set<std::string> expansion_checked_once;
    // Casilla «Instalar también la expansión» de Blanco 2 / Negro 2: se instala al terminar el port.
    std::array<bool, 9> expansion_after_install{};
    bool install_expansion_too = true;
    std::vector<pokemon::Installation> installs;
    std::array<std::filesystem::path, 9> rom_paths;
    std::uint64_t next_operation = 1;
    // Instalar o actualizar sin compilador: primero se instala el GCC automático y luego sigue la operación.
    std::optional<std::pair<std::size_t, pokemon::PortAction>> after_toolchain;
    double next_tick = 0, settle_until = 0;
    bool confirm_build = true, no_confirm = false;
    pokemon::DsSettings ds_global;
    std::array<std::optional<pokemon::DsSettings>, 9> ds_override;
    std::vector<pokemon::SaveSlot> slots;
    std::string slot_id;
    int save_filter = 0;
    bool active_save = false;
    std::array<char, 80> save_search{}, edition_search{};
    std::array<char, 80> new_name{};
    int new_color = 0, new_icon = 0;
    pokemon::Mode new_mode = pokemon::Mode::Normal;
    bool new_expansion = false;
    std::string last_slot;
    bool coliseum_guest = false, coliseum_doubles = false;
    int coliseum_port = 47631;
    std::array<char, 48> coliseum_address{};
    std::uint64_t next_slot = 1;
    pokemon::RandomConfig random;
    int cloud_section = 0;
    bool random_advanced = false, random_snapshot = false;
    pokemon::RandomConfig random_applied;
    void random_leave() { if (random_snapshot) { random = random_applied; random_snapshot = false; } }
    int random_category = 0, preset_slot = 0;
    std::array<char, 65> seed_buffer{};
    std::array<char, 100> random_search{};
    std::array<char, 65537> random_json{};
    std::array<char, 4096> zx_settings{};      // cadena de ajustes de ZX o ruta de un archivo .rnqs
    std::vector<std::string> zx_skipped;        // ajustes de ZX que no se pudieron importar
    std::vector<std::string> zx_lost;           // opciones propias que no caben en una exportación a ZX
    int list_id = 0;
    // Partidas reales y randomizador (proveedor Gen5). Los trabajos pesados corren en otro hilo.
    struct RandomJob {
        std::mutex m;
        std::atomic<bool> done{false};
        bool ok = false;
        std::string error, edition, rom_crc;
        pokemon::rand::Gen5Catalog catalog;
        pokemon::rand::Gen5Result result;
        pokemon::SaveSlot slot;
    };
    pokemon::SlotStore store;
    bool real_slots = false;
    std::shared_ptr<RandomJob> catalog_job, random_job;
    std::optional<pokemon::rand::Gen5Catalog> catalog;
    void persist_slots();
    void start_catalog();
    void start_random_slot();
    void tick_random();
    bool option_available(pokemon::Option option) const;
    bool value_available(pokemon::Option option, int value) const;
    const char* value_conflict(pokemon::Option option, int value) const;  // motivo si otra opción lo impide
    void sanitize_random();

    pokemon::DualSession dual;
    pokemon::DualProgress dual_progress;
    pokemon::DualRules proposal;
    struct SessionView {
        pokemon::DualSession session;
        pokemon::DualProgress progress;
        std::vector<pokemon::BattleResult> results;
        bool validated = false, archived = false;
    };
    std::map<std::string, SessionView> dual_slots;
    std::string current_dual_slot;
    pokemon::ProfileSnapshot own_profile, rival_profile;
    std::vector<pokemon::BattleResult> battles;
    pokemon::Permissions own_visibility = pokemon::friends, rival_visibility = pokemon::friends;
    pokemon::Presence presence;
    int dual_step = 0, dual_tab = 0, invitation_type = 0, friend_index = 0, profile_tab = 0, avatar_index = 0, background_index = 0;
    int calendar_kind = 0, pvp_fixture = 0;
    int own_member = 0, rival_member = 0;
    std::uint64_t next_calendar = 1;
    bool dual_manage = false, proposal_regenerates = false, manifest_checked = false;
    bool calendar_official = true, calendar_required = true, radar = false, dual_archived = false, stranger_code = false;
    std::array<char, 26> invitation_code{};
    std::array<char, 65> dual_seed{};
    std::array<char, 64> stage_name{};
    std::array<char, 72> favorite_species{};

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
    void boundless_card();
    void expansion_card();
    void refresh_expansion(bool install);
    void choose_expansion_source(bool items);
    void tick_boundless();
    // GCC automático: tarjeta con consentimiento, progreso y cancelación.
    void toolchain_card(bool busy);
    void start_toolchain();
    void ds_page();
    void saves();
    void saves_cloud();
    void coliseum_popup(const pokemon::SaveSlot& slot, std::size_t edition);
    void story_repair_card(const pokemon::SaveSlot& slot, const pokemon::Edition& edition);
    void open_random();
    void random_page();
    void random_advanced_page();
    void sync_species_rom();
    void pkhex_footer();
    void pkhex_nav_close();
    const char* random_category_label() const;
    void random_option(pokemon::Option option);
    const char* random_dependency(pokemon::Option option) const;
    void random_generations();
    void random_seed();
    void random_exchange();
    void open_zx_dialog(bool save);  // selector de archivos .rnqs para abrir o guardar
    void random_lists(const char* title, std::vector<int>& ids, bool species = false);
    void sync_seed();
    static std::string generate_seed();
    void open_dual();
    void begin_dual();
    void remember_dual();
    void load_dual(const pokemon::SaveSlot& slot);
    void init_dual();
    void dual_page();
    void dual_create();
    void dual_dashboard();
    void dual_rules(pokemon::DualRules& rules);
    void dual_progress_page();
    void dual_battle_page();
    void dual_manifest_page();
    void dual_agreement();
    void seed_dual_fixture();
    void init_profile();
    void profile_page();
    void profile_settings();
    void team_page(const pokemon::ProfileSnapshot& profile, bool rival, pokemon::Permissions view);
    void journal_page(const pokemon::ProfileSnapshot& profile, bool cemetery);
    void medals(const pokemon::ProfileSnapshot& profile);
    void stat_chart(const std::array<int, 6>& stats);
    bool mock_active() const;
    bool conflict_backup = false, cloud_offline = false, restore_requested = false, restore_approved = false;
    std::size_t backup_target = 0;
    struct Backup {
        pokemon::SaveRevision revision;
        std::string profile_id, profile_name;
        bool dual = false, manual = false;
    };
    std::vector<Backup> backups;
    std::string restore_version;
    void new_game();
    void show_stats();
    bool continue_card();
    void choose_install_file(bool compiler = false);
    void inspect(FileSelection selection);
    pokemon::Capabilities capabilities() const;
    pokemon::RandomConfig seed_config() const;
    pokemon::PortAdapter* adapter();
    // Nube de partidas (pokemon_cloud.cpp): cuenta de Erronka Ports, vínculos, sincronización y conflictos.
    struct CloudRoms {
        std::mutex mutex;
        std::map<std::string, std::pair<std::filesystem::path, std::string>> by_edition;  // ROM e identidad
    };
    account::AccountService* accounts = nullptr;
    std::unique_ptr<pokemon::cloud::PokemonCloud> cloud;
    std::optional<pokemon::cloud::CloudView> cloud_demo;
    std::string cloud_conflict_slot;
    std::shared_ptr<CloudRoms> cloud_roms = std::make_shared<CloudRoms>();
    std::filesystem::path cache_root;
    std::string cloud_slots_sig, pending_play, gate_failed, cloud_confirm, cloud_unlink, cloud_pick_uuid, cloud_pick_rev;
    std::map<std::string, std::string> playing;  // edición → partida abierta
    double cloud_next_roms = 0;
    void start_cloud();
    void cloud_tick();
    void cloud_refresh_roms();
    void cloud_exited(const std::string& edition);
    bool cloud_gates(const pokemon::SaveSlot& slot) const;
    void play_slot(const pokemon::SaveSlot& slot);
    void continue_button(const pokemon::SaveSlot& slot, std::size_t index);
    void continue_slot(const pokemon::SaveSlot& slot);
    bool badge_needed(const pokemon::SaveSlot& slot);
    void badge_apply(const pokemon::SaveSlot& slot, const pokemon::Edition& edition);
    void badge_prompt_popup(const pokemon::SaveSlot& slot, const pokemon::Edition& edition);
    void badge_card(pokemon::SaveSlot& slot, const pokemon::Edition& edition);
    void wonder_card(pokemon::SaveSlot& slot, const pokemon::Edition& edition);  // intercambios prodigiosos en una partida creada
    std::string badge_prompt;  // partida a la que se le preguntó por el parche de dificultad
    void saves_cloud_real();
    bool submit(pokemon::PortAction action, std::string_view profile_id = {}, bool requires_random = false,
                std::optional<pokemon::ColiseumOptions> coliseum = {});
    void toggle_favorite();
    bool create_slot(pokemon::Mode mode, const std::string& rival = {});
    static void file_picked(void* data, const char* const* files, int filter);
    void appearance();
    void choose_edition(std::size_t index);
    void tick_sound() const;
    bool action_row(const char* icon, const char* title, const char* action);
    void info_banner(const char* icon, const char* title, const char* text);
    bool toggle_row(const char* label, bool* value);
    void form_row_begin(const char* label, const char* hint = nullptr);
    void form_row_end();
    int step_footer(const char* back, const char* next, bool next_enabled = true);
    float form_row_y = 0.f, form_row_h = 0.f;
    int pkhex_nav_tab() const;
    void pkhex_nav_set(int tab);
    Colors palette() const;
    static bool matches(std::string_view text, std::string_view query);

    // Editor de partidas «PKHeX» (pokemon_pkhex.cpp): implementación propia en pokemon/savedit.
    struct Pkhex;
    std::shared_ptr<Pkhex> pkhex;
    Pkhex& pk();
    static void pkhex_build_options(Pkhex& k);
    static void pkhex_dialog_done(void* data, const char* const* files, int filter);
    void open_pkhex(const pokemon::SaveSlot& slot);
    void pkhex_load(const std::string& label, const std::string& edition, const std::filesystem::path& save,
                    const std::filesystem::path& random_dir, const std::string& slot);
    bool pkhex_game_running(std::string& detail);
    void pkhex_dialog(int purpose, bool save_dialog, const char* name, const char* pattern, const char* suggested);
    void pkhex_tick();
    void pkhex_select(pokemon::savedit::SlotRef ref);
    void pkhex_note(const std::string& text, bool error);
    void pkhex_open_tab(int tab);
    std::string pkhex_slot_label(pokemon::savedit::SlotRef ref) const;
    void pkhex_drag(pokemon::savedit::SlotRef ref, bool filled);
    void pkhex_slot_actions(pokemon::savedit::SlotRef ref);
    void pkhex_page();
    void pkhex_qa(const char* save, int tab);
    void pkhex_chooser();
    void pkhex_toolbar();
    void pkhex_party();
    void pkhex_boxes();
    void pkhex_editor();
    void pkhex_bag();
    void pkhex_trainer();
    void pkhex_dex();
    void pkhex_tools();
    void pkhex_backups();

    std::unique_ptr<pokemon::PortAdapter> port;  // proveedor real (Gen5 Recomp); nulo si no hay runtime
#ifdef WL_POKEMON_DEV
    std::unique_ptr<pokemon::dev::Mock> mock;
#endif
};

}  // namespace wl

// Fila de formulario del diseño: etiqueta a la izquierda y control a la derecha (dentro de métodos de View).
#define PK_ROW(fn, label, ...) ([&]() { form_row_begin(label); const bool r_ = ImGui::fn((std::string("##") + (label)).c_str(), __VA_ARGS__); form_row_end(); return r_; }())
#define PK_PICK(label, ...) ([&]() { const std::string l_ = (label); form_row_begin(l_.c_str()); const bool r_ = pick(("##" + l_).c_str(), __VA_ARGS__); form_row_end(); return r_; }())
