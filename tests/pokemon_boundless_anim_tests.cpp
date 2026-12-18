#include "wl/pokemon/rand/boundless_anim.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace {
using namespace wl::pokemon::rand;

const Bytes kNames = {'B', 'T', 'N', 'F', 16, 0, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0};

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

Narc make_source() {
    Narc source;
    source.names = kNames;
    source.files.resize(845);
    for (std::size_t member = 601; member <= 819; member += 2) {
        const bool hybrid = member == 605 || member == 679 || member == 753 || member == 811;
        auto& wrapper = source.files[member];
        wrapper.resize(hybrid ? 128 : 72, 0x5A);
        if (hybrid) {
            put32(wrapper, 0, 2);
            for (std::size_t i = 1; i <= 14; ++i) put32(wrapper, 4 * i, 0x20);
            for (std::size_t i = 15; i <= 28; ++i) put32(wrapper, 4 * i, 0x40);
        }
        const auto tail = wrapper.size() - 12;
        put16(wrapper, tail, 0x0100);
        put32(wrapper, tail + 2, member + 1);
        put16(wrapper, tail + 6, 0x004D);
        put16(wrapper, tail + 8, 0xFFFF);
        put16(wrapper, tail + 10, 0);

        auto& animation = source.files[member + 1];
        animation.resize(0x49);
        std::copy_n("B2MA", 4, animation.begin());
        put16(animation, 4, 4);
        animation.back() = static_cast<std::uint8_t>(member);
    }
    auto& module = source.files[844];
    module.resize(16 + 0x2A00);
    std::copy_n("SCN1", 4, module.begin());
    put32(module, 4, module.size() - 16);
    return source;
}

Narc make_destination() {
    Narc destination;
    destination.names = kNames;
    destination.files = {{9, 3, 7}, {}, {2, 4, 6, 8}};
    return destination;
}

std::size_t move_row(const Bytes& manifest, std::uint16_t move) {
    for (std::size_t row = 28; row < 28 + 8 * u32(manifest, 16); row += 8) {
        if (u16(manifest, row) == move) return row;
    }
    throw std::runtime_error("Falta un movimiento en G5BM.");
}

void check_wrapper(const Narc& output, const Narc& source, std::uint16_t move, std::size_t original) {
    const auto& manifest = output.files.back();
    const auto row = move_row(manifest, move);
    const auto wrapper = u16(manifest, row + 4);
    const auto animation = u16(manifest, row + 6);
    auto expected = source.files[original];
    put32(expected, expected.size() - 10, animation);
    if (u32(expected, 0) == 2)
        for (std::size_t i = 1; i <= 14; ++i) put32(expected, 4 * i, u32(expected, 60));
    check(output.files.at(wrapper) == expected, "La reescritura modificó bytes ajenos al índice.");
    check(output.files.at(animation) == source.files[original + 1], "El B2MA cambió al copiarse.");
}

void check_manifest(const Narc& output, const Narc& source, const Narc& destination) {
    check(output.names == destination.names, "Cambió la tabla de nombres.");
    check(output.files.size() == destination.files.size() + 222, "Cantidad incorrecta de miembros.");
    check(std::equal(destination.files.begin(), destination.files.end(), output.files.begin()),
          "Cambió un miembro preexistente.");
    const auto& manifest = output.files.back();
    check(std::equal(manifest.begin(), manifest.begin() + 4, "G5BM"), "Falta la firma G5BM.");
    check(u16(manifest, 4) == 1 && u16(manifest, 6) == 0, "Versión o flags incorrectos.");
    const auto scn = u32(manifest, 8);
    check(scn == destination.files.size() && output.files.at(scn) == source.files[844],
          "SCN1 tiene un índice o contenido incorrecto.");
    check(u32(manifest, 12) == output.files[scn].size(), "Tamaño SCN1 incorrecto.");
    const auto moves = u32(manifest, 16);
    const auto fixes = u32(manifest, 20);
    const auto sentinels = u32(manifest, 24);
    check(moves == 113 && fixes == 152 && sentinels == 5, "Tamaños de tabla incorrectos.");
    check(manifest.size() == 28 + 8 * (moves + fixes + sentinels), "Tamaño G5BM incorrecto.");

    std::size_t next = scn + 1;
    std::uint16_t last_move = 0;
    for (std::size_t row = 28; row < 28 + 8 * moves; row += 8) {
        const auto move = u16(manifest, row);
        const auto wrapper = u16(manifest, row + 4);
        const auto animation = u16(manifest, row + 6);
        check(move > last_move && u16(manifest, row + 2) != 0, "Fila de movimiento incorrecta.");
        last_move = move;
        if (move == 892 || move == 945 || move == 953) {
            check(wrapper == 0 && animation == 0, "Un movimiento sin B2MA recibió miembros.");
            continue;
        }
        check(wrapper == next && animation == next + 1, "Orden incorrecto de los miembros nuevos.");
        next += 2;
    }
    check(next == output.files.size() - 1, "G5BM no quedó detrás de las animaciones.");

    const auto fix_start = 28 + 8 * moves;
    const auto sentinel_start = fix_start + 8 * fixes;
    for (const auto& range : {std::pair{fix_start, sentinel_start},
                              std::pair{sentinel_start, sentinel_start + 8 * sentinels}}) {
        std::uint32_t last = 0;
        for (auto row = range.first; row < range.second; row += 8) {
            const auto offset = u32(manifest, row);
            check(offset > last && offset % 4 == 0 && offset + 4 <= u32(output.files[scn], 4),
                  "Offset de parcheo desordenado o fuera de SCN1.");
            last = offset;
        }
    }
    std::array<std::uint32_t, 5> ids{};
    for (std::size_t i = 0; i < ids.size(); ++i)
        ids[i] = u32(manifest, sentinel_start + i * 8 + 4);
    std::sort(ids.begin(), ids.end());
    check(ids == std::array<std::uint32_t, 5>{1, 4, 6, 7, 8}, "IDs de centinela incorrectos.");
}

void test_package() {
    auto source = make_source();
    const auto destination = make_destination();
    const auto input = destination.build();
    const auto donor = source.build();
    BoundlessAnimPackage negra, blanca, repeat;
    std::string error;
    if (!pack_boundless_animations(donor, input, BoundlessAnimEdition::Negra2, negra, error))
        throw std::runtime_error(error);
    check(negra.hybrids_without_wrapper.empty(), "Se descartó un híbrido válido.");
    if (!pack_boundless_animations(donor, input, BoundlessAnimEdition::Negra2, repeat, error))
        throw std::runtime_error(error);
    check(negra.narc == repeat.narc, "El NARC no es determinista.");
    if (!pack_boundless_animations(donor, input, BoundlessAnimEdition::Blanca2, blanca, error))
        throw std::runtime_error(error);

    Narc output, other;
    check(output.parse(negra.narc) && other.parse(blanca.narc), "El empaquetador produjo un NARC inválido.");
    check_manifest(output, source, destination);
    check_manifest(other, source, destination);
    check_wrapper(output, source, 603, 601);
    check_wrapper(output, source, 607, 605);
    check(std::equal(output.files.begin(), output.files.end() - 1, other.files.begin()),
          "La edición cambió los miembros fuera del manifiesto.");
    check(output.files.back() != other.files.back(), "Las dos ediciones tienen los mismos fixups.");

    auto& hybrid = source.files[605];
    for (const auto at : {hybrid.size() - 10, hybrid.size() - 1}) {
        hybrid[at] ^= 1;
        if (!pack_boundless_animations(source.build(), input, BoundlessAnimEdition::Negra2, repeat, error))
            throw std::runtime_error(error);
        check(repeat.hybrids_without_wrapper == std::vector<std::uint16_t>{607},
              "El híbrido inválido no apareció en el informe.");
        check(other.parse(repeat.narc) && other.files.size() == output.files.size() - 2,
              "Se añadieron miembros para el híbrido inválido.");
        const auto& manifest = other.files.back();
        const auto row = move_row(manifest, 607);
        check(u16(manifest, row + 2) == 421 && u32(manifest, row + 4) == 0,
              "El híbrido inválido debe conservar solo su donante.");
        hybrid[at] ^= 1;
    }

    auto damaged = input;
    put32(damaged, 8, 0);
    check(!pack_boundless_animations(donor, damaged, BoundlessAnimEdition::Negra2, repeat, error),
          "Se aceptó un NARC de entrada inválido.");
    check(error.find("NARC de entrada") != std::string::npos, "Diagnóstico NARC incorrecto.");
}

void test_wrong_sha() {
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() /
                      ("wl-b2ma-sha-" + std::to_string(nonce) + ".nds");
    {
        std::ofstream file(path, std::ios::binary);
        check(static_cast<bool>(file << "ROM sintetica"), "No se pudo crear la ROM sintética.");
    }
    BoundlessAnimPackage result;
    std::string error;
    const auto accepted = load_boundless_anim_package(path, {}, BoundlessAnimEdition::Negra2, result, error);
    std::filesystem::remove(path);
    check(!accepted && error.find("SHA-256") != std::string::npos, "No se rechazó el SHA-256 incorrecto.");
}
}  // namespace

int main() {
    try {
        test_package();
        test_wrong_sha();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
