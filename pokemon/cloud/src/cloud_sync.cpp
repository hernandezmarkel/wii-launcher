// Sincronización de partidas de Pokémon (cloud_sync.h).
#include "wl/pokemon/cloud_sync.h"

#include "wl/account/location.h"
#include "wl/account/queue.h"
#include "wl/mods/json.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/run_recipe.h"
#include "wl/pokemon/slots.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <utility>

namespace wl::pokemon::cloud {
namespace fs = std::filesystem;
using mods::Json;
using account::SaveState;

namespace {

constexpr std::int64_t kStableSeconds = 8;      // el guardado no cambia en este tiempo: ya terminó de escribirse
constexpr std::uint64_t kMaxRecipeAdded = 8u * 1024 * 1024;  // más que esto serían datos de la expansión
constexpr int kKeepRevisions = 30;

bool read_text(const fs::path& path, std::string& out, std::size_t limit) {
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size > limit) return false;
    std::ifstream in(path, std::ios::binary);
    out.assign(static_cast<std::size_t>(size), '\0');
    return in && (size == 0 || in.read(out.data(), static_cast<std::streamsize>(size)));
}

bool write_atomic(const fs::path& path, const std::string& text) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    auto tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out.write(text.data(), static_cast<std::streamsize>(text.size())) || !out.flush()) return false;
    }
    fs::rename(tmp, path, ec);
    return !ec;
}

fs::file_time_type mtime(const fs::path& path) {
    std::error_code ec;
    const auto t = fs::last_write_time(path, ec);
    return ec ? fs::file_time_type{} : t;
}

}  // namespace

std::int64_t unix_now() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

PokemonCloud::PokemonCloud(account::AccountService& accounts, Environment env, std::function<void()> wake)
    : accounts_(accounts), env_(std::move(env)), wake_(std::move(wake)), http_(upd::make_winhttp_client()),
      cloud_(*http_, accounts.config()) {
    view_.configured = accounts.config().valid();
    recover_swaps(env_.state_root);
    if (view_.configured) worker_ = std::thread([this] { run(); });
}

PokemonCloud::~PokemonCloud() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
        jobs_.clear();
    }
    changed_.notify_all();
    if (worker_.joinable()) worker_.join();
}

CloudView PokemonCloud::view() const {
    const auto current = accounts_.session().user_id;
    std::lock_guard<std::mutex> lock(mutex_);
    if (current == view_user_) return view_;
    // La cuenta acaba de cambiar y el hilo aún no lo ha procesado: nada de la cuenta anterior se muestra.
    CloudView fresh;
    fresh.configured = view_.configured;
    fresh.busy = true;
    fresh.activity = current.empty() ? "" : "Cargando tus partidas…";
    return fresh;
}

void PokemonCloud::post(std::function<void()> job) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stop_ || !view_.configured) return;
        jobs_.push_back(std::move(job));
        view_.busy = true;
    }
    changed_.notify_all();
}

void PokemonCloud::set_slots(const std::vector<SaveSlot>& slots) {
    std::lock_guard<std::mutex> lock(mutex_);
    slots_ = slots;
}

void PokemonCloud::set_running(const std::string& slot_id, bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (on) running_.insert(slot_id);
    else running_.erase(slot_id);
}

void PokemonCloud::game_closed(const std::string& slot_id) {
    set_running(slot_id, false);
    sync_now(slot_id);
}

std::vector<SaveSlot> PokemonCloud::take_new_slots() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::exchange(new_slots_, {});
}

bool PokemonCloud::running(const std::string& slot_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return running_.count(slot_id) != 0;
}

bool PokemonCloud::edition_running(const std::string& edition) const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& id : running_)
        for (const auto& s : slots_)
            if (s.id == id && s.edition == edition) return true;
    return false;
}

std::optional<SaveSlot> PokemonCloud::slot(const std::string& slot_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& s : slots_)
        if (s.id == slot_id) return s;
    return std::nullopt;
}

fs::path PokemonCloud::folder_of(const SaveSlot& s) const { return env_.state_root / s.edition / slot_folder(s); }
std::string PokemonCloud::key_of(const SaveSlot& s) const { return s.edition + "/" + slot_folder(s); }

PokemonCloud::Link* PokemonCloud::link_for(const SaveSlot& s) {
    const auto it = links_.find(key_of(s));
    return it == links_.end() ? nullptr : &it->second;
}

void PokemonCloud::feedback(std::string message, bool warning) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.message = std::move(message);
        view_.warning = warning;
    }
    if (wake_) wake_();
}

void PokemonCloud::status(const std::string& slot_id, LinkState state, std::string message) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto& st = view_.slots[slot_id];
        st.slot_id = slot_id;
        st.state = state;
        st.message = std::move(message);
    }
    if (wake_) wake_();
}

bool PokemonCloud::online_session(account::Session& out) {
    out = accounts_.session();
    return account::valid_user_id(out.user_id) && out.user_id == user_ && !out.access_token.empty() &&
           out.expires_at > std::chrono::system_clock::now() + std::chrono::seconds(20);
}

std::string PokemonCloud::device() { return account::load_device_id(accounts_.data_root()); }

fs::path PokemonCloud::links_file() const {
    return accounts_.data_root() / "users" / user_ / "pokemon" / "vinculos.json";
}

bool PokemonCloud::load_links() {
    links_.clear();
    if (user_.empty()) return true;
    std::string text, error;
    if (!read_text(links_file(), text, 4 * 1024 * 1024)) return true;  // sin vínculos todavía
    Json j;
    if (!mods::parse_json(text, j, error) || j["schema"].num() != 1 || j["owner"].str() != user_ || !j["links"].is_array()) {
        feedback("La lista de partidas vinculadas de esta cuenta está dañada. No se sincroniza nada hasta revisarla.", true);
        return false;
    }
    for (const auto& e : j["links"].elements()) {
        Link l;
        l.folder_key = e["folder"].str();
        l.game_uuid = e["game"].str();
        l.baseline_revision = e["revision"].str();
        l.baseline_sha = e["sha256"].str();
        l.recipe_patch_sha = e["recipePatch"].str();
        l.recipe_sha = e["recipe"].str();
        l.conflict_head = e["conflict"].str();
        l.last_sync = e["lastSync"].num();
        l.ficha_sent = e["ficha"].str();
        l.uploads = static_cast<int>(e["uploads"].num());
        if (!account::valid_user_id(l.game_uuid) || l.folder_key.find('/') == std::string::npos) continue;
        links_[l.folder_key] = std::move(l);
    }
    return true;
}

bool PokemonCloud::save_links() {
    Json list = Json::array();
    for (const auto& [key, l] : links_) {
        Json e = Json::object();
        e.set("folder", key);
        e.set("game", l.game_uuid);
        e.set("revision", l.baseline_revision);
        e.set("sha256", l.baseline_sha);
        e.set("recipePatch", l.recipe_patch_sha);
        e.set("recipe", l.recipe_sha);
        e.set("conflict", l.conflict_head);
        e.set("lastSync", l.last_sync);
        e.set("ficha", l.ficha_sent);
        e.set("uploads", l.uploads);
        list.push(std::move(e));
    }
    Json j = Json::object();
    j.set("schema", 1);
    j.set("owner", user_);
    j.set("links", std::move(list));
    if (write_atomic(links_file(), j.pretty())) return true;
    feedback("No se pudo guardar la lista de partidas vinculadas.", true);
    return false;
}

std::string PokemonCloud::owner_elsewhere(const std::string& key) const {
    std::error_code ec;
    for (fs::directory_iterator it(accounts_.data_root() / "users", ec), end; !ec && it != end; it.increment(ec)) {
        const auto owner = it->path().filename().u8string();
        if (owner == user_) continue;
        std::string text, error;
        Json j;
        if (!read_text(it->path() / "pokemon" / "vinculos.json", text, 4 * 1024 * 1024) || !mods::parse_json(text, j, error)) continue;
        for (const auto& e : j["links"].elements())
            if (e["folder"].str() == key) return owner;
    }
    return {};
}

void PokemonCloud::run() {
    for (;;) {
        std::function<void()> job;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            changed_.wait_for(lock, std::chrono::seconds(4), [this] { return stop_ || !jobs_.empty(); });
            if (stop_) return;
            if (!jobs_.empty()) {
                job = std::move(jobs_.front());
                jobs_.pop_front();
            }
        }
        const auto session = accounts_.session();
        if (session.user_id != user_) on_session(session);
        if (job) job();
        else tick();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            view_.busy = !jobs_.empty();
            view_.activity.clear();
        }
        if (wake_) wake_();
    }
}

void PokemonCloud::on_session(const account::Session& session) {
    // Cambio de cuenta: nada de la cuenta anterior sigue activo en memoria.
    user_ = account::valid_user_id(session.user_id) ? session.user_id : std::string{};
    links_.clear();
    watches_.clear();
    next_retry_ = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_user_ = user_;
        view_.signed_in = !user_.empty();
        view_.slots.clear();
        view_.games.clear();
        view_.games_loaded = false;
        view_.history.clear();
        view_.history_uuid.clear();
        view_.gate = PlayGate::None;
        view_.message.clear();
        view_.last_sync = 0;
    }
    if (user_.empty()) return;
    if (!load_links()) return;
    // Al iniciar sesión: subir lo pendiente y mirar si otro PC avanzó alguna partida.
    std::vector<SaveSlot> all;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        all = slots_;
    }
    for (const auto& s : all)
        if (link_for(s)) check_remote(s, false);
    refresh_games();
}

void PokemonCloud::tick() {
    if (user_.empty()) return;
    std::vector<SaveSlot> all;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        all = slots_;
        view_.alias = accounts_.view().alias;
    }
    const auto now = unix_now();
    account::Session session;
    const bool online = online_session(session);
    bool retry = next_retry_ && now >= next_retry_;
    std::int64_t newest = 0;
    for (const auto& s : all) {
        auto* l = link_for(s);
        if (!l) {
            const auto other = owner_elsewhere(key_of(s));
            std::lock_guard<std::mutex> lock(mutex_);
            auto& st = view_.slots[s.id];
            st.slot_id = s.id;
            st.state = other.empty() ? LinkState::Unlinked : LinkState::OtherAccount;
            if (!other.empty()) st.message = "Vinculada a otra cuenta en este PC: no se sincroniza con la tuya.";
            continue;
        }
        newest = std::max(newest, l->last_sync);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto& st = view_.slots[s.id];
            st.slot_id = s.id;
            st.game_uuid = l->game_uuid;
            st.last_sync = l->last_sync;
            st.last_revision = l->baseline_revision;
            if (st.state == LinkState::Unlinked || st.state == LinkState::OtherAccount)
                st.state = l->conflict_head.empty() ? LinkState::Synced : LinkState::Conflict;
        }
        const auto folder = folder_of(s);
        auto& w = watches_[l->folder_key];
        const auto save = mtime(folder / "save.bin"), run = mtime(folder / "random" / "run.json");
        if (save != w.save || run != w.run) {
            if (w.save != fs::file_time_type{} || w.run != fs::file_time_type{}) {
                w.dirty = true;
                w.changed_at = now;
            }
            w.save = save;
            w.run = run;
        }
        std::error_code ec;
        const bool writing = fs::exists(folder / "save.bin.tmp", ec);
        if ((w.dirty && now - w.changed_at >= kStableSeconds && !writing) || (retry && online)) {
            std::string message;
            const auto outcome = upload(s, *l, message);
            if (outcome != Outcome::Failed) w.dirty = false;
        }
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.last_sync = newest;
        view_.online = online || !next_retry_;
    }
    if (retry) {
        if (online) {
            next_retry_ = 0;
            backoff_ = 15;
        } else {
            next_retry_ = now + backoff_;
            backoff_ = std::min(backoff_ * 2, 300);
        }
    }
}

void PokemonCloud::sync_now(const std::string& slot_id) {
    post([this, slot_id] {
        if (user_.empty()) return feedback("Inicia sesión para sincronizar.", true);
        std::vector<SaveSlot> all;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            all = slots_;
        }
        int done = 0;
        for (const auto& s : all) {
            if ((!slot_id.empty() && s.id != slot_id) || !link_for(s)) continue;
            check_remote(s, false);
            ++done;
        }
        if (slot_id.empty()) feedback(done ? "Sincronización terminada." : "No hay partidas vinculadas a tu cuenta en este PC.", !done);
    });
}

bool prepare_cloud_recipe(const std::vector<rand::RecipeBase>& bases, const rand::Bytes& target,
                          rand::Bytes& recipe, rand::RecipeStats& stats, std::string& message) {
    constexpr std::size_t kMaxPatchesPerRecipe = 7;  // G5RR v1 admite ocho bases, incluida la ROM.
    const auto patches = bases.empty() ? bases.end() : bases.begin() + 1;
    auto next = patches;
    do {
        const auto end = next + std::min<std::size_t>(bases.end() - next, kMaxPatchesPerRecipe);
        std::vector<rand::RecipeBase> batch(bases.begin(), patches);
        batch.insert(batch.end(), next, end);
        if (!rand::encode_run_recipe(batch, target, recipe, stats, message)) return false;
        if (stats.added <= kMaxRecipeAdded) return true;
        next = end;
    } while (next != bases.end());

    message = "La Randomlocke usa una expansión que no está instalada en este PC (o es otra versión): sin ella la copia "
              "llevaría datos de terceros. Instala la misma expansión con la que se creó y vuelve a sincronizar.";
    return false;
}

bool PokemonCloud::ensure_recipe(const SaveSlot& s, Link& link, const Files& files, std::string& message) {
    Ficha probe;
    if (!read_run_identity(files, probe)) return true;  // sin parche: partida normal
    if (link.recipe_patch_sha == probe.patch_sha256 && !link.recipe_sha.empty()) return true;
    const auto patch_file = folder_of(s) / "random" / "run.g5rp";
    rand::Bytes target;
    {
        std::ifstream in(patch_file, std::ios::binary);
        target.assign(std::istreambuf_iterator<char>(in), {});
    }
    if (target.empty() || rand::sha256_hex(target.data(), target.size()) != probe.patch_sha256) {
        message = "El parche de la Randomlocke no coincide con su huella (¿una actualización a medias?). Ábrela una vez y se reintentará.";
        return false;
    }
    std::vector<rand::RecipeBase> bases;
    const auto rom = env_.rom ? env_.rom(s.edition) : std::nullopt;
    if (!rom) {
        message = "Instala la edición en este PC para preparar la copia de la Randomlocke.";
        return false;
    }
    std::vector<std::pair<fs::path, rand::RecipeBaseKind>> files_wanted{{*rom, rand::RecipeBaseKind::Rom}};
    if (env_.patches)
        for (const auto& p : env_.patches(s.edition)) files_wanted.push_back({p, rand::RecipeBaseKind::Patch});
    for (const auto& [path, kind] : files_wanted) {
        rand::RecipeBase base;
        std::string error;
        std::error_code ec;
        const auto stamp = fs::file_size(path, ec) ^ static_cast<std::uint64_t>(mtime(path).time_since_epoch().count());
        const auto cached = base_cache_.find(path.u8string());
        if (cached != base_cache_.end() && cached->second.second == stamp) {
            base = {path, kind, cached->second.first, fs::file_size(path, ec)};
        } else {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                view_.activity = "Comprobando la ROM y la expansión…";
            }
            if (wake_) wake_();
            if (!rand::describe_recipe_base(path, kind, base, error)) continue;
            base_cache_[path.u8string()] = {base.sha256, stamp};
        }
        bases.push_back(std::move(base));
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.activity = "Preparando la receta de la Randomlocke…";
    }
    if (wake_) wake_();
    rand::Bytes recipe;
    rand::RecipeStats stats;
    if (!prepare_cloud_recipe(bases, target, recipe, stats, message)) return false;
    account::Session session;
    if (!online_session(session)) {
        message = "Sin conexión: la copia se subirá al recuperarla.";
        return false;
    }
    const std::string bytes(recipe.begin(), recipe.end());
    const auto sha = sha256(bytes);
    const auto state = cloud_.upload_blob(session, sha, bytes);
    if (state != SaveState::Ok) {
        message = state == SaveState::Offline ? "Sin conexión: la copia se subirá al recuperarla." : "La nube rechazó la receta de la partida.";
        return false;
    }
    link.recipe_patch_sha = probe.patch_sha256;
    link.recipe_sha = sha;
    save_links();
    return true;
}

bool PokemonCloud::snapshot(const SaveSlot& s, Link& link, Ficha& ficha, std::string& bundle, std::string& message) {
    Files files;
    if (!collect_partida(folder_of(s), files, message)) return false;
    ficha = {};
    ficha.game_uuid = link.game_uuid;
    ficha.edition = s.edition;
    ficha.name = s.name;
    ficha.mode = s.mode;
    ficha.icon = s.icon;
    ficha.color = s.color;
    ficha.expansion = s.expansion;
    ficha.config_json = s.config_json;
    ficha.folder = slot_folder(s);
    if (read_run_identity(files, ficha)) {
        if (!ensure_recipe(s, link, files, message)) return false;
        ficha.recipe_sha256 = link.recipe_sha;
    } else {
        const auto identity = env_.rom_identity ? env_.rom_identity(s.edition) : std::string{};
        if (identity.size() != 13 || identity[4] != ':') {
            message = "Instala la edición en este PC para sincronizar esta partida.";
            return false;
        }
        ficha.rom_code = identity.substr(0, 4);
        ficha.rom_crc32 = identity.substr(5);
    }
    files[kFichaName] = ficha.dump();
    return pack_partida(files, bundle, message);
}

PokemonCloud::Outcome PokemonCloud::upload(const SaveSlot& s, Link& link, std::string& message) {
    Ficha ficha;
    std::string bundle;
    status(s.id, LinkState::Checking);
    if (!snapshot(s, link, ficha, bundle, message)) {
        const bool offline = message.rfind("Sin conexión", 0) == 0;
        status(s.id, offline ? LinkState::Pending : LinkState::Error, message);
        if (offline && !next_retry_) next_retry_ = unix_now() + backoff_;
        return offline ? Outcome::Deferred : Outcome::Failed;
    }
    const auto sha = sha256(bundle);
    account::SaveQueue queue(accounts_.data_root() / "queue" / "pokemon" / link.game_uuid, user_);
    std::string error;
    if (sha != link.baseline_sha) {
        const account::SaveRevision rev{account::new_id(), link.baseline_revision, device(), "pokemon", link.game_uuid,
                                        ficha.compatibility(), sha, bundle.size(), ficha.recipe_sha256};
        if (!queue.enqueue(rev, {bundle, sha}, error)) {
            status(s.id, LinkState::Error, error);
            return Outcome::Failed;
        }
    } else if (!queue.has_pending()) {
        status(s.id, link.conflict_head.empty() ? LinkState::Synced : LinkState::Conflict, link.conflict_head.empty() ? "" :
               "Hay dos avances distintos de esta partida. Elige con cuál seguir.");
        put_ficha(link, ficha);
        return Outcome::Unchanged;
    }
    account::Session session;
    if (!online_session(session)) {
        status(s.id, LinkState::Pending, "Copia guardada en este PC. Se subirá al recuperar la conexión.");
        if (!next_retry_) next_retry_ = unix_now() + backoff_;
        return Outcome::Deferred;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.activity = "Subiendo «" + s.name + "»…";
    }
    if (wake_) wake_();
    for (int round = 0; round < 4; ++round) {
        const auto result = queue.process_next(cloud_, session, unix_now(), error);
        switch (result.state) {
        case account::QueueState::Uploaded: {
            const auto head = cloud_.head(session, {{}, "pokemon", link.game_uuid, ficha.compatibility()});
            if (head.state != SaveState::Ok) {
                status(s.id, LinkState::Pending, "Subida hecha; falta la confirmación del servidor. Se reintentará.");
                if (!next_retry_) next_retry_ = unix_now() + backoff_;
                return Outcome::Deferred;
            }
            queue.acknowledge(result.revision_id, error);
            if (head.revision_id != result.revision_id) {
                link.conflict_head = head.revision_id;
                save_links();
                status(s.id, LinkState::Conflict, "Otro PC subió un avance distinto. Las dos versiones están en la nube: elige con cuál seguir.");
                return Outcome::Conflict;
            }
            link.baseline_revision = result.revision_id;
            link.baseline_sha = result.sha256;
            link.conflict_head.clear();
            link.last_sync = unix_now();
            ++link.uploads;
            save_links();
            if (link.uploads % 10 == 0) cloud_.prune(session, {{}, "pokemon", link.game_uuid, ficha.compatibility()}, kKeepRevisions);
            continue;  // puede quedar otra en la cola
        }
        case account::QueueState::Empty:
            put_ficha(link, ficha);
            {
                std::lock_guard<std::mutex> lock(mutex_);
                auto& st = view_.slots[s.id];
                st.last_sync = link.last_sync;
                st.last_revision = link.baseline_revision;
                st.game_uuid = link.game_uuid;
            }
            status(s.id, LinkState::Synced, "Sincronizada.");
            return Outcome::Ok;
        case account::QueueState::Conflict: {
            const auto head = cloud_.head(session, {{}, "pokemon", link.game_uuid, ficha.compatibility()});
            if (head.state == SaveState::Ok) link.conflict_head = head.revision_id;
            save_links();
            status(s.id, LinkState::Conflict, "Otro PC subió un avance distinto. Las dos versiones están en la nube: elige con cuál seguir.");
            return Outcome::Conflict;
        }
        case account::QueueState::Deferred:
            status(s.id, LinkState::Pending, "Copia guardada en este PC. Se subirá al recuperar la conexión.");
            if (!next_retry_) next_retry_ = unix_now() + backoff_;
            return Outcome::Deferred;
        case account::QueueState::Rejected:
            status(s.id, LinkState::Error, error.empty() ? "La nube rechazó la copia. Tu partida local sigue intacta." : error);
            return Outcome::Failed;
        }
    }
    return Outcome::Ok;
}

void PokemonCloud::put_ficha(Link& link, const Ficha& ficha) {
    Json m = Json::object();
    m.set("name", ficha.name);
    m.set("mode", static_cast<int>(ficha.mode));
    m.set("icon", ficha.icon);
    m.set("color", ficha.color);
    m.set("expansion", ficha.expansion);
    m.set("folder", ficha.folder);
    m.set("romCode", ficha.rom_code);
    m.set("revision", link.baseline_revision);
    const auto text = m.dump();
    if (text == link.ficha_sent) return;
    account::Session session;
    if (!online_session(session)) return;
    if (cloud_.put_pokemon_game(session, {link.game_uuid, ficha.edition, text}) == SaveState::Ok) {
        link.ficha_sent = text;
        save_links();
    }
}

void PokemonCloud::check_remote(const SaveSlot& s, bool for_play) {
    auto* l = link_for(s);
    if (!l) return;
    auto& link = *l;
    std::string message;
    account::Session session;
    const auto finish_gate = [&](PlayGate gate, std::string text) {
        if (!for_play) return;
        std::lock_guard<std::mutex> lock(mutex_);
        view_.gate = gate;
        view_.gate_message = std::move(text);
    };
    if (!online_session(session)) {
        upload(s, link, message);  // queda en la cola local
        return finish_gate(PlayGate::Ready, "Sin conexión: se juega en este PC y se sincronizará después.");
    }
    // Compatibilidad: para leer el head basta el par juego/partida.
    const auto head = cloud_.head(session, {{}, "pokemon", link.game_uuid, "IRES:00000000"});
    if (head.state == SaveState::Offline) {
        upload(s, link, message);
        return finish_gate(PlayGate::Ready, "Sin conexión: se juega en este PC y se sincronizará después.");
    }
    if (head.state == SaveState::Missing || (head.state == SaveState::Ok && head.revision_id == link.baseline_revision) ||
        !link.conflict_head.empty()) {
        const auto outcome = upload(s, link, message);
        if (outcome == Outcome::Conflict || !link.conflict_head.empty())
            return finish_gate(PlayGate::Conflict, "Esta partida avanzó en otro PC y también en este. Elige con cuál seguir antes de jugar.");
        return finish_gate(outcome == Outcome::Failed ? PlayGate::Failed : PlayGate::Ready, message);
    }
    if (head.state != SaveState::Ok) {
        status(s.id, LinkState::Error, "No se pudo consultar la nube.");
        return finish_gate(PlayGate::Ready, "No se pudo consultar la nube: se juega con la copia de este PC.");
    }
    // La nube tiene una revisión que este PC no conoce. ¿Cambió algo aquí desde la última sincronización?
    Ficha ficha;
    std::string bundle;
    if (!snapshot(s, link, ficha, bundle, message)) {
        status(s.id, LinkState::Error, message);
        return finish_gate(PlayGate::Failed, message);
    }
    if (sha256(bundle) == link.baseline_sha) {
        if (running(s.id) || edition_running(s.edition)) {
            status(s.id, LinkState::RemoteNewer, "Hay un avance más reciente de otro PC. Cierra el juego para descargarlo.");
            return finish_gate(PlayGate::Failed, "Cierra el juego antes de descargar el avance de otro PC.");
        }
        if (!restore(link.game_uuid, head.revision_id, s, message)) {
            status(s.id, LinkState::Error, message);
            return finish_gate(PlayGate::Failed, message);
        }
        status(s.id, LinkState::Synced, "Descargado el avance de otro PC.");
        return finish_gate(PlayGate::Ready, "Se ha descargado el avance que hiciste en otro PC.");
    }
    // Los dos lados cambiaron: se sube la de aquí como rama aparte (la nube conserva ambas) y se pregunta.
    upload(s, link, message);
    link.conflict_head = head.revision_id;
    save_links();
    status(s.id, LinkState::Conflict, "Esta partida avanzó en otro PC y también en este. Las dos versiones están guardadas: elige con cuál seguir.");
    finish_gate(PlayGate::Conflict, "Esta partida avanzó en otro PC y también en este. Elige con cuál seguir antes de jugar.");
}

void PokemonCloud::prepare_play(const std::string& slot_id) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.gate_slot = slot_id;
        view_.gate = PlayGate::Checking;
        view_.gate_message.clear();
    }
    post([this, slot_id] {
        const auto s = slot(slot_id);
        if (!s || !link_for(*s) || user_.empty()) {
            std::lock_guard<std::mutex> lock(mutex_);
            view_.gate = PlayGate::Ready;
            return;
        }
        check_remote(*s, true);
        std::lock_guard<std::mutex> lock(mutex_);
        if (view_.gate == PlayGate::Checking) view_.gate = PlayGate::Ready;
    });
}

void PokemonCloud::clear_gate() {
    std::lock_guard<std::mutex> lock(mutex_);
    view_.gate = PlayGate::None;
    view_.gate_slot.clear();
    view_.gate_message.clear();
}

void PokemonCloud::link(const std::string& slot_id) {
    post([this, slot_id] {
        const auto s = slot(slot_id);
        if (!s) return;
        if (user_.empty()) return feedback("Inicia sesión para vincular partidas.", true);
        if (link_for(*s)) return feedback("Esta partida ya está vinculada a tu cuenta.", false);
        if (!owner_elsewhere(key_of(*s)).empty())
            return feedback("Esta partida está vinculada a otra cuenta de este PC. Duplícala si quieres una copia para la tuya.", true);
        if (running(s->id)) return feedback("Cierra el juego antes de vincular la partida.", true);
        const auto folder = folder_of(*s);
        std::error_code ec;
        if (!fs::exists(folder / "save.bin", ec)) return feedback("Esta partida aún no tiene guardado. Guarda una vez en el juego y vuelve a vincularla.", true);
        // Copia de seguridad completa antes de nada; la partida no se modifica.
        const auto backup = env_.state_root / s->edition / ".respaldos-nube" / (slot_folder(*s) + "-vinculo-" + std::to_string(unix_now()));
        {
            std::lock_guard<std::mutex> lock(mutex_);
            view_.activity = "Copiando la partida antes de vincularla…";
        }
        if (wake_) wake_();
        fs::create_directories(backup.parent_path(), ec);
        fs::copy(folder, backup, fs::copy_options::recursive, ec);
        if (ec) return feedback("No se pudo hacer la copia de seguridad previa. No se ha vinculado nada.", true);
        Link link;
        link.folder_key = key_of(*s);
        link.game_uuid = account::new_id();
        std::string message;
        Ficha ficha;
        std::string bundle;
        if (!snapshot(*s, link, ficha, bundle, message)) return feedback("No se vinculó: " + message, true);
        links_[link.folder_key] = link;
        save_links();
        auto& stored = links_[link.folder_key];
        const auto outcome = upload(*s, stored, message);
        if (outcome != Outcome::Ok && outcome != Outcome::Unchanged) {
            feedback(outcome == Outcome::Deferred ? "Partida vinculada. Se subirá al recuperar la conexión." : "Vinculada, pero la subida falló: " + message,
                     outcome != Outcome::Deferred);
            return;
        }
        // Comprobación de ida y vuelta: lo que hay en la nube rehace exactamente la partida local.
        account::Session session;
        std::string data_sha;
        account::SaveBundle remote;
        Files files, local;
        std::string patch;
        Ficha back;
        const bool round_trip = online_session(session) &&
            cloud_.pull_v2(session, {{}, "pokemon", stored.game_uuid, ficha.compatibility()}, stored.baseline_revision, remote, data_sha) == SaveState::Ok &&
            unpack_partida(remote.bytes, files, message) && back.parse(files[kFichaName], message) &&
            rebuild_patch(s->edition, back, {}, patch, message) && collect_partida(folder, local, message);
        bool same = round_trip;
        if (same) {
            files.erase(kFichaName);
            same = files == local;
            if (same && !back.patch_sha256.empty()) {
                std::string current;
                same = read_text(folder / "random" / "run.g5rp", current, 1ull << 31) && current == patch;
            }
        }
        feedback(same ? "Partida vinculada y comprobada: la copia de la nube rehace exactamente esta partida. Copia previa en " +
                            fs::path(backup).make_preferred().u8string()
                      : "Partida vinculada, pero la comprobación de la copia falló (" + message + "). Tu partida local no se ha tocado.",
                 !same);
        refresh_games();
    });
}

void PokemonCloud::unlink(const std::string& slot_id) {
    post([this, slot_id] {
        const auto s = slot(slot_id);
        if (!s || !link_for(*s)) return;
        links_.erase(key_of(*s));
        save_links();
        status(s->id, LinkState::Unlinked, {});
        feedback("Este PC ya no sincroniza la partida. La nube conserva todas sus copias.", false);
    });
}

void PokemonCloud::refresh_games() {
    const auto job = [this] {
        account::Session session;
        if (!online_session(session)) return;
        const auto result = cloud_.pokemon_games(session);
        if (result.state != SaveState::Ok) {
            if (result.state != SaveState::Offline) feedback("No se pudo leer la lista de partidas de la nube.", true);
            return;
        }
        std::vector<SaveSlot> all;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            all = slots_;
        }
        std::vector<CloudGame> games;
        for (const auto& g : result.games) {
            Json m;
            std::string error;
            mods::parse_json(g.metadata_json, m, error);
            CloudGame game{g.game_uuid, g.edition, m["name"].str("Partida"), g.updated_at, m["folder"].str(), {},
                           static_cast<Mode>(std::clamp<std::int64_t>(m["mode"].num(), 0, 2))};
            for (const auto& [key, l] : links_)
                if (l.game_uuid == g.game_uuid)
                    for (const auto& s : all)
                        if (key_of(s) == key) game.local_slot = s.id;
            games.push_back(std::move(game));
        }
        std::lock_guard<std::mutex> lock(mutex_);
        view_.games = std::move(games);
        view_.games_loaded = true;
    };
    if (std::this_thread::get_id() == worker_.get_id()) job();
    else post(job);
}

void PokemonCloud::load_history(const std::string& game_uuid) {
    post([this, game_uuid] {
        account::Session session;
        if (!online_session(session)) return feedback("Sin conexión: el historial de la nube no está disponible.", true);
        const auto result = cloud_.history_all(session, {{}, "pokemon", game_uuid, "IRES:00000000"}, 40);
        std::lock_guard<std::mutex> lock(mutex_);
        view_.history_uuid = game_uuid;
        view_.history = result.revisions;
        if (result.state != SaveState::Ok) {
            view_.message = "No se pudo leer el historial.";
            view_.warning = true;
        }
    });
}

bool PokemonCloud::rebuild_patch(const std::string& edition, const Ficha& ficha, const fs::path& existing, std::string& patch,
                                 std::string& message) {
    patch.clear();
    if (ficha.patch_sha256.empty()) return true;
    // Si este PC ya tiene ese mismo parche (la misma Randomlocke), se reutiliza tal cual.
    if (!existing.empty()) {
        std::string current;
        if (read_text(existing, current, 1ull << 31) && sha256(current) == ficha.patch_sha256) {
            patch = std::move(current);
            return true;
        }
    }
    if (ficha.recipe_sha256.empty()) {
        message = "La copia de la nube no trae la receta de la Randomlocke.";
        return false;
    }
    account::Session session;
    if (!online_session(session)) {
        message = "Sin conexión.";
        return false;
    }
    const auto blob = cloud_.download_blob(session, ficha.recipe_sha256, 0);
    if (blob.state != SaveState::Ok) {
        message = "No se pudo descargar la receta de la Randomlocke.";
        return false;
    }
    const rand::Bytes recipe(blob.bytes.begin(), blob.bytes.end());
    rand::RecipeHeader header;
    if (!rand::read_run_recipe_header(recipe, header, message)) return false;
    std::vector<rand::RecipeBase> candidates;
    const auto rom = env_.rom ? env_.rom(edition) : std::nullopt;
    if (!rom) {
        message = "Instala " + std::string(find_edition(edition) ? find_edition(edition)->name : edition.c_str()) +
                  " en este PC con tu ROM para recuperar la Randomlocke.";
        return false;
    }
    std::vector<std::pair<fs::path, rand::RecipeBaseKind>> wanted{{*rom, rand::RecipeBaseKind::Rom}};
    if (env_.patches)
        for (const auto& p : env_.patches(edition)) wanted.push_back({p, rand::RecipeBaseKind::Patch});
    {
        std::lock_guard<std::mutex> lock(mutex_);
        view_.activity = "Rehaciendo la Randomlocke con tu ROM y tu expansión…";
    }
    if (wake_) wake_();
    for (const auto& [path, kind] : wanted) {
        std::error_code ec;
        const auto size = fs::file_size(path, ec);
        if (ec || std::none_of(header.bases.begin(), header.bases.end(), [&](const rand::RecipeBase& b) { return b.size == size; }))
            continue;  // solo se calcula la huella de los que pueden coincidir
        const auto stamp = size ^ static_cast<std::uint64_t>(mtime(path).time_since_epoch().count());
        rand::RecipeBase base;
        std::string error;
        const auto cached = base_cache_.find(path.u8string());
        if (cached != base_cache_.end() && cached->second.second == stamp) base = {path, kind, cached->second.first, size};
        else if (rand::describe_recipe_base(path, kind, base, error)) base_cache_[path.u8string()] = {base.sha256, stamp};
        else continue;
        candidates.push_back(base);
    }
    std::vector<rand::RecipeBase> matched;
    if (!rand::match_recipe_bases(header, candidates, matched, message) && env_.fetch_expansion) {
        // Falta la expansión con la que se creó: se descarga su receta publicada y se rehace con la ROM local.
        bool fetched = false;
        for (const auto& want : header.bases) {
            if (want.kind != rand::RecipeBaseKind::Patch ||
                std::any_of(candidates.begin(), candidates.end(), [&](const rand::RecipeBase& c) {
                    return c.kind == want.kind && c.sha256 == want.sha256 && c.size == want.size;
                }))
                continue;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                view_.activity = "Descargando la expansión con la que se creó la partida…";
            }
            if (wake_) wake_();
            std::string why;
            const auto path = env_.fetch_expansion(edition, *rom, want.sha256, want.size, why);
            if (!path) {
                message = why.empty() ? message : why;
                return false;
            }
            base_cache_[path->u8string()] = {want.sha256, want.size ^ static_cast<std::uint64_t>(mtime(*path).time_since_epoch().count())};
            candidates.push_back({*path, rand::RecipeBaseKind::Patch, want.sha256, want.size});
            fetched = true;
        }
        if (fetched && !rand::match_recipe_bases(header, candidates, matched, message)) return false;
        if (!fetched) return false;
        message.clear();
    } else if (matched.size() != header.bases.size()) {
        return false;
    }
    rand::Bytes out;
    if (!rand::apply_run_recipe(matched, recipe, out, message)) return false;
    if (rand::sha256_hex(out.data(), out.size()) != ficha.patch_sha256) {
        message = "El parche rehecho no coincide con el de la partida original. No se activa nada.";
        return false;
    }
    patch.assign(out.begin(), out.end());
    return true;
}

bool PokemonCloud::restore(const std::string& game_uuid, const std::string& revision, std::optional<SaveSlot> into,
                           std::string& message) {
    account::Session session;
    if (!online_session(session)) {
        message = "Se necesita conexión para descargar la partida.";
        return false;
    }
    std::string chosen = revision;
    if (chosen.empty()) {
        const auto head = cloud_.head(session, {{}, "pokemon", game_uuid, "IRES:00000000"});
        if (head.state != SaveState::Ok) {
            message = head.state == SaveState::Missing ? "Esta partida aún no tiene copias en la nube." : "No se pudo consultar la nube.";
            return false;
        }
        chosen = head.revision_id;
    }
    // La compatibilidad se lee de la propia revisión: se prueba con las dos ediciones instaladas.
    account::SaveBundle bundle;
    std::string data_sha;
    SaveState state = SaveState::Rejected;
    for (const auto& edition : {"pokemon-black-2", "pokemon-white-2"}) {
        const auto identity = env_.rom_identity ? env_.rom_identity(edition) : std::string{};
        if (identity.empty()) continue;
        state = cloud_.pull_v2(session, {{}, "pokemon", game_uuid, identity}, chosen, bundle, data_sha);
        if (state == SaveState::Ok) break;
    }
    if (state != SaveState::Ok) {
        message = state == SaveState::Offline ? "Sin conexión." :
                  "No se pudo descargar la partida: hace falta la misma edición instalada con la misma ROM (idioma y revisión).";
        return false;
    }
    Files files;
    Ficha ficha;
    if (!unpack_partida(bundle.bytes, files, message) || !ficha.parse(files[kFichaName], message)) return false;
    if (ficha.game_uuid != game_uuid || (into && into->edition != ficha.edition)) {
        message = "La copia descargada no corresponde a esta partida.";
        return false;
    }
    if (edition_running(ficha.edition)) {
        message = "Cierra el juego antes de descargar una partida de esta edición.";
        return false;
    }
    // Carpeta de destino: la partida vinculada, o una nueva (la carpeta original si está libre).
    const auto edition_dir = env_.state_root / ficha.edition;
    SaveSlot target;
    bool fresh = false;
    if (into) {
        target = *into;
    } else {
        std::vector<SaveSlot> all;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            all = slots_;
        }
        std::error_code ec;
        std::string folder = ficha.folder == main_slot_id ? std::string{} : ficha.folder;
        if (folder.empty() || fs::exists(edition_dir / folder, ec) ||
            std::any_of(all.begin(), all.end(), [&](const SaveSlot& s) { return s.id == folder; }))
            folder = "nube-" + std::to_string(unix_now());
        target = SaveSlot{folder, ficha.edition, ficha.name, {}, ficha.mode, SlotState::Inactive, ficha.icon, ficha.color, 0, 0, {}};
        target.expansion = ficha.expansion;
        target.config_json = ficha.config_json;
        fresh = true;
    }
    const auto folder = folder_of(target);
    std::string patch;
    if (!rebuild_patch(ficha.edition, ficha, folder / "random" / "run.g5rp", patch, message)) return false;
    const auto staged = edition_dir / (".nube-" + account::new_id());
    if (!write_partida(staged, files, patch, message)) {
        std::error_code ec;
        fs::remove_all(staged, ec);
        return false;
    }
    fs::path backup;
    if (!swap_partida(folder, staged, edition_dir / ".respaldos-nube", backup, message)) {
        std::error_code ec;
        fs::remove_all(staged, ec);
        return false;
    }
    // Vínculo: la línea base es la revisión descargada, con la huella de la copia tal como la rehace este PC.
    auto& link = links_[key_of(target)];
    link.folder_key = key_of(target);
    link.game_uuid = game_uuid;
    link.baseline_revision = chosen;
    link.conflict_head.clear();
    link.last_sync = unix_now();
    link.recipe_patch_sha = ficha.patch_sha256;
    link.recipe_sha = ficha.recipe_sha256;
    if (fresh) {
        std::lock_guard<std::mutex> lock(mutex_);
        slots_.push_back(target);
        new_slots_.push_back(target);
    }
    // Línea base = la copia tal como la empaqueta este PC (puede diferir de la descargada solo en la ficha, p. ej. el
    // nombre de la carpeta). Así «sin cambios aquí» se reconoce después aunque la carpeta local tenga otro nombre.
    Ficha local;
    std::string local_bundle, why;
    link.baseline_sha = bundle.sha256;
    if (snapshot(target, link, local, local_bundle, why)) link.baseline_sha = sha256(local_bundle);
    save_links();
    auto& w = watches_[link.folder_key];
    w.save = mtime(folder / "save.bin");
    w.run = mtime(folder / "random" / "run.json");
    w.dirty = false;
    message = backup.empty() ? "Partida descargada." : "Partida descargada. La versión anterior de este PC está en " + backup.u8string();
    return true;
}

void PokemonCloud::download(const std::string& game_uuid, const std::string& revision) {
    post([this, game_uuid, revision] {
        if (user_.empty()) return feedback("Inicia sesión para descargar partidas.", true);
        std::optional<SaveSlot> into;
        {
            std::vector<SaveSlot> all;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                all = slots_;
            }
            for (const auto& s : all)
                if (const auto* l = link_for(s); l && l->game_uuid == game_uuid) into = s;
        }
        if (into && running(into->id)) return feedback("Cierra el juego antes de recuperar otra versión de la partida.", true);
        std::string message;
        const bool ok = restore(game_uuid, revision, into, message);
        if (ok && into) status(into->id, LinkState::Synced, "Versión recuperada de la nube.");
        feedback(message, !ok);
        refresh_games();
    });
}

void PokemonCloud::resolve_conflict(const std::string& slot_id, bool keep_local) {
    post([this, slot_id, keep_local] {
        const auto s = slot(slot_id);
        auto* l = s ? link_for(*s) : nullptr;
        if (!l || l->conflict_head.empty()) return;
        if (running(slot_id)) return feedback("Cierra el juego antes de resolver el conflicto.", true);
        account::SaveQueue queue(accounts_.data_root() / "queue" / "pokemon" / l->game_uuid, user_);
        std::string error, message;
        queue.discard_terminal(error);
        const auto remote = l->conflict_head;
        if (keep_local) {
            // La de este PC pasa a ser la última; la otra queda en el historial de la nube.
            l->baseline_revision = remote;
            l->baseline_sha.clear();
            l->conflict_head.clear();
            save_links();
            const auto outcome = upload(*s, *l, message);
            feedback(outcome == Outcome::Ok ? "Sigues con la versión de este PC. La del otro PC queda en el historial."
                                            : "No se pudo subir la versión de este PC: " + message,
                     outcome != Outcome::Ok);
        } else {
            const bool ok = restore(l->game_uuid, remote, *s, message);
            feedback(ok ? "Sigues con la versión del otro PC. La de este PC queda en el historial de la nube y en " ".respaldos-nube."
                        : message,
                     !ok);
            if (ok) status(slot_id, LinkState::Synced, "Sincronizada.");
        }
    });
}

void PokemonCloud::refresh_backups() {
    post([this] {
        std::vector<LocalBackup> list;
        for (const auto& edition : {"pokemon-black-2", "pokemon-white-2"}) {
            std::error_code ec;
            for (fs::directory_iterator it(env_.state_root / edition / ".respaldos-nube", ec), end; !ec && it != end; it.increment(ec))
                if (it->is_directory(ec)) list.push_back({edition, it->path().filename().u8string(), it->path()});
        }
        std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.name > b.name; });
        std::lock_guard<std::mutex> lock(mutex_);
        view_.backups = std::move(list);
    });
}

std::vector<fs::path> find_patch_bases(const fs::path& cache_root, const std::string& edition) {
    std::vector<fs::path> out;
    std::error_code ec;
    for (fs::directory_iterator it(cache_root, ec), end; !ec && it != end; it.increment(ec)) {
        const auto name = it->path().filename().u8string();
        if (!it->is_directory(ec) || name.rfind("expansion", 0) != 0) continue;
        std::error_code e2;
        for (fs::recursive_directory_iterator r(it->path() / edition, e2), rend; !e2 && r != rend; r.increment(e2))
            if (r->is_regular_file(e2) && r->path().extension() == ".g5rp") out.push_back(r->path());
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::string rom_identity(const fs::path& rom, const std::string& crc32) {
    std::ifstream in(rom, std::ios::binary);
    char code[4]{};
    if (!in.seekg(0x0C).read(code, 4) || crc32.size() != 8) return {};
    std::string id(code, 4);
    if (std::any_of(id.begin(), id.end(), [](char c) { return !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')); })) return {};
    std::string crc = crc32;
    for (auto& c : crc) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return id + ":" + crc;
}

}  // namespace wl::pokemon::cloud
