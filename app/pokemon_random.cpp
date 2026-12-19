#include "pokemon_view.h"

#include "wl/pokemon/zx_import.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>

namespace wl {
using namespace pokemon;
namespace {
constexpr const char* categories[] = {"Rasgos de los Pokémon", "Iniciales, estáticos e intercambios",
    "Movimientos y movesets", "Pokémon rivales", "Pokémon salvajes", "MT/MO y tutores", "Objetos", "Ajustes varios",
    "Opciones propias"};
constexpr const char* preset_names[] = {"Clásico", "Equilibrado", "Caos"};
constexpr const char* presets[] = {"classic", "balanced", "chaos"};
constexpr const char* generation_names[] = {"Gen I", "Gen II", "Gen III", "Gen IV", "Gen V",
    "Gen VI", "Gen VII", "Gen VIII", "Gen IX"};
constexpr const char* cap_names[] = {"Informativo", "Bloqueo EXP", "Estricto"};
constexpr const char* locke_names[] = {"Manual", "Asistido", "Estricto"};

// Pestañas y grupos del creador, con la disposición de Universal Pokémon Randomizer ZX 4.6.1.
struct Group { Category category; const char* title; std::vector<Option> options; };
const std::vector<Group>& groups() {
    using O = Option;
    using C = Category;
    static const std::vector<Group> all = {
        {C::Traits, "Estadísticas base", {O::BaseStats, O::BaseStatsFollow, O::BaseStatsEvoRandom, O::ExpCurves, O::ExpCurve}},
        {C::Traits, "Tipos", {O::Types, O::ForceDualTypes}},
        {C::Traits, "Habilidades", {O::Abilities, O::EvolveAbility, O::Hidden, O::WonderGuard, O::BanTrapping, O::BanNegative,
                                    O::BanBad, O::EnsureTwoAbilities, O::CombineAbilities}},
        {C::Traits, "Evoluciones", {O::Evolutions, O::EvoSimilar, O::EvoSameType, O::EvoMaxThree, O::EvoForceChange,
                                    O::EvoImpossible, O::EvoEasier, O::EvoNoTime}},
        {C::Starters, "Pokémon iniciales", {O::Starter, O::StarterCustom1, O::StarterCustom2, O::StarterCustom3}},
        {C::Starters, "Pokémon estáticos", {O::Statics, O::StaticLimitLegendaries, O::Static600, O::StaticLevels}},
        {C::Starters, "Intercambios del juego", {O::WonderTrades, O::WonderTradePcBoxes, O::Trades, O::TradeNicknames, O::TradeOts, O::TradeIvs, O::TradeItems}},
        {C::Moves, "Datos de movimiento", {O::MovePower, O::MoveAccuracy, O::MovePp, O::MoveTypes, O::MoveCategory}},
        {C::Moves, "Movimientos de los Pokémon", {O::Moves, O::GuaranteedMoves, O::ReorderDamaging, O::NoGameBreaking, O::GoodDamaging}},
        {C::Foes, "Pokémon de los entrenadores", {O::TrainerDifficulty, O::TrainerSimilar, O::TrainerTypeWeight,
                                                  O::TrainerNoLegendaries, O::TrainerNoEarlyWonderGuard, O::TrainerFullyEvolved,
                                                  O::TrainerLevels, O::LeagueUnique, O::DoubleBattles, O::BetterMovesets,
                                                  O::TrainerNames, O::TrainerClassNames}},
        {C::Foes, "Pokémon adicionales", {O::ExtrasBoss, O::ExtrasImportant, O::ExtrasRegular}},
        {C::Foes, "Objetos de los entrenadores", {O::ItemsBoss, O::ItemsImportant, O::ItemsRegular, O::ItemsConsumable,
                                                  O::ItemsSensible, O::ItemsHighest}},
        {C::Wild, "Pokémon salvajes", {O::Wild, O::WildRestriction, O::WildTimeBased, O::WildNoLegendaries, O::WildShaking,
                                       O::WildLevels}},
        {C::Wild, "Otras opciones", {O::WildCatchRate, O::WildItems, O::WildBanBadItems}},
        {C::Machines, "MT y MO", {O::TmMoves, O::TmKeepField, O::TmGoodDamaging, O::TmNoGameBreaking, O::TmCompatibility,
                                  O::TmFullHm, O::TmSanity, O::TmFollow}},
        {C::Machines, "Tutores", {O::Tutors, O::TutorKeepField, O::TutorGoodDamaging, O::TutorNoGameBreaking,
                                  O::TutorCompatibility, O::TutorSanity, O::TutorFollow}},
        {C::Items, "Objetos del suelo", {O::Ground, O::GroundBanBad}},
        {C::Items, "Tiendas", {O::Shops, O::ShopBanOp, O::ShopBanBad, O::ShopBanRegular, O::ShopBalancePrices, O::ShopEvolution,
                               O::ShopXItems}},
        {C::Items, "Recogida", {O::Pickup, O::PickupBanBad}},
        {C::Misc, "Ajustes varios", {O::FastestText, O::BanLuckyEgg, O::NoFreeLuckyEgg, O::BanBigManiac, O::UpdateTypeChart,
                                     O::NationalDex, O::RunningShoes, O::ChallengeMode, O::NoLowHpMusic}},
        {C::Own, "Especies que pueden salir", {O::Legendary, O::Mythical, O::Ultra, O::BstMin, O::BstMax, O::BstMinExclusive,
                                               O::BstMaxExclusive}},
        {C::Own, "Progresión y reglas", {O::Progressive, O::BadgeScaling, O::LevelCap, O::Nuzlocke}},
        {C::Own, "Encuentros (propios)", {O::WildDynamic, O::WildRestricted}},
        {C::Own, "Iniciales (propios)", {O::StarterPower, O::StarterStage}},
        {C::Own, "Entrenadores (propios)", {O::TrainerSize, O::TrainerEvolution, O::TrainerBosses, O::TrainerExtras}},
        {C::Own, "Movimientos (propios)", {O::Power, O::Accuracy, O::Type, O::Stab, O::Offensive}},
        {C::Own, "Objetos y premios (propios)", {O::Held, O::Gifts, O::Tms}},
    };
    return all;
}
bool grouped(Option option) {
    for (const auto& g : groups())
        if (std::find(g.options.begin(), g.options.end(), option) != g.options.end()) return true;
    return false;
}bool includes(const std::vector<int>& ids, int id) {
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
    start_catalog();
    go(Screen::Random);
}

void PokemonUi::View::sync_seed() {
    std::snprintf(seed_buffer.data(), seed_buffer.size(), "%s", random.seed.c_str());
}

void PokemonUi::View::random_page() {
    if (button("Volver a nueva partida")) { random_leave(); go(Screen::NewGame); }
    if (!random_advanced) {
    caption(game().name, colors.accent);
    heading("Randomlocke", 30.f);
    body("Configura la aventura y revisa las reglas antes de crear la partida.");
    if (button("Básico", !random_advanced)) { random_leave(); random_advanced = false; random_search[0] = 0; }
    ImGui::SameLine();
    if (button("Avanzado", random_advanced)) random_advanced = true;
    ImGui::Separator();
    }
    if (random_advanced) {
        random_advanced_page();
    } else {
        card("##preset", 0, [&] {
            heading("Elige un punto de partida", 20);
            body("Los tres presets son propuestas del launcher. Puedes revisar y ajustar cada opción.");
            for (int i = 0; i < IM_ARRAYSIZE(presets); ++i) {
                if (i) ImGui::SameLine();
                if (button(preset_names[i], random.preset == presets[i])) { apply_preset(random, presets[i]); sanitize_random(); }
            }
        });
        card("##random-summary", 0, [&] {
            heading("Resumen de reglas", 20);
            const char* wild_names[] = {"Originales", "Potencia similar", "Globales", "Totales", "Por zona"};
            const std::string detail = std::string(preset_name(random.preset)) + " · Encuentros " + wild_names[random[Option::Wild]] +
                " · Level Cap " + cap_names[random[Option::LevelCap]] + " · Nuzlocke " + locke_names[random[Option::Nuzlocke]];
            body(detail.c_str(), false);
            body(random.expansion ? "Expansión seleccionada · su catálogo requiere verificación." : "Catálogo base de la edición.");
            body("OHKO se excluye de ambos bandos en la randomización. Se conservan estadísticas, tipos y evoluciones base.");
        });
    }
    random_seed();
    if (ImGui::CollapsingHeader("Borradores, presets e intercambio")) random_exchange();
    std::vector<Species> real_species;
    if (catalog) for (const auto& s : catalog->species)
        real_species.push_back({s.id, s.generation, s.bst, s.legendary, s.mythical, s.ultra, s.name.c_str()});
    const std::vector<Species>* species_catalog = catalog ? &real_species : nullptr;
#ifdef WL_POKEMON_DEV
    if (mock) species_catalog = &dev::species();
#endif
    const auto errors = validate(random, species_catalog);
    for (const auto& error : errors) status(error.c_str(), true);
    const auto capabilities_now = capabilities();
    const bool generating = random_job != nullptr;  // se libera en tick_random al terminar
    const bool available = capabilities_now.random && capabilities_now.saves && (mock_active() || catalog) &&
        (!random.expansion || capabilities_now.expansion);
    if (!mock_active() && capabilities_now.random && !catalog) body(catalog_job && !catalog_job->done ? "Leyendo el catálogo de tu instalación…" : "Instala la edición para crear una Randomlocke.");
    if (catalog) for (const auto& note : catalog->notes) caption(note.c_str());
    if (random_snapshot && export_random(random, true) != export_random(random_applied, true)) body("Aplica o cancela los cambios pendientes antes de crear la partida.");
    if (button(generating ? "Generando…" : "Crear Randomlocke", true, available && !(random_snapshot && export_random(random, true) != export_random(random_applied, true)) && !generating && errors.empty() && !random.seed.empty()) && create_slot(Mode::Randomlocke)) {
        save_filter = static_cast<int>(slots.back().state);
        go(Screen::Saves);
    }
    if (!available && random.expansion && capabilities_now.random && !capabilities_now.expansion)
        body("La expansión no está activa en esta edición. Instálala en Instalación → Expansión hasta Gen IX "
             "o quita la expansión.");
    else if (!available) body("Crear la partida requiere un motor Randomlocke disponible para esta edición.");
    else if (random.seed.empty()) body("Introduce o genera una semilla antes de crear la partida.");
    if (!notice.empty()) body(notice.c_str(), false);
}

void PokemonUi::View::random_option(Option option) {
    if (option == Option::WonderTradePcBoxes && (!random[Option::WonderTrades] || !option_available(option))) return;
    const auto& field = fields[static_cast<std::size_t>(option)];
    ImGui::PushID(field.key);
    auto& value = random[option];
    const bool usable = option_available(option);
    const char* blocked = usable ? random_dependency(option) : nullptr;
    bool changed = false;
    // Más compacto, como los paneles de ZX.
    ImGui::BeginDisabled(!usable || blocked);
    const auto tooltip = [&](const char* text) {
        if (text && *text && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", text);
    };
    if (field.choices) {
        const char* current = "";
        {
            int i = 0;
            for (const char* choice = field.choices; *choice; choice += std::strlen(choice) + 1, ++i)
                if (i == value) current = choice;
        }
        form_row_begin(field.name);
        if (ImGui::BeginCombo("##opcion", current)) {
            int index = 0;
            for (const char* choice = field.choices; *choice; choice += std::strlen(choice) + 1, ++index) {
                const bool possible = value_available(option, index);
                const char* why = possible ? nullptr : value_conflict(option, index);
                std::string label = choice;
                if (!possible) label += std::string("  (") + (why ? why : "sin soporte en Blanco 2 / Negro 2") + ")";
                ImGui::BeginDisabled(!possible);
                if (ImGui::Selectable(label.c_str(), value == index) && value != index) { value = index; changed = true; }
                ImGui::EndDisabled();
            }
            ImGui::EndCombo();
        }
        tooltip(field.help);
        form_row_end();
    } else if (field.maximum == 1 && field.minimum == 0) {
        bool checked = value != 0;
        if (toggle_row(field.name, &checked)) { value = checked ? 1 : 0; changed = true; }
        tooltip(field.help);
    } else if (field.maximum - field.minimum <= 200) {
        form_row_begin(field.name);
        changed = ImGui::SliderInt("##valor", &value, field.minimum, field.maximum, field.minimum < 0 ? "%+d" : "%d");
        if (changed) value = std::clamp(value, field.minimum, field.maximum);
        tooltip(field.help);
        form_row_end();
    } else {
        form_row_begin(field.name);
        changed = ImGui::InputInt("##numero", &value, 0, 0);
        if (changed) value = std::clamp(value, field.minimum, field.maximum);
        tooltip(field.help);
        form_row_end();
        if (catalog && value > 0) {
            for (const auto& s : catalog->species)
                if (s.id == value) { caption(s.name.c_str()); break; }
        }
    }
    ImGui::EndDisabled();
    if (changed) {
        random.preset = "custom";
        random.algorithm.clear();
        // Activar una opción puede dejar otra en un modo incompatible (p. ej. encuentros dinámicos y «Por zona»).
        sanitize_random();
    }
    if (!usable)
        caption(option == Option::LevelCap ? "Solo informativo: el bloqueo de EXP y el modo estricto aún no funcionan." :
                option == Option::Nuzlocke ? "Solo manual: el launcher todavía no aplica las reglas." :
                option == Option::ShopBalancePrices ? "Pendiente de tu decisión: los precios no se tocan." :
                "Sin soporte en Blanco 2 / Negro 2 todavía.");
    ImGui::PopID();
}

// Opciones que solo tienen efecto con otra activa, como en el creador de ZX.
const char* PokemonUi::View::random_dependency(Option option) const {
    const auto off = [&](Option o) { return random[o] == 0; };
    switch (option) {
    case Option::BaseStatsFollow: return off(Option::BaseStats) ? "Con estadísticas base" : nullptr;
    case Option::BaseStatsEvoRandom: return off(Option::BaseStatsFollow) || off(Option::BaseStats) ? "Con «Seguir evoluciones»" : nullptr;
    case Option::ExpCurve: return off(Option::ExpCurves) ? "Con curvas unificadas" : nullptr;
    case Option::ForceDualTypes: return off(Option::Types) ? "Con tipos aleatorios" : nullptr;
    case Option::WonderGuard: case Option::BanTrapping: case Option::BanNegative: case Option::BanBad:
    case Option::EnsureTwoAbilities: case Option::CombineAbilities: case Option::EvolveAbility: case Option::Hidden:
        return off(Option::Abilities) ? "Con habilidades aleatorias" : nullptr;
    case Option::EvoSimilar: case Option::EvoSameType: case Option::EvoMaxThree: case Option::EvoForceChange:
        return random[Option::Evolutions] != 1 ? "Con evoluciones aleatorias" : nullptr;
    case Option::StarterCustom1: case Option::StarterCustom2: case Option::StarterCustom3:
        return random[Option::Starter] != 3 ? "Con iniciales personalizados" : nullptr;
    case Option::StarterPower: case Option::StarterStage:
        return random[Option::Starter] != 2 ? "Con «Según potencia y etapa»" : nullptr;
    case Option::StaticLimitLegendaries: case Option::Static600: case Option::StaticLevels:
        return off(Option::Statics) ? "Con estáticos aleatorios" : nullptr;
    case Option::TradeNicknames: case Option::TradeOts: case Option::TradeIvs: case Option::TradeItems:
        return off(Option::Trades) ? "Con intercambios aleatorios" : nullptr;
    case Option::GuaranteedMoves: case Option::ReorderDamaging: case Option::GoodDamaging:
        return random[Option::Moves] == 0 || random[Option::Moves] == 3 ? "Con movimientos aleatorios" : nullptr;
    case Option::TrainerSimilar: return random[Option::TrainerDifficulty] < 3 ? "Con los modos aleatorios o por tipo" : nullptr;
    case Option::TrainerTypeWeight: return random[Option::TrainerDifficulty] < 6 ? "Con «Por tipo»" : nullptr;
    case Option::ItemsConsumable: case Option::ItemsSensible: case Option::ItemsHighest:
        return off(Option::ItemsBoss) && off(Option::ItemsImportant) && off(Option::ItemsRegular) ? "Con objetos para entrenadores" : nullptr;
    case Option::WildRestriction: case Option::WildTimeBased: case Option::WildNoLegendaries: case Option::WildShaking:
    case Option::WildDynamic: case Option::WildRestricted:
        return off(Option::Wild) ? "Con salvajes aleatorios" : nullptr;
    case Option::WildBanBadItems: return off(Option::WildItems) ? "Con objetos de los salvajes" : nullptr;
    case Option::TmKeepField: case Option::TmGoodDamaging: case Option::TmNoGameBreaking:
        return off(Option::TmMoves) ? "Con movimientos de MT aleatorios" : nullptr;
    case Option::TmFollow: return off(Option::TmCompatibility) ? "Con compatibilidad aleatoria" : nullptr;
    case Option::TutorKeepField: case Option::TutorGoodDamaging: case Option::TutorNoGameBreaking:
        return off(Option::Tutors) ? "Con movimientos de tutor aleatorios" : nullptr;
    case Option::TutorFollow: return off(Option::TutorCompatibility) ? "Con compatibilidad aleatoria" : nullptr;
    case Option::GroundBanBad: return off(Option::Ground) ? "Con objetos del suelo aleatorios" : nullptr;
    case Option::ShopBanOp: case Option::ShopBanBad: case Option::ShopBanRegular: case Option::ShopBalancePrices:
    case Option::ShopEvolution: case Option::ShopXItems:
        return off(Option::Shops) ? "Con tiendas aleatorias" : nullptr;
    case Option::PickupBanBad: return off(Option::Pickup) ? "Con Recogida aleatoria" : nullptr;
    default: return nullptr;
    }
}

const char* PokemonUi::View::random_category_label() const {
    static const char* labels[] = {"Rasgos y evolución", "Iniciales e intercambios", "Movimientos", "Entrenadores", "Pokémon salvajes",
                                   "MT, MO y tutores", "Objetos y tiendas", "Otros ajustes", "Reglas del reto"};
    return labels[std::clamp(random_category, 0, 8)];
}

void PokemonUi::View::random_advanced_page() {
    if (!random_snapshot) { random_applied = random; random_snapshot = true; }
    const auto footer = [&] {
        const bool dirty = export_random(random, true) != export_random(random_applied, true);
        const float w = ImGui::GetContentRegionAvail().x;
        ImGui::Dummy(ImVec2(0, px(10)));
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), colors.edge);
        ImGui::Dummy(ImVec2(0, px(12)));
        const float y = ImGui::GetCursorScreenPos().y;
        if (button("Restablecer sección", false, true, px(190))) {
            const RandomConfig base;
            for (const auto& g : groups())
                if (g.category == static_cast<Category>(random_category)) for (Option o : g.options) random[o] = base[o];
            random.preset = "custom";
            sanitize_random();
        }
        ImGui::SetCursorScreenPos(ImVec2(p.x + w - px(190 + 130 + 10), y));
        if (button("Cancelar", false, dirty, px(130))) random = random_applied;
        ImGui::SetCursorScreenPos(ImVec2(p.x + w - px(190), y));
        if (button("Aplicar cambios", true, dirty, px(190))) random_applied = random;
        ImGui::Dummy(ImVec2(w, px(8)));
    };
    // Una configuración guardada antes de esta regla puede traer un modo de salvajes incompatible: se corrige solo.
    if (value_conflict(Option::Wild, random[Option::Wild]) || value_conflict(Option::WildRestriction, random[Option::WildRestriction]))
        sanitize_random();
    {
        static const char* hints[] = {"Estadísticas, tipos, habilidades y evoluciones.", "Pokémon iniciales, estáticos e intercambios.", "Movimientos de los Pokémon y su aprendizaje.", "Equipos y dificultad de los entrenadores.", "Qué Pokémon aparecen en la naturaleza.", "Máquinas, tutores y compatibilidades.", "Objetos del suelo, bolsa y tiendas.", "Ajustes sueltos del reto.", "Reglas y restricciones del reto."};
        info_banner("opciones", random_category_label(), hints[std::clamp(random_category, 0, 8)]);
    }
    ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, px(340)));
    ImGui::InputTextWithHint("##buscar-regla", "Buscar ajustes, p. ej. Superguarda", random_search.data(), random_search.size());
    const std::string_view filter = random_search.data();
    if (!filter.empty()) {
        int found = 0;
        for (const auto& field : fields) {
            if (field.option == Option::WonderTradePcBoxes &&
                (!random[Option::WonderTrades] || !option_available(field.option))) continue;
            if (!matches(std::string(field.name) + " " + field.help, filter)) continue;
            ++found;
            random_option(field.option);
        }
        if (!found) body("No hay ajustes que coincidan con la búsqueda.");
        footer();
        return;
    }
    for (int tab = random_category; tab == random_category; ++tab) {
        if (!(tab >= 0 && tab < IM_ARRAYSIZE(categories))) break;
        random_category = tab;
        const auto category = static_cast<Category>(tab);
        std::vector<const Group*> shown;
        for (const auto& g : groups()) if (g.category == category) shown.push_back(&g);
        const int columns = ImGui::GetContentRegionAvail().x >= px(820) && shown.size() > 1 ? 2 : 1;
        if (ImGui::BeginTable("##grupos", columns, ImGuiTableFlags_SizingStretchSame)) {
            for (std::size_t i = 0; i < shown.size(); ++i) {
                ImGui::TableNextColumn();
                const auto& g = *shown[i];
                card((std::string("##g") + g.title).c_str(), 0, [&] {
                    heading(g.title, 18.f);
                    if (category == Category::Own && i == 0) random_generations();
                    for (Option o : g.options) random_option(o);
                });
            }
            if (category == Category::Own) {
                // Cualquier opción sin grupo sigue visible aquí.
                std::vector<Option> rest;
                for (const auto& f : fields) if (!grouped(f.option)) rest.push_back(f.option);
                if (!rest.empty()) {
                    ImGui::TableNextColumn();
                    card("##g-otros", 0, [&] {
                        heading("Otros ajustes", 18.f);
                        for (Option o : rest) random_option(o);
                    });
                }
            }
            ImGui::EndTable();
        }
        if (category == Category::Own) {
            random_lists("Especies excluidas", random.species_exclude, true);
            random_lists("Excepciones individuales a BST", random.bst_exceptions, true);
            body("BST es la suma de las estadísticas base. Una excepción solo salta el intervalo BST. Generación, categoría y exclusiones siguen vigentes.");
            body("Level Cap y Nuzlocke: las opciones asistida y estricta son borradores hasta que el port las aplique.");
        } else if (category == Category::Traits) {
            random_lists("Habilidades excluidas", random.ability_exclude);
        } else if (category == Category::Moves) {
            random_lists("Movimientos excluidos", random.move_exclude);
            body("OHKO significa debilitamiento de un golpe. STAB es la bonificación por coincidir con el tipo del Pokémon.");
        } else if (category == Category::Items) {
            body("Los objetos clave y los necesarios para avanzar siempre quedan protegidos.");
        }
    }
    footer();
}

void PokemonUi::View::random_generations() {
    ImGui::BeginDisabled(!mock_active() && !capabilities().expansion);
    const bool toggled = toggle_row("Preparar expansión Gen IX", &random.expansion);
    ImGui::EndDisabled();
    if (toggled) {
        random.items_sha256.clear();
        if (!random.expansion) random.generations &= static_cast<std::uint16_t>((1u << game().generation) - 1);
        random.preset = "custom";
    }
    if (!mock_active() && !capabilities().expansion && capabilities().random) {
        body("La expansión no está instalada en esta edición.");
        if (button("Instalar la expansión")) {
            detail_tab = 0;
            go(Screen::Edition);
            refresh_expansion(false);
        }
    }
    for (int n = 0; n < IM_ARRAYSIZE(generation_names); ++n) {
        if (n && n % 5 != 0) ImGui::SameLine();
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
void PokemonUi::View::random_lists(const char* title, std::vector<int>& ids, bool species_list) {
    if (!ImGui::CollapsingHeader(title)) return;
    ImGui::PushID(title);
    const auto toggle = [&](int id, bool enabled) {
        if (enabled) ids.push_back(id);
        else ids.erase(std::find(ids.begin(), ids.end(), id));
        if (screen == Screen::Random) random.preset = "custom";
    };
    // Nombre real del catálogo de la instalación (o del fixture de QA) para cada identificador.
    const auto name_of = [&](int id) -> std::string {
        if (catalog) {
            if (species_list) { if (id >= 1 && id <= static_cast<int>(catalog->species.size())) return catalog->species[static_cast<std::size_t>(id - 1)].name; }
            else if (std::string(title).find("Habilidad") != std::string::npos) {
                for (const auto& a : catalog->abilities) if (a.id == id) return a.name;
            } else for (const auto& m : catalog->moves) if (m.id == id) return m.name;
            return "no existe en esta edición";
        }
        return {};
    };
    bool listed = false;
#ifdef WL_POKEMON_DEV
    if (mock && species_list) {
        listed = true;
        for (const auto& entry : dev::species()) {
            bool enabled = includes(ids, entry.id);
            ImGui::PushID(entry.id);
            if (ImGui::Checkbox(entry.name, &enabled)) toggle(entry.id, enabled);
            ImGui::SameLine();
            caption(("Gen " + std::to_string(entry.generation) + " · BST " + std::to_string(entry.bst)).c_str());
            ImGui::PopID();
        }
    }
#endif
    if (!listed && catalog && species_list) {
        listed = true;
        ImGui::BeginChild("##especies", ImVec2(-FLT_MIN, px(220)), true);
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(catalog->species.size()));
        while (clipper.Step())
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto& s = catalog->species[static_cast<std::size_t>(row)];
                bool enabled = includes(ids, s.id);
                ImGui::PushID(s.id);
                if (ImGui::Checkbox(s.name.c_str(), &enabled)) toggle(s.id, enabled);
                ImGui::SameLine();
                caption(("#" + std::to_string(s.id) + " · Gen " + std::to_string(s.generation) + " · BST " + std::to_string(s.bst)).c_str());
                ImGui::PopID();
            }
        ImGui::EndChild();
    }
    if (!listed) body(catalog ? "Añade identificadores; se muestra su nombre en esta edición." : "Puedes anotar IDs en el borrador. El catálogo del motor comprobará su disponibilidad.");
    ImGui::SetNextItemWidth(px(120));
    ImGui::InputInt("##identificador", &list_id, 0, 0);
    ImGui::SameLine();
    if (button("Añadir ID", false, list_id > 0 && list_id <= 1000000 && !includes(ids, list_id) && ids.size() < 1025)) {
        ids.push_back(list_id);
        list_id = 0;
        if (screen == Screen::Random) random.preset = "custom";
    }
    if (catalog && list_id > 0) { ImGui::SameLine(); caption(name_of(list_id).c_str()); }
    for (std::size_t i = 0; i < ids.size(); ++i) {
        ImGui::PushID(ids[i]);
        const auto name = name_of(ids[i]);
        const std::string text = "Quitar ID " + std::to_string(ids[i]) + (name.empty() ? "" : " · " + name);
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

std::string PokemonUi::View::generate_seed() {
    std::random_device entropy;
    char text[32]{};
    std::snprintf(text, sizeof text, "%08x-%08x", static_cast<unsigned>(entropy()), static_cast<unsigned>(entropy()));
    return text;
}
void PokemonUi::View::random_seed() {
    section("Semilla");
    ImGui::SetNextItemWidth(std::min(px(270), ImGui::GetContentRegionAvail().x * .58f));
    if (ImGui::InputTextWithHint("##seed", "Introduce una semilla", seed_buffer.data(), seed_buffer.size())) {
        random.seed = seed_buffer.data();
        random.algorithm.clear();
    }
    ImGui::SameLine();
    if (button("Generar")) {
        random.seed = generate_seed();
        random.algorithm.clear();
        sync_seed();
    }
    ImGui::SameLine();
    if (button("Copiar", false, !random.seed.empty())) ImGui::SetClipboardText(random.seed.c_str());
    body("La reproducibilidad requiere la misma edición, revisión, versión de algoritmo y catálogo. Puedes compartir la configuración sin la semilla.");
}

namespace {
struct ZxDialogState { std::string path; bool save = false; bool pending = false; };
std::mutex& zx_dialog_mutex() { static std::mutex m; return m; }
ZxDialogState& zx_dialog_state() { static ZxDialogState s; return s; }
void zx_dialog_done(void* data, const char* const* files, int) {
    const bool save = data != nullptr;
    {
        std::lock_guard lock(zx_dialog_mutex());
        auto& state = zx_dialog_state();
        state.pending = false;
        if (files && *files) { state.path = *files; state.save = save; }
    }
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}
}  // namespace

void PokemonUi::View::open_zx_dialog(bool save) {
    {
        std::lock_guard lock(zx_dialog_mutex());
        if (zx_dialog_state().pending) return;
        zx_dialog_state().pending = true;
    }
    static constexpr SDL_DialogFileFilter filter{"Ajustes de ZX (.rnqs)", "rnqs"};
    // El puntero de datos solo distingue guardar (no nulo) de abrir.
    static int save_marker = 0;
    if (save) SDL_ShowSaveFileDialog(zx_dialog_done, &save_marker, window, &filter, 1, "Randomlocke.rnqs");
    else SDL_ShowOpenFileDialog(zx_dialog_done, nullptr, window, &filter, 1, nullptr, false);
}

void PokemonUi::View::random_exchange() {    const bool valid = validate(random).empty();
    const std::string draft_key = std::string("pokemon.random.draft.") + game().id;
    if (button("Guardar borrador en este PC", false, valid && !mock_active())) {
        prefs->set(draft_key, export_random(random, true));
        notice = "Borrador guardado para esta edición.";
    }
    if (mock_active()) body("La demostración no conserva sus borradores.");
    if (button("Copiar preset JSON", false, valid)) ImGui::SetClipboardText(export_random(random, false).c_str());
    ImGui::SameLine();
    if (button("Compartir reglas y semilla", false, valid && !random.seed.empty()))
        ImGui::SetClipboardText(export_random(seed_config(), true).c_str());
    const char* names[] = {"Mi preset 1", "Mi preset 2", "Mi preset 3"};
    ImGui::SetNextItemWidth(px(180));
    PK_ROW(Combo, "Presets propios", &preset_slot, names, IM_ARRAYSIZE(names));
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
    // Selector de archivos .rnqs (abrir o guardar): el resultado llega en otro hilo y se recoge aquí.
    std::string zx_open_path, zx_save_path;
    {
        std::lock_guard lock(zx_dialog_mutex());
        auto& state = zx_dialog_state();
        if (!state.path.empty()) {
            (state.save ? zx_save_path : zx_open_path) = std::move(state.path);
            state.path.clear();
        }
    }
    if (!zx_save_path.empty()) {
        auto path = std::filesystem::u8path(zx_save_path);
        if (path.extension() != ".rnqs") path += ".rnqs";
        const auto exported = export_zx_settings(random);
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write(exported.file.data(), static_cast<std::streamsize>(exported.file.size()));
        zx_lost = exported.lost;
        notice = file ? "Ajustes guardados en " + path.filename().u8string() + ". Ábrelo en ZX 4.6.1 con «Cargar ajustes»."
                      : std::string("No se pudo guardar el archivo .rnqs.");
    }
    if (ImGui::CollapsingHeader("Ajustes de Universal Pokémon Randomizer ZX 4.6.1 (.rnqs)")) {
        body("Importa la cadena de ajustes de ZX (empieza por 322) o un archivo .rnqs, o exporta las reglas actuales en el mismo formato. Se traducen las reglas; la misma semilla no da el mismo resultado que en ZX.");
        if (button("Abrir archivo .rnqs", true, !mock_active())) open_zx_dialog(false);
        ImGui::SameLine();
        if (button("Guardar como .rnqs", false, valid && !mock_active())) open_zx_dialog(true);
        ImGui::SameLine();
        if (button("Copiar cadena de ZX", false, valid)) {
            const auto exported = export_zx_settings(random);
            ImGui::SetClipboardText(exported.settings.c_str());
            zx_lost = exported.lost;
            notice = "Cadena de ajustes de ZX copiada. Pégala en ZX 4.6.1 con «Ajustes → Cargar desde cadena».";
        }
        if (!zx_lost.empty()) {
            caption("ZX no tiene estas opciones propias (no se exportan):");
            for (const auto& line : zx_lost) body(("· " + line).c_str());
        }
        ImGui::InputTextMultiline("##zx-settings", zx_settings.data(), zx_settings.size(), ImVec2(-FLT_MIN, px(70)));
        if (!zx_open_path.empty()) {
            std::snprintf(zx_settings.data(), zx_settings.size(), "%s", zx_open_path.c_str());
        }
        if (button("Importar ajustes de ZX", false, zx_settings[0] != 0) || !zx_open_path.empty()) {
            std::string data = zx_settings.data();
            while (!data.empty() && std::isspace(static_cast<unsigned char>(data.back()))) data.pop_back();
            std::string error;
            const auto path = std::filesystem::u8path(data);
            std::error_code ec;
            if (data.size() > 5 && data.substr(data.size() - 5) == ".rnqs") {
                std::ifstream in(path, std::ios::binary);
                if (!in) error = "No se pudo abrir el archivo de ajustes de ZX.";
                else data.assign(std::istreambuf_iterator<char>(in), {});
            }
            ZxImport imported;
            if (error.empty() && import_zx_settings(data, random, imported, error)) {
                zx_skipped = imported.skipped;
                // Lo que esta edición no admite también se avisa y vuelve a su valor inicial.
                for (const auto& f : fields) {
                    const int value = imported.config[f.option];
                    if (value == 0) continue;
                    if (!option_available(f.option) && f.option != Option::LevelCap && f.option != Option::Nuzlocke)
                        zx_skipped.push_back(std::string(f.name) + ": sin soporte en Blanco 2 / Negro 2 todavía");
                    else if (!value_available(f.option, value))
                        zx_skipped.push_back(std::string(f.name) + ": ese modo no tiene soporte en Blanco 2 / Negro 2");
                }
                random = std::move(imported.config);
                sanitize_random();
                sync_seed();
                notice = "Ajustes de ZX importados" + (imported.rom_name.empty() ? std::string() : " (guardados con " + imported.rom_name + ")") +
                         ". Revisa las pestañas antes de crear la partida.";
            } else notice = error;
        }
        if (!zx_skipped.empty()) {
            caption("No se importaron:");
            for (const auto& line : zx_skipped) body(("· " + line).c_str());
        }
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
