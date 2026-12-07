#include "wl/pokemon/slots.h"

#include "wl/mods/json.h"

#include <algorithm>
#include <chrono>
#include <fstream>

namespace fs = std::filesystem;

namespace wl::pokemon {

namespace {
using mods::Json;
bool safe_id(const std::string& id) {
    return !id.empty() && id.size() <= 64 && id[0] != '.' &&
           std::all_of(id.begin(), id.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'; });
}
}  // namespace

bool SlotStore::load(std::string& error) {
    slots.clear();
    std::ifstream in(root / "slots.json", std::ios::binary);
    if (!in) return true;
    std::string text((std::istreambuf_iterator<char>(in)), {});
    Json j;
    if (!mods::parse_json(text, j, error, {1 << 20, 6, 70000, 20000}) || !j.is_object() || j["schema"].num() != 1 || !j["slots"].is_array()) {
        if (error.empty()) error = "La lista de partidas está dañada.";
        return false;
    }
    for (const auto& s : j["slots"].elements()) {
        SaveSlot slot;
        slot.id = s["id"].str();
        slot.edition = s["edition"].str();
        if (!safe_id(slot.id) || !find_edition(slot.edition)) continue;
        slot.name = s["name"].str("Partida");
        slot.mode = static_cast<Mode>(std::clamp<std::int64_t>(s["mode"].num(), 0, 2));
        slot.state = static_cast<SlotState>(std::clamp<std::int64_t>(s["state"].num(), 0, 3));
        slot.icon = static_cast<int>(s["icon"].num());
        slot.color = static_cast<int>(s["color"].num());
        slot.pinned = s["pinned"].boolean();
        slot.config_json = s["config"].str();
        slots.push_back(std::move(slot));
    }
    return true;
}

bool SlotStore::save(std::string& error) const {
    Json list = Json::array();
    for (const auto& s : slots) {
        Json o = Json::object();
        o.set("id", s.id);
        o.set("edition", s.edition);
        o.set("name", s.name);
        o.set("mode", static_cast<int>(s.mode));
        o.set("state", static_cast<int>(s.state));
        o.set("icon", s.icon);
        o.set("color", s.color);
        o.set("pinned", s.pinned);
        if (!s.config_json.empty()) o.set("config", s.config_json);
        list.push(std::move(o));
    }
    Json j = Json::object();
    j.set("schema", 1);
    j.set("slots", std::move(list));
    std::error_code ec;
    fs::create_directories(root, ec);
    const auto target = root / "slots.json";
    auto tmp = target;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << j.pretty();
        if (!out.flush()) { error = "No se pudo guardar la lista de partidas."; return false; }
    }
    fs::rename(tmp, target, ec);
    if (ec) { error = "No se pudo guardar la lista de partidas."; return false; }
    return true;
}

void SlotStore::ensure_main(const std::vector<std::string>& pilots) {
    for (const auto& edition : pilots) {
        const std::string id = std::string(main_slot_id) + "-" + edition;
        const bool has = std::any_of(slots.begin(), slots.end(), [&](const SaveSlot& s) { return s.id == id; });
        if (has) continue;
        const auto* e = find_edition(edition);
        SaveSlot main{id, edition, std::string("Aventura · ") + (e ? e->name : edition.c_str()), "", Mode::Normal, SlotState::Active, 0, 0, 0, 0, {}};
        if (!can_activate(slots, main)) main.state = SlotState::Inactive;
        slots.push_back(std::move(main));
    }
}

std::string slot_folder(const SaveSlot& slot) {
    // La aventura normal de cada edición usa la carpeta «principal» de siempre.
    return slot.id.rfind(std::string(main_slot_id) + "-", 0) == 0 ? main_slot_id : slot.id;
}

fs::path SlotStore::folder(const SaveSlot& slot) const { return root / slot.edition / slot_folder(slot); }

std::string SlotStore::new_id(std::string_view prefix) const {
    const auto now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    for (int n = 0;; ++n) {
        std::string id = std::string(prefix) + "-" + std::to_string(now) + (n ? "-" + std::to_string(n) : "");
        if (std::none_of(slots.begin(), slots.end(), [&](const SaveSlot& s) { return s.id == id; })) return id;
    }
}

bool SlotStore::duplicate(const SaveSlot& source, SaveSlot& copy, std::string& error) {
    copy = inactive_copy(source, new_id("copia"));
    std::error_code ec;
    const auto from = folder(source), to = folder(copy);
    if (fs::exists(from, ec)) {
        fs::create_directories(to.parent_path(), ec);
        fs::copy(from, to, fs::copy_options::recursive, ec);
        if (ec) { error = "No se pudo copiar la partida."; fs::remove_all(to, ec); return false; }
    }
    slots.push_back(copy);
    return true;
}

}  // namespace wl::pokemon
