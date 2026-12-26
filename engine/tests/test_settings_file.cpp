// The settings file: written only when its text changed, whole or not at all.
#undef NDEBUG  // (a Release test must still run the assertions)
#include <cassert>
#include <cstdio>

#include "settings_file.hpp"

namespace fs = std::filesystem;

static std::string read(const fs::path& p) {
    std::ifstream f(p);
    return {std::istreambuf_iterator<char>(f), {}};
}

int main() {
    const fs::path dir = fs::current_path() / "settings-file-test", file = dir / "settings.ini", part = dir / "settings.ini.part";
    fs::remove_all(dir);
    fs::create_directories(dir);
    assert(ntr::write_if_changed(file, "music_volume=100\nsfx_volume=100\n"));
    assert(!ntr::write_if_changed(file, "music_volume=100\nsfx_volume=100\n"));  // (the same: not written)
    assert(ntr::write_if_changed(file, "music_volume=30\n"));                    // (shorter: nothing of the old one stays)
    assert(read(file) == "music_volume=30\n" && !fs::exists(part));
    // A write that cannot be made leaves the file as it was.
    fs::create_directories(part / "in the way");
    assert(!ntr::write_if_changed(file, "music_volume=50\n"));
    assert(read(file) == "music_volume=30\n");
    fs::remove_all(dir);
    std::puts("settings file: ok");
}
