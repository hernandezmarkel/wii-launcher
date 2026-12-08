#include "wl/pokemon/toolchain.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#endif

namespace wl::pokemon {
namespace fs = std::filesystem;

namespace {

constexpr char kMarker[] = ".wl-toolchain.json";
constexpr char kTemporary[] = ".instalando-";

std::string marker_text(const ToolchainSpec& spec) {
    return "{\"id\":\"" + spec.id + "\",\"sha256\":\"" + spec.sha256 + "\",\"version\":\"" + spec.version + "\"}\n";
}

std::string read_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

std::uint64_t folder_bytes(const fs::path& dir) {
    std::error_code ec;
    std::uint64_t total = 0;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) total += it->file_size(ec);
    return total;
}

#ifdef _WIN32
std::wstring quote(const std::wstring& a) { return L"\"" + a + L"\""; }

// Lanza el programa sin consola y espera; cancel lo termina. Devuelve el código de salida o -1.
int run_hidden(const fs::path& exe, const std::wstring& args, const std::atomic<bool>& cancel,
               const std::function<void()>& tick, std::string* output = nullptr) {
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE read = nullptr, write = nullptr;
    if (output && !CreatePipe(&read, &write, &sa, 0)) return -1;
    if (read) SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    if (output) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = si.hStdError = write;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    }
    PROCESS_INFORMATION pi{};
    std::wstring cmd = quote(exe.wstring()) + L" " + args;
    const BOOL ok = CreateProcessW(exe.wstring().c_str(), cmd.data(), nullptr, nullptr, output != nullptr,
                                   CREATE_NO_WINDOW, nullptr, exe.parent_path().wstring().c_str(), &si, &pi);
    if (write) CloseHandle(write);
    if (!ok) {
        if (read) CloseHandle(read);
        return -1;
    }
    int code = -1;
    for (;;) {
        if (output) {
            DWORD avail = 0;
            while (PeekNamedPipe(read, nullptr, 0, nullptr, &avail, nullptr) && avail) {
                std::array<char, 4096> buf{};
                DWORD n = 0;
                if (!ReadFile(read, buf.data(), static_cast<DWORD>(buf.size()), &n, nullptr) || !n) break;
                if (output->size() < 65536) output->append(buf.data(), n);
            }
        }
        if (cancel.load()) {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, 5000);
            break;
        }
        if (WaitForSingleObject(pi.hProcess, 200) == WAIT_OBJECT_0) {
            DWORD exit = 1;
            GetExitCodeProcess(pi.hProcess, &exit);
            code = static_cast<int>(exit);
            break;
        }
        if (tick) tick();
    }
    if (output) {
        std::array<char, 4096> buf{};
        DWORD n = 0;
        while (ReadFile(read, buf.data(), static_cast<DWORD>(buf.size()), &n, nullptr) && n)
            if (output->size() < 65536) output->append(buf.data(), n);
        CloseHandle(read);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code;
}

// Un solo instalador a la vez, también entre dos launchers abiertos.
struct InstallLock {
    HANDLE handle = INVALID_HANDLE_VALUE;
    explicit InstallLock(const fs::path& file) {
        handle = CreateFileW(file.wstring().c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    }
    ~InstallLock() {
        if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    }
    bool held() const { return handle != INVALID_HANDLE_VALUE; }
};
#endif

std::string trim(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

}  // namespace

const ToolchainSpec& default_gcc_toolchain() {
    static const ToolchainSpec spec{
        "mingw-20.0",
        "MinGW-w64 GCC 15.2 (nuwen.net 20.0)",
        "https://nuwen.net/files/mingw/mingw-20.0.exe",
        "bce8bdaa095848561488d34fd80371a1f36eb0a590202eb534f32e026e5cd8ef",
        0,
        "mingw-20.0.exe",
        "MinGW/bin/gcc.exe",
        "15.2.0",
    };
    return spec;
}

fs::path default_toolchain_root() {
#ifdef _WIN32
    std::wstring local(MAX_PATH * 4, L'\0');
    const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local.data(), static_cast<DWORD>(local.size()));
    if (n && n < local.size()) {
        local.resize(n);
        return fs::path(local) / "WiiLauncher" / "toolchains";
    }
#endif
    return {};
}

std::string toolchain_sha256(const fs::path& path) {
    std::string out;
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return out;
    std::ifstream f(path, std::ios::binary);
    bool ok = f && BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0;
    std::vector<char> buf(1 << 20);
    while (ok && f) {
        f.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        if (f.gcount() > 0)
            ok = BCryptHashData(hash, reinterpret_cast<PUCHAR>(buf.data()), static_cast<ULONG>(f.gcount()), 0) == 0;
    }
    UCHAR digest[32];
    if (ok && f.eof() && BCryptFinishHash(hash, digest, sizeof digest, 0) == 0) {
        char hex[65];
        for (int i = 0; i < 32; ++i) std::snprintf(hex + 2 * i, 3, "%02x", digest[i]);
        out.assign(hex, 64);
    }
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
#else
    (void)path;
#endif
    return out;
}

GccToolchain::GccToolchain(fs::path root, ToolchainSpec spec)
    : root_(root.empty() ? default_toolchain_root() : std::move(root)), spec_(std::move(spec)) {}

fs::path GccToolchain::installed_gcc() const {
    std::error_code ec;
    const auto dir = root_ / spec_.id;
    const auto gcc = dir / fs::u8path(spec_.gcc);
    if (root_.empty() || !fs::is_regular_file(gcc, ec)) return {};
    return read_text(dir / kMarker) == marker_text(spec_) ? gcc : fs::path{};
}

void GccToolchain::clean_leftovers() const {
    std::error_code ec;
    for (fs::directory_iterator it(root_, ec), end; !ec && it != end; it.increment(ec)) {
        const auto name = it->path().filename().u8string();
        if (it->is_directory(ec) && name.rfind(spec_.id + kTemporary, 0) == 0) fs::remove_all(it->path(), ec);
    }
    // Una carpeta final sin marca es una instalación a medias: se rehace desde el archivo verificado.
    const auto dir = root_ / spec_.id;
    if (fs::exists(dir, ec) && read_text(dir / kMarker) != marker_text(spec_)) fs::remove_all(dir, ec);
}

ToolchainResult GccToolchain::install(const ToolchainDownload& download,
                                      const std::function<void(const ToolchainProgress&)>& report,
                                      const std::atomic<bool>& cancel) const {
    ToolchainResult result;
    const auto say = [&](ToolchainPhase phase, std::uint64_t done, std::uint64_t total) {
        if (report) report({phase, done, total});
    };
    if (auto gcc = installed_gcc(); !gcc.empty()) {
        result.ok = true;
        result.gcc = std::move(gcc);
        say(ToolchainPhase::Done, 1, 1);
        return result;
    }
#ifndef _WIN32
    result.error = "La instalación automática de GCC solo está disponible en Windows.";
    return result;
#else
    std::error_code ec;
    if (root_.empty()) {
        result.error = "No se encontró la carpeta de datos local (LOCALAPPDATA).";
        return result;
    }
    fs::create_directories(root_ / "downloads", ec);
    if (ec) {
        result.error = "No se pudo crear la carpeta del compilador: " + ec.message();
        return result;
    }
    InstallLock lock(root_ / ".instalacion.lock");
    if (!lock.held()) {
        result.error = "Otra ventana del launcher está instalando el compilador. Espera a que termine.";
        return result;
    }
    clean_leftovers();
    const auto archive = root_ / "downloads" / fs::u8path(spec_.file);
    const auto part = fs::path(archive).concat(".part");
    const auto finish_cancel = [&] {
        result.cancelled = true;
        result.error = "Instalación cancelada. Lo descargado se conserva para continuar después.";
        return result;
    };

    // 0. Espacio: el archivo (unos 66 MB) más lo descomprimido (unos 700 MB), con margen.
    const bool have_archive = fs::is_regular_file(archive, ec) && toolchain_sha256(archive) == spec_.sha256;
    {
        constexpr std::uint64_t kMiB = 1024 * 1024;
        const std::uint64_t needed = (have_archive ? 0 : 80 * kMiB) + 800 * kMiB;
        const auto space = fs::space(root_, ec);
        if (!ec && space.available < needed) {
            result.error = "No hay espacio suficiente para el compilador: hacen falta unos " +
                           std::to_string(needed / kMiB) + " MB libres y hay " + std::to_string(space.available / kMiB) +
                           " MB. Libera espacio en el disco y vuelve a intentarlo.";
            return result;
        }
    }

    // 1. Descarga, o continuación de una descarga interrumpida (hasta tres intentos, cada uno continúa el anterior).
    if (!have_archive) {
        fs::remove(archive, ec);
        std::string error;
        bool got = false;
        for (int attempt = 0; attempt < 3 && !got && !cancel.load(); ++attempt) {
            if (attempt) std::this_thread::sleep_for(std::chrono::seconds(2));
            const std::uint64_t offset = fs::is_regular_file(part, ec) ? fs::file_size(part, ec) : 0;
            error.clear();
            got = download(spec_.url, part, offset, [&](std::uint64_t done, std::uint64_t total) {
                say(ToolchainPhase::Download, done, total);
                return !cancel.load();
            }, error);
        }
        if (cancel.load()) return finish_cancel();
        if (!got) {
            result.error = "No se pudo descargar el compilador tras tres intentos (" + (error.empty() ? std::string("sin detalle") : error) + "). Comprueba la conexión y vuelve a intentarlo: la descarga continúa donde se quedó.";
            return result;
        }
        // 2. Huella del archivo completo antes de ejecutar nada.
        say(ToolchainPhase::Verify, 0, 1);
        if (spec_.size && fs::file_size(part, ec) != spec_.size) {
            fs::remove(part, ec);
            result.error = "El compilador descargado no tiene el tamaño esperado. Vuelve a intentarlo.";
            return result;
        }
        if (toolchain_sha256(part) != spec_.sha256) {
            fs::remove(part, ec);
            result.error = "La huella SHA-256 del compilador descargado no coincide. Se ha borrado; vuelve a intentarlo.";
            return result;
        }
        fs::rename(part, archive, ec);
        if (ec) {
            result.error = "No se pudo guardar el compilador descargado: " + ec.message();
            return result;
        }
    }
    say(ToolchainPhase::Verify, 1, 1);

    // 3. Extracción en una carpeta temporal (autoextraíble 7-Zip: «-y -o<carpeta>»).
    const auto temporary = root_ / (spec_.id + kTemporary + std::to_string(GetCurrentProcessId()));
    fs::remove_all(temporary, ec);
    fs::create_directories(temporary, ec);
    auto last = std::chrono::steady_clock::now();
    const int code = run_hidden(archive, L"-y " + quote(L"-o" + temporary.wstring()), cancel, [&] {
        const auto now = std::chrono::steady_clock::now();
        if (now - last < std::chrono::seconds(1)) return;
        last = now;
        say(ToolchainPhase::Extract, folder_bytes(temporary), 0);
    });
    if (cancel.load()) {
        fs::remove_all(temporary, ec);
        return finish_cancel();
    }
    const auto gcc = temporary / fs::u8path(spec_.gcc);
    if (code != 0 || !fs::is_regular_file(gcc, ec)) {
        fs::remove_all(temporary, ec);
        result.error = code == -1 ? "No se pudo ejecutar el instalador del compilador."
                                  : "La extracción del compilador falló (¿disco lleno?).";
        return result;
    }

    // 4. El compilador tiene que responder con la versión esperada y generar código para Windows x64.
    say(ToolchainPhase::Check, 0, 1);
    std::string version, machine;
    run_hidden(gcc, L"-dumpfullversion", cancel, {}, &version);
    run_hidden(gcc, L"-dumpmachine", cancel, {}, &machine);
    if (trim(version) != spec_.version || machine.find("x86_64") == std::string::npos ||
        machine.find("mingw32") == std::string::npos) {
        fs::remove_all(temporary, ec);
        result.error = "El compilador instalado no responde como se esperaba (" + trim(version) + ").";
        return result;
    }
    const auto final_dir = root_ / spec_.id;
    fs::rename(temporary, final_dir, ec);
    if (ec) {
        fs::remove_all(temporary, ec);
        result.error = "No se pudo terminar la instalación del compilador: " + ec.message();
        return result;
    }
    std::ofstream(final_dir / kMarker, std::ios::binary | std::ios::trunc) << marker_text(spec_);
    fs::remove(archive, ec);
    result.gcc = installed_gcc();
    result.ok = !result.gcc.empty();
    if (!result.ok) result.error = "No se pudo marcar la instalación del compilador.";
    say(ToolchainPhase::Done, 1, 1);
    return result;
#endif
}

}  // namespace wl::pokemon
