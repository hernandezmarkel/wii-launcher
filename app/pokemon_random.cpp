#include "pokemon_view.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <random>

namespace wl {
using namespace pokemon;
namespace {
constexpr const char* categories[] = {"Pokémon", "Encuentros", "Iniciales", "Entrenadores",
    "Habilidades", "Movimientos y MT", "Objetos", "Reglas"};
constexpr const char* preset_names[] = {"Clásico", "Equilibrado", "Caos"};
constexpr const char* presets[] = {"classic", "balanced", "chaos"};
constexpr const char* generation_names[] = {"Gen I", "Gen II", "Gen III", "Gen IV", "Gen V",
    "Gen VI", "Gen VII", "Gen VIII", "Gen IX"};
constexpr const char* cap_names[] = {"Informativo", "Bloqueo EXP", "Estricto"};
constexpr const char* locke_names[] = {"Manual", "Asistido", "Estricto"};

std::string folded(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}
bool includes(const std::vector<int>& ids, int id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}
const char* preset_name(const std::string& id) {
    for (int i = 0; i < IM_ARRAYSIZE(presets); ++i) if (id == presets[i]) return preset_names[i];
    return "Personalizado";
}
}

void PokemonUi::View::open_random() {
    const int generation = game().generation;
    if (random.edition != game().id) random = RandomConfig{};
    random.edition = game().id;
    const auto saved = prefs->get(std::string("pokemon.random.draft.") + game().id);
    std::string error;
    RandomConfig stored;
    if (!mock_active() && !saved.empty() && import_random(saved, stored, error) && stored.edition == game().id) {
        random = std::move(stored);
    } else {
        random.expansion = new_expansion;
        if (!random.expansion) random.generations &= static_cast<std::uint16_t>((1u << generation) - 1);
        if (!random.generations) random.generations = static_cast<std::uint16_t>((1u << generation) - 1);
    }
    sync_seed();
    go(Screen::Random);
}

void PokemonUi::View::sync_seed() {
    std::snprintf(seed_buffer.data(), seed_buffer.size(), "%s", random.seed.c_str());
}

void PokemonUi::View::random_page() {
    if (button("Volver a nueva partida")) go(Screen::NewGame);
    caption(game().name, colors.accent);
    heading("Randomlocke", 30.f);
    body("Configura la aventura y revisa las reglas antes de crear la partida.");
    if (button("Básico", !random_advanced)) { random_advanced = false; random_search[0] = 0; }
    ImGui::SameLine();
    if (button("Avanzado", random_advanced)) random_advanced = true;
    ImGui::Separator();
    if (random_advanced) {
        random_advanced_page();
    } else {
        card("##preset", 0, [&] {
            heading("Elige un punto de partida", 20);
            body("Los tres presets son propuestas del launcher. Puedes revisar y ajustar cada opción.");
            for (int i = 0; i < IM_ARRAYSIZE(presets); ++i) {
                if (i) ImGui::SameLine();
                if (button(preset_names[i], random.preset == presets[i])) apply_preset(random, presets[i]);
            }
        });
        card("##random-summary", 0, [&] {
            heading("Resumen de reglas", 20);
            const char* wild_names[] = {"Originales", "Potencia similar", "Totales"};
            const std::string detail = std::string(preset_name(random.preset)) + " · Encuentros " + wild_names[random[Option::Wild]] +
                " · Level Cap " + cap_names[random[Option::LevelCap]] + " · Nuzlocke " + locke_names[random[Option::Nuzlocke]];
            body(detail.c_str(), false);
            body(random.expansion ? "Expansión seleccionada · su catálogo requiere verificación." : "Catálogo base de la edición.");
            body("OHKO se excluye de ambos bandos en la randomización. Se conservan estadísticas, tipos y evoluciones base.");
        });
    }
    random_seed();
    if (ImGui::CollapsingHeader("Borradores, presets e intercambio")) random_exchange();
    const std::vector<Species>* catalog = nullptr;
#ifdef WL_POKEMON_DEV
    if (mock) catalog = &dev::species();
#endif
    const auto errors = validate(random, catalog);
    for (const auto& error : errors) status(error.c_str(), true);
    const auto capabilities_now = capabilities();
    const bool available = capabilities_now.random && capabilities_now.saves &&
        (!random.expansion || capabilities_now.expansion);
    if (button("Crear Randomlocke", true, available && errors.empty() && !random.seed.empty()) && create_slot(Mode::Randomlocke)) {
        save_filter = static_cast<int>(slots.back().state);
        go(Screen::Saves);
    }
    if (!available) body("Crear la partida requiere un motor Randomlocke disponible para esta edición.");
    else if (random.seed.empty()) body("Introduce o genera una semilla antes de crear la partida.");
    if (!notice.empty()) body(notice.c_str(), false);
}

void PokemonUi::View::random_advanced_page() {
    ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, px(340)));
    ImGui::InputTextWithHint("##buscar-regla", "Buscar ajustes, p. ej. Superguarda", random_search.data(), random_search.size());
    const std::string filter = folded(random_search.data());
    if (filter.empty()) {
        ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x * .66f, px(300)));
        ImGui::Combo("Categoría", &random_category, categories, IM_ARRAYSIZE(categories));
    }
    const auto category = static_cast<Category>(random_category);
    if (filter.empty() && category == Category::Species) {
        if (ImGui::Checkbox("Preparar expansión Gen IX", &random.expansion)) {
            if (!random.expansion) random.generations &= static_cast<std::uint16_t>((1u << game().generation) - 1);
            random.preset = "custom";
        }
        if (random.expansion && !capabilities().expansion) body("La expansión requiere verificación. Puedes preparar el borrador.");
        section("Generaciones");
        const bool horizontal = ImGui::GetContentRegionAvail().x >= px(560);
        for (int n = 0; n < IM_ARRAYSIZE(generation_names); ++n) {
            if (n && (horizontal ? n % 5 != 0 : n % 3 != 0)) ImGui::SameLine();
            const auto bit = static_cast<std::uint16_t>(1u << n);
            bool selected = (random.generations & bit) != 0;
            ImGui::BeginDisabled(n + 1 > (random.expansion ? 9 : game().generation));
            if (ImGui::Checkbox(generation_names[n], &selected)) {
                if (selected) random.generations |= bit;
                else random.generations &= static_cast<std::uint16_t>(~bit);
                random.preset = "custom";
            }
            ImGui::EndDisabled();
        }
    }
    int found = 0;
    for (const auto& field : fields) {
        if (filter.empty() ? field.category != category : folded(std::string(field.name) + " " + field.help).find(filter) == std::string::npos)
            continue;
        ++found;
        ImGui::PushID(field.key);
        bool changed = false;
        auto& value = random[field.option];
        if (field.choices) {
            ImGui::SetNextItemWidth(std::min(px(246), ImGui::GetContentRegionAvail().x * .55f));
            changed = ImGui::Combo(field.name, &value, field.choices);
        } else if (field.maximum == 1) {
            bool checked = value != 0;
            changed = ImGui::Checkbox(field.name, &checked);
            if (changed) value = checked ? 1 : 0;
        } else {
            ImGui::SetNextItemWidth(px(110));
            changed = ImGui::InputInt(field.name, &value, 0, 0);
            if (changed) value = std::clamp(value, field.minimum, field.maximum);
        }
        if (changed) random.preset = "custom";
        body(field.help);
        ImGui::PopID();
    }
    if (!found && !filter.empty()) body("No hay ajustes que coincidan con la búsqueda.");
    if (!filter.empty()) return;
    if (category == Category::Species) {
        random_lists("Especies excluidas", random.species_exclude, true);
        random_lists("Excepciones individuales a BST", random.bst_exceptions, true);
        body("BST es la suma de las estadísticas base. Una excepción solo salta el intervalo BST. Generación, categoría y exclusiones siguen vigentes.");
    } else if (category == Category::Abilities) {
        random_lists("Habilidades excluidas", random.ability_exclude);
    } else if (category == Category::Moves) {
        random_lists("Movimientos excluidos", random.move_exclude);
        body("OHKO significa debilitamiento de un golpe. STAB es la bonificación por coincidir con el tipo del Pokémon.");
    } else if (category == Category::Items) {
        body("Los objetos clave y los necesarios para avanzar siempre quedan protegidos.");
    } else if (category == Category::Rules) {
        body("Cap vigente y siguiente hito pendientes de datos del motor. Las opciones asistida y estricta son borradores hasta que el port las aplique.");
    }
}

void PokemonUi::View::random_lists(const char* title, std::vector<int>& ids, bool species_list) {
    if (!ImGui::CollapsingHeader(title)) return;
    ImGui::PushID(title);
#ifdef WL_POKEMON_DEV
    if (mock && species_list) {
        for (const auto& entry : dev::species()) {
            bool enabled = includes(ids, entry.id);
            ImGui::PushID(entry.id);
            if (ImGui::Checkbox(entry.name, &enabled)) {
                if (enabled) ids.push_back(entry.id);
                else ids.erase(std::find(ids.begin(), ids.end(), entry.id));
                if (screen == Screen::Random) random.preset = "custom";
            }
            ImGui::SameLine();
            caption(("Gen " + std::to_string(entry.generation) + " · BST " + std::to_string(entry.bst)).c_str());
            ImGui::PopID();
        }
    } else
#else
    (void)species_list;
#endif
    {
        body("Puedes anotar IDs en el borrador. El catálogo del motor comprobará su disponibilidad.");
    }
    ImGui::SetNextItemWidth(px(120));
    ImGui::InputInt("##identificador", &list_id, 0, 0);
    ImGui::SameLine();
    if (button("Añadir ID", false, list_id > 0 && list_id <= 1000000 && !includes(ids, list_id) && ids.size() < 1025)) {
        ids.push_back(list_id);
        list_id = 0;
        if (screen == Screen::Random) random.preset = "custom";
    }
    for (std::size_t i = 0; i < ids.size(); ++i) {
        ImGui::PushID(ids[i]);
        const std::string text = "Quitar ID " + std::to_string(ids[i]);
        if (button(text.c_str())) {
            ids.erase(ids.begin() + static_cast<std::ptrdiff_t>(i));
            if (screen == Screen::Random) random.preset = "custom";
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }
    ImGui::PopID();
}

void PokemonUi::View::random_seed() {
    section("Semilla");
    ImGui::SetNextItemWidth(std::min(px(270), ImGui::GetContentRegionAvail().x * .58f));
    if (ImGui::InputTextWithHint("##seed", "Introduce una semilla", seed_buffer.data(), seed_buffer.size()))
        random.seed = seed_buffer.data();
    ImGui::SameLine();
    if (button("Generar")) {
        std::random_device entropy;
        char text[32]{};
        std::snprintf(text, sizeof text, "%08x-%08x", static_cast<unsigned>(entropy()), static_cast<unsigned>(entropy()));
        random.seed = text;
        sync_seed();
    }
    ImGui::SameLine();
    if (button("Copiar", false, !random.seed.empty())) ImGui::SetClipboardText(random.seed.c_str());
    body("La reproducibilidad requiere la misma edición, revisión, versión de algoritmo y catálogo. Puedes compartir la configuración sin la semilla.");
}

void PokemonUi::View::random_exchange() {
    const bool valid = validate(random).empty();
    const std::string draft_key = std::string("pokemon.random.draft.") + game().id;
    if (button("Guardar borrador en este PC", false, valid && !mock_active())) {
        prefs->set(draft_key, export_random(random, true));
        notice = "Borrador guardado para esta edición.";
    }
    if (mock_active()) body("La demostración no conserva sus borradores.");
    if (button("Copiar preset JSON", false, valid)) ImGui::SetClipboardText(export_random(random, false).c_str());
    ImGui::SameLine();
    if (button("Compartir reglas y semilla", false, valid && !random.seed.empty()))
        ImGui::SetClipboardText(export_random(random, true).c_str());
    const char* names[] = {"Mi preset 1", "Mi preset 2", "Mi preset 3"};
    ImGui::SetNextItemWidth(px(180));
    ImGui::Combo("Presets propios", &preset_slot, names, IM_ARRAYSIZE(names));
    const std::string key = "pokemon.random.preset." + std::to_string(preset_slot);
    if (button("Guardar preset", false, valid && !mock_active())) {
        prefs->set(key, export_random(random, false));
        notice = "Preset guardado en este PC.";
    }
    ImGui::SameLine();
    const auto saved = prefs->get(key);
    if (button("Cargar preset", false, !saved.empty() && !mock_active())) {
        RandomConfig imported = random;
        std::string error;
        if (import_random(saved, imported, error) && imported.edition == game().id) {
            random = std::move(imported);
            sync_seed();
            notice = "Preset cargado.";
        } else notice = "El preset guardado pertenece a otra edición o tiene un formato incompatible.";
    }
    if (ImGui::CollapsingHeader("Importar configuración JSON")) {
        ImGui::InputTextMultiline("##random-json", random_json.data(), random_json.size(), ImVec2(-FLT_MIN, px(105)));
        if (button("Validar e importar", true, random_json[0] != 0)) {
            RandomConfig imported = random;
            std::string error;
            if (!import_random(random_json.data(), imported, error)) notice = error;
            else if (imported.edition != game().id) notice = "La configuración corresponde a otra edición.";
            else {
                random = std::move(imported);
                sync_seed();
                notice = "Configuración importada. Revisa el resumen antes de continuar.";
            }
        }
    }
}

}  // namespace wl
