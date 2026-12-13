// The launchers' note under the ROM line: ntr::kDpadPatchedNote for a D-pad patched dump (ntr/rom.hpp), else "".
// The same on the suite launcher (engine/launcher/pc_suite_main.cpp) and each game's own (games/*/frontend/src/main.cpp).
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "ntr/rom.hpp"

namespace ntr {

// `find` looks the dump up in the game's table. The file is read and hashed once per path, size and time, since the
// launchers build their view every frame.
inline std::string rom_note(const std::filesystem::path& rom,
                            const std::function<const KnownRom*(std::span<const uint8_t>)>& find) {
    static std::map<std::filesystem::path, std::pair<std::string, std::string>> cache;  // path -> (size:time, note)
    std::error_code ec;
    const auto size = std::filesystem::file_size(rom, ec);
    if (ec) return "";
    const auto time = std::filesystem::last_write_time(rom, ec).time_since_epoch().count();
    const std::string key = std::to_string(static_cast<unsigned long long>(size)) + ":" +
                            std::to_string(static_cast<long long>(time));
    auto& slot = cache[rom];
    if (slot.first != key) {
        std::ifstream f(rom, std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        slot = {key, is_dpad_patched(find(bytes)) ? kDpadPatchedNote : ""};
    }
    return slot.second;
}

}  // namespace ntr
