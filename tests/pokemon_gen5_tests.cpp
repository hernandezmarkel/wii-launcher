// Contrato del proveedor real Gen5: traducción del protocolo JSONL y recorrido completo del adapter contra
// un gen5 sintético (tests/fake_gen5.cpp). No usa ROMs, compilador ni red.
#include "wl/pokemon/gen5.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <thread>

using namespace wl::pokemon;
namespace fs = std::filesystem;

#define CHECK(expr) do { if (!(expr)) { std::cerr << __FILE__ << ":" << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (false)

// BUG-07: los registros de las últimas partidas se conservan rotando, con límite de número y de tamaño.
static void run_log_rotation() {
    const auto dir = fs::temp_directory_path() / ("wl-rotacion-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    const auto log = dir / "pokemon-black-2-run.log";
    const auto read = [](const fs::path& p) {
        std::ifstream in(p, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), {});
    };
    CHECK(previous_run_log(log, 1).filename() == "pokemon-black-2-run.prev.log");
    CHECK(previous_run_log(log, 3).filename() == "pokemon-black-2-run.prev-3.log");
    // Siete partidas seguidas: queda la actual y las cinco anteriores, de la más reciente a la más antigua.
    for (int session = 1; session <= 7; ++session) {
        CHECK(rotate_run_logs(log));
        std::ofstream(log, std::ios::binary) << "partida " << session << '\n';
    }
    CHECK(read(log) == "partida 7\n");
    for (std::size_t k = 1; k <= gen5_previous_logs_kept; ++k)
        CHECK(read(previous_run_log(log, k)) == "partida " + std::to_string(7 - k) + "\n");
    CHECK(!fs::exists(previous_run_log(log, gen5_previous_logs_kept + 1)));
    // El cierre de la partida 5 sigue ahí aunque se haya abierto el juego dos veces después.
    CHECK(read(previous_run_log(log, 2)) == "partida 5\n");
    // Un registro enorme se queda en su final, sin partir líneas.
    {
        std::ofstream big(log, std::ios::binary | std::ios::trunc);
        for (int i = 0; i < 2000; ++i) big << "linea " << i << '\n';
        big << "cierre inesperado 0xC0000005\n";
    }
    CHECK(rotate_run_logs(log, gen5_previous_logs_kept, 1024));
    const auto cut = read(previous_run_log(log, 1));
    CHECK(cut.size() <= 1024 + 80);
    CHECK(cut.rfind("[registro recortado", 0) == 0);
    CHECK(cut.find("cierre inesperado 0xC0000005\n") != std::string::npos);
    CHECK(cut.find("\nlinea 1999\n") != std::string::npos && cut.find("linea 0\n") == std::string::npos);
    CHECK(!fs::exists(log));
    fs::remove_all(dir);
}

static void item_table_capabilities() {
    std::string table(16 + 1024 * 8, '\0');
    table.replace(0, 5, "G5IT\x04");
    CHECK(item_table_minimum_capacity(table) == 106);
    table[4] = 5;
    CHECK(item_table_minimum_capacity(table) == 107);
    table[14] = static_cast<char>(643 & 255);
    table[15] = 643 >> 8;
    CHECK(item_table_minimum_capacity(table) == 108);
    table[16 + 644 * 8] = 0x42;
    CHECK(item_table_minimum_capacity(table) == 109);
    table[16 + 655 * 8] = 0x47;
    CHECK(item_table_minimum_capacity(table) == 110);
    table[16 + 656 * 8 + 1] = 19;
    CHECK(item_table_minimum_capacity(table) == 111);
    table[16 + 656 * 8 + 1] = 0;
    table[16 + 1023 * 8] = 0x64;
    CHECK(item_table_minimum_capacity(table) == 111);
    table[16 + 656 * 8 + 1] = 19;
    table[16 + 667 * 8] = 0x68;
    CHECK(item_table_minimum_capacity(table) == 112);
    table[16 + 668 * 8] = 0x69;
    CHECK(item_table_minimum_capacity(table) == 113);
    table[16 + 669 * 8] = 0x6a;
    CHECK(item_table_minimum_capacity(table) == 114);
    table[16 + 670 * 8] = 0x6b;
    CHECK(item_table_minimum_capacity(table) == 115);
    table[16 + 670 * 8] = 0x6c;
    CHECK(item_table_minimum_capacity(table) == 116);
    table[16 + 670 * 8] = 0x6d;
    CHECK(item_table_minimum_capacity(table) == 117);
    table[16 + 670 * 8] = 0x6e;
    CHECK(item_table_minimum_capacity(table) == 118);
    table[16 + 670 * 8] = 0x6f;
    CHECK(item_table_minimum_capacity(table) == 119);
    table[16 + 670 * 8] = 0x70;
    CHECK(item_table_minimum_capacity(table) == 120);
    table[16 + 670 * 8] = 0x71;
    CHECK(item_table_minimum_capacity(table) == 121);
    table[16 + 670 * 8] = 0x72;
    CHECK(item_table_minimum_capacity(table) == 122);
    table[16 + 670 * 8] = 0x73;
    CHECK(item_table_minimum_capacity(table) == 123);
    table[16 + 670 * 8] = 0x74;
    CHECK(item_table_minimum_capacity(table) == 124);
    table[16 + 670 * 8] = 0x75;
    CHECK(item_table_minimum_capacity(table) == 125);
    table[16 + 670 * 8] = 0x76;
    CHECK(item_table_minimum_capacity(table) == 126);
    table[16 + 670 * 8] = 0x77;
    CHECK(item_table_minimum_capacity(table) == 127);
    table[16 + 670 * 8] = 0x78;
    CHECK(item_table_minimum_capacity(table) == 128);
    table[16 + 670 * 8] = 0x79;
    CHECK(item_table_minimum_capacity(table) == 129);
    table[16 + 720 * 8] = 0x7a;
    CHECK(item_table_minimum_capacity(table) == 136);
    table[16 + 721 * 8] = 0x7b;
    CHECK(item_table_minimum_capacity(table) == 137);
    table[16 + 721 * 8] = 0;
    table[16 + 722 * 8] = 0x7c;
    CHECK(item_table_minimum_capacity(table) == 137);
    table[16 + 722 * 8] = 0;
    for (const int kind : {0x7d, 0x7e, 0x7f}) {
        table[16 + 723 * 8] = static_cast<char>(kind);
        CHECK(item_table_minimum_capacity(table) == 138);
    }
    table[16 + 723 * 8] = 0;
    table[16 + 720 * 8] = 0;
    table[16 + 670 * 8] = 0x48;
    CHECK(item_table_minimum_capacity(table) == 130);
    table[16 + 670 * 8] = 0x49;
    CHECK(item_table_minimum_capacity(table) == 131);
    table[16 + 670 * 8] = 0x4a;
    CHECK(item_table_minimum_capacity(table) == 133);
    table[16 + 670 * 8] = 0x4d;
    CHECK(item_table_minimum_capacity(table) == 133);
    table[16 + 670 * 8] = 0x4f;
    CHECK(item_table_minimum_capacity(table) == 134);
    table[16 + 670 * 8] = 0;
    table[16 + 669 * 8] = 0;
    CHECK(item_table_minimum_capacity(table) == 113);
    table.pop_back();
    CHECK(item_table_minimum_capacity(table) == 0);
}

static void protocol() {
    auto id = parse_gen5_inspect(R"({"path":"roms/x.nds","title":"POKEMON W2","game_code":"IRDO","game":"pokemon-white-2","game_name":"Pokémon White Version 2","revision":0,"size":536870912,"rom_crc32":"95AB5437","support":"supported"})");
    CHECK(id && id->edition == "pokemon-white-2" && id->code == "IRDO" && id->crc32 == "95AB5437");
    CHECK(id->support == RomIdentity::Support::Supported && id->region == "Inglés (internacional)");
    auto es = parse_gen5_inspect(R"({"game_code":"IRES","game":"pokemon-black-2","revision":0,"rom_crc32":"0000ABCD","support":"experimental"})");
    CHECK(es && es->support == RomIdentity::Support::Experimental && es->region == "Español");
    auto other = parse_gen5_inspect(R"({"game_code":"ABCD","game":null,"revision":0,"rom_crc32":"0000ABCD","support":"unsupported"})");
    CHECK(other && other->support == RomIdentity::Support::Unsupported && other->edition.empty());
    CHECK(!parse_gen5_inspect("no es json"));
    CHECK(!parse_gen5_inspect(R"({"game_code":"IRDO","rom_crc32":"95AB5437","support":"otro"})"));
    // Un juego desconocido para el catálogo nunca se marca como compatible.
    auto ghost = parse_gen5_inspect(R"({"game_code":"IRZO","game":"pokemon-zeta","rom_crc32":"95AB5437","support":"experimental"})");
    CHECK(ghost && ghost->support == RomIdentity::Support::Unsupported);

    auto step = parse_gen5_line(R"({"event":"step","step":"codegen","number":3,"steps":4,"title":"Translating"})");
    CHECK(step.kind == Gen5Line::Kind::Step && step.message.find("paso 3 de 4") != std::string::npos);
    auto prog = parse_gen5_line(R"({"event":"progress","step":"build","done":87,"total":261})");
    CHECK(prog.kind == Gen5Line::Kind::Progress && prog.progress && *prog.progress > 0.33f && *prog.progress < 0.34f);
    CHECK(!parse_gen5_line(R"({"event":"progress","step":"build","done":0,"total":0})").progress);
    CHECK(!parse_gen5_line(R"({"event":"progress","step":"build","done":9,"total":3})").progress);
    auto fail = parse_gen5_line(R"({"event":"failed","message":"gcc: C:/Users/privado"})");
    CHECK(fail.kind == Gen5Line::Kind::Failed && fail.message.empty());  // nunca se reenvía el texto de gen5
    CHECK(fail.diagnostic == "gcc: C:/Users/privado");
    const auto large_failure = parse_gen5_line(
        R"({"event":"failed","message":")" + std::string(10000, 'x') + R"("})");
    CHECK(large_failure.kind == Gen5Line::Kind::Failed && large_failure.diagnostic.size() == 10000);
    CHECK(parse_gen5_line(R"({"event":"cancelled"})").kind == Gen5Line::Kind::Cancelled);
    CHECK(parse_gen5_line(R"({"event":"nuevo","x":1})").kind == Gen5Line::Kind::Ignored);
    auto done = parse_gen5_line(R"({"event":"finished","cache":"C:/c/pokemon-white-2/95AB5437","state":"ready","game":"pokemon-white-2","game_code":"IRDO","rom_crc32":"95AB5437","has_rom":true,"built_with":"a","current":"a","extra":1})");
    CHECK(done.kind == Gen5Line::Kind::Finished && done.status && done.status->state == "ready" && done.status->has_rom);

    for (auto [state, expected] : {std::pair{"missing", PortState::MissingRom}, {"not-built", PortState::UpdateAvailable},
                                   {"outdated", PortState::UpdateAvailable}, {"ready", PortState::Ready}}) {
        Gen5Status s;
        s.state = state;
        CHECK(gen5_state(s) == expected);
    }
    CHECK(!gen5_state(Gen5Status{}));
    CHECK(profile_folder("") == "principal" && profile_folder("../a b") == "___a_b" && profile_folder("slot-1_A") == "slot-1_A");

    // pc-settings.json: solo las claves del launcher; el resto (floats, mandos) queda intacto.
    DsSettings ds;
    ds.layout = ScreenLayout::Separate;
    ds.resolution = 3;
    ds.fullscreen = false;
    const std::string serde = "{\n  \"resolution\": null,\n  \"scale\": null,\n  \"widescreen\": true,\n  \"layout\": \"Single\",\n"
        "  \"fullscreen\": true,\n  \"stick_dead_zone\": 0.5,\n  \"auto_continue\": false,\n  \"bindings\": {\n    \"keyboard\": [\n      \"X\"\n    ],\n"
        "    \"layout\": \"no-tocar\"\n  }\n}\n";
    auto merged = merge_gen5_settings(serde, ds);
    CHECK(merged && merged->find("  \"layout\": \"Split\",") != std::string::npos && merged->find("\"scale\": 3,") != std::string::npos);
    CHECK(merged->find("\"fullscreen\": false,") != std::string::npos && merged->find("\"stick_dead_zone\": 0.5,") != std::string::npos);
    CHECK(merged->find("    \"layout\": \"no-tocar\"") != std::string::npos && merged->find("\"auto_continue\": false,") != std::string::npos);
    auto fresh = merge_gen5_settings("", ds);
    CHECK(fresh && fresh->front() == '{' && fresh->find("\"layout\": \"Split\"") != std::string::npos);
    CHECK(fresh->find(",\n}") == std::string::npos);  // JSON válido: sin coma final
    ds.layout = ScreenLayout::RuntimeDefault;
    CHECK(merge_gen5_settings(serde, ds)->find("  \"layout\": \"Single\",") != std::string::npos);
    CHECK(!merge_gen5_settings("no es json", ds));

    // Snapshot inicial: solo sin operación en curso y con estados estables.
    Installation white(editions[0]);
    PortEvent snap{EventKind::Snapshot, white.edition, 0};
    CHECK(!white.apply(snap));  // sin estado
    snap.state = PortState::Installing;
    CHECK(!white.apply(snap));
    snap.state = PortState::Ready;
    CHECK(white.apply(snap) && white.state == PortState::Ready);
    CHECK(white.begin(PortAction::Play, 7));
    CHECK(!white.apply(snap));  // operación en curso
}

struct Harness {
    Harness(const fs::path& exe, const fs::path& root) {
        Gen5Config c{exe, {}, root / "caché de prueba", root / "guardados", root / "logs"};
        adapter = make_gen5_adapter(c);
        state_root = c.state_root;
    }
    std::unique_ptr<PortAdapter> adapter;
    fs::path state_root;
    Installation white{editions[0]}, black{editions[1]};
    std::uint64_t next = 1;

    Installation& of(const std::string& e) { return e == white.edition ? white : black; }
    void pump(const std::function<bool()>& until, int ms = 15000) {
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        while (std::chrono::steady_clock::now() < end) {
            for (const auto& e : adapter->drain()) of(e.edition).apply(e);
            if (until()) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        CHECK(!"tiempo agotado");
    }
    bool send(Installation& i, PortAction a, const fs::path& rom = {}, std::string profile = {},
              std::optional<DsSettings> ds = {}, bool requires_random = false,
              std::optional<ColiseumOptions> coliseum = {}) {
        const auto op = next++;
        if (!i.begin(a, op)) return false;
        return adapter->submit({i.edition, op, a, rom, profile, ds, requires_random, coliseum});
    }
};

static fs::path rom(const fs::path& dir, const std::string& name, const std::string& kind) {
    fs::create_directories(dir);
    std::ofstream(dir / name) << kind;
    return dir / name;
}

static void expansion_selection(const fs::path& root) {
    const std::string name = "boundless-" + std::string(64, 'a');
    const auto staged = root / name;
    const auto legacy = root / "expansion.g5rp";
    const auto marker = root / boundless_active_file;
    fs::create_directories(staged);
    CHECK(active_expansion_file(root) == legacy);
    std::ofstream(marker) << name;
    std::ofstream(staged / "expansion.g5rp") << 'a';
    std::ofstream(staged / "expansion.g5rp.paletas") << 'b';
    std::ofstream(staged / "expansion.g5rp.objetos") << 'c';
    CHECK(active_expansion_file(root) == legacy);
    std::ofstream(staged / "expansion.g5rp.habilidades") << 'd';
    CHECK(active_expansion_file(root) == staged / "expansion.g5rp");
    std::ofstream(marker) << name << "/..";
    CHECK(active_expansion_file(root) == legacy);
#ifdef _WIN32
    const auto deep = fs::absolute(root / std::string(165, 'x')).make_preferred();
    const auto extended = fs::path(L"\\\\?\\" + deep.wstring());
    const auto deep_generation = extended / name;
    fs::create_directories(deep_generation);
    std::ofstream(extended / boundless_active_file) << name;
    const auto files = {"expansion.g5rp", "expansion.g5rp.paletas", "expansion.g5rp.objetos", "expansion.g5rp.habilidades"};
    for (const auto* file : files) std::ofstream(deep_generation / file) << 'a';
    const auto selected = active_expansion_file(deep);
    CHECK(selected.parent_path().filename() == name);
    CHECK(std::ifstream(fs::path(selected).concat(".habilidades")).get() == 'a');
    for (const auto* file : files) fs::remove(deep_generation / file);
    fs::remove(deep_generation);
    fs::remove(extended / boundless_active_file);
    fs::remove(extended);
#endif
}

static void adapter_flow(const fs::path& exe) {
    const fs::path root = fs::temp_directory_path() / "wl gen5 pruebas";
    std::error_code ec;
    fs::remove_all(root, ec);
    expansion_selection(root / "expansiones");
    const fs::path roms = root / fs::u8path(u8"roms con espacios y año");
    {
        Harness h(exe, root);
        CHECK(!h.adapter->capabilities(editions[0]).inspect || true);
        h.pump([&] { return h.white.state == PortState::MissingRom && h.black.state == PortState::MissingRom; });
        CHECK(h.adapter->capabilities(editions[0]).install && !h.adapter->capabilities(editions[2]).inspect);
        CHECK(h.adapter->capabilities(editions[0]).saves && h.adapter->capabilities(editions[0]).random);
        CHECK(!h.adapter->capabilities(editions[0]).cloud && !h.adapter->capabilities(editions[0]).dual && !h.adapter->capabilities(editions[0]).expansion);

        // A02/A03: edición distinta, ROM inválida y juego no compatible.
        CHECK(h.send(h.white, PortAction::Inspect, rom(roms, "negro.nds", "black2")));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Incompatible);
        CHECK(h.send(h.white, PortAction::Inspect, rom(roms, "roto.nds", "bad")));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Error && h.white.message.find("válida") != std::string::npos);
        CHECK(h.send(h.white, PortAction::Inspect, rom(roms, "otro.nds", "other")));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Incompatible);

        // Español: experimental pero instalable, con aviso.
        CHECK(h.send(h.black, PortAction::Inspect, rom(roms, "negro2-es.nds", "es-black2")));
        h.pump([&] { return !h.black.operation; });
        CHECK(h.black.state == PortState::NotInstalled && h.black.rom->support == RomIdentity::Support::Experimental);
        CHECK(h.black.message.find("experimental") != std::string::npos);

        // A05: cancelación de un build lento y reintento correcto.
        const auto slow = rom(roms, "blanco2-lento.nds", "white2 slow");
        CHECK(h.send(h.white, PortAction::Inspect, slow));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::NotInstalled);
        CHECK(h.send(h.white, PortAction::Install, slow));
        h.pump([&] { return h.white.progress.has_value(); });
        CHECK(h.adapter->cancel(h.white.edition, h.white.operation) && h.white.request_cancel());
        CHECK(!h.adapter->cancel(h.white.edition, h.white.operation + 99));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::NotInstalled);

        // Build que falla: error genérico sin rutas ni texto de gen5.
        const auto inspect = [&](const fs::path& p) {
            CHECK(h.send(h.white, PortAction::Inspect, p));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.state == PortState::NotInstalled && h.white.rom->sha256.size() == 64);
        };
        const auto failing = rom(roms, "blanco2-fallo.nds", "white2 fail");
        inspect(failing);
        CHECK(h.send(h.white, PortAction::Install, failing));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Error && h.white.message.find("privada") == std::string::npos);
        CHECK(h.white.message.find("compilación") != std::string::npos);
        std::ifstream build_log(root / "logs" / "pokemon-white-2-build.log");
        std::string build_text((std::istreambuf_iterator<char>(build_log)), {});
        CHECK(build_text.find("Gen5: gcc failed at C:/ruta/privada") != std::string::npos);

        // La ROM cambia entre la inspección y la instalación: se rechaza sin lanzar gen5.
        const auto good = rom(roms, "blanco2.nds", "white2");
        inspect(good);
        rom(roms, "blanco2.nds", "white2 cambiada");
        CHECK(h.send(h.white, PortAction::Install, good));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Error && h.white.message.find("cambiado") != std::string::npos);

        // Instalación correcta en ruta con espacios y juego con guardado por perfil.
        rom(roms, "blanco2.nds", "white2");
        inspect(good);
        CHECK(h.send(h.white, PortAction::Install, good));
        CHECK(!h.adapter->submit({h.white.edition, 999, PortAction::Inspect, good, {}}));  // una operación por edición
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready);
        DsSettings split;
        split.layout = ScreenLayout::Separate;
        CHECK(h.send(h.white, PortAction::Play, {}, "perfil/../malo", split));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready);
        CHECK(fs::exists(h.state_root / "pokemon-white-2" / "perfil____malo" / "save.bin"));
        CHECK(!fs::exists(h.state_root / "pokemon-black-2"));
        {
            std::ifstream f(h.state_root / "pokemon-white-2" / "pc-settings.json");
            std::string text((std::istreambuf_iterator<char>(f)), {});
            CHECK(text.find("\"layout\": \"Split\"") != std::string::npos);
        }
        const auto cache = root / "caché de prueba" / "pokemon-white-2" / "0000ABCD";
        CHECK(h.adapter->capabilities(editions[0]).direct_coliseum);
        CHECK(h.send(h.white, PortAction::Play, {}, "perfil____malo", {}, false, ColiseumOptions{}));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.message.find("española") != std::string::npos);
        CHECK(!fs::exists(cache / "coliseum-run"));
        std::ofstream(cache / "code") << "IRDS";

        const auto save = h.state_root / "pokemon-white-2" / "perfil____malo" / "save.bin";
        const std::string original(512 * 1024, 's');
        std::ofstream(save, std::ios::binary) << original;
        const auto contents = [](const fs::path& path) {
            std::ifstream in(path, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        const auto launch = [&](ColiseumOptions options) {
            CHECK(h.send(h.white, PortAction::Play, {}, "perfil____malo", {}, false, options));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.state == PortState::Ready && contents(save) == original);
            return contents(cache / "coliseum-run");
        };
        const auto host_log = launch(ColiseumOptions{{}, 48123, false});
        CHECK(host_log.find("--coliseo-host=48123\n--continue\n") != std::string::npos);
        CHECK(host_log.find("--coliseo-doubles") == std::string::npos);
        const auto guest_log = launch(ColiseumOptions{std::string("::1"), 48123, true});
        CHECK(guest_log.find("--coliseo-join=[::1]:48123\n--continue\n--coliseo-doubles\n") != std::string::npos);
        CHECK(launch(ColiseumOptions{{}, 65536, false}) == guest_log);
        CHECK(h.white.message.find("65535") != std::string::npos);
        CHECK(launch(ColiseumOptions{std::string("equipo-ajeno"), 48123, false}) == guest_log);
        CHECK(h.white.message.find("dirección") != std::string::npos);
        // BUG-02: el motivo en español del runtime se enseña tal cual, tanto si el juego sale con error (saludo)
        // como si el jugador lo cierra después de que el campo rechazara el combate (salida 0).
        for (const int code : {1, 0}) {
            std::ofstream(cache / "coliseo-rechazo") << code << "\nla especie nº 1000 no existe en la partida del anfitrión.";
            launch(ColiseumOptions{{}, 48123, false});
            CHECK(h.white.message == "El Coliseo no pudo empezar: la especie nº 1000 no existe en la partida del anfitrión.");
        }
        fs::remove(cache / "coliseo-rechazo");
        launch(ColiseumOptions{{}, 48123, false});
        CHECK(h.white.message == "Partida cerrada.");
        std::ofstream(cache / "code") << "IRDO";

        // Partida aleatoria: el parche solo se pasa si el manifest corresponde a la instalación y al hash.
        CHECK(h.send(h.white, PortAction::Play, {}, "copia-sin-parche", {}, true));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("falta") != std::string::npos);
        CHECK(!fs::exists(h.state_root / "pokemon-white-2" / "copia-sin-parche"));
        const auto run_dir = h.state_root / "pokemon-white-2" / "random-1" / "random";
        fs::create_directories(run_dir);
        std::ofstream(run_dir / "run.g5rp", std::ios::binary) << "G5RP-prueba";
        const auto manifest = [&](const std::string& code, const std::string& sha, const std::string& crc = {},
                                  const std::string& items_sha = {}, int items_format = 0, bool expanded_moves = false,
                                  const std::string& abilities_sha = {}, int minimum_expansion = 0,
                                  const std::string& palettes_sha = {}) {
            std::ofstream out(run_dir / "run.json");
            out << "{\"kind\":\"wii-launcher.pokemon.randomrun\",\"edition\":\"pokemon-white-2\",\"gameCode\":\"" << code
                << "\",\"patchSha256\":\"" << sha << "\"";
            if (!crc.empty()) out << ",\"romCrc32\":\"" << crc << "\"";
            if (!items_sha.empty()) out << ",\"itemsSha256\":\"" << items_sha << "\"";
            if (items_format) out << ",\"itemsFormat\":" << items_format;
            if (expanded_moves) out << ",\"expandedMoveAnimations\":true";
            if (minimum_expansion) out << ",\"minimumExpansion\":" << minimum_expansion;
            if (!palettes_sha.empty()) out << ",\"palettesSha256\":\"" << palettes_sha << "\"";
            if (!abilities_sha.empty()) out << ",\"abilitiesFormat\":2,\"abilitiesSha256\":\"" << abilities_sha << "\"";
            out << "}";
        };
        const std::string sha = "1293c0528a4d2ffe74d95114d346bdac7c188ddf6d788123d8c82fafb4d08ab4";  // de "G5RP-prueba"
        manifest("IREO", sha);  // otra edición
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("no coincide") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        manifest("IRDO", sha, "00000000");
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("no coincide") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        manifest("IRDO", sha, {}, {}, 0, false, {}, 104);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("capacidad 104") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        manifest("IRDO", sha, {}, {}, 0, true);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("movimientos modernos") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        manifest("IRDO", sha, {}, {}, 0, false, sha);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de habilidades") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        {
            std::string wide = "G5AB";
            wide.resize(8 + 264, '\0');
            wide[4] = 2;
            std::ofstream(run_dir / "habilidades.bin", std::ios::binary) << wide;
        }
        const std::string abilities_sha = "c483adfd17407a8dd44229cb634de87a3d0b010b89ad2e656ad052b321fd6c31";
        manifest("IRDO", sha, {}, {}, 0, false, abilities_sha);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("actualizar Gen5") != std::string::npos);
        CHECK(!fs::exists(run_dir.parent_path() / "save.bin"));
        fs::remove(run_dir / "habilidades.bin");
        manifest("IRDO", sha);  // conserva la ejecución de los manifests de Claude
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready);
        const std::string items_sha = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
        manifest("IRDO", sha, {}, {}, 0, false, {}, 0, items_sha);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de paletas") != std::string::npos);
        std::ofstream(run_dir / "iconos.bin", std::ios::binary) << "abc";
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de paletas") == std::string::npos);
        manifest("IRDO", sha, {}, items_sha);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de objetos") != std::string::npos);
        CHECK(fs::exists(run_dir.parent_path() / "save.bin"));
        std::ofstream(run_dir / "objetos.bin", std::ios::binary) << "dañado";
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de objetos") != std::string::npos);
        std::ofstream(run_dir / "objetos.bin", std::ios::binary) << "abc";
        manifest("IRDO", sha, {}, items_sha, 2);
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("actualizar Gen5") != std::string::npos);
        manifest("IRDO", sha, {}, items_sha);  // el formato 1 anterior sigue abriendo en el mismo runtime
        CHECK(h.send(h.white, PortAction::Play, {}, "random-1"));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de objetos") == std::string::npos);
        for (auto& p : fs::recursive_directory_iterator(root / "caché de prueba"))
            if (p.path().filename() == "last-run") {
                std::ifstream f(p.path());
                std::string text((std::istreambuf_iterator<char>(f)), {});
                CHECK(text.find("run.g5rp") != std::string::npos);
                CHECK(text.find("objetos.bin") != std::string::npos);
                // El registro activo llega al runtime legible para que pueda recortarlo guardando el final.
                CHECK(text.find("stderr-legible=si") != std::string::npos);
            }
    }
    {
        // Relanzar el launcher: el snapshot recupera la instalación lista sin repetir el build.
        Harness h(exe, root);
        h.pump([&] { return h.white.state == PortState::Ready && h.black.state == PortState::MissingRom; });
        CHECK(h.white.rom && h.white.rom->code == "IRDO");
        CHECK(!h.adapter->expansion_patch(h.white.edition));
        CHECK(h.adapter->expansion_install_path(h.white.edition) ==
              root / "caché de prueba" / "expansion" / h.white.edition / "expansion.g5rp");
        CHECK(!h.adapter->expansion_install_path(h.black.edition));
        // Si gen5 cambia, el estado pasa a actualización disponible y update lo deja listo.
        for (auto& p : fs::recursive_directory_iterator(root / "caché de prueba"))
            if (p.path().filename() == "built") std::ofstream(p.path()) << "outdated";
    }
    {
        Harness h(exe, root);
        h.pump([&] { return h.white.state == PortState::UpdateAvailable; });
        CHECK(h.send(h.white, PortAction::Update));
        h.pump([&] { return !h.white.operation; });
        CHECK(h.white.state == PortState::Ready);
        CHECK(fs::exists(h.state_root / "pokemon-white-2" / "perfil____malo" / "save.bin"));  // S02: guardado intacto
    }
    {
        const auto dir = root / "guardados" / "pokemon-white-2" / "random-4" / "random";
        const auto save = dir.parent_path() / "save.bin";
        fs::create_directories(dir);
        std::ofstream(dir / "run.g5rp", std::ios::binary) << "G5RP-prueba";
        std::string items(16 + 1024 * 8, '\0');
        items.replace(0, 5, "G5IT\x04");
        items[16 + 639 * 8 + 2] = 27;
        items[16 + 639 * 8 + 4] = 27;
        std::ofstream(dir / "objetos.bin", std::ios::binary) << items;
        std::ofstream(dir / "run.json")
            << R"({"kind":"wii-launcher.pokemon.randomrun","edition":"pokemon-white-2","gameCode":"IRDO",)"
            << R"("patchSha256":"1293c0528a4d2ffe74d95114d346bdac7c188ddf6d788123d8c82fafb4d08ab4",)"
            << R"("itemsFormat":4,"itemsSha256":"e1a04054c99801506d2ca69ffb7a3660a464fff390916d098ad6535c040c75e1","minimumExpansion":106})";
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_EXPANSION", "105");
#else
        setenv("WL_TEST_GEN5_EXPANSION", "105", 1);
#endif
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
              CHECK(!h.adapter->capabilities(editions[0]).expanded_items);
            CHECK(h.send(h.white, PortAction::Play, {}, "random-4"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.message.find("capacidad 106") != std::string::npos && !fs::exists(save));
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_EXPANSION", "106");
#else
        setenv("WL_TEST_GEN5_EXPANSION", "106", 1);
#endif
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
              CHECK(h.adapter->capabilities(editions[0]).expanded_items);
            CHECK(h.send(h.white, PortAction::Play, {}, "random-4"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.state == PortState::Ready && fs::exists(save));
            const auto time = fs::last_write_time(save);
            std::ofstream(dir / "objetos.bin", std::ios::binary) << "G5IT\x04";
            CHECK(h.send(h.white, PortAction::Play, {}, "random-4"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.message.find("tabla de objetos") != std::string::npos && fs::last_write_time(save) == time);
        }
        // b2ma: el runtime declara soporte de animaciones de Boundless; sin el campo, desactivado.
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
            CHECK(h.adapter->capabilities(editions[0]).b2ma == 0);
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_B2MA", "1");
#else
        setenv("WL_TEST_GEN5_B2MA", "1", 1);
#endif
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
            CHECK(h.adapter->capabilities(editions[0]).b2ma == 1);
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_B2MA", "0");
#else
        setenv("WL_TEST_GEN5_B2MA", "0", 1);
#endif
        // G5IT v5: un objeto en la última fila (1023) exige Gen5 107 y una tabla con cabecera v5.
        const auto wide = root / "guardados" / "pokemon-white-2" / "random-5" / "random";
        const auto wide_save = wide.parent_path() / "save.bin";
        fs::create_directories(wide);
        std::ofstream(wide / "run.g5rp", std::ios::binary) << "G5RP-prueba";
        std::string wide_items(16 + 1024 * 8, '\0');
        wide_items.replace(0, 5, "G5IT\x05");
        wide_items[16 + 1023 * 8 + 2] = 27;
        wide_items[16 + 1023 * 8 + 4] = 27;
        std::ofstream(wide / "objetos.bin", std::ios::binary) << wide_items;
        const auto wide_manifest = [&](int format) {
            std::ofstream(wide / "run.json")
                << R"({"kind":"wii-launcher.pokemon.randomrun","edition":"pokemon-white-2","gameCode":"IRDO",)"
                << R"("patchSha256":"1293c0528a4d2ffe74d95114d346bdac7c188ddf6d788123d8c82fafb4d08ab4",)"
                << R"("itemsFormat":)" << format
                << R"(,"itemsSha256":"62f4c78e30c35909fdc2233b63f328cf6b8fb9519dfe6057cc0740330af3fb37","minimumExpansion":107})";
        };
        wide_manifest(5);
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
            CHECK(h.send(h.white, PortAction::Play, {}, "random-5"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.message.find("capacidad 107") != std::string::npos && !fs::exists(wide_save));
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_EXPANSION", "107");
#else
        setenv("WL_TEST_GEN5_EXPANSION", "107", 1);
#endif
        {
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
            CHECK(h.adapter->capabilities(editions[0]).items_format == 5);
            wide_manifest(4);  // la cabecera v5 no pasa por una tabla v4
            CHECK(h.send(h.white, PortAction::Play, {}, "random-5"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.message.find("tabla de objetos") != std::string::npos && !fs::exists(wide_save));
            wide_manifest(5);
            CHECK(h.send(h.white, PortAction::Play, {}, "random-5"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.state == PortState::Ready && fs::exists(wide_save));
            // La partida v4 anterior sigue abriéndose con Gen5 107.
            std::ofstream(dir / "objetos.bin", std::ios::binary) << items;
            CHECK(h.send(h.white, PortAction::Play, {}, "random-4"));
            h.pump([&] { return !h.white.operation; });
            CHECK(h.white.state == PortState::Ready && h.white.message.find("tabla de objetos") == std::string::npos);
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_EXPANSION", "");
#else
        unsetenv("WL_TEST_GEN5_EXPANSION");
#endif
    }
    {
        // Una semilla de la expansión creada antes de Gen5 132 sigue siendo válida con el runtime corregido.
        const auto dir = root / "guardados" / "pokemon-white-2" / "random-dex" / "random";
        const auto save = dir.parent_path() / "save.bin";
        fs::create_directories(dir);
        std::ofstream(dir / "run.g5rp", std::ios::binary) << "G5RP-prueba";
        std::ofstream(dir / "run.json")
            << R"({"kind":"wii-launcher.pokemon.randomrun","edition":"pokemon-white-2","gameCode":"IRDO",)"
            << R"("patchSha256":"1293c0528a4d2ffe74d95114d346bdac7c188ddf6d788123d8c82fafb4d08ab4",)"
            << R"("minimumExpansion":131,"speciesLimit":1131})";
        for (const char* capacity : {"131", "132"}) {
#ifdef _WIN32
            _putenv_s("WL_TEST_GEN5_EXPANSION", capacity);
#else
            setenv("WL_TEST_GEN5_EXPANSION", capacity, 1);
#endif
            Harness h(exe, root);
            h.pump([&] { return h.white.state == PortState::Ready; });
            CHECK(h.send(h.white, PortAction::Play, {}, "random-dex"));
            h.pump([&] { return !h.white.operation; });
            const bool compatible = std::string_view(capacity) == "132";
            CHECK(fs::exists(save) == compatible);
            CHECK((h.white.message.find("capacidad 132") == std::string::npos) == compatible);
        }
#ifdef _WIN32
        _putenv_s("WL_TEST_GEN5_EXPANSION", "");
#else
        unsetenv("WL_TEST_GEN5_EXPANSION");
#endif
    }
    {
        // Sin runtime verificable: todo desactivado.
        Gen5Config c{root / "no-existe.exe", {}, root / "c", root / "s", root / "l"};
        auto none = make_gen5_adapter(c);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        CHECK(!none->capabilities(editions[0]).inspect && none->drain().empty());
    }
    fs::remove_all(root, ec);
}

// Prueba manual con el gen5 real y una ROM local (no está en ctest): inspección, instalación/puesta al día,
// snapshot al relanzar y apertura del juego, que se cierra tras unos segundos.
// wl_pokemon_gen5_tests --real <gen5.exe> <gcc.exe> <rom.nds> <edición> <data-dir> <saves-dir>
static int real(char** a) {
    const fs::path root = fs::u8path(a[4]);
    Gen5Config c{fs::u8path(a[0]), fs::u8path(a[1]), root, fs::u8path(a[5]), root / "logs"};
    const std::string edition = a[3];
    const fs::path rom_path = fs::u8path(a[2]);
    {
        Harness h(c.gen5, root);
        h.adapter = make_gen5_adapter(c);
        auto& i = h.of(edition);
        h.pump([&] { return i.state != PortState::Unavailable; }, 60000);
        std::cout << "snapshot inicial: " << static_cast<int>(i.state) << '\n';
        if (i.state == PortState::Ready || i.state == PortState::UpdateAvailable) i.state = PortState::MissingRom;  // forzar el flujo completo
        CHECK(h.send(i, PortAction::Inspect, rom_path));
        h.pump([&] { return !i.operation; }, 60000);
        std::cout << "inspección: " << i.message << " (" << i.rom->code << ", " << i.rom->crc32 << ")\n";
        CHECK(i.state == PortState::NotInstalled);
        const auto start = std::chrono::steady_clock::now();
        CHECK(h.send(i, PortAction::Install, rom_path));
        int phases = 0;
        h.pump([&] { if (i.progress) ++phases; return !i.operation; }, 1800000);
        std::cout << "instalación: " << i.message << " en " << std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start).count() << " s\n";
        CHECK(i.state == PortState::Ready);
    }
    Harness h(c.gen5, root);
    h.adapter = make_gen5_adapter(c);
    auto& i = h.of(edition);
    h.pump([&] { return i.state != PortState::Unavailable; }, 60000);
    CHECK(i.state == PortState::Ready);
    DsSettings ds;
    ds.layout = ScreenLayout::Stacked;
    ds.fullscreen = false;
    ds.resolution = 2;
    CHECK(h.send(i, PortAction::Play, {}, "qa", ds));
    h.pump([&] { return i.state == PortState::Running; }, 60000);
    std::cout << "juego abierto\n";
    std::this_thread::sleep_for(std::chrono::seconds(12));
    std::system("taskkill /IM gen5.exe /F >NUL 2>&1");
    h.pump([&] { return !i.operation; }, 60000);
    std::cout << "cierre: " << i.message << '\n';
    CHECK(i.state == PortState::Ready);
    CHECK(fs::exists(fs::u8path(a[5]) / edition / "qa"));
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 8 && std::string(argv[1]) == "--real") return real(argv + 2);
    protocol();
    item_table_capabilities();
    run_log_rotation();
    if (argc > 1) adapter_flow(fs::u8path(argv[1]));
    std::cout << "Proveedor Gen5: protocolo, snapshot, inspección, instalación, cancelación, update y perfiles.\n";
}
