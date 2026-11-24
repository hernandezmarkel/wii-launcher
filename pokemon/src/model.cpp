#include "wl/pokemon/model.h"

#include <algorithm>
#include <limits>
#include <set>

namespace wl::pokemon {

const std::array<Edition, 9> editions{{
    {"pokemon-white-2", "Blanco 2", "Teselia", Family::Teselia2, 5, true, 0x8dc8f8},
    {"pokemon-black-2", "Negro 2", "Teselia", Family::Teselia2, 5, true, 0xe69782},
    {"pokemon-diamond", "Diamante", "Sinnoh", Family::Sinnoh, 4, false, 0x8ebafa},
    {"pokemon-pearl", "Perla", "Sinnoh", Family::Sinnoh, 4, false, 0xeaa5cf},
    {"pokemon-platinum", "Platino", "Sinnoh", Family::Platino, 4, false, 0xdac27c},
    {"pokemon-heartgold", "Oro HeartGold", "Johto", Family::Johto, 4, false, 0xebb279},
    {"pokemon-soulsilver", "Plata SoulSilver", "Johto", Family::Johto, 4, false, 0xaabbd8},
    {"pokemon-black", "Negro", "Teselia", Family::Teselia, 5, false, 0xb0aac9},
    {"pokemon-white", "Blanco", "Teselia", Family::Teselia, 5, false, 0xd4e2f0}
}};

const Edition* find_edition(std::string_view id) {
    const auto found = std::find_if(editions.begin(), editions.end(), [id](const Edition& game) { return game.id == id; });
    return found == editions.end() ? nullptr : &*found;
}
bool compatible_editions(std::string_view left, std::string_view right) {
    const auto* a = find_edition(left);
    const auto* b = find_edition(right);
    return a && b && a->family == b->family;
}

bool Installation::begin(PortAction action, std::uint64_t id) {
    if (operation || !id) return false;
    switch (action) {
        case PortAction::Inspect:
            if (state != PortState::MissingRom && state != PortState::Incompatible &&
                state != PortState::NotInstalled && state != PortState::Error) return false;
            state = PortState::Inspecting;
            rom.reset();
            break;
        case PortAction::Install:
            if (!rom || (state != PortState::NotInstalled && state != PortState::Error)) return false;
            state = PortState::Installing;
            break;
        case PortAction::Update:
            if (state != PortState::UpdateAvailable && state != PortState::Error) return false;
            state = PortState::Updating;
            break;
        case PortAction::Play:
            if (state != PortState::Ready) return false;
            break;
    }
    action_ = action;
    operation = id;
    progress.reset();
    message.clear();
    return true;
}

bool Installation::apply(const PortEvent& event) {
    if (event.kind == EventKind::Snapshot) {
        // Lectura inicial del proveedor real: nunca pisa una operación en curso ni estados transitorios.
        if (operation || event.operation || event.edition != edition || !event.state) return false;
        switch (*event.state) {
            case PortState::Unavailable: case PortState::MissingRom: case PortState::NotInstalled:
            case PortState::Ready: case PortState::UpdateAvailable: case PortState::Error: break;
            default: return false;
        }
        if (*event.state == PortState::NotInstalled && !event.rom) return false;
        state = *event.state;
        rom = event.rom;
        message = event.message;
        progress.reset();
        return true;
    }
    if (!operation || event.operation != operation || event.edition != edition) return false;
    const bool building = state == PortState::Installing || state == PortState::Updating;
    switch (event.kind) {
        case EventKind::Phase:
        case EventKind::Progress:
            if (!building) return false;
            if (event.progress && !(*event.progress >= 0.f && *event.progress <= 1.f)) return false;
            progress = event.progress;
            message = event.message;
            return true;
        case EventKind::Inspected:
            if (state != PortState::Inspecting || !event.rom) return false;
            // Experimental (otra región, p. ej. español) se puede instalar; la UI lo muestra en el mensaje.
            if (event.rom->edition == edition && event.rom->support != RomIdentity::Support::Unsupported) {
                rom = event.rom;
                state = PortState::NotInstalled;
            } else {
                state = PortState::Incompatible;
            }
            break;
        case EventKind::Ready:
            if (!building && state != PortState::Cancelling) return false;
            state = PortState::Ready;
            break;
        case EventKind::Started:
            if (action_ != PortAction::Play || state != PortState::Ready) return false;
            state = PortState::Running;
            return true;
        case EventKind::Closing:
            if (state != PortState::Running) return false;
            state = PortState::Closing;
            return true;
        case EventKind::Exited:
            if (state != PortState::Running && state != PortState::Closing) return false;
            state = PortState::Ready;
            break;
        case EventKind::Cancelled:
            if (state != PortState::Cancelling) return false;
            state = action_ == PortAction::Update ? PortState::UpdateAvailable : PortState::NotInstalled;
            break;
        case EventKind::PlayRejected:
            if (action_ != PortAction::Play || state != PortState::Ready) return false;
            break;  // El fallo pertenece a la partida, no a la instalación.
        case EventKind::Failed:
            state = PortState::Error;
            break;
        case EventKind::Snapshot:
            return false;  // tratado arriba
    }
    message = event.message;
    progress.reset();
    operation = 0;
    return true;
}

bool Installation::request_cancel() {
    if (state != PortState::Installing && state != PortState::Updating) return false;
    state = PortState::Cancelling;
    return true;
}

std::vector<std::string> validate(const DsSettings& settings) {
    std::vector<std::string> errors;
    if (settings.resolution < 0 || settings.resolution > 4) errors.emplace_back("Escala de pantalla fuera de rango.");
    for (const auto& bindings : {&settings.keyboard, &settings.gamepad}) {
        std::set<std::string> seen;
        for (const auto& binding : *bindings) {
            if (!binding.empty() && !seen.insert(binding).second) {
                errors.emplace_back("Hay dos acciones con el mismo control.");
                break;
            }
        }
    }
    return errors;
}

bool can_activate(const std::vector<SaveSlot>& slots, const SaveSlot& candidate) {
    if (candidate.id.empty() || !find_edition(candidate.edition) ||
        (candidate.mode == Mode::Dualocke && candidate.rival_id.empty())) return false;
    return std::none_of(slots.begin(), slots.end(), [&](const SaveSlot& slot) {
        return slot.id != candidate.id && slot.state == SlotState::Active &&
               slot.edition == candidate.edition && slot.mode == candidate.mode &&
               (candidate.mode != Mode::Dualocke || slot.rival_id == candidate.rival_id);
    });
}
SaveSlot inactive_copy(const SaveSlot& source, std::string new_id) {
    auto copy = source;
    copy.id = std::move(new_id);
    copy.name += " (copia)";
    copy.state = SlotState::Inactive;
    copy.rival_id.clear();
    copy.pinned = false;
    return copy;
}

MedalGate next_medal(const DualProgress& p) {
    if (p.official_pending) return MedalGate::OfficialPending;
    if (!p.player_medals || !p.rival_medals || *p.player_medals < 0 || *p.rival_medals < 0)
        return MedalGate::AwaitingSync;
    if (*p.player_medals > *p.rival_medals) return MedalGate::Gap;
    return p.online && !p.stale ? MedalGate::Allowed : MedalGate::AwaitingSync;
}
bool rules_accepted(const DualSession& session) {
    return session.invitation == Invitation::Accepted && session.rules.revision > 0 &&
           session.accepted_player == session.rules.revision && session.accepted_rival == session.rules.revision;
}
bool apply_proposal(DualSession& session, bool requires_regeneration) {
    if (!rules_accepted(session) || requires_regeneration || !session.pending_rules ||
        !session.pending_player || !session.pending_rival || session.rules.revision == std::numeric_limits<int>::max() ||
        session.pending_rules->revision != session.rules.revision + 1 ||
        !validate(session.pending_rules->battle).empty()) return false;
    session.rules = std::move(*session.pending_rules);
    session.accepted_player = session.accepted_rival = session.rules.revision;
    session.pending_rules.reset();
    session.pending_player = session.pending_rival = false;
    return true;
}
std::vector<std::string> compare(const ContentManifest& left, const ContentManifest& right, bool shared_seed) {
    std::vector<std::string> errors;
    if (!compatible_editions(left.edition, right.edition)) errors.emplace_back("Pareja de ediciones incompatible.");
    if (left.protocol != schema_version || left.protocol != right.protocol) errors.emplace_back("Protocolo incompatible.");
    if (left.rom_revision.empty() || right.rom_revision.empty()) errors.emplace_back("Revisión de edición sin verificar.");
    const auto check = [&errors](const auto& a, const auto& b, const char* message) {
        if (a.empty() || a != b) errors.emplace_back(message);
    };
    check(left.rules, right.rules, "Reglas diferentes o sin verificar.");
    check(left.content, right.content, "Contenido diferente o sin verificar.");
    check(left.runtime, right.runtime, "Runtime diferente o sin verificar.");
    check(left.algorithm, right.algorithm, "Algoritmo diferente o sin verificar.");
    check(left.catalog, right.catalog, "Catálogo diferente o sin verificar.");
    if (shared_seed) check(left.seed, right.seed, "Semilla compartida diferente o sin verificar.");
    if (!shared_seed && (left.seed.empty() || right.seed.empty())) errors.emplace_back("Falta una semilla independiente.");
    if (std::set<std::string>(left.mod_refs.begin(), left.mod_refs.end()) !=
        std::set<std::string>(right.mod_refs.begin(), right.mod_refs.end())) errors.emplace_back("Referencias de mods diferentes.");
    return errors;
}
std::vector<std::string> validate(const BattleRules& rules, std::optional<int> team, std::optional<int> rival) {
    std::vector<std::string> errors;
    if (rules.team_size < 1 || rules.team_size > 6) errors.emplace_back("El equipo admite entre 1 y 6 Pokémon.");
    if (rules.format == BattleFormat::Doubles && rules.team_size < 2)
        errors.emplace_back("Dobles requiere al menos 2 Pokémon por lado.");
    if ((team && *team < rules.team_size) || (rival && *rival < rules.team_size))
        errors.emplace_back("El equipo actual no reúne el tamaño acordado.");
    return errors;
}
bool add_result(std::vector<BattleResult>& results, const BattleResult& result) {
    if (result.id.empty() || result.status != BattleStatus::Resolved ||
        std::any_of(results.begin(), results.end(), [&](const BattleResult& old) { return old.id == result.id; })) return false;
    results.push_back(result);
    return true;
}

ProfileSnapshot rival_view(const ProfileSnapshot& snapshot, Permissions own, Permissions rival) {
    const auto mask = reciprocal(own, rival);
    auto view = snapshot;
    if (!allowed(mask, Visibility::Identity)) view.favorite.clear();
    for (auto& member : view.team) {
        if (!member) continue;
        if (!allowed(mask, Visibility::Identity)) {
            member.reset();
            continue;
        }
        if (!allowed(mask, Visibility::Stats)) {
            member->hp = member->max_hp = member->friendship = 0;
            member->stats = {};
        }
        if (!allowed(mask, Visibility::Build)) {
            member->ability.clear();
            member->nature.clear();
            member->held.clear();
            member->moves = {};
        }
        if (!allowed(mask, Visibility::Genetics)) member->iv = member->ev = {};
        if (!allowed(mask, Visibility::Origin)) member->origin.clear();
    }
    view.captures.erase(std::remove_if(view.captures.begin(), view.captures.end(), [&](Capture& capture) {
        return capture.pvp || !allowed(mask, Visibility::Identity) ||
               !allowed(mask, capture.fainted ? Visibility::Losses : Visibility::Captures);
    }), view.captures.end());
    if (!allowed(mask, Visibility::Origin)) for (auto& capture : view.captures) capture.origin.clear();
    if (!allowed(mask, Visibility::Location)) { view.location.clear(); view.activity.clear(); }
    if (!allowed(mask, Visibility::Time)) view.minutes.reset();
    return view;
}
PresenceText presence_text(const Presence& policy, const ProfileSnapshot& snapshot) {
    if (!policy.consent || snapshot.stale) return {};
    return {policy.share_location ? snapshot.location : "", policy.share_activity ? snapshot.activity : ""};
}

}  // namespace wl::pokemon
