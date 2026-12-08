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
#include "wl/pokemon/model.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/gen5.h"

#include <fstream>
#include <iterator>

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

}  // namespace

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
