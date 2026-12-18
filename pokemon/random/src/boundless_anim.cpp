#include "wl/pokemon/rand/boundless_anim.h"

#include "wl/pokemon/rand/core.h"

#include <algorithm>
#include <iterator>
#include <limits>

namespace wl::pokemon::rand {
namespace {

constexpr auto kBoundlessSha256 = "8b97efdba76c707c024127e64f592efa21400c519dc68a172f8d890cf0227c1f";
constexpr std::size_t kModule = 844;
constexpr std::size_t kScnHeaderSize = 16;
constexpr std::size_t kManifestHeaderSize = 28;
constexpr std::size_t kRowSize = 8;

struct Move {
    std::uint16_t id;
    std::uint16_t donor;
    std::uint16_t wrapper;
};

// mapa_real.csv: id_port, donor_actual_port, wrapper_real.
constexpr Move kMoves[] = {
    {603, 482, 601},
    {605, 81, 603},
    {607, 421, 605},
    {609, 45, 607},
    {613, 348, 609},
    {614, 62, 611},
    {615, 173, 613},
    {616, 45, 615},
    {618, 93, 617},
    {621, 73, 619},
    {622, 14, 621},
    {624, 36, 623},
    {625, 16, 625},
    {626, 53, 627},
    {627, 253, 629},
    {629, 319, 631},
    {630, 14, 633},
    {631, 45, 635},
    {632, 444, 637},
    {633, 56, 639},
    {635, 145, 641},
    {636, 436, 643},
    {637, 73, 645},
    {639, 86, 647},
    {645, 86, 649},
    {646, 161, 651},
    {649, 14, 653},
    {650, 209, 655},
    {652, 522, 657},
    {653, 183, 659},
    {654, 403, 661},
    {659, 352, 663},
    {660, 89, 665},
    {661, 413, 667},
    {700, 28, 669},
    {701, 454, 671},
    {704, 242, 673},
    {708, 89, 675},
    {709, 73, 677},
    {710, 348, 679},
    {711, 22, 681},
    {716, 242, 683},
    {719, 95, 685},
    {720, 404, 687},
    {721, 7, 689},
    {722, 282, 691},
    {725, 211, 693},
    {727, 253, 695},
    {733, 337, 697},
    {734, 44, 699},
    {735, 54, 701},
    {746, 551, 703},
    {747, 158, 705},
    {748, 529, 707},
    {750, 88, 709},
    {751, 127, 711},
    {752, 354, 713},
    {756, 14, 715},
    {757, 9, 717},
    {758, 49, 719},
    {759, 25, 721},
    {792, 525, 723},
    {817, 66, 725},
    {819, 402, 727},
    {821, 121, 729},
    {822, 348, 731},
    {823, 231, 733},
    {824, 344, 735},
    {825, 525, 737},
    {826, 22, 739},
    {827, 547, 741},
    {830, 7, 743},
    {832, 110, 745},
    {834, 242, 747},
    {837, 430, 749},
    {840, 530, 751},
    {841, 408, 753},
    {844, 75, 755},
    {847, 369, 757},
    {848, 481, 759},
    {849, 242, 761},
    {850, 421, 763},
    {853, 534, 765},
    {854, 333, 767},
    {855, 64, 769},
    {856, 426, 771},
    {858, 7, 773},
    {875, 152, 775},
    {879, 223, 777},
    {892, 161, 0},
    {894, 276, 779},
    {898, 325, 781},
    {900, 231, 783},
    {902, 8, 785},
    {910, 400, 787},
    {911, 532, 789},
    {912, 547, 791},
    {913, 127, 793},
    {915, 430, 795},
    {918, 555, 797},
    {925, 450, 799},
    {926, 75, 801},
    {927, 518, 803},
    {931, 126, 805},
    {932, 348, 807},
    {936, 534, 809},
    {945, 348, 0},
    {946, 87, 811},
    {950, 521, 813},
    {953, 360, 0},
    {956, 7, 815},
    {957, 528, 817},
    {960, 482, 819},
};

struct EditionFixup { std::uint32_t offset, negra2, blanca2; };
struct SentinelFixup { std::uint32_t offset, id; };
#include "../data/boundless-anim-fixups.inc"

bool fail(std::string& error, const char* message) {
    error = message;
    return false;
}

bool has_magic(const Bytes& bytes, std::string_view magic) {
    return bytes.size() >= magic.size() && std::equal(magic.begin(), magic.end(), bytes.begin());
}

bool parse_narc(const Bytes& bytes, Narc& narc) {
    if (bytes.size() < 16 || u32(bytes, 8) != bytes.size() || u16(bytes, 14) != 3 || !narc.parse(bytes))
        return false;
    const auto image = u16(bytes, 12) + static_cast<std::size_t>(u32(bytes, u16(bytes, 12) + 4))
                       + narc.names.size();
    return u32(bytes, image + 4) == bytes.size() - image;
}

bool valid_module(const Bytes& module) {
    if (module.size() < kScnHeaderSize || !has_magic(module, "SCN1")) return false;
    const auto code_size = u32(module, 4);
    const auto scn_size = kScnHeaderSize + std::uint64_t{code_size} + 4ULL * u32(module, 8)
                          + 2ULL * u32(module, 12);
    if (scn_size > module.size()) return false;
    const auto fits = [code_size](const auto& entry) {
        return entry.offset + 4 <= code_size;
    };
    return std::all_of(std::begin(kFixups), std::end(kFixups), fits)
        && std::all_of(std::begin(kSentinels), std::end(kSentinels), fits);
}

bool rewrite_wrapper(Bytes& script, std::uint32_t old_member, std::uint16_t new_member, bool hybrid) {
    constexpr std::uint8_t end[] = {0x4D, 0x00, 0xFF, 0xFF, 0x00, 0x00};
    constexpr std::size_t tail_size = 12;
    if (script.size() < tail_size || (!hybrid && script.size() != 72)) return false;
    const auto tail = script.size() - tail_size;
    if (u16(script, tail) != 0x0100 || u32(script, tail + 2) != old_member ||
        !std::equal(std::begin(end), std::end(end), script.end() - std::size(end))) return false;
    put32(script, tail + 2, new_member);
    // Los híbridos traen dos tablas de 14 entradas: la del donante y la del B2MA. El motor
    // elige la tabla con un byte del parámetro del ataque; las dos apuntan al guion del B2MA.
    if (hybrid && script.size() >= 64 && u32(script, 0) == 2) {
        const auto entry = u32(script, 4 * 15);
        for (std::size_t i = 1; i <= 14; ++i) put32(script, 4 * i, entry);
    }
    return true;
}

bool read_file(const std::filesystem::path& path, Bytes& bytes) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::uint64_t>(size) > std::numeric_limits<std::uint32_t>::max())
        return false;
    bytes.resize(static_cast<std::size_t>(size));
    in.seekg(0);
    return static_cast<bool>(in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)));
}

}  // namespace

bool pack_boundless_animations(const Bytes& source, const Bytes& destination,
                               BoundlessAnimEdition edition, BoundlessAnimPackage& result,
                               std::string& error) {
    result = {};
    error.clear();
    Narc output;
    if (!parse_narc(destination, output)) return fail(error, "El NARC de entrada no es válido.");
    Narc donor;
    if (!parse_narc(source, donor) || donor.files.size() <= kModule)
        return fail(error, "El NARC de Boundless no es válido.");
    const auto& module = donor.files[kModule];
    if (!valid_module(module)) return fail(error, "El módulo SCN1 de Boundless no es válido.");

    constexpr auto count = std::size(kMoves);
    constexpr auto fixes = std::size(kFixups);
    constexpr auto sentinels = std::size(kSentinels);
    Bytes manifest(kManifestHeaderSize + kRowSize * (count + fixes + sentinels));
    std::copy_n("G5BM", 4, manifest.begin());
    put16(manifest, 4, 1);
    put32(manifest, 8, static_cast<std::uint32_t>(output.files.size()));
    put32(manifest, 12, static_cast<std::uint32_t>(module.size()));
    put32(manifest, 16, count);
    put32(manifest, 20, fixes);
    put32(manifest, 24, sentinels);
    output.files.push_back(module);

    BoundlessAnimPackage package;
    std::size_t row = kManifestHeaderSize;
    for (const auto& move : kMoves) {
        put16(manifest, row, move.id);
        put16(manifest, row + 2, move.donor);
        const auto move_row = row;
        row += kRowSize;
        if (move.wrapper == 0) continue;

        const bool hybrid = move.wrapper == 605 || move.wrapper == 679 ||
                            move.wrapper == 753 || move.wrapper == 811;
        const auto old_member = static_cast<std::uint32_t>(move.wrapper) + 1;
        const auto next = output.files.size();
        if (next + 3 > std::numeric_limits<std::uint16_t>::max())
            return fail(error, "El NARC de salida supera el límite de miembros.");
        Bytes wrapper = donor.files[move.wrapper];
        if (!rewrite_wrapper(wrapper, old_member, static_cast<std::uint16_t>(next + 1), hybrid)) {
            if (!hybrid) return fail(error, "Un envoltorio de Boundless no tiene el formato esperado.");
            package.hybrids_without_wrapper.push_back(move.id);
            continue;
        }
        const auto& animation = donor.files[old_member];
        if (animation.size() < 0x48 || !has_magic(animation, "B2MA") || u16(animation, 4) != 4)
            return fail(error, "Un miembro B2MA de Boundless no tiene el formato esperado.");
        put16(manifest, move_row + 4, static_cast<std::uint16_t>(next));
        put16(manifest, move_row + 6, static_cast<std::uint16_t>(next + 1));
        output.files.push_back(std::move(wrapper));
        output.files.push_back(animation);
    }

    for (const auto& fixup : kFixups) {
        put32(manifest, row, fixup.offset);
        put32(manifest, row + 4, edition == BoundlessAnimEdition::Negra2 ? fixup.negra2 : fixup.blanca2);
        row += kRowSize;
    }
    for (const auto& sentinel : kSentinels) {
        put32(manifest, row, sentinel.offset);
        put32(manifest, row + 4, sentinel.id);
        row += kRowSize;
    }
    output.files.push_back(std::move(manifest));
    std::uint64_t size = 16 + 12 + output.files.size() * 8 + output.names.size() + 8;
    for (const auto& member : output.files) size += (std::uint64_t{member.size()} + 3) & ~3ULL;
    if (size > std::numeric_limits<std::uint32_t>::max())
        return fail(error, "El NARC de salida supera el tamaño máximo.");
    package.narc = output.build();
    result = std::move(package);
    return true;
}


bool verify_boundless_rom(const std::filesystem::path& rom_path, std::string& error) {
    Bytes rom_bytes;
    if (!read_file(rom_path, rom_bytes)) return fail(error, "No se pudo leer la ROM de Boundless.");
    if (sha256_hex(rom_bytes.data(), rom_bytes.size()) != kBoundlessSha256)
        return fail(error, "El SHA-256 de la ROM no coincide con Boundless v1.0.4.");
    return true;
}

bool add_boundless_animations(NdsRom& target, const NdsRom& source, Bytes& output, std::string& error) {
    const auto code = target.game_code();
    if (code != "IRES" && code != "IRDS") return fail(error, "La ROM de destino no es Negro 2 ni Blanco 2.");
    const auto edition = code == "IRES" ? BoundlessAnimEdition::Negra2 : BoundlessAnimEdition::Blanca2;
    const auto target_id = target.file_id("a/0/6/5");
    const auto source_id = source.file_id("a/0/6/5");
    Bytes destination, donor;
    if (!target_id || !source_id || !target.read_file(*target_id, destination) || !source.read_file(*source_id, donor))
        return fail(error, "No se pudo leer a/0/6/5.");
    BoundlessAnimPackage package;
    if (!pack_boundless_animations(donor, destination, edition, package, error)) return false;
    RomPatch patch(target);
    if (!patch.replace_file(*target_id, package.narc, error)) return false;
    output = patch.serialize();
    return true;
}
bool load_boundless_anim_package(const std::filesystem::path& rom_path,
                                 const std::filesystem::path& narc_path,
                                 BoundlessAnimEdition edition, BoundlessAnimPackage& result,
                                 std::string& error) {
    result = {};
    {
        Bytes rom_bytes;
        if (!read_file(rom_path, rom_bytes)) return fail(error, "No se pudo leer la ROM de Boundless.");
        if (sha256_hex(rom_bytes.data(), rom_bytes.size()) != kBoundlessSha256)
            return fail(error, "El SHA-256 de la ROM no coincide con Boundless v1.0.4.");
    }
    NdsRom rom;
    if (!rom.open(rom_path, error)) return false;
    Bytes source, destination;
    const auto id = rom.file_id("a/0/6/5");
    if (!id || !rom.read_file(*id, source))
        return fail(error, "No se pudo leer a/0/6/5 de Boundless.");
    if (!read_file(narc_path, destination)) return fail(error, "No se pudo leer el NARC de entrada.");
    return pack_boundless_animations(source, destination, edition, result, error);
}

}  // namespace wl::pokemon::rand
