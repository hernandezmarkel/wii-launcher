#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/expansion.h"
#include "gen5_code.h"
#include "gen5_zx.h"
#include "wl/pokemon/gen5.h"

#include "wl/mods/json.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/wonder_trade.h"

#include <algorithm>
#include <climits>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <tuple>

namespace wl::pokemon::rand {

namespace {

using O = Option;

// Archivos de Blanco 2 / Negro 2 (iguales en todas las regiones occidentales; ver DECISIONS R-D01).
constexpr const char* kPersonal = "a/0/1/6";
constexpr const char* kLearnsets = "a/0/1/8";
constexpr const char* kEvolutions = "a/0/1/9";
constexpr const char* kMoves = "a/0/2/1";
constexpr const char* kItemData = "a/0/2/4";
constexpr const char* kText = "a/0/0/2";
constexpr const char* kStory = "a/0/0/3";
constexpr const char* kWild = "a/1/2/7";
constexpr const char* kTrainers = "a/0/9/1";
constexpr const char* kTrainerMons = "a/0/9/2";
// Equipos fijos: Torneo Mundial (cuatro tablas), Metro Batalla y Rascacielos/Cavernogal.
constexpr std::array kFacilityTeams{"a/2/5/0", "a/2/5/3", "a/2/5/6", "a/2/5/7", "a/2/1/1", "a/2/6/1"};
constexpr const char* kScripts = "a/0/5/6";
constexpr const char* kEggs = "a/1/2/4";
constexpr const char* kShops = "a/2/8/2";
constexpr const char* kStarterGfx = "a/2/0/2";
constexpr const char* kPokeGfx = "a/0/0/4";
// Intercambios del juego: 31 ofertas de 27 u32 (pokebw2 FieldTradeOfferData). Motes y entrenadores, banco 37 de a/0/0/2.
constexpr const char* kTrades = "a/1/6/3";
constexpr std::size_t kTradeCount = 31, kTradeSize = 108, kTradeNames = 37;
constexpr std::size_t kMinStatics = 30;

constexpr int kSpeciesNames = 90, kMoveNames = 403, kAbilityNames = 374, kItemNames = 64;
// Extras de toda Randomlocke: Caramelo Infinito (datos del Carameloraro, bolsillo del Videomisor) y huevos.
constexpr const char* kBattlePockets = "a/2/2/8";
constexpr int kRareCandyItem = 50, kKeyPocket = 4, kPocketDonor = 621, kExtraEggs = 60, kEggFirstBox = 3, kEggHatchCycles = 20;
constexpr std::size_t kItemDescriptionBank = 63, kItemPluralBank = 482;
constexpr int kPersonalSize = 76, kAbilityAt = 24, kTmAt = 40, kHeldAt = 12;
constexpr int kStarterScript = 854, kStarterMessages = 169, kFirstStarterLabel = 37, kTypeNames = 398;
constexpr std::size_t kFacilityRecordSize = 16;
constexpr std::size_t kTrainerRecordSize = 20, kTrainerReward = 18;
constexpr std::array<std::size_t, 4> kFacilityMoves{2, 4, 6, 8};
// Cada fila contiene la entrega y los argumentos de nombre de los diálogos de Ciudad Engobe.
constexpr int kStarterOffsets[3][7] = {
    {0x58B, 0x590, 0x595, 0x7D0, 0xB6F, 0xEB0, 0x106F},
    {0x5C0, 0x5C5, 0x5CA, 0x7EE, 0xB33, 0xECE, 0x108D},
    {0x5E2, 0x5E7, 0x5EC, 0x7F9, 0xB51, 0xED9, 0x1098},
};
constexpr int kItemBallScript = 1240, kHiddenItemScript = 1241;
constexpr int kStruggle = 165, kWonderGuard = 25, kMetronome = 118;
constexpr int kOhkoMoves[] = {12, 32, 90, 329};  // Guillotina, Perforador, Fisura, Frío Polar: semilla del efecto
// Habilidades ligadas a formas o al motor de combate de una especie: no se reparten.
constexpr int kBannedAbilities[] = {59 /*Predicción*/, 121 /*Multitipo*/, 149 /*Ilusión*/, 161 /*Modo Daruma*/};
// Tiendas de MT y tiendas básicas (Poké Balls, Pociones…): no se tocan para no romper la economía.
constexpr int kProtectedShops[] = {0, 1, 2, 3, 4, 5, 7, 10, 12, 17, 24};
// Líderes, Alto Mando y campeón (índices de entrenador de B2/W2, primera y revancha/desafío).
constexpr int kBosses[] = {0x9c, 0x2fc, 0x9d, 0x2fd, 0x9a, 0x2fe, 0x99, 0x2ff, 0x9e, 0x300, 0x9b, 0x301, 0x9f, 0x302,
    0xa0, 0x303, 0x26, 0x304, 0x8f, 0x309, 0x28, 0x305, 0x91, 0x30a, 0x29, 0x307, 0x92, 0x30c, 0x27, 0x306, 0x90, 0x30b,
    0x155, 0x308, 0x218, 0x30d};
constexpr int kRivalBattles[] = {0xa1, 0xa6, 0x24c, 0x170, 0x17a, 0x2bd, 0x31a, 0x2ac, 0x2b5, 0x2b8};
// Clases de entrenador (generated/trainer_classes.txt de pokebw2): Alto Mando y campeón; líderes; importantes.
constexpr int kLeagueClasses[] = {78, 79, 80, 81, 193};
constexpr int kBossClasses[] = {78, 79, 80, 81, 112, 113, 114, 115, 116, 117, 118, 119, 193};
constexpr int kImportantClasses[] = {38, 40, 89, 100, 101, 145, 186, 189, 190, 191, 192, 195, 197, 235};
constexpr std::size_t kTrainerNames = 382, kTrainerClassNames = 383;
constexpr int kLeaders[] = {0x9c, 0x9d, 0x9a, 0x99, 0x9e, 0x9b, 0x9f, 0xa0};  // primer combate de cada gimnasio

bool contains(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
template <std::size_t N> bool among(const int (&a)[N], int x) { return std::find(std::begin(a), std::end(a), x) != std::end(a); }

bool load_narc(const NdsRom& rom, const char* path, Narc& out, std::string& error) {
    Bytes data;
    const auto id = rom.file_id(path);
    if (!id || !rom.read_file(*id, data) || !out.parse(data)) { error = std::string("No se pudo leer ") + path + "."; return false; }
    return true;
}

bool is_tm_item(int id) { return (id >= 328 && id <= 419) || (id >= 618 && id <= 620); }

// Objetos que se pueden repartir: sin objetos clave, exclusivos, MT/MO ni objetos del lanzador de combate.
bool allowed_item(int id) {
    if (id < 1 || id > 638) return false;
    const auto range = [id](int from, int n) { return id >= from && id < from + n; };
    if (range(428, 76) || range(505, 32) || range(621, 18) || range(113, 3) || range(120, 14) || range(592, 24)) return false;
    if (id == 574 || id == 578 || id == 579 || id == 616 || id == 617) return false;
    return !is_tm_item(id);
}




struct Data {
    Narc personal, learnsets, evolutions, moves, text, story, wild, trainers, mons, scripts, eggs, shops, starter_gfx, poke_gfx;
    std::array<Narc, kFacilityTeams.size()> facility_teams;
};

bool load_facilities(const NdsRom& rom, std::array<Narc, kFacilityTeams.size()>& facilities, std::string& error) {
    for (std::size_t i = 0; i < kFacilityTeams.size(); ++i) {
        const auto* path = kFacilityTeams[i];
        auto& facility = facilities[i];
        if (!load_narc(rom, path, facility, error)) return false;
        if (facility.files.empty() || std::any_of(facility.files.begin(), facility.files.end(),
                [](const auto& entry) { return entry.size() != kFacilityRecordSize; })) {
            error = std::string("Formato de equipos fijos no reconocido en ") + path + ".";
            return false;
        }
    }
    return true;
}

bool load_all(const NdsRom& rom, Data& d, std::string& error) {
    return load_narc(rom, kPersonal, d.personal, error) && load_narc(rom, kLearnsets, d.learnsets, error) &&
        load_narc(rom, kEvolutions, d.evolutions, error) && load_narc(rom, kMoves, d.moves, error) &&
        load_narc(rom, kText, d.text, error) && load_narc(rom, kStory, d.story, error) &&
        load_narc(rom, kWild, d.wild, error) && load_narc(rom, kTrainers, d.trainers, error) &&
        load_narc(rom, kTrainerMons, d.mons, error) && load_facilities(rom, d.facility_teams, error) &&
        load_narc(rom, kScripts, d.scripts, error) && load_narc(rom, kEggs, d.eggs, error) &&
        load_narc(rom, kShops, d.shops, error) && load_narc(rom, kStarterGfx, d.starter_gfx, error) &&
        load_narc(rom, kPokeGfx, d.poke_gfx, error);
}

// --- Pokémon estáticos y de regalo (scripts a/0/5/6) ---
// Comandos del intérprete de scripts de Gen V, localizados en las ROM españolas y con la misma forma en las dos
// ediciones: combate salvaje 0x174 (especie, nivel, opciones) y 0x297 (especie, nivel, forma); entrega 0x10C/0x10E
// (variable, especie, forma, nivel), 0x2EA (variable, especie, nivel) y huevo 0x10F (variable, especie); fósiles
// con setvar 0x28 sobre la variable 0x8023. Enlazados: grito 0xAB (especie, forma) y comprobación de equipo 0x114
// (especie, variable). Los comandos no están alineados: se reconocen por su forma completa.
constexpr int kFossilSpecies[] = {138, 140, 142, 345, 347, 408, 410, 564, 566};
constexpr int kOriginalSpecies = 649;
struct StaticEncounter {
    int file = 0, species = 0, form = 0;
    bool egg = false, fossil = false;
    std::vector<int> species_at, level_at, form_at;  // en el archivo `file`
};
std::vector<StaticEncounter> find_statics(const Data& d) {
    std::map<std::pair<int, std::pair<int, int>>, StaticEncounter> found;
    const auto var = [](unsigned v) { return v >= 0x8000 && v <= 0x80FF; };
    const auto species = [](unsigned v) { return v >= 1 && v <= kOriginalSpecies; };
    const auto level = [](unsigned v) { return v >= 5 && v <= 100; };
    for (std::size_t f = 0; f < d.scripts.files.size(); ++f) {
        const auto& s = d.scripts.files[f];
        const auto at = [&](std::size_t o) -> unsigned { return o + 2 <= s.size() ? u16(s, o) : 0xFFFFu; };
        for (std::size_t o = 0; o + 8 <= s.size(); ++o) {
            const unsigned op = at(o);
            int sp = 0, form = 0;
            int species_pos = -1, level_pos = -1, form_pos = -1;
            bool egg = false, fossil = false;
            if (op == 0x174 && species(at(o + 2)) &&
                ((level(at(o + 4)) && (var(at(o + 6)) || at(o + 6) <= 1 || at(o + 6) == 0x80)) ||
                 (var(at(o + 4)) && at(o + 6) == 0x400))) {
                sp = static_cast<int>(at(o + 2)); species_pos = static_cast<int>(o + 2);
                if (!var(at(o + 4))) level_pos = static_cast<int>(o + 4);
            } else if (op == 0x297 && species(at(o + 2)) && level(at(o + 4)) && at(o + 6) < 32) {
                sp = static_cast<int>(at(o + 2)); form = static_cast<int>(at(o + 6));
                species_pos = static_cast<int>(o + 2); level_pos = static_cast<int>(o + 4); form_pos = static_cast<int>(o + 6);
            } else if ((op == 0x10C || op == 0x10E) && o + 10 <= s.size() && var(at(o + 2)) && species(at(o + 4)) &&
                       at(o + 6) < 32 && level(at(o + 8))) {
                sp = static_cast<int>(at(o + 4)); species_pos = static_cast<int>(o + 4);
                form_pos = static_cast<int>(o + 6); level_pos = static_cast<int>(o + 8);
            } else if (op == 0x2EA && var(at(o + 2)) && species(at(o + 4)) && level(at(o + 6))) {
                sp = static_cast<int>(at(o + 4)); species_pos = static_cast<int>(o + 4); level_pos = static_cast<int>(o + 6);
            } else if (op == 0x10F && var(at(o + 2)) && species(at(o + 4))) {
                sp = static_cast<int>(at(o + 4)); species_pos = static_cast<int>(o + 4); egg = true;
            } else if (op == 0x28 && at(o + 2) == 0x8023 && among(kFossilSpecies, static_cast<int>(at(o + 4)))) {
                sp = static_cast<int>(at(o + 4)); species_pos = static_cast<int>(o + 4); fossil = true;
            } else {
                continue;
            }
            // Un encuentro por especie y forma de combate en cada script (Deerling regala sus cuatro estaciones).
            auto& e = found[{static_cast<int>(f), {sp, op == 0x297 ? form : 0}}];
            e.file = static_cast<int>(f); e.species = sp; e.form = op == 0x297 ? form : 0;
            e.egg |= egg; e.fossil |= fossil;
            e.species_at.push_back(species_pos);
            if (level_pos >= 0) e.level_at.push_back(level_pos);
            if (form_pos >= 0) e.form_at.push_back(form_pos);
        }
    }
    std::vector<StaticEncounter> out;
    for (auto& [key, e] : found) out.push_back(std::move(e));
    return out;
}

std::vector<std::string> names(const Data& d, int file) {
    return file < static_cast<int>(d.text.files.size()) ? decode_gen5_text(d.text.files[file]) : std::vector<std::string>{};
}

bool starters_verified(const Data& d, int (&found)[3]) {
    if (kStarterScript >= static_cast<int>(d.scripts.files.size())) return false;
    const auto& s = d.scripts.files[kStarterScript];
    for (int i = 0; i < 3; ++i) {
        found[i] = 0;
        for (int at : kStarterOffsets[i]) {
            if (at + 2 > static_cast<int>(s.size())) return false;
            const int v = u16(s, at);
            if (found[i] && v != found[i]) return false;
            found[i] = v;
        }
        if (found[i] < 1 || found[i] > 649) return false;
    }
    return true;
}

using TextChars = std::vector<std::uint16_t>;

TextChars plain_label(TextChars label) {
    const auto end = std::find(label.begin(), label.end(), 0xFFFF);
    if (end == label.end() || std::any_of(label.begin(), end, [](auto c) { return c < 0x20 || c >= 0xF000; })) return {};
    label.erase(end, label.end());
    return label;
}

// El selector rellena la variable de especie desde su propia tabla vanilla. Usamos etiquetas
// localizadas de la ROM en dos líneas centradas y mantenemos este banco en su dirección original.
bool starter_labels(const Data& data, const int (&selected)[3], Bytes* result = nullptr) {
    if (data.story.files.size() <= kStarterMessages || data.text.files.size() <= kTypeNames) return false;
    const auto& original_bank = data.story.files[kStarterMessages];
    if (original_bank.size() < 16 || u16(original_bank, 0) != 1) return false;
    auto labels = decode_gen5_raw(original_bank);
    if (labels.size() <= kFirstStarterLabel) return false;
    const auto names = decode_gen5_raw(data.text.files[kSpeciesNames]);
    const auto types = decode_gen5_raw(data.text.files[kTypeNames]);
    const TextChars species_variable{0xF000, 0x0101, 1, 1};
    const TextChars center{0xF000, 0xBD02, 0};
    for (int i = 0; i < 3; ++i) {
        const auto id = static_cast<std::size_t>(selected[i]);
        if (id >= data.personal.files.size() || id >= names.size() || data.personal.files[id].size() < kPersonalSize) return false;
        const auto type_id = data.personal.files[id][6];
        // Hada (18) no tiene nombre en el banco de tipos del juego.
        const bool fairy = type_id == kGen5FairyType && type_id >= types.size();
        if (type_id >= types.size() && !fairy) return false;
        const auto name = plain_label(names[id]);
        const auto type = plain_label(fairy ? to_gen5_chars("HADA") : types[type_id]);
        auto& label = labels[kFirstStarterLabel - i];
        if (name.empty() || type.empty() ||
            std::search(label.begin(), label.end(), species_variable.begin(), species_variable.end()) == label.end()) return false;
        label = center;
        label.insert(label.end(), name.begin(), name.end());
        label.push_back(0xFFFE);
        label.insert(label.end(), center.begin(), center.end());
        label.insert(label.end(), type.begin(), type.end());
        label.push_back(0xFFFF);
    }
    auto encoded = encode_gen5_raw(labels, original_bank);
    if (encoded.size() > original_bank.size()) return false;
    if (result) {
        encoded.resize(original_bank.size());
        *result = std::move(encoded);
    }
    return true;
}

struct ItemRef { int file, at; };
std::vector<ItemRef> field_items(const Data& d) {
    std::vector<ItemRef> out;
    for (const auto& [file, command, var] : {std::tuple{kItemBallScript, 0x28, 0x800C}, std::tuple{kHiddenItemScript, 0x2A, 0x8000}}) {
        if (file >= static_cast<int>(d.scripts.files.size())) continue;
        const auto& s = d.scripts.files[file];
        for (std::size_t at = 0; at + 4 <= s.size(); at += 4) {
            if (u16(s, at) == 0xFD13) break;
            const std::size_t target = at + 4 + static_cast<std::size_t>(static_cast<std::int32_t>(u32(s, at)));
            if (target + 8 > s.size()) break;
            if (u16(s, target + 2) == command && u16(s, target + 4) == var) out.push_back({file, static_cast<int>(target + 6)});
        }
    }
    return out;
}

// Native gifts place the object and quantity in the event VM work slots 0 and 1.
// Match the surrounding instructions so unrelated constants and dynamic awards stay intact.
std::vector<ItemRef> gift_items(const Data& d) {
    std::vector<ItemRef> out;
    for (std::size_t file = 0; file < d.scripts.files.size(); ++file) {
        const auto& s = d.scripts.files[file];
        for (std::size_t call = 20; call + 12 <= s.size(); ++call) {
            if (s[call] != 0x1c || s[call + 1] != 0) continue;
            const auto routine = u16(s, call + 2);
            const auto set = [&](std::size_t at, unsigned var) {
                return u16(s, at) == 0x2a && u16(s, at + 2) == var;
            };
            std::size_t item;
            if (routine == 2800) {
                // Flag, three message indices and message bank follow the first two arguments.
                if (call < 68 || call + 32 > s.size() ||
                    u16(s, call - 4) != 0xcc || u16(s, call - 2) != 0x8006) continue;
                bool frame = true;
                for (unsigned i = 0; i < 7; ++i) {
                    const auto push = call - 68 + i * 4;
                    const auto pop = call + 4 + i * 4;
                    frame &= u16(s, push) == 9 && u16(s, push + 2) == 0x8000 + i &&
                             u16(s, pop) == 10 && u16(s, pop + 2) == 0x8006 - i;
                }
                for (unsigned i = 0; i < 6; ++i) frame &= set(call - 40 + i * 6, 0x8000 + i);
                if (!frame) continue;
                item = call - 36;
            } else {
                if (routine != 2801 && routine != 2802 && routine != 2805 &&
                    routine != 2806 && routine != 2807 && routine != 2814) continue;
                if (u16(s, call - 20) != 9 || u16(s, call - 18) != 0x8000 ||
                    u16(s, call - 16) != 9 || u16(s, call - 14) != 0x8001 ||
                    !set(call - 12, 0x8000) || !set(call - 6, 0x8001) ||
                    u16(s, call + 4) != 10 || u16(s, call + 6) != 0x8001 ||
                    u16(s, call + 8) != 10 || u16(s, call + 10) != 0x8000) continue;
                item = call - 8;
            }
            const auto id = u16(s, item);
            if (id > 0 && id < 1024) out.push_back({static_cast<int>(file), static_cast<int>(item)});
        }
    }
    return out;
}

// Follow-up lines that explicitly explain the original reward in the Spanish ROMs.
void gift_dialogue(Data& d, std::set<std::size_t>& story, int file, int item) {
    struct Dialogue { int script, item; std::size_t bank, message; std::string_view expected; };
    static constexpr Dialogue explanations[] = {
        {126, 399, 73, 4, "Voltiocambio"},
        {242, 409, 140, 17, "Cola Dragón"},
        {676, 231, 550, 1, "Huevo Suerte"},
        {676, 231, 550, 5, "Huevo Suerte"},
        {946, 382, 190, 4, "Escaldar"},
        {976, 403, 36, 4, "Estoicismo"},
        {978, 410, 171, 9, "Avivar"},
        {1004, 336, 182, 5, "Cargatóxica"},
    };
    for (const auto& line : explanations) {
        if (line.script != file || line.item != item || line.bank >= d.story.files.size()) continue;
        auto& bank = d.story.files[line.bank];
        const auto text = decode_gen5_text(bank);
        if (line.message >= text.size() || text[line.message].find(line.expected) == std::string::npos) continue;
        auto raw = decode_gen5_raw(bank);
        if (item == 231) {
            // Keep the professor's closing directions after the two pages about the item.
            const TextChars page{0xF000, 0xBE01, 0, 0xFFFE};
            const auto& original = raw[line.message];
            const auto first = std::search(original.begin(), original.end(), page.begin(), page.end());
            if (first == original.end()) continue;
            const auto next = std::search(first + page.size(), original.end(), page.begin(), page.end());
            if (next == original.end()) continue;
            auto intro = to_gen5_chars("Prof.ª Encina: En la Bolsa puedes\nconsultar para qué sirve.");
            intro.pop_back();
            intro.insert(intro.end(), next, original.end());
            raw[line.message] = std::move(intro);
        } else {
            raw[line.message] = to_gen5_chars("Consulta en la Bolsa qué\nmovimiento enseña esta MT.");
        }
        auto updated = encode_gen5_raw(raw, bank);
        if (updated.size() > bank.size()) continue;
        updated.resize(bank.size());
        bank = std::move(updated);
        story.insert(line.bank);
    }
}

// El paquete de la expansión guarda Tormenta de Diamantes (632) cortada a 16 caracteres. Se usa el nombre que dan los
// propios juegos en español, «Torm. Diamantes», en el nombre, las mayúsculas y los tres mensajes de uso. El texto
// nuevo es más corto, así que cada banco conserva su tamaño. Devuelve los bancos cambiados.
std::set<std::size_t> restore_truncated_move_names(Narc& text) {
    struct Fix { std::size_t bank; const char* from; const char* to; };
    constexpr Fix fixes[] = {
        {kMoveNames, "Tormenta de Diam", "Torm. Diamantes"},
        {488, "TORMENTA DE DIAM", "TORM. DIAMANTES"},
        {16, "Tormenta de Diam!", "Torm. Diamantes!"},
    };
    std::set<std::size_t> changed;
    for (const auto& fix : fixes) {
        if (fix.bank >= text.files.size()) continue;
        auto& bank = text.files[fix.bank];
        auto raw = decode_gen5_raw(bank);
        auto from = to_gen5_chars(fix.from), to = to_gen5_chars(fix.to);
        from.pop_back();
        to.pop_back();
        bool any = false;
        for (auto& message : raw) {
            const auto at = std::search(message.begin(), message.end(), from.begin(), from.end());
            // Solo el texto recortado: «Tormenta de Diamantes» completo no se toca.
            if (at == message.end() || (at + from.size() != message.end() && *(at + from.size()) != 0xFFFF &&
                                        fix.bank != 16)) continue;
            const auto pos = at - message.begin();
            message.erase(at, at + static_cast<std::ptrdiff_t>(from.size()));
            message.insert(message.begin() + pos, to.begin(), to.end());
            any = true;
        }
        if (!any) continue;
        auto updated = encode_gen5_raw(raw, bank);
        if (updated.size() > bank.size()) continue;
        updated.resize(bank.size());
        bank = std::move(updated);
        changed.insert(fix.bank);
    }
    return changed;
}

bool original_item_data(const NdsRom& rom, Narc& items) {
    const auto id = rom.file_id(kItemData);
    Bytes bytes;
    return id && rom.read_original_file(*id, bytes) && items.parse(bytes);
}

bool ordinary_item(const Narc& items, int id) {
    if (id < 1 || static_cast<std::size_t>(id) >= items.files.size()) return false;
    const auto& item = items.files[id];
    if (item.size() < 10) return false;
    const auto traits = u16(item, 8);
    const auto pocket = (traits >> 7) & 15;
    // Pocket 2 contains both MT and MO, and is handled separately.
    return pocket <= 3 && pocket != 2 && !(traits & 0x20);
}

}  // namespace

bool load_gen5_catalog(const NdsRom& rom, Gen5Catalog& c, std::string& error) {
    c = {};
    c.game_code = rom.game_code();
    if (c.game_code.size() != 4 || (c.game_code.compare(0, 3, "IRE") && c.game_code.compare(0, 3, "IRD"))) {
        error = "El randomizador de esta familia solo admite Blanco 2 y Negro 2.";
        return false;
    }
    Data d;
    if (!load_all(rom, d, error)) return false;
    // Especies base: las entradas anteriores a la primera forma alternativa que declaran los datos.
    int first_form = static_cast<int>(d.personal.files.size());
    for (std::size_t i = 1; i < d.personal.files.size(); ++i) {
        const auto& p = d.personal.files[i];
        if (p.size() < kPersonalSize) continue;
        if (p[kPersonalFormCount] > 1 && u16(p, kPersonalFormFile) > 0) first_form = std::min<int>(first_form, u16(p, kPersonalFormFile));
    }
    // Tras la última especie real puede haber entradas vacías antes de las formas: se cuentan solo las
    // consecutivas con estadísticas.
    c.base_species = 0;
    while (c.base_species + 1 < first_form) {
        const auto& p = d.personal.files[static_cast<std::size_t>(c.base_species + 1)];
        int sum = 0;
        for (int k = 0; k < 6 && k < static_cast<int>(p.size()); ++k) sum += p[static_cast<std::size_t>(k)];
        // Toda especie real tiene habilidad; las entradas de huevo y de atrezo del PWT que siguen no.
        if (p.size() < kPersonalSize || sum == 0 || p[kAbilityAt] == 0) break;
        ++c.base_species;
    }
    if (c.base_species < 1 || c.base_species >= static_cast<int>(d.personal.files.size())) { error = "Datos de especies incoherentes."; return false; }
    const auto species_names = names(d, kSpeciesNames);
    std::map<int, int> parent;
    std::map<int, bool> evolves;
    // Especies de la expansión (índices internos desde kExpansionFirstIndex, número nacional desde 650): solo
    // existen si el parche de la expansión está superpuesto a la ROM.
    const auto national_of = [](int id) { return id >= kExpansionFirstIndex ? id - kExpansionFirstIndex + kExpansionFirstNational : id; };
    std::vector<int> ids;
    for (int i = 1; i <= c.base_species; ++i) ids.push_back(i);
    for (int i = kExpansionFirstIndex; i < static_cast<int>(d.personal.files.size()) && i < static_cast<int>(d.evolutions.files.size()); ++i) {
        // Las filas de formas añadidas después del catálogo nacional no son especies elegibles.
        if (!generation_of(national_of(i))) break;
        const auto& p = d.personal.files[static_cast<std::size_t>(i)];
        int sum = 0;
        for (int k = 0; k < 6 && k < static_cast<int>(p.size()); ++k) sum += p[static_cast<std::size_t>(k)];
        if (p.size() >= kPersonalSize && sum > 0 && p[kAbilityAt]) ids.push_back(i);
    }
    const std::set<int> known(ids.begin(), ids.end());
    std::set<int> form_rows;
    for (int species : ids) {
        const auto& base = d.personal.files[static_cast<std::size_t>(species)];
        const int first = u16(base, kPersonalFormFile), count = base[kPersonalFormCount];
        // Los originales con formFile 0 comparten la fila de la especie.
        if (!first || count <= 1) continue;
        const int max_forms = species == kAlcremieIndex ? kAlcremieFormCount : kMaxStoredForms;
        if (count > max_forms || first + count - 2 >= static_cast<int>(d.personal.files.size())) {
            error = "Tabla de formas fuera de rango para la especie " + std::to_string(species) + ".";
            return false;
        }
        for (int form = 1; form < count; ++form) {
            const int row = first + form - 1;
            if (known.count(row) || !form_rows.insert(row).second || d.personal.files[row].size() != kPersonalSize ||
                row >= static_cast<int>(d.learnsets.files.size()) || row >= static_cast<int>(d.evolutions.files.size())) {
                error = "Datos personales de forma incoherentes para la especie " + std::to_string(species) + ".";
                return false;
            }
            c.forms.push_back({species, form, row});
        }
    }
    std::sort(c.forms.begin(), c.forms.end(),
        [](const Gen5FormEntry& a, const Gen5FormEntry& b) { return a.personal < b.personal; });
    for (int i : ids) {
        const auto& e = d.evolutions.files[static_cast<std::size_t>(i)];
        for (int k = 0; k < 7 && k * 6 + 6 <= static_cast<int>(e.size()); ++k) {
            const int method = u16(e, k * 6), target = u16(e, k * 6 + 4);
            if (method && known.count(target)) { parent.emplace(target, i); evolves[i] = true; }
        }
    }
    for (int i : ids) {
        const auto& p = d.personal.files[static_cast<std::size_t>(i)];
        const int national = national_of(i);
        SpeciesEntry s;
        s.id = i;
        s.generation = generation_of(national);
        for (int k = 0; k < 6; ++k) s.bst += p[k];
        s.types[0] = p[6];
        s.types[1] = p[7];
        s.legendary = is_legendary(national);
        s.mythical = is_mythical(national);
        s.ultra = is_ultra_beast(national);
        s.evolves = evolves[i];
        int root = i, stage = 0;
        while (parent.count(root) && stage < 4) { root = parent[root]; ++stage; }
        s.family = root;
        s.stage = stage;
        s.name = i < static_cast<int>(species_names.size()) ? species_names[i] : "#" + std::to_string(i);
        c.species.push_back(std::move(s));
    }
    const auto move_names = names(d, kMoveNames);
    std::set<int> ohko_effects;
    for (int id : kOhkoMoves)
        if (id < static_cast<int>(d.moves.files.size()) && d.moves.files[id].size() >= 18) ohko_effects.insert(u16(d.moves.files[id], 16));
    for (std::size_t i = 1; i < d.moves.files.size(); ++i) {
        const auto& m = d.moves.files[i];
        if (m.size() < 18) continue;
        // Huecos 560–600 (animaciones de estados) y rellenos de la expansión: no son movimientos.
        if (i >= 560 && (i < static_cast<std::size_t>(kExpansionFirstMoveIndex) || i >= move_names.size() || move_names[i].empty() || move_names[i] == "-")) continue;
        MoveEntry e;
        e.id = static_cast<int>(i);
        e.type = m[0];
        e.category = m[2];
        e.power = m[3];
        e.accuracy = m[4];
        e.effect = u16(m, 16);
        e.ohko = ohko_effects.count(e.effect) || among(kOhkoMoves, e.id);
        e.name = i < move_names.size() ? move_names[i] : "#" + std::to_string(i);
        if (e.ohko) c.ohko_moves.push_back(e.id);
        c.moves.push_back(std::move(e));
    }
    const auto ability_names = names(d, kAbilityNames);
    for (std::size_t i = 1; i < ability_names.size(); ++i)
        if (!ability_names[i].empty() && ability_names[i] != "-" && ability_names[i] != "---") c.abilities.push_back({static_cast<int>(i), ability_names[i]});
    // Huella del contenido: los NARC que lee o escribe el randomizador.
    std::string all;
    for (const Narc* n : {&d.personal, &d.learnsets, &d.evolutions, &d.moves, &d.wild, &d.trainers, &d.mons,
                          &d.eggs, &d.shops}) {
        const auto b = n->build();
        all += sha256_hex(b.data(), b.size());
    }
    if (static_cast<std::size_t>(kStarterScript) < d.scripts.files.size()) {
        const auto& script = d.scripts.files[kStarterScript];
        all += sha256_hex(script.data(), script.size());
    }
    if (d.story.files.size() > kStarterMessages) {
        const auto& labels = d.story.files[kStarterMessages];
        all += sha256_hex(labels.data(), labels.size());
    }
    for (const auto& teams : d.facility_teams) {
        const auto b = teams.build();
        all += sha256_hex(b.data(), b.size());
    }
    c.hash = sha256_hex(all).substr(0, 16);
    for (const auto& f : fields) c.supported.insert(f.option);
    // Estáticos e intercambios: solo si sus datos tienen la forma esperada en esta ROM.
    if (find_statics(d).size() < kMinStatics) {
        for (O o : {O::Statics, O::StaticLimitLegendaries, O::Static600, O::StaticLevels}) c.supported.erase(o);
        c.notes.push_back("Estáticos: los scripts no tienen la forma esperada; se mantienen los originales.");
    }
    {
        Narc trades;
        std::string ignored;
        if (!load_narc(rom, kTrades, trades, ignored) || trades.files.size() != kTradeCount ||
            std::any_of(trades.files.begin(), trades.files.end(), [](const Bytes& f) { return f.size() != kTradeSize; })) {
            for (O o : {O::Trades, O::TradeNicknames, O::TradeOts, O::TradeIvs, O::TradeItems, O::WonderTrades}) c.supported.erase(o);
            c.notes.push_back("Intercambios: la tabla no tiene la forma esperada; se mantienen los originales.");
        }
    }
    // Tablas del código (lista de MT en el ARM9, tutores en el overlay 36, Recogida en el 166): solo si están donde
    // y como se esperan en esta ROM.
    const auto tables = code::find_tables(rom);
    if (!tables.tm_address) {
        for (O o : {O::TmMoves, O::TmKeepField, O::TmGoodDamaging, O::TmNoGameBreaking}) c.supported.erase(o);
        c.notes.push_back("MT: no se encontró su lista en el código; se mantienen los movimientos originales.");
    }
    if (!tables.tutor_at) {
        for (O o : {O::Tutors, O::TutorKeepField, O::TutorGoodDamaging, O::TutorNoGameBreaking}) c.supported.erase(o);
        c.notes.push_back("Tutores: no se encontró su tabla; se mantienen los movimientos originales.");
    }
    if (!tables.pickup_at) {
        for (O o : {O::Pickup, O::PickupBanBad}) c.supported.erase(o);
        c.notes.push_back("Recogida: no se encontró su tabla; se mantienen los objetos originales.");
    }
    // Opciones de ZX que cambian el código del juego, y «Equilibrar precios», que queda fuera a propósito.
    for (O o : {O::ShopBalancePrices, O::FastestText, O::UpdateTypeChart, O::NationalDex, O::RunningShoes,
                O::ChallengeMode, O::NoLowHpMusic})
        c.supported.erase(o);
    // «Uniforme, historia principal» necesita saber qué combates son del postgame.
    c.unsupported_values[O::TrainerDifficulty] = {5};
    if (c.game_code != "IRDS" && c.game_code != "IRES") {
        c.supported.erase(O::Gifts);
        // El sorteo en el momento es un gancho del runtime en el overlay 36 de las ediciones españolas.
        c.supported.erase(O::WildDynamic);
        // Los ganchos de los intercambios y sus diálogos son de las ediciones españolas.
        c.supported.erase(O::WonderTrades);
    }
    if (!c.supported.count(O::WonderTrades)) c.supported.erase(O::WonderTradePcBoxes);
    c.notes.push_back("Level Caps: solo modo informativo; el bloqueo de EXP y el modo estricto no están implementados.");
    c.notes.push_back("Nuzlocke: solo modo manual; el launcher no aplica las reglas.");
    int found[3];
    if (!starters_verified(d, found) || !starter_labels(d, found)) {
        c.supported.erase(O::Starter);
        c.supported.erase(O::StarterPower);
        c.supported.erase(O::StarterStage);
        c.notes.push_back("Iniciales: el script o los textos del selector no coinciden con esta ROM; se mantienen los originales.");
    }
    return true;
}

namespace {

struct Pools {
    std::vector<const SpeciesEntry*> species;
    std::vector<const MoveEntry*> moves;
    std::vector<int> abilities, items;
};

const SpeciesEntry* find_species(const Gen5Catalog& c, int id) {
    const auto found = std::lower_bound(c.species.begin(), c.species.end(), id,
        [](const SpeciesEntry& entry, int number) { return entry.id < number; });
    return found != c.species.end() && found->id == id ? &*found : nullptr;
}

// La forma se identifica por la especie y el número almacenados, no por
// la fila que hoy ocupa en el NARC. Cada categoría conserva su propio flujo.
std::optional<Rng> form_rng(const Gen5Catalog& c, int row, const RandomConfig& cfg, std::string_view stream) {
    if (!cfg.expansion) return std::nullopt;
    const auto found = std::lower_bound(c.forms.begin(), c.forms.end(), row,
        [](const Gen5FormEntry& entry, int index) { return entry.personal < index; });
    if (found == c.forms.end() || found->personal != row) return std::nullopt;
    const std::string key = std::string(stream) + "/form/" + std::to_string(found->species) + "/" + std::to_string(found->form);
    return Rng(cfg.seed, key);
}

// Especie con BST parecido (±10 %, ampliando de 5 en 5 %) entre las candidatas.
int pick_similar(Rng& rng, const std::vector<const SpeciesEntry*>& pool, int bst, double min_ratio = 0.9, double max_ratio = 1.1) {
    for (int widen = 0; widen < 20; ++widen) {
        const double lo = bst * (min_ratio - widen * 0.05), hi = bst * (max_ratio + widen * 0.05);
        std::vector<int> c;
        for (auto* s : pool) if (s->bst >= lo && s->bst <= hi) c.push_back(s->id);
        if (c.size() >= 3 || (widen > 6 && !c.empty())) return rng.pick(c);
    }
    return pool[rng.below(static_cast<std::uint32_t>(pool.size()))]->id;
}

bool within_progression(const SpeciesEntry& species, const SpeciesEntry& original, double max_ratio) {
    return species.stage <= original.stage && species.bst <= original.bst * max_ratio;
}

// Especies de las concentraciones (overlay 36, SWARM_DATA de las dos ediciones): no están en a/1/2/7.
constexpr int kSwarmSpecies[] = {22, 79, 83, 84, 97, 122, 162, 166, 168, 177, 185, 187, 195, 204, 277, 284, 311, 312,
                                 313, 314, 317, 332, 450};

// ---- Dificultad por medallas (wl-rand-gen5-12) ----
// Nivel máximo del equipo de cada líder de gimnasio, en orden de gimnasio, según los datos originales de la ROM.
std::array<int, 8> leader_caps(const Narc& trainers, const Narc& mons) {
    std::array<int, 8> caps{};
    for (std::size_t i = 0; i < caps.size(); ++i) {
        const auto t = static_cast<std::size_t>(kLeaders[i]);
        if (t >= trainers.files.size() || t >= mons.files.size()) continue;
        const auto& tr = trainers.files[t];
        const auto& raw = mons.files[t];
        if (tr.size() < kTrainerRecordSize) continue;
        const std::size_t stride = 8 + (tr[0] & 2 ? 2 : 0) + (tr[0] & 1 ? 8 : 0);
        for (std::size_t k = 0; k < tr[3] && (k + 1) * stride <= raw.size(); ++k)
            caps[i] = std::max(caps[i], static_cast<int>(u16(raw, k * stride + 2)));
    }
    return caps;
}

// Medallas que el jugador suele tener al encontrar algo de este nivel: los huecos justo por debajo del nivel de un
// líder (dos niveles) ya son de la zona que viene tras ganarle.
int badges_at(const std::array<int, 8>& caps, int level) {
    int badges = 0;
    for (int cap : caps) if (cap > 0 && level >= cap - 2) ++badges;
    return badges;
}

// Tramos de dificultad: 0 = hasta la 2.ª medalla, 1 = 3.ª–4.ª, 2 = 5.ª–6.ª, 3 = 7.ª en adelante.
int badge_bucket(int badges) { return badges <= 2 ? 0 : badges <= 4 ? 1 : badges <= 6 ? 2 : 3; }
// Potencia mínima de referencia por tramo: en un hueco tardío cuyo original es un Pokémon débil, la sustituta
// se parece a lo que se espera en esa parte de la aventura, no al original.
constexpr int kBadgeBstFloor[4] = {0, 340, 400, 440};
// Porcentaje de primeras etapas (que evolucionan) que se permiten por tramo.
constexpr int kBadgeFirstPercent[4] = {100, 25, 12, 4};

bool is_first_stage(const SpeciesEntry& s) { return s.evolves && s.stage == 0; }
// Desde la 5.ª medalla: 15 % segundas etapas (las que aún evolucionan), 75 % última etapa de su línea y 10 % especies sin
// evolución (singulares, legendarios…) que no pasen de 600 de BST. No salen primeras etapas.
constexpr int kLateMiddlePercent = 15, kLateFinalPercent = 75, kLateSinglePercent = 10;
// Los salvajes de toda la ROM suben un 15 % de nivel con la dificultad por medallas (después de decidir el tramo de cada hueco).
constexpr int kWildLevelPercent = 115;
constexpr int kLateWildMinLevel = 38;
// Hasta el último líder los salvajes suben un 90 % de lo que suben los entrenadores (v17), para no pasarse de nivel.
constexpr int kWildTrainerZonePercent = 90;
constexpr int kLateSingleBst = 600;
bool is_middle_stage(const SpeciesEntry& s) { return s.evolves && s.stage >= 1; }
bool is_final_stage(const SpeciesEntry& s) { return !s.evolves && s.stage >= 1; }
bool is_single_stage(const SpeciesEntry& s) { return !s.evolves && s.stage == 0 && s.bst <= kLateSingleBst; }
// ¿Cabe la especie en el tramo? Hasta la 2.ª medalla solo primeras etapas (o especies sin evolución y flojas); hasta la
// 4.ª, como mucho segundas etapas; después, cualquiera.
bool badge_allows(const SpeciesEntry& s, int bucket) {
    if (bucket == 0) return is_first_stage(s) || (!s.evolves && s.stage == 0 && s.bst <= 430);
    if (bucket == 1) return s.stage <= 1 && (s.evolves || s.stage == 1 || s.bst <= 520);
    return is_middle_stage(s) || is_final_stage(s) || is_single_stage(s);
}

std::vector<const SpeciesEntry*> badge_candidates(Rng& rng, const std::vector<const SpeciesEntry*>& pool, int bucket) {
    if (bucket >= 2) {
        std::vector<const SpeciesEntry*> middle, final_stage, single;
        for (const auto* s : pool) {
            if (is_middle_stage(*s)) middle.push_back(s);
            else if (is_final_stage(*s)) final_stage.push_back(s);
            else if (is_single_stage(*s)) single.push_back(s);
        }
        const auto roll = static_cast<int>(rng.below(100));
        std::vector<const SpeciesEntry*>* order[3] = {&middle, &final_stage, &single};
        int chosen = roll < kLateMiddlePercent ? 0 : roll < kLateMiddlePercent + kLateFinalPercent ? 1 : 2;
        if (order[chosen]->empty()) chosen = !final_stage.empty() ? 1 : !middle.empty() ? 0 : 2;
        if (order[chosen]->empty()) return pool;
        return *order[chosen];
    }
    std::vector<const SpeciesEntry*> first, rest;
    for (const auto* s : pool) {
        if (!badge_allows(*s, bucket)) continue;
        (bucket > 0 && is_first_stage(*s) ? first : rest).push_back(s);
    }
    if (first.empty() && rest.empty()) return pool;
    if (first.empty()) return rest;
    if (rest.empty() || bucket == 0) { first.insert(first.end(), rest.begin(), rest.end()); return first; }
    return rng.chance(static_cast<std::uint32_t>(kBadgeFirstPercent[bucket]), 100) ? first : rest;
}

int pick_badge_species(Rng& rng, const std::vector<const SpeciesEntry*>& pool, const SpeciesEntry& original, int bucket,
                       bool similar) {
    const auto staged = badge_candidates(rng, pool, bucket);
    const int target = std::max(original.bst, kBadgeBstFloor[bucket]);
    return pick_similar(rng, staged, target, similar ? 0.9 : 0.8, similar ? 1.15 : 1.3);
}

// ---- Objetos de los jefes (dificultad por medallas) ----
// Se eligen al final, con la especie, sus estadísticas y los movimientos que ya lleva: un atacante veloz con cuatro
// ataques recibe un objeto de elección o una Vidasfera, uno frágil y rápido una Banda Focus, uno robusto Restos, y un
// Pokémon sin evolucionar y resistente un Mineral Evolutivo. El objeto de tipo sale del mejor ataque del Pokémon.
struct BossMove { int type = 0, category = 0, power = 0; };
// Objeto que potencia cada tipo y gema del mismo tipo. Orden de tipos de Gen V (sin «???»): Normal, Lucha, Volador,
// Veneno, Tierra, Roca, Bicho, Fantasma, Acero, Fuego, Agua, Planta, Eléctrico, Psíquico, Hielo, Dragón, Siniestro.
constexpr int kTypeItem[17] = {251, 241, 244, 245, 237, 238, 222, 247, 233, 249, 243, 239, 242, 248, 246, 250, 240};
constexpr int kTypeGem[17] = {564, 553, 556, 554, 555, 559, 558, 560, 563, 548, 549, 551, 550, 557, 552, 561, 562};

int choose_boss_item(Rng& rng, const Bytes& p, bool evolves, const std::array<BossMove, 4>& moves, int count, int tier,
                     bool ace, std::set<int>& used, int& choices) {
    constexpr int kOran = 155, kLum = 157, kSitrus = 158, kLeftovers = 234, kLifeOrb = 270,
                  kChoiceBand = 220, kChoiceScarf = 287, kChoiceSpecs = 297, kFocusSash = 275, kExpertBelt = 268,
                  kMuscleBand = 266, kWiseGlasses = 267, kEviolite = 538, kRockyHelmet = 540, kShellBell = 253,
                  kBlackSludge = 281;
    const int hp = p[0], atk = p[1], def = p[2], spe = p[3], spa = p[4], spd = p[5], t0 = p[6], t1 = p[7];
    int physical = 0, special = 0, status = 0, best_type = -1;
    double best_score = 0;
    for (int i = 0; i < count; ++i) {
        const auto& m = moves[static_cast<std::size_t>(i)];
        if (m.category == 0 || m.power == 0) { ++status; continue; }
        (m.category == 1 ? physical : special)++;
        const double score = (m.power == 1 ? 60.0 : m.power) * (m.type == t0 || m.type == t1 ? 1.5 : 1.0);
        if (score > best_score) { best_score = score; best_type = m.type; }
    }
    const bool phys = physical > special || (physical == special && atk >= spa);
    const int offense = phys ? atk : spa, bulk = hp + def + spd;
    const bool bulky = bulk >= 260, frail = bulk <= 200;
    std::vector<std::pair<int, double>> options;
    const auto add = [&](int item, double weight) {
        if (item > 0 && weight > 0 && !used.count(item)) options.emplace_back(item, weight);
    };
    const bool boost = best_type >= 0 && best_type < 17;
    if (boost) add(kTypeItem[best_type], 3);
    if (tier == 0) { add(kOran, 3); add(kSitrus, 1); }
    if (tier >= 1) {
        add(kSitrus, bulky ? 3 : 2);
        add(kLum, 1.5);
        if (boost) add(kTypeGem[best_type], 2);
        if (offense >= 80) add(kExpertBelt, 1);
        if (phys && offense >= 70) add(kMuscleBand, 2);
        if (!phys && offense >= 70) add(kWiseGlasses, 2);
        if (offense >= 90) add(kShellBell, 0.8);
    }
    if (tier >= 2) {
        add(kLeftovers, (bulky ? 3 : 1) + (status ? 1 : 0));
        add(kLifeOrb, offense >= 95 && status <= 1 ? 3 : offense >= 80 ? 1.5 : 0);
        if (count == 4 && status == 0 && choices < 2) {
            add(phys ? kChoiceBand : kChoiceSpecs, offense >= 80 ? 3 : 1);
            if (spe >= 95) add(kChoiceScarf, 2.5);
        }
        if (frail && spe >= 80) add(kFocusSash, 3);
        if (evolves && bulk >= 200) add(kEviolite, 4);
        if (phys && def >= 100 && offense < 100) add(kRockyHelmet, 1.5);
        if ((t0 == 3 || t1 == 3) && bulky) add(kBlackSludge, 3);
    }
    if (ace)
        for (auto& [item, weight] : options)
            if (item == kLifeOrb || item == kChoiceBand || item == kChoiceSpecs || item == kChoiceScarf) weight *= 1.5;
    if (options.empty()) { add(kSitrus, 1); add(kOran, 1); add(kLum, 1); }
    if (options.empty()) return 0;
    double total = 0;
    for (const auto& o : options) total += o.second;
    double roll = rng.below(100000) / 100000.0 * total;
    int chosen = options.back().first;
    for (const auto& [item, weight] : options) {
        if (roll < weight) { chosen = item; break; }
        roll -= weight;
    }
    used.insert(chosen);
    if (chosen == kChoiceBand || chosen == kChoiceSpecs || chosen == kChoiceScarf) ++choices;
    return chosen;
}

// Megapiedras de la expansión (fila de objetos.bin: tipo 0x50, forma mega en +1, especie en +2): especie -> objeto.
std::map<int, int> expansion_mega_stones(const Bytes& table, bool legacy_story_items) {
    std::map<int, int> stones;
    if (legacy_story_items || table.size() != 16 + 1024 * 8 || table[4] < 3) return stones;
    for (int id = 0; id < 1024; ++id) {
        const std::size_t e = 16 + 8 * static_cast<std::size_t>(id);
        if (table[e] == 0x50 && table[e + 1] != 0) stones.emplace(static_cast<int>(u16(table, e + 2)), id);
    }
    return stones;
}

struct BossMega { std::size_t slot = 0; int item = 0; };

// Un registro de Pokémon de entrenador mide 8 bytes, más 2 de objeto (bit 1 del tipo) y 8 de movimientos (bit 0).
std::size_t trainer_mon_stride(std::uint8_t type) { return 8 + ((type & 2) ? 2 : 0) + ((type & 1) ? 8 : 0); }

// Añade a un equipo sin objetos el hueco de objeto (vacío) de cada Pokémon.
void ensure_item_slot(Bytes& tr, Bytes& raw) {
    if (tr[0] & 2) return;
    const std::size_t old = trainer_mon_stride(tr[0]), count = tr[3];
    Bytes out;
    for (std::size_t k = 0; k < count; ++k) {
        const auto at = raw.begin() + static_cast<std::ptrdiff_t>(k * old);
        out.insert(out.end(), at, at + 8);
        out.push_back(0);
        out.push_back(0);
        out.insert(out.end(), at + 8, at + static_cast<std::ptrdiff_t>(old));
    }
    raw = std::move(out);
    tr[0] = static_cast<std::uint8_t>(tr[0] | 2);
}

// Megaevolución de jefes: los ocho líderes (y sus revanchas), Alto Mando y campeón llevan una megapiedra en un
// único Pokémon: el de más nivel con megaforma o, si nadie la tiene, el segundo de más nivel cambiado por una especie
// con megapiedra de potencia y tipo parecidos. Cualquier otra especie del equipo que admita megapiedra se cambia por una
// que no, de modo que nadie queda «megaevolucionable» sin su piedra. Va
// antes de movimientos y objetos; la piedra se escribe después (apply_boss_megas).
std::map<int, BossMega> plan_boss_megas(const Narc& personal, const Gen5Catalog& c, const std::string& seed, Narc& trainers,
                                        Narc& mons, const std::set<int>& boss_ids, const std::map<int, int>& stones,
                                        const Narc* evolutions = nullptr) {
    std::map<int, BossMega> plan;
    if (stones.empty()) return plan;
    for (std::size_t pos = 0; pos < std::size(kBosses); ++pos) {
        const int id = kBosses[pos];
        if (!boss_ids.count(id)) continue;
        const auto t = static_cast<std::size_t>(id);
        if (t >= trainers.files.size() || t >= mons.files.size()) continue;
        auto& tr = trainers.files[t];
        auto& raw = mons.files[t];
        if (tr.size() < kTrainerRecordSize || tr[3] == 0 || raw.size() < trainer_mon_stride(tr[0]) * tr[3]) continue;
        const bool mega_boss = true;  // los ocho líderes (y sus revanchas) también llevan una megapiedra
        if (mega_boss) ensure_item_slot(tr, raw);
        const std::size_t stride = trainer_mon_stride(tr[0]), count = tr[3];
        std::vector<std::size_t> order(count);
        for (std::size_t k = 0; k < count; ++k) order[k] = k;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return u16(raw, a * stride + 2) > u16(raw, b * stride + 2);
        });
        Rng rng(seed, "boss-mega/" + std::to_string(id));
        const auto team_has = [&](int species) {
            for (std::size_t k = 0; k < count; ++k)
                if (static_cast<int>(u16(raw, k * stride + 4)) == species) return true;
            return false;
        };
        // Cambia la especie de un hueco por otra con (want_stone) o sin megapiedra; devuelve la piedra elegida (0 si no hay).
        const auto swap_slot = [&](std::size_t slot, bool want_stone) -> int {
            // Líderes de gimnasio: desde el nivel 36 solo especies sin más evoluciones.
            const bool final_only = evolutions && pos < 16 && u16(raw, slot * stride + 2) >= 36;
            const auto* original = find_species(c, static_cast<int>(u16(raw, slot * stride + 4)));
            std::vector<std::pair<int, int>> options;  // especie, piedra
            for (int tier = 0; tier < 3 && options.empty(); ++tier) {
                const auto consider = [&](const SpeciesEntry* e, int item) {
                    if (!e || static_cast<std::size_t>(e->id) >= personal.files.size() ||
                        personal.files[static_cast<std::size_t>(e->id)].size() < kPersonalSize || team_has(e->id))
                        return;
                    if (final_only && static_cast<std::size_t>(e->id) < evolutions->files.size()) {
                        const auto& ev = evolutions->files[static_cast<std::size_t>(e->id)];
                        for (std::size_t k = 0; k + 6 <= ev.size() && k < 42; k += 6)
                            if (u16(ev, k) && u16(ev, k + 4) && u16(ev, k + 4) < evolutions->files.size()) return;
                    }
                    if (tier < 2 && (e->legendary || e->mythical || e->ultra)) return;
                    if (tier == 0 && original && (e->bst < original->bst * 80 / 100 || e->bst > original->bst * 130 / 100)) return;
                    const bool shared = original && (e->types[0] == original->types[0] || e->types[0] == original->types[1] ||
                                                      e->types[1] == original->types[0] || e->types[1] == original->types[1]);
                    for (int w = 0; w < (shared ? 3 : 1); ++w) options.emplace_back(e->id, item);
                };
                if (want_stone) {
                    for (const auto& [species, item] : stones) consider(find_species(c, species), item);
                } else {
                    for (const auto& e : c.species) if (!stones.count(e.id)) consider(&e, 0);
                }
            }
            if (options.empty()) return 0;
            const auto pick = options[rng.below(static_cast<std::uint32_t>(options.size()))];
            put16(raw, slot * stride + 4, static_cast<std::uint32_t>(pick.first));
            put16(raw, slot * stride + 6, 0);
            return want_stone ? pick.second : 1;
        };
        std::size_t keeper = count;
        int item = 0;
        if (mega_boss) {
            for (std::size_t k : order) {
                const auto it = stones.find(u16(raw, k * stride + 4));
                if (it != stones.end() && u16(raw, k * stride + 6) == 0) { keeper = k; item = it->second; break; }
            }
            if (keeper == count) {
                const std::size_t slot = count > 1 ? order[1] : order[0];
                if ((item = swap_slot(slot, true)) != 0) keeper = slot;
            }
        }
        for (std::size_t k = 0; k < count; ++k)
            if (k != keeper && stones.count(static_cast<int>(u16(raw, k * stride + 4)))) swap_slot(k, false);
        if (keeper != count) plan[id] = {keeper, item};
    }
    return plan;
}

int apply_boss_megas(const Narc& trainers, Narc& mons, const std::map<int, BossMega>& plan) {
    int given = 0;
    for (const auto& [id, mega] : plan) {
        const std::size_t stride = trainer_mon_stride(trainers.files[static_cast<std::size_t>(id)][0]);
        put16(mons.files[static_cast<std::size_t>(id)], mega.slot * stride + 8, static_cast<std::uint32_t>(mega.item));
        ++given;
    }
    return given;
}

// Escribe el objeto de cada Pokémon de los jefes. Los equipos ya llevan hueco de objeto y movimientos propios.
// Un mismo objeto no se repite en un equipo.
int assign_boss_items(const Narc& personal, const Narc& move_data, const Gen5Catalog& c, const std::string& seed,
                      const Narc& trainers, Narc& mons, const std::set<int>& boss_ids) {
    int given = 0;
    for (int id : boss_ids) {
        const auto t = static_cast<std::size_t>(id);
        if (t >= trainers.files.size() || t >= mons.files.size()) continue;
        const auto& tr = trainers.files[t];
        auto& raw = mons.files[t];
        constexpr std::size_t stride = 18;  // base 8 + objeto 2 + movimientos 8
        if (tr.size() < kTrainerRecordSize || (tr[0] & 3) != 3 || raw.size() < stride * tr[3]) continue;
        int top = 0, ace = 0;
        for (int k = 0; k < tr[3]; ++k) {
            const int level = u16(raw, static_cast<std::size_t>(k) * stride + 2);
            if (level >= top) { top = level; ace = k; }
        }
        const int tier = top <= 22 ? 0 : top <= 40 ? 1 : top <= 58 ? 2 : 3;
        std::set<int> used;
        int choices = 0;
        for (int k = 0; k < tr[3]; ++k) {
            const std::size_t at = static_cast<std::size_t>(k) * stride;
            const int species = u16(raw, at + 4);
            if (species <= 0 || static_cast<std::size_t>(species) >= personal.files.size() ||
                personal.files[static_cast<std::size_t>(species)].size() < kPersonalSize)
                continue;
            std::array<BossMove, 4> moves{};
            int count = 0;
            for (int j = 0; j < 4; ++j) {
                const int move = u16(raw, at + 10 + static_cast<std::size_t>(j) * 2);
                if (move <= 0 || static_cast<std::size_t>(move) >= move_data.files.size()) continue;
                const auto& row = move_data.files[static_cast<std::size_t>(move)];
                if (row.size() < 18) continue;
                moves[static_cast<std::size_t>(count++)] = {row[0], row[2], row[3]};
            }
            const auto* entry = find_species(c, species);
            Rng rng(seed, "boss-items/" + std::to_string(id) + "/" + std::to_string(k));
            const int item = choose_boss_item(rng, personal.files[static_cast<std::size_t>(species)], entry && entry->evolves, moves,
                                              count, tier, k == ace, used, choices);
            put16(raw, at + 8, static_cast<std::uint32_t>(item));
            if (item) ++given;
        }
    }
    return given;
}

// Candidatos de un encuentro dinámico para la especie original del hueco, con las mismas reglas que el modo fijo:
// limitar por etapa, progresión (etapa y potencia del hueco, al menos el 75 % o el 90 % con «similar») y potencia
// similar (±10 %, ampliando hasta tener tres). Orden estable por id.
std::vector<int> dynamic_candidates(const Pools& pools, const SpeciesEntry& original, const RandomConfig& cfg, int bucket = -1) {
    std::vector<const SpeciesEntry*> base;
    for (auto* p : pools.species)
        if ((!cfg[O::WildRestricted] || bucket >= 0 || (p->stage == original.stage && p->evolves == original.evolves)) &&
            !(cfg[O::WildNoLegendaries] && (p->legendary || p->mythical || p->ultra)))
            base.push_back(p);
    const bool similar = cfg[O::Wild] == 1 || cfg[O::WildRestriction] == 1;
    std::vector<int> out;
    if (bucket >= 0) {
        // Dificultad por medallas: la etapa permitida depende de la zona (nivel típico de la especie original), no
        // de la etapa de la original. El sorteo del juego es uniforme sobre la lista, así que el porcentaje de primeras
        // etapas se consigue limitando cuántas entran (siempre las mismas, repartidas por la lista).
        std::vector<const SpeciesEntry*> first, rest, middle, final_stage, single;
        for (auto* p : base) {
            if (!badge_allows(*p, bucket)) continue;
            if (bucket >= 2) (is_middle_stage(*p) ? middle : is_final_stage(*p) ? final_stage : single).push_back(p);
            else (bucket > 0 && is_first_stage(*p) ? first : rest).push_back(p);
        }
        const int target = std::max(original.bst, kBadgeBstFloor[bucket]);
        const double lo_ratio = similar ? 0.9 : 0.8, hi_ratio = similar ? 1.15 : 1.3;
        const auto in_window = [&](const std::vector<const SpeciesEntry*>& from, int widen) {
            std::vector<const SpeciesEntry*> kept;
            for (auto* p : from)
                if (p->bst >= target * (lo_ratio - widen * 0.05) && p->bst <= target * (hi_ratio + widen * 0.05)) kept.push_back(p);
            return kept;
        };
        for (int widen = 0; widen < 20; ++widen) {
            if (bucket >= 2) {
                // Reparto 20/75/5 entre segundas etapas, últimas etapas y especies únicas: cuántas de cada clase entran en
                // la lista se calcula con el tamaño que permite la clase más escasa.
                const std::vector<const SpeciesEntry*> parts[3] = {in_window(middle, widen), in_window(final_stage, widen), in_window(single, widen)};
                const int share[3] = {kLateMiddlePercent, kLateFinalPercent, kLateSinglePercent};
                std::size_t total = parts[0].size() + parts[1].size() + parts[2].size();
                if (total < 3 && !(widen > 6 && total > 0)) continue;
                std::size_t n = static_cast<std::size_t>(-1);
                for (int c = 0; c < 3; ++c)
                    if (!parts[c].empty()) n = std::min(n, parts[c].size() * 100 / static_cast<std::size_t>(share[c]));
                n = std::max<std::size_t>(n, 1);
                for (int c = 0; c < 3; ++c) {
                    if (parts[c].empty()) continue;
                    const std::size_t take = std::clamp<std::size_t>((n * static_cast<std::size_t>(share[c]) + 50) / 100, 1, parts[c].size());
                    for (std::size_t i = 0; i < take; ++i) out.push_back(parts[c][i * parts[c].size() / take]->id);
                }
                std::sort(out.begin(), out.end());
                return out;
            }
            auto r = in_window(rest, widen);
            auto f = in_window(first, widen);
            if (r.size() + f.size() < 3 && !(widen > 6 && r.size() + f.size() > 0)) continue;
            // Cuántas primeras etapas entran: porcentaje respecto al total de la lista.
            const std::size_t allowed_first = bucket == 0 || r.empty() ? f.size()
                : std::min(f.size(), r.size() * static_cast<std::size_t>(kBadgeFirstPercent[bucket]) / static_cast<std::size_t>(100 - kBadgeFirstPercent[bucket]));
            for (std::size_t i = 0; i < allowed_first; ++i) r.push_back(f[i * f.size() / allowed_first]);
            for (auto* p : r) out.push_back(p->id);
            std::sort(out.begin(), out.end());
            return out;
        }
        // Sin candidatos con la regla de etapas: la lista sin ella.
    }
    if (cfg[O::Progressive] && bucket < 0) {
        std::vector<int> eligible;
        for (auto* p : base) {
            if (!within_progression(*p, original, 1.1)) continue;
            eligible.push_back(p->id);
            if (p->bst >= original.bst * (similar ? 0.9 : 0.75)) out.push_back(p->id);
        }
        return out.empty() ? eligible : out;
    }
    if (similar) {
        for (int widen = 0; widen < 20; ++widen) {
            const double lo = original.bst * (0.9 - widen * 0.05), hi = original.bst * (1.1 + widen * 0.05);
            out.clear();
            for (auto* p : base) if (p->bst >= lo && p->bst <= hi) out.push_back(p->id);
            if (out.size() >= 3 || (widen > 6 && !out.empty())) return out;
        }
    }
    out.clear();
    for (auto* p : base) out.push_back(p->id);
    return out;
}

// encuentros.bin, G5EN v1 (gen5-recomp src/nds/dynamic_encounters.rs): cabecera de 16 bytes con la clave de la
// semilla, un desplazamiento por especie original y las listas, compartidas cuando coinciden.
Bytes encounter_table(const std::vector<std::vector<int>>& lists, const std::map<int, std::size_t>& list_of,
                      const std::string& key_hex) {
    const int count = list_of.empty() ? 1 : list_of.rbegin()->first + 1;
    Bytes out{'G', '5', 'E', 'N', 1, 0};
    const auto put = [&](std::uint64_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    };
    put(static_cast<std::uint64_t>(count), 2);
    put(std::stoull(key_hex.substr(0, 16), nullptr, 16), 8);
    const std::size_t offsets = out.size();
    out.resize(offsets + 4 * static_cast<std::size_t>(count), 0);
    std::vector<std::uint32_t> at(lists.size());
    for (std::size_t i = 0; i < lists.size(); ++i) {
        at[i] = static_cast<std::uint32_t>(out.size());
        put(lists[i].size(), 2);
        for (int species : lists[i]) put(static_cast<std::uint64_t>(species), 2);
    }
    for (const auto& [species, list] : list_of)
        for (int i = 0; i < 4; ++i)
            out[offsets + 4 * static_cast<std::size_t>(species) + i] = static_cast<std::uint8_t>(at[list] >> (8 * i));
    return out;
}

int pick_progressive(Rng& rng, const std::vector<const SpeciesEntry*>& pool, const SpeciesEntry& original,
                     bool similar, double min_ratio = 0.9, double max_ratio = 1.1) {
    std::vector<int> eligible, preferred;
    for (const auto* species : pool) {
        if (!within_progression(*species, original, max_ratio)) continue;
        eligible.push_back(species->id);
        if (species->bst >= original.bst * min_ratio) preferred.push_back(species->id);
    }
    if (similar && !preferred.empty()) return rng.pick(preferred);
    return eligible.empty() ? 0 : rng.pick(eligible);
}

int pick_move(Rng& rng, const Pools& p, const MoveEntry* original, const SpeciesEntry* species,
              const RandomConfig& cfg, bool damaging_only, const std::set<int>& taken) {
    const int power_mode = cfg[O::Power], min_acc = cfg[O::Accuracy], type_mode = cfg[O::Type];
    if ((type_mode == 1 && !original) || (type_mode == 2 && !species)) return 0;
    const bool prefer_stab = cfg[O::Stab] && species && type_mode == 0 && rng.chance(1, 2);
    int best = -1;
    std::vector<int> candidates;
    for (auto* move : p.moves) {
        if (damaging_only && !move->power) continue;
        if (min_acc && move->accuracy < min_acc) continue;
        // El hueco ofensivo reservado puede sustituir un movimiento sin potencia.
        if (original && power_mode < 2 && (!damaging_only || original->power)) {
            if ((!original->power) != (!move->power)) continue;
            if (std::abs(move->power - original->power) > (power_mode == 0 ? 10 : 25)) continue;
        }
        const bool stab = species && (move->type == species->types[0] || move->type == species->types[1]);
        if (type_mode == 1 && move->type != original->type) continue;
        if (type_mode == 2 && !stab) continue;
        // STAB y variedad son preferencias. Potencia, precisión, tipo, exclusiones y ofensivos son filtros.
        const int score = (!taken.count(move->id) ? 2 : 0) + (prefer_stab && stab ? 1 : 0);
        if (score < best) continue;
        if (score > best) { candidates.clear(); best = score; }
        candidates.push_back(move->id);
    }
    return candidates.empty() ? 0 : rng.pick(candidates);
}

int replace_banned_move(Rng& rng, const Pools& pool, const std::array<int, 4>& occupied = {}) {
    std::vector<int> safe;
    for (const auto* move : pool.moves)
        if (move->power && std::find(occupied.begin(), occupied.end(), move->id) == occupied.end()) safe.push_back(move->id);
    return safe.empty() ? 0 : rng.pick(safe);
}

std::array<int, 4> level_moves(const Data& data, int species, int level) {
    std::array<int, 4> moves{};
    if (species < 1 || species >= static_cast<int>(data.learnsets.files.size())) return moves;
    const auto& entries = data.learnsets.files[static_cast<std::size_t>(species)];
    std::vector<int> learned;
    for (std::size_t at = 0; at + 4 <= entries.size() && u16(entries, at) != 0xFFFF; at += 4) {
        if (u16(entries, at + 2) > level || !u16(entries, at)) continue;
        const int move = u16(entries, at);
        if (!contains(learned, move)) learned.push_back(move);
    }
    const auto count = std::min(moves.size(), learned.size());
    std::copy(learned.end() - static_cast<std::ptrdiff_t>(count), learned.end(), moves.begin());
    return moves;
}

bool is_ohko(const Gen5Catalog& c, int move) { return contains(c.ohko_moves, move); }
// Metrónomo toma movimientos fuera del set y puede llamar un OHKO que nadie haya aprendido.
bool blocked_in_run(const Gen5Catalog& c, int move) { return move == kMetronome || is_ohko(c, move); }
const MoveEntry* find_move(const Gen5Catalog& c, int id) {
    const auto found = std::lower_bound(c.moves.begin(), c.moves.end(), id,
        [](const MoveEntry& entry, int number) { return entry.id < number; });
    return found != c.moves.end() && found->id == id ? &*found : nullptr;
}

}  // namespace

bool randomize_gen5(const NdsRom& rom, const Gen5Catalog& catalog, const RandomConfig& cfg,
                    Gen5Result& out, std::string& error, std::string_view rom_crc, const Bytes& expansion_items,
                    const Bytes& expansion_abilities, const Bytes& expansion_palettes, bool legacy_story_items) {
    out = {};
    // Copia propia del catálogo: los rasgos de ZX (tipos, estadísticas, evoluciones, datos de movimiento) la cambian.
    Gen5Catalog local = catalog;
    Gen5Catalog& c = local;
    const auto validation = validate(cfg);
    if (!validation.empty()) { error = validation.front(); return false; }
    const std::string_view expected = cfg.edition == "pokemon-white-2" ? "IRD" :
        cfg.edition == "pokemon-black-2" ? "IRE" : "";
    if (expected.empty() || c.game_code != rom.game_code() || c.game_code.compare(0, 3, expected) != 0) {
        error = "La edición de la configuración no coincide con la ROM y el catálogo.";
        return false;
    }
    for (const auto& f : fields)
        if (!c.supported.count(f.option) && cfg[f.option] != 0) {
            error = std::string("Opción sin soporte en esta ROM: ") + f.name + ".";
            return false;
        }
    for (const auto& [option, values] : c.unsupported_values)
        if (values.count(cfg[option])) {
            error = std::string("Modo sin soporte en Blanco 2 / Negro 2: ") + fields[static_cast<std::size_t>(option)].name + ".";
            return false;
        }
    if (cfg[O::LevelCap] != 0) { error = "Level Caps: solo está disponible el modo informativo."; return false; }
    if (cfg[O::Nuzlocke] != 0) { error = "Nuzlocke: solo está disponible el modo manual."; return false; }
    if (cfg.expansion && std::none_of(c.species.begin(), c.species.end(), [](const SpeciesEntry& s) { return s.id >= kExpansionFirstIndex; })) {
        error = "La expansión no está instalada en esta partida (faltan las especies nuevas).";
        return false;
    }
    if (cfg.seed.empty()) { error = "Falta la semilla."; return false; }
    if (cfg.expansion && !legacy_story_items && !story_item_collisions(expansion_items).empty()) {
        error = story_item_collision_message(expansion_items);
        return false;
    }
    Data d;
    if (!load_all(rom, d, error)) return false;
    const auto all_known = [](const auto& ids, const auto& entries) {
        return std::all_of(ids.begin(), ids.end(), [&](int id) {
            return std::any_of(entries.begin(), entries.end(), [id](const auto& entry) { return entry.id == id; });
        });
    };
    if (!all_known(cfg.species_exclude, c.species) || !all_known(cfg.bst_exceptions, c.species) ||
        !all_known(cfg.ability_exclude, c.abilities) || !all_known(cfg.move_exclude, c.moves)) {
        error = "Alguna exclusión o excepción no existe en el catálogo de la edición.";
        return false;
    }
    const std::string& seed = cfg.seed;
    // El creador ZX parte de las reglas de Beta 2 (rival, premios, extras).
    const bool beta2 = gen5_algorithm_for(cfg) == std::string_view(gen5_beta2_algorithm) ||
                       gen5_algorithm_for(cfg) == std::string_view(gen5_zx_algorithm) ||
                       gen5_algorithm_for(cfg) == std::string_view(gen5_moves_algorithm) ||
                       gen5_algorithm_for(cfg) == std::string_view(gen5_badge_algorithm);
    // «Mejores movimientos» (v2): se sortean al final, con los datos definitivos de la partida (trainer_moves.cpp).
    const bool badge = cfg[O::BadgeScaling] != 0;
    const bool better_moves = gen5_algorithm_for(cfg) == std::string_view(gen5_moves_algorithm) ||
                              (badge && cfg[O::BetterMovesets] && cfg[O::Moves] != 3);
    // Niveles de los líderes antes de tocar nada: dicen en qué medalla está cada nivel de los encuentros.
    const std::array<int, 8> original_caps = badge ? leader_caps(d.trainers, d.mons) : std::array<int, 8>{};
    const bool zx_mode = gen5_uses_zx(cfg);
    std::vector<std::string> zx_summary;
    std::set<std::string> zx_changed;
    if (zx_mode) {
        const auto before = d.personal.build();
        zx::base_stats(d.personal, c, cfg, zx_summary);
        zx::types(d.personal, c, cfg, zx_summary);
        zx::exp_curves(d.personal, c, cfg, zx_summary);
        zx::catch_rates(d.personal, cfg, zx_summary);
        if (d.personal.build() != before) zx_changed.insert(kPersonal);
        zx::refresh_catalog(c, d.personal, d.evolutions);
    }

    // --- Pools filtrados (orden estable por id) ---
    Pools pools;
    for (const auto& s : c.species) {
        if (s.generation < 1 || s.generation > 9 || !(cfg.generations & (1u << (s.generation - 1)))) continue;
        if ((s.legendary && !cfg[O::Legendary]) || (s.mythical && !cfg[O::Mythical]) || (s.ultra && !cfg[O::Ultra])) continue;
        if (contains(cfg.species_exclude, s.id)) continue;
        const int lo = cfg[O::BstMin], hi = cfg[O::BstMax];
        const bool bst_ok = (!lo || s.bst > lo || (s.bst == lo && !cfg[O::BstMinExclusive])) &&
                            (!hi || s.bst < hi || (s.bst == hi && !cfg[O::BstMaxExclusive]));
        if (!bst_ok && !contains(cfg.bst_exceptions, s.id)) continue;
        pools.species.push_back(&s);
    }
    if (pools.species.empty()) { error = "Ninguna especie cumple los filtros."; return false; }
    if (zx_mode) {
        std::vector<int> eligible;
        for (const auto* s : pools.species) eligible.push_back(s->id);
        const auto before = d.evolutions.build();
        if (!zx::evolutions(d.evolutions, c, cfg, eligible, zx_summary, error)) return false;
        zx::evolution_fixes(d.evolutions, cfg, zx_summary);
        if (d.evolutions.build() != before) {
            zx_changed.insert(kEvolutions);
            zx::refresh_catalog(c, d.personal, d.evolutions);
        }
        const auto moves_before = d.moves.build();
        zx::move_data(d.moves, c, cfg, zx_summary);
        if (d.moves.build() != moves_before) zx_changed.insert(kMoves);
    }
    for (const auto& m : c.moves)
        if (m.id != kStruggle && m.id != kMetronome && !m.ohko && !contains(cfg.move_exclude, m.id) && !m.name.empty() && m.name != "-" && m.name != "---" &&
            !(cfg[O::NoGameBreaking] && zx::game_breaking_move(m.id)))
            pools.moves.push_back(&m);
    if (pools.moves.empty()) { error = "Ningún movimiento cumple los filtros."; return false; }
    const int ability_format = expansion_ability_format(expansion_abilities);
    if (ability_format < 0 || (ability_format > 0 && !cfg.expansion)) {
        error = "La tabla de habilidades de la expansión no es válida para esta partida.";
        return false;
    }
    const bool wide_abilities = ability_format == 2;
    for (const auto& a : c.abilities)
        if ((a.id <= 255 || (wide_abilities && own_wide_ability(a.id) &&
                            expansion_abilities.size() > kAbilityMapHeader + static_cast<std::size_t>(a.id))) &&
            !among(kBannedAbilities, a.id) && !(cfg[O::WonderGuard] && a.id == kWonderGuard) && !contains(cfg.ability_exclude, a.id) &&
            !(cfg[O::BanTrapping] && zx::trapping_ability(a.id)) && !(cfg[O::BanNegative] && zx::negative_ability(a.id)) &&
            !(cfg[O::BanBad] && zx::bad_ability(a.id)))
            pools.abilities.push_back(a.id);
    if (cfg[O::Abilities] && pools.abilities.empty()) { error = "Ninguna habilidad cumple los filtros."; return false; }
    std::vector<int> added_items;
    if (!expansion_items.empty() && (!cfg.expansion || !expansion_item_ids(expansion_items, added_items))) {
        error = "La tabla de objetos de la expansión no es válida para esta partida.";
        return false;
    }
    const auto items_sha256 = expansion_items.empty() ? std::string{}
                              : sha256_hex(expansion_items.data(), expansion_items.size());
    if (!cfg.items_sha256.empty() && cfg.items_sha256 != items_sha256) {
        error = "La semilla pertenece a otro catálogo de objetos. Usa el paquete con el que se generó.";
        return false;
    }
    const auto eligible_item = [&](int id) {
        // ZX: las MO (420–425) no se reparten ni se sustituyen; se reciben donde las da la historia. Los presets
        // de Beta 2 conservan su resultado byte a byte.
        if (zx_mode && id >= 420 && id <= 425) return false;
        return allowed_item(id) || std::binary_search(added_items.begin(), added_items.end(), id);
    };
    const auto item_names = names(d, kItemNames);
    for (int id : added_items) {
        if (id >= static_cast<int>(item_names.size()) || item_names[id].empty() || item_names[id] == "???") {
            error = "La tabla de objetos no coincide con los datos del juego expandido.";
            return false;
        }
    }
    for (int i = 1; i < static_cast<int>(item_names.size()); ++i)
        if (eligible_item(i) && !item_names[static_cast<std::size_t>(i)].empty() && item_names[static_cast<std::size_t>(i)] != "???") pools.items.push_back(i);
    if (zx_mode && (cfg[O::BanLuckyEgg] || cfg[O::BanBigManiac]))
        pools.items.erase(std::remove_if(pools.items.begin(), pools.items.end(), [&](int id) {
            return (cfg[O::BanLuckyEgg] && id == zx::kLuckyEgg) || (cfg[O::BanBigManiac] && zx::big_maniac_item(id));
        }), pools.items.end());
    if (zx_mode && pools.items.empty()) { error = "Ningún objeto cumple los filtros."; return false; }
    // Especies salvajes y de entrenadores sin legendarios, si se pide.
    const auto no_legendaries = [](const std::vector<const SpeciesEntry*>& from) {
        std::vector<const SpeciesEntry*> out;
        for (auto* p : from) if (!p->legendary && !p->mythical && !p->ultra) out.push_back(p);
        return out;
    };
    std::vector<std::string> summary = zx_summary;
    std::set<std::string> changed = zx_changed;
    std::set<std::size_t> story_changes, text_changes;

    // --- Encuentros salvajes con las opciones de ZX: correspondencia global, por zona o por hueco, restricciones,
    // estaciones y niveles. Cada archivo de a/1/2/7 es una zona; cada bloque de 232 bytes, una estación. ---
    if (zx_mode && cfg[O::Wild] && !cfg[O::WildDynamic]) {
        Rng rng(seed, "zx/wild");
        const auto base = cfg[O::WildNoLegendaries] ? no_legendaries(pools.species) : pools.species;
        if (base.empty()) { error = "No hay especies salvajes que cumplan los filtros."; return false; }
        const int mode = cfg[O::Wild], restriction = cfg[O::WildRestriction];
        std::map<std::string, int> map;
        std::vector<int> remaining;  // «Atrápalos a todos»: especies que aún no han salido
        const auto candidates_for = [&](const SpeciesEntry& original, int type) {
            std::vector<const SpeciesEntry*> out;
            for (auto* p : base) {
                if (cfg[O::WildRestricted] && !badge && !(p->stage == original.stage && p->evolves == original.evolves)) continue;
                if (type >= 0 && p->types[0] != type && p->types[1] != type) continue;
                out.push_back(p);
            }
            return out;
        };
        int slots = 0;
        for (std::size_t file = 0; file < d.wild.files.size(); ++file) {
            auto& f = d.wild.files[file];
            const Bytes original_file = f;
            const int area_type = restriction == 3 ? [&] { const auto* p = rng.pick(base); return p->types[rng.below(2)]; }() : -1;
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232) {
                if (!cfg[O::WildTimeBased]) {
                    // Sin estaciones, una estación igual a otra anterior repite su resultado.
                    bool copied = false;
                    for (std::size_t earlier = 0; earlier < season && !copied; earlier += 232)
                        if (std::equal(original_file.begin() + static_cast<std::ptrdiff_t>(earlier),
                                       original_file.begin() + static_cast<std::ptrdiff_t>(earlier + 232),
                                       original_file.begin() + static_cast<std::ptrdiff_t>(season))) {
                            std::copy(f.begin() + static_cast<std::ptrdiff_t>(earlier), f.begin() + static_cast<std::ptrdiff_t>(earlier + 232),
                                      f.begin() + static_cast<std::ptrdiff_t>(season));
                            copied = true;
                        }
                    if (copied) continue;
                }
                for (std::size_t s = 0; s < 56; ++s) {
                    const std::size_t at = season + 8 + s * 4;
                    const int species = u16(f, at) & 0x7FF;
                    const auto* original = find_species(c, species);
                    if (!original) continue;
                    const bool shaking = s >= 24 && s < 36;
                    const bool similar = mode == 1 || restriction == 1 || (cfg[O::WildShaking] && shaking);
                    const std::string where = (cfg[O::WildTimeBased] ? std::to_string(season / 232) + "/" : std::string()) +
                                              (cfg[O::WildShaking] && shaking ? "s/" : "");
                    // Dificultad por medallas: el mismo Pokémon original da otra especie según la medalla de la zona.
                    const int bucket = badge ? badge_bucket(badges_at(original_caps, std::max<int>(f[at + 2], f[at + 3]))) : 0;
                    const std::string key = (mode == 3 ? std::string() : mode == 4 ? std::to_string(file) + "/" + where + std::to_string(species)
                                                                                   : where + std::to_string(species)) +
                                            (badge && mode != 3 ? "#" + std::to_string(bucket) : std::string());
                    auto it = key.empty() ? map.end() : map.find(key);
                    int chosen = it == map.end() ? 0 : it->second;
                    if (!chosen) {
                        auto candidates = candidates_for(*original, area_type);
                        if (candidates.empty()) candidates = candidates_for(*original, -1);
                        if (candidates.empty()) {
                            error = "No hay especies elegibles para una etapa de encuentro. Revisa los filtros o el límite por etapa.";
                            return false;
                        }
                        if (restriction == 2) {
                            if (remaining.empty()) for (auto* p : base) remaining.push_back(p->id);
                            std::vector<const SpeciesEntry*> fresh;
                            for (auto* p : candidates) if (std::binary_search(remaining.begin(), remaining.end(), p->id)) fresh.push_back(p);
                            if (!fresh.empty()) candidates = std::move(fresh);
                        }
                        chosen = badge ? pick_badge_species(rng, candidates, *original, bucket, similar) :
                            cfg[O::Progressive] ? pick_progressive(rng, candidates, *original, true, similar ? 0.9 : 0.75) :
                            similar ? pick_similar(rng, candidates, original->bst) : rng.pick(candidates)->id;
                        if (!chosen) {
                            error = "No hay candidatos para un encuentro progresivo. Revisa los filtros para " + original->name + ".";
                            return false;
                        }
                        if (restriction == 2) {
                            const auto gone = std::lower_bound(remaining.begin(), remaining.end(), chosen);
                            if (gone != remaining.end() && *gone == chosen) remaining.erase(gone);
                        }
                        if (!key.empty()) map.emplace(key, chosen);
                    }
                    put16(f, at, static_cast<std::uint32_t>(chosen));
                    ++slots;
                }
            }
        }
        changed.insert(kWild);
        static const char* modes[] = {"", "correspondencia global (potencia similar)", "correspondencia global", "aleatorios por hueco", "correspondencia por zona"};
        summary.push_back(std::string("Encuentros salvajes (") + modes[mode] + "): " + std::to_string(slots) + " huecos.");
    } else if (cfg[O::Wild] && !cfg[O::WildDynamic]) {
        Rng rng(seed, "wild");
        std::map<int, int> map;  // clave: especie original (más el tramo de medallas con la dificultad por medallas)
        int slots = 0;
        for (auto& f : d.wild.files) {
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232) {
                for (std::size_t s = 0; s < 56; ++s) {
                    const std::size_t at = season + 8 + s * 4;
                    const int species = u16(f, at) & 0x7FF;
                    const auto* original = find_species(c, species);
                    if (!original) continue;
                    const int bucket = badge ? badge_bucket(badges_at(original_caps, std::max<int>(f[at + 2], f[at + 3]))) : 0;
                    const int map_key = species | (badge ? (bucket + 1) << 16 : 0);
                    auto it = map.find(map_key);
                    if (it == map.end()) {
                        std::vector<const SpeciesEntry*> candidates;
                        if (cfg[O::WildRestricted] && !badge)
                            for (auto* p : pools.species) if (p->stage == original->stage && p->evolves == original->evolves) candidates.push_back(p);
                        if (cfg[O::WildRestricted] && !badge && candidates.empty()) {
                            error = "No hay especies elegibles para una etapa de encuentro. Revisa los filtros o el límite por etapa.";
                            return false;
                        }
                        if (!cfg[O::WildRestricted] || badge) candidates = pools.species;
                        const bool similar = cfg[O::Wild] == 1;
                        // Sin «similar», la progresión conserva al menos el 75 % de la potencia del hueco
                        // cuando hay candidatos; sin ese suelo el postgame quedaba por debajo del modo normal.
                        const int chosen = badge ? pick_badge_species(rng, candidates, *original, bucket, similar) :
                            cfg[O::Progressive] ? pick_progressive(rng, candidates, *original, true, similar ? 0.9 : 0.75) :
                            similar ? pick_similar(rng, candidates, original->bst) : rng.pick(candidates)->id;
                        if (!chosen) {
                            error = "No hay candidatos para un encuentro progresivo. Revisa los filtros para " + original->name + ".";
                            return false;
                        }
                        it = map.emplace(map_key, chosen).first;
                    }
                    if (it->second != species) put16(f, at, static_cast<std::uint32_t>(it->second));
                    ++slots;
                }
            }
        }
        changed.insert(kWild);
        summary.push_back("Encuentros salvajes: " + std::to_string(slots) + " huecos y " + std::to_string(map.size()) + " especies sustituidas.");
    }

    // --- Grutas Ocultas (BUG-03, experimental): solo con WL_RAND_GROTTOS=1 hasta comprobar el formato de a/2/7/3 con
    // una ROM real y en el juego. Flujo propio: el resto de la semilla no cambia, active o no. Especies de Gen V. ---
    Narc grottos;
    if (hidden_grottos_enabled(cfg) && rom.file_id(kHiddenGrottos)) {
        if (!load_narc(rom, kHiddenGrottos, grottos, error)) return false;
        Rng rng(seed, kGrottoStream);
        std::map<int, int> map;  // misma especie original → misma sustituta, como «correspondencia global»
        int kept = 0;            // especies sin ninguna candidata que cumpla los filtros: se quedan como están
        const auto choose = [&](int species) {
            if (const auto it = map.find(species); it != map.end()) return it->second;
            int chosen = choose_grotto_species(rng, pools.species, find_species(c, species), cfg);
            if (!chosen) {
                chosen = species;
                ++kept;
            }
            map.emplace(species, chosen);
            return chosen;
        };
        int skipped = 0;
        const int version = cfg.edition == "pokemon-white-2" ? 1 : 0;
        const int slots = randomize_hidden_grottos(grottos, version, kOriginalSpecies, choose, skipped);
        if (slots > 0) changed.insert(kHiddenGrottos);
        summary.push_back("Grutas Ocultas (experimental): " + std::to_string(slots) + " huecos" +
                          (kept ? ", " + std::to_string(kept) + " especies sin candidata (se quedan)" : std::string()) +
                          (skipped ? ", " + std::to_string(skipped) + " grutas sin tocar (formato inesperado)" : std::string()) + ".");
    }

    // --- Encuentros dinámicos (estilo Añil): el runtime sortea cada encuentro en el momento entre los candidatos de la
    // especie original del hueco. Aquí solo se calculan esas listas (caché de candidatos); los datos de la ROM no cambian.
    if (cfg[O::Wild] && cfg[O::WildDynamic]) {
        std::set<int> originals(std::begin(kSwarmSpecies), std::end(kSwarmSpecies));
        std::map<int, std::vector<int>> levels_of;  // nivel de cada hueco de la especie original (dificultad por medallas)
        int slots = 0;
        for (const auto& f : d.wild.files)
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232)
                for (std::size_t s = 0; s < 56; ++s)
                    if (const int species = u16(f, season + 8 + s * 4) & 0x7FF; find_species(c, species)) {
                        originals.insert(species);
                        if (badge) levels_of[species].push_back(std::max<int>(f[season + 8 + s * 4 + 2], f[season + 8 + s * 4 + 3]));
                        ++slots;
                    }
        std::vector<std::vector<int>> lists;
        std::map<int, std::size_t> list_of;
        std::size_t total = 0;
        for (int species : originals) {
            const auto* original = find_species(c, species);
            if (!original) continue;
            // El runtime solo conoce la especie original del hueco: la zona es el nivel típico (mediana) de esa especie. Las
            // concentraciones, que no están en la tabla, usan su potencia como referencia.
            int bucket = -1;
            if (badge) {
                auto it = levels_of.find(species);
                if (it != levels_of.end() && !it->second.empty()) {
                    std::sort(it->second.begin(), it->second.end());
                    bucket = badge_bucket(badges_at(original_caps, it->second[it->second.size() / 2]));
                } else {
                    bucket = original->bst < 350 ? 0 : original->bst < 450 ? 1 : 2;
                }
            }
            auto candidates = dynamic_candidates(pools, *original, cfg, bucket);
            if (candidates.empty()) {
                error = "No hay candidatos para los encuentros dinámicos de " + original->name + ". Revisa los filtros.";
                return false;
            }
            const auto same = std::find(lists.begin(), lists.end(), candidates);
            list_of[species] = static_cast<std::size_t>(same - lists.begin());
            if (same == lists.end()) {
                total += candidates.size();
                lists.push_back(std::move(candidates));
            }
        }
        out.encounters = encounter_table(lists, list_of, sha256_hex("wl-encuentros-dinamicos|" + cfg.edition + "|" + seed));
        summary.push_back("Encuentros dinámicos: " + std::to_string(slots) + " huecos y " + std::to_string(list_of.size()) +
                          " especies originales con " + std::to_string(lists.size()) + " listas de candidatos (" +
                          std::to_string(total) + " entradas).");
    }

    // --- Niveles de los salvajes (ZX): también con encuentros dinámicos, que sortean solo la especie ---
    if (cfg[O::WildLevels]) {
        for (auto& f : d.wild.files)
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232)
                for (std::size_t s = 0; s < 56; ++s)
                    for (std::size_t k = 2; k < 4; ++k) {
                        auto& level = f[season + 8 + s * 4 + k];
                        if (level) level = static_cast<std::uint8_t>(std::clamp((level * (100 + cfg[O::WildLevels]) + 50) / 100, 1, 100));
                    }
        changed.insert(kWild);
        summary.push_back("Niveles de los salvajes: " + std::string(cfg[O::WildLevels] > 0 ? "+" : "") + std::to_string(cfg[O::WildLevels]) + " %.");
    }

    // --- Iniciales (script 854; también los gráficos de la elección) ---
    int starters[3];
    starters_verified(d, starters);
    if (cfg[O::Starter] && c.supported.count(O::Starter)) {
        Rng rng(seed, "starters");
        std::vector<const SpeciesEntry*> candidates;
        const bool progressive = cfg[O::Progressive] != 0;
        const bool configured = cfg[O::Starter] == 2 || beta2;
        // «Básicos con dos evoluciones»: familias con alguna especie en la tercera etapa.
        std::set<int> three_stages;
        if (cfg[O::Starter] == 4) for (const auto& s : c.species) if (s.stage == 2) three_stages.insert(s.family);
        for (auto* p : pools.species) {
            if (progressive && p->stage != 0) continue;
            if (cfg[O::Starter] == 4 && !(p->stage == 0 && three_stages.count(p->family))) continue;
            if (configured) {
                if (cfg[O::StarterStage] == 1 && !(p->stage == 0 && p->evolves)) continue;
                if (cfg[O::StarterStage] == 2 && !(p->stage == 0 && !p->evolves)) continue;
            }
            candidates.push_back(p);
        }
        if (progressive || (configured && cfg[O::StarterPower] == 2)) {
            std::vector<const SpeciesEntry*> low;
            for (auto* p : candidates) if (p->bst <= 350) low.push_back(p);
            candidates = std::move(low);
        }
        if (cfg[O::Starter] == 3) {
            // Personalizados: las tres especies elegidas, sin filtros (como en ZX).
            candidates.clear();
            for (O o : {O::StarterCustom1, O::StarterCustom2, O::StarterCustom3}) {
                const auto* s = find_species(c, cfg[o]);
                if (!s) { error = "Un inicial personalizado no existe en esta edición."; return false; }
                candidates.push_back(s);
            }
        }
        if (candidates.size() < 3) { error = "No hay tres iniciales distintos que cumplan los filtros."; return false; }
        // Se repite la elección (de forma determinista) si los nombres y tipos no caben en el selector.
        bool fits = false;
        for (int attempt = 0; attempt < 20 && !fits; ++attempt) {
            auto pool = candidates;
            for (int i = 0; i < 3; ++i) {
                const auto* original = find_species(c, starters[i]);
                const int chosen = cfg[O::Starter] == 3 ? pool.front()->id :
                    configured && cfg[O::StarterPower] == 1 && original ? pick_similar(rng, pool, original->bst) : rng.pick(pool)->id;
                pool.erase(std::find_if(pool.begin(), pool.end(),
                    [chosen](const SpeciesEntry* species) { return species->id == chosen; }));
                out.starters[i] = chosen;
            }
            fits = starter_labels(d, out.starters);
        }
        if (!fits || !starter_labels(d, out.starters, &d.story.files[kStarterMessages])) {
            error = "No se pudieron adaptar los nombres y tipos del selector de iniciales.";
            return false;
        }
        for (int i = 0; i < 3; ++i) {
            const int chosen = out.starters[i];
            for (int at : kStarterOffsets[i]) put16(d.scripts.files[kStarterScript], static_cast<std::size_t>(at), static_cast<std::uint32_t>(chosen));
            // Gráficos de la caja de iniciales: paleta y dibujo de la especie elegida (las especies por encima de la
            // 651 tienen su sprite en (especie − 2)·20, porque huevo y huevo malo no tienen).
            const std::size_t base = static_cast<std::size_t>(chosen > 651 ? chosen - 2 : chosen) * 20;
            if (base + 18 < d.poke_gfx.files.size() && static_cast<std::size_t>(12 + i) < d.starter_gfx.files.size()) {
                auto picture = lz_decompress(d.poke_gfx.files[base]);
                if (!picture.empty()) {
                    d.starter_gfx.files[static_cast<std::size_t>(i) * 2] = d.poke_gfx.files[base + 18];
                    d.starter_gfx.files[static_cast<std::size_t>(12 + i)] = std::move(picture);
                }
            }
        }
        changed.insert(kScripts);
        changed.insert(kStarterGfx);
        story_changes.insert(kStarterMessages);
        summary.push_back("Iniciales: tres especies nuevas (el grito sigue siendo el original).");
    }

    // --- Habilidades ---
    if (cfg[O::Abilities]) {
        Rng rng(seed, "abilities");
        std::map<int, std::array<int, 3>> by_family;
        int count = 0;
        for (std::size_t i = 1; i < d.personal.files.size(); ++i) {
            auto& p = d.personal.files[i];
            if (p.size() != kPersonalSize || !(personal_ability(p, 0, wide_abilities) || personal_ability(p, 1, wide_abilities))) continue;
            const auto* s = find_species(c, static_cast<int>(i));
            auto form = form_rng(c, static_cast<int>(i), cfg, "abilities");
            Rng& rolls = form ? *form : rng;
            // «Agrupar habilidades parecidas»: primero se elige el grupo y luego una de sus habilidades.
            const auto pick_ability = [&](Rng& r) {
                if (!cfg[O::CombineAbilities]) return r.pick(pools.abilities);
                std::vector<int> groups;
                for (int a : pools.abilities) if (!contains(groups, zx::ability_group(a))) groups.push_back(zx::ability_group(a));
                const int group = r.pick(groups);
                std::vector<int> members;
                for (int a : pools.abilities) if (zx::ability_group(a) == group) members.push_back(a);
                return r.pick(members);
            };
            std::array<int, 3> chosen{pick_ability(rolls), pick_ability(rolls), pick_ability(rolls)};
            for (int guard = 0; cfg[O::EnsureTwoAbilities] && chosen[1] == chosen[0] && pools.abilities.size() > 1 && guard < 50; ++guard)
                chosen[1] = pick_ability(rolls);
            if (!cfg[O::EvolveAbility] && s) {
                auto [it, fresh] = by_family.emplace(s->family, chosen);
                chosen = it->second;
            }
            set_personal_ability(p, 0, chosen[0], wide_abilities);
            set_personal_ability(p, 1, chosen[1], wide_abilities);
            // Oculta: se sortea si se pide; si Superguarda está prohibida, tampoco se conserva en este hueco.
            const int hidden = personal_ability(p, 2, wide_abilities);
            if (hidden && (cfg[O::Hidden] || (cfg[O::WonderGuard] && hidden == kWonderGuard)))
                set_personal_ability(p, 2, chosen[2], wide_abilities);
            ++count;
        }
        changed.insert(kPersonal);
        summary.push_back("Habilidades: " + std::to_string(count) + " entradas de especie" + (cfg[O::WonderGuard] ? ", sin Superguarda." : "."));
    }

    // --- Movimientos por nivel (y OHKO fuera siempre) ---
    std::vector<int> good_moves;
    for (const auto* m : pools.moves) if (zx::good_damaging(*m)) good_moves.push_back(m->id);
    {
        Rng rng(seed, "learnsets");
        int replaced = 0, blocked = 0;
        for (std::size_t i = 1; i < d.learnsets.files.size(); ++i) {
            auto& l = d.learnsets.files[i];
            const auto* species = find_species(c, static_cast<int>(i));
            SpeciesEntry form;
            if (!species && i < d.personal.files.size() && d.personal.files[i].size() >= kPersonalSize) {
                form.types[0] = d.personal.files[i][6];
                form.types[1] = d.personal.files[i][7];
                species = &form;
            }
            auto form_rolls = form_rng(c, static_cast<int>(i), cfg, "learnsets");
            Rng& rolls = form_rolls ? *form_rolls : rng;
            if (cfg[O::Moves] == 3) {
                // Solo Metrónomo: un único movimiento a nivel 1.
                if (l.size() >= 8 && u16(l, 0) != 0xFFFF) {
                    l = Bytes{static_cast<std::uint8_t>(kMetronome), 0, 1, 0, 0xFF, 0xFF, 0xFF, 0xFF};
                    ++replaced;
                }
                continue;
            }
            std::set<int> taken;
            bool first = true;
            for (std::size_t at = 0; at + 4 <= l.size(); at += 4) {
                const int move = u16(l, at);
                if (move == 0xFFFF) break;
                const auto* original = find_move(c, move);
                int chosen = move;
                if (cfg[O::Moves]) {
                    if (cfg[O::GoodDamaging] && rolls.chance(static_cast<std::uint32_t>(cfg[O::GoodDamaging]), 100) && !good_moves.empty()) {
                        chosen = rolls.pick(good_moves);
                        for (int guard = 0; taken.count(chosen) && guard < 20; ++guard) chosen = rolls.pick(good_moves);
                    } else if (cfg[O::Moves] == 2) {
                        // Totalmente aleatorios: cualquiera del conjunto, sin repetir si se puede.
                        const bool damaging = first && cfg[O::Offensive];
                        std::vector<int> any;
                        for (const auto* m : pools.moves) if (!taken.count(m->id) && (!damaging || m->power)) any.push_back(m->id);
                        chosen = any.empty() ? 0 : rolls.pick(any);
                    } else {
                        chosen = pick_move(rolls, pools, original, species, cfg, first && cfg[O::Offensive], taken);
                    }
                    ++replaced;
                } else if (blocked_in_run(c, move)) {
                    chosen = replace_banned_move(rolls, pools);
                }
                if (!chosen && (cfg[O::Moves] || blocked_in_run(c, move))) {
                    error = "No hay un movimiento válido para un hueco de aprendizaje. Revisa potencia, precisión, tipo o exclusiones.";
                    return false;
                }
                if (blocked_in_run(c, move)) ++blocked;
                taken.insert(chosen);
                put16(l, at, static_cast<std::uint32_t>(chosen));
                first = false;
            }
            // «Ordenar los movimientos de daño»: en los huecos de daño, de menos a más potencia según el nivel.
            if (cfg[O::ReorderDamaging]) {
                std::vector<std::size_t> slots;
                std::vector<int> damaging;
                for (std::size_t at = 0; at + 4 <= l.size() && u16(l, at) != 0xFFFF; at += 4)
                    if (const auto* m = find_move(c, u16(l, at)); m && m->power > 1) { slots.push_back(at); damaging.push_back(m->id); }
                std::stable_sort(damaging.begin(), damaging.end(), [&](int a, int b) { return find_move(c, a)->power < find_move(c, b)->power; });
                for (std::size_t k = 0; k < slots.size(); ++k) put16(l, slots[k], static_cast<std::uint32_t>(damaging[k]));
            }
            // «Movimientos asegurados a nivel 1»: los primeros N se aprenden a nivel 1.
            if (cfg[O::GuaranteedMoves] >= 2) {
                int n = 0;
                for (std::size_t at = 0; at + 4 <= l.size() && u16(l, at) != 0xFFFF && n < cfg[O::GuaranteedMoves]; at += 4, ++n)
                    put16(l, at + 2, 1);
            }
        }
        if (cfg[O::Moves] || blocked || cfg[O::ReorderDamaging] || cfg[O::GuaranteedMoves]) changed.insert(kLearnsets);
        if (cfg[O::Moves]) summary.push_back("Movimientos por nivel: " + std::to_string(replaced) + " sustituidos.");
        if (blocked) summary.push_back("OHKO y Metrónomo retirados de movimientos por nivel: " + std::to_string(blocked) + ".");
        // Los movimientos de huevo solo cambian si permiten un OHKO directo o por Metrónomo.
        int egg = 0;
        for (auto& e : d.eggs.files) {
            if (e.size() < 2) continue;
            const std::size_t n = u16(e, 0);
            for (std::size_t k = 0; k < n && 2 + k * 2 + 2 <= e.size(); ++k) {
                const int move = u16(e, 2 + k * 2);
                if (!blocked_in_run(c, move)) continue;
                const int replacement = replace_banned_move(rng, pools);
                if (!replacement) {
                    error = "No hay un movimiento ofensivo elegible para sustituir un movimiento vetado de huevo.";
                    return false;
                }
                put16(e, 2 + k * 2, static_cast<std::uint32_t>(replacement));
                ++egg;
            }
        }
        if (egg) { changed.insert(kEggs); summary.push_back("OHKO y Metrónomo retirados de movimientos huevo: " + std::to_string(egg) + "."); }
    }

    // --- Movimientos de las MT y de los tutores, y objetos de Recogida (tablas del código) ---
    std::array<int, zx::kMachineBits> machine_moves{};
    for (int bit = 0; bit < zx::kMachineBits; ++bit) machine_moves[static_cast<std::size_t>(bit)] = zx::original_machine_move(bit);
    auto tutor_moves = code::original_tutor_moves();
    const bool code_tables = zx_mode && (cfg[O::TmMoves] || cfg[O::Tutors] || cfg[O::Pickup]);
    const code::Tables tables = code_tables ? code::find_tables(rom) : code::Tables{};
    code::Overlay tutor_overlay, pickup_overlay;
    bool tms_changed = false;
    if (code_tables) {
        constexpr int kFieldMoves[] = {15, 19, 57, 70, 91, 100, 127, 135, 148, 208, 230, 291};
        // Sorteo sin repetir: los huecos fijos conservan su movimiento; `good` es el porcentaje de buenos
        // movimientos de daño.
        const auto draw = [&](auto& slots, const std::vector<bool>& fixed, int good, bool no_breaking, bool keep_field,
                              std::set<int> avoid, const char* stream) {
            Rng rng(seed, stream);
            for (std::size_t k = 0; k < slots.size(); ++k) if (fixed[k]) avoid.insert(slots[k]);
            std::vector<int> any, damaging;
            for (const auto& m : c.moves) {
                if (m.id == kStruggle || blocked_in_run(c, m.id) || contains(cfg.move_exclude, m.id) || m.name.empty() ||
                    m.name == "-" || m.name == "---" || avoid.count(m.id) || (no_breaking && zx::game_breaking_move(m.id)) ||
                    (keep_field && among(kFieldMoves, m.id)))
                    continue;
                bool hm = false;
                for (int bit = 92; bit <= 97; ++bit) hm |= m.id == zx::original_machine_move(bit);
                if (hm) continue;
                any.push_back(m.id);
                if (zx::good_damaging(m)) damaging.push_back(m.id);
            }
            int drawn = 0;
            for (std::size_t k = 0; k < slots.size(); ++k) {
                if (fixed[k]) continue;
                auto& from = good && !damaging.empty() && rng.chance(static_cast<std::uint32_t>(good), 100) ? damaging : any;
                if (from.empty()) return -1;
                const auto pick = static_cast<std::size_t>(rng.below(static_cast<std::uint32_t>(from.size())));
                const int move = from[pick];
                slots[k] = move;
                any.erase(std::remove(any.begin(), any.end(), move), any.end());
                damaging.erase(std::remove(damaging.begin(), damaging.end(), move), damaging.end());
                ++drawn;
            }
            return drawn;
        };
        if (cfg[O::TmMoves]) {
            if (!tables.tm_address) { error = "No se encontró la lista de MT en el ARM9 de esta ROM."; return false; }
            std::vector<bool> fixed(machine_moves.size());
            for (int bit = 0; bit < zx::kMachineBits; ++bit)
                fixed[static_cast<std::size_t>(bit)] = zx::hm_bit(bit) ||
                    (cfg[O::TmKeepField] && among(kFieldMoves, machine_moves[static_cast<std::size_t>(bit)]));
            const int drawn = draw(machine_moves, fixed, cfg[O::TmGoodDamaging], cfg[O::TmNoGameBreaking] != 0,
                                   cfg[O::TmKeepField] != 0, {}, "zx/tm-moves");
            if (drawn < 0) { error = "No hay movimientos suficientes para las MT."; return false; }
            tms_changed = true;
            // En la Bolsa, cada MT describe su movimiento nuevo: la descripción del movimiento (banco 402) pasa a la
            // del objeto (banco 63). El runtime ajusta por anchura las líneas que no caben.
            constexpr std::size_t kItemDescriptions = 63, kMoveDescriptions = 402;
            if (d.text.files.size() > kMoveDescriptions) {
                auto descriptions = decode_gen5_raw(d.text.files[kItemDescriptions]);
                const auto move_descriptions = decode_gen5_raw(d.text.files[kMoveDescriptions]);
                for (int bit = 0; bit < zx::kMachineBits; ++bit) {
                    if (fixed[static_cast<std::size_t>(bit)]) continue;
                    const auto item = static_cast<std::size_t>(bit < 92 ? 328 + bit : 618 + (bit - 98));
                    const auto move = static_cast<std::size_t>(machine_moves[static_cast<std::size_t>(bit)]);
                    if (item < descriptions.size() && move < move_descriptions.size() && move_descriptions[move].size() > 1)
                        descriptions[item] = move_descriptions[move];
                }
                d.text.files[kItemDescriptions] = encode_gen5_raw(descriptions, d.text.files[kItemDescriptions]);
                text_changes.insert(kItemDescriptions);
            }
            summary.push_back("Movimientos de las MT: " + std::to_string(drawn) + " sorteados (MO intactas).");
        }
        if (cfg[O::Tutors]) {
            if (!tables.tutor_at || !code::load_overlay(rom, code::kTutorOverlay, tutor_overlay)) {
                error = "No se encontró la tabla de tutores en el overlay 36 de esta ROM.";
                return false;
            }
            std::vector<bool> fixed(tutor_moves.size());
            for (std::size_t k = 0; k < tutor_moves.size(); ++k)
                fixed[k] = cfg[O::TutorKeepField] && among(kFieldMoves, tutor_moves[k]);
            // No repiten las MT ni las MO de la partida.
            const std::set<int> machines(machine_moves.begin(), machine_moves.end());
            const int drawn = draw(tutor_moves, fixed, cfg[O::TutorGoodDamaging], cfg[O::TutorNoGameBreaking] != 0,
                                   cfg[O::TutorKeepField] != 0, machines, "zx/tutor-moves");
            if (drawn < 0) { error = "No hay movimientos suficientes para los tutores."; return false; }
            for (std::size_t k = 0; k < tutor_moves.size(); ++k)
                put32(tutor_overlay.image, *tables.tutor_at + k * code::kTutorEntrySize, static_cast<std::uint32_t>(tutor_moves[k]));
            summary.push_back("Movimientos de los tutores: " + std::to_string(drawn) + " sorteados.");
        }
        if (cfg[O::Pickup]) {
            if (!tables.pickup_at || !code::load_overlay(rom, code::kPickupOverlay, pickup_overlay)) {
                error = "No se encontró la tabla de Recogida en el overlay 166 de esta ROM.";
                return false;
            }
            std::vector<int> items;
            for (int item : pools.items)
                if (!(cfg[O::PickupBanBad] && zx::bad_item(item))) items.push_back(item);
            if (items.empty()) { error = "Ningún objeto cumple los filtros de Recogida."; return false; }
            Rng rng(seed, "zx/pickup");
            for (std::size_t k = 0; k < code::kPickupCount; ++k)
                put16(pickup_overlay.image, *tables.pickup_at + k * 2, static_cast<std::uint32_t>(rng.pick(items)));
            summary.push_back("Objetos de Recogida sorteados" + std::string(cfg[O::PickupBanBad] ? ", sin objetos malos." : "."));
        }
    }
    const zx::MachineMoves machine_scope(machine_moves, tutor_moves);

    // --- Compatibilidad con MT (las MO se conservan para no bloquear la historia) ---
    if (cfg[O::TmCompatibility] == 1) {
        Rng rng(seed, "tm");
        for (std::size_t i = 1; i < d.personal.files.size(); ++i) {
            auto& p = d.personal.files[i];
            if (p.size() != kPersonalSize) continue;
            auto form = form_rng(c, static_cast<int>(i), cfg, "tm");
            Rng& rolls = form ? *form : rng;
            int had = 0;
            for (int bit = 0; bit < 101; ++bit) if (bit < 92 || bit > 97) had += p[kTmAt + bit / 8] >> (bit % 8) & 1;
            const std::uint32_t chance = static_cast<std::uint32_t>(std::max(10, had * 100 / 95));
            for (int bit = 0; bit < 101; ++bit) {
                if (bit >= 92 && bit <= 97) continue;  // MO01–MO06
                auto& byte = p[kTmAt + static_cast<std::size_t>(bit / 8)];
                if (rolls.chance(chance, 100)) byte = static_cast<std::uint8_t>(byte | 1 << (bit % 8));
                else byte = static_cast<std::uint8_t>(byte & ~(1 << (bit % 8)));
            }
        }
        changed.insert(kPersonal);
        summary.push_back("Compatibilidad con MT aleatoria (MO intactas).");
    }
    if (zx_mode) {
        const auto before = d.personal.build();
        zx::tm_compatibility(d.personal, c, d.learnsets, d.evolutions, cfg, summary);
        zx::tutor_compatibility(d.personal, c, d.learnsets, d.evolutions, cfg, summary);
        if (d.personal.build() != before) changed.insert(kPersonal);
    }

    // --- Entrenadores ---
    // Niveles máximos de los líderes tal como quedan en la partida (con «Nivel de entrenadores» de ZX aplicado).
    auto floor_caps = original_caps;
    if (badge && zx_mode && cfg[O::TrainerLevels])
        for (auto& cap : floor_caps) cap = std::clamp((cap * (100 + cfg[O::TrainerLevels]) + 50) / 100, 1, 100);
    if (badge) {
        changed.insert(kWild);  // también con encuentros dinámicos, donde las especies no se escriben pero los niveles sí
        // Salvajes +15 % de nivel en toda la ROM (a/1/2/7): el tramo de cada hueco ya se decidió con el nivel original.
        for (auto& f : d.wild.files)
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232)
                for (std::size_t slot = 0; slot < 56; ++slot) {
                    const std::size_t at = season + 8 + slot * 4;
                    if ((u16(f, at) & 0x7FF) == 0) continue;
                    // Zonas de la 5.ª medalla en adelante: ningún salvaje por debajo del nivel 38 (con el 15 % ya casi todos lo superan).
                    const bool late = badge_bucket(badges_at(original_caps, std::max<int>(f[at + 2], f[at + 3]))) >= 2;
                    // Todos los salvajes suben además lo mismo que los entrenadores (Nivel de entrenadores de ZX), para no quedarse lejos
                    // del nivel de los líderes.
                    // Por encima del último líder (zonas de después de la Liga) solo el 15 %: no tendría sentido pasar de los campeones.
                    const int percent = std::max<int>(f[at + 2], f[at + 3]) > original_caps[7]
                        ? kWildLevelPercent : (zx_mode ? kWildLevelPercent * (100 + cfg[O::TrainerLevels]) * kWildTrainerZonePercent / 10000 : kWildLevelPercent);
                    for (std::size_t k = 2; k <= 3; ++k)
                        if (f[at + k] > 0)
                            f[at + k] = static_cast<std::uint8_t>(std::clamp((f[at + k] * percent + 50) / 100, late ? kLateWildMinLevel : 1, 100));
                }
    }
    std::map<int, int> caps;  // entrenador → nivel máximo del equipo original (Level Caps informativo)
    std::set<int> boss_ids;   // jefes con equipo, movimientos y objetos reforzados (dificultad por medallas)
    {
        Rng rng(seed, "trainers");
        Rng items(seed, "trainer-items");
        Rng move_guard(seed, "trainer-move-guard");
        int mons = 0, blocked = 0, rival_mons = 0, extras = 0;
        std::array<int, 3> starter_families{};
        std::map<int, unsigned> rival_variants;
        if (out.starters[0]) {
            for (std::size_t i = 0; i < starter_families.size(); ++i) {
                // Familias de la ROM original: las evoluciones aleatorias de ZX no cambian a quién lleva el rival.
                const auto* base = find_species(catalog, starters[i]);
                if (!base) { error = "No se pudo verificar el inicial original del rival."; return false; }
                starter_families[i] = base->family;
            }
            for (int first : kRivalBattles) {
                for (int t = first; t < first + 3; ++t) rival_variants.emplace(t, 0);
            }
        }
        std::set<int> eligible;
        for (const auto* species : pools.species) eligible.insert(species->id);
        // Opciones de ZX: especies sin legendarios, Pokémon únicos de la Liga, objetos y Superguarda temprana.
        const auto trainer_class = [&](std::size_t t) { return d.trainers.files[t].size() >= kTrainerRecordSize ? d.trainers.files[t][1] : -1; };
        const auto trainer_pool = zx_mode && cfg[O::TrainerNoLegendaries] ? no_legendaries(pools.species) : pools.species;
        if (zx_mode && trainer_pool.empty()) { error = "No hay especies para los entrenadores que cumplan los filtros."; return false; }
        std::map<int, int> usage;
        std::set<int> league_reserved;
        std::map<std::size_t, std::vector<int>> league_forced;
        if (zx_mode && cfg[O::LeagueUnique]) {
            Rng league(seed, "zx/league-unique");
            for (std::size_t t = 1; t < d.trainers.files.size(); ++t) {
                if (!among(kLeagueClasses, trainer_class(t))) continue;
                auto& list = league_forced[t];
                for (int k = 0; k < cfg[O::LeagueUnique]; ++k) {
                    std::vector<int> free;
                    for (auto* p : trainer_pool) if (!league_reserved.count(p->id)) free.push_back(p->id);
                    if (free.empty()) break;
                    const int picked = league.pick(free);
                    league_reserved.insert(picked);
                    list.push_back(picked);
                }
            }
        }
        std::vector<int> trainer_items;
        if (zx_mode)
            for (int id : pools.items)
                if ((!cfg[O::ItemsConsumable] || zx::consumable_item(id)) && (!cfg[O::ItemsSensible] || !zx::bad_item(id)))
                    trainer_items.push_back(id);
        const auto wonder_guard = [&](int species) {
            if (species < 0 || static_cast<std::size_t>(species) >= d.personal.files.size()) return false;
            const auto& p = d.personal.files[static_cast<std::size_t>(species)];
            return p.size() >= kPersonalSize && (p[kAbilityAt] == kWonderGuard || p[kAbilityAt + 1] == kWonderGuard ||
                                                 p[kAbilityAt + 2] == kWonderGuard);
        };
        int zx_items = 0, doubles = 0, evolved = 0;
        std::vector<std::size_t> regular_trainers;
        std::set<int> special_classes;
        for (std::size_t t = 1; t < d.trainers.files.size() && t < d.mons.files.size(); ++t) {
            auto& tr = d.trainers.files[t];
            auto& raw = d.mons.files[t];
            if (tr.size() < kTrainerRecordSize) continue;
            const bool boss = among(kBosses, static_cast<int>(t));
            const bool rival_battle = std::any_of(std::begin(kRivalBattles), std::end(kRivalBattles), [t](int first) {
                return t >= static_cast<std::size_t>(first) && t < static_cast<std::size_t>(first + 3);
            });
            auto rival = rival_variants.find(static_cast<int>(t));
            const int cls = tr[1];
            const bool boss_class = boss || among(kBossClasses, cls);
            const bool important = !boss_class && (rival_battle || among(kImportantClasses, cls));
            if (boss_class || important) special_classes.insert(cls);
            else regular_trainers.push_back(t);
            // Dificultad por medallas: líderes, Alto Mando y campeón (todos menos «Solo Metrónomo») llevan seis Pokémon, salvo
            // los dos primeros líderes. Del tipo del jefe, movimientos con calidad y un objeto a juego.
            const bool boss_overhaul = badge && boss_class && !(zx_mode && cfg[O::Moves] == 3);
            const bool early_leader = t == static_cast<std::size_t>(kLeaders[0]) || t == static_cast<std::size_t>(kLeaders[1]);
            if (boss_overhaul) boss_ids.insert(static_cast<int>(t));
            // Líderes de gimnasio (primer combate y revancha): equipo sin tipo temático, completamente evolucionado desde el
            // nivel 36 y con megaevolución asegurada.
            const bool gym_leader = boss_overhaul && std::find(std::begin(kBosses), std::begin(kBosses) + 16, static_cast<int>(t)) != std::begin(kBosses) + 16;
            const bool has_items = tr[0] & 2, has_moves = tr[0] & 1;
            const std::size_t stride = 8 + (has_items ? 2 : 0) + (has_moves ? 8 : 0);
            const int count = tr[3];
            if (raw.size() < stride * static_cast<std::size_t>(count)) continue;
            struct Mon { Bytes base; int item = 0; std::array<int, 4> moves{}; };
            std::vector<Mon> team;
            for (int k = 0; k < count; ++k) {
                const std::size_t at = static_cast<std::size_t>(k) * stride;
                Mon m{Bytes(raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + 8))};
                if (has_items) m.item = u16(raw, at + 8);
                if (has_moves) for (int j = 0; j < 4; ++j) m.moves[static_cast<std::size_t>(j)] = u16(raw, at + 8 + (has_items ? 2 : 0) + static_cast<std::size_t>(j) * 2);
                team.push_back(std::move(m));
            }
            if (zx_mode && cfg[O::TrainerLevels])
                for (auto& m : team)
                    put16(m.base, 2, static_cast<std::uint32_t>(std::clamp((u16(m.base, 2) * (100 + cfg[O::TrainerLevels]) + 50) / 100, 1, 100)));
            // Dificultad por medallas: un entrenador normal que sale justo por debajo del nivel máximo de un líder (los de las
            // zonas que se abren al ganarle, como el Monte Reversia) no puede quedarse por debajo de ese nivel. Se sube el
            // equipo entero lo justo para que su mejor Pokémon llegue al nivel del líder.
            if (badge && !boss_class && !among(kLeaders, static_cast<int>(t))) {
                int top = 0;
                for (const auto& m : team) top = std::max(top, static_cast<int>(u16(m.base, 2)));
                int floor_level = 0;
                for (int cap : floor_caps)
                    if (cap > top && top * 100 >= cap * 91 && (floor_level == 0 || cap < floor_level)) floor_level = cap;
                if (floor_level > 0)
                    for (auto& m : team)
                        put16(m.base, 2, static_cast<std::uint32_t>(std::min(100, static_cast<int>(u16(m.base, 2)) + floor_level - top)));
            }
            if (among(kLeaders, static_cast<int>(t))) {
                int top = 0;
                for (const auto& m : team) top = std::max(top, static_cast<int>(u16(m.base, 2)));
                caps[static_cast<int>(t)] = top;
            }
            const int difficulty = cfg[O::TrainerDifficulty];
            const bool randomize = difficulty > 0;
            const int minimum = tr[2] == 1 ? 2 : tr[2] >= 2 ? 3 : 1;
            const int limit = cfg[O::TrainerSize] ? std::max(minimum, cfg[O::TrainerSize]) : 6;
            if (beta2) {
                // Se conserva completo el equipo base del rival por su vínculo con el inicial.
                if (!rival_battle && !boss_overhaul && static_cast<int>(team.size()) > limit) team.resize(limit);
            } else if (randomize && cfg[O::TrainerSize] && rival == rival_variants.end() &&
                       !(boss && cfg[O::TrainerBosses]) && !team.empty()) {
                while (static_cast<int>(team.size()) < limit) team.push_back(team.back());
                while (static_cast<int>(team.size()) > limit && static_cast<int>(team.size()) > minimum) team.pop_back();
            }
            const auto ace = std::max_element(team.begin(), team.end(), [](const Mon& a, const Mon& b) {
                return u16(a.base, 2) < u16(b.base, 2);
            });
            const Bytes extra_template = ace == team.end() ? Bytes{} : ace->base;
            const bool high = difficulty == 2 && !(boss && cfg[O::TrainerBosses]);
            // «Por tipo»: un tipo por entrenador (con «gimnasios y Alto Mando», solo los jefes).
            int theme = -1;
            if (zx_mode && !gym_leader && (difficulty == 6 || (difficulty == 7 && boss_class))) {
                Rng themes(seed, "zx/trainer-type/" + std::to_string(t));
                if (cfg[O::TrainerTypeWeight]) {
                    const auto* p = themes.pick(trainer_pool);
                    theme = p->types[themes.below(2)];
                } else {
                    theme = themes.pick(zx::type_ids(cfg));
                }
            }
            // Líderes y Alto Mando: el tipo que más aparece en su equipo original es su tema.
            int boss_theme = -1;
            if (boss_overhaul && !gym_leader && cls != 193) {
                std::array<int, 32> seen{};
                for (const auto& m : team)
                    if (const auto* o = find_species(catalog, u16(m.base, 4))) {
                        ++seen[static_cast<std::size_t>(o->types[0] & 31)];
                        if (o->types[1] != o->types[0]) ++seen[static_cast<std::size_t>(o->types[1] & 31)];
                    }
                const auto best = std::max_element(seen.begin(), seen.end());
                if (*best >= 2) boss_theme = static_cast<int>(best - seen.begin());
            }
            const auto choose = [&](Rng& rolls, const SpeciesEntry* original, int level = 0) {
                const int bst = original ? original->bst : 400;
                const double lo = high ? 1.1 : 0.9, hi = high ? 1.3 : 1.1;
                // Tres de cada cuatro Pokémon de un líder o del Alto Mando son de su tipo.
                const int type_goal = theme >= 0 ? theme : (boss_theme >= 0 && rolls.chance(3, 4) ? boss_theme : -1);
                if (zx_mode) {
                    const auto build = [&](int type) {
                        std::vector<const SpeciesEntry*> out;
                        for (auto* p : trainer_pool) {
                            if (league_reserved.count(p->id)) continue;
                            if (type >= 0 && p->types[0] != type && p->types[1] != type) continue;
                            if (cfg[O::TrainerNoEarlyWonderGuard] && level < 20 && wonder_guard(p->id)) continue;
                            out.push_back(p);
                        }
                        return out;
                    };
                    auto candidates = build(type_goal);
                    if (candidates.empty()) candidates = build(-1);
                    if (candidates.empty()) return 0;
                    if (cfg[O::Progressive] && original) return pick_progressive(rolls, candidates, *original, true, lo, hi);
                    if (difficulty <= 2) return pick_similar(rolls, candidates, bst, lo, hi);
                    if (difficulty == 4) {
                        // Distribución uniforme: siempre entre las especies menos usadas hasta ahora.
                        int least = INT_MAX;
                        for (auto* p : candidates) least = std::min(least, usage[p->id]);
                        std::vector<const SpeciesEntry*> rare;
                        for (auto* p : candidates) if (usage[p->id] == least) rare.push_back(p);
                        const int chosen = cfg[O::TrainerSimilar] ? pick_similar(rolls, rare, bst) : rolls.pick(rare)->id;
                        ++usage[chosen];
                        return chosen;
                    }
                    if (cfg[O::TrainerSimilar]) return pick_similar(rolls, candidates, bst);
                    return rolls.pick(candidates)->id;
                }
                std::vector<const SpeciesEntry*> typed;
                if (type_goal >= 0)
                    for (auto* p : pools.species) if (p->types[0] == type_goal || p->types[1] == type_goal) typed.push_back(p);
                const auto& source = typed.empty() ? pools.species : typed;
                if (cfg[O::Progressive] && original) return pick_progressive(rolls, source, *original, true, lo, hi);
                return pick_similar(rolls, source, bst, lo, hi);
            };
            for (auto& m : team) {
                const auto* original = find_species(c, u16(m.base, 4));
                const auto* rom_original = find_species(catalog, u16(m.base, 4));
                auto starter = starter_families.end();
                if (rom_original && rival != rival_variants.end())
                    starter = std::find(starter_families.begin(), starter_families.end(), rom_original->family);
                const bool rival_starter = starter != starter_families.end();
                if (rival_starter || randomize) {
                    int chosen;
                    if (rival_starter) {
                        const auto variant = static_cast<std::size_t>(starter - starter_families.begin());
                        if (rival->second) { error = "Equipo de rival ambiguo en esta revisión."; return false; }
                        rival->second = 1u << variant;
                        chosen = out.starters[variant];
                        ++rival_mons;
                    } else if (const auto lf = league_forced.find(t); lf != league_forced.end() &&
                               static_cast<std::size_t>(&m - team.data()) + lf->second.size() >= team.size()) {
                        // Los últimos Pokémon de cada miembro de la Liga son los suyos únicos.
                        chosen = lf->second[team.size() - 1 - static_cast<std::size_t>(&m - team.data())];
                    } else {
                        chosen = choose(rng, original, u16(m.base, 2));
                        if (!chosen || (cfg[O::Progressive] && !original)) {
                            error = "No hay candidatos progresivos para el entrenador " + std::to_string(t) + ". Revisa los filtros.";
                            return false;
                        }
                    }
                    const int stages = rival_starter ? rom_original->stage : cfg[O::TrainerEvolution] ? 3 : 0;
                    if (stages) {
                        // Evoluciona por nivel mientras el nivel del entrenador lo permita.
                        const int level = u16(m.base, 2);
                        for (int step = 0; step < stages; ++step) {
                            if (chosen >= static_cast<int>(d.evolutions.files.size())) break;
                            const auto& e = d.evolutions.files[static_cast<std::size_t>(chosen)];
                            int next = 0;
                            for (int k = 0; k < 7 && k * 6 + 6 <= static_cast<int>(e.size()); ++k)
                                if (u16(e, static_cast<std::size_t>(k) * 6) == 4 && u16(e, static_cast<std::size_t>(k) * 6 + 2) <= level) next = u16(e, static_cast<std::size_t>(k) * 6 + 4);
                            if (!eligible.count(next)) break;
                            if (!rival_starter && cfg[O::Progressive] && original &&
                                !within_progression(*find_species(c, next), *original, high ? 1.3 : 1.1)) break;
                            chosen = next;
                        }
                    }
                    if (zx_mode && cfg[O::TrainerFullyEvolved] && !rival_starter && u16(m.base, 2) >= cfg[O::TrainerFullyEvolved]) {
                        Rng evo(seed, "zx/fully-evolved/" + std::to_string(t) + "/" + std::to_string(&m - team.data()));
                        for (int step = 0; step < 3; ++step) {
                            if (chosen >= static_cast<int>(d.evolutions.files.size())) break;
                            const auto& e = d.evolutions.files[static_cast<std::size_t>(chosen)];
                            std::vector<int> targets;
                            for (int k = 0; k < 7 && k * 6 + 6 <= static_cast<int>(e.size()); ++k) {
                                const int target = u16(e, static_cast<std::size_t>(k) * 6 + 4);
                                if (u16(e, static_cast<std::size_t>(k) * 6) && eligible.count(target) && !contains(targets, target)) targets.push_back(target);
                            }
                            if (targets.empty()) break;
                            chosen = evo.pick(targets);
                            ++evolved;
                        }
                    }
                    put16(m.base, 4, static_cast<std::uint32_t>(chosen));
                    put16(m.base, 6, 0);
                    m.base[1] = static_cast<std::uint8_t>(m.base[1] & 0x0F);  // habilidad 0 = la del sorteo
                    if (rival_starter && has_moves && !randomize)
                        m.moves = level_moves(d, chosen, u16(m.base, 2));
                    ++mons;
                }
                if (has_items && cfg[O::Held] && m.item && eligible_item(m.item)) m.item = items.pick(pools.items);
                if (!randomize) for (auto& move : m.moves) {
                    if (!blocked_in_run(c, move)) continue;
                    move = replace_banned_move(move_guard, pools);
                    if (!move) {
                        error = "No hay un movimiento ofensivo elegible para sustituir un movimiento vetado de entrenador.";
                        return false;
                    }
                    ++blocked;
                }
            }
            int extra_count = cfg[O::TrainerExtras] && (boss || rival_battle) ? cfg[O::TrainerExtras] : 0;
            if (zx_mode)
                extra_count = std::max(extra_count, boss_class ? cfg[O::ExtrasBoss] : important ? cfg[O::ExtrasImportant] : cfg[O::ExtrasRegular]);
            if (boss_overhaul && !early_leader) extra_count = std::max(extra_count, 6 - static_cast<int>(team.size()));
            if (extra_count && !extra_template.empty()) {
                const auto* original = find_species(c, u16(extra_template, 4));
                Rng rolls(seed, "trainer-extras/" + std::to_string(t));
                const auto target = std::min<std::size_t>(6, team.size() + static_cast<std::size_t>(extra_count));
                while (team.size() < target) {
                    const int chosen = choose(rolls, original, u16(extra_template, 2));
                    if (!chosen || (cfg[O::Progressive] && !original)) {
                        error = "No hay especies elegibles para los miembros extra del entrenador " + std::to_string(t) + ".";
                        return false;
                    }
                    Mon member{extra_template};
                    if (boss_overhaul) {
                        // Los miembros añadidos van un poco por debajo del as, dentro del rango del equipo.
                        int low = 100, top = 0;
                        for (const auto& o : team) { low = std::min(low, static_cast<int>(u16(o.base, 2))); top = std::max(top, static_cast<int>(u16(o.base, 2))); }
                        put16(member.base, 2, static_cast<std::uint32_t>(std::clamp(top - 1 - static_cast<int>(team.size() % 3), low, top)));
                    }
                    put16(member.base, 4, static_cast<std::uint32_t>(chosen));
                    put16(member.base, 6, 0);
                    member.base[1] &= 0x0F;
                    if (has_moves && !randomize) {
                        member.moves = level_moves(d, chosen, u16(member.base, 2));
                        if (!member.moves[0]) member.moves[0] = replace_banned_move(move_guard, pools);
                        if (!member.moves[0]) { error = "No hay movimientos válidos para un miembro extra."; return false; }
                    }
                    team.push_back(std::move(member));
                    ++extras;
                }
            }
            if (boss_overhaul) {
                // Sin especies repetidas en un equipo de jefe (se vuelve a sortear la repetida).
                std::set<int> seen_species;
                Rng again(seed, "boss-unique/" + std::to_string(t));
                const auto* ace_original = find_species(c, u16(extra_template, 4));
                for (auto& m : team) {
                    for (int attempt = 0; attempt < 12 && seen_species.count(u16(m.base, 4)); ++attempt) {
                        const int other = choose(again, ace_original, u16(m.base, 2));
                        if (other) put16(m.base, 4, static_cast<std::uint32_t>(other));
                    }
                    seen_species.insert(u16(m.base, 4));
                }
            }
            if (gym_leader) {
                // Desde el nivel 36 los Pokémon de un líder están completamente evolucionados (también los miembros añadidos).
                constexpr int kLeaderFullyEvolvedLevel = 36;
                Rng evo(seed, "leader-fully-evolved/" + std::to_string(t));
                for (auto& m : team) {
                    if (static_cast<int>(u16(m.base, 2)) < kLeaderFullyEvolvedLevel) continue;
                    int chosen = u16(m.base, 4);
                    const int first = chosen;
                    for (int step = 0; step < 3; ++step) {
                        if (chosen >= static_cast<int>(d.evolutions.files.size())) break;
                        const auto& e = d.evolutions.files[static_cast<std::size_t>(chosen)];
                        std::vector<int> targets;
                        for (int k = 0; k < 7 && k * 6 + 6 <= static_cast<int>(e.size()); ++k) {
                            const int target = u16(e, static_cast<std::size_t>(k) * 6 + 4);
                            if (u16(e, static_cast<std::size_t>(k) * 6) && eligible.count(target) && !contains(targets, target)) targets.push_back(target);
                        }
                        if (targets.empty()) break;
                        chosen = evo.pick(targets);
                        ++evolved;
                    }
                    if (chosen != first) {
                        put16(m.base, 4, static_cast<std::uint32_t>(chosen));
                        put16(m.base, 6, 0);
                    }
                }
            }
            if (boss_overhaul)  // el as queda el último, como en el juego original
                std::stable_sort(team.begin(), team.end(), [](const Mon& a, const Mon& b) { return u16(a.base, 2) < u16(b.base, 2); });
            // Objetos por clase de entrenador (ZX).
            const bool give_items = zx_mode && !trainer_items.empty() &&
                ((boss_class && cfg[O::ItemsBoss]) || (important && cfg[O::ItemsImportant]) || (!boss_class && !important && cfg[O::ItemsRegular]));
            if (give_items) {
                Rng held(seed, "zx/trainer-held/" + std::to_string(t));
                const auto top = std::max_element(team.begin(), team.end(), [](const Mon& a, const Mon& b) { return u16(a.base, 2) < u16(b.base, 2); });
                for (auto& m : team)
                    if (!cfg[O::ItemsHighest] || &m == &*top) { m.item = held.pick(trainer_items); ++zx_items; }
            }
            const bool with_items = has_items || give_items || boss_overhaul;
            if (boss_overhaul) for (auto& m : team) m.item = 0;  // se eligen al final, con los movimientos definitivos
            // Mejores movimientos (se rellenan al final, ver better_moves) o solo Metrónomo (ZX).
            const bool metronome = zx_mode && cfg[O::Moves] == 3, better = better_moves;
            for (auto& m : team) {
                if (metronome) m.moves = {kMetronome, 0, 0, 0};
                else if (better || boss_overhaul) m.moves = {};
            }
            if (zx_mode && cfg[O::DoubleBattles] && tr[2] == 0 && team.size() >= 2) { tr[2] = 1; ++doubles; }
            // Con especies nuevas, los movimientos fijos ya no corresponden: se usan los del nivel (sin OHKO).
            const bool keep_moves = metronome || better || boss_overhaul || (has_moves && !randomize);
            tr[0] = static_cast<std::uint8_t>((tr[0] & ~3) | (keep_moves ? 1 : 0) | (with_items ? 2 : 0));
            tr[3] = static_cast<std::uint8_t>(team.size());
            Bytes rebuilt;
            for (const auto& m : team) {
                rebuilt.insert(rebuilt.end(), m.base.begin(), m.base.end());
                if (with_items) { rebuilt.push_back(m.item & 0xFF); rebuilt.push_back(m.item >> 8); }
                if (keep_moves) for (int move : m.moves) { rebuilt.push_back(move & 0xFF); rebuilt.push_back(move >> 8); }
            }
            raw = std::move(rebuilt);
        }
        if (!rival_variants.empty()) {
            for (int first : kRivalBattles) {
                const unsigned a = rival_variants.at(first), b = rival_variants.at(first + 1), c = rival_variants.at(first + 2);
                if (!a || !b || !c || (a | b | c) != 7) {
                    error = "No se pudieron verificar las tres variantes de un combate del rival.";
                    return false;
                }
            }
            summary.push_back("Variantes del inicial del rival enlazadas: " + std::to_string(rival_mons) + ".");
        }
        if (zx_mode && (cfg[O::TrainerNames] || cfg[O::TrainerClassNames])) {
            // Nombres barajados entre entrenadores normales; nombres de clase entre clases normales.
            const auto shuffle_bank = [&](std::size_t bank, const std::vector<std::size_t>& rows, const char* stream) {
                if (bank >= d.text.files.size()) return false;
                auto strings = decode_gen5_raw(d.text.files[bank]);
                std::vector<std::size_t> valid;
                for (auto r : rows) if (r < strings.size() && strings[r].size() > 1) valid.push_back(r);
                std::vector<std::vector<std::uint16_t>> values;
                for (auto r : valid) values.push_back(strings[r]);
                Rng names(seed, stream);
                names.shuffle(values);
                for (std::size_t k = 0; k < valid.size(); ++k) strings[valid[k]] = values[k];
                d.text.files[bank] = encode_gen5_raw(strings, d.text.files[bank]);
                text_changes.insert(bank);
                return true;
            };
            if (cfg[O::TrainerNames] && shuffle_bank(kTrainerNames, regular_trainers, "zx/trainer-names"))
                summary.push_back("Nombres de entrenador barajados: " + std::to_string(regular_trainers.size()) + ".");
            if (cfg[O::TrainerClassNames]) {
                std::set<std::size_t> classes;
                for (auto t : regular_trainers) if (const int k = trainer_class(t); k > 1 && !special_classes.count(k)) classes.insert(static_cast<std::size_t>(k));
                if (shuffle_bank(kTrainerClassNames, std::vector<std::size_t>(classes.begin(), classes.end()), "zx/trainer-class-names"))
                    summary.push_back("Nombres de clase barajados: " + std::to_string(classes.size()) + ".");
            }
        }
        if (zx_items) summary.push_back("Objetos para entrenadores: " + std::to_string(zx_items) + ".");
        if (doubles) summary.push_back("Combates dobles: " + std::to_string(doubles) + " entrenadores.");
        if (evolved) summary.push_back("Evoluciones completas por nivel: " + std::to_string(evolved) + ".");
        if (better_moves) summary.push_back("Entrenadores con movimientos mejorados de forma moderada.");
        if (mons || blocked || extras || (beta2 && cfg[O::TrainerSize]) || cfg[O::Held] || zx_mode || !boss_ids.empty()) {
            changed.insert(kTrainers);
            changed.insert(kTrainerMons);
        }
        if (extras) summary.push_back("Entrenadores importantes: " + std::to_string(extras) + " miembros adicionales.");
        if (mons) summary.push_back("Entrenadores: " + std::to_string(mons) + " Pokémon sustituidos.");
        if (blocked) summary.push_back("OHKO y Metrónomo retirados de equipos fijos: " + std::to_string(blocked) + ".");
    }

    // Los equipos fijos tienen sus propias tablas, incluidos los que se prestan al jugador.
    // Se aplica el veto preservando especies, objetos, orden e índices de cada archivo.
    int facility_blocked = 0;
    for (std::size_t i = 0; i < kFacilityTeams.size(); ++i) {
        int table_blocked = 0;
        const auto* path = kFacilityTeams[i];
        Rng guard(seed, path);
        for (auto& entry : d.facility_teams[i].files) {
            if (!u16(entry, 0)) continue;
            std::array<int, kFacilityMoves.size()> moves{};
            for (std::size_t slot = 0; slot < moves.size(); ++slot)
                moves[slot] = u16(entry, kFacilityMoves[slot]);
            for (std::size_t slot = 0; slot < moves.size(); ++slot) {
                if (!blocked_in_run(c, moves[slot])) continue;
                const int replacement = replace_banned_move(guard, pools, moves);
                if (!replacement) {
                    error = "No hay un movimiento ofensivo elegible para un equipo fijo.";
                    return false;
                }
                moves[slot] = replacement;
                put16(entry, kFacilityMoves[slot], static_cast<std::uint32_t>(replacement));
                ++table_blocked;
            }
        }
        if (table_blocked) changed.insert(path);
        facility_blocked += table_blocked;
    }
    if (facility_blocked)
        summary.push_back("OHKO y Metrónomo retirados de equipos fijos especiales: " + std::to_string(facility_blocked) + ".");

    // --- Objetos ---
    {
        Rng rng(seed, "items");
        std::vector<ItemRef> tms, ground_refs, lucky;
        const auto item_at = [&](const ItemRef& r) -> int {
            return u16(d.scripts.files[r.file], r.at);
        };
        const auto write_item = [&](const ItemRef& r, int id) {
            put16(d.scripts.files[r.file], r.at, static_cast<std::uint32_t>(id));
        };
        if (cfg[O::Ground] || cfg[O::Tms]) {
            const auto refs = field_items(d);
            int ground = 0;
            for (const auto& r : refs) {
                auto& s = d.scripts.files[static_cast<std::size_t>(r.file)];
                const int item = u16(s, static_cast<std::size_t>(r.at));
                if (is_tm_item(item)) { tms.push_back(r); continue; }
                if (zx_mode && cfg[O::NoFreeLuckyEgg] && item == zx::kLuckyEgg) lucky.push_back(r);
                if (zx_mode) { if (cfg[O::Ground] && eligible_item(item)) ground_refs.push_back(r); continue; }
                if (cfg[O::Ground] && eligible_item(item)) { put16(s, static_cast<std::size_t>(r.at), static_cast<std::uint32_t>(rng.pick(pools.items))); ++ground; }
            }
            if (!ground_refs.empty()) {
                // ZX: aleatorios, barajar los existentes o distribución uniforme; sin objetos malos si se pide.
                std::vector<int> pool;
                for (int id : pools.items) if (!cfg[O::GroundBanBad] || !zx::bad_item(id)) pool.push_back(id);
                if (pool.empty()) { error = "Ningún objeto del suelo cumple los filtros."; return false; }
                Rng field(seed, "zx/ground");
                std::vector<int> values;
                if (cfg[O::Ground] == 2) {
                    for (const auto& r : ground_refs) values.push_back(item_at(r));
                    field.shuffle(values);
                }
                std::map<int, int> used;
                for (std::size_t k = 0; k < ground_refs.size(); ++k) {
                    int chosen;
                    if (cfg[O::Ground] == 2) chosen = values[k];
                    else if (cfg[O::Ground] == 3) {
                        int least = INT_MAX;
                        for (int id : pool) least = std::min(least, used[id]);
                        std::vector<int> rare;
                        for (int id : pool) if (used[id] == least) rare.push_back(id);
                        chosen = field.pick(rare);
                        ++used[chosen];
                    } else chosen = field.pick(pool);
                    write_item(ground_refs[k], chosen);
                    ++ground;
                }
            }
            if (cfg[O::Tms] && !tms.empty()) {
                // Las MT del suelo se reparten entre las mismas posiciones: ninguna se pierde; las MO no se mueven.
                std::vector<int> values;
                for (const auto& r : tms) values.push_back(u16(d.scripts.files[static_cast<std::size_t>(r.file)], static_cast<std::size_t>(r.at)));
                rng.shuffle(values);
                if (!cfg[O::Gifts])
                    for (std::size_t k = 0; k < tms.size(); ++k) write_item(tms[k], values[k]);
            }
            changed.insert(kScripts);
            summary.push_back("Objetos del suelo: " + std::to_string(ground) + " sustituidos" +
                              (cfg[O::Tms] && !cfg[O::Gifts] ? ", MT barajadas." : "."));
        }
        if (cfg[O::Gifts]) {
            const auto gifts = gift_items(d);
            Narc original_items, current_items;
            if (gifts.empty() || !original_item_data(rom, original_items) ||
                !load_narc(rom, kItemData, current_items, error)) {
                if (error.empty()) error = "No se pudieron verificar los regalos o los objetos originales de la ROM.";
                return false;
            }
            const auto key = [&](int id) {
                if (id < 1 || static_cast<std::size_t>(id) >= original_items.files.size()) return false;
                const auto& row = original_items.files[id];
                return row.size() >= 10 && ((u16(row, 8) >> 7) & 15) == 4;
            };
            std::set<int> reserved;
            for (const auto& r : gifts) if (key(item_at(r))) reserved.insert(item_at(r));
            std::vector<int> reward_pool;
            for (int id : pools.items)
                if (!reserved.count(id) && ordinary_item(current_items, id)) reward_pool.push_back(id);
            if (reward_pool.size() < 2) { error = "No hay suficientes objetos normales para sortear los regalos."; return false; }
            Rng rewards(seed, "item-rewards");
            std::map<std::pair<int, int>, int> assigned;
            int count = 0;
            for (const auto& r : gifts) {
                const int item = item_at(r);
                if (is_tm_item(item)) { tms.push_back(r); continue; }
                if (!ordinary_item(original_items, item) &&
                    !(item >= 639 && eligible_item(item) && ordinary_item(current_items, item))) continue;
                // Two alternative branches of the same script can award the same gift.
                const auto [it, first] = assigned.try_emplace({r.file, item}, 0);
                if (first) {
                    const auto duplicate = std::lower_bound(reward_pool.begin(), reward_pool.end(), item);
                    const bool skip = duplicate != reward_pool.end() && *duplicate == item;
                    auto index = static_cast<std::size_t>(rewards.below(static_cast<std::uint32_t>(reward_pool.size() - skip)));
                    if (skip && index >= static_cast<std::size_t>(duplicate - reward_pool.begin())) ++index;
                    it->second = reward_pool[index];
                    gift_dialogue(d, story_changes, r.file, item);
                }
                write_item(r, it->second);
                ++count;
            }
            if (count) changed.insert(kScripts);
            summary.push_back("Regalos y premios: " + std::to_string(count) + " entregas con objetos aleatorios.");
            if (beta2) {
                Rng trainer_rewards(seed, "trainer-rewards");
                int trainer_count = 0;
                for (auto& trainer : d.trainers.files) {
                    if (trainer.size() != kTrainerRecordSize || !trainer[3]) continue;
                    const int item = u16(trainer, kTrainerReward);
                    if (key(item) || (!ordinary_item(original_items, item) &&
                        !(item >= 639 && eligible_item(item) && ordinary_item(current_items, item)))) continue;
                    const auto duplicate = std::lower_bound(reward_pool.begin(), reward_pool.end(), item);
                    const bool skip = duplicate != reward_pool.end() && *duplicate == item;
                    auto index = static_cast<std::size_t>(trainer_rewards.below(
                        static_cast<std::uint32_t>(reward_pool.size() - skip)));
                    if (skip && index >= static_cast<std::size_t>(duplicate - reward_pool.begin())) ++index;
                    put16(trainer, kTrainerReward, static_cast<std::uint32_t>(reward_pool[index]));
                    ++trainer_count;
                }
                if (trainer_count) changed.insert(kTrainers);
                summary.push_back("Premios de combate: " + std::to_string(trainer_count) + " entrenadores.");
            }
            if (cfg[O::Tms] && !tms.empty()) {
                // Use one permutation for gifts and ground slots. Duplicate branches keep the same TM.
                std::map<int, int> permutation;
                for (const auto& r : tms) permutation.try_emplace(item_at(r), 0);
                std::vector<int> values;
                for (const auto& entry : permutation) values.push_back(entry.first);
                Rng machines(seed, "tm-rewards");
                machines.shuffle(values);
                auto value = values.begin();
                for (auto& entry : permutation) entry.second = *value++;
                for (const auto& r : tms) {
                    const int previous = item_at(r), assigned = permutation.at(previous);
                    if (assigned == previous) continue;
                    write_item(r, assigned);
                    gift_dialogue(d, story_changes, r.file, previous);
                }
                changed.insert(kScripts);
                summary.push_back("MT en premios y en el suelo: " + std::to_string(tms.size()) + " entregas barajadas.");
            }
        }
        if (zx_mode && cfg[O::NoFreeLuckyEgg]) {
            // El Huevo Suerte del suelo y de los regalos pasa a ser otro objeto.
            for (const auto& r : gift_items(d)) if (item_at(r) == zx::kLuckyEgg) lucky.push_back(r);
            Rng egg(seed, "zx/no-free-lucky-egg");
            std::vector<int> pool;
            for (int id : pools.items) if (id != zx::kLuckyEgg) pool.push_back(id);
            for (const auto& r : lucky) if (item_at(r) == zx::kLuckyEgg && !pool.empty()) write_item(r, egg.pick(pool));
            if (!lucky.empty()) { changed.insert(kScripts); summary.push_back("Huevo Suerte de regalo sustituido: " + std::to_string(lucky.size()) + "."); }
        }
        if (zx_mode && cfg[O::WildItems] && !cfg[O::Held]) {
            // Objetos de los salvajes: común (50 %), raro (5 %) y de la hierba oscura, al azar.
            Rng wild_items(seed, "zx/wild-items");
            std::vector<int> pool;
            for (int id : pools.items) if (!cfg[O::WildBanBadItems] || !zx::bad_item(id)) pool.push_back(id);
            for (std::size_t i = 1; i < d.personal.files.size() && !pool.empty(); ++i) {
                auto& p = d.personal.files[i];
                if (p.size() != kPersonalSize) continue;
                for (int k = 0; k < 3; ++k)
                    put16(p, kHeldAt + static_cast<std::size_t>(k) * 2,
                          static_cast<std::uint32_t>(wild_items.chance(1, k == 1 ? 20 : 2) ? wild_items.pick(pool) : 0));
            }
            changed.insert(kPersonal);
            summary.push_back("Objetos de los salvajes aleatorios.");
        }
        if (cfg[O::Held]) {
            for (std::size_t i = 1; i < d.personal.files.size(); ++i) {
                auto& p = d.personal.files[i];
                if (p.size() != kPersonalSize) continue;
                for (int k = 0; k < 3; ++k) {
                    const int item = u16(p, kHeldAt + static_cast<std::size_t>(k) * 2);
                    if (item && eligible_item(item)) put16(p, kHeldAt + static_cast<std::size_t>(k) * 2, static_cast<std::uint32_t>(rng.pick(pools.items)));
                }
            }
            changed.insert(kPersonal);
            summary.push_back("Objetos equipados de salvajes y entrenadores aleatorios.");
        }
        if (cfg[O::Shops]) {
            std::vector<int> shop_items = pools.items;
            // Las semillas, la Gafa Protectora y los competitivos de la fase 5 se pueden obtener en el suelo y de Pokémon. Su venta queda pendiente
            // de precio, para que una tienda aleatoria no las ofrezca por cero.
            if (expansion_items.size() == 16 + 1024 * 8 && expansion_items[4] == 5) {
                const auto unsellable = [&](int id) {
                    if (id < 639 || id >= 1024) return false;
                    const auto kind = expansion_items[16 + 8 * id];
                    return kind >= kHeldElectricSeed && kind <= kHeldKindLast;
                };
                shop_items.erase(std::remove_if(shop_items.begin(), shop_items.end(), unsellable), shop_items.end());
            }
            // Ni ningún otro objeto ampliado con precio 0 en su fila de datos (los evolutivos de la fase 5 y la
            // Energía Potenciadora): sin precio decidido no se venden.
            if (!added_items.empty()) {
                Bytes raw;
                Narc rows;
                const auto id = rom.file_id("a/0/2/4");
                if (id && rom.read_file(*id, raw) && rows.parse(raw)) {
                    const auto free = [&](int item) {
                        return item >= 639 && static_cast<std::size_t>(item) < rows.files.size() &&
                               rows.files[static_cast<std::size_t>(item)].size() >= 2 &&
                               !u16(rows.files[static_cast<std::size_t>(item)], 0);
                    };
                    shop_items.erase(std::remove_if(shop_items.begin(), shop_items.end(), free), shop_items.end());
                }
            }
            if (zx_mode) {
                shop_items.erase(std::remove_if(shop_items.begin(), shop_items.end(), [&](int id) {
                    return (cfg[O::ShopBanOp] && zx::overpowered_item(id)) || (cfg[O::ShopBanBad] && zx::bad_item(id)) ||
                           (cfg[O::ShopBanRegular] && zx::regular_shop_item(id));
                }), shop_items.end());
                if (shop_items.empty()) { error = "Ningún objeto de tienda cumple los filtros."; return false; }
            }
            int count = 0;
            std::vector<std::pair<std::size_t, std::size_t>> slots;  // tienda y posición de cada artículo sorteable
            for (std::size_t s = 0; s < d.shops.files.size(); ++s)
                if (!among(kProtectedShops, static_cast<int>(s)))
                    for (std::size_t at = 0; at + 2 <= d.shops.files[s].size(); at += 2)
                        if (eligible_item(u16(d.shops.files[s], at))) slots.emplace_back(s, at);
            if (zx_mode && cfg[O::Shops] == 2) {
                // Barajar: los mismos artículos, en otras tiendas.
                Rng shuffle(seed, "zx/shops");
                std::vector<int> values;
                for (const auto& [s, at] : slots) values.push_back(u16(d.shops.files[s], at));
                shuffle.shuffle(values);
                for (std::size_t k = 0; k < slots.size(); ++k) put16(d.shops.files[slots[k].first], slots[k].second, static_cast<std::uint32_t>(values[k]));
                count = static_cast<int>(slots.size());
            }
            for (std::size_t s = 0; s < d.shops.files.size() && !(zx_mode && cfg[O::Shops] == 2); ++s) {
                if (among(kProtectedShops, static_cast<int>(s))) continue;
                auto& f = d.shops.files[s];
                std::set<int> taken;
                for (std::size_t at = 0; at + 2 <= f.size(); at += 2) {
                    const int item = u16(f, at);
                    if (!eligible_item(item)) continue;
                    int chosen, guard = 0;
                    do chosen = rng.pick(shop_items); while (taken.count(chosen) && ++guard < 50);
                    taken.insert(chosen);
                    put16(f, at, static_cast<std::uint32_t>(chosen));
                    ++count;
                }
            }
            if (zx_mode && (cfg[O::ShopEvolution] || cfg[O::ShopXItems]) && !slots.empty()) {
                // Asegurar objetos de evolución y objetos X: los que falten ocupan artículos al azar.
                Rng ensure(seed, "zx/shops-ensure");
                std::set<int> present;
                for (const auto& [s, at] : slots) present.insert(u16(d.shops.files[s], at));
                std::vector<int> missing;
                for (int id : pools.items)
                    if (((cfg[O::ShopEvolution] && zx::evolution_item(id)) || (cfg[O::ShopXItems] && zx::x_item(id))) && !present.count(id))
                        missing.push_back(id);
                auto free = slots;
                ensure.shuffle(free);
                std::size_t next = 0;
                for (int id : missing) {
                    while (next < free.size() && [&] { const int v = u16(d.shops.files[free[next].first], free[next].second);
                                                       return (zx::evolution_item(v) && cfg[O::ShopEvolution]) || (zx::x_item(v) && cfg[O::ShopXItems]); }()) ++next;
                    if (next >= free.size()) break;
                    put16(d.shops.files[free[next].first], free[next].second, static_cast<std::uint32_t>(id));
                    ++next;
                }
                summary.push_back("Tiendas: " + std::to_string(missing.size()) + " objetos de evolución o X asegurados.");
            }
            changed.insert(kShops);
            summary.push_back("Tiendas: " + std::to_string(count) + " artículos (tiendas de MT y básicas intactas).");
        }
    }

    // --- Pokémon estáticos, de regalo, huevos y fósiles (opciones de ZX) ---
    if (zx_mode && cfg[O::Statics]) {
        Rng rng(seed, "zx/statics");
        const int mode = cfg[O::Statics];
        const auto strong = [&](const SpeciesEntry& s) {
            return s.legendary || s.mythical || s.ultra || (mode == 1 && cfg[O::Static600] && s.bst >= 600);
        };
        std::vector<const SpeciesEntry*> strong_pool, normal_pool, basic_pool;
        for (auto* p : pools.species) {
            (strong(*p) ? strong_pool : normal_pool).push_back(p);
            if (p->stage == 0) basic_pool.push_back(p);
        }
        auto encounters = find_statics(d);
        // Gritos y comprobaciones de equipo que nombran la especie de un encuentro (antes de escribir nada).
        struct Linked { int file, at, species; };
        std::vector<Linked> linked;
        std::set<int> wanted;
        for (const auto& e : encounters) wanted.insert(e.species);
        for (std::size_t f = 0; f < d.scripts.files.size(); ++f) {
            const auto& s = d.scripts.files[f];
            for (std::size_t o = 0; o + 6 <= s.size(); ++o) {
                const unsigned op = u16(s, o), sp = u16(s, o + 2), arg = u16(s, o + 4);
                if (!wanted.count(static_cast<int>(sp))) continue;
                if ((op == 0xAB && arg < 32) || (op == 0x114 && arg >= 0x8000 && arg <= 0x80FF))
                    linked.push_back({static_cast<int>(f), static_cast<int>(o + 2), static_cast<int>(sp)});
            }
        }
        std::map<std::pair<int, int>, int> legendary_choice;  // (especie, forma) → nueva, compartida entre scripts
        std::map<std::pair<int, int>, int> file_choice;       // (script, especie) → nueva
        std::map<int, int> global_choice;                     // especie legendaria → nueva (gritos de otras escenas)
        int count = 0, legendary_count = 0;
        for (auto& e : encounters) {
            const auto* original = find_species(c, e.species);
            if (!original) continue;
            const bool legendary = original->legendary || original->mythical || original->ultra;
            int chosen = 0;
            if (legendary) {
                if (auto it = legendary_choice.find({e.species, e.form}); it != legendary_choice.end()) chosen = it->second;
            }
            if (!chosen) {
                std::vector<const SpeciesEntry*> pool;
                if (e.egg) pool = basic_pool;
                else if (mode == 1) pool = strong(*original) ? strong_pool : normal_pool;
                else if (cfg[O::StaticLimitLegendaries] && legendary) pool = strong_pool;
                if (pool.empty()) pool = pools.species;
                chosen = mode == 3 ? pick_similar(rng, pool, original->bst) : rng.pick(pool)->id;
                if (legendary) legendary_choice[{e.species, e.form}] = chosen;
            }
            auto& script = d.scripts.files[static_cast<std::size_t>(e.file)];
            for (int at : e.species_at) put16(script, static_cast<std::size_t>(at), static_cast<std::uint32_t>(chosen));
            for (int at : e.form_at) put16(script, static_cast<std::size_t>(at), 0);
            if (cfg[O::StaticLevels])
                for (int at : e.level_at) {
                    const int level = u16(script, static_cast<std::size_t>(at));
                    const int scaled = std::clamp(level + level * cfg[O::StaticLevels] / 100, 1, 100);
                    put16(script, static_cast<std::size_t>(at), static_cast<std::uint32_t>(scaled));
                }
            file_choice.emplace(std::pair{e.file, e.species}, chosen);
            if (legendary) global_choice.emplace(e.species, chosen);
            ++count;
            legendary_count += legendary;
        }
        int links = 0;
        for (const auto& l : linked) {
            int chosen = 0;
            if (auto it = file_choice.find({l.file, l.species}); it != file_choice.end()) chosen = it->second;
            else if (auto g = global_choice.find(l.species); g != global_choice.end()) chosen = g->second;
            if (!chosen) continue;
            put16(d.scripts.files[static_cast<std::size_t>(l.file)], static_cast<std::size_t>(l.at), static_cast<std::uint32_t>(chosen));
            ++links;
        }
        if (count) {
            changed.insert(kScripts);
            summary.push_back("Pokémon estáticos y de regalo: " + std::to_string(count) + " (" + std::to_string(legendary_count) +
                              " legendarios), " + std::to_string(links) + " gritos y comprobaciones enlazados.");
        }
    }

    // --- Intercambios prodigiosos: el runtime sortea el Pokémon de cada intercambio con un personaje y acepta cualquiera;
    // aquí se escribe su lista de especies y se reescriben los diálogos, que solo sugieren la sorpresa. La tabla de
    // intercambios de la ROM no se toca: el runtime reescribe la oferta en memoria. ---
    if (cfg[O::WonderTrades]) {
        const auto allowed = [](const SpeciesEntry& s) { return !s.legendary && !s.mythical && !s.ultra && s.id >= 1 && s.id < 2048 && s.bst > 0 && s.bst <= kWonderMaxBst; };
        std::vector<WonderCandidate> candidates;
        for (const auto* s : pools.species)
            if (allowed(*s)) candidates.push_back({s->id, s->stage, s->bst});
        if (candidates.size() < 2) {  // filtros muy estrictos: cualquier especie de las generaciones elegidas
            candidates.clear();
            for (const auto& s : c.species)
                if (allowed(s) && s.generation >= 1 && s.generation <= 9 && (cfg.generations & (1u << (s.generation - 1))))
                    candidates.push_back({s.id, s.stage, s.bst});
        }
        Rng wonder_rng(seed, "wonder-trades");
        out.wonder = wonder_trade_table(candidates, wonder_rng.next(), kWonderAllOffers, cfg[O::WonderTradePcBoxes] != 0);
        if (out.wonder.empty()) { error = "No hay especies para los intercambios prodigiosos."; return false; }
        const auto wonder_names = decode_gen5_raw(d.text.files[kSpeciesNames]);
        const int dialogues = wonder_story_dialogues(d.story.files, [&](int id) {
            auto name = id >= 0 && static_cast<std::size_t>(id) < wonder_names.size() ? wonder_names[static_cast<std::size_t>(id)] : std::vector<std::uint16_t>{};
            while (!name.empty() && (name.back() == 0xFFFF || name.back() == 0)) name.pop_back();
            return name;
        }, story_changes);
        summary.push_back("Intercambios prodigiosos: " + std::to_string(candidates.size()) + " especies posibles y " +
                          std::to_string(dialogues) + " mensajes de diálogo reescritos.");
    }

    // --- Intercambios del juego (opciones de ZX) ---
    Narc trades;
    bool trades_changed = false;
    if (zx_mode && (cfg[O::Trades] || cfg[O::TradeNicknames] || cfg[O::TradeOts] || cfg[O::TradeIvs] || cfg[O::TradeItems])) {
        if (!load_narc(rom, kTrades, trades, error)) return false;
        Rng rng(seed, "zx/trades");
        // Cada edición tiene una oferta de la otra (Cottonee/Petilil) que no se usa.
        const std::size_t unused = c.game_code.compare(0, 3, "IRE") == 0 ? 25 : 24;
        const auto get = [&](std::size_t i, std::size_t field) { return u32(trades.files[i], field * 4); };
        const auto set = [&](std::size_t i, std::size_t field, std::uint32_t v) { put32(trades.files[i], field * 4, v); };
        constexpr std::size_t kSpecies = 1, kForm = 2, kIvs = 4, kSex = 12, kItem = 19, kWanted = 23, kNick = 25, kOt = 26;
        constexpr std::uint32_t kAnySpecies = 25;  // Pikachu: las ofertas de Yancy/Curtis aceptan cualquiera
        auto names_bank = d.text.files.size() > kTradeNames ? decode_gen5_raw(d.text.files[kTradeNames])
                                                            : std::vector<std::vector<std::uint16_t>>{};
        const auto species_raw = decode_gen5_raw(d.text.files[kSpeciesNames]);
        const auto raw_name = [&](std::uint32_t species) {
            auto name = species < species_raw.size() ? species_raw[species] : std::vector<std::uint16_t>{};
            while (!name.empty() && (name.back() == 0xFFFF || name.back() == 0)) name.pop_back();
            return name;
        };
        std::vector<std::size_t> offers;
        for (std::size_t i = 0; i < trades.files.size(); ++i)
            if (i != unused && trades.files[i].size() == kTradeSize) offers.push_back(i);
        std::vector<std::vector<std::uint16_t>> custom_nicknames, ots;
        for (auto i : offers) {
            const auto nick = get(i, kNick), ot = get(i, kOt);
            if (nick < names_bank.size() && names_bank[nick] != raw_name(get(i, kSpecies))) custom_nicknames.push_back(names_bank[nick]);
            if (ot < names_bank.size() && std::find(ots.begin(), ots.end(), names_bank[ot]) == ots.end()) ots.push_back(names_bank[ot]);
        }
        // Nombres que cambian en los diálogos de cada intercambio con especie pedida.
        std::vector<std::pair<std::vector<std::uint16_t>, std::vector<std::uint16_t>>> renames;
        std::vector<std::pair<std::vector<std::uint16_t>, std::vector<std::uint16_t>>> dialogue_pairs;
        int given = 0, requested = 0;
        for (auto i : offers) {
            const auto old_given = get(i, kSpecies), old_wanted = get(i, kWanted);
            const bool real_wanted = old_wanted != kAnySpecies;
            std::uint32_t new_given = old_given, new_wanted = old_wanted;
            if (cfg[O::Trades]) {
                new_given = static_cast<std::uint32_t>(rng.pick(pools.species)->id);
                set(i, kSpecies, new_given);
                set(i, kForm, 0);
                set(i, kSex, 0xFF);
                ++given;
                if (cfg[O::Trades] == 2 && real_wanted) {
                    do new_wanted = static_cast<std::uint32_t>(rng.pick(pools.species)->id);
                    while (new_wanted == new_given && pools.species.size() > 1);
                    set(i, kWanted, new_wanted);
                    ++requested;
                }
            }
            const auto nick = get(i, kNick);
            if (nick < names_bank.size()) {
                if (cfg[O::TradeNicknames] && !custom_nicknames.empty()) names_bank[nick] = rng.pick(custom_nicknames);
                else if (names_bank[nick] == raw_name(old_given) && new_given != old_given) names_bank[nick] = raw_name(new_given);
            }
            if (cfg[O::TradeIvs])
                for (std::size_t k = 0; k < 6; ++k) set(i, kIvs + k, rng.below(32));
            if (cfg[O::TradeItems] && !pools.items.empty()) set(i, kItem, static_cast<std::uint32_t>(rng.pick(pools.items)));
            if (real_wanted && (new_given != old_given || new_wanted != old_wanted)) {
                dialogue_pairs.push_back({raw_name(old_given), raw_name(old_wanted)});
                if (new_given != old_given) renames.push_back({raw_name(old_given), raw_name(new_given)});
                if (new_wanted != old_wanted) renames.push_back({raw_name(old_wanted), raw_name(new_wanted)});
            }
        }
        if (cfg[O::TradeOts] && ots.size() > 1) {
            auto shuffled = ots;
            rng.shuffle(shuffled);
            std::set<std::uint32_t> done;
            for (auto i : offers) {
                const auto ot = get(i, kOt);
                if (ot >= names_bank.size() || !done.insert(ot).second) continue;
                const auto found = std::find(ots.begin(), ots.end(), names_bank[ot]);
                if (found != ots.end()) names_bank[ot] = shuffled[static_cast<std::size_t>(found - ots.begin())];
            }
        }
        if (cfg[O::TradeNicknames] || cfg[O::TradeOts] || cfg[O::Trades]) {
            const auto encoded = encode_gen5_raw(names_bank, d.text.files[kTradeNames]);
            if (encoded != d.text.files[kTradeNames]) { d.text.files[kTradeNames] = encoded; text_changes.insert(kTradeNames); }
        }
        // Diálogos: bancos con un mensaje que nombra la especie que dan y la que piden; en ellos se cambian los dos
        // nombres en todos los mensajes, de una pasada para que un nombre nuevo no se vuelva a sustituir.
        const auto has = [](const std::vector<std::uint16_t>& text, const std::vector<std::uint16_t>& name) {
            return !name.empty() && std::search(text.begin(), text.end(), name.begin(), name.end()) != text.end();
        };
        int dialogues = 0;
        if (!renames.empty() && !cfg[O::WonderTrades]) {
            for (std::size_t bank = 0; bank < d.story.files.size(); ++bank) {
                auto messages = decode_gen5_raw(d.story.files[bank]);
                const bool trade_bank = std::any_of(messages.begin(), messages.end(), [&](const auto& m) {
                    return std::any_of(dialogue_pairs.begin(), dialogue_pairs.end(),
                                       [&](const auto& p) { return has(m, p.first) && has(m, p.second); });
                });
                if (!trade_bank) continue;
                bool edited = false;
                for (auto& m : messages) {
                    std::vector<std::uint16_t> out;
                    for (std::size_t k = 0; k < m.size();) {
                        const auto* match = static_cast<const std::pair<std::vector<std::uint16_t>, std::vector<std::uint16_t>>*>(nullptr);
                        for (const auto& r : renames)
                            if (!r.first.empty() && k + r.first.size() <= m.size() &&
                                std::equal(r.first.begin(), r.first.end(), m.begin() + static_cast<std::ptrdiff_t>(k)) &&
                                (!match || r.first.size() > match->first.size()))
                                match = &r;
                        if (match) { out.insert(out.end(), match->second.begin(), match->second.end()); k += match->first.size(); edited = true; }
                        else out.push_back(m[k++]);
                    }
                    m = std::move(out);
                }
                if (edited) {
                    d.story.files[bank] = encode_gen5_raw(messages, d.story.files[bank]);
                    story_changes.insert(bank);
                    ++dialogues;
                }
            }
        }
        trades_changed = true;
        summary.push_back("Intercambios: " + std::to_string(given) + " Pokémon que dan, " + std::to_string(requested) +
                          " que piden, " + std::to_string(dialogues) + " diálogos actualizados.");
    }

    // --- Extras de toda Randomlocke (gen5 randomExtras 1, extras.bin G5RX v1): un Caramelo Infinito en objetos clave
    // y las cajas 4 y 5 llenas de huevos. El caramelo es un objeto nuevo tras el último de la ROM: copia los datos del
    // Carameloraro, es importante y va en objetos clave; el runtime no lo gasta y lo da con los huevos en la partida
    // nueva. Flujos propios de la semilla: lo anterior no cambia. ---
    Narc item_rows, battle_pockets;
    {
        Narc original_rows;
        if (!load_narc(rom, kItemData, item_rows, error) || !original_item_data(rom, original_rows) ||
            !load_narc(rom, kBattlePockets, battle_pockets, error) || battle_pockets.files.size() != 1 ||
            item_rows.files.size() <= static_cast<std::size_t>(kRareCandyItem) ||
            item_rows.files[kRareCandyItem].size() < 10 || d.text.files.size() <= kItemPluralBank) {
            if (error.empty()) error = "No se pudieron leer los datos de objetos para el Caramelo Infinito.";
            return false;
        }
        const auto key_item = [](const Narc& rows, int id) {
            if (id < 1 || static_cast<std::size_t>(id) >= rows.files.size() || rows.files[id].size() < 10) return false;
            const auto traits = u16(rows.files[id], 8);
            return ((traits >> 7) & 15) == kKeyPocket && (traits & 0x20);
        };
        // Un objeto clave nativo del que el caramelo toma el bolsillo (el Videomisor si sigue siéndolo).
        int pocket_donor = key_item(original_rows, kPocketDonor) && key_item(item_rows, kPocketDonor) ? kPocketDonor : 0;
        for (int id = 1; !pocket_donor && id <= 638; ++id)
            if (key_item(original_rows, id) && key_item(item_rows, id)) pocket_donor = id;
        const int candy = static_cast<int>(item_rows.files.size());
        if (!pocket_donor || candy <= 638 || candy > 1023 || (!added_items.empty() && added_items.back() >= candy)) {
            error = "No hay sitio para el Caramelo Infinito en la tabla de objetos.";
            return false;
        }
        Bytes row = item_rows.files[kRareCandyItem];
        put16(row, 0, 0);  // sin precio
        // Tipo de Don Natural intacto; importante, bolsillo de objetos clave y ninguno en combate.
        put16(row, 8, (u16(row, 8) & 0x1F) | 0x20 | (kKeyPocket << 7));
        item_rows.files.push_back(std::move(row));
        auto& bits = battle_pockets.files.front();
        if (bits.size() <= static_cast<std::size_t>(candy)) bits.resize(static_cast<std::size_t>(candy) + 1, 0);
        bits[static_cast<std::size_t>(candy)] = 0;
        const std::pair<std::size_t, const char*> labels[] = {
            {kItemDescriptionBank, "Un Carameloraro que nunca se\ngasta. Sube un nivel al\nPokémon que lo toma."},
            {static_cast<std::size_t>(kItemNames), "Caram. Infinito"}, {kItemPluralBank, "Caram. Infinito"}};
        for (const auto& [bank, label] : labels) {
            auto texts = decode_gen5_raw(d.text.files[bank]);
            if (texts.size() <= static_cast<std::size_t>(candy)) texts.resize(static_cast<std::size_t>(candy) + 1, to_gen5_chars(""));
            texts[static_cast<std::size_t>(candy)] = to_gen5_chars(label);
            d.text.files[bank] = encode_gen5_raw(texts, d.text.files[bank]);
            text_changes.insert(bank);
        }
        changed.insert(kItemData);
        changed.insert(kBattlePockets);

        // 60 huevos de especies distintas, de cualquier Pokémon del juego (con la expansión, también los nuevos): cada
        // uno con objeto, tres movimientos y una habilidad al azar.
        Rng extras(seed, "extras/huevos");
        std::vector<int> egg_species;
        for (const auto& s : c.species) egg_species.push_back(s.id);
        extras.shuffle(egg_species);
        const std::size_t eggs = std::min<std::size_t>(kExtraEggs, egg_species.size());
        std::vector<int> held;
        // Solo números nativos: el juego borra al guardar los ampliados que no son equipables (caramelos Exp.,
        // mochis…), y el huevo se quedaría sin objeto.
        for (int id : pools.items) if (id <= 638 && ordinary_item(item_rows, id)) held.push_back(id);
        if (held.empty()) for (int id = 1; id <= 638; ++id) if (allowed_item(id) && ordinary_item(item_rows, id)) held.push_back(id);
        std::vector<int> abilities = pools.abilities;
        if (abilities.empty()) for (const auto& a : c.abilities) if (a.id >= 1 && a.id <= 164) abilities.push_back(a.id);
        if (held.empty() || abilities.empty() || pools.moves.size() < 3) {
            error = "No hay objetos, habilidades o movimientos para los huevos.";
            return false;
        }
        Bytes file{'G', '5', 'R', 'X', 1, static_cast<std::uint8_t>(kEggFirstBox)};
        const auto put = [&](std::uint64_t value, int bytes) {
            for (int i = 0; i < bytes; ++i) file.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        };
        put(static_cast<std::uint64_t>(candy), 2);
        put(static_cast<std::uint64_t>(pocket_donor), 2);
        put(eggs, 2);
        put(kEggHatchCycles, 1);
        put(0, 3);
        for (std::size_t i = 0; i < eggs; ++i) {
            std::array<int, 3> moves{};
            for (std::size_t k = 0; k < moves.size(); ++k)
                do moves[k] = extras.pick(pools.moves)->id;
                while (std::find(moves.begin(), moves.begin() + static_cast<std::ptrdiff_t>(k), moves[k]) !=
                       moves.begin() + static_cast<std::ptrdiff_t>(k));
            put(static_cast<std::uint64_t>(egg_species[i]), 2);
            put(0, 2);  // forma base
            put(static_cast<std::uint64_t>(extras.pick(held)), 2);
            put(static_cast<std::uint64_t>(extras.pick(abilities)), 2);
            for (int move : moves) put(static_cast<std::uint64_t>(move), 2);
            put(0, 2);
            put(extras.next() & 0xFFFFFFFFu, 4);
        }
        out.extras = std::move(file);
        summary.push_back("Extras: Caramelo Infinito en objetos clave y " + std::to_string(eggs) +
                          " huevos distintos en las cajas 4 y 5.");
    }

    if (better_moves) {
        const TrainerMovesData moves_data{d.learnsets, d.eggs, d.personal, d.moves, machine_moves, cfg.seed, cfg.edition,
            [&](int id) { return !blocked_in_run(c, id) && !contains(cfg.move_exclude, id); }};
        apply_trainer_moves_v2(moves_data, d.trainers, d.mons);
        changed.insert(kTrainerMons);
    }
    // Megapiedras: un único Pokémon por líder (los ocho), Alto Mando y campeón, con su piedra. Con la dificultad por
    // medallas son los jefes reforzados; si no, todos los jefes en cuanto se hayan tocado los equipos de entrenador.
    std::set<int> mega_ids = boss_ids;
    if (mega_ids.empty() && (changed.count(kTrainerMons) || changed.count(kTrainers)))
        for (int id : kBosses) mega_ids.insert(id);
    const auto megas_plan = plan_boss_megas(d.personal, c, seed, d.trainers, d.mons, mega_ids,
                                            expansion_mega_stones(expansion_items, legacy_story_items), &d.evolutions);
    if (!boss_ids.empty()) {
        // Jefes: movimientos con la calidad de la banda más alta (decentes, no perfectos) y objetos a juego con lo que llevan.
        const TrainerMovesData moves_data{d.learnsets, d.eggs, d.personal, d.moves, machine_moves, cfg.seed, cfg.edition,
            [&](int id) { return !blocked_in_run(c, id) && !contains(cfg.move_exclude, id); }};
        const int boss_mons = apply_trainer_moves_v2(moves_data, d.trainers, d.mons, &boss_ids, 55);
        const int boss_items = assign_boss_items(d.personal, d.moves, c, seed, d.trainers, d.mons, boss_ids);
        changed.insert(kTrainerMons);
        changed.insert(kTrainers);
        summary.push_back("Jefes (" + std::to_string(boss_ids.size()) + " combates): seis Pokémon (salvo los dos primeros líderes), " +
                          std::to_string(boss_mons) + " con movimientos mejorados y " + std::to_string(boss_items) + " con objeto.");
    }
    if (const int boss_megas = apply_boss_megas(d.trainers, d.mons, megas_plan)) {
        changed.insert(kTrainerMons);
        changed.insert(kTrainers);
        summary.push_back("Megaevolución de jefes: " + std::to_string(boss_megas) +
                          " combates con un solo Pokémon con megapiedra (desde el 1.er líder).");
    }

    // --- Parche ---
    RomPatch patch(rom);
    std::map<std::string, const Narc*> narcs{{kPersonal, &d.personal}, {kLearnsets, &d.learnsets}, {kWild, &d.wild},
        {kTrainers, &d.trainers}, {kTrainerMons, &d.mons}, {kScripts, &d.scripts}, {kEggs, &d.eggs}, {kShops, &d.shops},
        {kStarterGfx, &d.starter_gfx}, {kEvolutions, &d.evolutions}, {kMoves, &d.moves}};
    for (std::size_t i = 0; i < kFacilityTeams.size(); ++i)
        narcs.emplace(kFacilityTeams[i], &d.facility_teams[i]);
    if (trades_changed) { narcs.emplace(kTrades, &trades); changed.insert(kTrades); }
    narcs.emplace(kItemData, &item_rows);
    narcs.emplace(kBattlePockets, &battle_pockets);
    narcs.emplace(kHiddenGrottos, &grottos);
    for (const auto& [path, narc] : narcs) {
        if (!changed.count(path)) continue;
        if (!patch.replace_file(*rom.file_id(path), narc->build(), error)) return false;
    }
    for (const auto bank : restore_truncated_move_names(d.text)) text_changes.insert(bank);
    // Bancos de texto: en su sitio si conservan el tamaño; si alguno crece o mengua (motes, diálogos, descripciones),
    // el archivo entero, para que la FAT del NARC y los bancos siguientes sigan bien.
    const auto write_banks = [&](const char* path, const Narc& narc, const std::set<std::size_t>& banks) {
        if (banks.empty()) return true;
        Narc original;
        if (!load_narc(rom, path, original, error)) return false;
        const bool same_size = std::all_of(banks.begin(), banks.end(), [&](std::size_t bank) {
            return bank < original.files.size() && original.files[bank].size() == narc.files[bank].size();
        });
        if (!same_size) return patch.replace_file(*rom.file_id(path), narc.build(), error);
        for (const auto bank : banks)
            if (!patch.replace_file_slice(*rom.file_id(path), narc.source_offsets[bank], narc.files[bank], error)) return false;
        return true;
    };
    if (!write_banks(kStory, d.story, story_changes) || !write_banks(kText, d.text, text_changes)) return false;
    // Tablas del código: lista de MT en el ARM9, tutores y Recogida en sus overlays.
    if (tms_changed) {
        Bytes table(zx::kMachineBits * 2);
        for (int bit = 0; bit < zx::kMachineBits; ++bit)
            put16(table, static_cast<std::size_t>(bit) * 2, static_cast<std::uint32_t>(machine_moves[static_cast<std::size_t>(bit)]));
        patch.patch_arm9(*tables.tm_address, table);
    }
    for (auto* overlay : {&tutor_overlay, &pickup_overlay})
        if (overlay->id >= 0 && !code::write_overlay(patch, rom, *overlay, overlay->image, error)) return false;
    out.patch = patch.serialize();
    out.patch_sha256 = sha256_hex(out.patch.data(), out.patch.size());
    using mods::Json;
    Json m = Json::object();
    m.set("kind", "wii-launcher.pokemon.randomrun");
    m.set("schema", 1);
    m.set("algorithm", gen5_algorithm_for(cfg));
    m.set("edition", cfg.edition);
    m.set("gameCode", c.game_code);
    if (!rom_crc.empty()) m.set("romCrc32", std::string(rom_crc));
    m.set("catalog", c.hash);
    auto recorded_config = cfg;
    if (beta2 || cfg.expansion || cfg[O::Gifts]) recorded_config.algorithm = gen5_algorithm_for(cfg);
    const auto config_json = export_random(recorded_config, true);
    m.set("config", config_json);
    m.set("configSha256", sha256_hex(config_json));
    m.set("patchSha256", out.patch_sha256);
    if (tms_changed) m.set("romPatch", 3);  // rangos del ARM9
    if (!out.encounters.empty()) {
        m.set("encountersFormat", 1);
        m.set("encountersSha256", sha256_hex(out.encounters.data(), out.encounters.size()));
    }
    if (!out.wonder.empty()) {
        m.set("wonderTradeFormat", 1);
        m.set("wonderTradeSha256", sha256_hex(out.wonder.data(), out.wonder.size()));
    }
    if (!out.extras.empty()) {
        m.set("extrasFormat", 1);
        m.set("extrasSha256", sha256_hex(out.extras.data(), out.extras.size()));
    }
    if (cfg.expansion) {
        int minimum_expansion = gen5_dex_capacity;
        // Dos bancos españoles con filas para las formas modernas necesitan su resolución en la ficha.
        if (d.text.files.size() > kDexWeightMessages &&
            decode_gen5_raw(d.text.files[kDexHeightMessages]).size() > static_cast<std::size_t>(expansion_index(kExpansionLastNational)) &&
            decode_gen5_raw(d.text.files[kDexWeightMessages]).size() > static_cast<std::size_t>(expansion_index(kExpansionLastNational)))
            minimum_expansion = kDexMeasurementCapacity;
        if (!expansion_items.empty())
            minimum_expansion = std::max(minimum_expansion, item_table_minimum_capacity(
                std::string_view(reinterpret_cast<const char*>(expansion_items.data()), expansion_items.size())));
        if (std::any_of(c.forms.begin(), c.forms.end(), [](const auto& form) {
                return form.species == kAlcremieIndex && form.form >= kMaxStoredForms;
            }))
            minimum_expansion = std::max(minimum_expansion, kAlcremieCapacity);
        m.set("minimumExpansion", minimum_expansion);
    }
    if (std::any_of(c.moves.begin(), c.moves.end(), [](const auto& move) { return move.id >= kExpansionFirstMoveIndex; }))
        m.set("expandedMoveAnimations", true);
    if (wide_abilities) {
        m.set("abilitiesFormat", ability_format);
        m.set("abilitiesSha256", sha256_hex(expansion_abilities.data(), expansion_abilities.size()));
    }
    if (!expansion_palettes.empty())
        m.set("palettesSha256", sha256_hex(expansion_palettes.data(), expansion_palettes.size()));
    if (!expansion_items.empty()) {
        m.set("itemsSha256", items_sha256);
        m.set("itemsFormat", static_cast<int>(expansion_items[4]));
    }
    if (cfg.expansion) {
        // El runtime necesita subir el límite de especies (gancho SpeciesLimit) hasta la última de la expansión.
        int last = 0;
        for (const auto& s : c.species) last = std::max(last, s.id);
        m.set("speciesLimit", last);
        // Tipo Hada (18): el runtime usa la tabla de tipos con Hada. El valor es el archivo de a/0/1/1 con la paleta
        // de los botones de movimiento Hada que añadió la expansión, o 1 si no la tiene. Antes era «el último
        // archivo», que en los paquetes con pantallas añadidas detrás es una pantalla: el recuadro salía negro.
        m.set("fairy", fairy_tile_palette_file(rom));
    }
    auto cap = Json::array();
    for (int leader : kLeaders) if (caps.count(leader)) cap.push(caps[leader]);  // en orden de gimnasio
    m.set("levelCaps", std::move(cap));
    auto lines = Json::array();
    for (const auto& line : summary) lines.push(line);
    m.set("summary", std::move(lines));
    out.manifest = m.pretty();
    out.summary = std::move(summary);
    return true;
}

bool hidden_grottos_enabled(const RandomConfig& cfg) {
    const char* flag = std::getenv("WL_RAND_GROTTOS");
    return cfg[O::Wild] && !cfg[O::WildDynamic] && flag && std::string_view(flag) == "1";
}

int choose_grotto_species(Rng& rng, const std::vector<const SpeciesEntry*>& pool, const SpeciesEntry* original,
                          const RandomConfig& cfg) {
    if (!original) return 0;
    std::vector<const SpeciesEntry*> candidates;
    for (const auto* p : pool) {
        if (p->id < 1 || p->id > kOriginalSpecies) continue;
        if (cfg[O::WildNoLegendaries] && (p->legendary || p->mythical || p->ultra)) continue;
        if (cfg[O::WildRestricted] && !(p->stage == original->stage && p->evolves == original->evolves)) continue;
        candidates.push_back(p);
    }
    if (candidates.empty()) return 0;
    // Mismo criterio de «similar» que los salvajes de cada modo (ZX: modo 1 o restricción 1; clásico: modo 1).
    const bool similar = gen5_uses_zx(cfg) ? cfg[O::Wild] == 1 || cfg[O::WildRestriction] == 1 : cfg[O::Wild] == 1;
    if (cfg[O::Progressive]) return pick_progressive(rng, candidates, *original, true, similar ? 0.9 : 0.75);
    return similar ? pick_similar(rng, candidates, original->bst) : rng.pick(candidates)->id;
}

int randomize_hidden_grottos(Narc& grottos, int version, int max_species, const std::function<int(int)>& choose,
                             int& skipped) {
    skipped = 0;
    if (version < 0 || version > 1) {
        skipped = static_cast<int>(grottos.files.size());
        return 0;
    }
    const std::size_t block = static_cast<std::size_t>(version) * kGrottoVersionBlock;
    const auto slot_at = [&](std::size_t rarity, std::size_t group) { return block + rarity * kGrottoRaritySlot + group * 2; };
    int changed = 0;
    for (auto& file : grottos.files) {
        // Se comprueba la gruta entera antes de escribir nada en ella.
        bool valid = file.size() >= block + kGrottoVersionBlock;
        for (std::size_t r = 0; valid && r < kGrottoRarities; ++r)
            for (std::size_t g = 0; valid && g < kGrottoGroups; ++g) {
                const int species = u16(file, slot_at(r, g));
                valid = species >= 1 && species <= max_species;
            }
        if (!valid) {
            ++skipped;
            continue;
        }
        for (std::size_t r = 0; r < kGrottoRarities; ++r)
            for (std::size_t g = 0; g < kGrottoGroups; ++g) {
                const auto at = slot_at(r, g);
                const int chosen = choose(u16(file, at));
                if (chosen < 1 || chosen > max_species) continue;
                put16(file, at, static_cast<std::uint32_t>(chosen));
                ++changed;
            }
    }
    return changed;
}

namespace {
bool read_patched(const NdsRom& rom, const Bytes& patch, std::uint16_t id, Bytes& out) {
    std::map<std::uint64_t, Bytes> ranges;
    for (std::size_t at = 12; at + 12 <= patch.size();) {
        const std::uint64_t off = u32(patch, at) | static_cast<std::uint64_t>(u32(patch, at + 4)) << 32;
        const std::size_t len = u32(patch, at + 8);
        ranges[off] = Bytes(patch.begin() + static_cast<std::ptrdiff_t>(at + 12), patch.begin() + static_cast<std::ptrdiff_t>(at + 12 + len));
        at += 12 + len;
    }
    const auto fat = ranges.find(rom.fat_offset() + std::uint64_t{id} * 8);
    if (fat == ranges.end()) return rom.read_file(id, out);
    const std::uint64_t start = u32(fat->second, 0), end = u32(fat->second, 4);
    const auto data = ranges.find(start);
    if (data == ranges.end() || data->second.size() != end - start) return false;
    out = data->second;
    return true;
}
}  // namespace

bool scan_gen5(const NdsRom& rom, const Bytes& patch, const Gen5Catalog& c, Gen5Scan& s, std::string& error, bool wide_abilities) {
    s = {};
    Narc learn, eggs, trainers, mons, personal, wild;
    for (const auto& [path, narc] : {std::pair{kLearnsets, &learn}, {kEggs, &eggs}, {kTrainers, &trainers},
            {kTrainerMons, &mons}, {kPersonal, &personal}, {kWild, &wild}}) {
        Bytes b;
        if (!read_patched(rom, patch, *rom.file_id(path), b) || !narc->parse(b)) { error = std::string("No se pudo leer ") + path + " parcheado."; return false; }
    }
    const auto add_move = [&](int move, int& ohko, int& metronome) {
        ohko += is_ohko(c, move);
        metronome += move == kMetronome;
    };
    for (const auto& l : learn.files)
        for (std::size_t at = 0; at + 4 <= l.size() && u16(l, at) != 0xFFFF; at += 4)
            add_move(u16(l, at), s.ohko_learnset, s.metronome_learnset);
    for (const auto& e : eggs.files) {
        if (e.size() < 2) continue;
        for (std::size_t k = 0; k < u16(e, 0) && 4 + k * 2 <= e.size(); ++k)
            add_move(u16(e, 2 + k * 2), s.ohko_egg, s.metronome_egg);
    }
    for (std::size_t t = 1; t < trainers.files.size() && t < mons.files.size(); ++t) {
        const auto& tr = trainers.files[t];
        if (tr.size() < 20) continue;
        const std::size_t stride = 8 + (tr[0] & 2 ? 2 : 0) + (tr[0] & 1 ? 8 : 0);
        for (int k = 0; k < tr[3] && (static_cast<std::size_t>(k) + 1) * stride <= mons.files[t].size(); ++k) {
            ++s.trainer_mons;
            if (tr[0] & 1)
                for (int j = 0; j < 4; ++j) {
                    const auto at = static_cast<std::size_t>(k) * stride + 8 + (tr[0] & 2 ? 2 : 0) + static_cast<std::size_t>(j) * 2;
                    add_move(u16(mons.files[t], at), s.ohko_trainer, s.metronome_trainer);
                }
        }
    }
    for (const auto* path : kFacilityTeams) {
        Bytes bytes;
        Narc teams;
        const auto id = rom.file_id(path);
        if (!id || !read_patched(rom, patch, *id, bytes) || !teams.parse(bytes) || teams.files.empty()) {
            error = std::string("No se pudo comprobar la tabla parcheada de equipos fijos ") + path + ".";
            return false;
        }
        for (const auto& entry : teams.files) {
            if (entry.size() != kFacilityRecordSize) {
                error = std::string("Registro de equipo fijo inválido en ") + path + ".";
                return false;
            }
            if (!u16(entry, 0)) continue;
            for (auto offset : kFacilityMoves) add_move(u16(entry, offset), s.ohko_facilities, s.metronome_facilities);
        }
    }
    for (std::size_t i = 0; i < s.first_rival.size(); ++i) {
        const auto trainer = static_cast<std::size_t>(kRivalBattles[0]) + i;
        if (trainer < trainers.files.size() && trainer < mons.files.size() && trainers.files[trainer].size() >= 20 &&
            trainers.files[trainer][3] > 0 && mons.files[trainer].size() >= 8)
            s.first_rival[i] = u16(mons.files[trainer], 4);
    }
    for (const auto& p : personal.files)
        if (p.size() == kPersonalSize)
            for (std::size_t slot = 0; slot < 3; ++slot)
                s.wonder_guard += personal_ability(p, slot, wide_abilities) == kWonderGuard;
    for (const auto& f : wild.files) s.wild_slots += static_cast<int>(f.size() / 232 * 56);
    return true;
}

}  // namespace wl::pokemon::rand
