#pragma once
// Registro de un PokÃ©mon de quinta generaciÃ³n (136 bytes en el PC, 220 en el equipo) con las extensiones de
// nuestra expansiÃ³n: la palabra 0x4735xxxx del bloque B (byte alto de la habilidad, menta y sexto bit de la forma de
// Alcremie). Los datos se guardan descifrados y en orden A-B-C-D; cualquier campo que no se edite se conserva tal
// cual al volver a cifrar. Estructura tomada del juego (ref-pokebw2 `poke_party.h`) y del runtime Gen5.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wl::pokemon::savedit {

inline constexpr std::size_t kBoxRecord = 136, kPartyRecord = 220;
inline constexpr std::uint32_t kExpandedTag = 0x47350000;
inline constexpr int kAlcremie = 975, kAlcremieForms = 63;

enum class Stat { Hp, Atk, Def, Spe, SpA, SpD };

class Pk5 {
public:
    // Descifra un registro. Devuelve nullopt si el checksum no coincide (registro daÃ±ado: se conserva en crudo).
    static std::optional<Pk5> decode(const std::uint8_t* stored, bool party);
    // Cifra el registro (con el orden de bloques que marca el PID) y recalcula el checksum.
    void encode(std::uint8_t* out) const;
    static bool empty_slot(const std::uint8_t* stored, std::size_t size);

    bool party() const { return party_; }
    void set_party(bool party) { party_ = party; }
    std::array<std::uint8_t, kPartyRecord>& raw() { return d_; }
    const std::array<std::uint8_t, kPartyRecord>& raw() const { return d_; }

    // --- Cabecera y bloque A
    std::uint32_t pid() const;
    void set_pid(std::uint32_t pid);
    int species() const;
    void set_species(int id);
    int held_item() const;
    void set_held_item(int id);
    std::uint16_t tid() const;
    std::uint16_t sid() const;
    void set_tid(std::uint16_t v);
    void set_sid(std::uint16_t v);
    std::uint32_t exp() const;
    void set_exp(std::uint32_t v);
    int friendship() const;          // ciclos de eclosiÃ³n si es un huevo
    void set_friendship(int v);
    int language() const;
    void set_language(int v);
    int ev(Stat s) const;
    void set_ev(Stat s, int v);

    // Habilidad efectiva: byte bajo del bloque A mÃ¡s el byte alto de la palabra ampliada.
    int ability() const;
    // false si la palabra ampliada tiene datos ajenos y el ID necesita mÃ¡s de 8 bits.
    bool set_ability(int id);
    bool hidden_ability() const;
    void set_hidden_ability(bool v);

    // --- Bloque B
    int move(int i) const;
    void set_move(int i, int id);
    int pp(int i) const;
    void set_pp(int i, int v);
    int pp_ups(int i) const;
    void set_pp_ups(int i, int v);
    int iv(Stat s) const;
    void set_iv(Stat s, int v);
    bool is_egg() const;
    void set_egg(bool v);
    bool nicknamed() const;
    void set_nicknamed(bool v);
    bool fateful() const;
    void set_fateful(bool v);
    int gender() const;              // 0 macho, 1 hembra, 2 sin sexo
    void set_gender(int g);
    // Forma persistente (Alcremie: cinco bits nativos mÃ¡s el sexto de la palabra ampliada).
    int form() const;
    bool set_form(int f);
    int nature() const;              // naturaleza original
    void set_nature(int v);
    int mint() const;                // naturaleza de la menta (0â€“24) o -1
    void set_mint(int nature);       // -1 quita la menta
    int effective_nature() const;
    bool n_pokemon() const;
    std::uint32_t extended_word() const;
    bool owns_extended_word() const { return (extended_word() & 0xFFFF0000u) == kExpandedTag; }

    // --- Bloque C y D
    std::u16string nickname() const;
    void set_nickname(const std::u16string& s);
    int origin_game() const;
    void set_origin_game(int v);
    std::u16string ot_name() const;
    void set_ot_name(const std::u16string& s);
    std::array<int, 3> egg_date() const;
    void set_egg_date(std::array<int, 3> ymd);
    std::array<int, 3> met_date() const;
    void set_met_date(std::array<int, 3> ymd);
    int egg_location() const;
    void set_egg_location(int v);
    int met_location() const;
    void set_met_location(int v);
    int pokerus() const;
    void set_pokerus(int v);
    int ball() const;
    void set_ball(int v);
    int met_level() const;
    void set_met_level(int v);
    int ot_gender() const;
    void set_ot_gender(int v);

    // --- Datos de equipo (solo party)
    std::uint32_t status() const;
    void set_status(std::uint32_t v);
    int party_level() const;
    void set_party_level(int v);
    int party_stat(int index) const;  // 0 PS actuales, 1 PS mÃ¡x, 2 Atq, 3 Def, 4 Vel, 5 AtE, 6 DfE
    void set_party_stat(int index, int v);

    bool shiny() const;
    // Cambia los 16 bits altos del PID conservando el bit de habilidad (bit 16) y los 16 bajos.
    void set_shiny(bool v);

private:
    bool party_ = false;
    std::array<std::uint8_t, kPartyRecord> d_{};
};

// Experiencia necesaria para un nivel segÃºn la curva de crecimiento (0â€“5 de los datos personales).
std::uint32_t exp_for_level(int growth, int level);
int level_for_exp(int growth, std::uint32_t exp);

// EstadÃ­stica calculada (fÃ³rmula de Gen III en adelante). `nature` 0â€“24; Shedinja (PS base 1) tiene 1 PS.
int calc_stat(Stat s, int base, int iv, int ev, int level, int nature);
int nature_modifier(int nature, Stat s);  // +1, 0 o -1

// Textos de Gen V: UTF-16 con 0xFFFF de terminador. Los caracteres especiales del juego se dejan como estÃ¡n.
std::u16string read_gen5_string(const std::uint8_t* p, std::size_t max_chars);
// Rellena con ceros tras el terminador; el mote del juego lleva además 0xFFFF en la última posición.
void write_gen5_string(std::uint8_t* p, std::size_t max_chars, const std::u16string& s, bool last_terminator = false);
std::string utf8(const std::u16string& s);
std::u16string utf16(const std::string& s);

}  // namespace wl::pokemon::savedit
