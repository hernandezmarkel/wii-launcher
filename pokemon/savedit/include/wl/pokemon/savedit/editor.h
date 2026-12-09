#pragma once
// SesiÃ³n de ediciÃ³n de una partida: todo se edita en memoria; el archivo solo se escribe al guardar, con copia de
// seguridad previa, comprobaciÃ³n de que no ha cambiado en disco, validaciÃ³n completa y sustituciÃ³n atÃ³mica.
// DiseÃ±ado con adaptadores: `Sav5` y `Pk5` son el formato de Blanco 2 / Negro 2; la interfaz solo usa esta sesiÃ³n.
#include "wl/pokemon/savedit/catalog.h"
#include "wl/pokemon/savedit/pk5.h"
#include "wl/pokemon/savedit/sav5.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace wl::pokemon::savedit {

struct SlotRef {
    int box = -1;  // -1: equipo; 0â€“23: cajas
    int slot = 0;  // 0â€“5 en el equipo, 0â€“29 en las cajas
    bool party() const { return box < 0; }
    bool operator==(const SlotRef& o) const { return box == o.box && slot == o.slot; }
};

struct BagEntry {
    int item = 0, count = 0;
    int pocket = 0, index = 0;  // bolsillo del guardado y posiciÃ³n
};

// Bolsillos del guardado en el orden del bloque.
struct BagPocket {
    Pocket kind;
    const char* name;
    std::uint32_t offset;
    int capacity;
    int max_count;
};
const std::array<BagPocket, 5>& bag_pockets();

struct Trainer {
    std::u16string name;
    int gender = 0, version = 0;
    std::uint16_t tid = 0, sid = 0;
    std::uint32_t money = 0, badges = 0;
    int hours = 0, minutes = 0, seconds = 0;
    int battle_points = 0;
};

enum class Severity { Info, Official, Technical };
struct Finding {
    Severity severity;
    std::string text;
};

enum class ValidationMode { Original, Randomlocke };

struct DexEntry {
    int species = 0;
    bool seen = false, caught = false;
    bool modern = false;  // especie de la expansión: se guarda en G5D1
};
struct DexForm {
    int form = 0, row = 0;  // fila de G5D1
    bool seen = false, caught = false;
};

std::string sha256_hex(const Bytes& data);
// Â¿Hay un proceso de juego de Gen5 abierto? (erronka-ports.exe --runtime gen5 â€¦ run, gen5.exe run â€¦)
bool game_process_running(std::string* detail = nullptr);
bool read_whole_file(const std::filesystem::path& path, Bytes& out, std::size_t limit = 64u << 20);

class Session {
public:
    // Abre una partida: lee el archivo una vez (no lo modifica) y valida su estructura.
    bool open(const std::filesystem::path& save_file, std::shared_ptr<const Catalog> catalog, std::string& error);
    bool opened() const { return !path_.empty(); }
    const std::filesystem::path& path() const { return path_; }
    const Catalog& catalog() const { return *catalog_; }
    const Sav5& sav() const { return sav_; }
    const std::string& original_sha256() const { return sha_; }
    ValidationMode mode() const { return catalog_->randomlocke ? ValidationMode::Randomlocke : ValidationMode::Original; }

    // --- PokÃ©mon
    int party_count() const;
    bool empty(SlotRef ref) const;
    bool damaged(SlotRef ref) const;     // checksum invÃ¡lido: se conserva y no se edita
    std::optional<Pk5> get(SlotRef ref) const;
    // Escribe un PokÃ©mon (convierte entre registro de PC y de equipo). En el equipo solo se puede ocupar la
    // siguiente plaza libre o una ocupada.
    bool put(SlotRef ref, Pk5 pk, std::string& error);
    bool remove(SlotRef ref, std::string& error);
    // Mueve o intercambia dos plazas (equipo â†” PC incluidos), respetando el lÃ­mite de seis y un PokÃ©mon que no sea
    // huevo en el equipo.
    bool move(SlotRef from, SlotRef to, std::string& error);
    std::u16string box_name(int box) const;
    // Recalcula el nivel y las estadÃ­sticas de equipo con los datos efectivos de la partida.
    void refresh_party_stats(Pk5& pk) const;
    int level_of(const Pk5& pk) const;
    std::array<int, 6> stats_of(const Pk5& pk) const;
    int max_pp(int move, int ups) const;
    Pk5 create(int species, int level, bool egg) const;
    std::vector<Finding> validate(const Pk5& pk) const;

    // --- Bolsa
    std::vector<BagEntry> bag(int pocket) const;
    bool set_bag_count(int pocket, int index, int count, std::string& error);
    bool add_bag_item(int item, int count, bool allow_key, std::string& error);
    bool remove_bag_item(int pocket, int index, bool allow_key, std::string& error);

    // --- Entrenador
    Trainer trainer() const;
    bool set_trainer(const Trainer& t, bool advanced, std::string& error);

    // --- PokÃ©dex
    std::vector<DexEntry> dex() const;   // especies seleccionables de la partida
    bool set_dex(int species, bool seen, bool caught, std::string& error);
    // Formas con fila propia por encima de 649 (las registra G5D1); las nativas se conservan sin tocar.
    std::vector<DexForm> dex_forms(int species) const;
    bool set_dex_form(int species, int form, bool seen, bool caught, std::string& error);
    bool dex_expanded_available() const;

    // --- Historial
    void checkpoint();
    bool undo();
    bool can_undo() const { return !history_.empty(); }
    void discard();
    bool changed() const { return sav_.changed(); }
    std::vector<std::string> changes() const;  // descripciÃ³n legible de lo pendiente

    // --- Guardar
    struct SaveResult {
        bool ok = false, written = false;
        std::string message;
        std::filesystem::path backup;
    };
    // `running` devuelve true si el juego estÃ¡ abierto (se comprueba antes de escribir).
    SaveResult save(const std::function<bool(std::string&)>& running);

private:
    std::uint8_t* record_ptr(SlotRef ref);
    const std::uint8_t* record_ptr(SlotRef ref) const;
    const std::uint8_t* original_record_ptr(SlotRef ref) const;
    bool write_party_count(int count);

    std::filesystem::path path_;
    std::string sha_;
    std::shared_ptr<const Catalog> catalog_;
    Sav5 sav_;
    std::vector<Sav5> history_;
};

// Copias de seguridad del editor junto a la partida (carpeta `copias-pkhex`).
struct BackupInfo {
    std::filesystem::path path;
    std::string when, sha256;
    std::uintmax_t size = 0;
};
std::filesystem::path backup_dir(const std::filesystem::path& save_file);
std::vector<BackupInfo> list_backups(const std::filesystem::path& save_file);
// Restaura una copia: valida la copia, respalda el guardado actual y sustituye de forma atÃ³mica.
Session::SaveResult restore_backup(const std::filesystem::path& save_file, const std::filesystem::path& backup,
                                   const std::function<bool(std::string&)>& running);
// Escritura atÃ³mica con verificaciÃ³n (temporal + FlushFileBuffers + MoveFileEx con WRITE_THROUGH + relectura).
bool atomic_write(const std::filesystem::path& target, const Bytes& data, std::string& error);

// --- Importar y exportar
// .pk5 estÃ¡ndar (136 bytes descifrados): solo si todos los campos caben en Blanco 2 / Negro 2 originales.
bool export_pk5(const Pk5& pk, const Catalog& c, Bytes& out, std::string& reason);
bool import_pk5(const Bytes& data, Pk5& out, std::string& error);
// .ekpk5: formato propio sin pÃ©rdidas (JSON versionado con el registro completo y los nombres del catÃ¡logo).
std::string export_ekpk5(const Pk5& pk, const Catalog& c);
// Devuelve avisos si el catÃ¡logo de origen no coincide con el de la partida actual.
bool import_ekpk5(const std::string& text, const Catalog& c, Pk5& out, std::vector<std::string>& warnings, std::string& error);
// Texto de Showdown con los nombres en espaÃ±ol de la partida.
std::string export_showdown(const Pk5& pk, const Catalog& c, int level);
bool import_showdown(const std::string& text, const Catalog& c, const Session& session, std::vector<Pk5>& out,
                     std::vector<std::string>& warnings, std::string& error);

}  // namespace wl::pokemon::savedit
