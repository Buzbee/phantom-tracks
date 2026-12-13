#pragma once
// Whether a built game belongs to the program that is about to run it. The game module holds hooks and a runtime
// interface that go with the program that built it, so an update (or a data folder copied in) needs a new build:
// game/<module>.id holds the builder's SHA-1.
#include <filesystem>
#include <fstream>
#include <string>

namespace ntr {

inline std::filesystem::path game_id_path(const std::filesystem::path& module) {
    std::string stem = module.stem().string();
    if (stem.rfind("lib", 0) == 0) stem.erase(0, 3);  // (libph_game.so: ph_game.id too)
    return module.parent_path() / (stem + ".id");
}

// `exe_id`: this program's SHA-1 ("" when it could not be read: then the game is taken as it is).
inline bool game_is_current(const std::filesystem::path& module, const std::string& exe_id) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(module, ec)) return false;
    if (exe_id.empty()) return true;
    std::string built;
    if (std::ifstream f(game_id_path(module)); f) std::getline(f, built);
    if (!built.empty() && built.back() == '\r') built.pop_back();
    return built == exe_id;
}

}  // namespace ntr
