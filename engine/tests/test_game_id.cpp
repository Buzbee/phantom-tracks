// game_id.hpp: a game built by another program (an update, a data folder copied in) is not current.
#include "game_id.hpp"

#include <cstdio>

namespace fs = std::filesystem;
static int failures = 0;
#define CHECK(x) \
    do { \
        if (!(x)) std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x), failures++; \
    } while (0)

static void put(const fs::path& p, const char* text) { std::ofstream(p, std::ios::binary) << text; }

int main() {
    const fs::path dir = fs::temp_directory_path() / "ntr_test_game_id";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const fs::path mod = dir / "ph_game.dll", id = dir / "ph_game.id";
    CHECK(ntr::game_id_path(mod) == id);
    CHECK(ntr::game_id_path(dir / "libph_game.so") == id);

    CHECK(!ntr::game_is_current(mod, "aa11"));  // nothing built
    CHECK(!ntr::game_is_current(mod, ""));
    put(id, "aa11\n");
    CHECK(!ntr::game_is_current(mod, "aa11"));  // an id without its game
    put(mod, "x");
    CHECK(ntr::game_is_current(mod, "aa11"));
    CHECK(!ntr::game_is_current(mod, "bb22"));  // the program was updated
    CHECK(ntr::game_is_current(mod, ""));       // this program's id unknown: no rebuild at every Play
    put(id, "aa11\r\n");
    CHECK(ntr::game_is_current(mod, "aa11"));
    fs::remove(id);
    CHECK(!ntr::game_is_current(mod, "aa11"));  // built by who knows what
    fs::remove_all(dir, ec);
    if (!failures) std::printf("game_id: ok\n");
    return failures ? 1 : 0;
}
