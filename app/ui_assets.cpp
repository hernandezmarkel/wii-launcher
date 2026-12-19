#include "ui_assets.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <unordered_map>

namespace ui {
namespace {

SDL_Renderer* g_renderer = nullptr;
std::unordered_map<std::string, Image> g_cache;

Image load(const std::string& name) {
    Image out;
    if (!g_renderer) return out;
    HRSRC res = FindResourceA(nullptr, name.c_str(), RT_RCDATA);
    if (!res) return out;
    HGLOBAL handle = LoadResource(nullptr, res);
    if (!handle) return out;
    const void* data = LockResource(handle);
    const DWORD size = SizeofResource(nullptr, res);
    if (!data || !size) return out;
    SDL_IOStream* io = SDL_IOFromConstMem(data, size);
    if (!io) return out;
    SDL_Surface* surface = SDL_LoadPNG_IO(io, true);
    if (!surface) return out;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(g_renderer, surface);
    if (tex) {
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        out.tex = tex;
        out.w = surface->w;
        out.h = surface->h;
    }
    SDL_DestroySurface(surface);
    return out;
}

}  // namespace

void init(SDL_Renderer* renderer) { g_renderer = renderer; }
SDL_Renderer* renderer() { return g_renderer; }

void shutdown() {
    set_species_rom("");
    for (auto& [name, img] : g_cache)
        if (img.tex) SDL_DestroyTexture(img.tex);
    g_cache.clear();
    g_renderer = nullptr;
}

const Image* image(const std::string& name) {
    auto it = g_cache.find(name);
    if (it == g_cache.end()) it = g_cache.emplace(name, load(name)).first;
    return it->second.tex ? &it->second : nullptr;
}

void draw(ImDrawList* d, const Image* img, ImVec2 a, ImVec2 b, ImU32 tint, float rounding, ImDrawFlags flags) {
    if (!img || !img->tex) return;
    const ImTextureRef ref((ImTextureID)(intptr_t)img->tex);
    if (rounding > 0.0f) d->AddImageRounded(ref, a, b, ImVec2(0, 0), ImVec2(1, 1), tint, rounding, flags);
    else d->AddImage(ref, a, b, ImVec2(0, 0), ImVec2(1, 1), tint);
}

void draw_cover(ImDrawList* d, const Image* img, ImVec2 a, ImVec2 b, float rounding, float align_x, ImU32 tint, ImDrawFlags flags) {
    if (!img || !img->tex) return;
    const float bw = b.x - a.x, bh = b.y - a.y;
    if (bw <= 0 || bh <= 0) return;
    const float box = bw / bh, src = (float)img->w / (float)img->h;
    ImVec2 uv0(0, 0), uv1(1, 1);
    if (src > box) {  // la imagen es más ancha: se recorta a los lados
        const float keep = box / src;
        uv0.x = (1.0f - keep) * align_x;
        uv1.x = uv0.x + keep;
    } else {  // más alta: se recorta arriba y abajo
        const float keep = src / box;
        uv0.y = (1.0f - keep) * 0.5f;
        uv1.y = uv0.y + keep;
    }
    const ImTextureRef ref((ImTextureID)(intptr_t)img->tex);
    if (rounding > 0.0f) d->AddImageRounded(ref, a, b, uv0, uv1, tint, rounding, flags);
    else d->AddImage(ref, a, b, uv0, uv1, tint);
}

void icon(ImDrawList* d, const char* name, ImVec2 center, float size, ImU32 color) {
    const Image* img = image(std::string("ic_") + name);
    if (!img) return;
    const float h = size * 0.5f;
    d->AddImage(ImTextureRef((ImTextureID)(intptr_t)img->tex), ImVec2(center.x - h, center.y - h), ImVec2(center.x + h, center.y + h),
                ImVec2(0, 0), ImVec2(1, 1), color);
}

}  // namespace ui
