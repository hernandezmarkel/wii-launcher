#include "wl/pokemon/rand/expansion.h"

#include "wl/mods/json.h"
#include "wl/pokemon/rand/boundless.h"
#include "wl/pokemon/rand/core.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <regex>
#include <set>
#include <sstream>

namespace wl::pokemon::rand {

namespace {

constexpr int kPersonalSize = 76;
constexpr std::size_t kRegionalDexFile = 709;  // tabla de número regional dentro del NARC personal
constexpr std::size_t kSpeciesNames = 90;      // a/0/0/2
constexpr int kGen5Moves = 559, kGen5Abilities = 164;
constexpr std::size_t kNameLimit = 10;         // caracteres de un nombre de especie en Gen V
constexpr std::size_t kPlaceholderSprite = 25; // sprite e icono provisionales (Pikachu) si falta el G5SP
constexpr std::size_t kStructureDonor = 11;    // Metapod: sprite animado de una sola parte

std::string read_file_text(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

int to_int(const std::string& s, int fallback = 0) {
    if (s.empty()) return fallback;
    try { return std::stoi(s); } catch (...) { return fallback; }
}

// Mapas de PokeAPI a los índices de Gen V.
int growth_rate(int pokeapi) {
    switch (pokeapi) {
    case 1: return 5;  // lento
    case 2: return 0;  // medio
    case 3: return 4;  // rápido
    case 4: return 3;  // parabólico
    case 5: return 1;  // errático
    case 6: return 2;  // fluctuante
    default: return 0;
    }
}
int gender_ratio(int eighths) {
    switch (eighths) {
    case -1: return 255;
    case 0: return 0;
    case 8: return 254;
    default: return std::clamp(eighths * 32 - 1, 1, 253);  // 1/8 → 31, 4/8 → 127, 7/8 → 223
    }
}
int color(int pokeapi) {
    static const int map[] = {-1, 4, 1, 5, 7, 3, 9, 6, 0, 8, 2};
    return pokeapi >= 1 && pokeapi <= 10 ? map[pokeapi] : 0;
}

struct ApiSpecies {
    int gender = 4, capture = 45, happiness = 50, hatch = 20, growth = 2, color = 5;
    int height = 10, weight = 100, base_exp = 64;
    std::array<int, 6> stats{}, effort{};   // orden de PokeAPI: PS, Atq, Def, AtE, DfE, Vel
    std::array<int, 2> types{-1, -1};
    std::array<int, 3> abilities{};         // slot 1, slot 2, oculta (ids de PokeAPI = índices de Gen V hasta 164)
    std::array<int, 2> egg_groups{15, 0};
    std::string name_es, name_en;
};

bool load_pokeapi(const std::filesystem::path& dir, int first, int last, std::map<int, ApiSpecies>& out, std::string& error) {
    const auto csv = [&](const char* name) { return read_csv(read_file_text(dir / name)); };
    const auto species = csv("pokemon_species.csv");
    if (species.empty()) { error = "Faltan los CSV de PokeAPI en " + dir.u8string(); return false; }
    const auto in_range = [&](int n) { return n >= first && n <= last; };
    for (const auto& r : species) {
        if (r.size() < 15 || !in_range(to_int(r[0]))) continue;
        auto& s = out[to_int(r[0])];
        s.color = to_int(r[5], 5);
        s.gender = to_int(r[8], 4);
        s.capture = to_int(r[9], 45);
        s.happiness = to_int(r[10], 50);
        s.hatch = to_int(r[12], 20);
        s.growth = to_int(r[14], 2);
    }
    // La forma por defecto de cada especie tiene el mismo id de Pokémon que la especie.
    for (const auto& r : csv("pokemon.csv"))
        if (r.size() >= 6 && in_range(to_int(r[0])) && r[0] == r[2]) {
            auto& s = out[to_int(r[0])];
            s.height = to_int(r[3], 10);
            s.weight = to_int(r[4], 100);
            s.base_exp = to_int(r[5], 64);
        }
    for (const auto& r : csv("pokemon_stats.csv"))
        if (r.size() >= 4 && in_range(to_int(r[0]))) {
            const int stat = to_int(r[1]) - 1;
            if (stat < 0 || stat > 5) continue;
            out[to_int(r[0])].stats[static_cast<std::size_t>(stat)] = to_int(r[2]);
            out[to_int(r[0])].effort[static_cast<std::size_t>(stat)] = to_int(r[3]);
        }
    for (const auto& r : csv("pokemon_types.csv"))
        if (r.size() >= 3 && in_range(to_int(r[0]))) {
            const int slot = to_int(r[2]) - 1;
            if (slot == 0 || slot == 1) out[to_int(r[0])].types[static_cast<std::size_t>(slot)] = to_int(r[1]) - 1;
        }
    for (const auto& r : csv("pokemon_abilities.csv"))
        if (r.size() >= 4 && in_range(to_int(r[0]))) {
            const int slot = r[2] == "1" ? 2 : to_int(r[3]) - 1;
            if (slot >= 0 && slot <= 2) out[to_int(r[0])].abilities[static_cast<std::size_t>(slot)] = to_int(r[1]);
        }
    std::map<int, int> egg_count;
    for (const auto& r : csv("pokemon_egg_groups.csv"))
        if (r.size() >= 2 && in_range(to_int(r[0]))) {
            const int n = to_int(r[0]);
            const int k = egg_count[n]++;
            if (k < 2) out[n].egg_groups[static_cast<std::size_t>(k)] = to_int(r[1]);
        }
    for (const auto& r : csv("pokemon_species_names.csv"))
        if (r.size() >= 3 && in_range(to_int(r[0]))) {
            if (r[1] == "7") out[to_int(r[0])].name_es = r[2];
            if (r[1] == "9") out[to_int(r[0])].name_en = r[2];
        }
    return true;
}

std::size_t utf8_length(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
}
std::string utf8_prefix(const std::string& s, std::size_t chars) {
    std::size_t n = 0, at = 0;
    for (; at < s.size(); ++at) {
        if ((static_cast<unsigned char>(s[at]) & 0xC0) != 0x80) {
            if (n == chars) break;
            ++n;
        }
    }
    return s.substr(0, at);
}

// Identificador de Showdown: minúsculas y solo letras y números ("Rage Fist" → "ragefist").
std::string showdown_id(const std::string& name) {
    std::string id;
    for (unsigned char c : name) if (std::isalnum(c)) id += static_cast<char>(std::tolower(c));
    return id;
}

int color_distance(std::uint16_t a, std::uint16_t b) {
    const int dr = (a & 31) - (b & 31), dg = (a >> 5 & 31) - (b >> 5 & 31), db = (a >> 10 & 31) - (b >> 10 & 31);
    return dr * dr + dg * dg + db * db;
}

// Icono de 32x32 (dos fotogramas, el segundo un píxel más arriba) a partir del frente del G5SP: recorta lo
// dibujado, lo reduce a 30 píxeles como mucho con el color más frecuente de cada bloque y lo pasa a la
// paleta de iconos del juego (3 paletas comunes) que mejor se le parece. `palettes`: archivo 0 de a/0/0/7.
bool make_icon(const Bytes& g5sp, const Bytes& palettes, const Bytes& template_icon, Bytes& icon, int& palette) {
    if (palettes.size() < 0x28 + 96 || template_icon.size() < 0x30 + 1024) return false;
    const auto pixel = [&](std::size_t y, std::size_t x) { return g5sp[8 + 64 + y * 96 + x] & 15; };
    std::size_t top = 96, bottom = 0, left = 96, right = 0;
    for (std::size_t y = 0; y < 96; ++y)
        for (std::size_t x = 0; x < 96; ++x)
            if (pixel(y, x)) { top = std::min(top, y); bottom = std::max(bottom, y); left = std::min(left, x); right = std::max(right, x); }
    if (top > bottom) return false;
    const std::size_t w = right - left + 1, h = bottom - top + 1, size = std::max(w, h);
    const std::size_t step = std::max<std::size_t>(1, (size + 29) / 30);
    const std::size_t ow = (w + step - 1) / step, oh = (h + step - 1) / step;
    std::array<std::array<int, 32>, 32> small{};
    for (std::size_t y = 0; y < oh && y < 32; ++y)
        for (std::size_t x = 0; x < ow && x < 32; ++x) {
            std::array<int, 16> votes{};
            int solid = 0;
            for (std::size_t dy = 0; dy < step; ++dy)
                for (std::size_t dx = 0; dx < step; ++dx) {
                    const std::size_t sy = top + y * step + dy, sx = left + x * step + dx;
                    if (sy > bottom || sx > right) continue;
                    const int v = pixel(sy, sx);
                    if (v) { ++votes[static_cast<std::size_t>(v)]; ++solid; }
                }
            if (solid * 3 < static_cast<int>(step * step)) continue;
            small[y][x] = static_cast<int>(std::max_element(votes.begin() + 1, votes.end()) - votes.begin());
        }
    // Paleta del icono más parecida y correspondencia color a color.
    int best = 0, best_cost = -1;
    std::array<std::array<int, 16>, 3> maps{};
    for (int p = 0; p < 3; ++p) {
        int cost = 0;
        for (int c = 1; c < 16; ++c) {
            const std::uint16_t source = static_cast<std::uint16_t>(u16(g5sp, 8 + static_cast<std::size_t>(c) * 2));
            int nearest = 1, distance = 1 << 30;
            for (int k = 1; k < 16; ++k) {
                const int d = color_distance(source, static_cast<std::uint16_t>(u16(palettes, 0x28 + static_cast<std::size_t>(p * 32 + k * 2))));
                if (d < distance) { distance = d; nearest = k; }
            }
            maps[static_cast<std::size_t>(p)][static_cast<std::size_t>(c)] = nearest;
            cost += distance;
        }
        if (best_cost < 0 || cost < best_cost) { best_cost = cost; best = p; }
    }
    palette = best;
    icon.assign(template_icon.begin(), template_icon.begin() + 0x30 + 1024);
    std::fill(icon.begin() + 0x30, icon.end(), 0);
    const std::size_t ox = (32 - std::min<std::size_t>(ow, 32)) / 2, oy = 32 - std::min<std::size_t>(oh, 31) - 1;
    for (std::size_t frame = 0; frame < 2; ++frame)
        for (std::size_t y = 0; y < 32; ++y)
            for (std::size_t x = 0; x < 32; ++x) {
                const long sy = static_cast<long>(y) - static_cast<long>(oy) + static_cast<long>(frame);  // fotograma 2: un píxel más arriba
                const long sx = static_cast<long>(x) - static_cast<long>(ox);
                if (sy < 0 || sx < 0 || sy >= 32 || sx >= 32) continue;
                const int v = small[static_cast<std::size_t>(sy)][static_cast<std::size_t>(sx)];
                if (!v) continue;
                const int c = maps[static_cast<std::size_t>(best)][static_cast<std::size_t>(v)];
                const std::size_t tile = frame * 16 + (y / 8) * 4 + x / 8, at = 0x30 + tile * 32 + (y % 8) * 4 + (x % 8) / 2;
                icon[at] = static_cast<std::uint8_t>(x % 2 ? (icon[at] & 0x0F) | c << 4 : (icon[at] & 0xF0) | c);
            }
    return true;
}

}  // namespace

std::vector<std::vector<std::string>> read_csv(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string field;
    bool quoted = false, header = true;
    const auto end_row = [&] {
        row.push_back(field);
        field.clear();
        if (!header && !(row.size() == 1 && row[0].empty())) rows.push_back(row);
        header = false;
        row.clear();
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (quoted) {
            if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') { field += '"'; ++i; }
            else if (c == '"') quoted = false;
            else field += c;
        } else if (c == '"') quoted = true;
        else if (c == ',') { row.push_back(field); field.clear(); }
        else if (c == '\n') end_row();
        else if (c != '\r') field += c;
    }
    if (!field.empty() || !row.empty()) end_row();
    return rows;
}

namespace {

// Movimientos de Gen V que sirven de plantilla de datos (36 bytes de a/0/2/1) según el tipo de efecto.
constexpr int kTackle = 33, kSurf = 57, kGrowl = 45, kSwordsDance = 14, kRecover = 105, kThunderbolt = 85,
              kPsychic = 94, kGigaDrain = 202, kToxic = 92, kChargeBeam = 451;
constexpr std::size_t kMoveNames = 403, kMoveNamesUpper = 488, kMoveDescriptions = 402, kMoveUsed = 16;

using TextChars = std::vector<std::uint16_t>;

// Caracteres de un texto sin el terminador.
TextChars plain_name(TextChars s) {
    while (!s.empty() && s.back() == 0xFFFF) s.pop_back();
    return s;
}

// Mayúsculas en español (ASCII y vocales acentuadas, ñ, ü).
std::string upper_es(const std::string& s) {
    static const std::pair<const char*, const char*> accents[] = {{"á", "Á"}, {"é", "É"}, {"í", "Í"}, {"ó", "Ó"}, {"ú", "Ú"}, {"ñ", "Ñ"}, {"ü", "Ü"}};
    std::string out;
    for (std::size_t i = 0; i < s.size();) {
        bool done = false;
        for (const auto& [lo, up] : accents)
            if (s.compare(i, std::strlen(lo), lo) == 0) { out += up; i += std::strlen(lo); done = true; break; }
        if (!done) { out += static_cast<char>(std::toupper(static_cast<unsigned char>(s[i]))); ++i; }
    }
    return out;
}

// Parte un texto en líneas de como mucho `width` caracteres (por palabras) con '\n'.
std::string wrap_text(const std::string& text, std::size_t width) {
    std::string out, line, word;
    std::istringstream in(text);
    while (in >> word) {
        if (!line.empty() && utf8_length(line) + 1 + utf8_length(word) > width) { out += line + '\n'; line.clear(); }
        line += (line.empty() ? "" : " ") + word;
    }
    out += line;
    return out.empty() ? "-" : out;
}

int stat_id(const std::string& s) {
    static const std::map<std::string, int> ids{{"atk", 1}, {"def", 2}, {"spa", 3}, {"spd", 4}, {"spe", 5}, {"accuracy", 6}, {"evasion", 7}};
    return ids.count(s) ? ids.at(s) : 0;
}
int condition_id(const std::string& s) {
    static const std::map<std::string, int> ids{{"par", 1}, {"slp", 2}, {"frz", 3}, {"brn", 4}, {"psn", 5}, {"tox", 5}, {"confusion", 6}};
    return ids.count(s) ? ids.at(s) : 0;
}
int move_target(const std::string& t) {
    if (t == "self" || t == "allySide" || t == "allyTeam" || t == "adjacentAllyOrSelf") return 7;
    if (t == "allAdjacentFoes" || t == "foeSide") return 5;
    if (t == "allAdjacent" || t == "all") return 4;
    return 0;
}

// Datos de Gen V para un movimiento de Showdown: una plantilla del mismo tipo de efecto con tipo, categoría,
// potencia, precisión, PP, prioridad, efecto secundario, cambios de características y banderas propios.
// Movimientos (número de Showdown) con la mecánica de un movimiento de Gen V: se copian sus datos como
// plantilla, y el runtime (capacidad 32) les da sus manejadores de combate. Misma lista que MOVE_DONORS.
static int native_move_template(int num) {
    static const std::map<int, int> donors{
        {681, 500}, {717, 162}, {802, 153}, {812, 369}, {813, 167}, {820, 284}, {839, 474}, {844, 506},
        {853, 136}, {877, 162}, {894, 368}, {916, 136}, {588, 182}, {596, 182}, {661, 182}, {792, 182},
        {852, 182}, {908, 182}, {610, 206}, {666, 505}, {671, 266}, {847, 87}, {848, 542},
        {866, 229}, {873, 280}, {883, 258}, {881, 258}, {706, 280}, {912, 378}, {663, 498}, {593, 364}, {566, 467}, {669, 76}, {604, 150}, {580, 150}, {581, 150}, {678, 150},
        {909, 389}, {918, 389}, {882, 349}, {850, 347}, {800, 13}, {905, 13}, {659, 105},
        {829, 379}, {867, 272}, {660, 252}, {816, 105}, {849, 105}, {561, 182}, {694, 115}, {775, 187}, {868, 187}, {747, 187}, {752, 187}, {880, 226}, {668, 220}, {685, 220}};
    const auto it = donors.find(num);
    return it == donors.end() ? 0 : it->second;
}

Bytes gen5_move_data(const mods::Json& m, const Narc& moves, int engine_type) {
    const std::string category = m["category"].str();
    const bool status = category == "Status";
    const auto& secondary = m["secondary"];
    const auto& self = m["self"];
    std::map<std::string, int> boosts;
    std::map<std::string, int> boost_chances;
    bool boosts_self = false;
    int chance = 0, condition = 0, flinch = 0;
    for (const auto& [k, v] : m["boosts"].items()) boosts[k] = static_cast<int>(v.num());
    if (!boosts.empty()) boosts_self = m["target"].str() == "self";
    for (const auto& [k, v] : self["boosts"].items()) { boosts[k] = static_cast<int>(v.num()); boosts_self = true; chance = 100; }
    if (secondary.is_object()) {
        chance = static_cast<int>(secondary["chance"].num(100));
        for (const auto& [k, v] : secondary["boosts"].items()) boosts[k] = static_cast<int>(v.num());
        for (const auto& [k, v] : secondary["self"]["boosts"].items()) { boosts[k] = static_cast<int>(v.num()); boosts_self = true; }
        condition = condition_id(secondary["status"].str(secondary["volatileStatus"].str()));
        if (secondary["volatileStatus"].str() == "flinch") flinch = chance;
    }
    // Los retrocesos tienen su propio byte de probabilidad. En Triple Flecha
    // la tirada de retroceso es independiente de la bajada de Defensa.
    for (const auto& effect : m["secondaries"].elements()) {
        const int rate = static_cast<int>(effect["chance"].num(100));
        if (effect["volatileStatus"].str() == "flinch") flinch = rate;
        for (const auto& [stat, amount] : effect["boosts"].items()) {
            boosts[stat] = static_cast<int>(amount.num());
            boost_chances[stat] = rate;
        }
    }
    if (status) condition = condition_id(m["status"].str(m["volatileStatus"].str()));
    // Cambios que Showdown aplica en onHit y que el donante nativo lee de los datos.
    static const std::map<int, std::vector<std::pair<std::string, int>>> kHitBoosts{
        {575, {{"atk", -1}, {"spa", -1}}}, {882, {{"atk", 1}, {"spe", 1}}}, {850, {{"spa", 1}, {"spd", 1}}}};
    if (const auto hb = kHitBoosts.find(static_cast<int>(m["num"].num())); hb != kHitBoosts.end() && boosts.empty()) {
        for (const auto& [stat, amount] : hb->second) boosts[stat] = amount;
        boosts_self = m["target"].str() == "self";
    }
    const bool drain = m["drain"].is_array(), recoil = m["recoil"].is_array();
    const bool heal = m["heal"].is_array();
    int templ = status ? kGrowl : (category == "Physical" ? kTackle : kSurf);
    if (status && heal) templ = kRecover;
    else if (status && condition) templ = kToxic;
    else if (status && boosts_self) templ = kSwordsDance;
    else if (!status && drain) templ = kGigaDrain;
    else if (!status && condition && !flinch) templ = kThunderbolt;
    else if (!status && !boosts.empty()) templ = boosts_self ? kChargeBeam : kPsychic;
    // Cerco Dimensión y Vendaval Gélido conservan sus manejadores de Amago y
    // Vendaval en el runtime. Sus datos usan las calidades nativas de etapas.
    if (const int native = native_move_template(static_cast<int>(m["num"].num()))) templ = native;
    Bytes d = moves.files.at(static_cast<std::size_t>(templ));
    d.resize(36, 0);
    d[0] = static_cast<std::uint8_t>(engine_type);
    d[2] = static_cast<std::uint8_t>(status ? 0 : category == "Physical" ? 1 : 2);
    d[3] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(m["basePower"].num()), 0, 255));
    d[4] = static_cast<std::uint8_t>(m["accuracy"].is_bool() ? 101 : std::clamp(static_cast<int>(m["accuracy"].num(100)), 1, 100));
    d[5] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(m["pp"].num(10)), 1, 64));
    d[6] = static_cast<std::uint8_t>(static_cast<std::int8_t>(m["priority"].num()));
    if (m["multihit"].is_array() && m["multihit"].size() == 2)
        d[7] = static_cast<std::uint8_t>(static_cast<int>(m["multihit"][0].num()) | static_cast<int>(m["multihit"][1].num()) << 4);
    else if (m["multihit"].is_int()) d[7] = static_cast<std::uint8_t>(static_cast<int>(m["multihit"].num()) * 0x11);
    else d[7] = 0;
    if (condition) { d[8] = static_cast<std::uint8_t>(condition); d[9] = 0; d[10] = static_cast<std::uint8_t>(status ? 0 : chance); }
    // Gen V reserva el valor 6 para un golpe crítico garantizado.
    d[14] = m["willCrit"].boolean() ? 6 : static_cast<std::uint8_t>(m["critRatio"].num(1) > 1 ? 1 : 0);
    d[15] = static_cast<std::uint8_t>(flinch);
    if (drain) d[18] = static_cast<std::uint8_t>(100 * static_cast<int>(m["drain"][0].num()) / std::max(1, static_cast<int>(m["drain"][1].num())));
    else if (recoil) d[18] = static_cast<std::uint8_t>(-100 * static_cast<int>(m["recoil"][0].num()) / std::max(1, static_cast<int>(m["recoil"][1].num())));
    if (heal) d[19] = static_cast<std::uint8_t>(100 * static_cast<int>(m["heal"][0].num()) / std::max(1, static_cast<int>(m["heal"][1].num())));
    // Curación que Showdown calcula en onHit: Recogearena la mitad; Cura Selvática y Plegaria Lunar un cuarto, al usuario.
    static const std::map<int, int> kHitHeal{{659, 50}, {816, 25}, {849, 25}};
    if (const auto hh = kHitHeal.find(static_cast<int>(m["num"].num())); hh != kHitHeal.end()) d[19] = static_cast<std::uint8_t>(hh->second);
    // Cabeza Sorpresa, Metaláser y Clorofiláser: el byte de curación negativo es el coste en PS máximos (MOVE_PARAM_HP_COST),
    // que el motor cobra tras el golpe.
    // Proliferación: de 1 a 10 golpes (Showdown repite la precisión en cada golpe).
    if (static_cast<int>(m["num"].num()) == 860) d[7] = static_cast<std::uint8_t>(1 | 10 << 4);
    if (m["mindBlownRecoil"].boolean() || m["chloroblastRecoil"].boolean())
        d[19] = static_cast<std::uint8_t>(static_cast<std::int8_t>(-50));
    d[20] = static_cast<std::uint8_t>(move_target(m["target"].str()));
    if (static_cast<int>(m["num"].num()) == 816 || static_cast<int>(m["num"].num()) == 849) d[20] = 7;
    std::size_t slot = 0;
    for (std::size_t k = 21; k < 30; ++k) d[k] = 0;
    for (const auto& [stat, amount] : boosts) {
        if (slot >= 3 || !stat_id(stat)) continue;
        d[21 + slot] = static_cast<std::uint8_t>(stat_id(stat));
        d[24 + slot] = static_cast<std::uint8_t>(static_cast<std::int8_t>(amount));
        const auto own_chance = boost_chances.find(stat);
        d[27 + slot] = static_cast<std::uint8_t>(status ? 0 : own_chance == boost_chances.end() ? chance : own_chance->second);
        ++slot;
    }
    // Bits nativos de MoveData. La carga y la recarga requieren validar sus fases de combate aparte.
    constexpr std::array<const char*, 14> gen5_flags = {
        "contact", nullptr, nullptr, "protect", "reflectable", "snatch", "mirror", "punch",
        "sound", "gravity", "defrost", "distance", "heal", "bypasssub",
    };
    const auto& source_flags = m["flags"];
    std::uint32_t flags = u32(d, 32);
    for (std::size_t bit = 0; bit < gen5_flags.size(); ++bit) {
        if (!gen5_flags[bit]) continue;
        const auto mask = std::uint32_t{1} << bit;
        if (source_flags[gen5_flags[bit]].num() > 0) flags |= mask;
        else flags &= ~mask;
    }
    // Geocontrol: la plantilla es de subidas propias; el bit de carga (MOVE_FLAG_CHARGE) hace que el motor gaste el
    // primer turno en cargar, sin manejador ni texto.
    if (static_cast<int>(m["num"].num()) == 601) flags |= 2;
    put32(d, 32, flags);
    return d;
}

// Una sola variante evita secuencias de carga que esperan una segunda invocación.
// Entre los donantes utilizables se priorizan el tipo, la categoría y la potencia.
// Con `preferred` (movimientos de Gen V con la misma forma de ataque según las banderas de Showdown: mordisco,
// puño, corte, sonido, pulso, bomba o viento), la animación sale de uno de ellos si hay alguno utilizable.
std::size_t animation_donor(const Narc& moves, const Narc& anims, int engine_type, int category, int power,
                            const std::set<int>& preferred = {}) {
    std::size_t best = 0;
    int best_score = 1 << 30;
    for (std::size_t i = 1; i < moves.files.size() && i <= 559; ++i) {
        const auto& d = moves.files[i];
        const auto& script = anims.files[i];
        if (d.size() < 6 || d[2] != category || script.size() < 60 || script[0] != 1) continue;
        const int score = (preferred.count(static_cast<int>(i)) ? 0 : 2000) + (d[0] == engine_type ? 0 : 1000) +
                          std::abs(d[3] - power);
        if (score < best_score) { best_score = score; best = i; }
    }
    return best;
}


// --- Objetos posteriores a Gen V en números que el juego deja sin usar ---
// 113–115 (sin uso) y 505–531 (Tarjetas Datos, sin uso en B2/W2). Sus datos (a/0/2/4) se copian de un objeto
// parecido, los nombres y descripciones vienen de PokeAPI (español) y el uso, los iconos y los efectos en combate
// los aplica gen5 con la tabla objetos.bin (GEN5_ITEMS, ver ExpansionResult::item_table).
struct NewItem {
    int number;       // número del objeto en el juego
    int pokeapi;      // id de PokeAPI (nombre y descripción)
    int data_donor;   // objeto de Gen V cuyos datos se copian
    int kind;         // 1–25 menta (naturaleza + 1), 0x40 Cápsula, 0x41 Parche, 0 objeto de combate
    int battle_donor; // objeto de Gen V cuyos efectos usa en combate (0 = ninguno)
    int battle_type;  // tipo que comprueba en combate (−1 = el del donante)
    int icon_donor;   // objeto de Gen V cuyo icono usa
    int price;        // precio en tienda
    int shop;         // archivo de a/2/8/2 donde se vende (−1 = ninguno)
    int mega_row = -1;  // fila personal de la megaforma para la paleta del icono
};

constexpr int kRareBone = 106, kEverstone = 229, kMegaStoneKind = 0x50, kMemoryKind = 0x52;
// Silvally y los tipos de sus Discos, en el orden de sus formas (PokeAPI): forma n = tipo n de Gen V (Hada, 17).
constexpr int kSilvally = 773;
constexpr const char* kMemoryTypes[] = {"fighting", "flying", "poison", "ground", "rock", "bug", "ghost", "steel", "fire",
                                        "water", "grass", "electric", "psychic", "ice", "dragon", "dark", "fairy"};
constexpr int kHpUp = 45, kMindPlate = 307, kPsychicGem = 557, kPayapaBerry = 193, kMentalHerb = 219, kPpMax = 53,
              kAbilityUrge = 611;
constexpr int kVitaminShop = 26, kHeldItemShop = 22;
// Megapiedras y Discos (decisión del usuario, 01/12/2026): 5000 ₽ cada uno, a la venta en las tiendas de inciensos
// y objetos equipables (22), de objetos de combate (20) y de hierbas (21), por ese orden hasta llenar cada lista.
constexpr int kStonePrice = 5000, kAutoShop = -2;
constexpr int kAutoShops[] = {kHeldItemShop, 20, 21};
constexpr std::size_t kItemTableHeader = 16, kItemTableEntry = 8, kItemTableCount = 1024;
// G5IT v4 limita los alias al último bit del Espacio Libre de la bolsa (671). G5IT v5 (Gen5 107) llega a la
// última fila de la tabla: los huecos de BagSave guardan el ID en 16 bits y gen5 deja fuera del Espacio Libre
// los objetos por encima de 671. La tabla de bolsillos de combate tiene un byte por ID hasta ese límite.
constexpr std::size_t kLastNativeItem = 638, kLastBagItem = 21 * 32 - 1, kLastWideItem = kItemTableCount - 1;
constexpr std::size_t last_item_for(std::uint8_t version) { return version >= 5 ? kLastWideItem : kLastBagItem; }
constexpr int kFullHeal = 27, kLumioseGalette = 639;
constexpr std::size_t kItemDescriptions = 63, kItemNames = 64, kItemPlurals = 482, kPartyListText = 178,
                      kHealedMessage = 52;

std::vector<NewItem> new_items() {
    // Mentas de PokeAPI 1289–1309 → naturaleza de Gen V (0 Fuerte … 24 Rarita).
    constexpr int mint_nature[21] = {1, 3, 4, 2, 5, 8, 9, 7, 15, 16, 19, 17, 20, 21, 23, 22, 10, 11, 13, 14, 12};
    std::vector<NewItem> items;
    for (int k = 0; k < 21; ++k)
        items.push_back({505 + k, 1289 + k, kHpUp, mint_nature[k] + 1, 0, -1, kMentalHerb, 20000, kVitaminShop});
    items.push_back({526, 685, kHpUp, 0x40, 0, -1, kPpMax, 10000, kVitaminShop});
    items.push_back({527, 1657, kHpUp, 0x41, 0, -1, kAbilityUrge, 50000, kVitaminShop});
    items.push_back({113, 684, kMindPlate, 0, kMindPlate, kGen5FairyType, kMindPlate, 10000, kHeldItemShop});
    items.push_back({114, 731, kPsychicGem, 0, kPsychicGem, kGen5FairyType, kPsychicGem, 2000, kHeldItemShop});
    items.push_back({115, 723, kPayapaBerry, 0, kPayapaBerry, kGen5FairyType, kPayapaBerry, 2000, kHeldItemShop});
    return items;
}

// Inserta las variables de un mensaje del juego (p. ej. el nombre del Pokémon) entre dos textos.
TextChars message_with_variable(const TextChars& original, const std::string& before, const std::string& after) {
    std::size_t at = 0;
    while (at < original.size() && original[at] != 0xF000) ++at;
    if (at + 2 >= original.size()) return to_gen5_chars(before + after);
    const std::size_t end = std::min(original.size(), at + 3 + original[at + 2]);
    TextChars out = to_gen5_chars(before);
    out.pop_back();
    out.insert(out.end(), original.begin() + static_cast<std::ptrdiff_t>(at), original.begin() + static_cast<std::ptrdiff_t>(end));
    const auto tail = to_gen5_chars(after);
    out.insert(out.end(), tail.begin(), tail.end());
    return out;
}

bool add_item_party_messages(Narc& text, const Bytes& items, std::size_t extra, std::string& error) {
    if (!extra) return true;
    auto& bank = text.files.at(kPartyListText);
    auto party = decode_gen5_raw(bank);
    const auto already = static_cast<std::size_t>(u16(items, 6)) + 27;
    const std::pair<const char*, const char*> added[] = {
        {"¡", " ha ganado\npuntos de experiencia!"},
        {"¡Se han restablecido los\npuntos de base de ", "!"},
        {"¡", " ha completado\nel Entrenamiento Extremo!"},
        {"¡", " ha cambiado de estilo!"},
    };
    if (extra > std::size(added) || party.size() < already || party.size() > already + std::size(added) ||
        party.size() <= kHealedMessage) {
        error = "La lista del equipo no tiene los mensajes esperados para los objetos.";
        return false;
    }
    if (party.size() >= already + extra) return true;
    const auto healed = party.at(kHealedMessage);
    for (auto next = party.size() - already; next < extra; ++next)
        party.push_back(message_with_variable(healed, added[next].first, added[next].second));
    bank = encode_gen5_raw(party, bank);
    return true;
}

constexpr std::size_t kItemFlingPower = 6;
constexpr std::uint8_t kEjectPackFlingPower = 50;

bool add_eject_pack_battle_message(Narc& text, std::string& error) {
    constexpr std::size_t message = 1005;
    const auto expected = to_gen5_chars("¡Se activó la Mochila Escape!");
    for (const std::size_t file : {std::size_t{17}, std::size_t{19}}) {
        if (file >= text.files.size()) {
            error = "Falta el banco de avisos de combate.";
            return false;
        }
        auto& payload = text.files[file];
        auto bank = decode_gen5_raw(payload);
        if (bank.size() > message && bank[message] == expected) continue;
        if (bank.size() != message) {
            error = "El banco de combate no reserva la entrada 1005 para la Mochila Escape.";
            return false;
        }
        bank.push_back(expected);
        payload = encode_gen5_raw(bank, payload);
    }
    return true;
}


// Números de objeto que Blanco 2 y Negro 2 no usan, para las megapiedras: los libres (120–133, 426–427, 528–531)
// y los objetos clave de Cuarta Generación y HeartGold/SoulSilver que el juego conserva sin poder obtenerlos
// (Kit Explorador… Monedero, cañas Vieja y Buena, objetos de Sinnoh y Johto, Bonguris). El runtime los reasigna
// al bolsillo de objetos equipables.
std::vector<int> mega_stone_numbers() {
    std::vector<int> n;
    for (int k = 120; k <= 133; ++k) n.push_back(k);
    for (int k : {426, 427, 528, 529, 530, 531}) n.push_back(k);
    for (int k = 428; k <= 446; ++k) n.push_back(k);
    for (int k : {448, 449}) n.push_back(k);
    for (int k = 451; k <= 465; ++k) n.push_back(k);
    for (int k = 467; k <= 491; ++k) n.push_back(k);
    for (int k = 501; k <= 504; ++k) n.push_back(k);
    for (int k = 592; k <= 610; ++k) n.push_back(k);  // objetos del Lanzador (solo en conexión), al final
    // Tras las megapiedras, para los Discos de Silvally: más objetos del Lanzador (Tiraobjeto, Activaobjeto,
    // Quitaestado, Directo 3) y el 622, sin nombre. El 611 (Habilitador) se conserva: es el icono del Parche.
    for (int k : {612, 613, 614, 615, 622}) n.push_back(k);
    // Siete de esos números son objetos que la historia sí entrega (el Mapa, el Zahorí, el Bloc amigos…): sus piedras van a
    // números que Blanco 2 y Negro 2 no reparten, en la misma posición de la lista.
    for (auto& k : n)
        for (const auto& [story, stone] : kStoryItemStones)
            if (k == story) k = stone;
    return n;
}

// Discos de Silvally (PokeAPI «<tipo>-memory»), con los números libres que dejan las megapiedras. Comparten el
// icono de la Tabla de su tipo. Cómo se obtienen sigue pendiente: sin tienda salvo en la QA.
std::vector<NewItem> memories(const ExpansionSources& sources, const ExpansionResult& out, std::size_t first_number,
                              std::vector<std::string>& warnings) {
    static constexpr int kPlates[] = {303, 306, 304, 305, 309, 308, 310, 313, 298, 299, 301, 300, 307, 302, 311, 312, 307};
    std::vector<NewItem> items;
    const auto silvally = std::find_if(out.forms.begin(), out.forms.end(), [](const auto& f) { return f.identifier == "silvally-fighting"; });
    if (silvally == out.forms.end()) return items;
    std::map<std::string, int> pokeapi_item;
    for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "items.csv")))
        if (r.size() >= 2) pokeapi_item[r[1]] = to_int(r[0]);
    const auto numbers = mega_stone_numbers();
    for (std::size_t t = 0; t < std::size(kMemoryTypes); ++t) {
        const auto id = pokeapi_item.find(std::string(kMemoryTypes[t]) + "-memory");
        const auto form = std::find_if(out.forms.begin(), out.forms.end(),
                                       [&](const auto& f) { return f.identifier == std::string("silvally-") + kMemoryTypes[t]; });
        if (id == pokeapi_item.end() || form == out.forms.end() || first_number + items.size() >= numbers.size()) {
            warnings.push_back(std::string("disco ") + kMemoryTypes[t] + ": sin nombre, forma o número libre");
            continue;
        }
        items.push_back({numbers[first_number + items.size()], id->second, kPlates[t], kMemoryKind, expansion_index(kSilvally),
                         form->form, kPlates[t], kStonePrice, kAutoShop});
    }
    return items;
}

// Megapiedras de Showdown («megaStone»: {Especie: "Especie-Mega…"}) para las megas añadidas.
std::vector<NewItem> mega_stones(const ExpansionSources& sources, ExpansionResult& out) {
    std::vector<NewItem> stones;
    if (sources.items_js.empty() || out.megas.empty()) return stones;
    std::map<std::string, int> pokeapi_item;  // identificador de PokeAPI → id
    for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "items.csv")))
        if (r.size() >= 2) pokeapi_item[r[1]] = to_int(r[0]);
    const std::regex entry(R"re(([a-z0-9]+):\{name:"[^"]*",spritenum:\d+,megaStone:\{"?[^:"]+"?:"([^"]+)")re");
    const auto numbers = mega_stone_numbers();
    std::size_t next = 0;
    for (std::sregex_iterator it(sources.items_js.begin(), sources.items_js.end(), entry), end; it != end; ++it) {
        std::string form = (*it)[2].str();
        std::transform(form.begin(), form.end(), form.begin(), [](unsigned char c) { return static_cast<char>(c == ' ' ? '-' : std::tolower(c)); });
        // Showdown abrevia el sexo de las formas de Meowstic («meowstic-m-mega»; PokeAPI «meowstic-male-mega»).
        for (const auto& [from, to] : {std::pair{std::string("-m-mega"), std::string("-male-mega")}, {"-f-mega", "-female-mega"}})
            if (form.size() > from.size() && form.compare(form.size() - from.size(), from.size(), from) == 0)
                form = form.substr(0, form.size() - from.size()) + to;
        const auto mega = std::find_if(out.megas.begin(), out.megas.end(), [&](const auto& m) { return m.identifier == form; });
        if (mega == out.megas.end() || next >= numbers.size()) {
            out.warnings.push_back("megapiedra " + (*it)[1].str() + ": " + (mega == out.megas.end() ? "sin forma «" + form + "»" : "sin número libre"));
            continue;
        }
        // El identificador de PokeAPI es el de Showdown con guiones («charizarditex» → «charizardite-x»).
        int id = 0;
        for (const auto& [identifier, pid] : pokeapi_item) {
            std::string plain;
            for (char c : identifier) if (c != '-') plain += c;
            if (plain == (*it)[1].str()) { id = pid; break; }
        }
        if (!id) { out.warnings.push_back("megapiedra " + (*it)[1].str() + ": sin nombre en PokeAPI"); continue; }
        const int species = mega->national <= 649 ? mega->national : expansion_index(mega->national);
        out.warnings.push_back("megapiedra " + (*it)[1].str() + " = objeto " + std::to_string(numbers[next]) + " (" + form + ")");
        stones.push_back({numbers[next++], id, kRareBone, kMegaStoneKind, species, mega->form, kEverstone, kStonePrice,
                          kAutoShop, mega->row});
    }
    return stones;
}

// Arte original en 32×32. El contorno funciona sobre fondos claros y oscuros. Los cortes se asignan por ID
// de piedra y las dos rampas toman los tipos de la megaforma. Ningún píxel viene del gráfico del donante.
struct Pixel { int x, y; };
using StoneCut = std::array<Pixel, 6>;
constexpr StoneCut kStoneCuts[] = {
    {{{12, 4}, {20, 8}, {23, 17}, {16, 27}, {9, 22}, {6, 13}}},
    {{{6, 8}, {18, 5}, {25, 11}, {24, 21}, {13, 25}, {5, 19}}},
    {{{15, 4}, {22, 10}, {26, 17}, {16, 25}, {7, 21}, {5, 15}}},
    {{{9, 5}, {19, 6}, {25, 13}, {21, 24}, {13, 27}, {7, 19}}},
    {{{10, 7}, {22, 6}, {25, 12}, {22, 22}, {9, 24}, {5, 17}}},
    {{{14, 5}, {20, 9}, {26, 18}, {22, 24}, {9, 25}, {5, 18}}},
    {{{13, 5}, {21, 7}, {25, 15}, {21, 22}, {11, 26}, {6, 17}}},
    {{{8, 6}, {18, 7}, {25, 14}, {23, 22}, {13, 25}, {5, 17}}},
};
constexpr std::uint32_t kStoneColors[] = {
    0xa8a19b, 0xc46143, 0x75a7cf, 0x8d53a5, 0xc79749, 0x92836e, 0x7a9b38,
    0x6b62aa, 0x809ea7, 0xd75b40, 0x367bc3, 0x4a9e63, 0xd8b849, 0xcf668d,
    0x69b7c6, 0x716ad1, 0x655977, 0xa8a19b, 0xdb83ad,
};
constexpr std::size_t kItemCharsData = 0x30, kItemPaletteData = 0x28, kItemGraphicsSize = 512;

bool inside_cut(const StoneCut& cut, int x, int y) {
    for (std::size_t i = 0; i < cut.size(); ++i) {
        const auto a = cut[i];
        const auto b = cut[(i + 1) % cut.size()];
        if ((b.x - a.x) * (y - a.y) < (b.y - a.y) * (x - a.x)) return false;
    }
    return true;
}

std::uint32_t mix_rgb(std::uint32_t a, std::uint32_t b, unsigned strength) {
    std::uint32_t rgb = 0;
    for (unsigned channel = 0; channel < 24; channel += 8) {
        const auto blended = (((a >> channel) & 255) * (100 - strength) + ((b >> channel) & 255) * strength) / 100;
        rgb |= blended << channel;
    }
    return rgb;
}

bool append_stone_icon(Narc& graphics, const Bytes& form, int item, std::string& error) {
    const Bytes& chars_template = graphics.files.at(2);
    const Bytes& palette_template = graphics.files.at(3);
    if (chars_template.size() != kItemCharsData + kItemGraphicsSize ||
        palette_template.size() != kItemPaletteData + kItemGraphicsSize ||
        std::memcmp(chars_template.data(), "RGCN", 4) || std::memcmp(palette_template.data(), "RLCN", 4) ||
        u32(chars_template, 0x1c) != 3 || u32(palette_template, 0x18) != 3 ||
        graphics.files.size() >= std::numeric_limits<std::uint16_t>::max() || form.size() < 8 ||
        form[6] >= std::size(kStoneColors) || form[7] >= std::size(kStoneColors)) {
        error = "Formato no reconocido al generar el icono de la megapiedra " + std::to_string(item) + ".";
        return false;
    }
    Bytes chars(chars_template.begin(), chars_template.begin() + kItemCharsData);
    Bytes palette(palette_template.begin(), palette_template.begin() + kItemPaletteData);
    chars.resize(kItemCharsData + kItemGraphicsSize);
    palette.resize(kItemPaletteData + kItemGraphicsSize);
    constexpr std::uint32_t kInk = 0x27263a, kLight = 0xfff5df;
    const auto main = kStoneColors[form[6]];
    const auto secondary = form[6] == form[7]
        ? kStoneColors[(form[6] + 6 + static_cast<unsigned>(item) / 8) % std::size(kStoneColors)]
        : kStoneColors[form[7]];
    const std::uint32_t colors[] = {0, kInk, mix_rgb(kInk, main, 53), main, mix_rgb(main, kLight, 29),
        mix_rgb(main, kLight, 64), mix_rgb(kInk, secondary, 59), mix_rgb(secondary, kLight, 18),
        mix_rgb(secondary, kLight, 46), 0xfffdf2};
    for (std::size_t i = 1; i < std::size(colors); ++i) {
        const auto rgb = colors[i];
        put16(palette, kItemPaletteData + i * 2, ((rgb >> 19) & 31) | ((rgb >> 6) & (31 << 5)) | ((rgb << 7) & (31 << 10)));
    }

    const auto& cut = kStoneCuts[item % std::size(kStoneCuts)];
    const int angle = (item / 8) % 3 - 1;
    const int seam = 11 + (item / 24) % 5;
    const bool mirror = (item / 8) % 2 != 0;
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) {
        const int u = mirror ? 31 - x : x;
        if (!inside_cut(cut, u, y)) continue;
        const int ridge = 16 + (y - 16) * angle / 3;
        const int join = y + (u - 16) / 3;
        int ink = u < ridge ? 4 : 3;
        if (join < seam - 2) ink = u < ridge ? 5 : 4;
        if (join >= seam + 7) ink = u < ridge ? 7 : 6;
        if (join == seam + 6) ink = 8;
        if (u >= ridge - 5 && u <= ridge - 3 && join == seam - 3) ink = 9;
        if (join >= seam + 10 && u >= ridge) ink = 2;
        if (!inside_cut(cut, u - 1, y) || !inside_cut(cut, u + 1, y) ||
            !inside_cut(cut, u, y - 1) || !inside_cut(cut, u, y + 1)) ink = 1;
        const auto tile = (y / 8) * 4 + x / 8;
        chars[kItemCharsData + tile * 32 + (y % 8) * 4 + (x % 8) / 2] |= static_cast<std::uint8_t>(ink << (4 * (x % 2)));
    }
    graphics.files.push_back(std::move(chars));
    graphics.files.push_back(std::move(palette));
    return true;
}

bool add_items(const NdsRom& rom, const ExpansionSources& sources, const Narc& personal, Narc& text, RomPatch& patch, ExpansionResult& out,
               std::string& error) {
    Narc data, shops, counts, battle_pockets;
    Bytes b;
    const auto load = [&](const char* path, Narc& n) {
        const auto id = rom.file_id(path);
        return id && rom.read_file(*id, b) && n.parse(b);
    };
    if (!load("a/0/2/4", data) || data.files.size() < 639 || !load("a/2/8/2", shops) || !load("a/2/8/3", counts) ||
        counts.files.empty() || text.files.size() <= kItemPlurals) {
        out.warnings.push_back("objetos: la ROM no tiene los datos de objetos esperados; no se añaden");
        return true;
    }
    std::map<int, std::string> names;
    for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "item_names.csv")))
        if (r.size() >= 3 && r[1] == "7") names[to_int(r[0])] = r[2];
    std::map<int, std::pair<int, std::string>> descriptions;
    for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "item_flavor_text.csv")))
        if (r.size() >= 4 && r[2] == "7" && to_int(r[1]) >= descriptions[to_int(r[0])].first)
            descriptions[to_int(r[0])] = {to_int(r[1]), r[3]};

    auto name_bank = decode_gen5_raw(text.files.at(kItemNames));
    auto plural_bank = decode_gen5_raw(text.files.at(kItemPlurals));
    auto description_bank = decode_gen5_raw(text.files.at(kItemDescriptions));
    auto party_bank = decode_gen5_raw(text.files.at(kPartyListText));
    if (name_bank.size() < 639 || plural_bank.size() < 639 || description_bank.size() < 639 || party_bank.size() <= kHealedMessage) {
        out.warnings.push_back("objetos: bancos de texto inesperados; no se añaden");
        return true;
    }
    // Mensajes del equipo tras los del juego: 25 de naturaleza, Cápsula y Parche.
    const auto healed = party_bank.at(kHealedMessage);
    const std::size_t message_base = party_bank.size();
    party_bank.insert(party_bank.end(), 25, message_with_variable(healed, "¡La menta actuó sobre ", "!"));
    party_bank.push_back(message_with_variable(healed, "¡", " ha cambiado de habilidad!"));
    party_bank.push_back(message_with_variable(healed, "¡", " ha despertado su habilidad oculta!"));

    Bytes table(kItemTableHeader + kItemTableEntry * kItemTableCount, 0);
    std::memcpy(table.data(), "G5IT", 4);
    table[4] = 2;
    put16(table, 6, static_cast<std::uint32_t>(message_base));
    put16(table, 8, static_cast<std::uint32_t>(kHealedMessage));
    put16(table, 10, static_cast<std::uint32_t>(out.mega_button_maps));  // mapas con el botón MEGA (gen5)
    // Botón «REVIVIR» de la lista del equipo para Plegaria Vital (banco 2, BattlePartyList): gen5 lo muestra en
    // lugar de «CAMBIAR» en la ficha de un debilitado (cabecera de G5IT, bytes 12-13; 0 = sin botón propio).
    constexpr std::size_t kPartyListBank = 2;
    if (text.files.size() > kPartyListBank) {
        auto party_list = decode_gen5_raw(text.files.at(kPartyListBank));
        if (party_list.size() > 21 && party_list.size() < 0xffff) {
            put16(table, 12, static_cast<std::uint32_t>(party_list.size()));
            party_list.push_back(to_gen5_chars("REVIVIR"));
            text.files.at(kPartyListBank) = encode_gen5_raw(party_list, text.files.at(kPartyListBank));
        }
    }
    auto& shop_counts = counts.files.at(0);
    int added = 0;
    auto all_items = new_items();
    const auto stones = mega_stones(sources, out);
    all_items.insert(all_items.end(), stones.begin(), stones.end());
    const auto silvally_memories = memories(sources, out, stones.size(), out.warnings);
    all_items.insert(all_items.end(), silvally_memories.begin(), silvally_memories.end());
    if (sources.qa_wide_items) {
        if (!names.count(728) || !descriptions.count(728) || data.files.size() != kLastNativeItem + 1) {
            error = "Faltan los datos en español de Crêpe Luminalia o la fila 639 ya está ocupada.";
            return false;
        }
        if (!load("a/2/2/8", battle_pockets) || battle_pockets.files.size() != 1 ||
            battle_pockets.files.front().size() < kLastNativeItem + 1) {
            error = "Falta la tabla de bolsillos de la bolsa de combate.";
            return false;
        }
        battle_pockets.files.front().resize(kLastBagItem + 1, 0);
        all_items.push_back({kLumioseGalette, 728, kFullHeal, 0, kFullHeal, -1, kFullHeal, 350, -1});
    }
    Narc item_graphics;
    if (!stones.empty() && (!load("a/0/2/5", item_graphics) || item_graphics.files.size() < 4)) {
        error = "No se encuentra el banco gráfico de objetos a/0/2/5.";
        return false;
    }
    std::size_t stone_icons = 0;
    for (const auto& item : all_items) {
        const auto n = static_cast<std::size_t>(item.number);
        if (!names.count(item.pokeapi)) continue;
        Bytes d = data.files.at(static_cast<std::size_t>(item.data_donor));
        if (d.size() < 36) continue;
        put16(d, 0, static_cast<std::uint32_t>(sources.qa_shop ? 1 : item.price / 10));
        const bool extended = n > kLastNativeItem;
        if (sources.qa_shop || extended)
            for (std::size_t s = 0; s <= 5 && s < shops.files.size() && s < shop_counts.size(); ++s)
                if (shop_counts[s] < 45) {
                    shops.files.at(s).push_back(static_cast<std::uint8_t>(item.number & 0xFF));
                    shops.files.at(s).push_back(static_cast<std::uint8_t>(item.number >> 8));
                    ++shop_counts[s];
                }
        if (item.kind) std::fill(d.begin() + 16, d.begin() + 36, 0);  // sin efectos propios: los aplica gen5
        if (item.kind != kMegaStoneKind && item.battle_type >= 0 && d[7] != 0)  // tipo de Don Natural de las bayas
            put16(d, 8, (u16(d, 8) & ~0x1Fu) | static_cast<std::uint32_t>(item.battle_type));
        if (extended) {
            auto& bits = battle_pockets.files.front();
            bits.at(n) = bits.at(static_cast<std::size_t>(item.data_donor));
            data.files.resize(n + 1, data.files.front());
            if (name_bank.size() <= n) name_bank.resize(n + 1, name_bank.front());
            if (plural_bank.size() <= n) plural_bank.resize(n + 1, plural_bank.front());
            if (description_bank.size() <= n) description_bank.resize(n + 1, description_bank.front());
        }
        data.files.at(n) = d;
        std::string name = names[item.pokeapi];
        if (utf8_length(name) > 16) name = utf8_prefix(name, 16);
        name_bank.at(n) = to_gen5_chars(name);
        plural_bank.at(n) = to_gen5_chars(name);
        const std::string desc = descriptions.count(item.pokeapi) ? descriptions[item.pokeapi].second : name;
        // La descripción de la bolsa tiene tres líneas.
        std::string wrapped = wrap_text(desc, 30);
        std::size_t lines = 0;
        for (std::size_t at = wrapped.find('\n'); at != std::string::npos; at = wrapped.find('\n', at + 1))
            if (++lines == 3) { wrapped.resize(at); break; }
        description_bank.at(n) = to_gen5_chars(wrapped);
        const std::size_t e = kItemTableHeader + n * kItemTableEntry;
        table[e] = static_cast<std::uint8_t>(item.kind);
        table[e + 1] = static_cast<std::uint8_t>(item.kind == kMegaStoneKind || item.kind == kMemoryKind ? item.battle_type
                                                 : item.battle_type >= 0 ? item.battle_type + 1 : 0);
        put16(table, e + 2, static_cast<std::uint32_t>(item.battle_donor));
        if (item.kind == kMegaStoneKind) {
            const auto index = static_cast<std::uint32_t>(item_graphics.files.size());
            if (!append_stone_icon(item_graphics, personal.files.at(static_cast<std::size_t>(item.mega_row)), item.number, error))
                return false;
            put16(table, e + 4, index);
            put16(table, e + 6, index + 1);
            ++stone_icons;
        } else {
            put16(table, e + 4, static_cast<std::uint32_t>(item.icon_donor));
        }
        int shop_id = item.shop;
        if (shop_id == kAutoShop) {
            shop_id = -1;
            for (int s : kAutoShops)
                if (static_cast<std::size_t>(s) < shop_counts.size() && shop_counts[static_cast<std::size_t>(s)] < 45) {
                    shop_id = s;
                    break;
                }
        }
        const auto shop = static_cast<std::size_t>(shop_id);
        if (shop_id >= 0 && shop < shops.files.size() && shop < shop_counts.size() && shop_counts[shop] < 45) {
            auto& list = shops.files.at(shop);
            list.push_back(static_cast<std::uint8_t>(item.number & 0xFF));
            list.push_back(static_cast<std::uint8_t>(item.number >> 8));
            ++shop_counts[shop];
        }
        out.items.push_back(item.number);
        ++added;
    }
    text.files.at(kItemNames) = encode_gen5_raw(name_bank, text.files.at(kItemNames));
    text.files.at(kItemPlurals) = encode_gen5_raw(plural_bank, text.files.at(kItemPlurals));
    text.files.at(kItemDescriptions) = encode_gen5_raw(description_bank, text.files.at(kItemDescriptions));
    text.files.at(kPartyListText) = encode_gen5_raw(party_bank, text.files.at(kPartyListText));
    if (!patch.replace_file(*rom.file_id("a/0/2/4"), data.build(), error) ||
        !patch.replace_file(*rom.file_id("a/2/8/2"), shops.build(), error) ||
        !patch.replace_file(*rom.file_id("a/2/8/3"), counts.build(), error))
        return false;
    if (stone_icons) {
        if (!patch.replace_file(*rom.file_id("a/0/2/5"), item_graphics.build(), error)) return false;
        table[4] = 3;
        out.warnings.push_back("iconos de megapiedras: " + std::to_string(stone_icons));
    }
    if (sources.qa_wide_items) {
        if (!patch.replace_file(*rom.file_id("a/2/2/8"), battle_pockets.build(), error)) return false;
        table[4] = 4;
    }
    out.item_table = std::move(table);
    out.warnings.push_back("objetos: " + std::to_string(added) +
                           " añadidos (21 mentas, Cápsula y Parche Habilidad, Tabla Duende, Gema Hada, Baya Hibis y " +
                           std::to_string(stones.size()) + " megapiedras y " + std::to_string(silvally_memories.size()) +
                           " Discos" + (sources.qa_wide_items ? " y Crêpe Luminalia para QA)" : ")"));
    return true;
}

}  // namespace

AbilityTexts ability_texts(int id, const std::string& name, const std::string& official);

++ b/pokemon/random/src/expansion.cpp
AbilityTexts ability_texts(int id, const std::string& name, const std::string& official) {
    // Habilidades sin texto en español en PokeAPI de6760be. Cada texto dice lo que hace hoy el runtime según
    // INVENTARIO_HABILIDADES.md (no lo que hará): Megasolar solo cambia el daño de Fuego y Agua, Salpicante usa el
    // manejador de Cuerpo Llama e Impulso Anguila aún no sube características al debilitar. La corta cabe en
    // dos líneas de 22.
    struct Own { int id; const char* short_text; const char* info; };
    static const Own kOwn[] = {
        {308, "Sus golpes de contacto superan la Protección.",
         "Sus movimientos de contacto atraviesan Protección, pero solo hacen un cuarto del daño."},
        {309, "Hace Dragón sus golpes Normal y los potencia.",
         "Sus movimientos de tipo Normal pasan a ser de tipo Dragón y su potencia aumenta un poco."},
        {310, "Como con sol: su Fuego sube y su Agua baja.",
         "Sus ataques de tipo Fuego hacen más daño y los de tipo Agua, menos, como bajo un sol intenso. "
         "No cambia el clima."},
        {311, "Puede quemar al que lo toque con un ataque.",
         "Si un movimiento de contacto lo golpea, puede quemar al atacante."},
        {312, "Flota: no le afectan los ataques de Tierra.",
         "Flota sobre el suelo, así que los movimientos de tipo Tierra no le afectan."},
        {313, "Sus ataques de Fuego son más potentes.", "Aumenta mucho la potencia de sus movimientos de tipo Fuego."},
        {314, "Mitad de daño de los ataques de contacto.",
         "Reduce a la mitad el daño de los movimientos de contacto que recibe."},
    };
    AbilityTexts out;
    std::string info = official;
    if (id == kDragonsMaw) {
        out.short_text = "Potencia ataques\nde tipo Dragón.";
    } else if (!official.empty()) {
        // Descripción corta: dos líneas de 22 caracteres como mucho.
        out.short_text = wrap_text(official, 22);
        if (std::count(out.short_text.begin(), out.short_text.end(), '\n') > 1)
            out.short_text = out.short_text.substr(0, out.short_text.find('\n', out.short_text.find('\n') + 1));
    } else if (const auto own = std::find_if(std::begin(kOwn), std::end(kOwn), [&](const Own& o) { return o.id == id; });
               own != std::end(kOwn)) {
        out.short_text = wrap_text(own->short_text, 22);
        info = own->info;
        out.own_text = true;
    } else {
        // Sin texto: se dice, en vez de dejar el hueco en blanco, y el generador lo avisa.
        out.short_text = "Sin descripción.";
        info = "Todavía no hay descripción de esta habilidad.";
        out.missing = true;
    }
    out.info_text = wrap_text(name + ": " + info, 32);
    return out;
}

bool expansion_item_ids(const Bytes& table, std::vector<int>& ids) {
    ids.clear();
    if (table.size() != kItemTableHeader + kItemTableEntry * kItemTableCount ||
        std::memcmp(table.data(), "G5IT", 4) != 0 || table[4] < 1 || table[4] > 5)
        return false;

    std::vector<int> active;
    for (std::size_t id = 0; id < kItemTableCount; ++id) {
        const auto entry = kItemTableHeader + id * kItemTableEntry;
        const auto kind = table[entry];
        const auto type = table[entry + 1];
        const auto donor = u16(table, entry + 2);
        const auto icon = u16(table, entry + 4);
        const auto palette = u16(table, entry + 6);
        if (table[4] >= 4 && id > kLastNativeItem) {
            if (!kind && !type && !donor && !icon && !palette) continue;
            // G5IT v5: un alias puede ser un Caramelo Exp. (tipo 0x42–0x46, donante Caramelo Raro) o el
            // Mochi Reinicio (tipo 0x47).
            const bool candy = table[4] >= 5 && ((kind >= kExpCandyKind && kind < kExpCandyKind + kExpCandySizes &&
                                                  donor == kRareCandy) || kind == kFreshStartKind ||
                                                 kind == kGoldBottleCapKind ||
                                                 (kind == kBeastBallKind && donor == kPokeBall) ||
                                                 (kind >= kNectarKind && kind < kNectarKind + kNectarCount && donor == kRareCandy) ||
                                                 (kind >= kGalaricaKind && kind < kGalaricaKind + kGalaricaCount && donor == kGalaricaDonor) ||
                                                 (kind >= kHeldKindFirst && kind <= kHeldKindLast));
            // Un alias de tipo 0 de v5 puede fijar el tipo que comprueba el manejador del donante (tipo + 1).
            const bool type_ok = !type || (table[4] >= 5 && !kind && type <= 19);
            if (id > last_item_for(table[4]) || (kind && !candy) || !type_ok || !donor || donor > kLastNativeItem ||
                !icon || (!palette && icon > kLastNativeItem))
                return false;
            active.push_back(static_cast<int>(id));
            continue;
        }
        if (!kind && !donor && !type) continue;
        // El motor actual solo tiene datos e índices gráficos para 1–638.
        const bool party = (kind >= 1 && kind <= 25) || kind == 0x40 || kind == 0x41;
        // Megapiedra: «donante» = especie (índice interno) y «tipo» = forma mega.
        // Megapiedra y Disco: «donante» = especie (índice interno) y «tipo» = forma.
        const bool stone = kind == kMegaStoneKind || kind == kMemoryKind;
        if (kind == kMegaStoneKind && table[4] >= 3) {
            if (!icon || !palette || icon == palette) return false;
        }
        if (id == 0 || id > kLastNativeItem ||
            (stone ? !donor || donor > expansion_index(kExpansionLastNational) || !type || type >= kMaxStoredForms
                   : type > kGen5FairyType + 1 || donor > 638 || (kind ? !party || donor || type : !donor)))
            return false;
        active.push_back(static_cast<int>(id));
    }
    // Bytes 14-15: ID de Energía Potenciadora (G5IT v5), un alias activo con donante.
    if (const auto booster = static_cast<int>(u16(table, 14));
        booster && (table[4] < 5 || booster <= static_cast<int>(kLastNativeItem) ||
                    !std::binary_search(active.begin(), active.end(), booster)))
        return false;
    ids = std::move(active);
    return true;
}

namespace {
constexpr std::size_t kMilceryIndex = 974, kAlcremieVirtualFirst = 685;
constexpr std::size_t kPokemonSpriteMembers = 20, kPokemonIconBase = 8;
constexpr std::size_t kAlcremieAddedRows = kAlcremieFormCount - 1;

bool update_milcery_evolution(Bytes& entry) {
    constexpr int kLevelEvolution = 4, kItemEvolution = 8, kShinyStone = 107;
    if (entry.size() != 42 || u16(entry, 0) != kLevelEvolution ||
        u16(entry, 2) != 30 || u16(entry, 4) != kAlcremieIndex)
        return false;
    put16(entry, 0, kItemEvolution);
    put16(entry, 2, kShinyStone);
    return true;
}

void set_alcremie_layout(Bytes& entry, std::size_t first_row, std::size_t first_graphic) {
    put16(entry, kPersonalFormFile, static_cast<std::uint32_t>(first_row));
    put16(entry, kPersonalFormFile + 2, static_cast<std::uint32_t>(first_graphic - kAlcremieVirtualFirst));
    entry[kPersonalFormCount] = kAlcremieFormCount;
    entry[33] &= 0x7f;
}

bool extend_alcremie_measurements(Narc& text, std::size_t first_row) {
    if (text.files.size() <= kDexWeightMessages) return false;
    for (const auto bank : {kDexHeightMessages, kDexWeightMessages}) {
        auto& member = text.files[bank];
        auto entries = decode_gen5_raw(member);
        if (entries.size() <= kAlcremieIndex || entries.size() > first_row) return false;
        const auto measurement = entries[kAlcremieIndex];
        entries.resize(first_row + kAlcremieAddedRows);
        std::fill_n(entries.begin() + first_row, kAlcremieAddedRows, measurement);
        member = encode_gen5_raw(entries, member);
    }
    return true;
}

// Rebuild the permitted data from the installed generation and accept only
// new graphic members. A candidate cannot rewrite another species, move,
// older media, shop, or save; the original patch stays pinned to its seed.
bool migrate_alcremie_layout(RomPatch& output, const NdsRom& installed, const NdsRom& candidate, Narc& text) {
    constexpr std::array paths{"a/0/1/6", "a/0/1/8", "a/0/1/9", "a/0/0/4", "a/0/0/7"};
    std::array<Narc, paths.size()> old, updated;
    for (std::size_t i = 0; i < paths.size(); ++i) {
        const auto old_id = installed.file_id(paths[i]), new_id = candidate.file_id(paths[i]);
        Bytes bytes;
        if (!old_id || !new_id || !installed.read_file(*old_id, bytes) || !old[i].parse(bytes) ||
            !candidate.read_file(*new_id, bytes) || !updated[i].parse(bytes))
            return false;
    }
    auto& [personal, learns, evolves, sprites, icons] = old;
    const auto first_row = personal.files.size();
    const auto first_graphic = (sprites.files.size() + kPokemonSpriteMembers - 1) / kPokemonSpriteMembers;
    const auto end_graphic = first_graphic + kAlcremieAddedRows;
    if (first_row <= kAlcremieIndex || learns.files.size() != first_row || evolves.files.size() != first_row ||
        personal.files[kAlcremieIndex].size() != kPersonalSize ||
        personal.files[kAlcremieIndex][kPersonalFormCount] > 1 || first_graphic < kExpansionFirstIndex ||
        first_row + kAlcremieAddedRows > 0xffff || first_graphic + kAlcremieAddedRows > 0xffff ||
        icons.files.size() > kPokemonIconBase + first_graphic * 2 ||
        !update_milcery_evolution(evolves.files[kMilceryIndex]) || !extend_alcremie_measurements(text, first_row))
        return false;

    const auto original = personal.files[kAlcremieIndex];
    const auto learnset = learns.files[kAlcremieIndex];
    set_alcremie_layout(personal.files[kAlcremieIndex], first_row, first_graphic);
    personal.files.resize(first_row + kAlcremieAddedRows, original);
    learns.files.resize(first_row + kAlcremieAddedRows, learnset);
    evolves.files.resize(first_row + kAlcremieAddedRows, Bytes(42, 0));
    for (auto i : {0, 1, 2})
        if (old[i].files != updated[i].files) return false;

    const auto preserved = [](const auto& bank, const auto& next, std::size_t expected_count) {
        return next.files.size() == expected_count && bank.files.size() <= next.files.size() &&
               std::equal(bank.files.begin(), bank.files.end(), next.files.begin());
    };
    if (!preserved(sprites, updated[3], end_graphic * kPokemonSpriteMembers) ||
        !preserved(icons, updated[4], kPokemonIconBase + end_graphic * 2))
        return false;
    for (std::size_t slot = first_graphic; slot < end_graphic; ++slot) {
        const auto at = slot * kPokemonSpriteMembers;
        for (auto member : {0, 2, 9, 11, 18, 19})
            if (updated[3].files[at + member].empty()) return false;
        const auto& graphic = updated[4].files[kPokemonIconBase + slot * 2];
        if (graphic.empty() || updated[4].files[kPokemonIconBase + slot * 2 + 1].size())
            return false;
    }
    for (std::size_t i = 0; i < paths.size(); ++i) {
        std::string error;
        if (!output.replace_file(*installed.file_id(paths[i]), updated[i].build(), error)) return false;
    }
    return true;
}
}  // namespace

bool migrate_expansion_items(const NdsRom& installed, const Bytes& installed_items,
                             const NdsRom& candidate, const Bytes& candidate_items,
                             Bytes& patch, Bytes& items, std::string& error, bool import_alcremie) {
    std::vector<int> current, planned, additions;
    if (installed.game_code() != candidate.game_code() || installed.overlay().empty() || candidate.overlay().empty() ||
        !expansion_item_ids(installed_items, current) || !expansion_item_ids(candidate_items, planned) ||
        installed_items[4] < 3 || candidate_items[4] < 4 || candidate_items[4] < installed_items[4] ||
        !std::includes(planned.begin(), planned.end(), current.begin(), current.end())) {
        error = "La migración requiere dos paquetes de la misma edición y tablas compatibles.";
        return false;
    }
    std::set_difference(planned.begin(), planned.end(), current.begin(), current.end(), std::back_inserter(additions));
    if (additions.empty() || additions.front() <= static_cast<int>(kLastNativeItem)) {
        error = "La base candidata debe añadir objetos con ID superior a 638.";
        return false;
    }
    const auto added = [&](int id) { return std::binary_search(additions.begin(), additions.end(), id); };
    const auto entry = [](int id) { return kItemTableHeader + static_cast<std::size_t>(id) * kItemTableEntry; };
    const auto previous_booster = installed_items[4] == 5 ? u16(installed_items, 14) : 0;
    const auto candidate_booster = candidate_items[4] == 5 ? u16(candidate_items, 14) : 0;
    if ((previous_booster && candidate_booster != previous_booster) ||
        (!previous_booster && candidate_booster && !added(candidate_booster))) {
        error = "El candidato cambia la identidad de Energía Potenciadora en el catálogo anterior.";
        return false;
    }
    for (int id : current) {
        const auto at = entry(id);
        if (!std::equal(installed_items.begin() + at, installed_items.begin() + at + kItemTableEntry,
                        candidate_items.begin() + at)) {
            error = "La base candidata modifica un objeto ya instalado.";
            return false;
        }
    }

    constexpr char data[] = "a/0/2/4", art[] = "a/0/2/5", battle[] = "a/2/2/8",
                   shop[] = "a/2/8/2", counts[] = "a/2/8/3", text[] = "a/0/0/2";
    RomPatch output(installed);
    const auto load = [&](const char* path, Narc& old_bank, Narc& new_bank, Bytes& replacement) {
        const auto original = installed.file_id(path), updated = candidate.file_id(path);
        Bytes previous;
        if (original && updated && installed.read_file(*original, previous) && candidate.read_file(*updated, replacement) &&
            old_bank.parse(previous) && new_bank.parse(replacement) && !old_bank.files.empty() && !new_bank.files.empty())
            return true;
        error = std::string("Banco de migración ausente o inválido: ") + path;
        return false;
    };
    Narc old_data, new_data, old_art, new_art, old_battle, new_battle, old_shops, new_shops, old_counts, new_counts;
    Bytes data_bytes, art_bytes, battle_bytes, shop_bytes, count_bytes;
    if (!load(data, old_data, new_data, data_bytes) || !load(art, old_art, new_art, art_bytes) ||
        !load(battle, old_battle, new_battle, battle_bytes) || !load(shop, old_shops, new_shops, shop_bytes) ||
        !load(counts, old_counts, new_counts, count_bytes))
        return false;
    const auto prefix = [](const auto& a, const auto& b) {
        return a.size() <= b.size() && std::equal(a.begin(), a.end(), b.begin());
    };
    const auto& old_icons = old_art.files.back();
    const auto& new_icons = new_art.files.back();
    const auto valid_icons = [](const Bytes& map) {
        return map.size() >= 8 && std::memcmp(map.data(), "G5IO\x01\0", 6) == 0 &&
               map.size() == 8 + 6 * static_cast<std::size_t>(u16(map, 6));
    };
    if (old_data.files.size() < kLastNativeItem + 1 || !prefix(old_data.files, new_data.files) ||
        new_data.files.size() != static_cast<std::size_t>(additions.back()) + 1 ||
        new_art.files.size() < old_art.files.size() ||
        !std::equal(old_art.files.begin(), old_art.files.end() - 1, new_art.files.begin()) ||
        !valid_icons(old_icons) || !valid_icons(new_icons) || old_icons.size() > new_icons.size() ||
        !std::equal(old_icons.begin() + 8, old_icons.end(), new_icons.begin() + 8) ||
        new_icons.size() - old_icons.size() > additions.size() * 6) {
        error = "La base candidata debe conservar los datos y los iconos anteriores.";
        return false;
    }
    for (int id : additions) {
        const auto& row = new_data.files[id];
        const auto donor_id = u16(candidate_items, entry(id) + 2);
        const auto kind = candidate_items[entry(id)];
        auto donor = old_data.files.at(donor_id);
        if (row.size() == 36 && donor.size() == 36) {
            if (kind == 0 && ((donor_id >= 45 && donor_id <= 49) || donor_id == 52))
                donor[kItemRowNoEvLimit] |= row[kItemRowNoEvLimit] & kItemNoEvLimitBit;
            if (kind == kHeldEjectPack) donor[kItemFlingPower] = kEjectPackFlingPower;
            if (kind == kHeldRustedSword || kind == kHeldRustedShield) donor[kItemFlingPower] = 0;
            if (kind >= kHeldWellspringMask && kind <= kHeldCornerstoneMask) donor[kItemFlingPower] = 60;
        }
        if (row.size() < 36 || row.size() != donor.size() || !std::equal(row.begin() + 2, row.end(), donor.begin() + 2)) {
            error = "Los datos de un objeto ampliado no coinciden con su efecto nativo.";
            return false;
        }
    }
    std::set<int> icons;
    for (std::size_t at = old_icons.size(); at < new_icons.size(); at += 6) {
        const auto id = u16(new_icons, at), graphic = u16(new_icons, at + 2), palette = u16(new_icons, at + 4);
        if (!added(id) || !icons.insert(id).second || graphic >= new_art.files.size() - 1 ||
            palette >= new_art.files.size() - 1 || nitro_format(new_art.files[graphic]) != "RGCN" ||
            nitro_format(new_art.files[palette]) != "RLCN") {
            error = "Icono nuevo ausente, repetido o incompatible.";
            return false;
        }
    }
    for (int id : additions)
        if (!icons.count(id) && u16(candidate_items, entry(id) + 6) == 0 &&
            u16(candidate_items, entry(id) + 4) != u16(candidate_items, entry(id) + 2)) {
            error = "Un objeto ampliado carece del icono de su donante.";
            return false;
        }
    const auto& old_bits = old_battle.files.front();
    const auto& new_bits = new_battle.files.front();
    if (old_battle.files.size() != 1 || new_battle.files.size() != 1 || old_bits.size() < kLastNativeItem + 1 ||
        new_bits.size() != last_item_for(candidate_items[4]) + 1) {
        error = "Tabla de categorías de la bolsa de combate incompatible.";
        return false;
    }
    for (std::size_t id = 0; id < new_bits.size(); ++id) {
        const auto expected = added(static_cast<int>(id)) ? old_bits[u16(candidate_items, entry(static_cast<int>(id)) + 2)]
                             : id < old_bits.size() ? old_bits[id] : 0;
        if (new_bits[id] != expected) {
            error = "La base candidata modifica una categoría de combate preexistente.";
            return false;
        }
    }
    const auto& old_sizes = old_counts.files.front();
    const auto& new_sizes = new_counts.files.front();
    if (old_counts.files.size() != 1 || new_counts.files.size() != 1 || old_sizes.size() != new_sizes.size() ||
        old_sizes.size() != old_shops.files.size() || old_sizes.size() != new_shops.files.size()) {
        error = "Listas de tiendas incompatibles.";
        return false;
    }
    for (std::size_t i = 0; i < old_sizes.size(); ++i) {
        const auto& before = old_shops.files[i];
        const auto& after = new_shops.files[i];
        if (!prefix(before, after) || (after.size() - before.size()) % 2 ||
            new_sizes[i] != old_sizes[i] + (after.size() - before.size()) / 2) {
            error = "La base candidata modifica el surtido existente de una tienda.";
            return false;
        }
        for (auto at = before.size(); at < after.size(); at += 2) {
            if (!added(u16(after, at))) {
                error = "Una tienda contiene un objeto ajeno a la migración.";
                return false;
            }
        }
    }
    Narc old_text, new_text;
    Bytes text_bytes;
    if (!load(text, old_text, new_text, text_bytes)) return false;
    for (auto bank : {kItemDescriptions, kItemNames, kItemPlurals}) {
        if (old_text.files.size() <= bank || new_text.files.size() <= bank) {
            error = "Faltan los bancos de texto españoles.";
            return false;
        }
        auto previous = decode_gen5_raw(old_text.files[bank]);
        const auto names = decode_gen5_raw(new_text.files[bank]);
        if (previous.size() < kLastNativeItem + 1 || names.size() <= static_cast<std::size_t>(additions.back())) {
            error = "El texto de los objetos ampliados está incompleto.";
            return false;
        }
        if (previous.size() <= static_cast<std::size_t>(additions.back()))
            previous.resize(static_cast<std::size_t>(additions.back()) + 1, to_gen5_chars(""));
        for (int id : additions) {
            if (names[id].size() <= 1) { error = "Falta el texto de un objeto ampliado."; return false; }
            previous[id] = names[id];
        }
        old_text.files[bank] = encode_gen5_raw(previous, old_text.files[bank]);
    }
    const bool adds_sweets = std::any_of(additions.begin(), additions.end(), [&](int id) {
        const auto kind = candidate_items[entry(id)];
        return kind >= kHeldSweetFirst && kind <= kHeldSweetLast;
    });
    if (import_alcremie || adds_sweets) {
        const auto correct_sweets = [&] {
            if (additions.size() != kHeldSweetLast - kHeldSweetFirst + 1) return false;
            for (std::size_t slot = 0; slot < additions.size(); ++slot) {
                const auto id = kAlcremieFirstSweet + static_cast<int>(slot);
                if (additions[slot] != id || candidate_items[entry(id)] != kHeldSweetFirst + slot ||
                    u16(candidate_items, entry(id) + 2) != kEverstone)
                    return false;
            }
            return true;
        };
        if (!import_alcremie || !correct_sweets() || !migrate_alcremie_layout(output, installed, candidate, old_text)) {
            error = "El paquete de Alcremie debe conservar la expansión anterior y añadir los siete Confites y sus formas.";
            return false;
        }
    }
    std::size_t party_messages = 0;
    for (int id : additions) {
        const auto kind = candidate_items[entry(id)];
        if (kind >= kNectarKind && kind < kNectarKind + kNectarCount) party_messages = 4;
        else if (kind == kGoldBottleCapKind) party_messages = std::max<std::size_t>(party_messages, 3);
        else if (kind == kFreshStartKind) party_messages = std::max<std::size_t>(party_messages, 2);
        else if (kind >= kExpCandyKind && kind < kFreshStartKind)
            party_messages = std::max<std::size_t>(party_messages, 1);
    }
    if (!add_item_party_messages(old_text, installed_items, party_messages, error)) return false;
    if (std::any_of(additions.begin(), additions.end(), [&](int id) { return candidate_items[entry(id)] == kHeldEjectPack; }) &&
        !add_eject_pack_battle_message(old_text, error)) return false;
    if (!output.replace_file(*installed.file_id(data), data_bytes, error) ||
        !output.replace_file(*installed.file_id(art), art_bytes, error) ||
        !output.replace_file(*installed.file_id(battle), battle_bytes, error) ||
        !output.replace_file(*installed.file_id(shop), shop_bytes, error) ||
        !output.replace_file(*installed.file_id(counts), count_bytes, error) ||
        !output.replace_file(*installed.file_id(text), old_text.build(), error))
        return false;
    items = installed_items;
    items[4] = candidate_items[4];
    if (items[4] == 5) put16(items, 14, candidate_booster);
    for (int id : additions) {
        const auto at = entry(id);
        std::copy_n(candidate_items.begin() + at, kItemTableEntry, items.begin() + at);
    }
    patch = output.serialize();
    return true;
}

bool append_status_medicine(const NdsRom& rom, const Bytes& current_items,
                            const std::filesystem::path& csv, const std::filesystem::path& icons, bool qa_shop,
                            Bytes& patch, Bytes& items, std::string& error) {
    struct Medicine { int id, pokeapi; const char* canonical; };
    constexpr Medicine medicines[] = {
        {640, 765, "shalour-sable"}, {641, 888, "big-malasada"}, {642, 1039, "pewter-crunchies"},
    };
    std::vector<int> active;
    if (rom.overlay().empty() || !expansion_item_ids(current_items, active) || current_items[4] != 4 ||
        active.empty() || active.back() != kLumioseGalette) {
        error = "El lote requiere una expansión G5IT v4 que termine en Crêpe Luminalia (639).";
        return false;
    }

    constexpr char data_path[] = "a/0/2/4", art_path[] = "a/0/2/5", battle_path[] = "a/2/2/8",
                   text_path[] = "a/0/0/2", shop_path[] = "a/2/8/2", count_path[] = "a/2/8/3";
    Narc data, art, battle, text, shops, counts;
    const auto load = [&](const char* path, Narc& bank) {
        Bytes raw;
        const auto id = rom.file_id(path);
        return id && rom.read_file(*id, raw) && bank.parse(raw) && !bank.files.empty();
    };
    if (!load(data_path, data) || data.files.size() != medicines[0].id || data.files[kFullHeal].size() != 36 ||
        !load(art_path, art) || art.files.size() < 5 || art.files.size() + 2 * std::size(medicines) >= 65535 ||
        !load(battle_path, battle) || battle.files.size() != 1 || battle.files.front().size() != kLastBagItem + 1 ||
        !load(text_path, text) || text.files.size() <= kItemPlurals ||
        (qa_shop && (!load(shop_path, shops) || !load(count_path, counts) ||
                     counts.files.front().size() != shops.files.size() || shops.files.size() < 6))) {
        error = "Faltan los bancos nativos de datos, gráficos, texto o bolsa de combate.";
        return false;
    }
    auto icon_map = std::move(art.files.back());
    art.files.pop_back();
    if (icon_map.size() < 8 || std::memcmp(icon_map.data(), "G5IO\x01\0", 6) ||
        icon_map.size() != 8 + 6 * static_cast<std::size_t>(u16(icon_map, 6)) ||
        art.files[2].size() != kItemCharsData + kItemGraphicsSize ||
        art.files[3].size() != kItemPaletteData + kItemGraphicsSize ||
        nitro_format(art.files[2]) != "RGCN" || nitro_format(art.files[3]) != "RLCN" ||
        u32(art.files[2], 0x1c) != 3 || u32(art.files[3], 0x18) != 3) {
        error = "La expansión anterior debe incluir el atlas de objetos G5IO.";
        return false;
    }
    std::array banks{kItemDescriptions, kItemNames, kItemPlurals};
    using Messages = decltype(decode_gen5_raw(Bytes{}));
    std::array<Messages, 3> labels;
    for (std::size_t i = 0; i < banks.size(); ++i) {
        labels[i] = decode_gen5_raw(text.files[banks[i]]);
        if (labels[i].size() < medicines[0].id) { error = "Faltan los textos ampliados de objetos."; return false; }
        const auto required = static_cast<std::size_t>(medicines[std::size(medicines) - 1].id) + 1;
        if (labels[i].size() < required) labels[i].resize(required, to_gen5_chars(""));
    }

    const auto api_items = read_csv(read_file_text(csv / "items.csv"));
    const auto api_names = read_csv(read_file_text(csv / "item_names.csv"));
    const auto api_descriptions = read_csv(read_file_text(csv / "item_flavor_text.csv"));
    Bytes table = current_items;
    for (const auto& med : medicines) {
        const auto api = std::to_string(med.pokeapi);
        const auto identity = std::find_if(api_items.begin(), api_items.end(), [&](const auto& row) {
            return row.size() >= 5 && row[0] == api && row[1] == med.canonical && row[2] == "30" && row[4] == "30";
        });
        const auto name = std::find_if(api_names.begin(), api_names.end(), [&](const auto& row) {
            return row.size() >= 3 && row[0] == api && row[1] == "7";
        });
        std::string description;
        int newest = -1;
        for (const auto& row : api_descriptions) {
            if (row.size() < 4 || row[0] != api || row[2] != "7" || to_int(row[1]) < newest) continue;
            newest = to_int(row[1]);
            description = row[3];
        }
        const int price = identity == api_items.end() ? -1 : to_int((*identity)[3], -1);
        if (name == api_names.end() || (*name)[2].empty() || utf8_length((*name)[2]) > 16 ||
            description.empty() || price <= 0 || price % 10 || price / 10 > 65535) {
            error = std::string("Faltan datos españoles verificables para ") + med.canonical;
            return false;
        }
        const auto graphic = read_file_text(icons / (std::string(med.canonical) + ".4bpp"));
        if (graphic.size() != kItemGraphicsSize + 32 ||
            std::none_of(graphic.begin(), graphic.begin() + kItemGraphicsSize, [](char p) { return p != 0; })) {
            error = std::string("Falta el icono local en 4bpp de ") + med.canonical;
            return false;
        }
        Bytes chars = art.files[2], palette = art.files[3];
        std::copy_n(graphic.begin(), kItemGraphicsSize, chars.begin() + kItemCharsData);
        std::fill(palette.begin() + kItemPaletteData, palette.end(), 0);
        std::copy(graphic.begin() + kItemGraphicsSize, graphic.end(), palette.begin() + kItemPaletteData);
        const auto icon_at = icon_map.size();
        icon_map.resize(icon_at + 6);
        put16(icon_map, icon_at, med.id);
        put16(icon_map, icon_at + 2, static_cast<std::uint32_t>(art.files.size()));
        put16(icon_map, icon_at + 4, static_cast<std::uint32_t>(art.files.size() + 1));
        art.files.push_back(std::move(chars));
        art.files.push_back(std::move(palette));

        Bytes row = data.files[kFullHeal];
        put16(row, 0, static_cast<std::uint32_t>(price / 10));
        data.files.push_back(std::move(row));
        battle.files.front()[med.id] = battle.files.front()[kFullHeal];
        const auto at = kItemTableHeader + kItemTableEntry * med.id;
        put16(table, at + 2, kFullHeal);
        put16(table, at + 4, kFullHeal);
        labels[1][med.id] = labels[2][med.id] = to_gen5_chars((*name)[2]);
        // Omite «típico» en el texto de Rokikos para mantener el efecto completo
        // dentro de las tres líneas de la bolsa de combate.
        if (med.id == 642)
            description = "Tentempié de Ciudad Plateada. Cura todos los problemas de estado de un Pokémon.";
        const std::string wrapped = wrap_text(description, 30);
        auto third_newline = wrapped.find('\n');
        for (int line = 1; line < 3 && third_newline != std::string::npos; ++line)
            third_newline = wrapped.find('\n', third_newline + 1);
        if (third_newline != std::string::npos) {
            error = std::string("La descripción no cabe en la bolsa de combate: ") + med.canonical;
            return false;
        }
        labels[0][med.id] = to_gen5_chars(wrapped);
        if (qa_shop) {
            for (std::size_t s = 0; s < 6; ++s) {
                if (counts.files.front()[s] >= 45) continue;
                auto& row = shops.files[s];
                row.resize(row.size() + 2);
                put16(row, row.size() - 2, med.id);
                ++counts.files.front()[s];
            }
        }
    }
    put16(icon_map, 6, static_cast<std::uint32_t>((icon_map.size() - 8) / 6));
    art.files.push_back(std::move(icon_map));
    for (std::size_t i = 0; i < banks.size(); ++i)
        text.files[banks[i]] = encode_gen5_raw(labels[i], text.files[banks[i]]);
    RomPatch output(rom);
    const std::array<std::pair<const char*, Narc*>, 4> archives{{
        {data_path, &data}, {art_path, &art}, {battle_path, &battle}, {text_path, &text},
    }};
    for (const auto& [path, bank] : archives)
        if (!output.replace_file(*rom.file_id(path), bank->build(), error)) return false;
    if (qa_shop && (!output.replace_file(*rom.file_id(shop_path), shops.build(), error) ||
                    !output.replace_file(*rom.file_id(count_path), counts.build(), error)))
        return false;
    patch = output.serialize();
    items = std::move(table);
    return true;
}

// Fósiles nuevos en el guion 1253 de a/0/5/6, el de la investigadora del Museo de Ciudad Gres (global 10280 de la
// descompilación). El código nuevo va al final del archivo y se desvían cuatro puntos del original: la lista de
// fósiles (0x2BD), el recuento (llamada de 0x4F), la especie (llamadas de 0x35A y 0x418) y la restauración (llamadas
// de 0xF5 y 0x113). Una mitad de arriba de Galar pide la de abajo en un segundo menú con el mismo mensaje y gasta las
// dos; la pareja queda en 0x8022 como 0xFF00 + n, que es lo que se guarda si el equipo está lleno.
static bool patch_fossil_script(Bytes& s, const std::vector<AliasItem>& additions, std::string& error) {
    constexpr std::size_t kList = 0x2BD, kListNext = 0x2C5, kMenuMessage = 0x127, kMenuMessageEnd = 0x133,
                          kMenuAnchor = 0x139, kMenuAnchorEnd = 0x142;
    constexpr std::uint32_t kCount = 0x426, kSpecies = 0x5C9, kRevive = 0x31F, kMessage = 0xB9;
    constexpr std::uint32_t kCmpEq = 1, kCmpNe = 5, kHas = 0x802A, kSecond = 0x8029, kResult = 0x8010;
    const auto sites = [&](std::uint32_t target) {
        std::vector<std::size_t> found;
        for (std::size_t p = 0; p + 6 <= s.size(); ++p)
            if (u16(s, p) == 4 && p + 6 + static_cast<std::int32_t>(u32(s, p + 2)) == target) found.push_back(p);
        return found;
    };
    const auto count_sites = sites(kCount), species_sites = sites(kSpecies), revive_sites = sites(kRevive);
    const Bytes list_end{0xAF, 0x00, 0x14, 0x00, 0xFF, 0xFF, 0x00, 0x00};
    if (s.size() != 1792 || !std::equal(list_end.begin(), list_end.end(), s.begin() + kList) || count_sites.size() != 1 ||
        species_sites.size() != 2 || revive_sites.size() != 2 || s[kMenuMessage] != 0x3C || s[kMenuAnchor] != 0xB2) {
        error = "El guion de fósiles (1253) no es el original.";
        return false;
    }
    std::vector<int> wholes, tops, bottoms;
    std::vector<std::pair<int, int>> whole_species;
    std::vector<std::tuple<int, int, int>> pairs;  // arriba, abajo, especie
    const auto species_of = [](int national) { return national <= 649 ? national : expansion_index(national); };
    for (const auto& item : additions)
        for (const auto& [other, national] : item.fossil) {
            if (!other) {
                wholes.push_back(item.id);
                whole_species.push_back({item.id, species_of(national)});
                continue;
            }
            if (std::find(tops.begin(), tops.end(), item.id) == tops.end()) tops.push_back(item.id);
            if (std::find(bottoms.begin(), bottoms.end(), other) == bottoms.end()) bottoms.push_back(other);
            pairs.push_back({item.id, other, species_of(national)});
        }
    for (int b : bottoms)
        if (std::none_of(additions.begin(), additions.end(), [&](const AliasItem& a) { return a.id == b; })) {
            error = "La mitad de fósil " + std::to_string(b) + " no está en el lote.";
            return false;
        }
    if (pairs.size() > 0xFF) { error = "Demasiadas parejas de fósiles."; return false; }

    const auto w16 = [&](std::uint32_t v) { s.push_back(v & 0xFF); s.push_back((v >> 8) & 0xFF); };
    const auto w32 = [&](std::uint32_t v) { w16(v & 0xFFFF); w16(v >> 16); };
    const auto here = [&] { return static_cast<std::uint32_t>(s.size()); };
    const auto relative = [&](std::size_t at, std::uint32_t target) {
        const auto rel = static_cast<std::uint32_t>(static_cast<std::int64_t>(target) - static_cast<std::int64_t>(at + 4));
        put16(s, at, rel & 0xFFFF);
        put16(s, at + 2, rel >> 16);
    };
    const auto call = [&](std::uint32_t target) { w16(4); w32(0); relative(s.size() - 4, target); };
    const auto jump = [&](std::uint32_t target) { w16(30); w32(0); relative(s.size() - 4, target); };
    const auto ret = [&] { w16(5); };
    const auto set = [&](std::uint32_t var, std::uint32_t value) { w16(40); w16(var); w16(value); };
    // Compara la variable con el valor y salta (más adelante, con land) si la comparación falla.
    const auto unless = [&](std::uint32_t var, std::uint32_t value, std::uint32_t cmp) {
        w16(9); w16(var); w16(8); w16(value); w16(17); w16(cmp); w16(31); s.push_back(0xFF); w32(0);
        return s.size() - 4;
    };
    const auto land = [&](std::size_t at) { relative(at, here()); };
    const auto unless_has = [&](int item) {
        set(kHas, static_cast<std::uint32_t>(item));
        w16(184); w16(kHas); w16(1); w16(kResult);  // ItemCheckAmount
        return unless(kResult, 1, kCmpEq);
    };
    const auto list_add = [&](int item) {
        w16(77); s.push_back(0); w16(static_cast<std::uint32_t>(item));  // WordSetItemName 0
        w16(175); w16(11); w16(0xFFFF); w16(static_cast<std::uint32_t>(item));  // ListMenuAdd con el mensaje {0109:0}
    };
    std::vector<int> listed = wholes;
    listed.insert(listed.end(), tops.begin(), tops.end());

    // Lista: los fósiles nuevos que se tienen, antes de «Cancelar».
    const auto list_code = here();
    for (int item : listed) { const auto skip = unless_has(item); list_add(item); land(skip); }
    w16(175); w16(20); w16(0xFFFF); w16(0);
    jump(kListNext);
    // Recuento: con uno solo se restaura sin menú.
    const auto count_code = here();
    call(kCount);
    for (int item : listed) {
        const auto skip = unless_has(item);
        set(0x8022, static_cast<std::uint32_t>(item));
        w16(38); w16(0x8021); w16(1);  // WorkAdd
        land(skip);
    }
    ret();
    // Especie: primero la pareja de Galar elegida pasa a su código; después, fósil entero o código.
    const auto species_code = here();
    call(kSpecies);
    for (std::size_t k = 0; k < pairs.size(); ++k) {
        const auto [top, bottom, species] = pairs[k];
        const auto a = unless(0x8022, static_cast<std::uint32_t>(top), kCmpEq);
        const auto b = unless(kSecond, static_cast<std::uint32_t>(bottom), kCmpEq);
        set(0x8022, 0xFF00 + static_cast<std::uint32_t>(k));
        land(a);
        land(b);
    }
    for (const auto& [item, species] : whole_species) {
        const auto skip = unless(0x8022, static_cast<std::uint32_t>(item), kCmpEq);
        set(0x8023, static_cast<std::uint32_t>(species));
        ret();
        land(skip);
    }
    for (std::size_t k = 0; k < pairs.size(); ++k) {
        const auto skip = unless(0x8022, 0xFF00 + static_cast<std::uint32_t>(k), kCmpEq);
        set(0x8023, static_cast<std::uint32_t>(std::get<2>(pairs[k])));
        ret();
        land(skip);
    }
    ret();
    // Restauración: una mitad de arriba pide la de abajo antes de la restauración original.
    const auto revive_code = here();
    std::vector<std::size_t> to_galar;
    for (int top : tops) to_galar.push_back(unless(0x8022, static_cast<std::uint32_t>(top), kCmpNe));
    call(kRevive);
    ret();
    for (auto at : to_galar) land(at);
    set(kSecond, 0);
    for (int bottom : bottoms) { const auto skip = unless_has(bottom); set(kSecond, 1); land(skip); }
    {
        const auto skip = unless(kSecond, 0, kCmpEq);
        set(0x8020, 10);  // «Si tienes un fósil, tráemelo»
        call(kMessage);
        ret();
        land(skip);
    }
    set(0x8024, 0);
    const Bytes menu_message(s.begin() + kMenuMessage, s.begin() + kMenuMessageEnd),
        menu_anchor(s.begin() + kMenuAnchor, s.begin() + kMenuAnchorEnd);
    s.insert(s.end(), menu_message.begin(), menu_message.end());
    s.insert(s.end(), menu_anchor.begin(), menu_anchor.end());
    for (int bottom : bottoms) { const auto skip = unless_has(bottom); list_add(bottom); land(skip); }
    w16(175); w16(20); w16(0xFFFF); w16(0);
    w16(176);  // ListMenuShow
    const auto cancelled = unless(0x8024, 65534, kCmpNe);
    const auto nothing = unless(0x8024, 0, kCmpNe);
    w16(41); w16(kSecond); w16(0x8024);  // WorkGet
    w16(182); w16(kSecond); w16(1); w16(kResult);  // ItemSub
    call(kRevive);
    ret();
    land(cancelled);
    land(nothing);
    set(0x8020, 4);  // «¿Prefieres quedarte el fósil?»
    call(kMessage);
    ret();

    // Desvíos del original.
    put16(s, kList, 30);
    relative(kList + 2, list_code);
    relative(count_sites[0] + 2, count_code);
    for (auto at : species_sites) relative(at + 2, species_code);
    for (auto at : revive_sites) relative(at + 2, revive_code);
    return true;
}

bool append_alias_items(const NdsRom& rom, const Bytes& current_items, const std::vector<AliasItem>& additions,
                        bool qa_shop, Bytes& patch, Bytes& items, std::string& error) {
    std::vector<int> active;
    if (rom.overlay().empty() || !expansion_item_ids(current_items, active) || current_items[4] < 4 ||
        additions.empty()) {
        error = "El lote requiere una expansión G5IT v4 o v5 y al menos un objeto.";
        return false;
    }
    const auto version = current_items[4];
    const int first_free = std::max(active.empty() ? 0 : active.back(), static_cast<int>(kLastNativeItem)) + 1;
    for (std::size_t i = 0; i < additions.size(); ++i) {
        const auto& item = additions[i];
        if (item.id < first_free || (i && item.id <= additions[i - 1].id) ||
            item.id > static_cast<int>(last_item_for(version))) {
            error = "IDs fuera de orden, ocupados o por encima del límite de G5IT v" + std::to_string(version) + ": " +
                    std::to_string(item.id);
            return false;
        }
        if (item.donor < 1 || item.donor > static_cast<int>(kLastNativeItem) || item.price < 0 || item.price % 10 ||
            item.price / 10 > 65535 || item.name.empty() || utf8_length(item.name) > 16 || item.description.empty() ||
            (!item.graphic.empty() && item.icon_from >= 0) || item.effect < 0 ||
            item.effect >= kAliasGalarica + kGalaricaCount || (item.effect == kAliasBeastBall && item.donor != kPokeBall) ||
            (item.effect >= kAliasNectar && item.effect < kAliasGalarica && item.donor != kRareCandy) ||
            (item.effect >= kAliasGalarica && item.donor != kGalaricaDonor) ||
            (item.effect == kAliasBoosterEnergy && (u16(current_items, 14) || version < 5)) ||
            (item.effect >= kAliasExpCandy && item.effect < kAliasFreshStart &&
             (version < 5 || item.donor != kRareCandy)) ||
            (item.effect >= kAliasFreshStart && version < 5) ||
            (item.held_kind && (version < 5 || item.effect || item.held_kind < kHeldKindFirst ||
                                item.held_kind > kHeldKindLast)) ||
            (item.battle_type && (version < 5 || item.effect || item.held_kind || item.battle_type < 0 ||
                                  item.battle_type > 19)) ||
            (!item.graphic.empty() && item.graphic.size() != kItemGraphicsSize + 32) ||
            std::any_of(item.row_bits.begin(), item.row_bits.end(),
                        [](const auto& bit) { return bit.first < 16 || bit.first >= 36 || !bit.second; })) {
            error = "Datos incompletos o fuera de rango para el objeto " + std::to_string(item.id);
            return false;
        }
    }

    constexpr char data_path[] = "a/0/2/4", art_path[] = "a/0/2/5", battle_path[] = "a/2/2/8",
                   text_path[] = "a/0/0/2", shop_path[] = "a/2/8/2", count_path[] = "a/2/8/3";
    Narc data, art, battle, text, shops, counts;
    const auto load = [&](const char* path, Narc& bank) {
        Bytes raw;
        const auto id = rom.file_id(path);
        return id && rom.read_file(*id, raw) && bank.parse(raw) && !bank.files.empty();
    };
    if (!load(data_path, data) || data.files.size() != static_cast<std::size_t>(first_free) ||
        !load(art_path, art) || art.files.size() < 5 || art.files.size() + 2 * additions.size() >= 65535 ||
        !load(battle_path, battle) || battle.files.size() != 1 ||
        battle.files.front().size() != last_item_for(version) + 1 ||
        !load(text_path, text) || text.files.size() <= kItemPlurals ||
        (qa_shop && (!load(shop_path, shops) || !load(count_path, counts) ||
                     counts.files.front().size() != shops.files.size() || shops.files.size() < 6))) {
        error = "Faltan los bancos nativos de datos, gráficos, texto o bolsa de combate, o no siguen a la tabla.";
        return false;
    }
    // El atlas G5IO solo hace falta si algún objeto trae icono propio o comparte uno ampliado.
    const bool own_icons = std::any_of(additions.begin(), additions.end(),
                                       [](const AliasItem& a) { return !a.graphic.empty() || a.icon_from >= 0; });
    const auto& last_art = art.files.back();
    const bool atlas = last_art.size() >= 8 && std::memcmp(last_art.data(), "G5IO\x01\0", 6) == 0;
    Bytes icon_map;
    if (atlas) {
        icon_map = std::move(art.files.back());
        art.files.pop_back();
    }
    if ((own_icons && !atlas) ||
        (atlas && (icon_map.size() != 8 + 6 * static_cast<std::size_t>(u16(icon_map, 6)) ||
                   art.files[2].size() != kItemCharsData + kItemGraphicsSize ||
                   art.files[3].size() != kItemPaletteData + kItemGraphicsSize ||
                   nitro_format(art.files[2]) != "RGCN" || nitro_format(art.files[3]) != "RLCN"))) {
        error = "La expansión anterior debe incluir el atlas de objetos G5IO.";
        return false;
    }
    const auto icon_of = [&](int id) -> std::optional<std::pair<std::uint32_t, std::uint32_t>> {
        for (std::size_t at = 8; at + 6 <= icon_map.size(); at += 6)
            if (u16(icon_map, at) == static_cast<std::uint32_t>(id)) return std::pair{u16(icon_map, at + 2), u16(icon_map, at + 4)};
        return std::nullopt;
    };
    std::array banks{kItemDescriptions, kItemNames, kItemPlurals};
    using Messages = decltype(decode_gen5_raw(Bytes{}));
    std::array<Messages, 3> labels;
    const auto required = static_cast<std::size_t>(additions.back().id) + 1;
    for (std::size_t i = 0; i < banks.size(); ++i) {
        labels[i] = decode_gen5_raw(text.files[banks[i]]);
        if (labels[i].size() < kLastNativeItem + 1) { error = "Faltan los textos de objetos."; return false; }
        if (labels[i].size() < required) labels[i].resize(required, to_gen5_chars(""));
    }
    // Mensajes propios de la lista del equipo, tras los 27 de mentas, Cápsula y Parche: 27 para la experiencia
    // de un caramelo sin subir de nivel y 28 para el Mochi Reinicio. Se añaden en orden y solo los que faltan.
    std::size_t messages = 0;
    for (const auto& a : additions) {
        if (a.effect >= kAliasNectar && a.effect < kAliasGalarica) messages = 4;
        else if (a.effect == kAliasGoldBottleCap) messages = std::max<std::size_t>(messages, 3);
        else if (a.effect == kAliasFreshStart) messages = std::max<std::size_t>(messages, 2);
        else if (a.effect >= kAliasExpCandy && a.effect < kAliasFreshStart) messages = std::max<std::size_t>(messages, 1);
    }
    if (!add_item_party_messages(text, current_items, messages, error)) return false;
    // Chaleco Asalto: el runtime explica en combate por qué no se puede elegir un movimiento de estado con el
    // texto kAssaultVestText de los bancos estándar (17 y 19), tras los cuatro de los campos (1000–1003). Redacción
    // propia, que nombra el objeto como el aviso nativo de los objetos de elección.
    if (std::any_of(additions.begin(), additions.end(), [](const AliasItem& a) { return a.held_kind == kHeldAssaultVest; }))
        for (const std::size_t file : {std::size_t{17}, std::size_t{19}}) {
            auto bank = decode_gen5_raw(text.files.at(file));
            if (bank.size() < kAssaultVestText) {
                error = "Faltan los textos de combate de los campos (1000–1003) en el banco " + std::to_string(file) + ".";
                return false;
            }
            if (bank.size() == kAssaultVestText) bank.push_back({});
            bank[kAssaultVestText] = to_gen5_chars("¡El Chaleco Asalto impide usar\nmovimientos de estado!");
            text.files.at(file) = encode_gen5_raw(bank, text.files.at(file));
        }
    if (std::any_of(additions.begin(), additions.end(), [](const AliasItem& a) { return a.held_kind == kHeldEjectPack; }) &&
        !add_eject_pack_battle_message(text, error)) return false;

    Bytes table = current_items;
    auto& bits = battle.files.front();
    for (const auto& item : additions) {
        const auto& donor_row = data.files.at(static_cast<std::size_t>(item.donor));
        if (donor_row.size() != 36) { error = "El donante no tiene una fila de datos nativa."; return false; }
        std::uint32_t graphic = 0, palette = 0;
        if (item.graphic.empty() && item.icon_from < 0) {
            // Icono nativo del donante: sin entrada G5IO.
        } else if (item.graphic.empty()) {
            const auto shared = icon_of(item.icon_from);
            if (!shared) { error = "No hay icono G5IO para " + std::to_string(item.icon_from); return false; }
            std::tie(graphic, palette) = *shared;
        } else {
            Bytes chars = art.files[2], colors = art.files[3];
            std::copy_n(item.graphic.begin(), kItemGraphicsSize, chars.begin() + kItemCharsData);
            std::fill(colors.begin() + kItemPaletteData, colors.end(), 0);
            std::copy(item.graphic.begin() + kItemGraphicsSize, item.graphic.end(), colors.begin() + kItemPaletteData);
            graphic = static_cast<std::uint32_t>(art.files.size());
            palette = graphic + 1;
            art.files.push_back(std::move(chars));
            art.files.push_back(std::move(colors));
        }
        if (graphic) {
            const auto icon_at = icon_map.size();
            icon_map.resize(icon_at + 6);
            put16(icon_map, icon_at, static_cast<std::uint32_t>(item.id));
            put16(icon_map, icon_at + 2, graphic);
            put16(icon_map, icon_at + 4, palette);
        }
        if (item.effect == kAliasBoosterEnergy) put16(table, 14, static_cast<std::uint32_t>(item.id));
        if (item.effect >= kAliasExpCandy)
            table[kItemTableHeader + kItemTableEntry * static_cast<std::size_t>(item.id)] = static_cast<std::uint8_t>(
                kExpCandyKind + item.effect - kAliasExpCandy);
        const auto row_at = kItemTableHeader + kItemTableEntry * static_cast<std::size_t>(item.id);
        if (item.held_kind) table[row_at] = static_cast<std::uint8_t>(item.held_kind);
        if (item.battle_type) table[row_at + 1] = static_cast<std::uint8_t>(item.battle_type);

        // Las filas intermedias sin objeto copian la fila 0 (ningún objeto), como el banco nativo.
        if (data.files.size() < static_cast<std::size_t>(item.id)) data.files.resize(item.id, data.files.front());
        Bytes row = donor_row;
        put16(row, 0, static_cast<std::uint32_t>(item.price / 10));
        if (item.held_kind == kHeldEjectPack) row[kItemFlingPower] = kEjectPackFlingPower;
        if (item.held_kind == kHeldRustedSword || item.held_kind == kHeldRustedShield) row[kItemFlingPower] = 0;
        if (item.held_kind >= kHeldWellspringMask && item.held_kind <= kHeldCornerstoneMask) row[kItemFlingPower] = 60;
        for (const auto& [at, mask] : item.row_bits) row[static_cast<std::size_t>(at)] |= mask;
        data.files.push_back(std::move(row));
        bits.at(static_cast<std::size_t>(item.id)) = bits.at(static_cast<std::size_t>(item.donor));
        const auto at = kItemTableHeader + kItemTableEntry * static_cast<std::size_t>(item.id);
        put16(table, at + 2, static_cast<std::uint32_t>(item.donor));
        put16(table, at + 4, static_cast<std::uint32_t>(item.donor));
        labels[1][item.id] = labels[2][item.id] = to_gen5_chars(item.name);
        const std::string wrapped = wrap_text(item.description, 30);
        if (std::count(wrapped.begin(), wrapped.end(), '\n') > 2) {
            error = "La descripción no cabe en la bolsa de combate: " + std::to_string(item.id);
            return false;
        }
        labels[0][item.id] = to_gen5_chars(wrapped);
        if (qa_shop)
            for (std::size_t s = 0; s < 6; ++s) {
                if (counts.files.front()[s] >= 45) continue;
                auto& list = shops.files[s];
                list.resize(list.size() + 2);
                put16(list, list.size() - 2, static_cast<std::uint32_t>(item.id));
                ++counts.files.front()[s];
            }
    }
    if (atlas) {
        put16(icon_map, 6, static_cast<std::uint32_t>((icon_map.size() - 8) / 6));
        art.files.push_back(std::move(icon_map));
    }
    for (std::size_t i = 0; i < banks.size(); ++i)
        text.files[banks[i]] = encode_gen5_raw(labels[i], text.files[banks[i]]);
    // Evoluciones con objetos nuevos: entradas de 6 bytes (método, parámetro, especie) en a/0/1/9.
    constexpr char evolution_path[] = "a/0/1/9";
    Narc evolutions;
    const bool evolves = std::any_of(additions.begin(), additions.end(), [](const AliasItem& a) { return !a.evolutions.empty(); });
    if (evolves) {
        if (!load(evolution_path, evolutions)) { error = "Falta la tabla de evoluciones."; return false; }
        const auto file_of = [](int national) {
            return static_cast<std::size_t>(national <= 649 ? national : expansion_index(national));
        };
        for (const auto& item : additions)
            for (const auto& e : item.evolutions) {
                const auto from = file_of(e.from), to = file_of(e.to);
                if (e.from < 1 || e.to < 1 || from >= evolutions.files.size() || to >= evolutions.files.size() ||
                    !(e.method == 6 || e.method == 8 || e.method == 19 || e.method == 20)) {
                    error = "Evolución fuera de rango para el objeto " + std::to_string(item.id);
                    return false;
                }
                auto& file = evolutions.files[from];
                std::size_t slot = file.size();
                for (std::size_t at = 0; at + 6 <= file.size() && slot == file.size(); at += 6) {
                    const bool target = u16(file, at) && u16(file, at + 4) == to;
                    if (e.replace ? target : !u16(file, at)) slot = at;
                }
                if (slot == file.size()) {
                    error = std::to_string(e.from) + " → " + std::to_string(e.to) +
                            (e.replace ? ": no hay evolución que sustituir" : ": sin hueco libre de evolución");
                    return false;
                }
                put16(file, slot, static_cast<std::uint32_t>(e.method));
                put16(file, slot + 2, static_cast<std::uint32_t>(item.id));
                put16(file, slot + 4, static_cast<std::uint32_t>(to));
            }
    }
    constexpr char script_path[] = "a/0/5/6";
    constexpr std::size_t kFossilScript = 1253;
    Narc scripts;
    const bool fossils = std::any_of(additions.begin(), additions.end(), [](const AliasItem& a) { return !a.fossil.empty(); });
    if (fossils) {
        if (!load(script_path, scripts) || scripts.files.size() <= kFossilScript) { error = "Faltan los guiones."; return false; }
        if (!patch_fossil_script(scripts.files[kFossilScript], additions, error)) return false;
    }
    RomPatch output(rom);
    if (evolves && !output.replace_file(*rom.file_id(evolution_path), evolutions.build(), error)) return false;
    if (fossils && !output.replace_file(*rom.file_id(script_path), scripts.build(), error)) return false;
    const std::array<std::pair<const char*, Narc*>, 4> archives{{
        {data_path, &data}, {art_path, &art}, {battle_path, &battle}, {text_path, &text},
    }};
    for (const auto& [path, bank] : archives)
        if (!output.replace_file(*rom.file_id(path), bank->build(), error)) return false;
    if (qa_shop && (!output.replace_file(*rom.file_id(shop_path), shops.build(), error) ||
                    !output.replace_file(*rom.file_id(count_path), counts.build(), error)))
        return false;
    patch = output.serialize();
    items = std::move(table);
    return true;
}

bool widen_expansion_items(const NdsRom& rom, const Bytes& current_items, Bytes& patch, Bytes& items,
                           std::string& error) {
    std::vector<int> active;
    if (rom.overlay().empty() || !expansion_item_ids(current_items, active) || current_items[4] < 3 ||
        current_items[4] > 4) {
        error = "La ampliación a G5IT v5 parte de una tabla G5IT v3 o v4 válida.";
        return false;
    }
    constexpr char battle_path[] = "a/2/2/8";
    const auto file = rom.file_id(battle_path);
    Bytes raw;
    Narc battle;
    if (!file || !rom.read_file(*file, raw) || !battle.parse(raw) || battle.files.size() != 1 ||
        battle.files.front().size() < kLastNativeItem + 1 || battle.files.front().size() > kLastBagItem + 1) {
        error = "Tabla de categorías de la bolsa de combate incompatible.";
        return false;
    }
    // Las filas nuevas valen 0 (sin bolsillo de combate) hasta que un lote les copia la de su donante.
    battle.files.front().resize(kLastWideItem + 1, 0);
    RomPatch output(rom);
    if (!output.replace_file(*file, battle.build(), error)) return false;
    patch = output.serialize();
    items = current_items;
    items[4] = 5;
    return true;
}

bool append_dex_measurements(const NdsRom& rom, const std::filesystem::path& measurements,
                             Bytes& patch, std::string& error) {
    const auto text_id = rom.file_id("a/0/0/2"), personal_id = rom.file_id("a/0/1/6");
    const auto last_base = static_cast<std::size_t>(expansion_index(kExpansionLastNational));
    Bytes raw;
    Narc text, personal;
    if ((rom.game_code() != "IRES" && rom.game_code() != "IRDS") || rom.overlay().empty() ||
        !text_id || !personal_id || !rom.read_file(*text_id, raw) || !text.parse(raw) ||
        text.files.size() <= kDexWeightMessages || !rom.read_file(*personal_id, raw) || !personal.parse(raw) ||
        personal.files.size() <= last_base) {
        error = "Se necesita la expansión de especies de Blanco 2 o Negro 2 en español.";
        return false;
    }
    std::map<std::size_t, std::pair<int, int>> rows;
    for (const auto& entry : read_csv(read_file_text(measurements))) {
        if (entry.size() == 5 && entry[0] == "fila") continue;
        const auto row = entry.size() == 5 ? static_cast<std::size_t>(to_int(entry[0])) : 0;
        const int height = entry.size() == 5 ? to_int(entry[3]) : 0;
        const int weight = entry.size() == 5 ? to_int(entry[4]) : 0;
        if (row < kExpansionFirstIndex || row >= personal.files.size() || personal.files[row].size() != kPersonalSize ||
            height <= 0 || weight <= 0 || sha256_hex(personal.files[row].data(), personal.files[row].size()) != entry[2] ||
            !rows.emplace(row, std::pair{height, weight}).second) {
            error = "Fila de medidas de Pokédex inválida o duplicada: " + std::to_string(row) + ".";
            return false;
        }
    }
    for (auto row = static_cast<std::size_t>(kExpansionFirstIndex); row <= last_base; ++row) {
        if (!rows.count(row)) {
            error = "Faltan las medidas comprobadas de la especie interna " + std::to_string(row) + ".";
            return false;
        }
    }
    const auto format = [](int units, std::string_view suffix) {
        return to_gen5_chars(std::to_string(units / 10) + "," + std::to_string(units % 10) + std::string(suffix));
    };
    const auto update = [&](std::size_t bank, bool height, std::string_view suffix) {
        auto& member = text.files[bank];
        auto messages = decode_gen5_raw(member);
        if (messages.size() <= 649) return false;
        messages.resize(std::max(messages.size(), personal.files.size()), to_gen5_chars(""));
        std::fill(messages.begin() + kExpansionFirstIndex, messages.end(), to_gen5_chars(""));
        for (const auto& [row, pair] : rows) {
            messages[row] = format(height ? pair.first : pair.second, suffix);
        }
        member = encode_gen5_raw(messages, member);
        return true;
    };
    // PokeAPI expresa altura en decímetros y peso en hectogramos. Los mensajes nativos se conservan.
    if (!update(kDexHeightMessages, true, " m") || !update(kDexWeightMessages, false, " kg")) {
        error = "No se encontraron los bancos españoles de altura y peso de la Pokédex.";
        return false;
    }
    RomPatch output(rom);
    if (!output.replace_file(*text_id, text.build(), error)) return false;
    patch = output.serialize();
    return true;
}

bool append_alcremie_forms(const NdsRom& rom, const std::filesystem::path& sprites,
                           const Bytes& previous_palettes, Bytes& patch, Bytes& palettes, std::string& error) {
    Narc personal, learns, evolves, graphics, icons, text;
    const std::array archives{
        std::pair{"a/0/1/6", &personal}, std::pair{"a/0/1/8", &learns}, std::pair{"a/0/1/9", &evolves},
        std::pair{"a/0/0/4", &graphics}, std::pair{"a/0/0/7", &icons}, std::pair{"a/0/0/2", &text},
    };
    for (const auto& [path, bank] : archives) {
        Bytes raw;
        const auto id = rom.file_id(path);
        if (!id || !rom.read_file(*id, raw) || !bank->parse(raw)) {
            error = std::string("No se pudo leer el archivo de Alcremie ") + path + ".";
            return false;
        }
    }
    const auto first_row = personal.files.size();
    const auto first_graphic = (graphics.files.size() + kPokemonSpriteMembers - 1) / kPokemonSpriteMembers;
    const auto base_graphic = kAlcremieIndex - 2;
    if ((rom.game_code() != "IRES" && rom.game_code() != "IRDS") || rom.overlay().empty() ||
        previous_palettes.empty() || first_row <= kAlcremieIndex || first_row + kAlcremieFormCount - 1 > 0xffff ||
        learns.files.size() != first_row || evolves.files.size() != first_row ||
        personal.files[kAlcremieIndex].size() != kPersonalSize ||
        personal.files[kAlcremieIndex][kPersonalFormCount] > 1 ||
        first_graphic < kExpansionFirstIndex || first_graphic + kAlcremieFormCount - 1 > 0xffff ||
        graphics.files.size() < (base_graphic + 1) * kPokemonSpriteMembers ||
        icons.files.size() <= kPokemonIconBase + kAlcremieIndex * 2 ||
        icons.files.size() > kPokemonIconBase + first_graphic * 2 || text.files.size() <= kDexWeightMessages) {
        error = "La expansión anterior no permite anexar las formas de Alcremie.";
        return false;
    }
    if (!update_milcery_evolution(evolves.files[kMilceryIndex])) {
        error = "No se encontró la evolución provisional de Milcery esperada.";
        return false;
    }
    auto& base = personal.files[kAlcremieIndex];
    const Bytes form_row = base;
    set_alcremie_layout(base, first_row, first_graphic);
    const Bytes learnset = learns.files[kAlcremieIndex];
    const Bytes icon_template = icons.files[kPokemonIconBase + kAlcremieIndex * 2];
    const auto end_graphic = first_graphic + kAlcremieFormCount - 1;
    graphics.files.resize(end_graphic * kPokemonSpriteMembers);
    icons.files.resize(kPokemonIconBase + end_graphic * 2);
    palettes = previous_palettes;
    palettes.resize(std::max(palettes.size(), end_graphic + 2 - kExpansionFirstIndex), 0);

    // Keep the installed base sprite. Every added row has its own battle
    // graphics, and the same base stats, abilities, learnset and TM defaults.
    for (int form = 1; form < kAlcremieFormCount; ++form) {
        const auto slot = first_graphic + static_cast<std::size_t>(form - 1);
        const auto art = read_file_text(sprites / (std::to_string(form) + ".g5sp"));
        const Bytes g5sp(art.begin(), art.end());
        std::copy_n(graphics.files.begin() + base_graphic * kPokemonSpriteMembers, kPokemonSpriteMembers,
                    graphics.files.begin() + slot * kPokemonSpriteMembers);
        Bytes icon;
        int palette = 0;
        if (g5sp.empty() || !pack_g5sp_sprite(graphics, slot, g5sp, error) ||
            !make_icon(g5sp, icons.files.front(), icon_template, icon, palette)) {
            error = "Recurso local inválido para Alcremie, forma " + std::to_string(form) + ": " + error;
            return false;
        }
        icons.files[kPokemonIconBase + slot * 2] = std::move(icon);
        palettes[slot + 2 - kExpansionFirstIndex] = static_cast<std::uint8_t>(palette);
        personal.files.push_back(form_row);
        learns.files.push_back(learnset);
        evolves.files.emplace_back(42, 0);
    }
    if (!extend_alcremie_measurements(text, first_row)) {
        error = "Faltan las medidas de Alcremie en la expansión de origen.";
        return false;
    }
    RomPatch output(rom);
    for (const auto& [path, bank] : archives)
        if (!output.replace_file(*rom.file_id(path), bank->build(), error)) return false;
    patch = output.serialize();
    return true;
}

// Formas regionales y alternativas que se añaden como filas de su especie (datos y gráficos), en el mismo
// bloque que las megas y en el orden de pokemon.csv. Tener la fila no las hace obtenibles: los encuentros,
// los objetos que las activan y los cambios de forma son aparte. Quedan fuera las formas de mecánicas
// excluidas (Gigamax, totémicas y Terapagos) y las especies con formas nativas de Gen V, cuyo bloque no se
// puede ampliar sin reubicarlo. tools/pokemon-mapear-boundless.py repite esta misma regla.
// Descompresión BLZ (compresión «hacia atrás» del ARM9 de los juegos de DS).
Bytes blz_decompress(const Bytes& in) {
    if (in.size() < 8) return in;
    const std::uint32_t inc = u32(in, in.size() - 4);
    if (!inc) return in;
    const std::uint32_t word = u32(in, in.size() - 8);
    const std::size_t hdr = word >> 24, enc = word & 0xFFFFFF;
    if (enc > in.size() || hdr > enc) return {};
    const std::size_t dec = in.size() - enc;
    Bytes out(in.size() + inc);
    std::copy(in.begin(), in.end(), out.begin());
    std::size_t src = in.size() - hdr, dst = out.size();
    while (dst > dec && src > dec) {
        const std::uint8_t flags = in[--src];
        for (int bit = 0; bit < 8 && dst > dec && src > dec; ++bit) {
            if (flags & (0x80 >> bit)) {
                if (src < dec + 2) return {};
                const std::uint32_t a = in[src - 1], b = in[src - 2];
                src -= 2;
                const std::uint32_t pos = a << 8 | b, n = (pos >> 12) + 3, disp = (pos & 0xFFF) + 3;
                for (std::uint32_t k = 0; k < n && dst > dec; ++k) {
                    --dst;
                    if (dst + disp >= out.size()) return {};
                    out[dst] = out[dst + disp];
                }
            } else {
                out[--dst] = in[--src];
            }
        }
    }
    return out;
}

// Tabla nativa de paletas de icono del ARM9: un byte por especie o especie virtual de forma (nibble bajo:
// macho; alto: hembra), 756 entradas. Se localiza por sus primeras entradas (sin especie, Bulbasaur…
// Blastoise), iguales en todos los idiomas. Vacía si no se encuentra.
static Bytes native_icon_palettes(const NdsRom& rom) {
    Bytes header, code;
    if (!rom.read(0, 0x30, header) || !rom.read(u32(header, 0x20), u32(header, 0x2C), code)) return {};
    const Bytes arm9 = blz_decompress(code);
    static const std::uint8_t start[] = {0, 0x11, 0x11, 0x11, 0, 0, 0, 0, 0x22, 0x22};
    const auto at = std::search(arm9.begin(), arm9.end(), std::begin(start), std::end(start));
    if (at == arm9.end() || arm9.end() - at < 756) return {};
    return Bytes(at, at + 756);
}

static bool extra_form(const std::string& identifier) {
    if (identifier.find("-gmax") != std::string::npos || identifier.find("totem") != std::string::npos ||
        identifier.rfind("terapagos-", 0) == 0)
        return false;
    static const std::set<std::string> kExtra{
        // Alola
        "rattata-alola", "raticate-alola", "raichu-alola", "sandshrew-alola", "sandslash-alola", "vulpix-alola",
        "ninetales-alola", "diglett-alola", "dugtrio-alola", "meowth-alola", "persian-alola", "geodude-alola",
        "graveler-alola", "golem-alola", "grimer-alola", "muk-alola", "exeggutor-alola", "marowak-alola",
        // Galar
        "meowth-galar", "ponyta-galar", "rapidash-galar", "slowpoke-galar", "slowbro-galar", "farfetchd-galar",
        "weezing-galar", "mr-mime-galar", "articuno-galar", "zapdos-galar", "moltres-galar", "slowking-galar",
        "corsola-galar", "zigzagoon-galar", "linoone-galar", "darumaka-galar", "yamask-galar", "stunfisk-galar",
        // Hisui
        "growlithe-hisui", "arcanine-hisui", "voltorb-hisui", "electrode-hisui", "typhlosion-hisui",
        "qwilfish-hisui", "sneasel-hisui", "samurott-hisui", "lilligant-hisui", "zorua-hisui", "zoroark-hisui",
        "braviary-hisui", "sliggoo-hisui", "goodra-hisui", "avalugg-hisui", "decidueye-hisui",
        // Paldea
        "wooper-paldea", "tauros-paldea-combat-breed", "tauros-paldea-blaze-breed", "tauros-paldea-aqua-breed",
        // Formas alternativas, de combate y de objeto
        "pikachu-starter", "aegislash-blade", "greninja-battle-bond", "greninja-ash", "zygarde-10",
        "zygarde-10-power-construct", "zygarde-50-power-construct", "oricorio-pom-pom", "oricorio-pau",
        "oricorio-sensu", "lycanroc-midnight", "lycanroc-dusk", "rockruff-own-tempo", "wishiwashi-school",
        "minior-red", "minior-orange", "minior-yellow", "minior-green", "minior-blue", "minior-indigo",
        "minior-violet", "mimikyu-busted", "magearna-original", "necrozma-dusk", "necrozma-dawn", "necrozma-ultra", "cramorant-gulping",
        "cramorant-gorging", "toxtricity-low-key", "eiscue-noice", "indeedee-female", "zacian-crowned",
        "zamazenta-crowned", "urshifu-rapid-strike", "calyrex-ice", "calyrex-shadow", "basculegion-female",
        "enamorus-therian", "ursaluna-bloodmoon", "oinkologne-female", "meowstic-female", "floette-eternal",
        "hoopa-unbound", "dialga-origin", "palkia-origin", "groudon-primal", "kyogre-primal",
        "squawkabilly-blue-plumage", "squawkabilly-yellow-plumage", "squawkabilly-white-plumage",
        "tatsugiri-droopy", "tatsugiri-stretchy", "ogerpon-wellspring-mask", "ogerpon-hearthflame-mask",
        "ogerpon-cornerstone-mask", "silvally-fighting", "silvally-flying", "silvally-poison", "silvally-ground",
        "silvally-rock", "silvally-bug", "silvally-ghost", "silvally-steel", "silvally-fire", "silvally-water",
        "silvally-grass", "silvally-electric", "silvally-psychic", "silvally-ice", "silvally-dragon",
        "silvally-dark", "silvally-fairy",
        // Sobre especies con formas nativas de Gen V (su bloque se reubica conservando los números nativos)
        "basculin-white-striped", "darmanitan-galar-standard", "darmanitan-galar-zen"};
    return kExtra.count(identifier) != 0;
}

static bool materialize_shared_forms(Narc& personal, Narc& learnsets, Narc& evolutions, std::size_t species_end,
                                     std::string& error) {
    // Reserva todo el intervalo de especies de la expansión, incluso en una
    // base parcial de QA. Las filas de formas pertenecen a los NARC de datos.
    const std::size_t first_row = static_cast<std::size_t>(expansion_index(kExpansionLastNational)) + 1;
    if (personal.files.size() < first_row) personal.files.resize(first_row, Bytes(kPersonalSize, 0));
    if (learnsets.files.size() < first_row) learnsets.files.resize(first_row, Bytes(4, 0xFF));
    if (evolutions.files.size() < first_row) evolutions.files.resize(first_row, Bytes(42, 0));

    for (std::size_t species = 1; species < species_end; ++species) {
        if (species >= kExpansionFirstNational && species < kExpansionFirstIndex) continue;
        const Bytes& base = personal.files[species];
        if (base.size() != kPersonalSize || base[kPersonalFormCount] <= 1 || u16(base, kPersonalFormFile)) continue;
        const auto copies = static_cast<std::size_t>(base[kPersonalFormCount]) - 1;
        const auto row = personal.files.size();
        if (copies >= kMaxStoredForms || row + copies > 65536 ||
            row != learnsets.files.size() || row != evolutions.files.size()) {
            error = "No caben las filas de forma de la especie " + std::to_string(species) + ".";
            return false;
        }
        // La referencia gráfica y el número de forma siguen siendo los de la ROM.
        put16(personal.files[species], kPersonalFormFile, static_cast<std::uint32_t>(row));
        const Bytes form = personal.files[species];
        const Bytes learn = learnsets.files[species];
        const Bytes evolve = evolutions.files[species];
        personal.files.insert(personal.files.end(), copies, form);
        learnsets.files.insert(learnsets.files.end(), copies, learn);
        evolutions.files.insert(evolutions.files.end(), copies, evolve);
    }
    return true;
}

int expansion_ability_format(const Bytes& table) {
    if (table.empty()) return 0;
    const bool magic = table.size() >= 4 && std::equal(table.begin(), table.begin() + 4, "G5AB");
    if (!magic) return table.size() <= 256 ? 1 : -1;
    if (table.size() < kAbilityMapHeader + 257 || table.size() > kAbilityMapHeader + 65536 ||
        u32(table, 4) != 2 || std::any_of(table.begin() + kAbilityMapHeader, table.end(),
                                        [](auto id) { return id > kGen5Abilities; }) ||
        std::any_of(std::begin(kOwnWideAbilities), std::end(kOwnWideAbilities), [&](int id) {
            return table.size() > kAbilityMapHeader + id && table[kAbilityMapHeader + id] != own_wide_donor(id);
        }))
        return -1;
    return 2;
}

// Equivalente provisional de Gen V de cada habilidad posterior sin efecto propio (por identificador de PokeAPI).
static const std::map<std::string, int>& similar_abilities() {
    static const std::map<std::string, int> similar{
        {"aroma-veil", 12}, {"aura-break", 57}, {"battery", 57}, {"beads-of-ruin", 46}, {"beast-boost", 153},
        {"bulletproof", 43},  // Insonorizar; el runtime (capacidad 24) cambia su bandera por la de bombas
        {"water-bubble", 41},  // Velo Agua: la inmunidad a quemadura; el daño lo calcula el runtime
        // Normalidad: el runtime (capacidad 26) elige el tipo de las pieles y de Voz Fluida.
        {"refrigerate", 96}, {"pixilate", 96}, {"aerilate", 96}, {"galvanize", 96}, {"liquid-voice", 96},
        // Justiciero: el runtime (capacidad 27) decide el tipo y la subida de Firmeza, Hidrorrefuerzo y Combustible.
        {"stamina", 154}, {"water-compaction", 154}, {"steam-engine", 154},
        {"sand-spit", 154},  // Justiciero; el runtime (capacidad 67) lo convierte en tormenta de arena
        {"screen-cleaner", 22},  // Intimidación; el runtime (capacidad 67) quita Reflejo y Pantalla de Luz del rival
        // Más (57) solo registra en el campo las auras y Alma Acerada; el efecto lo calcula el runtime (capacidad 29).
        {"steely-spirit", 57},
        {"slush-rush", 33},  // Nado Rápido; el runtime (capacidad 36) le hace pedir nieve
        {"surge-surfer", 33},  // Nado Rápido; el runtime (capacidad 51) le hace pedir Campo Eléctrico
        // Capacidad 37: reacciones con Justiciero y bloqueo de prioridad con Insonorizar.
        {"gooey", 154}, {"tangling-hair", 154}, {"berserk", 154}, {"queenly-majesty", 43}, {"dazzling", 43},
        // Capacidad 38: climas primigenios (Llovizna, Sequía y Más para Ráfaga Delta).
        {"primordial-sea", 2}, {"desolate-land", 70}, {"delta-stream", 57},
        {"innards-out", 106},
        {"cotton-down", 154}, {"battle-bond", 153}, {"perish-body", 154},  // Autoestima; el runtime (capacidad 70) añade At. Esp. y Velocidad una vez
        {"mirror-armor", 29},  // Cuerpo Puro: bloquea las bajadas; devolverlas queda pendiente  // Justiciero; el runtime (capacidad 43) baja la Velocidad de los demás  // Detonación; el runtime (capacidad 40) quita el contacto y usa el daño recibido
        {"chilling-neigh", 153}, {"comatose", 15}, {"competitive", 128}, {"corrosion", 143}, {"dancer", 20},
        {"dark-aura", 57}, {"dauntless-shield", 88}, {"disguise", 5}, {"dragons-maw", 125}, {"emergency-exit", 50},
        {"fairy-aura", 57}, {"flower-veil", 122}, {"full-metal-body", 29}, {"fur-coat", 63}, {"good-as-gold", 156},
        {"grim-neigh", 153}, {"guard-dog", 22}, {"gulp-missile", 33}, {"hadron-engine", 164}, {"hunger-switch", 95},
        {"ice-face", 115}, {"intrepid-sword", 88}, {"magician", 124}, {"mega-launcher", 101}, {"mycelium-might", 100},
        {"orichalcum-pulse", 70}, {"poison-puppeteer", 143}, {"power-spot", 57}, {"prism-armor", 111},
        {"protosynthesis", 94}, {"quark-drive", 88}, {"rks-system", 91}, {"schooling", 33}, {"shadow-shield", 136},
        {"shields-down", 75}, {"soul-heart", 153}, {"stance-change", 4}, {"steelworker", 101}, {"strong-jaw", 89},
        {"sweet-veil", 15}, {"sword-of-ruin", 46}, {"symbiosis", 131}, {"tablets-of-ruin", 46}, {"tera-shift", 46},
        {"toxic-chain", 143}, {"toxic-debris", 38}, {"transistor", 31}, {"unseen-fist", 89}, {"vessel-of-ruin", 46},
        {"wandering-spirit", 130}, {"well-baked-body", 18}, {"wimp-out", 50}, {"zero-to-hero", 153}};
    return similar;
}

bool build_expansion(const NdsRom& rom, const ExpansionSources& sources, int first, int last,
                     ExpansionResult& out, std::string& error) {
    out = {};
    if (first < kExpansionFirstNational || last < first || last > kExpansionLastNational) { error = "Rango de especies no válido."; return false; }
    std::map<int, ApiSpecies> api;
    if (!load_pokeapi(sources.pokeapi_csv, first, last, api, error)) return false;
    mods::Json learnsets;
    std::string parse_error;
    const mods::JsonLimits limits{16u << 20, 10, 64 * 1024, 4000000, true};
    if (!mods::parse_json(sources.learnsets_json, learnsets, parse_error, limits) || !learnsets.is_object()) {
        error = "learnsets.json no válido: " + parse_error;
        return false;
    }
    std::map<int, std::string> ability_names;  // id de PokeAPI → identificador ("beast-boost")
    for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "abilities.csv")))
        if (r.size() >= 2) ability_names[to_int(r[0])] = r[1];
    const bool wide_abilities = sources.real_abilities && ability_names[kDragonsMaw] == "dragons-maw";
    const int ability_limit = wide_abilities ? kLastOwnWideAbility : sources.real_abilities ? 255 : kGen5Abilities;
    const std::size_t ability_offset = wide_abilities ? kAbilityMapHeader : 0;
    if (wide_abilities) {
        out.ability_map = {'G', '5', 'A', 'B', 2, 0, 0, 0};
        out.ability_map.resize(kAbilityMapHeader + kLastOwnWideAbility + 1);
        for (int id : kOwnWideAbilities)
            out.ability_map.at(kAbilityMapHeader + static_cast<std::size_t>(id)) = static_cast<std::uint8_t>(own_wide_donor(id));
        // Todas las habilidades sorteables con donante, también las que ninguna especie de la expansión tiene
        // (por ejemplo, las de las formas primigenias): el sorteo puede dárselas a cualquiera.
        for (const auto& [id, name] : ability_names)
            if (id > kGen5Abilities && id <= 255 && similar_abilities().count(name))
                out.ability_map.at(kAbilityMapHeader + static_cast<std::size_t>(id)) = static_cast<std::uint8_t>(similar_abilities().at(name));
    }
    std::map<std::string, int> move_num;
    for (const auto& m : sources.catalog.moves) move_num[m.id] = m.num;
    std::map<int, const CatalogSpecies*> by_national;
    std::map<std::string, int> national_of;
    for (const auto& s : sources.catalog.species)
        if (s.form.empty()) { by_national[s.num] = &s; national_of[s.id] = s.num; }

    Narc personal, learn, evo, gfx, text, icons;
    Bytes b;
    const auto load = [&](const char* path, Narc& n) {
        const auto id = rom.file_id(path);
        return id && rom.read_file(*id, b) && n.parse(b);
    };
    if (!load("a/0/1/6", personal) || !load("a/0/1/8", learn) || !load("a/0/1/9", evo) || !load("a/0/0/4", gfx) ||
        !load("a/0/0/2", text) || !load("a/0/0/7", icons)) { error = "La ROM no tiene los archivos de datos esperados."; return false; }
    if (personal.files.size() != 710 || personal.files.at(kRegionalDexFile).size() < 1300 || gfx.files.size() != 15065) {
        error = "La ROM no es Blanco 2 / Negro 2 sin modificar (tamaños de datos inesperados).";
        return false;
    }
    if (wide_abilities && std::any_of(personal.files.begin(), personal.files.end(), [](const Bytes& row) {
        return row.size() == kPersonalSize && (row[53] || row[54] || row[55]);
    })) {
        error = "La ROM usa los bytes personales reservados para habilidades ampliadas.";
        return false;
    }
    const int last_index = expansion_index(last);
    const auto count = static_cast<std::size_t>(last_index) + 1;
    out.last_index = last_index;

    // Tabla regional: 999 (no está) para todas las especies nuevas.
    auto& regional = personal.files.at(kRegionalDexFile);
    while (regional.size() < count * 2) { regional.push_back(999 & 0xFF); regional.push_back(999 >> 8); }
    const Bytes empty_personal = personal.files.at(0);
    const Bytes donor_personal = personal.files.at(1);
    while (personal.files.size() < count) personal.files.push_back(empty_personal);
    while (learn.files.size() < count) learn.files.push_back(Bytes{0xFF, 0xFF, 0xFF, 0xFF});
    while (evo.files.size() < count) evo.files.push_back(Bytes(42, 0));
    auto names = decode_gen5_raw(text.files.at(kSpeciesNames));
    while (names.size() < count) names.push_back(to_gen5_chars("-"));
    while (gfx.files.size() < (count - 2) * 20) gfx.files.push_back(gfx.files.at(0));
    while (icons.files.size() < 8 + count * 2) icons.files.push_back(icons.files.at(8));

    for (int national = first; national <= last; ++national) {
        const int index = expansion_index(national);
        const auto i = static_cast<std::size_t>(index);
        const auto cat = by_national.count(national) ? by_national[national] : nullptr;
        const auto& a = api[national];
        ExpansionSpecies e;
        e.national = national;
        e.index = index;
        if (!cat) { out.warnings.push_back(std::to_string(national) + ": no está en el catálogo"); continue; }

        // Datos personales.
        Bytes p = donor_personal;
        p.resize(kPersonalSize, 0);
        const std::size_t stat_at[6] = {0, 1, 2, 4, 5, 3};  // PS, Atq, Def, AtE, DfE, Vel → orden de Gen V
        std::uint16_t effort = 0;
        const int effort_shift[6] = {0, 2, 4, 8, 10, 6};
        for (std::size_t k = 0; k < 6; ++k) {
            p[stat_at[k]] = static_cast<std::uint8_t>(std::clamp(a.stats[k] ? a.stats[k] : cat->stats[k], 1, 255));
            effort |= static_cast<std::uint16_t>(std::clamp(a.effort[k], 0, 3) << effort_shift[k]);
        }
        for (std::size_t t = 0; t < 2; ++t) {
            int type = a.types[t] >= 0 ? a.types[t] : cat->types[t];
            if (type == 17) {
                // Hada: tipo 18 del motor (el 17 es «sin tipo»); necesita el gancho TypeEffectiveness de gen5.
                if (sources.fairy) type = kGen5FairyType;
                else { out.warnings.push_back(std::to_string(national) + ": tipo Hada → Normal (sin soporte de Hada)"); type = 0; }
            }
            if (t == 1 && type < 0) type = p[6];
            p[6 + t] = static_cast<std::uint8_t>(std::max(type, 0));
        }
        p[8] = static_cast<std::uint8_t>(a.capture);
        p[9] = static_cast<std::uint8_t>(cat->prevo.empty() ? 1 : 2);
        put16(p, 10, effort);
        put16(p, 12, 0); put16(p, 14, 0); put16(p, 16, 0);
        p[18] = static_cast<std::uint8_t>(gender_ratio(a.gender));
        p[19] = static_cast<std::uint8_t>(a.hatch);
        p[20] = static_cast<std::uint8_t>(a.happiness);
        p[21] = static_cast<std::uint8_t>(growth_rate(a.growth));
        p[22] = static_cast<std::uint8_t>(a.egg_groups[0]);
        p[23] = static_cast<std::uint8_t>(a.egg_groups[1] ? a.egg_groups[1] : a.egg_groups[0]);
        // Habilidades: las de Gen V tal cual; las posteriores, por su equivalente más cercano de Gen V
        // (tabla provisional hasta implementar las habilidades nuevas en el motor).
        const auto& similar = similar_abilities();
        int abilities[3];
        for (std::size_t k = 0; k < 3; ++k) {
            const int id = a.abilities[k];
            abilities[k] = id <= kGen5Abilities ? id : 0;
            // Las entradas heredadas conservan su mapa provisional. Las de kOwnWideAbilities tienen efecto propio.
            if (own_wide_ability(id) && wide_abilities) abilities[k] = id;
            else if (id > kGen5Abilities && id <= 255 && sources.real_abilities) {
                abilities[k] = id;
                if (ability_names.count(id) && similar.count(ability_names[id]))
                    out.ability_map.at(ability_offset + static_cast<std::size_t>(id)) = static_cast<std::uint8_t>(similar.at(ability_names[id]));
            } else if (id > kGen5Abilities && ability_names.count(id) && similar.count(ability_names[id])) {
                abilities[k] = similar.at(ability_names[id]);
                out.warnings.push_back(std::to_string(national) + ": habilidad " + ability_names[id] + " → " + std::to_string(abilities[k]) + " (efecto propio pendiente; equivalente provisional)");
            }
        }
        if (!abilities[0]) abilities[0] = abilities[1] ? abilities[1] : abilities[2];
        if (!abilities[0]) { abilities[0] = 46; out.warnings.push_back(std::to_string(national) + ": sin habilidad equivalente, se usa Presión (provisional)"); }
        if (!abilities[1]) abilities[1] = abilities[0];
        if (!abilities[2]) abilities[2] = abilities[0];
        for (std::size_t k = 28; k <= 32; ++k) p[k] = 0;  // sin formas
        p[33] = static_cast<std::uint8_t>((donor_personal.at(33) & 0xC0) | color(a.color));
        put16(p, 34, static_cast<std::uint32_t>(a.base_exp));
        put16(p, 36, static_cast<std::uint32_t>(a.height));
        put16(p, 38, static_cast<std::uint32_t>(a.weight));
        std::fill(p.begin() + 40, p.end(), 0);  // sin MT ni tutores por ahora
        for (std::size_t k = 0; k < 3; ++k) set_personal_ability(p, k, abilities[k], wide_abilities);
        personal.files.at(i) = p;

        // Movimientos por nivel (la generación más reciente que tenga), solo los que existen en Gen V.
        std::vector<std::pair<int, int>> level_moves;
        const auto& set = learnsets[cat->id]["learnset"];
        for (const char* gen : {"9", "8", "7"}) {
            for (const auto& [move, how] : set.items())
                for (std::size_t k = 0; k < how.size(); ++k) {
                    const std::string h = how[k].str();
                    if (h.rfind(std::string(gen) + "L", 0) != 0) continue;
                    const auto num = move_num.count(move) ? move_num[move] : 0;
                    if (num < 1 || num > (sources.new_moves ? 919 : kGen5Moves)) continue;
                    level_moves.push_back({std::max(1, to_int(h.substr(2))), expansion_move_index(num)});
                }
            if (!level_moves.empty()) break;
        }
        std::sort(level_moves.begin(), level_moves.end());
        level_moves.erase(std::unique(level_moves.begin(), level_moves.end()), level_moves.end());
        if (level_moves.empty()) { level_moves.push_back({1, 33}); out.warnings.push_back(std::to_string(national) + ": sin movimientos de Gen V, se usa Placaje"); }
        if (national == sources.qa_starter)  // solo QA: los movimientos pedidos se aprenden al nivel 5 y quedan los últimos
            for (int n : sources.qa_moves) level_moves.insert(level_moves.begin() + static_cast<std::ptrdiff_t>(std::count_if(level_moves.begin(), level_moves.end(), [](const auto& lm) { return lm.first <= 5; })), {5, expansion_move_index(n)});
        Bytes l;
        for (const auto& [level, move] : level_moves) {
            l.push_back(static_cast<std::uint8_t>(move)); l.push_back(static_cast<std::uint8_t>(move >> 8));
            l.push_back(static_cast<std::uint8_t>(level)); l.push_back(static_cast<std::uint8_t>(level >> 8));
        }
        l.insert(l.end(), {0xFF, 0xFF, 0xFF, 0xFF});
        learn.files.at(i) = l;
        e.moves = static_cast<int>(level_moves.size());

        // Evolución desde su preevolución (nueva u original). Los métodos sin equivalente en Gen V se
        // sustituyen por subir de nivel (30) y se anotan.
        if (!cat->prevo.empty() && national_of.count(cat->prevo)) {
            const int from = national_of[cat->prevo];
            const bool from_new = from >= first && from <= last;
            if (from_new || from <= 649) {
                // Piedras que existen en Gen V (índice de objeto).
                static const std::map<std::string, int> stones{{"Sun Stone", 80}, {"Moon Stone", 81}, {"Fire Stone", 82},
                    {"Thunder Stone", 83}, {"Water Stone", 84}, {"Leaf Stone", 85}, {"Shiny Stone", 107},
                    {"Dusk Stone", 108}, {"Dawn Stone", 109}, {"Oval Stone", 110}};
                int method = 0, param = 0;
                std::string substitute;
                if (cat->evo_level > 0 && (cat->evo_type.empty() || cat->evo_type == "level")) { method = 4; param = cat->evo_level; }
                else if (cat->evo_type == "levelFriendship") method = 1;
                else if (cat->evo_type == "trade") method = 5;
                else if (cat->evo_type == "useItem" && stones.count(cat->evo_detail)) { method = 8; param = stones.at(cat->evo_detail); }
                else if (cat->evo_type == "levelMove" && move_num.count(showdown_id(cat->evo_detail)) && move_num[showdown_id(cat->evo_detail)] <= kGen5Moves) {
                    method = 21;
                    param = move_num[showdown_id(cat->evo_detail)];
                } else {
                    method = 4;
                    // Nivel sustituto: el indicado, o 10 más que la evolución anterior de la familia (mínimo 30).
                    const int previous = by_national.count(from) ? by_national[from]->evo_level : 0;
                    param = cat->evo_level > 0 ? cat->evo_level : std::min(100, std::max(30, previous + 10));
                    substitute = "«" + cat->evo_type + (cat->evo_detail.empty() ? "" : " " + cat->evo_detail) + "» → nivel " + std::to_string(param);
                }
                auto& file = evo.files.at(static_cast<std::size_t>(from_new ? expansion_index(from) : from));
                bool placed = false;
                for (std::size_t slot = 0; slot + 6 <= file.size() && !placed; slot += 6)
                    if (!u16(file, slot)) {
                        put16(file, slot, static_cast<std::uint32_t>(method));
                        put16(file, slot + 2, static_cast<std::uint32_t>(param));
                        put16(file, slot + 4, static_cast<std::uint32_t>(index));
                        placed = true;
                    }
                if (!placed) out.warnings.push_back(std::to_string(from) + " → " + std::to_string(national) + ": sin hueco libre de evolución");
                else if (!substitute.empty()) out.warnings.push_back(std::to_string(from) + " → " + std::to_string(national) + ": evolución " + substitute + " (sustituta)");
            }
        }

        // Nombre.
        std::string name = !a.name_es.empty() ? a.name_es : !a.name_en.empty() ? a.name_en : cat->name;
        if (utf8_length(name) > kNameLimit) {
            out.warnings.push_back(std::to_string(national) + ": nombre «" + name + "» recortado a 10 caracteres");
            name = utf8_prefix(name, kNameLimit);
        }
        names.at(i) = to_gen5_chars(name);
        e.name = name;

        // Sprite e icono.
        const std::size_t slot = i - 2;
        const auto sprite_path = sources.sprites / (std::to_string(national) + ".g5sp");
        const std::string g5sp_text = std::filesystem::exists(sprite_path) ? read_file_text(sprite_path) : std::string();
        std::copy(gfx.files.begin() + static_cast<std::ptrdiff_t>(kPlaceholderSprite * 20),
                  gfx.files.begin() + static_cast<std::ptrdiff_t>(kPlaceholderSprite * 20 + 20),
                  gfx.files.begin() + static_cast<std::ptrdiff_t>(slot * 20));
        icons.files.at(8 + i * 2) = icons.files.at(8 + kPlaceholderSprite * 2);
        icons.files.at(9 + i * 2) = icons.files.at(9 + kPlaceholderSprite * 2);
        e.icon_palette = 2;  // paleta del icono provisional
        if (!g5sp_text.empty()) {
            const Bytes g5sp(g5sp_text.begin(), g5sp_text.end());
            std::string sprite_error;
            if (pack_g5sp_sprite(gfx, slot, g5sp, sprite_error)) {
                e.sprite = true;
                Bytes icon;
                int palette = 0;
                if (make_icon(g5sp, icons.files.at(0), icons.files.at(8 + kPlaceholderSprite * 2), icon, palette)) {
                    icons.files.at(8 + i * 2) = icon;
                    icons.files.at(9 + i * 2).clear();
                    e.icon_palette = palette;
                }
            } else {
                out.warnings.push_back(std::to_string(national) + ": sprite no válido (" + sprite_error + ")");
            }
        } else {
            out.warnings.push_back(std::to_string(national) + ": sin sprite convertido, se usa el provisional");
        }
        out.species.push_back(e);
    }

    out.icon_palettes.assign(static_cast<std::size_t>(last_index - kExpansionFirstIndex + 1), 0);
    for (const auto& s : out.species) out.icon_palettes.at(static_cast<std::size_t>(s.index - kExpansionFirstIndex)) = static_cast<std::uint8_t>(s.icon_palette);

    // --- Megaevoluciones como formas propias de su especie (persistentes) ---
    // Cada mega de PokeAPI (identificador «<especie>-mega…») es una forma nueva de su especie: fila de datos al
    // final del NARC personal (formFile/formCount), aprendizaje y MT de la base, sin evoluciones. Gráficos: el
    // juego busca la forma f de una especie en el sprite POKEGRA_FORM_FILES + (formSpriteOffset + f − 1) · 20 de
    // a/0/0/4 y en el icono 8 + 2 · (685 + formSpriteOffset + f − 1) de a/0/0/7, es decir, en la «especie
    // virtual» 685 + formSpriteOffset + f − 1. Las megas ocupan especies virtuales a partir de la primera libre
    // tras la expansión; la paleta del icono es la de la entrada virtual + 2 de GEN5_ICON_PALETTES.
    if (sources.megas) {
        std::map<int, std::vector<std::pair<int, std::string>>> megas;  // especie nacional → (id de PokeAPI, identificador)
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "pokemon.csv"))) {
            // Formas de combate de habilidades propias (Agrupamiento, Cambio Heroico, Mutapetito), que el runtime
            // pone con el mismo cambio de forma que las megas.
            static const std::set<std::string> kBattleForms{"zygarde-complete", "palafin-hero", "morpeko-hangry"};
            if (r.size() < 3 || (r[1].find("-mega") == std::string::npos && !kBattleForms.count(r[1]) &&
                                 !extra_form(r[1])))
                continue;
            const int national = to_int(r[2]);
            if (national >= 1 && national <= last && (national <= 649 || national >= first))
                megas[national].push_back({to_int(r[0]), r[1]});
        }
        // Silvally: PokeAPI no tiene filas de sus formas (solo pokemon_forms.csv). Se sintetizan con los datos de
        // la especie y el tipo de cada Disco, en el orden de PokeAPI (Lucha … Hada = formas 1–17). El id negativo
        // −(tipo de Gen V) las distingue de las filas de PokeAPI.
        if (kSilvally >= first && kSilvally <= last && extra_form("silvally-fighting") && !megas.count(kSilvally))
            for (std::size_t t = 0; t < std::size(kMemoryTypes); ++t)
                megas[kSilvally].push_back({-static_cast<int>(t + 1), std::string("silvally-") + kMemoryTypes[t]});
        // Megas y formas de combate primero, en su orden de siempre; las formas añadidas después, para que
        // los números de forma ya publicados (megapiedras, formas guardadas) no cambien.
        for (auto& [national, forms] : megas)
            std::stable_partition(forms.begin(), forms.end(), [](const auto& f) { return !extra_form(f.second); });
        std::map<int, ApiSpecies> api_megas;
        if (!megas.empty() && !load_pokeapi(sources.pokeapi_csv, 10000, 10999, api_megas, error)) return false;
        constexpr std::size_t kVirtualFirst = 685, kFormFiles = 0x3584;
        std::size_t virtual_species = count;  // primera especie virtual libre (iconos contiguos a la expansión)
        int added = 0;
        const Bytes native_palettes = native_icon_palettes(rom);
        const auto palette_of = [&](std::size_t g) -> int {  // índice gráfico (especie nativa o virtual)
            if (g < native_palettes.size()) return native_palettes[g] & 0x0F;
            const std::size_t entry = g + 2 - kExpansionFirstIndex;
            return entry < out.icon_palettes.size() ? out.icon_palettes[entry] : 0;
        };
        for (const auto& [national, forms] : megas) {
            const auto base_index = static_cast<std::size_t>(national <= 649 ? national : expansion_index(national));
            Bytes& base = personal.files.at(base_index);
            // Formas nativas de Gen V: se copian (filas y gráficos) al principio del bloque nuevo, con sus números.
            const std::size_t native_forms =
                base.size() >= kPersonalSize && base[kPersonalFormCount] > 1 && u16(base, kPersonalFormFile) ? base[kPersonalFormCount] - 1 : 0;
            if (base.size() < kPersonalSize || (base[kPersonalFormCount] > 1 && !native_forms) || (base[33] & 0x80) ||
                (native_forms && native_palettes.empty()) || native_forms + forms.size() + 1 > kMaxStoredForms) {
                out.warnings.push_back(std::to_string(national) + ": ya tiene formas; sus megas quedan pendientes");
                continue;
            }
            const std::size_t first_row = personal.files.size();
            const std::size_t sprite_offset = virtual_species - kVirtualFirst;
            const std::size_t old_row = u16(base, kPersonalFormFile), old_sprite = kVirtualFirst + u16(base, kPersonalFormFile + 2);
            for (std::size_t k = 0; k < native_forms; ++k) {
                const Bytes row = personal.files.at(old_row + k), moves = learn.files.at(old_row + k), evolves = evo.files.at(old_row + k);
                personal.files.push_back(row);
                learn.files.push_back(moves);
                evo.files.push_back(evolves);
                const std::size_t from = old_sprite + k, v = virtual_species + k;
                while (gfx.files.size() < (v + 1) * 20) gfx.files.push_back(gfx.files.at(0));
                while (icons.files.size() < 8 + (v + 1) * 2) icons.files.push_back(icons.files.at(8));
                for (std::size_t m = 0; m < 20; ++m) gfx.files.at(v * 20 + m) = Bytes(gfx.files.at(from * 20 + m));
                icons.files.at(8 + v * 2) = Bytes(icons.files.at(8 + from * 2));
                icons.files.at(9 + v * 2) = Bytes(icons.files.at(9 + from * 2));
                const std::size_t palette_entry = v + 2 - kExpansionFirstIndex;
                if (out.icon_palettes.size() <= palette_entry) out.icon_palettes.resize(palette_entry + 1, 0);
                out.icon_palettes.at(palette_entry) = static_cast<std::uint8_t>(palette_of(from));
            }
            if (native_forms)
                out.warnings.push_back(std::to_string(national) + ": " + std::to_string(native_forms) +
                                       " formas nativas reubicadas para añadir las nuevas detrás");
            Bytes& base_row = personal.files.at(base_index);
            put16(base_row, kPersonalFormFile, static_cast<std::uint32_t>(first_row));
            put16(base_row, kPersonalFormFile + 2, static_cast<std::uint32_t>(sprite_offset));
            base_row[kPersonalFormCount] = static_cast<std::uint8_t>(native_forms + forms.size() + 1);
            base_row[33] &= 0x7F;  // sin «solo cambia la paleta»
            const Bytes base_copy = base_row;
            const int base_palette = palette_of(base_index <= 649 ? base_index : base_index - 2);
            for (std::size_t f = 0; f < forms.size(); ++f) {
                const auto& [id, identifier] = forms[f];
                ApiSpecies synthesized;  // forma sin fila de PokeAPI: datos de la especie con otro tipo
                if (id < 0) {
                    synthesized.height = synthesized.weight = 0;
                    const int type = -id;  // 1–16 = Lucha … Siniestro (PokeAPI − 1); 17 = Hada
                    synthesized.types = {type, type};
                }
                const auto& a = id < 0 ? synthesized : api_megas[id];
                Bytes p = base_copy;
                const std::size_t stat_at[6] = {0, 1, 2, 4, 5, 3};
                for (std::size_t k = 0; k < 6; ++k)
                    if (a.stats[k]) p[stat_at[k]] = static_cast<std::uint8_t>(std::clamp(a.stats[k], 1, 255));
                for (std::size_t t = 0; t < 2; ++t) {
                    int type = a.types[t];
                    if (type == 17) type = sources.fairy ? kGen5FairyType : 0;
                    if (t == 1 && type < 0) type = p[6];
                    if (type >= 0) p[6 + t] = static_cast<std::uint8_t>(type);
                }
                // La habilidad de la mega en las tres casillas (las megas tienen una).
                const int ability_id = a.abilities[0] ? a.abilities[0] : a.abilities[2];
                int ability = ability_id <= kGen5Abilities ? ability_id : 0;
                if (own_wide_ability(ability_id) && wide_abilities) ability = ability_id;
                else if (ability_id > kGen5Abilities && ability_id <= 255 && sources.real_abilities) ability = ability_id;
                else if (ability_id > kGen5Abilities && ability_names.count(ability_id) && similar_abilities().count(ability_names[ability_id]))
                    ability = similar_abilities().at(ability_names[ability_id]);
                if (!ability) ability = base_copy[24];
                for (std::size_t k = 0; k < 3; ++k) set_personal_ability(p, k, ability, wide_abilities);
                put16(p, kPersonalFormFile, 0);
                put16(p, kPersonalFormFile + 2, 0);
                p[kPersonalFormCount] = 0;
                if (a.weight) put16(p, 38, static_cast<std::uint32_t>(a.weight));
                if (a.height) put16(p, 36, static_cast<std::uint32_t>(a.height));
                personal.files.push_back(p);
                learn.files.push_back(learn.files.at(base_index));
                evo.files.push_back(Bytes(42, 0));

                // Sprite e icono en la especie virtual.
                const std::size_t v = virtual_species + native_forms + f;
                while (gfx.files.size() < (v + 1) * 20) gfx.files.push_back(gfx.files.at(0));
                while (icons.files.size() < 8 + (v + 1) * 2) icons.files.push_back(icons.files.at(8));
                std::copy(gfx.files.begin() + static_cast<std::ptrdiff_t>(base_index <= 649 ? (base_index - 0) * 20 : (base_index - 2) * 20),
                          gfx.files.begin() + static_cast<std::ptrdiff_t>((base_index <= 649 ? base_index : base_index - 2) * 20 + 20),
                          gfx.files.begin() + static_cast<std::ptrdiff_t>(v * 20));
                icons.files.at(8 + v * 2) = icons.files.at(8 + base_index * 2);
                icons.files.at(9 + v * 2).clear();
                int icon_palette = base_palette;  // icono de la especie si la forma no tiene sprite propio
                auto sprite_path = sources.sprites / (std::to_string(id) + ".g5sp");
                // Sin sprite de la mega en la fuente fijada: la forma más parecida que sí tiene (Mega-Zygarde ← Completo).
                if (!std::filesystem::exists(sprite_path) && identifier == "zygarde-mega") {
                    sprite_path = sources.sprites / "10120.g5sp";
                    if (std::filesystem::exists(sprite_path)) out.warnings.push_back(identifier + ": usa el sprite de Zygarde Completo (10120)");
                }
                const std::string g5sp_text = std::filesystem::exists(sprite_path) ? read_file_text(sprite_path) : std::string();
                if (!g5sp_text.empty()) {
                    const Bytes g5sp(g5sp_text.begin(), g5sp_text.end());
                    std::string sprite_error;
                    if (pack_g5sp_sprite(gfx, v, g5sp, sprite_error)) {
                        Bytes icon;
                        if (make_icon(g5sp, icons.files.at(0), icons.files.at(8 + kPlaceholderSprite * 2), icon, icon_palette))
                            icons.files.at(8 + v * 2) = icon;
                    } else {
                        out.warnings.push_back(identifier + ": sprite no válido (" + sprite_error + ")");
                    }
                } else {
                    out.warnings.push_back(identifier + ": sin sprite convertido, usa el de la especie");
                }
                const std::size_t palette_entry = v + 2 - kExpansionFirstIndex;
                if (out.icon_palettes.size() <= palette_entry) out.icon_palettes.resize(palette_entry + 1, 0);
                out.icon_palettes.at(palette_entry) = static_cast<std::uint8_t>(icon_palette);
                out.forms.push_back({national, static_cast<int>(native_forms + f + 1), id, identifier,
                                     static_cast<int>(first_row + native_forms + f)});
                if (identifier.find("-mega") != std::string::npos)
                    out.megas.push_back({national, static_cast<int>(native_forms + f + 1), id, identifier,
                                         static_cast<int>(first_row + native_forms + f)});
                ++added;
            }
            virtual_species += native_forms + forms.size();
        }
        (void)kFormFiles;
        out.warnings.push_back("megas: " + std::to_string(added) + " formas en " + std::to_string(megas.size()) + " especies");
    }

    text.files.at(kSpeciesNames) = encode_gen5_raw(names, text.files.at(kSpeciesNames));

    // --- Movimientos posteriores a Gen V (índices internos desde 601) ---
    Narc moves, anims;
    const bool add_moves = sources.new_moves && !sources.moves_json.empty() && load("a/0/2/1", moves) && load("a/0/6/5", anims) &&
                           moves.files.size() == 560 && anims.files.size() == 601;
    if (sources.new_moves && !add_moves) out.warnings.push_back("movimientos nuevos: datos de la ROM o de Showdown inesperados, no se añaden");
    if (add_moves) {
        mods::Json all;
        if (!mods::parse_json(sources.moves_json, all, parse_error, limits) || !all.is_object()) { error = "moves.json no válido: " + parse_error; return false; }
        std::map<int, std::string> names_es;
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "move_names.csv")))
            if (r.size() >= 3 && r[1] == "7") names_es[to_int(r[0])] = r[2];
        std::map<int, std::pair<int, std::string>> descriptions;  // número → (versión, texto) más reciente en español
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "move_flavor_text.csv")))
            if (r.size() >= 4 && r[2] == "7" && to_int(r[1]) >= descriptions[to_int(r[0])].first)
                descriptions[to_int(r[0])] = {to_int(r[1]), r[3]};
        auto move_names = decode_gen5_raw(text.files.at(kMoveNames));
        auto move_upper = decode_gen5_raw(text.files.at(kMoveNamesUpper));
        auto move_desc = decode_gen5_raw(text.files.at(kMoveDescriptions));
        auto move_used = decode_gen5_raw(text.files.at(kMoveUsed));
        const auto body_slam = plain_name(move_names.at(34));
        const Bytes filler = moves.files.at(0);
        std::vector<std::pair<int, const mods::Json*>> wanted;
        for (const auto& [id, m] : all.items()) {
            const int num = static_cast<int>(m["num"].num());
            const std::string ns = m["isNonstandard"].str();
            if (num < kExpansionFirstMoveNumber || num > 919 || m["isZ"].is_object() || m["isZ"].is_string() || m["isMax"].is_bool() ||
                m["isMax"].is_string() || ns == "CAP" || ns == "LGPE" || ns == "Custom" || m["realMove"].is_string()) continue;
            wanted.push_back({num, &m});
        }
        std::sort(wanted.begin(), wanted.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        // Movimientos de Gen V por bandera de forma, para elegir animaciones parecidas.
        static const char* const kShapeFlags[] = {"bite", "punch", "slicing", "sound", "pulse", "bullet", "wind"};
        std::map<std::string, std::set<int>> by_shape;
        for (const auto& [id, old] : all.items()) {
            const int n = static_cast<int>(old["num"].num());
            if (n < 1 || n >= kExpansionFirstMoveNumber || old["isZ"].is_string() || old["isMax"].is_bool()) continue;
            for (const char* flag : kShapeFlags)
                if (old["flags"][flag].num() > 0) by_shape[flag].insert(n);
        }
        wanted.erase(std::unique(wanted.begin(), wanted.end(), [](const auto& a, const auto& b) { return a.first == b.first; }), wanted.end());
        for (const auto& [num, m] : wanted) {
            const auto index = static_cast<std::size_t>(expansion_move_index(num));
            while (moves.files.size() <= index) moves.files.push_back(filler);
            while (anims.files.size() <= index) anims.files.push_back(anims.files.at(kTackle));
            int type = type_index((*m)["type"].str());
            if (type == 17) type = sources.fairy ? kGen5FairyType : 0;
            if (type < 0) type = 0;
            moves.files.at(index) = gen5_move_data(*m, moves, type);
            std::set<int> preferred;
            for (const char* flag : kShapeFlags)
                if ((*m)["flags"][flag].num() > 0) preferred.insert(by_shape[flag].begin(), by_shape[flag].end());
            const auto donor = animation_donor(moves, anims, type, moves.files.at(index)[2], moves.files.at(index)[3], preferred);
            if (!donor) {
                error = "No se encontró una animación de una fase para el movimiento " + std::to_string(num) + ".";
                return false;
            }
            anims.files.at(index) = anims.files.at(donor);
            if (!preferred.empty())
                out.warnings.push_back("animación " + std::to_string(num) + " ← " + std::to_string(donor) +
                                       (preferred.count(static_cast<int>(donor)) ? " (misma forma)" : " (sin donante de su forma)"));
            // Textos: nombre (hasta 16 caracteres), en mayúsculas, descripción y los tres «¡X ha usado …!».
            std::string name = names_es.count(num) ? names_es[num] : (*m)["name"].str();
            if (utf8_length(name) > 16) name = utf8_prefix(name, 16);
            const auto chars = to_gen5_chars(name);
            while (move_names.size() <= index) move_names.push_back(to_gen5_chars("-"));
            while (move_upper.size() <= index) move_upper.push_back(to_gen5_chars("-"));
            while (move_desc.size() <= index) move_desc.push_back(to_gen5_chars("-"));
            while (move_used.size() < (index + 1) * 3) move_used.push_back(to_gen5_chars("-"));
            move_names.at(index) = chars;
            move_upper.at(index) = to_gen5_chars(upper_es(name));
            move_desc.at(index) = to_gen5_chars(wrap_text(descriptions.count(num) ? descriptions[num].second : std::string(), 22));
            for (std::size_t v = 0; v < 3; ++v) {
                auto line = move_used.at(34 * 3 + v);
                const TextChars plain(chars.begin(), chars.end() - 1);
                const auto at = std::search(line.begin(), line.end(), body_slam.begin(), body_slam.end());
                if (at != line.end()) {
                    const auto offset = at - line.begin();
                    line.erase(line.begin() + offset, line.begin() + offset + static_cast<std::ptrdiff_t>(body_slam.size()));
                    line.insert(line.begin() + offset, plain.begin(), plain.end());
                }
                move_used.at(index * 3 + v) = line;
            }
            ++out.moves_added;
            out.last_move = static_cast<int>(index);
        }
        text.files.at(kMoveNames) = encode_gen5_raw(move_names, text.files.at(kMoveNames));
        text.files.at(kMoveNamesUpper) = encode_gen5_raw(move_upper, text.files.at(kMoveNamesUpper));
        text.files.at(kMoveDescriptions) = encode_gen5_raw(move_desc, text.files.at(kMoveDescriptions));
        text.files.at(kMoveUsed) = encode_gen5_raw(move_used, text.files.at(kMoveUsed));
    }
    // --- Nombres y descripciones de las habilidades modernas (archivos 374, 375 y 396 de a/0/0/2) ---
    if (sources.real_abilities) {
        std::map<int, std::string> ability_es;
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "ability_names.csv")))
            if (r.size() >= 3 && r[1] == "7") ability_es[to_int(r[0])] = r[2];
        std::map<int, std::pair<int, std::string>> ability_text;
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "ability_flavor_text.csv")))
            if (r.size() >= 4 && r[2] == "7" && to_int(r[1]) >= ability_text[to_int(r[0])].first) ability_text[to_int(r[0])] = {to_int(r[1]), r[3]};
        auto names_bank = decode_gen5_raw(text.files.at(374));
        auto short_bank = decode_gen5_raw(text.files.at(375));
        auto info_bank = decode_gen5_raw(text.files.at(396));
        for (int id = kGen5Abilities + 1; id <= ability_limit; ++id) {
            if ((id > 255 && !own_wide_ability(id)) || !ability_es.count(id)) continue;
            const auto i = static_cast<std::size_t>(id);
            while (names_bank.size() <= i) names_bank.push_back(to_gen5_chars("-"));
            while (short_bank.size() <= i) short_bank.push_back(to_gen5_chars("-"));
            while (info_bank.size() <= i) info_bank.push_back(to_gen5_chars("-"));
            std::string name = ability_es[id];
            if (!own_wide_ability(id) && utf8_length(name) > 14) name = utf8_prefix(name, 14);
            names_bank.at(i) = to_gen5_chars(name);
            // BUG-05: con nombre pero sin texto en español, la corta salía «-» y la informativa solo «Nombre: ».
            std::string desc = ability_text.count(id) ? ability_text[id].second : std::string();
            if (desc.find_first_not_of(" \t\r\n\f") == std::string::npos) desc.clear();
            const auto texts = ability_texts(id, name, desc);
            if (texts.missing) out.warnings.push_back("habilidad " + std::to_string(id) + " (" + name + "): sin descripción en español");
            short_bank.at(i) = to_gen5_chars(texts.short_text);
            info_bank.at(i) = to_gen5_chars(texts.info_text);
        }
        text.files.at(374) = encode_gen5_raw(names_bank, text.files.at(374));
        text.files.at(375) = encode_gen5_raw(short_bank, text.files.at(375));
        text.files.at(396) = encode_gen5_raw(info_bank, text.files.at(396));
    }
    fit_descriptions(text.files);
    // Gen IX: el granizo pasa a ser nieve (el runtime, capacidad 35, quita el daño y sube la Defensa de los de tipo
    // Hielo). Los textos de combate solo cambian si coinciden con los originales en español.
    for (const std::size_t file : {std::size_t{17}, std::size_t{19}}) {
        auto bank = decode_gen5_raw(text.files.at(file));
        bool changed = false;
        static const std::pair<std::size_t, std::pair<const char*, const char*>> kSnow[] = {
            {87, {"¡Ha empezado a granizar!", "¡Ha empezado a nevar!"}},
            {92, {"¡Ha dejado de granizar!", "¡Ha dejado de nevar!"}},
            {96, {"¡El granizo cae con violencia!", "Sigue nevando."}}};
        for (const auto& [i, texts] : kSnow)
            if (i < bank.size() && plain_name(bank[i]) == plain_name(to_gen5_chars(texts.first))) {
                bank[i] = to_gen5_chars(texts.second);
                changed = true;
            }
        // Campos de Gen IX: textos al formarse en los índices 1000–1003 (el runtime, capacidad 50, los usa).
        static const char* const kTerrainTexts[] = {
            "¡Se ha formado un campo\nde electricidad!", "¡El terreno de combate\nse ha cubierto de hierba!",
            "¡Una niebla ha envuelto\nel terreno de combate!", "¡El terreno de combate\nse ha vuelto muy extraño!"};
        if (bank.size() <= 1000) {
            while (bank.size() < 1000) bank.push_back(to_gen5_chars("-"));
            for (const char* t : kTerrainTexts) bank.push_back(to_gen5_chars(t));
            changed = true;
        } else {
            out.warnings.push_back("campos: el banco de textos " + std::to_string(file) + " ya pasa de 1000 entradas");
        }
        if (changed) text.files.at(file) = encode_gen5_raw(bank, text.files.at(file));
    }
    RomPatch patch(rom);
    bool moves_changed = add_moves;
    if (add_moves) {
        if (!patch.replace_file(*rom.file_id("a/0/6/5"), anims.build(), error)) return false;
    }
    // Completa huecos de habilidad oculta de especies originales para el Parche Habilidad.
    {
        int filled = 0;
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "pokemon_abilities.csv"))) {
            if (r.size() < 4 || r[2] != "1") continue;
            const int national = to_int(r[0]), ability = to_int(r[1]);
            if (national < 1 || national > 649 || ability < 1 || ability > ability_limit || (ability > 255 && !own_wide_ability(ability))) continue;
            auto& p = personal.files.at(static_cast<std::size_t>(national));
            if (p.size() < kPersonalSize || personal_ability(p, 2, wide_abilities) != 0) continue;
            set_personal_ability(p, 2, ability, wide_abilities);
            ++filled;
        }
        out.warnings.push_back("habilidades ocultas modernas en " + std::to_string(filled) + " especies originales que no tenían");
    }
    Narc btlv;  // a/0/1/1: paleta de los botones Hada y botón MEGA
    const bool btlv_loaded = load("a/0/1/1", btlv);
    bool btlv_changed = false;
    if (sources.fairy) {
        // Especies originales que pasaron a Hada en Gen VI: sus tipos actuales (PokeAPI). Los demás cambios de
        // tipo posteriores no se tocan.
        std::map<int, std::array<int, 2>> modern;
        for (const auto& r : read_csv(read_file_text(sources.pokeapi_csv / "pokemon_types.csv")))
            if (r.size() >= 3 && to_int(r[0]) >= 1 && to_int(r[0]) <= 649 && (r[2] == "1" || r[2] == "2"))
                modern.emplace(to_int(r[0]), std::array<int, 2>{-1, -1}).first->second[static_cast<std::size_t>(to_int(r[2]) - 1)] = to_int(r[1]) - 1;
        int retyped = 0;
        for (const auto& [national, types] : modern) {
            if (types[0] != 17 && types[1] != 17) continue;
            auto& p = personal.files.at(static_cast<std::size_t>(national));
            if (p.size() < kPersonalSize) continue;
            const auto engine = [](int t) { return t == 17 ? kGen5FairyType : t; };
            p[6] = static_cast<std::uint8_t>(engine(types[0]));
            p[7] = static_cast<std::uint8_t>(types[1] >= 0 ? engine(types[1]) : engine(types[0]));
            ++retyped;
        }
        out.warnings.push_back("tipo Hada: " + std::to_string(retyped) + " especies originales actualizadas a sus tipos de Gen VI");
        // Icono del tipo Hada: el juego lo busca en el archivo 0x22 + 18 = 52 del archivo común de menús (a/0/8/2),
        // un icono de 32x16 que no usa nada en B2/W2, con la paleta 1 de los iconos de tipo (archivo 33).
        const std::string idx = sources.ui.empty() ? std::string() : read_file_text(sources.ui / "hada.idx");
        const std::string pal = sources.ui.empty() ? std::string() : read_file_text(sources.ui / "hada.pal");
        Narc menu;
        if (idx.size() == 512 && pal.size() == 2 && load("a/0/8/2", menu) && menu.files.size() > 52) {
            Bytes icon = menu.files.at(34);  // mismo formato que el icono de Normal
            if (icon.size() == 0x30 + 256) {
                std::fill(icon.begin() + 0x30, icon.end(), 0);
                for (std::size_t y = 0; y < 16; ++y)
                    for (std::size_t x = 0; x < 32; ++x) {
                        const std::size_t at = 0x30 + ((y / 8) * 4 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2;
                        const auto v = static_cast<std::uint8_t>(idx[y * 32 + x] & 15);
                        icon[at] = static_cast<std::uint8_t>(x % 2 ? (icon[at] & 0x0F) | v << 4 : (icon[at] & 0xF0) | v);
                    }
                menu.files.at(52) = icon;
                auto& palettes = menu.files.at(33);
                if (palettes.size() >= 0x28 + 64) {
                    palettes[0x28 + 32 + 13 * 2] = static_cast<std::uint8_t>(pal[0]);
                    palettes[0x28 + 32 + 13 * 2 + 1] = static_cast<std::uint8_t>(pal[1]);
                }
                if (!patch.replace_file(*rom.file_id("a/0/8/2"), menu.build(), error)) return false;
            }
        } else {
            out.warnings.push_back("tipo Hada: sin icono (falta hada.idx; ejecuta tools/pokemon-icono-hada.ps1)");
        }
        // Color de los botones de movimiento de tipo Hada en combate: una paleta nueva al final de a/0/1/1
        // (las de los tipos son las 464–480), copia de la de Psíquico con el degradado rosa claro de Hada de los
        // juegos posteriores. El gancho MoveTilePalette de gen5 la usa (GEN5_FAIRY_TILE_PALETTE).
        if (btlv_loaded && btlv.files.size() > 469 && btlv.files.at(469).size() >= 0x28 + 32) {
            Bytes fairy_palette = btlv.files.at(469);
            const int gradient[6][3] = {{248, 160, 224}, {232, 144, 208}, {208, 120, 184}, {184, 100, 160}, {152, 80, 132}, {124, 64, 108}};
            for (std::size_t k = 0; k < 6; ++k)
                put16(fairy_palette, 0x28 + (8 + k) * 2,
                      static_cast<std::uint32_t>(gradient[k][0] >> 3 | (gradient[k][1] >> 3) << 5 | (gradient[k][2] >> 3) << 10));
            out.fairy_tile_palette = static_cast<int>(btlv.files.size());
            btlv.files.push_back(fairy_palette);
            btlv_changed = true;
        }
        // Movimientos que pasaron a Hada: Beso Dulce (186), Encanto (204) y Luz Lunar (236). Byte 0 = tipo.
        // Requiere el gancho MoveTilePalette de gen5 (la paleta de los botones de movimiento tiene 17 entradas).
        if (add_moves || load("a/0/2/1", moves)) {
            for (int move : {186, 204, 236})
                if (static_cast<std::size_t>(move) < moves.files.size() && !moves.files.at(static_cast<std::size_t>(move)).empty())
                    moves.files.at(static_cast<std::size_t>(move))[0] = static_cast<std::uint8_t>(kGen5FairyType);
            moves_changed = true;
        }
    }
    // --- Botón «MEGA» de la pantalla de movimientos ---
    // La pantalla de movimientos muestra el bloque derecho del mapa de botones (BG 4 de a/0/1/1): en los
    // combates triples, el botón MOVER abajo a la izquierda (mapa 362, filas 18–23, columnas 32–41). Para
    // individuales y dobles se generan copias de los mapas 361, 364, 369 y 370 con ese botón, paleta azul y la
    // palabra MEGA en 12 casillas nuevas del archivo de casillas 358. Gen5 elige estos mapas cuando el Pokémon
    // puede megaevolucionar y colorea el botón al activarlo (cabecera de G5IT, bytes 10–11).
    if (!out.megas.empty() && btlv_loaded && btlv.files.size() > 370) {
        constexpr std::size_t kChars = 358, kTripleMap = 362, kFirstTile = 1012;
        constexpr int kOffPalette = 4;
        const int maps[4] = {361, 364, 369, 370};
        Bytes& chars = btlv.files.at(kChars);
        const auto rahc = std::search(chars.begin(), chars.end(), std::begin("RAHC"), std::end("RAHC") - 1) - chars.begin();
        const auto screen_at = [](const Bytes& file) {
            const auto nrcs = std::search(file.begin(), file.end(), std::begin("NRCS"), std::end("NRCS") - 1) - file.begin();
            return static_cast<std::size_t>(nrcs) + 0x14;
        };
        const Bytes& triple = btlv.files.at(kTripleMap);
        const std::size_t tiles = static_cast<std::size_t>(rahc) + 8 + u32(chars, static_cast<std::size_t>(rahc) + 0x1C);
        const auto entry = [&](const Bytes& map, std::size_t row, std::size_t col) {  // bloque 1 de un mapa de 512×512
            return u16(map, screen_at(map) + (1024 + row * 32 + col) * 2);
        };
        const bool free_tiles = tiles + 1024 * 32 <= chars.size() &&
            std::all_of(chars.begin() + static_cast<std::ptrdiff_t>(tiles + kFirstTile * 32), chars.begin() + static_cast<std::ptrdiff_t>(tiles + 1024 * 32),
                        [](auto b) { return b == 0; });
        if (rahc < static_cast<std::ptrdiff_t>(chars.size()) && free_tiles && entry(triple, 20, 2) != 0) {
            // Etiqueta: las casillas de MOVER (filas 20–21, columnas 2–7 del botón) sin letras, con MEGA encima.
            auto pixel = [&](std::size_t tile, std::size_t x, std::size_t y) -> std::uint8_t& {
                return chars.at(tiles + tile * 32 + y * 4 + x / 2);
            };
            std::uint8_t label[16][48];
            for (std::size_t ty = 0; ty < 2; ++ty)
                for (std::size_t tx = 0; tx < 6; ++tx) {
                    const auto e = entry(triple, 20 + ty, 2 + tx);
                    const auto tile = static_cast<std::size_t>(e & 0x3FF);
                    const bool flip = e & 0x400;
                    for (std::size_t y = 0; y < 8; ++y)
                        for (std::size_t x = 0; x < 8; ++x) {
                            const auto sx = flip ? 7 - x : x;
                            const auto b = pixel(tile, sx, y);
                            label[ty * 8 + y][tx * 8 + x] = static_cast<std::uint8_t>(sx & 1 ? b >> 4 : b & 15);
                        }
                }
            for (std::size_t y = 1; y < 15; ++y)
                for (std::size_t x = 0; x < 48; ++x) label[y][x] = 1;
            static const char* glyphs[4][8] = {
                {"FFE.EFF", "FFFEFFF", "FFFFFFF", "FFEFEFF", "FF.E.FF", "FF...FF", "FF...FF", "FF...FF"},  // M
                {"FFFFFF", "FFFFFF", "FF....", "FFFFF.", "FFFFF.", "FF....", "FFFFFF", "FFFFFF"},       // E
                {".EFFE.", "EFFFFE", "FF..E.", "FF.FFF", "FF..FF", "FF..FF", "EFFFFE", ".EFFE."},       // G
                {"..FF..", ".EFFE.", ".FFFF.", "EF..FE", "FF..FF", "FFFFFF", "FF..FF", "FF..FF"}};     // A
            std::size_t x0 = 8;
            for (const auto& glyph : glyphs) {
                const std::size_t width = std::strlen(glyph[0]);
                for (std::size_t y = 0; y < 8; ++y)
                    for (std::size_t x = 0; x < width; ++x)
                        if (glyph[y][x] != '.') label[4 + y][x0 + x] = static_cast<std::uint8_t>(glyph[y][x] == 'F' ? 15 : 14);
                x0 += width + 2;
            }
            for (std::size_t ty = 0; ty < 2; ++ty)
                for (std::size_t tx = 0; tx < 6; ++tx)
                    for (std::size_t y = 0; y < 8; ++y)
                        for (std::size_t x = 0; x < 8; x += 2)
                            pixel(kFirstTile + ty * 6 + tx, x, y) =
                                static_cast<std::uint8_t>(label[ty * 8 + y][tx * 8 + x] | label[ty * 8 + y][tx * 8 + x + 1] << 4);
            out.mega_button_maps = static_cast<int>(btlv.files.size());
            for (int m : maps) {
                Bytes map = btlv.files.at(static_cast<std::size_t>(m));
                for (std::size_t row = 18; row < 24; ++row)
                    for (std::size_t col = 0; col < 10; ++col) {
                        std::uint32_t e = entry(triple, row, col);
                        if (!e) continue;
                        if (row >= 20 && row < 22 && col >= 2 && col < 8)
                            e = static_cast<std::uint32_t>(kFirstTile + (row - 20) * 6 + (col - 2));
                        e = (e & 0x0FFF) | static_cast<std::uint32_t>(kOffPalette) << 12;
                        put16(map, screen_at(map) + (1024 + row * 32 + col) * 2, e);
                    }
                btlv.files.push_back(map);
            }
            btlv_changed = true;
        } else {
            out.warnings.push_back("botón MEGA: el archivo de casillas o el mapa triple no son los esperados; sin botón");
        }
    }
    if (btlv_changed && !patch.replace_file(*rom.file_id("a/0/1/1"), btlv.build(), error)) return false;
    if (moves_changed && !patch.replace_file(*rom.file_id("a/0/2/1"), moves.build(), error)) return false;
    if (!sources.pokeapi_csv.empty() && std::filesystem::exists(sources.pokeapi_csv / "item_names.csv") &&
        !add_items(rom, sources, personal, text, patch, out, error))
        return false;
    for (std::size_t q = 0; q + 3 <= sources.qa_form_ability.size(); q += 3) {
        // Solo QA: las tres habilidades de la fila de una forma (especie, forma, habilidad ≤ 255). Forma 0 = la fila
        // de la especie; las demás, la fila formFile + forma − 1.
        const int species = sources.qa_form_ability[q], form = sources.qa_form_ability[q + 1];
        const auto& row = personal.files.at(static_cast<std::size_t>(species));
        const int file = row.size() >= 0x1E ? u16(row, 0x1C) : 0;
        const auto target = static_cast<std::size_t>(form == 0 ? species : file + form - 1);
        if ((form > 0 && file == 0) || form < 0 || target >= personal.files.size()) { error = "Forma de QA no válida."; return false; }
        for (std::size_t k = 0; k < 3; ++k) personal.files.at(target)[24 + k] = static_cast<std::uint8_t>(sources.qa_form_ability[q + 2]);
        out.warnings.push_back("QA: habilidades de la fila " + std::to_string(target) + " = " + std::to_string(sources.qa_form_ability[q + 2]));
    }
    if (sources.qa_wild.size() == 3) {
        // Solo QA: todas las casillas de hierba (las 12 primeras de cada estación) con una especie y forma a un
        // nivel; la fila de esa forma con ratio de captura 255.
        const int species = sources.qa_wild[0] > 649 ? expansion_index(sources.qa_wild[0]) : sources.qa_wild[0];
        const int form = sources.qa_wild[1], level = sources.qa_wild[2];
        Narc wild;
        if (!load("a/1/2/7", wild)) { error = "Sin encuentros."; return false; }
        for (auto& f : wild.files)
            for (std::size_t season = 0; season + 232 <= f.size(); season += 232)
                for (std::size_t s = 0; s < 12; ++s) {
                    const std::size_t at = season + 8 + s * 4;
                    if (!(u16(f, at) & 0x7FF)) continue;
                    put16(f, at, static_cast<std::uint32_t>(species | form << 11));
                    f[at + 2] = f[at + 3] = static_cast<std::uint8_t>(level);
                }
        auto& row = personal.files.at(static_cast<std::size_t>(species));
        const auto target = static_cast<std::size_t>(form ? u16(row, kPersonalFormFile) + form - 1 : species);
        personal.files.at(target)[8] = 255;
        if (!patch.replace_file(*rom.file_id("a/1/2/7"), wild.build(), error)) return false;
    }
    if (sources.qa_rival.size() == 3 || sources.qa_rival.size() == 4) {
        // Solo QA: el primer combate del rival (entrenadores 0xA1–0xA3) con un Pokémon, su objeto y un movimiento.
        Narc trainers, mons;
        if (!load("a/0/9/1", trainers) || !load("a/0/9/2", mons) || trainers.files.size() <= 0xA3) { error = "Sin entrenadores."; return false; }
        const int species = sources.qa_rival[0] > 649 ? expansion_index(sources.qa_rival[0]) : sources.qa_rival[0];
        for (std::size_t t = 0xA1; t <= 0xA3; ++t) {
            auto& tr = trainers.files.at(t);
            auto& team = mons.files.at(t);
            if (tr.size() < 4 || team.size() < 8) continue;
            Bytes mon(team.begin(), team.begin() + 8);
            put16(mon, 4, static_cast<std::uint32_t>(species));
            put16(mon, 6, static_cast<std::uint32_t>(sources.qa_rival.size() == 4 ? sources.qa_rival[3] : 0));  // forma
            mon.resize(20, 0);
            put16(mon, 8, static_cast<std::uint32_t>(sources.qa_rival[1]));
            put16(mon, 10, static_cast<std::uint32_t>(expansion_move_index(sources.qa_rival[2])));
            tr[0] = static_cast<std::uint8_t>(tr[0] | 3);
            tr[3] = 1;
            team = mon;
        }
        if (!patch.replace_file(*rom.file_id("a/0/9/1"), trainers.build(), error) ||
            !patch.replace_file(*rom.file_id("a/0/9/2"), mons.build(), error))
            return false;
    }
    if ((sources.qa_starter >= first && sources.qa_starter <= last) || (sources.qa_starter >= 1 && sources.qa_starter <= 649)) {
        // Solo QA: los tres iniciales del script 854 pasan a ser la especie indicada.
        constexpr int offsets[] = {0x58B, 0x590, 0x595, 0x7D0, 0xB6F, 0xEB0, 0x106F, 0x5C0, 0x5C5, 0x5CA, 0x7EE,
                                   0xB33, 0xECE, 0x108D, 0x5E2, 0x5E7, 0x5EC, 0x7F9, 0xB51, 0xED9, 0x1098};
        Narc scripts;
        if (!load("a/0/5/6", scripts) || scripts.files.size() <= 854) { error = "Sin scripts."; return false; }
        for (int at : offsets) put16(scripts.files.at(854), static_cast<std::size_t>(at), static_cast<std::uint32_t>(sources.qa_starter > 649 ? expansion_index(sources.qa_starter) : sources.qa_starter));
        if (!patch.replace_file(*rom.file_id("a/0/5/6"), scripts.build(), error)) return false;
        // Una especie original de QA aprende solo los movimientos pedidos, al nivel 1 y en ese orden.
        if (sources.qa_starter <= 649 && !sources.qa_moves.empty()) {
            Bytes l;
            for (int n : sources.qa_moves) {
                const int move = expansion_move_index(n);
                l.insert(l.end(), {static_cast<std::uint8_t>(move), static_cast<std::uint8_t>(move >> 8), 1, 0});
            }
            l.insert(l.end(), {0xFF, 0xFF, 0xFF, 0xFF});
            learn.files.at(static_cast<std::size_t>(sources.qa_starter)) = l;
        }
    }
    if (!materialize_shared_forms(personal, learn, evo, count, error)) return false;
    for (const auto& [path, n] : {std::pair{"a/0/1/6", &personal}, {"a/0/1/8", &learn}, {"a/0/1/9", &evo},
                                  {"a/0/0/4", &gfx}, {"a/0/0/2", &text}, {"a/0/0/7", &icons}})
        if (!patch.replace_file(*rom.file_id(path), n->build(), error)) return false;
    out.patch = patch.serialize();
    return true;
}

// Escribe un sprite G5SP en los 20 archivos de la especie del hueco `slot` (que ya tienen una copia de un
// sprite completo): dibujos de una celda, sprite animado con la estructura de una parte y paletas.
bool pack_g5sp_sprite(Narc& gfx, std::size_t slot, const Bytes& g5sp, std::string& error) {
    if (g5sp.size() != 8 + 64 + 2 * 9216 || std::string(g5sp.begin(), g5sp.begin() + 4) != "G5SP") { error = "G5SP no válido"; return false; }
    const auto at = [&](std::size_t k) -> Bytes& { return gfx.files.at(slot * 20 + k); };
    const auto pixel = [&](std::size_t image, std::size_t y, std::size_t x) { return g5sp[8 + 64 + image * 9216 + y * 96 + x] & 15; };
    const auto single_cell = [&](std::size_t file, std::size_t image) {
        Bytes chars = lz_decompress(at(file));
        if (chars.size() != 0x30 + 4608) return false;
        // The PC and summary use four consecutive OBJ blocks (64×64,
        // 32×64, 64×32, 32×32), each with its own tile stride.
        struct Cell { std::size_t left, top, width, height; };
        constexpr Cell cells[] = {{0, 0, 8, 8}, {8, 0, 4, 8}, {0, 8, 8, 4}, {8, 8, 4, 4}};
        std::size_t offset = 0x30;
        for (const auto& cell : cells)
            for (std::size_t ty = cell.top; ty < cell.top + cell.height; ++ty)
                for (std::size_t tx = cell.left; tx < cell.left + cell.width; ++tx)
                    for (std::size_t y = 0; y < 8; ++y)
                        for (std::size_t x = 0; x < 8; x += 2)
                            chars[offset++] = static_cast<std::uint8_t>(pixel(image, ty * 8 + y, tx * 8 + x) |
                                                                      pixel(image, ty * 8 + y, tx * 8 + x + 1) << 4);
        at(file) = lz_compress(chars);
        return true;
    };
    if (!single_cell(0, 0) || !single_cell(9, 1)) { error = "dibujo de una celda inesperado"; return false; }
    at(1).clear();
    at(10).clear();
    for (std::size_t k = 2; k <= 8; ++k) {
        at(k) = gfx.files.at(kStructureDonor * 20 + k);
        at(9 + k) = gfx.files.at(kStructureDonor * 20 + k);  // la espalda usa también la estructura del frente
    }
    const auto animated = [&](std::size_t chars_file, std::size_t cells_file, std::size_t geometry_file,
                              std::size_t image, std::size_t lift) {
        Bytes chars = lz_decompress(at(chars_file));
        if (chars.size() < 0x30 + 16384 || u32(chars, 0x24) != 1) return false;
        int left = 96, top = 96, right = 0, bottom = 0;
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 96; ++x)
                if (pixel(image, y, x)) {
                    left = std::min(left, x);
                    top = std::min(top, y);
                    right = std::max(right, x + 1);
                    bottom = std::max(bottom, y + 1);
                }
        if (left >= right || top >= bottom) return false;
        const int shift = static_cast<int>(std::min(static_cast<std::size_t>(top), lift));
        std::fill(chars.begin() + 0x30, chars.begin() + 0x30 + 16384, 0);
        for (int y = 0; y + shift < 96; ++y)
            for (std::size_t x = 0; x < 96; x += 2)
                chars[0x30 + y * 128 + x / 2] = static_cast<std::uint8_t>(pixel(image, y + shift, x) | pixel(image, y + shift, x + 1) << 4);
        at(chars_file) = lz_compress(chars);

        // MCSS dibuja los rectángulos del .bin, independientes de los OAM de RECN.
        // Conserva el origen y la animación del donante, y cubre toda la silueta en la nueva hoja.
        auto& geometry = at(geometry_file);
        if (geometry.size() < 64 || u32(geometry, 0) != 1) return false;
        constexpr int position_unit = 256;
        constexpr int texel_unit = 4096;
        top -= shift;
        bottom -= shift;
        const int quad_left = left & ~7, quad_top = top & ~7;
        const int quad_right = (right + 7) & ~7, quad_bottom = (bottom + 7) & ~7;
        const int origin_x = static_cast<std::int32_t>(u32(geometry, 12)) / position_unit -
                             static_cast<int>(u32(geometry, 28)) / texel_unit;
        int origin_y = static_cast<std::int32_t>(u32(geometry, 16)) / position_unit +
                       static_cast<int>(u32(geometry, 32)) / texel_unit;
        // De frente, el origen del donante es la línea del suelo: si la silueta baja de ella (sprites altos
        // como Zygarde), se hundía bajo la plataforma en las animaciones. El suelo pasa a su pixel más bajo.
        if (lift == 0) origin_y = std::max(origin_y, bottom);
        put16(geometry, 4, static_cast<std::uint32_t>(right - left));
        put16(geometry, 6, static_cast<std::uint32_t>(bottom - top));
        put16(geometry, 8, static_cast<std::uint32_t>(origin_x + (left + right) / 2));
        put16(geometry, 10, static_cast<std::uint32_t>((top + bottom) / 2 - origin_y));
        put32(geometry, 12, static_cast<std::uint32_t>((origin_x + quad_left) * position_unit));
        put32(geometry, 16, static_cast<std::uint32_t>((origin_y - quad_top) * position_unit));
        put32(geometry, 20, static_cast<std::uint32_t>((quad_right - quad_left) * texel_unit));
        put32(geometry, 24, static_cast<std::uint32_t>((quad_bottom - quad_top) * texel_unit));
        put32(geometry, 28, static_cast<std::uint32_t>(quad_left * texel_unit));
        put32(geometry, 32, static_cast<std::uint32_t>(quad_top * texel_unit));
        std::fill(geometry.begin() + 36, geometry.begin() + 60, 0);

        const Bytes cells = at(cells_file);
        if (cells.size() < 0x30 || std::string(cells.begin(), cells.begin() + 4) != "RECN" || (u16(cells, 0x1A) & 1)) return false;
        const std::size_t count = u16(cells, 0x18), table = 0x18 + u32(cells, 0x1C), section_end = 0x10 + u32(cells, 0x14);
        Bytes section(cells.begin() + 0x10, cells.begin() + static_cast<std::ptrdiff_t>(table));
        // Celda 0: 64x64, 32x64, 64x32 y 32x32 que cubren los 96x96 desde la esquina de la hoja.
        const std::uint16_t oams[4][3] = {{0x03D0, 0xC1D0, 0}, {0x83D0, 0xC010, 8}, {0x4310, 0xC1D0, 256}, {0x0310, 0x8010, 264}};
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
        at(cells_file) = rebuilt;
        return true;
    };
    if (!animated(2, 4, 8, 0, 0) || !animated(11, 13, 17, 1, 40)) { error = "sprite animado inesperado"; return false; }
    at(3).clear();
    at(12).clear();
    for (std::size_t p = 0; p < 2; ++p) {
        auto& palette = at(18 + p);
        if (palette.size() < 32) { error = "paleta inesperada"; return false; }
        std::copy(g5sp.begin() + static_cast<std::ptrdiff_t>(8 + p * 32), g5sp.begin() + static_cast<std::ptrdiff_t>(8 + p * 32 + 32), palette.end() - 32);
    }
    return true;
}

int fairy_tile_palette_file(const NdsRom& rom) {
    constexpr std::size_t kPsychic = 469, kFirstNew = 481, kGradientFrom = 0x28 + 8 * 2, kGradientTo = 0x28 + 14 * 2;
    Narc btlv;
    Bytes raw;
    const auto id = rom.file_id("a/0/1/1");
    if (!id || !rom.read_file(*id, raw) || !btlv.parse(raw) || btlv.files.size() <= kFirstNew) return 1;
    const auto& psychic = btlv.files[kPsychic];
    if (psychic.size() < kGradientTo || std::memcmp(psychic.data(), "RLCN", 4) != 0) return 1;
    for (std::size_t k = btlv.files.size(); k-- > kFirstNew;) {
        const auto& f = btlv.files[k];
        if (f.size() != psychic.size() ||
            !std::equal(f.begin(), f.begin() + kGradientFrom, psychic.begin()) ||
            !std::equal(f.begin() + kGradientTo, f.end(), psychic.begin() + kGradientTo) ||
            std::equal(f.begin() + kGradientFrom, f.begin() + kGradientTo, psychic.begin() + kGradientFrom))
            continue;
        return static_cast<int>(k);
    }
    return 1;
}

std::vector<int> story_item_collisions(const Bytes& items_table) {
    std::vector<int> out;
    if (items_table.size() < kItemTableHeader || std::memcmp(items_table.data(), "G5IT", 4) != 0) return out;
    for (const auto& [story, stone] : kStoryItemStones) {
        (void)stone;
        const auto row = kItemTableHeader + static_cast<std::size_t>(story) * kItemTableEntry;
        if (row < items_table.size() && (items_table[row] == kMegaStoneKind || items_table[row] == kMemoryKind))
            out.push_back(story);
    }
    return out;
}

std::string story_item_collision_message(const Bytes& items_table) {
    static const std::map<int, const char*> names{{442, "Mapa"}, {453, "Pluma Lunar"}, {458, "Piedra Magma"},
        {465, "Cámara Lucha"}, {471, "Zahorí"}, {504, "Caramelo Furia"}, {437, "Bloc amigos"}};
    const auto ids = story_item_collisions(items_table);
    if (ids.empty()) return {};
    std::string list;
    for (const int id : ids) list += (list.empty() ? "" : ", ") + std::string(names.at(id));
    return "Este paquete de expansión es anterior a Gen5 139b: usa los números de objetos de la historia (" + list +
           ") para megapiedras y, por ejemplo, la niña entregaría la Floettita en lugar del Mapa. Instala o actualiza "
           "la expansión desde el launcher.";
}

bool relocate_story_item_stones(const NdsRom& installed, const NdsRom& original, const Bytes& current_items,
                                Bytes& patch, Bytes& items, std::string& error) {
    if (current_items.size() != kItemTableHeader + kItemTableEntry * kItemTableCount ||
        std::memcmp(current_items.data(), "G5IT", 4) != 0 || current_items[4] < 3 ||
        installed.game_code() != original.game_code()) {
        error = "Hace falta el paquete G5IT de la misma edición.";
        return false;
    }
    const auto load = [](const NdsRom& rom, const char* path, Narc& narc) {
        Bytes raw;
        const auto id = rom.file_id(path);
        return id && rom.read_file(*id, raw) && narc.parse(raw);
    };
    Narc data, base_data, text, base_text, battle, base_battle, shops, art;
    if (!load(installed, "a/0/2/4", data) || !load(original, "a/0/2/4", base_data) ||
        !load(installed, "a/0/0/2", text) || !load(original, "a/0/0/2", base_text) ||
        !load(installed, "a/2/2/8", battle) || !load(original, "a/2/2/8", base_battle) ||
        !load(installed, "a/2/8/2", shops) || !load(installed, "a/0/2/5", art) ||
        data.files.size() <= kLastNativeItem || base_data.files.size() <= kLastNativeItem ||
        text.files.size() <= kItemPlurals || base_text.files.size() <= kItemPlurals || battle.files.size() != 1 ||
        base_battle.files.size() != 1 || battle.files.front().size() <= kLastNativeItem ||
        base_battle.files.front().size() <= kLastNativeItem) {
        error = "Faltan los datos, textos o bolsillos de objetos de la ROM o del paquete.";
        return false;
    }
    items = current_items;
    const std::array banks{kItemDescriptions, kItemNames, kItemPlurals};
    using Messages = decltype(decode_gen5_raw(Bytes{}));
    std::array<Messages, 3> labels, base_labels;
    for (std::size_t i = 0; i < banks.size(); ++i) {
        labels[i] = decode_gen5_raw(text.files[banks[i]]);
        base_labels[i] = decode_gen5_raw(base_text.files[banks[i]]);
        if (labels[i].size() <= kLastNativeItem || base_labels[i].size() <= kLastNativeItem) {
            error = "Faltan los textos de objetos.";
            return false;
        }
    }
    auto& pockets = battle.files.front();
    const auto& base_pockets = base_battle.files.front();
    Bytes* icon_map = nullptr;
    if (!art.files.empty() && art.files.back().size() >= 8 && std::memcmp(art.files.back().data(), "G5IO\x01\0", 6) == 0)
        icon_map = &art.files.back();
    int moved = 0;
    for (const auto& [story, stone] : kStoryItemStones) {
        const auto from = static_cast<std::size_t>(story), to = static_cast<std::size_t>(stone);
        const auto row = [](std::size_t id) { return kItemTableHeader + id * kItemTableEntry; };
        if (items[row(from)] != kMegaStoneKind) continue;  // ya corregido o sin piedra en este número
        if (std::any_of(items.begin() + static_cast<std::ptrdiff_t>(row(to)),
                        items.begin() + static_cast<std::ptrdiff_t>(row(to) + kItemTableEntry), [](auto b) { return b != 0; })) {
            error = "El número " + std::to_string(stone) + " ya está ocupado en la tabla de objetos.";
            return false;
        }
        std::copy_n(items.begin() + static_cast<std::ptrdiff_t>(row(from)), kItemTableEntry,
                    items.begin() + static_cast<std::ptrdiff_t>(row(to)));
        std::fill_n(items.begin() + static_cast<std::ptrdiff_t>(row(from)), kItemTableEntry, 0);
        data.files[to] = data.files[from];
        data.files[from] = base_data.files[from];
        for (std::size_t i = 0; i < banks.size(); ++i) {
            labels[i][to] = labels[i][from];
            labels[i][from] = base_labels[i][from];
        }
        pockets[to] = pockets[from];
        pockets[from] = base_pockets[from];
        for (auto& list : shops.files)
            for (std::size_t at = 0; at + 2 <= list.size(); at += 2)
                if (u16(list, at) == story) put16(list, at, static_cast<std::uint32_t>(stone));
        if (icon_map)
            for (std::size_t at = 8; at + 6 <= icon_map->size(); at += 6)
                if (u16(*icon_map, at) == story) put16(*icon_map, at, static_cast<std::uint32_t>(stone));
        ++moved;
    }
    if (!moved) {
        error = "El paquete ya tiene los objetos de la historia en su sitio.";
        return false;
    }
    for (std::size_t i = 0; i < banks.size(); ++i)
        text.files[banks[i]] = encode_gen5_raw(labels[i], text.files[banks[i]]);
    RomPatch output(installed);
    if (!output.replace_file(*installed.file_id("a/0/2/4"), data.build(), error) ||
        !output.replace_file(*installed.file_id("a/0/0/2"), text.build(), error) ||
        !output.replace_file(*installed.file_id("a/2/2/8"), battle.build(), error) ||
        !output.replace_file(*installed.file_id("a/2/8/2"), shops.build(), error) ||
        (icon_map && !output.replace_file(*installed.file_id("a/0/2/5"), art.build(), error)))
        return false;
    patch = output.serialize();
    return true;
}

namespace {

struct ShortDescription {
    char kind;  // 'm' movimiento (número nacional), 'a' habilidad
    int id;
    const char* text;
};
constexpr ShortDescription kShortDescriptions[] = {
#include "descripciones_cortas.inc"
};

// Avance de la fuente principal (a/0/2/3, archivo 0) de U+0020 a U+00FF; 0 = sin glifo.
constexpr std::uint8_t kGlyphWidth[224] = {
    4, 5, 6, 6, 7, 6, 6, 5, 5, 5, 6, 6, 5, 5, 5, 6, 6, 5, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 6, 5, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 6, 5, 6, 6,
    5, 6, 6, 6, 6, 6, 5, 6, 6, 3, 6, 6, 4, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 7, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 4, 0, 0, 0, 0, 0, 6, 8, 0, 6, 6, 0, 0, 0, 0, 5, 11, 0, 0, 5, 0, 9, 0, 0, 0, 6, 6, 0, 0, 0, 6,
    6, 6, 6, 6, 6, 6, 10, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 11, 7, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 10, 6, 6, 6, 6, 6, 4, 4, 4, 4, 6, 6, 6, 6, 6, 6, 6, 11, 6, 6, 6, 6, 6, 6, 6, 6};

int glyph_width(std::uint16_t c) {
    if (c >= 0x20 && c < 0x100 && kGlyphWidth[c - 0x20]) return kGlyphWidth[c - 0x20];
    return c == 0x2026 ? 12 : 6;
}

// Reparte las palabras (separadas por espacios o saltos) en líneas de como mucho `max_width` píxeles.
std::vector<TextChars> wrap_pixels(const TextChars& text, int max_width) {
    std::vector<TextChars> lines;
    TextChars line, word;
    const auto width = [](const TextChars& s) { int w = 0; for (auto c : s) w += glyph_width(c); return w; };
    const auto flush_word = [&] {
        if (word.empty()) return;
        TextChars joined = line;
        if (!joined.empty()) joined.push_back(u' ');
        joined.insert(joined.end(), word.begin(), word.end());
        if (!line.empty() && width(joined) > max_width) {
            lines.push_back(line);
            line = word;
        } else {
            line = joined;
        }
        word.clear();
    };
    for (auto c : text) {
        if (c == 0xFFFF) break;
        if (c == u' ' || c == 0xFFFE || c == u'\n') flush_word();
        else word.push_back(c);
    }
    flush_word();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

TextChars join_lines(const std::vector<TextChars>& lines) {
    TextChars out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) out.push_back(0xFFFE);
        out.insert(out.end(), lines[i].begin(), lines[i].end());
    }
    out.push_back(0xFFFF);
    return out;
}

const char* short_description(char kind, int id) {
    for (const auto& d : kShortDescriptions)
        if (d.kind == kind && d.id == id) return d.text;
    return nullptr;
}

bool placeholder(const TextChars& s) {
    const auto plain = plain_name(s);
    return plain.empty() || plain == TextChars{u'-'};
}

}  // namespace

int fit_descriptions(std::vector<Bytes>& files, std::vector<std::string>* unfit) {
    constexpr std::size_t kAbilityShort = 375, kAbilityInfo = 396;
    constexpr int kMoveWidth = 232, kMoveLines = 3, kAbilityWidth = 143, kAbilityLines = 2;
    int changed = 0;
    if (files.size() > kMoveDescriptions) {
        auto bank = decode_gen5_raw(files[kMoveDescriptions]);
        bool touched = false;
        for (std::size_t index = kExpansionFirstMoveIndex; index < bank.size(); ++index) {
            if (placeholder(bank[index])) continue;
            const int number = static_cast<int>(index) - kExpansionFirstMoveIndex + kExpansionFirstMoveNumber;
            const char* replacement = short_description('m', number);
            const auto lines = wrap_pixels(replacement ? to_gen5_chars(replacement) : bank[index], kMoveWidth);
            if (lines.empty() || static_cast<int>(lines.size()) > kMoveLines) {
                if (unfit) unfit->push_back("movimiento " + std::to_string(number));
                continue;
            }
            auto fitted = join_lines(lines);
            if (fitted != bank[index]) { bank[index] = std::move(fitted); touched = true; ++changed; }
        }
        if (touched) files[kMoveDescriptions] = encode_gen5_raw(bank, files[kMoveDescriptions]);
    }
    if (files.size() > kAbilityInfo) {
        auto bank = decode_gen5_raw(files[kAbilityShort]);
        const auto info = decode_gen5_raw(files[kAbilityInfo]);
        bool touched = false;
        for (std::size_t id = kGen5Abilities + 1; id < bank.size(); ++id) {
            if (placeholder(bank[id]) || static_cast<int>(id) == kDragonsMaw) continue;
            TextChars source = bank[id];
            if (const char* replacement = short_description('a', static_cast<int>(id))) {
                source = to_gen5_chars(replacement);
            } else if (id < info.size() && !placeholder(info[id])) {
                // El texto completo está en la ficha («Nombre: descripción»); el corto pudo quedar cortado.
                const auto& full = info[id];
                for (std::size_t at = 0; at + 1 < full.size(); ++at)
                    if (full[at] == u':' && (full[at + 1] == u' ' || full[at + 1] == 0xFFFE)) {
                        source.assign(full.begin() + static_cast<std::ptrdiff_t>(at + 2), full.end());
                        break;
                    }
            }
            const auto lines = wrap_pixels(source, kAbilityWidth);
            if (lines.empty() || static_cast<int>(lines.size()) > kAbilityLines) {
                if (unfit) unfit->push_back("habilidad " + std::to_string(id));
                continue;
            }
            auto fitted = join_lines(lines);
            if (fitted != bank[id]) { bank[id] = std::move(fitted); touched = true; ++changed; }
        }
        if (touched) files[kAbilityShort] = encode_gen5_raw(bank, files[kAbilityShort]);
    }
    return changed;
}

}  // namespace wl::pokemon::rand
