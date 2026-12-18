// Migraciones de partidas Randomlocke antes de jugar. Hoy solo una: «Mejores movimientos» v1 → v2 en las partidas
// wl-rand-gen5-10 que tenían la opción activada (MIGRACION_MOVIMIENTOS_ENTRENADORES.md).
//
// Solo cambia los movimientos de los Pokémon de los entrenadores dentro de run.g5rp. No lee ni escribe el
// guardado (su SHA-256 se comprueba antes y después igualmente). Pasos: copia de seguridad, migración en memoria
// con verificación de integridad, archivos «.nuevo», nueva verificación desde el disco y, por último, dos
// renombrados (primero run.json, luego run.g5rp). Si algo se interrumpe, la siguiente apertura termina o deshace
// el cambio a medias; nunca queda una partida mezclada.
#include "wl/pokemon/rand/run_migration.h"

#include "wl/mods/json.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/model.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>

namespace wl {
namespace fs = std::filesystem;
namespace rand = pokemon::rand;

namespace {

bool read_all(const fs::path& path, rand::Bytes& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), {});
    return static_cast<bool>(in) || in.eof();
}

bool write_all(const fs::path& path, const void* data, std::size_t size) {
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size)) || !out.flush()) return false;
    }
    std::error_code ec;
    return fs::file_size(path, ec) == size && !ec;
}

std::string sha_file(const fs::path& path) {
    rand::Bytes bytes;
    if (!read_all(path, bytes)) return {};
    return rand::sha256_hex(bytes.data(), bytes.size());
}

void log_line(const fs::path& dir, const std::string& text) {
    std::ofstream(dir / "migraciones.log", std::ios::binary | std::ios::app) << text << '\n';
}

// Recuperación de una reparación interrumpida entre renombrados: run.json manda (como en la migración).
void recover_story_repair(const fs::path& dir, const mods::Json& manifest) {
    std::error_code ec;
    for (const auto& [name, key] : {std::pair{"run.g5rp", "patchSha256"}, std::pair{"objetos.bin", "itemsSha256"}, std::pair{"encuentros.bin", "encountersSha256"}}) {
        const auto pending = dir / (std::string(name) + ".nuevo");
        if (!fs::exists(pending, ec)) continue;
        if (manifest[key].str() == sha_file(pending)) {
            fs::rename(pending, dir / name, ec);
            log_line(dir, std::string("recuperación: se completó ") + name);
        } else {
            fs::remove(pending, ec);
        }
    }
}

// Reparte las descripciones de movimientos y habilidades nuevos en run.g5rp (rand::fit_descriptions). Si algo falla,
// la partida sigue igual y se vuelve a intentar en la siguiente apertura.
void fit_run_descriptions(const fs::path& dir, const fs::path& rom, mods::Json& manifest, rand::Bytes& text) {
    std::error_code ec;
    const auto patch_file = dir / "run.g5rp", json_file = dir / "run.json";
    const auto new_patch = dir / "run.g5rp.nuevo", new_json = dir / "run.json.nuevo";
    const auto skip = [&](const std::string& why) { log_line(dir, "descripciones no ajustadas: " + why); };
    rand::Bytes before;
    std::string error;
    if (!read_all(patch_file, before)) return skip("no se pudo leer el parche.");
    const auto before_sha = rand::sha256_hex(before.data(), before.size());
    if (before_sha != manifest["patchSha256"].str()) return;  // el lanzador avisa del parche dañado
    rand::NdsRom installed;
    if (!installed.open(rom, error) || !installed.apply_patch(before, error)) return skip(error);
    const auto text_id = installed.file_id("a/0/0/2");
    rand::Bytes raw;
    rand::Narc narc;
    if (!text_id || !installed.read_file(*text_id, raw) || !narc.parse(raw)) return skip("no se pudieron leer los textos.");
    const auto original_files = narc.files;
    const int changed = rand::fit_descriptions(narc.files);
    // Solo cambia el manifiesto en memoria si se escribió en el disco.
    const auto write_manifest = [&](mods::Json updated) {
        updated.set("descriptionsFit", 1);
        const auto json = updated.pretty();
        if (!write_all(new_json, json.data(), json.size())) { fs::remove(new_json, ec); return false; }
        fs::rename(new_json, json_file, ec);
        if (ec) { fs::remove(new_json, ec); return false; }
        manifest = std::move(updated);
        text.assign(json.begin(), json.end());
        return true;
    };
    if (changed == 0) {
        if (write_manifest(manifest)) log_line(dir, "descripciones: ya cabían, sin cambios.");
        return;
    }
    for (std::size_t i = 0; i < narc.files.size(); ++i)
        if (i != 375 && i != 402 && narc.files[i] != original_files[i]) return skip("cambió otro banco de textos.");
    rand::RomPatch output(installed);
    if (!output.replace_file(*text_id, narc.build(), error)) return skip(error);
    const auto patch = output.serialize();

    // Verificación: con el parche nuevo solo cambia a/0/0/2 y el código queda igual.
    rand::NdsRom fitted;
    if (!fitted.open(rom, error) || !fitted.apply_patch(patch, error)) return skip(error);
    if (fitted.file_count() != installed.file_count()) return skip("cambió el número de archivos.");
    for (std::size_t id = 0; id < installed.file_count(); ++id) {
        rand::Bytes x, y;
        installed.read_file(static_cast<std::uint16_t>(id), x);
        fitted.read_file(static_cast<std::uint16_t>(id), y);
        if (id == *text_id) {
            rand::Narc check;
            if (!check.parse(y) || check.files != narc.files) return skip("los textos nuevos no se verificaron.");
        } else if (x != y) {
            return skip("la verificación encontró otro archivo distinto (" + std::to_string(id) + ").");
        }
    }
    for (const auto& [at, data] : installed.overlay())
        if (at & rand::RomPatch::kArm9Range) {
            const auto it = fitted.overlay().find(at);
            if (it == fitted.overlay().end() || it->second != data) return skip("cambió un rango de código.");
        }

    const auto backup = dir / "respaldo-descripciones";
    if (!fs::exists(backup / "run.json", ec)) {
        fs::create_directories(backup, ec);
        if (ec || !write_all(backup / "run.g5rp", before.data(), before.size()) ||
            sha_file(backup / "run.g5rp") != before_sha || !write_all(backup / "run.json", text.data(), text.size()))
            return skip("no se pudo crear la copia de seguridad.");
    }
    const auto after_sha = rand::sha256_hex(patch.data(), patch.size());
    if (!write_all(new_patch, patch.data(), patch.size()) || sha_file(new_patch) != after_sha) {
        fs::remove(new_patch, ec);
        return skip("no se pudo escribir el parche nuevo.");
    }
    auto updated = manifest;
    updated.set("descriptionsOriginalPatchSha256", before_sha);
    updated.set("patchSha256", after_sha);
    // run.json primero: si se corta antes del segundo renombrado, la recuperación de arriba lo termina.
    if (!write_manifest(std::move(updated))) {
        fs::remove(new_patch, ec);
        return skip("no se pudo activar la versión nueva.");
    }
    fs::rename(new_patch, patch_file, ec);
    log_line(dir, "descripciones ajustadas (" + std::to_string(changed) + "): " + before_sha + " -> " + after_sha +
                      (ec ? ". Renombrado pendiente." : "."));
}

}  // namespace

std::string story_items_problem(const fs::path& dir) {
    rand::Bytes items;
    if (!read_all(dir / "objetos.bin", items)) return {};
    return rand::story_item_collision_message(items);
}

bool repair_story_items(const fs::path& dir, const fs::path& rom, std::string& message) {
    std::error_code ec;
    const auto patch_file = dir / "run.g5rp", json_file = dir / "run.json", items_file = dir / "objetos.bin";
    rand::Bytes text, before, items;
    mods::Json manifest;
    std::string error;
    const auto fail = [&](const std::string& why) {
        message = "No se reparó la partida: " + why + " La partida se conserva sin cambios.";
        log_line(dir, "reparación de objetos de la historia no aplicada: " + why);
        return false;
    };
    if (!read_all(json_file, text) ||
        !mods::parse_json(std::string(text.begin(), text.end()), manifest, error, {256 * 1024, 6, 128 * 1024, 4096}))
        return fail("no se pudo leer run.json.");
    recover_story_repair(dir, manifest);
    if (!read_all(patch_file, before) || !read_all(items_file, items)) return fail("faltan el parche o la tabla de objetos.");
    const auto before_sha = rand::sha256_hex(before.data(), before.size());
    const auto items_sha = rand::sha256_hex(items.data(), items.size());
    if (before_sha != manifest["patchSha256"].str() || items_sha != manifest["itemsSha256"].str())
        return fail("el parche o la tabla de objetos no coinciden con su huella.");
    if (rand::story_item_collisions(items).empty()) {
        message = "Esta partida ya tiene los objetos de la historia en su sitio.";
        return true;
    }
    const auto space = fs::space(dir, ec);
    if (!ec && space.available < before.size() * 3 + 16 * 1024 * 1024) return fail("no hay espacio libre suficiente.");

    rand::NdsRom original, installed;
    if (!original.open(rom, error) || !installed.open(rom, error) || !installed.apply_patch(before, error)) return fail(error);
    rand::Bytes patch, new_items;
    if (!rand::relocate_story_item_stones(installed, original, items, patch, new_items, error)) return fail(error);
    if (!rand::story_item_collisions(new_items).empty()) return fail("quedaron objetos de la historia sin corregir.");

    // Integridad: el resto de archivos y los rangos de código (ARM9) quedan igual.
    rand::NdsRom repaired;
    if (!repaired.open(rom, error) || !repaired.apply_patch(patch, error)) return fail(error);
    if (repaired.file_count() != installed.file_count()) return fail("cambió el número de archivos.");
    std::vector<std::size_t> allowed;
    for (const char* path : {"a/0/2/4", "a/0/0/2", "a/2/2/8", "a/2/8/2", "a/0/2/5"})
        if (const auto id = installed.file_id(path)) allowed.push_back(*id);
    for (std::size_t id = 0; id < installed.file_count(); ++id) {
        if (std::find(allowed.begin(), allowed.end(), id) != allowed.end()) continue;
        rand::Bytes x, y;
        installed.read_file(static_cast<std::uint16_t>(id), x);
        repaired.read_file(static_cast<std::uint16_t>(id), y);
        if (x != y) return fail("la verificación encontró otro archivo distinto (" + std::to_string(id) + ").");
    }
    for (const auto& [at, data] : installed.overlay())
        if (at & rand::RomPatch::kArm9Range) {
            const auto it = repaired.overlay().find(at);
            if (it == repaired.overlay().end() || it->second != data) return fail("cambió un rango de código.");
        }

    // Copia de seguridad (una vez), «.nuevo», manifiesto y renombrados: run.json primero.
    const auto backup = dir / "respaldo-objetos-historia";
    if (!fs::exists(backup / "run.json", ec)) {
        fs::create_directories(backup, ec);
        if (ec || !write_all(backup / "run.g5rp", before.data(), before.size()) ||
            !write_all(backup / "objetos.bin", items.data(), items.size()) ||
            !write_all(backup / "run.json", text.data(), text.size()) || sha_file(backup / "run.g5rp") != before_sha)
            return fail("no se pudo crear la copia de seguridad.");
    }
    const auto new_patch = dir / "run.g5rp.nuevo", new_items_file = dir / "objetos.bin.nuevo", new_json = dir / "run.json.nuevo";
    const auto patch_sha = rand::sha256_hex(patch.data(), patch.size());
    const auto table_sha = rand::sha256_hex(new_items.data(), new_items.size());
    manifest.set("patchSha256", patch_sha);
    manifest.set("itemsSha256", table_sha);
    manifest.set("storyItemsRepair", 1);
    manifest.set("storyItemsOriginalPatchSha256", before_sha);
    const auto json = manifest.pretty();
    const auto cleanup = [&] { for (const auto& f : {new_patch, new_items_file, new_json}) fs::remove(f, ec); };
    if (!write_all(new_patch, patch.data(), patch.size()) || !write_all(new_items_file, new_items.data(), new_items.size()) ||
        !write_all(new_json, json.data(), json.size()) || sha_file(new_patch) != patch_sha || sha_file(new_items_file) != table_sha) {
        cleanup();
        return fail("no se pudo escribir la versión reparada.");
    }
    const auto save_file = fs::absolute(dir, ec).parent_path() / "save.bin";
    const auto save_before = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    fs::rename(new_json, json_file, ec);
    if (ec) {
        cleanup();
        return fail("no se pudo activar la versión reparada.");
    }
    fs::rename(new_items_file, items_file, ec);
    if (!ec) fs::rename(new_patch, patch_file, ec);
    if (ec) {
        message = "La reparación quedó a medias. Vuelve a pulsar «Continuar partida» para terminarla.";
        return false;
    }
    const auto save_after = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    log_line(dir, "reparación de objetos de la historia: " + before_sha + " -> " + patch_sha + ". Guardado " +
                      (save_before == save_after ? "idéntico." : "DISTINTO."));
    message = "Partida reparada: los objetos de la historia (Mapa…) vuelven a su sitio. Copia anterior en "
              "random/respaldo-objetos-historia.";
    return true;
}

// ---------------------------------------------------------------------------------------------------------------
// Dificultad por medallas en una partida YA CREADA (botón «Aplicar parche de dificultad y progresión de random»).
//
// No se reescribe la partida entera: se genera dos veces (la configuración que tenía y la misma con la opción) y solo
// se sustituyen en run.g5rp los archivos que difieren entre ambas (encuentros salvajes y equipos de entrenadores), tras
// comprobar que en la partida esos archivos son exactamente los de la primera generación. Si no coinciden (otra
// versión de la expansión, una partida modificada a mano o creada con otro algoritmo) no se toca nada. El guardado
// no se lee ni se escribe: se comprueba su huella antes y después.
// ---------------------------------------------------------------------------------------------------------------
namespace {
bool read_run_manifest(const fs::path& dir, mods::Json& manifest, rand::Bytes& text) {
    std::string error;
    return read_all(dir / "run.json", text) &&
           mods::parse_json(std::string(text.begin(), text.end()), manifest, error, {256 * 1024, 6, 128 * 1024, 4096});
}

}  // namespace

bool badge_patch_needed(const fs::path& dir) {
    mods::Json manifest;
    rand::Bytes text;
    std::string error;
    if (!read_run_manifest(dir, manifest, text) || manifest["kind"].str() != "wii-launcher.pokemon.randomrun") return false;
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return false;
    const std::string algorithm = manifest["algorithm"].str();
    // Sin la opción, o con la versión anterior (12: segundas etapas dominaban desde la 5.ª medalla y no había nivel mínimo).
    return algorithm.rfind("wl-rand-gen5-", 0) == 0 && algorithm != rand::gen5_badge_algorithm;
}

bool apply_badge_patch(const fs::path& dir, const fs::path& rom, const std::optional<fs::path>& expansion, std::string& message) {
    std::error_code ec;
    const auto patch_file = dir / "run.g5rp", json_file = dir / "run.json", encounters_file = dir / "encuentros.bin";
    const auto fail = [&](const std::string& why) {
        message = "No se aplicó el parche de dificultad: " + why + " La partida se conserva sin cambios.";
        log_line(dir, "parche de dificultad no aplicado: " + why);
        return false;
    };
    mods::Json manifest;
    rand::Bytes text, run_patch;
    std::string error;
    if (!read_run_manifest(dir, manifest, text)) return fail("no se pudo leer run.json.");
    for (const auto* leftover : {"run.g5rp.nuevo", "run.json.nuevo", "encuentros.bin.nuevo"}) {
        if (!fs::exists(dir / leftover, ec)) continue;
        // Una actualización anterior quedó a medias: la termina o la descarta la recuperación de «Continuar partida».
        return fail("hay una actualización anterior sin terminar. Pulsa «Continuar partida» para terminarla.");
    }
    if (!read_all(patch_file, run_patch)) return fail("no se pudo leer el parche de la partida.");
    const auto run_sha = rand::sha256_hex(run_patch.data(), run_patch.size());
    if (run_sha != manifest["patchSha256"].str()) return fail("el parche de la partida no coincide con su huella.");
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return fail("la configuración de la partida no es válida.");
    if (config[pokemon::Option::BadgeScaling] && manifest["algorithm"].str() == rand::gen5_badge_algorithm) {
        message = "Esta partida ya tiene el parche de dificultad.";
        return true;
    }
    const auto space = fs::space(dir, ec);
    if (!ec && space.available < run_patch.size() * 3 + 16 * 1024 * 1024) return fail("no hay espacio libre suficiente.");

    // Base de la regeneración: la ROM original y, si la partida usa la expansión, una generación de ella (la instalada
    // y, si falla, las otras de la caché). Las tablas de objetos, habilidades e iconos son las que la partida guardó al
    // crearse, así que no importa qué expansión haya ahora ni con cuál se creó. Las especies nuevas que la partida no
    // tiene (la expansión instalada puede ser más grande) se dejan fuera. Se genera dos veces (con y sin la opción) y
    // solo se cambian en run.g5rp las entradas que difieren entre ambas.
    std::vector<std::optional<fs::path>> candidates;
    if (config.expansion) {
        if (expansion) {
            candidates.push_back(*expansion);
            std::error_code walk;
            for (const auto& entry : fs::directory_iterator(expansion->parent_path().parent_path(), walk)) {
                const auto other = entry.path() / "expansion.g5rp";
                if (entry.is_directory(walk) && other != *expansion && fs::is_regular_file(other, walk)) candidates.push_back(other);
            }
        }
        if (candidates.empty()) return fail("falta la expansión: instálala desde el launcher.");
    } else {
        candidates.emplace_back(std::nullopt);
    }
    rand::Bytes saved_items, saved_abilities, saved_palettes;
    if (config.expansion) {
        if (!read_all(dir / "objetos.bin", saved_items) || !read_all(dir / "habilidades.bin", saved_abilities) ||
            !read_all(dir / "iconos.bin", saved_palettes) || saved_items.empty())
            return fail("faltan las tablas de la expansión guardadas en la partida.");
    }
    const std::string crc = manifest["romCrc32"].str();
    const int species_limit = static_cast<int>(manifest["speciesLimit"].num());
    // El catálogo de objetos fijado en la configuración puede ser el de un paquete anterior (o el de antes de reparar
    // la partida): se genera sin esa huella y se conserva en lo que queda anotado.
    auto plain = config;
    plain[pokemon::Option::BadgeScaling] = 0;  // la comparación es siempre «sin la opción» frente a «con la opción»
    plain.algorithm = rand::gen5_algorithm_for(plain);
    plain.items_sha256.clear();
    auto upgraded = plain;
    upgraded[pokemon::Option::BadgeScaling] = 1;
    upgraded.algorithm = rand::gen5_algorithm_for(upgraded);
    auto recorded = config;
    recorded[pokemon::Option::BadgeScaling] = 1;
    recorded.algorithm = rand::gen5_algorithm_for(recorded);

    rand::NdsRom image_run;
    if (!image_run.open(rom, error) || !image_run.apply_patch(run_patch, error)) return fail(error);
    rand::Gen5Result before, after;
    std::vector<std::pair<std::uint16_t, rand::Bytes>> replacements;
    std::string last_reason = "no se pudo regenerar la partida.";
    bool generated = false;
    for (const auto& candidate : candidates) {
        std::string why;
        rand::NdsRom base;
        if (!base.open(rom, why)) return fail(why);
        if (candidate) {
            rand::Bytes patch;
            if (!read_all(*candidate, patch) || !base.apply_patch(patch, why)) { last_reason = why.empty() ? "no se pudo leer la expansión." : why; continue; }
        }
        rand::Gen5Catalog catalog;
        if (!rand::load_gen5_catalog(base, catalog, why)) { last_reason = why; continue; }
        if (config.expansion && species_limit > 0) {
            auto& list = catalog.species;
            list.erase(std::remove_if(list.begin(), list.end(), [&](const rand::SpeciesEntry& s) { return s.id > species_limit; }), list.end());
        }
        rand::Gen5Result b, a;
        if (!rand::randomize_gen5(base, catalog, plain, b, why, crc, saved_items, saved_abilities, saved_palettes, true) ||
            !rand::randomize_gen5(base, catalog, upgraded, a, why, crc, saved_items, saved_abilities, saved_palettes, true)) {
            last_reason = why.empty() ? "no se pudo regenerar la partida." : why;
            continue;
        }
        rand::NdsRom ib, ia;
        if (!ib.open(rom, why) || !ia.open(rom, why) || !ib.apply_patch(b.patch, why) || !ia.apply_patch(a.patch, why)) { last_reason = why; continue; }
        if (ib.file_count() != ia.file_count() || ib.file_count() != image_run.file_count()) { last_reason = "cambió el número de archivos."; continue; }
        // Entradas que cambian: dentro de cada NARC afectado solo las que difieren entre las dos generaciones (jefes y
        // encuentros salvajes); el resto de equipos de la partida se queda como está.
        std::vector<std::pair<std::uint16_t, rand::Bytes>> changes;
        bool readable = true;
        for (std::size_t id = 0; id < ib.file_count() && readable; ++id) {
            rand::Bytes x, y, z;
            const auto file = static_cast<std::uint16_t>(id);
            if (!ib.read_file(file, x) || !ia.read_file(file, y) || !image_run.read_file(file, z)) { readable = false; break; }
            if (x == y) continue;
            rand::Narc nx, ny, nz;
            if (nx.parse(x) && ny.parse(y) && nz.parse(z) && nx.files.size() == ny.files.size() && nx.files.size() == nz.files.size()) {
                for (std::size_t i = 0; i < nx.files.size(); ++i)
                    if (nx.files[i] != ny.files[i]) nz.files[i] = ny.files[i];
                changes.emplace_back(file, nz.build());
            } else {
                changes.emplace_back(file, std::move(y));
            }
        }
        if (!readable) { last_reason = "archivo ilegible."; continue; }
        before = std::move(b);
        after = std::move(a);
        replacements = std::move(changes);
        generated = true;
        break;
    }
    if (!generated) return fail(last_reason);
    if (replacements.empty()) return fail("la opción no cambia ningún archivo de esta partida.");
    rand::Bytes encounters_now, extras_now;
    const bool has_encounters = fs::exists(encounters_file, ec);
    if (has_encounters && !read_all(encounters_file, encounters_now)) return fail("no se pudo leer encuentros.bin.");
    if (before.extras != after.extras) return fail("la opción cambió los extras de la partida.");
    const bool new_encounters = has_encounters && before.encounters != after.encounters;


    rand::RomPatch output(image_run);
    for (const auto& [id, data] : replacements)
        if (!output.replace_file(id, data, error)) return fail(error);
    const auto patch = output.serialize();

    // Verificación: con el parche nuevo solo cambian esos archivos y el código (ARM9) queda igual.
    rand::NdsRom final_image;
    if (!final_image.open(rom, error) || !final_image.apply_patch(patch, error)) return fail(error);
    if (final_image.file_count() != image_run.file_count()) return fail("cambió el número de archivos.");
    std::set<std::uint16_t> replaced;
    for (const auto& r : replacements) replaced.insert(r.first);
    for (std::size_t id = 0; id < image_run.file_count(); ++id) {
        rand::Bytes x, y;
        const auto file = static_cast<std::uint16_t>(id);
        image_run.read_file(file, x);
        final_image.read_file(file, y);
        if (replaced.count(file) ? y != std::find_if(replacements.begin(), replacements.end(), [&](const auto& r) { return r.first == file; })->second
                                 : x != y)
            return fail("la verificación encontró un archivo distinto (" + std::to_string(id) + ").");
    }
    for (const auto& [at, data] : image_run.overlay())
        if (at & rand::RomPatch::kArm9Range) {
            const auto it = final_image.overlay().find(at);
            if (it == final_image.overlay().end() || it->second != data) return fail("cambió un rango de código.");
        }

    // Manifiesto: el del generador manda en configuración y algoritmo; el resto de datos de la partida se conservan.
    mods::Json fresh;
    if (!mods::parse_json(after.manifest, fresh, error, {256 * 1024, 6, 128 * 1024, 4096})) return fail("manifiesto nuevo inválido.");
    const auto patch_sha = rand::sha256_hex(patch.data(), patch.size());
    const auto recorded_json = pokemon::export_random(recorded, true);
    manifest.set("algorithm", rand::gen5_algorithm_for(recorded));
    manifest.set("config", recorded_json);
    manifest.set("configSha256", rand::sha256_hex(recorded_json));
    manifest.set("patchSha256", patch_sha);
    manifest.set("badgePatch", 1);
    manifest.set("badgeOriginalPatchSha256", run_sha);
    if (new_encounters) {
        manifest.set("encountersSha256", rand::sha256_hex(after.encounters.data(), after.encounters.size()));
    }
    const auto json = manifest.pretty();

    // Copia de seguridad (una vez), archivos «.nuevo», verificación desde el disco y renombrados: run.json primero.
    const auto backup = dir / "respaldo-dificultad-v1";
    if (!fs::exists(backup / "run.json", ec)) {
        fs::create_directories(backup, ec);
        if (ec || !write_all(backup / "run.g5rp", run_patch.data(), run_patch.size()) ||
            !write_all(backup / "run.json", text.data(), text.size()) ||
            (has_encounters && !write_all(backup / "encuentros.bin", encounters_now.data(), encounters_now.size())) ||
            sha_file(backup / "run.g5rp") != run_sha)
            return fail("no se pudo crear la copia de seguridad.");
    }
    const auto new_patch = dir / "run.g5rp.nuevo", new_json = dir / "run.json.nuevo", new_encounters_file = dir / "encuentros.bin.nuevo";
    const auto cleanup = [&] { for (const auto& f : {new_patch, new_json, new_encounters_file}) fs::remove(f, ec); };
    if (!write_all(new_patch, patch.data(), patch.size()) || !write_all(new_json, json.data(), json.size()) ||
        (new_encounters && !write_all(new_encounters_file, after.encounters.data(), after.encounters.size())) ||
        sha_file(new_patch) != patch_sha) {
        cleanup();
        return fail("no se pudo escribir la versión nueva.");
    }
    const auto save_file = fs::absolute(dir, ec).parent_path() / "save.bin";
    const auto save_before = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    fs::rename(new_json, json_file, ec);
    if (ec) { cleanup(); return fail("no se pudo activar la versión nueva."); }
    if (new_encounters) fs::rename(new_encounters_file, encounters_file, ec);
    if (!ec) fs::rename(new_patch, patch_file, ec);
    if (ec) {
        message = "La actualización quedó a medias. Vuelve a pulsar «Continuar partida» para terminarla.";
        return false;
    }
    const auto save_after = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    log_line(dir, "parche de dificultad por medallas: " + run_sha + " -> " + patch_sha + " (" + std::to_string(replacements.size()) +
                      " archivos). Guardado " + (save_before == save_after ? "idéntico." : "DISTINTO."));
    message = "Parche aplicado: los salvajes dependen de la medalla y los líderes, el Alto Mando y el campeón tienen "
              "seis Pokémon, movimientos y objetos nuevos. Tu guardado no cambia. Copia anterior en random/respaldo-dificultad-v1.";
    return true;
}

bool wonder_patch_needed(const fs::path& dir) {
    mods::Json manifest;
    rand::Bytes text;
    std::string error;
    if (!read_run_manifest(dir, manifest, text) || manifest["kind"].str() != "wii-launcher.pokemon.randomrun") return false;
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return false;
    return manifest["algorithm"].str().rfind("wl-rand-gen5-", 0) == 0 && !config[pokemon::Option::WonderTrades] &&
           !manifest.has("wonderTradeSha256");
}

bool apply_wonder_patch(const fs::path& dir, const fs::path& rom, const std::optional<fs::path>& expansion,
                        std::string& message, bool pc_boxes) {
    std::error_code ec;
    const auto patch_file = dir / "run.g5rp", json_file = dir / "run.json", wonder_file = dir / "intercambios.bin";
    const auto fail = [&](const std::string& why) {
        message = "No se activaron los intercambios prodigiosos: " + why + " La partida se conserva sin cambios.";
        log_line(dir, "intercambios prodigiosos no aplicados: " + why);
        return false;
    };
    mods::Json manifest;
    rand::Bytes text, run_patch;
    std::string error;
    if (!read_run_manifest(dir, manifest, text)) return fail("no se pudo leer run.json.");
    for (const auto* leftover : {"run.g5rp.nuevo", "run.json.nuevo", "intercambios.bin.nuevo"})
        if (fs::exists(dir / leftover, ec)) return fail("hay una actualización anterior sin terminar. Pulsa «Continuar partida» para terminarla.");
    if (!read_all(patch_file, run_patch)) return fail("no se pudo leer el parche de la partida.");
    const auto run_sha = rand::sha256_hex(run_patch.data(), run_patch.size());
    if (run_sha != manifest["patchSha256"].str()) return fail("el parche de la partida no coincide con su huella.");
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return fail("la configuración de la partida no es válida.");
    if (config[pokemon::Option::WonderTrades] && manifest.has("wonderTradeSha256")) {
        message = "Esta partida ya tiene los intercambios prodigiosos.";
        return true;
    }
    const auto space = fs::space(dir, ec);
    if (!ec && space.available < run_patch.size() * 3 + 16 * 1024 * 1024) return fail("no hay espacio libre suficiente.");

    std::vector<std::optional<fs::path>> candidates;
    if (config.expansion) {
        if (expansion) {
            candidates.push_back(*expansion);
            std::error_code walk;
            for (const auto& entry : fs::directory_iterator(expansion->parent_path().parent_path(), walk)) {
                const auto other = entry.path() / "expansion.g5rp";
                if (entry.is_directory(walk) && other != *expansion && fs::is_regular_file(other, walk)) candidates.push_back(other);
            }
        }
        if (candidates.empty()) return fail("falta la expansión: instálala desde el launcher.");
    } else {
        candidates.emplace_back(std::nullopt);
    }
    rand::Bytes saved_items, saved_abilities, saved_palettes;
    if (config.expansion) {
        if (!read_all(dir / "objetos.bin", saved_items) || !read_all(dir / "habilidades.bin", saved_abilities) ||
            !read_all(dir / "iconos.bin", saved_palettes) || saved_items.empty())
            return fail("faltan las tablas de la expansión guardadas en la partida.");
    }
    const std::string crc = manifest["romCrc32"].str();
    const int species_limit = static_cast<int>(manifest["speciesLimit"].num());
    auto plain = config;
    plain[pokemon::Option::WonderTrades] = 0;
    plain[pokemon::Option::WonderTradePcBoxes] = 0;
    plain.items_sha256.clear();
    plain.algorithm = rand::gen5_algorithm_for(plain);
    auto upgraded = plain;
    upgraded[pokemon::Option::WonderTrades] = 1;
    upgraded[pokemon::Option::WonderTradePcBoxes] = pc_boxes;
    upgraded.algorithm = rand::gen5_algorithm_for(upgraded);
    auto recorded = config;
    recorded[pokemon::Option::WonderTrades] = 1;
    recorded[pokemon::Option::WonderTradePcBoxes] = pc_boxes;
    recorded.algorithm = rand::gen5_algorithm_for(recorded);
    if (upgraded.algorithm != plain.algorithm) return fail("la opción cambiaría el algoritmo de la partida.");

    rand::NdsRom image_run;
    if (!image_run.open(rom, error) || !image_run.apply_patch(run_patch, error)) return fail(error);
    rand::Gen5Result before, after;
    std::vector<std::pair<std::uint16_t, rand::Bytes>> replacements;
    std::string last_reason = "no se pudo regenerar la partida.";
    bool generated = false;
    for (const auto& candidate : candidates) {
        std::string why;
        rand::NdsRom base;
        if (!base.open(rom, why)) return fail(why);
        if (candidate) {
            rand::Bytes patch;
            if (!read_all(*candidate, patch) || !base.apply_patch(patch, why)) { last_reason = why.empty() ? "no se pudo leer la expansión." : why; continue; }
        }
        rand::Gen5Catalog catalog;
        if (!rand::load_gen5_catalog(base, catalog, why)) { last_reason = why; continue; }
        if (!catalog.supported.count(pokemon::Option::WonderTrades)) return fail("esta edición no admite los intercambios prodigiosos (solo las españolas).");
        if (config.expansion && species_limit > 0) {
            auto& list = catalog.species;
            list.erase(std::remove_if(list.begin(), list.end(), [&](const rand::SpeciesEntry& s) { return s.id > species_limit; }), list.end());
        }
        rand::Gen5Result b, a;
        if (!rand::randomize_gen5(base, catalog, plain, b, why, crc, saved_items, saved_abilities, saved_palettes, true) ||
            !rand::randomize_gen5(base, catalog, upgraded, a, why, crc, saved_items, saved_abilities, saved_palettes, true)) {
            last_reason = why.empty() ? "no se pudo regenerar la partida." : why;
            continue;
        }
        rand::NdsRom ib, ia;
        if (!ib.open(rom, why) || !ia.open(rom, why) || !ib.apply_patch(b.patch, why) || !ia.apply_patch(a.patch, why)) { last_reason = why; continue; }
        if (ib.file_count() != ia.file_count() || ib.file_count() != image_run.file_count()) { last_reason = "cambió el número de archivos."; continue; }
        std::vector<std::pair<std::uint16_t, rand::Bytes>> changes;
        bool readable = true;
        for (std::size_t id = 0; id < ib.file_count() && readable; ++id) {
            rand::Bytes x, y, z;
            const auto file = static_cast<std::uint16_t>(id);
            if (!ib.read_file(file, x) || !ia.read_file(file, y) || !image_run.read_file(file, z)) { readable = false; break; }
            if (x == y) continue;
            rand::Narc nx, ny, nz;
            if (nx.parse(x) && ny.parse(y) && nz.parse(z) && nx.files.size() == ny.files.size() && nx.files.size() == nz.files.size()) {
                for (std::size_t i = 0; i < nx.files.size(); ++i)
                    if (nx.files[i] != ny.files[i]) nz.files[i] = ny.files[i];
                changes.emplace_back(file, nz.build());
            } else {
                changes.emplace_back(file, std::move(y));
            }
        }
        if (!readable) { last_reason = "archivo ilegible."; continue; }
        before = std::move(b);
        after = std::move(a);
        replacements = std::move(changes);
        generated = true;
        break;
    }
    if (!generated) return fail(last_reason);
    if (after.wonder.empty()) return fail("no se pudo preparar la lista de especies.");
    if (replacements.empty()) return fail("no se encontraron los diálogos de los intercambios en esta partida.");
    if (before.encounters != after.encounters || before.extras != after.extras) return fail("la opción cambió otros datos de la partida.");

    rand::RomPatch output(image_run);
    for (const auto& [id, data] : replacements)
        if (!output.replace_file(id, data, error)) return fail(error);
    const auto patch = output.serialize();

    rand::NdsRom final_image;
    if (!final_image.open(rom, error) || !final_image.apply_patch(patch, error)) return fail(error);
    if (final_image.file_count() != image_run.file_count()) return fail("cambió el número de archivos.");
    std::set<std::uint16_t> replaced;
    for (const auto& r : replacements) replaced.insert(r.first);
    for (std::size_t id = 0; id < image_run.file_count(); ++id) {
        rand::Bytes x, y;
        const auto file = static_cast<std::uint16_t>(id);
        image_run.read_file(file, x);
        final_image.read_file(file, y);
        if (replaced.count(file) ? y != std::find_if(replacements.begin(), replacements.end(), [&](const auto& r) { return r.first == file; })->second
                                 : x != y)
            return fail("la verificación encontró un archivo distinto (" + std::to_string(id) + ").");
    }
    for (const auto& [at, data] : image_run.overlay())
        if (at & rand::RomPatch::kArm9Range) {
            const auto it = final_image.overlay().find(at);
            if (it == final_image.overlay().end() || it->second != data) return fail("cambió un rango de código.");
        }

    const auto patch_sha = rand::sha256_hex(patch.data(), patch.size());
    const auto recorded_json = pokemon::export_random(recorded, true);
    manifest.set("algorithm", rand::gen5_algorithm_for(recorded));
    manifest.set("config", recorded_json);
    manifest.set("configSha256", rand::sha256_hex(recorded_json));
    manifest.set("patchSha256", patch_sha);
    manifest.set("wonderTradeFormat", 1);
    manifest.set("wonderTradeSha256", rand::sha256_hex(after.wonder.data(), after.wonder.size()));
    manifest.set("wonderOriginalPatchSha256", run_sha);
    const auto json = manifest.pretty();

    const auto backup = dir / "respaldo-intercambios-v1";
    if (!fs::exists(backup / "run.json", ec)) {
        fs::create_directories(backup, ec);
        if (ec || !write_all(backup / "run.g5rp", run_patch.data(), run_patch.size()) ||
            !write_all(backup / "run.json", text.data(), text.size()) || sha_file(backup / "run.g5rp") != run_sha)
            return fail("no se pudo crear la copia de seguridad.");
    }
    const auto new_patch = dir / "run.g5rp.nuevo", new_json = dir / "run.json.nuevo";
    const auto cleanup = [&] { for (const auto& f : {new_patch, new_json}) fs::remove(f, ec); };
    if (!write_all(wonder_file, after.wonder.data(), after.wonder.size()) ||
        sha_file(wonder_file) != manifest["wonderTradeSha256"].str() ||
        !write_all(new_patch, patch.data(), patch.size()) || !write_all(new_json, json.data(), json.size()) ||
        sha_file(new_patch) != patch_sha) {
        cleanup();
        fs::remove(wonder_file, ec);
        return fail("no se pudo escribir la versión nueva.");
    }
    const auto save_file = fs::absolute(dir, ec).parent_path() / "save.bin";
    const auto save_before = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    fs::rename(new_json, json_file, ec);
    if (ec) { cleanup(); fs::remove(wonder_file, ec); return fail("no se pudo activar la versión nueva."); }
    fs::rename(new_patch, patch_file, ec);
    if (ec) {
        message = "La actualización quedó a medias. Vuelve a pulsar «Continuar partida» para terminarla.";
        return false;
    }
    const auto save_after = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    log_line(dir, "intercambios prodigiosos: " + run_sha + " -> " + patch_sha + " (" + std::to_string(replacements.size()) +
                      " archivos). Guardado " + (save_before == save_after ? "idéntico." : "DISTINTO."));
    message = "Intercambios prodigiosos activados: los personajes aceptan cualquier Pokémon y dan otro al azar. Tu guardado no "
              "cambia. Copia anterior en random/respaldo-intercambios-v1.";
    return true;
}

bool wonder_boxes_needed(const fs::path& dir) {
    mods::Json manifest;
    rand::Bytes text;
    std::string error;
    if (!read_run_manifest(dir, manifest, text) || manifest["kind"].str() != "wii-launcher.pokemon.randomrun") return false;
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return false;
    return manifest["algorithm"].str().rfind("wl-rand-gen5-", 0) == 0 && config[pokemon::Option::WonderTrades] &&
           !config[pokemon::Option::WonderTradePcBoxes] && manifest.has("wonderTradeSha256");
}

bool apply_wonder_boxes_patch(const fs::path& dir, std::string& message) {
    std::error_code ec;
    const auto json_file = dir / "run.json", wonder_file = dir / "intercambios.bin";
    const auto fail = [&](const std::string& why) {
        message = "No se activó elegir desde las cajas: " + why + " La partida se conserva sin cambios.";
        log_line(dir, "cajas en intercambios no aplicadas: " + why);
        return false;
    };
    mods::Json manifest;
    rand::Bytes text, wonder;
    std::string error;
    if (!read_run_manifest(dir, manifest, text)) return fail("no se pudo leer run.json.");
    for (const auto* leftover : {"run.g5rp.nuevo", "run.json.nuevo", "intercambios.bin.nuevo"})
        if (fs::exists(dir / leftover, ec)) return fail("hay una actualización anterior sin terminar. Pulsa «Continuar partida» para terminarla.");
    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return fail("la configuración de la partida no es válida.");
    if (!config[pokemon::Option::WonderTrades] || !manifest.has("wonderTradeSha256")) return fail("la partida no tiene intercambios prodigiosos.");
    if (config[pokemon::Option::WonderTradePcBoxes]) {
        message = "Esta partida ya elige el Pokémon desde las cajas.";
        return true;
    }
    if (!read_all(wonder_file, wonder) || wonder.size() < 6 || wonder[0] != 'G' || wonder[1] != '5' || wonder[2] != 'W' || wonder[3] != 'T' ||
        wonder[4] != 1 || rand::sha256_hex(wonder.data(), wonder.size()) != manifest["wonderTradeSha256"].str())
        return fail("intercambios.bin no coincide con su huella.");
    auto recorded = config;
    recorded[pokemon::Option::WonderTradePcBoxes] = 1;
    recorded.algorithm = rand::gen5_algorithm_for(recorded);
    if (recorded.algorithm != manifest["algorithm"].str()) return fail("la opción cambiaría el algoritmo de la partida.");
    auto updated = wonder;
    updated[5] |= 0x02;
    const auto updated_sha = rand::sha256_hex(updated.data(), updated.size());
    const auto recorded_json = pokemon::export_random(recorded, true);
    manifest.set("config", recorded_json);
    manifest.set("configSha256", rand::sha256_hex(recorded_json));
    manifest.set("wonderTradeSha256", updated_sha);
    const auto json = manifest.pretty();

    const auto backup = dir / "respaldo-cajas-v1";
    if (!fs::exists(backup / "run.json", ec)) {
        fs::create_directories(backup, ec);
        if (ec || !write_all(backup / "intercambios.bin", wonder.data(), wonder.size()) ||
            !write_all(backup / "run.json", text.data(), text.size()))
            return fail("no se pudo crear la copia de seguridad.");
    }
    const auto new_json = dir / "run.json.nuevo", new_wonder = dir / "intercambios.bin.nuevo";
    const auto cleanup = [&] { for (const auto& f : {new_json, new_wonder}) fs::remove(f, ec); };
    if (!write_all(new_wonder, updated.data(), updated.size()) || !write_all(new_json, json.data(), json.size()) ||
        sha_file(new_wonder) != updated_sha) {
        cleanup();
        return fail("no se pudo escribir la versión nueva.");
    }
    fs::rename(new_wonder, wonder_file, ec);
    if (ec) { cleanup(); return fail("no se pudo activar la versión nueva."); }
    fs::rename(new_json, json_file, ec);
    if (ec) {
        write_all(wonder_file, wonder.data(), wonder.size());  // deshace: run.json conserva la huella anterior
        cleanup();
        return fail("no se pudo activar la versión nueva.");
    }
    log_line(dir, "cajas en intercambios prodigiosos activadas: " + updated_sha);
    message = "Listo: en los intercambios elegirás el Pokémon desde las cajas del PC. Tu guardado no cambia. Copia anterior en random/respaldo-cajas-v1.";
    return true;
}

bool prepare_random_run(const fs::path& dir, const fs::path& rom, std::string& message) {
    message.clear();
    std::error_code ec;
    const auto patch_file = dir / "run.g5rp", json_file = dir / "run.json";
    const auto new_patch = dir / "run.g5rp.nuevo", new_json = dir / "run.json.nuevo";
    const auto save_file = fs::absolute(dir, ec).parent_path() / "save.bin";

    rand::Bytes text;
    mods::Json manifest;
    std::string error;
    if (!read_all(json_file, text) ||
        !mods::parse_json(std::string(text.begin(), text.end()), manifest, error, {256 * 1024, 6, 128 * 1024, 4096}))
        return true;  // el lanzador rechaza después un manifiesto dañado, con su mensaje

    if (fs::exists(dir / "objetos.bin.nuevo", ec)) recover_story_repair(dir, manifest);
    // Recuperación: una migración interrumpida entre los dos renombrados se completa; una anterior se deshace.
    if (fs::exists(new_patch, ec)) {
        if (manifest["patchSha256"].str() == sha_file(new_patch)) {
            fs::rename(new_patch, patch_file, ec);
            if (ec) {
                message = "No se pudo terminar la actualización pendiente de la Randomlocke. Cierra otros programas y vuelve a intentarlo.";
                return false;
            }
            log_line(dir, "recuperación: se completó una migración interrumpida");
        } else {
            fs::remove(new_patch, ec);
            log_line(dir, "recuperación: se descartó una migración sin terminar");
        }
    }
    fs::remove(new_json, ec);

    // Recuadro negro de los movimientos Hada: los manifiestos anteriores nombraban el último archivo de a/0/1/1
    // como paleta, y en los paquetes con pantallas añadidas detrás es una pantalla. Solo cambia ese número del
    // manifiesto (un dato para el runtime); el parche, el guardado y la configuración no se tocan.
    if (manifest["fairy"].num() > 1 && !manifest.has("fairyPaletteChecked")) {
        rand::Bytes patch;
        rand::NdsRom image;
        if (read_all(patch_file, patch) && rand::sha256_hex(patch.data(), patch.size()) == manifest["patchSha256"].str() &&
            image.open(rom, error) && image.apply_patch(patch, error)) {
            const int found = rand::fairy_tile_palette_file(image);
            const int before = static_cast<int>(manifest["fairy"].num());
            manifest.set("fairy", found);
            manifest.set("fairyPaletteChecked", 1);
            const auto json = manifest.pretty();
            if (write_all(new_json, json.data(), json.size())) {
                fs::rename(new_json, json_file, ec);
                if (!ec) {
                    text.assign(json.begin(), json.end());
                    log_line(dir, "paleta Hada: " + std::to_string(before) + " -> " + std::to_string(found));
                }
            }
            fs::remove(new_json, ec);
        }
        error.clear();
    }

    // Descripciones cortadas: los textos de movimientos y habilidades nuevos se partían por letras y no cabían en
    // sus ventanas. Solo se reescriben dos bancos de a/0/0/2 (375 y 402); guardado y datos de la partida intactos.
    if (!manifest.has("descriptionsFit")) fit_run_descriptions(dir, rom, manifest, text);

    pokemon::RandomConfig config;
    if (!pokemon::import_random(manifest["config"].str(), config, error)) return true;
    if (!rand::needs_trainer_moves_migration(config, manifest["algorithm"].str(),
                                             static_cast<int>(manifest["trainerMovesMigration"].num())))
        return true;

    const auto refuse = [&](const std::string& why) {
        message = "La Randomlocke no recibió la corrección de «Mejores movimientos»: " + why +
                  " La partida se conserva sin cambios y se volverá a intentar al abrirla.";
        log_line(dir, "migración no aplicada: " + why);
        return true;  // se juega con los movimientos anteriores
    };
    rand::Bytes before;
    if (!read_all(patch_file, before)) return refuse("no se pudo leer el parche.");
    const auto before_sha = rand::sha256_hex(before.data(), before.size());
    if (before_sha != manifest["patchSha256"].str()) return true;  // el lanzador avisa del parche dañado
    const auto space = fs::space(dir, ec);
    if (!ec && space.available < before.size() * 3 + 16 * 1024 * 1024) return refuse("no hay espacio libre suficiente.");
    const auto save_before = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");

    // Copia de seguridad del parche y del manifiesto originales (una sola vez).
    const auto backup = dir / "respaldo-movimientos-v1";
    if (!fs::exists(backup / "run.g5rp", ec)) {
        fs::create_directories(backup, ec);
        const auto tmp = backup / "run.g5rp.tmp";
        if (ec || !write_all(tmp, before.data(), before.size()) || !write_all(backup / "run.json", text.data(), text.size()))
            return refuse("no se pudo crear la copia de seguridad.");
        fs::rename(tmp, backup / "run.g5rp", ec);
        if (ec || sha_file(backup / "run.g5rp") != before_sha) return refuse("la copia de seguridad no se verificó.");
    }

    rand::TrainerMovesMigration result;
    if (!rand::migrate_trainer_moves(rom, before, config, result, error)) return refuse(error);

    manifest.set("trainerMovesMigration", rand::kTrainerMovesMigration);
    manifest.set("trainerMovesAlgorithm", rand::gen5_moves_algorithm);
    manifest.set("trainerMovesOriginalSha256", before_sha);
    const auto after_sha = rand::sha256_hex(result.patch.data(), result.patch.size());
    manifest.set("patchSha256", after_sha);
    const auto json = manifest.pretty();
    if (!write_all(new_patch, result.patch.data(), result.patch.size()) || !write_all(new_json, json.data(), json.size())) {
        fs::remove(new_patch, ec);
        fs::remove(new_json, ec);
        return refuse("no se pudo escribir la versión actualizada.");
    }
    // Segunda verificación, desde el disco.
    rand::Bytes written;
    std::string report;
    if (!read_all(new_patch, written) || rand::sha256_hex(written.data(), written.size()) != after_sha ||
        !rand::verify_trainer_moves_migration(rom, before, written, report, error)) {
        fs::remove(new_patch, ec);
        fs::remove(new_json, ec);
        return refuse(error.empty() ? "la verificación de integridad falló." : error);
    }
    fs::rename(new_json, json_file, ec);
    if (ec) {
        fs::remove(new_patch, ec);
        fs::remove(new_json, ec);
        return refuse("no se pudo activar la versión actualizada.");
    }
    fs::rename(new_patch, patch_file, ec);
    if (ec) {
        // run.json ya apunta al parche nuevo: la próxima apertura termina el cambio (recuperación de arriba).
        message = "La actualización de la Randomlocke quedó a medias. Vuelve a pulsar «Continuar partida» para terminarla.";
        return false;
    }
    const auto save_after = fs::exists(save_file, ec) ? sha_file(save_file) : std::string("sin guardado");
    log_line(dir, "migración de movimientos v" + std::to_string(rand::kTrainerMovesMigration) + ": " + before_sha +
                      " -> " + after_sha + ". " + report + " Guardado antes " + save_before + ", después " + save_after +
                      (save_before == save_after ? " (idéntico)." : " (DISTINTO)."));
    message = "Randomlocke actualizada: los entrenadores usan la corrección de «Mejores movimientos» (" +
              std::to_string(result.changed_moves) + " movimientos en " + std::to_string(result.mons) +
              " Pokémon). Lo demás no cambia. Copia anterior en random/respaldo-movimientos-v1.";
    return true;
}

}  // namespace wl
