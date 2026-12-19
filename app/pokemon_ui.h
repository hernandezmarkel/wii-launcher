#pragma once

#include "wl/pokemon/model.h"

#include <memory>
#include <string>
#include <vector>

struct SDL_Window;
struct ImFont;

namespace wl {

class Prefs;
namespace account { class AccountService; }

class PokemonUi {
public:
    PokemonUi();
    ~PokemonUi();
    void init(Prefs& prefs, SDL_Window* window, const char* preview);
    void open();
    void draw(ImFont* normal, ImFont* strong, float scale);
    void drop(const char* file);
    bool busy() const;
    // Cuenta de Erronka Ports para la nube de partidas (nulo = sin cuenta). shutdown_cloud antes de destruirla.
    void set_accounts(account::AccountService* accounts);
    void shutdown_cloud();
    struct NavEntry { int id; const char* label; const char* icon; bool selected; };
    std::vector<NavEntry> nav_entries() const;
    void nav_go(int id);
    std::string title() const;
    std::string subtitle() const;

private:
    struct View;
    std::unique_ptr<View> view_;
};

}  // namespace wl
