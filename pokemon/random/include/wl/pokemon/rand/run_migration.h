#pragma once
#include <filesystem>
#include <string>

namespace wl {
// Gen5Config::prepare_random: migraciones validadas de una Randomlocke antes de jugarla.
bool prepare_random_run(const std::filesystem::path& random_dir, const std::filesystem::path& rom, std::string& message);
}  // namespace wl
