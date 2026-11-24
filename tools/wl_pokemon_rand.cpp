// Herramienta local de diagnóstico del randomizador. Lee la ROM del usuario; nada de lo que imprime o
// escribe se versiona. Uso:
//   wl_pokemon_rand info <rom>                       código, tamaño, espacio libre
//   wl_pokemon_rand find-text <rom> <narc> <texto>  busca una cadena en un NARC de textos
//   wl_pokemon_rand text-poc <rom> <narc> <archivo> <índice> <texto> <salida.g5rp>
#include "wl/pokemon/rand/nds.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

using namespace wl::pokemon::rand;

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "uso: wl_pokemon_rand info|find-text|text-poc <rom> ...\n"; return 2; }
    const std::string cmd = argv[1];
    NdsRom rom;
    std::string error;
    if (!rom.open(std::filesystem::u8path(argv[2]), error)) { std::cerr << error << '\n'; return 1; }
    if (cmd == "info") {
        std::cout << "codigo " << rom.game_code() << " tamano " << rom.size() << " archivos " << rom.file_count() << '\n';
        for (const auto& [a, b] : rom.free_space()) std::printf("libre 0x%08llX-0x%08llX (%llu KiB)\n", (unsigned long long)a, (unsigned long long)b, (unsigned long long)((b - a) / 1024));
        return 0;
    }
    if ((cmd == "find-text" && argc == 5) || (cmd == "text-poc" && argc == 8)) {
        const auto id = rom.file_id(argv[3]);
        Bytes data;
        Narc narc;
        if (!id || !rom.read_file(*id, data) || !narc.parse(data)) { std::cerr << "NARC no encontrado\n"; return 1; }
        if (cmd == "find-text") {
            for (std::size_t f = 0; f < narc.files.size(); ++f) {
                const auto strings = decode_gen5_text(narc.files[f]);
                for (std::size_t s = 0; s < strings.size(); ++s)
                    if (strings[s].find(argv[4]) != std::string::npos) std::cout << f << ':' << s << ' ' << strings[s] << '\n';
            }
            return 0;
        }
        const auto file = std::stoul(argv[4]), index = std::stoul(argv[5]);
        {
            // Comprobación: decodificar y recodificar sin cambios debe dar las mismas cadenas y, salvo el
            // relleno final, los mismos bytes cifrados.
            const auto& original = narc.files.at(file);
            const auto again = encode_gen5_raw(decode_gen5_raw(original), original);
            std::size_t same = 0;
            while (same < again.size() && same < original.size() && again[same] == original[same]) ++same;
            std::cout << "recodificado: " << again.size() << " frente a " << original.size() << " bytes, iguales hasta " << same << '\n';
        }
        auto strings = decode_gen5_raw(narc.files.at(file));
        std::cout << "original:";
        for (auto c : strings.at(index)) std::printf(" %04X", c);
        std::cout << '\n';
        strings.at(index) = to_gen5_chars(argv[6]);
        strings.at(index).insert(strings.at(index).end() - 1, {0xF000, 0xBE01, 0x0000});  // esperar a un botón
        narc.files[file] = encode_gen5_raw(strings, narc.files[file]);
        RomPatch patch(rom);
        if (!patch.replace_file(*id, narc.build(), error)) { std::cerr << error << '\n'; return 1; }
        const auto bytes = patch.serialize();
        std::ofstream(std::filesystem::u8path(argv[7]), std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        std::cout << "parche " << bytes.size() << " bytes, " << patch.ranges() << " rangos\n";
        return 0;
    }
    std::cerr << "orden desconocida\n";
    return 2;
}
