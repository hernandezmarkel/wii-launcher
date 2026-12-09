// Transición de WiiLauncher (wii-launcher.exe, hasta la Beta 2) a Erronka Ports (erronka-ports.exe).
//
// El updater de la Beta 2 solo sabe escribir `wii-launcher.exe` y arrancarlo con --post-update. La versión nueva
// llega con ese nombre y hace de puente: coloca erronka-ports.exe junto a él, lo arranca y espera su señal de salud,
// de modo que el aplicador antiguo da la actualización por buena (o la deshace si Erronka Ports no arranca).
// Después, erronka-ports.exe redirige los accesos directos y retira el exe antiguo cuando nadie lo usa.
// Los datos no se mueven: siguen en %LOCALAPPDATA%\WiiLauncher y %APPDATA%\WiiLauncher.
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <thread>
#include <vector>

#include "wl/update.h"

namespace wl::upd {

namespace {

std::wstring quote_arg(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\"") == std::wstring::npos) return a;
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') {
            ++slashes;
            continue;
        }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}

HANDLE start(const fs::path& exe, const std::vector<std::wstring>& args) {
    std::wstring cmd = quote_arg(exe.wstring());
    for (const auto& a : args) cmd += L" " + quote_arg(a);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    std::wstring dir = exe.parent_path().wstring();
    if (!CreateProcessW(exe.wstring().c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi))
        return nullptr;
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

bool journal_healthy(const fs::path& journal) {
    std::ifstream in(journal, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "health = ok") return true;
    }
    return false;
}

std::string journal_state(const fs::path& journal) {
    std::ifstream in(journal, std::ios::binary);
    std::string line, state;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("state = ", 0) == 0) state = line.substr(8);
    }
    return state;
}

bool same_file(const fs::path& a, const fs::path& b) {
    std::error_code e;
    return fs::equivalent(a, b, e) ||
           (!e && _wcsicmp(fs::weakly_canonical(a, e).wstring().c_str(), fs::weakly_canonical(b, e).wstring().c_str()) == 0);
}

fs::path known_folder(REFKNOWNFOLDERID id) {
    PWSTR raw = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &raw)) && raw) out = raw;
    CoTaskMemFree(raw);
    return out;
}

struct LinkScan {
    int updated = 0, failed = 0;
};

// Redirige los .lnk de `dir` que apuntan a `legacy`. Solo carpetas del usuario (sin permisos de administrador).
void retarget_links(const fs::path& dir, bool recursive, const fs::path& legacy, const fs::path& target, LinkScan& scan) {
    std::error_code e;
    if (dir.empty() || !fs::is_directory(dir, e)) return;
    auto visit = [&](const fs::path& file) {
        if (_wcsicmp(file.extension().wstring().c_str(), L".lnk") != 0) return;
        IShellLinkW* link = nullptr;
        if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&link))) return;
        IPersistFile* persist = nullptr;
        if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, (void**)&persist)) &&
            SUCCEEDED(persist->Load(file.wstring().c_str(), STGM_READWRITE))) {
            wchar_t path[MAX_PATH * 4] = {};
            if (SUCCEEDED(link->GetPath(path, MAX_PATH * 4, nullptr, SLGP_RAWPATH)) && path[0] && same_file(fs::path(path), legacy)) {
                const bool ok = SUCCEEDED(link->SetPath(target.wstring().c_str())) &&
                                SUCCEEDED(link->SetWorkingDirectory(target.parent_path().wstring().c_str())) &&
                                SUCCEEDED(link->SetIconLocation(target.wstring().c_str(), 0)) &&
                                SUCCEEDED(persist->Save(file.wstring().c_str(), TRUE));
                ok ? ++scan.updated : ++scan.failed;
            }
        }
        if (persist) persist->Release();
        link->Release();
    };
    if (recursive) {
        for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, e);
             it != fs::recursive_directory_iterator(); it.increment(e)) {
            if (e) break;
            if (it->is_regular_file(e)) visit(it->path());
        }
    } else {
        for (const auto& entry : fs::directory_iterator(dir, e))
            if (entry.is_regular_file(e)) visit(entry.path());
    }
}

}  // namespace

int run_legacy_bridge(const std::vector<std::wstring>& args, const fs::path& journal, bool authoritative) {
    const fs::path self = self_executable();
    const fs::path dir = self.parent_path();
    const fs::path target = dir / kAppExe;
    std::error_code e;
    const bool existed = fs::is_regular_file(target, e);
    const std::string self_hash = sha256_file_hex(self);
    bool placed = false;
    fs::path previous;  // erronka-ports.exe que había antes (solo si el updater manda sustituirlo)
    if (!existed || (authoritative && sha256_file_hex(target) != self_hash)) {
        fs::path tmp = target;
        tmp += ".wl-new";
        if (self_hash.empty() || !CopyFileW(self.wstring().c_str(), tmp.wstring().c_str(), FALSE) || sha256_file_hex(tmp) != self_hash) {
            log("puente: no se pudo copiar el ejecutable nuevo (error " + std::to_string(GetLastError()) + ")");
            fs::remove(tmp, e);
            return -1;
        }
        if (existed) {
            previous = dir / ".wl-backup" / "erronka-anterior" / kAppExe;
            fs::create_directories(previous.parent_path(), e);
            if (!MoveFileExW(target.wstring().c_str(), previous.wstring().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                log("puente: erronka-ports.exe está en uso; no se sustituye");
                fs::remove(tmp, e);
                previous.clear();
                return -1;
            }
        }
        if (!MoveFileExW(tmp.wstring().c_str(), target.wstring().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            log("puente: no se pudo colocar erronka-ports.exe");
            fs::remove(tmp, e);
            if (!previous.empty()) MoveFileExW(previous.wstring().c_str(), target.wstring().c_str(), MOVEFILE_REPLACE_EXISTING);
            return -1;
        }
        placed = true;
        log(std::string("puente: erronka-ports.exe colocado") + (existed ? " (sustituye al anterior)" : ""));
    }
    auto undo = [&] {
        if (!placed) return;
        fs::remove(target, e);
        if (!previous.empty()) MoveFileExW(previous.wstring().c_str(), target.wstring().c_str(), MOVEFILE_REPLACE_EXISTING);
        log("puente: se retira el erronka-ports.exe colocado");
    };
    HANDLE proc = start(target, args);
    if (!proc) {
        log("puente: no se pudo arrancar erronka-ports.exe (error " + std::to_string(GetLastError()) + ")");
        undo();
        return -1;
    }
    if (journal.empty()) {
        CloseHandle(proc);
        return 0;
    }
    // El aplicador de la Beta 2 vigila este proceso: no se termina hasta que Erronka Ports pinta y lo anota.
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(55);
    bool healthy = false;
    while (std::chrono::steady_clock::now() < until) {
        if (journal_healthy(journal)) {
            healthy = true;
            break;
        }
        if (WaitForSingleObject(proc, 250) == WAIT_OBJECT_0) {
            healthy = journal_healthy(journal);
            break;
        }
    }
    if (!healthy) {
        log("puente: Erronka Ports no confirmó el arranque; el aplicador deshará la actualización");
        TerminateProcess(proc, 1);
        WaitForSingleObject(proc, 5000);
        CloseHandle(proc);
        undo();
        return 1;
    }
    CloseHandle(proc);
    log("puente: Erronka Ports arrancó bien");
    return 0;
}

std::string retire_legacy_executable() {
    const fs::path self = self_executable();
    if (_stricmp(self.filename().u8string().c_str(), kAppExe) != 0) return {};
    const fs::path legacy = self.parent_path() / kLegacyExe;
    std::error_code e;
    if (!fs::is_regular_file(legacy, e)) return {};
    if (other_launcher_instances(legacy, 0) > 0) return "pendiente: wii-launcher.exe sigue abierto";
    UpdateLock lock;
    if (!lock.acquire(0)) return "pendiente: hay una actualización en curso";
    const std::string state = journal_state(updates_dir() / "journal.txt");
    if (state == "applying" || state == "applied") return "pendiente: el diario de actualización no ha terminado";

    LinkScan scan, shared;
    const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    // Builds de pruebas: solo las carpetas de WL_SHORTCUT_DIRS (separadas por ;), nunca las del usuario.
    const char* test_dirs = testing_build() ? std::getenv("WL_SHORTCUT_DIRS") : nullptr;
    if (test_dirs) {
        std::string list = test_dirs;
        for (size_t start = 0; start <= list.size();) {
            size_t end = list.find(';', start);
            if (end == std::string::npos) end = list.size();
            if (end > start) retarget_links(fs::u8path(list.substr(start, end - start)), true, legacy, self, scan);
            start = end + 1;
        }
    }
    const fs::path appdata = test_dirs ? fs::path{} : known_folder(FOLDERID_RoamingAppData);
    if (!test_dirs) {
        retarget_links(known_folder(FOLDERID_Desktop), false, legacy, self, scan);
        retarget_links(known_folder(FOLDERID_Programs), true, legacy, self, scan);
        retarget_links(known_folder(FOLDERID_StartMenu), false, legacy, self, scan);
        if (!appdata.empty()) {
            const fs::path pinned = appdata / "Microsoft" / "Internet Explorer" / "Quick Launch" / "User Pinned";
            retarget_links(pinned / "TaskBar", false, legacy, self, scan);
            retarget_links(pinned / "StartMenu", false, legacy, self, scan);
            retarget_links(appdata / "Microsoft" / "Internet Explorer" / "Quick Launch", false, legacy, self, scan);
        }
        // Accesos directos del escritorio público: no se pueden cambiar sin permisos; si alguno apunta al exe antiguo,
        // se conserva para no dejarlo roto.
        retarget_links(known_folder(FOLDERID_PublicDesktop), false, legacy, self, shared);
    }
    if (SUCCEEDED(co)) CoUninitialize();
    const std::string links = std::to_string(scan.updated + shared.updated) + " accesos directos redirigidos";
    if (scan.failed || shared.failed)
        return "conservado: wii-launcher.exe se queda porque " + std::to_string(scan.failed + shared.failed) +
               " accesos directos no se pudieron redirigir (" + links + ")";
    if (!DeleteFileW(legacy.wstring().c_str())) return "pendiente: no se pudo retirar wii-launcher.exe (error " + std::to_string(GetLastError()) + ")";
    return "retirado wii-launcher.exe; " + links;
}

}  // namespace wl::upd
