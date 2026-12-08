#pragma once
#include <filesystem>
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
}  // namespace wl
