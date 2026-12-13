// Spirit Tracks's Button names in text (frontend/src/st_dialogue_rules.cpp): the rules parse (none yet, so the setting's
// rows stay hidden), and the INF1 groups are named as zeldaret/st's BMGGroup_ enum.
#include <cstdio>
#include <cstring>

#include "bmg_text.hpp"
#include "st_dialogue.hpp"

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                   \
        }                                                                                 \
    } while (0)

namespace d = st::dialogue;

int main() {
    // Every rule names a known group, a page range in order, and replacement lines.
    const auto rules = ntr::bmg::parse_rules(d::kRules);
    CHECK(d::has_rules() == !rules.empty());
    for (const auto& r : rules) {
        bool known = false;
        for (int g = 0; g < 64; g++)
            if (d::group_name(g) && r.file == d::group_name(g)) known = true;
        CHECK(known);
        CHECK(r.p0 >= 0 && r.p1 >= r.p0 && !r.any.empty());
    }
    CHECK(std::strcmp(d::group_name(0), "regular") == 0);
    CHECK(d::group_name(1) == nullptr && d::group_name(6) == nullptr);
    CHECK(std::strcmp(d::group_name(0x07), "field") == 0 && std::strcmp(d::group_name(0x09), "train") == 0);
    CHECK(std::strcmp(d::group_name(0x20), "train_extra") == 0);
    CHECK(d::group_name(0x21) == nullptr && d::group_name(-1) == nullptr);

    if (failures) return std::fprintf(stderr, "%d failure(s)\n", failures), 1;
    std::printf("st dialogue: ok (%zu rules)\n", rules.size());
    return 0;
}
