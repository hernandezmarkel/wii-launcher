#include "wl/pokemon/savedit/sav5.h"

#include <algorithm>
#include <cstring>

namespace wl::pokemon::savedit {

std::uint16_t crc16_ccitt(const std::uint8_t* data, std::size_t size, std::uint16_t init) {
    static const auto table = [] {
        std::array<std::uint16_t, 256> t{};
        for (int i = 0; i < 256; ++i) {
            std::uint16_t c = static_cast<std::uint16_t>(i << 8);
            for (int k = 0; k < 8; ++k) c = static_cast<std::uint16_t>(c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1);
            t[static_cast<std::size_t>(i)] = c;
        }
        return t;
    }();
    std::uint16_t crc = init;
    for (std::size_t i = 0; i < size; ++i) crc = static_cast<std::uint16_t>((crc << 8) ^ table[((crc >> 8) ^ data[i]) & 0xFF]);
    return crc;
}

// Desplazamiento y longitud de cada bloque del banco (estructura del juego). El CRC de cada bloque va 2 bytes
// después de sus datos y se repite en la tabla de 0x25F00; el bloque 73 es la propia tabla.
const std::array<BlockInfo, kBlockCount>& b2w2_blocks() {
    static const std::array<BlockInfo, kBlockCount> blocks = [] {
        std::array<BlockInfo, kBlockCount> b{};
        b[0] = {0x00000, 0x03E0};
        for (int i = 1; i <= 24; ++i) b[static_cast<std::size_t>(i)] = {0x400u + 0x1000u * static_cast<std::uint32_t>(i - 1), 0x0FF0};
        const BlockInfo rest[] = {
            {0x18400, 0x09EC}, {0x18E00, 0x0534}, {0x19400, 0x00B0}, {0x19500, 0x00A8}, {0x19600, 0x1338},
            {0x1AA00, 0x07C4}, {0x1B200, 0x0D54}, {0x1C000, 0x0094}, {0x1C100, 0x0658}, {0x1C800, 0x0A94},
            {0x1D300, 0x01AC}, {0x1D500, 0x03EC}, {0x1D900, 0x005C}, {0x1DA00, 0x01E0}, {0x1DC00, 0x00A8},
            {0x1DD00, 0x0460}, {0x1E200, 0x1400}, {0x1F700, 0x02A4}, {0x1FA00, 0x00E0}, {0x1FB00, 0x034C},
            {0x1FF00, 0x04E0}, {0x20400, 0x00F8}, {0x20500, 0x02FC}, {0x20800, 0x0094}, {0x20900, 0x035C},
            {0x20D00, 0x01D4}, {0x20F00, 0x01E0}, {0x21100, 0x00F0}, {0x21200, 0x01B4}, {0x21400, 0x04DC},
            {0x21900, 0x0034}, {0x21A00, 0x003C}, {0x21B00, 0x01AC}, {0x21D00, 0x0B90}, {0x22900, 0x00AC},
            {0x22A00, 0x0850}, {0x23300, 0x0284}, {0x23600, 0x0010}, {0x23700, 0x00A8}, {0x23800, 0x016C},
            {0x23A00, 0x0080}, {0x23B00, 0x00FC}, {0x23C00, 0x16A8}, {0x25300, 0x0498}, {0x25800, 0x0060},
            {0x25900, 0x00FC}, {0x25A00, 0x03E4}, {0x25E00, 0x00F0}, {0x25F00, 0x0094},
        };
        for (std::size_t i = 0; i < std::size(rest); ++i) b[25 + i] = rest[i];
        return b;
    }();
    return blocks;
}

namespace {

std::uint32_t crc_at(int index) {
    const auto& b = b2w2_blocks()[static_cast<std::size_t>(index)];
    return index == kChecksumTable ? Sav5::kFooter + 14 : b.offset + b.length + 2;
}

bool block_crc_valid(const Bytes& img, std::uint32_t bank, int index) {
    const auto& b = b2w2_blocks()[static_cast<std::size_t>(index)];
    const std::uint16_t c = crc16_ccitt(img.data() + bank + b.offset, b.length);
    if (c != rd16(img.data() + bank + crc_at(index))) return false;
    return index == kChecksumTable || c == rd16(img.data() + bank + Sav5::kTable + 2 * static_cast<std::uint32_t>(index));
}

}  // namespace

bool Sav5::footer_valid(const Bytes& img, int bank) const {
    const std::uint8_t* f = img.data() + bank_offset(bank) + kFooter;
    return rd32(f + 4) == 0x25FA4 && rd32(f + 8) == kMagic &&
           rd16(f + 14) == crc16_ccitt(img.data() + bank_offset(bank) + kTable, kFooter - kTable);
}

std::uint32_t Sav5::counter(int bank) const { return rd32(original_.data() + bank_offset(bank) + kFooter); }

bool Sav5::load(Bytes data, std::string& error) {
    *this = Sav5{};
    if (data.size() != kSize) {
        error = "El archivo no tiene el tamaño de un guardado de Blanco 2 / Negro 2 (512 KiB).";
        return false;
    }
    original_ = std::move(data);
    for (int bank = 0; bank < 2; ++bank) valid_[static_cast<std::size_t>(bank)] = footer_valid(original_, bank);
    if (!valid_[0] && !valid_[1]) {
        error = "No es un guardado compatible de Blanco 2 / Negro 2: ningún banco tiene un cierre válido.";
        return false;
    }
    const std::uint32_t c0 = counter(0), c1 = counter(1);
    if (valid_[0] && valid_[1]) active_ = (c0 >= c1 || (c0 == 0 && c1 == 0xFFFFFFFF)) ? 0 : 1;
    else active_ = valid_[0] ? 0 : 1;
    const std::uint32_t base = bank_offset(active_);
    int bad = 0;
    for (int i = 0; i < kBlockCount; ++i)
        if (!block_crc_valid(original_, base, i)) {
            ++bad;
            warnings_.push_back("CRC incorrecto en el bloque " + std::to_string(i) + ".");
        }
    if (bad) {
        error = "El banco activo del guardado tiene " + std::to_string(bad) + " bloques con CRC incorrecto. No se abre para no empeorarlo.";
        return false;
    }
    working_ = original_;
    for (const ExtendedRecord* r : {&kDexRecord, &kColorRecord}) {
        for (int bank = 0; bank < 2; ++bank) {
            auto& rec = records_[static_cast<std::size_t>(record_index(*r))][static_cast<std::size_t>(bank)];
            rec.state = record_state(*r, bank);
            if (rec.state == RecordState::Valid) {
                const std::uint8_t* at = original_.data() + r->base + bank * r->size;
                rec.payload.assign(at + 20, at + r->size - 2);
                rec.original_payload = rec.payload;
            }
        }
    }
    return true;
}

RecordState Sav5::record_state(const ExtendedRecord& r, int bank) const {
    const std::uint8_t* at = original_.data() + r.base + bank * r.size;
    if (std::all_of(at, at + r.size, [](std::uint8_t b) { return b == 0xFF; })) return RecordState::Absent;
    if (std::memcmp(at, r.signature, 4) != 0) return RecordState::Foreign;
    if (!valid_[static_cast<std::size_t>(bank)]) return RecordState::Stale;
    const std::uint8_t* footer = original_.data() + bank_offset(bank) + kFooter;
    if (std::memcmp(at + 4, footer, 16) != 0 || crc16_ccitt(at, r.size - 2) != rd16(at + r.size - 2))
        return RecordState::Stale;
    return RecordState::Valid;
}

std::uint8_t* Sav5::block(int index) { return working_.data() + bank_offset(active_) + b2w2_blocks()[static_cast<std::size_t>(index)].offset; }
const std::uint8_t* Sav5::block(int index) const { return working_.data() + bank_offset(active_) + b2w2_blocks()[static_cast<std::size_t>(index)].offset; }
const std::uint8_t* Sav5::original_block(int index) const { return original_.data() + bank_offset(active_) + b2w2_blocks()[static_cast<std::size_t>(index)].offset; }

bool Sav5::block_changed(int index) const {
    return std::memcmp(block(index), original_block(index), block_size(index)) != 0;
}

std::vector<int> Sav5::changed_blocks() const {
    std::vector<int> out;
    if (working_.empty()) return out;
    for (int i = 0; i < kChecksumTable; ++i)
        if (block_changed(i)) out.push_back(i);
    return out;
}

std::vector<std::uint8_t>* Sav5::record_payload(const ExtendedRecord& r) {
    auto& rec = records_[static_cast<std::size_t>(record_index(r))][static_cast<std::size_t>(active_)];
    return rec.state == RecordState::Valid || rec.created ? &rec.payload : nullptr;
}
const std::vector<std::uint8_t>* Sav5::record_payload(const ExtendedRecord& r) const {
    const auto& rec = records_[static_cast<std::size_t>(record_index(r))][static_cast<std::size_t>(active_)];
    return rec.state == RecordState::Valid || rec.created ? &rec.payload : nullptr;
}

bool Sav5::create_record(const ExtendedRecord& r) {
    auto& rec = records_[static_cast<std::size_t>(record_index(r))][static_cast<std::size_t>(active_)];
    if (rec.state == RecordState::Valid || rec.created) return true;
    if (rec.state != RecordState::Absent) return false;
    rec.created = true;
    rec.payload.assign(r.size - 22, 0);
    return true;
}

bool Sav5::records_changed() const {
    for (const auto& kind : records_)
        for (const auto& rec : kind)
            if (rec.created || rec.payload != rec.original_payload) return true;
    return false;
}

void Sav5::reset() {
    working_ = original_;
    for (auto& kind : records_)
        for (auto& rec : kind) {
            rec.payload = rec.original_payload;
            rec.created = false;
        }
}

Bytes Sav5::build() const {
    if (!changed()) return original_;
    Bytes out = original_;
    const auto changed = changed_blocks();
    std::array<bool, 2> touched{};
    const int other = 1 - active_;
    for (int bank = 0; bank < 2; ++bank) {
        if (!valid_[static_cast<std::size_t>(bank)]) continue;
        const std::uint32_t base = bank_offset(bank);
        for (int i : changed) {
            const auto& b = b2w2_blocks()[static_cast<std::size_t>(i)];
            // El otro banco solo recibe el cambio si su bloque era idéntico al del banco activo.
            if (bank == other && std::memcmp(original_.data() + base + b.offset, original_block(i), b.length) != 0) continue;
            std::memcpy(out.data() + base + b.offset, block(i), b.length);
            const std::uint16_t c = crc16_ccitt(out.data() + base + b.offset, b.length);
            wr16(out.data() + base + crc_at(i), c);
            wr16(out.data() + base + kTable + 2 * static_cast<std::uint32_t>(i), c);
            touched[static_cast<std::size_t>(bank)] = true;
        }
        if (touched[static_cast<std::size_t>(bank)])
            wr16(out.data() + base + kFooter + 14, crc16_ccitt(out.data() + base + kTable, kFooter - kTable));
    }
    // Registros ampliados: se sellan con el cierre resultante de cada banco.
    for (const ExtendedRecord* r : {&kDexRecord, &kColorRecord}) {
        const auto& kind = records_[static_cast<std::size_t>(record_index(*r))];
        const auto& active_rec = kind[static_cast<std::size_t>(active_)];
        for (int bank = 0; bank < 2; ++bank) {
            if (!valid_[static_cast<std::size_t>(bank)]) continue;
            const auto& rec = kind[static_cast<std::size_t>(bank)];
            const std::vector<std::uint8_t>* payload = nullptr;
            if (bank == active_) {
                if (rec.state == RecordState::Valid || rec.created) payload = &rec.payload;
            } else if (rec.state == RecordState::Valid) {
                // Mismo criterio que los bloques: el otro banco sigue al activo si eran iguales.
                payload = (active_rec.state == RecordState::Valid && rec.original_payload == active_rec.original_payload)
                    ? &active_rec.payload : &rec.payload;
            } else if (rec.state == RecordState::Absent && active_rec.created) {
                payload = &active_rec.payload;
            }
            if (!payload) continue;
            const bool payload_changed = bank == active_ ? (rec.created || rec.payload != rec.original_payload)
                                                         : (*payload != rec.original_payload || rec.state == RecordState::Absent);
            if (!touched[static_cast<std::size_t>(bank)] && !payload_changed) continue;
            std::uint8_t* at = out.data() + r->base + bank * r->size;
            std::memcpy(at, r->signature, 4);
            std::memcpy(at + 4, out.data() + bank_offset(bank) + kFooter, 16);
            std::memcpy(at + 20, payload->data(), payload->size());
            wr16(at + r->size - 2, crc16_ccitt(at, r->size - 2));
        }
    }
    return out;
}

}  // namespace wl::pokemon::savedit
