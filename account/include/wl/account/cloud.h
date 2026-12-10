#pragma once

#include "wl/account/auth.h"
#include "wl/account/save.h"
#include "wl/mods/profile_catalog.h"

namespace wl::account {

enum class SaveState { Ok, Missing, Conflict, Offline, Rejected };

struct SaveRevision {
    std::string revision_id, parent_id, device_id;
    std::string game_id, slot_id, compatibility, sha256;
    size_t byte_size = 0;
    std::string data_sha256{};  // receta de la Randomlocke (objeto aparte); vacío si no hay
};

struct HeadResult {
    SaveState state = SaveState::Rejected;
    std::string revision_id;
    int64_t version = 0;
};

struct CatalogResult {
    SaveState state = SaveState::Rejected;
    int64_t version = 0;
    mods::ProfileCatalog catalog;
};

struct RevisionSummary {
    std::string id, parent;
    size_t byte_size = 0;
    std::string created_at{}, device{}, sha256{}, data_sha256{};
};

struct HistoryResult {
    SaveState state = SaveState::Rejected;
    std::vector<RevisionSummary> revisions;
};

std::string new_id();
// Juego y hueco válidos en la nube: mp9/wiiparty con el título en 8 hex, o 'pokemon' con el UUID de la partida.
bool valid_save_coordinates(const std::string& game_id, const std::string& slot_id);
bool valid_compatibility(const std::string& compatibility);

// Ficha de una partida de Pokémon en la cuenta (tabla account_pokemon_games).
struct PokemonGameRecord {
    std::string game_uuid, edition, metadata_json, updated_at{};
};

struct PokemonGamesResult {
    SaveState state = SaveState::Rejected;
    std::vector<PokemonGameRecord> games;
};

struct BlobResult {
    SaveState state = SaveState::Rejected;
    std::string bytes;
};

class CloudClient {
public:
    CloudClient(upd::HttpClient& http, Config config);
    HeadResult head(const Session& session, const SaveTarget& target);
    HeadResult push(const Session& session, const SaveRevision& revision, const SaveBundle& bundle);
    SaveState pull(const Session& session, const SaveTarget& target, const std::string& revision_id, SaveBundle& out);
    HistoryResult history(const Session& session, const SaveTarget& target);
    CatalogResult mod_catalog(const Session& session, const std::string& game, const std::string& profile);
    CatalogResult push_mod_catalog(const Session& session, const std::string& catalog, int64_t expected_version);

    // Pokémon (migración 20261210000100): receta compartida, revisión con receta, fichas y limpieza.
    SaveState upload_blob(const Session& session, const std::string& sha256, const std::string& bytes);
    BlobResult download_blob(const Session& session, const std::string& sha256, size_t expected_size);
    HeadResult push_v2(const Session& session, const SaveRevision& revision, const SaveBundle& bundle);
    SaveState pull_v2(const Session& session, const SaveTarget& target, const std::string& revision_id,
                      SaveBundle& out, std::string& data_sha256);
    HistoryResult history_all(const Session& session, const SaveTarget& target, int limit = 40);
    PokemonGamesResult pokemon_games(const Session& session);
    SaveState put_pokemon_game(const Session& session, const PokemonGameRecord& record);
    // Retira revisiones antiguas (conserva head, `keep` recientes y puntas de rama) y borra sus objetos.
    SaveState prune(const Session& session, const SaveTarget& target, int keep, int* removed = nullptr);

private:
    upd::HttpResponse send(const Session& session, const char* method, const std::string& path,
                           std::string body, const char* mime = nullptr, size_t response_limit = 128 * 1024);

    upd::HttpClient& http_;
    const Config config_;
};

}  // namespace wl::account
