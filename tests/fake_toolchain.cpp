// Autoextraíble y GCC sintéticos para las pruebas del instalador de GCC (tests/pokemon_toolchain_tests.cpp).
// Como autoextraíble («-y -o<carpeta>») se copia a <carpeta>/MinGW/bin/gcc.exe; como gcc responde a
// -dumpfullversion y -dumpmachine. FAKE_SFX_FAIL hace fallar la extracción y FAKE_SFX_SLOW la alarga.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-dumpfullversion") { std::puts("15.2.0"); return 0; }
        if (arg == "-dumpmachine") { std::puts("x86_64-w64-mingw32"); return 0; }
        if (arg.rfind("-o", 0) == 0) {
            if (std::getenv("FAKE_SFX_FAIL")) return 2;
            if (std::getenv("FAKE_SFX_SLOW")) std::this_thread::sleep_for(std::chrono::seconds(20));
            const fs::path out = fs::u8path(arg.substr(2)) / "MinGW" / "bin";
            fs::create_directories(out);
            wchar_t self[MAX_PATH];
            GetModuleFileNameW(nullptr, self, MAX_PATH);
            fs::copy_file(self, out / "gcc.exe", fs::copy_options::overwrite_existing);
            return 0;
        }
    }
    return 1;
}
