#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon {

inline constexpr int schema_version = 1;
enum class Family { Sinnoh, Platino, Johto, Teselia, Teselia2 };
struct Edition {
    const char* id;
    const char* name;
    const char* region;
    Family family;
    int generation;
    bool pilot;
    std::uint32_t color;
};
extern const std::array<Edition, 9> editions;
const Edition* find_edition(std::string_view id);
bool compatible_editions(std::string_view left, std::string_view right);

struct Capabilities {
    bool inspect = false, install = false, update = false, cancel = false, play = false;
    bool settings = false, saves = false, cloud = false;
    bool random = false, expansion = false, dual = false, presence = false;
    bool expanded_items = false;
    int items_format = 0;  // versión de G5IT más alta que admite el runtime instalado (5: Gen5 107)
    int expansion_capacity = 0;
    bool direct_coliseum = false;
    int dynamic_encounters = 0;  // G5EN que admite el runtime (encuentros dinámicos)
    int wonder_trade = 0;        // 1: intercambios prodigiosos, 2: también desde las cajas del PC
    int b2ma = 0;                // G5BM que admite el runtime (animaciones de movimientos de Boundless)
    int rom_patch = 0;           // versión de G5RP que admite el runtime (3: rangos del ARM9, para las MT)

    bool supports_wonder_trade_pc_boxes() const { return wonder_trade >= 2; }
};
enum class PortState {
    Unavailable, MissingRom, Inspecting, Incompatible, NotInstalled, Installing,
    Cancelling, Error, Ready, UpdateAvailable, Updating, Running, Closing
};
enum class PortAction { Inspect, Install, Update, Play };
// Snapshot: estado inicial que el proveedor lee al arrancar (operación 0). Solo se aplica sin operación en curso.
enum class EventKind { Phase, Progress, Inspected, Ready, Started, Closing, Exited, Cancelled, Failed, Snapshot, PlayRejected };

struct RomIdentity {
    std::string edition, code, region, crc32;
    int revision = 0;
    enum class Support { Supported, Experimental, Unsupported } support = Support::Unsupported;
    std::string sha256 = {};  // calculado localmente por el proveedor real; nunca sale del equipo
};
enum class ScreenLayout { RuntimeDefault, Single, Stacked, Separate, SideBySide, LargePrimary };
struct DsSettings {
    ScreenLayout layout = ScreenLayout::RuntimeDefault;
    int resolution = 0;
    bool fullscreen = true, touch = true, continue_saved = false;
    std::array<std::string, 12> keyboard;
    std::array<std::string, 12> gamepad;
};
std::vector<std::string> validate(const DsSettings& settings);

struct ColiseumOptions {
    std::optional<std::string> host_address;  // solo el invitado escribe la IP
    int port = 47631;
    bool doubles = false;
};

struct PortRequest {
    std::string edition;
    std::uint64_t operation = 0;
    PortAction action = PortAction::Inspect;
    std::filesystem::path local_rom;
    std::string profile_id;
    std::optional<DsSettings> settings = {};  // solo en Play: ajustes efectivos de la edición
    bool requires_random = false;             // una Randomlocke nunca arranca sin su payload
    std::optional<ColiseumOptions> coliseum;
    std::filesystem::path compiler{};  // selección efectiva de GCC para instalar o actualizar
};
struct PortEvent {
    EventKind kind;
    std::string edition;
    std::uint64_t operation;
    std::string message = {};
    std::optional<float> progress = {};
    std::optional<RomIdentity> rom = {};
    std::optional<PortState> state = {};  // solo en Snapshot
};

class PortAdapter {
public:
    virtual ~PortAdapter() = default;
    virtual Capabilities capabilities(const Edition& edition) const = 0;
    virtual bool submit(const PortRequest& request) = 0;
    virtual bool cancel(std::string_view edition, std::uint64_t operation) = 0;
    virtual std::vector<PortEvent> drain() = 0;
    // Copia local de la ROM de una instalación lista (para el randomizador). Nunca sale del equipo.
    virtual std::optional<std::filesystem::path> rom_image(std::string_view) const { return std::nullopt; }
    // Parche de la expansión preparado para la edición (con <parche>.paletas al lado), si el runtime la admite.
    virtual std::optional<std::filesystem::path> expansion_patch(std::string_view) const { return std::nullopt; }
    virtual std::optional<std::filesystem::path> expansion_install_path(std::string_view) const { return std::nullopt; }
};

struct Installation {
    explicit Installation(const Edition& edition) : edition(edition.id) {}
    bool begin(PortAction action, std::uint64_t id);
    bool apply(const PortEvent& event);
    bool request_cancel();
    std::string edition;
    PortState state = PortState::Unavailable;
    std::uint64_t operation = 0;
    std::optional<RomIdentity> rom;
    std::optional<float> progress;
    std::string message;
private:
    PortAction action_ = PortAction::Inspect;
};

enum class Mode { Normal, Randomlocke, Dualocke };
enum class SlotState { Active, Inactive, Archived, Trash };
struct SaveSlot {
    std::string id, edition, name, rival_id;
    Mode mode = Mode::Normal;
    SlotState state = SlotState::Inactive;
    int icon = 0, color = 0, medals = 0, minutes = 0;
    std::vector<std::string> mod_refs;
    bool expansion = false, pinned = false;
    std::string config_json = {};
};
bool can_activate(const std::vector<SaveSlot>& slots, const SaveSlot& candidate);
SaveSlot inactive_copy(const SaveSlot& source, std::string new_id);
enum class SyncState { Unavailable, Local, Queued, Synced, Conflict, Error };
struct SaveRevision {
    std::string id, parent_id, date, runtime;
    int medals = 0, minutes = 0;
};
struct SaveConflict {
    std::string profile_id;
    SaveRevision local, cloud;
    bool both_backed_up = false, rival_approved = false;
};

// Pestañas del creador, en el orden de Universal Pokémon Randomizer ZX 4.6.1; «Own» reúne las opciones propias del
// launcher, que ZX no tiene.
enum class Category { Traits, Starters, Moves, Foes, Wild, Machines, Items, Misc, Own };
enum class Option {
    Legendary, Mythical, Ultra, BstMin, BstMax, BstMinExclusive, BstMaxExclusive,
    Wild, WildRestricted, Starter, StarterPower, StarterStage, TrainerDifficulty, TrainerSize,
    TrainerEvolution, TrainerBosses, Abilities, WonderGuard, Hidden, EvolveAbility,
    Moves, Power, Accuracy, Type, Stab, Offensive, TmCompatibility,
    Ground, Held, Shops, Gifts, Tms, LevelCap, Nuzlocke, Progressive, TrainerExtras, WildDynamic,
    // Paridad con ZX 4.6.1 (todas opcionales: a su valor inicial no se escriben).
    BaseStats, BaseStatsFollow, BaseStatsEvoRandom, ExpCurves, ExpCurve, Types, ForceDualTypes,
    BanTrapping, BanNegative, BanBad, EnsureTwoAbilities, CombineAbilities,
    Evolutions, EvoSimilar, EvoSameType, EvoMaxThree, EvoForceChange, EvoImpossible, EvoEasier, EvoNoTime,
    StarterCustom1, StarterCustom2, StarterCustom3,
    Statics, StaticLimitLegendaries, Static600, StaticLevels,
    Trades, TradeNicknames, TradeOts, TradeIvs, TradeItems,
    MovePower, MoveAccuracy, MovePp, MoveTypes, MoveCategory,
    GuaranteedMoves, ReorderDamaging, NoGameBreaking, GoodDamaging,
    TrainerSimilar, TrainerTypeWeight, TrainerNoLegendaries, TrainerNoEarlyWonderGuard, TrainerNames, TrainerClassNames,
    TrainerFullyEvolved, TrainerLevels, LeagueUnique, ExtrasBoss, ExtrasImportant, ExtrasRegular,
    ItemsBoss, ItemsImportant, ItemsRegular, ItemsConsumable, ItemsSensible, ItemsHighest, DoubleBattles, BetterMovesets,
    WildRestriction, WildTimeBased, WildNoLegendaries, WildCatchRate, WildItems, WildBanBadItems, WildShaking, WildLevels,
    TmMoves, TmFullHm, TmSanity, TmKeepField, TmGoodDamaging, TmNoGameBreaking, TmFollow,
    Tutors, TutorSanity, TutorKeepField, TutorGoodDamaging, TutorNoGameBreaking, TutorFollow, TutorCompatibility,
    GroundBanBad, ShopBanOp, ShopBanBad, ShopBanRegular, ShopBalancePrices, ShopEvolution, ShopXItems, Pickup, PickupBanBad,
    FastestText, BanLuckyEgg, NoFreeLuckyEgg, BanBigManiac, UpdateTypeChart, NationalDex,
    RunningShoes, ChallengeMode, NoLowHpMusic,
    // Dificultad por medallas (wl-rand-gen5-12): etapas salvajes por nivel y jefes con seis Pokémon, movimientos y objetos.
    BadgeScaling,
    // Intercambios prodigiosos: los personajes aceptan cualquier Pokémon y dan uno al azar (lo sortea el runtime).
    WonderTrades,
    WonderTradePcBoxes,
    Count
};
struct Field {
    Option option;
    Category category;
    const char* key;
    const char* name;
    const char* help;
    int minimum, maximum, initial;
    const char* choices;
};
extern const std::array<Field, static_cast<std::size_t>(Option::Count)> fields;
struct RandomConfig {
    RandomConfig();
    std::string edition = "pokemon-white-2";
    std::string seed;
    std::string preset = "classic";
    std::string algorithm, catalog, rom_revision;
    std::string items_sha256;
    bool expansion = false;
    std::uint16_t generations = 0x1f;
    std::array<int, static_cast<std::size_t>(Option::Count)> options{};
    std::vector<int> species_exclude, bst_exceptions, ability_exclude, move_exclude;
    int& operator[](Option option) { return options[static_cast<std::size_t>(option)]; }
    int operator[](Option option) const { return options[static_cast<std::size_t>(option)]; }
};
struct Species {
    int id, generation, bst;
    bool legendary, mythical, ultra;
    const char* name;
};
void apply_preset(RandomConfig& settings, std::string_view preset);
std::vector<std::string> validate(const RandomConfig& settings, const std::vector<Species>* catalog = nullptr);
std::string export_random(const RandomConfig& settings, bool include_seed);
bool import_random(std::string_view json, RandomConfig& settings, std::string& error);

enum class Invitation { Draft, Invited, Pending, Accepted, Rejected, Expired, Offline, Error };
enum class BattleFormat { Singles, Doubles };
enum class ResultKind { Official, Friendly };
enum class BattleStatus { Planned, Ready, Running, Reconnecting, Interrupted, Resolved };
enum class StageKind { Gym, Event, Voluntary };
struct CalendarEntry {
    std::string id, label;
    StageKind kind = StageKind::Gym;
    ResultKind scoring = ResultKind::Official;
    bool required = true;
};
struct BattleRules {
    BattleFormat format = BattleFormat::Singles;
    int team_size = 3;
    bool preview = true;
    std::vector<int> abilities, items, moves, species;
};
struct DualRules {
    int revision = 1;
    bool shared_seed = false, offline_play = true, rescue = false, substitute = false;
    std::vector<CalendarEntry> calendar;
    BattleRules battle;
};
struct ContentManifest {
    int protocol = schema_version;
    std::string edition, rules, content, runtime, algorithm, catalog, rom_revision, seed;
    std::vector<std::string> mod_refs;
};
struct DualSession {
    std::string id, player_id, rival_id;
    ContentManifest player, rival;
    DualRules rules;
    Invitation invitation = Invitation::Draft;
    int accepted_player = 0, accepted_rival = 0;
    std::optional<DualRules> pending_rules;
    bool pending_player = false, pending_rival = false;
};
struct DualProgress {
    std::optional<int> player_medals, rival_medals;
    bool online = false, stale = true, official_pending = false, rival_online = false;
};
enum class MedalGate { Allowed, Gap, OfficialPending, AwaitingSync };
MedalGate next_medal(const DualProgress& progress);
bool rules_accepted(const DualSession& session);
bool apply_proposal(DualSession& session, bool requires_regeneration);
std::vector<std::string> compare(const ContentManifest& left, const ContentManifest& right, bool shared_seed);
std::vector<std::string> validate(const BattleRules& rules, std::optional<int> team = {}, std::optional<int> rival = {});
struct BattleResult {
    std::string id, winner, date;
    ResultKind kind = ResultKind::Friendly;
    BattleStatus status = BattleStatus::Planned;
};
bool add_result(std::vector<BattleResult>& results, const BattleResult& result);

enum class Visibility : std::uint32_t {
    Identity = 1u << 0, Stats = 1u << 1, Build = 1u << 2, Genetics = 1u << 3,
    Origin = 1u << 4, Captures = 1u << 5, Losses = 1u << 6, Location = 1u << 7, Time = 1u << 8
};
using Permissions = std::uint32_t;
inline constexpr Permissions friends = static_cast<Permissions>(Visibility::Identity);
inline constexpr Permissions transparent = 0x1ff;
constexpr bool allowed(Permissions mask, Visibility field) {
    return (mask & static_cast<Permissions>(field)) != 0;
}
constexpr Permissions reciprocal(Permissions own, Permissions rival) { return own & rival & transparent; }
struct TeamMember {
    std::string species, nickname, types, ability, nature, held, origin;
    std::array<std::string, 4> moves{};
    int national = 0;  // número nacional (Gen V) para el icono; 0 = desconocido
    int level = 0, hp = 0, max_hp = 0, friendship = 0;
    std::array<int, 6> stats{}, iv{}, ev{};
};
struct Capture {
    std::string species, origin, date;
    bool fainted = false, pvp = false;
};
struct ProfileSnapshot {
    std::string alias, avatar, favorite, background, location, activity, updated_at;
    std::array<std::optional<TeamMember>, 6> team;
    std::vector<Capture> captures;
    std::vector<std::optional<std::string>> medal_dates;
    int official_wins = 0;
    std::optional<int> minutes;
    bool stale = true;
};
ProfileSnapshot rival_view(const ProfileSnapshot& snapshot, Permissions own, Permissions rival);
struct Presence { bool consent = false, share_location = false, share_activity = false; };
struct PresenceText { std::string location, activity; };
PresenceText presence_text(const Presence& policy, const ProfileSnapshot& snapshot);

}  // namespace wl::pokemon
