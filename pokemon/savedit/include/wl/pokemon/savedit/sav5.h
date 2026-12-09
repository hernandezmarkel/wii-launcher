#pragma once
// Guardado de Blanco 2 / Negro 2 (y su formato ampliado de Gen5): dos bancos de 0x26000 bytes con 74 bloques
// protegidos por CRC-16-CCITT, la tabla de CRC con su cierre, y los registros ampliados G5D1 / G5C1 que el runtime
// vincula al cierre de cada banco. Implementación propia a partir de la estructura del juego (ref-pokebw2) y del
// runtime Gen5; no contiene código de PKHeX (ver docs/pokemon/bw2/INTEGRACION_PKHEX.md).
//
// Reglas:
//  * Se lee el banco activo con la misma regla que el runtime (contador mayor; 0 frente a 0xFFFFFFFF gana el 0).
//  * Solo se escriben los bloques cuyo contenido cambia. El otro banco recibe el mismo cambio únicamente si su
//    bloque era idéntico al del banco activo antes de editar (el juego guarda los dos bancos iguales).
//  * Los registros G5D1 / G5C1 que estaban vinculados al cierre antiguo se vuelven a sellar con el nuevo, sin tocar
//    sus mapas; los ausentes o ajenos no se tocan.
//  * Sin cambios, build() devuelve exactamente los bytes originales.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wl::pokemon::savedit {

using Bytes = std::vector<std::uint8_t>;

std::uint16_t crc16_ccitt(const std::uint8_t* data, std::size_t size, std::uint16_t init = 0xFFFF);

inline std::uint16_t rd16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | p[1] << 8); }
inline std::uint32_t rd32(const std::uint8_t* p) { return rd16(p) | static_cast<std::uint32_t>(rd16(p + 2)) << 16; }
inline void wr16(std::uint8_t* p, std::uint32_t v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }
inline void wr32(std::uint8_t* p, std::uint32_t v) { wr16(p, v & 0xFFFF); wr16(p + 2, v >> 16); }

// Bloques de Blanco 2 / Negro 2 que usa el editor (índices de la tabla de CRC).
enum Block : int {
    kBoxNames = 0,
    kBox1 = 1,         // cajas 1–24: bloques 1–24
    kBag = 25,
    kParty = 26,
    kPlayer = 27,      // PlayerInfo en +0x04 y PlayTime en +0x24
    kMisc = 52,        // TrainerGameInfoSave: dinero (+0) y medallas (+4)
    kPokedex = 54,     // PokeDexSave (0x4dc)
    kSubwayScore = 57, // BSubwayScoreData: Puntos de Batalla (+0)
    kChecksumTable = 73,
};
inline constexpr int kBlockCount = 74;
inline constexpr int kBoxCount = 24, kBoxSlots = 30;

struct BlockInfo {
    std::uint32_t offset;
    std::uint32_t length;
};
const std::array<BlockInfo, kBlockCount>& b2w2_blocks();

// Registros ampliados que el runtime sella con el cierre del banco.
struct ExtendedRecord {
    std::uint32_t base;   // ranura del banco 0; la del banco 1 sigue a esta
    std::uint32_t size;
    char signature[5];
};
inline constexpr ExtendedRecord kDexRecord{0x7EC00, 0x200, "G5D1"};
inline constexpr ExtendedRecord kColorRecord{0x7F200, 0x500, "G5C1"};

enum class RecordState { Absent, Valid, Stale, Foreign };

class Sav5 {
public:
    static constexpr std::size_t kSize = 0x80000;
    static constexpr std::size_t kBankSize = 0x26000;
    static constexpr std::uint32_t kFooter = 0x25F94;
    static constexpr std::uint32_t kTable = 0x25F00;
    static constexpr std::uint32_t kMagic = 0x31053527;

    // Valida el tamaño, los cierres y los CRC. Rechaza Blanco/Negro (primera parte) y cualquier otro formato.
    bool load(Bytes data, std::string& error);

    const Bytes& original() const { return original_; }
    int active_bank() const { return active_; }
    bool bank_valid(int bank) const { return valid_[bank]; }
    std::uint32_t counter(int bank) const;
    // Problemas detectados al cargar en bloques del banco activo (vacío si todo es correcto).
    const std::vector<std::string>& warnings() const { return warnings_; }

    // Bloque del banco activo en la imagen de trabajo. Escribir aquí es la única forma de editar.
    std::uint8_t* block(int index);
    const std::uint8_t* block(int index) const;
    const std::uint8_t* original_block(int index) const;
    std::uint32_t block_size(int index) const { return b2w2_blocks()[index].length; }
    bool block_changed(int index) const;
    std::vector<int> changed_blocks() const;

    // Registros ampliados (G5D1/G5C1) del banco activo: estado y carga útil editable.
    RecordState record_state(const ExtendedRecord& r, int bank) const;
    // Carga útil (sin firma, cierre ni CRC) del registro del banco activo; vacío si no es válido.
    std::vector<std::uint8_t>* record_payload(const ExtendedRecord& r);
    const std::vector<std::uint8_t>* record_payload(const ExtendedRecord& r) const;
    // Crea un registro vacío en el banco activo si la ranura está libre (0xFF). Solo para partidas con expansión.
    bool create_record(const ExtendedRecord& r);
    bool records_changed() const;

    bool changed() const { return !changed_blocks().empty() || records_changed(); }
    // Imagen final: CRC de bloques, tabla, cierre de cada banco tocado y registros ampliados resellados.
    // Sin cambios devuelve `original()` sin modificar.
    Bytes build() const;
    // Descarta los cambios pendientes.
    void reset();

private:
    std::uint32_t bank_offset(int bank) const { return static_cast<std::uint32_t>(bank * kBankSize); }
    bool footer_valid(const Bytes& img, int bank) const;

    Bytes original_, working_;
    int active_ = 0;
    std::array<bool, 2> valid_{};
    std::vector<std::string> warnings_;
    struct Record {
        RecordState state = RecordState::Absent;
        std::vector<std::uint8_t> payload, original_payload;
        bool created = false;
    };
    // [registro][banco]
    std::array<std::array<Record, 2>, 2> records_{};
    int record_index(const ExtendedRecord& r) const { return r.base == kDexRecord.base ? 0 : 1; }
};

}  // namespace wl::pokemon::savedit
