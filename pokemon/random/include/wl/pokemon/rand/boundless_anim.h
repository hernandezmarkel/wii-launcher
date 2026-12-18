#pragma once

#include "wl/pokemon/rand/nds.h"

namespace wl::pokemon::rand {

enum class BoundlessAnimEdition { Negra2, Blanca2 };

// Centinelas G5BM v1, por dirección ascendente de autoload4:
// 1 = 0x0220FF3D, 2 = 0x022104ED (reservado, exclusivo del export 4),
// 3 = 0x022106C0, 4 = 0x02210729, 5 = 0x022107C0, 6 = 0x022107DD,
// 7 = 0x02210821, 8 = 0x02210835. Los offsets se miden desde el código
// de SCN1, que sigue a la cabecera de 16 bytes.
struct BoundlessAnimPackage {
    Bytes narc;
    std::vector<std::uint16_t> hybrids_without_wrapper;  // IDs de la expansión
};

// Empaqueta NARC en memoria. El llamante verifica el origen del donante.
bool pack_boundless_animations(const Bytes& source, const Bytes& destination,
                               BoundlessAnimEdition edition, BoundlessAnimPackage& result,
                               std::string& error);

// Verifica Boundless v1.0.4 y usa su archivo a/0/6/5 como donante.
bool load_boundless_anim_package(const std::filesystem::path& rom_path,
                                 const std::filesystem::path& narc_path,
                                 BoundlessAnimEdition edition, BoundlessAnimPackage& result,
                                 std::string& error);

// Comprueba el SHA-256 de Boundless v1.0.4.
bool verify_boundless_rom(const std::filesystem::path& rom_path, std::string& error);

// Coloca en `target` (ROM española con la expansión ya superpuesta) el a/0/6/5 con el módulo y los B2MA de
// `source` (Boundless, ya verificada). `output` recibe el G5RP completo; el hueco lo elige RomPatch.
bool add_boundless_animations(NdsRom& target, const NdsRom& source, Bytes& output, std::string& error);

}  // namespace wl::pokemon::rand
