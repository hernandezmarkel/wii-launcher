// Sustituto sintético de `gen5` para las pruebas del adapter real: reproduce la CLI JSONL documentada
// (version/inspect/install/update/status/run) sin ROM ni compilador. La "ROM" es un texto con el caso.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

static std::string read(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    return s;
}
static std::string opt(int argc, char** argv, const std::string& name) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a.rfind(name + "=", 0) == 0) return a.substr(name.size() + 1);
    }
    return {};
}
static bool stdin_cancel() {
#ifdef _WIN32
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD avail = 0;
    if (!PeekNamedPipe(in, nullptr, 0, nullptr, &avail, nullptr) || !avail) return false;
    char buf[16] = {};
    DWORD got = 0;
    ReadFile(in, buf, sizeof buf - 1, &got, nullptr);
    return std::string(buf).find("cancel") != std::string::npos;
#else
    return false;
#endif
}
static void status_line(const fs::path& cache, const char* event) {
    const auto game = read(cache / "game");
    const auto state = fs::exists(cache / "built") ? read(cache / "built") : "not-built";
    std::string esc = cache.u8string();
    for (auto& c : esc) if (c == '\\') c = '/';
    std::printf("{%s\"cache\":\"%s\",\"state\":\"%s\",\"game\":\"%s\",\"game_code\":\"%s\",\"rom_crc32\":\"0000ABCD\","
                "\"has_rom\":true,\"built_with\":\"0.1.0+fake\",\"current\":\"0.1.0+fake\"}\n",
                event, esc.c_str(), state.c_str(), game.c_str(), read(cache / "code").c_str());
}

static int build(const fs::path& cache, const std::string& mode) {
    std::printf("{\"event\":\"step\",\"step\":\"import\",\"number\":1,\"steps\":4,\"title\":\"x\"}\n");
    std::printf("{\"event\":\"step\",\"step\":\"build\",\"number\":4,\"steps\":4,\"title\":\"x\"}\n");
    std::fflush(stdout);
    const int total = mode == "slow" ? 400 : 4;
    for (int i = 0; i <= total; ++i) {
        if (stdin_cancel()) {
            std::printf("{\"event\":\"cancelled\"}\n");
            return 2;
        }
        std::printf("{\"event\":\"progress\",\"step\":\"build\",\"done\":%d,\"total\":%d}\n", i, total);
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if (mode == "fail") {
        std::fprintf(stderr, "C:\\ruta\\privada error de gcc\n");
        std::printf("{\"event\":\"failed\",\"message\":\"gcc failed at C:/ruta/privada\"}\n");
        return 1;
    }
    std::ofstream(cache / "built") << "ready";
    status_line(cache, "\"event\":\"finished\",");
    return 0;
}

static int real_main(int argc, char** argv);
int main(int argc, char** argv) {
#ifdef _WIN32
    // Argumentos Unicode como hace gen5 (Rust): se convierten a UTF-8 para usar fs::u8path.
    int wargc = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);
    static std::vector<std::string> storage;
    static std::vector<char*> ptrs;
    for (int i = 0; i < wargc; ++i) {
        int n = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(n > 0 ? n - 1 : 0, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, s.data(), n, nullptr, nullptr);
        storage.push_back(s);
    }
    for (auto& s : storage) ptrs.push_back(s.data());
    LocalFree(wargv);
    (void)argc; (void)argv;
    return real_main(wargc, ptrs.data());
#else
    return real_main(argc, argv);
#endif
}
static int real_main(int argc, char** argv) {
    if (argc < 2) return 1;
    const std::string cmd = argv[1];
    if (cmd == "version") {
        const char* expansion = std::getenv("WL_TEST_GEN5_EXPANSION");
        const char* b2ma = std::getenv("WL_TEST_GEN5_B2MA");
        std::printf("{\"version\":\"0.1.0+fake\",\"romPatch\":3,\"directColiseum\":true,\"expansion\":%d,\"b2ma\":%d}\n", expansion ? std::atoi(expansion) : 6, b2ma ? std::atoi(b2ma) : 0);
        return 0;
    }
    if (cmd == "inspect" && argc >= 3) {
        const auto kind = read(fs::u8path(argv[2]));
        if (kind == "bad") { std::fprintf(stderr, "not a DS image\n"); return 1; }
        const bool black = kind.find("black2") != std::string::npos;
        const bool spanish = kind.find("es-") == 0;
        const char* support = kind == "other" ? "unsupported" : spanish ? "experimental" : "supported";
        std::printf("{\"path\":\"C:/privado/rom.nds\",\"title\":\"POKEMON\",\"game_code\":\"%s\",\"game\":%s,"
                    "\"game_name\":null,\"revision\":0,\"size\":1,\"rom_crc32\":\"0000ABCD\",\"support\":\"%s\"}\n",
                    kind == "other" ? "ABCD" : black ? (spanish ? "IRES" : "IREO") : (spanish ? "IRDS" : "IRDO"),
                    kind == "other" ? "null" : black ? "\"pokemon-black-2\"" : "\"pokemon-white-2\"", support);
        return 0;
    }
    if (cmd == "install" && argc >= 3) {
        const auto kind = read(fs::u8path(argv[2]));
        const fs::path data = fs::u8path(opt(argc, argv, "--data-dir"));
        const bool black = kind.find("black2") != std::string::npos;
        const fs::path cache = data / (black ? "pokemon-black-2" : "pokemon-white-2") / "0000ABCD";
        fs::create_directories(cache);
        std::ofstream(cache / "game") << (black ? "pokemon-black-2" : "pokemon-white-2");
        std::ofstream(cache / "code") << (black ? "IREO" : "IRDO");
        const auto mode = kind.find("slow") != std::string::npos ? "slow" : kind.find("fail") != std::string::npos ? "fail" : "ok";
        return build(cache, mode);
    }
    if (cmd == "update" && argc >= 3) return build(fs::u8path(argv[2]), "ok");
    if (cmd == "status" && argc >= 3) {
        const fs::path cache = fs::u8path(argv[2]);
        if (!fs::exists(cache / "game")) { std::printf("{\"cache\":\"x\",\"state\":\"missing\",\"has_rom\":false}\n"); return 0; }
        status_line(cache, "");
        return 0;
    }
    if (cmd == "run" && argc >= 3) {
        const char* state = std::getenv("GEN5_STATE_DIR");
        const char* settings = std::getenv("GEN5_SETTINGS_FILE");
        if (!state || !settings) return 3;
        const auto host = opt(argc, argv, "--coliseo-host");
        const auto guest = opt(argc, argv, "--coliseo-join");
        if (host.empty() && guest.empty()) {
            std::ofstream(fs::u8path(state) / "save.bin") << "partida";
        } else {
            auto out = std::ofstream(fs::u8path(argv[2]) / "coliseum-run", std::ios::binary);
            out << state << '\n';
            for (int i = 3; i < argc; ++i) out << argv[i] << '\n';
        }
        const char* patch = std::getenv("GEN5_ROM_PATCH");
        const char* items = std::getenv("GEN5_ITEMS");
        // El runtime real recorta su registro mientras se juega leyendo su final por el mismo stderr: el launcher
        // tiene que dárselo legible (BUG-07). Se anota si este stderr se puede releer desde el principio.
        std::string stderr_readable = "stderr-legible=no";
#ifdef _WIN32
        std::fprintf(stderr, "linea de registro\n");
        std::fflush(stderr);
        HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
        char first[6] = {};
        DWORD got = 0;
        if (err && err != INVALID_HANDLE_VALUE && GetFileType(err) == FILE_TYPE_DISK &&
            SetFilePointer(err, 0, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
            ReadFile(err, first, 5, &got, nullptr) && got == 5 && std::string(first) == "linea")
            stderr_readable = "stderr-legible=si";
        if (err && err != INVALID_HANDLE_VALUE) SetFilePointer(err, 0, nullptr, FILE_END);
#endif
        std::ofstream(fs::u8path(argv[2]) / "last-run") << state << "\n" << settings << "\n"
            << (patch ? patch : "") << "\n" << (items ? items : "") << "\n" << stderr_readable;
        // Coliseo rechazado (BUG-02): «salida\nmotivo» simula la línea en español del runtime real.
        if (std::ifstream refusal(fs::u8path(argv[2]) / "coliseo-rechazo"); refusal && (!host.empty() || !guest.empty())) {
            int code = 0;
            std::string reason;
            refusal >> code;
            refusal.ignore(1);
            std::getline(refusal, reason);
            std::fprintf(stderr, "gen5: coliseo incompatible: %s\r\ngen5: private battle link: battle refused\n", reason.c_str());
            return code;
        }
        return 0;
    }
    return 1;
}
