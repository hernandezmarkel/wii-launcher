#include "wl/pokemon/zx_import.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <initializer_list>

namespace wl::pokemon {
namespace {

using O = Option;
constexpr int kZxVersion = 322;  // 4.6.1
constexpr std::size_t kSettingsBytes = 51;

bool decode_base64(std::string_view in, std::vector<std::uint8_t>& out) {
    std::array<int, 256> value{};
    value.fill(-1);
    const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (int i = 0; i < 64; ++i) value[static_cast<unsigned char>(alphabet[i])] = i;
    std::uint32_t buffer = 0;
    int bits = 0;
    for (char ch : in) {
        if (ch == '=' || std::isspace(static_cast<unsigned char>(ch))) continue;
        const int v = value[static_cast<unsigned char>(ch)];
        if (v < 0) return false;
        buffer = (buffer << 6) | static_cast<std::uint32_t>(v);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>(buffer >> bits));
        }
    }
    return !out.empty();
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

std::uint32_t big_endian(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) << 24 | static_cast<std::uint32_t>(p[1]) << 16 |
           static_cast<std::uint32_t>(p[2]) << 8 | p[3];
}

}  // namespace

bool import_zx_settings(std::string_view data, const RandomConfig& base, ZxImport& out, std::string& error) {
    out = {};
    std::string_view text = data;
    // Archivo .rnqs: versión y longitud en 4 bytes cada una (big endian) y después la cadena.
    if (data.size() >= 8 && static_cast<unsigned char>(data[0]) == 0) {
        const auto* p = reinterpret_cast<const std::uint8_t*>(data.data());
        const auto version = big_endian(p), length = big_endian(p + 4);
        if (version != kZxVersion) {
            error = "El archivo es de otra versión de ZX (" + std::to_string(version) + "). Guárdalo con ZX 4.6.1.";
            return false;
        }
        if (length > data.size() - 8) { error = "El archivo de ajustes de ZX está incompleto."; return false; }
        text = data.substr(8, length);
    } else {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
        if (text.size() > 3 && std::isdigit(static_cast<unsigned char>(text[0])) &&
            std::isdigit(static_cast<unsigned char>(text[1])) && std::isdigit(static_cast<unsigned char>(text[2]))) {
            const int version = (text[0] - '0') * 100 + (text[1] - '0') * 10 + (text[2] - '0');
            if (version != kZxVersion) {
                error = "La cadena es de otra versión de ZX (" + std::to_string(version) + "). Cópiala desde ZX 4.6.1.";
                return false;
            }
            text.remove_prefix(3);
        }
    }
    std::vector<std::uint8_t> b;
    if (!decode_base64(text, b) || b.size() < kSettingsBytes + 1 + 8) {
        error = "No es una cadena de ajustes de ZX válida.";
        return false;
    }
    if (crc32(b.data(), b.size() - 8) != big_endian(b.data() + b.size() - 8)) {
        error = "La cadena de ajustes de ZX está dañada (la suma de comprobación no coincide).";
        return false;
    }
    const std::size_t name_length = b[kSettingsBytes];
    if (kSettingsBytes + 1 + name_length + 8 <= b.size())
        out.rom_name.assign(reinterpret_cast<const char*>(b.data() + kSettingsBytes + 1), name_length);

    RandomConfig cfg;
    cfg.edition = base.edition;
    cfg.seed = base.seed;
    cfg.expansion = base.expansion;
    cfg.preset = "custom";
    auto& skipped = out.skipped;
    const auto bit = [&](std::size_t byte, int index) { return (b[byte] >> index & 1) != 0; };
    const auto set = [&](O option, int value) { cfg[option] = value; };
    const auto skip = [&](bool active, const char* what) { if (active) skipped.emplace_back(what); };

    // ZX admite legendarios en todo: aquí también.
    set(O::Legendary, 1);
    set(O::Mythical, 1);
    // Byte 0: arreglos de evolución y nombres.
    set(O::EvoImpossible, bit(0, 0));
    skip(bit(0, 1) || bit(0, 2), "Actualizar movimientos a una generación posterior");
    set(O::TrainerNames, bit(0, 3));
    set(O::TrainerClassNames, bit(0, 4));
    set(O::EvoEasier, bit(0, 5));
    set(O::EvoNoTime, bit(0, 6));
    // Bytes 1 y 39: estadísticas base y curvas de experiencia.
    set(O::BaseStats, bit(1, 1) ? 2 : bit(1, 2) ? 1 : 0);
    set(O::BaseStatsFollow, bit(1, 0));
    set(O::BaseStatsEvoRandom, bit(1, 7));
    skip(bit(1, 5), "Actualizar estadísticas base a una generación posterior");
    set(O::ExpCurves, !bit(1, 4) ? 0 : bit(39, 0) ? 1 : bit(39, 1) ? 2 : 3);
    set(O::ExpCurve, b[46] <= 5 ? b[46] : 0);
    // Byte 2: tipos.
    set(O::Types, bit(2, 0) ? 1 : bit(2, 1) ? 2 : 0);
    set(O::ForceDualTypes, bit(2, 7));
    skip(bit(2, 3), "Modo carrera");
    // Byte 3: habilidades.
    set(O::Abilities, bit(3, 1));
    set(O::WonderGuard, !bit(3, 2));
    set(O::EvolveAbility, bit(3, 3) ? 0 : 1);
    set(O::BanTrapping, bit(3, 4));
    set(O::BanNegative, bit(3, 5));
    set(O::BanBad, bit(3, 6));
    set(O::EnsureTwoAbilities, bit(48, 6));
    set(O::CombineAbilities, bit(40, 7));
    // Bytes 4 a 10: iniciales.
    set(O::Starter, bit(4, 0) ? 3 : bit(4, 1) ? 1 : bit(4, 3) ? 4 : 0);
    if (bit(4, 0)) {
        set(O::StarterCustom1, (b[5] | b[6] << 8) + 1);
        set(O::StarterCustom2, (b[7] | b[8] << 8) + 1);
        set(O::StarterCustom3, (b[9] | b[10] << 8) + 1);
    }
    skip(bit(4, 4), "Objetos equipados de los iniciales (no existen en la Gen V)");
    // Bytes 11, 12 y 39: movimientos.
    set(O::Moves, bit(11, 0) ? 2 : bit(11, 1) ? 1 : bit(11, 3) ? 3 : 0);
    set(O::GuaranteedMoves, bit(11, 4) ? ((b[11] >> 6) & 3) + 2 : 0);
    set(O::ReorderDamaging, bit(11, 5));
    set(O::GoodDamaging, bit(12, 7) ? b[12] & 0x7F : 0);
    set(O::NoGameBreaking, bit(2, 4) || bit(39, 3));
    // Byte 25: datos de movimiento.
    set(O::MovePower, bit(25, 0));
    set(O::MoveAccuracy, bit(25, 1));
    set(O::MovePp, bit(25, 2));
    set(O::MoveTypes, bit(25, 3));
    set(O::MoveCategory, bit(25, 4));
    // Byte 26: evoluciones.
    set(O::Evolutions, bit(26, 7) ? 2 : bit(26, 1) ? 1 : 0);
    set(O::EvoSimilar, bit(26, 2));
    set(O::EvoSameType, bit(26, 3));
    set(O::EvoMaxThree, bit(26, 4));
    set(O::EvoForceChange, bit(26, 5));
    // Bytes 13, 14, 27, 36, 40, 41, 48 y 50: entrenadores.
    set(O::TrainerDifficulty, bit(13, 1) ? 3 : bit(13, 2) ? 4 : bit(13, 3) ? 4 : bit(13, 4) ? 6 : bit(13, 5) ? 7 : 0);
    skip(bit(13, 3), "Entrenadores «uniforme, historia principal»: se importa como «uniforme»");
    set(O::TrainerFullyEvolved, bit(14, 7) ? b[14] & 0x7F : 0);
    set(O::TrainerSimilar, bit(27, 0));
    set(O::TrainerTypeWeight, bit(27, 2));
    set(O::TrainerNoLegendaries, bit(27, 3));
    set(O::TrainerNoEarlyWonderGuard, bit(27, 4));
    skip(bit(27, 6), "Probabilidad de shiny en entrenadores");
    set(O::BetterMovesets, bit(27, 7));
    set(O::TrainerLevels, bit(36, 7) ? (b[36] & 0x7F) - 50 : 0);
    set(O::DoubleBattles, bit(40, 0));
    set(O::ExtrasBoss, (b[40] >> 1) & 7);
    set(O::ExtrasImportant, (b[40] >> 4) & 7);
    set(O::ExtrasRegular, b[41] & 7);
    set(O::ItemsBoss, bit(48, 0));
    set(O::ItemsImportant, bit(48, 1));
    set(O::ItemsRegular, bit(48, 2));
    set(O::ItemsConsumable, bit(48, 3));
    set(O::ItemsSensible, bit(48, 4));
    set(O::ItemsHighest, bit(48, 5));
    set(O::LeagueUnique, b[50] & 7);
    // Bytes 15, 16, 38 y 50: salvajes.
    set(O::Wild, bit(15, 1) ? 4 : bit(15, 4) ? 2 : bit(15, 5) ? 3 : 0);
    set(O::WildRestriction, bit(15, 0) ? 2 : bit(15, 3) ? 3 : bit(16, 2) ? 1 : 0);
    set(O::WildTimeBased, bit(15, 7));
    set(O::WildCatchRate, bit(16, 0) ? ((b[50] >> 3) & 7) + 1 : 0);
    set(O::WildNoLegendaries, bit(16, 1));
    set(O::WildItems, bit(16, 3));
    set(O::WildBanBadItems, bit(16, 4));
    set(O::WildShaking, bit(16, 7));
    set(O::WildLevels, bit(38, 7) ? (b[38] & 0x7F) - 50 : 0);
    // Byte 17 y 47: estáticos.
    set(O::Statics, bit(17, 1) ? 1 : bit(17, 2) ? 2 : bit(17, 3) ? 3 : 0);
    set(O::StaticLimitLegendaries, bit(17, 4));
    set(O::Static600, bit(17, 5));
    set(O::StaticLevels, bit(47, 7) ? (b[47] & 0x7F) - 50 : 0);
    // Bytes 18 a 22: MT, MO y tutores.
    set(O::TmCompatibility, bit(18, 0) ? 3 : bit(18, 1) ? 2 : bit(18, 7) ? 4 : 0);
    set(O::TmMoves, bit(18, 3));
    set(O::TmSanity, bit(18, 5));
    set(O::TmKeepField, bit(18, 6));
    set(O::TmFullHm, bit(19, 0));
    set(O::TmFollow, bit(19, 1));
    set(O::TutorFollow, bit(19, 2));
    set(O::TmGoodDamaging, bit(20, 7) ? b[20] & 0x7F : 0);
    set(O::TmNoGameBreaking, bit(39, 4));
    set(O::TutorCompatibility, bit(21, 0) ? 2 : bit(21, 1) ? 1 : bit(21, 7) ? 3 : 0);
    set(O::Tutors, bit(21, 3));
    set(O::TutorSanity, bit(21, 5));
    set(O::TutorKeepField, bit(21, 6));
    set(O::TutorGoodDamaging, bit(22, 7) ? b[22] & 0x7F : 0);
    set(O::TutorNoGameBreaking, bit(39, 5));
    // Byte 23: intercambios.
    set(O::Trades, bit(23, 0) ? 2 : bit(23, 1) ? 1 : 0);
    set(O::TradeItems, bit(23, 2));
    set(O::TradeIvs, bit(23, 3));
    set(O::TradeNicknames, bit(23, 4));
    set(O::TradeOts, bit(23, 5));
    // Bytes 24, 37, 41 y 49: objetos.
    set(O::Ground, bit(24, 0) ? 1 : bit(24, 1) ? 2 : bit(24, 4) ? 3 : 0);
    set(O::GroundBanBad, bit(24, 3));
    set(O::Shops, bit(37, 0) ? 1 : bit(37, 1) ? 2 : 0);
    set(O::ShopBanBad, bit(37, 3));
    set(O::ShopBanRegular, bit(37, 4));
    set(O::ShopBanOp, bit(37, 5));
    skip(bit(37, 6), "Equilibrar precios de las tiendas (pendiente de tu decisión)");
    set(O::ShopEvolution, bit(37, 7));
    set(O::ShopXItems, bit(41, 7));
    set(O::Pickup, bit(49, 0));
    set(O::PickupBanBad, bit(49, 2));
    // Bytes 32 a 35: ajustes varios.
    const std::uint32_t tweaks = big_endian(b.data() + 32);
    const auto tweak = [&](int shift) { return (tweaks >> shift & 1) != 0; };
    set(O::FastestText, tweak(3));
    set(O::NationalDex, tweak(7));
    set(O::UpdateTypeChart, tweak(8));
    set(O::ChallengeMode, tweak(9));
    set(O::BanLuckyEgg, tweak(12));
    set(O::NoFreeLuckyEgg, tweak(13));
    set(O::BanBigManiac, tweak(14));
    set(O::RunningShoes, tweak(18));
    set(O::NoLowHpMusic, tweak(22));
    skip(tweak(0), "Parche de EXP de Negro y Blanco");
    skip(tweak(1), "Precisión X más débil");
    skip(tweak(2), "Corregir la probabilidad de golpe crítico");
    skip(tweak(4), "Deportivas dentro de los edificios");
    skip(tweak(5), "Poción del PC aleatoria");
    skip(tweak(10), "Nombres de Pokémon en minúsculas");
    skip(tweak(11), "Tutorial de captura aleatorio");
    skip(tweak(16), "Equilibrar el nivel de los estáticos (solo Negro y Blanco)");
    skip(tweak(19), "Barras de PS y EXP más rápidas");
    skip(b[44] || b[45], "Actualizar datos a una generación posterior");
    // Bytes 28 a 31: generaciones (con «limitar Pokémon»).
    const std::uint32_t restrictions = big_endian(b.data() + 28);
    if (bit(2, 5) && (restrictions & 0x1F)) cfg.generations = static_cast<std::uint16_t>(restrictions & 0x1F);
    else cfg.generations = static_cast<std::uint16_t>(0x1F);
    skip(bit(2, 5) && (restrictions & ~0x7Fu), "Restricciones de Pokémon relacionados entre generaciones");

    out.config = std::move(cfg);
    return true;
}

namespace {
std::string encode_base64(const std::vector<std::uint8_t>& in) {
    const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    std::size_t i = 0;
    for (; i + 3 <= in.size(); i += 3) {
        const std::uint32_t v = static_cast<std::uint32_t>(in[i]) << 16 | static_cast<std::uint32_t>(in[i + 1]) << 8 | in[i + 2];
        for (int k = 3; k >= 0; --k) out += alphabet[v >> (6 * k) & 63];
    }
    if (i < in.size()) {
        std::uint32_t v = static_cast<std::uint32_t>(in[i]) << 16;
        if (i + 1 < in.size()) v |= static_cast<std::uint32_t>(in[i + 1]) << 8;
        out += alphabet[v >> 18 & 63];
        out += alphabet[v >> 12 & 63];
        out += i + 1 < in.size() ? alphabet[v >> 6 & 63] : '=';
        out += '=';
    }
    return out;
}
void put_be(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (int k = 3; k >= 0; --k) out.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
}
// Suma de la lista de nombres que trae ZX 4.6.1 (config/customnames.rncn): ZX la compara con la suya al cargar
// unos ajustes con el byte 16, bit 4 activo. Con nombres editados en ZX, ZX avisará de que no coinciden.
constexpr std::uint32_t kZxDefaultNamesChecksum = 0xE3C3388Au;
}  // namespace

ZxExport export_zx_settings(const RandomConfig& cfg) {
    ZxExport out;
    std::vector<std::uint8_t> b(kSettingsBytes, 0);
    const auto bits = [&](std::size_t byte, std::initializer_list<bool> values) {
        int i = 0;
        for (bool v : values) { if (v) b[byte] |= static_cast<std::uint8_t>(1u << i); ++i; }
    };
    const auto v = [&](O o) { return cfg[o]; };
    const auto lost = [&](bool active, const char* what) { if (active) out.lost.emplace_back(what); };
    const auto level_mod = [](int modifier) { return static_cast<std::uint8_t>((modifier ? 0x80 : 0) | (modifier + 50)); };

    bits(0, {v(O::EvoImpossible) != 0, false, false, v(O::TrainerNames) != 0, v(O::TrainerClassNames) != 0,
             v(O::EvoEasier) != 0, v(O::EvoNoTime) != 0});
    bits(1, {v(O::BaseStatsFollow) != 0, v(O::BaseStats) == 2, v(O::BaseStats) == 1, v(O::BaseStats) == 0,
             v(O::ExpCurves) != 0, false, false, v(O::BaseStatsEvoRandom) != 0});
    const bool limit = (cfg.generations & 0x1F) != 0x1F && (cfg.generations & 0x1F) != 0;
    bits(2, {v(O::Types) == 1, v(O::Types) == 2, v(O::Types) == 0, false, v(O::NoGameBreaking) != 0, limit, false,
             v(O::ForceDualTypes) != 0});
    bits(3, {v(O::Abilities) == 0, v(O::Abilities) != 0, v(O::WonderGuard) == 0, v(O::EvolveAbility) == 0,
             v(O::BanTrapping) != 0, v(O::BanNegative) != 0, v(O::BanBad) != 0, false});
    const int starter = v(O::Starter);
    bits(4, {starter == 3, starter == 1 || starter == 2, starter == 0, starter == 4});
    lost(starter == 2, "Iniciales «según potencia y etapa»: se exporta como «aleatorios»");
    for (int k = 0; k < 3; ++k) {
        const int s = starter == 3 ? v(static_cast<O>(static_cast<int>(O::StarterCustom1) + k)) - 1 : 0;
        b[5 + 2 * k] = static_cast<std::uint8_t>(std::max(s, 0) & 0xFF);
        b[6 + 2 * k] = static_cast<std::uint8_t>(std::max(s, 0) >> 8 & 0xFF);
    }
    const int moves = v(O::Moves), guaranteed = v(O::GuaranteedMoves);
    bits(11, {moves == 2, moves == 1, moves == 0, moves == 3, guaranteed != 0, v(O::ReorderDamaging) != 0});
    b[11] |= static_cast<std::uint8_t>((guaranteed ? guaranteed - 2 : 0) << 6);
    b[12] = static_cast<std::uint8_t>((v(O::GoodDamaging) ? 0x80 : 0) | v(O::GoodDamaging));
    const int trainers = v(O::TrainerDifficulty);
    bits(13, {trainers == 0, trainers >= 1 && trainers <= 3, trainers == 4, trainers == 5, trainers == 6, trainers == 7});
    lost(trainers == 1 || trainers == 2, "Entrenadores «similar» o «alta»: se exportan como «aleatorios»");
    b[14] = static_cast<std::uint8_t>((v(O::TrainerFullyEvolved) ? 0x80 : 0) | v(O::TrainerFullyEvolved));
    const int wild = v(O::Wild), restriction = v(O::WildRestriction);
    bits(15, {restriction == 2, wild == 4, restriction == 0 && wild != 1, restriction == 3, wild == 1 || wild == 2,
              wild == 3, wild == 0, v(O::WildTimeBased) != 0});
    bits(16, {v(O::WildCatchRate) != 0, v(O::WildNoLegendaries) != 0, restriction == 1 || wild == 1, v(O::WildItems) != 0,
              v(O::WildBanBadItems) != 0, false, false, v(O::WildShaking) != 0});
    const int statics = v(O::Statics);
    bits(17, {statics == 0, statics == 1, statics == 2, statics == 3, v(O::StaticLimitLegendaries) != 0, v(O::Static600) != 0});
    const int tm = v(O::TmCompatibility);
    bits(18, {tm == 1 || tm == 3, tm == 2, tm == 0, v(O::TmMoves) != 0, v(O::TmMoves) == 0, v(O::TmSanity) != 0,
              v(O::TmKeepField) != 0, tm == 4});
    bits(19, {v(O::TmFullHm) != 0, v(O::TmFollow) != 0, v(O::TutorFollow) != 0});
    b[20] = static_cast<std::uint8_t>((v(O::TmGoodDamaging) ? 0x80 : 0) | v(O::TmGoodDamaging));
    const int tutor = v(O::TutorCompatibility);
    bits(21, {tutor == 2, tutor == 1, tutor == 0, v(O::Tutors) != 0, v(O::Tutors) == 0, v(O::TutorSanity) != 0,
              v(O::TutorKeepField) != 0, tutor == 3});
    b[22] = static_cast<std::uint8_t>((v(O::TutorGoodDamaging) ? 0x80 : 0) | v(O::TutorGoodDamaging));
    const int trades = v(O::Trades);
    bits(23, {trades == 2, trades == 1, v(O::TradeItems) != 0, v(O::TradeIvs) != 0, v(O::TradeNicknames) != 0,
              v(O::TradeOts) != 0, trades == 0});
    const int ground = v(O::Ground);
    bits(24, {ground == 1, ground == 2, ground == 0, v(O::GroundBanBad) != 0, ground == 3});
    bits(25, {v(O::MovePower) != 0, v(O::MoveAccuracy) != 0, v(O::MovePp) != 0, v(O::MoveTypes) != 0, v(O::MoveCategory) != 0});
    const int evolutions = v(O::Evolutions);
    bits(26, {evolutions == 0, evolutions == 1, v(O::EvoSimilar) != 0, v(O::EvoSameType) != 0, v(O::EvoMaxThree) != 0,
              v(O::EvoForceChange) != 0, false, evolutions == 2});
    bits(27, {v(O::TrainerSimilar) != 0, true, v(O::TrainerTypeWeight) != 0, v(O::TrainerNoLegendaries) != 0,
              v(O::TrainerNoEarlyWonderGuard) != 0, false, false, v(O::BetterMovesets) != 0});
    const std::uint32_t restrictions = limit ? (cfg.generations & 0x1Fu) : 0;
    for (int k = 0; k < 4; ++k) b[28 + k] = static_cast<std::uint8_t>(restrictions >> (8 * (3 - k)));
    std::uint32_t tweaks = 0;
    const auto tweak = [&](O o, int shift) { if (v(o)) tweaks |= 1u << shift; };
    tweak(O::FastestText, 3); tweak(O::NationalDex, 7); tweak(O::UpdateTypeChart, 8); tweak(O::ChallengeMode, 9);
    tweak(O::BanLuckyEgg, 12); tweak(O::NoFreeLuckyEgg, 13); tweak(O::BanBigManiac, 14); tweak(O::RunningShoes, 18);
    tweak(O::NoLowHpMusic, 22);
    for (int k = 0; k < 4; ++k) b[32 + k] = static_cast<std::uint8_t>(tweaks >> (8 * (3 - k)));
    b[36] = level_mod(v(O::TrainerLevels));
    const int shops = v(O::Shops);
    bits(37, {shops == 1, shops == 2, shops == 0, v(O::ShopBanBad) != 0, v(O::ShopBanRegular) != 0, v(O::ShopBanOp) != 0,
              v(O::ShopBalancePrices) != 0, v(O::ShopEvolution) != 0});
    b[38] = level_mod(v(O::WildLevels));
    const int curves = v(O::ExpCurves);
    bits(39, {curves == 1, curves == 2, curves == 3, v(O::NoGameBreaking) != 0, v(O::TmNoGameBreaking) != 0,
              v(O::TutorNoGameBreaking) != 0});
    b[40] = static_cast<std::uint8_t>((v(O::DoubleBattles) ? 1 : 0) | (v(O::ExtrasBoss) & 7) << 1 |
                                      (v(O::ExtrasImportant) & 7) << 4 | (v(O::CombineAbilities) ? 0x80 : 0));
    b[41] = static_cast<std::uint8_t>((v(O::ExtrasRegular) & 7) | 0x08 | (v(O::ShopXItems) ? 0x80 : 0));
    b[42] = 0x09;  // Pokémon dominantes y aliados sin cambios (Gen VII)
    b[43] = level_mod(0);
    b[46] = static_cast<std::uint8_t>(v(O::ExpCurve));
    b[47] = level_mod(v(O::StaticLevels));
    bits(48, {v(O::ItemsBoss) != 0, v(O::ItemsImportant) != 0, v(O::ItemsRegular) != 0, v(O::ItemsConsumable) != 0,
              v(O::ItemsSensible) != 0, v(O::ItemsHighest) != 0, v(O::EnsureTwoAbilities) != 0});
    bits(49, {v(O::Pickup) != 0, v(O::Pickup) == 0, v(O::PickupBanBad) != 0});
    const int catch_level = v(O::WildCatchRate) ? v(O::WildCatchRate) : 1;
    b[50] = static_cast<std::uint8_t>((v(O::LeagueUnique) & 7) | (catch_level - 1) << 3);

    const std::string rom = cfg.edition == "pokemon-black-2" ? "Pokemon Black 2 (S)" : "Pokemon White 2 (S)";
    b.push_back(static_cast<std::uint8_t>(rom.size()));
    b.insert(b.end(), rom.begin(), rom.end());
    put_be(b, crc32(b.data(), b.size()));
    put_be(b, kZxDefaultNamesChecksum);
    const auto base64 = encode_base64(b);
    out.settings = std::to_string(kZxVersion) + base64;
    std::vector<std::uint8_t> file;
    put_be(file, kZxVersion);
    put_be(file, static_cast<std::uint32_t>(base64.size()));
    file.insert(file.end(), base64.begin(), base64.end());
    out.file.assign(file.begin(), file.end());

    // Opciones propias sin equivalente en ZX.
    lost(v(O::Progressive) != 0, "Progresión de especies");
    lost(v(O::WildDynamic) != 0, "Encuentros dinámicos (estilo Añil)");
    lost(v(O::WildRestricted) != 0, "Limitar salvajes por etapa");
    lost(v(O::TrainerExtras) != 0, "Pokémon extra de entrenadores importantes (opción propia)");
    lost(v(O::Hidden) != 0, "Sortear también la habilidad oculta");
    lost(v(O::Held) != 0 || v(O::Gifts) != 0 || v(O::Tms) != 0, "Objetos equipados, regalos y premios, MT como objetos");
    lost(v(O::BstMin) != 0 || v(O::BstMax) != 0 || !cfg.bst_exceptions.empty(), "Filtros de BST");
    lost(!cfg.species_exclude.empty() || !cfg.ability_exclude.empty() || !cfg.move_exclude.empty(), "Exclusiones de especies, habilidades o movimientos");
    lost(v(O::Legendary) == 0 || v(O::Mythical) == 0 || v(O::Ultra) == 0, "Excluir legendarios, singulares o ultraentes en todo el juego");
    lost((cfg.generations & ~0x1Fu) != 0, "Especies de la Gen VI en adelante (expansión)");
    lost(cfg.expansion, "Expansión Gen IX (megas, formas, objetos y habilidades nuevas)");
    return out;
}

}  // namespace wl::pokemon