#include "mock.h"

#include <algorithm>
#include <utility>

namespace wl::pokemon::dev {

Capabilities Mock::capabilities(const Edition& edition) const {
    Capabilities c;
    if (edition.pilot) {
        c.inspect = c.install = c.update = c.cancel = c.play = true;
        c.settings = c.saves = c.cloud = c.random = c.expansion = c.dual = true;
    }
    return c;
}

bool Mock::submit(const PortRequest& request) {
    const auto* edition = find_edition(request.edition);
    if (!edition || !edition->pilot || !request.operation ||
        std::any_of(work_.begin(), work_.end(), [&](const Work& w) { return w.request.edition == request.edition; })) return false;
    // El fixture conserva la identidad de la operación. Nunca abre ni retiene una ruta de ROM.
    work_.push_back({{request.edition, request.operation, request.action, {}, request.profile_id}, scenario});
    return true;
}

bool Mock::cancel(std::string_view edition, std::uint64_t operation) {
    for (auto& work : work_)
        if (work.request.edition == edition && work.request.operation == operation &&
            (work.request.action == PortAction::Install || work.request.action == PortAction::Update)) {
            work.cancelled = true;
            return true;
        }
    return false;
}

std::vector<PortEvent> Mock::drain() { return std::exchange(events_, {}); }

void Mock::advance() {
    auto process = [this](Work& work) {
        const auto& r = work.request;
        const int step = ++work.step;
        const auto emit = [&](EventKind kind, const char* msg, std::optional<float> progress = {}) {
            events_.push_back({kind, r.edition, r.operation, msg, progress});
        };
        if (work.cancelled) {
            emit(EventKind::Cancelled, "Cancelación confirmada. Puedes reintentar.");
            return true;
        }
        if (r.action == PortAction::Inspect) {
            const std::string edition = work.scenario != Scenario::WrongEdition ? r.edition :
                r.edition == "pokemon-white-2" ? "pokemon-black-2" : "pokemon-white-2";
            events_.push_back({EventKind::Inspected, r.edition, r.operation,
                work.scenario == Scenario::WrongEdition ? "La edición detectada no coincide." : "Edición piloto verificada en el fixture.",
                {}, RomIdentity{edition, "TEST", "Inglés (fixture)", "00000000", 0, RomIdentity::Support::Supported}});
            return true;
        }
        if (r.action == PortAction::Play) {
            if (step == 1) emit(EventKind::Started, "Ejecutando demostración.");
            if (step == 4) emit(EventKind::Closing, "Cerrando demostración.");
            if (step == 5) emit(EventKind::Exited, "Demostración finalizada.");
            return step == 5;
        }
        if (step == 1) emit(EventKind::Phase, "Preparando archivos");
        if (step == 2) emit(EventKind::Phase, "Analizando funciones");
        if (step == 3) emit(EventKind::Phase, "Generando código");
        if (step == 4) emit(EventKind::Progress, "Compilando la biblioteca", 0.25f);
        if (step == 5) emit(EventKind::Progress, "Compilando la biblioteca", 0.75f);
        if (step == 6) {
            if (work.scenario == Scenario::BuildError) emit(EventKind::Failed, "Fallo sintético del compilador. Revisa el toolchain y reintenta.");
            else emit(EventKind::Ready, "Instalación de demostración verificada.");
        }
        return step == 6;
    };
    work_.erase(std::remove_if(work_.begin(), work_.end(), process), work_.end());
}

const std::vector<Species>& species() {
    static const std::vector<Species> example{
        {1,1,310,false,false,false,"Brote Prisma"}, {2,2,400,false,false,false,"Nube Coral"},
        {3,3,530,false,false,false,"Pluma Ámbar"}, {4,4,600,true,false,false,"Eco Boreal"},
        {5,5,580,false,true,false,"Isla Lumen"}, {6,5,435,false,false,false,"Vela Niebla"},
        {7,6,440,false,false,false,"Rocío Claro"}, {8,7,520,false,false,true,"Órbita Quieta"},
        {9,8,490,false,false,false,"Pico Hielo"}, {10,9,515,false,false,false,"Cometa Rosa"}
    };
    return example;
}

ProfileSnapshot profile(bool rival) {
    ProfileSnapshot result;
    result.alias = rival ? "Ámbar" : "Niebla";
    result.avatar = rival ? "Hoguera" : "Brújula";
    result.favorite = rival ? "Pluma Ámbar" : "Vela Niebla";
    result.background = "Noche en Teselia";
    result.location = "Ciudad Porcelana";
    result.activity = rival ? "Explorando" : "Preparando combate";
    result.updated_at = "24/11/2026 · 19:30";
    result.medal_dates = {"23/11/2026", "24/11/2026", {}, {}, {}, {}, {}, {}};
    result.official_wins = rival ? 0 : 1;
    result.minutes = rival ? 183 : 224;
    result.stale = false;
    for (std::size_t i = 0; i < 3u; ++i) {
        const auto& base = species()[i + (rival ? 2 : 0)];
        TeamMember member;
        member.species = base.name;
        member.nickname = i == 0 ? "Brisa" : "";
        member.types = i == 0 ? "Planta · Hada" : "Agua";
        member.ability = "Pulso solar";
        member.nature = "Serena";
        member.held = "Baya de prueba";
        member.origin = "Ruta 20";
        member.moves = {"Onda clara","Rayo corto","Remolino","Guardia"};
        member.level = 21 + static_cast<int>(i);
        member.hp = 59;
        member.max_hp = 66;
        member.friendship = 104;
        member.stats = {66, 47, 54, 61, 52, 75};
        member.iv = {18, 12, 21, 31, 17, 14};
        member.ev = {12, 21, 10, 52, 10, 31};
        result.team[i] = std::move(member);
    }
    result.captures = {{result.favorite,"Ruta 20","24/11/2026",false,false},
        {"Nube Coral","Ruta 4","23/11/2026",true,false}, {"Brote Prisma","Combate","24/11/2026",true,true}};
    return result;
}

ProfileSnapshot battle_profile(bool rival) {
    auto snapshot = profile(rival);
    snapshot.updated_at = "24/11/2026 · 19:10";
    snapshot.location.clear();
    snapshot.activity.clear();
    snapshot.captures.clear();
    for (auto& member : snapshot.team) if (member) {
        member->level = 20;
        member->origin.clear();
    }
    return snapshot;
}

std::vector<SaveSlot> saves() {
    return {{"fixture-normal","pokemon-white-2","Camino a Porcelana","",Mode::Normal,SlotState::Active,0,0,2,224,{}},
        {"fixture-dual","pokemon-black-2","Dos caminos","fixture-ambar",Mode::Dualocke,SlotState::Active,1,1,2,183,{}},
        {"fixture-random","pokemon-white-2","Caminos del norte","",Mode::Randomlocke,SlotState::Archived,2,2,1,96,{}}};
}

}  // namespace wl::pokemon::dev
