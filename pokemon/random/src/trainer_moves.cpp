// «Mejores movimientos» de entrenadores, segunda versión (wl-rand-gen5-11), y la migración de las partidas que
// usaron la primera (wl-rand-gen5-10).
//
// Antes: ordenar por potencia × STAB × precisión todo lo que la especie aprende por nivel, huevo y CUALQUIER MT
// compatible, y quedarse con los tres más fuertes de tipos distintos más el siguiente. Sin azar, sin nivel: un
// Pokémon de nivel 7 con MT compatibles llevaba Hiperrayo, Gigaimpacto y similares.
//
// Ahora: sorteo ponderado y determinista por hueco. Cada hueco usa la selección «normal» (movimientos de nivel
// recientes, adecuados al nivel) y, con la probabilidad de la banda de nivel (10–30 %), una selección que
// favorece la calidad. Nunca más de un ataque de potencia ≥ 100 por debajo del nivel 30 (dos después), al menos
// un ataque ofensivo si existe y los movimientos de estado siguen disponibles.
//
// La misma función sirve para crear partidas y para migrar las existentes: solo lee los datos de la partida y
// solo escribe los cuatro movimientos de cada Pokémon de entrenador.
#include "gen5_code.h"
#include "gen5_zx.h"
#include "wl/pokemon/rand/core.h"
#include "wl/pokemon/rand/gen5.h"
#include "wl/pokemon/rand/nds.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace wl::pokemon::rand {
namespace {

constexpr const char* kTrainersPath = "a/0/9/1";
constexpr const char* kMonsPath = "a/0/9/2";
constexpr const char* kLearnsetsPath = "a/0/1/8";
constexpr const char* kEggsPath = "a/1/2/4";
constexpr const char* kPersonalPath = "a/0/1/6";
constexpr const char* kMovesPath = "a/0/2/1";
constexpr std::size_t kTrainerRecord = 20, kPersonalRecord = 76, kMachinesAt = 40;
constexpr int kMetronomeMove = 118;

// Intensidad de mejora por nivel del Pokémon: probabilidad de que un hueco use la selección por calidad.
// No multiplica daño ni cambia ataques: solo cuánto se inclina el sorteo. Ajustable aquí (documentado en
// MIGRACION_MOVIMIENTOS_ENTRENADORES.md).
struct Band { int max_level; int percent; const char* name; };
constexpr Band kBands[] = {
    {12, 10, "inicio de la aventura"},
    {25, 15, "primeros gimnasios"},
    {38, 20, "mitad de la aventura"},
    {50, 25, "últimos gimnasios"},
    {100, 30, "Liga y postgame"},
};

struct MoveData { int type = 0, category = 0, power = 0, accuracy = 100; bool valid = false; };

double power_of(const MoveData& m) {
    if (m.power <= 0) return 0;
    return m.power == 1 ? 60.0 : m.power;  // potencia variable (Patada Baja, Giro Bola…): valor medio
}

// Potencia razonable para el nivel: 55 al nivel 7, 75 al 20, 105 al 40, 135 al 60.
double soft_cap(int level) { return 45.0 + 1.5 * level; }

struct Candidate {
    int id = 0;
    double normal = 0;   // peso de la selección normal (fuente, recencia y adecuación al nivel)
    double quality = 0;  // 0–1
    bool damaging = false, strong = false;
};

bool bit_set(const Bytes& p, int bit) {
    const std::size_t at = kMachinesAt + static_cast<std::size_t>(bit / 8);
    return at < p.size() && (p[at] >> (bit % 8) & 1);
}

}  // namespace

int trainer_moves_percent(int level) {
    for (const auto& b : kBands) if (level <= b.max_level) return b.percent;
    return kBands[std::size(kBands) - 1].percent;
}

std::array<int, 4> trainer_moves_v2(const TrainerMovesData& d, int species, int level, int trainer, int slot, int percent_override) {
    std::map<int, Candidate> pool;
    const auto data = [&](int id) {
        MoveData m;
        if (id <= 0 || static_cast<std::size_t>(id) >= d.moves.files.size()) return m;
        const auto& r = d.moves.files[static_cast<std::size_t>(id)];
        if (r.size() < 18) return m;
        m.type = r[0];
        m.category = r[2];
        m.power = r[3];
        m.accuracy = r[4] == 0 || r[4] > 100 ? 100 : r[4];
        m.valid = true;
        return m;
    };
    int t0 = -1, t1 = -1;
    double attack = 1, special = 1;
    const Bytes* personal = species > 0 && static_cast<std::size_t>(species) < d.personal.files.size() &&
        d.personal.files[static_cast<std::size_t>(species)].size() >= kPersonalRecord ? &d.personal.files[static_cast<std::size_t>(species)] : nullptr;
    if (personal) {
        t0 = (*personal)[6];
        t1 = (*personal)[7];
        attack = std::max(1, static_cast<int>((*personal)[1]));
        special = std::max(1, static_cast<int>((*personal)[4]));
    }
    const double cap = soft_cap(level);
    const bool boss = percent_override > 0;
    const auto add = [&](int id, double source) {
        if (id <= 0 || !d.allowed(id)) return;
        const auto m = data(id);
        if (!m.valid) return;
        const double power = power_of(m);
        Candidate c{id, 0, 0, power > 0, power >= 100};
        double fit = 1;
        if (power > cap) fit = std::pow(cap / power, 3);
        const bool stab = m.type == t0 || m.type == t1;
        if (c.damaging) {
            const double stat = m.category == 1 ? attack : m.category == 2 ? special : (attack + special) / 2;
            const double match = 0.8 + 0.4 * stat / (attack + special);
            const double effective = power * m.accuracy / 100.0 * (stab ? 1.5 : 1.0) * match;
            c.quality = std::clamp(effective / (cap * 1.5), 0.0, 1.0);
        } else {
            c.quality = 0.45;  // apoyo y estado: valor fijo, ni se descartan ni dominan
        }
        c.normal = source * fit;
        // Jefes: el sorteo favorece los ataques del tipo del Pokémon y deja los de estado en un segundo plano.
        if (boss) c.normal *= c.damaging ? (stab ? 1.6 : 1.0) : 0.6;
        auto [it, inserted] = pool.try_emplace(id, c);
        if (!inserted) it->second.normal = std::max(it->second.normal, c.normal);
    };
    // Nivel: los más recientes pesan más, como los cuatro últimos que lleva un entrenador normal.
    if (species > 0 && static_cast<std::size_t>(species) < d.learnsets.files.size()) {
        const auto& e = d.learnsets.files[static_cast<std::size_t>(species)];
        for (std::size_t at = 0; at + 4 <= e.size() && u16(e, at) != 0xFFFF; at += 4) {
            const int learned = u16(e, at + 2);
            if (learned <= level) add(u16(e, at), 0.5 + 0.5 * std::min(1.0, static_cast<double>(learned) / std::max(1, level)));
        }
    }
    // Huevo y MT: posibles pero menos frecuentes que los de nivel.
    if (species > 0 && static_cast<std::size_t>(species) < d.eggs.files.size()) {
        const auto& e = d.eggs.files[static_cast<std::size_t>(species)];
        if (e.size() >= 2)
            for (std::size_t k = 0; k < u16(e, 0) && 2 + k * 2 + 2 <= e.size(); ++k) add(u16(e, 2 + k * 2), 0.35);
    }
    if (personal)
        for (int bit = 0; bit < zx::kMachineBits; ++bit)
            if (!zx::hm_bit(bit) && bit_set(*personal, bit)) add(d.machines[static_cast<std::size_t>(bit)], 0.35);

    std::vector<Candidate> list;
    for (const auto& [id, c] : pool) list.push_back(c);  // orden por ID: determinista
    std::array<int, 4> out{};
    if (list.empty()) return out;
    Rng rng(d.seed, "trainer-moves/" + std::to_string(kTrainerMovesMigration) + "/" + d.edition + "/" +
                        std::to_string(trainer) + "/" + std::to_string(slot));
    const int percent = percent_override > 0 ? percent_override : trainer_moves_percent(level);
    const int strong_limit = level < 30 ? 1 : 2;
    int strong = 0;
    std::vector<bool> used(list.size());
    const auto draw = [&](bool by_quality, bool damaging_only) -> int {
        double total = 0;
        std::vector<double> weights(list.size());
        for (std::size_t i = 0; i < list.size(); ++i) {
            const auto& c = list[i];
            if (used[i] || (damaging_only && !c.damaging) || (c.strong && strong >= strong_limit)) continue;
            // Por calidad: el mismo peso normal multiplicado por la calidad al cuadrado (sin dejar de ser azar).
            weights[i] = by_quality ? c.normal * (0.05 + c.quality * c.quality) : c.normal;
            total += weights[i];
        }
        if (total <= 0) return -1;
        // Sorteo con enteros: mismo resultado en cualquier compilador.
        constexpr std::uint32_t kScale = 1u << 24;
        std::vector<std::uint64_t> ticks(list.size());
        std::uint64_t sum = 0;
        for (std::size_t i = 0; i < list.size(); ++i) {
            ticks[i] = static_cast<std::uint64_t>(std::llround(weights[i] / total * kScale));
            sum += ticks[i];
        }
        if (!sum) return -1;
        std::uint64_t roll = rng.below(static_cast<std::uint32_t>(std::min<std::uint64_t>(sum, 0xFFFFFFFFu)));
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (roll < ticks[i]) return static_cast<int>(i);
            roll -= ticks[i];
        }
        return -1;
    };
    std::size_t n = 0;
    for (int k = 0; k < 4; ++k) {
        const bool by_quality = rng.below(100) < static_cast<std::uint32_t>(percent);
        const int pick = draw(by_quality, false);
        if (pick < 0) break;
        used[static_cast<std::size_t>(pick)] = true;
        strong += list[static_cast<std::size_t>(pick)].strong;
        out[n++] = list[static_cast<std::size_t>(pick)].id;
    }
    // Al menos un ataque ofensivo si la especie tiene alguno.
    const auto is_damaging = [&](int id) {
        for (const auto& c : list) if (c.id == id) return c.damaging;
        return false;
    };
    if (n && std::none_of(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(n), is_damaging)) {
        const int pick = draw(false, true);
        if (pick >= 0) out[n - 1] = list[static_cast<std::size_t>(pick)].id;
    }
    if (boss) {
        // Un jefe lleva al menos tres ataques si la especie los tiene: se cambian los últimos movimientos de estado.
        for (std::size_t k = n; k-- > 0;) {
            int damaging = 0;
            for (std::size_t j = 0; j < n; ++j) damaging += is_damaging(out[j]);
            if (damaging >= 3) break;
            if (is_damaging(out[k])) continue;
            const int pick = draw(true, true);
            if (pick < 0) break;
            used[static_cast<std::size_t>(pick)] = true;
            out[k] = list[static_cast<std::size_t>(pick)].id;
        }
    }
    return out;
}

namespace {

std::size_t stride_of(const Bytes& tr) { return 8 + (tr[0] & 2 ? 2 : 0) + (tr[0] & 1 ? 8 : 0); }

// Entrenadores a los que se aplica: los que el bucle de entrenadores procesa y que llevan movimientos propios.
bool applies(const Bytes& tr, const Bytes& raw) {
    return tr.size() >= kTrainerRecord && (tr[0] & 1) && raw.size() >= stride_of(tr) * tr[3];
}

}  // namespace

int apply_trainer_moves_v2(const TrainerMovesData& d, const Narc& trainers, Narc& mons, const std::set<int>* only, int percent_override) {
    int count = 0;
    for (std::size_t t = 1; t < trainers.files.size() && t < mons.files.size(); ++t) {
        if (only && !only->count(static_cast<int>(t))) continue;
        const auto& tr = trainers.files[t];
        auto& raw = mons.files[t];
        if (!applies(tr, raw)) continue;
        const std::size_t stride = stride_of(tr);
        const std::size_t moves_at = 8 + (tr[0] & 2 ? 2 : 0);
        for (int k = 0; k < tr[3]; ++k) {
            const std::size_t at = static_cast<std::size_t>(k) * stride;
            const auto moves = trainer_moves_v2(d, u16(raw, at + 4), u16(raw, at + 2), static_cast<int>(t), k, percent_override);
            for (int j = 0; j < 4; ++j) put16(raw, at + moves_at + static_cast<std::size_t>(j) * 2, static_cast<std::uint32_t>(moves[static_cast<std::size_t>(j)]));
            ++count;
        }
    }
    return count;
}

// ---------------------------------------------------------------- Migración ------------------------------------

namespace {

struct Range { std::uint64_t offset; Bytes data; };

bool parse_patch(const Bytes& g5rp, std::vector<Range>& out, std::string& error) {
    if (g5rp.size() < 12 || std::string(g5rp.begin(), g5rp.begin() + 4) != "G5RP" || u32(g5rp, 4) != 1) {
        error = "El parche de la partida no es un G5RP válido.";
        return false;
    }
    std::size_t at = 12;
    for (std::uint32_t k = 0; k < u32(g5rp, 8); ++k) {
        if (at + 12 > g5rp.size()) { error = "Parche de la partida truncado."; return false; }
        Range r;
        r.offset = u32(g5rp, at) | static_cast<std::uint64_t>(u32(g5rp, at + 4)) << 32;
        const std::size_t length = u32(g5rp, at + 8);
        at += 12;
        if (at + length > g5rp.size()) { error = "Parche de la partida truncado."; return false; }
        r.data.assign(g5rp.begin() + static_cast<std::ptrdiff_t>(at), g5rp.begin() + static_cast<std::ptrdiff_t>(at + length));
        at += length;
        out.push_back(std::move(r));
    }
    if (at != g5rp.size()) { error = "El parche de la partida tiene datos de más."; return false; }
    return true;
}

Bytes serialize_patch(const Bytes& original_header, const std::vector<Range>& ranges) {
    Bytes out(original_header.begin(), original_header.begin() + 12);
    for (const auto& r : ranges) {
        const std::size_t at = out.size();
        out.resize(at + 12);
        put32(out, at, static_cast<std::uint32_t>(r.offset));
        put32(out, at + 4, static_cast<std::uint32_t>(r.offset >> 32));
        put32(out, at + 8, static_cast<std::uint32_t>(r.data.size()));
        out.insert(out.end(), r.data.begin(), r.data.end());
    }
    return out;
}

bool read_narc(const NdsRom& image, const char* path, Narc& out, std::string& error) {
    Bytes bytes;
    const auto id = image.file_id(path);
    if (!id || !image.read_file(*id, bytes) || !out.parse(bytes)) {
        error = std::string("No se pudo leer ") + path + " de la partida.";
        return false;
    }
    return true;
}

// Movimientos de las MT de la partida: los del parche (rango del ARM9) o los originales.
bool machine_moves_of(const NdsRom& base, const std::vector<Range>& ranges, std::array<int, zx::kMachineBits>& out,
                      std::string& error) {
    for (int bit = 0; bit < zx::kMachineBits; ++bit) out[static_cast<std::size_t>(bit)] = zx::original_machine_move(bit);
    const auto tables = code::find_tables(base);
    if (!tables.tm_address) { error = "No se encontró la lista de MT de esta ROM."; return false; }
    const std::uint64_t want = *tables.tm_address, size = zx::kMachineBits * 2;
    for (const auto& r : ranges) {
        if (!(r.offset & RomPatch::kArm9Range)) continue;
        const std::uint64_t start = r.offset & ~RomPatch::kArm9Range;
        if (want >= start && want + size <= start + r.data.size())
            for (int bit = 0; bit < zx::kMachineBits; ++bit)
                out[static_cast<std::size_t>(bit)] = u16(r.data, static_cast<std::size_t>(want - start) + static_cast<std::size_t>(bit) * 2);
    }
    return true;
}

}  // namespace

bool needs_trainer_moves_migration(const RandomConfig& cfg, std::string_view manifest_algorithm, int applied_version) {
    return manifest_algorithm == gen5_zx_algorithm && cfg[Option::BetterMovesets] && cfg[Option::Moves] != 3 &&
           applied_version < kTrainerMovesMigration;
}

bool migrate_trainer_moves(const std::filesystem::path& base_rom, const Bytes& run_patch, const RandomConfig& cfg,
                           TrainerMovesMigration& out, std::string& error) {
    out = {};
    std::vector<Range> ranges;
    if (!parse_patch(run_patch, ranges, error)) return false;
    NdsRom base, image;
    if (!base.open(base_rom, error) || !image.open(base_rom, error) || !image.apply_patch(run_patch, error)) return false;
    Narc trainers, mons, learnsets, eggs, personal, moves;
    if (!read_narc(image, kTrainersPath, trainers, error) || !read_narc(image, kMonsPath, mons, error) ||
        !read_narc(image, kLearnsetsPath, learnsets, error) || !read_narc(image, kEggsPath, eggs, error) ||
        !read_narc(image, kPersonalPath, personal, error) || !read_narc(image, kMovesPath, moves, error))
        return false;
    Gen5Catalog catalog;
    if (!load_gen5_catalog(image, catalog, error)) return false;
    std::array<int, zx::kMachineBits> machines{};
    if (!machine_moves_of(base, ranges, machines, error)) return false;
    TrainerMovesData d{learnsets, eggs, personal, moves, machines, cfg.seed, cfg.edition,
                       [&](int id) {
                           return id != kMetronomeMove &&
                                  std::find(catalog.ohko_moves.begin(), catalog.ohko_moves.end(), id) == catalog.ohko_moves.end() &&
                                  std::find(cfg.move_exclude.begin(), cfg.move_exclude.end(), id) == cfg.move_exclude.end();
                       }};
    Narc updated = mons;
    out.mons = apply_trainer_moves_v2(d, trainers, updated);
    // Dónde está el NARC de equipos en el parche: debe estar entero en un rango (la partida lo reescribió).
    const auto file = image.file_id(kMonsPath);
    if (!file) { error = "La ROM no tiene la tabla de equipos de entrenadores."; return false; }
    const auto [start, end] = image.file_range(*file);
    Range* holder = nullptr;
    for (auto& r : ranges)
        if (!(r.offset & RomPatch::kArm9Range) && r.offset <= start && end <= r.offset + r.data.size()) holder = &r;
    if (!holder) { error = "Los equipos de entrenadores no están en el parche de la partida: no se migra."; return false; }
    const std::size_t base_at = static_cast<std::size_t>(start - holder->offset);
    // Solo los bytes de los movimientos: misma longitud de cada miembro, mismo NARC.
    for (std::size_t t = 1; t < trainers.files.size() && t < mons.files.size(); ++t) {
        const auto& before = mons.files[t];
        const auto& after = updated.files[t];
        if (before.size() != after.size()) { error = "La migración cambió el tamaño de un equipo."; return false; }
        if (!applies(trainers.files[t], before)) {
            if (before != after) { error = "La migración tocó un equipo no autorizado."; return false; }
            continue;
        }
        bool trainer_changed = false;
        for (std::size_t i = 0; i < before.size(); ++i) {
            if (before[i] == after[i]) continue;
            const std::size_t stride = stride_of(trainers.files[t]);
            const std::size_t moves_at = 8 + (trainers.files[t][0] & 2 ? 2 : 0);
            const std::size_t in_mon = i % stride;
            if (in_mon < moves_at || in_mon >= moves_at + 8) { error = "La migración intentó cambiar un campo que no es un movimiento."; return false; }
            const std::size_t at = base_at + mons.source_offsets[t] + i;
            if (at >= holder->data.size() || holder->data[at] != before[i]) { error = "El parche no coincide con el NARC leído."; return false; }
            holder->data[at] = after[i];
            out.allowed.push_back(holder->offset + at);
            trainer_changed = true;
        }
        out.trainers += trainer_changed;
    }
    for (std::size_t t = 1; t < trainers.files.size() && t < mons.files.size(); ++t)
        if (applies(trainers.files[t], mons.files[t])) {
            const std::size_t stride = stride_of(trainers.files[t]), moves_at = 8 + (trainers.files[t][0] & 2 ? 2 : 0);
            for (int k = 0; k < trainers.files[t][3]; ++k)
                for (int j = 0; j < 4; ++j) {
                    const std::size_t at = static_cast<std::size_t>(k) * stride + moves_at + static_cast<std::size_t>(j) * 2;
                    out.changed_moves += u16(mons.files[t], at) != u16(updated.files[t], at);
                }
        }
    out.patch = serialize_patch(run_patch, ranges);
    return verify_trainer_moves_migration(base_rom, run_patch, out.patch, out.report, error);
}

bool verify_trainer_moves_migration(const std::filesystem::path& base_rom, const Bytes& before, const Bytes& after,
                                    std::string& report, std::string& error) {
    std::vector<Range> a, b;
    if (!parse_patch(before, a, error) || !parse_patch(after, b, error)) return false;
    if (a.size() != b.size()) { error = "Integridad: cambió el número de rangos del parche."; return false; }
    if (std::vector<std::uint8_t>(before.begin(), before.begin() + 12) != std::vector<std::uint8_t>(after.begin(), after.begin() + 12)) {
        error = "Integridad: cambió la cabecera del parche.";
        return false;
    }
    std::size_t differing_ranges = 0, differing_bytes = 0;
    for (std::size_t k = 0; k < a.size(); ++k) {
        if (a[k].offset != b[k].offset || a[k].data.size() != b[k].data.size()) { error = "Integridad: cambió un rango del parche."; return false; }
        if (a[k].data == b[k].data) continue;
        ++differing_ranges;
        for (std::size_t i = 0; i < a[k].data.size(); ++i) differing_bytes += a[k].data[i] != b[k].data[i];
    }
    if (differing_ranges > 1) { error = "Integridad: la migración cambió más de un rango del parche."; return false; }
    // Semántica: todos los archivos que leen el randomizador y el juego, salvo los equipos, idénticos; en los
    // equipos, especie, nivel, forma, habilidad, dificultad, objeto, tamaño y entrenadores idénticos.
    NdsRom old_image, new_image;
    if (!old_image.open(base_rom, error) || !new_image.open(base_rom, error) ||
        !old_image.apply_patch(before, error) || !new_image.apply_patch(after, error)) return false;
    std::size_t files = 0;
    for (std::uint16_t id = 0; id < old_image.file_count(); ++id) {
        Bytes x, y;
        if (!old_image.read_file(id, x) || !new_image.read_file(id, y)) { error = "Integridad: archivo ilegible."; return false; }
        if (x == y) { ++files; continue; }
        if (id != *old_image.file_id(kMonsPath)) { error = "Integridad: cambió el archivo " + std::to_string(id) + "."; return false; }
    }
    Narc trainers, old_mons, new_mons;
    if (!read_narc(new_image, kTrainersPath, trainers, error) || !read_narc(old_image, kMonsPath, old_mons, error) ||
        !read_narc(new_image, kMonsPath, new_mons, error)) return false;
    if (old_mons.files.size() != new_mons.files.size()) { error = "Integridad: cambió el número de equipos."; return false; }
    std::size_t mons = 0, moves = 0;
    for (std::size_t t = 0; t < old_mons.files.size(); ++t) {
        const auto& x = old_mons.files[t];
        const auto& y = new_mons.files[t];
        if (x.size() != y.size()) { error = "Integridad: cambió el tamaño del equipo " + std::to_string(t) + "."; return false; }
        if (x == y) continue;
        if (t >= trainers.files.size() || !applies(trainers.files[t], x)) { error = "Integridad: cambió un equipo sin movimientos propios."; return false; }
        const std::size_t stride = stride_of(trainers.files[t]), moves_at = 8 + (trainers.files[t][0] & 2 ? 2 : 0);
        for (std::size_t i = 0; i < x.size(); ++i) {
            if (x[i] == y[i]) continue;
            const std::size_t in_mon = i % stride;
            if (in_mon < moves_at || in_mon >= moves_at + 8) {
                error = "Integridad: el equipo " + std::to_string(t) + " cambió fuera de los movimientos.";
                return false;
            }
        }
        for (int k = 0; k < trainers.files[t][3]; ++k) {
            ++mons;
            for (int j = 0; j < 4; ++j) {
                const std::size_t at = static_cast<std::size_t>(k) * stride + moves_at + static_cast<std::size_t>(j) * 2;
                moves += u16(x, at) != u16(y, at);
            }
        }
    }
    report = "Archivos idénticos: " + std::to_string(files) + " de " + std::to_string(old_image.file_count()) +
             ". Rangos distintos: " + std::to_string(differing_ranges) + " (" + std::to_string(differing_bytes) +
             " bytes). Pokémon de entrenador con cambios: " + std::to_string(mons) + "; movimientos cambiados: " +
             std::to_string(moves) + ". Fuera de los campos de movimiento: 0.";
    return true;
}

}  // namespace wl::pokemon::rand
