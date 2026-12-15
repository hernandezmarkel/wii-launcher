// Pruebas de la nube de partidas de Pokémon (docs/account-sync/POKEMON_NUBE.md).
//
//   wl_pokemon_cloud_tests            pruebas locales: paquete, ficha, receta y cambio de carpeta con diario.
//   wl_pokemon_cloud_tests --live     dos «PC» aislados contra Supabase (por defecto solo el local 127.0.0.1;
//                                     WL_TEST_ALLOW_REMOTE=1 para el proyecto real).
//
// Todo trabaja sobre COPIAS de las partidas reales en una carpeta temporal; las originales solo se leen y al final se
// comprueba que siguen byte a byte iguales. ROM y expansiones se leen de la caché del launcher, nunca se escriben.
#include "wl/account/auth.h"
#include "wl/account/cloud.h"
#include "wl/account/service.h"
#include "wl/pokemon/cloud_bundle.h"
#include "wl/pokemon/cloud_sync.h"
#include "wl/pokemon/rand/run_recipe.h"
#include "wl/pokemon/savedit/editor.h"
#include "wl/pokemon/savedit/sav5.h"
#include "wl/pokemon/slots.h"
#include "wl/mods/json.h"
#include "wl/mods/safe_path.h"
#include "wl/update.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <thread>

namespace fs = std::filesystem;
using namespace wl;
using namespace wl::pokemon;
using namespace wl::pokemon::cloud;

namespace {
int failures = 0;
#define CHECK(expr) do { if (!(expr)) { ++failures; std::cerr << "FALLO " << __LINE__ << ": " #expr "\n"; } } while (0)

constexpr const char* kPassword = "FixtureA2!CuentaDePrueba";

struct Game {
    const char* edition;
    const char* slot_id;
    const char* folder;
};
// Las Randomlockes y la aventura normal de este PC (Negro 2 con y sin expansión, Blanco 2 random y principal).
const Game kGames[] = {
    {"pokemon-black-2", "random-1796741503", "random-1796741503"},
    {"pokemon-black-2", "random-1796732557", "random-1796732557"},
    {"pokemon-white-2", "random-1796159670", "random-1796159670"},
    {"pokemon-white-2", "principal-pokemon-white-2", "principal"},
};

std::string env_or(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return v && *v ? v : fallback;
}
fs::path real_saves() { return fs::u8path(env_or("WL_POKEMON_SAVES", env_or("APPDATA", "") + "/WiiLauncher/pokemon/saves")); }
fs::path real_cache() { return fs::u8path(env_or("WL_POKEMON_CACHE", env_or("LOCALAPPDATA", "") + "/WiiLauncher/pokemon/cache")); }

fs::path scratch(const std::string& name) {
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    auto path = fs::temp_directory_path() / ("wl-pokemon-cloud-" + name + "-" + std::to_string(id));
    fs::create_directories(path);
    return path;
}

std::string read_all(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

// Huellas de todos los archivos de una carpeta (para demostrar que las originales no cambian).
std::map<std::string, std::string> fingerprint(const fs::path& folder) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) out[fs::relative(it->path(), folder).generic_u8string()] = sha256(read_all(it->path()));
    return out;
}

// Copia solo lo que una partida necesita (no las copias del editor ni respaldos viejos).
bool copy_game(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to / "random", ec);
    for (const auto* name : {"save.bin", "firmware.bin"})
        if (fs::exists(from / name)) fs::copy_file(from / name, to / name, fs::copy_options::overwrite_existing, ec);
    if (fs::is_directory(from / "random"))
        for (const auto& e : fs::directory_iterator(from / "random"))
            if (e.is_regular_file()) fs::copy_file(e.path(), to / "random" / e.path().filename(), fs::copy_options::overwrite_existing, ec);
    return !ec;
}

std::optional<fs::path> rom_of(const std::string& edition) {
    std::error_code ec;
    for (fs::directory_iterator it(real_cache() / edition, ec), end; !ec && it != end; it.increment(ec))
        if (fs::is_regular_file(it->path() / "rom.nds")) return it->path() / "rom.nds";
    return std::nullopt;
}

Environment environment(const fs::path& state_root) {
    Environment env;
    env.state_root = state_root;
    env.rom = [](const std::string& e) { return rom_of(e); };
    env.rom_identity = [](const std::string& e) {
        const auto rom = rom_of(e);
        return rom ? rom_identity(*rom, rom->parent_path().filename().u8string()) : std::string{};
    };
    env.patches = [](const std::string& e) { return find_patch_bases(real_cache(), e); };
    return env;
}

// «Guardar en el juego»: cambia el dinero y reescribe save.bin con sus sumas de control, de forma atómica (como el
// runtime y como el editor tipo PKHeX del launcher).
bool edit_money(const fs::path& save, std::uint32_t money) {
    savedit::Sav5 sav;
    std::string error;
    const auto data = read_all(save);
    if (!sav.load(savedit::Bytes(data.begin(), data.end()), error)) return false;
    auto* m = sav.block(savedit::kMisc);
    for (int i = 0; i < 4; ++i) m[i] = static_cast<std::uint8_t>(money >> (8 * i));
    return savedit::atomic_write(save, sav.build(), error);
}

bool wait_until(const std::function<bool()>& ready, int seconds) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < end) {
        if (ready()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return ready();
}

bool settled(const account::AccountService& s) {
    return wait_until([&] { return !s.view().busy; }, 30);
}
bool idle(const PokemonCloud& c, int seconds = 180) {
    // Un trabajo encolado marca busy; se espera también a que el hilo lo recoja.
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    return wait_until([&] { return !c.view().busy; }, seconds);
}

// ---------------------------------------------------------------- pruebas locales

void local_bundle(const Game& g) {
    const auto source = real_saves() / g.edition / g.folder;
    if (!fs::exists(source / "save.bin")) {
        std::cout << "  (sin " << g.edition << "/" << g.folder << " en este PC: se omite)\n";
        return;
    }
    const auto root = scratch("local");
    const auto copy = root / g.edition / g.folder;
    CHECK(copy_game(source, copy));
    Files files;
    std::string error, packed;
    CHECK(collect_partida(copy, files, error));
    CHECK(files.count("save.bin") && !files.count("random/run.g5rp"));
    Ficha ficha;
    ficha.game_uuid = account::new_id();
    ficha.edition = g.edition;
    ficha.name = "Prueba «ñ»";
    ficha.folder = g.folder;
    const bool random = read_run_identity(files, ficha);
    CHECK(random == fs::exists(copy / "random" / "run.g5rp"));
    if (!random) ficha.rom_code = "IRES", ficha.rom_crc32 = "06CE7DD3";
    files[kFichaName] = ficha.dump();
    CHECK(pack_partida(files, packed, error));
    Files back;
    CHECK(unpack_partida(packed, back, error) && back == files);
    Ficha parsed;
    CHECK(parsed.parse(back[kFichaName], error) && parsed.dump() == ficha.dump());
    // Una copia alterada no se abre.
    auto broken = packed;
    broken[broken.size() / 2] ^= 0x5A;
    Files rejected;
    CHECK(!unpack_partida(broken, rejected, error));

    // Receta: el run.g5rp se rehace exacto con la ROM y las expansiones de este PC.
    if (random) {
        const auto rom = rom_of(g.edition);
        CHECK(rom.has_value());
        if (rom) {
            std::vector<rand::RecipeBase> bases;
            rand::RecipeBase b;
            CHECK(rand::describe_recipe_base(*rom, rand::RecipeBaseKind::Rom, b, error));
            bases.push_back(b);
            for (const auto& p : find_patch_bases(real_cache(), g.edition))
                if (rand::describe_recipe_base(p, rand::RecipeBaseKind::Patch, b, error)) bases.push_back(b);
            const auto target = read_all(copy / "random" / "run.g5rp");
            rand::Bytes recipe, out;
            rand::RecipeStats stats;
            CHECK(prepare_cloud_recipe(bases, rand::Bytes(target.begin(), target.end()), recipe, stats, error));
            CHECK(stats.added <= 8u * 1024 * 1024);
            rand::RecipeHeader header;
            std::vector<rand::RecipeBase> matched;
            CHECK(rand::read_run_recipe_header(recipe, header, error) && rand::match_recipe_bases(header, bases, matched, error));
            CHECK(rand::apply_run_recipe(matched, recipe, out, error) && std::string(out.begin(), out.end()) == target);
            std::cout << "  " << g.edition << "/" << g.folder << ": run.g5rp " << target.size() / 1024 << " KB -> receta "
                      << recipe.size() / 1024 << " KB (añadido " << stats.added / 1024 << " KB)\n";
        }
    }

    // Escribir en carpeta nueva + cambio con diario: la anterior queda entera en .respaldos-nube.
    const auto before = fingerprint(copy);
    const auto staged = root / g.edition / ".nube-prueba";
    const auto patch = random ? read_all(copy / "random" / "run.g5rp") : std::string{};
    files.erase(kFichaName);
    CHECK(write_partida(staged, files, patch, error));
    fs::path backup;
    CHECK(swap_partida(copy, staged, root / g.edition / ".respaldos-nube", backup, error));
    CHECK(!backup.empty() && fingerprint(backup) == before);
    auto after = fingerprint(copy);
    for (const auto& [name, sha] : after) CHECK(before.count(name) && before.at(name) == sha);

    // Cierre a mitad de cambio: la carpeta ya se apartó y la nueva no llegó. Al abrir, vuelve la anterior.
    fs::rename(copy, root / g.edition / "apartada");
    {
        std::ofstream j(root / g.edition / ".nube-cambio.json");
        j << "{\"folder\":\"" << g.folder << "\",\"staged\":\".nube-perdida\",\"backup\":\""
          << (root / g.edition / "apartada").generic_u8string() << "\"}";
    }
    recover_swaps(root);
    CHECK(fs::exists(copy / "save.bin") && !fs::exists(root / g.edition / ".nube-cambio.json"));
    CHECK(fingerprint(copy) == after);
    fs::remove_all(root);
}

void recipe_with_archived_expansions() {
    const auto root = scratch("recipe-bases");
    const auto rom = root / "rom.nds";
    const auto expansion = root / "later.g5rp";
    const std::string header = "G5RP";
    rand::Bytes target(8u * 1024 * 1024 + 1, 'x');
    std::copy(header.begin(), header.end(), target.begin());
    {
        std::ofstream(rom, std::ios::binary) << "ROM";
        std::ofstream out(expansion, std::ios::binary);
        out.write(reinterpret_cast<const char*>(target.data()), target.size());
    }

    std::vector<rand::RecipeBase> bases;
    std::string error;
    rand::RecipeBase base;
    CHECK(rand::describe_recipe_base(rom, rand::RecipeBaseKind::Rom, base, error));
    bases.push_back(base);
    for (int i = 0; i < 7; ++i) {
        const auto archived = root / (std::to_string(i) + ".g5rp");
        std::ofstream(archived, std::ios::binary) << header << std::string(32, '0' + i);
        CHECK(rand::describe_recipe_base(archived, rand::RecipeBaseKind::Patch, base, error));
        bases.push_back(base);
    }
    CHECK(rand::describe_recipe_base(expansion, rand::RecipeBaseKind::Patch, base, error));
    bases.push_back(base);

    rand::Bytes recipe, restored;
    rand::RecipeStats stats;
    const bool ready = prepare_cloud_recipe(bases, target, recipe, stats, error);
    CHECK(ready);
    if (ready) {
        rand::RecipeHeader recipe_header;
        std::vector<rand::RecipeBase> matched;
        CHECK(rand::read_run_recipe_header(recipe, recipe_header, error));
        CHECK(rand::match_recipe_bases(recipe_header, {bases.front(), bases.back()}, matched, error));
        CHECK(rand::apply_run_recipe(matched, recipe, restored, error) && restored == target);
    }
    fs::remove_all(root);
}

int local() {
    recipe_with_archived_expansions();
    std::cout << "Pruebas locales (sin red):\n";
    for (const auto& g : kGames) local_bundle(g);
    if (!failures) std::cout << "Paquete, ficha, receta exacta y cambio de carpeta con diario correctos.\n";
    return failures ? 1 : 0;
}

// ---------------------------------------------------------------- pruebas contra Supabase

struct Pc {
    std::string name;
    fs::path state, data;
    std::unique_ptr<account::AccountService> accounts;
    std::unique_ptr<PokemonCloud> cloud;
    SlotStore store;

    Pc(std::string n, const fs::path& root, const account::Config& cfg) : name(std::move(n)) {
        state = root / name / "saves";
        data = root / name / "account";
        fs::create_directories(state);
        store.root = state;
        start(cfg);
    }
    void start(const account::Config& cfg) {
        cloud.reset();
        accounts = std::make_unique<account::AccountService>(cfg, data, std::function<void()>{});
        settled(*accounts);
        cloud = std::make_unique<PokemonCloud>(*accounts, environment(state), std::function<void()>{});
        sync_slots();
    }
    void stop() {
        cloud.reset();
        accounts.reset();
    }
    void sign_in(const std::string& email) {
        accounts->sign_in(email, kPassword, false);
        CHECK(settled(*accounts) && accounts->view().signed_in);
        CHECK(wait_until([&] { return cloud->view().signed_in; }, 30));
        idle(*cloud);
    }
    // Lo que hace la interfaz: añadir a slots.json las partidas recuperadas y pasar la lista.
    void sync_slots() {
        std::string error;
        for (auto& s : cloud->take_new_slots()) store.slots.push_back(s);
        cloud->set_slots(store.slots);
    }
    const SaveSlot* slot(const std::string& id) const {
        for (const auto& s : store.slots)
            if (s.id == id) return &s;
        return nullptr;
    }
    fs::path folder(const SaveSlot& s) const { return state / s.edition / slot_folder(s); }
    SlotStatus status(const std::string& id) const {
        const auto v = cloud->view();
        const auto it = v.slots.find(id);
        return it == v.slots.end() ? SlotStatus{} : it->second;
    }
};

// Archivos que definen la partida: guardado, firmware y todo random/ (incluido el run.g5rp rehecho).
bool same_game(const fs::path& a, const fs::path& b, std::string& why) {
    for (const auto* name : {"save.bin", "firmware.bin"})
        if (fs::exists(a / name) != fs::exists(b / name) || (fs::exists(a / name) && read_all(a / name) != read_all(b / name))) {
            why = name;
            return false;
        }
    std::error_code ec;
    std::set<std::string> names;
    for (const auto* dir : {&a, &b})
        for (fs::directory_iterator it(*dir / "random", ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file()) names.insert(it->path().filename().u8string());
    for (const auto& n : names) {
        if (n.find(".bak") != std::string::npos || n.find(".tmp") != std::string::npos || n.find(".nuevo") != std::string::npos ||
            n.find(".g5rp.") != std::string::npos)
            continue;  // temporales y restos de una actualización: no son parte de la partida
        if (read_all(a / "random" / n) != read_all(b / "random" / n) || !fs::exists(a / "random" / n) || !fs::exists(b / "random" / n)) {
            why = "random/" + n;
            return false;
        }
    }
    return true;
}

std::string uuid_for(const Pc& pc, const std::string& slot_id) { return pc.status(slot_id).game_uuid; }

int live() {
    const auto cfg = account::Config::from_environment();
    const bool local_stack = cfg.origin.rfind("http://127.0.0.1:", 0) == 0;
    if (!cfg.valid() || (!local_stack && env_or("WL_TEST_ALLOW_REMOTE", "") != "1")) {
        std::cerr << "Configura WL_SUPABASE_URL y WL_SUPABASE_PUBLISHABLE_KEY (Supabase local, o el real con WL_TEST_ALLOW_REMOTE=1).\n";
        return 2;
    }
    std::cout << (local_stack ? "Pruebas contra Supabase LOCAL (" : "Pruebas contra el proyecto Supabase REAL (") << cfg.origin << ")\n";

    // Partidas reales: solo lectura. Huellas antes y después.
    std::map<std::string, std::map<std::string, std::string>> originals;
    std::vector<const Game*> games;
    for (const auto& g : kGames)
        if (fs::exists(real_saves() / g.edition / g.folder / "save.bin") && rom_of(g.edition)) {
            games.push_back(&g);
            originals[std::string(g.edition) + "/" + g.folder] = fingerprint(real_saves() / g.edition / g.folder);
        }
    if (games.empty()) {
        std::cerr << "No hay partidas de Negro 2/Blanco 2 instaladas para copiar.\n";
        return 2;
    }

    // Cuentas sintéticas nuevas (A = el jugador, C = otra persona).
    auto http = upd::make_winhttp_client();
    account::AuthClient auth(*http, cfg);
    const auto suffix = std::to_string(std::chrono::system_clock::now().time_since_epoch().count()).substr(5);
    const std::string email_a = "wl-pkm-a-" + suffix + "@example.com", email_c = "wl-pkm-c-" + suffix + "@example.com";
    const auto ua = auth.sign_up(email_a, kPassword), uc = auth.sign_up(email_c, kPassword);
    if (!ua.ok() || !uc.ok()) {
        std::cerr << "El registro de prueba necesita confirmación de correo desactivada (Supabase local).\n";
        return 2;
    }

    const auto root = scratch("live");
    Pc a("pc-a", root, cfg), b("pc-b", root, cfg);
    // PC A: copias de las partidas reales y su slots.json.
    {
        SlotStore real;
        real.root = real_saves();
        std::string error;
        CHECK(real.load(error));
        for (const auto* g : games) {
            CHECK(copy_game(real_saves() / g->edition / g->folder, a.state / g->edition / g->folder));
            bool listed = false;
            for (const auto& s : real.slots)
                if (s.id == g->slot_id) a.store.slots.push_back(s), listed = true;
            if (!listed) {
                // Carpeta sin entrada en slots.json (p. ej. una partida copiada de un probador): se lista como haría
                // la interfaz al encontrarla, con su run.json como configuración.
                SaveSlot s{g->slot_id, g->edition, std::string("Randomlocke ") + g->folder, {}, Mode::Randomlocke,
                           SlotState::Inactive, 0, 0, 0, 0, {}};
                s.config_json = read_all(real_saves() / g->edition / g->folder / "random" / "run.json");
                s.expansion = s.config_json.find("\"expansion\":true") != std::string::npos;
                a.store.slots.push_back(s);
            }
        }
        CHECK(a.store.slots.size() == games.size());
        a.sync_slots();
    }

    // 1. Iniciar sesión en A y vincular cada partida (con copia previa y comprobación de ida y vuelta).
    std::cout << "1. Vincular partidas existentes\n";
    a.sign_in(email_a);
    for (const auto* g : games) {
        const auto before = fingerprint(a.state / g->edition / g->folder);
        a.cloud->link(g->slot_id);
        CHECK(idle(*a.cloud, 600));
        const auto v = a.cloud->view();
        std::cout << "   " << g->edition << "/" << g->folder << ": " << v.message.substr(0, 90) << "\n";
        CHECK(!v.warning && v.message.find("comprobada") != std::string::npos);
        CHECK(a.status(g->slot_id).state == LinkState::Synced && !uuid_for(a, g->slot_id).empty());
        CHECK(fingerprint(a.state / g->edition / g->folder) == before);  // vincular no toca la partida
    }
    {
        // Copias previas completas en .respaldos-nube.
        a.cloud->refresh_backups();
        idle(*a.cloud);
        CHECK(a.cloud->view().backups.size() == games.size());
    }

    // 2. Instalación limpia (PC B): iniciar sesión, ver las partidas de la nube y recuperarlas exactas.
    std::cout << "2. Recuperar en otro PC\n";
    b.sign_in(email_a);
    CHECK(wait_until([&] { return b.cloud->view().games_loaded; }, 30));
    CHECK(b.cloud->view().games.size() == games.size());
    if (b.cloud->view().games.size() != games.size()) std::cerr << "   juegos en la nube: " << b.cloud->view().games.size() << "\n";
    for (const auto* g : games) {
        const auto uuid = uuid_for(a, g->slot_id);
        b.cloud->download(uuid);
        CHECK(idle(*b.cloud, 600));
        CHECK(!b.cloud->view().warning);
        if (b.cloud->view().warning) std::cerr << b.cloud->view().message << '\n';
    }
    b.sync_slots();
    CHECK(b.store.slots.size() == games.size());
    std::map<std::string, std::string> b_slot_of;  // id en A → id en B
    b.cloud->refresh_games();
    idle(*b.cloud);
    for (const auto& game : b.cloud->view().games) std::cout << "   nube: " << game.game_uuid << " " << game.name << " -> " << game.local_slot << "\n";
    for (const auto& game : b.cloud->view().games)
        for (const auto* g : games)
            if (game.game_uuid == uuid_for(a, g->slot_id)) b_slot_of[g->slot_id] = game.local_slot;
    for (const auto* g : games) {
        const auto* sb = b.slot(b_slot_of[g->slot_id]);
        CHECK(sb != nullptr);
        if (!sb) continue;
        std::string why;
        const bool same = same_game(a.state / g->edition / g->folder, b.folder(*sb), why);
        CHECK(same);
        if (!same) std::cerr << "   difiere " << why << " en " << g->folder << "\n";
        const auto* sa = a.slot(g->slot_id);
        CHECK(sb->mode == sa->mode && sb->config_json == sa->config_json && sb->expansion == sa->expansion && sb->name == sa->name);
        std::cout << "   " << g->folder << " -> " << slot_folder(*sb) << (same ? " idéntica" : " DIFERENTE") << "\n";
    }

    if (failures) {
        std::cerr << "Carpeta de la prueba conservada: " << root.u8string() << '\n';
        return 1;
    }

    // 3. Avance en A (guardado del juego): se sube solo; al ir a jugar en B se descarga antes de abrir.
    std::cout << "3. Avance en un PC y continuar en el otro\n";
    const auto* g0 = games.front();
    const auto sa0 = *a.slot(g0->slot_id);
    const auto rev0 = a.status(g0->slot_id).last_revision;
    CHECK(edit_money(a.folder(sa0) / "save.bin", 1234567));
    CHECK(wait_until([&] { const auto st = a.status(g0->slot_id); return st.state == LinkState::Synced && st.last_revision != rev0 && !st.last_revision.empty(); }, 60));
    const auto sb0 = *b.slot(b_slot_of[g0->slot_id]);
    b.cloud->prepare_play(sb0.id);
    CHECK(wait_until([&] { const auto v = b.cloud->view(); return v.gate != PlayGate::Checking && v.gate != PlayGate::None; }, 120));
    CHECK(b.cloud->view().gate == PlayGate::Ready);
    CHECK(read_all(b.folder(sb0) / "save.bin") == read_all(a.folder(sa0) / "save.bin"));
    b.cloud->clear_gate();

    // 4. Conflicto: los dos PC avanzan sin sincronizar entre medias. Se conservan las dos y se elige.
    std::cout << "4. Conflicto y resolución\n";
    b.cloud->set_running(sb0.id, true);  // simula el juego abierto en B: no sube mientras tanto
    CHECK(edit_money(b.folder(sb0) / "save.bin", 222));
    CHECK(edit_money(a.folder(sa0) / "save.bin", 111));
    const auto rev1 = a.status(g0->slot_id).last_revision;
    CHECK(wait_until([&] { const auto st = a.status(g0->slot_id); return st.state == LinkState::Synced && st.last_revision != rev1; }, 60));
    b.cloud->game_closed(sb0.id);
    CHECK(wait_until([&] { return b.status(sb0.id).state == LinkState::Conflict; }, 60));
    const auto local_b = read_all(b.folder(sb0) / "save.bin");
    CHECK(local_b != read_all(a.folder(sa0) / "save.bin"));
    b.cloud->load_history(uuid_for(a, g0->slot_id));
    idle(*b.cloud);
    CHECK(b.cloud->view().history.size() >= 4);  // vínculo, avance, A y la rama de B
    // Seguir con la del otro PC: B descarga la de A y guarda la suya en .respaldos-nube.
    b.cloud->resolve_conflict(sb0.id, false);
    idle(*b.cloud);
    CHECK(!b.cloud->view().warning && b.status(sb0.id).state == LinkState::Synced);
    CHECK(read_all(b.folder(sb0) / "save.bin") == read_all(a.folder(sa0) / "save.bin"));
    // Otro conflicto, ahora seguir con la de este PC: A acaba recibiendo la de B.
    b.cloud->set_running(sb0.id, true);
    CHECK(edit_money(b.folder(sb0) / "save.bin", 444));
    CHECK(edit_money(a.folder(sa0) / "save.bin", 333));
    const auto rev2 = a.status(g0->slot_id).last_revision;
    CHECK(wait_until([&] { return a.status(g0->slot_id).last_revision != rev2; }, 60));
    b.cloud->game_closed(sb0.id);
    CHECK(wait_until([&] { return b.status(sb0.id).state == LinkState::Conflict; }, 60));
    b.cloud->resolve_conflict(sb0.id, true);
    idle(*b.cloud);
    CHECK(!b.cloud->view().warning && b.status(sb0.id).state == LinkState::Synced);
    const auto chosen = read_all(b.folder(sb0) / "save.bin");
    a.cloud->prepare_play(sa0.id);
    CHECK(wait_until([&] { const auto v = a.cloud->view(); return v.gate != PlayGate::Checking && v.gate != PlayGate::None; }, 120));
    CHECK(a.cloud->view().gate == PlayGate::Ready);
    CHECK(read_all(a.folder(sa0) / "save.bin") == chosen);
    a.cloud->clear_gate();

    // 5. Sesión persistente y renovación: cerrar y abrir el launcher en B sin volver a escribir la contraseña.
    std::cout << "5. Sesión persistente y cambio de cuenta\n";
    b.stop();
    b.start(cfg);
    CHECK(wait_until([&] { return b.accounts->view().signed_in && b.cloud->view().signed_in; }, 30));
    idle(*b.cloud);
    CHECK(b.status(sb0.id).state == LinkState::Synced || b.status(sb0.id).state == LinkState::Checking);

    // Cambio de cuenta en A: la otra cuenta no ve ni sincroniza las partidas de A.
    a.accounts->sign_out();
    CHECK(settled(*a.accounts));
    a.sign_in(email_c);
    CHECK(wait_until([&] { return a.cloud->view().games_loaded; }, 30));
    CHECK(a.cloud->view().games.empty());
    CHECK(wait_until([&] { return a.status(sa0.id).state == LinkState::OtherAccount; }, 20));
    a.cloud->link(sa0.id);
    idle(*a.cloud);
    CHECK(a.cloud->view().warning);  // vinculada a otra cuenta: se niega
    // Seguridad HTTP: C no puede leer ni escribir nada de A.
    {
        const auto c = auth.sign_in(email_c, kPassword);
        CHECK(c.ok());
        upd::HttpRequest r;
        r.headers = {{"apikey", cfg.public_key}, {"Authorization", "Bearer " + c.session.access_token}};
        r.url = cfg.origin + "/rest/v1/account_pokemon_games?select=game_uuid&user_id=eq." + ua.session.user_id;
        const auto list = http->perform(r);
        CHECK(list.status == 200 && list.body == "[]");
        r.url = cfg.origin + "/rest/v1/account_save_revisions?select=storage_key&user_id=eq." + ua.session.user_id;
        const auto revs = http->perform(r);
        CHECK(revs.status == 200 && revs.body == "[]");
        // Objeto de A (la ruta se lee con la sesión de A).
        upd::HttpRequest own = r;
        own.headers[1].second = "Bearer " + ua.session.access_token;
        own.url = cfg.origin + "/rest/v1/account_save_revisions?select=storage_key&game_id=eq.pokemon&limit=1";
        const auto mine = http->perform(own);
        wl::mods::Json j;
        std::string error;
        CHECK(mine.status == 200 && wl::mods::parse_json(mine.body, j, error) && j.is_array() && j.size() == 1);
        if (j.is_array() && j.size() == 1) {
            const auto key = j[0]["storage_key"].str();
            r.url = cfg.origin + "/storage/v1/object/authenticated/wiiports-saves/" + key;
            const auto steal = http->perform(r);
            CHECK(steal.status == 400 || steal.status == 403 || steal.status == 404);
            r.method = "PUT";
            r.body = "sobrescrito";
            r.headers.emplace_back("Content-Type", "application/octet-stream");
            const auto overwrite = http->perform(r);
            CHECK(overwrite.status >= 400);
            r.method = "DELETE";
            r.body.clear();
            r.url = cfg.origin + "/storage/v1/object/wiiports-saves";
            r.headers.back() = {"Content-Type", "application/json"};
            r.body = "{\"prefixes\":[\"" + key + "\"]}";
            const auto erase = http->perform(r);
            CHECK(erase.status != 200 || erase.body == "[]");
            own.url = cfg.origin + "/storage/v1/object/authenticated/wiiports-saves/" + key;
            CHECK(http->perform(own).status == 200);  // sigue ahí para A
        }
        // Sin sesión no se lee nada.
        upd::HttpRequest anon;
        anon.headers = {{"apikey", cfg.public_key}};
        anon.url = cfg.origin + "/rest/v1/account_pokemon_games?select=game_uuid";
        const auto anonymous = http->perform(anon);
        CHECK(anonymous.status == 401 || (anonymous.status == 200 && anonymous.body == "[]"));
    }
    a.accounts->sign_out();
    CHECK(settled(*a.accounts));
    a.sign_in(email_a);
    CHECK(wait_until([&] { return a.status(sa0.id).state == LinkState::Synced; }, 60));

    // 6. Sin conexión: se juega y se guarda; la copia espera en la cola y sube al volver la red.
    const auto kong = env_or("WL_TEST_KONG_CONTAINER", "");
    if (!kong.empty() && local_stack) {
        std::cout << "6. Pérdida de conexión\n";
        CHECK(std::system(("docker stop " + kong + " >NUL").c_str()) == 0);
        CHECK(edit_money(a.folder(sa0) / "save.bin", 555));
        CHECK(wait_until([&] { return a.status(sa0.id).state == LinkState::Pending; }, 60));
        a.cloud->prepare_play(sa0.id);
        CHECK(wait_until([&] { return a.cloud->view().gate == PlayGate::Ready; }, 60));  // se puede jugar igual
        a.cloud->clear_gate();
        CHECK(std::system(("docker start " + kong + " >NUL").c_str()) == 0);
        CHECK(wait_until([&] { return a.status(sa0.id).state == LinkState::Synced; }, 180));
        b.cloud->prepare_play(sb0.id);
        CHECK(wait_until([&] { const auto v = b.cloud->view(); return v.gate != PlayGate::Checking && v.gate != PlayGate::None; }, 120));
        CHECK(read_all(b.folder(sb0) / "save.bin") == read_all(a.folder(sa0) / "save.bin"));
    } else {
        std::cout << "6. Pérdida de conexión: omitida (WL_TEST_KONG_CONTAINER no definido)\n";
    }

    a.stop();
    b.stop();
    // Las partidas reales no se han tocado.
    for (const auto* g : games)
        CHECK(fingerprint(real_saves() / g->edition / g->folder) == originals[std::string(g->edition) + "/" + g->folder]);
    if (!failures) {
        std::cout << "Vincular, recuperar exacta en otro PC, avance, conflicto (ambas opciones), sesión persistente, "
                     "cambio de cuenta, seguridad entre cuentas"
                  << (kong.empty() ? "" : ", sin conexión") << " correctos. Partidas reales intactas.\n";
        fs::remove_all(root);
    } else {
        std::cerr << "Carpeta de la prueba conservada: " << root.u8string() << '\n';
    }
    return failures ? 1 : 0;
}

// Prepara una instalación aislada para revisar la interfaz: cuenta sintética con sesión guardada y las partidas
// de la lista vinculadas. Solo contra el Supabase local y solo en carpetas temporales.
int demo(const fs::path& saves, const fs::path& accounts_dir, const std::string& email) {
    const auto cfg = account::Config::from_environment();
    if (cfg.origin.rfind("http://127.0.0.1:", 0) != 0 || !mods::is_within(fs::temp_directory_path(), saves) ||
        !mods::is_within(fs::temp_directory_path(), accounts_dir))
        return 2;
    auto http = upd::make_winhttp_client();
    account::AuthClient(*http, cfg).sign_up(email, kPassword);
    account::AccountService accounts(cfg, accounts_dir, {});
    settled(accounts);
    accounts.sign_in(email, kPassword, false);
    if (!settled(accounts) || !accounts.view().signed_in) return 1;
    accounts.set_alias("Markel");
    settled(accounts);
    PokemonCloud cloud(accounts, environment(saves), {});
    SlotStore store;
    store.root = saves;
    std::string error;
    if (!store.load(error)) return 1;
    cloud.set_slots(store.slots);
    wait_until([&] { return cloud.view().signed_in; }, 30);
    for (const auto& s : store.slots) {
        if (s.mode != Mode::Randomlocke || !fs::exists(store.folder(s) / "save.bin")) continue;
        cloud.link(s.id);
        idle(cloud, 600);
        std::cout << s.id << ": " << cloud.view().message << '\n';
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--live") return live();
    if (argc == 5 && std::string(argv[1]) == "--demo") return demo(fs::u8path(argv[2]), fs::u8path(argv[3]), argv[4]);
    return local();
}
