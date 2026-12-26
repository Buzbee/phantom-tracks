#pragma once
// Writes a settings file only when its text changed, and never half: into a file beside it, which then takes its place.
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace ntr {

inline bool write_if_changed(const std::filesystem::path& path, const std::string& text) {
    if (std::ifstream old(path); old && std::string(std::istreambuf_iterator<char>(old), {}) == text) return false;
    std::filesystem::path part = path;
    part += ".part";
    std::error_code ec;
    {
        std::ofstream f(part, std::ios::trunc);
        f << text;
        f.close();
        if (!f) {
            std::filesystem::remove(part, ec);
            return false;
        }
    }
    std::filesystem::rename(part, path, ec);
    if (!ec) return true;
    std::filesystem::remove(part, ec);
    return false;
}

}  // namespace ntr
