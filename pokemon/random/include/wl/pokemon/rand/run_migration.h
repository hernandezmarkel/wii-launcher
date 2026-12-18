#pragma once
#include <filesystem>
#include <optional>
#include <string>

namespace wl {
// Gen5Config::prepare_random: migraciones validadas de una Randomlocke antes de jugarla.
bool prepare_random_run(const std::filesystem::path& random_dir, const std::filesystem::path& rom, std::string& message);

// Randomlocke creada con un paquete anterior a Gen5 139b: objetos de la historia (Mapa…) ocupados por megapiedras.
// Devuelve la lista para el jugador o vacío.
std::string story_items_problem(const std::filesystem::path& random_dir);

// Reparación OPCIONAL (solo cuando el jugador la pide): mueve esas megapiedras a sus números nuevos en el parche y la
// tabla de objetos de la partida, como hace el paquete 139b, y devuelve los objetos de la historia a su sitio. No toca
// el guardado. Con copia de seguridad, archivos «.nuevo», verificación por archivos y recuperación como la migración
// de movimientos. Un objeto con ese número que ya esté en la bolsa pasa a ser el objeto de la historia (la Floettita
// que dio la niña pasa a ser el Mapa). Devuelve false con el motivo si no se aplicó; la partida queda como estaba.
bool repair_story_items(const std::filesystem::path& random_dir, const std::filesystem::path& rom, std::string& message);

// Dificultad por medallas (wl-rand-gen5-12) en una partida ya creada. `badge_patch_needed`: la partida es una Randomlocke de
// Gen5 sin la opción. `apply_badge_patch` (solo cuando el jugador lo pide): regenera con la opción y sustituye en run.g5rp
// únicamente los archivos que cambian (salvajes y equipos de entrenadores), con copia de seguridad en
// random/respaldo-dificultad-v1, verificación y recuperación. `expansion` es el parche de expansión con el que se creó.
bool badge_patch_needed(const std::filesystem::path& random_dir);
bool apply_badge_patch(const std::filesystem::path& random_dir, const std::filesystem::path& rom,
                       const std::optional<std::filesystem::path>& expansion, std::string& message);

// Intercambios prodigiosos en una partida ya creada. `wonder_patch_needed`: Randomlocke de Gen5 sin la opción.
// `apply_wonder_patch` (solo cuando el jugador lo pide): regenera con la opción y sustituye en run.g5rp únicamente los
// archivos que cambian (los bancos de diálogo de los intercambios), escribe intercambios.bin y anota su huella en run.json.
// Copia de seguridad en random/respaldo-intercambios-v1; el guardado no se lee ni se escribe. Misma recuperación que la
// dificultad por medallas. Devuelve false con el motivo si no se aplicó; la partida queda como estaba.
bool wonder_patch_needed(const std::filesystem::path& random_dir);
bool apply_wonder_patch(const std::filesystem::path& random_dir, const std::filesystem::path& rom,
                        const std::optional<std::filesystem::path>& expansion, std::string& message, bool pc_boxes = false);
// Partida que ya tiene intercambios prodigiosos pero no la elección desde las cajas del PC (bit 0x02 de intercambios.bin).
bool wonder_boxes_needed(const std::filesystem::path& random_dir);
bool apply_wonder_boxes_patch(const std::filesystem::path& random_dir, std::string& message);
}  // namespace wl
