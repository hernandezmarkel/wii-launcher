// Herramienta de desarrollo: instala el GCC automático con el mismo código que el launcher (descarga real de
// nuwen.net, huella, extracción y prueba). Uso: wl_pokemon_toolchain [carpeta] [--cancelar-a MB]
// Sin carpeta usa %LOCALAPPDATA%\WiiLauncher\toolchains, la del launcher.
#include "wl/pokemon/toolchain.h"
#include "wl/update.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace fs = std::filesystem;
using namespace wl;

int main(int argc, char** argv) {
    fs::path root;
    std::uint64_t cancel_at = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--cancelar-a" && i + 1 < argc) cancel_at = std::strtoull(argv[++i], nullptr, 10) * 1024 * 1024;
        else root = fs::u8path(a);
    }
    std::atomic<bool> cancel{false};
    const auto download = [&](const std::string& url, const fs::path& part, std::uint64_t offset,
                              const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& error) {
        if (url.rfind("https://nuwen.net/", 0) != 0) { error = "Origen no permitido."; return false; }
        auto http = upd::make_winhttp_client();
        upd::HttpRequest req;
        req.url = url;
        req.to_file = part;
        req.max_bytes = 512ull * 1024 * 1024;
        if (offset) req.headers.emplace_back("Range", "bytes=" + std::to_string(offset) + "-");
        std::uint64_t base = offset;
        req.progress = [&](std::uint64_t got, std::uint64_t total) { return progress(base + got, total ? base + total : 0); };
        auto r = http->get(req);
        if (r.status == 416 && offset) return true;
        if (r.status != 200 && r.status != 206) {
            error = r.cancelled ? "cancelada" : !r.error.empty() ? r.error : "HTTP " + std::to_string(r.status);
            return false;
        }
        return true;
    };
    int last = -1;
    pokemon::GccToolchain gcc(root);
    const auto result = gcc.install(download, [&](const pokemon::ToolchainProgress& p) {
        const int step = static_cast<int>(p.phase) * 1000 + static_cast<int>(p.done / (8 * 1024 * 1024));
        if (step != last) {
            last = step;
            std::printf("fase %d: %.1f MB%s\n", static_cast<int>(p.phase), p.done / 1048576.0,
                        p.total ? (" de " + std::to_string(p.total / 1048576) + " MB").c_str() : "");
            std::fflush(stdout);
        }
        if (cancel_at && p.phase == pokemon::ToolchainPhase::Download && p.done >= cancel_at) cancel = true;
    }, cancel);
    std::printf("%s\n%s\n", result.ok ? "OK" : result.cancelled ? "CANCELADA" : "ERROR",
                result.ok ? result.gcc.u8string().c_str() : result.error.c_str());
    return result.ok ? 0 : result.cancelled ? 2 : 1;
}
