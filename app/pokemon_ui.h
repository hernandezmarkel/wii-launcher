#pragma once

#include "wl/pokemon/model.h"

#include <memory>

struct SDL_Window;
struct ImFont;

namespace wl {

class Prefs;

class PokemonUi {
public:
    PokemonUi();
    ~PokemonUi();
    void init(Prefs& prefs, SDL_Window* window, const char* preview);
    void open();
    void draw(ImFont* normal, ImFont* strong, float scale);
    void drop(const char* file);
    bool busy() const;

private:
    struct View;
    std::unique_ptr<View> view_;
};

}  // namespace wl
