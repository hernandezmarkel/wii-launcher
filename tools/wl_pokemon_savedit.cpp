// Herramienta de QA del editor de partidas (PKHeX integrado). Trabaja SIEMPRE sobre copias: `selftest` copia el
// guardado a una carpeta de trabajo y nunca escribe en la ruta de origen.
//   wl_pokemon_savedit info <save.bin> --rom <rom.nds> --edition <id> [--random <carpeta random>]
//   wl_pokemon_savedit selftest <save.bin> --rom <rom.nds> --edition <id> [--random <dir>] --work <carpeta> [--other-rom <rom> --other-edition <id>]
#include "wl/pokemon/savedit/editor.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <map>

#include <windows.h>

using namespace wl::pokemon::savedit;
namespace fs = std::filesystem;

namespace {

std::map<std::string, std::string> parse(int argc, char** argv, int from) {
    std::map<std::string, std::string> a;
    for (int i = from; i + 1 < argc; i += 2) a[argv[i]] = argv[i + 1];
    return a;
}

std::shared_ptr<Catalog> catalog_for(const std::string& edition, const std::string& rom, const std::string& random, std::string& error) {
    auto c = std::make_shared<Catalog>();
    SaveSource s{edition, fs::u8path(rom), random.empty() ? fs::path{} : fs::u8path(random)};
    if (!load_catalog(s, *c, error)) return nullptr;
    return c;
}

std::string file_sha(const fs::path& p) {
    Bytes b;
    return read_whole_file(p, b) ? sha256_hex(b) : std::string("(ilegible)");
}

int failures = 0;
std::string error;  // último error de la biblioteca: check() lo muestra tras evaluar la operación y lo limpia
void check(bool ok, const std::string& what, std::string detail = {}) {
    if (detail.empty()) detail = error;
    std::printf("[%s] %s%s%s\n", ok ? " OK " : "FALLO", what.c_str(), detail.empty() ? "" : " - ", detail.c_str());
    if (!ok) ++failures;
    error.clear();
}

const auto no_game = [](std::string&) { return false; };

void print_pk(const Session& s, SlotRef r) {
    const auto pk = s.get(r);
    if (!pk) return;
    const auto& c = s.catalog();
    std::printf("  %s %2d: %-14s nv%3d hab %-18s obj %-18s mov %s/%s/%s/%s%s%s\n", r.party() ? "Equipo" : ("Caja" + std::to_string(r.box + 1)).c_str(),
                r.slot + 1, c.species_name(pk->species()).c_str(), s.level_of(*pk), c.ability_name(pk->ability()).c_str(),
                c.item_name(pk->held_item()).c_str(), c.move_name(pk->move(0)).c_str(), c.move_name(pk->move(1)).c_str(),
                c.move_name(pk->move(2)).c_str(), c.move_name(pk->move(3)).c_str(), pk->is_egg() ? " [huevo]" : "", pk->shiny() ? " [shiny]" : "");
}

int info(const fs::path& save, const std::shared_ptr<Catalog>& c) {
    Session s;
    std::string error;
    if (!s.open(save, c, error)) { std::cerr << "No se abre: " << error << "\n"; return 1; }
    const auto t = s.trainer();
    std::printf("Catálogo: %s %s randomlocke=%d expansión=%d especies=%zu límite=%d habilidades anchas=%d caramelo=%d\n", c->edition.c_str(),
                c->catalog_id.c_str(), c->randomlocke, c->expansion, c->species.size(), c->species_limit, c->wide_abilities, c->infinite_candy);
    std::printf("Entrenador: %s TID %u SID %u dinero %u medallas %08x %d:%02d:%02d PB %d versión %d\n", utf8(t.name).c_str(), t.tid, t.sid, t.money,
                t.badges, t.hours, t.minutes, t.seconds, t.battle_points, t.version);
    std::printf("Banco activo %d, contador %u, G5D1 %s\n", s.sav().active_bank(), s.sav().counter(s.sav().active_bank()), s.sav().record_payload(kDexRecord) ? "sí" : "no");
    for (const auto& w : s.sav().warnings()) std::printf("Aviso: %s\n", w.c_str());
    for (int i = 0; i < s.party_count(); ++i) print_pk(s, {-1, i});
    int boxed = 0, eggs = 0, bad = 0;
    for (int b = 0; b < kBoxCount; ++b)
        for (int i = 0; i < kBoxSlots; ++i) {
            if (s.damaged({b, i})) ++bad;
            if (auto pk = s.get({b, i})) { ++boxed; eggs += pk->is_egg(); }
        }
    std::printf("PC: %d Pokémon (%d huevos, %d dañados)\n", boxed, eggs, bad);
    for (int p = 0; p < 5; ++p) {
        const auto items = s.bag(p);
        std::printf("Bolsa %-14s %zu objetos:", bag_pockets()[static_cast<std::size_t>(p)].name, items.size());
        for (std::size_t i = 0; i < items.size() && i < 6; ++i) std::printf(" %s×%d", c->item_name(items[i].item).c_str(), items[i].count);
        std::printf("\n");
    }
    int seen = 0, caught = 0;
    for (const auto& d : s.dex()) { seen += d.seen; caught += d.caught; }
    std::printf("Pokédex: %d vistos, %d capturados\n", seen, caught);
    return 0;
}

int find_free_box_slot(const Session& s, SlotRef& out) {
    for (int b = 0; b < kBoxCount; ++b)
        for (int i = 0; i < kBoxSlots; ++i)
            if (s.empty({b, i}) && !s.damaged({b, i})) { out = {b, i}; return 1; }
    return 0;
}

int selftest(const fs::path& source, const std::shared_ptr<Catalog>& c, const fs::path& work, const std::shared_ptr<Catalog>& other) {
    std::error_code ec;
    fs::create_directories(work, ec);
    const fs::path save = work / "save.bin";
    fs::remove_all(work / "copias-pkhex", ec);
    fs::copy_file(source, save, fs::copy_options::overwrite_existing, ec);
    if (ec) { std::cerr << "No se pudo copiar a la carpeta de trabajo\n"; return 1; }
    const std::string sha0 = file_sha(save);
    std::printf("== %s (%s, %s)\n", source.string().c_str(), c->edition.c_str(), c->randomlocke ? (c->expansion ? "Randomlocke expandida" : "Randomlocke") : "original");

    // 1-3. Abrir sin modificar; cerrar sin cambios.
    {
        Session s;
        const bool ok = s.open(save, c, error);
        check(ok, "Abrir la partida");
        if (!ok) return 1;
        check(file_sha(save) == sha0, "Abrir no modifica el archivo (SHA-256 igual)");
        // Releer y recifrar todos los registros da exactamente los mismos bytes (campos desconocidos conservados).
        int roundtrip = 0, total = 0;
        for (int b = -1; b < kBoxCount; ++b)
            for (int i = 0; i < (b < 0 ? s.party_count() : kBoxSlots); ++i)
                if (auto pk = s.get({b, i})) {
                    ++total;
                    std::array<std::uint8_t, kPartyRecord> out{};
                    pk->encode(out.data());
                    const auto* raw = b < 0 ? s.sav().block(kParty) + 8 + kPartyRecord * static_cast<std::size_t>(i)
                                            : s.sav().block(kBox1 + b) + kBoxRecord * static_cast<std::size_t>(i);
                    roundtrip += std::memcmp(out.data(), raw, b < 0 ? kPartyRecord : kBoxRecord) == 0;
                }
        check(roundtrip == total, "Descifrar y volver a cifrar conserva cada registro byte a byte", std::to_string(roundtrip) + "/" + std::to_string(total));
        const auto r = s.save(no_game);
        check(r.ok && !r.written && file_sha(save) == sha0, "Guardar sin cambios no escribe nada", r.message);
        check(Bytes(s.sav().build()) == [&] { Bytes b; read_whole_file(save, b); return b; }(), "La imagen reconstruida sin cambios es idéntica al archivo");
    }

    // Ediciones en una sesión; luego guardar y reabrir para comprobarlas.
    Session s;
    s.open(save, c, error);
    std::map<std::string, bool> applied;
    // 4. Editar un Pokémon del equipo (mote, EV, objeto).
    auto lead = s.get({-1, 0});
    const std::u16string nick = u"PRUEBA";
    if (lead) {
        s.checkpoint();
        lead->set_nickname(nick);
        lead->set_nicknamed(true);
        lead->set_ev(Stat::Spe, 100);
        s.refresh_party_stats(*lead);
        check(s.put({-1, 0}, *lead, error), "Editar un Pokémon del equipo");
    }
    // 5. Pokémon moderno en el PC.
    int modern = 0;
    for (int sp : c->species) if (sp >= 756) { modern = sp; break; }
    SlotRef modern_slot{};
    if (modern && find_free_box_slot(s, modern_slot)) {
        auto pk = s.create(modern, 30, false);
        check(s.put(modern_slot, pk, error), "Crear un Pokémon moderno en el PC (" + c->species_name(modern) + ")");
    } else std::printf("[ -- ] Sin especies modernas en este catálogo: se omite el Pokémon moderno\n");
    // 6. Mega permanente.
    int mega_sp = 0, mega_form = 0;
    for (int sp : c->species) {
        for (const auto& f : c->forms(sp)) if (f.mega && !f.battle_only) { mega_sp = sp; mega_form = f.form; break; }
        if (mega_sp) break;
    }
    SlotRef mega_slot{};
    if (mega_sp && find_free_box_slot(s, mega_slot)) {
        auto pk = s.create(mega_sp, 50, false);
        const bool ok = pk.set_form(mega_form);
        check(ok && s.put(mega_slot, pk, error), "Mega permanente en el PC (" + c->species_name(mega_sp) + " forma " + std::to_string(mega_form) + ")");
    } else std::printf("[ -- ] Sin megas permanentes en este catálogo\n");
    // 7-8. Habilidad y movimiento modernos sobre el Pokémon moderno (o el líder).
    SlotRef target = modern ? modern_slot : SlotRef{-1, 0};
    int ability = 0, move = 0, item = 0;
    for (int a = static_cast<int>(c->ability_names.size()) - 1; a > 164; --a) if (c->valid_ability(a)) { ability = a; break; }
    for (int m = static_cast<int>(c->moves.size()) - 1; m >= 601; --m) if (c->valid_move(m)) { move = m; break; }
    for (int i = 639; i < static_cast<int>(c->items.size()); ++i)
        if (c->valid_item(i) && c->items[static_cast<std::size_t>(i)].pocket != Pocket::Key && !c->items[static_cast<std::size_t>(i)].infinite_candy) { item = i; break; }
    if (auto pk = s.get(target)) {
        if (ability) {
            const bool ok = pk->set_ability(ability);
            check(ok, "Habilidad moderna (" + c->ability_name(ability) + ", ID " + std::to_string(ability) + ")");
        } else std::printf("[ -- ] Sin habilidades modernas en este catálogo\n");
        if (move) { pk->set_move(1, move); pk->set_pp(1, s.max_pp(move, 0)); check(true, "Movimiento moderno (" + c->move_name(move) + ")"); }
        else std::printf("[ -- ] Sin movimientos modernos en este catálogo\n");
        if (item) pk->set_held_item(item);
        s.refresh_party_stats(*pk);
        s.put(target, *pk, error);
    }
    // 9. Objeto ampliado en la bolsa y 11. quitar uno.
    if (item) check(s.add_bag_item(item, 3, false, error), "Añadir objeto ampliado a la bolsa (" + c->item_name(item) + ")");
    else std::printf("[ -- ] Sin objetos ampliados en este catálogo\n");
    int added_basic = 0;
    if (c->valid_item(1) && s.add_bag_item(17, 5, false, error)) added_basic = 17;  // Poción
    check(added_basic != 0, "Añadir Poción ×5");
    if (c->infinite_candy) {
        for (int p = 0; p < 5; ++p)
            for (const auto& e : s.bag(p))
                if (e.item == c->infinite_candy) check(!s.remove_bag_item(p, e.index, true, error), "El Caramelo Infinito no se puede quitar");
    }
    // 10. Mover entre el equipo y el PC (con el Pokémon moderno: PC → equipo → PC).
    SlotRef deposit = modern ? modern_slot : SlotRef{};
    if (modern && s.party_count() < 6) {
        const int before = s.party_count();
        const bool ok1 = s.move(modern_slot, {-1, before}, error);
        check(ok1 && s.party_count() == before + 1 && s.empty(modern_slot) && s.get({-1, before})->species() == modern, "Mover del PC al equipo");
        const bool ok2 = s.move({-1, before}, deposit, error);
        check(ok2 && s.party_count() == before && s.get(deposit) && s.get(deposit)->species() == modern, "Mover del equipo al PC");
    }
    if (s.party_count() == 1) check(!s.remove({-1, 0}, error), "El equipo no puede quedarse sin Pokémon");
    // 12. Editar un huevo (o crear uno si no hay).
    SlotRef egg_slot{};
    bool egg_found = false;
    for (int b = 0; b < kBoxCount && !egg_found; ++b)
        for (int i = 0; i < kBoxSlots; ++i)
            if (auto pk = s.get({b, i}); pk && pk->is_egg()) { egg_slot = {b, i}; egg_found = true; break; }
    if (egg_found) {
        auto pk = s.get(egg_slot);
        pk->set_friendship(1);
        check(s.put(egg_slot, *pk, error), "Editar un huevo existente (ciclos = 1)");
    } else if (find_free_box_slot(s, egg_slot)) {
        check(s.put(egg_slot, s.create(c->species.front(), 1, true), error), "Crear un huevo");
    }
    // Entrenador: dinero.
    auto t = s.trainer();
    const auto money = t.money;
    t.money = money == 123456 ? 654321 : 123456;
    check(s.set_trainer(t, false, error), "Cambiar el dinero");
    auto t2 = t;
    t2.tid ^= 1;
    check(!s.set_trainer(t2, false, error), "TID solo desde opciones avanzadas");
    // Deshacer el último cambio y rehacerlo.
    s.checkpoint();
    auto t3 = t;
    t3.battle_points = 77;
    s.set_trainer(t3, false, error);
    check(s.undo() && s.trainer().battle_points != 77, "Deshacer");
    for (const auto& line : s.changes()) std::printf("       cambio: %s\n", line.c_str());

    // 15. Bloquear la escritura con el juego abierto.
    {
        auto r = s.save([](std::string& d) { d = "simulado"; return true; });
        check(!r.written && file_sha(save) == sha0, "No guarda con el juego abierto", r.message);
    }
    // 13. Guardar y reabrir.
    const auto r = s.save(no_game);
    check(r.ok && r.written, "Guardar", r.message);
    Session again;
    const bool reopened = again.open(save, c, error);
    check(reopened, "Reabrir tras guardar (estructura y checksums válidos)");
    if (reopened) {
        if (lead) check(again.get({-1, 0}) && again.get({-1, 0})->nickname() == nick && again.get({-1, 0})->ev(Stat::Spe) == 100, "El Pokémon editado conserva los cambios");
        if (modern) {
            auto pk = again.get(modern_slot);
            check(pk && pk->species() == modern, "El Pokémon moderno sigue en su plaza");
            if (pk && ability) check(pk->ability() == ability, "La habilidad moderna se conserva", std::to_string(pk->ability()));
            if (pk && move) check(pk->move(1) == move, "El movimiento moderno se conserva");
            if (pk && item) check(pk->held_item() == item, "El objeto ampliado equipado se conserva");
        }
        if (mega_sp) { auto pk = again.get(mega_slot); check(pk && pk->species() == mega_sp && pk->form() == mega_form, "La mega permanente se conserva"); }
        if (item) {
            bool found = false;
            for (int p = 0; p < 5; ++p) for (const auto& e : again.bag(p)) found |= e.item == item && e.count == 3;
            check(found, "El objeto ampliado está en la bolsa");
        }
        check(again.trainer().money == t.money, "El dinero se conserva");
        if (egg_found) check(again.get(egg_slot) && again.get(egg_slot)->friendship() == 1, "El huevo editado conserva los cambios");
        // Los bloques no tocados son idénticos al original.
        Bytes orig;
        read_whole_file(source, orig);
        Sav5 o;
        o.load(orig, error);
        int same = 0, expected = 0;
        for (int b = 0; b < kChecksumTable; ++b) {
            const bool touched = b == kParty || b == kBag || b == kMisc || (b >= kBox1 && b < kBox1 + kBoxCount);
            if (touched) continue;
            ++expected;
            same += std::memcmp(o.block(b), again.sav().block(b), o.block_size(b)) == 0;
        }
        check(same == expected, "Los bloques no editados quedan idénticos", std::to_string(same) + "/" + std::to_string(expected));
        const auto* d0 = o.record_payload(kDexRecord);
        const auto* d1 = again.sav().record_payload(kDexRecord);
        check((!d0 && !d1) || (d0 && d1 && *d0 == *d1), "La Pokédex ampliada (G5D1) se conserva");
        const auto* c0 = o.record_payload(kColorRecord);
        const auto* c1 = again.sav().record_payload(kColorRecord);
        check((!c0 && !c1) || (c0 && c1 && *c0 == *c1), "El registro G5C1 se conserva");
        // Fuera de la zona de bancos y de G5D1/G5C1, el archivo es idéntico byte a byte.
        Bytes now;
        read_whole_file(save, now);
        bool tail = std::memcmp(orig.data() + 0x4C000, now.data() + 0x4C000, 0x7EC00 - 0x4C000) == 0 &&
                    std::memcmp(orig.data() + 0x7F000, now.data() + 0x7F000, 0x200) == 0 &&
                    std::memcmp(orig.data() + 0x7FC00, now.data() + 0x7FC00, 0x80000 - 0x7FC00) == 0;
        check(tail, "Las zonas sin bancos (extensiones y cola) quedan idénticas");
    }
    // 14. Restaurar la copia previa.
    const auto backups = list_backups(save);
    check(!backups.empty(), "Hay copia de seguridad previa", backups.empty() ? "" : backups.front().path.filename().string());
    if (!backups.empty()) {
        const auto rr = restore_backup(save, backups.back().path, no_game);
        check(rr.ok && file_sha(save) == sha0, "Restaurar la copia deja el archivo original (SHA-256 igual)", rr.message);
    }
    // 16. Rechazar guardados incompatibles.
    {
        Session bad;
        const fs::path junk = work / "basura.bin";
        Bytes garbage(0x80000, 0xAB);
        atomic_write(junk, garbage, error);
        check(!bad.open(junk, c, error), "Rechaza un archivo que no es un guardado");
        Bytes small(1000, 0);
        atomic_write(junk, small, error);
        check(!bad.open(junk, c, error), "Rechaza un archivo con tamaño incorrecto");
        fs::remove(junk, ec);
        if (other) check(!bad.open(save, other, error), "Rechaza la partida con la instalación de la otra edición");
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    // QA de la detección del juego: una copia llamada gen5.exe lanzada como «gen5.exe run --qa-hold» simula el juego
    // abierto durante 20 s; «wl_pokemon_savedit running» dice si el editor lo detecta.
    for (int i = 1; i < argc; ++i)
        if (!std::strcmp(argv[i], "--qa-hold")) { Sleep(20000); return 0; }
    if (argc == 2 && !std::strcmp(argv[1], "running")) {
        std::string detail;
        const bool on = game_process_running(&detail);
        std::printf("%s %s\n", on ? "ABIERTO" : "CERRADO", detail.c_str());
        return on ? 0 : 1;
    }
    if (argc < 3) {
        std::cerr << "Uso: wl_pokemon_savedit info|selftest <save.bin> --rom <rom.nds> --edition <id> [--random <dir>] [--work <dir>]\n";
        return 2;
    }
    const std::string cmd = argv[1];
    const fs::path save = fs::u8path(argv[2]);
    auto a = parse(argc, argv, 3);
    auto c = catalog_for(a["--edition"], a["--rom"], a["--random"], error);
    if (!c) { std::cerr << "Catálogo: " << error << "\n"; return 1; }
    if (cmd == "info") return info(save, c);
    if (cmd == "selftest") {
        if (a["--work"].empty()) { std::cerr << "Falta --work\n"; return 2; }
        if (fs::weakly_canonical(save).parent_path() == fs::weakly_canonical(fs::u8path(a["--work"]))) { std::cerr << "La carpeta de trabajo no puede ser la del guardado\n"; return 2; }
        std::shared_ptr<Catalog> other;
        if (!a["--other-rom"].empty()) other = catalog_for(a["--other-edition"], a["--other-rom"], "", error);
        selftest(save, c, fs::u8path(a["--work"]), other);
        std::printf("%s: %d fallos\n", failures ? "RESULTADO" : "RESULTADO OK", failures);
        return failures ? 1 : 0;
    }
    return 2;
}
