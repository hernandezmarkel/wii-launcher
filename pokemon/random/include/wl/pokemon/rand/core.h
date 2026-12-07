#pragma once
// Núcleo común del randomizador: semillas, PRNG con flujos por categoría y tablas de especies por número
// nacional. No depende de ningún juego; los adaptadores (gen5.h, futuros DS de Gen IV) aportan los datos.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon::rand {

std::string sha256_hex(const void* data, std::size_t size);
inline std::string sha256_hex(std::string_view text) { return sha256_hex(text.data(), text.size()); }

// xoshiro256** sembrado con SHA-256(semilla, flujo). Cada categoría usa su propio flujo, así que activar
// una opción no altera lo que sale en las demás. No depende de la plataforma, el locale ni el reloj.
class Rng {
public:
    Rng(std::string_view seed, std::string_view stream);
    std::uint64_t next();
    std::uint32_t below(std::uint32_t n);  // uniforme en [0, n), sin sesgo; n > 0
    bool chance(std::uint32_t numerator, std::uint32_t denominator) { return below(denominator) < numerator; }
    template <class T> const T& pick(const std::vector<T>& v) { return v[below(static_cast<std::uint32_t>(v.size()))]; }
    template <class T> void shuffle(std::vector<T>& v) {
        for (std::size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[below(static_cast<std::uint32_t>(i))]);
    }

private:
    std::uint64_t s_[4];
};

// Generación por número nacional (1..1025); 0 si está fuera de las tablas conocidas.
int generation_of(int national);
bool is_legendary(int national);
bool is_mythical(int national);
bool is_ultra_beast(int national);

}  // namespace wl::pokemon::rand
