// Conexión de la UI de Sol con las partidas reales y el randomizador de Blanco 2 / Negro 2.
// No cambia el diseño: solo estados, validaciones y trabajos en segundo plano.
#include "pokemon_view.h"

#include <fstream>
#include <thread>

namespace wl {
using namespace pokemon;
namespace fs = std::filesystem;

namespace {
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
    if (mock_active()) return true;
    if (!catalog || catalog->game_code.empty()) return false;
    // Level Caps y Nuzlocke: solo el modo informativo/manual (valor 0) tiene efecto real.
    if (option == Option::LevelCap || option == Option::Nuzlocke) return false;
    return catalog->supported.count(option) != 0;
}

void PokemonUi::View::sanitize_random() {
    if (mock_active() || !catalog) return;
    for (const auto& f : fields)
        if (!option_available(f.option) && f.option != Option::LevelCap && f.option != Option::Nuzlocke) random[f.option] = 0;
    random[Option::LevelCap] = 0;
    random[Option::Nuzlocke] = 0;
    random.expansion = false;
    random.algorithm = rand::gen5_algorithm;
    random.catalog = catalog->hash;
    random.rom_revision = catalog->game_code;
}

void PokemonUi::View::start_catalog() {
    if (mock_active() || !port || !capabilities().random) return;
    if (catalog && catalog_job && catalog_job->edition == game().id) return;
    if (catalog_job && !catalog_job->done) return;
    const auto rom = port->rom_image(game().id);
    catalog.reset();
    if (!rom) return;
    auto job = std::make_shared<RandomJob>();
    job->edition = game().id;
    catalog_job = job;
    std::thread([job, path = *rom] {
        rand::NdsRom image;
        std::string error;
        rand::Gen5Catalog c;
        const bool ok = image.open(path, error) && rand::load_gen5_catalog(image, c, error);
        std::lock_guard lock(job->m);
        job->catalog = std::move(c);
        job->error = error;
        job->ok = ok;
        job->done = true;
    }).detach();
}

void PokemonUi::View::start_random_slot() {
    if (!port || !capabilities().random || !catalog || (random_job && !random_job->done)) return;
    const auto rom = port->rom_image(game().id);
    if (!rom) { notice = "Instala la edición antes de crear una Randomlocke."; return; }
    sanitize_random();
    const auto errors = validate(random);
    if (!errors.empty()) { notice = errors.front(); return; }
    auto job = std::make_shared<RandomJob>();
    job->edition = game().id;
    job->catalog = *catalog;
    SaveSlot slot{store.new_id("random"), game().id, new_name.data(), "", Mode::Randomlocke, SlotState::Active, new_icon, new_color, 0, 0, {}};
    if (slot.name.empty()) slot.name = "Randomlocke";
    slot.config_json = export_random(random, true);
    job->slot = slot;
    random_job = job;
    notice = "Generando la partida aleatoria…";
    const auto folder = store.folder(slot);
    std::thread([job, path = *rom, config = random, folder] {
        rand::NdsRom image;
        std::string error;
        rand::Gen5Result result;
        bool ok = image.open(path, error) && rand::randomize_gen5(image, job->catalog, config, result, error);
        if (ok) {
            // Staging y publicación atómica: la carpeta solo aparece completa y verificada.
            std::error_code ec;
            auto staging = folder;
            staging += ".tmp";
            fs::remove_all(staging, ec);
            fs::create_directories(staging / "random", ec);
            ok = !ec && write_file(staging / "random" / "run.g5rp", result.patch.data(), result.patch.size()) &&
                 write_file(staging / "random" / "run.json", result.manifest.data(), result.manifest.size());
            if (ok && fs::exists(folder, ec)) ok = false, error = "Ya existe una carpeta con ese identificador.";
            if (ok) { fs::rename(staging, folder, ec); ok = !ec; }
            if (!ok) { fs::remove_all(staging, ec); if (error.empty()) error = "No se pudo escribir la partida en el disco."; }
        }
        std::lock_guard lock(job->m);
        job->result = std::move(result);
        job->error = error;
        job->ok = ok;
        job->done = true;
    }).detach();
}

void PokemonUi::View::tick_random() {
    if (catalog_job) {
        std::lock_guard lock(catalog_job->m);
        if (catalog_job->done && !catalog) {
            if (catalog_job->ok && catalog_job->edition == game().id) { catalog = catalog_job->catalog; sanitize_random(); }
            else if (!catalog_job->ok) notice = "Catálogo no disponible: " + catalog_job->error;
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
                go(Screen::Saves);
            }
        }
    }
    persist_slots();
}

}  // namespace wl
