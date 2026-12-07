#pragma once
// Partidas reales de Pokémon en este PC: lista persistente (slots.json) y una carpeta por partida con su
// guardado (save.bin, firmware.bin) y, si es Randomlocke, su parche y manifest en `random/`.
// <raíz>/<edición>/<id>/...   La partida normal de siempre es el id "principal".
#include "wl/pokemon/model.h"

#include <filesystem>
#include <string>
#include <vector>

namespace wl::pokemon {

inline constexpr const char* main_slot_id = "principal";  // carpeta; el id es "principal-<edición>"
std::string slot_folder(const SaveSlot& slot);  // nombre de la carpeta (y perfil del adapter)

struct SlotStore {
    std::filesystem::path root;
    std::vector<SaveSlot> slots;

    bool load(std::string& error);   // archivo ausente = lista vacía
    bool save(std::string& error) const;  // escritura atómica
    // Asegura la partida normal «principal» de cada edición piloto (la que ya usaba el launcher).
    void ensure_main(const std::vector<std::string>& pilot_editions);
    std::filesystem::path folder(const SaveSlot& slot) const;
    std::string new_id(std::string_view prefix) const;  // único, sin separadores
    // Copia la carpeta de una partida como otra inactiva (guardado y parche incluidos).
    bool duplicate(const SaveSlot& source, SaveSlot& copy, std::string& error);
};

}  // namespace wl::pokemon
