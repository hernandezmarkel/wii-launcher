#include "wl/pokemon/rand/gen5.h"
// Pruebas sintéticas del núcleo del randomizador y de las partidas (sin ROM comercial).
#include "wl/pokemon/rand/catalog.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/nds.h"
#include "wl/pokemon/rand/run_migration.h"
#include "wl/pokemon/rand/wonder_trade.h"
#include "wl/pokemon/gen5.h"
#include "wl/pokemon/slots.h"

#include <map>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <thread>

using namespace wl::pokemon;
using namespace wl::pokemon::rand;
namespace fs = std::filesystem;

#define CHECK(expr) do { if (!(expr)) { std::cerr << __FILE__ << ":" << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (false)

static void rng() {
    Rng a("semilla", "wild"), b("semilla", "wild"), c("semilla", "trainers"), d("otra", "wild");
    bool differs_stream = false, differs_seed = false;
    for (int i = 0; i < 64; ++i) {
        const auto x = a.next();
        CHECK(x == b.next());
        differs_stream |= x != c.next();
        differs_seed |= x != d.next();
    }
    CHECK(differs_stream && differs_seed);
    // Valor fijo: protege la reproducibilidad entre versiones del launcher (cambiarlo exige nuevo algoritmo).
    Rng fixed("wl", "test");
    CHECK(fixed.below(1000) == Rng("wl", "test").below(1000));
    Rng r("x", "y");
    std::set<std::uint32_t> seen;
    for (int i = 0; i < 2000; ++i) { const auto v = r.below(7); CHECK(v < 7); seen.insert(v); }
    CHECK(seen.size() == 7);
    std::vector<int> v{1, 2, 3, 4, 5, 6};
    r.shuffle(v);
    CHECK(std::set<int>(v.begin(), v.end()).size() == 6);
    CHECK(sha256_hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(generation_of(1) == 1 && generation_of(649) == 5 && generation_of(650) == 6 && generation_of(1025) == 9 && generation_of(1026) == 0);
    CHECK(is_legendary(150) && is_mythical(151) && !is_legendary(151) && is_ultra_beast(793) && !is_ultra_beast(649));
}

static void formats() {
    Narc n;
    n.names = {'B', 'T', 'N', 'F', 0x10, 0, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0};
    n.files = {{1, 2, 3}, {}, {9, 9, 9, 9, 9}};
    const auto archive = n.build();
    Narc back;
    CHECK(back.parse(archive) && back.files == n.files && back.names == n.names);
    CHECK(back.source_offsets.size() == n.files.size());
    for (std::size_t i = 0; i < n.files.size(); ++i) {
        const auto at = back.source_offsets[i];
        CHECK(at + n.files[i].size() <= archive.size());
        CHECK(std::equal(n.files[i].begin(), n.files[i].end(), archive.begin() + at));
    }
    auto wrong_count = archive;
    put16(wrong_count, 24, 0xFFFF);
    CHECK(!back.parse(wrong_count));
    CHECK(!back.parse({'N', 'O'}));
    std::vector<std::vector<std::uint16_t>> strings{to_gen5_chars("Hola"), to_gen5_chars("¡Ñandú!\nSegunda"), {0xF000, 0xBE01, 0, 'A', 0xFFFF}};
    const auto file = encode_gen5_raw(strings);
    CHECK(decode_gen5_raw(file) == strings);
    const auto text = decode_gen5_text(file);
    CHECK(text.size() == 3 && text[0] == "Hola" && text[1] == "¡Ñandú!\nSegunda" && text[2] == "A");
    // Recodificar con el original conserva claves y bytes.
    CHECK(encode_gen5_raw(decode_gen5_raw(file), file) == file);
}

static void slots() {
    const fs::path root = fs::temp_directory_path() / "wl rand slots";
    std::error_code ec;
    fs::remove_all(root, ec);
    SlotStore s{root, {}};
    std::string error;
    CHECK(s.load(error) && s.slots.empty());
    s.ensure_main({"pokemon-white-2", "pokemon-black-2"});
    CHECK(s.slots.size() == 2 && s.slots[0].id == "principal-pokemon-white-2" && s.slots[0].state == SlotState::Active && s.slots[1].state == SlotState::Active);
    CHECK(slot_folder(s.slots[0]) == "principal" && s.folder(s.slots[1]) == root / "pokemon-black-2" / "principal");
    SaveSlot r{s.new_id("random"), "pokemon-white-2", "Mi Randomlocke", "", Mode::Randomlocke, SlotState::Active, 0, 0, 0, 0, {}};
    r.config_json = "{\"seed\":\"x\"}";
    s.slots.push_back(r);
    fs::create_directories(s.folder(r) / "random");
    std::ofstream(s.folder(r) / "random" / "run.g5rp") << "G5RP";
    CHECK(s.save(error));
    SlotStore again{root, {}};
    CHECK(again.load(error) && again.slots.size() == 3 && again.slots[2].config_json == r.config_json && again.slots[2].mode == Mode::Randomlocke);
    SaveSlot copy;
    CHECK(again.duplicate(again.slots[2], copy, error) && copy.state == SlotState::Inactive && copy.id != r.id);
    CHECK(fs::exists(again.folder(copy) / "random" / "run.g5rp") && fs::exists(again.folder(r) / "random" / "run.g5rp"));
    // Lista dañada: error, y no se reescribe.
    std::ofstream(root / "slots.json") << "{roto";
    SlotStore broken{root, {}};
    CHECK(!broken.load(error));
    fs::remove_all(root, ec);
}

static void rom_padding_between_relocated_files() {
    const auto path = fs::temp_directory_path() / "wl-rand-padding.nds";
    Bytes image(0xe000, 0xff);
    std::fill_n(image.begin(), 0x1000, 0);
    put32(image, 0x40, 0x4000);
    put32(image, 0x44, 9);
    put32(image, 0x48, 0x4200);
    put32(image, 0x4c, 16);
    put32(image, 0x80, 0x9000);
    put32(image, 0x4000, 8);
    put16(image, 0x4004, 0);
    put16(image, 0x4006, 1);
    image[0x4008] = 0;
    put32(image, 0x4200, 0x8800);
    put32(image, 0x4204, 0x8a00);
    put32(image, 0x4208, 0x8a00);
    put32(image, 0x420c, 0x8c00);
    image[0x9800] = 0x29;  // dato ajeno a la FAT que corta el primer tramo de relleno
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(image.data()), image.size());

    {
        NdsRom rom;
        std::string error;
        CHECK(rom.open(path, error));
        Bytes previous{'G', '5', 'R', 'P', 1, 0, 0, 0, 3, 0, 0, 0};
        const auto append = [&](std::uint32_t at, const Bytes& data) {
            Bytes record(12);
            put32(record, 0, at);
            put32(record, 8, static_cast<std::uint32_t>(data.size()));
            previous.insert(previous.end(), record.begin(), record.end());
            previous.insert(previous.end(), data.begin(), data.end());
        };
        Bytes entry(8);
        put32(entry, 0, 0xd800);
        put32(entry, 4, 0xe000);
        append(0x4208, entry);
        append(0xa040, Bytes(0x1c0, 0x12));  // rango protegido del parche, fuera de la FAT
        append(0xd800, Bytes(0x800, 0x36));
        CHECK(rom.apply_patch(previous, error));
        RomPatch patch(rom);
        const Bytes grown(0x900, 0x55);
        CHECK(patch.replace_file(0, grown, error));
        CHECK(rom.apply_patch(patch.serialize(), error));
        CHECK(rom.file_range(0).first == 0xa200);
        Bytes got;
        CHECK(rom.read_file(0, got) && got == grown);
        CHECK(rom.read_file(1, got) && got == Bytes(0x800, 0x36));
        CHECK(rom.read_original_file(0, got) && got == Bytes(0x200, 0xff));
        CHECK(rom.read_original_file(1, got) && got == Bytes(0x200, 0xff));
        CHECK(rom.read(0x9800, 1, got) && got == Bytes{0x29});
        CHECK(rom.read(0xa040, 0x1c0, got) && got == Bytes(0x1c0, 0x12));

        RomPatch again(rom);
        const Bytes larger(0xa00, 0x56);
        CHECK(again.replace_file(0, larger, error));
        CHECK(rom.apply_patch(again.serialize(), error));
        CHECK(rom.overlay().count(0xa200) == 0);
        CHECK(rom.read_file(0, got) && got == larger);
    }
    fs::remove(path);
}

static void expansion_sprite_bounds() {
    constexpr std::size_t donor = 11 * 20;
    constexpr std::size_t slot = 12;
    const std::size_t target = slot * 20;
    Narc gfx;
    gfx.files.resize(target + 20);
    const Bytes still = lz_compress(Bytes(0x30 + 4608, 0));
    gfx.files[target] = gfx.files[target + 9] = still;
    gfx.files[target + 18] = gfx.files[target + 19] = Bytes(32, 0);

    Bytes chars(0x30 + 16384, 0);
    put32(chars, 0x24, 1);
    gfx.files[donor + 2] = lz_compress(chars);
    Bytes cells(0x30, 0);
    std::copy_n("RECN", 4, cells.begin());
    put32(cells, 0x14, 0x20);
    put16(cells, 0x18, 1);
    put32(cells, 0x1c, 8);
    gfx.files[donor + 4] = cells;
    Bytes geometry(64, 0);
    put32(geometry, 0, 1);
    put32(geometry, 12, static_cast<std::uint32_t>(-24 * 256));
    put32(geometry, 16, 24 * 256);
    put32(geometry, 20, 48 * 4096);
    put32(geometry, 24, 48 * 4096);
    put32(geometry, 28, 16 * 4096);
    put32(geometry, 32, 16 * 4096);
    put32(geometry, 44, 8 * 4096);
    gfx.files[donor + 8] = geometry;

    // Píxeles por fuera de la región de 48×48 del donante y al borde superior.
    Bytes sprite(72 + 2 * 9216, 0);
    std::copy_n("G5SP", 4, sprite.begin());
    sprite[72 + 3 * 96 + 89] = sprite[72 + 72 * 96 + 20] = 1;
    sprite[72 + 9216 + 20 * 96 + 78] = sprite[72 + 9216 + 70 * 96 + 17] = 1;
    std::string error;
    CHECK(pack_g5sp_sprite(gfx, slot, sprite, error));
    const auto& front = gfx.files[target + 8];
    const auto& back = gfx.files[target + 17];
    CHECK(u16(front, 4) == 70 && u16(front, 6) == 70);
    CHECK(u32(front, 28) == 16 * 4096 && u32(front, 32) == 0);
    CHECK(u32(front, 20) == 80 * 4096 && u32(front, 24) == 80 * 4096);
    CHECK(u16(back, 4) == 62 && u16(back, 6) == 51);
    CHECK(u32(back, 28) == 16 * 4096 && u32(back, 32) == 0);
    CHECK(u32(back, 20) == 64 * 4096 && u32(back, 24) == 56 * 4096);
    CHECK(u32(back, 44) == 0 && gfx.files[donor + 8] == geometry);
}

static std::size_t chars_of(const std::string& text) {
    return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](unsigned char ch) {
        return (ch & 0xC0) != 0x80;
    }));
}

// BUG-05: ninguna habilidad con nombre se queda sin descripción. 308–314 no tienen texto en español en PokeAPI
// de6760be (comprobado con ability_flavor_text.csv); antes la corta salía «-» y la informativa «Nombre: ».
static bool two_short_lines(const std::string& text) {
    const auto first = text.find('\n');
    const auto a = text.substr(0, first);
    const auto b = first == std::string::npos ? std::string() : text.substr(first + 1);
    return !a.empty() && chars_of(a) <= 22 && b.find('\n') == std::string::npos && chars_of(b) <= 22;
}

static void ability_descriptions() {
    const std::pair<int, const char*> without_text[] = {{308, "Turbotaladro"}, {309, "Piel Dragontina"}, {310, "Megasolar"},
                                                        {311, "Salpicante"}, {312, "Impulso Anguila"}, {313, "Crin de Fuego"},
                                                        {314, "Aura Protectora"}};
    for (const auto& [id, name] : without_text) {
        const auto t = ability_texts(id, name, "");
        CHECK(t.own_text && !t.missing);
        CHECK(two_short_lines(t.short_text) && t.short_text != "-");
        CHECK(t.info_text.rfind(std::string(name) + ":", 0) == 0 && chars_of(t.info_text) > chars_of(name) + 10);
    }
    // Lo que no está implementado no se promete: Impulso Anguila no habla de subir características.
    CHECK(ability_texts(312, "Impulso Anguila", "").info_text.find("aument") == std::string::npos);
    // Con texto oficial no cambia nada respecto a antes (incluido el corte de la corta a dos líneas, pendiente:
    // 134 habilidades lo sufren con PokeAPI de6760be).
    const auto official = ability_texts(200, "Acero Templado", "Potencia los movimientos de tipo Acero.");
    CHECK(!official.own_text && !official.missing && official.short_text == "Potencia los\nmovimientos de tipo");
    CHECK(official.info_text == "Acero Templado: Potencia los\nmovimientos de tipo Acero.");
    // Una habilidad nueva sin texto ni ficha propia se marca para avisar, nunca queda en blanco.
    const auto unknown = ability_texts(299, "Futura", "");
    CHECK(unknown.missing && unknown.short_text == "Sin descripción." && unknown.info_text.rfind("Futura: ", 0) == 0);
}

// BUG-03: Grutas Ocultas con flujo aleatorio propio. Datos sintéticos (sin ROM): dos grutas con el formato esperado
// y una corta, que no se toca.
static Bytes synthetic_grotto(int first_species) {
    Bytes file(2 * kGrottoVersionBlock + 4, 0xEE);  // relleno que no debe cambiar
    for (std::size_t version = 0; version < 2; ++version)
        for (std::size_t r = 0; r < kGrottoRarities; ++r)
            for (std::size_t g = 0; g < kGrottoGroups; ++g)
                put16(file, version * kGrottoVersionBlock + r * kGrottoRaritySlot + g * 2,
                      static_cast<std::uint32_t>(first_species + static_cast<int>(version * 100 + r * 4 + g)));
    return file;
}

static void hidden_grottos() {
    Narc original;
    original.files = {synthetic_grotto(10), synthetic_grotto(200), Bytes(40, 0x01)};
    const auto run = [&](const std::string& seed, int version, Narc& out, int& skipped) {
        out = original;
        Rng rng(seed, kGrottoStream);
        std::map<int, int> map;
        return randomize_hidden_grottos(out, version, 649, [&](int species) {
            auto it = map.find(species);
            if (it == map.end()) it = map.emplace(species, 1 + static_cast<int>(rng.below(649))).first;
            return it->second;
        }, skipped);
    };
    Narc a, b, c;
    int skipped = 0;
    CHECK(run("semilla", 1, a, skipped) == 24 && skipped == 1);  // 2 grutas x 3 rarezas x 4 grupos; la corta, fuera
    run("semilla", 1, b, skipped);
    CHECK(a.files == b.files);                                   // determinista
    run("otra", 1, c, skipped);
    CHECK(a.files != c.files);
    CHECK(a.files[2] == original.files[2]);                      // formato inesperado: intacta
    for (std::size_t f = 0; f < 2; ++f) {
        // Solo cambian las especies de Blanco 2 (bloque 1); Negro 2 y el relleno quedan igual.
        for (std::size_t at = 0; at < original.files[f].size(); ++at) {
            const bool species_byte = at >= kGrottoVersionBlock && at < 2 * kGrottoVersionBlock &&
                                      (at - kGrottoVersionBlock) % kGrottoRaritySlot < kGrottoGroups * 2;
            if (!species_byte) CHECK(a.files[f][at] == original.files[f][at]);
        }
        for (std::size_t r = 0; r < kGrottoRarities; ++r)
            for (std::size_t g = 0; g < kGrottoGroups; ++g) {
                const int species = u16(a.files[f], kGrottoVersionBlock + r * kGrottoRaritySlot + g * 2);
                CHECK(species >= 1 && species <= 649);
            }
    }
    // Una especie fuera de rango (formato distinto al esperado) deja esa gruta sin tocar.
    Narc odd;
    odd.files = {synthetic_grotto(10)};
    put16(odd.files[0], 6, 0x7FF);
    int odd_skipped = 0;
    CHECK(randomize_hidden_grottos(odd, 0, 649, [](int) { return 25; }, odd_skipped) == 0 && odd_skipped == 1);
    CHECK(randomize_hidden_grottos(odd, 2, 649, [](int) { return 25; }, odd_skipped) == 0);
    // Flujo propio: los números del flujo «wild» son los mismos aunque entre medias se sorteen las grutas con su
    // flujo. Referencia: «wild» sacado solo; después, «wild» intercalado con una pasada entera de las grutas.
    std::vector<std::uint64_t> reference;
    {
        Rng alone("semilla", "wild");
        for (int i = 0; i < 64; ++i) reference.push_back(alone.next());
    }
    Rng wild("semilla", "wild");
    for (int i = 0; i < 32; ++i) CHECK(wild.next() == reference[static_cast<std::size_t>(i)]);
    run("semilla", 1, c, skipped);
    run("otra", 0, c, skipped);
    for (int i = 32; i < 64; ++i) CHECK(wild.next() == reference[static_cast<std::size_t>(i)]);
    Rng grotto_stream("semilla", kGrottoStream), wild_stream("semilla", "wild");
    bool differs = false;
    for (int i = 0; i < 8; ++i) differs |= grotto_stream.next() != wild_stream.next();
    CHECK(differs);
}

static void set_grotto_flag(const char* value) {
#ifdef _WIN32
    _putenv_s("WL_RAND_GROTTOS", value ? value : "");
#else
    if (value) setenv("WL_RAND_GROTTOS", value, 1); else unsetenv("WL_RAND_GROTTOS");
#endif
}

// Sin WL_RAND_GROTTOS=1 las grutas no se sortean: randomize_gen5 no carga a/2/7/3 ni crea su flujo.
static void hidden_grottos_flag() {
    const char* saved = std::getenv("WL_RAND_GROTTOS");
    const std::string restore = saved ? saved : "";
    RandomConfig cfg;
    cfg[Option::Wild] = 2;
    set_grotto_flag(nullptr);
    CHECK(!hidden_grottos_enabled(cfg));
    set_grotto_flag("0");
    CHECK(!hidden_grottos_enabled(cfg));
    set_grotto_flag("1");
    CHECK(hidden_grottos_enabled(cfg));
    cfg[Option::WildDynamic] = 1;                // encuentros dinámicos: no hay tabla fija que sortear
    CHECK(!hidden_grottos_enabled(cfg));
    cfg[Option::WildDynamic] = 0;
    cfg[Option::Wild] = 0;                       // sin encuentros salvajes aleatorios, tampoco grutas
    CHECK(!hidden_grottos_enabled(cfg));
    set_grotto_flag(saved ? restore.c_str() : nullptr);
}

// Las grutas aplican los filtros de los salvajes (SOLUCIONES §6.2): legendarios, etapa, progresión y potencia.
static void hidden_grottos_rules() {
    std::vector<SpeciesEntry> table;
    const auto add = [&](int id, int bst, int stage, bool evolves, bool legendary = false, bool mythical = false) {
        SpeciesEntry s;
        s.id = id; s.bst = bst; s.stage = stage; s.evolves = evolves; s.legendary = legendary; s.mythical = mythical;
        table.push_back(s);
    };
    add(10, 300, 0, true);    // básico que evoluciona
    add(11, 320, 0, true);
    add(12, 500, 1, true);    // etapa 1
    add(13, 600, 2, false);   // final
    add(14, 580, 0, false, true);   // legendario
    add(15, 600, 0, false, false, true);  // singular
    add(700, 310, 0, true);   // fuera de Gen V: nunca en una gruta
    std::vector<const SpeciesEntry*> pool;
    for (const auto& s : table) pool.push_back(&s);
    const SpeciesEntry& basic = table[0];
    const auto draws = [&](const RandomConfig& cfg, const SpeciesEntry* original) {
        Rng rng("semilla", kGrottoStream);
        std::set<int> seen;
        for (int i = 0; i < 400; ++i) seen.insert(choose_grotto_species(rng, pool, original, cfg));
        return seen;
    };
    RandomConfig cfg;
    cfg[Option::Wild] = 2;
    auto seen = draws(cfg, &basic);
    CHECK(!seen.count(700) && !seen.count(0));
    CHECK(seen.count(14) && seen.count(15));     // sin filtros, los legendarios pueden salir
    cfg[Option::WildNoLegendaries] = 1;
    seen = draws(cfg, &basic);
    CHECK(!seen.count(14) && !seen.count(15) && !seen.count(700));
    CHECK(seen == (std::set<int>{10, 11, 12, 13}));
    cfg[Option::WildRestricted] = 1;             // misma etapa y misma evolución que el original
    seen = draws(cfg, &basic);
    CHECK(seen == (std::set<int>{10, 11}));
    cfg[Option::WildRestricted] = 0;
    cfg[Option::Progressive] = 1;                // etapa ≤ original y potencia ≤ 110 % del original
    seen = draws(cfg, &table[1]);
    for (int id : seen) CHECK(id == 10 || id == 11);
    // Ninguna candidata (todas filtradas) o especie desconocida: 0, la gruta conserva la original.
    std::vector<const SpeciesEntry*> only_legendary{&table[4]};
    Rng rng("semilla", kGrottoStream);
    CHECK(choose_grotto_species(rng, only_legendary, &basic, cfg) == 0);
    CHECK(choose_grotto_species(rng, pool, nullptr, cfg) == 0);
    // Determinista: misma semilla, misma secuencia.
    cfg = RandomConfig();
    cfg[Option::Wild] = 2;
    Rng a("semilla", kGrottoStream), b("semilla", kGrottoStream);
    for (int i = 0; i < 32; ++i) CHECK(choose_grotto_species(a, pool, &basic, cfg) == choose_grotto_species(b, pool, &basic, cfg));
}

static void expansion_items() {
    Bytes table(16 + 8 * 1024, 0);
    table[0] = 'G'; table[1] = '5'; table[2] = 'I'; table[3] = 'T'; table[4] = 1;
    const auto entry = [](int id) { return 16 + 8 * id; };
    table[entry(505)] = 4;
    table[entry(114) + 1] = kGen5FairyType + 1;
    put16(table, entry(114) + 2, 557);
    put16(table, entry(508) + 4, 219);  // un icono sin efecto nunca se sortea
    std::vector<int> ids;
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 505}));
    table[4] = 2;
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 505}));
    // Megapiedra: especie (también de la expansión) y forma mega; sin forma no es válida.
    table[entry(529)] = 0x50;
    put16(table, entry(529) + 2, 6);
    table[entry(529) + 1] = 1;
    table[entry(440)] = 0x50;
    put16(table, entry(440) + 2, expansion_index(1025));
    table[entry(440) + 1] = 1;
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 440, 505, 529}));
    table[4] = 3;
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(440) + 4, 1025);
    put16(table, entry(440) + 6, 1026);
    put16(table, entry(529) + 4, 1027);
    put16(table, entry(529) + 6, 1028);
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 440, 505, 529}));
    table[entry(529) + 1] = 0;
    CHECK(!expansion_item_ids(table, ids));
    table[entry(529)] = 0;
    table[entry(440)] = 0;
    put16(table, entry(529) + 2, 0);
    put16(table, entry(440) + 2, 0);
    table[entry(440) + 1] = 0;
    table[4] = 4;
    put16(table, entry(639) + 2, 27);
    put16(table, entry(639) + 4, 27);
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 505, 639}));
    put16(table, entry(671) + 2, 27);
    put16(table, entry(671) + 4, 27);
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 505, 639, 671}));
    put16(table, entry(672) + 2, 27);
    put16(table, entry(672) + 4, 27);
    CHECK(!expansion_item_ids(table, ids) && ids.empty());
    // G5IT v5 (Gen5 107): alias hasta la última fila, con las mismas reglas que v4.
    table[4] = 5;
    CHECK(expansion_item_ids(table, ids) && (ids == std::vector<int>{114, 505, 639, 671, 672}));
    put16(table, entry(1023) + 2, 27);
    put16(table, entry(1023) + 4, 27);
    CHECK(expansion_item_ids(table, ids) && ids.back() == 1023 && ids.size() == 6);
    table[entry(1023)] = 1;  // un alias no lleva efecto propio
    CHECK(!expansion_item_ids(table, ids));
    table[entry(1023)] = 0;
    put16(table, entry(1023) + 2, 639);  // el donante debe ser nativo
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1023) + 2, 0);  // icono sin donante
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1023) + 4, 1200);  // icono propio sin paleta
    put16(table, entry(1023) + 2, 27);
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1023) + 6, 1201);
    CHECK(expansion_item_ids(table, ids) && ids.back() == 1023);
    // Caramelo Exp. (Gen5 109): tipo 0x42–0x46 con el Caramelo Raro de donante, solo en v5.
    put16(table, entry(1022) + 2, kRareCandy);
    put16(table, entry(1022) + 4, kRareCandy);
    table[entry(1022)] = kExpCandyKind + 4;
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kFreshStartKind;  // Mochi Reinicio (Gen5 110), con cualquier donante
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kGoldBottleCapKind;  // Chapa Dorada (Gen5 130)
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kBeastBallKind;  // Ente Ball (Gen5 131): solo con la Poké Ball de donante
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1022) + 2, kPokeBall);
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kNectarKind;
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1022) + 2, kRareCandy);
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kNectarKind + kNectarCount;
    CHECK(!expansion_item_ids(table, ids));
    put16(table, entry(1022) + 2, kGalaricaDonor);
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kGalaricaKind + kGalaricaCount;
    CHECK(!expansion_item_ids(table, ids));
    table[entry(1022)] = kHeldWeaknessPolicy;  // equipable con regla propia (Gen5 111)
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022)] = kHeldKindLast + 1;
    CHECK(!expansion_item_ids(table, ids));
    table[entry(1022)] = 0;
    table[entry(1022) + 1] = 19;  // alias de tipo 0 con el tipo Hada
    CHECK(expansion_item_ids(table, ids) && ids.size() == 7);
    table[entry(1022) + 1] = 20;
    CHECK(!expansion_item_ids(table, ids));
    table[entry(1022) + 1] = 0;
    table[entry(1022)] = kExpCandyKind;
    table[entry(1022)] = kExpCandyKind;
    put16(table, entry(1022) + 2, 27);
    CHECK(!expansion_item_ids(table, ids));
    std::memset(table.data() + entry(1022), 0, 8);
    // Más objetos distintos que la capacidad anterior: todas las filas de 639 a 1023.
    Bytes full = table;
    for (int id = 639; id <= 1023; ++id) {
        put16(full, entry(id) + 2, 27);
        put16(full, entry(id) + 4, 27);
        put16(full, entry(id) + 6, 0);
    }
    CHECK(expansion_item_ids(full, ids) && ids.size() == 2 + 385 && ids.back() == 1023);
    full[4] = 4;
    CHECK(!expansion_item_ids(full, ids));
    full[4] = 6;
    CHECK(!expansion_item_ids(full, ids));
    std::memset(table.data() + entry(672), 0, 8);
    std::memset(table.data() + entry(1023), 0, 8);
    table[4] = 2;
    table[entry(639)] = 1;
    CHECK(!expansion_item_ids(table, ids) && ids.empty());
    table.pop_back();
    CHECK(!expansion_item_ids(table, ids));
}

static void reference_catalog() {
    const std::string dex = R"({
      "bulbasaur": {"num":1,"name":"Bulbasaur","types":["Grass","Poison"],"baseStats":{"hp":45,"atk":49,"def":49,"spa":65,"spd":65,"spe":45},"abilities":{"0":"Overgrow","H":"Chlorophyll"}},
      "ivysaur": {"num":2,"name":"Ivysaur","types":["Grass","Poison"],"baseStats":{"hp":60,"atk":62,"def":63,"spa":80,"spd":80,"spe":60},"abilities":{"0":"Overgrow"},"prevo":"Bulbasaur","evoLevel":16},
      "venusaurmega": {"num":3,"name":"Venusaur-Mega","baseSpecies":"Venusaur","forme":"Mega","types":["Grass","Poison"],"baseStats":{"hp":80,"atk":100,"def":123,"spa":122,"spd":120,"spe":80},"abilities":{"0":"Thick Fat"}},
      "venusaur": {"num":3,"name":"Venusaur","types":["Grass","Poison"],"baseStats":{"hp":80,"atk":82,"def":83,"spa":100,"spd":100,"spe":80},"abilities":{"0":"Overgrow"},"prevo":"Ivysaur"},
      "flabebe": {"num":669,"name":"Flabébé","types":["Fairy"],"baseStats":{"hp":44,"atk":38,"def":39,"spa":61,"spd":79,"spe":42},"abilities":{"0":"Flower Veil"}},
      "fakemon": {"num":-5,"name":"Fakemon","types":["Normal"],"baseStats":{"hp":1,"atk":1,"def":1,"spa":1,"spd":1,"spe":1},"abilities":{"0":"X"},"isNonstandard":"CAP"}
    })";
    const std::string moves = R"({
      "sheercold": {"num":329,"name":"Sheer Cold","type":"Ice","category":"Special","basePower":0,"accuracy":30,"pp":5,"priority":0,"ohko":"Ice","flags":{"metronome":1}},
      "swift": {"num":129,"name":"Swift","type":"Normal","category":"Special","basePower":60,"accuracy":true,"pp":20,"priority":0,"flags":{}},
      "hiddenpowerfire": {"num":237,"name":"Hidden Power Fire","type":"Fire","category":"Special","basePower":60,"accuracy":100,"pp":15,"priority":0,"placeholderFor":"hiddenpower","flags":{}},
      "hiddenpower": {"num":237,"name":"Hidden Power","type":"Normal","category":"Special","basePower":60,"accuracy":100,"pp":15,"priority":0,"flags":{}}
    })";
    ReferenceCatalog c;
    std::vector<std::string> errors;
    // Falta la especie #4..#668: el validador lo detecta (no se rellena nada a escondidas).
    CHECK(!import_showdown(dex, moves, c, errors) && !errors.empty() && errors[0].find("#4") != std::string::npos);
    const std::string small = R"({
      "bulbasaur": {"num":1,"name":"Bulbasaur","types":["Grass","Poison"],"baseStats":{"hp":45,"atk":49,"def":49,"spa":65,"spd":65,"spe":45},"abilities":{"0":"Overgrow","H":"Chlorophyll"}},
      "ivysaur": {"num":2,"name":"Ivysaur","types":["Grass","Poison"],"baseStats":{"hp":60,"atk":62,"def":63,"spa":80,"spd":80,"spe":60},"abilities":{"0":"Overgrow"},"prevo":"Bulbasaur","evoLevel":16},
      "venusaurmega": {"num":3,"name":"Venusaur-Mega","baseSpecies":"Venusaur","forme":"Mega","types":["Grass","Poison"],"baseStats":{"hp":80,"atk":100,"def":123,"spa":122,"spd":120,"spe":80},"abilities":{"0":"Thick Fat"}},
      "venusaur": {"num":3,"name":"Venusaur","types":["Grass","Poison"],"baseStats":{"hp":80,"atk":82,"def":83,"spa":100,"spd":100,"spe":80},"abilities":{"0":"Overgrow"},"prevo":"Ivysaur"}
    })";
    CHECK(import_showdown(small, moves, c, errors));
    CHECK(c.base_species() == 3 && c.species.size() == 4 && c.species[3].status == EntryStatus::Blocked && c.species[3].blocked_by == "Mega");
    CHECK(c.species[2].prevo == "ivysaur" && c.species[1].evo_level == 16 && c.species[0].bst() == 318);
    CHECK(c.moves.size() == 3 && c.moves[2].ohko && c.moves[2].metronome_callable && c.moves[0].accuracy == 101);
    CHECK(dump_catalog(c) == dump_catalog(c));
    const std::string orphan = R"({"ivysaur": {"num":1,"name":"Ivysaur","types":["Grass"],"baseStats":{"hp":1,"atk":1,"def":1,"spa":1,"spd":1,"spe":1},"abilities":{"0":"Overgrow"},"prevo":"Bulbasaur"}})";
    CHECK(!import_showdown(orphan, moves, c, errors));
    const std::string badtype = R"({"x": {"num":1,"name":"X","types":["Light"],"baseStats":{"hp":1,"atk":1,"def":1,"spa":1,"spd":1,"spe":1},"abilities":{"0":"A"}}})";
    CHECK(!import_showdown(badtype, moves, c, errors));
    CHECK(type_index("Fairy") == 17 && type_index("Dark") == 16 && type_index("Light") == -1);
}

static void lz() {
    // Ida y vuelta LZ10: repeticiones, datos sin patrón y tamaño vacío.
    Bytes data;
    for (int i = 0; i < 5000; ++i) data.push_back(static_cast<std::uint8_t>(i % 7 == 0 ? i : 0x11));
    for (int i = 0; i < 300; ++i) data.push_back(static_cast<std::uint8_t>(i * 37));
    const Bytes packed = lz_compress(data);
    CHECK(packed.size() < data.size() && packed[0] == 0x10 && packed.size() % 4 == 0);
    CHECK(lz_decompress(packed) == data);
    CHECK(lz_decompress(lz_compress(Bytes{})).empty());
}

// Intercambios prodigiosos: tabla G5WT, nivel mínimo y diálogos sin nombres de especie.
static std::vector<std::uint16_t> raw_name(const std::string& text) {
    auto chars = to_gen5_chars(text);
    chars.pop_back();
    return chars;
}
static bool mentions(const std::vector<std::uint16_t>& message, const std::string& text) {
    const auto part = raw_name(text);
    return std::search(message.begin(), message.end(), part.begin(), part.end()) != message.end();
}
static void wonder_trade() {
    // G5WT v1: cabecera de 20 bytes y 4 por especie.
    CHECK(wonder_trade_table({{1, 0, 318}}, 7).empty());
    CHECK(wonder_trade_table({{1, 0, 318}, {0, 0, 300}}, 7).empty());
    CHECK(wonder_trade_table({{1, 0, 318}, {2048, 0, 300}}, 7).empty());
    CHECK(wonder_trade_table({{1, 0, 318}, {2, 1, 405}}, 7, 0).empty());
    const auto table = wonder_trade_table({{1, 0, 318}, {2, 1, 405}, {1000, 2, 600}}, 0x1122334455667788ull);
    CHECK(table.size() == 20 + 4 * 3);
    CHECK(std::string(table.begin(), table.begin() + 4) == "G5WT" && table[4] == 1 && table[5] == 0 && table[6] == 3 && table[7] == 0);
    auto from_boxes = wonder_trade_table({{1, 0, 318}, {2, 1, 405}, {1000, 2, 600}},
                                         0x1122334455667788ull, kWonderAllOffers, true);
    CHECK(from_boxes.size() == table.size() && from_boxes[5] == 0x02);
    from_boxes[5] = 0x00;
    CHECK(from_boxes == table);
    CHECK(table[8] == 0xFF && table[9] == 0xFF && table[10] == 0xFF && table[11] == 0x7F);
    CHECK(table[12] == 0x88 && table[19] == 0x11);
    CHECK(table[20] == 1 && table[22] == 1 && table[24] == 2 && table[26] == 1 && table[28] == 0xE8 && table[29] == 3 && table[30] == 1);
    // Tope fijo de 600 de estadísticas base: una especie por encima invalida la tabla; 600 exactos valen.
    CHECK(wonder_trade_table({{1, 0, 318}, {2, 1, 601}}, 7).empty());
    CHECK(!wonder_trade_table({{1, 0, 318}, {2, 1, 600}}, 7).empty() && kWonderMaxBst == 600);

    // Diálogos de un banco con la forma del juego: ancla con los dos nombres del intercambio de Gigalith y Emolga.
    const std::map<int, std::string> names{{526, "Gigalith"}, {587, "Emolga"}, {548, "Petilil"}, {546, "Cottonee"}};
    const auto name = [&](int id) { return names.count(id) ? raw_name(names.at(id)) : std::vector<std::uint16_t>{}; };
    std::vector<std::vector<std::uint16_t>> messages(11, to_gen5_chars("Hola"));
    messages[0] = to_gen5_chars("¿Has atrapado algún Emolga?\n¿Cambias tu Emolga por mi Gigalith?");
    messages[2] = to_gen5_chars("Cuida bien de mi Gigalith.");
    messages[3] = to_gen5_chars("¡Yo quería un Emolga!");
    messages[5] = to_gen5_chars("Un mensaje ajeno.");
    std::vector<Bytes> banks{encode_gen5_raw({to_gen5_chars("Otro banco")}), encode_gen5_raw(messages)};
    std::set<std::size_t> changed;
    CHECK(wonder_story_dialogues(banks, name, changed) == 3);
    CHECK(changed == std::set<std::size_t>{1});
    const auto after = decode_gen5_raw(banks[1]);
    CHECK(after.size() == 11);
    for (const std::size_t i : {0u, 2u, 3u}) {
        CHECK(!mentions(after[i], "Gigalith") && !mentions(after[i], "Emolga") && !after[i].empty() && after[i].back() == 0xFFFF);
    }
    CHECK(mentions(after[0], "intercambio prodigioso"));
    CHECK(after[5] == to_gen5_chars("Un mensaje ajeno.") && after[1] == to_gen5_chars("Hola"));
    // Lo que no es un intercambio del juego no se toca, y repetir la pasada no cambia nada.
    std::set<std::size_t> again;
    auto copy = banks;
    CHECK(wonder_story_dialogues(copy, name, again) == 0 && again.empty() && copy == banks);
    std::vector<Bytes> unrelated{encode_gen5_raw(messages)};
    std::set<std::size_t> none;
    CHECK(wonder_story_dialogues(unrelated, [](int) { return std::vector<std::uint16_t>{}; }, none) == 0 && none.empty());

    // Los códigos de control y los acentos se escriben como el juego: «{vbe01:}» y una variable con argumentos.
    const auto chars = wonder_chars("¿A {v101:2}?{vbe01:}\nSí");
    const std::vector<std::uint16_t> expected{0xBF, 'A', ' ', 0xF000, 0x101, 1, 2, '?', 0xF000, 0xBE01, 0, 0xFFFE, 'S', 0xED};
    CHECK(chars == expected);
}

// Detección de partidas candidatas y rechazo de un manifiesto sin parche.
static std::string json_text(const std::string& value) {
    std::string out = "\"";
    for (const char c : value) { if (c == '"' || c == '\\') out += '\\'; out += c; }
    return out + "\"";
}
static void wonder_patch_detection() {
    const auto dir = fs::temp_directory_path() / "wl-wonder-needed";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const auto write_manifest = [&](const std::string& algorithm, const RandomConfig& config, bool with_wonder_hash) {
        std::ofstream(dir / "run.json", std::ios::binary | std::ios::trunc)
            << "{\"kind\":\"wii-launcher.pokemon.randomrun\",\"algorithm\":" << json_text(algorithm) << ",\"config\":"
            << json_text(export_random(config, true)) << (with_wonder_hash ? ",\"wonderTradeSha256\":\"x\"" : "") << "}";
    };
    RandomConfig config;
    config.edition = "pokemon-black-2";
    config.seed = "semilla";
    CHECK(!wl::wonder_patch_needed(dir / "no-existe"));
    write_manifest("wl-rand-gen5-9", config, false);
    CHECK(wl::wonder_patch_needed(dir));
    write_manifest("wl-rand-gen5-9", config, true);
    CHECK(!wl::wonder_patch_needed(dir));
    auto with = config;
    with[Option::WonderTrades] = 1;
    write_manifest("wl-rand-gen5-9", with, false);
    CHECK(!wl::wonder_patch_needed(dir));
    write_manifest("otro-algoritmo", config, false);
    CHECK(!wl::wonder_patch_needed(dir));
    // Sin run.g5rp no se aplica nada y el mensaje lo explica; la carpeta no cambia.
    write_manifest("wl-rand-gen5-9", config, false);
    std::string message;
    CHECK(!wl::apply_wonder_patch(dir, dir / "sin-rom.nds", std::nullopt, message) && message.find("conserva sin cambios") != std::string::npos);
    CHECK(!fs::exists(dir / "intercambios.bin") && !fs::exists(dir / "run.json.nuevo"));
    fs::remove_all(dir);
}

static void write_wonder_rom(const fs::path& path) {
    Narc archive;
    archive.names = {'B', 'T', 'N', 'F', 8, 0, 0, 0};
    archive.files.resize(3);
    std::map<std::string, Bytes> archives;
    for (const auto* name : {"a/0/1/8", "a/0/1/9", "a/1/2/7", "a/0/9/1", "a/0/9/2",
                             "a/0/5/6", "a/1/2/4", "a/2/8/2", "a/2/0/2", "a/0/0/4"})
        archives[name] = archive.build();
    archive.files = {{}, Bytes(18), Bytes(18), Bytes(18)};
    archives["a/0/2/1"] = archive.build();
    // Los extras necesitan un Carameloraro, un objeto clave y un objeto equipable.
    archive.files.assign(639, {});
    archive.files[1] = Bytes(10);
    archive.files[50] = Bytes(10);
    archive.files[621] = Bytes(10);
    put16(archive.files[621], 8, 0x220);
    archives["a/0/2/4"] = archive.build();
    archive.files = {Bytes(639)};
    archives["a/2/2/8"] = archive.build();
    archive.files = {Bytes(16)};
    for (const auto* name : {"a/2/5/0", "a/2/5/3", "a/2/5/6", "a/2/5/7", "a/2/1/1", "a/2/6/1"})
        archives[name] = archive.build();
    archive.files.assign(31, Bytes(108));
    archives["a/1/6/3"] = archive.build();

    Bytes species(76);
    std::fill_n(species.begin(), 6, 50);
    species[24] = 1;
    archive.files = {{}, species, species};
    archives["a/0/1/6"] = archive.build();
    std::vector<std::vector<std::uint16_t>> names(588, to_gen5_chars(""));
    names[526] = to_gen5_chars("Gigalith");
    names[587] = to_gen5_chars("Emolga");
    archive.files.assign(483, {});
    archive.files[90] = encode_gen5_raw(names);
    archive.files[374] = encode_gen5_raw({to_gen5_chars(""), to_gen5_chars("Hedor")});
    archives["a/0/0/2"] = archive.build();
    archive.files = {encode_gen5_raw({to_gen5_chars("¿Cambias tu Emolga por mi Gigalith?")})};
    archives["a/0/0/3"] = archive.build();

    constexpr std::size_t fnt = 0x1000, fat = 0x1200;
    Bytes image(0x2000, 0);
    std::memcpy(image.data() + 0x0C, "IRES", 4);
    put32(image, 0x40, fnt);
    put32(image, 0x48, fat);
    put32(image, 0x4C, archives.size() * 8);
    put32(image, fnt, 8);
    put16(image, fnt + 6, 1);
    // Basta una entrada por ruta: NdsRom resuelve los nombres completos del FNT.
    std::size_t name_at = fnt + 8, entry_at = fat;
    for (const auto& [name, data] : archives) {
        image[name_at++] = static_cast<std::uint8_t>(name.size());
        std::copy(name.begin(), name.end(), image.begin() + name_at);
        name_at += name.size();
        put32(image, entry_at, image.size());
        image.insert(image.end(), data.begin(), data.end());
        put32(image, entry_at + 4, image.size());
        entry_at += 8;
    }
    put32(image, 0x44, name_at - fnt + 1);
    put32(image, 0x80, image.size());
    image.resize(0x20000, 0xff);
    CHECK(std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(image.data()), image.size()));
}

#ifdef _WIN32
static Capabilities wonder_runtime(const fs::path& exe, const fs::path& dir, int version) {
    Gen5Config config;
    config.gen5 = exe;
    config.gen5_args = {L"--wonder-runtime", std::to_wstring(version)};
    config.data_dir = dir / "cache";
    config.state_root = dir / "saves";
    config.log_dir = dir / "logs";
    const auto adapter = make_gen5_adapter(config);
    const auto* edition = find_edition("pokemon-black-2");
    CHECK(edition);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    Capabilities caps;
    while (std::chrono::steady_clock::now() < deadline) {
        caps = adapter->capabilities(*edition);
        if (caps.inspect) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    CHECK(caps.inspect && caps.wonder_trade == version);
    return caps;
}
#endif

static void wonder_existing_run(const fs::path& exe) {
    const auto dir = fs::temp_directory_path() / "wl-wonder-existing-run";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const auto rom_path = dir / "black2.nds";
    write_wonder_rom(rom_path);

    RandomConfig plain;
    plain.edition = "pokemon-black-2";
    plain.seed = "semilla";
    plain.options.fill(0);
    Gen5Result original;
    const auto generate = [&](const RandomConfig& config, Gen5Result& result) {
        NdsRom rom;
        Gen5Catalog catalog;
        std::string error;
        CHECK(rom.open(rom_path, error));
        CHECK(load_gen5_catalog(rom, catalog, error));
        const bool ok = randomize_gen5(rom, catalog, config, result, error);
        if (!ok) std::cerr << error << '\n';
        CHECK(ok);
    };
    generate(plain, original);
    CHECK(original.wonder.empty());

    Bytes unchecked_patch, unchecked_table;
    for (const auto [version, requested] : {std::pair{2, false}, std::pair{1, true}, std::pair{2, true}}) {
        const auto run = dir / (std::to_string(version) + (requested ? "-checked" : "-unchecked"));
        fs::create_directories(run);
#ifdef _WIN32
        const auto caps = wonder_runtime(exe, run, version);
#else
        Capabilities caps;
        caps.wonder_trade = version;
#endif
        const bool pc_boxes = requested && caps.supports_wonder_trade_pc_boxes();
        const bool expected = requested && version == 2;
        CHECK(pc_boxes == expected);
        auto config = plain;
        config[Option::WonderTrades] = 1;
        config[Option::WonderTradePcBoxes] = pc_boxes;
        Gen5Result generated;
        generate(config, generated);
        CHECK(generated.wonder.size() > 5 && ((generated.wonder[5] & 0x02) != 0) == expected);

        CHECK(std::ofstream(run / "run.json", std::ios::binary) << original.manifest);
        CHECK(std::ofstream(run / "run.g5rp", std::ios::binary).write(
            reinterpret_cast<const char*>(original.patch.data()), original.patch.size()));
        CHECK(wl::wonder_patch_needed(run));
        std::string message;
        const bool migrated = wl::apply_wonder_patch(run, rom_path, std::nullopt, message, pc_boxes);
        if (!migrated) std::cerr << message << '\n';
        CHECK(migrated);
        CHECK(!wl::wonder_patch_needed(run));
        const auto read = [&](const char* name) {
            std::ifstream in(run / name, std::ios::binary);
            CHECK(in);
            return Bytes(std::istreambuf_iterator<char>(in), {});
        };
        auto table = read("intercambios.bin");
        CHECK(table == generated.wonder);
        const auto patch = read("run.g5rp");
        const auto manifest = read("run.json");
        config.algorithm = gen5_algorithm_for(config);
        CHECK(std::string(manifest.begin(), manifest.end()).find(json_text(export_random(config, true))) != std::string::npos);
        CHECK(read("respaldo-intercambios-v1/run.g5rp") == original.patch);
        CHECK(wl::apply_wonder_patch(run, rom_path, std::nullopt, message, false));
        CHECK(read("run.json") == manifest && read("run.g5rp") == patch && read("intercambios.bin") == table);

        table[5] &= ~0x02;
        if (!requested) {
            unchecked_patch = patch;
            unchecked_table = table;
        } else {
            CHECK(patch == unchecked_patch && table == unchecked_table);
        }
        if (!requested) {
            // Partida con intercambios prodigiosos sin la elección desde las cajas: se activa solo con el bit 0x02.
            CHECK(wl::wonder_boxes_needed(run));
            CHECK(wl::apply_wonder_boxes_patch(run, message));
            CHECK(!wl::wonder_boxes_needed(run));
            const auto boxed = read("intercambios.bin");
            CHECK(boxed.size() == table.size() && boxed[5] == (table[5] | 0x02));
            CHECK(read("run.g5rp") == patch);
            CHECK(read("run.json") != manifest && fs::exists(run / "respaldo-cajas-v1" / "run.json"));
            CHECK(wl::apply_wonder_boxes_patch(run, message));
            CHECK(read("intercambios.bin") == boxed);
        }
    }
    fs::remove_all(dir);
}

int main(int argc, char** argv) {
    if (argc == 5 && std::string_view(argv[1]) == "--wonder-runtime" &&
        std::string_view(argv[3]) == "version" && std::string_view(argv[4]) == "--json") {
        std::cout << "{\"version\":\"test\",\"romPatch\":3,\"wonderTrade\":" << argv[2] << "}\n";
        return 0;
    }
    lz();
    reference_catalog();
    rng();
    formats();
    rom_padding_between_relocated_files();
    expansion_sprite_bounds();
    expansion_items();
    ability_descriptions();
    hidden_grottos();
    hidden_grottos_flag();
    hidden_grottos_rules();
    wonder_trade();
    wonder_patch_detection();
    wonder_existing_run(fs::absolute(fs::u8path(argv[0])));
    slots();
    std::cout << "Randomizador: PRNG, formatos DS/Gen V y partidas reales.\n";
}
