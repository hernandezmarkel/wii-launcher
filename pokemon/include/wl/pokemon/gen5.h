#pragma once
// Proveedor real de Blanco 2 / Negro 2: conduce el ejecutable `gen5` de Gen5 Recomp por su CLI JSONL
// (docs/launcher.md del SHA fijado en docs/pokemon/bw2/BUILD.md). Cada operación corre en su propio
// hilo y proceso; la UI solo recibe PortEvent por drain(). Nunca expone rutas ni stderr en los eventos.
#include "wl/pokemon/model.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon {

struct Gen5Config {
    std::filesystem::path gen5;        // ejecutable del runtime: el propio launcher (Gen5 enlazado) o un gen5.exe de desarrollo
    std::filesystem::path cc;          // gcc de MinGW-w64; vacío = el del PATH
    std::filesystem::path data_dir;    // cachés derivadas (instalaciones); nunca guardados
    std::filesystem::path state_root;  // <state_root>/<edición>/<perfil>/save.bin y firmware.bin
    std::filesystem::path log_dir;     // stderr de cada operación, solo local
    // Antes de abrir una Randomlocke: migraciones validadas de la partida (movimientos de entrenadores). Recibe
    // la carpeta random/ de la partida y la ROM base de la instalación. Devuelve false con `message` si la partida
    // no se puede preparar con seguridad (se conserva tal cual); con true, `message` describe lo aplicado o va vacío.
    std::function<bool(const std::filesystem::path& random_dir, const std::filesystem::path& rom, std::string& message)> prepare_random;
    // Texto key=value para los informes de crash del juego (versión del launcher y de la expansión).
    std::string crash_context;
    // Argumentos que seleccionan el runtime en ese ejecutable (p. ej. {L"--runtime", L"gen5"}); vacío con gen5.exe.
    std::vector<std::wstring> gen5_args;
};

// ---- Traducción del protocolo, sin procesos (probada en wl_pokemon_tests) ----
struct Gen5Status {
    std::string cache, state, game, game_code, rom_crc32, built_with, current;
    bool has_rom = false;
};
std::optional<RomIdentity> parse_gen5_inspect(std::string_view json);
std::optional<Gen5Status> parse_gen5_status(std::string_view json);
// missing → MissingRom, not-built/outdated → UpdateAvailable, ready → Ready.
std::optional<PortState> gen5_state(const Gen5Status& status);
std::string region_name(std::string_view game_code);

struct Gen5Line {
    enum class Kind { Ignored, Step, Progress, Finished, Failed, Cancelled } kind = Kind::Ignored;
    std::string message;  // texto en español controlado por el launcher, nunca el de gen5
    std::optional<float> progress;
    std::optional<Gen5Status> status;  // en finished
    std::string diagnostic;  // detalle de failed, solo para el registro local
};
Gen5Line parse_gen5_line(std::string_view line);

// Aplica los ajustes del launcher a pc-settings.json (formato serde_json pretty de gen5) cambiando solo
// layout, fullscreen, scale y auto_continue; el resto (mandos, velocidad, zona muerta...) se conserva.
// `current` vacío = archivo inexistente. nullopt si el archivo no tiene el formato esperado: entonces no se toca.
// Sin equivalente en el runtime: táctil (siempre activo) y asignaciones (se cambian con F1 dentro del juego).
std::optional<std::string> merge_gen5_settings(std::string_view current, const DsSettings& settings);

// Perfil → nombre de carpeta seguro (sin separadores ni puntos iniciales). Vacío → "principal".
std::string profile_folder(std::string_view profile_id);

// Registros de partida (<edición>-run.log, <edición>-coliseo.log). Antes de cada partida el actual pasa a
// .prev.log y los anteriores a .prev-2.log … .prev-N.log: un cierre inesperado no se pierde aunque el jugador
// abra el juego varias veces para comprobarlo. Cada registro anterior se queda en sus últimos
// gen5_previous_log_bytes (el final es lo que explica un cierre), así la carpeta no crece sin límite.
inline constexpr std::size_t gen5_previous_logs_kept = 5;
inline constexpr std::uintmax_t gen5_previous_log_bytes = 8u * 1024 * 1024;
// k = 1 → «x-run.prev.log» (nombre de siempre); k ≥ 2 → «x-run.prev-k.log».
std::filesystem::path previous_run_log(const std::filesystem::path& log, std::size_t k);
// Rota los registros anteriores de `log`. Devuelve false si algún paso falló (la partida se abre igual).
bool rotate_run_logs(const std::filesystem::path& log, std::size_t keep = gen5_previous_logs_kept,
                     std::uintmax_t max_bytes = gen5_previous_log_bytes);

// La referencia se sustituye en una sola operación. Las partidas antiguas
// siguen cargando los archivos que copiaron al crearse.
inline constexpr auto boundless_active_file = "boundless.activa";
bool is_boundless_generation(std::string_view directory);
std::filesystem::path active_expansion_file(const std::filesystem::path& directory);
// Capacidad de los alias ampliados de una tabla G5IT v4 o v5. Las tablas antiguas devuelven 0.
int item_table_minimum_capacity(std::string_view table);
inline constexpr int gen5_dex_capacity = 132;  // captura y registro persistente con la expansión de especies

std::unique_ptr<PortAdapter> make_gen5_adapter(Gen5Config config);

}  // namespace wl::pokemon
