#pragma once
// Receta G5RR de una Randomlocke (docs/account-sync/POKEMON_NUBE.md).
//
// El run.g5rp de una Randomlocke mide decenas de MB y mezcla datos propios de la partida (tablas sorteadas) con
// archivos del cartucho y gráficos de la expansión. Esos no pueden salir del equipo: la nube guarda una receta
// «copia N bytes de la base B desde la posición P» o «añade estos bytes», con bases que cada PC ya tiene (su ROM y
// los parches de expansión instalados). Al recuperar la partida en otro PC se rehace el run.g5rp con sus bases y
// se comprueba el SHA-256: si no coincide (otra ROM, otra versión de la expansión) no se activa nada y se explica
// qué falta. Nunca se regenera la partida con el generador: se reproducen los bytes exactos.
//
// Formato v1: "G5RR" u8 versión (1) · 3 bytes a cero · u8 número de bases · por base: SHA-256 (32) · tamaño (u64 LE)
// · clase (u8: 0 ROM, 1 parche G5RP) · tamaño de la salida (u64 LE) · SHA-256 de la salida (32) · operaciones:
//   0x01 COPY  varint base, varint posición, varint longitud
//   0x02 ADD   varint longitud, bytes
//   0x00 FIN
#include "wl/pokemon/rand/nds.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wl::pokemon::rand {

enum class RecipeBaseKind : std::uint8_t { Rom = 0, Patch = 1 };

struct RecipeBase {
    std::filesystem::path path;  // solo local; no se escribe en la receta
    RecipeBaseKind kind = RecipeBaseKind::Rom;
    std::string sha256;          // del archivo entero
    std::uint64_t size = 0;
};

struct RecipeStats {
    std::uint64_t output = 0, copied = 0, added = 0;
    std::size_t copies = 0, adds = 0;
};

struct RecipeHeader {
    std::vector<RecipeBase> bases;  // sin ruta
    std::uint64_t output_size = 0;
    std::string output_sha256;
};

// Huella y tamaño de un archivo base (lee el archivo entero).
bool describe_recipe_base(const std::filesystem::path& file, RecipeBaseKind kind, RecipeBase& out, std::string& error);

// Receta de `target` con las bases dadas (la primera debe ser la ROM). Comprueba antes de devolverla que se
// reconstruye byte a byte con esas mismas bases.
bool encode_run_recipe(const std::vector<RecipeBase>& bases, const Bytes& target, Bytes& recipe, RecipeStats& stats,
                       std::string& error);

bool read_run_recipe_header(const Bytes& recipe, RecipeHeader& header, std::string& error);

// Rehace la salida. `bases` debe traer, en el orden de la receta, archivos locales con el SHA-256 y el tamaño que
// pide la cabecera (usa match_recipe_bases para encontrarlos).
bool apply_run_recipe(const std::vector<RecipeBase>& bases, const Bytes& recipe, Bytes& output, std::string& error);

// Busca entre los candidatos locales las bases que pide la receta (por SHA-256 y tamaño). Devuelve false y
// rellena `missing` con una descripción en español de lo que falta.
bool match_recipe_bases(const RecipeHeader& header, const std::vector<RecipeBase>& candidates,
                        std::vector<RecipeBase>& matched, std::string& missing);

}  // namespace wl::pokemon::rand
