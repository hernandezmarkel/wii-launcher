#pragma once
// Recursos gráficos del diseño (iconos, portadas, marca, cartuchos). Van incrustados en el ejecutable
// como recursos RCDATA (app/assets/*.png): no hay carpeta aparte que mantener ni que actualizar.
#include <SDL3/SDL.h>

#include <string>

#include "imgui.h"

namespace ui {

struct Image {
    SDL_Texture* tex = nullptr;
    int w = 0, h = 0;
    explicit operator bool() const { return tex != nullptr; }
};

void init(SDL_Renderer* renderer);
SDL_Renderer* renderer();
// Iconos de especie sacados de la ROM del propio usuario (a/0/0/7), solo en memoria. nullptr si no hay ROM o la especie no es de Gen V.
void set_species_rom(const std::string& utf8_path);
const Image* species_icon(int national_id);
void shutdown();

// Imagen incrustada por nombre (sin «.png»), p. ej. "ic_jugar", "cover_pokemon". nullptr si no existe.
const Image* image(const std::string& name);

// Dibuja la imagen estirada al rectángulo (esquinas redondeadas opcionales).
void draw(ImDrawList* d, const Image* img, ImVec2 a, ImVec2 b, ImU32 tint = IM_COL32_WHITE, float rounding = 0.0f,
          ImDrawFlags flags = 0);
// Rellena el rectángulo recortando la imagen (como object-fit: cover). align_x: 0 izquierda, 1 derecha.
void draw_cover(ImDrawList* d, const Image* img, ImVec2 a, ImVec2 b, float rounding, float align_x = 1.0f,
                ImU32 tint = IM_COL32_WHITE, ImDrawFlags flags = 0);
// Icono monocromo (los PNG son blancos): se tiñe con `color`. `center` es el centro y `size` el lado en píxeles lógicos.
void icon(ImDrawList* d, const char* name, ImVec2 center, float size, ImU32 color);

}  // namespace ui
