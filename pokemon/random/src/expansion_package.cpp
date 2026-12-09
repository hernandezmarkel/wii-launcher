// Instalación y actualización automática de la expansión Gen5 (expansion_package.h).
#include "wl/pokemon/rand/expansion_package.h"

#include "wl/mods/json.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/expansion_delta.h"

#include <algorithm>
#include <cstdint>
#include <chrono>
#include <fstream>
#include <iterator>
#include <thread>

namespace wl::pokemon::rand {
namespace fs = std::filesystem;
using mods::Json;

namespace {

constexpr const char* kIndexApp = "wii-launcher-expansion";
constexpr std::uint64_t kMaxPackageFile = 128ull * 1024 * 1024;

bool hex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

bool read_file(const fs::path& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), {});
    return true;
}

std::string file_sha256(const fs::path& path) {
    std::string data;
    return read_file(path, data) ? sha256_hex(data.data(), data.size()) : std::string{};
}

bool parse_file(const Json& j, PackageFile& out) {
    out.url = j["url"].str();
    out.sha256 = j["sha256"].str();
    out.size = static_cast<std::uint64_t>(j["size"].num(-1));
    // https, o el servidor local de las builds de prueba (el launcher solo descarga de los orígenes permitidos).
    return (out.url.rfind("https://", 0) == 0 || out.url.rfind("http://127.0.0.1:", 0) == 0) && hex64(out.sha256) && out.size > 0 && out.size <= kMaxPackageFile;
}

bool parse_kind(const std::string& s, PackageKind& kind) {
    if (s == "optional") kind = PackageKind::Optional;
    else if (s == "recommended") kind = PackageKind::Recommended;
    else if (s == "required") kind = PackageKind::Required;
    else if (s == "incompatible") kind = PackageKind::Incompatible;
    else return false;
    return true;
}

// Registro del último paquete automático instalado, junto a la expansión de la edición. Si se activa otro paquete
// a mano, la huella de la expansión activa deja de coincidir y el registro se ignora.
constexpr const char* kMarker = "paquete-automatico.json";

fs::path edition_directory(const fs::path& active) {
    auto directory = active.parent_path();
    if (is_boundless_generation(directory.filename().u8string())) directory = directory.parent_path();
    return directory;
}

std::vector<std::string> strings(const Json& j) {
    std::vector<std::string> out;
    for (const auto& e : j.elements())
        if (e.is_string()) out.push_back(e.str());
    return out;
}

}  // namespace

const char* package_kind_text(PackageKind kind) {
    switch (kind) {
    case PackageKind::Optional: return "opcional";
    case PackageKind::Recommended: return "recomendada";
    case PackageKind::Required: return "obligatoria";
    case PackageKind::Incompatible: return "incompatible";
    }
    return "";
}

bool parse_expansion_index(const std::string& text, const std::string& signature_hex,
                           const std::function<bool(const std::string&, const std::string&)>& verify,
                           ExpansionIndex& out, std::string& error) {
    out = {};
    if (text.size() > 256 * 1024 || !verify || !verify(text, signature_hex)) {
        error = "El índice de paquetes de expansión no tiene una firma válida.";
        return false;
    }
    Json j;
    if (!mods::parse_json(text, j, error)) return false;
    if (j["format"].num() != 1 || j["app"].str() != kIndexApp) {
        error = "El índice de paquetes de expansión no es de este launcher o es de una versión más nueva.";
        return false;
    }
    out.published = j["published"].str();
    for (const auto& p : j["packages"].elements()) {
        ExpansionPackage e;
        e.id = p["id"].str();
        e.version = p["version"].str();
        e.serial = static_cast<int>(p["serial"].num());
        e.date = p["date"].str();
        e.edition = p["edition"].str();
        e.game_code = p["gameCode"].str();
        e.rom_crc32 = static_cast<std::uint32_t>(std::stoul(p["romCrc32"].str("0"), nullptr, 16));
        e.min_launcher = p["minLauncher"].str();
        e.min_capacity = static_cast<int>(p["minCapacity"].num());
        e.items_sha256 = p["itemsSha256"].str();
        e.supersedes = strings(p["supersedes"]);
        e.changelog = strings(p["changelog"]);
        e.output_size = static_cast<std::uint64_t>(p["output"]["size"].num());
        e.output_sha256 = p["output"]["sha256"].str();
        const auto& f = p["files"];
        bool ok = !e.id.empty() && e.serial > 0 && e.game_code.size() == 4 && e.rom_crc32 && hex64(e.items_sha256) &&
                  hex64(e.output_sha256) && e.output_size > 0 && parse_kind(p["kind"].str(), e.kind) &&
                  parse_file(f["receta"], e.recipe) && parse_file(f["objetos"], e.items) &&
                  parse_file(f["habilidades"], e.abilities) && parse_file(f["paletas"], e.palettes) &&
                  e.items.sha256 == e.items_sha256;
        for (const auto& d : p["diferenciales"].elements()) {
            ExpansionPackage::Differential diff;
            diff.from_sha256 = d["desde"].str();
            ok = ok && hex64(diff.from_sha256) && parse_file(d["receta"], diff.recipe);
            e.differentials.push_back(diff);
        }
        if (!ok) {
            error = "El índice de paquetes de expansión tiene una entrada no válida.";
            return false;
        }
        out.packages.push_back(std::move(e));
    }
    for (const auto& k : j["known"].elements()) {
        KnownPackage e{k["id"].str(), k["edition"].str(), k["itemsSha256"].str(), k["note"].str(), k["obsolete"].boolean()};
        if (!hex64(e.items_sha256)) {
            error = "El índice de paquetes de expansión tiene una huella no válida.";
            return false;
        }
        out.known.push_back(std::move(e));
    }
    return true;
}

InstalledExpansion inspect_installed_expansion(const fs::path& active_patch) {
    InstalledExpansion out;
    std::error_code ec;
    if (active_patch.empty() || !fs::is_regular_file(active_patch, ec)) return out;
    out.present = true;
    out.patch_sha256 = file_sha256(active_patch);
    std::string items;
    if (read_file(fs::path(active_patch).concat(".objetos"), items)) {
        out.items_sha256 = sha256_hex(items.data(), items.size());
        out.collision = story_item_collision_message(Bytes(items.begin(), items.end()));
    }
    std::string text, error;
    Json marker;
    if (read_file(edition_directory(active_patch) / kMarker, text) && mods::parse_json(text, marker, error) &&
        marker["activeSha256"].str() == out.patch_sha256)
        out.package_id = marker["id"].str();
    return out;
}

ExpansionStatus expansion_status(const ExpansionIndex& index, const std::string& edition, const std::string& game_code,
                                 std::uint32_t rom_crc32, int capacity, const std::string& launcher_version,
                                 const InstalledExpansion& installed,
                                 const std::function<int(const std::string&, const std::string&)>& compare_versions) {
    ExpansionStatus s;
    const ExpansionPackage* best = nullptr;
    const ExpansionPackage* current = nullptr;
    for (const auto& p : index.packages) {
        if (p.edition != edition || p.game_code != game_code) continue;
        if (installed.present && (p.id == installed.package_id || p.output_sha256 == installed.patch_sha256)) current = &p;
        if (p.rom_crc32 != rom_crc32 || p.kind == PackageKind::Incompatible) continue;
        if (!best || p.serial > best->serial) best = &p;
    }
    if (current) s.installed_id = current->id;
    if (!s.installed_id.size() && installed.present)
        for (const auto& k : index.known)
            if (k.edition == edition && k.items_sha256 == installed.items_sha256) s.installed_id = k.id;
    if (!best) {
        s.state = ExpansionState::NoPackage;
        s.text = "No hay un paquete automático para esta ROM (edición, idioma o revisión). Puedes activar uno a mano en "
                 "Opciones avanzadas.";
        return s;
    }
    s.offer = best;
    if ((!best->min_launcher.empty() && compare_versions(launcher_version, best->min_launcher) < 0) ||
        capacity < best->min_capacity) {
        s.state = ExpansionState::Incompatible;
        s.text = "La expansión " + best->version + " necesita " +
                 (capacity < best->min_capacity ? "Gen5 " + std::to_string(best->min_capacity) + " (pulsa Actualizar port)"
                                                : "el launcher " + best->min_launcher + " o posterior") + ".";
        return s;
    }
    if (!installed.present) {
        s.state = ExpansionState::NotInstalled;
        s.text = "Expansión disponible: " + best->version + ".";
        return s;
    }
    if (!installed.collision.empty()) {
        s.state = ExpansionState::Obsolete;
        s.text = "La expansión instalada tiene un problema conocido: " + installed.collision + " Actualiza a " + best->version +
                 ". Las partidas existentes no cambian; para ellas está «Reparar el Mapa».";
        return s;
    }
    if (current == best) {
        s.state = ExpansionState::UpToDate;
        s.text = "Expansión " + best->version + " instalada y al día.";
        return s;
    }
    for (const auto& k : index.known)
        if (k.edition == edition && k.items_sha256 == installed.items_sha256 && k.obsolete && !current) {
            s.state = ExpansionState::Obsolete;
            s.text = "Tienes un paquete antiguo (" + k.id + "). " + k.note + " Actualiza a " + best->version + ".";
            return s;
        }
    if (current) {
        s.state = ExpansionState::UpdateAvailable;
        s.text = "Actualización " + std::string(package_kind_text(best->kind)) + ": " + current->version + " → " +
                 best->version + ".";
        return s;
    }
    s.state = ExpansionState::Unknown;
    s.text = "La expansión instalada no es un paquete conocido (activado a mano). Puedes sustituirla por " + best->version +
             "; la anterior se conserva.";
    return s;
}

PackageResult install_expansion_package(const ExpansionPackage& package, const fs::path& rom, const fs::path& active,
                                        const fs::path& work, const PackageDownload& download,
                                        const std::function<void(const PackageProgress&)>& report,
                                        const std::atomic<bool>& cancel) {
    PackageResult r;
    std::error_code ec;
    fs::create_directories(work, ec);
    if (ec) {
        r.error = "No se pudo crear la carpeta temporal de la expansión.";
        return r;
    }
    if (crc32_of_file(rom) != package.rom_crc32) {
        r.error = "La ROM instalada no es la versión de este paquete (edición, idioma o revisión).";
        return r;
    }
    // Diferencial si la expansión activa es exactamente la versión de la que parte.
    const PackageFile* recipe = &package.recipe;
    fs::path base = rom;
    const auto installed = inspect_installed_expansion(active);
    for (const auto& d : package.differentials)
        if (installed.present && d.from_sha256 == installed.patch_sha256) {
            recipe = &d.recipe;
            base = active;
            r.differential = true;
        }
    const std::vector<std::pair<const PackageFile*, const char*>> files = {
        {recipe, nullptr}, {&package.items, ".objetos"}, {&package.abilities, ".habilidades"}, {&package.palettes, ".paletas"}};
    std::uint64_t total = 0, done = 0, pending = 0;
    for (const auto& [file, _] : files) total += file->size;

    // Espacio antes de empezar: lo que falta por descargar, la expansión reconstruida en la carpeta temporal y
    // su copia como generación nueva (con las tablas), más un margen. Nada se descarga si no cabe.
    for (const auto& [file, _] : files) {
        const auto ready = work / file->sha256;
        const auto part = work / (file->sha256 + ".part");
        std::error_code sec;
        if (fs::exists(ready, sec) && fs::file_size(ready, sec) == file->size) continue;
        const std::uint64_t have = fs::exists(part, sec) ? fs::file_size(part, sec) : 0;
        pending += have < file->size ? file->size - have : 0;
    }
    {
        const std::uint64_t aux = package.items.size + package.abilities.size + package.palettes.size;
        const std::uint64_t needed = pending + 2 * (package.output_size + aux) + (64ull << 20);
        const auto room = [&](const fs::path& where) {
            std::error_code sec;
            auto info = fs::space(where, sec);
            return sec ? UINT64_MAX : static_cast<std::uint64_t>(info.available);
        };
        std::error_code aec;
        const auto active_dir = active.parent_path();
        fs::create_directories(active_dir, aec);
        const std::uint64_t free_bytes = std::min(room(work), room(active_dir));
        if (free_bytes < needed) {
            const auto mb = [](std::uint64_t b) { return std::to_string((b + (1u << 20) - 1) >> 20) + " MB"; };
            r.error = "No hay espacio suficiente en el disco para la expansión: hacen falta " + mb(needed) + " libres y hay " +
                      mb(free_bytes) + ". Libera espacio y vuelve a intentarlo; lo ya descargado se conserva.";
            return r;
        }
    }

    for (const auto& [file, _] : files) {
        const auto ready = work / file->sha256;
        if (fs::exists(ready, ec) && fs::file_size(ready, ec) == file->size && file_sha256(ready) == file->sha256) {
            done += file->size;
            continue;
        }
        const auto part = work / (file->sha256 + ".part");
        const auto before = done;
        // Hasta tres intentos por archivo (red caída, servidor ocupado o archivo dañado), reanudando lo descargado.
        bool verified = false;
        std::string last_error;
        for (int attempt = 1; attempt <= 3 && !verified; ++attempt) {
            if (attempt > 1) {
                for (int waited = 0; waited < attempt * 20 && !cancel.load(); ++waited)  // 4 s y 6 s, cancelable
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            if (cancel.load()) break;
            std::uint64_t offset = fs::exists(part, ec) ? fs::file_size(part, ec) : 0;
            if (ec || offset > file->size) {
                fs::remove(part, ec);
                offset = 0;
            }
            std::string error;
            if (!download(file->url, part, offset, [&](std::uint64_t got, std::uint64_t) {
                    if (report) report({PackagePhase::Download, before + got, total});
                    return !cancel.load();
                }, error)) {
                if (cancel.load()) break;
                last_error = error.empty() ? "la descarga se cortó" : error;
                continue;
            }
            if (report) report({PackagePhase::Verify, before + file->size, total});
            if (fs::file_size(part, ec) != file->size || file_sha256(part) != file->sha256) {
                fs::remove(part, ec);  // dañado: el siguiente intento empieza de cero
                last_error = "un archivo del paquete no coincide con su huella SHA-256 (descarga dañada)";
                continue;
            }
            verified = true;
        }
        if (cancel.load()) {
            r.cancelled = true;
            r.error = "Descarga cancelada. Se continuará donde se quedó.";
            return r;
        }
        if (!verified) {
            r.error = "No se pudo descargar la expansión tras 3 intentos: " + last_error +
                      ". Comprueba la conexión y vuelve a intentarlo; lo ya descargado se conserva.";
            return r;
        }
        fs::rename(part, ready, ec);
        if (ec) {
            r.error = "No se pudo guardar la descarga en la carpeta temporal (¿antivirus o disco lleno?).";
            return r;
        }
        done += file->size;
    }

    std::string recipe_bytes;
    if (!read_file(work / recipe->sha256, recipe_bytes)) {
        r.error = "No se pudo leer el paquete descargado.";
        return r;
    }
    const Bytes delta(recipe_bytes.begin(), recipe_bytes.end());
    recipe_bytes.clear();
    Bytes output;
    if (!apply_expansion_delta(base, delta, output, r.error, [&](std::uint64_t a, std::uint64_t b) {
            if (report) report({PackagePhase::Rebuild, a, b});
            return !cancel.load();
        })) {
        r.cancelled = cancel.load();
        return r;
    }
    if (output.size() != package.output_size || sha256_hex(output.data(), output.size()) != package.output_sha256) {
        r.error = "La expansión reconstruida no es la del paquete.";
        return r;
    }
    // Carpeta temporal con el conjunto completo: solo se activa si todo está en su sitio.
    const auto staging = work / "preparado";
    fs::remove_all(staging, ec);
    fs::create_directories(staging, ec);
    const auto staged = staging / "expansion.g5rp";
    {
        std::ofstream out(staged, std::ios::binary);
        out.write(reinterpret_cast<const char*>(output.data()), static_cast<std::streamsize>(output.size()));
        if (!out.flush()) {
            r.error = "No hay espacio para preparar la expansión.";
            return r;
        }
    }
    for (const auto& [file, suffix] : files)
        if (suffix) fs::copy_file(work / file->sha256, fs::path(staged).concat(suffix), fs::copy_options::overwrite_existing, ec);
    if (ec || file_sha256(staged) != package.output_sha256) {
        r.error = "No se pudo preparar la expansión en la carpeta temporal.";
        return r;
    }
    if (cancel.load()) {
        r.cancelled = true;
        r.error = "Cancelado antes de activar: la expansión anterior sigue activa.";
        return r;
    }
    if (report) report({PackagePhase::Activate, 0, 0});
    r.error = activate_expansion_items(rom, active, staged, true);
    if (!r.error.empty()) return r;
    // La generación activa debe ser ahora la del paquete.
    // Con una expansión anterior activa, la activación conserva sus números de objeto y añade los nuevos (los
    // guardados no cambian de significado), así que la activa puede no ser idéntica a la del paquete.
    const auto directory = edition_directory(active);
    const auto now = active_expansion_file(directory);
    const auto result = inspect_installed_expansion(now);
    Bytes now_patch;
    {
        std::string text;
        read_file(now, text);
        now_patch.assign(text.begin(), text.end());
    }
    if (!result.present || (result.patch_sha256 != package.output_sha256 && !verify_boundless_generation(now, now_patch))) {
        r.error = "La expansión se activó pero no se pudo comprobar. Pulsa Reparar.";
        return r;
    }
    Json marker = Json::object();
    marker.set("id", package.id);
    marker.set("serial", package.serial);
    marker.set("version", package.version);
    marker.set("outputSha256", package.output_sha256);
    marker.set("activeSha256", result.patch_sha256);
    {
        std::ofstream out(directory / (std::string(kMarker) + ".nuevo"), std::ios::binary);
        out << marker.pretty();
    }
    fs::rename(directory / (std::string(kMarker) + ".nuevo"), directory / kMarker, ec);
    fs::remove_all(work, ec);
    if (report) report({PackagePhase::Done, 1, 1});
    r.ok = true;
    return r;
}

}  // namespace wl::pokemon::rand
