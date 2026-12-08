// Instalador del GCC portátil (wl/pokemon/toolchain.h) en un entorno limpio: carpeta temporal propia, descarga
// simulada desde un archivo local y autoextraíble sintético (tests/fake_toolchain.cpp). Sin red ni compilador real.
#include "wl/pokemon/toolchain.h"

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

using namespace wl::pokemon;
namespace fs = std::filesystem;

#define CHECK(expr) do { if (!(expr)) { std::cerr << __FILE__ << ":" << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (false)

namespace {

fs::path g_fake;

ToolchainSpec spec() {
    ToolchainSpec s;
    s.id = "mingw-prueba";
    s.name = "GCC de prueba";
    s.url = "https://nuwen.net/files/mingw/prueba.exe";
    s.sha256 = toolchain_sha256(g_fake);
    s.size = fs::file_size(g_fake);
    s.file = "prueba.exe";
    s.gcc = "MinGW/bin/gcc.exe";
    s.version = "15.2.0";
    return s;
}

// Copia el archivo local en trozos desde offset; stop_at corta la «descarga» como una cancelación.
struct LocalDownload {
    fs::path source;
    std::uint64_t stop_at = 0;
    std::vector<std::uint64_t> offsets;
    int calls = 0;
    bool operator()(const std::string&, const fs::path& part, std::uint64_t offset,
                    const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& error) {
        ++calls;
        offsets.push_back(offset);
        std::ifstream in(source, std::ios::binary);
        const auto total = fs::file_size(source);
        in.seekg(static_cast<std::streamoff>(offset));
        std::ofstream out(part, std::ios::binary | (offset ? std::ios::app : std::ios::trunc));
        std::vector<char> buf(4096);
        for (std::uint64_t at = offset; at < total;) {
            in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            out.write(buf.data(), in.gcount());
            at += static_cast<std::uint64_t>(in.gcount());
            if (!progress(at, total) || (stop_at && at >= stop_at)) {
                error = "Descarga cancelada.";
                return false;
            }
        }
        return true;
    }
};

fs::path fresh_root(const char* name) {
    const auto root = fs::temp_directory_path() / "wl-toolchain-tests" / name;
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    return root;
}

void installs_from_scratch_and_reuses() {
    const auto root = fresh_root("limpio");
    GccToolchain gcc(root, spec());
    CHECK(gcc.installed_gcc().empty());
    LocalDownload source{g_fake};
    std::vector<ToolchainPhase> phases;
    std::atomic<bool> cancel{false};
    auto r = gcc.install(std::ref(source), [&](const ToolchainProgress& p) {
        if (phases.empty() || phases.back() != p.phase) phases.push_back(p.phase);
    }, cancel);
    CHECK(r.ok);
    CHECK(r.gcc == root / "mingw-prueba" / "MinGW" / "bin" / "gcc.exe");
    CHECK(gcc.installed_gcc() == r.gcc);
    CHECK(!fs::exists(root / "downloads" / "prueba.exe"));       // el archivo descargado no se queda
    CHECK(phases.front() == ToolchainPhase::Download && phases.back() == ToolchainPhase::Done);
    // Segunda vez: ya está, no se descarga nada.
    auto again = gcc.install(std::ref(source), {}, cancel);
    CHECK(again.ok && source.calls == 1);
}

void rejects_a_wrong_hash() {
    const auto root = fresh_root("huella");
    auto s = spec();
    s.sha256.assign(64, '0');
    GccToolchain gcc(root, s);
    LocalDownload source{g_fake};
    std::atomic<bool> cancel{false};
    auto r = gcc.install(std::ref(source), {}, cancel);
    CHECK(!r.ok && !r.cancelled);
    CHECK(r.error.find("SHA-256") != std::string::npos);
    CHECK(!fs::exists(root / "downloads" / "prueba.exe.part"));
    CHECK(!fs::exists(root / "mingw-prueba"));
}

void resumes_after_a_cancelled_download() {
    const auto root = fresh_root("reanudar");
    GccToolchain gcc(root, spec());
    LocalDownload source{g_fake};
    std::atomic<bool> cancel{false};
    const auto half = fs::file_size(g_fake) / 2;
    auto r = gcc.install([&](const std::string& url, const fs::path& part, std::uint64_t offset,
                             const std::function<bool(std::uint64_t, std::uint64_t)>& progress, std::string& error) {
        return source(url, part, offset, [&](std::uint64_t done, std::uint64_t total) {
            if (done >= half) cancel = true;
            return progress(done, total);
        }, error);
    }, {}, cancel);
    CHECK(r.cancelled && !r.ok);
    const auto kept = fs::file_size(root / "downloads" / "prueba.exe.part");
    CHECK(kept >= half && kept < fs::file_size(g_fake));
    cancel = false;
    r = gcc.install(std::ref(source), {}, cancel);
    CHECK(r.ok);
    CHECK(source.offsets.size() == 2 && source.offsets[1] == kept);
}

void cleans_interrupted_installs() {
    const auto root = fresh_root("restos");
    fs::create_directories(root / "mingw-prueba.instalando-123" / "MinGW");
    fs::create_directories(root / "mingw-prueba" / "MinGW" / "bin");  // carpeta final sin marca
    std::ofstream(root / "mingw-prueba" / "MinGW" / "bin" / "gcc.exe") << "a medias";
    GccToolchain gcc(root, spec());
    CHECK(gcc.installed_gcc().empty());
    gcc.clean_leftovers();
    CHECK(!fs::exists(root / "mingw-prueba.instalando-123"));
    CHECK(!fs::exists(root / "mingw-prueba"));
    LocalDownload source{g_fake};
    std::atomic<bool> cancel{false};
    CHECK(gcc.install(std::ref(source), {}, cancel).ok);
}

void reports_a_failed_extraction() {
    const auto root = fresh_root("extraccion");
    _putenv_s("FAKE_SFX_FAIL", "1");
    GccToolchain gcc(root, spec());
    LocalDownload source{g_fake};
    std::atomic<bool> cancel{false};
    auto r = gcc.install(std::ref(source), {}, cancel);
    _putenv_s("FAKE_SFX_FAIL", "");
    CHECK(!r.ok && !r.cancelled && !r.error.empty());
    CHECK(!fs::exists(root / "mingw-prueba"));
    // El archivo verificado se conserva: el reintento no vuelve a descargar.
    CHECK(fs::exists(root / "downloads" / "prueba.exe"));
    r = gcc.install(std::ref(source), {}, cancel);
    CHECK(r.ok && source.calls == 1);
}

void cancels_the_extraction() {
    const auto root = fresh_root("cancelar-extraccion");
    _putenv_s("FAKE_SFX_SLOW", "1");
    GccToolchain gcc(root, spec());
    LocalDownload source{g_fake};
    std::atomic<bool> cancel{false};
    auto r = gcc.install(std::ref(source), [&](const ToolchainProgress& p) {
        if (p.phase == ToolchainPhase::Extract || p.phase == ToolchainPhase::Verify) cancel = true;
    }, cancel);
    _putenv_s("FAKE_SFX_SLOW", "");
    CHECK(r.cancelled && !r.ok);
    bool leftover = false;
    for (const auto& e : fs::directory_iterator(root))
        if (e.path().filename().u8string().rfind("mingw-prueba", 0) == 0) leftover = true;
    CHECK(!leftover);
}

void shared_root_is_local_app_data() {
    const auto root = default_toolchain_root();
    CHECK(!root.empty());
    CHECK(root.filename() == "toolchains" && root.parent_path().filename() == "WiiLauncher");
    const auto& real = default_gcc_toolchain();
    CHECK(real.url.rfind("https://nuwen.net/", 0) == 0 && real.sha256.size() == 64);
}

}  // namespace

int main(int argc, char** argv) {
    CHECK(argc == 2);
    g_fake = fs::u8path(argv[1]);
    installs_from_scratch_and_reuses();
    rejects_a_wrong_hash();
    resumes_after_a_cancelled_download();
    cleans_interrupted_installs();
    reports_a_failed_extraction();
    cancels_the_extraction();
    shared_root_is_local_app_data();
    std::cout << "toolchain: 7 casos PASS\n";
    return 0;
}
