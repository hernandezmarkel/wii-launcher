#include "wl/pokemon/savedit/pk5.h"
#include "wl/pokemon/savedit/sav5.h"

#include <algorithm>
#include <cstring>

namespace wl::pokemon::savedit {

namespace {

constexpr std::size_t kA = 0x08, kB = 0x28, kC = 0x48, kD = 0x68, kPartySection = 0x88;
constexpr std::uint32_t kFormHigh = 0x80, kMintMask = 0x7F, kAbilityHigh = 0xFF00;

// PosiciÃ³n fÃ­sica de cada bloque lÃ³gico (A, B, C, D) para cada valor de ((pid >> 13) & 31) % 24.
const std::array<std::array<std::uint8_t, 4>, 24>& block_positions() {
    static const auto table = [] {
        std::array<std::array<std::uint8_t, 4>, 24> t{};
        std::array<std::uint8_t, 4> order{0, 1, 2, 3};  // bloque en cada posiciÃ³n, en orden lexicogrÃ¡fico
        for (auto& row : t) {
            for (std::uint8_t pos = 0; pos < 4; ++pos) row[order[pos]] = pos;
            std::next_permutation(order.begin(), order.end());
        }
        return t;
    }();
    return table;
}

void crypt(std::uint8_t* data, std::size_t size, std::uint32_t seed) {
    for (std::size_t i = 0; i + 1 < size; i += 2) {
        seed = seed * 0x41C64E6Du + 0x6073u;
        wr16(data + i, rd16(data + i) ^ (seed >> 16));
    }
}

std::uint16_t checksum(const std::uint8_t* blocks) {
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < 128; i += 2) sum += rd16(blocks + i);
    return static_cast<std::uint16_t>(sum);
}

int stat_index(Stat s) { return static_cast<int>(s); }

}  // namespace

bool Pk5::empty_slot(const std::uint8_t* stored, std::size_t size) {
    return std::all_of(stored, stored + size, [](std::uint8_t b) { return b == 0; });
}

std::optional<Pk5> Pk5::decode(const std::uint8_t* stored, bool party) {
    Pk5 p;
    p.party_ = party;
    std::memcpy(p.d_.data(), stored, party ? kPartyRecord : kBoxRecord);
    const std::uint32_t pid = rd32(stored);
    const std::uint16_t check = rd16(stored + 6);
    std::array<std::uint8_t, 128> shuffled{};
    std::memcpy(shuffled.data(), stored + 8, 128);
    crypt(shuffled.data(), 128, check);
    if (checksum(shuffled.data()) != check) return std::nullopt;
    const auto& pos = block_positions()[((pid >> 13) & 31) % 24];
    for (int b = 0; b < 4; ++b) std::memcpy(p.d_.data() + 8 + 32 * b, shuffled.data() + 32 * pos[static_cast<std::size_t>(b)], 32);
    if (party) crypt(p.d_.data() + kPartySection, kPartyRecord - kPartySection, pid);
    return p;
}

void Pk5::encode(std::uint8_t* out) const {
    std::array<std::uint8_t, kPartyRecord> e = d_;
    const std::uint32_t pid = rd32(e.data());
    const std::uint16_t check = checksum(d_.data() + 8);
    wr16(e.data() + 6, check);
    const auto& pos = block_positions()[((pid >> 13) & 31) % 24];
    for (int b = 0; b < 4; ++b) std::memcpy(e.data() + 8 + 32 * pos[static_cast<std::size_t>(b)], d_.data() + 8 + 32 * b, 32);
    crypt(e.data() + 8, 128, check);
    if (party_) crypt(e.data() + kPartySection, kPartyRecord - kPartySection, pid);
    std::memcpy(out, e.data(), party_ ? kPartyRecord : kBoxRecord);
}

std::uint32_t Pk5::pid() const { return rd32(d_.data()); }
void Pk5::set_pid(std::uint32_t v) { wr32(d_.data(), v); }
int Pk5::species() const { return rd16(d_.data() + kA); }
void Pk5::set_species(int id) { wr16(d_.data() + kA, static_cast<std::uint32_t>(id)); }
int Pk5::held_item() const { return rd16(d_.data() + kA + 2); }
void Pk5::set_held_item(int id) { wr16(d_.data() + kA + 2, static_cast<std::uint32_t>(id)); }
std::uint16_t Pk5::tid() const { return rd16(d_.data() + kA + 4); }
std::uint16_t Pk5::sid() const { return rd16(d_.data() + kA + 6); }
void Pk5::set_tid(std::uint16_t v) { wr16(d_.data() + kA + 4, v); }
void Pk5::set_sid(std::uint16_t v) { wr16(d_.data() + kA + 6, v); }
std::uint32_t Pk5::exp() const { return rd32(d_.data() + kA + 8); }
void Pk5::set_exp(std::uint32_t v) { wr32(d_.data() + kA + 8, v); }
int Pk5::friendship() const { return d_[kA + 12]; }
void Pk5::set_friendship(int v) { d_[kA + 12] = static_cast<std::uint8_t>(std::clamp(v, 0, 255)); }
int Pk5::language() const { return d_[kA + 15]; }
void Pk5::set_language(int v) { d_[kA + 15] = static_cast<std::uint8_t>(v); }
int Pk5::ev(Stat s) const { return d_[kA + 16 + static_cast<std::size_t>(stat_index(s))]; }
void Pk5::set_ev(Stat s, int v) { d_[kA + 16 + static_cast<std::size_t>(stat_index(s))] = static_cast<std::uint8_t>(std::clamp(v, 0, 255)); }

std::uint32_t Pk5::extended_word() const { return rd32(d_.data() + kB + 28); }

int Pk5::ability() const {
    const int low = d_[kA + 13];
    return owns_extended_word() ? low | static_cast<int>(extended_word() & kAbilityHigh) : low;
}

bool Pk5::set_ability(int id) {
    if (id < 0 || id > 0xFFFF) return false;
    const std::uint32_t word = extended_word();
    std::uint32_t next;
    if (owns_extended_word()) next = (word & ~kAbilityHigh) | (static_cast<std::uint32_t>(id) & kAbilityHigh);
    else if (id <= 255) next = word;
    else if (word == 0) next = kExpandedTag | (static_cast<std::uint32_t>(id) & kAbilityHigh);
    else return false;
    d_[kA + 13] = static_cast<std::uint8_t>(id & 0xFF);
    wr32(d_.data() + kB + 28, next);
    return true;
}

bool Pk5::hidden_ability() const { return d_[kB + 26] & 1; }
void Pk5::set_hidden_ability(bool v) { d_[kB + 26] = static_cast<std::uint8_t>((d_[kB + 26] & ~1) | (v ? 1 : 0)); }
bool Pk5::n_pokemon() const { return d_[kB + 26] & 2; }

int Pk5::move(int i) const { return rd16(d_.data() + kB + 2 * static_cast<std::size_t>(i)); }
void Pk5::set_move(int i, int id) { wr16(d_.data() + kB + 2 * static_cast<std::size_t>(i), static_cast<std::uint32_t>(id)); }
int Pk5::pp(int i) const { return d_[kB + 8 + static_cast<std::size_t>(i)]; }
void Pk5::set_pp(int i, int v) { d_[kB + 8 + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(std::clamp(v, 0, 255)); }
int Pk5::pp_ups(int i) const { return d_[kB + 12 + static_cast<std::size_t>(i)]; }
void Pk5::set_pp_ups(int i, int v) { d_[kB + 12 + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(std::clamp(v, 0, 3)); }

int Pk5::iv(Stat s) const { return static_cast<int>((rd32(d_.data() + kB + 16) >> (5 * stat_index(s))) & 31); }
void Pk5::set_iv(Stat s, int v) {
    std::uint32_t w = rd32(d_.data() + kB + 16);
    const int shift = 5 * stat_index(s);
    w = (w & ~(31u << shift)) | (static_cast<std::uint32_t>(std::clamp(v, 0, 31)) << shift);
    wr32(d_.data() + kB + 16, w);
}
bool Pk5::is_egg() const { return rd32(d_.data() + kB + 16) >> 30 & 1; }
void Pk5::set_egg(bool v) {
    std::uint32_t w = rd32(d_.data() + kB + 16);
    w = (w & ~(1u << 30)) | (v ? 1u << 30 : 0);
    wr32(d_.data() + kB + 16, w);
}
bool Pk5::nicknamed() const { return rd32(d_.data() + kB + 16) >> 31 & 1; }
void Pk5::set_nicknamed(bool v) {
    std::uint32_t w = rd32(d_.data() + kB + 16);
    w = (w & ~(1u << 31)) | (v ? 1u << 31 : 0);
    wr32(d_.data() + kB + 16, w);
}
bool Pk5::fateful() const { return d_[kB + 24] & 1; }
void Pk5::set_fateful(bool v) { d_[kB + 24] = static_cast<std::uint8_t>((d_[kB + 24] & ~1) | (v ? 1 : 0)); }
int Pk5::gender() const { return (d_[kB + 24] >> 1) & 3; }
void Pk5::set_gender(int g) { d_[kB + 24] = static_cast<std::uint8_t>((d_[kB + 24] & ~6) | ((g & 3) << 1)); }

int Pk5::form() const {
    const int low = d_[kB + 24] >> 3;
    if (species() == kAlcremie && owns_extended_word() && (extended_word() & kFormHigh) && low + 32 < kAlcremieForms)
        return low + 32;
    return low;
}

bool Pk5::set_form(int f) {
    if (f < 0) return false;
    const std::uint32_t word = extended_word();
    std::uint32_t next = word;
    if (species() == kAlcremie) {
        if (f <= 31) next = owns_extended_word() ? word & ~kFormHigh : word;
        else if (f < kAlcremieForms - 0 && f <= 62) {
            if (owns_extended_word()) next = word | kFormHigh;
            else if (word == 0) next = kExpandedTag | kFormHigh;
            else return false;
        } else return false;
    } else if (f > 31) {
        return false;
    }
    d_[kB + 24] = static_cast<std::uint8_t>((d_[kB + 24] & 7) | ((f & 31) << 3));
    wr32(d_.data() + kB + 28, next);
    return true;
}

int Pk5::nature() const { return d_[kB + 25]; }
void Pk5::set_nature(int v) { d_[kB + 25] = static_cast<std::uint8_t>(v); }
int Pk5::mint() const {
    if (!owns_extended_word()) return -1;
    const int kind = static_cast<int>(extended_word() & kMintMask);
    return kind >= 1 && kind <= 25 ? kind - 1 : -1;
}
void Pk5::set_mint(int nature) {
    std::uint32_t word = extended_word();
    if (!owns_extended_word()) {
        if (nature < 0 || word != 0) return;
        word = kExpandedTag;
    }
    word = (word & ~kMintMask) | (nature >= 0 && nature < 25 ? static_cast<std::uint32_t>(nature + 1) : 0);
    // Una palabra propia sin contenido vuelve a 0, como la dejarÃ­a el juego.
    if (word == kExpandedTag) word = 0;
    wr32(d_.data() + kB + 28, word);
}
int Pk5::effective_nature() const {
    const int m = mint();
    return m >= 0 ? m : nature();
}

std::u16string Pk5::nickname() const { return read_gen5_string(d_.data() + kC, 11); }
void Pk5::set_nickname(const std::u16string& s) { write_gen5_string(d_.data() + kC, 11, s, true); }
int Pk5::origin_game() const { return d_[kC + 23]; }
void Pk5::set_origin_game(int v) { d_[kC + 23] = static_cast<std::uint8_t>(v); }
std::u16string Pk5::ot_name() const { return read_gen5_string(d_.data() + kD, 8); }
void Pk5::set_ot_name(const std::u16string& s) { write_gen5_string(d_.data() + kD, 8, s); }
std::array<int, 3> Pk5::egg_date() const { return {d_[kD + 16], d_[kD + 17], d_[kD + 18]}; }
void Pk5::set_egg_date(std::array<int, 3> v) { for (int i = 0; i < 3; ++i) d_[kD + 16 + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(v[static_cast<std::size_t>(i)]); }
std::array<int, 3> Pk5::met_date() const { return {d_[kD + 19], d_[kD + 20], d_[kD + 21]}; }
void Pk5::set_met_date(std::array<int, 3> v) { for (int i = 0; i < 3; ++i) d_[kD + 19 + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(v[static_cast<std::size_t>(i)]); }
int Pk5::egg_location() const { return rd16(d_.data() + kD + 22); }
void Pk5::set_egg_location(int v) { wr16(d_.data() + kD + 22, static_cast<std::uint32_t>(v)); }
int Pk5::met_location() const { return rd16(d_.data() + kD + 24); }
void Pk5::set_met_location(int v) { wr16(d_.data() + kD + 24, static_cast<std::uint32_t>(v)); }
int Pk5::pokerus() const { return d_[kD + 26]; }
void Pk5::set_pokerus(int v) { d_[kD + 26] = static_cast<std::uint8_t>(v); }
int Pk5::ball() const { return d_[kD + 27]; }
void Pk5::set_ball(int v) { d_[kD + 27] = static_cast<std::uint8_t>(v); }
int Pk5::met_level() const { return d_[kD + 28] & 0x7F; }
void Pk5::set_met_level(int v) { d_[kD + 28] = static_cast<std::uint8_t>((d_[kD + 28] & 0x80) | (std::clamp(v, 0, 127))); }
int Pk5::ot_gender() const { return d_[kD + 28] >> 7; }
void Pk5::set_ot_gender(int v) { d_[kD + 28] = static_cast<std::uint8_t>((d_[kD + 28] & 0x7F) | ((v & 1) << 7)); }

std::uint32_t Pk5::status() const { return rd32(d_.data() + kPartySection); }
void Pk5::set_status(std::uint32_t v) { wr32(d_.data() + kPartySection, v); }
int Pk5::party_level() const { return d_[kPartySection + 4]; }
void Pk5::set_party_level(int v) { d_[kPartySection + 4] = static_cast<std::uint8_t>(v); }
int Pk5::party_stat(int index) const { return rd16(d_.data() + kPartySection + 6 + 2 * static_cast<std::size_t>(index)); }
void Pk5::set_party_stat(int index, int v) { wr16(d_.data() + kPartySection + 6 + 2 * static_cast<std::size_t>(index), static_cast<std::uint32_t>(v)); }

bool Pk5::shiny() const {
    const std::uint32_t p = pid();
    return ((tid() ^ sid() ^ (p >> 16) ^ (p & 0xFFFF)) & 0xFFFF) < 8;
}

void Pk5::set_shiny(bool v) {
    if (v == shiny()) return;
    const std::uint32_t p = pid();
    std::uint32_t high;
    if (v) high = ((tid() ^ sid() ^ (p & 0xFFFF)) & 0xFFFE) | ((p >> 16) & 1);
    else high = ((p >> 16) ^ 0x0100) & 0xFFFF;
    set_pid((high << 16) | (p & 0xFFFF));
}

std::uint32_t exp_for_level(int growth, int level) {
    if (level <= 1) return 0;
    const std::int64_t n = std::min(level, 100);
    const std::int64_t n3 = n * n * n;
    std::int64_t e = n3;
    switch (growth) {
    case 1:  // errÃ¡tica
        if (n < 50) e = n3 * (100 - n) / 50;
        else if (n < 68) e = n3 * (150 - n) / 100;
        else if (n < 98) e = n3 * ((1911 - 10 * n) / 3) / 500;
        else e = n3 * (160 - n) / 100;
        break;
    case 2:  // fluctuante
        if (n < 15) e = n3 * ((n + 1) / 3 + 24) / 50;
        else if (n < 36) e = n3 * (n + 14) / 50;
        else e = n3 * (n / 2 + 32) / 50;
        break;
    case 3: e = 6 * n3 / 5 - 15 * n * n + 100 * n - 140; break;  // parabÃ³lica
    case 4: e = 4 * n3 / 5; break;                               // rÃ¡pida
    case 5: e = 5 * n3 / 4; break;                               // lenta
    default: break;                                              // media
    }
    return static_cast<std::uint32_t>(std::max<std::int64_t>(0, e));
}

int level_for_exp(int growth, std::uint32_t exp) {
    int level = 1;
    while (level < 100 && exp >= exp_for_level(growth, level + 1)) ++level;
    return level;
}

int nature_modifier(int nature, Stat s) {
    if (s == Stat::Hp || nature < 0 || nature >= 25) return 0;
    // Orden de las naturalezas: Atq, Def, Vel, AtE, DfE.
    static constexpr int order[] = {-1, 0, 1, 3, 4, 2};
    const int index = order[static_cast<int>(s)];
    const int up = nature / 5, down = nature % 5;
    if (up == down) return 0;
    return index == up ? 1 : index == down ? -1 : 0;
}

int calc_stat(Stat s, int base, int iv, int ev, int level, int nature) {
    const int core = (2 * base + iv + ev / 4) * level / 100;
    if (s == Stat::Hp) return base == 1 ? 1 : core + level + 10;
    const int value = core + 5;
    const int mod = nature_modifier(nature, s);
    return mod > 0 ? value * 110 / 100 : mod < 0 ? value * 90 / 100 : value;
}

std::u16string read_gen5_string(const std::uint8_t* p, std::size_t max_chars) {
    std::u16string out;
    for (std::size_t i = 0; i < max_chars; ++i) {
        const char16_t c = static_cast<char16_t>(rd16(p + 2 * i));
        if (c == 0xFFFF || c == 0) break;
        out.push_back(c);
    }
    return out;
}

void write_gen5_string(std::uint8_t* p, std::size_t max_chars, const std::u16string& s, bool last_terminator) {
    const std::size_t n = std::min(s.size(), max_chars - 1);
    for (std::size_t i = 0; i < max_chars; ++i) {
        const std::uint32_t c = i < n ? s[i] : (i == n || (last_terminator && i + 1 == max_chars) ? 0xFFFF : 0x0000);
        wr16(p + 2 * i, c);
    }
}

std::string utf8(const std::u16string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        std::uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < s.size()) c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00);
        if (c < 0x80) out += static_cast<char>(c);
        else if (c < 0x800) { out += static_cast<char>(0xC0 | c >> 6); out += static_cast<char>(0x80 | (c & 63)); }
        else if (c < 0x10000) { out += static_cast<char>(0xE0 | c >> 12); out += static_cast<char>(0x80 | ((c >> 6) & 63)); out += static_cast<char>(0x80 | (c & 63)); }
        else { out += static_cast<char>(0xF0 | c >> 18); out += static_cast<char>(0x80 | ((c >> 12) & 63)); out += static_cast<char>(0x80 | ((c >> 6) & 63)); out += static_cast<char>(0x80 | (c & 63)); }
    }
    return out;
}

std::u16string utf16(const std::string& s) {
    std::u16string out;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        std::uint32_t c;
        int extra;
        if (b < 0x80) { c = b; extra = 0; }
        else if ((b & 0xE0) == 0xC0) { c = b & 0x1F; extra = 1; }
        else if ((b & 0xF0) == 0xE0) { c = b & 0x0F; extra = 2; }
        else { c = b & 0x07; extra = 3; }
        ++i;
        for (int k = 0; k < extra && i < s.size(); ++k, ++i) c = (c << 6) | (static_cast<unsigned char>(s[i]) & 63);
        if (c >= 0x10000) {
            c -= 0x10000;
            out.push_back(static_cast<char16_t>(0xD800 + (c >> 10)));
            out.push_back(static_cast<char16_t>(0xDC00 + (c & 0x3FF)));
        } else {
            out.push_back(static_cast<char16_t>(c));
        }
    }
    return out;
}

}  // namespace wl::pokemon::savedit
