// Launcher unificado: biblioteca de juegos, ficha por juego y sala online.
// La UI solo habla con el contrato de adaptadores (wl/adapter.h); no sabe nada de cada juego.
// Bucle por eventos: sin entrada ni trabajo pendiente la ventana no redibuja (CPU ~0 en reposo).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <cctype>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "ui_assets.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "mods_service.h"
#include "prefs.h"
#include "pokemon_ui.h"
#include "update_service.h"
#include "wl/account/service.h"
#include "wl/catalog.h"
#include "wl/mods/launch.h"
#include "wl/mods/lobby_mods.h"
#include "wl/mods/session.h"
#include "wl/process.h"
#include "wl/update.h"

using namespace wl;
using Clock = std::chrono::steady_clock;

namespace {

// ---------------------------------------------------------------- estilo

struct Palette {
    // Diseño Erronka Ports (Astra): fondo azul noche, tarjetas azul pizarra y acento menta.
    ImU32 bg = IM_COL32(13, 16, 24, 255);
    ImU32 sidebar = IM_COL32(19, 23, 34, 255);
    ImU32 card = IM_COL32(25, 31, 45, 255);
    ImU32 card_hover = IM_COL32(33, 41, 59, 255);
    ImU32 field = IM_COL32(13, 16, 24, 255);
    ImU32 line = IM_COL32(42, 51, 69, 255);
    ImU32 line_strong = IM_COL32(54, 64, 84, 255);
    ImU32 text = IM_COL32(244, 246, 251, 255);
    ImU32 dim = IM_COL32(168, 176, 195, 255);
    ImU32 faint = IM_COL32(116, 126, 148, 255);
    ImU32 accent = IM_COL32(108, 241, 207, 255);
    ImU32 accent_hover = IM_COL32(138, 245, 219, 255);
    ImU32 accent_press = IM_COL32(86, 214, 182, 255);
    ImU32 accent_ink = IM_COL32(6, 34, 28, 255);
    ImU32 accent_soft = IM_COL32(27, 51, 54, 255);
    ImU32 accent_edge = IM_COL32(60, 150, 132, 255);
    ImU32 tile = IM_COL32(36, 48, 67, 255);
    ImU32 ok = IM_COL32(108, 241, 207, 255);
    ImU32 warn = IM_COL32(245, 199, 106, 255);
    ImU32 bad = IM_COL32(255, 122, 122, 255);
    ImU32 info = IM_COL32(120, 182, 255, 255);
} P;

ImVec4 v4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

// Escala de pantalla de Windows (125 %, 150 %...). Toda medida fija pasa por px().
float g_scale = 1.0f;
float px(float v) { return v * g_scale; }

ImFont* g_regular = nullptr;
ImFont* g_semibold = nullptr;

// Color de cada ficha: generado desde game_id, sin arte del juego (no se usan assets propietarios).
ImU32 tile_color(const std::string& id) {
    static const ImU32 colors[] = {IM_COL32(230, 80, 90, 255), IM_COL32(70, 150, 240, 255), IM_COL32(60, 190, 120, 255),
                                   IM_COL32(240, 160, 50, 255), IM_COL32(150, 110, 230, 255)};
    unsigned h = 2166136261u;
    for (char c : id) h = (h ^ (unsigned char)c) * 16777619u;
    return colors[h % (sizeof colors / sizeof colors[0])];
}

std::string initials(const std::string& name) {
    std::string out;
    bool start = true;
    for (char c : name) {
        if (c == ' ' || c == '.') { start = true; continue; }
        if (start && out.size() < 2 && ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) out += c;
        start = false;
    }
    return out.empty() ? "?" : out;
}

void text(ImFont* font, float size, ImU32 color, const char* s, float wrap = 0.0f) {
    ImGui::PushFont(font, size);
    ImGui::PushStyleColor(ImGuiCol_Text, v4(color));
    if (wrap > 0) ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + wrap);
    ImGui::TextUnformatted(s);
    if (wrap > 0) ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
}

enum class Btn { Primary, Secondary, Ghost };

// Botón del diseño: 44 px de alto, esquinas de 12, icono opcional a la izquierda. Misma firma de siempre.
bool button(const char* label, Btn kind, bool enabled, float width = 0.0f, const char* why_disabled = nullptr, const char* icon = nullptr) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    const char* end = ImGui::FindRenderedTextEnd(label);
    std::string shown(label, end);
    while (!shown.empty() && shown.front() == ' ') shown.erase(shown.begin());
    while (!shown.empty() && shown.back() == ' ') shown.pop_back();
    ImGui::PushFont(g_semibold, 16.5f);
    const ImVec2 ts = ImGui::CalcTextSize(shown.c_str());
    ImGui::PopFont();
    const float icon_w = icon ? px(20) + px(10) : 0.0f;
    const float height = px(44);
    const ImVec2 size(width > 0 ? width : ts.x + icon_w + px(36), height);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    const ImGuiID id = window->GetID(label);
    ImGui::BeginDisabled(!enabled);
    ImGui::ItemSize(size, 0.0f);
    bool pressed = false, hovered = false, held = false;
    if (ImGui::ItemAdd(bb, id)) pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    ImDrawList* d = window->DrawList;
    ImU32 fill, border = 0, ink;
    if (kind == Btn::Primary) {
        fill = held ? P.accent_press : hovered ? P.accent_hover : P.accent;
        ink = P.accent_ink;
    } else {
        fill = kind == Btn::Secondary ? (held ? P.card : hovered ? IM_COL32(40, 50, 72, 255) : IM_COL32(30, 38, 56, 255))
                                      : (held ? IM_COL32(255, 255, 255, 10) : hovered ? IM_COL32(255, 255, 255, 14) : 0);
        border = hovered ? P.line_strong : P.line;
        ink = P.text;
    }
    const float r = px(12);
    if (fill) d->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(fill), r);
    if (border) d->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(border), r);
    ImGui::PushFont(g_semibold, 16.5f);
    const float content = ts.x + icon_w;
    float x = bb.Min.x + (size.x - content) * 0.5f;
    const float cy = bb.Min.y + size.y * 0.5f;
    if (icon) {
        ui::icon(d, icon, ImVec2(x + px(10), cy), px(20), ImGui::GetColorU32(ink));
        x += icon_w;
    }
    d->AddText(ImVec2(x, cy - ts.y * 0.5f), ImGui::GetColorU32(ink), shown.c_str());
    ImGui::PopFont();
    ImGui::RenderNavCursor(bb, id);
    ImGui::EndDisabled();
    if (!enabled && why_disabled && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", why_disabled);
    return pressed && enabled;
}

void chip(const char* label, ImU32 color) {
    ImGui::PushFont(g_semibold, 12.5f);
    ImVec2 size = ImGui::CalcTextSize(label);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 box(size.x + px(20), size.y + px(8));
    ImDrawList* d = ImGui::GetWindowDrawList();
    ImU32 bgc = (color & 0x00FFFFFF) | (34u << 24);
    d->AddRectFilled(pos, ImVec2(pos.x + box.x, pos.y + box.y), bgc, box.y * 0.5f);
    d->AddText(ImVec2(pos.x + px(10), pos.y + px(4)), color, label);
    ImGui::Dummy(box);
    ImGui::PopFont();
}

// Rótulo en mayúsculas con letras separadas (WII, NINTENDO DS, ÚLTIMA PARTIDA).
void caps_label(ImDrawList* d, ImVec2 pos, const char* s, ImU32 color, float size = 12.0f, float spacing = 2.0f) {
    ImGui::PushFont(g_semibold, size);
    float x = pos.x;
    for (const char* p = s; *p;) {
        unsigned int cp = 0;
        const int n = ImTextCharFromUtf8(&cp, p, nullptr);
        if (n <= 0) break;
        char buf[8] = {};
        std::memcpy(buf, p, (size_t)n);
        d->AddText(ImVec2(x, pos.y), color, buf);
        x += ImGui::CalcTextSize(buf).x + px(spacing);
        p += n;
    }
    ImGui::PopFont();
}

float caps_width(const char* s, float size = 12.0f, float spacing = 2.0f) {
    ImGui::PushFont(g_semibold, size);
    float w = 0;
    for (const char* p = s; *p;) {
        unsigned int cp = 0;
        const int n = ImTextCharFromUtf8(&cp, p, nullptr);
        if (n <= 0) break;
        char buf[8] = {};
        std::memcpy(buf, p, (size_t)n);
        w += ImGui::CalcTextSize(buf).x + px(spacing);
        p += n;
    }
    ImGui::PopFont();
    return w;
}

void apply_style(float scale) {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowPadding = ImVec2(px(0), px(0));
    s.FramePadding = ImVec2(px(16), px(13));
    s.ItemSpacing = ImVec2(px(10), px(10));
    s.FrameRounding = 12;
    s.ChildRounding = 16;
    s.PopupRounding = 14;
    s.GrabRounding = 8;
    s.WindowBorderSize = 0;
    s.ChildBorderSize = 0;
    s.FrameBorderSize = 1;
    s.PopupBorderSize = 1;
    s.ScrollbarSize = 10;
    s.ScrollbarRounding = 8;
    s.Colors[ImGuiCol_WindowBg] = v4(P.bg);
    s.Colors[ImGuiCol_ChildBg] = v4(P.card);
    s.Colors[ImGuiCol_PopupBg] = v4(IM_COL32(30, 38, 56, 255));
    s.Colors[ImGuiCol_Text] = v4(P.text);
    s.Colors[ImGuiCol_TextDisabled] = v4(P.faint);
    s.Colors[ImGuiCol_FrameBg] = v4(IM_COL32(30, 38, 56, 255));
    s.Colors[ImGuiCol_FrameBgHovered] = v4(IM_COL32(36, 45, 66, 255));
    s.Colors[ImGuiCol_FrameBgActive] = v4(IM_COL32(36, 45, 66, 255));
    s.Colors[ImGuiCol_Border] = v4(P.line);
    s.Colors[ImGuiCol_NavCursor] = v4(P.accent);
    s.Colors[ImGuiCol_CheckMark] = v4(P.accent);
    s.Colors[ImGuiCol_Button] = v4(IM_COL32(30, 38, 56, 255));
    s.Colors[ImGuiCol_ButtonHovered] = v4(IM_COL32(40, 50, 72, 255));
    s.Colors[ImGuiCol_ButtonActive] = v4(P.card);
    s.Colors[ImGuiCol_Header] = v4(P.card_hover);
    s.Colors[ImGuiCol_HeaderHovered] = v4(P.card_hover);
    s.Colors[ImGuiCol_HeaderActive] = v4(P.line);
    s.Colors[ImGuiCol_Tab] = v4(P.card);
    s.Colors[ImGuiCol_TabHovered] = v4(P.card_hover);
    s.Colors[ImGuiCol_TabSelected] = v4(P.line);
    s.Colors[ImGuiCol_TabSelectedOverline] = v4(P.accent);
    s.Colors[ImGuiCol_ScrollbarBg] = v4(IM_COL32(0, 0, 0, 0));
    s.Colors[ImGuiCol_ScrollbarGrab] = v4(P.line);
    s.Colors[ImGuiCol_ScrollbarGrabHovered] = v4(P.line_strong);
    s.Colors[ImGuiCol_PlotHistogram] = v4(P.accent);
    s.Colors[ImGuiCol_SliderGrab] = v4(P.accent);
    s.Colors[ImGuiCol_SliderGrabActive] = v4(P.accent_hover);
    s.Colors[ImGuiCol_Separator] = v4(P.line);
    s.ScaleAllSizes(scale);
    s.FontScaleDpi = scale;
}

// ---------------------------------------------------------------- estado

struct Game {
    Manifest manifest;
    std::unique_ptr<GameAdapter> adapter;
    fs::path root;
    // Resultado de probe(), escrito por un hilo de fondo.
    std::mutex mutex;
    bool probing = false;
    bool probed = false;
    InstallStatus status;
    double probe_ms = 0;
    // Juego en marcha.
    std::atomic<long long> running_pid{0};
    std::atomic<bool> preparing{false};   // preparando el disco virtual de los mods antes de lanzar
    std::atomic<bool> end_session_on_exit{false};   // partida online con perfil de sesión: volver al habitual al cerrar
    std::optional<account::SaveLocation> completed_account_save;
    bool account_queue_checked = false;
    std::string message;
    bool message_bad = false;
    // Online con servidor en la LAN (lan_wfc): IP del anfitrión que se escribe en la configuración del juego.
    char lan_ip[64] = {};
    bool lan_loaded = false;
};

enum class Page { Game, Room, Launcher, Mods, Account, Pokemon };

struct App {
    std::vector<std::unique_ptr<Game>> games;
    std::vector<std::string> catalog_errors;
    int selected = 0;
    bool game_detail = false;   // ficha «Instalación y versión» de la biblioteca
    int mods_tab = 0;           // Mods: 0 instalados, 1 perfiles, 2 importar, 3 explorar, 4 actualizaciones
    int account_mode = 0;       // 0 iniciar sesión, 1 crear cuenta (solo interfaz)
    int account_tab = 0;        // Cuenta: 0 perfil, 1 guardados de Wii, 2 copias de mods
    int settings_tab = -1;      // Ajustes: 0 actualizaciones, 1 preferencias, 2 novedades
    Page page = Page::Game;
    Prefs prefs;
    PokemonUi pokemon;
    std::unique_ptr<account::AccountService> accounts;
    char account_email[255] = {};
    char account_password[256] = {};
    char account_code[2048] = {};  // código de seis dígitos o enlace del correo de recuperación
    char account_alias[25] = {};
    bool account_recovery = false;
    fs::path account_confirm_enable;
    fs::path account_confirm_restore;
    std::string account_save_revision;
    std::string account_queue_owner;
    std::unique_ptr<RoomSession> room;
    int room_game = -1;
    char name[32] = {};
    bool room_name_from_account = false;
    char address[64] = {};
    int port = 0;
    int start_option = 1;
    std::string room_error;
    std::vector<std::string> addresses;
    std::atomic<int> pending{0};  // trabajos de fondo que piden redibujar
    // Autoactualización del launcher (solo el launcher; nunca los juegos).
    std::unique_ptr<UpdateService> updates;
    bool update_later = false;      // «Más tarde»: no se vuelve a mostrar el aviso en esta sesión
    std::string installers_seen;    // aviso de instaladores ya leído (Entendido)
    std::string update_notice;      // resultado de una actualización anterior (éxito, fallo o recuperación)
    bool update_notice_bad = false;
    std::string update_why_not;     // por qué no se puede aplicar ahora
    bool quit_for_update = false;
    // Mods (docs/mods/). Subsistema aparte del updater.
    std::unique_ptr<ModsService> mods;
    int mods_game = -1;
    char mod_name[64] = {};
    char mod_version[32] = {};
    bool mod_activate = true;
    char new_profile[40] = {};
    std::string confirm_uninstall;   // clave pendiente de confirmar
    char gb_search[64] = {};
    int64_t consent_file = 0;       // archivo de GameBanana esperando «Sí, descargar»
    int gb_requested = -1;          // juego cuyo catálogo ya se pidió (evita pedirlo en cada fotograma)
    std::unique_ptr<mods::ManifestServer> manifest_server;   // anfitrión: publica sus mods junto a la sala
    bool auto_join = false;         // «unirme automáticamente cuando esté listo» (casilla)
    bool auto_join_armed = false;   // el usuario pidió preparar los mods con esa casilla marcada
    bool sync_consent = false;      // lista de descargas de la sala a la vista, esperando «Sí»
    bool join_preflight = false;
    bool ready_pending = false;
    std::string room_fingerprint;    // conjunto de mods con el que se entró en la sala (se revalida al empezar)
};

App* g_app = nullptr;
Uint32 g_wake_event = 0;

void wake() {
    SDL_Event e{};
    e.type = g_wake_event;
    SDL_PushEvent(&e);
}

void probe(Game& g) {
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        if (g.probing || !g.adapter) return;
        g.probing = true;
    }
    std::thread([&g] {
        auto t0 = Clock::now();
        InstallStatus s = g.adapter->probe(g.root);
        double ms = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
        {
            std::lock_guard<std::mutex> lock(g.mutex);
            g.status = s;
            g.probe_ms = ms;
            g.probed = true;
            g.probing = false;
        }
        wake();
    }).detach();
}

void set_message(Game& g, const std::string& msg, bool bad) {
    std::lock_guard<std::mutex> lock(g.mutex);
    g.message = msg;
    g.message_bad = bad;
}

// Vuelve al perfil de mods habitual si el activo es el temporal de una sala (C20). Rápido y sin red.
void end_mod_session(const Game& g) {
    const std::string& id = g.manifest.game_id;
    std::error_code ec;
    if (!mods::game_support(id) || !fs::exists(mods::default_mods_root(id) / "profiles" / "session.json", ec)) return;
    mods::ModStore store(id, mods::default_mods_root(id), mods::extracted_dir(id, g.root));
    std::string e;
    if (store.open(e)) store.end_session(e);
}

std::atomic<bool> g_minimize_launcher{false};

// El online arranca el juego por un evento de red, no por un clic: Windows no le da el primer plano y su
// ventana puede quedar detrás del launcher (el juego corre «invisible»). Se busca su ventana y se trae al
// frente; si Windows no lo permite, el launcher se minimiza para que se vea.
void bring_game_to_front(long long pid) {
#ifdef _WIN32
    AllowSetForegroundWindow(static_cast<DWORD>(pid));
    std::thread([pid] {
        struct Find { DWORD pid; HWND hwnd; };
        for (int i = 0; i < 600; ++i) {   // hasta 60 s: en red el juego espera a los demás antes de abrir su ventana
            Find f{static_cast<DWORD>(pid), nullptr};
            EnumWindows([](HWND h, LPARAM lp) -> BOOL {
                auto* f = reinterpret_cast<Find*>(lp);
                DWORD owner = 0;
                GetWindowThreadProcessId(h, &owner);
                if (owner == f->pid && IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) { f->hwnd = h; return FALSE; }
                return TRUE;
            }, reinterpret_cast<LPARAM>(&f));
            if (f.hwnd) {
                if (IsIconic(f.hwnd)) ShowWindow(f.hwnd, SW_RESTORE);
                BringWindowToTop(f.hwnd);
                SetForegroundWindow(f.hwnd);
                if (GetForegroundWindow() != f.hwnd) {
                    g_minimize_launcher = true;
                    wake();
                }
                return;
            }
            DWORD code = 0;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
            bool alive = h && GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
            if (h) CloseHandle(h);
            if (!alive) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }).detach();
#else
    (void)pid;
#endif
}

void launch(Game& g, const LaunchSpec& spec, std::optional<account::SaveLocation> account_save = {}) {
    if (g.running_pid.load() != 0) {
        set_message(g, "El juego ya está abierto.", false);
        return;
    }
    std::error_code e;
    fs::create_directories(g.root / "logs", e);
    Spawned p = spawn(spec);
    if (!p.ok) {
        set_message(g, p.error, true);
        return;
    }
    set_message(g, "Juego iniciado.", false);
    g.running_pid = p.pid;
    bring_game_to_front(p.pid);
    // Un hilo espera a que el juego termine; la UI no se bloquea.
    std::thread([&g, pid = p.pid, account_save = std::move(account_save)] {
        int code = wait_exit(pid, -1);
        if (g.end_session_on_exit.exchange(false)) end_mod_session(g);
        {
            std::lock_guard<std::mutex> lock(g.mutex);
            g.running_pid = 0;
            if (code == 0) {
                if (account_save) g.completed_account_save = account_save;
                g.message = "El juego se ha cerrado.";
                g.message_bad = false;
            } else {
                g.message = "El juego se cerró con el código " + std::to_string(code) + ". Mira logs\\game.log en su carpeta.";
                g.message_bad = true;
            }
        }
        wake();
    }).detach();
}

// Fingerprint del perfil de mods activo («vanilla» si no hay mods o el juego no los admite). Rápido: no
// lee los archivos de los mods, solo sus mod.json y el perfil.
std::string active_fingerprint(const Game& g, std::string* error = nullptr) {
    const std::string& id = g.manifest.game_id;
    if (!mods::game_support(id)) return mods::kVanilla;
    std::error_code ec;
    if (!fs::exists(mods::default_mods_root(id) / "profiles", ec)) return mods::kVanilla;
    mods::ModStore store(id, mods::default_mods_root(id), mods::extracted_dir(id, g.root));
    std::string e;
    mods::Profile p;
    if (!store.open(e) || !store.load_profile(store.active_profile(), p, e)) {
        if (error) *error = e;
        return mods::kVanilla;
    }
    mods::Effective eff = store.compute(p);
    if (!eff.problems.empty() && error) *error = eff.problems.front();
    return eff.fingerprint;
}

// Lanza con el perfil de mods activo. El disco virtual se prepara en un hilo (enlaces y hashes) y solo
// entonces se abre el juego. `expected`: fingerprint acordado en la sala; si el perfil cambió desde
// entonces, no se lanza (nunca se juega online con otro conjunto de mods).
void launch_modded(Game& g, LaunchSpec spec, std::string expected = {},
                   std::optional<account::SaveLocation> account_save = {}) {
    if (g.running_pid.load() != 0 || g.preparing.exchange(true)) {
        set_message(g, "El juego ya está abierto o preparándose.", false);
        return;
    }
    set_message(g, "Preparando los mods…", false);
    wake();
    std::thread([&g, spec, expected, account_save = std::move(account_save)]() mutable {
        mods::LaunchMods info;
        std::string error;
        bool ok = mods::prepare_launch(g.manifest.game_id, g.root, spec, info, error);
        if (ok && !expected.empty() && info.fingerprint != expected) {
            ok = false;
            error = "Tus mods han cambiado desde que entraste en la sala: no se abre el juego para no desincronizar la partida.";
        }
        if (ok && account_save) {
            const auto running = [&] { return account::game_process_running(g.manifest.game_id); };
            ok = account::launch_with_save_location(spec, *account_save, running, error);
        }
        if (!ok) {
            set_message(g, "No se puede lanzar con mods: " + error, true);
            if (!expected.empty()) end_mod_session(g);
        } else {
            if (!expected.empty()) g.end_session_on_exit = true;
            launch(g, spec, std::move(account_save));
        }
        g.preparing = false;
        wake();
    }).detach();
}

const char* capability_text(const Manifest& m) {
    if (m.status == GameStatus::Planned) return "Previsto";
    if (m.has("lan_host") && m.has("lan_join")) return "Offline · Online por LAN o VPN";
    if (m.has("lan_wfc")) return "Offline · Online por LAN (beta)";
    return "Offline";
}

// ---------------------------------------------------------------- vistas

// Nombre de los recursos del diseno de cada juego (ids del manifiesto -> archivos de app/assets).
std::string asset_id(const std::string& id) {
    if (id == "wiiparty") return "wii_party";
    if (id == "mp9") return "mario_party_9";
    if (id == "mkwii") return "mario_kart_wii";
    std::string out = id;
    for (char& c : out)
        if (c == '-') c = '_';
    return out;
}

constexpr float kSideW = 240.0f;   // ancho de la barra lateral (lógico)
constexpr float kPadX = 36.0f;     // margen lateral del contenido

// Rectángulo redondeado con degradado horizontal (los vértices se recolorean después de dibujar).
void fill_gradient_h(ImDrawList* d, ImVec2 a, ImVec2 b, float rounding, ImU32 left, ImU32 right) {
    const int v0 = d->VtxBuffer.Size;
    d->AddRectFilled(a, b, IM_COL32_WHITE, rounding);
    const int v1 = d->VtxBuffer.Size;
    const ImVec4 l = ImGui::ColorConvertU32ToFloat4(left), r = ImGui::ColorConvertU32ToFloat4(right);
    const float w = std::max(1.0f, b.x - a.x);
    for (int i = v0; i < v1; ++i) {
        ImDrawVert& v = d->VtxBuffer[i];
        const float t = std::clamp((v.pos.x - a.x) / w, 0.0f, 1.0f);
        v.col = ImGui::ColorConvertFloat4ToU32(ImVec4(l.x + (r.x - l.x) * t, l.y + (r.y - l.y) * t, l.z + (r.z - l.z) * t, l.w + (r.w - l.w) * t));
    }
}

// Fila de la barra lateral: pastilla con barra de acento a la izquierda cuando está elegida.
// Devuelve true si se pulsó. `h` es el alto; el contenido lo pinta quien llama sobre `rect`.
bool side_row(const char* id, ImVec2 pos, float w, float h, bool selected, bool enabled, ImRect* out_rect = nullptr) {
    ImGui::SetCursorScreenPos(pos);
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hovered = ImGui::IsItemHovered();
    ImGui::EndDisabled();
    const ImRect bb(pos, ImVec2(pos.x + w, pos.y + h));
    ImDrawList* d = ImGui::GetWindowDrawList();
    if (selected) {
        d->AddRectFilled(bb.Min, bb.Max, P.accent_soft, px(14));
        d->AddRect(bb.Min, bb.Max, IM_COL32(62, 140, 124, 150), px(14));
        d->AddRectFilled(ImVec2(bb.Min.x, bb.Min.y + h * 0.22f), ImVec2(bb.Min.x + px(3.5f), bb.Max.y - h * 0.22f), P.accent, px(2));
    } else if (hovered) {
        d->AddRectFilled(bb.Min, bb.Max, IM_COL32(255, 255, 255, 9), px(14));
    }
    ImGui::RenderNavCursor(bb, ImGui::GetItemID());
    if (out_rect) *out_rect = bb;
    return clicked && enabled;
}

void side_brand(ImDrawList* d, ImVec2 origin) {
    if (const ui::Image* logo = ui::image("brand_logo")) {
        ui::draw(d, logo, ImVec2(origin.x + px(26), origin.y + px(26)), ImVec2(origin.x + px(26 + 184), origin.y + px(26 + 36)));
    } else {
        ImGui::PushFont(g_semibold, 22);
        d->AddText(ImVec2(origin.x + px(26), origin.y + px(28)), P.text, upd::kAppName);
        ImGui::PopFont();
    }
}

// Barra lateral de contexto (Ajustes, Cuenta, Mods, Sala): cabecera con icono, entradas con icono y pie de vuelta.
// Devuelve el índice de la entrada pulsada, -2 si fue el pie, -1 si nada.
struct SideEntry {
    const char* label;
    const char* icon;
    bool selected;
    bool enabled = true;
};

int side_context(const char* title, const char* subtitle, const char* title_icon, const std::vector<SideEntry>& entries, const char* foot_label,
                 float height, bool foot_enabled = true) {
    int result = -1;
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetWindowPos();
    side_brand(d, o);
    // Cabecera: icono en baldosa y dos líneas.
    const ImVec2 t0(o.x + px(26), o.y + px(95));
    d->AddRectFilled(t0, ImVec2(t0.x + px(40), t0.y + px(40)), P.accent_soft, px(12));
    ui::icon(d, title_icon, ImVec2(t0.x + px(20), t0.y + px(20)), px(22), P.accent);
    ImGui::PushFont(g_semibold, 17);
    d->AddText(ImVec2(o.x + px(77), o.y + px(95)), P.text, title);
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 13.5f);
    d->AddText(ImVec2(o.x + px(77), o.y + px(117)), P.dim, subtitle);
    ImGui::PopFont();
    d->AddLine(ImVec2(o.x + px(26), o.y + px(157)), ImVec2(o.x + px(214), o.y + px(157)), P.line);
    float y = 179.0f;
    for (size_t i = 0; i < entries.size(); ++i) {
        const SideEntry& e = entries[i];
        ImRect r;
        ImGui::PushID((int)i);
        if (side_row("##ctx", ImVec2(o.x + px(14), o.y + px(y)), px(212), px(44), e.selected, e.enabled, &r)) result = (int)i;
        ImGui::PopID();
        const ImU32 ink = e.selected ? P.accent : !e.enabled ? P.faint : P.text;
        ui::icon(d, e.icon, ImVec2(r.Min.x + px(22), (r.Min.y + r.Max.y) * 0.5f), px(22), e.selected ? P.accent : P.dim);
        ImGui::PushFont(e.selected ? g_semibold : g_regular, 15.5f);
        d->AddText(ImVec2(r.Min.x + px(44), (r.Min.y + r.Max.y) * 0.5f - ImGui::GetFontSize() * 0.5f), ink, e.label);
        ImGui::PopFont();
        y += entries.size() > 8 ? 46.0f : 51.0f;
    }
    const float fy = height - px(80);
    d->AddLine(ImVec2(o.x + px(26), o.y + fy), ImVec2(o.x + px(214), o.y + fy), P.line);
    ImRect r;
    if (side_row("##foot", ImVec2(o.x + px(14), o.y + fy + px(13)), px(212), px(44), false, foot_enabled, &r)) result = -2;
    ui::icon(d, "volver", ImVec2(r.Min.x + px(22), (r.Min.y + r.Max.y) * 0.5f), px(22), P.dim);
    ImGui::PushFont(g_regular, 15.5f);
    d->AddText(ImVec2(r.Min.x + px(44), (r.Min.y + r.Max.y) * 0.5f - ImGui::GetFontSize() * 0.5f), foot_enabled ? P.text : P.faint, foot_label);
    ImGui::PopFont();
    return result;
}

std::string game_sub(Game& g, ImU32& color, bool& notable) {
    std::lock_guard<std::mutex> lock(g.mutex);
    notable = true;
    color = P.faint;
    if (g.manifest.status == GameStatus::Planned) return "Próximamente";
    if (g.running_pid.load()) { color = P.accent; return "En ejecución"; }
    if (!g.probed) return "Comprobando…";
    if (g.status.ready()) { notable = false; return {}; }
    color = P.warn;
    return g.status.folder ? "Necesita atención" : "No instalado";
}

void sidebar_library(App& app, float height) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetWindowPos();
    side_brand(d, o);
    caps_label(d, ImVec2(o.x + px(28), o.y + px(104)), "WII", P.faint, 12, 2.2f);
    float y = 131.0f;
    for (size_t i = 0; i < app.games.size(); ++i) {
        Game& g = *app.games[i];
        const bool planned = g.manifest.status == GameStatus::Planned;
        ImU32 subc;
        bool notable;
        std::string sub = game_sub(g, subc, notable);
        std::string shown_name = g.manifest.display_name;
        if (shown_name.size() > 6 && shown_name.compare(shown_name.size() - 6, 6, " Brawl") == 0) {  // Super Smash Bros. / Brawl, Proximamente
            shown_name.resize(shown_name.size() - 6);
            sub = "Brawl · " + sub;
        }
        const bool selected = (int)i == app.selected && app.page != Page::Pokemon;
        const bool disabled_by_room = app.page == Page::Room;
        ImRect r;
        ImGui::PushID((int)i);
        if (side_row("##game", ImVec2(o.x + px(14), o.y + px(y)), px(212), px(56), selected, !disabled_by_room, &r)) {
            if (app.selected != (int)i || app.page == Page::Launcher || app.page == Page::Pokemon || app.page == Page::Account) app.page = Page::Game;
            app.game_detail = false;
            app.selected = (int)i;
            app.prefs.set("selected", g.manifest.game_id);
        }
        ImGui::PopID();
        const float cy = (r.Min.y + r.Max.y) * 0.5f;
        const ui::Image* tile = ui::image("game_" + asset_id(g.manifest.game_id));
        const ImVec2 t0(r.Min.x + px(12), cy - px(18));
        const ImU32 tint = planned ? IM_COL32(255, 255, 255, 150) : IM_COL32_WHITE;
        if (tile) ui::draw(d, tile, t0, ImVec2(t0.x + px(36), t0.y + px(36)), tint, px(10));
        else {
            d->AddRectFilled(t0, ImVec2(t0.x + px(36), t0.y + px(36)), tile_color(g.manifest.game_id), px(10));
            ImGui::PushFont(g_semibold, 14);
            const std::string ini = initials(g.manifest.display_name);
            const ImVec2 ts = ImGui::CalcTextSize(ini.c_str());
            d->AddText(ImVec2(t0.x + px(18) - ts.x / 2, t0.y + px(18) - ts.y / 2), IM_COL32_WHITE, ini.c_str());
            ImGui::PopFont();
        }
        const float tx = r.Min.x + px(60);
        ImGui::PushFont(selected ? g_semibold : g_regular, 16.5f);
        const float th = ImGui::GetFontSize();
        const ImU32 ink = selected ? P.accent : planned ? P.dim : P.text;
        if (notable) {
            d->AddText(ImVec2(tx, cy - th - px(1)), ink, shown_name.c_str());
            ImGui::PopFont();
            ImGui::PushFont(g_regular, 13);
            d->AddText(ImVec2(tx, cy + px(2)), subc, sub.c_str());
        } else {
            d->AddText(ImVec2(tx, cy - th * 0.5f), ink, shown_name.c_str());
        }
        ImGui::PopFont();
        if (selected) ui::icon(d, "derecha", ImVec2(r.Max.x - px(22), cy), px(20), P.accent);
        y += 62.0f;
    }
    y += 18.0f;
    caps_label(d, ImVec2(o.x + px(28), o.y + px(y)), "NINTENDO DS", P.faint, 12, 2.2f);
    y += 24.0f;
    {
        const bool selected = app.page == Page::Pokemon;
        ImRect r;
        if (side_row("##pokemon-section", ImVec2(o.x + px(14), o.y + px(y)), px(212), px(58), selected, app.page != Page::Room, &r)) {
            app.page = Page::Pokemon;
            app.pokemon.open();
        }
        const float cy = (r.Min.y + r.Max.y) * 0.5f;
        if (const ui::Image* tile = ui::image("game_pokemon")) ui::draw(d, tile, ImVec2(r.Min.x + px(12), cy - px(18)), ImVec2(r.Min.x + px(48), cy + px(18)), IM_COL32_WHITE, px(10));
        ImGui::PushFont(selected ? g_semibold : g_regular, 16.5f);
        d->AddText(ImVec2(r.Min.x + px(60), cy - ImGui::GetFontSize() * 0.5f), selected ? P.accent : P.text, "Pokémon");
        ImGui::PopFont();
        if (selected) ui::icon(d, "derecha", ImVec2(r.Max.x - px(22), cy), px(20), P.accent);
    }
    // Pie: Ajustes del launcher (con aviso cuando hay versión nueva).
    UpdateSnapshot u = app.updates ? app.updates->snapshot() : UpdateSnapshot{};
    const bool news = u.state == UpdState::Available || u.state == UpdState::Downloading || u.state == UpdState::Verifying || u.state == UpdState::Ready;
    const float fy = height - px(91);
    d->AddLine(ImVec2(o.x + px(24), o.y + fy), ImVec2(o.x + px(216), o.y + fy), P.line);
    ImRect r;
    if (side_row("##launcher", ImVec2(o.x + px(14), o.y + fy + px(10)), px(212), px(46), false, app.page != Page::Room, &r)) {
        app.page = Page::Launcher;
        app.settings_tab = -1;
    }
    const float cy = (r.Min.y + r.Max.y) * 0.5f;
    ui::icon(d, "ajustes", ImVec2(r.Min.x + px(24), cy), px(24), P.dim);
    ImGui::PushFont(g_regular, 16.5f);
    d->AddText(ImVec2(r.Min.x + px(50), cy - ImGui::GetFontSize() * 0.5f), app.page == Page::Room ? P.faint : P.text, "Ajustes");
    ImGui::PopFont();
    if (news) {
        d->AddCircleFilled(ImVec2(r.Max.x - px(20), cy), px(5), P.accent);
        ImGui::PushFont(g_semibold, 12.5f);
        const std::string label = (u.state == UpdState::Ready ? "Lista v" : "Nueva v") + u.available;
        const ImVec2 ts = ImGui::CalcTextSize(label.c_str());
        d->AddText(ImVec2(r.Max.x - px(32) - ts.x, cy - ts.y * 0.5f), P.accent, label.c_str());
        ImGui::PopFont();
    }
}

void open_room(App& app, bool host);
void leave_room(App& app);
void open_mods(App& app);
std::string account_name(const account::AccountView& view);

void sidebar(App& app, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, v4(P.sidebar));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##sidebar", ImVec2(px(kSideW), height), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetWindowPos();
    d->AddLine(ImVec2(o.x + px(kSideW) - 1, o.y), ImVec2(o.x + px(kSideW) - 1, o.y + height), P.line);
    switch (app.page) {
        case Page::Launcher: {
            const int c = side_context("Ajustes", "Erronka Ports", "ajustes",
                {{"Cuenta", "cuenta", false}, {"Actualizaciones", "renovar", app.settings_tab == 0}, {"Preferencias", "opciones", app.settings_tab == 1},
                 {"Novedades", "bandera", app.settings_tab == 2}}, "Biblioteca", height);
            if (c == 0) app.page = Page::Account;
            else if (c >= 1) app.settings_tab = c - 1;
            else if (c == -2) app.page = Page::Game;
            break;
        }
        case Page::Account: {
            const auto view = app.accounts->view();
            const bool in = view.configured && view.signed_in;
            int c;
            if (in) {
                c = side_context("Mi cuenta", account_name(view).c_str(), "cuenta",
                    {{"Perfil y alias", "perfil", app.account_tab == 0}, {"Guardados de Wii", "partidas", app.account_tab == 1},
                     {"Copias de mods", "nube", app.account_tab == 2}, {"Cerrar sesión", "salir", false}}, "Ajustes", height);
                if (c >= 0 && c <= 2) app.account_tab = c;
                else if (c == 3) {
                    app.accounts->sign_out();
                    app.account_alias[0] = '\0';
                    app.account_email[0] = '\0';
                    app.account_confirm_enable.clear();
                    app.account_confirm_restore.clear();
                    app.account_save_revision.clear();
                    app.account_tab = 0;
                }
            } else {
                c = side_context("Cuenta", "Modo invitado", "cuenta",
                    {{"Iniciar sesión", "iniciar_sesion", !app.account_recovery && app.account_mode == 0}, {"Crear cuenta", "mas", !app.account_recovery && app.account_mode == 1},
                     {"Recuperar acceso", "llave", app.account_recovery}}, "Ajustes", height);
                if (c == 0 || c == 1) { app.account_recovery = false; app.account_mode = c; }
                else if (c == 2) app.account_recovery = true;
            }
            if (c == -2) app.page = Page::Launcher;
            break;
        }
        case Page::Mods: {
            if (app.mods_game < 0 && app.games.empty()) break;
            Game& mg = *app.games[app.mods_game >= 0 ? app.mods_game : app.selected];
            const int c = side_context("Mods", mg.manifest.display_name.c_str(), "ediciones",
                {{"Instalados", "ediciones", app.mods_tab == 0}, {"Perfiles", "opciones", app.mods_tab == 1}, {"Importar", "carpeta", app.mods_tab == 2},
                 {"Explorar", "buscar", app.mods_tab == 3}, {"Actualizaciones", "renovar", app.mods_tab == 4}}, "Volver al juego", height);
            if (c >= 0) app.mods_tab = c;
            else if (c == -2) app.page = Page::Game;
            break;
        }
        case Page::Pokemon: {
            const auto items = app.pokemon.nav_entries();
            if (items[0].id == 0 && items[0].selected) { sidebar_library(app, height); break; }
            std::vector<SideEntry> entries;
            for (const auto& it : items) entries.push_back({it.label, it.icon, it.selected});
            const int c = side_context(items[0].id >= 70 ? "Copias y nube" : items[0].id >= 60 ? "PKHeX" : items[0].id >= 50 ? "Dualocke" : items[0].id >= 40 ? "Entrenador" : items[0].id >= 30 ? "Randomlocke" : items[0].id >= 20 ? "Mis partidas" : "Pokémon", app.pokemon.subtitle().c_str(), items[0].id >= 70 ? "nube" : items[0].id >= 60 ? "editar" : items[0].id >= 50 ? "grupo" : items[0].id >= 40 ? "perfil" : items[0].id >= 30 ? "aleatorio" : "partidas", entries, items[0].id == 30 || items[0].id >= 31 && items[0].id < 40 ? "Modo básico" : items[0].id >= 50 ? "Mis partidas" : "Pokémon", height);
            if (c >= 0) app.pokemon.nav_go(items[(size_t)c].id);
            else if (c == -2) app.pokemon.nav_go(items[0].id >= 30 && items[0].id < 40 ? 99 : items[0].id >= 70 ? 20 : items[0].id >= 60 ? 2 : items[0].id >= 50 ? 2 : 0);
            break;
        }
        case Page::Room: {
            if (app.room_game < 0) break;
            Game& rg = *app.games[app.room_game];
            const bool idle = !app.room || app.room->mode() == RoomMode::Idle;
            const bool busy = app.join_preflight || app.auto_join_armed;
            const int c = side_context("Multijugador", rg.manifest.display_name.c_str(), "grupo",
                {{"Crear sala", "mas", false, idle && !busy}, {"Unirse", "iniciar_sesion", idle}, {"Jugadores", "grupo", !idle, false},
                 {"Mods de la sala", "ediciones", false, false}}, idle ? "Volver al juego" : "Salir de la sala", height);
            if (c == 0) open_room(app, true);
            else if (c == -2) {
                leave_room(app);
                app.page = Page::Game;
            }
            break;
        }
        default: sidebar_library(app, height); break;
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

// Nombre que se muestra de la sesión (alias público o «Cuenta»).
std::string account_name(const account::AccountView& view) {
    if (!view.configured) return "Invitado";
    if (!view.signed_in) return "Invitado";
    return view.alias.empty() ? std::string("Cuenta") : view.alias;
}

// Cabecera de cada página: título grande a la izquierda y la sesión a la derecha (siempre con icono y texto).
void page_header(App& app, const char* title, const char* back = nullptr, bool* go_back = nullptr) {
    const float x0 = ImGui::GetCursorPosX();
    const float w = ImGui::GetContentRegionAvail().x - px(kPadX);
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const auto view = app.accounts->view();
    const bool signed_in = view.configured && view.signed_in;
    const bool busy = view.busy;
    // Título (o miga de pan con flecha de vuelta).
    if (back) {
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(20)));
        ImGui::PushFont(g_regular, 17);
        const ImVec2 ts = ImGui::CalcTextSize(back);
        ImGui::PopFont();
        if (ImGui::InvisibleButton("##back", ImVec2(px(36) + ts.x, px(48))) && go_back) *go_back = true;
        const bool hov = ImGui::IsItemHovered();
        ui::icon(d, "volver", ImVec2(o.x + px(12), o.y + px(44)), px(24), hov ? P.accent : P.text);
        ImGui::PushFont(g_regular, 17);
        d->AddText(ImVec2(o.x + px(36), o.y + px(44) - ts.y * 0.5f), hov ? P.accent : P.dim, back);
        ImGui::PopFont();
    } else {
        ImGui::PushFont(g_semibold, 34);
        d->AddText(ImVec2(o.x, o.y + px(45) - ImGui::GetFontSize() * 0.5f), P.text, title);
        ImGui::PopFont();
    }
    // Sesión
    const char* name = nullptr;
    std::string name_store = account_name(view);
    name = name_store.c_str();
    const char* status = busy ? "Conectando…" : signed_in ? "Sesión iniciada" : view.configured ? "Sin sesión" : "Modo invitado";
    const ImU32 status_col = busy ? P.dim : signed_in ? P.accent : P.dim;
    const char* status_icon = busy ? "tiempo" : signed_in ? "sesion_activa" : view.configured ? "iniciar_sesion" : "perfil";
    ImGui::PushFont(g_semibold, 15.5f);
    const float name_w = ImGui::CalcTextSize(signed_in ? name : view.configured ? "Iniciar sesión" : "Invitado").x;
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 13);
    const float stat_w = ImGui::CalcTextSize(status).x + px(22);
    ImGui::PopFont();
    const float text_w = std::max(name_w, stat_w);
    const float chip_w = px(40 + 12) + text_w + px(34);
    const ImVec2 c0(o.x + w - chip_w, o.y + px(24));
    ImGui::SetCursorScreenPos(c0);
    const bool chip_clicked = ImGui::InvisibleButton("##account_chip", ImVec2(chip_w, px(40)));
    const bool chip_hover = ImGui::IsItemHovered();
    if (chip_hover) d->AddRectFilled(ImVec2(c0.x - px(8), c0.y - px(6)), ImVec2(c0.x + chip_w + px(8), c0.y + px(46)), IM_COL32(255, 255, 255, 8), px(14));
    const ui::Image* av = ui::image(signed_in ? "brand_avatar" : "brand_guest");
    const ImVec2 ac(c0.x + px(20), c0.y + px(20));
    if (av) ui::draw(d, av, ImVec2(ac.x - px(20), ac.y - px(20)), ImVec2(ac.x + px(20), ac.y + px(20)), IM_COL32_WHITE, px(20));
    else d->AddCircleFilled(ac, px(20), P.tile);
    ImGui::PushFont(g_semibold, 15.5f);
    d->AddText(ImVec2(c0.x + px(52), c0.y + px(1)), P.text, signed_in ? name : view.configured ? "Iniciar sesión" : "Invitado");
    ImGui::PopFont();
    ui::icon(d, status_icon, ImVec2(c0.x + px(52 + 8), c0.y + px(30)), px(15), status_col);
    ImGui::PushFont(g_regular, 13);
    d->AddText(ImVec2(c0.x + px(52 + 22), c0.y + px(30) - ImGui::GetFontSize() * 0.5f), status_col, status);
    ImGui::PopFont();
    ui::icon(d, "abajo", ImVec2(c0.x + chip_w - px(10), c0.y + px(20)), px(18), P.dim);
    if (chip_clicked) {
        if (signed_in) ImGui::OpenPopup("##account_menu");
        else { app.page = Page::Account; }
    }
    ImGui::SetNextWindowPos(ImVec2(c0.x + chip_w - px(190), c0.y + px(52)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(8), px(8)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    if (ImGui::BeginPopup("##account_menu")) {
        struct Item { const char* label; const char* icon; };
        static const Item items[] = {{"Mi cuenta", "cuenta"}, {"Copias y nube", "nube"}, {"Cerrar sesión", "salir"}};
        for (int i = 0; i < 3; ++i) {
            ImGui::PushID(i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const bool hit = ImGui::Selectable("##item", false, 0, ImVec2(px(190), px(40)));
            ImDrawList* pd = ImGui::GetWindowDrawList();
            ui::icon(pd, items[i].icon, ImVec2(p.x + px(18), p.y + px(20)), px(20), P.dim);
            ImGui::PushFont(g_regular, 15.5f);
            pd->AddText(ImVec2(p.x + px(42), p.y + px(20) - ImGui::GetFontSize() * 0.5f), P.text, items[i].label);
            ImGui::PopFont();
            ImGui::PopID();
            if (hit) {
                if (i == 0) app.page = Page::Account;
                else if (i == 1) { app.page = Page::Pokemon; app.pokemon.open(); }
                else {
                    app.accounts->sign_out();
                    app.account_alias[0] = '\0';
                    app.account_email[0] = '\0';
                }
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
    ImGui::SetCursorPos(ImVec2(x0, ImGui::GetCursorPosY()));
    ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(90)));
}

void open_room(App& app, bool host);
void leave_room(App& app);
void open_mods(App& app);

// "Instalar o actualizar" abre el launcher original del juego, que es quien compila desde el disco.
// La ruta la elige el usuario una vez y se guarda en las preferencias del launcher unificado.
struct PickRequest {
    App* app;
    std::string game_id;
};

void SDLCALL picked_launcher(void* data, const char* const* files, int) {
    std::unique_ptr<PickRequest> req(static_cast<PickRequest*>(data));
    if (!files || !files[0]) return;
    std::string path = files[0];
    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (lower.size() < 4 || lower.substr(lower.size() - 4) != ".exe") return;
    req->app->prefs.set("legacy_launcher." + req->game_id, path);
    wake();
}

fs::path g_base;  // carpeta del exe del launcher unificado

// Instalador incluido en el paquete (manifest `installer`), si está junto al launcher.
std::optional<fs::path> bundled_installer(const Manifest& m) {
    if (m.installer.empty() || g_base.empty()) return std::nullopt;
    auto p = resolve_inside(g_base, m.installer);
    std::error_code e;
    if (!p || !fs::is_regular_file(*p, e)) return std::nullopt;
    return p;
}

// Instalador .ps1 (Mario Kart Wii): recibe el disco con -Disco y se ve en su propia consola.
struct DiscRequest {
    Game* game;
    fs::path installer;
};

void SDLCALL picked_disc(void* data, const char* const* files, int) {
    std::unique_ptr<DiscRequest> req(static_cast<DiscRequest*>(data));
    if (!files || !files[0]) return;
    LaunchSpec spec;
    spec.executable = "C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
    spec.args = {"-NoProfile", "-ExecutionPolicy", "Bypass", "-NoExit", "-File", req->installer.u8string(), "-Disco", files[0]};
    spec.working_dir = req->installer.parent_path();
    Spawned p = spawn(spec);
    Game& g = *req->game;
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        g.message = p.ok ? "Instalando en una ventana aparte (unos 25 minutos la primera vez). Al terminar, pulsa Volver a comprobar." : p.error;
        g.message_bad = !p.ok;
    }
    wake();
}

void open_legacy_launcher(App& app, Game& g, SDL_Window* window) {
    if (auto inst = bundled_installer(g.manifest)) {
        std::string ext = inst->extension().u8string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        if (ext == ".ps1") {
            static const SDL_DialogFileFilter filter[] = {{"Disco de Wii (iso, wbfs, rvz, wia, gcz, ciso)", "iso;wbfs;rvz;wia;gcz;ciso"}};
            SDL_ShowOpenFileDialog(picked_disc, new DiscRequest{&g, *inst}, window, filter, 1, nullptr, false);
            g.message = "Elige tu copia de " + g.manifest.display_name + " (ISO o WBFS).";
            g.message_bad = false;
            return;
        }
        LaunchSpec spec;
        spec.executable = *inst;
        spec.working_dir = inst->parent_path();
        Spawned p = spawn(spec);
        g.message = p.ok ? "Abierto el instalador de " + g.manifest.display_name + ". Necesita tu disco o tu WBFS. Al terminar, pulsa Volver a comprobar." : p.error;
        g.message_bad = !p.ok;
        return;
    }
    // El manifest dice que el paquete trae instalador, pero no está junto al launcher (p. ej. solo se bajó el ZIP del
    // launcher): se explica qué falta en vez de pedir un .exe, que confunde (se espera elegir el disco).
    if (!g.manifest.installer.empty()) {
        g.message = "No encuentro el instalador de " + g.manifest.display_name + " (" + g.manifest.installer +
                    ") junto al launcher. Descomprime el paquete completo del launcher, con su carpeta instaladores, y vuelve a pulsar.";
        g.message_bad = true;
        return;
    }
    std::string path = app.prefs.get("legacy_launcher." + g.manifest.game_id);
    std::error_code e;
    if (path.empty() || !fs::is_regular_file(fs::u8path(path), e)) {
        static const SDL_DialogFileFilter filter[] = {{"Launcher (.exe)", "exe"}};
        SDL_ShowOpenFileDialog(picked_launcher, new PickRequest{&app, g.manifest.game_id}, window, filter, 1, nullptr, false);
        g.message = "Elige el launcher actual de " + g.manifest.display_name + " (por ejemplo mp9online-launcher.exe). Se recordará.";
        g.message_bad = false;
        return;
    }
    LaunchSpec spec;
    spec.executable = fs::u8path(path);
    spec.working_dir = spec.executable.parent_path();
    Spawned p = spawn(spec);
    g.message = p.ok ? "Abierto el launcher de " + g.manifest.display_name + ". Al terminar, pulsa Volver a comprobar." : p.error;
    g.message_bad = !p.ok;
}

SDL_Window* g_window = nullptr;

// Mario Kart Wii (beta): el online es dentro del juego contra un servidor WFC que arranca el anfitrión.
void lan_wfc_card(App& app, Game& g, const InstallStatus& s, float width) {
    const Manifest& m = g.manifest;
    if (!g.lan_loaded && s.folder) {
        g.lan_loaded = true;
        std::snprintf(g.lan_ip, sizeof(g.lan_ip), "%s", g.adapter->lan_server(g.root).c_str());
        if (app.addresses.empty()) app.addresses = local_addresses();
    }
    ImGui::Dummy(ImVec2(px(0), px(14)));
    ImGui::BeginChild("##wfc", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
    float x = px(22);
    float inner = width - px(44);
    ImGui::SetCursorPos(ImVec2(x, px(18)));
    text(g_semibold, 15, P.text, "Online por LAN (beta)");
    ImGui::SetCursorPosX(x);
    text(g_regular, 13, P.dim, "Uno de vosotros es el anfitrión y arranca el servidor. Los demás escriben su IP aquí y, dentro del juego, entran en Nintendo WFC.", inner);
    ImGui::Dummy(ImVec2(0, px(6)));
    std::string mine;
    for (size_t i = 0; i < app.addresses.size(); ++i) mine += (i ? ", " : "") + app.addresses[i];
    ImGui::SetCursorPosX(x);
    text(g_regular, 13, P.faint, ("Tus direcciones: " + (mine.empty() ? std::string("—") : mine)).c_str(), inner);
    ImGui::Dummy(ImVec2(0, px(4)));

    // Anfitrión
    auto script = m.lan_server_script.empty() || g_base.empty() ? std::nullopt : resolve_inside(g_base, m.lan_server_script);
    std::error_code e;
    bool has_server = script && fs::is_regular_file(*script, e);
    ImGui::SetCursorPosX(x);
    if (button("Soy el anfitrión: arrancar servidor", Btn::Secondary, has_server && s.folder, px(330),
               has_server ? "Primero instala el juego." : "El servidor no está en esta copia del launcher (falta la carpeta servidor-mkw).")) {
        LaunchSpec spec;
        spec.executable = "C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
        spec.args = {"-NoProfile", "-ExecutionPolicy", "Bypass", "-NoExit", "-File", script->u8string()};
        spec.working_dir = script->parent_path();
        Spawned p = spawn(spec);
        std::string err;
        if (p.ok && !app.addresses.empty() && g.adapter->set_lan_server(g.root, app.addresses[0], err))
            std::snprintf(g.lan_ip, sizeof(g.lan_ip), "%s", app.addresses[0].c_str());
        g.message = p.ok ? "Servidor arrancando en una ventana aparte (no la cierres). Tus amigos deben escribir " +
                               (app.addresses.empty() ? std::string("tu IP") : app.addresses[0]) + "."
                         : p.error;
        g.message_bad = !p.ok;
    }
    ImGui::Dummy(ImVec2(0, px(6)));

    // IP del anfitrión
    ImGui::SetCursorPosX(x);
    ImGui::AlignTextToFramePadding();
    text(g_regular, 13, P.dim, "IP del anfitrión");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(200));
    ImGui::InputTextWithHint("##lanip", "192.168.1.20", g.lan_ip, sizeof(g.lan_ip), ImGuiInputTextFlags_CharsNoBlank);
    ImGui::SameLine();
    if (button("Guardar", Btn::Primary, s.folder && g.lan_ip[0] != 0, px(120), "Escribe la IP que te diga el anfitrión.")) {
        std::string err;
        bool ok = g.adapter->set_lan_server(g.root, g.lan_ip, err);
        g.message = ok ? std::string("Guardado. Abre el juego y entra en Nintendo WFC.") : err;
        g.message_bad = !ok;
    }
    ImGui::SameLine();
    if (button("Jugar sin online", Btn::Ghost, s.folder, px(170))) {
        std::string err;
        bool ok = g.adapter->set_lan_server(g.root, "", err);
        if (ok) g.lan_ip[0] = 0;
        g.message = ok ? std::string("Quitado el servidor: el juego vuelve a funcionar como el original.") : err;
        g.message_bad = !ok;
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    ImGui::SetCursorPosX(x);
    text(g_regular, 12, P.faint, "En el juego: F10 > Controller settings > Player 1 para elegir teclado o mando. Luego Nintendo WFC > 1 jugador > Permit.", inner);
    ImGui::Dummy(ImVec2(0, px(10)));
    ImGui::EndChild();
}

// ---------------------------------------------------------------- actualizaciones del launcher

bool any_game_running(const App& app) {
    for (const auto& g : app.games)
        if (g->running_pid.load() != 0) return true;
    return false;
}

std::string size_text(uint64_t bytes) {
    char buf[32];
    if (bytes < 1024 * 1024) std::snprintf(buf, sizeof buf, "%.0f KB", bytes / 1024.0);
    else std::snprintf(buf, sizeof buf, "%.1f MB", bytes / (1024.0 * 1024.0));
    return buf;
}

void try_apply(App& app) {
    app.update_why_not.clear();
    if (app.updates->apply(any_game_running(app), app.update_why_not)) app.quit_for_update = true;
}

// Aviso flotante del diseño: baldosa con icono, título, texto, línea y acciones.
bool toast_begin(const char* id, const ImVec2& display, float h, ImU32 border) {
    ImGui::SetNextWindowPos(ImVec2(display.x - px(24), display.y - px(24)), ImGuiCond_Always, ImVec2(1, 1));
    ImGui::SetNextWindowSize(ImVec2(px(480), px(h)));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, v4(IM_COL32(27, 33, 48, 255)));
    ImGui::PushStyleColor(ImGuiCol_Border, v4(border));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, px(22));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    return ImGui::Begin(id, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
}

void toast_end() {
    ImGui::End();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

void toast_head(const char* icon, ImU32 icon_color, const char* title, const char* sub) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetWindowPos();
    d->AddRectFilled(ImVec2(o.x + px(18), o.y + px(20)), ImVec2(o.x + px(18 + 40), o.y + px(60)), IM_COL32(36, 52, 74, 255), px(12));
    ui::icon(d, icon, ImVec2(o.x + px(38), o.y + px(40)), px(22), icon_color);
    ImGui::PushFont(g_semibold, 19);
    d->AddText(ImVec2(o.x + px(72), o.y + px(18)), P.text, title);
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(ImVec2(o.x + px(72), o.y + px(44)));
    text(g_regular, 14.5f, P.dim, sub, px(390));
}

// Aviso de instaladores de juegos actualizados (p. ej. parche del online de MP9): qué hacer para aplicarlo.
void installers_toast(App& app, const ImVec2& display, const UpdateSnapshot& u) {
    if (u.installers_note.empty() || app.installers_seen == u.installers_note) return;
    toast_begin("##installers_toast", display, 172, P.accent_edge);
    toast_head("instalar", P.accent, "Instalador actualizado", u.installers_note.c_str());
    const ImVec2 o = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(o.x + px(18), o.y + px(106)), ImVec2(o.x + px(462), o.y + px(106)), P.line);
    ImGui::SetCursorScreenPos(ImVec2(o.x + px(18), o.y + px(118)));
    if (button("Entendido", Btn::Primary, true, px(130))) app.installers_seen = u.installers_note;
    toast_end();
}

void update_toast(App& app, const ImVec2& display) {
    if (!app.updates || app.page == Page::Launcher) return;
    UpdateSnapshot u = app.updates->snapshot();
    if (u.state != UpdState::Available && u.state != UpdState::Ready) {
        installers_toast(app, display, u);
        return;
    }
    if (app.update_later) return;
    const bool ready = u.state == UpdState::Ready;
    toast_begin("##update_toast", display, app.update_why_not.empty() ? 160 : 196, P.line_strong);
    const std::string title = ready ? "Actualización lista · v" + u.available : "Nueva versión disponible · v" + u.available;
    std::string line = ready ? std::string("Se instala al reiniciar el launcher. Tus juegos y ajustes no se tocan.")
                             : "Descarga de " + size_text(u.download_size) + ". Puedes hacerlo más tarde.";
    toast_head("instalar", P.info, title.c_str(), line.c_str());
    const ImVec2 o = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(o.x + px(18), o.y + px(80)), ImVec2(o.x + px(462), o.y + px(80)), P.line);
    ImGui::SetCursorScreenPos(ImVec2(o.x + px(18), o.y + px(96)));
    if (ready) {
        if (button("Reiniciar y actualizar", Btn::Primary, true, px(200))) try_apply(app);
    } else if (button("Actualizar", Btn::Primary, true, px(110))) {
        app.updates->download();
    }
    ImGui::SameLine();
    if (button("Más tarde", Btn::Secondary, true, px(110))) app.update_later = true;
    ImGui::SetCursorScreenPos(ImVec2(o.x + px(480 - 18 - 100), o.y + px(96)));
    if (button("Novedades", Btn::Ghost, true, px(100))) {
        app.page = Page::Launcher;
        app.settings_tab = 2;
    }
    if (!app.update_why_not.empty()) {
        ImGui::SetCursorScreenPos(ImVec2(o.x + px(18), o.y + px(148)));
        text(g_regular, 12.5f, P.warn, app.update_why_not.c_str(), px(440));
    }
    toast_end();
}

// Marco con portada (héroe o franja): fondo, imagen recortada, borde.
void banner_frame(ImDrawList* d, ImVec2 a, ImVec2 b, const std::string& image, float rounding, float align_x = 1.0f) {
    d->AddRectFilled(a, b, IM_COL32(9, 19, 42, 255), rounding);
    ui::draw_cover(d, ui::image(image), a, b, rounding, align_x);
    d->AddRect(a, b, IM_COL32(48, 60, 92, 255), rounding);
}

// Título de sección (20 px) con texto o enlace a la derecha.
void section_title(const char* title, float width, const char* right = nullptr, ImU32 right_color = 0) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* d = ImGui::GetWindowDrawList();
    ImGui::PushFont(g_semibold, 21);
    d->AddText(p, P.text, title);
    ImGui::PopFont();
    if (right) {
        ImGui::PushFont(right_color == P.accent ? g_semibold : g_regular, 15.5f);
        const ImVec2 ts = ImGui::CalcTextSize(right);
        d->AddText(ImVec2(p.x + width - ts.x, p.y + px(4)), right_color ? right_color : P.dim, right);
        ImGui::PopFont();
    }
    ImGui::Dummy(ImVec2(width, px(28)));
}

// Tarjeta pulsable con baldosa de icono, título, subtítulo y flecha. Devuelve true al pulsar.
bool action_card(const char* id, ImVec2 pos, float w, float h, const char* icon, ImU32 icon_color, ImU32 tile_color, const char* title,
                 const char* subtitle, bool enabled, const char* why = nullptr) {
    ImGui::SetCursorScreenPos(pos);
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hov = ImGui::IsItemHovered();
    const ImRect bb(pos, ImVec2(pos.x + w, pos.y + h));
    ImGui::RenderNavCursor(bb, ImGui::GetItemID());
    ImGui::EndDisabled();
    if (!enabled && why && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", why);
    ImDrawList* d = ImGui::GetWindowDrawList();
    const float a = enabled ? 1.0f : 0.5f;
    d->AddRectFilled(bb.Min, bb.Max, hov && enabled ? P.card_hover : P.card, px(18));
    d->AddRect(bb.Min, bb.Max, hov && enabled ? P.line_strong : P.line, px(18));
    const float cy = pos.y + h * 0.5f;
    const ImVec2 t0(pos.x + px(18), cy - px(23));
    d->AddRectFilled(t0, ImVec2(t0.x + px(46), t0.y + px(46)), tile_color, px(13));
    ui::icon(d, icon, ImVec2(t0.x + px(23), t0.y + px(23)), px(26), (icon_color & 0x00FFFFFF) | ((ImU32)(255 * a) << 24));
    ImGui::PushFont(g_semibold, 19);
    d->AddText(ImVec2(pos.x + px(84), cy - px(subtitle && *subtitle ? 24 : 11)), enabled ? P.text : P.dim, title);
    ImGui::PopFont();
    if (subtitle && *subtitle) {
        ImGui::PushFont(g_regular, 15);
        d->AddText(ImVec2(pos.x + px(84), cy + px(3)), P.dim, subtitle);
        ImGui::PopFont();
    }
    ui::icon(d, "derecha", ImVec2(pos.x + w - px(28), cy), px(22), enabled ? P.dim : P.faint);
    return clicked && enabled;
}

// Fila de enlaces inferior (Instalación y versión · Mods · Abrir carpeta), separada por una línea.
struct BottomLink {
    const char* label;
    const char* icon;
    ImU32 color;
    bool enabled;
    const char* why;
};

int bottom_links(const std::vector<BottomLink>& links, float width) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    d->AddLine(p, ImVec2(p.x + width, p.y), P.line);
    int hit = -1;
    const float cw = width / (float)links.size();
    for (size_t i = 0; i < links.size(); ++i) {
        const BottomLink& l = links[i];
        const ImVec2 q(p.x + cw * (float)i, p.y + px(22));
        ImGui::SetCursorScreenPos(q);
        ImGui::PushID((int)i);
        ImGui::BeginDisabled(!l.enabled);
        const bool c = ImGui::InvisibleButton("##link", ImVec2(cw, px(56)));
        const bool hov = ImGui::IsItemHovered();
        ImGui::RenderNavCursor(ImRect(q, ImVec2(q.x + cw, q.y + px(56))), ImGui::GetItemID());
        ImGui::EndDisabled();
        if (!l.enabled && l.why && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", l.why);
        ImGui::PopID();
        if (c && l.enabled) hit = (int)i;
        const float cy = q.y + px(28);
        if (i > 0) d->AddLine(ImVec2(q.x, cy - px(16)), ImVec2(q.x, cy + px(16)), P.line);
        const ImU32 col = l.enabled ? l.color : P.faint;
        ui::icon(d, l.icon, ImVec2(q.x + px(22), cy), px(24), col);
        ImGui::PushFont(g_semibold, 17);
        d->AddText(ImVec2(q.x + px(48), cy - ImGui::GetFontSize() * 0.5f), l.enabled ? (hov ? P.accent : P.text) : P.faint, l.label);
        ImGui::PopFont();
        ui::icon(d, "derecha", ImVec2(q.x + cw - px(24), cy), px(20), P.dim);
    }
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + px(100)));
    return hit;
}

void detail_row(ImDrawList* d, ImVec2 p, float w, const char* icon, ImU32 icon_color, const char* label, const std::string& value, ImU32 value_color,
                bool last, bool pill = false, const char* tip = nullptr) {
    const float h = 53.0f;
    const ImVec2 t0(p.x + px(16), p.y + px(8.5f));
    d->AddRectFilled(t0, ImVec2(t0.x + px(36), t0.y + px(36)), P.tile, px(10));
    ui::icon(d, icon, ImVec2(t0.x + px(18), t0.y + px(18)), px(20), icon_color);
    ImGui::PushFont(g_semibold, 17.5f);
    d->AddText(ImVec2(p.x + px(64), p.y + px(h / 2) - ImGui::GetFontSize() * 0.5f), P.text, label);
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 17);
    const ImVec2 ts = ImGui::CalcTextSize(value.c_str());
    float maxw = w - px(300);
    std::string shown = value;
    if (ts.x > maxw) {  // recorta por la izquierda (rutas largas)
        while (shown.size() > 4 && ImGui::CalcTextSize(("…" + shown).c_str()).x > maxw) shown.erase(0, 1);
        shown = "…" + shown;
    }
    const ImVec2 ss = ImGui::CalcTextSize(shown.c_str());
    if (pill) {
        const ImVec2 a(p.x + w - px(16) - ss.x - px(44), p.y + px(8.5f));
        d->AddRectFilled(a, ImVec2(p.x + w - px(16), a.y + px(36)), (value_color & 0x00FFFFFF) | (32u << 24), px(10));
        ui::icon(d, "sesion_activa", ImVec2(a.x + px(18), a.y + px(18)), px(18), value_color);
        d->AddText(ImVec2(a.x + px(32), a.y + px(18) - ss.y * 0.5f), value_color, shown.c_str());
    } else {
        d->AddText(ImVec2(p.x + w - px(16) - ss.x, p.y + px(h / 2) - ss.y * 0.5f), value_color, shown.c_str());
    }
    ImGui::PopFont();
    if (tip) {
        ImGui::SetCursorScreenPos(p);
        ImGui::InvisibleButton("##tip", ImVec2(w, px(h)));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
    }
    if (!last) d->AddLine(ImVec2(p.x + px(16), p.y + px(h)), ImVec2(p.x + w - px(16), p.y + px(h)), P.line);
}

// ---------------------------------------------------------------- piezas de lista del diseño

void card_bg(ImDrawList* d, ImVec2 p, float w, float h, ImU32 fill = 0) {
    d->AddRectFilled(p, ImVec2(p.x + w, p.y + px(h)), fill ? fill : P.card, px(20));
    d->AddRect(p, ImVec2(p.x + w, p.y + px(h)), P.line, px(20));
}

// Interruptor del diseño (44 x 25). Devuelve true al cambiarlo.
bool toggle_switch(const char* id, ImVec2 pos, bool* value, bool enabled = true) {
    ImGui::SetCursorScreenPos(pos);
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(px(46), px(26)));
    ImGui::RenderNavCursor(ImRect(pos, ImVec2(pos.x + px(46), pos.y + px(26))), ImGui::GetItemID());
    ImGui::EndDisabled();
    ImDrawList* d = ImGui::GetWindowDrawList();
    const float a = enabled ? 1.0f : 0.5f;
    d->AddRectFilled(pos, ImVec2(pos.x + px(46), pos.y + px(26)), *value ? ImGui::GetColorU32(P.accent, a) : ImGui::GetColorU32(IM_COL32(58, 68, 90, 255), a), px(13));
    const ImVec2 c(pos.x + (*value ? px(33) : px(13)), pos.y + px(13));
    d->AddCircleFilled(c, px(10), *value ? ImGui::GetColorU32(P.accent_ink, a) : ImGui::GetColorU32(IM_COL32(245, 247, 254, 255), a));
    if (*value) ui::icon(d, "hecho", c, px(12), P.accent);
    if (clicked && enabled) {
        *value = !*value;
        return true;
    }
    return false;
}

// Fila de lista: baldosa con icono, título, subtítulo. El contenido de la derecha lo pinta quien llama.
// Devuelve true si se pulsó la fila (si `clickable`).
bool list_row(const char* id, ImVec2 p, float w, float h, const char* icon, ImU32 icon_color, const char* title, const char* sub, bool last,
              bool clickable = false) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    bool clicked = false;
    if (clickable) {
        ImGui::SetCursorScreenPos(p);
        clicked = ImGui::InvisibleButton(id, ImVec2(w, px(h)));
        if (ImGui::IsItemHovered()) d->AddRectFilled(ImVec2(p.x + px(6), p.y + px(4)), ImVec2(p.x + w - px(6), p.y + px(h - 4)), IM_COL32(255, 255, 255, 7), px(14));
    }
    const float cy = p.y + px(h) * 0.5f;
    d->AddRectFilled(ImVec2(p.x + px(16), cy - px(18)), ImVec2(p.x + px(52), cy + px(18)), P.tile, px(11));
    ui::icon(d, icon, ImVec2(p.x + px(34), cy), px(20), icon_color);
    ImGui::PushFont(g_semibold, 18);
    const float th = ImGui::GetFontSize();
    d->AddText(ImVec2(p.x + px(66), sub && *sub ? cy - th - px(1) : cy - th * 0.5f), P.text, title);
    ImGui::PopFont();
    if (sub && *sub) {
        ImGui::PushFont(g_regular, 15);
        d->AddText(ImVec2(p.x + px(66), cy + px(3)), P.dim, sub);
        ImGui::PopFont();
    }
    if (!last) d->AddLine(ImVec2(p.x + px(20), p.y + px(h)), ImVec2(p.x + w - px(20), p.y + px(h)), P.line);
    return clicked;
}

void row_value(ImVec2 p, float w, float h, const char* value, ImU32 color, bool chevron) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const float cy = p.y + px(h) * 0.5f;
    ImGui::PushFont(g_regular, 17);
    const ImVec2 ts = ImGui::CalcTextSize(value);
    float right = p.x + w - px(20);
    if (chevron) {
        ui::icon(d, "derecha", ImVec2(right - px(8), cy), px(20), P.dim);
        right -= px(28);
    }
    d->AddText(ImVec2(right - ts.x, cy - ts.y * 0.5f), color, value);
    ImGui::PopFont();
}

void row_pill(ImVec2 p, float w, float h, const char* label, const char* icon, ImU32 color) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const float cy = p.y + px(h) * 0.5f;
    ImGui::PushFont(g_semibold, 14);
    const ImVec2 ts = ImGui::CalcTextSize(label);
    ImGui::PopFont();
    const float pw = ts.x + px(40);
    const ImVec2 a(p.x + w - px(20) - pw, cy - px(16));
    d->AddRectFilled(a, ImVec2(a.x + pw, a.y + px(32)), (color & 0x00FFFFFF) | (36u << 24), px(10));
    ui::icon(d, icon, ImVec2(a.x + px(17), cy), px(16), color);
    ImGui::PushFont(g_semibold, 14);
    d->AddText(ImVec2(a.x + px(30), cy - ts.y * 0.5f), color, label);
    ImGui::PopFont();
}

// Franja con título y subtítulo sobre arte (Ajustes, Cuenta, Salas...).
void banner_strip(ImVec2 o, float width, const char* title, const char* sub, const char* image, const char* tag = nullptr) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    banner_frame(d, o, ImVec2(o.x + width, o.y + px(96)), image, px(20));
    ImGui::PushFont(g_semibold, 30);
    d->AddText(ImVec2(o.x + px(24), o.y + px(16)), P.text, title);
    if (tag) {
        const ImVec2 ts = ImGui::CalcTextSize(title);
        d->AddCircleFilled(ImVec2(o.x + px(24) + ts.x + px(16), o.y + px(34)), px(2.5f), P.text);
        d->AddText(ImVec2(o.x + px(24) + ts.x + px(30), o.y + px(16)), P.text, tag);
    }
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 16.5f);
    d->AddText(ImVec2(o.x + px(24), o.y + px(58)), IM_COL32(230, 235, 245, 255), sub);
    ImGui::PopFont();
}

// Pie de página: línea y acciones a la derecha. Devuelve la Y del pie.
float page_footer(ImVec2 o, float width, float min_y) {
    (void)min_y;
    const float y = std::max(ImGui::GetCursorScreenPos().y + px(20), ImGui::GetWindowPos().y + ImGui::GetWindowHeight() - px(89));
    ImGui::GetWindowDrawList()->AddLine(ImVec2(o.x, y), ImVec2(o.x + width, y), P.line);
    return y;
}

// Ajustes del launcher: versión, canal, comprobar, novedades, progreso y errores.
void launcher_page(App& app, float width) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    static const char* titles[] = {"Actualizaciones", "Preferencias", "Novedades"};
    const char* title = app.settings_tab < 0 ? "Ajustes del launcher" : titles[std::clamp(app.settings_tab, 0, 2)];
    page_header(app, title);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    if (!app.updates) return;
    UpdateSnapshot u = app.updates->snapshot();
    const bool busy = u.state == UpdState::Checking || u.state == UpdState::Downloading || u.state == UpdState::Verifying || u.state == UpdState::Installing;
    const std::string channel = u.channel == "beta" ? "Beta" : "Estable";
    std::string installed_v = "v" + u.installed;
    {  // «1.1.0 · Beta»
        installed_v = u.installed + "  ·  " + channel;
    }
    // Estado de la actualización (texto y color como siempre).
    std::string status, headline;
    ImU32 color = P.dim;
    switch (u.state) {
        case UpdState::Idle: status = u.enabled ? "Sin comprobar todavía." : u.info; headline = "Sin comprobar"; break;
        case UpdState::Checking: status = "Buscando actualizaciones…"; headline = "Buscando actualizaciones"; color = P.info; break;
        case UpdState::UpToDate: status = u.info.empty() ? "Estás al día." : u.info; headline = "Estás al día"; color = P.accent; break;
        case UpdState::Available: status = "Hay una versión nueva: v" + u.available + (u.published.empty() ? "" : " (" + u.published + ")"); headline = "Hay una versión nueva"; color = P.accent; break;
        case UpdState::Downloading: status = "Descargando… " + size_text(u.done) + " de " + size_text(u.total); headline = "Descargando la actualización"; color = P.info; break;
        case UpdState::Verifying: status = "Comprobando la firma y los archivos…"; headline = "Comprobando la actualización"; color = P.info; break;
        case UpdState::Ready: status = "v" + u.available + " descargada y verificada. Se instala al reiniciar el launcher."; headline = "Actualización lista"; color = P.accent; break;
        case UpdState::Installing: status = "Cerrando el launcher para instalar…"; headline = "Instalando"; color = P.info; break;
        case UpdState::Error: status = "No se pudo completar: " + u.error + " Puedes seguir jugando."; headline = "No se pudo completar"; color = P.warn; break;
    }
    const float fy_default = 540.0f;
    ImVec2 cur = o;
    auto place_after = [&](float h) { ImGui::SetCursorScreenPos(ImVec2(o.x, cur.y + px(h))); ImGui::Dummy(ImVec2(width, 1)); };

    if (!app.update_notice.empty()) {
        ImGui::SetCursorScreenPos(o);
        text(g_regular, 15, app.update_notice_bad ? P.warn : P.accent, app.update_notice.c_str(), width);
        cur.y = ImGui::GetCursorScreenPos().y + px(6);
    }

    if (app.settings_tab < 0) {
        // ---------------------------------------------------------------- inicio de Ajustes
        banner_strip(cur, width, "Erronka Ports", "Administra tu cuenta y las actualizaciones.", "banner_night");
        const ImVec2 c0(cur.x, cur.y + px(120));
        const float rh = 77.0f;
        card_bg(d, c0, width, rh * 5);
        const auto acct = app.accounts->view();
        if (list_row("##r0", c0, width, rh, "cuenta", P.info, "Mi cuenta", "Alias, guardados y copias de mods.", false, true)) app.page = Page::Account;
        row_value(c0, width, rh, acct.signed_in && !acct.alias.empty() ? acct.alias.c_str() : "Invitado", P.dim, true);
        ImVec2 p = ImVec2(c0.x, c0.y + px(rh));
        list_row("##r1", p, width, rh, "paquete", IM_COL32(176, 140, 255, 255), "Versión instalada", u.channel == "beta" ? "Canal de pruebas" : "Canal estable", false);
        row_value(p, width, rh, installed_v.c_str(), P.text, false);
        p.y += px(rh);
        if (list_row("##r2", p, width, rh, "renovar", P.accent, "Actualizaciones", status.c_str(), false, true)) app.settings_tab = 0;
        row_value(p, width, rh, u.state == UpdState::UpToDate ? "Al día" : u.state == UpdState::Available ? "Disponible" : u.state == UpdState::Idle ? "Sin comprobar" : headline.c_str(), color == P.dim ? P.dim : color, false);
        p.y += px(rh);
        if (list_row("##r3", p, width, rh, "opciones", P.warn, "Preferencias", "Canal y búsqueda automática.", false, true)) app.settings_tab = 1;
        row_value(p, width, rh, "Configurar", P.dim, true);
        p.y += px(rh);
        if (list_row("##r4", p, width, rh, "bandera", P.info, "Novedades", nullptr, true, true)) app.settings_tab = 2;
        row_value(p, width, rh, "Ver cambios", P.dim, true);
        cur.y = c0.y + px(rh * 5);
        ImGui::SetCursorScreenPos(ImVec2(o.x, cur.y));
        ImGui::Dummy(ImVec2(width, px(4)));
        const float fy = page_footer(o, width, fy_default + 70);
        ImGui::PushFont(g_regular, 13);
        d->AddText(ImVec2(o.x, fy + px(40)), P.faint, "Si algo falla, el launcher vuelve solo a la versión anterior. Registro: %LOCALAPPDATA%\\WiiLauncher\\updater.log");
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(230), fy + px(18)));
        if (button("Buscar actualizaciones", Btn::Primary, u.enabled && !busy, px(230), u.enabled ? "Espera a que termine." : "Esta copia no tiene actualizaciones configuradas.", "renovar"))
            app.updates->check_now();
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }

    if (app.settings_tab == 0) {
        // ---------------------------------------------------------------- actualizaciones
        const ImVec2 b0 = cur;
        const float bh = 78.0f;
        d->AddRectFilled(b0, ImVec2(b0.x + width, b0.y + px(bh)), IM_COL32(20, 38, 59, 255), px(20));
        d->AddRect(b0, ImVec2(b0.x + width, b0.y + px(bh)), IM_COL32(38, 64, 96, 255), px(20));
        ui::icon(d, color == P.warn ? "aviso" : "renovar", ImVec2(b0.x + px(36), b0.y + px(39)), px(26), color == P.dim ? P.info : color);
        ImGui::PushFont(g_semibold, 18.5f);
        d->AddText(ImVec2(b0.x + px(66), b0.y + px(14)), color == P.dim ? P.info : color, headline.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 15.5f);
        const std::string sub = u.state == UpdState::Downloading ? "Solo se descarga el launcher. Tus partidas y ajustes se conservan." : status;
        d->AddText(ImVec2(b0.x + px(66), b0.y + px(40)), P.text, sub.c_str());
        ImGui::PopFont();
        const ImVec2 c0(cur.x, cur.y + px(bh + 22));
        int rows = 2 + (u.state == UpdState::Available || u.state == UpdState::Downloading || u.state == UpdState::Verifying || u.state == UpdState::Ready ? 1 : 0) +
                   (u.state == UpdState::Downloading ? 1 : 0);
        const float rh = 77.0f;
        card_bg(d, c0, width, rh * (float)rows - (u.state == UpdState::Downloading ? 14 : 0));
        ImVec2 p = c0;
        list_row("##u0", p, width, rh, "paquete", IM_COL32(120, 182, 255, 255), "Versión instalada", u.channel == "beta" ? "Canal de pruebas" : "Canal estable", false);
        row_value(p, width, rh, installed_v.c_str(), P.text, false);
        p.y += px(rh);
        const std::string last = u.last_check.empty() ? "Sin comprobar todavía." : "Última comprobación " + u.last_check + ".";
        const bool more = rows > 2;
        list_row("##u1", p, width, rh, "renovar", P.accent, "Actualizaciones", last.c_str(), !more);
        if (busy && u.state != UpdState::Checking) row_pill(p, width, rh, u.state == UpdState::Downloading ? "Descargando" : u.state == UpdState::Verifying ? "Comprobando" : "Instalando", "tiempo", P.info);
        else if (u.state == UpdState::Checking) row_pill(p, width, rh, "Buscando", "tiempo", P.info);
        else if (u.state == UpdState::UpToDate) row_pill(p, width, rh, "Al día", "sesion_activa", P.accent);
        else if (u.state == UpdState::Error) row_pill(p, width, rh, "Error", "aviso", P.warn);
        else row_value(p, width, rh, u.state == UpdState::Idle ? "Sin comprobar" : "Disponible", P.dim, false);
        p.y += px(rh);
        if (more) {
            const std::string desc = "Descarga de " + size_text(u.download_size) + ". Versión completa de " + size_text(u.update_size) + ".";
            const bool prog = u.state == UpdState::Downloading;
            list_row("##u2", p, width, rh, "instalar", P.accent, "Versión nueva", u.state == UpdState::Ready ? "Descargada y verificada." : desc.c_str(), !prog);
            row_value(p, width, rh, (u.available + "  ·  " + channel).c_str(), P.text, false);
            p.y += px(rh);
            if (prog) {
                const float cy = p.y + px(30);
                d->AddRectFilled(ImVec2(p.x + px(16), cy - px(18)), ImVec2(p.x + px(52), cy + px(18)), P.tile, px(11));
                ui::icon(d, "tiempo", ImVec2(p.x + px(34), cy), px(20), P.warn);
                ImGui::PushFont(g_semibold, 17);
                const std::string t = size_text(u.done) + " de " + size_text(u.total);
                d->AddText(ImVec2(p.x + px(66), cy - px(20)), P.text, t.c_str());
                ImGui::PopFont();
                const float frac = u.total ? (float)((double)u.done / (double)u.total) : 0.0f;
                ImGui::PushFont(g_regular, 14);
                const std::string pc = std::to_string((int)(frac * 100)) + " % completado";
                d->AddText(ImVec2(p.x + px(66), cy + px(2)), P.dim, pc.c_str());
                ImGui::PopFont();
                const float bx0 = p.x + width * 0.55f, bx1 = p.x + width - px(20);
                d->AddRectFilled(ImVec2(bx0, cy - px(4)), ImVec2(bx1, cy + px(4)), IM_COL32(48, 58, 78, 255), px(4));
                d->AddRectFilled(ImVec2(bx0, cy - px(4)), ImVec2(bx0 + (bx1 - bx0) * frac, cy + px(4)), P.accent, px(4));
            }
        }
        float after = c0.y + px(rh * (float)rows - (u.state == UpdState::Downloading ? 14 : 0)) + px(14);
        ImGui::SetCursorScreenPos(ImVec2(o.x, after));
        if (!u.installers_note.empty()) text(g_regular, 14, P.accent, u.installers_note.c_str(), width);
        if (u.state == UpdState::Available && !u.info.empty()) text(g_regular, 13.5f, P.faint, u.info.c_str(), width);
        if (!app.update_why_not.empty()) text(g_regular, 14, P.warn, app.update_why_not.c_str(), width);
        const float fy = page_footer(o, width, fy_default);
        ImGui::PushFont(g_regular, 13);
        d->AddText(ImVec2(o.x, fy + px(40)), P.faint, "Si algo falla, el launcher vuelve solo a la versión anterior.");
        ImGui::PopFont();
        const float by = fy + px(18);
        if (u.state == UpdState::Available) {
            ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), by));
            if (button("Actualizar", Btn::Primary, true, px(150), nullptr, "instalar")) app.updates->download();
        } else if (u.state == UpdState::Downloading) {
            ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(230), by));
            if (button("Cancelar descarga", Btn::Secondary, true, px(230), nullptr, "cerrar")) app.updates->cancel();
        } else if (u.state == UpdState::Ready) {
            ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(250), by));
            const bool running = any_game_running(app);
            if (button("Reiniciar y actualizar", Btn::Primary, !running, px(250), "Cierra el juego antes: no se reinicia el launcher a mitad de partida.", "renovar")) try_apply(app);
        } else {
            const bool err = u.state == UpdState::Error;
            ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(230), by));
            if (button(err ? "Reintentar" : "Buscar actualizaciones", err ? Btn::Primary : Btn::Secondary, u.enabled && !busy, px(230),
                       u.enabled ? "Espera a que termine." : "Esta copia no tiene actualizaciones configuradas.", "renovar"))
                app.updates->check_now();
        }
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }

    if (app.settings_tab == 1) {
        // ---------------------------------------------------------------- preferencias
        const ImVec2 b0 = cur;
        d->AddRectFilled(b0, ImVec2(b0.x + width, b0.y + px(83)), IM_COL32(20, 38, 59, 255), px(20));
        ui::icon(d, "opciones", ImVec2(b0.x + px(36), b0.y + px(41)), px(26), P.info);
        ImGui::PushFont(g_semibold, 18.5f);
        d->AddText(ImVec2(b0.x + px(66), b0.y + px(17)), P.info, "Elige cuándo buscar versiones");
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 15.5f);
        d->AddText(ImVec2(b0.x + px(66), b0.y + px(44)), P.text, "Instalar una actualización requiere tu confirmación.");
        ImGui::PopFont();
        const ImVec2 c0(cur.x, cur.y + px(105));
        const float rh = 88.0f;
        card_bg(d, c0, width, rh * 3);
        ImVec2 p = c0;
        list_row("##p0", p, width, rh, "reloj", P.info, "Buscar al abrir el launcher", "Como máximo, una vez cada seis horas.", false);
        bool auto_check = u.auto_check;
        if (toggle_switch("##auto", ImVec2(p.x + width - px(20 + 46), p.y + px((rh - 26) / 2)), &auto_check)) app.updates->set_auto(auto_check);
        p.y += px(rh);
        list_row("##p1", p, width, rh, "alerta", IM_COL32(176, 140, 255, 255), "Recibir versiones beta", "Las versiones de prueba pueden fallar.", false);
        bool beta = u.channel == "beta";
        if (toggle_switch("##beta", ImVec2(p.x + width - px(20 + 46), p.y + px((rh - 26) / 2)), &beta, !busy)) app.updates->set_channel(beta);
        p.y += px(rh);
        list_row("##p2", p, width, rh, "renovar", P.accent, "Canal actual", "Desactiva las versiones de prueba para volver al canal estable.", true);
        row_value(p, width, rh, channel.c_str(), P.dim, false);
        const float fy = page_footer(o, width, fy_default);
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), fy + px(18)));
        if (button("Volver", Btn::Primary, true, px(150), nullptr, "volver")) app.settings_tab = -1;
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }

    // ---------------------------------------------------------------- novedades
    {
        const std::string tag = u.available.empty() ? u.installed : u.available;
        const std::string head = "Erronka Ports";
        banner_strip(cur, width, head.c_str(), u.notes.empty() ? "No hay notas de una versión nueva." : "Novedades de la versión disponible.", "banner_day", ("v" + tag).c_str());
        const ImVec2 c0(cur.x, cur.y + px(120));
        const float rh = 88.0f;
        const int n = (int)std::min<size_t>(u.notes.size(), 6);
        if (n > 0 && !u.available.empty() && u.state != UpdState::UpToDate) {
            card_bg(d, c0, width, rh * (float)n);
            for (int i = 0; i < n; ++i) {
                const ImVec2 p(c0.x, c0.y + px(rh * (float)i));
                const std::string id = "##n" + std::to_string(i);
                // Las notas son una sola línea: título con la primera parte, resto como subtítulo si hay «:».
                std::string note = u.notes[(size_t)i], rest;
                const size_t colon = note.find(": ");
                if (colon != std::string::npos && colon < 40) { rest = note.substr(colon + 2); note = note.substr(0, colon); }
                list_row(id.c_str(), p, width, rh, i % 3 == 0 ? "ediciones" : i % 3 == 1 ? "partidas" : "instalar", i % 3 == 0 ? P.info : i % 3 == 1 ? IM_COL32(176, 140, 255, 255) : P.accent,
                         note.c_str(), rest.empty() ? nullptr : rest.c_str(), i == n - 1);
            }
        } else {
            ImGui::SetCursorScreenPos(c0);
            text(g_regular, 16, P.dim, "Cuando haya una versión nueva, aquí verás qué cambia. Las actualizaciones solo cambian el launcher: tus juegos, partidas y ajustes no se tocan.", width);
        }
        const float fy = page_footer(o, width, fy_default);
        float bx = o.x + width;
        if (u.state == UpdState::Available) {
            bx -= px(160);
            ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
            if (button("Actualizar", Btn::Primary, true, px(160), nullptr, "instalar")) app.updates->download();
            bx -= px(10 + 130);
            ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
            if (button("Más tarde", Btn::Secondary, true, px(130))) app.update_later = true;
        } else {
            ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), fy + px(18)));
            if (button("Volver", Btn::Primary, true, px(150), nullptr, "volver")) app.settings_tab = -1;
        }
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
    }
    (void)place_after;
}

bool design_field(const char* label, const char* id, char* buf, size_t n, const char* icon, float w, const char* hint = nullptr, bool numeric = false,
                  int* number = nullptr);

// Contenido de «Guardados de Wii» (tab 1) y «Copias de mods» (tab 2): la misma lógica de siempre dentro de una tarjeta.
void account_saves_card(App& app, const account::AccountView& view, float width, bool mods_tab) {
    if (app.games.empty()) return;
    auto& game = *app.games[app.selected];
    ImGui::PushStyleColor(ImGuiCol_ChildBg, v4(P.card));
    ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line));
    ImGui::BeginChild("##accsave", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPos(ImVec2(px(22), px(18)));
    ImGui::BeginDisabled(view.busy);
    if (!mods_tab) {
        InstallStatus status;
        {
            std::lock_guard<std::mutex> lock(game.mutex);
            status = game.status;
        }
        const auto save = app.accounts->local_save(game.manifest.game_id, game.root, status);
        text(g_semibold, 17, P.text, ("Guardado de cuenta · " + game.manifest.display_name).c_str());
        if (!save) {
            ImGui::SetCursorPosX(px(22));
            text(g_regular, 14.5f, P.dim, "Este juego no tiene guardado de cuenta o todavía no está instalado. Elige otro juego en la biblioteca.", width - px(44));
        } else {
            const bool free = !game.preparing && !game.running_pid.load();
            ImGui::SetCursorPosX(px(22));
            if (!account::save_location_enabled(*save)) {
                if (app.account_confirm_enable == save->work) {
                    text(g_regular, 14.5f, P.dim, "Se creará un guardado vacío separado para jugar sin conexión.", width - px(44));
                    ImGui::SetCursorPosX(px(22));
                    if (button("Confirmar guardado separado", Btn::Primary, free, px(270))) {
                        app.accounts->enable_save(*save);
                        app.account_confirm_enable.clear();
                    }
                } else if (button("Activar guardado de cuenta", Btn::Secondary, free, px(260))) {
                    app.account_confirm_enable = save->work;
                }
            } else {
                const bool local_history = view.history_location == save->work;
                if (button("Sincronizar guardado", Btn::Secondary, free, px(220), nullptr, "renovar")) app.accounts->synchronize_save(*save);
                ImGui::SameLine();
                if (app.account_confirm_restore == save->work) {
                    if (button("Restaurar y conservar respaldo", Btn::Primary, free, px(290))) {
                        app.accounts->restore_cloud_save(*save, local_history ? app.account_save_revision : std::string{});
                        app.account_confirm_restore.clear();
                    }
                } else if (button("Recuperar copia remota", Btn::Secondary, free, px(230), nullptr, "nube")) {
                    app.account_confirm_restore = save->work;
                }
                ImGui::SetCursorPosX(px(22));
                if (button("Ver historial", Btn::Ghost, true, px(170), nullptr, "tiempo")) {
                    app.accounts->list_cloud_saves(*save);
                    app.account_save_revision.clear();
                    app.account_confirm_restore.clear();
                }
                ImGui::SameLine();
                if (button("Exportar copia", Btn::Ghost, free, px(170), nullptr, "archivo")) app.accounts->export_local_save(*save);
                if (local_history && !view.save_history.empty()) {
                    ImGui::SetCursorPosX(px(22));
                    ImGui::BeginChild("##save-history", ImVec2(width - px(44), px(130)), ImGuiChildFlags_Borders);
                    for (const auto& revision : view.save_history) {
                        const auto parent = revision.parent.empty() ? "primera copia" : "desde " + revision.parent.substr(0, 8);
                        const auto label = revision.id.substr(0, 8) + " · " + parent + " · " + std::to_string(revision.byte_size) + " bytes##" + revision.id;
                        if (ImGui::Selectable(label.c_str(), app.account_save_revision == revision.id)) {
                            app.account_save_revision = revision.id;
                            app.account_confirm_restore.clear();
                        }
                    }
                    ImGui::EndChild();
                }
            }
        }
    } else {
        const auto* support = mods::game_support(game.manifest.game_id);
        text(g_semibold, 17, P.text, ("Perfil de mods activo · " + game.manifest.display_name).c_str());
        ImGui::SetCursorPosX(px(22));
        if (support && support->proven) {
            if (button("Crear copia de mods", Btn::Secondary, true, px(230), nullptr, "nube")) app.accounts->sync_mod_catalog(game.manifest.game_id, game.root, true);
            ImGui::SameLine();
            if (button("Comparar copia remota", Btn::Secondary, true, px(240))) app.accounts->sync_mod_catalog(game.manifest.game_id, game.root, false);
        } else {
            text(g_regular, 14.5f, P.dim, "Los mods de este juego todavía no están admitidos. Elige otro juego en la biblioteca.", width - px(44));
        }
    }
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, px(16)));
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

void account_page(App& app, float width) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    const auto view = app.accounts->view();
    const bool signed_in = view.configured && view.signed_in;
    const char* title = !signed_in ? (app.account_recovery ? "Recuperar acceso" : app.account_mode == 1 ? "Crear cuenta" : "Iniciar sesión")
                        : app.account_tab == 1 ? "Guardados de Wii" : app.account_tab == 2 ? "Copias de mods" : "Mi cuenta";
    page_header(app, title);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    if (!view.configured) {
        banner_strip(o, width, "Modo invitado", "Puedes seguir jugando. El servicio de cuentas aún no está configurado.", "banner_night");
        const float fy = page_footer(o, width, 0);
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(30)));
        if (button("Volver a Ajustes", Btn::Primary, true, px(210), nullptr, "volver")) app.page = Page::Launcher;
        return;
    }
    // Mensajes del servicio de cuentas.
    auto notice = [&] {
        if (view.busy) text(g_regular, 15, P.accent, "Comprobando la cuenta…", width);
        else if (!view.message.empty()) text(g_regular, 15, view.warning ? P.warn : P.accent, view.message.c_str(), width);
    };
    if (!signed_in) {
        const float field_w = (width - px(22)) * 0.55f;
        banner_strip(o, width, app.account_recovery ? "Recupera tu acceso" : "Vuelve a tu partida", "También puedes jugar como invitado.", "banner_night");
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(116)));
        notice();
        const ImVec2 f0 = ImGui::GetCursorScreenPos();
        ImGui::BeginDisabled(view.busy);
        design_field("Correo electrónico", "##email", app.account_email, sizeof app.account_email, "correo", field_w, "tu@correo.com");
        ImGui::Dummy(ImVec2(0, px(8)));
        if (app.account_recovery) {
            design_field("Código o enlace del correo", "##code", app.account_code, sizeof app.account_code, "llave", field_w, "Código de seis dígitos o enlace");
            ImGui::Dummy(ImVec2(0, px(8)));
        }
        ImGui::PushFont(g_regular, 15.5f);
        ImGui::PopFont();
        {
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::PushFont(g_regular, 15.5f);
            ImGui::TextColored(v4(P.dim), "%s", app.account_recovery ? "Nueva contraseña" : "Contraseña");
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(0, px(2)));
            const ImVec2 q = ImGui::GetCursorScreenPos();
            ImGui::PushStyleColor(ImGuiCol_FrameBg, v4(P.card));
            ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line_strong));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(48), px(14)));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(14));
            ImGui::PushFont(g_regular, 17);
            ImGui::SetNextItemWidth(field_w);
            ImGui::InputTextWithHint("##password", "", app.account_password, sizeof app.account_password, ImGuiInputTextFlags_Password);
            ImGui::PopFont();
            const bool active = ImGui::IsItemActive();
            const ImVec2 r = ImGui::GetItemRectMax();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(2);
            if (active) d->AddRect(q, r, P.accent, px(14), 1.5f);
            ui::icon(d, "llave", ImVec2(q.x + px(24), (q.y + r.y) * 0.5f), px(22), P.dim);
            (void)p;
        }
        ImGui::Dummy(ImVec2(0, px(22)));
        const bool filled = app.account_email[0] && app.account_password[0];
        if (app.account_recovery) {
            if (button("Enviar código", Btn::Secondary, app.account_email[0], px(180), nullptr, "correo")) app.accounts->request_recovery(app.account_email);
            ImGui::SameLine();
            if (button("Cambiar contraseña", Btn::Primary, app.account_password[0] && std::strlen(app.account_code) >= 6, field_w - px(190))) {
                app.accounts->reset_password(app.account_email, app.account_code, app.account_password);
                SecureZeroMemory(app.account_code, sizeof app.account_code);
                SecureZeroMemory(app.account_password, sizeof app.account_password);
            }
        } else {
            const bool sign_up = app.account_mode == 1;
            if (button(sign_up ? "Crear cuenta" : "Iniciar sesión", Btn::Primary, filled, field_w, nullptr, sign_up ? "mas" : "iniciar_sesion")) {
                app.accounts->sign_in(app.account_email, app.account_password, sign_up);
                SecureZeroMemory(app.account_password, sizeof app.account_password);
            }
            if (view.confirm_email) {
                ImGui::Dummy(ImVec2(0, px(6)));
                if (button("Reenviar correo de confirmación", Btn::Ghost, app.account_email[0], px(300))) app.accounts->resend_confirmation(app.account_email);
            }
        }
        ImGui::EndDisabled();
        ImGui::Dummy(ImVec2(0, px(10)));
        {
            const char* link = app.account_recovery ? "Volver al inicio de sesión" : "He olvidado mi contraseña";
            ImGui::PushFont(g_semibold, 15.5f);
            const ImVec2 ts = ImGui::CalcTextSize(link);
            ImGui::PopFont();
            const ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##forgot", ImVec2(ts.x + px(40), px(28)))) {
                app.account_recovery = !app.account_recovery;
                SecureZeroMemory(app.account_password, sizeof app.account_password);
                SecureZeroMemory(app.account_code, sizeof app.account_code);
            }
            const ImU32 col = ImGui::IsItemHovered() ? P.accent_hover : P.accent;
            ImGui::PushFont(g_semibold, 15.5f);
            d->AddText(ImVec2(p.x, p.y + px(14) - ts.y * 0.5f), col, link);
            ImGui::PopFont();
            ui::icon(d, "ir", ImVec2(p.x + ts.x + px(22), p.y + px(14)), px(18), col);
        }
        // Tarjeta de la derecha: por qué iniciar sesión.
        const float cx = o.x + width - (width - field_w - px(22)) + 0.0f;
        const float cw = width - (cx - o.x);
        const ImVec2 c0(cx, f0.y + px(6));
        card_bg(d, c0, cw, px(0) + 232);
        if (const ui::Image* sym = ui::image("brand_symbol")) ui::draw(d, sym, ImVec2(c0.x + px(22), c0.y + px(20)), ImVec2(c0.x + px(22 + 44), c0.y + px(20 + 44)));
        ImGui::PushFont(g_semibold, 20);
        d->AddText(ImVec2(c0.x + px(22), c0.y + px(78)), P.text, "Tus partidas en la nube");
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(c0.x + px(22), c0.y + px(112)));
        text(g_regular, 15, P.dim, "Vincula tus partidas de Pokémon para seguir jugando en otro PC.", cw - px(44));
        d->AddLine(ImVec2(c0.x + px(22), c0.y + px(172)), ImVec2(c0.x + cw - px(22), c0.y + px(172)), P.line);
        ui::icon(d, "ayuda", ImVec2(c0.x + px(32), c0.y + px(200)), px(18), P.info);
        ImGui::PushFont(g_regular, 14.5f);
        d->AddText(ImVec2(c0.x + px(50), c0.y + px(200) - ImGui::GetFontSize() * 0.5f), P.dim, "Sin sesión se guardan en el PC.");
        ImGui::PopFont();
        // Pie
        const float fy = page_footer(o, width, 0);
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(18)));
        if (button("Seguir como invitado", Btn::Ghost, true, px(250), nullptr, "volver")) app.page = Page::Game;
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }

    // ---------------------------------------------------------------- con sesión
    const std::string alias = view.alias.empty() ? std::string("Cuenta") : view.alias;
    banner_strip(o, width, alias.c_str(), app.account_tab == 1 ? "Guardados de Wii · Erronka Ports" : app.account_tab == 2 ? "Copias del perfil de mods · Erronka Ports" : "Sesión iniciada  ·  Erronka Ports", "banner_day");
    ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(116)));
    notice();
    const ImVec2 c0 = ImGui::GetCursorScreenPos();
    if (app.account_tab == 0) {
        const float rh = 82.0f;
        card_bg(d, c0, width, rh * 4);
        ImVec2 p = c0;
        list_row("##a0", p, width, rh, "perfil", P.info, "Alias público", "Entre 3 y 24 letras sin tildes, números, espacios o guiones.", false);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 240), p.y + px((rh - 46) / 2)));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, v4(P.field));
        ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line_strong));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(18), px(13)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(12));
        ImGui::PushFont(g_regular, 17);
        ImGui::SetNextItemWidth(px(240));
        ImGui::BeginDisabled(view.busy);
        ImGui::InputTextWithHint("##alias", view.alias.empty() ? "Nuevo alias" : view.alias.c_str(), app.account_alias, sizeof app.account_alias);
        ImGui::EndDisabled();
        ImGui::PopFont();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
        p.y += px(rh);
        if (list_row("##a1", p, width, rh, "partidas", IM_COL32(176, 140, 255, 255), "Guardados de Wii", nullptr, false, true)) app.account_tab = 1;
        row_value(p, width, rh, app.games.empty() ? "" : app.games[app.selected]->manifest.display_name.c_str(), P.dim, true);
        p.y += px(rh);
        if (list_row("##a2", p, width, rh, "nube", P.accent, "Partidas de Pokémon", "Vincula cada partida desde Mis partidas.", false, true)) {
            app.page = Page::Pokemon;
            app.pokemon.open();
        }
        row_value(p, width, rh, "Copias y nube", P.dim, true);
        p.y += px(rh);
        if (list_row("##a3", p, width, rh, "paquete", P.warn, "Copias del perfil de mods", nullptr, true, true)) app.account_tab = 2;
        row_value(p, width, rh, "Administrar", P.dim, true);
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(rh * 4 + 14)));
        text(g_regular, 13.5f, P.faint, "Tus partidas de Pokémon se sincronizan desde Pokémon → Partidas → Copias y nube. Al cerrar sesión no se borra nada de este PC; cada cuenta solo ve y sincroniza sus propias partidas.", width);
    } else {
        account_saves_card(app, view, width, app.account_tab == 2);
    }
    const float fy = page_footer(o, width, 0);
    float bx = o.x + width;
    if (app.account_tab == 0) {
        const bool ok = account::valid_alias(app.account_alias);
        bx -= px(180);
        ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
        if (button("Guardar alias", Btn::Primary, ok && !view.busy, px(180), "Entre 3 y 24 letras sin tildes, números, espacios o guiones.", "hecho")) {
            app.accounts->set_alias(app.account_alias);
            app.account_alias[0] = '\0';
        }
        bx -= px(10 + 180);
    } else {
        bx -= px(150);
        ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
        if (button("Volver", Btn::Primary, true, px(150), nullptr, "volver")) app.account_tab = 0;
        bx -= px(10 + 180);
    }
    ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
    if (button("Cerrar sesión", Btn::Secondary, !view.busy, px(180))) {
        app.accounts->sign_out();
        app.account_alias[0] = '\0';
        app.account_email[0] = '\0';
        app.account_confirm_enable.clear();
        app.account_confirm_restore.clear();
        app.account_save_revision.clear();
        app.account_tab = 0;
    }
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
}

void game_page(App& app, Game& g, float width) {
    const Manifest& m = g.manifest;
    const bool planned = m.status == GameStatus::Planned;
    InstallStatus s;
    bool probed, probing;
    std::string message;
    bool message_bad;
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        s = g.status;
        probed = g.probed;
        probing = g.probing;
        message = g.message;
        message_bad = g.message_bad;
    }
    const bool running = g.running_pid.load() != 0;
    const bool ready = probed && s.ready();
    const bool online = m.has("lan_host") && g.adapter && g.adapter->make_room() != nullptr;
    const bool wfc = m.has("lan_wfc");
    const bool not_installed = probed && !s.folder;
    const char* why = !probed ? "Comprobando la instalación…" : !s.ready() ? s.problem.c_str() : running ? "El juego ya está abierto." : nullptr;
    const mods::GameModSupport* mod_support = mods::game_support(m.game_id);
    ImDrawList* d = ImGui::GetWindowDrawList();
    const std::string gid = asset_id(m.game_id);

    page_header(app, "Biblioteca");
    auto launch_play = [&] {
        const auto view = app.accounts->view();
        if (!view.identity_ready && mods::game_support(g.manifest.game_id)) {
            set_message(g, "Comprobando el perfil local de la cuenta. Vuelve a pulsar Jugar.", false);
        } else {
            auto save = app.accounts->local_save(g.manifest.game_id, g.root, s);
            if (save && !account::save_location_enabled(*save)) save.reset();
            if (save && view.save_locked) set_message(g, "Espera a que se complete la restauración del guardado.", false);
            else launch_modded(g, g.adapter->offline(g.root), {}, std::move(save));
        }
    };
    auto open_settings_ini = [&] {
        fs::path ini_path = wfc ? resolve_inside(g.root, m.working_dir).value_or(g.root) / "UserData" / "Config.toml" : g.root / "games" / m.game_id / "settings.ini";
        std::string url = "file:///" + ini_path.generic_u8string();
        SDL_OpenURL(url.c_str());
    };

    // ---------------------------------------------------------------- ficha «Instalación y versión»
    if (app.game_detail && !planned) {
        const ImVec2 o = ImGui::GetCursorScreenPos();
        banner_frame(d, o, ImVec2(o.x + width, o.y + px(96)), "banner_night", px(20));
        if (const ui::Image* t = ui::image("game_" + gid)) ui::draw(d, t, ImVec2(o.x + px(22), o.y + px(20)), ImVec2(o.x + px(78), o.y + px(76)), IM_COL32_WHITE, px(15));
        ImGui::PushFont(g_semibold, 28);
        d->AddText(ImVec2(o.x + px(96), o.y + px(18)), P.text, m.display_name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 17);
        d->AddText(ImVec2(o.x + px(96), o.y + px(56)), P.text,
                   running ? "En ejecución" : !probed ? "Comprobando…" : ready ? "Listo para jugar" : not_installed ? "No instalado" : "Necesita atención");
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(130)));
        section_title("Instalación y versión", width);
        // Acción principal arriba a la derecha.
        const float bw = px(not_installed ? 126 : 120);
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - bw, o.y + px(116)));
        if (not_installed) {
            if (button("Instalar", Btn::Primary, true, bw, nullptr, "instalar")) open_legacy_launcher(app, g, g_window);
        } else if (button("Jugar", Btn::Primary, ready && !running && !g.preparing, bw, why, "jugar")) {
            launch_play();
        }
        const ImVec2 c0(o.x, o.y + px(180));
        const float ch = 6 * 53.0f;
        d->AddRectFilled(c0, ImVec2(c0.x + width, c0.y + px(ch)), P.card, px(20));
        d->AddRect(c0, ImVec2(c0.x + width, c0.y + px(ch)), P.line, px(20));
        const std::string state = !probed ? "Comprobando…" : s.ready() ? "Listo" : (s.folder ? "Incompleto" : "Sin juego local");
        const ImU32 state_col = !probed ? P.dim : s.ready() ? P.accent : P.warn;
        std::string mods_text;
        ImU32 mods_col = P.dim;
        if (mod_support && mod_support->proven && probed && s.ready()) {
            static std::map<std::string, std::pair<Clock::time_point, std::string>> cache;
            auto& c = cache[m.game_id];
            if (c.second.empty() || Clock::now() - c.first > std::chrono::seconds(3)) c = {Clock::now(), active_fingerprint(g)};
            const std::string& fp = c.second;
            mods_text = fp == mods::kVanilla ? "Perfil original" : "Perfil con mods · " + fp.substr(0, 12);
            mods_col = fp == mods::kVanilla ? P.dim : P.accent;
        } else if (!mod_support) {
            mods_text = m.game_id == "mkwii" ? "Requiere un perfil de WiiCompiled" : "No admitidos";
        } else {
            mods_text = probed && s.folder ? "Pendientes de verificar" : "No disponible";
        }
        const float rows_y = c0.y;
        detail_row(d, ImVec2(c0.x, rows_y + px(0 * 53)), width, "hecho", P.info, "Estado", state, state_col, false, state == "Listo");
        detail_row(d, ImVec2(c0.x, rows_y + px(1 * 53)), width, "carpeta", IM_COL32(196, 160, 255, 255), "Carpeta",
                   s.folder ? g.root.u8string() : "Sin seleccionar", P.dim, false, false, g.root.u8string().c_str());
        detail_row(d, ImVec2(c0.x, rows_y + px(2 * 53)), width, "paquete", P.accent, "Versión instalada", s.revision.empty() ? (probed ? "Pendiente" : "—") : s.revision, P.text, false);
        detail_row(d, ImVec2(c0.x, rows_y + px(3 * 53)), width, "medalla", P.warn, "Disco",
                   s.disc_id.empty() ? "Sin seleccionar" : s.disc_id + (s.disc_ok ? "  ·  Admitido" : "  ·  No admitido"), s.disc_ok || s.disc_id.empty() ? P.text : P.warn, false);
        detail_row(d, ImVec2(c0.x, rows_y + px(4 * 53)), width, "grupo", P.info, "Jugadores", "Hasta " + std::to_string(m.max_players), P.text, false);
        detail_row(d, ImVec2(c0.x, rows_y + px(5 * 53)), width, "ediciones", IM_COL32(196, 160, 255, 255), "Mods", mods_text, mods_col, true);
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(ch + 28)));
        const ImVec2 f = ImGui::GetCursorScreenPos();
        d->AddLine(f, ImVec2(f.x + width, f.y), P.line);
        const float by = f.y + px(18);
        std::string room = "Versión de sala  ·  " + (probed && g.adapter && !wfc ? g.adapter->compat_token(s) : std::string("—"));
        ImGui::PushFont(g_regular, 16);
        d->AddText(ImVec2(f.x, by + px(22) - ImGui::GetFontSize() * 0.5f), P.dim, room.c_str());
        ImGui::PopFont();
        float bx = f.x + width;
        bx -= px(206);
        ImGui::SetCursorScreenPos(ImVec2(bx, by));
        if (button("Volver a comprobar", Btn::Secondary, !probing, px(206), nullptr, "renovar")) probe(g);
        bx -= px(10 + 150);
        ImGui::SetCursorScreenPos(ImVec2(bx, by));
        if (button("Abrir carpeta", Btn::Secondary, probed && s.folder, px(150))) SDL_OpenURL(("file:///" + g.root.generic_u8string()).c_str());
        bx -= px(10 + 200);
        ImGui::SetCursorScreenPos(ImVec2(bx, by));
        if (button("Instalar o actualizar", Btn::Secondary, true, px(200))) open_legacy_launcher(app, g, g_window);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Abre el launcher actual del juego, que compila el juego desde tu disco.");
        ImGui::SetCursorScreenPos(ImVec2(f.x, by + px(70)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }

    // ---------------------------------------------------------------- héroe
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float hh = px(267);
    banner_frame(d, o, ImVec2(o.x + width, o.y + hh), "cover_" + gid, px(22), 1.0f);
    const char* lab;
    const char* lab_icon;
    ImU32 lab_col = P.accent;
    if (planned) { lab = "PRÓXIMAMENTE"; lab_icon = "tiempo"; lab_col = P.info; }
    else if (running) { lab = "EN EJECUCIÓN"; lab_icon = "jugar"; }
    else if (!probed) { lab = "COMPROBANDO…"; lab_icon = "tiempo"; lab_col = P.dim; }
    else if (ready) { lab = "LISTO PARA JUGAR"; lab_icon = "sesion_activa"; }
    else if (not_installed) { lab = "SIN INSTALAR"; lab_icon = "instalar"; lab_col = P.dim; }
    else { lab = "NECESITA ATENCIÓN"; lab_icon = "aviso"; lab_col = P.warn; }
    ui::icon(d, lab_icon, ImVec2(o.x + px(44), o.y + px(63)), px(22), lab_col);
    caps_label(d, ImVec2(o.x + px(66), o.y + px(55)), lab, lab_col, 13, 2.4f);
    ImGui::PushFont(g_semibold, 46);
    d->AddText(ImVec2(o.x + px(32), o.y + px(80)), P.text, m.display_name.c_str());
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 18);
    if (planned) {
        d->AddText(ImVec2(o.x + px(34), o.y + px(140)), IM_COL32(222, 228, 242, 255), "Este port todavía no existe.");
    } else if (!ready && probed && !s.problem.empty() && s.folder) {
        ImGui::PushTextWrapPos(0);
        ImGui::PopTextWrapPos();
        d->AddText(ImVec2(o.x + px(34), o.y + px(140)), P.warn, s.problem.c_str());
    } else {
        ui::icon(d, "grupo", ImVec2(o.x + px(46), o.y + px(151)), px(22), IM_COL32(222, 228, 242, 255));
        const std::string pl = "Hasta " + std::to_string(m.max_players) + " jugadores";
        d->AddText(ImVec2(o.x + px(66), o.y + px(140)), IM_COL32(222, 228, 242, 255), pl.c_str());
    }
    ImGui::PopFont();
    if (!planned) {
        const float by = o.y + px(181);
        ImGui::SetCursorScreenPos(ImVec2(o.x + px(32), by));
        if (not_installed) {
            if (button("Instalar", Btn::Primary, true, px(150), nullptr, "instalar")) open_legacy_launcher(app, g, g_window);
        } else if (button("Jugar", Btn::Primary, ready && !running && !g.preparing, px(143), why, "jugar")) {
            launch_play();
        }
        ImGui::SetCursorScreenPos(ImVec2(o.x + px(32 + (not_installed ? 150 : 143) + 12), by));
        if (button("Ajustes", Btn::Secondary, probed && s.folder, px(134), "No está instalado.", "ajustes")) open_settings_ini();
    }
    ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + hh + px(14)));
    if (!message.empty()) {
        text(g_regular, 14.5f, message_bad ? P.bad : P.dim, message.c_str(), width);
    }
    if (planned) {
        ImGui::Dummy(ImVec2(0, px(10)));
        text(g_regular, 16, P.dim, "La ficha está preparada para cuando llegue: bastará con su manifest y su adaptador.", width);
        if (!m.notes.empty()) text(g_regular, 14, P.faint, m.notes.c_str(), width);
        return;
    }
    if (wfc && s.folder) {
        ImGui::Dummy(ImVec2(0, px(6)));
        lan_wfc_card(app, g, s, width);
    } else {
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + hh + px(36)));
        section_title("Multijugador", width, "Red local o VPN", P.dim);
        const ImVec2 q = ImGui::GetCursorScreenPos();
        const float cw = (width - px(17)) / 2;
        const bool can = online && ready && !running;
        const char* why_online = !online ? "El online de este juego aún no está en este launcher. Usa su launcher actual." : why;
        if (action_card("##host", q, cw, px(106), "mas", P.accent, IM_COL32(24, 56, 56, 255), "Crear sala", "Invita a tus amigos a jugar.", can, why_online)) open_room(app, true);
        if (action_card("##join", ImVec2(q.x + cw + px(17), q.y), cw, px(106), "ir", P.info, IM_COL32(26, 46, 74, 255), "Unirse a una sala", "Entra en la partida de un amigo.", can, why_online)) open_room(app, false);
        ImGui::SetCursorScreenPos(ImVec2(q.x, q.y + px(106 + 36)));
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    const bool mods_ok = mod_support && mod_support->proven && ready && !running;
    const int hit = bottom_links({{"Instalación y versión", "instalar", P.info, true, nullptr},
                                  {"Mods", "ediciones", IM_COL32(176, 140, 255, 255), mods_ok, mod_support && mod_support->proven ? why : "Los mods no están disponibles en este port."},
                                  {"Abrir carpeta", "carpeta", P.warn, probed && s.folder, "No está instalado."}},
                                 width);
    if (hit == 0) app.game_detail = true;
    else if (hit == 1) open_mods(app);
    else if (hit == 2) SDL_OpenURL(("file:///" + g.root.generic_u8string()).c_str());
}

// ---------------------------------------------------------------- mods

void open_mods(App& app) {
#ifdef WL_POKEMON_DEV
    app.mods_tab = SDL_getenv("WL_MODS_TAB") ? std::atoi(SDL_getenv("WL_MODS_TAB")) : 0;  // gancho de capturas (solo desarrollo)
#else
    app.mods_tab = 0;
#endif
    Game& g = *app.games[app.selected];
    if (!app.mods) app.mods = std::make_unique<ModsService>([] { wake(); });
    if (app.mods_game != app.selected) {
        app.mods->open(g.manifest.game_id, g.manifest.display_name, g.root);
        app.mods_game = app.selected;
    }
    app.page = Page::Mods;
}

struct ModPick {
    App* app;
};

void SDLCALL picked_mod(void* data, const char* const* files, int) {
    auto* p = static_cast<ModPick*>(data);
    if (files && files[0] && p->app->mods) p->app->mods->preview(fs::u8path(files[0]));
    delete p;
    wake();
}

std::string human_size(uint64_t b) {
    char buf[32];
    if (b >= (1ull << 20)) std::snprintf(buf, sizeof buf, "%.1f MB", b / 1048576.0);
    else std::snprintf(buf, sizeof buf, "%.0f KB", b / 1024.0);
    return buf;
}

void mods_preview_card(App& app, const ModsSnapshot& m, float width) {
    const mods::PackagePlan& plan = m.preview;
    ImGui::BeginChild("##preview", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY);
    ImGui::SetCursorPos(ImVec2(px(22), px(18)));
    text(g_semibold, 16, P.text, "Revisar antes de instalar");
    ImGui::SetCursorPosX(px(22));
    text(g_regular, 12.5f, P.faint, m.preview_source.c_str(), width - px(44));
    ImGui::SetCursorPosX(px(22));
    std::string fmt = plan.format == mods::ModFormat::Riivolution ? "Riivolution (solo archivos)" : plan.format == mods::ModFormat::Files ? "Archivos del disco" : "—";
    text(g_regular, 14, P.dim, ("Formato: " + fmt + " · " + human_size(plan.payload_bytes) + " · mod de datos (no ejecuta código)").c_str(), width - px(44));
    for (const auto& b : plan.blocking) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 14, P.bad, ("No se puede instalar: " + b).c_str(), width - px(44));
    }
    for (const auto& w : plan.warnings) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 13, P.warn, w.c_str(), width - px(44));
    }
    for (const auto& dependency : plan.dependencies) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 13, P.dim, ("Requiere " + dependency.id + " " + dependency.version).c_str(), width - px(44));
    }
    if (plan.ok()) {
        size_t n = 0;
        for (const auto& [id, ops] : plan.patches) n += ops.size();
        ImGui::SetCursorPosX(px(22));
        text(g_semibold, 13.5f, P.ok, ("Cambia " + std::to_string(n) + " archivo(s) de tu disco (sin tocarlo: se aplica al lanzar):").c_str());
        int shown = 0;
        for (const auto& [id, ops] : plan.patches)
            for (const auto& op : ops)
                if (shown++ < 8) {
                    ImGui::SetCursorPosX(px(34));
                    text(g_regular, 12.5f, P.dim, op.disc.c_str());
                }
        if (shown > 8) {
            ImGui::SetCursorPosX(px(34));
            text(g_regular, 12.5f, P.faint, ("… y " + std::to_string(shown - 8) + " más").c_str());
        }
    }
    if (!plan.ignored.empty()) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 12.5f, P.faint, (std::to_string(plan.ignored.size()) + " archivo(s) del paquete no se usan (documentación u otra región).").c_str());
        if (ImGui::IsItemHovered()) {
            std::string all;
            for (size_t i = 0; i < plan.ignored.size() && i < 20; ++i) all += plan.ignored[i] + "\n";
            ImGui::SetTooltip("%s", all.c_str());
        }
    }
    if (plan.ok() && !m.preview_update.empty()) {
        ImGui::SetCursorPosX(px(22));
        const std::string update = m.preview_profile.empty()
            ? "La nueva versión se añadirá a Instalados."
            : "Se actualizará el perfil «" + m.preview_profile + "» conservando el orden, la activación y las opciones compatibles.";
        text(g_regular, 13, P.dim, (update + " La versión anterior seguirá disponible.").c_str(), width - px(44));
    } else if (plan.ok()) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 13, P.faint, "Nombre y versión (como los llama el autor)");
        ImGui::SetCursorPosX(px(22));
        ImGui::SetNextItemWidth(px(300));
        ImGui::InputTextWithHint("##modname", "Nombre del mod", app.mod_name, sizeof app.mod_name);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(120));
        ImGui::InputTextWithHint("##modver", "1.0", app.mod_version, sizeof app.mod_version);
        ImGui::SetCursorPosX(px(22));
        ImGui::Checkbox("Activarlo en el perfil actual", &app.mod_activate);
    }
    ImGui::SetCursorPosX(px(22));
    if (button(m.preview_update.empty() ? "Instalar" : "Actualizar", Btn::Primary, plan.ok() && !m.busy, px(140), "Este paquete no se puede instalar.")) {
        if (m.preview_update.empty()) app.mods->install_preview(app.mod_name, app.mod_version, app.mod_activate);
        else app.mods->install_preview("", "", false);
        app.mod_name[0] = app.mod_version[0] = 0;
    }
    ImGui::SameLine();
    if (button("Cancelar", Btn::Ghost, true, px(130))) app.mods->discard_preview();
    ImGui::Dummy(ImVec2(0, px(12)));
    ImGui::EndChild();
}

const char* verdict_text(const mods::QuickCheck& q, ImU32& color) {
    switch (q.verdict) {
        case mods::QuickVerdict::Compatible: color = P.ok; return "Compatible con tu disco";
        case mods::QuickVerdict::Incompatible: color = P.bad; return "No compatible";
        default: color = P.warn; return "Se comprueba al descargar";
    }
}

void mods_explore_tab(App& app, const ModsSnapshot& m, float x0, float width) {
    if (!m.gb_game) {
        ImGui::SetCursorPosX(x0);
        text(g_regular, 14, P.dim, "Este juego no tiene catálogo en GameBanana.");
        return;
    }
    if (!m.catalog_loaded && app.gb_requested != app.mods_game) { app.mods->browse(1, ""); app.gb_requested = app.mods_game; }
    auto installed = [&](int64_t id) {
        const std::string key = "gamebanana." + std::to_string(id);
        return std::any_of(m.installed.begin(), m.installed.end(), [&](const mods::InstalledMod& mod) { return mod.id() == key; });
    };
    if (m.has_detail) {
        const mods::CatalogDetail& d = m.detail;
        const ImVec2 fo = ImGui::GetCursorScreenPos();
        ImDrawList* fd = ImGui::GetWindowDrawList();
        // Cabecera azul: nombre, versión, autor, categoría y licencia.
        fd->AddRectFilled(fo, ImVec2(fo.x + width, fo.y + px(83)), IM_COL32(20, 38, 59, 255), px(20));
        ui::icon(fd, "paquete", ImVec2(fo.x + px(36), fo.y + px(41)), px(26), P.info);
        ImGui::PushFont(g_semibold, 20);
        const std::string head = d.item.name + (d.item.version.empty() ? "" : "  ·  " + d.item.version);
        fd->AddText(ImVec2(fo.x + px(66), fo.y + px(13)), P.info, head.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 15.5f);
        const std::string meta = d.item.author + "  ·  " + d.item.category + "  ·  " + (d.license.empty() ? std::string("Licencia no indicada") : "Licencia " + d.license) +
                                 (installed(d.item.id) ? "  ·  Instalado" : "");
        fd->AddText(ImVec2(fo.x + px(66), fo.y + px(46)), P.text, meta.c_str());
        ImGui::PopFont();
        const float rh = 82.0f;
        const size_t n = d.files.size();
        const float card_h = rh * (float)(n * 2 + 2);
        const ImVec2 c0(fo.x, fo.y + px(105));
        card_bg(fd, c0, width, card_h);
        ImVec2 p = c0;
        int first_ok = -1;
        auto line = [&](const char* id, const char* title, const std::string& sub, bool last) {
            const float cy = p.y + px(rh) * 0.5f;
            ImGui::PushFont(g_semibold, 18);
            fd->AddText(ImVec2(p.x + px(32), sub.empty() ? cy - ImGui::GetFontSize() * 0.5f : cy - ImGui::GetFontSize() - px(1)), P.text, title);
            ImGui::PopFont();
            if (!sub.empty()) {
                ImGui::PushFont(g_regular, 15);
                fd->AddText(ImVec2(p.x + px(32), cy + px(3)), P.dim, sub.c_str());
                ImGui::PopFont();
            }
            if (!last) fd->AddLine(ImVec2(p.x + px(20), p.y + px(rh)), ImVec2(p.x + width - px(20), p.y + px(rh)), P.line);
            (void)id;
        };
        for (size_t i = 0; i < n; ++i) {
            const mods::CatalogFile& f = d.files[i];
            ImGui::PushID((int)i);
            ImU32 vc = P.warn;
            const char* vt = i < m.checks.size() ? verdict_text(m.checks[i], vc) : "—";
            const std::string version = d.version_for(f);
            const bool installable = i < m.checks.size() && m.checks[i].verdict != mods::QuickVerdict::Incompatible && m.checks[i].reason.find(".7z") == std::string::npos;
            if (installable && first_ok < 0) first_ok = (int)i;
            line("f", "Archivo", f.name + (version.empty() ? "" : "  ·  " + version) + "  ·  antivirus de GameBanana: " + (f.av_result.empty() ? "?" : f.av_result), false);
            row_value(p, width, rh, human_size(f.size).c_str(), P.dim, false);
            p.y += px(rh);
            std::string why = i < m.checks.size() ? m.checks[i].reason : "";
            if (i < m.checks.size() && m.checks[i].files) why = "Se modificarán " + std::to_string(m.checks[i].files) + " archivo(s) al abrir el juego.";
            line("c", "Compatibilidad", why, false);
            row_pill(p, width, rh, vt, vc == P.warn ? "alerta" : "sesion_activa", vc);
            if (n > 1) {
                ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 190 + 150), p.y + px((rh - 44) / 2)));
                if (app.consent_file != f.id && button("Descargar y revisar", Btn::Secondary, installable && !m.busy, px(190), "Este archivo no se puede instalar en este port.")) app.consent_file = f.id;
            }
            p.y += px(rh);
            ImGui::PopID();
        }
        line("a", "Información del autor", "La ficha no garantiza que el archivo sea seguro o funcione.", false);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 160), p.y + px((rh - 44) / 2)));
        if (button("Abrir página", Btn::Secondary, true, px(160))) SDL_OpenURL(d.item.profile_url.c_str());
        p.y += px(rh);
        line("v", "Verificación", "El launcher revisa el paquete antes y después de descargar.", true);
        row_value(p, width, rh, "Al descargar", P.dim, false);
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(card_h + 14)));
        if (!d.description.empty()) text(g_regular, 14.5f, P.dim, d.description.substr(0, 500).c_str(), width);
        // Confirmación de descarga (pide permiso antes de salir a internet).
        for (const auto& f : d.files) {
            if (app.consent_file != f.id) continue;
            text(g_regular, 15, P.warn, ("¿Descargar «" + f.name + "» (" + human_size(f.size) + ") desde gamebanana.com? Se comprobará y te pediré confirmación antes de instalar.").c_str(), width);
            if (button("Sí, descargar", Btn::Primary, !m.busy, px(170))) { app.mods->download_file(d.item.id, f.id); app.consent_file = 0; }
            ImGui::SameLine();
            if (button("No", Btn::Secondary, true, px(90))) app.consent_file = 0;
        }
        const float fy = page_footer(fo, width, 0);
        float bx = fo.x + width - px(250);
        ImGui::SetCursorScreenPos(ImVec2(bx, fy + px(18)));
        if (button("Descargar y revisar", Btn::Primary, first_ok >= 0 && !m.busy, px(250), "Este archivo no se puede instalar en este port.", "instalar") && first_ok >= 0)
            app.consent_file = d.files[(size_t)first_ok].id;
        ImGui::SetCursorScreenPos(ImVec2(bx - px(10 + 210), fy + px(18)));
        if (button("Volver a la lista", Btn::Secondary, true, px(210))) { app.mods->close_detail(); app.consent_file = 0; }
        ImGui::SetCursorScreenPos(ImVec2(fo.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }
    const ImVec2 eo = ImGui::GetCursorScreenPos();
    ImDrawList* ed = ImGui::GetWindowDrawList();
    {
        // Buscador con lupa y botón principal.
        const float bw = px(150), gap = px(14);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, v4(P.card));
        ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(54), px(15)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(16));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
        ImGui::PushFont(g_regular, 18);
        ImGui::SetNextItemWidth(width - bw - gap);
        const ImVec2 sp = ImGui::GetCursorScreenPos();
        bool go = ImGui::InputTextWithHint("##gbsearch", "Buscar en GameBanana", app.gb_search, sizeof app.gb_search, ImGuiInputTextFlags_EnterReturnsTrue);
        const float sh = ImGui::GetItemRectSize().y;
        ImGui::PopFont();
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
        ui::icon(ed, "buscar", ImVec2(sp.x + px(30), sp.y + sh * 0.5f), px(24), P.dim);
        ImGui::SetCursorScreenPos(ImVec2(sp.x + width - bw, sp.y + (sh - px(44)) * 0.5f));
        if (button("Buscar", Btn::Primary, !m.busy, bw, nullptr, "buscar") || go) app.mods->browse(1, app.gb_search);
        ImGui::SetCursorScreenPos(ImVec2(eo.x, sp.y + sh + px(22)));
    }
    if (!m.catalog_error.empty()) {
        text(g_regular, 14.5f, P.bad, m.catalog_error.c_str(), width);
        if (button("Reintentar", Btn::Secondary, !m.busy, px(150))) app.mods->browse(m.page, m.search);
    }
    if (m.catalog.from_cache) text(g_regular, 13.5f, P.faint, "Mostrando datos guardados (sin conexión o consultados hace poco).", width);
    {
        const ImVec2 hp = ImGui::GetCursorScreenPos();
        ImGui::PushFont(g_semibold, 25);
        const std::string head = "Mods para " + (app.mods_game >= 0 && app.mods_game < (int)app.games.size() ? app.games[app.mods_game]->manifest.display_name : app.games[app.selected]->manifest.display_name);
        ed->AddText(hp, P.text, head.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_semibold, 17);
        const char* link = "Abrir GameBanana";
        const ImVec2 ts = ImGui::CalcTextSize(link);
        ImGui::SetCursorScreenPos(ImVec2(hp.x + width - ts.x, hp.y));
        if (ImGui::InvisibleButton("##gb-open", ImVec2(ts.x, px(30)))) {
            static const std::map<std::string, std::string> pages = {{"wiiparty", "https://gamebanana.com/games/6370"}, {"mp9", "https://gamebanana.com/games/6248"}};
            auto it = pages.find(m.game_id);
            if (it != pages.end()) SDL_OpenURL(it->second.c_str());
        }
        ed->AddText(ImVec2(hp.x + width - ts.x, hp.y + px(4)), ImGui::IsItemHovered() ? P.accent_hover : P.accent, link);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(hp.x, hp.y + px(46)));
    }
    for (const auto& it : m.catalog.items) {
        ImGui::PushID((int)it.id);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float rh = 84.0f;
        const bool have = installed(it.id);
        if (ImGui::InvisibleButton("##it", ImVec2(width, px(rh)))) app.mods->open_detail(it.id);
        const bool hot = ImGui::IsItemHovered();
        ed->AddRectFilled(p, ImVec2(p.x + width, p.y + px(rh)), hot ? P.card_hover : P.card, px(18));
        ed->AddRect(p, ImVec2(p.x + width, p.y + px(rh)), P.line, px(18));
        const float cy = p.y + px(rh) * 0.5f;
        ed->AddRectFilled(ImVec2(p.x + px(16), cy - px(26)), ImVec2(p.x + px(68), cy + px(26)), P.tile, px(13));
        ui::icon(ed, "paquete", ImVec2(p.x + px(42), cy), px(28), have ? P.accent : P.info);
        ImGui::PushFont(g_semibold, 20);
        ed->AddText(ImVec2(p.x + px(86), cy - px(25)), P.text, it.name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 15);
        ed->AddText(ImVec2(p.x + px(86), cy + px(3)), P.dim, (it.category + "  ·  " + it.author).c_str());
        const char* act = have ? "Instalado" : "Ver ficha";
        ImGui::PushFont(g_semibold, 17);
        const ImVec2 ts = ImGui::CalcTextSize(act);
        ed->AddText(ImVec2(p.x + width - px(56) - ts.x, cy - ts.y * 0.5f), have ? P.accent : P.text, act);
        ImGui::PopFont();
        ImGui::PopFont();
        ui::icon(ed, "derecha", ImVec2(p.x + width - px(30), cy), px(20), P.dim);
        ImGui::PopID();
        ImGui::Dummy(ImVec2(0, px(2)));
    }
    if (m.catalog.items.empty() && m.catalog_loaded && m.catalog_error.empty()) text(g_regular, 15.5f, P.dim, "Sin resultados.", width);
    {
        const float fy = page_footer(eo, width, 0);
        const std::string info = "Página " + std::to_string(m.page) + "  ·  " + std::to_string(m.catalog.total) + " resultados";
        ImGui::PushFont(g_regular, 17);
        ed->AddText(ImVec2(eo.x, fy + px(40)), P.dim, info.c_str());
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(eo.x + width - px(170), fy + px(18)));
        if (button("Siguiente", Btn::Primary, !m.catalog.complete && (int64_t)m.page * 20 < m.catalog.total && !m.busy, px(170), nullptr, "ir")) app.mods->browse(m.page + 1, m.search);
        ImGui::SetCursorScreenPos(ImVec2(eo.x + width - px(170 + 10 + 140), fy + px(18)));
        if (button("Anterior", Btn::Secondary, m.page > 1 && !m.busy, px(140))) app.mods->browse(m.page - 1, m.search);
        ImGui::SetCursorScreenPos(ImVec2(eo.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
    }
}

void mods_updates_tab(App& app, const ModsSnapshot& m, float x0, float width) {
    if (m.has_detail) {   // «Ver y actualizar» abre la ficha aquí mismo
        mods_explore_tab(app, m, x0, width);
        return;
    }
    ImDrawList* ud = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ud->AddRectFilled(o, ImVec2(o.x + width, o.y + px(83)), IM_COL32(20, 38, 59, 255), px(20));
    ui::icon(ud, "renovar", ImVec2(o.x + px(36), o.y + px(41)), px(26), P.info);
    ImGui::PushFont(g_semibold, 18.5f);
    ud->AddText(ImVec2(o.x + px(66), o.y + px(15)), P.info, "Buscar versiones nuevas");
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 15.5f);
    ud->AddText(ImVec2(o.x + px(66), o.y + px(44)), P.text, "Solo se comprueban los mods de GameBanana cuando lo solicitas. La versión anterior sigue instalada.");
    ImGui::PopFont();
    const ImVec2 c0(o.x, o.y + px(105));
    const float rh = 82.0f;
    const size_t rows = m.updates_checked ? m.updates.size() : 0;
    if (rows) {
        card_bg(ud, c0, width, rh * (float)rows);
        ImVec2 p = c0;
        for (size_t i = 0; i < rows; ++i) {
            const auto& u = m.updates[i];
            ImGui::PushID(u.key.c_str());
            list_row("##u", p, width, rh, u.available ? "paquete" : "sesion_activa", u.available ? P.info : IM_COL32(176, 140, 255, 255), u.name.c_str(),
                     ("Versión " + u.installed_version + (u.available && !u.note.empty() ? "  ·  " + u.note : std::string())).c_str(), i + 1 == rows);
            if (u.available) {
                ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 190), p.y + px((rh - 44) / 2)));
                if (button("Ver y actualizar", Btn::Secondary, !m.busy, px(190))) app.mods->open_detail(u.mod_id, u.key);
            } else if (u.note.empty() || u.note.find("día") != std::string::npos) {
                row_pill(p, width, rh, "Al día", "sesion_activa", P.accent);
            } else {
                row_value(p, width, rh, u.note.c_str(), P.dim, false);
            }
            ImGui::PopID();
            p.y += px(rh);
        }
        ImGui::SetCursorScreenPos(ImVec2(o.x, c0.y + px(rh * (float)rows + 12)));
    } else if (m.updates_checked) {
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y));
        text(g_regular, 15.5f, P.dim, "No hay mods de GameBanana instalados (los importados a mano no se actualizan solos).", width);
    }
    const float fy = page_footer(o, width, 0);
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(270), fy + px(18)));
    if (button("Buscar actualizaciones", Btn::Primary, !m.busy, px(270), nullptr, "renovar")) app.mods->check_updates();
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(270 + 10 + 140), fy + px(18)));
    if (button("Volver", Btn::Secondary, true, px(140))) app.mods_tab = 0;
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
    (void)x0;
}

void mods_page(App& app, float width) {
    ModsSnapshot m = app.mods ? app.mods->snapshot() : ModsSnapshot{};
    Game& g = *app.games[app.mods_game >= 0 ? app.mods_game : app.selected];
    bool running = g.running_pid.load() != 0 || g.preparing;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImDrawList* d_mods = dl;
    static const char* mod_titles[] = {"Mods instalados", "Perfiles", "Importar mod", "Explorar mods", "Actualizaciones de mods"};
    const std::string mods_title = m.has_detail && app.mods_tab >= 3 ? "Ficha del mod" : app.mods_tab == 1 ? "Perfiles de mods" : app.mods_tab == 2 ? "Importar mod" : app.mods_tab == 3 ? "Explorar mods" : app.mods_tab == 4 ? "Actualizar mods" : "Mods de " + g.manifest.display_name;
    page_header(app, mods_title.c_str());
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float x0 = ImGui::GetCursorPosX();
    {
        const mods::Effective& e0 = m.effective;
        const std::string sub = !m.ready ? "Preparando los mods…"
                                : e0.vanilla() ? "Sin mods activos  ·  disco original"
                                               : std::to_string(e0.manifest_mods.size()) + " mods activos  ·  " + std::to_string(e0.files.size()) + " archivos modificados";
        if (app.mods_tab <= 1) banner_strip(o, width, m.active.empty() ? "Mods" : m.active.c_str(), sub.c_str(), "banner_night");
        if (app.mods_tab <= 1) ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(116)));
    }
    (void)mod_titles;
    if (m.busy) {
        std::string t = m.busy_text;
        if (m.total) t += "  (" + std::to_string((int)(100.0 * m.done / m.total)) + " %)";
        text(g_regular, 15, P.accent, t.c_str(), width);
        if (button("Cancelar operación", Btn::Secondary, true, px(210), nullptr, "cerrar")) app.mods->cancel();
    }
    if (!m.error.empty() || !m.notice.empty()) {
        text(g_regular, 15, m.error.empty() ? P.accent : P.bad, (m.error.empty() ? m.notice : m.error).c_str(), width);
        if (button("Entendido", Btn::Secondary, true, px(150))) app.mods->clear_messages();
    }
    if (!m.ready) return;
    if (running) text(g_regular, 14.5f, P.warn, "El juego está abierto: los cambios de mods se aplican la próxima vez que lo lances (no hay recarga en caliente).", width);

    if (m.has_preview) {
        mods_preview_card(app, m, width);
        return;
    }
    ImGui::SetCursorPosX(x0);
    if (app.mods_tab == 1) {
    // Perfiles: filas del diseño (perfil activo, nombre nuevo, copiar, borrar).
    const ImVec2 c0 = ImGui::GetCursorScreenPos();
    const float rh = 82.0f;
    const mods::Effective& eff = m.effective;
    const size_t extra = eff.problems.size() + eff.conflicts.size();
    card_bg(d_mods, c0, width, rh * 4);
    auto row_label = [&](int i, const char* title, const char* sub) {
        const ImVec2 p(c0.x, c0.y + px(rh * (float)i));
        const float cy = p.y + px(rh) * 0.5f;
        ImGui::PushFont(g_semibold, 18);
        d_mods->AddText(ImVec2(p.x + px(32), sub ? cy - ImGui::GetFontSize() - px(1) : cy - ImGui::GetFontSize() * 0.5f), P.text, title);
        ImGui::PopFont();
        if (sub) {
            ImGui::PushFont(g_regular, 15);
            d_mods->AddText(ImVec2(p.x + px(32), cy + px(3)), P.dim, sub);
            ImGui::PopFont();
        }
        if (i < 3) d_mods->AddLine(ImVec2(p.x + px(20), p.y + px(rh)), ImVec2(p.x + width - px(20), p.y + px(rh)), P.line);
        return p;
    };
    {
        const ImVec2 p = row_label(0, "Perfil activo", nullptr);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 240), p.y + px((rh - 46) / 2)));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(18), px(13)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(12));
        ImGui::PushFont(g_regular, 17);
        ImGui::SetNextItemWidth(px(240));
        if (ImGui::BeginCombo("##profiles", m.active.c_str())) {
            for (const auto& name : m.profiles)
                if (ImGui::Selectable(name.c_str(), name == m.active) && name != m.active) app.mods->activate_profile(name);
            ImGui::EndCombo();
        }
        ImGui::PopFont();
        ImGui::PopStyleVar(2);
    }
    {
        const ImVec2 p = row_label(1, "Nombre del nuevo perfil", nullptr);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 240), p.y + px((rh - 46) / 2)));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(18), px(13)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(12));
        ImGui::PushFont(g_regular, 17);
        ImGui::SetNextItemWidth(px(240));
        ImGui::InputTextWithHint("##newprofile", "nuevo-perfil", app.new_profile, sizeof app.new_profile);
        ImGui::PopFont();
        ImGui::PopStyleVar(2);
    }
    {
        const ImVec2 p = row_label(2, "Usar los mismos mods", nullptr);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 150), p.y + px((rh - 44) / 2)));
        if (button("Crear copia", Btn::Secondary, app.new_profile[0] && !m.busy, px(150))) {
            app.mods->create_profile(app.new_profile, true);
            app.new_profile[0] = 0;
        }
    }
    {
        const ImVec2 p = row_label(3, "Borrar el perfil actual", "El perfil default se conserva siempre.");
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 170), p.y + px((rh - 44) / 2)));
        if (button("Borrar perfil", Btn::Secondary, m.active != "default" && !m.busy, px(170), "El perfil «default» no se borra.")) app.mods->delete_profile(m.active);
    }
    ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(rh * 4 + 14)));
    std::string summary = eff.vanilla() ? "Sin mods activos: el juego arranca con tu disco original."
                                        : std::to_string(eff.manifest_mods.size()) + " mod(s) activos · " + std::to_string(eff.files.size()) +
                                              " archivo(s) cambiados · huella " + eff.fingerprint.substr(0, 12);
    text(g_regular, 14, eff.vanilla() ? P.dim : P.accent, summary.c_str(), width);
    for (const auto& p : eff.problems) text(g_regular, 14, P.bad, ("Problema: " + p).c_str(), width);
    for (const auto& c : eff.conflicts) text(g_regular, 14, P.warn, ("Conflicto: " + c).c_str(), width);
    (void)extra;
    const float fy = page_footer(o, width, 0);
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), fy + px(18)));
    if (button("Volver", Btn::Primary, true, px(150), nullptr, "volver")) app.mods_tab = 0;
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
    return;
    }

    if (app.mods_tab == 2) {
    // Importar: aviso de arrastrar y filas ZIP / carpeta / otras fuentes.
    const ImVec2 b0 = ImGui::GetCursorScreenPos();
    d_mods->AddRectFilled(b0, ImVec2(b0.x + width, b0.y + px(83)), IM_COL32(20, 38, 59, 255), px(20));
    ui::icon(d_mods, "carpeta", ImVec2(b0.x + px(36), b0.y + px(41)), px(26), P.info);
    ImGui::PushFont(g_semibold, 18.5f);
    d_mods->AddText(ImVec2(b0.x + px(66), b0.y + px(15)), P.info, "Arrastra un ZIP o una carpeta");
    ImGui::PopFont();
    ImGui::PushFont(g_regular, 15.5f);
    d_mods->AddText(ImVec2(b0.x + px(66), b0.y + px(44)), P.text, "Si tienes un archivo .7z o .rar, descomprímelo y elige su carpeta.");
    ImGui::PopFont();
    const ImVec2 c0(b0.x, b0.y + px(105));
    const float rh = 88.0f;
    card_bg(d_mods, c0, width, rh * 3);
    ImVec2 p = c0;
    list_row("##i0", p, width, rh, "paquete", P.info, "Archivo ZIP", "Se revisará antes de instalar.", false);
    ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 130), p.y + px((rh - 44) / 2)));
    if (button("Elegir ZIP", Btn::Secondary, !m.busy, px(130))) {
        static const SDL_DialogFileFilter filters[] = {{"Mods (ZIP)", "zip"}};
        SDL_ShowOpenFileDialog(picked_mod, new ModPick{&app}, g_window, filters, 1, nullptr, false);
    }
    p.y += px(rh);
    list_row("##i1", p, width, rh, "carpeta", IM_COL32(176, 140, 255, 255), "Carpeta descomprimida", "Archivos de disco o Riivolution sin código.", false);
    ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 170), p.y + px((rh - 44) / 2)));
    if (button("Elegir carpeta", Btn::Secondary, !m.busy, px(170))) SDL_ShowOpenFolderDialog(picked_mod, new ModPick{&app}, g_window, nullptr, false);
    p.y += px(rh);
    list_row("##i2", p, width, rh, "externo", P.accent, "Otras fuentes", nullptr, true);
    ImGui::SetCursorScreenPos(ImVec2(p.x + width - px(20 + 210), p.y + px((rh - 44) / 2)));
    if (button("Abrir GameBanana", Btn::Secondary, true, px(210))) {
        static const std::map<std::string, std::string> pages = {{"wiiparty", "https://gamebanana.com/games/6370"}, {"mp9", "https://gamebanana.com/games/6248"}};
        auto it = pages.find(m.game_id);
        if (it != pages.end()) SDL_OpenURL(it->second.c_str());
    }
    const float fy = page_footer(o, width, 0);
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), fy + px(18)));
    if (button("Volver", Btn::Primary, true, px(150), nullptr, "volver")) app.mods_tab = 0;
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
    return;
    }
    if (app.mods_tab == 3) { mods_explore_tab(app, m, x0, width); return; }
    if (app.mods_tab == 4) { mods_updates_tab(app, m, x0, width); return; }
    ImGui::SetCursorPosX(x0);
    {
        const ImVec2 hp = ImGui::GetCursorScreenPos();
        ImGui::PushFont(g_semibold, 25);
        d_mods->AddText(hp, P.text, "Orden de carga");
        ImGui::PopFont();
        ImGui::PushFont(g_semibold, 17);
        const char* sw = "Cambiar perfil";
        const ImVec2 ts = ImGui::CalcTextSize(sw);
        ImGui::SetCursorScreenPos(ImVec2(hp.x + width - ts.x, hp.y));
        if (ImGui::InvisibleButton("##switch-profile", ImVec2(ts.x, px(30)))) app.mods_tab = 1;
        d_mods->AddText(ImVec2(hp.x + width - ts.x, hp.y + px(4)), ImGui::IsItemHovered() ? P.accent_hover : P.accent, sw);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(hp.x, hp.y + px(46)));
    }
    if (m.installed.empty()) text(g_regular, 15.5f, P.dim, "Todavía no hay mods instalados para este juego.", width);
    mods::Profile profile = m.profile;
    bool changed = false;
    // Primero, en orden de carga, los que están en el perfil; luego el resto.
    std::vector<const mods::InstalledMod*> order;
    for (const auto& e : profile.mods)
        for (const auto& im : m.installed)
            if (im.key == e.package) order.push_back(&im);
    for (const auto& im : m.installed)
        if (std::find(order.begin(), order.end(), &im) == order.end()) order.push_back(&im);
    for (size_t i = 0; i < order.size(); ++i) {
        const mods::InstalledMod& im = *order[i];
        ImGui::PushID(im.key.c_str());
        auto entry = std::find_if(profile.mods.begin(), profile.mods.end(), [&](const mods::ProfileEntry& e) { return e.package == im.key; });
        bool in_profile = entry != profile.mods.end();
        // Otra versión del mismo mod en el perfil: esta queda como versión anterior (para volver atrás).
        auto same_id = std::find_if(profile.mods.begin(), profile.mods.end(), [&](const mods::ProfileEntry& e) { return e.id == im.id(); });
        bool enabled = in_profile && entry->enabled;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float rh = 88.0f;
        const std::string provider = im.json["provider"].str();
        const std::string format = im.json["format"].str();
        const bool has_deps = !im.json["dependencies"].elements().empty();
        // Tarjeta
        ImGui::PushStyleColor(ImGuiCol_ChildBg, v4(P.card));
        ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(18));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::BeginChild("##modcard", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
        ImDrawList* cd = ImGui::GetWindowDrawList();
        const ImVec2 c0 = ImGui::GetWindowPos();
        const float cy = c0.y + px(rh) * 0.5f;
        cd->AddRectFilled(ImVec2(c0.x + px(20), cy - px(30)), ImVec2(c0.x + px(80), cy + px(30)), IM_COL32(36 + (int)(i * 17) % 40, 48, 78, 255), px(14));
        ui::icon(cd, "paquete", ImVec2(c0.x + px(50), cy), px(30), in_profile ? P.accent : P.dim);
        ImGui::PushFont(g_semibold, 20);
        cd->AddText(ImVec2(c0.x + px(96), cy - px(26)), in_profile ? P.text : P.dim, im.name().c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 15.5f);
        const std::string meta = im.version() + "  ·  " + (format == "riivolution" ? "Riivolution" : format == "files" ? "Archivos del disco" : format) +
                                 (in_profile ? "" : same_id != profile.mods.end() ? "  ·  otra versión activa" : "");
        cd->AddText(ImVec2(c0.x + px(96), cy + px(2)), P.dim, meta.c_str());
        const std::string prov = provider == "gamebanana" ? "GameBanana" : provider == "local" ? "Carpeta local" : provider;
        cd->AddText(ImVec2(c0.x + width * 0.5f - px(40), cy - ImGui::GetFontSize() * 0.5f), P.dim, prov.c_str());
        ImGui::PopFont();
        // Interruptor
        if (toggle_switch("##on", ImVec2(c0.x + width - px(300), cy - px(13)), &enabled, !m.busy)) {
            if (in_profile) entry->enabled = enabled;
            else if (same_id != profile.mods.end()) { same_id->package = im.key; same_id->enabled = true; }
            else profile.mods.push_back({im.id(), im.key, true, {}});
            changed = true;
        }
        // Subir / bajar / más
        auto icon_btn = [&](const char* id, float x, const char* icon, bool on) {
            ImGui::SetCursorScreenPos(ImVec2(c0.x + width - px(x), cy - px(20)));
            ImGui::BeginDisabled(!on);
            const bool hit = ImGui::InvisibleButton(id, ImVec2(px(40), px(40)));
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered() && on) cd->AddRectFilled(ImVec2(c0.x + width - px(x), cy - px(20)), ImVec2(c0.x + width - px(x - 40), cy + px(20)), IM_COL32(255, 255, 255, 12), px(12));
            ui::icon(cd, icon, ImVec2(c0.x + width - px(x - 20), cy), px(22), on ? P.text : P.faint);
            return hit && on;
        };
        const size_t pos = in_profile ? (size_t)(entry - profile.mods.begin()) : 0;
        if (icon_btn("##up", 210, "arriba", in_profile && pos > 0 && !m.busy)) { std::swap(profile.mods[pos], profile.mods[pos - 1]); changed = true; }
        if (icon_btn("##down", 166, "abajo", in_profile && pos + 1 < profile.mods.size() && !m.busy)) { std::swap(profile.mods[pos], profile.mods[pos + 1]); changed = true; }
        if (icon_btn("##more", 70, "mas_acciones", !m.busy)) ImGui::OpenPopup("##modmenu");
        if (ImGui::BeginPopup("##modmenu")) {
            if (in_profile && ImGui::MenuItem("Quitar del perfil")) { profile.mods.erase(entry); changed = true; }
            if (ImGui::MenuItem("Desinstalar")) app.confirm_uninstall = im.key;
            ImGui::EndPopup();
        }
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(rh)));
        ImGui::Dummy(ImVec2(width, 0));
        if (has_deps || app.confirm_uninstall == im.key || (in_profile && !changed && !im.json["options"].elements().empty())) {
            ImGui::SetCursorScreenPos(ImVec2(c0.x + px(96), c0.y + px(rh) - px(4)));
            for (const auto& dep : im.json["dependencies"].elements()) {
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 0);
                text(g_regular, 14, P.dim, ("Requiere " + dep["id"].str() + " " + dep["version"].str()).c_str());
                ImGui::SetCursorScreenPos(ImVec2(c0.x + px(96), ImGui::GetCursorScreenPos().y));
            }
            if (app.confirm_uninstall == im.key) {
                text(g_regular, 14, P.warn, "¿Desinstalar? Se borra el paquete (tu disco y partidas no se tocan).");
                ImGui::SetCursorScreenPos(ImVec2(c0.x + px(96), ImGui::GetCursorScreenPos().y));
                if (button("Sí, desinstalar", Btn::Secondary, !m.busy, px(170))) { app.mods->uninstall(im.key); app.confirm_uninstall.clear(); }
                ImGui::SameLine();
                if (button("No", Btn::Ghost, true, px(80))) app.confirm_uninstall.clear();
            }
            // Opciones de Riivolution: cuentan para la compatibilidad online.
            if (in_profile && !changed) {
                for (const auto& opt : im.json["options"].elements()) {
                    std::string id = opt["id"].str();
                    int pick = (int)opt["default"].num(0);
                    auto it = entry->choices.find(id);
                    if (it != entry->choices.end()) pick = it->second;
                    std::string current = pick > 0 && pick <= (int)opt["choices"].size() ? opt["choices"][(size_t)pick - 1]["name"].str() : "Desactivada";
                    ImGui::SetCursorScreenPos(ImVec2(c0.x + px(96), ImGui::GetCursorScreenPos().y));
                    ImGui::SetNextItemWidth(px(260));
                    if (ImGui::BeginCombo((opt["name"].str() + "##" + id).c_str(), current.c_str())) {
                        if (ImGui::Selectable("Desactivada", pick == 0)) { entry->choices[id] = 0; changed = true; }
                        for (size_t c = 0; c < opt["choices"].size(); ++c)
                            if (ImGui::Selectable(opt["choices"][c]["name"].str().c_str(), pick == (int)c + 1)) { entry->choices[id] = (int)c + 1; changed = true; }
                        ImGui::EndCombo();
                    }
                }
            }
            ImGui::Dummy(ImVec2(0, px(12)));
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
        ImGui::Dummy(ImVec2(0, px(6)));
        (void)p;
        ImGui::PopID();
        if (changed) break;   // el perfil ya cambió: se guarda y se redibuja
    }
    if (changed) app.mods->save_profile(profile);
    if (!m.installed.empty()) {
        ImGui::Dummy(ImVec2(0, px(8)));
        const ImVec2 q = ImGui::GetCursorScreenPos();
        ui::icon(d_mods, "ayuda", ImVec2(q.x + px(10), q.y + px(12)), px(20), P.info);
        ImGui::SetCursorScreenPos(ImVec2(q.x + px(32), q.y));
        text(g_regular, 15.5f, P.dim, "Los cambios se aplican al iniciar el juego. El disco original se conserva.", width - px(32));
    }
    {
        const float fy = page_footer(o, width, 0);
        const std::string info = "Perfil " + m.active + (m.base.disc_id.empty() ? std::string() : "  ·  " + m.base.disc_id);
        ImGui::PushFont(g_regular, 15);
        dl->AddText(ImVec2(o.x, fy + px(40)), P.dim, info.c_str());
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(170), fy + px(18)));
        if (button("Importar mod", Btn::Primary, !m.busy, px(170), nullptr, "mas")) app.mods_tab = 2;
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(170 + 10 + 130), fy + px(18)));
        if (button("Explorar", Btn::Secondary, true, px(130))) app.mods_tab = 3;
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
    }
}

// ---------------------------------------------------------------- sala

std::string seat_name(int seat) { return seat < 0 ? "Sin jugador" : "Jugador " + std::to_string(seat + 1); }

// Token de sala = el del adaptador + fingerprint de los mods activos (si hay). El anfitrión, con el protocolo
// de siempre, rechaza en el HELLO a quien no tenga exactamente el mismo conjunto: falla cerrado sin tocar el
// netcode. Con perfil original el token no cambia (compatible con launchers sin mods).
std::string room_token(App& app, const Game& g, const InstallStatus& s) {
    std::string error;
    app.room_fingerprint = active_fingerprint(g, &error);
    if (!error.empty()) {
        app.room_error = "Tu perfil de mods tiene un problema (" + error + "). Revísalo en Mods.";
        return {};
    }
    return mods::mod_compat_token(g.adapter->compat_token(s), app.room_fingerprint);
}

// Anfitrión: publica el manifiesto de su perfil de mods activo en el puerto de la sala + 10 (solo lectura).
void start_manifest_server(App& app, const Game& g, const InstallStatus& status) {
    app.manifest_server.reset();
    if (!app.room || !mods::game_support(g.manifest.game_id)) return;
    if (app.port > 65535 - mods::kManifestPortOffset) {
        app.room_error = "El puerto de sala no deja espacio para publicar el manifiesto de mods.";
        return;
    }
    const auto& id = g.manifest.game_id;
    std::string lobby = std::to_string(std::chrono::system_clock::now().time_since_epoch().count() % 1000000007);
    mods::ModStore store(id, mods::default_mods_root(id), mods::extracted_dir(id, g.root));
    std::string error;
    mods::Profile profile;
    if (!store.open(error) || !store.load_profile(store.active_profile(), profile, error)) {
        app.room_error = "No se pudo publicar el perfil de mods: " + error + ".";
        return;
    }
    const auto manifest = mods::build_session_manifest(store, profile, lobby, profile.epoch, status.revision);
    if (manifest["effective_mod_fingerprint"].str() != app.room_fingerprint) {
        app.room_error = "El perfil de mods cambió al abrir la sala.";
        return;
    }
    auto server = std::make_unique<mods::ManifestServer>();
    bool ok = server->start((uint16_t)(app.port + mods::kManifestPortOffset), [body = manifest.dump()] { return body; }, error);
    if (ok) app.manifest_server = std::move(server);
    else app.room_error = "La sala funciona, pero los demás no podrán comparar mods contigo: " + error + ".";
}

void leave_room(App& app) {
    if (app.room) app.room->leave();
    app.room.reset();
    app.manifest_server.reset();
    app.auto_join_armed = false;
    app.join_preflight = false;
    app.ready_pending = false;
    app.sync_consent = false;
    if (app.room_game >= 0) {
        Game& g = *app.games[app.room_game];
        if (g.running_pid.load() == 0 && !g.preparing) {
            if (app.mods && app.mods_game == app.room_game) {
                if (app.mods->snapshot().busy) app.mods->cancel();
                else end_mod_session(g);
                app.mods->session_end();
            } else end_mod_session(g);
        }
    }
    if (app.mods) app.mods->clear_messages();
}

void open_room(App& app, bool host) {
    if (app.page != Page::Room) {
        const auto account = app.accounts->view();
        app.room_name_from_account = account.signed_in && !account.alias.empty();
        const auto fallback = app.prefs.get("online_name", SDL_getenv("USERNAME") ? SDL_getenv("USERNAME") : "Jugador");
        std::snprintf(app.name, sizeof app.name, "%s", (app.room_name_from_account ? account.alias : fallback).c_str());
    }
    if (app.room || app.join_preflight) leave_room(app);
    Game& g = *app.games[app.selected];
    app.room_error.clear();
    app.join_preflight = false;
    app.ready_pending = false;
    app.room = g.adapter->make_room();
    app.room_game = app.selected;
    app.page = Page::Room;
    if (!app.port) app.port = app.room->default_port();
    if (host) {
        InstallStatus s;
        {
            std::lock_guard<std::mutex> lock(g.mutex);
            s = g.status;
        }
        const auto token = room_token(app, g, s);
        if (token.empty() || !app.room->host((uint16_t)app.port, app.name, token, app.room_error)) app.room.reset();
        app.addresses = local_addresses();
        start_manifest_server(app, g, s);
    }
}

void join_room(App& app, Game& g, const InstallStatus& s) {
    app.room = g.adapter->make_room();
    app.room_error.clear();
    const auto token = room_token(app, g, s);
    if (token.empty() || !app.room->join(app.address, (uint16_t)app.port, app.name, token, app.room_error)) app.room.reset();
}

void open_room_mods(App& app, const Game& game) {
    if (!app.mods) app.mods = std::make_unique<ModsService>([] { wake(); });
    if (app.mods_game != app.room_game) {
        app.mods->open(game.manifest.game_id, game.manifest.display_name, game.root);
        app.mods_game = app.room_game;
    }
}

const char* diff_text(mods::ModDiff d) {
    switch (d) {
        case mods::ModDiff::ExactMatch: return "Igual";
        case mods::ModDiff::Missing: return "Te falta";
        case mods::ModDiff::WrongVersion: return "Otra versión";
        case mods::ModDiff::WrongHash: return "Mismo número de versión, contenido distinto";
        case mods::ModDiff::Disabled: return "Lo tienes desactivado";
        case mods::ModDiff::ExtraActive: return "Lo tienes activo y el anfitrión no";
        case mods::ModDiff::LoadOrder: return "Otro orden de carga";
        case mods::ModDiff::ConfigMismatch: return "Otras opciones";
        case mods::ModDiff::Unsupported: return "No soportado";
        case mods::ModDiff::NoAuthorizedSource: return "Te falta y no hay descarga autorizada";
        case mods::ModDiff::IncompatibleGame: return "Juego o disco distinto";
    }
    return "?";
}

// Tarjeta «Mods de la sala» antes de unirse: compara con el anfitrión, explica cada diferencia y propone
// arreglarla (perfil de sesión, descargas con consentimiento). El anfitrión nunca decide qué se descarga.
void room_mods_card(App& app, Game& g, float x0, float width) {
    if (!mods::game_support(g.manifest.game_id) || !mods::game_support(g.manifest.game_id)->proven) return;
    open_room_mods(app, g);
    ModsSnapshot m = app.mods->snapshot();
    const bool same_room = m.session_address == app.address && m.session_port == app.port;
    ImGui::Dummy(ImVec2(0, px(6)));
    ImGui::SetCursorPosX(x0);
    ImGui::BeginChild("##roommods", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY);
    ImGui::SetCursorPos(ImVec2(px(22), px(18)));
    text(g_semibold, 15, P.text, "Mods de la sala");
    ImGui::SetCursorPosX(px(22));
    text(g_regular, 13, P.dim, "Compara tus mods con los del anfitrión antes de entrar. Solo se comparan listas y huellas: "
                               "el anfitrión no te envía archivos ni puede hacer que descargues nada.", width - px(44));
    ImGui::SetCursorPosX(px(22));
    if (button("Comparar mods", Btn::Secondary, app.address[0] && !m.busy, px(170), "Escribe la dirección del anfitrión.")) {
        app.sync_consent = false;
        app.mods->session_compare(app.address, (uint16_t)app.port);
    }
    ImGui::SameLine();
    ImGui::Checkbox("Unirme automáticamente cuando todo esté listo", &app.auto_join);
    if (m.busy) {
        ImGui::SetCursorPosX(px(22));
        std::string t = m.busy_text;
        if (m.total) t += "  (" + std::to_string((int)(100.0 * m.done / m.total)) + " %)";
        text(g_regular, 13.5f, P.accent, t.c_str(), width - px(44));
        ImGui::SetCursorPosX(px(22));
        if (button("Cancelar", Btn::Ghost, true, px(120))) {
            app.mods->cancel();
            app.auto_join_armed = false;
            app.join_preflight = false;
        }
    }
    if (!m.error.empty() || !m.notice.empty()) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 13.5f, m.error.empty() ? P.ok : P.bad, (m.error.empty() ? m.notice : m.error).c_str(), width - px(44));
    }
    if (same_room && m.session_checked && !m.session_error.empty()) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 13.5f, P.warn, ("No se pudo comparar: " + m.session_error + ". Puedes intentar unirte igualmente: si los mods no coinciden, el anfitrión te rechazará.").c_str(), width - px(44));
    } else if (same_room && m.session_checked) {
        const mods::SessionDiff& d = m.session_diff;
        int extra = d.extra, missing = d.missing, wrong = d.wrong, disabled = d.disabled;
        std::string summary;
        if (!d.game_ok) summary = d.game_problem;
        else if (d.compatible) summary = "Tus mods coinciden con los del anfitrión (" + std::to_string(m.session_manifest.mods.size()) + "). Puedes unirte y ponerte Listo.";
        else summary = "El anfitrión usa " + std::to_string(m.session_manifest.mods.size()) + " mods. Te faltan " + std::to_string(missing) + ", " +
                       std::to_string(wrong) + " son distintos, " + std::to_string(disabled) + " los tienes desactivados y tienes " + std::to_string(extra) +
                       " activos de más.";
        ImGui::SetCursorPosX(px(22));
        text(g_semibold, 14, d.compatible ? P.ok : P.warn, summary.c_str(), width - px(44));
        for (const auto& it : d.items) {
            if (it.state == mods::ModDiff::ExactMatch || it.state == mods::ModDiff::IncompatibleGame) continue;
            ImGui::SetCursorPosX(px(34));
            std::string line = (it.name.empty() ? it.id : it.name) + (it.wanted_version.empty() ? "" : " " + it.wanted_version) + " — " + diff_text(it.state);
            if (!it.local_version.empty() && it.state != mods::ModDiff::ExtraActive) line += " (tienes " + it.local_version + ")";
            if (!it.source.empty() && it.source != "local") line += " · fuente: " + it.source + (it.source_id.empty() ? "" : " " + it.source_id);
            text(g_regular, 13, P.dim, line.c_str(), width - px(56));
            if (!it.detail.empty()) {
                ImGui::SetCursorPosX(px(46));
                text(g_regular, 12, P.faint, it.detail.c_str(), width - px(68));
            }
            const auto& refs = m.session_manifest.mods;
            auto wanted = std::find_if(refs.begin(), refs.end(), [&](const mods::SessionMod& mod) { return mod.id == it.id; });
            if (wanted != refs.end())
                for (const auto& dependency : wanted->dependencies) {
                    ImGui::SetCursorPosX(px(46));
                    text(g_regular, 12, P.faint, ("Requiere " + dependency.id + " " + dependency.version).c_str(), width - px(68));
                }
        }
        bool any_download = std::any_of(d.items.begin(), d.items.end(), [](const mods::DiffItem& it) { return it.downloadable; });
        ImGui::SetCursorPosX(px(22));
        if (d.game_ok && !d.compatible && d.session_ready) {
            if (button("Usar los mods de la sala", Btn::Primary, !m.busy, px(250))) {
                app.mods->session_use();
                app.auto_join_armed = app.auto_join;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Activa un perfil temporal igual al del anfitrión. Tu perfil habitual vuelve al salir.");
        } else if (d.game_ok && !d.compatible && any_download && !m.sync_planned) {
            if (button("Buscar los que faltan", Btn::Primary, !m.busy, px(230))) app.mods->sync_prepare();
        }
        if (m.sync_planned && !m.sync.empty()) {
            uint64_t total = 0;
            int ok = 0;
            for (const auto& s : m.sync) {
                ImGui::SetCursorPosX(px(34));
                std::string line = s.name + ": " + (s.done ? "instalado" : s.ok ? s.file_name + " · " + human_size(s.size) + " · gamebanana.com/mods/" + std::to_string(s.mod_id) : s.reason);
                text(g_regular, 13, s.done ? P.ok : s.ok ? P.text : P.warn, line.c_str(), width - px(56));
                if (s.ok && !s.done) { total += s.size; ok++; }
            }
            if (ok > 0) {
                ImGui::SetCursorPosX(px(22));
                if (!app.sync_consent) {
                    if (button(("Descargar " + std::to_string(ok) + " (" + human_size(total) + ")").c_str(), Btn::Primary, !m.busy, px(260))) app.sync_consent = true;
                } else {
                    text(g_regular, 13, P.warn, ("¿Descargar " + std::to_string(ok) + " mod(s), " + human_size(total) +
                                                 ", desde gamebanana.com? Se comprueban antes de instalar; tu perfil habitual no cambia.").c_str(), width - px(44));
                    ImGui::SetCursorPosX(px(22));
                    if (button("Sí, descargar", Btn::Primary, !m.busy, px(170))) {
                        app.mods->sync_run();
                        app.sync_consent = false;
                        app.auto_join_armed = app.auto_join;
                    }
                    ImGui::SameLine();
                    if (button("No", Btn::Ghost, true, px(70))) app.sync_consent = false;
                }
            }
        }
    }
    if (m.session_active) {
        ImGui::SetCursorPosX(px(22));
        text(g_regular, 12.5f, P.accent, "Estás usando el perfil temporal de una sala.");
        ImGui::SameLine();
        if (button("Volver a mi perfil", Btn::Ghost, !m.busy, px(190))) app.mods->session_end();
    }
    ImGui::Dummy(ImVec2(0, px(12)));
    ImGui::EndChild();
}

// Campo de texto del diseño: etiqueta encima, icono dentro, borde menta al enfocar.
bool design_field(const char* label, const char* id, char* buf, size_t n, const char* icon, float w, const char* hint, bool numeric, int* number) {
    ImGui::PushFont(g_regular, 15.5f);
    ImGui::TextColored(v4(P.dim), "%s", label);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, px(2)));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushStyleColor(ImGuiCol_FrameBg, v4(P.card));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, v4(P.card));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, v4(P.card));
    ImGui::PushStyleColor(ImGuiCol_Border, v4(P.line_strong));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(48), px(14)));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(14));
    ImGui::PushFont(g_regular, 17);
    ImGui::SetNextItemWidth(w);
    bool changed;
    if (numeric) changed = ImGui::InputInt(id, number, 0);
    else changed = ImGui::InputTextWithHint(id, hint ? hint : "", buf, n);
    ImGui::PopFont();
    const bool active = ImGui::IsItemActive();
    const ImVec2 q = ImGui::GetItemRectMax();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
    ImDrawList* d = ImGui::GetWindowDrawList();
    if (active) d->AddRect(p, q, P.accent, px(14), 1.5f);
    ui::icon(d, icon, ImVec2(p.x + px(24), (p.y + q.y) * 0.5f), px(22), P.dim);
    return changed;
}

void room_page(App& app, float width) {
    Game& g = *app.games[app.room_game];
    InstallStatus s;
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        s = g.status;
    }
    ImDrawList* d = ImGui::GetWindowDrawList();
    const RoomMode mode = app.room ? app.room->mode() : RoomMode::Idle;
    const bool idle = mode == RoomMode::Idle;
    const bool support_mods = mods::game_support(g.manifest.game_id) != nullptr;
    const auto* support = mods::game_support(g.manifest.game_id);
    const bool can_compare = support && support->proven;
    const bool mods_busy = can_compare && app.mods && app.mods_game == app.room_game && app.mods->snapshot().busy;
    const bool joining = app.join_preflight || app.auto_join_armed;

    page_header(app, mode == RoomMode::Hosting || mode == RoomMode::Joined ? "Sala de juego" : mode == RoomMode::Joining ? "Unirse a una sala" : "Unirse a una sala");
    const ImVec2 o = ImGui::GetCursorScreenPos();

    // Franja con título y explicación.
    auto strip = [&](const char* title, const char* sub, const char* image) {
        banner_frame(d, o, ImVec2(o.x + width, o.y + px(96)), image, px(20));
        ImGui::PushFont(g_semibold, 30);
        d->AddText(ImVec2(o.x + px(24), o.y + px(16)), P.text, title);
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 16.5f);
        d->AddText(ImVec2(o.x + px(24), o.y + px(58)), IM_COL32(230, 235, 245, 255), sub);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(120)));
    };

    // Pie fijo: texto a la izquierda y acciones a la derecha. Devuelve la posición Y del pie.
    auto footer_y = [&] { return std::max(ImGui::GetCursorScreenPos().y + px(20), o.y + px(520)); };

    if (idle) {
        strip("Entra en una sala", "Pide la dirección y el puerto al anfitrión.", "banner_day");
        ImGui::SetNextItemWidth(width);
        design_field("Tu nombre", "##name", app.name, sizeof app.name, "perfil", width, nullptr);
        if (ImGui::IsItemDeactivatedAfterEdit() && !app.room_name_from_account) app.prefs.set("online_name", app.name);
        ImGui::Dummy(ImVec2(0, px(10)));
        const float port_w = px(238);
        const float addr_w = width - port_w - px(22);
        ImGui::BeginDisabled(app.join_preflight);
        const ImVec2 row = ImGui::GetCursorScreenPos();
        if (design_field("Dirección del anfitrión", "##addr", app.address, sizeof app.address, "red", addr_w, "p. ej. 25.12.34.56")) app.prefs.set("online_address", app.address);
        ImGui::SetCursorScreenPos(ImVec2(row.x + addr_w + px(22), row.y));
        if (design_field("Puerto", "##port", nullptr, 0, "externo", port_w, nullptr, true, &app.port)) {
            app.port = std::clamp(app.port, 1024, 65534);
            app.prefs.set("online_port", std::to_string(app.port));
        }
        ImGui::EndDisabled();
        ImGui::Dummy(ImVec2(0, px(4)));
        const float x0 = ImGui::GetCursorPosX();
        room_mods_card(app, g, x0, width);
        std::string msg = app.room_error;
        if (msg.empty() && !joining && app.room) msg = app.room->status();
        if (!msg.empty() && support_mods && msg.find("versi") != std::string::npos)
            msg += " Si los dos tenéis el mismo juego, puede que vuestros mods sean distintos: pulsa «Comparar mods».";
        if (!msg.empty()) text(g_regular, 14.5f, P.bad, msg.c_str(), width);
        // Pie
        const float fy = footer_y();
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy));
        d->AddLine(ImVec2(o.x, fy), ImVec2(o.x + width, fy), P.line);
        ImGui::PushFont(g_regular, 16);
        d->AddText(ImVec2(o.x, fy + px(40)), P.dim, "Red local o Hamachi");
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150), fy + px(18)));
        if (button(joining ? "Comprobando…" : "Unirse", Btn::Primary, app.address[0] != 0 && !joining, px(150),
                   joining ? "Esperando la comprobación de los mods." : "Escribe la dirección del anfitrión.", "iniciar_sesion")) {
            if (!can_compare) {
                join_room(app, g, s);
            } else {
                open_room_mods(app, g);
                app.room_error.clear();
                app.join_preflight = true;
                app.sync_consent = false;
                app.mods->session_compare(app.address, static_cast<uint16_t>(app.port));
            }
        }
        ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(150 + 10 + 150), fy + px(18)));
        if (button("Crear sala", Btn::Secondary, !mods_busy && !joining, px(150), nullptr, "mas")) open_room(app, true);
        ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
        ImGui::Dummy(ImVec2(width, px(4)));
        return;
    }
    if (mode == RoomMode::Joining) {
        strip("Conectando…", "Esperando al anfitrión.", "banner_day");
        const auto status = app.room->status();
        text(g_regular, 16, P.dim, status.empty() ? "Conectando con el anfitrión…" : status.c_str());
        ImGui::Dummy(ImVec2(0, px(10)));
        if (button("Cancelar", Btn::Secondary, true, px(150), nullptr, "cerrar")) leave_room(app);
        return;
    }

    // ---------------------------------------------------------------- sala abierta (anfitrión o invitado)
    RoomSession& room = *app.room;
    const bool hosting = mode == RoomMode::Hosting;
    std::vector<RoomMember> members = room.members();
    const RoomMember* me = nullptr;
    for (const RoomMember& mm : members)
        if (mm.id == room.self()) me = &mm;
    {
        const bool vanilla = app.room_fingerprint.empty() || app.room_fingerprint == mods::kVanilla;
        std::string sub = hosting ? "Comparte los datos de conexión con tu grupo." : "Elige tu puesto y marca Listo cuando quieras empezar.";
        banner_frame(d, o, ImVec2(o.x + width, o.y + px(96)), "banner_sunset", px(20));
        ImGui::PushFont(g_semibold, 30);
        d->AddText(ImVec2(o.x + px(24), o.y + px(16)), P.text, g.manifest.display_name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 16.5f);
        d->AddText(ImVec2(o.x + px(24), o.y + px(58)), IM_COL32(230, 235, 245, 255), sub.c_str());
        ImGui::PopFont();
        (void)vanilla;
        ImGui::SetCursorScreenPos(ImVec2(o.x, o.y + px(120)));
    }
    // Jugadores
    int taken_count = 0;
    for (const RoomMember& mm : members)
        if (mm.seat >= 0) ++taken_count;
    const std::string count = std::to_string(taken_count) + " de " + std::to_string(room.seats()) + " puestos";
    section_title("Jugadores", width, count.c_str(), P.accent);
    {
        const int seats = room.seats();
        const float gap = px(14);
        const float cw = (width - gap * (float)(seats - 1)) / (float)std::max(1, seats);
        const ImVec2 q = ImGui::GetCursorScreenPos();
        for (int seat = 0; seat < seats; ++seat) {
            const RoomMember* who = nullptr;
            for (const RoomMember& mm : members)
                if (mm.seat == seat) who = &mm;
            const bool mine = who && me && who->id == me->id;
            const ImVec2 a(q.x + (cw + gap) * (float)seat, q.y);
            const ImVec2 b(a.x + cw, a.y + px(92));
            ImGui::SetCursorScreenPos(a);
            ImGui::PushID(seat);
            const bool can_pick = !who && me;
            ImGui::BeginDisabled(!can_pick);
            const bool clicked = ImGui::InvisibleButton("##seat", ImVec2(cw, px(92)));
            const bool hov = ImGui::IsItemHovered();
            ImGui::EndDisabled();
            ImGui::PopID();
            if (clicked && can_pick) room.choose_seat(seat);
            d->AddRectFilled(a, b, mine ? P.accent_soft : P.card, px(16));
            d->AddRect(a, b, mine ? P.accent : (hov && can_pick ? P.line_strong : P.line), px(16));
            const float cx = (a.x + b.x) * 0.5f;
            ImGui::PushFont(g_regular, 12.5f);
            std::string cap = seat_name(seat);
            const ImVec2 cs = ImGui::CalcTextSize(cap.c_str());
            d->AddText(ImVec2(cx - cs.x / 2, a.y + px(8)), mine ? P.accent : P.dim, cap.c_str());
            ImGui::PopFont();
            const ImVec2 av(cx, a.y + px(40));
            if (who) {
                d->AddCircleFilled(av, px(15), mine ? P.accent : P.tile);
                ImGui::PushFont(g_semibold, 15);
                const std::string ini = who->name.empty() ? "?" : std::string(1, (char)std::toupper((unsigned char)who->name[0]));
                const ImVec2 ts = ImGui::CalcTextSize(ini.c_str());
                d->AddText(ImVec2(av.x - ts.x / 2, av.y - ts.y / 2), mine ? P.accent_ink : P.text, ini.c_str());
                ImGui::PopFont();
                ImGui::PushFont(g_semibold, 14.5f);
                const std::string nm = who->name + (mine ? "  ·  Tú" : "");
                const ImVec2 ns = ImGui::CalcTextSize(nm.c_str());
                d->AddText(ImVec2(cx - std::min(ns.x, cw - px(10)) / 2, a.y + px(60)), P.text, nm.c_str());
                ImGui::PopFont();
                const bool ok = who->id == 0 || who->ready;
                const char* st = who->id == 0 ? "Anfitrión" : ok ? "Listo" : "No listo";
                ImGui::PushFont(g_regular, 12.5f);
                const ImVec2 ss = ImGui::CalcTextSize(st);
                const float sx = cx - (ss.x + px(18)) / 2;
                ui::icon(d, who->id == 0 ? "medalla" : "sesion_activa", ImVec2(sx + px(7), a.y + px(80)), px(14), ok ? P.accent : P.faint);
                d->AddText(ImVec2(sx + px(18), a.y + px(80) - ss.y / 2), ok ? P.accent : P.faint, st);
                ImGui::PopFont();
            } else {
                d->AddCircleFilled(av, px(15), IM_COL32(26, 33, 48, 255));
                d->AddCircle(av, px(15), P.line_strong, 0, 1.2f);
                ui::icon(d, "mas", av, px(16), P.dim);
                ImGui::PushFont(g_semibold, 14.5f);
                const ImVec2 ns = ImGui::CalcTextSize("Puesto libre");
                d->AddText(ImVec2(cx - ns.x / 2, a.y + px(60)), P.text, "Puesto libre");
                ImGui::PopFont();
                if (me) {
                    ImGui::PushFont(g_regular, 12.5f);
                    const ImVec2 ss = ImGui::CalcTextSize("Elegir puesto");
                    d->AddText(ImVec2(cx - ss.x / 2, a.y + px(74)), P.faint, "Elegir puesto");
                    ImGui::PopFont();
                }
            }
        }
        ImGui::SetCursorScreenPos(ImVec2(q.x, q.y + px(92 + 18)));
    }
    // Dirección del anfitrión y red.
    if (hosting) {
        const ImVec2 c0 = ImGui::GetCursorScreenPos();
        auto options = room.start_options();
        const float ch = options.empty() ? 76.0f : 140.0f;
        d->AddRectFilled(c0, ImVec2(c0.x + width, c0.y + px(ch)), P.card, px(18));
        d->AddRect(c0, ImVec2(c0.x + width, c0.y + px(ch)), P.line, px(18));
        const ImVec2 t0(c0.x + px(16), c0.y + px(20));
        d->AddRectFilled(t0, ImVec2(t0.x + px(36), t0.y + px(36)), P.tile, px(10));
        ui::icon(d, "red", ImVec2(t0.x + px(18), t0.y + px(18)), px(20), P.info);
        ImGui::PushFont(g_semibold, 16.5f);
        d->AddText(ImVec2(c0.x + px(64), c0.y + px(17)), P.text, "Dirección del anfitrión");
        ImGui::PopFont();
        std::string note = "El juego usa también el puerto " + std::to_string(app.port + (g.manifest.game_id == "mp9" ? 1 : 0)) + ".";
        ImGui::PushFont(g_regular, 14);
        d->AddText(ImVec2(c0.x + px(64), c0.y + px(40)), P.dim, note.c_str());
        std::string line;
        for (size_t i = 0; i < app.addresses.size(); ++i) line += (i ? ", " : "") + app.addresses[i] + (app.addresses[i].rfind("25.", 0) == 0 ? " (Hamachi)" : "");
        line += "   ·   " + std::to_string(app.port);
        const ImVec2 ls = ImGui::CalcTextSize(line.c_str());
        ImGui::PopFont();
        ImGui::PushFont(g_regular, 16);
        const ImVec2 ls2 = ImGui::CalcTextSize(line.c_str());
        d->AddText(ImVec2(c0.x + width - px(20) - ls2.x, c0.y + px(26)), P.text, line.c_str());
        ImGui::PopFont();
        (void)ls;
        if (!options.empty()) {
            d->AddLine(ImVec2(c0.x + px(16), c0.y + px(76)), ImVec2(c0.x + width - px(16), c0.y + px(76)), P.line);
            const ImVec2 t1(c0.x + px(16), c0.y + px(88));
            d->AddRectFilled(t1, ImVec2(t1.x + px(36), t1.y + px(36)), P.tile, px(10));
            ui::icon(d, "wifi", ImVec2(t1.x + px(18), t1.y + px(18)), px(20), P.info);
            ImGui::PushFont(g_semibold, 16.5f);
            d->AddText(ImVec2(c0.x + px(64), c0.y + px(97)), P.text, "Red");
            ImGui::PopFont();
            ImGui::SetCursorScreenPos(ImVec2(c0.x + width - px(16 + 240), c0.y + px(88)));
            ImGui::SetNextItemWidth(px(240));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, v4(P.card));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(14), px(8)));
            if (ImGui::BeginCombo("##red", options[std::clamp(app.start_option, 0, (int)options.size() - 1)].c_str())) {
                for (int i = 0; i < (int)options.size(); ++i)
                    if (ImGui::Selectable(options[i].c_str(), i == app.start_option)) {
                        app.start_option = i;
                        app.prefs.set("online_stability", std::to_string(i));
                    }
                ImGui::EndCombo();
            }
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
        }
        ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + px(ch + 8)));
        ImGui::Dummy(ImVec2(width, 2));
    }
    // Miembros sin puesto elegido.
    for (const RoomMember& mm : members) {
        if (mm.seat >= 0) continue;
        std::string line = mm.name + (mm.id == 0 ? "  (anfitrión)" : "") + (mm.id == room.self() ? "  · tú" : "") + "  ·  sin jugador";
        text(g_regular, 14, P.dim, line.c_str());
    }
    if (members.empty()) text(g_regular, 14, P.dim, "Esperando a la sala…");
    // Mensajes
    std::string st = room.status();
    if (app.ready_pending) st = "Verificando los mods de la partida…";
    else if (!app.room_error.empty()) st = app.room_error;
    // Pie
    const float fy = footer_y();
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy));
    d->AddLine(ImVec2(o.x, fy), ImVec2(o.x + width, fy), P.line);
    ImGui::PushFont(g_regular, 15);
    const float btn_total = px(hosting ? 190 + 10 + 150 : 190 + 10 + 160);
    const ImVec2 sz = ImGui::CalcTextSize(st.c_str(), nullptr, false, width - btn_total - px(24));
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(20)));
    text(g_regular, 15, !app.room_error.empty() && !app.ready_pending ? P.warn : P.dim, st.c_str(), width - btn_total - px(24));
    (void)sz;
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - btn_total, fy + px(18)));
    if (button("Salir de la sala", Btn::Secondary, true, px(190))) leave_room(app);
    ImGui::SetCursorScreenPos(ImVec2(o.x + width - px(hosting ? 150 : 160), fy + px(18)));
    if (hosting) {
        if (button("Empezar", Btn::Primary, me && room.can_start() && !app.ready_pending, px(150), "Cada jugador necesita su propio puesto y estar listo.", "jugar")) {
            if (support_mods) {
                open_room_mods(app, g);
                app.ready_pending = true;
                app.mods->verify_ready(app.room_fingerprint);
            } else room.start(app.start_option);
        }
    } else if (me) {
        if (button(me->ready ? "No estoy listo" : "Listo", me->ready ? Btn::Secondary : Btn::Primary, me->seat >= 0 && !app.ready_pending, px(160), "Elige antes un jugador.")) {
            if (!me->ready && support_mods) {
                open_room_mods(app, g);
                app.ready_pending = true;
                app.mods->verify_ready(app.room_fingerprint);
            } else room.set_ready(!me->ready);
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(o.x, fy + px(84)));
    ImGui::Dummy(ImVec2(width, px(4)));
}

}  // namespace

// ---------------------------------------------------------------- arranque

#ifdef WL_EMBED_GEN5
// Runtime Gen5 Recomp enlazado como biblioteca estática (gen5-recomp, src/cli). Ver ARQUITECTURA_ERRONKA_PORTS.md.
extern "C" int gen5_main(int argc, const char* const* argv, int self_argc, const char* const* self_argv);
#endif

int main(int argc, char** argv) {
    auto t_start = Clock::now();
#ifdef WL_EMBED_GEN5
    // Modo runtime: el juego corre en un proceso aparte de este mismo ejecutable. Si se cuelga o se cierra con
    // error, el launcher sigue abierto. Nada de SDL ni de la interfaz en este proceso.
    if (argc > 2 && !std::strcmp(argv[1], "--runtime") && !std::strcmp(argv[2], "gen5")) {
        const char* self[] = {"--runtime", "gen5"};
        return gen5_main(argc - 3, argv + 3, 2, self);
    }
#endif
    std::string manifests = WL_MANIFEST_DIR;
    std::string screenshot;
    int select = -1;
    bool host_now = false, mods_now = false;
    std::string post_update_journal, update_failed;
    bool auto_update = false, open_settings = false, open_account = false, open_pokemon = false;
    const char* pokemon_preview = nullptr;
    // Modo aplicador: esta copia del exe sustituye los archivos del launcher y no abre ventana.
    if (argc > 1 && !std::strcmp(argv[1], "--apply-update")) {
        upd::ApplyArgs a;
        for (int i = 1; i + 1 < argc; i += 2) {
            std::string k = argv[i], v = argv[i + 1];
            if (k == "--apply-update") a.staging = fs::u8path(v);
            else if (k == "--target") a.target = fs::u8path(v);
            else if (k == "--journal") a.journal = fs::u8path(v);
            else if (k == "--wait-pid") a.wait_pid = std::strtoul(v.c_str(), nullptr, 10);
            else if (k == "--exe") a.exe = v;
        }
        if (upd::testing_build())
            if (const char* t = SDL_getenv("WL_UPDATER_HEALTH_MS")) a.health_timeout_ms = std::atoi(t);
        if (a.staging.empty() || a.target.empty() || a.journal.empty()) return 2;
        return upd::run_apply(a);
    }
    // Transición desde WiiLauncher: con el nombre antiguo, este binario solo hace de puente hacia erronka-ports.exe.
    if (_wcsicmp(upd::self_executable().filename().wstring().c_str(), L"wii-launcher.exe") == 0) {
        std::vector<std::wstring> forward;
        fs::path journal;
        for (int i = 1; i < argc; ++i) {
            forward.push_back(fs::u8path(argv[i]).wstring());
            if (!std::strcmp(argv[i], "--post-update") && i + 1 < argc) journal = fs::u8path(argv[i + 1]);
        }
        const int bridged = upd::run_legacy_bridge(forward, journal, !journal.empty());
        if (bridged >= 0) return bridged;  // < 0: no se pudo colocar erronka-ports.exe; sigue con el nombre antiguo
    }
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--post-update") && i + 1 < argc) post_update_journal = argv[++i];
        else if (!std::strcmp(argv[i], "--update-failed") && i + 1 < argc) update_failed = argv[++i];
        else if (!std::strcmp(argv[i], "--auto-update") && upd::testing_build()) auto_update = true;  // pruebas automáticas
        else if (!std::strcmp(argv[i], "--manifests") && i + 1 < argc) manifests = argv[++i];
        else if (!std::strcmp(argv[i], "--screenshot") && i + 1 < argc) screenshot = argv[++i];
        else if (!std::strcmp(argv[i], "--select") && i + 1 < argc) select = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--host")) host_now = true;
        else if (!std::strcmp(argv[i], "--mods")) mods_now = true;  // abre la página de Mods del juego elegido (pruebas y capturas)
        else if (!std::strcmp(argv[i], "--launcher-settings")) open_settings = true;  // abre Ajustes del launcher (pruebas y capturas)  // abre la sala del juego elegido (pruebas)
        else if (!std::strcmp(argv[i], "--account")) open_account = true;
        else if (!std::strcmp(argv[i], "--pokemon")) open_pokemon = true;
#ifdef WL_POKEMON_DEV
        else if (!std::strcmp(argv[i], "--pokemon-preview") && i + 1 < argc) {
            pokemon_preview = argv[++i];
            open_pokemon = true;
        }
#endif
    }
    // Junto al exe hay una carpeta manifests/ en la versión instalable; en desarrollo se usa la del repo.
    if (const char* base = SDL_GetBasePath()) {
        g_base = fs::u8path(base);
        fs::path local = fs::u8path(base) / "manifests";
        std::error_code e;
        if (fs::is_directory(local, e)) manifests = local.u8string();
    }
    // Una actualización que se cortó (apagón, cierre forzado): se deshace antes de abrir nada y se reabre la versión restaurada.
    if (post_update_journal.empty() && update_failed.empty()) {
        std::string recovered = upd::recover_interrupted_update();
        if (!recovered.empty() && !g_base.empty()) {
            LaunchSpec again;
            again.executable = upd::self_executable();
            again.working_dir = g_base;
            again.args = {"--update-failed", "recuperado"};
            if (spawn(again).ok) return 0;
        }
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (scale <= 0) scale = 1;
    if (const char* forced = SDL_getenv("WL_SCALE")) scale = (float)std::atof(forced);  // pruebas de escalado
    int logical_width = 1120, logical_height = 700;
#ifdef WL_POKEMON_DEV
    if (pokemon_preview && SDL_getenv("WL_POKEMON_QA_MIN_WINDOW")) {
        logical_width = 900;
        logical_height = 580;
    }
#endif
    SDL_Window* window = SDL_CreateWindow(upd::kAppName, (int)(logical_width * scale), (int)(logical_height * scale),
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!window || !renderer) {
        std::fprintf(stderr, "ventana: %s\n", SDL_GetError());
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);
    g_window = window;
    SDL_SetWindowMinimumSize(window, (int)(900 * scale), (int)(580 * scale));
    g_wake_event = SDL_RegisterEvents(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    {
        fs::path fonts = fs::u8path(SDL_GetBasePath() ? SDL_GetBasePath() : "") / "fonts";
        std::error_code e;
        if (fs::exists(fonts / "Inter-Regular.ttf", e)) {
            g_regular = io.Fonts->AddFontFromFileTTF((fonts / "Inter-Regular.ttf").u8string().c_str(), 15.0f);
            g_semibold = io.Fonts->AddFontFromFileTTF((fonts / "Inter-SemiBold.ttf").u8string().c_str(), 15.0f);
        }
        if (!g_regular) g_regular = io.Fonts->AddFontDefault();
        if (!g_semibold) g_semibold = g_regular;
    }
    g_scale = scale;
    apply_style(scale);
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);
    ui::init(renderer);

    App app;
    g_app = &app;
    app.prefs.load();
    Catalog catalog = load_catalog(manifests);
    app.catalog_errors = catalog.errors;
    for (auto& e : catalog.games) {
        auto g = std::make_unique<Game>();
        g->manifest = e.manifest;
        g->adapter = make_adapter(e.manifest);
        g->root = install_root(e.manifest);
        app.games.push_back(std::move(g));
    }
    // Orden: jugables, en desarrollo, previstos.
    std::stable_sort(app.games.begin(), app.games.end(), [](const auto& a, const auto& b) { return (int)a->manifest.status < (int)b->manifest.status; });
    std::string last = app.prefs.get("selected");
    for (size_t i = 0; i < app.games.size(); ++i)
        if (app.games[i]->manifest.game_id == last) app.selected = (int)i;
    if (select >= 0 && select < (int)app.games.size()) app.selected = select;
    std::snprintf(app.name, sizeof app.name, "%s", app.prefs.get("online_name", SDL_getenv("USERNAME") ? SDL_getenv("USERNAME") : "Jugador").c_str());
    std::snprintf(app.address, sizeof app.address, "%s", app.prefs.get("online_address").c_str());
    app.port = std::atoi(app.prefs.get("online_port", "47630").c_str());
    app.start_option = std::atoi(app.prefs.get("online_stability", "1").c_str());
    for (auto& g : app.games) end_mod_session(*g);  // perfil temporal de una sala que quedó a medias (cierre inesperado)
    for (auto& g : app.games) probe(*g);  // en segundo plano: la ventana aparece sin esperar al disco

    // Autoactualización: estado, mensajes de una actualización anterior y comprobación en segundo plano.
    app.updates = std::make_unique<UpdateService>(app.prefs, g_base, [] { wake(); });
    app.accounts = std::make_unique<account::AccountService>(account::Config::from_environment(),
                                                            local_app_data() / "WiiLauncher" / "accounts",
                                                            [] { wake(); });
    {
        std::string from = app.prefs.get("update.from_version");
        if (!update_failed.empty()) {
            static const std::pair<const char*, const char*> reasons[] = {
                {"otra-ventana", "había otra ventana del launcher abierta"}, {"verificacion", "los archivos descargados no pasaron la verificación"},
                {"permisos", "la carpeta del launcher no permite escribir"}, {"espacio", "no hay espacio libre suficiente"},
                {"incompleta", "faltaban archivos de la actualización"}, {"instalacion", "Windows o el antivirus bloquearon un archivo"},
                {"arranque", "la versión nueva no arrancó bien"}, {"recuperado", "se interrumpió a mitad (cierre o apagón)"}};
            std::string why = update_failed;
            for (const auto& [k, t] : reasons)
                if (update_failed == k) why = t;
            app.update_notice = "La actualización no se instaló: " + why + ". Sigues en la versión v" + upd::current_version() + ", que funciona como antes.";
            app.update_notice_bad = true;
            app.page = Page::Launcher;
        } else if (!from.empty() && from != upd::current_version()) {
            app.update_notice = "Actualizado de v" + from + " a v" + upd::current_version() + ".";
            app.prefs.set("update.from_version", "");
            app.page = Page::Launcher;
        }
        if (!update_failed.empty()) app.prefs.set("update.from_version", "");
        if (open_settings) app.page = Page::Launcher;
        if (open_account) app.page = Page::Account;
    }

    if (host_now && app.games[app.selected]->adapter) {
        for (int i = 0; i < 200 && !app.games[app.selected]->probed; ++i) SDL_Delay(5);
        if (app.games[app.selected]->adapter->make_room()) open_room(app, true);
    }
    if (mods_now && mods::game_support(app.games[app.selected]->manifest.game_id)) {
        open_mods(app);
        for (int i = 0; i < 400 && (app.mods->snapshot().busy || !app.mods->snapshot().ready); ++i) SDL_Delay(5);
    }
    app.pokemon.init(app.prefs, window, pokemon_preview);
    app.pokemon.set_accounts(app.accounts.get());
    if (open_pokemon && app.page != Page::Room) {
        app.page = Page::Pokemon;
        app.pokemon.open();
    }
    SDL_ShowWindow(window);
    if (screenshot.empty() && !pokemon_preview && post_update_journal.empty() && !auto_update) app.updates->start_auto();
    // Recién actualizado: una comprobación ya, para traer los instaladores de esta misma versión (p. ej. el parche de MP9)
    // sin esperar a la siguiente comprobación automática (cada 6 h).
    if (!post_update_journal.empty()) app.updates->check_now();  // hilo aparte: no retrasa la ventana
    if (auto_update) app.updates->check_now();
    bool first_frame = true;
    bool legacy_retire_started = false;
    int frames = 0;
    bool quit = false;
    int redraw = 2;
    while (!quit) {
        // Reposo: espera eventos. Con sala abierta o un juego en marcha, despierta a ~30 Hz para la red.
        bool busy = app.room && app.room->mode() != RoomMode::Idle;
        SDL_Event ev;
        bool got = redraw > 0 || !screenshot.empty() ? SDL_PollEvent(&ev) : SDL_WaitEventTimeout(&ev, busy || (app.page == Page::Pokemon && app.pokemon.busy()) ? 33 : 1000);
        while (got) {
            ImGui_ImplSDL3_ProcessEvent(&ev);
            // Arrastrar un ZIP o una carpeta a la ventana en la página de Mods = importar (con revisión previa).
            if (ev.type == SDL_EVENT_DROP_FILE && app.page == Page::Mods && app.mods && ev.drop.data) app.mods->preview(fs::u8path(ev.drop.data));
            if (ev.type == SDL_EVENT_DROP_FILE && app.page == Page::Pokemon && ev.drop.data) app.pokemon.drop(ev.drop.data);
            if (ev.type == SDL_EVENT_QUIT || (ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && ev.window.windowID == SDL_GetWindowID(window))) quit = true;
            redraw = 2;
            got = SDL_PollEvent(&ev);
        }
        if (busy) {
            SessionStart start;
            if (app.room->poll(start)) {
                Game& g = *app.games[app.room_game];
                auto spec = g.adapter->online(g.root, start);
                if (spec) launch_modded(g, *spec, app.room_fingerprint);
                else set_message(g, "No se pudo abrir el juego con los datos de la sala.", true);
                app.page = Page::Game;
            }
            redraw = std::max(redraw, 1);
        }
        app.updates->pump();
        const auto owner = app.accounts->view().local_owner;
        if (owner != app.account_queue_owner) {
            app.account_queue_owner = owner;
            for (const auto& game : app.games) game->account_queue_checked = false;
        }
        for (const auto& game : app.games) {
            std::lock_guard<std::mutex> lock(game->mutex);
            if (game->completed_account_save && game->completed_account_save->owner == owner &&
                app.accounts->synchronize_save(*game->completed_account_save))
                game->completed_account_save.reset();
            if (!owner.empty() && game->status.ready() && !game->account_queue_checked) {
                const auto location = app.accounts->local_save(game->manifest.game_id, game->root, game->status);
                game->account_queue_checked = !location || !account::save_location_enabled(*location) ||
                                              app.accounts->resume_save_queue(*location);
            }
        }
        if (g_minimize_launcher.exchange(false)) SDL_MinimizeWindow(window);   // el juego no pudo pasar al frente
        if (app.ready_pending && app.room && app.mods) {
            const auto ms = app.mods->snapshot();
            if (!ms.busy) {
                app.ready_pending = false;
                if (ms.ready_verified) {
                    app.room_error.clear();
                    if (app.room->mode() == RoomMode::Hosting && app.room->can_start()) app.room->start(app.start_option);
                    else if (app.room->mode() == RoomMode::Joined) app.room->set_ready(true);
                } else app.room_error = "Revisa tus mods antes de continuar. " + ms.ready_error;
            }
        }
        if (app.join_preflight && app.mods && app.page == Page::Room && app.room_game >= 0) {
            const auto ms = app.mods->snapshot();
            if (!ms.busy) {
                app.join_preflight = false;
                if (ms.session_address == app.address && ms.session_port == app.port && ms.session_checked &&
                    (ms.session_diff.compatible || !ms.session_error.empty())) {
                    Game& rg = *app.games[app.room_game];
                    InstallStatus rs;
                    {
                        std::lock_guard<std::mutex> lock(rg.mutex);
                        rs = rg.status;
                    }
                    join_room(app, rg, rs);
                } else if (!ms.ready) app.room_error = ms.error;
            }
        }
        // Mods de la sala: unirse solo, si se pidió, cuando la comparación diga que todo coincide (C17/C18).
        if (app.auto_join_armed && app.mods && app.page == Page::Room && app.room_game >= 0 && (!app.room || app.room->mode() == RoomMode::Idle)) {
            ModsSnapshot ms = app.mods->snapshot();
            if (!ms.busy) {
                Game& rg = *app.games[app.room_game];
                if (ms.session_address != app.address || ms.session_port != app.port) {
                    app.auto_join_armed = false;
                } else if (ms.session_checked && ms.session_diff.compatible) {
                    InstallStatus rs;
                    {
                        std::lock_guard<std::mutex> lock(rg.mutex);
                        rs = rg.status;
                    }
                    app.auto_join_armed = false;
                    join_room(app, rg, rs);
                } else {
                    app.auto_join_armed = false;   // no se pudo dejar todo listo: el usuario decide
                }
            }
        }
        // El anfitrión deja de publicar su manifiesto cuando no hay sala.
        if (app.manifest_server && (!app.room || app.room->mode() == RoomMode::Idle)) app.manifest_server.reset();
        {
            UpdateSnapshot us = app.updates->snapshot();
            if (us.state == UpdState::Downloading || us.state == UpdState::Verifying) redraw = std::max(redraw, 1);  // progreso
            if (auto_update && us.state == UpdState::Available) app.updates->download();
            if (auto_update && us.state == UpdState::Ready) {
                try_apply(app);
                if (!app.quit_for_update) auto_update = false;  // pospuesta: no se insiste en cada fotograma
            }
            if (auto_update && (us.state == UpdState::Error || us.state == UpdState::UpToDate)) auto_update = false;
        }
        if (app.quit_for_update) break;  // el aplicador espera a que este proceso termine
        if (app.page == Page::Pokemon && app.pokemon.busy()) redraw = std::max(redraw, 1);
        if (redraw <= 0 && screenshot.empty()) continue;
        redraw--;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(px(0), px(0)));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        sidebar(app, io.DisplaySize.y);
        ImGui::SameLine(0, 0);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, v4(P.bg));
        ImGui::BeginChild("##main", ImVec2(0, io.DisplaySize.y));
        if (app.page != Page::Account) {
            SecureZeroMemory(app.account_password, sizeof app.account_password);
            SecureZeroMemory(app.account_code, sizeof app.account_code);
        }
        if (app.page == Page::Pokemon) {
            ImGui::Indent(px(kPadX));
            page_header(app, app.pokemon.title().c_str());
            ImGui::Unindent(px(kPadX));
            ImGui::Indent(px(kPadX - 22));
            app.pokemon.draw(g_regular, g_semibold, g_scale);
            ImGui::Unindent(px(kPadX - 22));
        } else {
            const float width = std::min(ImGui::GetContentRegionAvail().x - px(2 * kPadX), px(1180.0f));
            ImGui::Indent(px(kPadX));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, v4(P.card));
            if (app.page == Page::Account) {
                account_page(app, width);
            } else if (app.games.empty()) {
                ImGui::SetCursorPosY(px(40));
                text(g_semibold, 20, P.text, "No hay juegos en el catálogo.");
            } else if (app.page == Page::Room && app.room_game >= 0) {
                room_page(app, width);
            } else if (app.page == Page::Launcher) {
                launcher_page(app, width);
            } else if (app.page == Page::Mods && app.mods) {
                mods_page(app, width);
            } else {
                game_page(app, *app.games[app.selected], width);
            }
            for (const auto& e : app.catalog_errors) text(g_regular, 12, P.bad, ("Manifest rechazado: " + e).c_str(), width);
            ImGui::PopStyleColor();
            ImGui::Unindent(px(kPadX));
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        // Atajos: flechas arriba/abajo cambian de juego, Intro = Jugar (también con mando vía navegación).
        if (!io.WantTextInput && app.page == Page::Game) {
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown)) app.selected = std::min(app.selected + 1, (int)app.games.size() - 1);
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp)) app.selected = std::max(app.selected - 1, 0);
        }
        ImGui::End();
        update_toast(app, io.DisplaySize);
        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 13, 16, 24, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        // WL_SCREENSHOT_FRAMES: más fotogramas antes de capturar (pantallas que cargan en segundo plano).
        static const int shot_frame = SDL_getenv("WL_SCREENSHOT_FRAMES") ? std::max(4, std::atoi(SDL_getenv("WL_SCREENSHOT_FRAMES"))) : 4;
        if (!screenshot.empty() && ++frames == shot_frame) {
            if (SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr)) {
                SDL_SaveBMP(shot, screenshot.c_str());
                SDL_DestroySurface(shot);
            }
            quit = true;
        }
        SDL_RenderPresent(renderer);
        if (first_frame) {
            first_frame = false;
            double ms = std::chrono::duration<double, std::milli>(Clock::now() - t_start).count();
            std::error_code e;
            fs::create_directories(local_app_data() / "WiiLauncher", e);
            std::ofstream(local_app_data() / "WiiLauncher" / "metricas.txt", std::ios::app) << "primer_fotograma_ms=" << ms << "\n";
            // Versión recién instalada: avisa al aplicador de que arranca bien (si no, deshace la actualización).
            if (!post_update_journal.empty()) upd::report_health(fs::u8path(post_update_journal));
            // Tras el primer fotograma: retira wii-launcher.exe si quedó de la transición (en segundo plano).
            if (!legacy_retire_started) {
                legacy_retire_started = true;
                std::thread([] {
                    std::string last;  // el mismo motivo de espera solo se anota una vez
                    for (int attempt = 0; attempt < 60; ++attempt) {
                        std::error_code e;
                        if (!fs::exists(upd::self_executable().parent_path() / upd::kLegacyExe, e)) return;
                        std::string done = upd::retire_legacy_executable();
                        if (!done.empty()) {
                            if (done != last) upd::log(done);
                            last = done;
                            if (done.rfind("retirado", 0) == 0 || done.rfind("conservado", 0) == 0) return;
                        }
                        std::this_thread::sleep_for(std::chrono::seconds(2));
                    }
                }).detach();
            }
        }
        // Mientras alguna comprobación sigue en marcha, otro fotograma cuando termine (wake()).
    }
    if (app.room) app.room->leave();
    app.pokemon.shutdown_cloud();
    app.accounts.reset();
    ui::shutdown();
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
