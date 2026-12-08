#pragma once
// Instalación y actualización automática de la expansión Gen5 (INSTALACION_AUTOMATICA_EXPANSION.md).
//
// El launcher descarga un índice firmado (expansion-index.json + .sig, ECDSA P-256 con la clave anclada del
// updater), elige el paquete de la edición y la ROM del jugador (código de juego y CRC32), descarga la receta
// G5RD y las tablas auxiliares, comprueba tamaño y SHA-256 de cada archivo, reconstruye expansion.g5rp con la
// ROM del jugador en una carpeta temporal y solo entonces lo activa con activate_expansion_items (que rechaza
// los paquetes con colisiones y conserva la generación anterior). Nada de esto sube datos del jugador.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace wl::pokemon::rand {

enum class PackageKind { Optional, Recommended, Required, Incompatible };
const char* package_kind_text(PackageKind kind);

struct PackageFile {
    std::string url, sha256;
    std::uint64_t size = 0;
};

struct ExpansionPackage {
    std::string id, version, date, edition, game_code;  // version: para mostrar (p. ej. «1.0 Beta 2 Hotfix 1»)
    int serial = 0;                                      // orden entre paquetes de la misma edición
    std::uint32_t rom_crc32 = 0;
    std::string min_launcher;
    int min_capacity = 0;       // capacidad del port Gen5 («expansion_capacity»)
    std::string items_sha256;   // huella del catálogo de objetos (.objetos)
    PackageKind kind = PackageKind::Optional;
    std::vector<std::string> supersedes, changelog;
    PackageFile recipe, items, abilities, palettes;
    std::uint64_t output_size = 0;
    std::string output_sha256;  // del expansion.g5rp reconstruido
    struct Differential {
        std::string from_sha256;  // expansion.g5rp instalado del que parte
        PackageFile recipe;
    };
    std::vector<Differential> differentials;
};

// Paquetes ya publicados o instalados a mano, reconocidos por la huella de su tabla de objetos.
struct KnownPackage {
    std::string id, edition, items_sha256, note;
    bool obsolete = false;  // con colisiones o retirado: se recomienda actualizar
};

struct ExpansionIndex {
    std::string published;
    std::vector<ExpansionPackage> packages;
    std::vector<KnownPackage> known;
};

// Firma, formato y límites. verify(datos, firma_hex) comprueba la firma con la clave anclada.
bool parse_expansion_index(const std::string& text, const std::string& signature_hex,
                           const std::function<bool(const std::string&, const std::string&)>& verify,
                           ExpansionIndex& out, std::string& error);

enum class ExpansionState { NoPackage, NotInstalled, UpToDate, UpdateAvailable, Obsolete, Unknown, Incompatible };

struct ExpansionStatus {
    ExpansionState state = ExpansionState::NoPackage;
    const ExpansionPackage* offer = nullptr;  // el paquete a instalar o actualizar
    std::string installed_id;                 // vacío si no se reconoce
    std::string text;                         // para la interfaz
};

struct InstalledExpansion {
    bool present = false;
    std::string patch_sha256, items_sha256;  // vacío si no hay expansión activa
    std::string package_id;                  // paquete automático que la dejó así (paquete-automatico.json)
    std::string collision;                   // objetos de la historia ocupados (paquetes anteriores a 139b)
};
InstalledExpansion inspect_installed_expansion(const std::filesystem::path& active_patch);

// compare_versions(a, b) <0, 0, >0 (la del updater).
ExpansionStatus expansion_status(const ExpansionIndex& index, const std::string& edition, const std::string& game_code,
                                 std::uint32_t rom_crc32, int capacity, const std::string& launcher_version,
                                 const InstalledExpansion& installed,
                                 const std::function<int(const std::string&, const std::string&)>& compare_versions);

// Descarga de url a part, reanudando desde offset si se puede (la del GCC, wl/pokemon/toolchain.h).
using PackageDownload = std::function<bool(const std::string& url, const std::filesystem::path& part, std::uint64_t offset,
                                           const std::function<bool(std::uint64_t, std::uint64_t)>& progress,
                                           std::string& error)>;

enum class PackagePhase { Download, Verify, Rebuild, Activate, Done };
struct PackageProgress {
    PackagePhase phase = PackagePhase::Download;
    std::uint64_t done = 0, total = 0;
};

struct PackageResult {
    bool ok = false, cancelled = false, differential = false;
    std::string error;
};

// work: carpeta de descargas y temporales (se reanuda; se limpia al terminar bien). active: la ruta que devuelve
// expansion_install_path de la edición.
PackageResult install_expansion_package(const ExpansionPackage& package, const std::filesystem::path& rom,
                                        const std::filesystem::path& active, const std::filesystem::path& work,
                                        const PackageDownload& download,
                                        const std::function<void(const PackageProgress&)>& report,
                                        const std::atomic<bool>& cancel);

}  // namespace wl::pokemon::rand
