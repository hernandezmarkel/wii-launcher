#include "wl/pokemon/rand/core.h"

#include <algorithm>
#include <array>
#include <cstdio>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#endif

namespace wl::pokemon::rand {

std::string sha256_hex(const void* data, std::size_t size) {
    unsigned char digest[32]{};
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0) {
        if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
            BCryptHashData(hash, static_cast<PUCHAR>(const_cast<void*>(data)), static_cast<ULONG>(size), 0);
            BCryptFinishHash(hash, digest, sizeof digest, 0);
            BCryptDestroyHash(hash);
        }
        BCryptCloseAlgorithmProvider(alg, 0);
    }
#endif
    std::string out;
    char hex[3];
    for (unsigned char b : digest) { std::snprintf(hex, sizeof hex, "%02x", b); out += hex; }
    return out;
}

Rng::Rng(std::string_view seed, std::string_view stream) {
    std::string input(seed);
    input.push_back('\0');
    input.append(stream);
    const auto hex = sha256_hex(input);
    for (int i = 0; i < 4; ++i) s_[i] = std::stoull(hex.substr(static_cast<std::size_t>(i) * 16, 16), nullptr, 16);
    if (!(s_[0] | s_[1] | s_[2] | s_[3])) s_[0] = 1;
}

std::uint64_t Rng::next() {
    const auto rotl = [](std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); };
    const std::uint64_t result = rotl(s_[1] * 5, 7) * 9, t = s_[1] << 17;
    s_[2] ^= s_[0]; s_[3] ^= s_[1]; s_[1] ^= s_[2]; s_[0] ^= s_[3]; s_[2] ^= t; s_[3] = rotl(s_[3], 45);
    return result;
}

std::uint32_t Rng::below(std::uint32_t n) {
    const std::uint64_t limit = UINT64_MAX - UINT64_MAX % n;
    std::uint64_t x;
    do x = next(); while (x >= limit);
    return static_cast<std::uint32_t>(x % n);
}

int generation_of(int n) {
    static constexpr std::array<int, 9> last{151, 251, 386, 493, 649, 721, 809, 905, 1025};
    for (std::size_t g = 0; g < last.size(); ++g) if (n >= 1 && n <= last[g]) return static_cast<int>(g) + 1;
    return 0;
}

namespace {
bool in(const int* begin, const int* end, int n) { return std::find(begin, end, n) != end; }
// Clasificación oficial por número nacional (hechos públicos), ampliable a futuras generaciones.
constexpr int legendary[] = {144, 145, 146, 150, 243, 244, 245, 249, 250, 377, 378, 379, 380, 381, 382, 383, 384,
    480, 481, 482, 483, 484, 485, 486, 487, 488, 638, 639, 640, 641, 642, 643, 644, 645, 646,
    716, 717, 718, 772, 773, 785, 786, 787, 788, 789, 790, 791, 792, 800, 888, 889, 890, 891, 892, 894, 895, 896,
    897, 898, 905, 1001, 1002, 1003, 1004, 1007, 1008, 1014, 1015, 1016, 1017, 1024};
constexpr int mythical[] = {151, 251, 385, 386, 489, 490, 491, 492, 493, 494, 647, 648, 649, 719, 720, 721, 801, 802,
    807, 808, 809, 893, 1025};
constexpr int ultra[] = {793, 794, 795, 796, 797, 798, 799, 803, 804, 805, 806};
}  // namespace

bool is_legendary(int n) { return in(std::begin(legendary), std::end(legendary), n); }
bool is_mythical(int n) { return in(std::begin(mythical), std::end(mythical), n); }
bool is_ultra_beast(int n) { return in(std::begin(ultra), std::end(ultra), n); }

}  // namespace wl::pokemon::rand
