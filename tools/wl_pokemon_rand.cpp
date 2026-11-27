// Herramienta local de diagnóstico del randomizador. Lee la ROM del usuario; nada de lo que imprime o
// escribe se versiona. Uso:
//   wl_pokemon_rand info <rom>                       código, tamaño, espacio libre
//   wl_pokemon_rand find-text <rom> <narc> <texto>  busca una cadena en un NARC de textos
//   wl_pokemon_rand text-poc <rom> <narc> <archivo> <índice> <texto> <salida.g5rp>
#include "wl/pokemon/rand/catalog.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"

#include <algorithm>
#include <chrono>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

using namespace wl::pokemon::rand;

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "uso: wl_pokemon_rand info|find-text|text-poc <rom> ...\n"; return 2; }
    const std::string cmd = argv[1];
    std::string error;
    const auto read_text = [](const std::filesystem::path& p) {
        std::ifstream in(p, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), {});
    };
    // import-catalog <carpeta con pokedex.json y moves.json> <salida.json>
    if (cmd == "import-catalog" && argc == 4) {
        const auto dir = std::filesystem::u8path(argv[2]);
        ReferenceCatalog catalog;
        std::vector<std::string> errors;
        const bool ok = import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), catalog, errors);
        for (const auto& e : errors) std::cerr << "error: " << e << '\n';
        if (!ok) return 1;
        std::map<int, std::pair<int, int>> by_gen;  // generación → (especies base, formas)
        int blocked = 0;
        for (const auto& s : catalog.species) {
            (s.form.empty() ? by_gen[s.generation].first : by_gen[s.generation].second)++;
            blocked += s.status == EntryStatus::Blocked;
        }
        for (const auto& [g, n] : by_gen) std::cout << "gen " << g << ": " << n.first << " especies, " << n.second << " formas\n";
        std::cout << "especies base " << catalog.base_species() << ", entradas " << catalog.species.size() << " (bloqueadas " << blocked
                  << "), movimientos " << catalog.moves.size() << ", habilidades " << catalog.abilities.size() << '\n';
        std::ofstream(std::filesystem::u8path(argv[3]), std::ios::binary) << dump_catalog(catalog);
        std::cout << "fuente sha256 " << catalog.source_sha256 << '\n';
        return 0;
    }
    NdsRom rom;
    if (!rom.open(std::filesystem::u8path(argv[2]), error)) { std::cerr << error << '\n'; return 1; }
    const char* base = std::getenv("WL_BASE_PATCH");
    if (base && *base) {
        // Parche base (p. ej. la expansión): lo que se genere después se superpone a él y lo incluye.
        const std::string text = read_text(std::filesystem::u8path(base));
        if (!rom.apply_patch(Bytes(text.begin(), text.end()), error)) { std::cerr << error << '\n'; return 1; }
    }
    // proto-species <rom> <especie origen> <salida.g5rp>: microprototipo E2. Añade una copia de la especie al
    // final de los archivos indexados por especie (personal, movimientos, evolución, gráficos, nombres) y pone
    // esa entrada nueva en todos los huecos salvajes, para ver qué partes del juego aceptan un índice > 685.
    // expand <rom> <fuentes> <csv-pokeapi> <sprites> <salida.g5rp> [primera última]: especies nuevas desde el
    // catálogo. Escribe además <salida>.paletas (GEN5_ICON_PALETTES) y <salida>.txt (índices y avisos).
    if (cmd == "expand" && (argc == 7 || argc == 9)) {
        const auto dir = std::filesystem::u8path(argv[3]);
        ExpansionSources sources;
        std::vector<std::string> errors;
        if (!import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), sources.catalog, errors)) {
            for (const auto& e : errors) std::cerr << "error: " << e << '\n';
            return 1;
        }
        sources.learnsets_json = read_text(dir / "learnsets.json");
        sources.moves_json = read_text(dir / "moves.json");
        sources.items_js = read_text(dir / "items.js");
        if (std::getenv("WL_EXPAND_NO_MOVES")) sources.new_moves = false;
        sources.pokeapi_csv = std::filesystem::u8path(argv[4]);
        sources.sprites = std::filesystem::u8path(argv[5]);
        if (const char* starter = std::getenv("WL_EXPAND_STARTER")) sources.qa_starter = std::atoi(starter);
        if (const char* list = std::getenv("WL_EXPAND_QA_MOVES")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_moves.push_back(std::atoi(t.c_str())); }
        if (std::getenv("WL_EXPAND_QA_SHOP")) sources.qa_shop = true;
        if (const char* megas = std::getenv("WL_EXPAND_MEGAS")) sources.megas = std::string(megas) == "1";
        if (const char* list = std::getenv("WL_EXPAND_QA_RIVAL")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_rival.push_back(std::atoi(t.c_str())); }
        if (const char* list = std::getenv("WL_EXPAND_QA_WILD")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_wild.push_back(std::atoi(t.c_str())); }
        if (const char* list = std::getenv("WL_EXPAND_QA_FORM_ABILITY")) { std::istringstream in(list); for (std::string t; std::getline(in, t, ',');) sources.qa_form_ability.push_back(std::atoi(t.c_str())); }
        sources.ui = sources.sprites.parent_path().parent_path() / "ui";  // carpeta ui junto a sprites/ (Gen5Toolchain/expansion/ui)
        const int first = argc == 9 ? std::atoi(argv[7]) : kExpansionFirstNational, last = argc == 9 ? std::atoi(argv[8]) : 1025;
        ExpansionResult result;
        if (!build_expansion(rom, sources, first, last, result, error)) { std::cerr << error << '\n'; return 1; }
        const std::string out = argv[6];
        std::ofstream(std::filesystem::u8path(out), std::ios::binary).write(reinterpret_cast<const char*>(result.patch.data()), static_cast<std::streamsize>(result.patch.size()));
        std::ofstream(std::filesystem::u8path(out + ".paletas"), std::ios::binary).write(reinterpret_cast<const char*>(result.icon_palettes.data()), static_cast<std::streamsize>(result.icon_palettes.size()));
        std::ofstream(std::filesystem::u8path(out + ".habilidades"), std::ios::binary).write(reinterpret_cast<const char*>(result.ability_map.data()), static_cast<std::streamsize>(result.ability_map.size()));
        if (!result.item_table.empty()) std::ofstream(std::filesystem::u8path(out + ".objetos"), std::ios::binary).write(reinterpret_cast<const char*>(result.item_table.data()), static_cast<std::streamsize>(result.item_table.size()));
        std::ofstream report(std::filesystem::u8path(out + ".txt"), std::ios::binary);
        int sprites = 0;
        for (const auto& s : result.species) {
            report << s.national << '\t' << s.index << '\t' << s.name << '\t' << s.moves << " mov" << (s.sprite ? "" : "\tsin sprite") << '\n';
            sprites += s.sprite;
        }
        for (const auto& w : result.warnings) report << "aviso: " << w << '\n';
        std::cout << "movimientos nuevos " << result.moves_added << " (último índice " << result.last_move << ")\n";
        std::cout << "especies " << result.species.size() << " (con sprite " << sprites << "), avisos " << result.warnings.size()
                  << ", último índice " << result.last_index << ", parche " << result.patch.size() << " bytes\n";
        return 0;
    }
    // gfx-info <rom> <especie>: formato de los 20 archivos de sprite de una especie (a/0/0/4).
    // gfx-cells <rom>: especies cuyo sprite animado tiene pocas celdas (candidatas a donante de estructura).
    if (cmd == "gfx-cells" && argc == 3) {
        Narc gfx;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/4"), b) || !gfx.parse(b)) return 1;
        for (std::size_t s = 1; s <= 649; ++s) {
            const Bytes recn = gfx.files.at(s * 20 + 4);
            if (recn.size() < 0x30 || std::string(recn.begin(), recn.begin() + 4) != "RECN") continue;
            const std::size_t cells = u16(recn, 0x18);
            if (cells > 2) continue;
            const std::size_t table = 0x18 + u32(recn, 0x1C), attr = u16(recn, 0x1A), entry = attr & 1 ? 16 : 8;
            const std::size_t oam_base = table + cells * entry;
            std::cout << s << ": " << cells << " celdas";
            for (std::size_t c = 0; c < cells; ++c) {
                const std::size_t e = table + c * entry, n = u16(recn, e), off = u32(recn, e + 4);
                std::cout << " [" << n << " OAM:";
                for (std::size_t o = 0; o < n; ++o) {
                    const std::size_t a = oam_base + off + o * 6;
                    const int y = static_cast<std::int8_t>(recn.at(a)), shape = recn.at(a + 1) >> 6;
                    const int x = (u16(recn, a + 2) & 0x1FF) >= 0x100 ? (u16(recn, a + 2) & 0x1FF) - 0x200 : (u16(recn, a + 2) & 0x1FF);
                    const int size = recn.at(a + 3) >> 6;
                    std::cout << " (" << x << "," << y << " s" << shape << size << " t" << (u16(recn, a + 4) & 0x3FF) << ")";
                }
                std::cout << "]";
            }
            std::cout << " anims " << u16(lz_decompress(gfx.files.at(s * 20 + 5)), 0x18) << '\n';
        }
        return 0;
    }
    // narc-dump <rom> <narc> <primero> <último> <carpeta>: archivos de un NARC (descomprimidos si son LZ).
    if (cmd == "narc-dump" && argc == 7) {
        Narc n;
        Bytes b;
        if (!rom.read_file(*rom.file_id(argv[3]), b) || !n.parse(b)) return 1;
        std::cout << n.files.size() << " archivos\n";
        for (int k = std::atoi(argv[4]); k <= std::atoi(argv[5]) && k < static_cast<int>(n.files.size()); ++k) {
            const auto& f = n.files.at(static_cast<std::size_t>(k));
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11) && !lz_decompress(f).empty();
            const Bytes d = lz ? lz_decompress(f) : f;
            std::cout << k << ": " << f.size() << (lz ? " lz" : "") << " -> " << d.size() << " '" << (d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-") << "'\n";
            std::ofstream(std::filesystem::u8path(std::string(argv[6]) + "/" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
        }
        return 0;
    }
    // wild-count <rom>: huecos salvajes por rango de especie (útil con WL_BASE_PATCH).
    if (cmd == "wild-count" && argc == 3) {
        Narc wild;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/1/2/7"), b) || !wild.parse(b)) return 1;
        int original = 0, expanded = 0;
        std::set<int> distinct;
        for (const auto& f : wild.files)
            for (std::size_t s = 0; s + 232 <= f.size(); s += 232)
                for (std::size_t k = 0; k < 56; ++k) {
                    const int id = u16(f, s + 8 + k * 4) & 0x7FF;
                    if (!id) continue;
                    (id >= kExpansionFirstIndex ? expanded : original)++;
                    if (id >= kExpansionFirstIndex) distinct.insert(id);
                }
        std::cout << "huecos originales " << original << ", de la expansión " << expanded << " (" << distinct.size() << " especies)\n";
        return 0;
    }
    // icon-info <rom> <especie>: formato del icono (a/0/0/7, 8 + 2·especie) y de los archivos comunes.
    if (cmd == "icon-info" && argc == 4) {
        Narc icons;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/7"), b) || !icons.parse(b)) return 1;
        const std::size_t s = static_cast<std::size_t>(std::stoi(argv[3]));
        for (std::size_t k : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{3}, 8 + s * 2, 9 + s * 2}) {
            const auto& f = icons.files.at(k);
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11);
            const Bytes d = lz ? lz_decompress(f) : f;
            std::cout << k << ": " << f.size() << (lz ? " lz" : "") << " -> " << d.size() << " '" << (d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-") << "'";
            if (d.size() >= 0x30 && std::string(d.begin(), d.begin() + 4) == "RGCN") std::cout << " alto " << u16(d, 0x18) << " ancho " << u16(d, 0x1A) << " lineal " << u32(d, 0x24);
            if (const char* dump = std::getenv("WL_GFX_DUMP")) std::ofstream(std::filesystem::u8path(std::string(dump) + "/icon" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
            std::cout << '\n';
        }
        return 0;
    }
    if (cmd == "gfx-info" && argc == 4) {
        const int species = std::stoi(argv[3]);
        Narc gfx;
        Bytes b;
        if (!rom.read_file(*rom.file_id("a/0/0/4"), b) || !gfx.parse(b)) { std::cerr << "sin a/0/0/4\n"; return 1; }
        const std::size_t base = static_cast<std::size_t>(species > 651 ? species - 2 : species) * 20;
        for (std::size_t k = 0; k < 20; ++k) {
            const auto& f = gfx.files.at(base + k);
            const bool lz = !f.empty() && (f[0] == 0x10 || f[0] == 0x11);
            const Bytes d = lz ? lz_decompress(f) : f;
            std::string magic = d.size() >= 4 ? std::string(d.begin(), d.begin() + 4) : "-";
            if (const char* dump = std::getenv("WL_GFX_DUMP")) std::ofstream(std::filesystem::u8path(std::string(dump) + "/" + std::to_string(k) + ".bin"), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
            std::cout << k << ": " << f.size() << " bytes" << (lz ? " lz" : "") << " -> " << d.size() << " '" << magic << "'";
            if (magic == "RGCN" && d.size() >= 0x30) std::cout << " alto " << u16(d, 0x18) << " ancho " << u16(d, 0x1A) << " prof " << u32(d, 0x1C) << " datos " << u32(d, 0x28);
            std::cout << '\n';
        }
        return 0;
    }
    if (cmd == "proto-species" && argc == 5) {
        const int source = std::stoi(argv[3]);
        RomPatch patch(rom);
        Narc personal, learn, evo, gfx, text, wild, icons;
        Bytes b;
        const auto load = [&](const char* path, Narc& n) { return rom.read_file(*rom.file_id(path), b) && n.parse(b); };
        if (!load("a/0/1/6", personal) || !load("a/0/1/8", learn) || !load("a/0/1/9", evo) || !load("a/0/0/4", gfx) ||
            !load("a/0/0/2", text) || !load("a/1/2/7", wild) || !load("a/0/0/7", icons)) { std::cerr << "no se pudieron leer los NARC\n"; return 1; }
        // WL_PROTO_INDEX: índice interno de la especie nueva (por defecto, el primero libre del archivo personal).
        const int index = std::getenv("WL_PROTO_INDEX") ? std::stoi(std::getenv("WL_PROTO_INDEX")) : static_cast<int>(personal.files.size());
        if (index < static_cast<int>(personal.files.size())) { std::cerr << "el índice ya existe\n"; return 1; }
        std::cout << "personal " << personal.files.size() << " learnsets " << learn.files.size() << " evoluciones " << evo.files.size()
                  << " gráficos " << gfx.files.size() << " (" << gfx.files.size() / 20 << " especies)\n";
        const auto grow = [&](Narc& n, std::size_t count, const std::vector<Bytes>& copy) {
            while (n.files.size() < count) n.files.push_back(copy.at(n.files.size() % copy.size()));
        };
        {
            // El archivo 709 del NARC personal es la tabla de número regional por especie (u16, 999 = no está):
            // se amplía hasta el índice nuevo para que la pantalla de datos no lea fuera de ella.
            auto& regional = personal.files.at(709);
            std::cout << "tabla regional " << regional.size() / 2 << " entradas\n";
            while (regional.size() < (static_cast<std::size_t>(index) + 1) * 2) { regional.push_back(999 & 0xFF); regional.push_back(999 >> 8); }
        }
        grow(personal, static_cast<std::size_t>(index), {personal.files.at(0)});  // huecos: entrada vacía
        personal.files.push_back(personal.files.at(static_cast<std::size_t>(source)));
        grow(learn, static_cast<std::size_t>(index), {Bytes{0xFF, 0xFF, 0xFF, 0xFF}});
        learn.files.push_back(learn.files.at(static_cast<std::size_t>(source)));
        grow(evo, static_cast<std::size_t>(index), {Bytes(42, 0)});
        evo.files.push_back(Bytes(evo.files.at(static_cast<std::size_t>(source)).size(), 0));  // sin evolución
        std::vector<Bytes> sprite(gfx.files.begin() + source * 20, gfx.files.begin() + source * 20 + 20);
        // El juego busca el sprite de la especie s > 651 en el archivo (s - 2) · 20 (no hay sprites de huevo).
        // Hasta el 15065 están los de las formas y sus paletas: una especie nueva debe usar s >= 756.
        const std::size_t slot = index > 651 ? static_cast<std::size_t>(index) - 2 : static_cast<std::size_t>(index);
        while (gfx.files.size() < (slot + 1) * 20) gfx.files.push_back(gfx.files.at(0));
        std::copy(sprite.begin(), sprite.end(), gfx.files.begin() + static_cast<std::ptrdiff_t>(slot * 20));
        if (const char* sprite_path = std::getenv("WL_PROTO_SPRITE")) {
            // Sprite propio (G5SP de tools/pokemon-sprite-indices.ps1): dibujos de una sola celda (frente 0/1,
            // espalda 9/10) y paletas normal y variocolor (18/19). Los de combate animado (2-8, 11-17) siguen
            // siendo los del donante.
            std::ifstream in(std::filesystem::u8path(sprite_path), std::ios::binary);
            const Bytes g5sp((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (g5sp.size() != 8 + 64 + 2 * 9216 || std::string(g5sp.begin(), g5sp.begin() + 4) != "G5SP") { std::cerr << "G5SP no válido\n"; return 1; }
            const auto single_cell = [&](std::size_t file, std::size_t image) {
                Bytes chars = lz_decompress(gfx.files.at(slot * 20 + file));
                if (chars.size() != 0x30 + 4608) { std::cerr << "dibujo de una celda inesperado\n"; return false; }
                for (std::size_t ty = 0; ty < 12; ++ty)
                    for (std::size_t tx = 0; tx < 12; ++tx)
                        for (std::size_t y = 0; y < 8; ++y)
                            for (std::size_t x = 0; x < 8; x += 2) {
                                const std::size_t p = 8 + 64 + image * 9216 + (ty * 8 + y) * 96 + tx * 8 + x;
                                chars[0x30 + (ty * 12 + tx) * 32 + y * 4 + x / 2] = static_cast<std::uint8_t>((g5sp[p] & 15) | (g5sp[p + 1] & 15) << 4);
                            }
                gfx.files.at(slot * 20 + file) = lz_compress(chars);
                return true;
            };
            if (!single_cell(0, 0) || !single_cell(1, 0) || !single_cell(9, 1) || !single_cell(10, 1)) return 1;
            // Sprite animado (combate y pantalla de datos): estructura de Metapod (especie 11, una sola parte) con
            // la celda 0 reescrita para dibujar los 96x96 completos y las demás celdas vacías. La hoja de dibujos
            // es un mapa de bits lineal de 256x128 a 4 bits; la imagen va en su esquina superior izquierda.
            constexpr std::size_t donor = 11;
            for (std::size_t k = 2; k <= 8; ++k) {
                gfx.files.at(slot * 20 + k) = gfx.files.at(donor * 20 + k);
                // La espalda usa la misma estructura de una celda que el frente (la de Metapod tiene tres celdas).
                gfx.files.at(slot * 20 + 9 + k) = gfx.files.at(donor * 20 + k);
            }
            const auto animated = [&](std::size_t chars_file, std::size_t cells_file, std::size_t image, int dy) {
                Bytes chars = lz_decompress(gfx.files.at(slot * 20 + chars_file));
                if (chars.size() < 0x30 + 16384 || u32(chars, 0x24) != 1) { std::cerr << "hoja de dibujos inesperada\n"; return false; }
                std::fill(chars.begin() + 0x30, chars.begin() + 0x30 + 16384, 0);
                // dy > 0 sube el dibujo dentro de su lienzo (las filas de arriba transparentes se descartan).
                std::size_t empty = 0;
                while (empty < 96 && std::all_of(g5sp.begin() + static_cast<std::ptrdiff_t>(8 + 64 + image * 9216 + empty * 96),
                                                 g5sp.begin() + static_cast<std::ptrdiff_t>(8 + 64 + image * 9216 + empty * 96 + 96),
                                                 [](std::uint8_t v) { return v == 0; })) ++empty;
                const std::size_t shift = std::min<std::size_t>(empty, static_cast<std::size_t>(std::max(dy, 0)));
                for (std::size_t y = 0; y + shift < 96; ++y)
                    for (std::size_t x = 0; x < 96; x += 2) {
                        const std::size_t p = 8 + 64 + image * 9216 + (y + shift) * 96 + x;
                        chars[0x30 + y * 128 + x / 2] = static_cast<std::uint8_t>((g5sp[p] & 15) | (g5sp[p + 1] & 15) << 4);
                    }
                gfx.files.at(slot * 20 + chars_file) = lz_compress(chars);
                Bytes cells = gfx.files.at(slot * 20 + cells_file);
                if (cells.size() < 0x30 || std::string(cells.begin(), cells.begin() + 4) != "RECN" || (u16(cells, 0x1A) & 1)) { std::cerr << "celdas inesperadas\n"; return false; }
                const std::size_t count = u16(cells, 0x18), table = 0x18 + u32(cells, 0x1C), section_end = 0x10 + u32(cells, 0x14);
                // Nueva sección: misma cabecera, celda 0 con 4 OAM (64x64, 32x64, 64x32, 32x32) y el resto vacías.
                Bytes section(cells.begin() + 0x10, cells.begin() + static_cast<std::ptrdiff_t>(table));
                const auto y = [](int base, std::uint16_t high) { return static_cast<std::uint16_t>(high | (base & 0xFF)); };
                const std::uint16_t oams[4][3] = {{y(-48, 0x0300), 0xC1D0, 0}, {y(-48, 0x8300), 0xC010, 8}, {y(16, 0x4300), 0xC1D0, 256}, {y(16, 0x0300), 0x8010, 264}};
                for (std::size_t c = 0; c < count; ++c) {
                    Bytes entry(8, 0);
                    put16(entry, 0, c == 0 ? 4 : 0);
                    put16(entry, 2, u16(cells, table + c * 8 + 2));
                    section.insert(section.end(), entry.begin(), entry.end());
                }
                for (const auto& oam : oams)
                    for (std::uint16_t v : oam) { section.push_back(static_cast<std::uint8_t>(v)); section.push_back(static_cast<std::uint8_t>(v >> 8)); }
                while (section.size() % 4) section.push_back(0);
                put32(section, 4, static_cast<std::uint32_t>(section.size()));
                Bytes rebuilt(cells.begin(), cells.begin() + 0x10);
                rebuilt.insert(rebuilt.end(), section.begin(), section.end());
                rebuilt.insert(rebuilt.end(), cells.begin() + static_cast<std::ptrdiff_t>(section_end), cells.end());
                put32(rebuilt, 8, static_cast<std::uint32_t>(rebuilt.size()));
                gfx.files.at(slot * 20 + cells_file) = rebuilt;
                return true;
            };
            const int back_dy = std::getenv("WL_PROTO_BACK_DY") ? std::atoi(std::getenv("WL_PROTO_BACK_DY")) : 40;
            if (!animated(2, 4, 0, 0) || !animated(11, 13, 1, back_dy)) return 1;
            gfx.files.at(slot * 20 + 3).clear();
            gfx.files.at(slot * 20 + 12).clear();
            for (std::size_t p = 0; p < 2; ++p) {
                auto& palette = gfx.files.at(slot * 20 + 18 + p);
                std::copy(g5sp.begin() + 8 + static_cast<std::ptrdiff_t>(p * 32), g5sp.begin() + 8 + static_cast<std::ptrdiff_t>(p * 32 + 32), palette.end() - 32);
            }
            std::cout << "sprite propio " << u16(g5sp, 4) << " (" << u16(g5sp, 6) << " colores)\n";
        }
        {
            // ¿Las claves del original siguen la fórmula 0x7C89 + j·0x2983? (las entradas nuevas la usan)
            const auto& f = text.files.at(90);
            const std::size_t section = u32(f, 12), count = u16(f, 2);
            std::size_t same = 0;
            for (std::size_t j = 0; j < count; ++j) {
                const std::size_t e = section + 4 + j * 8, at = section + u32(f, e), n = u16(f, e + 4);
                std::uint16_t key = static_cast<std::uint16_t>(u16(f, at + (n - 1) * 2) ^ 0xFFFF);
                for (std::size_t k = n; k-- > 1;) key = static_cast<std::uint16_t>(key >> 3 | key << 13);
                same += key == static_cast<std::uint16_t>(0x7C89 + j * 0x2983);
            }
            std::cout << "claves con la fórmula " << same << "/" << count << " (desconocido de cabecera " << u32(f, 8) << ")\n";
        }
        // Iconos (a/0/0/7): 8 archivos de paletas y animaciones, luego 2 por especie (macho y hembra); el juego
        // usa 8 + s·2 sin el desplazamiento de los sprites.
        std::cout << "iconos " << icons.files.size() << '\n';
        while (icons.files.size() < 8 + (static_cast<std::size_t>(index) + 1) * 2) icons.files.push_back(icons.files.at(8));
        icons.files.at(8 + static_cast<std::size_t>(index) * 2) = icons.files.at(8 + static_cast<std::size_t>(source) * 2);
        icons.files.at(9 + static_cast<std::size_t>(index) * 2) = icons.files.at(9 + static_cast<std::size_t>(source) * 2);
        auto names = decode_gen5_raw(text.files.at(90));
        const auto pad = to_gen5_chars("-");
        while (names.size() < static_cast<std::size_t>(index)) names.push_back(pad);
        names.push_back(to_gen5_chars("Prototipo"));
        std::cout << "nombres " << names.size() << '\n';
        text.files.at(90) = encode_gen5_raw(names, text.files.at(90));
        int slots = 0;
        for (auto& f : wild.files)
            for (std::size_t s = 0; s + 232 <= f.size(); s += 232)
                for (std::size_t k = 0; k < 56; ++k) { put16(f, s + 8 + k * 4, static_cast<std::uint32_t>(index)); ++slots; }
        // WL_PROTO_SKIP: lista de rutas que no se parchean (para aislar qué archivo rompe el arranque).
        const std::string skip = std::getenv("WL_PROTO_SKIP") ? std::getenv("WL_PROTO_SKIP") : "";
        for (const auto& [path, n] : {std::pair{"a/0/1/6", &personal}, {"a/0/1/8", &learn}, {"a/0/1/9", &evo}, {"a/0/0/4", &gfx}, {"a/0/0/2", &text}, {"a/1/2/7", &wild}, {"a/0/0/7", &icons}})
            if (skip.find(path) == std::string::npos)
            if (!patch.replace_file(*rom.file_id(path), n->build(), error)) { std::cerr << error << '\n'; return 1; }
        if (std::getenv("WL_PROTO_STARTER")) {
            // QA: los tres iniciales del script 854 pasan a ser la especie nueva (equipo, resumen y primer combate).
            constexpr int offsets[] = {0x58B, 0x590, 0x595, 0x7D0, 0xB6F, 0xEB0, 0x106F, 0x5C0, 0x5C5, 0x5CA, 0x7EE,
                                       0xB33, 0xECE, 0x108D, 0x5E2, 0x5E7, 0x5EC, 0x7F9, 0xB51, 0xED9, 0x1098};
            Narc scripts;
            if (!load("a/0/5/6", scripts)) { std::cerr << "sin scripts\n"; return 1; }
            const int starter = std::atoi(std::getenv("WL_PROTO_STARTER")) > 1 ? std::atoi(std::getenv("WL_PROTO_STARTER")) : index;
            for (int at : offsets) put16(scripts.files.at(854), static_cast<std::size_t>(at), static_cast<std::uint32_t>(starter));
            if (!patch.replace_file(*rom.file_id("a/0/5/6"), scripts.build(), error)) { std::cerr << error << '\n'; return 1; }
        }
        const auto out = patch.serialize();
        std::ofstream(std::filesystem::u8path(argv[4]), std::ios::binary).write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
        std::cout << "índice nuevo " << index << " (copia de " << source << "), huecos salvajes " << slots << ", parche " << out.size() << " bytes\n";
        return 0;
    }
    // compare-catalog <rom> <carpeta de fuentes>: diferencias entre la ROM y la referencia Gen IX.
    if (cmd == "compare-catalog" && argc == 4) {
        const auto dir = std::filesystem::u8path(argv[3]);
        ReferenceCatalog ref;
        std::vector<std::string> errors;
        Gen5Catalog rom_catalog;
        if (!import_showdown(read_text(dir / "pokedex.json"), read_text(dir / "moves.json"), ref, errors) ||
            !load_gen5_catalog(rom, rom_catalog, error)) { std::cerr << "no se pudo cargar\n"; return 1; }
        std::map<int, const CatalogSpecies*> base;
        for (const auto& s : ref.species) if (s.form.empty()) base[s.num] = &s;
        int fairy = 0, retype = 0, bst = 0;
        std::string fairy_list;
        for (const auto& s : rom_catalog.species) {
            const auto* r = base.count(s.id) ? base[s.id] : nullptr;
            if (!r) continue;
            const bool same_types = r->types[0] == s.types[0] && (r->types[1] == s.types[1] || (r->types[1] < 0 && s.types[1] == s.types[0]));
            if (!same_types) {
                ++retype;
                if (r->types[0] == 17 || r->types[1] == 17) { ++fairy; if (fairy <= 12) fairy_list += r->name + " "; }
            }
            bst += r->bst() != s.bst;
        }
        std::map<int, const CatalogMove*> moves;
        for (const auto& m : ref.moves) moves[m.num] = &m;
        int move_power = 0, move_acc = 0, move_type = 0;
        for (const auto& m : rom_catalog.moves) {
            const auto* r = moves.count(m.id) ? moves[m.id] : nullptr;
            if (!r) continue;
            move_power += r->power != m.power;
            move_acc += r->accuracy != m.accuracy && !(r->accuracy == 101 && m.accuracy == 101);
            move_type += r->type != m.type;
        }
        std::cout << "especies de la ROM " << rom_catalog.base_species << ": " << retype << " con otros tipos en Gen IX (" << fairy
                  << " ahora Hada: " << fairy_list << "...), " << bst << " con BST distinto\n";
        std::cout << "movimientos de la ROM " << rom_catalog.moves.size() << ": potencia distinta " << move_power << ", precisión " << move_acc
                  << ", tipo " << move_type << '\n';
        return 0;
    }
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
            std::cout << "cabecera:";
            for (std::size_t k = 0; k < 20 && k < original.size(); ++k) std::printf(" %02X", original[k]);
            std::cout << " (tamaño " << original.size() << ")\n";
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
        if (!std::getenv("WL_POC_NOWAIT")) strings.at(index).insert(strings.at(index).end() - 1, {0xF000, 0xBE01, 0x0000});  // esperar a un botón
        if (const char* extra = std::getenv("WL_POC_APPEND")) for (int k = std::atoi(extra); k > 0; --k) strings.push_back(to_gen5_chars("-"));  // entradas añadidas
        narc.files[file] = encode_gen5_raw(strings, narc.files[file]);
        RomPatch patch(rom);
        if (!patch.replace_file(*id, narc.build(), error)) { std::cerr << error << '\n'; return 1; }
        const auto bytes = patch.serialize();
        std::ofstream(std::filesystem::u8path(argv[7]), std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        std::cout << "parche " << bytes.size() << " bytes, " << patch.ranges() << " rangos\n";
        return 0;
    }
    if (cmd == "generate" && argc >= 6) {
        // generate <rom> <edición> <semilla> <preset> [salida.g5rp] [config.json]
        Gen5Catalog catalog;
        if (!load_gen5_catalog(rom, catalog, error)) { std::cerr << error << '\n'; return 1; }
        std::cout << "catalogo " << catalog.hash << " especies " << catalog.base_species << " movimientos " << catalog.moves.size()
                  << " habilidades " << catalog.abilities.size() << " formas con datos propios " << catalog.forms.size()
                  << " OHKO " << catalog.ohko_moves.size() << '\n';
        for (const auto& note : catalog.notes) std::cout << "nota: " << note << '\n';
        wl::pokemon::RandomConfig config;
        wl::pokemon::apply_preset(config, argv[5]);
        if (argc >= 8) {
            std::ifstream in(std::filesystem::u8path(argv[7]), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), {});
            if (!wl::pokemon::import_random(text, config, error)) { std::cerr << "config: " << error << '\n'; return 1; }
        }
        config.edition = argv[3];
        config.seed = argv[4];
        if (std::getenv("WL_RAND_EXPANSION")) { config.expansion = true; config.generations = 0x1FF; }  // QA: generaciones I–IX
        if (argc < 8)
            for (const auto& f : wl::pokemon::fields)
                if (!catalog.supported.count(f.option)) config[f.option] = 0;
        if (std::getenv("WL_RAND_DEBUG")) {
            Narc p; Bytes b; rom.read_file(*rom.file_id("a/0/1/6"), b); p.parse(b);
            std::cout << "personal " << p.files.size() << '\n';
            for (std::size_t i = 1; i < p.files.size(); ++i) if (p.files[i].size() >= 76 && p.files[i][32] > 1) std::cout << i << ":" << int(p.files[i][32]) << "@" << u16(p.files[i], 28) << " ";
            std::cout << '\n';
        }
        for (const auto& e : wl::pokemon::validate(config)) { std::cerr << "config: " << e << '\n'; return 1; }
        const auto start = std::chrono::steady_clock::now();
        Gen5Result a, b;
        Bytes item_table, ability_table;
        if (base && *base && config.expansion) {
            const auto read_side = [&](const char* suffix, Bytes& table) {
                auto path = std::filesystem::u8path(base);
                path += suffix;
                std::error_code ec;
                if (std::filesystem::exists(path, ec)) {
                    const auto data = read_text(path);
                    table.assign(data.begin(), data.end());
                    return !table.empty();
                }
                return !ec;
            };
            if (!read_side(".objetos", item_table) || !read_side(".habilidades", ability_table)) {
                std::cerr << "No se pudo leer una tabla de habilidades u objetos de la expansión.\n";
                return 1;
            }
        }
        if (!randomize_gen5(rom, catalog, config, a, error, {}, item_table, ability_table) ||
            !randomize_gen5(rom, catalog, config, b, error, {}, item_table, ability_table)) {
            std::cerr << error << '\n';
            return 1;
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count() / 2;
        std::cout << "parche " << a.patch.size() << " bytes sha " << a.patch_sha256 << " en " << ms << " ms\n";
        if (a.patch != b.patch || a.manifest != b.manifest) { std::cerr << "La generación no fue determinista.\n"; return 1; }
        std::cout << "determinista SI\n";
        for (const auto& line : a.summary) std::cout << "  " << line << '\n';
        Gen5Scan scan;
        if (!scan_gen5(rom, a.patch, catalog, scan, error, expansion_ability_format(ability_table) == 2)) { std::cerr << error << '\n'; return 1; }
        std::cout << "scan OHKO nivel " << scan.ohko_learnset << " huevo " << scan.ohko_egg << " entrenadores " << scan.ohko_trainer
                  << " equipos fijos " << scan.ohko_facilities << " metronomo " << scan.metronome_learnset << '/'
                  << scan.metronome_egg << '/' << scan.metronome_trainer << '/' << scan.metronome_facilities
                  << " superguarda " << scan.wonder_guard << " huecos salvajes " << scan.wild_slots << " pokemon entrenador " << scan.trainer_mons << '\n';
        if (a.starters[0]) {
            std::array<int, 3> starters{a.starters[0], a.starters[1], a.starters[2]};
            std::sort(starters.begin(), starters.end());
            std::sort(scan.first_rival.begin(), scan.first_rival.end());
            if (starters != scan.first_rival) {
                std::cerr << "El primer rival no conserva las variantes de iniciales.\n";
                return 1;
            }
            if (std::getenv("WL_RAND_DEBUG"))
                std::cout << "iniciales (orden de caja): " << a.starters[0] << ' ' << a.starters[1] << ' ' << a.starters[2] << '\n';
        }
        if (scan.ohko_learnset || scan.ohko_egg || scan.ohko_trainer || scan.ohko_facilities ||
            scan.metronome_learnset || scan.metronome_egg || scan.metronome_trainer || scan.metronome_facilities ||
            (config[wl::pokemon::Option::Abilities] && config[wl::pokemon::Option::WonderGuard] && scan.wonder_guard)) {
            std::cerr << "El parche conserva movimientos o habilidades vetados.\n";
            return 1;
        }
        if (argc >= 7) {
            std::ofstream(std::filesystem::u8path(argv[6]), std::ios::binary).write(reinterpret_cast<const char*>(a.patch.data()), static_cast<std::streamsize>(a.patch.size()));
            std::ofstream(std::filesystem::u8path(std::string(argv[6]) + ".json"), std::ios::binary) << a.manifest;
        }
        return 0;
    }
    std::cerr << "orden desconocida\n";
    return 2;
}
