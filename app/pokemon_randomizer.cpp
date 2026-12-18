// Conexión de la UI de Sol con las partidas reales y el randomizador de Blanco 2 / Negro 2.
// No cambia el diseño: solo estados, validaciones y trabajos en segundo plano.
#include "pokemon_view.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"

#include <SDL3/SDL_events.h>

#include <fstream>
#include <thread>

namespace wl {
using namespace pokemon;
namespace fs = std::filesystem;

namespace {
void wake_randomizer() {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}

std::string signature(const std::vector<SaveSlot>& slots) {
    std::string s;
    for (const auto& x : slots)
        s += x.id + '|' + x.edition + '|' + x.name + '|' + std::to_string(static_cast<int>(x.state)) + '|' + (x.pinned ? "1" : "0") + '\n';
    return s;
}
bool write_file(const fs::path& path, const void* data, std::size_t size) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    return static_cast<bool>(out.flush());
}
}  // namespace

void PokemonUi::View::persist_slots() {
    if (!real_slots || mock_active()) return;
    static std::string last;
    const auto now = signature(slots);
    if (now == last && signature(store.slots) == now) return;
    store.slots = slots;
    std::string error;
    if (store.save(error)) last = now;
    else notice = error;
}

bool PokemonUi::View::option_available(Option option) const {
    if (option == Option::WonderTradePcBoxes && (!catalog ||
        (catalog->game_code != "IRDS" && catalog->game_code != "IRES") ||
        !capabilities().supports_wonder_trade_pc_boxes())) return false;
    if (mock_active()) return true;
    if (!catalog || catalog->game_code.empty()) return false;
    // Level Caps y Nuzlocke: solo el modo informativo/manual (valor 0) tiene efecto real.
    if (option == Option::LevelCap || option == Option::Nuzlocke) return false;
    // Los encuentros dinámicos los sortea el runtime: hace falta un Gen5 que los admita.
    if (option == Option::WildDynamic && capabilities().dynamic_encounters < 1) return false;
    // Los intercambios prodigiosos los sortea el runtime: hace falta un Gen5 que los admita.
    if (option == Option::WonderTrades && capabilities().wonder_trade < 1) return false;
    // La lista de MT está en el ARM9: el parche necesita un Gen5 con rangos del ARM9 (romPatch 3).
    if ((option == Option::TmMoves || option == Option::TmKeepField || option == Option::TmGoodDamaging ||
         option == Option::TmNoGameBreaking) && capabilities().rom_patch < 3)
        return false;
    return catalog->supported.count(option) != 0;
}

const char* PokemonUi::View::value_conflict(Option option, int value) const {
    // Los encuentros dinámicos sortean cada salvaje en el momento: no hay tabla fija que repartir por hueco o zona.
    if (random[Option::WildDynamic] &&
        ((option == Option::Wild && value >= 3) || (option == Option::WildRestriction && value >= 2)))
        return "no se combina con los encuentros dinámicos";
    return nullptr;
}

bool PokemonUi::View::value_available(Option option, int value) const {
    if (value_conflict(option, value)) return false;
    if (mock_active() || !catalog) return true;
    const auto found = catalog->unsupported_values.find(option);
    return found == catalog->unsupported_values.end() || !found->second.count(value);
}

void PokemonUi::View::sanitize_random() {
    if (mock_active() || !catalog) return;
    for (const auto& f : fields) {
        if (!option_available(f.option) && f.option != Option::LevelCap && f.option != Option::Nuzlocke) random[f.option] = 0;
        if (!value_available(f.option, random[f.option])) random[f.option] = value_available(f.option, f.initial) ? f.initial : 0;
    }
    random[Option::LevelCap] = 0;
    random[Option::Nuzlocke] = 0;
    // La expansión solo si el runtime la admite y está preparada para esta edición.
    random.expansion = random.expansion && capabilities().expansion;
    random.algorithm = rand::gen5_algorithm_for(random);
    random.catalog = catalog->hash;
    const auto& rom = installs[edition_index].rom;
    random.rom_revision = rom ? rom->code + "-" + std::to_string(rom->revision) + "-" + rom->crc32 : catalog->game_code;
}

RandomConfig PokemonUi::View::seed_config() const {
    auto settings = random;
    if (settings.expansion && settings.items_sha256.empty() && catalog)
        settings.items_sha256 = catalog->items_sha256;
    return settings;
}

namespace {
std::string catalog_key(const std::string& crc, const std::optional<fs::path>& expansion) {
    return expansion ? crc + '|' + expansion->u8string() : crc;
}

// Superpone la expansión preparada (si la hay) antes de leer o generar: catálogo y parche la incluyen.
bool open_rom(rand::NdsRom& image, const fs::path& rom, const std::optional<fs::path>& expansion, std::string& error) {
    if (!image.open(rom, error)) return false;
    if (!expansion) return true;
    std::ifstream in(*expansion, std::ios::binary);
    const rand::Bytes patch((std::istreambuf_iterator<char>(in)), {});
    if (is_boundless_generation(expansion->parent_path().filename().u8string()) &&
        !rand::verify_boundless_generation(*expansion, patch)) {
        error = "El conjunto activo de Boundless está dañado. Vuelve a importarlo antes de crear una Randomlocke.";
        return false;
    }
    return image.apply_patch(patch, error);
}
}  // namespace

void PokemonUi::View::start_catalog() {
    if (mock_active() || !port || !capabilities().random) return;
    const auto& identity = installs[edition_index].rom;
    if (!identity || identity->crc32.empty()) { catalog.reset(); return; }
    const auto expansion = random.expansion ? port->expansion_patch(game().id) : std::nullopt;
    const std::string key = catalog_key(identity->crc32, expansion);
    if (catalog && catalog_job && catalog_job->edition == game().id && catalog_job->rom_crc == key) return;
    if (catalog_job && !catalog_job->done) return;
    const auto rom = port->rom_image(game().id);
    catalog.reset();
    if (!rom) return;
    auto job = std::make_shared<RandomJob>();
    job->edition = game().id;
    job->rom_crc = key;
    catalog_job = job;
    std::thread([job, path = *rom, expansion] {
        rand::NdsRom image;
        std::string error;
        rand::Gen5Catalog c;
        const bool ok = open_rom(image, path, expansion, error) && rand::load_gen5_catalog(image, c, error);
        if (ok && expansion) {
            auto items = *expansion;
            items += ".objetos";
            std::ifstream in(items, std::ios::binary);
            const std::string table((std::istreambuf_iterator<char>(in)), {});
            if (item_table_minimum_capacity(table) != 0) c.items_sha256 = rand::sha256_hex(table);
        }
        {
            std::lock_guard lock(job->m);
            job->catalog = std::move(c);
            job->error = error;
            job->ok = ok;
            job->done = true;
        }
        wake_randomizer();
    }).detach();
}

void PokemonUi::View::start_random_slot() {
    if (!port || !capabilities().random || !catalog || (random_job && !random_job->done)) return;
    const auto rom = port->rom_image(game().id);
    const auto& identity = installs[edition_index].rom;
    sanitize_random();
    if (random.expansion) {
        std::lock_guard lock(boundless->mutex);
        if (boundless->pending_pick || boundless->picked || boundless->running) {
            notice = "Espera a que termine la preparación de Boundless.";
            return;
        }
    }
    const auto expansion = random.expansion ? port->expansion_patch(game().id) : std::nullopt;
    if (!rom || !identity || identity->crc32.size() != 8 || !catalog_job || catalog_job->edition != game().id ||
        catalog_job->rom_crc != catalog_key(identity->crc32, expansion)) {
        notice = "Verifica la instalación de la edición antes de crear una Randomlocke.";
        return;
    }
    auto config = seed_config();
    if (!capabilities().supports_wonder_trade_pc_boxes()) config[Option::WonderTradePcBoxes] = 0;
    const auto errors = validate(config);
    if (!errors.empty()) { notice = errors.front(); return; }
    if (!config.items_sha256.empty() && config.items_sha256 != catalog->items_sha256) {
        notice = "La semilla pertenece a otro catálogo de objetos. Usa el paquete con el que se generó.";
        return;
    }
    auto job = std::make_shared<RandomJob>();
    job->edition = game().id;
    job->catalog = *catalog;
    SaveSlot slot{store.new_id("random"), game().id, new_name.data(), "", Mode::Randomlocke, SlotState::Active, new_icon, new_color, 0, 0, {}};
    if (slot.name.empty()) slot.name = "Randomlocke";
    slot.config_json = export_random(config, true);
    job->slot = slot;
    random_job = job;
    notice = "Generando la partida aleatoria…";
    const auto folder = store.folder(slot);
    std::thread([job, path = *rom, config = std::move(config), crc = identity->crc32, folder, expansion] {
        rand::NdsRom image;
        std::string error;
        rand::Gen5Result result;
        bool ok = open_rom(image, path, expansion, error);
        // Paletas de iconos de la expansión (GEN5_ICON_PALETTES): se copian a la partida junto al parche.
        // También se conserva la tabla de habilidades que se usó para generar la partida.
        std::string palettes, abilities, items;
        if (ok && expansion) {
            const auto read_side = [&](const char* suffix) {
                auto file = *expansion;
                file += suffix;
                std::ifstream in(file, std::ios::binary);
                return std::string(std::istreambuf_iterator<char>(in), {});
            };
            palettes = read_side(".paletas");
            abilities = read_side(".habilidades");
            items = read_side(".objetos");
            const auto unreadable = [&](const char* suffix, const std::string& data) {
                auto file = *expansion;
                file += suffix;
                std::error_code ec;
                return data.empty() && (fs::exists(file, ec) || ec);
            };
            if (unreadable(".habilidades", abilities) || unreadable(".objetos", items) ||
                unreadable(".paletas", palettes)) {
                error = "No se pudo leer una tabla de habilidades, objetos o paletas de la expansión.";
                ok = false;
            }
        }
        if (ok) {
            const rand::Bytes item_table(items.begin(), items.end());
            const rand::Bytes ability_table(abilities.begin(), abilities.end());
            const rand::Bytes palette_table(palettes.begin(), palettes.end());
            ok = rand::randomize_gen5(image, job->catalog, config, result, error, crc, item_table, ability_table, palette_table);
        }
        if (ok) {
            // Staging y publicación atómica: la carpeta solo aparece completa y verificada.
            std::error_code ec;
            auto staging = folder;
            staging += ".tmp";
            fs::create_directories(folder.parent_path(), ec);
            const bool owns_staging = !ec && fs::create_directory(staging, ec);
            const auto payload = staging / "random";
            ok = owns_staging && !ec && fs::create_directory(payload, ec) &&
                 write_file(payload / "run.g5rp", result.patch.data(), result.patch.size()) &&
                 write_file(payload / "run.json", result.manifest.data(), result.manifest.size()) &&
                 (palettes.empty() || write_file(payload / "iconos.bin", reinterpret_cast<const std::uint8_t*>(palettes.data()), palettes.size())) &&
                 (abilities.empty() || write_file(payload / "habilidades.bin", reinterpret_cast<const std::uint8_t*>(abilities.data()), abilities.size())) &&
                 (items.empty() || write_file(payload / "objetos.bin", reinterpret_cast<const std::uint8_t*>(items.data()), items.size())) &&
                 (result.encounters.empty() || write_file(payload / "encuentros.bin", result.encounters.data(), result.encounters.size())) &&
                 (result.extras.empty() || write_file(payload / "extras.bin", result.extras.data(), result.extras.size())) &&
                 (result.wonder.empty() || write_file(payload / "intercambios.bin", result.wonder.data(), result.wonder.size()));
            if (ok && (fs::exists(folder, ec) || ec)) {
                ok = false;
                error = "No se pudo reservar el identificador de esta partida.";
            }
            if (ok) { fs::rename(staging, folder, ec); ok = !ec; }
            if (!ok) {
                if (owns_staging) {
                    fs::remove(payload / "run.g5rp", ec);
                    fs::remove(payload / "run.json", ec);
                    fs::remove(payload / "iconos.bin", ec);
                    fs::remove(payload / "habilidades.bin", ec);
                    fs::remove(payload / "objetos.bin", ec);
                    fs::remove(payload / "encuentros.bin", ec);
                    fs::remove(payload / "extras.bin", ec);
                    fs::remove(payload / "intercambios.bin", ec);
                    fs::remove(payload, ec);
                    fs::remove(staging, ec);
                }
                if (error.empty()) error = "No se pudo escribir la partida en el disco.";
            }
        }
        {
            std::lock_guard lock(job->m);
            job->result = std::move(result);
            job->error = error;
            job->ok = ok;
            job->done = true;
        }
        wake_randomizer();
    }).detach();
}

void PokemonUi::View::tick_random() {
    if (catalog_job) {
        std::lock_guard lock(catalog_job->m);
        if (catalog_job->done && !catalog) {
            const auto& identity = installs[edition_index].rom;
            if (catalog_job->edition == game().id && identity && catalog_job->rom_crc.rfind(identity->crc32, 0) == 0) {
                if (catalog_job->ok) {
                    catalog = catalog_job->catalog;
                    sanitize_random();
                    settle_until = ImGui::GetTime() + 0.10;
                }
                else notice = "Catálogo no disponible: " + catalog_job->error;
            }
        }
    }
    if (auto job = random_job) {
        std::lock_guard lock(job->m);
        if (job->done) {
            random_job.reset();
            if (!job->ok) notice = "No se pudo crear la Randomlocke: " + job->error;
            else {
                auto slot = job->slot;
                if (!can_activate(slots, slot)) {
                    slot.state = SlotState::Inactive;
                    notice = "Partida aleatoria creada como inactiva: ya hay una Randomlocke activa en esta edición.";
                } else {
                    last_slot = slot.id;
                    notice = "Partida aleatoria creada. " + std::to_string(job->result.summary.size()) + " categorías aplicadas.";
                }
                slot_id = slot.id;
                save_filter = static_cast<int>(slot.state);
                slots.push_back(std::move(slot));
                const auto result_notice = std::move(notice);
                go(Screen::Saves);
                notice = result_notice;
            }
        }
    }
    persist_slots();
}

}  // namespace wl
