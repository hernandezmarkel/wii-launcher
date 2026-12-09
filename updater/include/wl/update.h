#pragma once
// Autoactualización del launcher (ADR docs/updater/02-adr-arquitectura.md).
// Sin SDL ni ImGui: lo usa la UI (app/update_ui.cpp), el aplicador (--apply-update) y los tests.
// Solo actualiza el launcher (exe, manifests, fuentes, textos). Nunca juegos, instaladores ni datos de usuario.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wl::upd {

namespace fs = std::filesystem;

// ------------------------------------------------------------------ versión (VersionProvider)

struct SemVer {
    int major = 0, minor = 0, patch = 0;
    std::string pre;  // "beta.2"; vacío = estable
    bool stable() const { return pre.empty(); }
};
bool parse_semver(const std::string& text, SemVer& out);  // admite "v" delante
int compare(const SemVer& a, const SemVer& b);             // <0, 0, >0. 1.0.0-beta.2 < 1.0.0
int compare_versions(const std::string& a, const std::string& b);  // texto inválido = el menor
std::string current_version();   // la de este exe (CMake: project VERSION + WL_VERSION_SUFFIX)
std::string update_repo();       // "dueño/repo" de GitHub fijado al compilar; vacío = updater desactivado
std::string public_key_hex();    // clave pública anclada (X||Y de P-256, 128 hex)
bool testing_build();            // -DWL_UPDATER_TESTING=ON: feed local por http://127.0.0.1 y fallos simulados

// ------------------------------------------------------------------ criptografía (CNG de Windows)

std::string sha256_hex(const std::string& data);
std::string sha256_file_hex(const fs::path& file);  // vacío si no se puede leer
bool ecdsa_verify(const std::string& public_key_hex, const std::string& data, const std::string& signature_hex);
// Solo para la herramienta wl_sign y los tests:
bool ecdsa_generate(std::string& private_key_hex, std::string& public_key_hex);
bool ecdsa_sign(const std::string& private_key_hex, const std::string& data, std::string& signature_hex);

// ------------------------------------------------------------------ manifiesto firmado (UpdateVerifier)

constexpr uint64_t kMaxManifestBytes = 64 * 1024;
constexpr uint64_t kMaxFileBytes = 64ull * 1024 * 1024;
constexpr uint64_t kMaxTotalBytes = 128ull * 1024 * 1024;
constexpr const char* kPlatform = "windows-x86_64";
constexpr const char* kAppId = "wii-launcher";  // id del feed: se conserva para que el updater de la Beta 2 lo acepte
// Ejecutable de la aplicación (Erronka Ports) y el nombre que tenía hasta la Beta 2. En el manifiesto (formato 1,
// el que entiende la Beta 2) la ruta `wii-launcher.exe` designa SIEMPRE el ejecutable principal: el updater antiguo
// lo escribe con ese nombre y el puente lo convierte en erronka-ports.exe; el updater nuevo lo escribe directamente
// como erronka-ports.exe (ver docs/pokemon/bw2/ARQUITECTURA_ERRONKA_PORTS.md).
constexpr const char* kAppExe = "erronka-ports.exe";
constexpr const char* kLegacyExe = "wii-launcher.exe";
constexpr const char* kAppName = "Erronka Ports";
fs::path self_executable();  // ruta del exe en ejecución
// Ruta en la instalación de un archivo del manifiesto: la entrada `wii-launcher.exe` va a `entry_exe`.
fs::path installed_file(const fs::path& install_dir, const std::string& manifest_path, const std::string& entry_exe = kAppExe);

struct UpdateFile {
    std::string sha256;  // 64 hex en minúsculas
    uint64_t size = 0;
    std::string asset;   // nombre del archivo en la Release
    std::string path;    // ruta relativa dentro de la carpeta del launcher, con '/'
};

struct UpdateManifest {
    int format = 0;
    std::string app, channel, version, platform, published, min_from;
    std::vector<std::string> notes;
    std::vector<UpdateFile> files;
    uint64_t total_size() const;
};

struct VerifyPolicy {
    std::string channel = "stable";  // canal elegido por el usuario
    std::string installed;           // versión instalada
    std::string highest_seen;        // mayor versión verificada vista antes (anti-replay); vacío = ninguna
    std::string public_key;          // hex
};

struct VerifyResult {
    bool ok = false;
    UpdateManifest manifest;
    std::string error;  // en español
};

// Sin verificar firma: solo formato. Lo usan verify_manifest() y la herramienta de release.
// installers = true: manifiesto de instaladores (instaladores.txt), con su propia lista de rutas.
bool parse_manifest_text(const std::string& text, UpdateManifest& out, std::string& error, bool installers = false);
// Firma + formato + app/plataforma/canal + versión + rutas + límites. Nunca lanza.
VerifyResult verify_manifest(const std::string& text, const std::string& signature_hex, const VerifyPolicy& policy);
bool allowed_update_path(const std::string& path);

// ------------------------------------------------------------------ instaladores pequeños (desde 1.0.0-beta.4)
// Manifiesto aparte (instaladores.txt + .sig) en cada Release, para que las versiones antiguas, que solo conocen las
// rutas del launcher, no rechacen la actualización. Solo instaladores/<nombre>.exe (MP9 y Wii Party); nunca juegos ni
// el instalador de Mario Kart. Va ligado a la versión: solo se acepta el de la Release de la versión instalada.
constexpr const char* kInstallersAppId = "wii-launcher-instaladores";
bool allowed_installer_path(const std::string& path);
VerifyResult verify_installers_manifest(const std::string& text, const std::string& signature_hex, const std::string& public_key,
                                        const std::string& installed_version);

struct InstallersResult {
    bool ok = true;                       // false = error (de red o de verificación); la instalación queda como estaba
    std::vector<std::string> updated;     // rutas actualizadas, p. ej. instaladores/mp9online-launcher.exe
    std::vector<std::string> busy;        // no se cambiaron porque ese instalador está abierto
    std::string error;
};
struct FeedConfig;
class HttpClient;
// Descarga, verifica y coloca los instaladores pequeños que hayan cambiado en la Release de la versión instalada.
// 404 (Release sin instaladores.txt) = nada que hacer. No toca un instalador que esté en ejecución.
InstallersResult update_installers(HttpClient& http, const FeedConfig& feed, const fs::path& install_dir,
                                   const std::string& installed_version, const std::string& public_key);
bool allowed_asset_name(const std::string& name);

// ------------------------------------------------------------------ HTTP

struct HttpRequest {
    std::string url;
    std::vector<std::pair<std::string, std::string>> headers;
    uint64_t max_bytes = kMaxManifestBytes;  // se corta (error) si la respuesta es mayor
    fs::path to_file;                        // si no está vacío, el cuerpo va a este archivo y no a body
    std::function<bool(uint64_t got, uint64_t total)> progress;  // false = cancelar
    std::string method = "GET";
    std::string body;
};

struct HttpResponse {
    int status = 0;                             // 0 = no hubo respuesta HTTP (red, DNS, TLS, timeout)
    std::string body;
    std::map<std::string, std::string> headers;  // nombres en minúsculas
    std::string error;                           // en español, sin URLs con datos personales
    bool cancelled = false;
    std::string header(const std::string& name) const;
};

// Un salto, sin seguir redirecciones (las sigue fetch() con la lista de hosts).
class HttpClient {
public:
    virtual ~HttpClient() = default;
    virtual HttpResponse get(const HttpRequest& request) = 0;
    virtual HttpResponse perform(const HttpRequest& request) {
        return request.method == "GET" && request.body.empty() ? get(request) : HttpResponse{};
    }
};
std::unique_ptr<HttpClient> make_winhttp_client();

// HTTPS a github.com, api.github.com, objects/release-assets.githubusercontent.com en el puerto 443.
// En builds de prueba, además http://127.0.0.1:<puerto>.
bool allowed_url(const std::string& url);
HttpResponse fetch(HttpClient& http, HttpRequest request, int max_redirects = 5);

// ------------------------------------------------------------------ feed (ReleaseFeed)

struct FeedConfig {
    std::string repo;        // "dueño/repo"
    std::string channel = "stable";
    std::string feed_base;   // solo pruebas: "http://127.0.0.1:8765/" (estructura en docs/updater/04-publicacion.md)
    std::string beta_etag;   // caché de la API de releases (canal beta)
    std::string beta_tag;
};

enum class CheckKind { UpToDate, Available, NoReleases, RateLimited, Error };

struct CheckResult {
    CheckKind kind = CheckKind::Error;
    UpdateManifest manifest;
    std::string manifest_text, signature;  // tal como se verificaron (se guardan en staging)
    std::string error;
    int http_status = 0;
    int retry_after_s = 0;
    std::string beta_etag, beta_tag;  // para guardar en preferencias
};

CheckResult check_for_update(HttpClient& http, const FeedConfig& feed, const VerifyPolicy& policy);
std::string asset_url(const FeedConfig& feed, const std::string& version, const std::string& asset);

// ------------------------------------------------------------------ descarga (UpdateDownloader)

struct DownloadProgress {
    std::atomic<uint64_t> done{0};
    std::atomic<uint64_t> total{0};
    std::atomic<bool> cancel{false};
};

// Descarga a staging solo los archivos cuyo hash difiere del instalado, verifica tamaño y SHA-256 y guarda el
// manifiesto firmado. true si staging queda completo y verificado.
bool download_update(HttpClient& http, const FeedConfig& feed, const CheckResult& check, const fs::path& install_dir,
                     const fs::path& staging, DownloadProgress& progress, std::string& error);
// Vuelve a verificar staging contra su manifiesto firmado (lo hace el aplicador antes de tocar nada).
VerifyResult verify_staging(const fs::path& staging, const VerifyPolicy& policy, std::string& error);

// ------------------------------------------------------------------ instalación (UpdateInstaller)

fs::path updates_dir();  // %LOCALAPPDATA%\WiiLauncher\updates

// Cerrojo entre procesos (updates\.lock): una sola descarga o instalación a la vez, aunque haya dos ventanas.
class UpdateLock {
public:
    UpdateLock() = default;
    UpdateLock(const UpdateLock&) = delete;
    UpdateLock& operator=(const UpdateLock&) = delete;
    ~UpdateLock() { release(); }
    bool acquire(int wait_ms = 0);
    void release();
    bool held() const { return handle_ != nullptr; }

private:
    void* handle_ = nullptr;
};

bool folder_writable(const fs::path& dir);
int other_launcher_instances(const fs::path& exe, unsigned long ignore_pid);  // misma ruta de exe (cualquier nombre)

struct ApplyArgs {
    fs::path staging, target, journal;
    unsigned long wait_pid = 0;
    int health_timeout_ms = 60000;
    std::string exe = kAppExe;  // ejecutable principal de la instalación (--exe); el aplicador de la Beta 2 no lo pasa
};
// Proceso aplicador (copia del exe actual). Devuelve el código de salida.
int run_apply(const ApplyArgs& args);
// Al arrancar: si hay un diario a medias y ningún aplicador vivo, deshace. Devuelve un mensaje para la UI o vacío.
std::string recover_interrupted_update();
// El exe nuevo, tras su primer fotograma con --post-update <diario>.
void report_health(const fs::path& journal);
// Lanza el aplicador y devuelve true si arrancó (el launcher debe cerrarse a continuación).
bool start_apply(const fs::path& staging, const fs::path& install_dir, std::string& error);

// ------------------------------------------------------------------ transición desde WiiLauncher (puente)

// Este binario se ejecuta con el nombre antiguo (wii-launcher.exe): lo ha colocado el updater de la Beta 2 o
// el usuario abre el exe de siempre. Coloca erronka-ports.exe (solo si falta, o si `authoritative`: recién
// instalado por el updater), lo arranca con `args` y, con `journal`, espera a que informe de salud antes de
// devolver (el aplicador antiguo vigila este proceso). Devuelve el código de salida para main().
int run_legacy_bridge(const std::vector<std::wstring>& args, const fs::path& journal, bool authoritative);
// Desde erronka-ports.exe: si junto a él queda wii-launcher.exe y nadie lo usa ni hay una actualización en curso,
// redirige los accesos directos del usuario (Escritorio, menú Inicio, barra de tareas) y lo retira. Si algo no se
// puede redirigir, no lo borra. Devuelve un resumen para el registro (vacío si no había nada que hacer).
std::string retire_legacy_executable();

// ------------------------------------------------------------------ registro (UpdateTelemetry, solo local)

void log(const std::string& line);  // %LOCALAPPDATA%\WiiLauncher\updater.log, sin rutas personales
std::string redact(const std::string& text);

}
