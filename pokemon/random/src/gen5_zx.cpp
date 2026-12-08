#include "gen5_zx.h"

#include "gen5_code.h"
#include "wl/pokemon/rand/expansion.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <set>

namespace wl::pokemon::rand::zx {

namespace {

using O = Option;

template <std::size_t N> bool among(const int (&a)[N], int x) { return std::find(std::begin(a), std::end(a), x) != std::end(a); }
bool in(int x, int from, int to) { return x >= from && x <= to; }

Bytes* row(Narc& n, int id) {
    return id >= 0 && static_cast<std::size_t>(id) < n.files.size() && n.files[static_cast<std::size_t>(id)].size() >= 76
        ? &n.files[static_cast<std::size_t>(id)] : nullptr;
}

const SpeciesEntry* species_of(const Gen5Catalog& c, int id) {
    const auto found = std::lower_bound(c.species.begin(), c.species.end(), id,
        [](const SpeciesEntry& e, int n) { return e.id < n; });
    return found != c.species.end() && found->id == id ? &*found : nullptr;
}

// Reparte `total` entre seis estadísticas al azar, cada una entre `low` y 255.
std::array<int, 6> spread(Rng& rng, int total, int low) {
    std::array<int, 6> out{};
    std::array<std::uint32_t, 6> weight{};
    std::uint64_t sum = 0;
    for (auto& w : weight) { w = 250 + rng.below(1000); sum += w; }
    const int free = std::max(0, total - 6 * low);
    int used = 0;
    for (int i = 0; i < 6; ++i) {
        out[static_cast<std::size_t>(i)] = std::min(255, low + static_cast<int>(free * weight[static_cast<std::size_t>(i)] / sum));
        used += out[static_cast<std::size_t>(i)];
    }
    for (int guard = 0; used < total && guard < 4096; ++guard) {
        auto& s = out[rng.below(6)];
        if (s < 255) { ++s; ++used; }
    }
    return out;
}

// Suma `delta` puntos a `stats` al azar, sin pasar de 255.
void add_random(Rng& rng, std::array<int, 6>& stats, int delta) {
    for (int guard = 0; delta > 0 && guard < 4096; ++guard) {
        auto& s = stats[rng.below(6)];
        if (s < 255) { ++s; --delta; }
    }
}

std::array<int, 6> read_stats(const Bytes& p) {
    std::array<int, 6> s{};
    for (int i = 0; i < 6; ++i) s[static_cast<std::size_t>(i)] = p[static_cast<std::size_t>(kStatsAt + i)];
    return s;
}
void write_stats(Bytes& p, const std::array<int, 6>& s) {
    for (int i = 0; i < 6; ++i) p[static_cast<std::size_t>(kStatsAt + i)] = static_cast<std::uint8_t>(std::clamp(s[static_cast<std::size_t>(i)], 1, 255));
}

// Especies del catálogo ordenadas por etapa (primero las bases) y su preevolución.
std::vector<const SpeciesEntry*> by_stage(const Gen5Catalog& c) {
    std::vector<const SpeciesEntry*> out;
    for (const auto& s : c.species) out.push_back(&s);
    std::stable_sort(out.begin(), out.end(), [](auto* a, auto* b) { return a->stage < b->stage; });
    return out;
}
std::map<int, int> parents(const Gen5Catalog& c, const Narc& evolutions) {
    std::map<int, int> parent;
    for (const auto& s : c.species) {
        if (static_cast<std::size_t>(s.id) >= evolutions.files.size()) continue;
        const auto& e = evolutions.files[static_cast<std::size_t>(s.id)];
        for (int k = 0; k < kEvoEntries && k * kEvoSize + kEvoSize <= static_cast<int>(e.size()); ++k) {
            const int method = u16(e, static_cast<std::size_t>(k * kEvoSize)), target = u16(e, static_cast<std::size_t>(k * kEvoSize + 4));
            if (method && species_of(c, target)) parent.emplace(target, s.id);
        }
    }
    return parent;
}

}  // namespace

std::vector<int> type_ids(const RandomConfig& cfg) {
    std::vector<int> t;
    for (int i = 0; i <= 16; ++i) t.push_back(i);
    if (cfg.expansion) t.push_back(kGen5FairyType);
    return t;
}

void refresh_catalog(Gen5Catalog& c, const Narc& personal, const Narc& evolutions) {
    std::map<int, int> parent = parents(c, evolutions);
    std::set<int> evolves;
    for (const auto& [child, from] : parent) evolves.insert(from);
    for (auto& s : c.species) {
        if (static_cast<std::size_t>(s.id) < personal.files.size() && personal.files[static_cast<std::size_t>(s.id)].size() >= 76) {
            const auto& p = personal.files[static_cast<std::size_t>(s.id)];
            s.bst = 0;
            for (int k = 0; k < 6; ++k) s.bst += p[static_cast<std::size_t>(k)];
            s.types[0] = p[kTypesAt];
            s.types[1] = p[kTypesAt + 1];
        }
        int root = s.id, stage = 0;
        std::set<int> seen{root};
        while (parent.count(root) && stage < 4 && seen.insert(parent[root]).second) { root = parent[root]; ++stage; }
        s.family = root;
        s.stage = stage;
        s.evolves = evolves.count(s.id) > 0;
    }
}

void base_stats(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int mode = cfg[O::BaseStats];
    if (!mode) return;
    Rng rng(cfg.seed, "zx/base-stats");
    const bool follow = cfg[O::BaseStatsFollow] != 0;
    std::map<int, std::array<int, 6>> permutation;  // por especie (o por familia al seguir evoluciones)
    std::map<int, std::array<int, 6>> fresh;        // estadísticas nuevas por especie
    int count = 0;
    for (const auto* s : by_stage(c)) {
        if (s->id == kShedinja) continue;  // su PS fijo de 1 es su mecánica
        Bytes* p = row(personal, s->id);
        if (!p) continue;
        const auto old = read_stats(*p);
        const int total = std::accumulate(old.begin(), old.end(), 0);
        std::array<int, 6> stats{};
        if (mode == 1) {
            const int key = follow ? s->family : s->id;
            auto it = permutation.find(key);
            if (it == permutation.end()) {
                std::vector<int> order{0, 1, 2, 3, 4, 5};
                rng.shuffle(order);
                std::array<int, 6> perm{};
                std::copy(order.begin(), order.end(), perm.begin());
                it = permutation.emplace(key, perm).first;
            }
            for (int i = 0; i < 6; ++i) stats[static_cast<std::size_t>(i)] = old[static_cast<std::size_t>(it->second[static_cast<std::size_t>(i)])];
        } else {
            const SpeciesEntry* from = nullptr;
            if (follow && s->stage > 0)
                for (const auto& other : c.species)
                    if (other.family == s->family && other.stage == s->stage - 1 && fresh.count(other.id)) { from = &other; break; }
            if (!from) {
                stats = spread(rng, total, std::min(20, total / 6));
            } else {
                const auto& base = fresh[from->id];
                const int base_total = std::accumulate(base.begin(), base.end(), 0);
                if (cfg[O::BaseStatsEvoRandom] && total >= base_total) {
                    stats = base;
                    add_random(rng, stats, total - base_total);
                } else {
                    int used = 0;
                    for (int i = 0; i < 6; ++i) {
                        stats[static_cast<std::size_t>(i)] = std::clamp(base[static_cast<std::size_t>(i)] * total / std::max(1, base_total), 1, 255);
                        used += stats[static_cast<std::size_t>(i)];
                    }
                    add_random(rng, stats, total - used);
                }
            }
        }
        fresh[s->id] = stats;
        write_stats(*p, stats);
        ++count;
    }
    // Las formas con fila propia: misma permutación que su especie al barajar; un reparto propio si son aleatorias.
    for (const auto& form : c.forms) {
        Bytes* p = row(personal, form.personal);
        if (!p || form.species == kShedinja) continue;
        const auto old = read_stats(*p);
        std::array<int, 6> stats{};
        if (mode == 1) {
            const auto* base = species_of(c, form.species);
            const auto it = permutation.find(follow && base ? base->family : form.species);
            if (it == permutation.end()) continue;
            for (int i = 0; i < 6; ++i) stats[static_cast<std::size_t>(i)] = old[static_cast<std::size_t>(it->second[static_cast<std::size_t>(i)])];
        } else {
            const int total = std::accumulate(old.begin(), old.end(), 0);
            stats = spread(rng, total, std::min(20, total / 6));
        }
        write_stats(*p, stats);
        ++count;
    }
    summary.push_back(std::string("Estadísticas base ") + (mode == 1 ? "barajadas" : "aleatorias") + ": " +
                      std::to_string(count) + " especies y formas" + (follow ? ", siguiendo las evoluciones." : "."));
}

void exp_curves(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int mode = cfg[O::ExpCurves];
    if (!mode) return;
    constexpr int kSlow = 5;
    const int chosen = cfg[O::ExpCurve];
    int count = 0;
    for (const auto& s : c.species) {
        Bytes* p = row(personal, s.id);
        if (!p) continue;
        const bool legend = s.legendary || s.mythical;
        const bool slow = (mode == 1 && legend) || (mode == 2 && legend && s.bst >= 600);
        (*p)[kGrowthAt] = static_cast<std::uint8_t>(slow ? kSlow : chosen);
        ++count;
    }
    for (const auto& form : c.forms)
        if (Bytes* p = row(personal, form.personal); p && static_cast<std::size_t>(form.species) < personal.files.size())
            (*p)[kGrowthAt] = personal.files[static_cast<std::size_t>(form.species)][kGrowthAt];
    summary.push_back("Curvas de experiencia unificadas: " + std::to_string(count) + " especies.");
}

void types(Narc& personal, const Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int mode = cfg[O::Types];
    const bool dual = cfg[O::ForceDualTypes] != 0;
    if (!mode && !dual) return;
    Rng rng(cfg.seed, "zx/types");
    const auto all = type_ids(cfg);
    const auto other = [&](int not_this) {
        int t;
        do t = rng.pick(all); while (t == not_this);
        return t;
    };
    std::map<int, std::pair<int, int>> fresh;
    int count = 0;
    for (const auto* s : by_stage(c)) {
        Bytes* p = row(personal, s->id);
        if (!p) continue;
        const int a = (*p)[kTypesAt], b = (*p)[kTypesAt + 1];
        const bool had_two = a != b;
        int x = a, y = b;
        if (mode == 2 || (mode == 1 && s->stage == 0)) {
            x = rng.pick(all);
            y = had_two ? other(x) : x;
        } else if (mode == 1) {
            // Sigue a su preevolución; si la original ganaba un segundo tipo al evolucionar, también lo gana.
            const SpeciesEntry* from = nullptr;
            for (const auto& o : c.species)
                if (o.family == s->family && o.stage == s->stage - 1 && fresh.count(o.id)) { from = &o; break; }
            if (from) {
                x = fresh[from->id].first;
                y = fresh[from->id].second;
                const bool parent_had_two = from->types[0] != from->types[1];
                if (had_two && !parent_had_two && x == y) y = other(x);
            } else {
                x = rng.pick(all);
                y = had_two ? other(x) : x;
            }
        }
        if (dual && x == y) y = other(x);
        fresh[s->id] = {x, y};
        (*p)[kTypesAt] = static_cast<std::uint8_t>(x);
        (*p)[kTypesAt + 1] = static_cast<std::uint8_t>(y);
        ++count;
    }
    // Las formas con los mismos tipos que su especie la siguen; las demás se sortean.
    for (const auto& form : c.forms) {
        Bytes* p = row(personal, form.personal);
        const auto* base = species_of(c, form.species);
        if (!p || !base || !fresh.count(form.species)) continue;
        const int a = (*p)[kTypesAt], b = (*p)[kTypesAt + 1];
        int x, y;
        if (a == base->types[0] && b == base->types[1]) {
            x = fresh[form.species].first;
            y = fresh[form.species].second;
        } else if (mode) {
            x = rng.pick(all);
            y = a != b ? other(x) : x;
        } else {
            x = a;
            y = b;
        }
        if (dual && x == y) y = other(x);
        (*p)[kTypesAt] = static_cast<std::uint8_t>(x);
        (*p)[kTypesAt + 1] = static_cast<std::uint8_t>(y);
    }
    summary.push_back(std::string("Tipos") + (mode == 1 ? " aleatorios siguiendo las evoluciones" : mode == 2 ? " aleatorios" : "") +
                      (dual ? ", con dos tipos en todos" : "") + ": " + std::to_string(count) + " especies.");
}

bool evolutions(Narc& evos, const Gen5Catalog& c, const RandomConfig& cfg, const std::vector<int>& eligible,
                std::vector<std::string>& summary, std::string& error) {
    const int mode = cfg[O::Evolutions];
    if (!mode) return true;
    Rng rng(cfg.seed, "zx/evolutions");
    if (eligible.empty()) { error = "No hay especies elegibles para las evoluciones."; return false; }
    int count = 0;
    if (mode == 2) {
        // Cada especie evoluciona al subir cualquier nivel en otra al azar.
        for (const auto& s : c.species) {
            if (static_cast<std::size_t>(s.id) >= evos.files.size()) continue;
            auto& e = evos.files[static_cast<std::size_t>(s.id)];
            if (e.size() < kEvoEntries * kEvoSize) e.resize(kEvoEntries * kEvoSize, 0);
            std::fill(e.begin(), e.begin() + kEvoEntries * kEvoSize, 0);
            int target;
            do target = rng.pick(eligible); while (target == s.id && eligible.size() > 1);
            put16(e, 0, 4);
            put16(e, 2, 1);
            put16(e, 4, static_cast<std::uint32_t>(target));
            ++count;
        }
        summary.push_back("Evoluciones aleatorias en cada nivel: " + std::to_string(count) + " especies.");
        return true;
    }
    // Nuevo árbol: cada especie es destino de una sola evolución, sin ciclos y, si se pide, con tres etapas como mucho.
    std::map<int, std::vector<int>> next;
    std::map<int, int> parent;
    const auto depth_down = [&](int id) {
        int best = 0;
        std::vector<std::pair<int, int>> stack{{id, 0}};
        while (!stack.empty()) {
            auto [n, d] = stack.back();
            stack.pop_back();
            best = std::max(best, d);
            if (d < 8) for (int m : next[n]) stack.push_back({m, d + 1});
        }
        return best;
    };
    const auto depth_up = [&](int id) {
        int d = 0;
        for (int n = id; parent.count(n) && d < 8; n = parent[n]) ++d;
        return d;
    };
    const auto reaches = [&](int from, int to) {
        std::vector<int> stack{from};
        std::set<int> seen;
        while (!stack.empty()) {
            const int n = stack.back();
            stack.pop_back();
            if (n == to) return true;
            if (!seen.insert(n).second) continue;
            for (int m : next[n]) stack.push_back(m);
        }
        return false;
    };
    for (const auto* s : by_stage(c)) {
        if (static_cast<std::size_t>(s->id) >= evos.files.size()) continue;
        auto& e = evos.files[static_cast<std::size_t>(s->id)];
        for (int k = 0; k < kEvoEntries && k * kEvoSize + kEvoSize <= static_cast<int>(e.size()); ++k) {
            const auto at = static_cast<std::size_t>(k * kEvoSize);
            const int method = u16(e, at), original = u16(e, at + 4);
            const auto* target = species_of(c, original);
            if (!method || !target) continue;
            std::vector<int> candidates;
            for (int id : eligible) {
                const auto* t = species_of(c, id);
                if (!t || id == s->id || parent.count(id)) continue;
                if (cfg[O::EvoForceChange] && id == original) continue;
                if (cfg[O::EvoSimilar] && (t->bst < target->bst * 0.85 || t->bst > target->bst * 1.15)) continue;
                if (cfg[O::EvoSameType] && t->types[0] != s->types[0] && t->types[0] != s->types[1] &&
                    t->types[1] != s->types[0] && t->types[1] != s->types[1]) continue;
                if (reaches(id, s->id)) continue;
                if (cfg[O::EvoMaxThree] && depth_up(s->id) + 1 + depth_down(id) > 2) continue;
                candidates.push_back(id);
            }
            // Con «potencia similar» se amplía el margen si no queda ninguna.
            if (candidates.empty() && cfg[O::EvoSimilar])
                for (int id : eligible) {
                    const auto* t = species_of(c, id);
                    if (t && id != s->id && !parent.count(id) && !reaches(id, s->id) &&
                        !(cfg[O::EvoForceChange] && id == original) &&
                        !(cfg[O::EvoMaxThree] && depth_up(s->id) + 1 + depth_down(id) > 2))
                        candidates.push_back(id);
                }
            if (candidates.empty()) continue;  // conserva la evolución original
            const int chosen = rng.pick(candidates);
            put16(e, at + 4, static_cast<std::uint32_t>(chosen));
            parent[chosen] = s->id;
            next[s->id].push_back(chosen);
            ++count;
        }
    }
    summary.push_back("Evoluciones aleatorias: " + std::to_string(count) + " evoluciones.");
    return true;
}

void evolution_fixes(Narc& evos, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const bool impossible = cfg[O::EvoImpossible], easier = cfg[O::EvoEasier], no_time = cfg[O::EvoNoTime];
    if (!impossible && !easier && !no_time) return;
    constexpr int kLevel = 4, kTrade = 5, kTradeItem = 6, kTradeSpecies = 7, kItem = 8;
    constexpr int kFriendship = 1, kFriendshipDay = 2, kFriendshipNight = 3, kHeldDay = 19, kHeldNight = 20;
    constexpr int kTradeLevel = 37, kEasyCap = 40, kMoonStone = 81;
    int changed = 0;
    for (auto& e : evos.files) {
        const int n = std::min<int>(kEvoEntries, static_cast<int>(e.size()) / kEvoSize);
        bool day_friend = false;
        for (int k = 0; k < n; ++k) day_friend |= u16(e, static_cast<std::size_t>(k * kEvoSize)) == kFriendshipDay;
        for (int k = 0; k < n; ++k) {
            const auto at = static_cast<std::size_t>(k * kEvoSize);
            const int method = u16(e, at), param = u16(e, at + 2);
            if (!method) continue;
            int m = method, p = param;
            if (impossible && (method == kTrade || method == kTradeSpecies)) { m = kLevel; p = kTradeLevel; }
            if (impossible && method == kTradeItem) m = kHeldDay;  // subir de nivel con el objeto equipado
            if (no_time && method == kFriendshipDay) m = kFriendship;
            // Si la especie tiene las dos de amistad (Eevee), la de noche pasa a la Piedra Lunar para no chocar.
            if (no_time && method == kFriendshipNight) { m = day_friend ? kItem : kFriendship; p = day_friend ? kMoonStone : 0; }
            if (easier && m == kLevel && p > kEasyCap) p = kEasyCap;
            if (m != method || p != param) {
                put16(e, at, static_cast<std::uint32_t>(m));
                put16(e, at + 2, static_cast<std::uint32_t>(p));
                ++changed;
            }
        }
        // Las de objeto equipado de día o de noche (y las de intercambio con objeto) funcionan a cualquier hora:
        // se añade la otra mitad en un hueco libre.
        if (no_time || impossible) {
            for (int k = 0; k < n; ++k) {
                const auto at = static_cast<std::size_t>(k * kEvoSize);
                const int method = u16(e, at);
                if (method != kHeldDay && method != kHeldNight) continue;
                const int twin = method == kHeldDay ? kHeldNight : kHeldDay;
                const int item = u16(e, at + 2), target = u16(e, at + 4);
                bool present = false;
                int empty = -1;
                for (int j = 0; j < n; ++j) {
                    const auto bt = static_cast<std::size_t>(j * kEvoSize);
                    if (!u16(e, bt) && empty < 0) empty = j;
                    present |= u16(e, bt) == twin && u16(e, bt + 2) == item && u16(e, bt + 4) == target;
                }
                if (present || empty < 0) continue;
                const auto bt = static_cast<std::size_t>(empty * kEvoSize);
                put16(e, bt, static_cast<std::uint32_t>(twin));
                put16(e, bt + 2, static_cast<std::uint32_t>(item));
                put16(e, bt + 4, static_cast<std::uint32_t>(target));
                ++changed;
            }
        }
    }
    summary.push_back("Evoluciones ajustadas" + std::string(impossible ? " (sin intercambio)" : "") +
                      (easier ? " (más fáciles)" : "") + (no_time ? " (sin hora)" : "") + ": " + std::to_string(changed) + " cambios.");
}

void move_data(Narc& moves, Gen5Catalog& c, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const bool power = cfg[O::MovePower], accuracy = cfg[O::MoveAccuracy], pp = cfg[O::MovePp],
               type = cfg[O::MoveTypes], category = cfg[O::MoveCategory];
    const bool metronome = cfg[O::Moves] == 3;
    if (!power && !accuracy && !pp && !type && !category && !metronome) return;
    Rng rng(cfg.seed, "zx/move-data");
    const auto all = type_ids(cfg);
    constexpr int kStruggle = 165, kMetronome = 118;
    int count = 0;
    for (auto& m : c.moves) {
        if (m.id == kStruggle || static_cast<std::size_t>(m.id) >= moves.files.size()) continue;
        auto& d = moves.files[static_cast<std::size_t>(m.id)];
        if (d.size() < 6) continue;
        bool touched = false;
        if (power && d[3] > 1) {
            // Entre la mitad y vez y media de la original, de 5 en 5, entre 20 y 200.
            const int lo = std::max(20, d[3] / 2), hi = std::min(200, d[3] * 3 / 2);
            d[3] = static_cast<std::uint8_t>(std::clamp((lo + static_cast<int>(rng.below(static_cast<std::uint32_t>(hi - lo + 1)))) / 5 * 5, 20, 200));
            touched = true;
        }
        if (accuracy && d[4] >= 1 && d[4] <= 100) {
            d[4] = static_cast<std::uint8_t>(d[4] == 100 && rng.chance(1, 2) ? 100 : 60 + 5 * static_cast<int>(rng.below(9)));
            touched = true;
        }
        if (pp && d[5]) { d[5] = static_cast<std::uint8_t>(5 * (1 + static_cast<int>(rng.below(8)))); touched = true; }
        if (type) { d[0] = static_cast<std::uint8_t>(rng.pick(all)); touched = true; }
        if (category && d[2] != 0) { d[2] = static_cast<std::uint8_t>(1 + rng.below(2)); touched = true; }
        if (metronome && m.id == kMetronome) { d[5] = 40; touched = true; }
        if (touched) {
            m.type = d[0];
            m.category = d[2];
            m.power = d[3];
            m.accuracy = d[4];
            ++count;
        }
    }
    summary.push_back("Datos de movimiento cambiados: " + std::to_string(count) + " movimientos.");
}

void catch_rates(Narc& personal, const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int level = cfg[O::WildCatchRate];
    if (!level) return;
    constexpr int minimum[] = {0, 75, 128, 180, 230, 255};
    int count = 0;
    for (auto& p : personal.files) {
        if (p.size() < 76 || !p[kCatchRateAt]) continue;
        if (p[kCatchRateAt] < minimum[level]) { p[kCatchRateAt] = static_cast<std::uint8_t>(minimum[level]); ++count; }
    }
    summary.push_back("Ratio de captura mínimo " + std::to_string(minimum[level]) + ": " + std::to_string(count) + " filas.");
}

// --- Listas propias (identificadores de Gen V) ---
bool trapping_ability(int id) { constexpr int a[] = {23, 42, 71}; return among(a, id); }
bool negative_ability(int id) { constexpr int a[] = {54, 96, 100, 103, 112, 129}; return among(a, id); }
bool bad_ability(int id) { constexpr int a[] = {35, 50, 53, 57, 58, 107, 108, 118, 119, 131, 132, 134, 135, 140}; return among(a, id); }
int ability_group(int id) {
    static const std::vector<std::vector<int>> groups{{65, 66, 67, 68}, {10, 11}, {31, 114}, {2, 45, 70, 117}, {4, 75},
        {111, 116}, {29, 73}, {33, 34, 146}, {8, 81}, {37, 74}, {15, 72}, {13, 76}, {104, 163, 164}, {44, 115}};
    for (const auto& g : groups)
        if (std::find(g.begin(), g.end(), id) != g.end()) return g.front();
    return id;
}
bool game_breaking_move(int id) { return id == 49 || id == 82; }
bool good_damaging(const MoveEntry& m) { return m.power >= 75 && (m.accuracy >= 85 || m.accuracy == 101 || m.accuracy == 0); }
bool big_maniac_item(int id) { return in(id, 86, 92) || id == 106 || in(id, 580, 590); }
bool bad_item(int id) {
    constexpr int harmful[] = {63, 64, 93, 215, 216, 218, 223, 224, 228, 229, 272, 273, 278, 279, 288, 316, 319, 320, 543, 577};
    return among(harmful, id) || in(id, 289, 296) || in(id, 94, 98) || in(id, 99, 104) || in(id, 137, 148) ||
           id == 572 || id == 573 || big_maniac_item(id);
}
bool consumable_item(int id) {
    constexpr int single[] = {214, 219, 271, 275, 541, 542, 545, 546, 547};
    return in(id, 149, 212) || among(single, id) || in(id, 548, 564);
}
bool overpowered_item(int id) { constexpr int a[] = {50, 51, 53, 220, 231, 234, 270, 275, 287, 297, 538}; return among(a, id); }
bool regular_shop_item(int id) { return in(id, 2, 16) || in(id, 17, 33) || in(id, 38, 41) || in(id, 76, 79); }
bool evolution_item(int id) {
    constexpr int a[] = {221, 226, 227, 233, 235, 252, 537};
    return in(id, 80, 85) || in(id, 107, 110) || in(id, 321, 327) || among(a, id);
}
bool x_item(int id) { return in(id, 55, 62); }

// Movimiento de cada bit de compatibilidad de Gen V, por el orden de los objetos: MT01–MT92, MO01–MO06, MT93–MT95.
namespace {
thread_local const std::array<int, kMachineBits>* g_machine_moves = nullptr;
thread_local const std::array<int, 60>* g_tutor_moves = nullptr;
}  // namespace

MachineMoves::MachineMoves(const std::array<int, kMachineBits>& machines, const std::array<int, 60>& tutors)
    : machines_(g_machine_moves), tutors_(g_tutor_moves) {
    g_machine_moves = &machines;
    g_tutor_moves = &tutors;
}
MachineMoves::~MachineMoves() {
    g_machine_moves = machines_;
    g_tutor_moves = tutors_;
}

int machine_move(int bit) {
    if (g_machine_moves && bit >= 0 && bit < kMachineBits) return (*g_machine_moves)[static_cast<std::size_t>(bit)];
    return original_machine_move(bit);
}

int tutor_move(int word, int bit) {
    if (word == 0) return code::special_tutor_move(bit);
    const int index = code::tutor_index(word, bit);
    if (index < 0) return 0;
    return g_tutor_moves ? (*g_tutor_moves)[static_cast<std::size_t>(index)]
                         : code::original_tutor_moves()[static_cast<std::size_t>(index)];
}

int original_machine_move(int bit) {
    constexpr int tm[] = {468, 337, 473, 347, 46, 92, 258, 339, 474, 237, 241, 269, 58, 59, 63, 113, 182, 240, 477, 219,
        218, 76, 479, 85, 87, 89, 216, 91, 94, 247, 280, 104, 115, 482, 53, 188, 201, 126, 317, 332, 259, 263, 488, 156,
        213, 168, 490, 496, 497, 315, 502, 411, 412, 206, 503, 374, 451, 507, 510, 511, 261, 512, 373, 153, 421, 371, 514,
        416, 397, 148, 444, 521, 86, 360, 14, 522, 244, 523, 524, 157, 404, 525, 526, 398, 138, 447, 207, 365, 369, 164,
        430, 433, 528, 249, 555};
    constexpr int hm[] = {15, 19, 57, 70, 127, 291};
    if (bit < 0 || bit >= kMachineBits) return 0;
    if (bit < 92) return tm[bit];
    if (bit < 98) return hm[bit - 92];
    return tm[bit - 6];
}
bool hm_bit(int bit) { return bit >= 92 && bit <= 97; }

namespace {

constexpr int kMachinesAt = 40, kTutorsAt = 56, kTutorWords = 5;

bool get_bit(const Bytes& p, int at, int bit) { return p[static_cast<std::size_t>(at + bit / 8)] >> (bit % 8) & 1; }
void set_bit(Bytes& p, int at, int bit, bool on) {
    auto& b = p[static_cast<std::size_t>(at + bit / 8)];
    b = static_cast<std::uint8_t>(on ? b | 1 << (bit % 8) : b & ~(1 << (bit % 8)));
}

const MoveEntry* move_of(const Gen5Catalog& c, int id) {
    const auto found = std::lower_bound(c.moves.begin(), c.moves.end(), id, [](const MoveEntry& e, int n) { return e.id < n; });
    return found != c.moves.end() && found->id == id ? &*found : nullptr;
}

std::set<int> level_set(const Narc& learnsets, int row) {
    std::set<int> out;
    if (row < 0 || static_cast<std::size_t>(row) >= learnsets.files.size()) return out;
    const auto& e = learnsets.files[static_cast<std::size_t>(row)];
    for (std::size_t at = 0; at + 4 <= e.size() && u16(e, at) != 0xFFFF; at += 4) out.insert(u16(e, at));
    return out;
}

// Filas de datos (especies base y formas con fila propia) con su especie base, primero las de menos etapa.
std::vector<std::pair<int, const SpeciesEntry*>> rows_by_stage(const Gen5Catalog& c, const Narc& personal) {
    std::vector<std::pair<int, const SpeciesEntry*>> out;
    for (const auto& s : c.species)
        if (static_cast<std::size_t>(s.id) < personal.files.size()) out.emplace_back(s.id, &s);
    for (const auto& f : c.forms)
        if (const auto* s = species_of(c, f.species)) out.emplace_back(f.personal, s);
    std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.second->stage < b.second->stage; });
    return out;
}

// Coherencia de tutores y nivel: quien aprende por nivel el movimiento de un tutor también es compatible con él.
void tutor_sanity(Narc& personal, const Gen5Catalog& c, const Narc& learnsets, std::vector<std::string>& summary) {
    for (const auto& [index, s] : rows_by_stage(c, personal)) {
        Bytes* p = row(personal, index);
        if (!p || p->size() < static_cast<std::size_t>(kTutorsAt + kTutorWords * 4)) continue;
        const auto learned = level_set(learnsets, index);
        for (int w = 0; w < kTutorWords; ++w)
            for (int bit = 0; bit < code::tutor_bits(w); ++bit)
                if (learned.count(tutor_move(w, bit))) set_bit(*p, kTutorsAt + w * 4, bit, true);
    }
    summary.push_back("Compatibilidad con tutores coherente con el nivel.");
}

}  // namespace

void tm_compatibility(Narc& personal, const Gen5Catalog& c, const Narc& learnsets, const Narc& evolutions,
                      const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int mode = cfg[O::TmCompatibility];
    const bool zx_mode = mode >= 2;
    if (!zx_mode && !cfg[O::TmFullHm] && !cfg[O::TmSanity] && !cfg[O::TmFollow]) return;
    Rng rng(cfg.seed, "zx/tm-compatibility");
    const auto rows = rows_by_stage(c, personal);
    if (zx_mode) {
        for (const auto& [index, s] : rows) {
            Bytes* p = row(personal, index);
            if (!p) continue;
            const int t0 = (*p)[kTypesAt], t1 = (*p)[kTypesAt + 1];
            for (int bit = 0; bit < kMachineBits; ++bit) {
                if (hm_bit(bit) && mode != 4) continue;
                bool on = true;
                if (mode == 2) {
                    const auto* m = move_of(c, machine_move(bit));
                    const int type = m ? m->type : -1;
                    const std::uint32_t chance = type == t0 || type == t1 ? 90 : type == 0 ? 50 : 25;
                    on = rng.chance(chance, 100);
                } else if (mode == 3) {
                    on = rng.chance(1, 2);
                }
                set_bit(*p, kMachinesAt, bit, on);
            }
        }
    }
    if (cfg[O::TmFollow] && mode) {
        const auto parent = parents(c, evolutions);
        for (const auto& [index, s] : rows) {
            if (index != s->id) continue;
            const auto from = parent.find(s->id);
            Bytes* p = row(personal, index);
            const Bytes* q = from == parent.end() ? nullptr : row(personal, from->second);
            if (!p || !q) continue;
            for (int bit = 0; bit < kMachineBits; ++bit)
                if (!hm_bit(bit) || mode == 4) set_bit(*p, kMachinesAt, bit, get_bit(*q, kMachinesAt, bit));
        }
    }
    if (cfg[O::TmFullHm])
        for (const auto& [index, s] : rows)
            if (Bytes* p = row(personal, index)) for (int bit = 92; bit <= 97; ++bit) set_bit(*p, kMachinesAt, bit, true);
    if (cfg[O::TmSanity])
        for (const auto& [index, s] : rows) {
            Bytes* p = row(personal, index);
            if (!p) continue;
            const auto learned = level_set(learnsets, index);
            for (int bit = 0; bit < kMachineBits; ++bit)
                if (learned.count(machine_move(bit))) set_bit(*p, kMachinesAt, bit, true);
        }
    static const char* names[] = {"", "aleatoria", "aleatoria prefiriendo el tipo", "totalmente aleatoria", "total"};
    std::string line = "Compatibilidad con MT";
    line += mode ? std::string(": ") + names[mode] : "";
    if (cfg[O::TmFullHm]) line += ", todas las MO";
    if (cfg[O::TmSanity]) line += ", coherente con el nivel";
    if (cfg[O::TmFollow]) line += ", sigue las evoluciones";
    summary.push_back(line + ".");
}

void tutor_compatibility(Narc& personal, const Gen5Catalog& c, const Narc& learnsets, const Narc& evolutions,
                         const RandomConfig& cfg, std::vector<std::string>& summary) {
    const int mode = cfg[O::TutorCompatibility];
    if (!mode) {
        if (cfg[O::TutorSanity]) tutor_sanity(personal, c, learnsets, summary);
        return;
    }
    // Los bits que existen son los que tiene alguna especie: el resto no corresponde a ningún tutor.
    std::array<std::uint32_t, kTutorWords> mask{};
    for (const auto& p : personal.files)
        if (p.size() >= 76)
            for (int w = 0; w < kTutorWords; ++w) mask[static_cast<std::size_t>(w)] |= static_cast<std::uint32_t>(u32(p, static_cast<std::size_t>(kTutorsAt + w * 4)));
    Rng rng(cfg.seed, "zx/tutor-compatibility");
    const auto rows = rows_by_stage(c, personal);
    for (const auto& [index, s] : rows) {
        Bytes* p = row(personal, index);
        if (!p) continue;
        const int t0 = (*p)[kTypesAt], t1 = (*p)[kTypesAt + 1];
        for (int w = 0; w < kTutorWords; ++w) {
            std::uint32_t value = 0;
            for (int bit = 0; bit < 32; ++bit) {
                if (!(mask[static_cast<std::size_t>(w)] >> bit & 1)) continue;
                bool on = mode == 3 || (mode == 2 && rng.chance(1, 2));
                if (mode == 1) {
                    const auto* m = move_of(c, tutor_move(w, bit));
                    const int type = m ? m->type : -1;
                    on = rng.chance(type == t0 || type == t1 ? 90 : type == 0 ? 50 : 25, 100);
                }
                if (on) value |= 1u << bit;
            }
            put32(*p, static_cast<std::size_t>(kTutorsAt + w * 4), value);
        }
    }
    if (cfg[O::TutorFollow]) {
        const auto parent = parents(c, evolutions);
        for (const auto& [index, s] : rows) {
            if (index != s->id) continue;
            const auto from = parent.find(s->id);
            Bytes* p = row(personal, index);
            const Bytes* q = from == parent.end() ? nullptr : row(personal, from->second);
            if (p && q) std::copy(q->begin() + kTutorsAt, q->begin() + kTutorsAt + kTutorWords * 4, p->begin() + kTutorsAt);
        }
    }
    summary.push_back(std::string("Compatibilidad con tutores: ") +
                      (mode == 3 ? "total" : mode == 1 ? "aleatoria prefiriendo el tipo" : "totalmente aleatoria") +
                      (cfg[O::TutorFollow] ? ", sigue las evoluciones." : "."));
    if (cfg[O::TutorSanity]) tutor_sanity(personal, c, learnsets, summary);
}

std::array<int, 4> best_moves(const Narc& learnsets, const Narc& eggs, const Narc& personal, const Gen5Catalog& c,
                              int species, int level, const std::function<bool(int)>& allowed) {
    std::set<int> known;
    if (static_cast<std::size_t>(species) < learnsets.files.size()) {
        const auto& e = learnsets.files[static_cast<std::size_t>(species)];
        for (std::size_t at = 0; at + 4 <= e.size() && u16(e, at) != 0xFFFF; at += 4)
            if (u16(e, at + 2) <= level) known.insert(u16(e, at));
    }
    if (static_cast<std::size_t>(species) < eggs.files.size()) {
        const auto& e = eggs.files[static_cast<std::size_t>(species)];
        if (e.size() >= 2)
            for (std::size_t k = 0; k < u16(e, 0) && 2 + k * 2 + 2 <= e.size(); ++k) known.insert(u16(e, 2 + k * 2));
    }
    int t0 = -1, t1 = -1;
    if (const Bytes* p = species >= 0 && static_cast<std::size_t>(species) < personal.files.size() &&
            personal.files[static_cast<std::size_t>(species)].size() >= 76 ? &personal.files[static_cast<std::size_t>(species)] : nullptr) {
        t0 = (*p)[kTypesAt];
        t1 = (*p)[kTypesAt + 1];
        for (int bit = 0; bit < kMachineBits; ++bit)
            if (!hm_bit(bit) && get_bit(*p, kMachinesAt, bit)) known.insert(machine_move(bit));
    }
    struct Scored { int id, type; double score; bool damaging; };
    std::vector<Scored> list;
    for (int id : known) {
        const auto* m = move_of(c, id);
        if (!m || !allowed(id)) continue;
        const double accuracy = m->accuracy <= 0 || m->accuracy > 100 ? 100 : m->accuracy;
        const double stab = m->type == t0 || m->type == t1 ? 1.5 : 1.0;
        list.push_back({id, m->type, m->power ? m->power * stab * accuracy / 100 : 0, m->power > 0});
    }
    std::stable_sort(list.begin(), list.end(), [](const Scored& a, const Scored& b) { return a.score > b.score; });
    std::array<int, 4> out{};
    std::size_t n = 0;
    std::set<int> types;
    // Hasta tres ofensivos de tipos distintos; después lo mejor que quede.
    for (const auto& s : list)
        if (n < 3 && s.damaging && types.insert(s.type).second) out[n++] = s.id;
    for (const auto& s : list)
        if (n < 4 && std::find(out.begin(), out.end(), s.id) == out.end()) out[n++] = s.id;
    return out;
}

}  // namespace wl::pokemon::rand::zx