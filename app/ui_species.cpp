// Iconos de especie de Gen V leídos de la ROM del usuario. No se guardan en disco ni salen del equipo.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>

#include "ui_assets.h"
#include "wl/pokemon/rand/expansion.h"
#include "wl/pokemon/rand/nds.h"

namespace ui {
namespace {
using namespace wl::pokemon::rand;
std::string g_rom;
bool g_built = false;
std::map<int, Image> g_icons;

void build() {
    g_built = true;
    SDL_Renderer* r = renderer();
    if (g_rom.empty() || !r) return;
    NdsRom rom;
    std::string error;
    if (!rom.open(std::filesystem::u8path(g_rom), error)) return;
    Bytes header, code, narc;
    const auto file = rom.file_id("a/0/0/7");
    if (!file || !rom.read(0, 0x30, header) || !rom.read(u32(header, 0x20), u32(header, 0x2C), code) || !rom.read_file(*file, narc) ||
        narc.size() < 0x30)
        return;
    const Bytes arm9 = blz_decompress(code);
    // Tabla de paletas del ARM9: un byte por especie (nibble bajo macho, alto hembra); empieza con 0, 11, 11, 11…
    static const std::uint8_t start[] = {0, 0x11, 0x11, 0x11, 0, 0, 0, 0, 0x22, 0x22};
    const auto at = std::search(arm9.begin(), arm9.end(), std::begin(start), std::end(start));
    if (at == arm9.end() || arm9.end() - at < 650) return;
    const std::size_t fat = 0x1C, fnt = 0x10 + u32(narc, 0x14), count = u16(narc, 0x18);
    const std::size_t img = fnt + u32(narc, fnt + 4) + 8;
    const auto slice = [&](std::size_t i, Bytes& out) {
        if (i >= count) return false;
        const std::size_t s = img + u32(narc, fat + i * 8), e = img + u32(narc, fat + i * 8 + 4);
        if (e > narc.size() || e < s) return false;
        out.assign(narc.begin() + static_cast<std::ptrdiff_t>(s), narc.begin() + static_cast<std::ptrdiff_t>(e));
        return true;
    };
    Bytes pal;
    if (!slice(0, pal) || pal.size() < 0x28 + 96) return;
    for (int species = 1; species <= 649; ++species) {
        Bytes gfx;
        if (!slice(2 * (static_cast<std::size_t>(species) + 4), gfx) || gfx.size() < 0x30 + 512) continue;
        const int p = std::min<int>(*(at + species) & 15, 2);
        std::uint32_t px[32 * 32];
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x) {
                const int tile = (y / 8) * 4 + x / 8;
                const int v = gfx[0x30 + tile * 32 + (y % 8) * 4 + (x % 8) / 2];
                const int c = (x & 1) ? v >> 4 : v & 15;
                const unsigned col = u16(pal, 0x28 + p * 32 + c * 2);
                px[y * 32 + x] = c ? 0xFF000000u | ((col & 31) * 255 / 31) << 16 | (((col >> 5) & 31) * 255 / 31) << 8 | (((col >> 10) & 31) * 255 / 31)
                                   : 0u;
            }
        SDL_Texture* tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 32, 32);
        if (!tex) continue;
        SDL_UpdateTexture(tex, nullptr, px, 32 * 4);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        g_icons[species] = Image{tex, 32, 32};
    }
}
}  // namespace

void set_species_rom(const std::string& utf8_path) {
    if (utf8_path == g_rom) return;
    for (auto& [id, image] : g_icons) SDL_DestroyTexture(image.tex);
    g_icons.clear();
    g_rom = utf8_path;
    g_built = false;
}

const Image* species_icon(int national_id) {
    if (!g_built) build();
    const auto it = g_icons.find(national_id);
    return it == g_icons.end() ? nullptr : &it->second;
}
}  // namespace ui
