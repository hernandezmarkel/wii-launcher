#include "wl/pokemon/gen5.h"

#include "wl/mods/json.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#endif

namespace fs = std::filesystem;

namespace wl::pokemon {

namespace {

bool parse(std::string_view text, mods::Json& out, std::size_t max_string = 4096) {
    std::string error;
    mods::JsonLimits limits{64 * 1024, 4, max_string, 256, true};
    return mods::parse_json(std::string(text), out, error, limits) && out.is_object();
}

bool pilot(std::string_view edition) {
    const auto* e = find_edition(edition);
    return e && e->pilot;
}

const char* step_title(const std::string& step) {
    if (step == "import") return "Copiando los archivos y el código de la ROM";
    if (step == "analyze") return "Buscando las funciones del juego";
    if (step == "codegen") return "Traduciendo el código a C";
    if (step == "build") return "Compilando la biblioteca del juego";
    return "Preparando la instalación";
}

Gen5Status read_status(const mods::Json& j) {
    Gen5Status s;
    s.cache = j["cache"].str();
    s.state = j["state"].str();
    s.game = j["game"].str();
    s.game_code = j["game_code"].str();
    s.rom_crc32 = j["rom_crc32"].str();
    s.built_with = j["built_with"].str();
    s.current = j["current"].str();
    s.has_rom = j["has_rom"].boolean();
    return s;
}

}  // namespace

std::string region_name(std::string_view code) {
    if (code.size() != 4) return "Región desconocida";
    switch (code[3]) {
        case 'O': return "Inglés (internacional)";
        case 'E': return "Inglés (América)";
        case 'P': return "Europa";
        case 'S': return "Español";
        case 'F': return "Francés";
        case 'D': return "Alemán";
        case 'I': return "Italiano";
        case 'J': return "Japonés";
        case 'K': return "Coreano";
        default: return "Región desconocida";
    }
}

std::optional<RomIdentity> parse_gen5_inspect(std::string_view json) {
    mods::Json j;
    if (!parse(json, j)) return std::nullopt;
    RomIdentity id;
    id.edition = j["game"].str();  // null en `unsupported`
    id.code = j["game_code"].str();
    id.crc32 = j["rom_crc32"].str();
    id.revision = static_cast<int>(j["revision"].num());
    id.region = region_name(id.code);
    const auto support = j["support"].str();
    if (support == "supported") id.support = RomIdentity::Support::Supported;
    else if (support == "experimental") id.support = RomIdentity::Support::Experimental;
    else if (support == "unsupported") id.support = RomIdentity::Support::Unsupported;
    else return std::nullopt;
    if (id.code.size() != 4 || id.crc32.size() != 8) return std::nullopt;
    if (id.support != RomIdentity::Support::Unsupported && !find_edition(id.edition)) id.support = RomIdentity::Support::Unsupported;
    return id;
}

std::optional<Gen5Status> parse_gen5_status(std::string_view json) {
    mods::Json j;
    if (!parse(json, j) || !j["state"].is_string()) return std::nullopt;
    return read_status(j);
}

std::optional<PortState> gen5_state(const Gen5Status& s) {
    if (s.state == "missing") return PortState::MissingRom;
    if (s.state == "not-built" || s.state == "outdated") return PortState::UpdateAvailable;
    if (s.state == "ready") return PortState::Ready;
    return std::nullopt;
}

Gen5Line parse_gen5_line(std::string_view line) {
    Gen5Line out;
    mods::Json j;
    if (!parse(line, j, 64 * 1024)) return out;
    const auto event = j["event"].str();
    if (event == "step") {
        const auto number = j["number"].num(), steps = j["steps"].num();
        out.kind = Gen5Line::Kind::Step;
        out.message = step_title(j["step"].str());
        if (number > 0 && steps >= number) out.message += " (paso " + std::to_string(number) + " de " + std::to_string(steps) + ")";
    } else if (event == "progress") {
        const auto done = j["done"].num(), total = j["total"].num();
        out.kind = Gen5Line::Kind::Progress;
        out.message = step_title(j["step"].str());
        if (total > 0 && done >= 0 && done <= total) {
            out.progress = static_cast<float>(done) / static_cast<float>(total);
            out.message += " · " + std::to_string(done) + "/" + std::to_string(total);
        }
    } else if (event == "finished") {
        out.kind = Gen5Line::Kind::Finished;
        out.status = read_status(j);
    } else if (event == "failed") {
        out.kind = Gen5Line::Kind::Failed;
        out.diagnostic = j["message"].str();
    } else if (event == "cancelled") {
        out.kind = Gen5Line::Kind::Cancelled;
    }
    return out;
}

std::optional<std::string> merge_gen5_settings(std::string_view current, const DsSettings& s) {
    std::vector<std::pair<std::string, std::string>> wanted;
    switch (s.layout) {
        case ScreenLayout::Single: wanted.push_back({"layout", "\"Single\""}); break;
        case ScreenLayout::Stacked: wanted.push_back({"layout", "\"Stacked\""}); break;
        case ScreenLayout::Separate: wanted.push_back({"layout", "\"Split\""}); break;
        default: break;  // valor del runtime o distribuciones aún no soportadas
    }
    wanted.push_back({"fullscreen", s.fullscreen ? "true" : "false"});
    if (s.resolution >= 0 && s.resolution <= 4) wanted.push_back({"scale", s.resolution == 0 ? "null" : std::to_string(s.resolution)});
    wanted.push_back({"auto_continue", s.continue_saved ? "true" : "false"});

    std::vector<std::string> lines;
    {
        std::string text(current), line;
        for (char c : text) {
            if (c == '\n') { if (!line.empty() && line.back() == '\r') line.pop_back(); lines.push_back(line); line.clear(); }
            else line += c;
        }
        if (!line.empty()) lines.push_back(line);
    }
    while (!lines.empty() && lines.back().find_first_not_of(" \t") == std::string::npos) lines.pop_back();
    if (lines.empty()) lines = {"{", "}"};
    if (lines.front() != "{" || lines.back() != "}") return std::nullopt;
    // Solo se tocan claves de primer nivel (dos espacios de sangría); el resto de líneas queda intacto.
    for (auto& [key, value] : wanted) {
        const std::string prefix = "  \"" + key + "\": ";
        bool found = false;
        for (auto& l : lines) {
            if (l.rfind(prefix, 0) != 0) continue;
            const bool comma = !l.empty() && l.back() == ',';
            const auto rest = l.substr(prefix.size());
            if (rest.find('{') != std::string::npos || rest.find('[') != std::string::npos) return std::nullopt;
            l = prefix + value + (comma ? "," : "");
            found = true;
        }
        if (!found) {
            const bool empty = lines.size() == 2;
            lines.insert(lines.begin() + 1, prefix + value + (empty ? "" : ","));
        }
    }
    std::string out;
    for (const auto& l : lines) out += l + "\n";
    return out;
}

bool is_boundless_generation(std::string_view directory) {
    constexpr std::string_view prefix = "boundless-";
    if (directory.compare(0, prefix.size(), prefix) != 0 || directory.size() != prefix.size() + 64) return false;
    return std::all_of(directory.begin() + prefix.size(), directory.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

int item_table_minimum_capacity(std::string_view table) {
    if (table.size() != 16 + 1024 * 8 || table.compare(0, 4, "G5IT") != 0) return 0;
    if (table[4] == 4) return 106;
    if (table[4] != 5) return 0;
    int capacity = (table[14] || table[15]) ? 108 : 107;
    for (std::size_t id = 639; id < 1024; ++id) {
        const auto row = 16 + id * 8;
        const auto kind = static_cast<unsigned char>(table[row]);
        if (kind == 0x6e) capacity = std::max(capacity, 118);
        if (kind == 0x6f) capacity = std::max(capacity, 119);
        if (kind == 0x70) capacity = std::max(capacity, 120);
        if (kind == 0x71) capacity = std::max(capacity, 121);
        if (kind == 0x72) capacity = std::max(capacity, 122);
        if (kind == 0x73) capacity = std::max(capacity, 123);
        if (kind == 0x74) capacity = std::max(capacity, 124);
        if (kind == 0x75) capacity = std::max(capacity, 125);
        if (kind == 0x76) capacity = std::max(capacity, 126);
        if (kind == 0x77) capacity = std::max(capacity, 127);
        if (kind == 0x78) capacity = std::max(capacity, 128);
        if (kind == 0x79) capacity = std::max(capacity, 129);
        if (kind == 0x7a) capacity = std::max(capacity, 136);  // Mochila Escape
        if (kind == 0x7b || kind == 0x7c) capacity = std::max(capacity, 137);  // Espada y Escudo Oxidados
        if (kind >= 0x7d && kind <= 0x7f) capacity = std::max(capacity, 138);  // Máscaras de Ogerpon
        if (kind >= 0x80 && kind <= 0x86) capacity = std::max(capacity, 139);  // Confites
        if (kind == 0x48) capacity = std::max(capacity, 130);  // Chapa Dorada
        if (kind == 0x49) capacity = std::max(capacity, 131);  // Ente Ball
        if (kind >= 0x4a && kind <= 0x4d) capacity = std::max(capacity, 133);  // Néctares
        if (kind == 0x4e || kind == 0x4f) capacity = std::max(capacity, 134);  // Galanuez
        if (kind == 0x6d) capacity = std::max(capacity, 117);
        if (kind == 0x6c) capacity = std::max(capacity, 116);
        if (kind == 0x6b) capacity = std::max(capacity, 115);
        if (kind == 0x6a) capacity = std::max(capacity, 114);
        if (kind == 0x69) capacity = std::max(capacity, 113);
        if (kind >= 0x65 && kind <= 0x68) capacity = std::max(capacity, 112);
        if ((kind >= 0x60 && kind <= 0x64) || table[row + 1]) capacity = std::max(capacity, 111);
        else if (kind == 0x47) capacity = std::max(capacity, 110);
        else if (kind >= 0x42 && kind <= 0x46) capacity = std::max(capacity, 109);
    }
    return capacity;
}

std::filesystem::path active_expansion_file(const std::filesystem::path& directory) {
    std::ifstream reference(directory / boundless_active_file, std::ios::binary);
    char buffer[sizeof("boundless-") - 1 + 64]{};
    if (reference.read(buffer, sizeof buffer)) {
        const std::string_view name(buffer, sizeof buffer);
        if (reference.peek() == std::char_traits<char>::eof() && is_boundless_generation(name)) {
            auto candidate = directory / std::string(name) / "expansion.g5rp";
            std::error_code ec;
#ifdef _WIN32
            // The generation hash adds 75 characters to the path. Inspect
            // long paths in extended form so the auxiliary files don't appear
            // missing and fall back to a different catalogue.
            auto absolute = fs::absolute(candidate, ec).lexically_normal().make_preferred().wstring();
            if (!ec && absolute.size() + std::wstring_view(L".habilidades").size() >= MAX_PATH &&
                absolute.compare(0, 4, L"\\\\?\\") != 0) {
                candidate = absolute.compare(0, 2, L"\\\\") == 0
                    ? fs::path(L"\\\\?\\UNC\\" + absolute.substr(2))
                    : fs::path(L"\\\\?\\" + absolute);
            }
            ec.clear();
#endif
            if (std::filesystem::is_regular_file(candidate, ec) &&
                std::filesystem::is_regular_file(std::filesystem::path(candidate).concat(".paletas"), ec) &&
                std::filesystem::is_regular_file(std::filesystem::path(candidate).concat(".objetos"), ec) &&
                std::filesystem::is_regular_file(std::filesystem::path(candidate).concat(".habilidades"), ec)) {
                return candidate;
            }
        }
    }
    return directory / "expansion.g5rp";
}

std::string profile_folder(std::string_view id) {
    std::string out;
    for (char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
        out += ok ? c : '_';
        if (out.size() >= 64) break;
    }
    return out.empty() ? "principal" : out;
}

std::filesystem::path previous_run_log(const std::filesystem::path& log, std::size_t k) {
    auto out = log;
    out.replace_extension(k <= 1 ? ".prev.log" : ".prev-" + std::to_string(k) + ".log");
    return out;
}

namespace {
// Deja en `path` solo sus últimos `max_bytes`, empezando tras el primer salto de línea para no partir una línea.
bool keep_tail(const fs::path& path, std::uintmax_t max_bytes) {
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec) return false;
    if (size <= max_bytes) return true;
    std::string tail(static_cast<std::size_t>(max_bytes), '\0');
    {
        std::ifstream in(path, std::ios::binary);
        in.seekg(static_cast<std::streamoff>(size - max_bytes));
        if (!in.read(tail.data(), static_cast<std::streamsize>(tail.size()))) return false;
    }
    if (const auto newline = tail.find('\n'); newline != std::string::npos && newline + 1 < tail.size())
        tail.erase(0, newline + 1);
    auto tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << "[registro recortado: solo el final, " << tail.size() << " de " << size << " bytes]\n" << tail;
        if (!out.flush()) return false;
    }
    fs::rename(tmp, path, ec);
    return !ec;
}
}  // namespace

bool rotate_run_logs(const std::filesystem::path& log, std::size_t keep, std::uintmax_t max_bytes) {
    std::error_code ec;
    bool ok = true;
    if (keep == 0) {
        fs::remove(log, ec);
        return !ec;
    }
    // El más antiguo sobra; los demás bajan un puesto (.prev-4 → .prev-5 … .prev → .prev-2) y el actual pasa a .prev.
    fs::remove(previous_run_log(log, keep), ec);
    ok &= !ec;
    for (std::size_t k = keep; k-- > 1;) {
        const auto from = previous_run_log(log, k);
        if (!fs::exists(from, ec)) continue;
        fs::rename(from, previous_run_log(log, k + 1), ec);
        ok &= !ec;
    }
    if (fs::exists(log, ec)) {
        const auto previous = previous_run_log(log, 1);
        fs::rename(log, previous, ec);
        ok &= !ec && keep_tail(previous, max_bytes);
    }
    return ok;
}

#ifdef _WIN32
namespace {

// Control compartido entre la operación y cancel(): stdin del proceso y su Job Object.
struct Control {
    std::mutex m;
    HANDLE input = nullptr;
    HANDLE job = nullptr;
    bool cancel = false, kill = false;
    std::chrono::steady_clock::time_point cancel_at;
};

struct RunResult {
    bool started = false, timed_out = false, killed = false, overflow = false;
    DWORD exit = static_cast<DWORD>(-1);
    std::string error;
};

std::wstring quote(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\"") == std::wstring::npos) return a;
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') { ++slashes; continue; }
        if (c == L'"') out.append(slashes * 2 + 1, L'\\');
        else out.append(slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}

std::wstring environment(const std::vector<std::pair<std::wstring, std::wstring>>& env) {
    std::vector<std::wstring> vars;
    auto upper = [](std::wstring s) { for (auto& c : s) c = towupper(c); return s; };
    for (const auto& [k, v] : env) vars.push_back(k + L"=" + v);
    if (wchar_t* block = GetEnvironmentStringsW()) {
        for (wchar_t* p = block; *p; p += wcslen(p) + 1) {
            std::wstring entry = p;
            const auto key = upper(entry.substr(0, entry.find(L'=', 1)));
            bool replaced = false;
            for (const auto& [k, v] : env) replaced |= upper(k) == key;
            if (!replaced) vars.push_back(entry);
        }
        FreeEnvironmentStringsW(block);
    }
    std::wstring out;
    for (const auto& v : vars) out += v + L'\0';
    return out + L'\0';
}

// stderr de una operación a su log local. Si el archivo está ocupado (otro proceso con el mismo log) o no se
// puede crear, el diagnóstico va a NUL: un log nunca impide la operación. Se abre también para leer: el runtime
// (gen5-recomp, src/runtime/log_cap.rs) recorta este mismo archivo mientras se juega y conserva su final, así que
// el registro activo no pasa de 8 MB aunque la sesión dure horas. Con un asa solo de escritura no podría leer el
// final y tendría que vaciarlo.
HANDLE open_log(const fs::path& log, SECURITY_ATTRIBUTES& sa) {
    HANDLE h = CreateFileW(log.wstring().c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &sa,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        h = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    return h;
}

// Orden completa para el runtime: los argumentos que lo seleccionan en el ejecutable (Gen5 enlazado en
// erronka-ports.exe arranca como `erronka-ports.exe --runtime gen5 ...`) y después los de gen5.
std::vector<std::wstring> runtime_args(const Gen5Config& config, const std::vector<std::wstring>& args) {
    std::vector<std::wstring> all = config.gen5_args;
    all.insert(all.end(), args.begin(), args.end());
    return all;
}

// Ejecuta sin shell, con argumentos Unicode, stdout por tubería (JSONL), stderr a un log local y stdin
// por tubería para `cancel`. Con `job`, el árbol entero muere si se mata o se cierra el launcher.
RunResult run(const fs::path& exe, const std::vector<std::wstring>& args,
              const std::vector<std::pair<std::wstring, std::wstring>>& env, const fs::path& log,
              int timeout_ms, bool job, const std::function<void(std::string_view)>& on_line,
              const std::shared_ptr<Control>& control) {
    RunResult r;
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE out_r = nullptr, out_w = nullptr, in_r = nullptr, in_w = nullptr;
    std::error_code ec;
    fs::create_directories(log.parent_path(), ec);
    HANDLE err = open_log(log, sa);
    if (!CreatePipe(&out_r, &out_w, &sa, 0) || !CreatePipe(&in_r, &in_w, &sa, 0) || err == INVALID_HANDLE_VALUE) {
        r.error = "No se pudieron preparar las tuberías del proceso.";
        for (HANDLE h : {out_r, out_w, in_r, in_w}) if (h) CloseHandle(h);
        if (err != INVALID_HANDLE_VALUE) CloseHandle(err);
        return r;
    }
    SetHandleInformation(out_r, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0);

    // Solo se heredan las tres asas de este proceso, no las de operaciones simultáneas.
    HANDLE inherit[3] = {in_r, out_w, err};
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> attr_buf(size);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attr_buf.data());
    InitializeProcThreadAttributeList(attrs, 1, 0, &size);
    UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit, nullptr, nullptr);
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = in_r;
    si.StartupInfo.hStdOutput = out_w;
    si.StartupInfo.hStdError = err;
    si.lpAttributeList = attrs;

    std::wstring cmd = quote(exe.wstring());
    for (const auto& a : args) cmd += L" " + quote(a);
    auto block = environment(env);
    PROCESS_INFORMATION pi{};
    const DWORD flags = CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED;
    const BOOL ok = CreateProcessW(exe.wstring().c_str(), cmd.data(), nullptr, nullptr, TRUE, flags, block.data(),
                                   exe.parent_path().wstring().c_str(), &si.StartupInfo, &pi);
    DeleteProcThreadAttributeList(attrs);
    CloseHandle(in_r);
    CloseHandle(out_w);
    CloseHandle(err);
    if (!ok) {
        r.error = "No se pudo iniciar Gen5 Recomp (error " + std::to_string(GetLastError()) + ").";
        CloseHandle(out_r);
        CloseHandle(in_w);
        return r;
    }
    HANDLE job_handle = nullptr;
    if (job) {
        job_handle = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
        info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (job_handle) {
            SetInformationJobObject(job_handle, JobObjectExtendedLimitInformation, &info, sizeof info);
            AssignProcessToJobObject(job_handle, pi.hProcess);
        }
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    r.started = true;
    {
        std::lock_guard lock(control->m);
        control->input = in_w;
        control->job = job_handle;
    }

    // Vigilante: tiempo máximo, cancelación sin respuesta (30 s) y cierre del launcher.
    std::atomic<bool> reading{true};
    std::thread watchdog([&] {
        const auto start = std::chrono::steady_clock::now();
        for (;;) {
            if (WaitForSingleObject(pi.hProcess, 200) == WAIT_OBJECT_0) {
                // Un compilador huérfano puede mantener abierta la tubería: margen de 3 s y se corta.
                for (int i = 0; i < 15 && reading; ++i) Sleep(200);
                if (reading) {
                    if (job_handle) TerminateJobObject(job_handle, 1);
                    CancelIoEx(out_r, nullptr);
                }
                return;
            }
            const auto now = std::chrono::steady_clock::now();
            bool terminate = false;
            {
                std::lock_guard lock(control->m);
                if (control->kill) { terminate = true; r.killed = true; }
                if (control->cancel && now - control->cancel_at > std::chrono::seconds(30)) { terminate = true; r.killed = true; }
            }
            if (timeout_ms > 0 && now - start > std::chrono::milliseconds(timeout_ms)) { terminate = true; r.timed_out = true; }
            if (terminate) {
                if (job_handle) TerminateJobObject(job_handle, 1);
                else TerminateProcess(pi.hProcess, 1);
            }
        }
    });

    std::string pending;
    char buf[4096];
    DWORD got = 0;
    while (ReadFile(out_r, buf, sizeof buf, &got, nullptr) && got) {
        pending.append(buf, got);
        size_t nl;
        while ((nl = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, nl);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            pending.erase(0, nl + 1);
            if (on_line && !line.empty()) on_line(line);
        }
        if (pending.size() > 64 * 1024) {  // línea anómala: no se acumula sin límite
            r.overflow = true;
            pending.clear();
        }
    }
    reading = false;
    WaitForSingleObject(pi.hProcess, INFINITE);
    watchdog.join();
    GetExitCodeProcess(pi.hProcess, &r.exit);
    CloseHandle(pi.hProcess);
    CloseHandle(out_r);
    {
        std::lock_guard lock(control->m);
        control->input = nullptr;
        control->job = nullptr;
    }
    CloseHandle(in_w);
    if (job_handle) CloseHandle(job_handle);
    return r;
}

// Ejecuta el juego: proceso independiente que sobrevive al launcher, sin tuberías.
RunResult play(const fs::path& exe, const std::vector<std::wstring>& args,
               const std::vector<std::pair<std::wstring, std::wstring>>& env, const fs::path& log,
               const std::function<void()>& on_started) {
    RunResult r;
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    std::error_code ec;
    fs::create_directories(log.parent_path(), ec);
    HANDLE err = open_log(log, sa);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    if (err == INVALID_HANDLE_VALUE || nul == INVALID_HANDLE_VALUE) {
        if (err != INVALID_HANDLE_VALUE) CloseHandle(err);
        if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        r.error = "No se pudo preparar el registro local del juego.";
        return r;
    }
    HANDLE inherit[2] = {nul, err};
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> attr_buf(size);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attr_buf.data());
    InitializeProcThreadAttributeList(attrs, 1, 0, &size);
    UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit, nullptr, nullptr);
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = nul;
    si.StartupInfo.hStdOutput = err;
    si.StartupInfo.hStdError = err;
    si.lpAttributeList = attrs;
    std::wstring cmd = quote(exe.wstring());
    for (const auto& a : args) cmd += L" " + quote(a);
    auto block = environment(env);
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(exe.wstring().c_str(), cmd.data(), nullptr, nullptr, TRUE,
                                   CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                                   block.data(), exe.parent_path().wstring().c_str(), &si.StartupInfo, &pi);
    DeleteProcThreadAttributeList(attrs);
    CloseHandle(err);
    CloseHandle(nul);
    if (!ok) {
        r.error = "No se pudo abrir el juego (error " + std::to_string(GetLastError()) + ").";
        return r;
    }
    CloseHandle(pi.hThread);
    r.started = true;
    on_started();
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &r.exit);
    CloseHandle(pi.hProcess);
    return r;
}

struct Active {
    std::uint64_t operation = 0;
    PortAction action = PortAction::Inspect;
    std::shared_ptr<Control> control;
};

struct Shared {
    explicit Shared(Gen5Config c) : config(std::move(c)) {}
    const Gen5Config config;
    std::mutex m;
    std::vector<PortEvent> events;
    std::map<std::string, Active> active;
    std::map<std::string, fs::path> installs;
    std::map<std::string, std::string> inspected;  // edición → SHA-256 de la última ROM inspeccionada
    bool verified = false;
    bool rom_patch = false;
    int rom_patch_version = 0;  // «romPatch» del runtime: 3 admite rangos del ARM9 (lista de MT)
    std::int64_t expansion_capacity = 0;
    int items_format = 0;  // 1: legado, 2: mentas, 3: iconos de megapiedras, 4: IDs hasta 671, 5: hasta 1023
    bool expanded_move_animations = false;
    bool expanded_ability_effects = false;
    bool direct_coliseum = false;
    int dynamic_encounters = 0;  // versión de G5EN que admite el runtime (GEN5_ENCOUNTERS)
    int random_extras = 0;       // versión de G5RX que admite el runtime (GEN5_EXTRAS)
    int wonder_trade = 0;        // versión de G5WT que admite el runtime (GEN5_WONDER_TRADE)
    int b2ma = 0;                // versión de G5BM que admite el runtime (animaciones de movimientos de Boundless)
    std::string version;

    void emit(PortEvent e) {
        std::lock_guard lock(m);
        events.push_back(std::move(e));
    }
    fs::path index(const std::string& edition) const { return config.data_dir / (edition + ".install"); }
    fs::path log(const std::string& edition, const char* what) const { return config.log_dir / (edition + "-" + what + ".log"); }
};

std::vector<std::wstring> with_cc(std::vector<std::wstring> args, const fs::path& compiler) {
    if (!compiler.empty()) args.push_back(L"--cc=" + compiler.wstring());
    args.push_back(L"--json");
    return args;
}

// Comandos breves (`version`, `inspect`, `status`): un único objeto JSON en stdout.
std::optional<std::string> capture(Shared& s, const std::vector<std::wstring>& args, const fs::path& log, int timeout_ms, DWORD* exit = nullptr) {
    std::string last;
    auto control = std::make_shared<Control>();
    auto r = run(s.config.gen5, runtime_args(s.config, args), {}, log, timeout_ms, true, [&](std::string_view line) { last = line; }, control);
    if (exit) *exit = r.exit;
    if (!r.started || r.timed_out || r.overflow || r.exit != 0 || last.empty()) return std::nullopt;
    return last;
}

std::optional<Gen5Status> status_of(Shared& s, const std::string& edition, const fs::path& cache) {
    auto out = capture(s, {L"status", cache.wstring(), L"--json"}, s.log(edition, "status"), 30000);
    if (!out) return std::nullopt;
    auto st = parse_gen5_status(*out);
    if (!st || (st->state != "missing" && st->game != edition)) return std::nullopt;
    return st;
}

bool save_index(Shared& s, const std::string& edition, const fs::path& cache) {
    std::error_code ec;
    fs::create_directories(s.config.data_dir, ec);
    const fs::path target = s.index(edition);
    fs::path tmp = target;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << cache.u8string();
        if (!f.flush()) return false;
    }
    fs::rename(tmp, target, ec);
    return !ec;
}

std::optional<fs::path> load_index(const Shared& s, const std::string& edition) {
    std::ifstream f(s.index(edition), std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(f)), {});
    if (text.empty() || text.size() > 4096) return std::nullopt;
    return fs::u8path(text);
}

void finish(Shared& s, const std::string& edition) {
    std::lock_guard lock(s.m);
    s.active.erase(edition);
}

// SHA-256 local de la ROM (CNG). Vacío si no se puede leer.
std::string sha256_file(const fs::path& path) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::string out;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return out;
    std::ifstream f(path, std::ios::binary);
    if (f && BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
        std::vector<char> buf(1 << 20);
        bool ok = true;
        while (ok && f) {
            f.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            if (f.gcount() > 0) ok = BCryptHashData(hash, reinterpret_cast<PUCHAR>(buf.data()), static_cast<ULONG>(f.gcount()), 0) == 0;
        }
        unsigned char digest[32];
        if (ok && f.eof() && BCryptFinishHash(hash, digest, sizeof digest, 0) == 0) {
            static const char* hex = "0123456789abcdef";
            for (unsigned char b : digest) { out += hex[b >> 4]; out += hex[b & 15]; }
        }
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return out;
}

void do_inspect(Shared& s, PortRequest r) {
    DWORD code = 0;
    auto out = capture(s, {L"inspect", r.local_rom.wstring(), L"--json"}, s.log(r.edition, "inspect"), 120000, &code);
    auto id = out ? parse_gen5_inspect(*out) : std::nullopt;
    if (id) {
        id->sha256 = sha256_file(r.local_rom);
        std::lock_guard lock(s.m);
        s.inspected[r.edition] = id->sha256;
    }
    if (!id) {
        s.emit({EventKind::Failed, r.edition, r.operation,
                code == 1 ? "El archivo no es una imagen de Nintendo DS válida." : "No se pudo inspeccionar la ROM. Revisa el registro local."});
    } else {
        std::string msg;
        if (id->support == RomIdentity::Support::Unsupported) msg = "Esta ROM no es un juego de Pokémon de quinta generación compatible.";
        else if (id->edition != r.edition) msg = "La ROM corresponde a otra edición. Selecciónala en su propia ficha.";
        else if ((id->code == "IRDS" && id->crc32 == "EA70C572") || (id->code == "IRES" && id->crc32 == "06CE7DD3"))
            msg = "ROM española verificada. Activa un paquete de expansión de esta misma edición.";
        else if (id->support == RomIdentity::Support::Experimental)
            msg = "ROM reconocida. Esta revisión aún es experimental.";
        else msg = "ROM reconocida para el port base. La expansión de la beta requiere una ROM española verificada.";
        s.emit({EventKind::Inspected, r.edition, r.operation, msg, {}, id});
    }
    finish(s, r.edition);
}

void do_build(Shared& s, PortRequest r, std::shared_ptr<Control> control) {
    std::vector<std::wstring> args;
    const auto& compiler = r.compiler.empty() ? s.config.cc : r.compiler;
    if (r.action == PortAction::Install) {
        // La ROM que se instala debe ser exactamente la inspeccionada: nunca se sustituye por otra.
        std::string expected;
        {
            std::lock_guard lock(s.m);
            expected = s.inspected[r.edition];
        }
        if (expected.empty() || sha256_file(r.local_rom) != expected) {
            s.emit({EventKind::Failed, r.edition, r.operation, "La ROM ha cambiado desde la inspección. Vuelve a seleccionarla."});
            finish(s, r.edition);
            return;
        }
        args = with_cc({L"install", r.local_rom.wstring(), L"--data-dir=" + s.config.data_dir.wstring()}, compiler);
    } else {
        fs::path cache;
        {
            std::lock_guard lock(s.m);
            cache = s.installs[r.edition];
        }
        args = with_cc({L"update", cache.wstring()}, compiler);
    }
    Gen5Line terminal;
    const auto log = s.log(r.edition, "build");
    auto res = run(s.config.gen5, runtime_args(s.config, args), {}, log, 0, true, [&](std::string_view text) {
        auto line = parse_gen5_line(text);
        if (line.kind == Gen5Line::Kind::Step) s.emit({EventKind::Phase, r.edition, r.operation, line.message});
        else if (line.kind == Gen5Line::Kind::Progress) s.emit({EventKind::Progress, r.edition, r.operation, line.message, line.progress});
        else if (line.kind != Gen5Line::Kind::Ignored) terminal = std::move(line);
    }, control);
    if (!terminal.diagnostic.empty())
        std::ofstream(log, std::ios::binary | std::ios::app) << "Gen5: " << terminal.diagnostic << '\n';
    bool cancelled;
    {
        std::lock_guard lock(control->m);
        cancelled = control->cancel;
    }
    if (terminal.kind == Gen5Line::Kind::Cancelled && res.exit == 2) {
        s.emit({EventKind::Cancelled, r.edition, r.operation, "Cancelación confirmada. Al reintentar se reutiliza lo ya compilado."});
    } else if (terminal.kind == Gen5Line::Kind::Finished && res.exit == 0 && terminal.status && !terminal.status->cache.empty()) {
        // Ready solo tras comprobar el estado postoperación con un `status` independiente.
        const fs::path cache = fs::u8path(terminal.status->cache);
        auto st = status_of(s, r.edition, cache);
        if (st && st->state == "ready" && st->game == r.edition && st->has_rom && save_index(s, r.edition, cache)) {
            {
                std::lock_guard lock(s.m);
                s.installs[r.edition] = cache;
            }
            s.emit({EventKind::Ready, r.edition, r.operation, "Instalación lista y verificada."});
        } else {
            s.emit({EventKind::Failed, r.edition, r.operation, "La instalación terminó pero no superó la verificación. Reintenta."});
        }
    } else if (cancelled && res.killed) {
        s.emit({EventKind::Cancelled, r.edition, r.operation, "La operación no respondió y se detuvo. Al reintentar se reutiliza lo ya compilado."});
    } else if (!res.started) {
        s.emit({EventKind::Failed, r.edition, r.operation, res.error});
    } else if (terminal.diagnostic.rfind("incompatible compiler target:", 0) == 0) {
        s.emit({EventKind::Failed, r.edition, r.operation,
                "El compilador no genera código para Windows x64. Elige el GCC de MinGW-w64 UCRT64."});
    } else if (terminal.diagnostic.find("program not found") != std::string::npos ||
               terminal.diagnostic.rfind("compiler not found:", 0) == 0) {
        s.emit({EventKind::Failed, r.edition, r.operation,
                "No se encontró GCC. Instala MinGW-w64 x64 o pulsa Elegir gcc.exe."});
    } else if (terminal.diagnostic.rfind("compiler check failed:", 0) == 0) {
        s.emit({EventKind::Failed, r.edition, r.operation,
                "GCC no pudo iniciarse correctamente. Revisa las dependencias de MinGW-w64 y el registro local."});
    } else {
        s.emit({EventKind::Failed, r.edition, r.operation,
                "La compilación falló. Consulta el registro de compilación en los logs de Pokémon."});
    }
    finish(s, r.edition);
}

bool has_wide_ability_header(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    char header[4];
    return in.read(header, sizeof header) && std::string_view(header, sizeof header) == "G5AB";
}

int wide_item_table_capacity(const fs::path& path, int format) {
    std::ifstream in(path, std::ios::binary);
    char table[16 + 1024 * 8];
    if (!in.read(table, sizeof table) || in.peek() != std::char_traits<char>::eof() || table[4] != format)
        return 0;
    return item_table_minimum_capacity(std::string_view(table, sizeof table));
}

// Texto de un cierre inesperado. 70: el juego se detuvo por un estado que no sabe manejar; 71: fallo interno;
// otro código: Windows cerró el proceso (por ejemplo 0xC0000005). Siempre hay informe en logs\crash.
std::string unexpected_exit_text(long long code) {
    char hex[32];
    std::snprintf(hex, sizeof hex, "0x%08llX", static_cast<unsigned long long>(code) & 0xFFFFFFFFull);
    const std::string what = code == 70 ? "se detuvo por un error del juego" : code == 71 ? "tuvo un fallo interno" : "se cerró de forma inesperada";
    return "El juego " + what + " (código " + (code == 70 || code == 71 ? std::to_string(code) : std::string(hex)) +
           "). Tu última partida guardada está a salvo. Usa «Exportar informe de errores» para enviarlo al equipo.";
}

// Motivo en español que el runtime escribe cuando el Coliseo no puede emparejar las dos partidas (Gen5 BUG-02:
// línea «gen5: coliseo incompatible: …»). Vacío si no hay. Se queda con la última línea de la sesión.
std::string coliseum_refusal(const std::string& log) {
    static constexpr std::string_view kMarker = "gen5: coliseo incompatible: ";
    const auto at = log.rfind(kMarker);
    if (at == std::string::npos) return {};
    const auto from = at + kMarker.size();
    auto reason = log.substr(from, log.find('\n', from) == std::string::npos ? std::string::npos : log.find('\n', from) - from);
    while (!reason.empty() && (reason.back() == '\r' || reason.back() == ' ')) reason.pop_back();
    return reason;
}

// Contexto para los informes de crash: versiones, edición, modo y partida. Sin rutas ni datos del jugador.
std::wstring crash_context(Shared& s, const PortRequest& r, bool random) {
    std::string text = s.config.crash_context;
    if (!text.empty() && text.back() != '\n') text += '\n';
    {
        std::lock_guard lock(s.m);
        text += "runtime=" + s.version + "\nexpansionCapability=" + std::to_string(s.expansion_capacity) + "\n";
    }
    text += "edition=" + r.edition + "\nslot=" + profile_folder(r.profile_id) + "\nmode=" +
            (r.coliseum ? "coliseo" : random ? "randomlocke" : "normal") + "\n";
    std::wstring out;
    for (unsigned char c : text) out += c < 0x80 ? static_cast<wchar_t>(c) : L'?';
    return out;
}

void do_play(Shared& s, PortRequest r) {
    fs::path cache;
    bool runtime_has_patch, runtime_has_coliseum;
    int runtime_encounters = 0;
    int runtime_extras = 0;
    int runtime_wonder = 0;
    int runtime_rom_patch = 0;
    bool runtime_has_expanded_move_animations;
    bool runtime_has_expanded_ability_effects;
    int runtime_items_format;
    std::int64_t runtime_expansion_capacity;
    {
        std::lock_guard lock(s.m);
        cache = s.installs[r.edition];
        runtime_has_patch = s.rom_patch;
        runtime_has_coliseum = s.direct_coliseum;
        runtime_encounters = s.dynamic_encounters;
        runtime_extras = s.random_extras;
        runtime_wonder = s.wonder_trade;
        runtime_rom_patch = s.rom_patch_version;
        runtime_has_expanded_move_animations = s.expanded_move_animations;
        runtime_has_expanded_ability_effects = s.expanded_ability_effects;
        runtime_items_format = s.items_format;
        runtime_expansion_capacity = s.expansion_capacity;
    }
    auto st = status_of(s, r.edition, cache);
    if (!st || st->state != "ready") {
        s.emit({EventKind::Failed, r.edition, r.operation, "La instalación necesita actualizarse antes de jugar."});
        finish(s, r.edition);
        return;
    }
    // Guardado por edición y perfil, fuera de la caché: reinstalar o actualizar nunca lo toca.
    const auto edition_dir = s.config.state_root / r.edition;
    const auto state_dir = edition_dir / profile_folder(r.profile_id);
    std::error_code ec;
    std::vector<std::wstring> args{L"run", cache.wstring()};
    if (r.coliseum) {
        auto reject = [&](const char* message) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation, message});
            finish(s, r.edition);
        };
        if (!runtime_has_coliseum || (st->game_code != "IRDS" && st->game_code != "IRES")) {
            reject("El Coliseo directo requiere un Gen5 actualizado y una edición española.");
            return;
        }
        const auto& link = *r.coliseum;
        if (link.port < 1 || link.port > 65535) {
            reject("El puerto TCP del Coliseo debe estar entre 1 y 65535.");
            return;
        }
        if (fs::file_size(state_dir / "save.bin", ec) != 512 * 1024 || ec) {
            reject("Guarda la partida en el juego antes de entrar al Coliseo.");
            return;
        }
        const auto number = std::to_wstring(link.port);
        if (link.host_address) {
            std::string ip = *link.host_address;
            if (ip.size() >= 2 && ip.front() == '[' && ip.back() == ']')
                ip = ip.substr(1, ip.size() - 2);
            if (ip.empty() || ip.size() > 45 || ip.find_first_not_of("0123456789abcdefABCDEF.:") != std::string::npos) {
                reject("Introduce la dirección IPv4 o IPv6 del anfitrión.");
                return;
            }
            if (ip.find(':') != std::string::npos) ip = "[" + ip + "]";
            args.push_back(L"--coliseo-join=" + std::wstring(ip.begin(), ip.end()) + L":" + number);
        } else {
            args.push_back(L"--coliseo-host=" + number);
        }
        args.push_back(L"--continue");
        if (link.doubles) args.push_back(L"--coliseo-doubles");
    }
    const auto random_dir = state_dir / "random";
    const auto patch_file = random_dir / "run.g5rp";
    const auto manifest_file = random_dir / "run.json";
    std::string migration_notice;
    if (s.config.prepare_random && fs::exists(patch_file, ec) && fs::exists(manifest_file, ec) &&
        !s.config.prepare_random(random_dir, cache / "rom.nds", migration_notice)) {
        s.emit({EventKind::PlayRejected, r.edition, r.operation, migration_notice});
        finish(s, r.edition);
        return;
    }
    if (!migration_notice.empty()) s.emit({EventKind::Phase, r.edition, r.operation, migration_notice});
    const bool has_patch = fs::exists(patch_file, ec);
    const bool has_manifest = fs::exists(manifest_file, ec);
    const bool requires_random = r.requires_random || r.profile_id.rfind("random-", 0) == 0;
    std::wstring patch, species_limit, icon_palettes, fairy, ability_map, items, encounters, extras, wonder;
    if (requires_random || has_patch || has_manifest) {
        if (!runtime_has_patch) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation, "Este runtime de Gen5 no admite el parche de Randomlocke."});
            finish(s, r.edition);
            return;
        }
        mods::Json manifest;
        std::string error;
        const auto size = fs::file_size(manifest_file, ec);
        bool parsed = false;
        if (has_patch && has_manifest && !ec && size <= 256 * 1024) {
            std::ifstream input(manifest_file, std::ios::binary);
            std::string text(static_cast<std::size_t>(size), '\0');
            if (input.read(text.data(), static_cast<std::streamsize>(text.size())))
                parsed = mods::parse_json(text, manifest, error, {256 * 1024, 6, 128 * 1024, 4096});
        }
        const std::string expected = manifest["patchSha256"].str();
        if (!parsed || manifest["kind"].str() != "wii-launcher.pokemon.randomrun" ||
            manifest["gameCode"].str() != st->game_code || manifest["edition"].str() != r.edition ||
            (manifest.has("romCrc32") && manifest["romCrc32"].str() != st->rom_crc32) ||
            (manifest.has("minimumExpansion") && manifest["minimumExpansion"].num() <= 0) ||
            expected.size() != 64 || expected != sha256_file(patch_file)) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation,
                "El parche de esta Randomlocke falta, no coincide con la instalación o está dañado. La partida se conserva."});
            finish(s, r.edition);
            return;
        }
        const auto species_limit_id = manifest["speciesLimit"].num();
        auto minimum_expansion = manifest["minimumExpansion"].num();
        // Los manifests antiguos de expansión también necesitan registrar las capturas modernas.
        if (species_limit_id > 649)
            minimum_expansion = std::max(minimum_expansion, static_cast<std::int64_t>(gen5_dex_capacity));
        if (minimum_expansion > runtime_expansion_capacity) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation,
                "Actualiza Gen5 y el port para usar los recursos de esta Randomlocke. Se necesita la capacidad " +
                std::to_string(minimum_expansion) + ". La partida se conserva."});
            finish(s, r.edition);
            return;
        }
        if (manifest["romPatch"].num() > runtime_rom_patch) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation,
                "Actualiza Gen5 y el port para usar las MT de esta Randomlocke. La partida se conserva."});
            finish(s, r.edition);
            return;
        }
        if (manifest["expandedMoveAnimations"].boolean() && !runtime_has_expanded_move_animations) {
            s.emit({EventKind::PlayRejected, r.edition, r.operation,
                "Actualiza Gen5 para usar los movimientos modernos de esta Randomlocke. La partida se conserva."});
            finish(s, r.edition);
            return;
        }
        patch = patch_file.wstring();
        // Partida con la expansión: límite de especies y paletas de iconos para los ganchos del runtime.
        if (species_limit_id > 649 && species_limit_id < 2048)
            species_limit = std::to_wstring(static_cast<int>(species_limit_id));
        const auto palette_table = random_dir / "iconos.bin";
        if (manifest.has("palettesSha256")) {
            const auto expected_palettes = manifest["palettesSha256"].str();
            if (expected_palettes.size() != 64 || expected_palettes != sha256_file(palette_table)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "La tabla de paletas de iconos falta o está dañada. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
        }
        if (fs::is_regular_file(palette_table, ec)) icon_palettes = palette_table.wstring();
        const auto ability_table = random_dir / "habilidades.bin";
        const bool wide_abilities = has_wide_ability_header(ability_table);
        if (wide_abilities || manifest.has("abilitiesSha256") || manifest.has("abilitiesFormat")) {
            const auto expected_abilities = manifest["abilitiesSha256"].str();
            if (!wide_abilities || !runtime_has_expanded_ability_effects || manifest["abilitiesFormat"].num() != 2 ||
                expected_abilities.size() != 64 || expected_abilities != sha256_file(ability_table)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "La tabla de habilidades falta, está dañada o requiere actualizar Gen5. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
        }
        if (fs::is_regular_file(ability_table, ec)) ability_map = ability_table.wstring();
        const auto item_table = random_dir / "objetos.bin";
        if (manifest.has("itemsSha256") || manifest["itemsFormat"].num() >= 4) {
            const auto expected_items = manifest["itemsSha256"].str();
            // Los primeros manifiestos con huella usaban G5IT v1.
            const auto items_format = manifest.has("itemsFormat") ? manifest["itemsFormat"].num() : 1;
            const auto capacity = items_format == 4 || items_format == 5
                ? wide_item_table_capacity(item_table, static_cast<int>(items_format)) : 0;
            if (items_format < 1 || items_format > 5 || items_format > runtime_items_format ||
                (items_format >= 4 && (!capacity || capacity > runtime_expansion_capacity)) ||
                expected_items.size() != 64 || expected_items != sha256_file(item_table)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "La tabla de objetos falta, está dañada o requiere actualizar Gen5. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
        }
        if (fs::is_regular_file(item_table, ec)) items = item_table.wstring();
        // Encuentros dinámicos: la tabla de candidatos tiene que estar y coincidir; sin ella no se juega.
        if (manifest.has("encountersSha256")) {
            const auto encounter_table = random_dir / "encuentros.bin";
            const auto expected_encounters = manifest["encountersSha256"].str();
            if (manifest["encountersFormat"].num() != 1 || runtime_encounters < 1) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "Actualiza Gen5 para usar los encuentros dinámicos de esta Randomlocke. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            if (expected_encounters.size() != 64 || expected_encounters != sha256_file(encounter_table)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "La tabla de encuentros dinámicos falta o está dañada. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            encounters = encounter_table.wstring();
        }
        // Extras de la Randomlocke: Caramelo Infinito y huevos de las cajas 4 y 5 (el runtime los da una vez).
        if (manifest.has("extrasSha256")) {
            const auto extras_file = random_dir / "extras.bin";
            const auto expected_extras = manifest["extrasSha256"].str();
            if (manifest["extrasFormat"].num() != 1 || runtime_extras < 1) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "Actualiza Gen5 para usar el Caramelo Infinito y los huevos de esta Randomlocke. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            if (expected_extras.size() != 64 || expected_extras != sha256_file(extras_file)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "El archivo de extras de la Randomlocke falta o está dañado. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            extras = extras_file.wstring();
        }
        // Intercambios prodigiosos: lista de especies que el runtime sortea en cada intercambio con un personaje.
        if (manifest.has("wonderTradeSha256")) {
            const auto wonder_file = random_dir / "intercambios.bin";
            const auto expected_wonder = manifest["wonderTradeSha256"].str();
            if (manifest["wonderTradeFormat"].num() != 1 || runtime_wonder < 1) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "Actualiza Gen5 para usar los intercambios prodigiosos de esta partida. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            if (expected_wonder.size() != 64 || expected_wonder != sha256_file(wonder_file)) {
                s.emit({EventKind::PlayRejected, r.edition, r.operation,
                    "La lista de intercambios prodigiosos falta o está dañada. La partida se conserva."});
                finish(s, r.edition);
                return;
            }
            wonder = wonder_file.wstring();
        }
        // "fairy": 1 = tabla de tipos con Hada; mayor que 1 = además el archivo de la paleta de los botones Hada.
        if (const auto f = manifest["fairy"]; f.is_bool() ? f.boolean() : f.num() >= 1) fairy = std::to_wstring(f.is_bool() ? 1 : static_cast<int>(f.num()));
    }
    ec.clear();
    fs::create_directories(state_dir, ec);
    if (ec) {
        s.emit({EventKind::Failed, r.edition, r.operation, "No se pudo crear la carpeta de guardado."});
        finish(s, r.edition);
        return;
    }
    // Ajustes del launcher → pc-settings.json, antes de abrir el juego (nunca con el juego abierto).
    const auto settings_file = edition_dir / "pc-settings.json";
    if (r.settings) {
        std::string current;
        {
            std::ifstream f(settings_file, std::ios::binary);
            current.assign(std::istreambuf_iterator<char>(f), {});
        }
        if (auto merged = merge_gen5_settings(current, *r.settings)) {
            fs::path tmp = settings_file;
            tmp += ".tmp";
            bool ok;
            {
                std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
                f << *merged;
                ok = static_cast<bool>(f.flush());
            }
            if (ok) fs::rename(tmp, settings_file, ec);
        }
    }
    const std::vector<std::pair<std::wstring, std::wstring>> env{
        {L"GEN5_STATE_DIR", state_dir.wstring()},
        {L"GEN5_SETTINGS_FILE", settings_file.wstring()},
        {L"GEN5_ROM_PATCH", patch},
        {L"GEN5_SPECIES_LIMIT", species_limit},
        {L"GEN5_ICON_PALETTES", icon_palettes},
        {L"GEN5_FAIRY", fairy},
        {L"GEN5_ABILITY_MAP", ability_map},
        {L"GEN5_ITEMS", items},
        {L"GEN5_ENCOUNTERS", encounters},
        {L"GEN5_EXTRAS", extras},
        {L"GEN5_WONDER_TRADE", wonder},
        {L"GEN5_CRASH_DIR", (s.config.log_dir / "crash").wstring()},
        {L"GEN5_CRASH_CONTEXT", crash_context(s, r, !patch.empty())}};
    // Se conservan los registros de las últimas partidas (rotate_run_logs): antes solo quedaba la anterior y
    // un cierre se perdía si el jugador abría el juego dos veces para comprobarlo (BUG-07).
    const auto run_log = s.log(r.edition, r.coliseum ? "coliseo" : "run");
    rotate_run_logs(run_log);
    auto res = play(s.config.gen5, runtime_args(s.config, args), env, run_log,
                    [&] { s.emit({EventKind::Started, r.edition, r.operation, "Jugando."}); });
    if (!res.started) {
        s.emit({EventKind::Failed, r.edition, r.operation, res.error});
    } else {
        std::string text = res.exit == 0 ? "Partida cerrada." : unexpected_exit_text(res.exit);
        std::string log;
        if (r.coliseum) {
            std::ifstream f(run_log, std::ios::binary);
            log.assign(std::istreambuf_iterator<char>(f), {});
        }
        // BUG-02: si el runtime no pudo emparejar las dos partidas, explica por qué en español (versión del port,
        // formato o datos de la expansión). En el campo el juego sigue abierto, así que vale también con salida 0.
        if (const auto refused = coliseum_refusal(log); !refused.empty()) {
            text = "El Coliseo no pudo empezar: " + refused;
        } else if (res.exit != 0 && r.coliseum) {
            // El Coliseo directo espera al otro jugador antes de abrir el juego: si no llega, dilo claro.
            if (log.find("no Coliseum peer answered") != std::string::npos)
                text = r.coliseum->host_address
                    ? "No se pudo conectar con el anfitrión del Coliseo. Comprueba que ya lo haya abierto, "
                      "la IP y el puerto, y que su cortafuegos permita Erronka Ports."
                    : "Nadie se unió al Coliseo en 60 segundos. Comprueba que el otro jugador use tu IP y "
                      "el mismo puerto, y que el cortafuegos de Windows permita Erronka Ports.";
            else if (log.find("private battle link:") != std::string::npos)
                text = "Se perdió la conexión del Coliseo con el otro jugador. Tu partida guardada está a salvo.";
        }
        s.emit({EventKind::Exited, r.edition, r.operation, text});
    }
    finish(s, r.edition);
}

void bootstrap(std::shared_ptr<Shared> s) {
    auto out = capture(*s, {L"version", L"--json"}, s->config.log_dir / "version.log", 30000);
    mods::Json j;
    if (!out || !parse(*out, j) || j["version"].str().empty()) return;  // sin runtime verificado: todo desactivado
    {
        std::lock_guard lock(s->m);
        s->verified = true;
        s->version = j["version"].str();
        s->direct_coliseum = j["directColiseum"].boolean();
        s->dynamic_encounters = static_cast<int>(j["dynamicEncounters"].num());
        s->random_extras = static_cast<int>(j["randomExtras"].num());
        s->wonder_trade = static_cast<int>(j["wonderTrade"].num());
        s->b2ma = static_cast<int>(j["b2ma"].num());
        // El fork del relevo es anterior al campo de capacidad de las versiones posteriores.
        s->rom_patch = j["romPatch"].num() >= 1 || s->version == "0.1.0+7b6e94e268";
        s->rom_patch_version = static_cast<int>(j["romPatch"].num());
        if (j["romPatch"].num() >= 2) {
            const auto expansion = j["expansion"].num();
            s->expansion_capacity = expansion;
            s->items_format = expansion >= 107 ? 5 : expansion >= 106 ? 4 : expansion >= 20 ? 3 : expansion >= 8 ? 2 : expansion >= 6 ? 1 : 0;
            s->expanded_move_animations = expansion >= 10;
            // 13: ningún llamador conocido estrecha a un byte una habilidad mayor que 255.
            // 23: efecto propio de Transistor, Sal Purificadora, Carga Rocosa y Cortante, que se sortean.
            // 24: Antibalas usa los manejadores de Insonorizar con su lista de bombas.
            // 25: Pompa y Sal Purificadora conservan los manejadores de Velo Agua y Defensa Hoja.
            // 26: las pieles y Voz Fluida usan el manejador de Normalidad; Primer Auxilio, la prioridad.
            // 27: Firmeza, Hidrorrefuerzo y Combustible usan el manejador de Justiciero.
            // 28: Pulso Cura con Megadisparador cura tres cuartos.
            // 29: auras, Rompeaura y el aliado de Alma Acerada, con Más como donante para estar en el campo.
            // 30: Termoconversión, Cuerpo Horneado, Surcavientos y Geofagia (donantes con tipo propio).
            // 31: Tesoros del Desastre, Batería y Fuente Energía.
            // 32: 18 movimientos nuevos usan los manejadores de un movimiento de Gen V con su mecánica.
            // 33: ocho donantes de movimiento más; Nitrochoque y Electroderrape potencian lo supereficaz.
            // 34: Plancha Voladora, Liofilización y Mil Flechas cambian la eficacia de tipos.
            // 35: el granizo actúa como la nieve de Gen IX; Paisaje Nevado y Fría Acogida la invocan.
            // 36: Quitanieves usa Nado Rápido con la nieve.
            // 37: Baba, Rizos Rebeldes, Cólera, Vigilante, Monotema, Regia Presencia y Cuerpo Vívido.
            // 38: Mar del Albor, Tierra del Ocaso y Ráfaga Delta.
            // 39: Ensañamiento.
            // 40: Revés.
            // 41: Psicocolmillo rompe pantallas como Demolición.
            // 42: Electropico, Branquibocado, Prensa Metálica e Hidrovapor.
            // 43: Pelusa.
            // 44: Fuerza G con Gravedad y Láser Veleidoso.
            // 45: Lariat Oscuro (Guardia Baja) y Paso Dimensional (Amago).
            // 46: Plancha Corporal ataca con la Defensa.
            // 47: Tenacidad, Ultraimpulso, Espada Indómita y Escudo Recio.
            // 48: Coránima, Relincho Blanco y Relincho Negro.
            // 49: Cerco Dimensión, Golpe Fantasma y Cuchilla Solar.
            // 50: campos de Gen IX (movimientos de campo, potencias y textos) y Cólera Ardiente.
            // 51: Cola Surf.
            // 52: donantes de Trueno Súbito, Palma Rauda, Limpieza General, Bálsamo Osado, Rayo Meteórico, Electrorrayo y Recogearena.
            // 53: Cambiapoder, Decalcomanía, Escaramuza, Cura Selvática y Plegaria Lunar.
            // 54: Homenaje Póstumo.
            // 55: Puño Furia.
            // 56: Desahogo.
            // 57: Campos de Niebla y Eléctrico impiden problemas de estado.
            // 58: Mutatipo y Líbero.
            // 59: Mimetismo.
            // 60: tipo de Danza Despertar y Pulso Campo.
            // 61: Campo Psíquico frente a movimientos con prioridad.
            // 62: Poltergeist, Rodillo de Acero sin campo, Llama Final y Electropalmas.
            // 63: Cambiavelocidad, Reversión, Polvo Mágico, Gas Corrosivo, Trampa Venenosa y Robasombra.
            // 64: Alquitranazo, Electrificación, Cortina Plasma, Puños Plasma, Bomba Caramelo y Bastión Final.
            // 65: Núcleo Castigo, Mil Temblores, Presa Maxilar, Octopresa, Eructo y Escudo Tatami.
            // 66: categoría de Géiser Fotónico y Moluscañón, Aguijón Letal, Asalto Espadón y Velo Aurora.
            // 67: Expulsarena y Antibarrera.
            // 68: catorce habilidades más allá de la 255 entran en el sorteo.
            // 69: Piel Dragontina, Disemillar, Coraza Ira, Perro Guardián, Energía Eólica, Dinamo, Paleosíntesis y Carga Cuark.
            // 70: Fuerte Afecto, Mano Rápida, Olor Persistente, Oportunista e Impulso Anguila.
            // 71: Cuerpo Mortal, Puño Invisible, Capa Tóxica y Turbotaladro.
            // 72: Golpe Mordaza, Polvo Explosivo y Truco Defensa.
            // 73: Fertilizante, Defensa Floral, Aura Magnética y Piñón Auxiliar.
            // 74: Estruendo Escama y Deslome con el manejador de Tambor.
            // 75: Absorbefuerza y Purificación con el manejador de Divide Dolor.
            // 76: Megasol, Medicina Extraña, Unísono y Cerrojo Feérico.
            // 77: Carrillo y Maduración sobre los trabajos de las bayas.
            // 78: Gas Reactivo, Títere Tóxico, Receptor y Reacción Química.
            // 79: Amor Filial.
            // 80: Aguzar (crítico garantizado) y Teracaparazón.
            // 81: Remoto.
            // 82: Hachazo Pétreo y Tajo Metralla dejan trampas.
            // 83: Red Viscosa.
            // 84: Halloween y Condena Silvana.
            // 85: curación del Campo de Hierba.
            // 86: Salazón.
            // 87: Aria Burbuja.
            // 88: Atiborramiento, Plegaria Vital y Poder Fúngico. 89: Cambio de Cancha. 90: Autotomía. 91: Hora del Té. 92: Rumia. 93: Geocontrol. 94: Pico Cañón y Coraza Trampa. 95: Mutapetito. 96: Cambio Heroico. 97: Hospitalidad. 98: Agrupamiento. 99: Hélice Caudal y Acérrimo. 100: Recogebolas. 101: Comandar. 102: formas de Zygarde, Palafin y Morpeko.
            s->expanded_ability_effects = expansion >= 102;
        }
    }
    for (const auto& e : editions) {
        if (!e.pilot) continue;
        PortEvent ev{EventKind::Snapshot, e.id, 0, ""};
        ev.state = PortState::MissingRom;
        if (auto cache = load_index(*s, e.id)) {
            if (auto st = status_of(*s, e.id, *cache)) {
                if (auto state = gen5_state(*st); state && *state != PortState::MissingRom) {
                    std::lock_guard lock(s->m);
                    s->installs[e.id] = *cache;
                    ev.state = state;
                    ev.rom = RomIdentity{st->game, st->game_code, region_name(st->game_code), st->rom_crc32, 0,
                                         st->game_code.size() == 4 && st->game_code[3] == 'O' ? RomIdentity::Support::Supported
                                                                                              : RomIdentity::Support::Experimental};
                    ev.message = *state == PortState::Ready ? "Instalación verificada." : "Hay una versión nueva del port: actualiza la instalación.";
                }
            }
        }
        s->emit(std::move(ev));
    }
}

class Gen5Adapter final : public PortAdapter {
public:
    explicit Gen5Adapter(Gen5Config config) : s_(std::make_shared<Shared>(std::move(config))) {
        std::thread(bootstrap, s_).detach();
    }
    ~Gen5Adapter() override {
        // Compilaciones e inspecciones mueren con su Job; una partida abierta sigue viva.
        std::lock_guard lock(s_->m);
        for (auto& [_, a] : s_->active) {
            std::lock_guard c(a.control->m);
            a.control->kill = true;
        }
    }
    Capabilities capabilities(const Edition& edition) const override {
        Capabilities c;
        std::lock_guard lock(s_->m);
        if (s_->verified && edition.pilot) {
            c.inspect = c.install = c.update = c.cancel = c.play = c.settings = c.saves = true;
            c.random = s_->rom_patch;
            c.direct_coliseum = s_->direct_coliseum;
            c.dynamic_encounters = s_->dynamic_encounters;
            c.wonder_trade = s_->wonder_trade;
            c.b2ma = s_->b2ma;
            c.rom_patch = c.random ? s_->rom_patch_version : 0;
            c.expansion = c.random && expansion_file(edition.id).has_value();
            c.expanded_items = c.random && s_->items_format >= 4;
            c.items_format = c.random ? s_->items_format : 0;
            c.expansion_capacity = c.random ? static_cast<int>(s_->expansion_capacity) : 0;
        }
        return c;
    }
    bool submit(const PortRequest& request) override {
        if (!pilot(request.edition) || !request.operation) return false;
        auto control = std::make_shared<Control>();
        {
            std::lock_guard lock(s_->m);
            if (!s_->verified || s_->active.count(request.edition)) return false;
            const bool needs_rom = request.action == PortAction::Inspect || request.action == PortAction::Install;
            if (needs_rom && request.local_rom.empty()) return false;
            if (!needs_rom && !s_->installs.count(request.edition)) return false;
            s_->active[request.edition] = {request.operation, request.action, control};
        }
        auto s = s_;
        switch (request.action) {
            case PortAction::Inspect: std::thread([s, request] { do_inspect(*s, request); }).detach(); break;
            case PortAction::Install:
            case PortAction::Update: std::thread([s, request, control] { do_build(*s, request, control); }).detach(); break;
            case PortAction::Play: std::thread([s, request] { do_play(*s, request); }).detach(); break;
        }
        return true;
    }
    bool cancel(std::string_view edition, std::uint64_t operation) override {
        std::lock_guard lock(s_->m);
        auto it = s_->active.find(std::string(edition));
        if (it == s_->active.end() || it->second.operation != operation ||
            (it->second.action != PortAction::Install && it->second.action != PortAction::Update)) return false;
        auto& c = *it->second.control;
        std::lock_guard cl(c.m);
        if (c.cancel) return true;
        c.cancel = true;
        c.cancel_at = std::chrono::steady_clock::now();
        if (c.input) {
            DWORD written = 0;
            WriteFile(c.input, "cancel\n", 7, &written, nullptr);
        }
        return true;
    }
    std::optional<fs::path> rom_image(std::string_view edition) const override {
        std::lock_guard lock(s_->m);
        const auto it = s_->installs.find(std::string(edition));
        std::error_code ec;
        if (it == s_->installs.end() || !fs::is_regular_file(it->second / "rom.nds", ec)) return std::nullopt;
        return it->second / "rom.nds";
    }
    std::optional<fs::path> expansion_file(std::string_view edition) const {
        if (!s_->items_format || s_->expansion_capacity < gen5_dex_capacity) return std::nullopt;
        const auto file = active_expansion_file(s_->config.data_dir / "expansion" / std::string(edition));
        std::error_code ec;
        if (!fs::is_regular_file(file, ec)) return std::nullopt;
        auto abilities = file;
        abilities += ".habilidades";
        if (!s_->expanded_ability_effects && has_wide_ability_header(abilities)) return std::nullopt;
        auto items = file;
        items += ".objetos";
        std::ifstream in(items, std::ios::binary);
        char header[5]{};
        if (in.read(header, sizeof header) && std::string_view(header, 4) == "G5IT") {
            const auto format = static_cast<unsigned char>(header[4]);
            if (format > s_->items_format) return std::nullopt;
            if (format >= 4) {
                const int capacity = wide_item_table_capacity(items, format);
                if (!capacity || capacity > s_->expansion_capacity) return std::nullopt;
            }
        }
        return file;
    }
    std::optional<fs::path> expansion_patch(std::string_view edition) const override {
        std::lock_guard lock(s_->m);
        return expansion_file(edition);
    }
    std::optional<fs::path> expansion_install_path(std::string_view edition) const override {
        std::lock_guard lock(s_->m);
        if (!s_->installs.count(std::string(edition))) return std::nullopt;
        return active_expansion_file(s_->config.data_dir / "expansion" / std::string(edition));
    }
    std::vector<PortEvent> drain() override {
        std::lock_guard lock(s_->m);
        return std::exchange(s_->events, {});
    }

private:
    std::shared_ptr<Shared> s_;
};

}  // namespace

std::unique_ptr<PortAdapter> make_gen5_adapter(Gen5Config config) {
    return std::make_unique<Gen5Adapter>(std::move(config));
}
#else
std::unique_ptr<PortAdapter> make_gen5_adapter(Gen5Config) { return nullptr; }
#endif

}  // namespace wl::pokemon
