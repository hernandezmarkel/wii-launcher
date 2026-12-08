#pragma once
// GCC portátil gestionado por el launcher para los ports que compilan código (Gen5, Mario Party 9...).
// Vive en %LOCALAPPDATA%\WiiLauncher\toolchains, compartido entre ports; no pide permisos de administrador,
// no toca el PATH y no abre ninguna consola. La descarga es de una versión fija con SHA-256 comprobado,
// se puede cancelar y se reanuda; la instalación se hace en una carpeta temporal y solo se da por buena
// cuando gcc.exe responde.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace wl::pokemon {

struct ToolchainSpec {
    std::string id;          // carpeta de instalación, p. ej. "mingw-20.0"
    std::string name;        // para la interfaz
    std::string url;
    std::string sha256;      // del archivo descargado, en minúsculas
    std::uint64_t size = 0;  // bytes del archivo descargado
    std::string file;        // nombre del archivo descargado
    std::string gcc;         // ruta relativa de gcc.exe dentro de la instalación
    std::string version;     // lo que debe decir «gcc -dumpfullversion»
};

// MinGW-w64 GCC 15.2 de nuwen.net (Stephan T. Lavavej), el mismo que instala Mario Party 9.
const ToolchainSpec& default_gcc_toolchain();

enum class ToolchainPhase { Download, Verify, Extract, Check, Done };

struct ToolchainProgress {
    ToolchainPhase phase = ToolchainPhase::Download;
    std::uint64_t done = 0;
    std::uint64_t total = 0;  // 0 = sin total conocido
};

// Descarga url en part (que puede existir ya con «offset» bytes: hay que continuar desde ahí si el servidor lo
// admite, o empezar de cero). progress devuelve false para cancelar. Devuelve false con un error en español.
using ToolchainDownload = std::function<bool(const std::string& url, const std::filesystem::path& part,
                                             std::uint64_t offset,
                                             const std::function<bool(std::uint64_t, std::uint64_t)>& progress,
                                             std::string& error)>;

struct ToolchainResult {
    bool ok = false;
    bool cancelled = false;
    std::filesystem::path gcc;
    std::string error;
};

class GccToolchain {
public:
    // root vacío = %LOCALAPPDATA%\WiiLauncher\toolchains
    explicit GccToolchain(std::filesystem::path root = {}, ToolchainSpec spec = default_gcc_toolchain());

    const ToolchainSpec& spec() const { return spec_; }
    const std::filesystem::path& root() const { return root_; }
    // gcc.exe si la instalación está completa y marcada; vacío si no.
    std::filesystem::path installed_gcc() const;
    // Descarga (o reanuda), verifica, extrae y comprueba. Si ya está instalado, solo lo devuelve.
    ToolchainResult install(const ToolchainDownload& download, const std::function<void(const ToolchainProgress&)>& report,
                            const std::atomic<bool>& cancel) const;
    // Restos de instalaciones interrumpidas (carpetas temporales); la descarga parcial se conserva para reanudar.
    void clean_leftovers() const;

private:
    std::filesystem::path root_;
    ToolchainSpec spec_;
};

std::filesystem::path default_toolchain_root();
std::string toolchain_sha256(const std::filesystem::path& file);

}  // namespace wl::pokemon
