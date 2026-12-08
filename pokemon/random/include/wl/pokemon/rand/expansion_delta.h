#pragma once
// Paquete de expansión sin datos de la ROM (G5RD v1, INSTALACION_AUTOMATICA_EXPANSION.md).
//
// Un expansion.g5rp contiene archivos enteros del juego (NARC) con los datos nuevos mezclados con los del cartucho.
// Para no distribuir los del cartucho, el paquete descargable es una receta: «copia N bytes de tu ROM desde la
// posición P» o «añade estos bytes». El launcher reconstruye el expansion.g5rp con la ROM que el jugador ya ha
// seleccionado y comprueba el SHA-256 del resultado; con otra ROM (otra edición, idioma o revisión) no coincide y
// no se activa nada.
//
// Formato: "G5RD" u8 versión (1) · 3 bytes a cero · código de juego (4) · CRC32 de la ROM base (u32 LE) ·
// tamaño de la salida (u64 LE) · SHA-256 de la salida (32) · operaciones hasta FIN:
//   0x01 COPY  varint posición, varint longitud   (desde la ROM base)
//   0x02 ADD   varint longitud, bytes             (datos propios del paquete)
//   0x00 FIN
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/nds.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace wl::pokemon::rand {

struct DeltaStats {
    std::uint64_t output = 0, copied = 0, added = 0;
    std::size_t copies = 0, adds = 0;
};

// Lado del equipo (herramienta): receta de `target` a partir de la ROM base.
bool encode_expansion_delta(const std::filesystem::path& base_rom, const Bytes& target, Bytes& delta, DeltaStats& stats,
                            std::string& error);

struct DeltaHeader {
    std::string game_code;
    std::uint32_t base_crc32 = 0;
    std::uint64_t output_size = 0;
    std::string output_sha256;
};
bool read_delta_header(const Bytes& delta, DeltaHeader& header, std::string& error);

// Lado del jugador: reconstruye la salida con su ROM y comprueba tamaño y SHA-256. progress(hecho, total) puede
// devolver false para cancelar.
bool apply_expansion_delta(const std::filesystem::path& base_rom, const Bytes& delta, Bytes& output, std::string& error,
                           const std::function<bool(std::uint64_t, std::uint64_t)>& progress = {});

std::uint32_t crc32_of_file(const std::filesystem::path& file);

}  // namespace wl::pokemon::rand
