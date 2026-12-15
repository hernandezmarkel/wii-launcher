#pragma once
// Sincronización de partidas de Pokémon con la cuenta de Erronka Ports (docs/account-sync/POKEMON_NUBE.md).
//
// Un hilo propio vigila las partidas vinculadas de la cuenta abierta y sube una revisión nueva cuando cambia el
// guardado (al guardar en el juego, al cerrarlo, tras editar con PKHeX), al iniciar sesión y al recuperar la
// conexión. Antes de jugar comprueba si otro PC avanzó la partida. Nunca sobrescribe por fecha: si los dos lados
// cambiaron, la nube conserva ambas revisiones y el jugador elige con cuál sigue. Una restauración nunca toca una
// partida abierta y siempre deja la anterior entera en <edición>/.respaldos-nube.
#include "wl/account/service.h"
#include "wl/pokemon/cloud_bundle.h"
#include "wl/pokemon/model.h"
#include "wl/pokemon/rand/run_recipe.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace wl::pokemon::cloud {

enum class LinkState { Unlinked, OtherAccount, Checking, Synced, Pending, Conflict, RemoteNewer, Error };

struct SlotStatus {
    std::string slot_id, game_uuid, message, last_revision;
    LinkState state = LinkState::Unlinked;
    std::int64_t last_sync = 0;  // unix, 0 = nunca
};

struct CloudGame {
    std::string game_uuid, edition, name, updated_at, folder, local_slot;
    Mode mode = Mode::Normal;
};

struct LocalBackup {
    std::string edition, name;
    std::filesystem::path path;
};

enum class PlayGate { None, Checking, Ready, Conflict, Failed };

struct CloudView {
    bool configured = false, signed_in = false, online = true, busy = false, warning = false;
    std::string alias, message, activity;
    std::map<std::string, SlotStatus> slots;  // por id de partida local
    bool games_loaded = false;
    std::vector<CloudGame> games;
    std::string history_uuid;
    std::vector<account::RevisionSummary> history;
    std::vector<LocalBackup> backups;
    std::int64_t last_sync = 0;
    std::string gate_slot;
    PlayGate gate = PlayGate::None;
    std::string gate_message;
};

struct Environment {
    std::filesystem::path state_root;  // %APPDATA%\WiiLauncher\pokemon\saves
    // ROM local de la edición (si está instalada) y su identidad «IRES:06CE7DD3».
    std::function<std::optional<std::filesystem::path>(const std::string& edition)> rom;
    std::function<std::string(const std::string& edition)> rom_identity;
    // Parches G5RP locales que pueden servir de base a una receta (expansión, Boundless, copias).
    std::function<std::vector<std::filesystem::path>(const std::string& edition)> patches;
    // Descarga y rehace con la ROM local el paquete de expansión con esa huella (SHA-256 del .g5rp) si está
    // publicado. Devuelve la ruta del .g5rp verificado o vacío con el motivo en `message`.
    std::function<std::optional<std::filesystem::path>(const std::string& edition, const std::filesystem::path& rom,
                                                       const std::string& sha256, std::uint64_t size, std::string& message)>
        fetch_expansion;
};

class PokemonCloud {
public:
    PokemonCloud(account::AccountService& accounts, Environment env, std::function<void()> wake);
    ~PokemonCloud();
    CloudView view() const;

    // La interfaz informa de la lista de partidas y de cuál se está jugando.
    void set_slots(const std::vector<SaveSlot>& slots);
    void set_running(const std::string& slot_id, bool running);
    // El juego se cerró: subir lo guardado.
    void game_closed(const std::string& slot_id);

    void link(const std::string& slot_id);    // con confirmación previa en la interfaz
    void unlink(const std::string& slot_id);  // deja de sincronizar en este PC (la nube conserva todo)
    void sync_now(const std::string& slot_id = {});
    void refresh_games();
    void download(const std::string& game_uuid, const std::string& revision = {});
    void load_history(const std::string& game_uuid);
    void resolve_conflict(const std::string& slot_id, bool keep_local);
    void refresh_backups();

    // Antes de jugar: comprueba la nube (y baja la revisión nueva si este PC no tenía cambios).
    void prepare_play(const std::string& slot_id);
    void clear_gate();

    // Partidas recuperadas de la nube que la interfaz debe añadir a slots.json.
    std::vector<SaveSlot> take_new_slots();

private:
    struct Link {
        std::string folder_key, game_uuid, baseline_revision, baseline_sha;
        std::string recipe_patch_sha, recipe_sha;
        std::string conflict_head;
        std::int64_t last_sync = 0;
        std::string ficha_sent;  // última ficha enviada (para no repetir)
        int uploads = 0;
    };
    struct Watch {
        std::filesystem::file_time_type save, run;
        std::int64_t changed_at = 0;
        bool dirty = false;
    };

    void run();
    void post(std::function<void()> job);
    void tick();
    void on_session(const account::Session& session);
    bool load_links();
    bool save_links();
    std::filesystem::path links_file() const;
    std::optional<SaveSlot> slot(const std::string& slot_id) const;
    std::filesystem::path folder_of(const SaveSlot& slot) const;
    std::string key_of(const SaveSlot& slot) const;
    Link* link_for(const SaveSlot& slot);
    std::string owner_elsewhere(const std::string& key) const;
    bool running(const std::string& slot_id) const;
    bool edition_running(const std::string& edition) const;

    enum class Outcome { Ok, Unchanged, Deferred, Conflict, Failed };
    Outcome upload(const SaveSlot& slot, Link& link, std::string& message);
    bool snapshot(const SaveSlot& slot, Link& link, Ficha& ficha, std::string& bundle, std::string& message);
    bool ensure_recipe(const SaveSlot& slot, Link& link, const Files& files, std::string& message);
    bool rebuild_patch(const std::string& edition, const Ficha& ficha, const std::filesystem::path& existing,
                       std::string& patch, std::string& message);
    bool restore(const std::string& game_uuid, const std::string& revision, std::optional<SaveSlot> into,
                 std::string& message);
    void check_remote(const SaveSlot& slot, bool for_play);
    void put_ficha(Link& link, const Ficha& ficha);
    void status(const std::string& slot_id, LinkState state, std::string message = {});
    void feedback(std::string message, bool warning);
    bool online_session(account::Session& out);
    std::string device();

    account::AccountService& accounts_;
    const Environment env_;
    const std::function<void()> wake_;
    std::unique_ptr<upd::HttpClient> http_;
    account::CloudClient cloud_;

    mutable std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<std::function<void()>> jobs_;
    bool stop_ = false;
    CloudView view_;
    std::string view_user_;  // cuenta a la que corresponde view_
    std::vector<SaveSlot> slots_;
    std::set<std::string> running_;
    std::vector<SaveSlot> new_slots_;

    // Solo desde el hilo de la nube.
    std::string user_;
    std::map<std::string, Link> links_;  // por carpeta «edición/carpeta»
    std::map<std::string, Watch> watches_;
    std::map<std::string, std::pair<std::string, std::uint64_t>> base_cache_;  // ruta → (sha, tamaño+fecha)
    std::int64_t next_retry_ = 0;
    int backoff_ = 15;
    std::thread worker_;
};

std::int64_t unix_now();
bool prepare_cloud_recipe(const std::vector<rand::RecipeBase>& bases, const rand::Bytes& target,
                          rand::Bytes& recipe, rand::RecipeStats& stats, std::string& error);
// Parches G5RP de la caché del launcher que pueden servir de base a una receta: expansión activa, Boundless y
// copias de expansiones anteriores (<caché>/expansion*/<edición>/**.g5rp).
std::vector<std::filesystem::path> find_patch_bases(const std::filesystem::path& cache_root, const std::string& edition);
// «IRES:06CE7DD3» a partir de la cabecera de la ROM (código) y de su CRC32 (ya calculado por el instalador).
std::string rom_identity(const std::filesystem::path& rom, const std::string& crc32);

}  // namespace wl::pokemon::cloud
