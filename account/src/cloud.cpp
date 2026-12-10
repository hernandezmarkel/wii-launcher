#include "wl/account/cloud.h"

#include <windows.h>
#include <bcrypt.h>

#include "wl/mods/json.h"

namespace wl::account {
namespace {
using mods::Json;
constexpr auto kObjects = "/storage/v1/object/";
constexpr auto kBucket = "wiiports-saves/";

bool is_hex(const std::string& s, size_t size) {
    return s.size() == size && s.find_first_not_of("0123456789abcdef") == s.npos;
}

bool valid_target(const SaveTarget& t) {
    return valid_save_coordinates(t.game_id, t.slot_id) && valid_compatibility(t.compatibility);
}

bool catalog_coordinates(const std::string& game, const std::string& profile) {
    return (game == "mp9" || game == "wiiparty") && !profile.empty() && profile.size() <= 40 && profile != "session" &&
           profile.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == profile.npos;
}

bool valid_access(const Session& session) {
    const auto& token = session.access_token;
    return valid_user_id(session.user_id) && !token.empty() && token.size() <= 8192 &&
           token.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.") == token.npos;
}

SaveState classify(const upd::HttpResponse& result) {
    if (result.status >= 200 && result.status < 300) return SaveState::Ok;
    if (result.status == 404) return SaveState::Missing;
    if (result.status == 0 || result.status == 408 || result.status == 429 || result.status >= 500) return SaveState::Offline;
    return SaveState::Rejected;
}

bool parse(const upd::HttpResponse& response, Json& out) {
    std::string ignored;
    return mods::parse_json(response.body, out, ignored);
}

std::string object_key(const Session& session, const SaveTarget& target, const std::string& revision_id) {
    return session.user_id + "/" + target.game_id + "/" + target.slot_id + "/" + revision_id;
}

std::string filters(const Session& session, const SaveTarget& target) {
    return "&user_id=eq." + session.user_id + "&game_id=eq." + target.game_id + "&slot_id=eq." + target.slot_id;
}

std::string object_url(const std::string& key, bool authenticated_read) {
    return std::string(kObjects) + (authenticated_read ? "authenticated/" : "") + kBucket + key;
}

}  // namespace

bool valid_save_coordinates(const std::string& game_id, const std::string& slot_id) {
    if (game_id == "mp9" || game_id == "wiiparty") return is_hex(slot_id, 8);
    return game_id == "pokemon" && valid_user_id(slot_id);
}

bool valid_compatibility(const std::string& c) {
    const auto colon = c.find(':');
    if (colon < 4 || colon > 6 || colon == c.npos || c.size() - colon - 1 < 1 || c.size() - colon - 1 > 80) return false;
    for (size_t i = 0; i < colon; ++i)
        if (!((c[i] >= 'A' && c[i] <= 'Z') || (c[i] >= '0' && c[i] <= '9'))) return false;
    return c.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-", colon + 1) == c.npos;
}

std::string new_id() {
    unsigned char bytes[16]{};
    if (BCryptGenRandom(nullptr, bytes, sizeof(bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) return {};
    bytes[6] = (bytes[6] & 15) | 64;
    bytes[8] = (bytes[8] & 63) | 128;
    const char* const hex = "0123456789abcdef";
    std::string out;
    out.reserve(36);
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) out.push_back('-');
        out.push_back(hex[bytes[i] >> 4]);
        out.push_back(hex[bytes[i] & 15]);
    }
    return out;
}

CloudClient::CloudClient(upd::HttpClient& http, Config config) : http_(http), config_(std::move(config)) {}

upd::HttpResponse CloudClient::send(const Session& session, const char* method, const std::string& path,
                                   std::string body, const char* mime, size_t response_limit) {
    upd::HttpRequest req;
    req.url = config_.origin + path;
    req.method = method;
    req.body = std::move(body);
    req.max_bytes = response_limit;
    req.headers = {{"apikey", config_.public_key},{"Authorization", "Bearer " + session.access_token}};
    if (mime) req.headers.emplace_back("Content-Type", mime);
    return http_.perform(req);
}

HeadResult CloudClient::head(const Session& session, const SaveTarget& target) {
    if (!config_.valid() || !valid_access(session) || !valid_target(target)) return {};
    const auto response = send(session, "GET", "/rest/v1/account_save_heads?select=revision_id,version" + filters(session, target), {});
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, {}, 0};
    Json data;
    if (!parse(response, data) || !data.is_array() || data.size() > 1) return {};
    if (data.size() == 0) return {SaveState::Missing, {}, 0};
    const auto id = data[0]["revision_id"].str();
    const auto version = data[0]["version"].num();
    if (!valid_user_id(id) || version <= 0) return {};
    return {SaveState::Ok, id, version};
}

HeadResult CloudClient::push(const Session& session, const SaveRevision& rev, const SaveBundle& bundle) {
    const SaveTarget target{{}, rev.game_id, rev.slot_id, rev.compatibility};
    if (!config_.valid() || !valid_access(session) || !valid_target(target) ||
        !valid_user_id(rev.revision_id) || !valid_user_id(rev.device_id) ||
        (!rev.parent_id.empty() && !valid_user_id(rev.parent_id)) || rev.revision_id == rev.parent_id ||
        rev.byte_size == 0 || rev.byte_size > kMaxSaveBytes || bundle.bytes.size() != rev.byte_size ||
        !is_hex(rev.sha256, 64) || rev.sha256 != bundle.sha256 || upd::sha256_hex(bundle.bytes) != rev.sha256) return {};

    const auto key = object_key(session, target, rev.revision_id);
    const auto response = send(session, "POST", object_url(key, false), bundle.bytes, "application/octet-stream");
    auto state = classify(response);
    if (state == SaveState::Rejected) {
        // Si se perdió la respuesta de una subida anterior, solo se reutiliza el objeto idéntico.
        const auto prior = send(session, "GET", object_url(key, true), {}, nullptr, kMaxSaveBytes);
        if (classify(prior) != SaveState::Ok || prior.body.size() != rev.byte_size || upd::sha256_hex(prior.body) != rev.sha256)
            return {state, {}, 0};
        state = SaveState::Ok;
    }
    if (state != SaveState::Ok) return {state, {}, 0};

    Json rpc = Json::object();
    rpc.set("expected_head", rev.parent_id.empty() ? Json{} : Json(rev.parent_id));
    rpc.set("new_revision", rev.revision_id);
    rpc.set("save_game", rev.game_id);
    rpc.set("save_slot", rev.slot_id);
    rpc.set("content_hash", rev.sha256);
    rpc.set("content_size", static_cast<uint64_t>(rev.byte_size));
    rpc.set("port_compatibility", rev.compatibility);
    rpc.set("source_device", rev.device_id);
    const auto commit = send(session, "POST", "/rest/v1/rpc/account_commit_save", rpc.dump(), "application/json");
    state = classify(commit);
    if (state != SaveState::Ok) return {state, {}, 0};
    Json outcome;
    if (!parse(commit, outcome) || !outcome.is_object()) return {};
    const auto decision = outcome["status"].str();
    const auto current = outcome["head"].str();
    const auto version = outcome["version"].num(-1);
    if (decision == "committed" && current == rev.revision_id && version > 0) return {SaveState::Ok, current, version};
    if (decision == "conflict" && valid_user_id(current) && version > 0) return {SaveState::Conflict, current, version};
    return {};
}

SaveState CloudClient::pull(const Session& session, const SaveTarget& target, const std::string& revision_id, SaveBundle& out) {
    out = {};
    if (!config_.valid() || !valid_access(session) || !valid_target(target) || !valid_user_id(revision_id))
        return SaveState::Rejected;
    const auto key = object_key(session, target, revision_id);
    const auto response = send(session, "GET", "/rest/v1/account_save_revisions?select=sha256,byte_size,compatibility,storage_key" +
                               filters(session, target) + "&revision_id=eq." + revision_id, {});
    auto state = classify(response);
    if (state != SaveState::Ok) return state;
    Json data;
    if (!parse(response, data) || !data.is_array() || data.size() > 1) return SaveState::Rejected;
    if (!data.size()) return SaveState::Missing;
    const auto& first = data[0];
    const auto size = first["byte_size"].num();
    const auto hash = first["sha256"].str();
    if (size <= 0 || size > static_cast<int64_t>(kMaxSaveBytes) || !is_hex(hash, 64) ||
        first["compatibility"].str() != target.compatibility || first["storage_key"].str() != key)
        return SaveState::Rejected;
    auto download = send(session, "GET", object_url(key, true), {}, nullptr, static_cast<size_t>(size));
    state = classify(download);
    if (state != SaveState::Ok) return state;
    if (download.body.size() != static_cast<size_t>(size) || upd::sha256_hex(download.body) != hash)
        return SaveState::Rejected;
    out = {std::move(download.body), hash};
    return SaveState::Ok;
}



HistoryResult CloudClient::history(const Session& session, const SaveTarget& target) {
    if (!config_.valid() || !valid_access(session) || !valid_target(target)) return {};
    const auto response = send(session, "GET",
        "/rest/v1/account_save_revisions?select=revision_id,parent_revision_id,byte_size,compatibility" +
        filters(session, target) + "&compatibility=eq." + target.compatibility + "&order=created_at.desc&limit=25", {});
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, {}};
    Json rows;
    if (!parse(response, rows) || !rows.is_array() || rows.size() > 25) return {};
    HistoryResult result{SaveState::Ok, {}};
    for (const auto& row : rows.elements()) {
        const auto id = row["revision_id"].str();
        const auto parent = row["parent_revision_id"].str();
        const auto size = row["byte_size"].num();
        if (!valid_user_id(id) || (!parent.empty() && !valid_user_id(parent)) || size <= 0 ||
            size > static_cast<int64_t>(kMaxSaveBytes)) return {};
        if (row["compatibility"].str() == target.compatibility)
            result.revisions.push_back({id, parent, static_cast<size_t>(size)});
    }
    return result;
}

CatalogResult CloudClient::mod_catalog(const Session& session, const std::string& game, const std::string& profile) {
    if (!config_.valid() || !valid_access(session) || !catalog_coordinates(game, profile)) return {};
    const auto response = send(session, "GET", "/rest/v1/account_mod_profiles?select=version,catalog,sha256&user_id=eq." +
                               session.user_id + "&game_id=eq." + game + "&profile_name=eq." + profile,
                               {}, nullptr, 512 * 1024);
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, 0, {}};
    Json rows;
    if (!parse(response, rows) || !rows.is_array() || rows.size() > 1) return {};
    if (!rows.size()) return {SaveState::Missing, 0, {}};
    auto version = rows[0]["version"].num();
    auto text = rows[0]["catalog"].dump();
    const auto expected = rows[0]["sha256"].str();
    mods::ProfileCatalog catalog;
    std::string ignored;
    if (version <= 0 || !is_hex(expected, 64) || upd::sha256_hex(text) != expected ||
        !mods::parse_profile_catalog(text, catalog, ignored) || catalog.game_id != game || catalog.profile_name != profile)
        return {};
    return {SaveState::Ok, version, std::move(catalog)};
}

CatalogResult CloudClient::push_mod_catalog(const Session& session, const std::string& text, int64_t expected_version) {
    constexpr size_t kMaxCatalogBytes = 256 * 1024;
    if (!config_.valid() || !valid_access(session) || text.size() > kMaxCatalogBytes ||
        expected_version < 0 || expected_version >= 2147483647) return {};
    mods::ProfileCatalog catalog;
    std::string ignored;
    if (!mods::parse_profile_catalog(text, catalog, ignored) ||
        !catalog_coordinates(catalog.game_id, catalog.profile_name)) return {};
    Json data = Json::object();
    data.set("schema", "wii-launcher-mod-catalog");
    data.set("version", 1);
    data.set("game_id", catalog.game_id);
    data.set("base_content_id", catalog.base_content_id);
    data.set("loader", catalog.loader);
    data.set("profile", catalog.profile_name);
    Json refs = Json::array();
    for (const auto& ref : catalog.mods) refs.push(mods::serialize_mod_reference(ref));
    data.set("mods", std::move(refs));
    const auto canonical = data.dump();
    if (canonical.size() > kMaxCatalogBytes) return {};
    Json rpc = Json::object();
    rpc.set("p_game", catalog.game_id);
    rpc.set("p_profile", catalog.profile_name);
    rpc.set("p_version", expected_version);
    rpc.set("p_hash", upd::sha256_hex(canonical));
    rpc.set("p_catalog", std::move(data));
    const auto reply = send(session, "POST", "/rest/v1/rpc/account_commit_mod_catalog", rpc.dump(), "application/json");
    const auto state = classify(reply);
    if (state != SaveState::Ok) return {state, 0, {}};
    Json result;
    if (!parse(reply, result) || !result.is_object()) return {};
    const auto next = result["version"].num(-1);
    if (result["status"].str() == "conflict" && next >= 0) return {SaveState::Conflict, next, {}};
    if (result["status"].str() != "committed" || next != expected_version + 1) return {};
    return {SaveState::Ok, next, std::move(catalog)};
}

// ---- Pokémon (migración 20261210000100) ----

SaveState CloudClient::upload_blob(const Session& session, const std::string& sha, const std::string& bytes) {
    if (!config_.valid() || !valid_access(session) || !is_hex(sha, 64) || bytes.empty() || bytes.size() > kMaxSaveBytes ||
        upd::sha256_hex(bytes) != sha) return SaveState::Rejected;
    const auto key = session.user_id + "/blobs/" + sha;
    auto state = classify(send(session, "POST", object_url(key, false), bytes, "application/octet-stream"));
    if (state == SaveState::Rejected) {
        // Ya subido antes (quizá sin registrar): solo vale el objeto idéntico.
        const auto prior = send(session, "GET", object_url(key, true), {}, nullptr, kMaxSaveBytes);
        if (classify(prior) != SaveState::Ok || prior.body.size() != bytes.size() || upd::sha256_hex(prior.body) != sha)
            return SaveState::Rejected;
        state = SaveState::Ok;
    }
    if (state != SaveState::Ok) return state;
    Json rpc = Json::object();
    rpc.set("content_hash", sha);
    rpc.set("content_size", static_cast<uint64_t>(bytes.size()));
    const auto reply = send(session, "POST", "/rest/v1/rpc/account_register_blob", rpc.dump(), "application/json");
    state = classify(reply);
    if (state != SaveState::Ok) return state;
    Json outcome;
    return parse(reply, outcome) && outcome["status"].str() == "registered" ? SaveState::Ok : SaveState::Rejected;
}

BlobResult CloudClient::download_blob(const Session& session, const std::string& sha, size_t expected) {
    if (!config_.valid() || !valid_access(session) || !is_hex(sha, 64) || expected > kMaxSaveBytes) return {};
    auto response = send(session, "GET", object_url(session.user_id + "/blobs/" + sha, true), {}, nullptr,
                         expected ? expected : kMaxSaveBytes);
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, {}};
    if ((expected && response.body.size() != expected) || upd::sha256_hex(response.body) != sha) return {};
    return {SaveState::Ok, std::move(response.body)};
}

HeadResult CloudClient::push_v2(const Session& session, const SaveRevision& rev, const SaveBundle& bundle) {
    const SaveTarget target{{}, rev.game_id, rev.slot_id, rev.compatibility};
    if (!config_.valid() || !valid_access(session) || !valid_target(target) ||
        !valid_user_id(rev.revision_id) || !valid_user_id(rev.device_id) ||
        (!rev.parent_id.empty() && !valid_user_id(rev.parent_id)) || rev.revision_id == rev.parent_id ||
        (!rev.data_sha256.empty() && !is_hex(rev.data_sha256, 64)) ||
        rev.byte_size == 0 || rev.byte_size > kMaxSaveBytes || bundle.bytes.size() != rev.byte_size ||
        !is_hex(rev.sha256, 64) || rev.sha256 != bundle.sha256 || upd::sha256_hex(bundle.bytes) != rev.sha256) return {};
    const auto key = object_key(session, target, rev.revision_id);
    auto state = classify(send(session, "POST", object_url(key, false), bundle.bytes, "application/octet-stream"));
    if (state == SaveState::Rejected) {
        const auto prior = send(session, "GET", object_url(key, true), {}, nullptr, kMaxSaveBytes);
        if (classify(prior) != SaveState::Ok || prior.body.size() != rev.byte_size || upd::sha256_hex(prior.body) != rev.sha256)
            return {state, {}, 0};
        state = SaveState::Ok;
    }
    if (state != SaveState::Ok) return {state, {}, 0};
    Json rpc = Json::object();
    rpc.set("expected_head", rev.parent_id.empty() ? Json{} : Json(rev.parent_id));
    rpc.set("new_revision", rev.revision_id);
    rpc.set("save_game", rev.game_id);
    rpc.set("save_slot", rev.slot_id);
    rpc.set("content_hash", rev.sha256);
    rpc.set("content_size", static_cast<uint64_t>(rev.byte_size));
    rpc.set("port_compatibility", rev.compatibility);
    rpc.set("source_device", rev.device_id);
    rpc.set("data_blob", rev.data_sha256.empty() ? Json{} : Json(rev.data_sha256));
    const auto commit = send(session, "POST", "/rest/v1/rpc/account_commit_save_v2", rpc.dump(), "application/json");
    state = classify(commit);
    if (state != SaveState::Ok) return {state, {}, 0};
    Json outcome;
    if (!parse(commit, outcome) || !outcome.is_object()) return {};
    const auto decision = outcome["status"].str();
    const auto current = outcome["head"].str();
    const auto version = outcome["version"].num(-1);
    if (decision == "committed" && current == rev.revision_id && version > 0) return {SaveState::Ok, current, version};
    if (decision == "conflict" && valid_user_id(current) && version > 0) return {SaveState::Conflict, current, version};
    return {};
}

SaveState CloudClient::pull_v2(const Session& session, const SaveTarget& target, const std::string& revision_id,
                               SaveBundle& out, std::string& data_sha) {
    out = {};
    data_sha.clear();
    if (!config_.valid() || !valid_access(session) || !valid_target(target) || !valid_user_id(revision_id))
        return SaveState::Rejected;
    const auto key = object_key(session, target, revision_id);
    const auto response = send(session, "GET", "/rest/v1/account_save_revisions?select=sha256,byte_size,compatibility,storage_key,data_sha256,pruned_at" +
                               filters(session, target) + "&revision_id=eq." + revision_id, {});
    auto state = classify(response);
    if (state != SaveState::Ok) return state;
    Json data;
    if (!parse(response, data) || !data.is_array() || data.size() > 1) return SaveState::Rejected;
    if (!data.size() || !data[0]["pruned_at"].is_null()) return SaveState::Missing;
    const auto& first = data[0];
    const auto size = first["byte_size"].num();
    const auto hash = first["sha256"].str();
    const auto blob = first["data_sha256"].str();
    if (size <= 0 || size > static_cast<int64_t>(kMaxSaveBytes) || !is_hex(hash, 64) || (!blob.empty() && !is_hex(blob, 64)) ||
        first["compatibility"].str() != target.compatibility || first["storage_key"].str() != key)
        return SaveState::Rejected;
    auto download = send(session, "GET", object_url(key, true), {}, nullptr, static_cast<size_t>(size));
    state = classify(download);
    if (state != SaveState::Ok) return state;
    if (download.body.size() != static_cast<size_t>(size) || upd::sha256_hex(download.body) != hash) return SaveState::Rejected;
    out = {std::move(download.body), hash};
    data_sha = blob;
    return SaveState::Ok;
}

HistoryResult CloudClient::history_all(const Session& session, const SaveTarget& target, int limit) {
    if (!config_.valid() || !valid_access(session) || !valid_save_coordinates(target.game_id, target.slot_id) ||
        limit < 1 || limit > 200) return {};
    const auto response = send(session, "GET",
        "/rest/v1/account_save_revisions?select=revision_id,parent_revision_id,byte_size,created_at,device_id,sha256,data_sha256"
        "&pruned_at=is.null" + filters(session, target) + "&order=created_at.desc&limit=" + std::to_string(limit), {},
        nullptr, 512 * 1024);
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, {}};
    Json rows;
    if (!parse(response, rows) || !rows.is_array() || rows.size() > static_cast<size_t>(limit)) return {};
    HistoryResult result{SaveState::Ok, {}};
    for (const auto& row : rows.elements()) {
        RevisionSummary r{row["revision_id"].str(), row["parent_revision_id"].str(),
                          static_cast<size_t>(std::max<int64_t>(0, row["byte_size"].num())), row["created_at"].str(),
                          row["device_id"].str(), row["sha256"].str(), row["data_sha256"].str()};
        if (!valid_user_id(r.id) || (!r.parent.empty() && !valid_user_id(r.parent)) || r.byte_size == 0 ||
            r.created_at.size() > 40) return {};
        result.revisions.push_back(std::move(r));
    }
    return result;
}

PokemonGamesResult CloudClient::pokemon_games(const Session& session) {
    if (!config_.valid() || !valid_access(session)) return {};
    const auto response = send(session, "GET", "/rest/v1/account_pokemon_games?select=game_uuid,edition,metadata,updated_at&user_id=eq." +
                               session.user_id + "&order=updated_at.desc&limit=200", {}, nullptr, 4 * 1024 * 1024);
    const auto state = classify(response);
    if (state != SaveState::Ok) return {state, {}};
    Json rows;
    if (!parse(response, rows) || !rows.is_array()) return {};
    PokemonGamesResult result{SaveState::Ok, {}};
    for (const auto& row : rows.elements()) {
        PokemonGameRecord r{row["game_uuid"].str(), row["edition"].str(), row["metadata"].dump(), row["updated_at"].str()};
        if (!valid_user_id(r.game_uuid) || !row["metadata"].is_object()) return {};
        result.games.push_back(std::move(r));
    }
    return result;
}

SaveState CloudClient::put_pokemon_game(const Session& session, const PokemonGameRecord& record) {
    Json metadata;
    std::string ignored;
    if (!config_.valid() || !valid_access(session) || !valid_user_id(record.game_uuid) ||
        (record.edition != "pokemon-black-2" && record.edition != "pokemon-white-2") || record.metadata_json.size() > 60000 ||
        !mods::parse_json(record.metadata_json, metadata, ignored) || !metadata.is_object()) return SaveState::Rejected;
    // La hora de actualización la pone un disparador en el servidor.
    Json update = Json::object();
    update.set("metadata", metadata);
    auto response = send(session, "PATCH", "/rest/v1/account_pokemon_games?user_id=eq." + session.user_id +
                         "&game_uuid=eq." + record.game_uuid, update.dump(), "application/json");
    auto state = classify(response);
    if (state != SaveState::Ok) return state;
    // Un PATCH sin filas también responde 2xx: se comprueba con una lectura si la ficha existe.
    const auto check = send(session, "GET", "/rest/v1/account_pokemon_games?select=game_uuid&user_id=eq." + session.user_id +
                            "&game_uuid=eq." + record.game_uuid, {});
    state = classify(check);
    if (state != SaveState::Ok) return state;
    Json rows;
    if (parse(check, rows) && rows.is_array() && rows.size() == 1) return SaveState::Ok;
    Json insert = Json::object();
    insert.set("user_id", session.user_id);
    insert.set("game_uuid", record.game_uuid);
    insert.set("edition", record.edition);
    insert.set("metadata", metadata);
    return classify(send(session, "POST", "/rest/v1/account_pokemon_games", insert.dump(), "application/json"));
}

SaveState CloudClient::prune(const Session& session, const SaveTarget& target, int keep, int* removed) {
    if (removed) *removed = 0;
    if (!config_.valid() || !valid_access(session) || !valid_save_coordinates(target.game_id, target.slot_id)) return SaveState::Rejected;
    Json rpc = Json::object();
    rpc.set("save_game", target.game_id);
    rpc.set("save_slot", target.slot_id);
    rpc.set("keep", keep);
    const auto reply = send(session, "POST", "/rest/v1/rpc/account_prune_saves", rpc.dump(), "application/json", 1024 * 1024);
    auto state = classify(reply);
    if (state != SaveState::Ok) return state;
    Json outcome;
    if (!parse(reply, outcome) || outcome["status"].str() != "ok" || !outcome["objects"].is_array()) return SaveState::Rejected;
    Json prefixes = Json::array();
    const auto prefix = session.user_id + "/" + target.game_id + "/" + target.slot_id + "/";
    for (const auto& key : outcome["objects"].elements()) {
        const auto name = key.str();
        if (name.rfind(prefix, 0) != 0 || !valid_user_id(name.substr(prefix.size()))) return SaveState::Rejected;
        prefixes.push(name);
    }
    if (prefixes.size() == 0) return SaveState::Ok;
    Json body = Json::object();
    body.set("prefixes", std::move(prefixes));
    state = classify(send(session, "DELETE", std::string(kObjects) + "wiiports-saves", body.dump(), "application/json", 1024 * 1024));
    if (state == SaveState::Ok && removed) *removed = static_cast<int>(outcome["objects"].size());
    return state;
}

}  // namespace wl::account
