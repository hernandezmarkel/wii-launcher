// Copia de una partida de Pokémon para la nube (cloud_bundle.h).
#include "wl/pokemon/cloud_bundle.h"

#include "wl/mods/json.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/savedit/sav5.h"

#include <zlib.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace wl::pokemon::cloud {
namespace fs = std::filesystem;
using mods::Json;

namespace {

constexpr std::string_view kMagic = "WL-PKM-1\n";
constexpr std::size_t kMaxEntries = 64;
constexpr std::size_t kMaxFile = 2u * 1024 * 1024;  // salvo save.bin y firmware.bin, que son menores
constexpr const char* kJournal = ".nube-cambio.json";

bool fail(std::string& error, std::string why) {
    error = std::move(why);
    return false;
}

void put32(std::string& out, std::uint32_t v) {
    for (int k = 0; k < 4; ++k) out.push_back(static_cast<char>((v >> (8 * k)) & 0xFF));
}
void put64(std::string& out, std::uint64_t v) {
    for (int k = 0; k < 8; ++k) out.push_back(static_cast<char>((v >> (8 * k)) & 0xFF));
}
std::uint64_t get(const std::string& in, std::size_t at, int bytes) {
    std::uint64_t v = 0;
    for (int k = 0; k < bytes; ++k) v |= std::uint64_t{static_cast<unsigned char>(in[at + static_cast<std::size_t>(k)])} << (8 * k);
    return v;
}

bool read_file(const fs::path& path, std::string& out, std::size_t limit) {
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size > limit) return false;
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(static_cast<std::size_t>(size), '\0');
    return size == 0 || (in.read(out.data(), static_cast<std::streamsize>(size)) && in.peek() == EOF);
}

bool regular(const fs::path& path) {
#ifdef _WIN32
    const auto attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_REPARSE_POINT) && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
#else
    std::error_code ec;
    return fs::is_regular_file(fs::symlink_status(path, ec));
#endif
}

// Qué archivos de random/ viajan: todo lo pequeño salvo el parche, temporales y copias de seguridad.
bool synced_random_file(const std::string& name) {
    if (name == "run.g5rp" || name.empty() || name[0] == '.') return false;
    for (const char* suffix : {".nuevo", ".tmp", ".bak", ".g5rp"})
        if (name.size() > std::strlen(suffix) && name.compare(name.size() - std::strlen(suffix), std::string::npos, suffix) == 0)
            return false;
    return name.find_first_of("/\\:") == std::string::npos;
}

bool all_same(const std::string& bytes) {
    return !bytes.empty() && std::all_of(bytes.begin(), bytes.end(), [&](char c) { return c == bytes[0]; });
}

bool collect_once(const fs::path& folder, Files& files, std::string& error) {
    files.clear();
    std::error_code ec;
    for (const char* name : {"save.bin", "firmware.bin"}) {
        const auto path = folder / name;
        if (!fs::exists(path, ec)) continue;
        std::string bytes;
        if (!regular(path) || !read_file(path, bytes, 1024 * 1024)) return fail(error, std::string("No se pudo leer ") + name + ".");
        files.emplace(name, std::move(bytes));
    }
    const auto random = folder / "random";
    if (fs::is_directory(random, ec)) {
        for (fs::directory_iterator it(random, ec), end; !ec && it != end; it.increment(ec)) {
            const auto name = it->path().filename().u8string();
            if (!it->is_regular_file(ec) || !synced_random_file(name)) continue;
            std::string bytes;
            if (!regular(it->path()) || !read_file(it->path(), bytes, kMaxFile))
                return fail(error, "No se pudo leer random/" + name + " (o es demasiado grande para la nube).");
            files.emplace("random/" + name, std::move(bytes));
            if (files.size() > kMaxEntries) return fail(error, "La partida tiene demasiados archivos para la nube.");
        }
        if (ec) return fail(error, "No se pudo enumerar la carpeta de la Randomlocke.");
    }
    return true;
}

bool write_new(const fs::path& path, const std::string& bytes) {
#ifdef _WIN32
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    for (std::size_t at = 0; ok && at < bytes.size();) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - at, 64u * 1024 * 1024));
        DWORD written = 0;
        ok = WriteFile(h, bytes.data() + at, chunk, &written, nullptr) && written == chunk;
        at += chunk;
    }
    ok = ok && FlushFileBuffers(h);
    CloseHandle(h);
    return ok;
#else
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    return static_cast<bool>(out.write(bytes.data(), static_cast<std::streamsize>(bytes.size())).flush());
#endif
}

bool move_dir(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    fs::rename(from, to, ec);
    return !ec;
#endif
}

std::string stamp() {
    const auto now = std::chrono::system_clock::now();
    return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
}

}  // namespace

std::string sha256(const std::string& bytes) { return rand::sha256_hex(bytes.data(), bytes.size()); }

std::string Ficha::dump() const {
    Json j = Json::object();
    j.set("schema", 1);
    j.set("kind", "erronka.pokemon.partida");
    j.set("gameUuid", game_uuid);
    j.set("edition", edition);
    j.set("name", name);
    j.set("mode", static_cast<int>(mode));
    j.set("icon", icon);
    j.set("color", color);
    j.set("expansion", expansion);
    if (!config_json.empty()) j.set("config", config_json);
    j.set("folder", folder);
    j.set("romCode", rom_code);
    j.set("romCrc32", rom_crc32);
    if (!patch_sha256.empty()) j.set("patchSha256", patch_sha256);
    if (!recipe_sha256.empty()) j.set("recipeSha256", recipe_sha256);
    return j.pretty();
}

bool Ficha::parse(const std::string& text, std::string& error) {
    Json j;
    if (!mods::parse_json(text, j, error, {256 * 1024, 6, 128 * 1024, 4096}) || !j.is_object() || j["schema"].num() != 1 ||
        j["kind"].str() != "erronka.pokemon.partida")
        return fail(error, "La ficha de la partida no es válida.");
    game_uuid = j["gameUuid"].str();
    edition = j["edition"].str();
    name = j["name"].str("Partida");
    mode = static_cast<Mode>(std::clamp<std::int64_t>(j["mode"].num(), 0, 2));
    icon = static_cast<int>(j["icon"].num());
    color = static_cast<int>(j["color"].num());
    expansion = j["expansion"].boolean();
    config_json = j["config"].str();
    folder = j["folder"].str();
    rom_code = j["romCode"].str();
    rom_crc32 = j["romCrc32"].str();
    patch_sha256 = j["patchSha256"].str();
    recipe_sha256 = j["recipeSha256"].str();
    const auto hex = [](const std::string& s, std::size_t n) {
        return s.size() == n && s.find_first_not_of("0123456789abcdef") == std::string::npos;
    };
    if (game_uuid.size() != 36 || !find_edition(edition) || rom_code.size() != 4 || rom_crc32.size() != 8 ||
        (!patch_sha256.empty() && !hex(patch_sha256, 64)) || (!recipe_sha256.empty() && !hex(recipe_sha256, 64)) ||
        folder.empty() || folder.size() > 64 || folder.find_first_of("/\\:.") != std::string::npos)
        return fail(error, "La ficha de la partida no es válida.");
    return true;
}

bool collect_partida(const fs::path& folder, Files& files, std::string& error) {
    Files first, second;
    if (!collect_once(folder, first, error) || !collect_once(folder, second, error)) return false;
    if (first != second) return fail(error, "La partida está cambiando ahora mismo. Se volverá a intentar en unos segundos.");
    if (const auto save = first.find("save.bin"); save != first.end() && !all_same(save->second)) {
        savedit::Sav5 check;
        std::string why;
        if (!check.load(savedit::Bytes(save->second.begin(), save->second.end()), why))
            return fail(error, "El guardado no pasa la comprobación de integridad (" + why + "). No se sube.");
    }
    files = std::move(first);
    return true;
}

bool read_run_identity(const Files& files, Ficha& ficha) {
    const auto it = files.find("random/run.json");
    if (it == files.end()) return false;
    Json j;
    std::string error;
    if (!mods::parse_json(it->second, j, error, {256 * 1024, 6, 128 * 1024, 4096}) || !j.is_object()) return false;
    const auto code = j["gameCode"].str(), crc = j["romCrc32"].str(), sha = j["patchSha256"].str();
    if (code.size() != 4 || crc.size() != 8 || sha.size() != 64) return false;
    ficha.rom_code = code;
    ficha.rom_crc32 = crc;
    ficha.patch_sha256 = sha;
    return true;
}

bool pack_partida(const Files& files, std::string& out, std::string& error) {
    out.clear();
    std::string raw(kMagic);
    put32(raw, static_cast<std::uint32_t>(files.size()));
    for (const auto& [name, bytes] : files) {
        put32(raw, static_cast<std::uint32_t>(name.size()));
        put32(raw, static_cast<std::uint32_t>(bytes.size()));
        raw += name;
        raw += bytes;
    }
    if (files.empty() || raw.size() > kMaxPartidaBytes) return fail(error, "La partida no tiene un tamaño válido para la nube.");
    uLongf packed = compressBound(static_cast<uLong>(raw.size()));
    std::string z(packed, '\0');
    if (compress2(reinterpret_cast<Bytef*>(z.data()), &packed, reinterpret_cast<const Bytef*>(raw.data()),
                  static_cast<uLong>(raw.size()), 9) != Z_OK)
        return fail(error, "No se pudo comprimir la partida.");
    z.resize(packed);
    out = "WLPZ";
    put32(out, 1);
    put64(out, raw.size());
    out += z;
    return true;
}

bool unpack_partida(const std::string& stored, Files& files, std::string& error) {
    files.clear();
    if (stored.size() < 16 || stored.compare(0, 4, "WLPZ") != 0 || get(stored, 4, 4) != 1)
        return fail(error, "La copia de la nube no tiene un formato válido.");
    const auto size = get(stored, 8, 8);
    if (size < kMagic.size() + 4 || size > kMaxPartidaBytes) return fail(error, "La copia de la nube no es válida.");
    std::string raw(static_cast<std::size_t>(size), '\0');
    uLongf got = static_cast<uLongf>(size);
    if (uncompress(reinterpret_cast<Bytef*>(raw.data()), &got, reinterpret_cast<const Bytef*>(stored.data() + 16),
                   static_cast<uLong>(stored.size() - 16)) != Z_OK || got != size || raw.compare(0, kMagic.size(), kMagic) != 0)
        return fail(error, "La copia de la nube está dañada.");
    std::size_t at = kMagic.size();
    const auto count = get(raw, at, 4);
    at += 4;
    if (count == 0 || count > kMaxEntries) return fail(error, "La copia de la nube está dañada.");
    std::string previous;
    for (std::uint64_t k = 0; k < count; ++k) {
        if (at + 8 > raw.size()) return fail(error, "La copia de la nube está incompleta.");
        const auto name_size = get(raw, at, 4), data_size = get(raw, at + 4, 4);
        at += 8;
        if (name_size == 0 || name_size > 80 || name_size + data_size > raw.size() - at)
            return fail(error, "La copia de la nube está incompleta.");
        auto name = raw.substr(at, static_cast<std::size_t>(name_size));
        at += static_cast<std::size_t>(name_size);
        const bool allowed = name == "save.bin" || name == "firmware.bin" || name == kFichaName ||
                             (name.rfind("random/", 0) == 0 && synced_random_file(name.substr(7)));
        if (!allowed || name <= previous) return fail(error, "La copia de la nube contiene un archivo no permitido.");
        previous = name;
        files.emplace(std::move(name), raw.substr(at, static_cast<std::size_t>(data_size)));
        at += static_cast<std::size_t>(data_size);
    }
    if (at != raw.size()) return fail(error, "La copia de la nube tiene datos sobrantes.");
    return true;
}

bool write_partida(const fs::path& folder, const Files& files, const std::string& run_patch, std::string& error) {
    std::error_code ec;
    if (fs::exists(folder, ec) || !fs::create_directories(folder / "random", ec) || ec)
        return fail(error, "No se pudo preparar la carpeta temporal de la partida.");
    for (const auto& [name, bytes] : files) {
        if (name == kFichaName) continue;
        if (!write_new(folder / fs::u8path(name), bytes)) return fail(error, "No se pudo escribir " + name + ".");
    }
    if (!run_patch.empty() && !write_new(folder / "random" / "run.g5rp", run_patch))
        return fail(error, "No se pudo escribir el parche de la Randomlocke.");
    // Verificación desde el disco.
    for (const auto& [name, bytes] : files) {
        if (name == kFichaName) continue;
        std::string again;
        if (!read_file(folder / fs::u8path(name), again, kMaxPartidaBytes) || again != bytes)
            return fail(error, "La copia escrita no coincide con la de la nube (" + name + ").");
    }
    if (!run_patch.empty()) {
        std::string again;
        if (!read_file(folder / "random" / "run.g5rp", again, 1ull << 31) || sha256(again) != sha256(run_patch))
            return fail(error, "El parche escrito no coincide con el rehecho.");
    }
    if (fs::is_empty(folder / "random", ec)) fs::remove(folder / "random", ec);
    return true;
}

bool swap_partida(const fs::path& folder, const fs::path& staged, const fs::path& backup_root, fs::path& backup,
                  std::string& error) {
    std::error_code ec;
    backup.clear();
    const auto edition_dir = folder.parent_path();
    const auto journal = edition_dir / kJournal;
    if (fs::exists(journal, ec)) return fail(error, "Hay otro cambio de partida a medias. Reinicia el launcher.");
    fs::create_directories(backup_root, ec);
    const bool had = fs::exists(folder, ec);
    if (had) backup = backup_root / (folder.filename().u8string() + "-" + stamp());
    Json j = Json::object();
    j.set("folder", folder.filename().u8string());
    j.set("staged", staged.filename().u8string());
    j.set("backup", had ? backup.u8string() : std::string());
    if (!write_new(journal, j.pretty())) return fail(error, "No se pudo registrar el cambio de partida.");
    if (had && !move_dir(folder, backup)) {
        fs::remove(journal, ec);
        return fail(error, "No se pudo apartar la partida actual (¿está abierta en otro programa?). No se ha cambiado nada.");
    }
    if (!move_dir(staged, folder)) {
        if (had && !move_dir(backup, folder))
            return fail(error, "La partida anterior quedó en " + backup.u8string() + ". Reinicia el launcher para recuperarla.");
        fs::remove(journal, ec);
        return fail(error, "No se pudo activar la copia. Se conserva la partida anterior.");
    }
    fs::remove(journal, ec);
    return true;
}

void recover_swaps(const fs::path& state_root) {
    std::error_code ec;
    for (fs::directory_iterator it(state_root, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_directory(ec)) continue;
        const auto journal = it->path() / kJournal;
        std::string text, error;
        if (!read_file(journal, text, 64 * 1024)) continue;
        Json j;
        if (!mods::parse_json(text, j, error)) continue;
        const auto folder = it->path() / fs::u8path(j["folder"].str());
        const auto staged = it->path() / fs::u8path(j["staged"].str());
        const auto backup = fs::u8path(j["backup"].str());
        std::error_code e2;
        if (!fs::exists(folder, e2)) {
            // Primero se apartó la anterior; si la nueva no llegó a su sitio, vuelve la anterior.
            if (!backup.empty() && fs::exists(backup, e2)) move_dir(backup, folder);
            else if (fs::exists(staged, e2)) move_dir(staged, folder);
        }
        if (fs::exists(folder, e2)) {
            // Una copia preparada que no llegó a activarse ya no sirve: la buena sigue en la nube.
            if (j["staged"].str().rfind(".nube-", 0) == 0 && fs::exists(staged, e2)) fs::remove_all(staged, e2);
            fs::remove(journal, e2);
        }
    }
}

}  // namespace wl::pokemon::cloud
