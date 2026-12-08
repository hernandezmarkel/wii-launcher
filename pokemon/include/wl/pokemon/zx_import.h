#pragma once
// Importa los ajustes de Universal Pokémon Randomizer ZX 4.6.1 (cadena de ajustes «322…» o archivo .rnqs) al
// esquema propio del creador. Implementación propia a partir del formato de los datos: ningún código de ZX (GPL-3).
// La misma semilla no da el mismo resultado que ZX: solo se trasladan las reglas.
#include "wl/pokemon/model.h"

#include <string>
#include <string_view>
#include <vector>

namespace wl::pokemon {

struct ZxImport {
    RandomConfig config;               // reglas traducidas; las opciones propias quedan con su valor inicial
    std::vector<std::string> skipped;  // ajustes de ZX activos que no se pueden importar, en español
    std::string rom_name;              // ROM con la que se guardaron los ajustes en ZX
};

// `data`: la cadena de ajustes (con o sin el número de versión delante) o el contenido de un archivo .rnqs.
bool import_zx_settings(std::string_view data, const RandomConfig& base, ZxImport& out, std::string& error);

}  // namespace wl::pokemon
