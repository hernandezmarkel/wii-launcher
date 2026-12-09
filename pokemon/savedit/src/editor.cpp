#include "wl/pokemon/savedit/editor.h"

#include <algorithm>
#include <cctype>
#include <cwctype>
#include <map>
#include <chrono>
#include <cstring>
#include <ctime>
#include <fstream>
#include <random>
#include <set>
#include <sstream>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <winternl.h>

namespace wl::pokemon::savedit {

namespace fs = std::filesystem;

namespace {

constexpr int kPartyMax = 6;
constexpr std::size_t kPartyRecords = 8;
constexpr int kFreeSpaceLast = 671;
constexpr std::uint32_t kFreeSpace = 0x998;
constexpr int kTackle = 33;
constexpr int kNativeSpecies = 649, kFirstExpansion = 756;
constexpr std::size_t kDexMap = 245;  // bytes por mapa en G5D1
constexpr std::uint32_t kDexCaught = 0x08, kDexSeen = 0x5C, kDexShown = 0x1AC, kDexBytes = 0x54;
const std::u16string kEggName = u"Huevo";

int clampi(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

std::string now_text(bool compact) {
    const auto t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    char buf[32];
    std::strftime(buf, sizeof buf, compact ? "%Y%m%d-%H%M%S" : "%d/%m/%Y %H:%M:%S", &tm);
    return buf;
}

std::array<int, 3> today() {
    const auto t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    return {tm.tm_year - 100, tm.tm_mon + 1, tm.tm_mday};
}

std::string hex(const std::uint8_t* p, std::size_t n) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (std::size_t i = 0; i < n; ++i) { s += d[p[i] >> 4]; s += d[p[i] & 15]; }
    return s;
}

bool unhex(const std::string& s, std::vector<std::uint8_t>& out) {
    if (s.size() % 2) return false;
    out.clear();
    auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    for (std::size_t i = 0; i < s.size(); i += 2) {
        const int a = v(s[i]), b = v(s[i + 1]);
        if (a < 0 || b < 0) return false;
        out.push_back(static_cast<std::uint8_t>(a << 4 | b));
    }
    return true;
}

std::string json_escape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if (c == '\n') o += "\\n";
        else if (static_cast<unsigned char>(c) < 0x20) o += ' ';
        else o += c;
    }
    return o;
}

std::string json_field(const std::string& text, const std::string& key) {
    const auto k = text.find("\"" + key + "\"");
    if (k == std::string::npos) return {};
    auto at = text.find(':', k);
    if (at == std::string::npos) return {};
    ++at;
    while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) ++at;
    if (at < text.size() && text[at] == '"') {
        std::string out;
        for (++at; at < text.size() && text[at] != '"'; ++at) {
            if (text[at] == '\\' && at + 1 < text.size()) ++at;
            out += text[at];
        }
        return out;
    }
    auto end = at;
    while (end < text.size() && text[end] != ',' && text[end] != '}' && !std::isspace(static_cast<unsigned char>(text[end]))) ++end;
    return text.substr(at, end - at);
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    return s.substr(a);
}

// Nombre comparable: minúsculas ASCII y sin tildes frecuentes (UTF-8).
std::string fold(const std::string& s) {
    std::string out = lower(s);
    const std::pair<const char*, char> marks[] = {{"á", 'a'}, {"é", 'e'}, {"í", 'i'}, {"ó", 'o'}, {"ú", 'u'}, {"ü", 'u'},
                                                  {"ñ", 'n'}, {"Á", 'a'}, {"É", 'e'}, {"Í", 'i'}, {"Ó", 'o'}, {"Ú", 'u'}, {"Ñ", 'n'}};
    for (const auto& [from, to] : marks)
        for (auto at = out.find(from); at != std::string::npos; at = out.find(from, at)) out.replace(at, std::strlen(from), 1, to);
    return out;
}

}  // namespace

const std::array<BagPocket, 5>& bag_pockets() {
    static const std::array<BagPocket, 5> pockets{{
        {Pocket::Items, "Objetos", 0x000, 310, 999},
        {Pocket::Key, "Objetos clave", 0x4D8, 83, 999},
        {Pocket::Machines, "MT y MO", 0x624, 109, 1},
        {Pocket::Medicine, "Medicinas", 0x7D8, 48, 999},
        {Pocket::Berries, "Bayas", 0x898, 64, 999},
    }};
    return pockets;
}

std::string sha256_hex(const Bytes& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::string out;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return out;
    unsigned char digest[32];
    if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
        if (BCryptHashData(hash, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0) == 0 &&
            BCryptFinishHash(hash, digest, sizeof digest, 0) == 0)
            out = hex(digest, 32);
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return out;
}

bool read_whole_file(const fs::path& path, Bytes& out, std::size_t limit) {
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size > limit) return false;
    std::ifstream in(path, std::ios::binary);
    out.resize(static_cast<std::size_t>(size));
    return in && static_cast<bool>(in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size())));
}

// --- Procesos del juego

namespace {

std::wstring command_line_of(DWORD pid) {
    using Query = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    static const auto query = reinterpret_cast<Query>(
        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess")));
    if (!query) return {};
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    std::vector<std::uint8_t> buf(64 * 1024);
    ULONG len = 0;
    std::wstring out;
    // ProcessCommandLineInformation (60): UNICODE_STRING seguido de su texto.
    if (query(h, 60, buf.data(), static_cast<ULONG>(buf.size()), &len) >= 0) {
        const auto* us = reinterpret_cast<const UNICODE_STRING*>(buf.data());
        if (us->Buffer && us->Length) out.assign(us->Buffer, us->Length / sizeof(wchar_t));
    }
    CloseHandle(h);
    return out;
}

std::wstring lower(std::wstring s) {
    for (auto& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

}  // namespace

bool game_process_running(std::string* detail) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W e{};
    e.dwSize = sizeof e;
    bool found = false;
    const DWORD self = GetCurrentProcessId();
    for (BOOL ok = Process32FirstW(snap, &e); ok && !found; ok = Process32NextW(snap, &e)) {
        if (e.th32ProcessID == self) continue;
        const std::wstring name = lower(e.szExeFile);
        const bool launcher = name == L"erronka-ports.exe" || name == L"wii-launcher.exe";
        const bool gen5 = name == L"gen5.exe" || name.rfind(L"gen5", 0) == 0;
        if (!launcher && !gen5) continue;
        const std::wstring cmd = lower(command_line_of(e.th32ProcessID));
        // Proceso del juego: «--runtime gen5 … run …» o un gen5.exe con «run». Sin acceso a la línea de comandos,
        // un gen5*.exe cuenta como juego por prudencia.
        if ((launcher && cmd.find(L"--runtime") != std::wstring::npos && cmd.find(L" run ") != std::wstring::npos) ||
            (gen5 && (cmd.empty() || cmd.find(L" run ") != std::wstring::npos))) {
            found = true;
            if (detail) *detail = "Proceso " + std::to_string(e.th32ProcessID);
        }
    }
    CloseHandle(snap);
    return found;
}

// --- Escritura atómica y copias

bool atomic_write(const fs::path& target, const Bytes& data, std::string& error) {
    fs::path tmp = target;
    tmp += L".pkhex.tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        error = "No se pudo crear el archivo temporal (error " + std::to_string(GetLastError()) + ").";
        return false;
    }
    DWORD written = 0;
    const BOOL ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) && written == data.size() && FlushFileBuffers(h);
    CloseHandle(h);
    Bytes check;
    if (!ok || !read_whole_file(tmp, check) || check != data) {
        std::error_code ec;
        fs::remove(tmp, ec);
        error = "No se pudo escribir y verificar el archivo temporal. El guardado original sigue intacto.";
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = "No se pudo sustituir el guardado (error " + std::to_string(GetLastError()) + "). El original sigue intacto.";
        std::error_code ec;
        fs::remove(tmp, ec);
        return false;
    }
    Bytes final_bytes;
    if (!read_whole_file(target, final_bytes) || final_bytes != data) {
        error = "La relectura del guardado no coincide con lo escrito.";
        return false;
    }
    return true;
}

fs::path backup_dir(const fs::path& save_file) { return save_file.parent_path() / "copias-pkhex"; }

std::vector<BackupInfo> list_backups(const fs::path& save_file) {
    std::vector<BackupInfo> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(backup_dir(save_file), ec)) {
        if (!e.is_regular_file(ec) || e.path().extension() != ".bin") continue;
        BackupInfo b;
        b.path = e.path();
        b.size = e.file_size(ec);
        // save-AAAAMMDD-HHMMSS[-n].bin
        const auto stem = e.path().stem().string();
        if (stem.size() >= 20 && stem.rfind("save-", 0) == 0)
            b.when = stem.substr(11, 2) + "/" + stem.substr(9, 2) + "/" + stem.substr(5, 4) + " " + stem.substr(14, 2) + ":" +
                     stem.substr(16, 2) + ":" + stem.substr(18, 2);
        else b.when = stem;
        std::ifstream sidecar(fs::path(e.path()).replace_extension(".sha256"));
        std::getline(sidecar, b.sha256);
        out.push_back(std::move(b));
    }
    std::sort(out.begin(), out.end(), [](const BackupInfo& a, const BackupInfo& b) { return a.path.filename() > b.path.filename(); });
    return out;
}

namespace {

// Crea una copia del contenido actual del guardado. Nunca borra copias.
bool make_backup(const fs::path& save_file, const Bytes& bytes, fs::path& out, std::string& error) {
    std::error_code ec;
    const auto dir = backup_dir(save_file);
    fs::create_directories(dir, ec);
    if (ec) {
        error = "No se pudo crear la carpeta de copias.";
        return false;
    }
    const auto info = fs::space(dir, ec);
    if (ec || info.available < 8u * 1024 * 1024) {
        error = "No hay espacio suficiente para la copia de seguridad (se necesitan 8 MB libres).";
        return false;
    }
    const std::string base = "save-" + now_text(true);
    fs::path target = dir / (base + ".bin");
    for (int n = 2; fs::exists(target, ec); ++n) target = dir / (base + "-" + std::to_string(n) + ".bin");
    std::string werror;
    if (!atomic_write(target, bytes, werror)) {
        error = "No se pudo crear la copia de seguridad: " + werror;
        return false;
    }
    std::ofstream(fs::path(target).replace_extension(".sha256"), std::ios::binary) << sha256_hex(bytes) << "\n";
    out = target;
    return true;
}

}  // namespace

Session::SaveResult restore_backup(const fs::path& save_file, const fs::path& backup, const std::function<bool(std::string&)>& running) {
    Session::SaveResult r;
    std::string detail;
    if (running && running(detail)) {
        r.message = "Cierra el juego antes de restaurar una copia. " + detail;
        return r;
    }
    Bytes copy, current;
    if (!read_whole_file(backup, copy)) {
        r.message = "No se pudo leer la copia.";
        return r;
    }
    std::ifstream sidecar(fs::path(backup).replace_extension(".sha256"));
    std::string expected;
    std::getline(sidecar, expected);
    if (!expected.empty() && expected != sha256_hex(copy)) {
        r.message = "La copia está dañada (su huella no coincide). No se restaura.";
        return r;
    }
    Sav5 check;
    std::string error;
    if (!check.load(copy, error)) {
        r.message = "La copia no es un guardado válido: " + error;
        return r;
    }
    if (read_whole_file(save_file, current)) {
        if (current == copy) {
            r.ok = true;
            r.message = "El guardado ya es idéntico a esa copia. No se ha escrito nada.";
            return r;
        }
        if (!make_backup(save_file, current, r.backup, error)) {
            r.message = error;
            return r;
        }
    }
    if (!atomic_write(save_file, copy, error)) {
        r.message = error;
        return r;
    }
    r.ok = r.written = true;
    r.message = "Copia restaurada. El estado anterior se guardó en " + r.backup.filename().string() + ".";
    return r;
}

// --- Sesión

bool Session::open(const fs::path& save_file, std::shared_ptr<const Catalog> catalog, std::string& error) {
    *this = Session{};
    Bytes bytes;
    if (!read_whole_file(save_file, bytes, 1u << 20)) {
        error = "No se pudo leer el guardado.";
        return false;
    }
    if (!sav_.load(bytes, error)) return false;
    const std::uint8_t version = sav_.block(kPlayer)[4 + 0x1B];
    if (version != 22 && version != 23) {
        error = "El guardado no es de Blanco 2 ni de Negro 2 (versión " + std::to_string(version) + ").";
        return false;
    }
    const int expected = catalog->edition == "pokemon-white-2" ? 22 : catalog->edition == "pokemon-black-2" ? 23 : 0;
    if (expected && version != expected) {
        error = std::string("Este guardado es de ") + (version == 22 ? "Blanco 2" : "Negro 2") + " y la instalación elegida es de otra edición.";
        return false;
    }
    sha_ = sha256_hex(bytes);
    path_ = save_file;
    catalog_ = std::move(catalog);
    return true;
}

std::uint8_t* Session::record_ptr(SlotRef r) {
    return r.party() ? sav_.block(kParty) + kPartyRecords + kPartyRecord * static_cast<std::size_t>(r.slot)
                     : sav_.block(kBox1 + r.box) + kBoxRecord * static_cast<std::size_t>(r.slot);
}
const std::uint8_t* Session::record_ptr(SlotRef r) const {
    return r.party() ? sav_.block(kParty) + kPartyRecords + kPartyRecord * static_cast<std::size_t>(r.slot)
                     : sav_.block(kBox1 + r.box) + kBoxRecord * static_cast<std::size_t>(r.slot);
}
const std::uint8_t* Session::original_record_ptr(SlotRef r) const {
    return r.party() ? sav_.original_block(kParty) + kPartyRecords + kPartyRecord * static_cast<std::size_t>(r.slot)
                     : sav_.original_block(kBox1 + r.box) + kBoxRecord * static_cast<std::size_t>(r.slot);
}

int Session::party_count() const { return clampi(static_cast<int>(rd32(sav_.block(kParty) + 4)), 0, kPartyMax); }

bool Session::write_party_count(int count) {
    wr32(sav_.block(kParty) + 4, static_cast<std::uint32_t>(count));
    return true;
}

bool Session::empty(SlotRef r) const {
    if (r.party()) return r.slot >= party_count();
    const auto* p = record_ptr(r);
    if (Pk5::empty_slot(p, kBoxRecord)) return true;
    const auto pk = Pk5::decode(p, false);
    return pk && pk->species() == 0;
}

bool Session::damaged(SlotRef r) const {
    if (empty(r)) return false;
    return !Pk5::decode(record_ptr(r), r.party()).has_value();
}

std::optional<Pk5> Session::get(SlotRef r) const {
    if (empty(r)) return std::nullopt;
    return Pk5::decode(record_ptr(r), r.party());
}

std::u16string Session::box_name(int box) const {
    return read_gen5_string(sav_.block(kBoxNames) + 4 + 0x28 * static_cast<std::size_t>(box), 20);
}

int Session::level_of(const Pk5& pk) const {
    const auto* row = catalog_->personal_of(pk.species(), pk.form());
    return row ? level_for_exp(row->growth, pk.exp()) : (pk.party() ? pk.party_level() : 1);
}

std::array<int, 6> Session::stats_of(const Pk5& pk) const {
    std::array<int, 6> out{};
    const auto* row = catalog_->personal_of(pk.species(), pk.form());
    if (!row) return out;
    const int level = level_of(pk);
    for (int s = 0; s < 6; ++s) {
        const auto stat = static_cast<Stat>(s);
        out[static_cast<std::size_t>(s)] = calc_stat(stat, row->base[static_cast<std::size_t>(s)], pk.iv(stat), pk.ev(stat), level, pk.effective_nature());
    }
    return out;
}

int Session::max_pp(int move, int ups) const {
    if (!catalog_->valid_move(move)) return 0;
    const int base = catalog_->moves[static_cast<std::size_t>(move)].pp;
    return base * (5 + clampi(ups, 0, 3)) / 5;
}

void Session::refresh_party_stats(Pk5& pk) const {
    if (!pk.party()) return;
    const auto stats = stats_of(pk);
    const int old_max = pk.party_stat(1), old_hp = pk.party_stat(0);
    pk.set_party_level(level_of(pk));
    // Orden de equipo: PS máx, Atq, Def, Vel, AtE, DfE (coincide con el de los datos personales).
    pk.set_party_stat(1, stats[0]);
    for (int s = 1; s < 6; ++s) pk.set_party_stat(s + 1, stats[static_cast<std::size_t>(s)]);
    int hp = old_hp;
    if (old_max == 0 || old_hp >= old_max) hp = stats[0];
    pk.set_party_stat(0, clampi(hp, 0, stats[0]));
}

bool Session::put(SlotRef r, Pk5 pk, std::string& error) {
    if (r.party()) {
        const int count = party_count();
        if (r.slot < 0 || r.slot >= kPartyMax || r.slot > count) {
            error = "El equipo no puede tener huecos ni más de seis Pokémon.";
            return false;
        }
        if (!pk.party()) {
            // Registro de PC → equipo: datos de combate nuevos y el correo vacío de un miembro actual.
            auto& raw = pk.raw();
            std::fill(raw.begin() + kBoxRecord, raw.end(), 0);
            for (int i = 0; i < count; ++i)
                if (auto other = get({-1, i})) {
                    std::copy(other->raw().begin() + 0x9C, other->raw().end(), raw.begin() + 0x9C);
                    break;
                }
            pk.set_party(true);
            pk.set_party_stat(0, 0);
        }
        refresh_party_stats(pk);
        if (pk.is_egg()) pk.set_party_stat(0, pk.party_stat(1));
        pk.encode(record_ptr(r));
        if (r.slot == count) write_party_count(count + 1);
    } else {
        if (r.box < 0 || r.box >= kBoxCount || r.slot < 0 || r.slot >= kBoxSlots) {
            error = "Plaza de caja fuera de rango.";
            return false;
        }
        pk.set_party(false);
        pk.encode(record_ptr(r));
    }
    return true;
}

bool Session::remove(SlotRef r, std::string& error) {
    if (empty(r)) return true;
    Pk5 blank;
    if (r.party()) {
        const int count = party_count();
        int fighters = 0;
        for (int i = 0; i < count; ++i)
            if (i != r.slot)
                if (auto p = get({-1, i}); p && !p->is_egg()) ++fighters;
        if (fighters == 0) {
            error = "El equipo debe conservar al menos un Pokémon que no sea un huevo.";
            return false;
        }
        std::uint8_t* base = sav_.block(kParty) + kPartyRecords;
        for (int i = r.slot; i + 1 < count; ++i)
            std::memcpy(base + kPartyRecord * static_cast<std::size_t>(i), base + kPartyRecord * static_cast<std::size_t>(i + 1), kPartyRecord);
        blank.set_party(true);
        blank.encode(base + kPartyRecord * static_cast<std::size_t>(count - 1));
        write_party_count(count - 1);
    } else {
        blank.encode(record_ptr(r));
    }
    return true;
}

bool Session::move(SlotRef from, SlotRef to, std::string& error) {
    if (from == to) return true;
    if (damaged(from) || damaged(to)) {
        error = "Una de las plazas tiene un registro dañado; no se mueve para no perder datos.";
        return false;
    }
    auto a = get(from);
    if (!a) {
        error = "La plaza de origen está vacía.";
        return false;
    }
    auto b = get(to);
    if (!from.party() && !to.party()) {
        std::array<std::uint8_t, kBoxRecord> tmp{};
        std::memcpy(tmp.data(), record_ptr(from), kBoxRecord);
        std::memcpy(record_ptr(from), record_ptr(to), kBoxRecord);
        std::memcpy(record_ptr(to), tmp.data(), kBoxRecord);
        return true;
    }
    if (from.party() && to.party()) {
        if (!b) to.slot = party_count() - 1;
        if (from == to) return true;
        std::array<std::uint8_t, kPartyRecord> tmp{};
        std::memcpy(tmp.data(), record_ptr(from), kPartyRecord);
        std::memcpy(record_ptr(from), record_ptr(to), kPartyRecord);
        std::memcpy(record_ptr(to), tmp.data(), kPartyRecord);
        return true;
    }
    const auto snapshot = sav_;
    auto fail = [&](const std::string& why) {
        sav_ = snapshot;
        error = why;
        return false;
    };
    if (from.party()) {
        // Equipo → PC: intercambio si la plaza de la caja está ocupada; si no, se deposita.
        if (b) {
            if (b->is_egg() && a && !a->is_egg()) {
                int fighters = 0;
                for (int i = 0; i < party_count(); ++i)
                    if (i != from.slot)
                        if (auto p = get({-1, i}); p && !p->is_egg()) ++fighters;
                if (!fighters) return fail("El equipo debe conservar al menos un Pokémon que no sea un huevo.");
            }
            if (!put(to, *a, error) || !put(from, *b, error)) return fail(error);
            return true;
        }
        if (!remove(from, error)) return fail(error);
        if (!put(to, *a, error)) return fail(error);
        return true;
    }
    // PC → equipo.
    if (b) {
        if (a->is_egg() && !b->is_egg()) {
            int fighters = 0;
            for (int i = 0; i < party_count(); ++i)
                if (i != to.slot)
                    if (auto p = get({-1, i}); p && !p->is_egg()) ++fighters;
            if (!fighters) return fail("El equipo debe conservar al menos un Pokémon que no sea un huevo.");
        }
        if (!put(from, *b, error) || !put(to, *a, error)) return fail(error);
        return true;
    }
    if (party_count() >= kPartyMax) return fail("El equipo ya tiene seis Pokémon.");
    to.slot = party_count();
    if (!put(to, *a, error)) return fail(error);
    if (!remove(from, error)) return fail(error);
    return true;
}

Pk5 Session::create(int species, int level, bool egg) const {
    Pk5 pk;
    std::random_device rd;
    std::mt19937 rng(rd());
    const auto t = trainer();
    const auto* row = catalog_->personal_of(species, 0);
    std::uint32_t pid = rng();
    pid &= ~0x10000u;  // primera habilidad
    pk.set_pid(pid);
    pk.set_species(species);
    pk.set_tid(t.tid);
    pk.set_sid(t.sid);
    pk.set_language(7);
    for (int i = 0; i < party_count(); ++i)
        if (auto p = get({-1, i})) { pk.set_language(p->language()); pk.set_met_location(p->met_location()); break; }
    const int growth = row ? row->growth : 0;
    level = egg ? 1 : clampi(level, 1, 100);
    pk.set_exp(exp_for_level(growth, level));
    pk.set_friendship(egg ? (row ? row->egg_cycles : 20) : (row ? row->base_friendship : 70));
    pk.set_ability(row ? row->abilities[0] : 0);
    pk.set_move(0, kTackle);
    pk.set_pp(0, max_pp(kTackle, 0));
    for (int s = 0; s < 6; ++s) pk.set_iv(static_cast<Stat>(s), static_cast<int>(rng() % 32));
    pk.set_nature(static_cast<int>(rng() % 25));
    const int ratio = row ? row->gender_ratio : 0;
    pk.set_gender(ratio == 255 ? 2 : ratio == 254 ? 1 : ratio == 0 ? 0 : ((pid & 0xFF) < static_cast<std::uint32_t>(ratio) ? 1 : 0));
    pk.set_origin_game(t.version);
    pk.set_ot_name(t.name);
    pk.set_ot_gender(t.gender);
    pk.set_ball(4);
    const auto date = today();
    if (egg) {
        pk.set_egg(true);
        pk.set_nicknamed(true);
        pk.set_nickname(kEggName);
        pk.set_egg_date(date);
        pk.set_egg_location(pk.met_location());
        pk.set_met_level(0);
    } else {
        pk.set_nickname(utf16(catalog_->species_name(species)));
        pk.set_met_date(date);
        pk.set_met_level(level);
    }
    return pk;
}

std::vector<Finding> Session::validate(const Pk5& pk) const {
    std::vector<Finding> out;
    const auto& c = *catalog_;
    auto tech = [&](std::string s) { out.push_back({Severity::Technical, std::move(s)}); };
    auto official = [&](std::string s) { out.push_back({Severity::Official, std::move(s)}); };
    const int sp = pk.species();
    if (!c.valid_species(sp)) tech("La especie " + std::to_string(sp) + " no existe en el catálogo de esta partida.");
    const int form = pk.form();
    if (form > c.max_form(sp)) tech("La forma " + std::to_string(form) + " no existe para " + c.species_name(sp) + ".");
    for (const auto& f : c.forms(sp))
        if (f.form == form && f.battle_only)
            tech("La forma " + std::to_string(form) + " es de combate: el juego no la conserva fuera de él.");
    if (pk.ability() && !c.valid_ability(pk.ability())) tech("La habilidad " + std::to_string(pk.ability()) + " no existe en esta partida.");
    if (pk.ability() > 255 && !c.wide_abilities) tech("La partida no admite habilidades por encima de 255.");
    if (pk.held_item() && !c.valid_item(pk.held_item())) tech("El objeto " + std::to_string(pk.held_item()) + " no existe en esta partida.");
    if (pk.held_item() && c.valid_item(pk.held_item()) && c.items[static_cast<std::size_t>(pk.held_item())].pocket == Pocket::Key)
        tech("Un objeto clave equipado puede impedir usarlo en la historia.");
    std::set<int> seen;
    for (int i = 0; i < 4; ++i) {
        const int m = pk.move(i);
        if (!m) continue;
        if (!c.valid_move(m)) tech("El movimiento " + std::to_string(m) + " no existe en esta partida.");
        else if (pk.pp(i) > max_pp(m, pk.pp_ups(i))) tech("Los PP de " + c.move_name(m) + " superan el máximo.");
        if (!seen.insert(m).second) tech("Movimiento repetido: " + c.move_name(m) + ".");
    }
    if (seen.empty() && !pk.is_egg()) tech("El Pokémon no tiene ningún movimiento.");
    const auto* row = c.personal_of(sp, form);
    if (row && pk.exp() > exp_for_level(row->growth, 100)) tech("La experiencia supera la del nivel 100.");
    int evs = 0;
    for (int s = 0; s < 6; ++s) evs += pk.ev(static_cast<Stat>(s));
    if (evs > 510) official("Suma de EV " + std::to_string(evs) + " (los juegos oficiales permiten 510).");
    if (Catalog::national(sp) > 649) official("Especie posterior a la quinta generación.");
    if (pk.ability() > 164) official("Habilidad posterior a la quinta generación.");
    if (row && pk.ability() && pk.ability() != row->abilities[0] && pk.ability() != row->abilities[1] && pk.ability() != row->abilities[2])
        official("La habilidad no es una de las de su especie en esta partida.");
    for (int i = 0; i < 4; ++i)
        if (pk.move(i) >= 560) { official("Movimiento posterior a la quinta generación."); break; }
    if (pk.held_item() > 638) official("Objeto posterior a la quinta generación.");
    if (pk.owns_extended_word()) official("Usa la extensión de la expansión (habilidad ampliada, menta o forma alta).");
    return out;
}

// --- Bolsa

std::vector<BagEntry> Session::bag(int pocket) const {
    std::vector<BagEntry> out;
    const auto& p = bag_pockets()[static_cast<std::size_t>(pocket)];
    const auto* base = sav_.block(kBag) + p.offset;
    for (int i = 0; i < p.capacity; ++i) {
        const int item = rd16(base + 4 * i), count = rd16(base + 4 * i + 2);
        if (item) out.push_back({item, count, pocket, i});
    }
    return out;
}

bool Session::set_bag_count(int pocket, int index, int count, std::string& error) {
    const auto& p = bag_pockets()[static_cast<std::size_t>(pocket)];
    auto* at = sav_.block(kBag) + p.offset + 4 * index;
    const int item = rd16(at);
    if (!item) { error = "La plaza está vacía."; return false; }
    if (item == catalog_->infinite_candy) { error = "El Caramelo Infinito no se modifica: si faltara, el juego volvería a darlo junto con los huevos."; return false; }
    if (count < 1 || count > p.max_count) { error = "La cantidad debe estar entre 1 y " + std::to_string(p.max_count) + "."; return false; }
    wr16(at + 2, static_cast<std::uint32_t>(count));
    return true;
}

bool Session::add_bag_item(int item, int count, bool allow_key, std::string& error) {
    const auto& c = *catalog_;
    if (!c.valid_item(item)) { error = "Ese objeto no existe en el catálogo de esta partida."; return false; }
    const auto& info = c.items[static_cast<std::size_t>(item)];
    if (info.infinite_candy) { error = "El Caramelo Infinito lo gestiona el juego: no se añade a mano."; return false; }
    if (info.pocket == Pocket::Key && !allow_key) { error = "Los objetos clave se añaden desde las opciones avanzadas."; return false; }
    int pocket = -1;
    for (int i = 0; i < 5; ++i)
        if (bag_pockets()[static_cast<std::size_t>(i)].kind == info.pocket) pocket = i;
    if (pocket < 0) { error = "El objeto no tiene un bolsillo válido."; return false; }
    // El objeto no puede estar en otro bolsillo (el juego lo buscaría en el suyo).
    for (int i = 0; i < 5; ++i)
        for (const auto& e : bag(i))
            if (e.item == item) {
                if (i != pocket) { error = "El objeto ya está en otro bolsillo; no se duplica."; return false; }
                const int next = std::min(e.count + count, bag_pockets()[static_cast<std::size_t>(i)].max_count);
                return set_bag_count(i, e.index, next, error);
            }
    const auto& p = bag_pockets()[static_cast<std::size_t>(pocket)];
    if (count < 1 || count > p.max_count) { error = "La cantidad debe estar entre 1 y " + std::to_string(p.max_count) + "."; return false; }
    auto* base = sav_.block(kBag) + p.offset;
    for (int i = 0; i < p.capacity; ++i)
        if (!rd16(base + 4 * i)) {
            wr16(base + 4 * i, static_cast<std::uint32_t>(item));
            wr16(base + 4 * i + 2, static_cast<std::uint32_t>(count));
            return true;
        }
    error = std::string("El bolsillo «") + p.name + "» está lleno.";
    return false;
}

bool Session::remove_bag_item(int pocket, int index, bool allow_key, std::string& error) {
    const auto& p = bag_pockets()[static_cast<std::size_t>(pocket)];
    auto* base = sav_.block(kBag) + p.offset;
    const int item = rd16(base + 4 * index);
    if (!item) return true;
    if (item == catalog_->infinite_candy) { error = "El Caramelo Infinito no se puede quitar: el juego lo volvería a dar y rellenaría las cajas de huevos."; return false; }
    if (p.kind == Pocket::Key && !allow_key) { error = "Los objetos clave se quitan desde las opciones avanzadas."; return false; }
    // Se compacta el bolsillo, como lo deja el juego.
    for (int i = index; i + 1 < p.capacity; ++i) std::memcpy(base + 4 * i, base + 4 * (i + 1), 4);
    std::memset(base + 4 * (p.capacity - 1), 0, 4);
    if (item <= kFreeSpaceLast) {
        auto* bits = sav_.block(kBag) + kFreeSpace + item / 8;
        *bits = static_cast<std::uint8_t>(*bits & ~(1 << (item % 8)));
    }
    return true;
}

// --- Entrenador

Trainer Session::trainer() const {
    Trainer t;
    const auto* p = sav_.block(kPlayer);
    t.name = read_gen5_string(p + 4, 8);
    t.tid = static_cast<std::uint16_t>(rd16(p + 0x14));
    t.sid = static_cast<std::uint16_t>(rd16(p + 0x16));
    t.version = p[0x1F];
    t.gender = p[0x21];
    t.hours = rd16(p + 0x24);
    t.minutes = p[0x26];
    t.seconds = p[0x27];
    const auto* m = sav_.block(kMisc);
    t.money = rd32(m);
    t.badges = rd32(m + 4);
    t.battle_points = rd16(sav_.block(kSubwayScore));
    return t;
}

bool Session::set_trainer(const Trainer& t, bool advanced, std::string& error) {
    const Trainer old = trainer();
    if (t.name != old.name && (t.name.empty() || t.name.size() > 7)) { error = "El nombre debe tener entre 1 y 7 caracteres."; return false; }
    if (t.money > 9999999) { error = "El dinero máximo es 9.999.999."; return false; }
    if (t.battle_points < 0 || t.battle_points > 9999) { error = "Los Puntos de Batalla van de 0 a 9999."; return false; }
    if (t.hours < 0 || t.hours > 999 || t.minutes < 0 || t.minutes > 59 || t.seconds < 0 || t.seconds > 59) { error = "Tiempo de juego no válido (máximo 999:59:59)."; return false; }
    if (!advanced && (t.tid != old.tid || t.sid != old.sid || t.badges != old.badges || t.gender != old.gender)) {
        error = "TID, SID, sexo y medallas se cambian desde las opciones avanzadas.";
        return false;
    }
    if (t.badges > 0xFF || t.gender < 0 || t.gender > 1) { error = "Valores de medallas o sexo no válidos."; return false; }
    auto* p = sav_.block(kPlayer);
    if (t.name != old.name) write_gen5_string(p + 4, 8, t.name);
    wr16(p + 0x14, t.tid);
    wr16(p + 0x16, t.sid);
    p[0x21] = static_cast<std::uint8_t>(t.gender);
    wr16(p + 0x24, static_cast<std::uint32_t>(t.hours));
    p[0x26] = static_cast<std::uint8_t>(t.minutes);
    p[0x27] = static_cast<std::uint8_t>(t.seconds);
    auto* m = sav_.block(kMisc);
    wr32(m, t.money);
    wr32(m + 4, t.badges);
    wr16(sav_.block(kSubwayScore), static_cast<std::uint32_t>(t.battle_points));
    return true;
}

// --- Pokédex

bool Session::dex_expanded_available() const {
    return catalog_->expansion && (sav_.record_payload(kDexRecord) || sav_.record_state(kDexRecord, sav_.active_bank()) == RecordState::Absent);
}

namespace {
bool bit(const std::uint8_t* p, int i) { return p[i / 8] & (1 << (i % 8)); }
void set_bit(std::uint8_t* p, int i, bool v) {
    if (v) p[i / 8] = static_cast<std::uint8_t>(p[i / 8] | (1 << (i % 8)));
    else p[i / 8] = static_cast<std::uint8_t>(p[i / 8] & ~(1 << (i % 8)));
}
}  // namespace

std::vector<DexEntry> Session::dex() const {
    std::vector<DexEntry> out;
    const auto* d = sav_.block(kPokedex);
    const auto* rec = sav_.record_payload(kDexRecord);
    for (int sp : catalog_->species) {
        DexEntry e;
        e.species = sp;
        if (sp <= kNativeSpecies) {
            e.caught = bit(d + kDexCaught, sp - 1);
            for (int k = 0; k < 4; ++k) e.seen |= bit(d + kDexSeen + kDexBytes * static_cast<std::uint32_t>(k), sp - 1);
        } else {
            e.modern = true;
            if (rec) {
                e.seen = bit(rec->data(), sp);
                e.caught = bit(rec->data() + kDexMap, sp);
            }
        }
        out.push_back(e);
    }
    return out;
}

bool Session::set_dex(int sp, bool seen, bool caught, std::string& error) {
    if (!catalog_->valid_species(sp)) { error = "Especie fuera del catálogo de la partida."; return false; }
    seen = seen || caught;
    if (sp <= kNativeSpecies) {
        auto* d = sav_.block(kPokedex);
        set_bit(d + kDexCaught, sp - 1, caught);
        bool any_seen = false, any_shown = false;
        for (int k = 0; k < 4; ++k) {
            any_seen |= bit(d + kDexSeen + kDexBytes * static_cast<std::uint32_t>(k), sp - 1);
            any_shown |= bit(d + kDexShown + kDexBytes * static_cast<std::uint32_t>(k), sp - 1);
        }
        if (seen && !any_seen) {
            const auto* row = catalog_->personal_of(sp, 0);
            const int kind = row && row->gender_ratio == 254 ? 1 : 0;
            set_bit(d + kDexSeen + kDexBytes * static_cast<std::uint32_t>(kind), sp - 1, true);
            if (!any_shown) set_bit(d + kDexShown + kDexBytes * static_cast<std::uint32_t>(kind), sp - 1, true);
        }
        if (!seen)
            for (int k = 0; k < 4; ++k) {
                set_bit(d + kDexSeen + kDexBytes * static_cast<std::uint32_t>(k), sp - 1, false);
                set_bit(d + kDexShown + kDexBytes * static_cast<std::uint32_t>(k), sp - 1, false);
            }
        return true;
    }
    if (!catalog_->expansion) { error = "Esta partida no tiene Pokédex ampliada."; return false; }
    if (!sav_.record_payload(kDexRecord) && !sav_.create_record(kDexRecord)) {
        error = "El hueco de la Pokédex ampliada está ocupado por otros datos; no se toca.";
        return false;
    }
    auto* rec = sav_.record_payload(kDexRecord);
    const int base_row = sp - kFirstExpansion + 1;
    for (int row : {sp, base_row}) {
        set_bit(rec->data(), row, seen);
        set_bit(rec->data() + kDexMap, row, caught);
    }
    if (!seen)
        for (const auto& f : dex_forms(sp)) {
            set_bit(rec->data(), f.row, false);
            set_bit(rec->data() + kDexMap, f.row, false);
        }
    return true;
}

std::vector<DexForm> Session::dex_forms(int sp) const {
    std::vector<DexForm> out;
    if (!catalog_->expansion || !catalog_->valid_species(sp)) return out;
    const auto* rec = sav_.record_payload(kDexRecord);
    const auto& base = catalog_->personal[static_cast<std::size_t>(sp)];
    for (int f = 1; f < base.form_count; ++f) {
        const int row = base.form_file + f - 1;
        if (base.form_file <= kNativeSpecies || row <= kNativeSpecies || row >= static_cast<int>(kDexMap * 8)) continue;
        DexForm e;
        e.form = f;
        e.row = row;
        if (rec) {
            e.seen = bit(rec->data(), row);
            e.caught = bit(rec->data() + kDexMap, row);
        }
        out.push_back(e);
    }
    return out;
}

bool Session::set_dex_form(int sp, int form, bool seen, bool caught, std::string& error) {
    for (const auto& f : dex_forms(sp)) {
        if (f.form != form) continue;
        if (!sav_.record_payload(kDexRecord) && !sav_.create_record(kDexRecord)) {
            error = "El hueco de la Pokédex ampliada está ocupado por otros datos; no se toca.";
            return false;
        }
        auto* rec = sav_.record_payload(kDexRecord);
        seen = seen || caught;
        set_bit(rec->data(), f.row, seen);
        set_bit(rec->data() + kDexMap, f.row, caught);
        // La especie queda vista (o capturada) en su agregado, como hace el runtime.
        if (seen && sp > kNativeSpecies) {
            set_bit(rec->data(), sp, true);
            if (caught) set_bit(rec->data() + kDexMap, sp, true);
        }
        return true;
    }
    error = "Esa forma no tiene registro ampliado.";
    return false;
}

// --- Historial y cambios

void Session::checkpoint() {
    history_.push_back(sav_);
    if (history_.size() > 64) history_.erase(history_.begin());
}

bool Session::undo() {
    if (history_.empty()) return false;
    sav_ = std::move(history_.back());
    history_.pop_back();
    return true;
}

void Session::discard() {
    sav_.reset();
    history_.clear();
}

std::vector<std::string> Session::changes() const {
    std::vector<std::string> out;
    const auto& c = *catalog_;
    auto describe = [&](const std::uint8_t* raw, bool party) -> std::string {
        if (Pk5::empty_slot(raw, party ? kPartyRecord : kBoxRecord)) return "vacío";
        auto pk = Pk5::decode(raw, party);
        if (!pk) return "registro dañado";
        if (!pk->species()) return "vacío";
        return (pk->is_egg() ? "Huevo de " : "") + c.species_name(pk->species());
    };
    auto pk_diff = [&](const std::uint8_t* a, const std::uint8_t* b, bool party) {
        std::vector<std::string> fields;
        auto pa = Pk5::decode(a, party), pb = Pk5::decode(b, party);
        if (!pa || !pb) return fields;
        if (pa->species() != pb->species()) fields.push_back("especie");
        if (pa->form() != pb->form()) fields.push_back("forma");
        if (pa->ability() != pb->ability()) fields.push_back("habilidad");
        if (pa->held_item() != pb->held_item()) fields.push_back("objeto");
        if (pa->exp() != pb->exp()) fields.push_back("experiencia");
        if (pa->nature() != pb->nature() || pa->mint() != pb->mint()) fields.push_back("naturaleza");
        for (int i = 0; i < 4; ++i)
            if (pa->move(i) != pb->move(i) || pa->pp(i) != pb->pp(i) || pa->pp_ups(i) != pb->pp_ups(i)) { fields.push_back("movimientos"); break; }
        for (int s = 0; s < 6; ++s)
            if (pa->iv(static_cast<Stat>(s)) != pb->iv(static_cast<Stat>(s)) || pa->ev(static_cast<Stat>(s)) != pb->ev(static_cast<Stat>(s))) { fields.push_back("IV/EV"); break; }
        if (pa->nickname() != pb->nickname()) fields.push_back("mote");
        if (pa->is_egg() != pb->is_egg() || pa->friendship() != pb->friendship()) fields.push_back(pb->is_egg() ? "huevo/ciclos" : "amistad");
        if (pa->pid() != pb->pid()) fields.push_back("PID/variocolor");
        if (pa->gender() != pb->gender()) fields.push_back("sexo");
        if (pa->ball() != pb->ball() || pa->met_location() != pb->met_location() || pa->met_level() != pb->met_level() ||
            pa->ot_name() != pb->ot_name() || pa->tid() != pb->tid() || pa->sid() != pb->sid() || pa->met_date() != pb->met_date())
            fields.push_back("datos de origen");
        if (pa->language() != pb->language() || pa->pokerus() != pb->pokerus()) fields.push_back("otros datos");
        if (fields.empty() && std::memcmp(pa->raw().data(), pb->raw().data(), party ? kPartyRecord : kBoxRecord) != 0)
            fields.push_back(party ? "datos de combate" : "otros campos");
        return fields;
    };
    for (int b : sav_.changed_blocks()) {
        if (b >= kBox1 && b < kBox1 + kBoxCount) {
            for (int s = 0; s < kBoxSlots; ++s) {
                SlotRef r{b - kBox1, s};
                const auto* now = record_ptr(r);
                const auto* was = original_record_ptr(r);
                if (std::memcmp(now, was, kBoxRecord) == 0) continue;
                const auto before = describe(was, false), after = describe(now, false);
                std::string line = "Caja " + std::to_string(r.box + 1) + ", plaza " + std::to_string(s + 1) + ": ";
                if (before != after) line += before + " → " + after;
                else {
                    const auto f = pk_diff(was, now, false);
                    line += after + " (";
                    for (std::size_t i = 0; i < f.size(); ++i) line += (i ? ", " : "") + f[i];
                    line += ")";
                }
                out.push_back(line);
            }
        } else if (b == kParty) {
            const auto* now = sav_.block(kParty);
            const auto* was = sav_.original_block(kParty);
            if (rd32(now + 4) != rd32(was + 4)) out.push_back("Equipo: " + std::to_string(rd32(was + 4)) + " → " + std::to_string(rd32(now + 4)) + " Pokémon");
            for (int s = 0; s < kPartyMax; ++s) {
                const auto* n = now + kPartyRecords + kPartyRecord * static_cast<std::size_t>(s);
                const auto* w = was + kPartyRecords + kPartyRecord * static_cast<std::size_t>(s);
                if (std::memcmp(n, w, kPartyRecord) == 0) continue;
                const bool in_now = s < static_cast<int>(rd32(now + 4)), in_was = s < static_cast<int>(rd32(was + 4));
                const auto before = in_was ? describe(w, true) : "vacío", after = in_now ? describe(n, true) : "vacío";
                std::string line = "Equipo, plaza " + std::to_string(s + 1) + ": ";
                if (before != after) line += before + " → " + after;
                else {
                    const auto f = pk_diff(w, n, true);
                    line += after + " (";
                    for (std::size_t i = 0; i < f.size(); ++i) line += (i ? ", " : "") + f[i];
                    line += ")";
                }
                out.push_back(line);
            }
        } else if (b == kBag) {
            for (int p = 0; p < 5; ++p) {
                const auto& pk = bag_pockets()[static_cast<std::size_t>(p)];
                std::map<int, int> before, after;
                for (int i = 0; i < pk.capacity; ++i) {
                    const auto* w = sav_.original_block(kBag) + pk.offset + 4 * i;
                    const auto* n = sav_.block(kBag) + pk.offset + 4 * i;
                    if (rd16(w)) before[rd16(w)] = rd16(w + 2);
                    if (rd16(n)) after[rd16(n)] = rd16(n + 2);
                }
                for (const auto& [item, count] : after)
                    if (!before.count(item)) out.push_back(std::string("Bolsa (") + pk.name + "): + " + c.item_name(item) + " ×" + std::to_string(count));
                    else if (before[item] != count) out.push_back(std::string("Bolsa (") + pk.name + "): " + c.item_name(item) + " ×" + std::to_string(before[item]) + " → ×" + std::to_string(count));
                for (const auto& [item, count] : before)
                    if (!after.count(item)) out.push_back(std::string("Bolsa (") + pk.name + "): − " + c.item_name(item));
            }
        } else if (b == kPlayer) out.push_back("Entrenador: nombre, ID, sexo o tiempo de juego");
        else if (b == kMisc) out.push_back("Entrenador: dinero o medallas");
        else if (b == kSubwayScore) out.push_back("Entrenador: Puntos de Batalla");
        else if (b == kPokedex) out.push_back("Pokédex (especies originales)");
        else out.push_back("Bloque " + std::to_string(b));
    }
    if (sav_.records_changed()) out.push_back("Pokédex ampliada (G5D1)");
    return out;
}

// --- Guardar

Session::SaveResult Session::save(const std::function<bool(std::string&)>& running) {
    SaveResult r;
    if (!changed()) {
        r.ok = true;
        r.message = "No hay cambios: el guardado no se ha tocado.";
        return r;
    }
    std::string detail;
    if (running && running(detail)) {
        r.message = "El juego está abierto. Ciérralo desde el propio juego (guardando si quieres) y vuelve a pulsar Guardar." +
                    (detail.empty() ? std::string{} : " (" + detail + ")");
        return r;
    }
    Bytes disk;
    if (!read_whole_file(path_, disk, 1u << 20) || sha256_hex(disk) != sha_) {
        r.message = "El guardado ha cambiado en disco desde que lo abriste (¿has jugado mientras tanto?). Vuelve a abrirlo; tus cambios no se han aplicado.";
        return r;
    }
    const Bytes image = sav_.build();
    // Validación del resultado: estructura completa, Pokémon descifrables y solo los bloques esperados distintos.
    Sav5 check;
    std::string error;
    if (!check.load(image, error)) {
        r.message = "La validación del resultado falló: " + error + " No se ha escrito nada.";
        return r;
    }
    if (check.active_bank() != sav_.active_bank()) {
        r.message = "La validación del resultado cambió el banco activo. No se ha escrito nada.";
        return r;
    }
    const auto changed = sav_.changed_blocks();
    for (int b = 0; b < kChecksumTable; ++b) {
        const bool differs = std::memcmp(check.block(b), sav_.original_block(b), sav_.block_size(b)) != 0;
        const bool expected = std::find(changed.begin(), changed.end(), b) != changed.end();
        if (differs != expected) {
            r.message = "La validación encontró un bloque modificado inesperadamente (" + std::to_string(b) + "). No se ha escrito nada.";
            return r;
        }
    }
    for (int box = -1; box < kBoxCount; ++box) {
        const int slots = box < 0 ? static_cast<int>(rd32(check.block(kParty) + 4)) : kBoxSlots;
        for (int s = 0; s < slots; ++s) {
            const auto* raw = box < 0 ? check.block(kParty) + kPartyRecords + kPartyRecord * static_cast<std::size_t>(s)
                                      : check.block(kBox1 + box) + kBoxRecord * static_cast<std::size_t>(s);
            const auto* orig = original_record_ptr({box, s});
            const std::size_t size = box < 0 ? kPartyRecord : kBoxRecord;
            if (std::memcmp(raw, orig, size) == 0) continue;  // intacto (incluidos los dañados)
            const auto pk = Pk5::decode(raw, box < 0);
            if (!pk) {
                r.message = "Un Pokémon modificado no supera su checksum. No se ha escrito nada.";
                return r;
            }
            if (pk->species() && !catalog_->valid_species(pk->species())) {
                r.message = "Un Pokémon modificado tiene una especie fuera del catálogo. No se ha escrito nada.";
                return r;
            }
        }
    }
    // Una partida sin empezar (equipo vacío desde el origen) se admite; quedarse sin equipo, no.
    if (rd32(check.block(kParty) + 4) > kPartyMax || (rd32(check.block(kParty) + 4) == 0 && rd32(sav_.original_block(kParty) + 4) != 0)) {
        r.message = "El equipo resultante no es válido. No se ha escrito nada.";
        return r;
    }
    std::error_code ec;
    const auto space = fs::space(path_.parent_path(), ec);
    if (ec || space.available < 8u * 1024 * 1024) {
        r.message = "No hay espacio suficiente en el disco (se necesitan 8 MB). No se ha escrito nada.";
        return r;
    }
    if (!make_backup(path_, disk, r.backup, error)) {
        r.message = error + " No se ha escrito nada.";
        return r;
    }
    if (running && running(detail)) {
        r.message = "El juego se ha abierto mientras se preparaba el guardado. No se ha escrito nada.";
        return r;
    }
    if (!atomic_write(path_, image, error)) {
        r.message = error;
        return r;
    }
    r.ok = r.written = true;
    r.message = "Guardado. Copia previa: " + r.backup.filename().string() + ".";
    // La sesión continúa sobre el archivo nuevo.
    sav_.load(image, error);
    sha_ = sha256_hex(image);
    history_.clear();
    return r;
}

// --- Importar y exportar

bool export_pk5(const Pk5& pk, const Catalog& c, Bytes& out, std::string& reason) {
    std::vector<std::string> lost;
    if (pk.species() > 649) lost.push_back("la especie (" + c.species_name(pk.species()) + ")");
    if (pk.ability() > 164) lost.push_back("la habilidad (" + c.ability_name(pk.ability()) + ")");
    for (int i = 0; i < 4; ++i)
        if (pk.move(i) > 559) { lost.push_back("el movimiento " + c.move_name(pk.move(i))); }
    if (pk.held_item() > 638) lost.push_back("el objeto (" + c.item_name(pk.held_item()) + ")");
    if (pk.owns_extended_word()) lost.push_back("la extensión de la expansión (menta, habilidad ampliada o forma alta)");
    if (c.randomlocke) {
        // En una Randomlocke los IDs nativos pueden tener datos distintos (estadísticas, tipos): solo se avisa.
    }
    if (!lost.empty()) {
        reason = "Un .pk5 estándar no puede representar ";
        for (std::size_t i = 0; i < lost.size(); ++i) reason += (i ? (i + 1 == lost.size() ? " ni " : ", ") : "") + lost[i];
        reason += ". Usa el formato .ekpk5 de Erronka Ports, que no pierde datos.";
        return false;
    }
    out.assign(pk.raw().begin(), pk.raw().begin() + kBoxRecord);
    return true;
}

bool import_pk5(const Bytes& data, Pk5& out, std::string& error) {
    if (data.size() != kBoxRecord && data.size() != kPartyRecord) {
        error = "Un .pk5 debe tener 136 o 220 bytes.";
        return false;
    }
    // .pk5 estándar: descifrado y en orden A-B-C-D. Se comprueba su checksum.
    Pk5 pk;
    std::copy(data.begin(), data.begin() + kBoxRecord, pk.raw().begin());
    std::uint32_t sum = 0;
    for (std::size_t i = 8; i < kBoxRecord; i += 2) sum += rd16(data.data() + i);
    if (static_cast<std::uint16_t>(sum) != rd16(data.data() + 6)) {
        error = "El checksum del .pk5 no coincide: el archivo está dañado o cifrado.";
        return false;
    }
    if (pk.species() < 1 || pk.species() > 649) {
        error = "El .pk5 no contiene una especie de quinta generación válida.";
        return false;
    }
    out = pk;
    return true;
}

std::string export_ekpk5(const Pk5& pk, const Catalog& c) {
    std::ostringstream o;
    Pk5 copy = pk;
    std::array<std::uint8_t, kPartyRecord> raw = copy.raw();
    if (!pk.party()) std::fill(raw.begin() + kBoxRecord, raw.end(), 0);
    o << "{\n  \"format\": \"erronka-ports.pk5\",\n  \"version\": 1,\n";
    o << "  \"edition\": \"" << c.edition << "\",\n  \"gameCode\": \"" << c.game_code << "\",\n";
    o << "  \"randomlocke\": " << (c.randomlocke ? "true" : "false") << ",\n";
    o << "  \"catalog\": \"" << json_escape(c.catalog_id) << "\",\n  \"patchSha256\": \"" << c.patch_sha256 << "\",\n";
    o << "  \"speciesLimit\": " << c.species_limit << ",\n  \"wideAbilities\": " << (c.wide_abilities ? "true" : "false") << ",\n";
    o << "  \"party\": " << (pk.party() ? "true" : "false") << ",\n";
    o << "  \"species\": " << pk.species() << ", \"national\": " << Catalog::national(pk.species()) << ", \"speciesName\": \"" << json_escape(c.species_name(pk.species())) << "\",\n";
    o << "  \"form\": " << pk.form() << ",\n";
    o << "  \"ability\": " << pk.ability() << ", \"abilityName\": \"" << json_escape(c.ability_name(pk.ability())) << "\",\n";
    o << "  \"item\": " << pk.held_item() << ", \"itemName\": \"" << json_escape(c.item_name(pk.held_item())) << "\",\n";
    for (int i = 0; i < 4; ++i)
        o << "  \"move" << i + 1 << "\": " << pk.move(i) << ", \"move" << i + 1 << "Name\": \"" << json_escape(c.move_name(pk.move(i))) << "\",\n";
    o << "  \"record\": \"" << hex(raw.data(), pk.party() ? kPartyRecord : kBoxRecord) << "\",\n";
    o << "  \"recordSha256\": \"" << sha256_hex(Bytes(raw.begin(), raw.begin() + (pk.party() ? kPartyRecord : kBoxRecord))) << "\"\n}\n";
    return o.str();
}

bool import_ekpk5(const std::string& text, const Catalog& c, Pk5& out, std::vector<std::string>& warnings, std::string& error) {
    if (json_field(text, "format") != "erronka-ports.pk5") { error = "No es un archivo .ekpk5 de Erronka Ports."; return false; }
    if (json_field(text, "version") != "1") { error = "Versión de .ekpk5 no compatible."; return false; }
    Bytes raw;
    if (!unhex(json_field(text, "record"), raw) || (raw.size() != kBoxRecord && raw.size() != kPartyRecord)) { error = "El registro del archivo está dañado."; return false; }
    if (sha256_hex(raw) != json_field(text, "recordSha256")) { error = "La huella del registro no coincide: el archivo está dañado."; return false; }
    Pk5 pk;
    std::copy(raw.begin(), raw.end(), pk.raw().begin());
    pk.set_party(raw.size() == kPartyRecord);
    // Comprobación de identidades: los IDs deben significar lo mismo en la partida de destino.
    auto same = [&](const char* id_key, const char* name_key, const std::string& now, const char* label) {
        const auto name = json_field(text, name_key);
        if (!name.empty() && fold(name) != fold(now))
            warnings.push_back(std::string(label) + " " + json_field(text, id_key) + ": «" + name + "» en el origen y «" + now + "» en esta partida.");
    };
    same("species", "speciesName", c.species_name(pk.species()), "Especie");
    same("ability", "abilityName", c.ability_name(pk.ability()), "Habilidad");
    same("item", "itemName", c.item_name(pk.held_item()), "Objeto");
    for (int i = 0; i < 4; ++i) {
        const std::string k = "move" + std::to_string(i + 1);
        same(k.c_str(), (k + "Name").c_str(), c.move_name(pk.move(i)), "Movimiento");
    }
    if (json_field(text, "catalog") != c.catalog_id || json_field(text, "patchSha256") != c.patch_sha256)
        warnings.push_back("El Pokémon viene de otra partida o catálogo: sus estadísticas base y compatibilidades serán las de esta partida.");
    if (!c.valid_species(pk.species())) { error = "La especie " + std::to_string(pk.species()) + " no existe en esta partida."; return false; }
    if (pk.ability() > 255 && !c.wide_abilities) { error = "Esta partida no admite la habilidad ampliada del archivo."; return false; }
    out = pk;
    return true;
}

std::string export_showdown(const Pk5& pk, const Catalog& c, int level) {
    std::ostringstream o;
    const auto nick = utf8(pk.nickname());
    const auto species = c.species_name(pk.species());
    o << (pk.nicknamed() && nick != species ? nick + " (" + species + ")" : species);
    if (pk.gender() == 0 && c.personal_of(pk.species(), 0) && c.personal_of(pk.species(), 0)->gender_ratio != 0) o << " (M)";
    if (pk.gender() == 1 && c.personal_of(pk.species(), 0) && c.personal_of(pk.species(), 0)->gender_ratio != 254) o << " (F)";
    if (pk.held_item()) o << " @ " << c.item_name(pk.held_item());
    o << "\nAbility: " << c.ability_name(pk.ability()) << "\n";
    if (level != 100) o << "Level: " << level << "\n";
    if (pk.shiny()) o << "Shiny: Yes\n";
    if (pk.friendship() != 255) o << "Happiness: " << pk.friendship() << "\n";
    if (pk.form()) o << "Form: " << pk.form() << "\n";
    static const char* stat_names[] = {"HP", "Atk", "Def", "Spe", "SpA", "SpD"};
    static const int showdown_order[] = {0, 1, 2, 4, 5, 3};
    std::string evs, ivs;
    for (int k : showdown_order) {
        const auto s = static_cast<Stat>(k);
        if (pk.ev(s)) evs += (evs.empty() ? "" : " / ") + std::to_string(pk.ev(s)) + " " + stat_names[k];
        if (pk.iv(s) != 31) ivs += (ivs.empty() ? "" : " / ") + std::to_string(pk.iv(s)) + " " + stat_names[k];
    }
    if (!evs.empty()) o << "EVs: " << evs << "\n";
    o << nature_names()[static_cast<std::size_t>(clampi(pk.effective_nature(), 0, 24))] << " Nature\n";
    if (!ivs.empty()) o << "IVs: " << ivs << "\n";
    for (int i = 0; i < 4; ++i)
        if (pk.move(i)) o << "- " << c.move_name(pk.move(i)) << "\n";
    return o.str();
}

bool import_showdown(const std::string& text, const Catalog& c, const Session& session, std::vector<Pk5>& out,
                     std::vector<std::string>& warnings, std::string& error) {
    auto find_species = [&](const std::string& name) {
        for (int sp : c.species) if (fold(c.species_name(sp)) == fold(name)) return sp;
        return 0;
    };
    auto find_move = [&](const std::string& name) {
        for (const auto& m : c.moves) if (!m.name.empty() && fold(m.name) == fold(name)) return m.id;
        return 0;
    };
    auto find_ability = [&](const std::string& name) {
        for (std::size_t i = 1; i < c.ability_names.size(); ++i) if (!c.ability_names[i].empty() && fold(c.ability_names[i]) == fold(name)) return static_cast<int>(i);
        return 0;
    };
    auto find_item = [&](const std::string& name) {
        for (const auto& it : c.items) if (it.exists && fold(it.name) == fold(name)) return it.id;
        return 0;
    };
    std::istringstream in(text);
    std::string line;
    std::vector<std::vector<std::string>> sets(1);
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty()) { if (!sets.back().empty()) sets.emplace_back(); continue; }
        sets.back().push_back(line);
    }
    if (sets.back().empty()) sets.pop_back();
    if (sets.empty()) { error = "El texto no contiene ningún Pokémon."; return false; }
    for (const auto& set : sets) {
        std::string head = set[0], item;
        if (auto at = head.find(" @ "); at != std::string::npos) { item = trim(head.substr(at + 3)); head = trim(head.substr(0, at)); }
        int gender = -1;
        for (const auto& [tag, g] : {std::pair{"(M)", 0}, std::pair{"(F)", 1}})
            if (auto at = head.rfind(tag); at != std::string::npos && at + 3 == head.size()) { gender = g; head = trim(head.substr(0, at)); }
        std::string nick, species = head;
        if (auto open = head.rfind(" ("); open != std::string::npos && head.back() == ')') {
            nick = head.substr(0, open);
            species = head.substr(open + 2, head.size() - open - 3);
        }
        const int sp = find_species(species);
        if (!sp) { error = "Especie desconocida en esta partida: «" + species + "». Los nombres deben estar en español."; return false; }
        int level = 100;
        for (const auto& l : set) if (l.rfind("Level:", 0) == 0) level = clampi(std::atoi(l.c_str() + 6), 1, 100);
        Pk5 pk = session.create(sp, level, false);
        if (gender >= 0) pk.set_gender(gender);
        if (!nick.empty()) { pk.set_nickname(utf16(nick)); pk.set_nicknamed(true); }
        if (!item.empty()) {
            const int id = find_item(item);
            if (id) pk.set_held_item(id); else warnings.push_back("Objeto desconocido: «" + item + "».");
        }
        int move_slot = 0;
        for (std::size_t i = 1; i < set.size(); ++i) {
            const auto& l = set[i];
            if (l.rfind("Ability:", 0) == 0) {
                const int id = find_ability(trim(l.substr(8)));
                if (!id) warnings.push_back("Habilidad desconocida: «" + trim(l.substr(8)) + "».");
                else if (!pk.set_ability(id)) warnings.push_back("La habilidad «" + trim(l.substr(8)) + "» no cabe en este registro.");
            } else if (l.rfind("Shiny:", 0) == 0) {
                pk.set_shiny(lower(trim(l.substr(6))) == "yes");
            } else if (l.rfind("Happiness:", 0) == 0) {
                pk.set_friendship(std::atoi(l.c_str() + 10));
            } else if (l.rfind("Form:", 0) == 0) {
                if (!pk.set_form(std::atoi(l.c_str() + 5))) warnings.push_back("Forma no válida.");
            } else if (l.rfind("EVs:", 0) == 0 || l.rfind("IVs:", 0) == 0) {
                const bool ev = l[0] == 'E';
                std::istringstream parts(l.substr(4));
                std::string part;
                while (std::getline(parts, part, '/')) {
                    std::istringstream p(part);
                    int value = 0;
                    std::string stat;
                    p >> value >> stat;
                    static const std::pair<const char*, Stat> map[] = {{"HP", Stat::Hp}, {"Atk", Stat::Atk}, {"Def", Stat::Def}, {"SpA", Stat::SpA}, {"SpD", Stat::SpD}, {"Spe", Stat::Spe}};
                    for (const auto& [n, s] : map)
                        if (stat == n) { if (ev) pk.set_ev(s, value); else pk.set_iv(s, value); }
                }
            } else if (l.size() > 7 && l.compare(l.size() - 7, 7, " Nature") == 0) {
                const auto name = l.substr(0, l.size() - 7);
                for (int n = 0; n < 25; ++n) if (fold(nature_names()[static_cast<std::size_t>(n)]) == fold(name)) pk.set_nature(n);
            } else if (l[0] == '-' && move_slot < 4) {
                const auto name = trim(l.substr(1));
                const int id = find_move(name);
                if (!id) { warnings.push_back("Movimiento desconocido: «" + name + "»."); continue; }
                pk.set_move(move_slot, id);
                pk.set_pp(move_slot, session.max_pp(id, 0));
                pk.set_pp_ups(move_slot, 0);
                ++move_slot;
            }
        }
        if (move_slot) for (int i = move_slot; i < 4; ++i) { pk.set_move(i, 0); pk.set_pp(i, 0); }
        out.push_back(pk);
    }
    return true;
}

}  // namespace wl::pokemon::savedit
