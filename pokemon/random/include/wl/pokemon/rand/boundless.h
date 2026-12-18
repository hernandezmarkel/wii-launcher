#pragma once
// Recursos audiovisuales locales de Boundless Black 2 v1.0.4: secuencias B2ST de los sprites de combate y
// gritos PCM8, empaquetados como pistas G5AF y banco G5CR en un parche nuevo sobre una expansión preparada.
#include "wl/pokemon/rand/nds.h"
#include "wl/mods/json.h"
#include <cstdint>
#include <istream>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace wl::pokemon::rand {

// Secuencia de un sprite: dimensiones, planos 4bpp por fotograma y pasos (fotograma, duración).
struct SpriteTimeline {
    std::uint16_t width;
    std::uint16_t height;
    std::uint16_t count;
    Bytes planes;
    std::vector<std::pair<std::uint16_t, std::uint16_t>> steps;
};

std::optional<SpriteTimeline> decode_boundless_timeline(const Bytes& bytes);

// Formato Nitro de un archivo (firma, compresión) y sus metadatos para los inventarios.
std::string nitro_format(const Bytes& data);
void nitro_metadata(wl::mods::Json& row, const Bytes& bytes);

// Bloque Pokegra de 20 miembros con la estructura MCSS estándar de un sprite de combate.
bool native_sprite_bundle(const Narc& bundle);

// Identidad de las formas que expand añadió a una base (líneas «forma» de <base>.txt):
// identificador de PokeAPI → (nacional, número de forma).
using FormIndex = std::map<std::string, std::pair<std::int64_t, std::int64_t>>;
FormIndex read_form_index(std::istream& report);

// Aplica a `target` (ROM española con la expansión superpuesta) las pistas de las identidades de
// `identities` (inventario o manifiesto) tomadas de `source` (Boundless). Con `form_index`, el destino de
// cada forma sale del informe de la base. `output` recibe el parche G5RP completo. Con `icon_palettes`
// (contenido de GEN5_ICON_PALETTES de la base), importa también los iconos de equipo de Boundless con la
// paleta que les asigna su ARM9 y actualiza esas entradas. El manifiesto de item_icons
// coloca los gráficos de objetos en el mismo G5RP sin modificar la tabla G5IT.
bool overlay_boundless_sprites(const NdsRom& target, const NdsRom& source, std::istream& identities,
                               std::optional<std::size_t> only, bool include_cries,
                               Bytes& output, std::string& error, const FormIndex* form_index = nullptr,
                               Bytes* icon_palettes = nullptr, std::istream* item_icons = nullptr);

// Activa en la caché de una edición el parche y sus tablas auxiliares como un conjunto.
std::string install_boundless_expansion(const std::filesystem::path& rom_path,
                                        const std::filesystem::path& boundless_path,
                                        const std::filesystem::path& directory,
                                        std::istream& identities, std::istream& item_icons,
                                        bool animations = false);

// Incorpora las altas de objetos a la generación activa de la edición. Con replace, publica el paquete tal cual
// como generación nueva (instalación automática): las generaciones anteriores se conservan en su carpeta y las
// Randomlockes existentes siguen con su propio parche y su tabla de objetos.
std::string activate_expansion_items(const std::filesystem::path& rom_path,
                                     const std::filesystem::path& active,
                                     const std::filesystem::path& candidate, bool replace = false);

// Comprueba que las cuatro partes activas coincidan con el identificador de su generación.
bool verify_boundless_generation(const std::filesystem::path& patch, const Bytes& patch_bytes);

}  // namespace wl::pokemon::rand
