#pragma once
// Copia de una partida de Pokémon para la nube (docs/account-sync/POKEMON_NUBE.md).
//
// Entra todo lo que hace falta para seguir la partida en otro PC salvo el run.g5rp, que se sustituye por su
// receta G5RR (run_recipe.h): save.bin (con lo editado con PKHeX), firmware.bin, random/run.json (semilla,
// configuración, edición, algoritmo y catálogo, huellas, migraciones aplicadas), las tablas propias de la partida
// (encuentros dinámicos, objetos, habilidades, iconos), el registro de migraciones y una ficha partida.json con el
// identificador permanente y los datos de la lista de partidas. Nunca entran ROM, ejecutables ni recursos de terceros.
//
// Contenedor: "WLPZ" · u32 versión (1) · u64 tamaño sin comprimir · zlib de
//   "WL-PKM-1\n" · u32 entradas · por entrada (orden por nombre): u32 largo del nombre · u32 tamaño · nombre · bytes
// La huella de la revisión es el SHA-256 del contenedor; el contenido se valida entero al abrirlo.
#include "wl/pokemon/model.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace wl::pokemon::cloud {

inline constexpr std::size_t kMaxPartidaBytes = 32u * 1024 * 1024;  // sin comprimir
inline constexpr const char* kFichaName = "partida.json";

struct Ficha {
    std::string game_uuid, edition, name;
    Mode mode = Mode::Normal;
    int icon = 0, color = 0;
    bool expansion = false;
    std::string config_json, folder;
    std::string rom_code, rom_crc32;      // compatibilidad: código de juego y CRC32 de la ROM
    std::string patch_sha256, recipe_sha256;  // run.g5rp y su receta (vacíos en partidas normales)
    std::string dump() const;          // JSON canónico
    bool parse(const std::string& text, std::string& error);
    std::string compatibility() const { return rom_code + ":" + rom_crc32; }
};

using Files = std::map<std::string, std::string>;  // ruta relativa (con /) → bytes

// Lee de la carpeta de una partida los archivos que viajan a la nube (sin run.g5rp). Lee dos veces y compara para
// no copiar un archivo a medio escribir, y exige que save.bin, si existe, pase la validación de Blanco 2/Negro 2.
bool collect_partida(const std::filesystem::path& folder, Files& files, std::string& error);

// Datos de la ficha que salen de random/run.json (romCode, CRC32 y huella del parche). false si no es Randomlocke.
bool read_run_identity(const Files& files, Ficha& ficha);

bool pack_partida(const Files& files, std::string& out, std::string& error);
bool unpack_partida(const std::string& stored, Files& files, std::string& error);

// Escribe una partida completa (archivos de la copia + run.g5rp rehecho, si lo hay) en una carpeta nueva y la
// verifica leyéndola otra vez. `run_patch` vacío = partida sin parche.
bool write_partida(const std::filesystem::path& folder, const Files& files, const std::string& run_patch, std::string& error);

// Sustituye la carpeta de una partida por otra ya escrita y verificada, conservando la anterior entera en
// `backup_root`. Un diario permite terminar o deshacer el cambio si el launcher se cierra a la mitad.
bool swap_partida(const std::filesystem::path& folder, const std::filesystem::path& staged,
                  const std::filesystem::path& backup_root, std::filesystem::path& backup, std::string& error);
// Termina o deshace un cambio interrumpido (se llama al abrir el launcher).
void recover_swaps(const std::filesystem::path& state_root);

std::string sha256(const std::string& bytes);

}  // namespace wl::pokemon::cloud
