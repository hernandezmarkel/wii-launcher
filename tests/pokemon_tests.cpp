#include "wl/pokemon/model.h"
#include "wl/pokemon/zx_import.h"
#include "mock.h"

#include <cstdlib>
#include <iostream>
#include <limits>

using namespace wl::pokemon;

#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (false)

void port() {
    dev::Mock mock;
    Installation white(editions[0]), black(editions[1]);
    CHECK(!white.begin(PortAction::Play, 1));
    CHECK(!mock.capabilities(editions[2]).inspect);
    white.state = black.state = PortState::MissingRom;
    const auto send = [&](Installation& i, PortAction a, std::uint64_t id) {
        CHECK(i.begin(a, id));
        CHECK(mock.submit({i.edition, id, a, {}, {}}));
    };
    const auto tick = [&] {
        mock.advance();
        for (const auto& e : mock.drain()) CHECK((e.edition == white.edition ? white : black).apply(e));
    };
    mock.scenario = dev::Scenario::WrongEdition;
    send(white, PortAction::Inspect, 1);
    tick();
    CHECK(white.state == PortState::Incompatible);
    mock.scenario = dev::Scenario::Success;
    send(white, PortAction::Inspect, 2);
    send(black, PortAction::Inspect, 3);
    CHECK(!white.apply({EventKind::Inspected, black.edition, 2}));
    tick();
    CHECK(white.rom->edition == white.edition && black.rom->edition == black.edition);
    send(white, PortAction::Install, 4);
    CHECK(!white.begin(PortAction::Install, 9));
    CHECK(!white.apply({EventKind::Ready, white.edition, 1}));
    CHECK(!white.apply({EventKind::Progress, white.edition, 4, "", std::numeric_limits<float>::quiet_NaN()}));
    tick();
    CHECK(!white.progress && white.state == PortState::Installing);
    CHECK(mock.cancel(white.edition, 4) && white.request_cancel());
    CHECK(white.state == PortState::Cancelling);
    tick();
    CHECK(white.state == PortState::NotInstalled);
    mock.scenario = dev::Scenario::BuildError;
    send(white, PortAction::Install, 5);
    for (int n = 0; n < 6; ++n) tick();
    CHECK(white.state == PortState::Error);
    mock.scenario = dev::Scenario::Success;
    send(white, PortAction::Install, 6);
    for (int n = 0; n < 6; ++n) tick();
    CHECK(white.state == PortState::Ready && black.state == PortState::NotInstalled);
    send(white, PortAction::Play, 7);
    tick();
    CHECK(white.state == PortState::Running);
    for (int n = 0; n < 4; ++n) tick();
    CHECK(white.state == PortState::Ready);
    white.state = PortState::UpdateAvailable;
    send(white, PortAction::Update, 8);
    tick();
    CHECK(white.state == PortState::Updating && mock.cancel(white.edition, 8) && white.request_cancel());
    tick();
    CHECK(white.state == PortState::UpdateAvailable);
    send(white, PortAction::Update, 9);
    for (int n = 0; n < 6; ++n) tick();
    CHECK(white.state == PortState::Ready);
}

void random_rules() {
    RandomConfig a, b;
    std::string error;
    a.seed = "Mix-1+3";
    a.species_exclude = {2,1};
    a.bst_exceptions = {6};
    CHECK(validate(a, &dev::species()).empty());
    CHECK(import_random(export_random(a, true), b, error));
    CHECK(export_random(a, true) == export_random(b, true));
    CHECK(b[Option::Progressive] == 0 && b[Option::TrainerExtras] == 0);
    // Intercambios prodigiosos: apagados por defecto, se exportan y se importan, y no cuentan como modo ZX.
    CHECK(a[Option::WonderTrades] == 0 && b[Option::WonderTrades] == 0);
    auto wonder = a;
    wonder[Option::WonderTrades] = 1;
    RandomConfig wonder_back;
    CHECK(import_random(export_random(wonder, true), wonder_back, error) && wonder_back[Option::WonderTrades] == 1);
    CHECK(wonder_back[Option::WonderTradePcBoxes] == 0);
    wonder[Option::WonderTradePcBoxes] = 1;
    CHECK(import_random(export_random(wonder, true), wonder_back, error) && wonder_back[Option::WonderTradePcBoxes] == 1);
    CHECK(export_random(wonder, true) != export_random(a, true));
    auto beta = a;
    beta[Option::Progressive] = 1;
    beta[Option::TrainerExtras] = 5;
    RandomConfig imported_beta;
    CHECK(import_random(export_random(beta, true), imported_beta, error));
    CHECK(imported_beta[Option::Progressive] == 1 && imported_beta[Option::TrainerExtras] == 5);
    // Encuentros dinámicos: clave opcional (ausente a cero) y solo con encuentros salvajes aleatorios.
    CHECK(export_random(a, true).find("wildDynamic") == std::string::npos);
    auto dynamic = a;
    dynamic[Option::WildDynamic] = 1;
    RandomConfig imported_dynamic;
    CHECK(import_random(export_random(dynamic, true), imported_dynamic, error) && imported_dynamic[Option::WildDynamic] == 1);
    dynamic[Option::Wild] = 0;
    CHECK(!validate(dynamic).empty());

    CHECK(import_random(export_random(a, false), b, error) && b.seed == a.seed);
    const std::string before = export_random(b, true);
    CHECK(!import_random("{\"schema\":2}", b, error) && export_random(b, true) == before);
    CHECK(!import_random(std::string(65537, 'x'), b, error));
    auto expanded = a;
    expanded.expansion = true;
    expanded.items_sha256 = std::string(64, 'b');
    auto imported = b;
    CHECK(import_random(export_random(expanded, true), imported, error));
    CHECK(imported.items_sha256 == expanded.items_sha256);
    CHECK(import_random(export_random(expanded, false), imported, error));
    CHECK(imported.items_sha256.empty() && imported.seed == expanded.seed);
    expanded.items_sha256.back() = 'x';
    CHECK(!import_random(export_random(expanded, true), imported, error));
    a.bst_exceptions = {1};
    CHECK(!validate(a).empty());
    a.bst_exceptions.clear();
    a[Option::BstMin] = a[Option::BstMax] = 526;
    CHECK(!validate(a, &dev::species()).empty());
    a[Option::BstMaxExclusive] = 1;
    CHECK(!validate(a).empty());
    a[Option::BstMax] = std::numeric_limits<int>::min();
    CHECK(!validate(a).empty());
    a[Option::BstMax] = 0;
    a.generations = 0;
    CHECK(!validate(a).empty());
    apply_preset(b, "chaos");
    CHECK(b.seed == "Mix-1+3" && b.species_exclude.empty() && b.bst_exceptions.empty() && b[Option::Wild] == 2);
}

void dual_rules() {
    CHECK(compatible_editions(editions[0].id, editions[1].id));
    CHECK(compatible_editions(editions[4].id, editions[4].id));
    CHECK(!compatible_editions(editions[0].id, editions[8].id));
    CHECK(next_medal({2,2,true,false,false,false}) == MedalGate::Allowed);
    CHECK(next_medal({3,2,true,false,false,false}) == MedalGate::Gap);
    CHECK(next_medal({2,2,true,false,true,false}) == MedalGate::OfficialPending);
    CHECK(next_medal({2,2,false,true,false,false}) == MedalGate::AwaitingSync);
    CHECK(next_medal({{},2,true,false,false,false}) == MedalGate::AwaitingSync);
    DualSession dual;
    dual.invitation = Invitation::Accepted;
    dual.accepted_player = 1;
    CHECK(!rules_accepted(dual));
    dual.accepted_rival = 1;
    CHECK(rules_accepted(dual));
    dual.invitation = Invitation::Expired;
    CHECK(!rules_accepted(dual));
    dual.invitation = Invitation::Accepted;
    dual.pending_rules = dual.rules;
    dual.pending_rules->revision = 2;
    dual.pending_player = true;
    CHECK(!apply_proposal(dual, false));
    dual.pending_rival = true;
    CHECK(!apply_proposal(dual, true) && apply_proposal(dual, false) && rules_accepted(dual));
    BattleRules battle;
    battle.format = BattleFormat::Doubles;
    battle.team_size = 1;
    CHECK(!validate(battle).empty());
    battle.team_size = 3;
    CHECK(!validate(battle, 2, 3).empty() && validate(battle, 3, 3).empty());
    ContentManifest left;
    left.edition = editions[0].id;
    left.rules = left.content = left.runtime = left.algorithm = left.catalog = "1";
    left.seed = "seed-left";
    left.rom_revision = "left-v0";
    auto right = left;
    right.edition = editions[1].id;
    right.seed = "seed-right";
    right.rom_revision = "right-v1";
    CHECK(compare(left, right, false).empty());
    CHECK(!compare(left, right, true).empty());
    right.mod_refs = {"version-distinta"};
    CHECK(!compare(left, right, false).empty());
    std::vector<BattleResult> results;
    BattleResult result{"fixture-1", "", "", ResultKind::Official, BattleStatus::Interrupted};
    CHECK(!add_result(results, result));
    result.status = BattleStatus::Resolved;
    CHECK(add_result(results, result) && !add_result(results, result));
}
void saved_and_private() {
    const auto slots = dev::saves();
    auto copy = inactive_copy(slots[0], "copy-normal");
    CHECK(copy.state == SlotState::Inactive && !can_activate(slots, copy));
    auto dual = inactive_copy(slots[1], "copy-dual");
    CHECK(dual.rival_id.empty() && !can_activate(slots, dual));
    dual.rival_id = slots[1].rival_id;
    CHECK(!can_activate(slots, dual));
    dual.rival_id = "fixture-other";
    CHECK(can_activate(slots, dual));
    auto profile = dev::profile(true);
    auto visible = rival_view(profile, friends, transparent);
    CHECK(visible.team[0] && !visible.team[0]->species.empty() && visible.team[0]->moves[0].empty());
    CHECK(visible.captures.empty() && visible.location.empty() && !visible.minutes);
    visible = rival_view(profile, 0, transparent);
    CHECK(!visible.team[0] && visible.captures.empty() && visible.favorite.empty() && visible.medal_dates.size() == 8);
    visible = rival_view(profile, transparent, transparent);
    CHECK(visible.captures.size() == 2 && !visible.team[0]->ability.empty());
    const auto historical = rival_view(dev::battle_profile(true), friends, transparent);
    CHECK(historical.team[0] && historical.team[0]->moves[0].empty() && historical.team[0]->hp == 0);
    CHECK(rival_view(dev::battle_profile(true), 0, transparent).team[0] == std::nullopt);
    CHECK(presence_text({false,true,true}, profile).location.empty());
    CHECK(!presence_text({true,true,false}, profile).location.empty() && presence_text({true,true,false}, profile).activity.empty());
    profile.stale = true;
    CHECK(presence_text({true,true,true}, profile).location.empty());
    DsSettings ds;
    ds.keyboard[0] = ds.keyboard[1] = "A";
    CHECK(!validate(ds).empty());
}
// Cadena de ajustes con el formato de ZX 4.6.1, escrita aquí byte a byte.
std::string zx_string(const std::vector<std::uint8_t>& settings) {
    std::vector<std::uint8_t> b = settings;
    const std::string rom = "Pokemon Black 2 (U)";
    b.push_back(static_cast<std::uint8_t>(rom.size()));
    b.insert(b.end(), rom.begin(), rom.end());
    std::uint32_t crc = 0xFFFFFFFFu;
    for (auto x : b) { crc ^= x; for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u))); }
    crc = ~crc;
    for (int s = 24; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(crc >> s));
    for (int k = 0; k < 4; ++k) b.push_back(0);
    const char* abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out = "322";
    for (std::size_t i = 0; i < b.size(); i += 3) {
        const std::uint32_t v = b[i] << 16 | (i + 1 < b.size() ? b[i + 1] << 8 : 0) | (i + 2 < b.size() ? b[i + 2] : 0);
        out += abc[v >> 18 & 63];
        out += abc[v >> 12 & 63];
        out += i + 1 < b.size() ? abc[v >> 6 & 63] : '=';
        out += i + 2 < b.size() ? abc[v & 63] : '=';
    }
    return out;
}
void zx_settings() {
    for (std::size_t i = 0; i < fields.size(); ++i) CHECK(static_cast<std::size_t>(fields[i].option) == i);
    std::vector<std::uint8_t> s(51, 0);
    s[1] = 0x01 | 0x02 | 0x10;      // seguir evoluciones, aleatorias, curvas unificadas
    s[39] = 0x04;                   // todas las curvas
    s[46] = 5;                      // lenta
    s[4] = 0x01;                    // iniciales personalizados
    s[5] = 0; s[7] = 3; s[9] = 6;   // Bulbasaur, Charmander, Squirtle (índice − 1)
    s[13] = 0x10;                   // por tipo
    s[15] = 0x02 | 0x80;            // por zona, por estación
    s[16] = 0x01;                   // ratio mínimo
    s[50] = 2 | (3 << 3);           // dos únicos de la Liga, ratio nivel 4
    s[36] = 0x80 | (50 + 20);       // +20 % de nivel
    s[37] = 0x40;                   // equilibrar precios: no se importa
    s[32 + 3] = 1 << 3;             // texto instantáneo (bit 3 del entero big endian)
    ZxImport out;
    std::string error;
    RandomConfig base;
    base.edition = "pokemon-black-2";
    CHECK(import_zx_settings(zx_string(s), base, out, error));
    const auto& c = out.config;
    CHECK(c[Option::BaseStats] == 2 && c[Option::BaseStatsFollow] == 1 && c[Option::ExpCurves] == 3 && c[Option::ExpCurve] == 5);
    CHECK(c[Option::Starter] == 3 && c[Option::StarterCustom1] == 1 && c[Option::StarterCustom2] == 4 && c[Option::StarterCustom3] == 7);
    CHECK(c[Option::TrainerDifficulty] == 6 && c[Option::Wild] == 4 && c[Option::WildTimeBased] == 1);
    CHECK(c[Option::WildCatchRate] == 4 && c[Option::LeagueUnique] == 2 && c[Option::TrainerLevels] == 20);
    CHECK(c[Option::FastestText] == 1 && c.edition == "pokemon-black-2" && out.rom_name == "Pokemon Black 2 (U)");
    CHECK(out.skipped.size() == 1);
    auto broken = zx_string(s);
    broken[10] = broken[10] == 'A' ? 'B' : 'A';
    CHECK(!import_zx_settings(broken, base, out, error));
    CHECK(!import_zx_settings("321" + zx_string(s).substr(3), base, out, error));

    // Exportar e importar de nuevo conserva las reglas con equivalente en ZX (cadena y archivo .rnqs).
    CHECK(import_zx_settings(zx_string(s), base, out, error));
    auto cfg = out.config;
    cfg[Option::Statics] = 3; cfg[Option::StaticLevels] = -10; cfg[Option::Trades] = 2; cfg[Option::TradeOts] = 1;
    cfg[Option::Moves] = 2; cfg[Option::GuaranteedMoves] = 4; cfg[Option::TmCompatibility] = 2; cfg[Option::Shops] = 2;
    cfg[Option::Ground] = 3; cfg[Option::WildRestriction] = 3; cfg[Option::Evolutions] = 2; cfg[Option::TutorCompatibility] = 3;
    cfg[Option::ExtrasBoss] = 2; cfg[Option::ItemsSensible] = 1; cfg[Option::BanLuckyEgg] = 1; cfg[Option::Types] = 1;
    cfg[Option::Progressive] = 1;
    const auto exported = export_zx_settings(cfg);
    CHECK(exported.settings.compare(0, 3, "322") == 0 && !exported.lost.empty());
    for (const auto& data : {exported.settings, exported.file}) {
        ZxImport again;
        CHECK(import_zx_settings(data, base, again, error));
        for (int i = static_cast<int>(Option::BaseStats); i < static_cast<int>(Option::Count); ++i)
            if (static_cast<Option>(i) != Option::ShopBalancePrices) CHECK(again.config.options[i] == cfg.options[i]);
        for (auto o : {Option::Wild, Option::Starter, Option::TrainerDifficulty, Option::Moves, Option::TmCompatibility,
                       Option::Ground, Option::Shops, Option::Abilities, Option::WonderGuard, Option::EvolveAbility})
            CHECK(again.config[o] == cfg[o]);
        CHECK(again.rom_name == "Pokemon Black 2 (S)");
    }
}
int main() {    CHECK(editions.size() == 9);
    std::size_t pilots = 0;
    for (const auto& edition : editions) pilots += edition.pilot;
    CHECK(pilots == 2);
    port();
    random_rules();
    dual_rules();
    zx_settings();
    saved_and_private();
    std::cout << "Contratos Pokémon: catálogo, port, reglas, partidas y privacidad.\n";
}
