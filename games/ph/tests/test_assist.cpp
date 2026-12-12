// Phantom Hourglass's faster sailing and hurt rumble (frontend/src/ph_assist.hpp), on a made-up memory.
#include <cstdio>
#include <map>

#include "ph_assist.hpp"

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                   \
        }                                                                                 \
    } while (0)

using namespace ph::assist;

struct Mem {
    std::map<uint32_t, uint32_t> w;
    Peek peek() {
        return [this](uint32_t a) { auto it = w.find(a & ~3u); return it == w.end() ? 0u : it->second; };
    }
    Poke poke() {
        return [this](uint32_t a, uint32_t v) { w[a & ~3u] = v; return true; };
    }
};

static void test_sail() {
    Mem m;
    SailBoost b;
    m.w[kPlayerPos] = 1000, m.w[kPlayerPos + 8] = uint32_t(-2000);
    b.step(true, 200, m.peek(), m.poke());  // (the first frame: nothing to compare with)
    CHECK(m.w[kPlayerPos] == 1000);
    m.w[kPlayerPos] = 1100, m.w[kPlayerPos + 8] = uint32_t(-2050);  // (the game's step: +100, -50)
    b.step(true, 200, m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 1200 && int32_t(m.w[kPlayerPos + 8]) == -2100);  // (2x: the step again)
    m.w[kPlayerPos] = 1300;  // (+100 from the boosted place)
    b.step(true, 150, m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 1350);
    m.w[kPlayerPos] = 90000;  // (a warp: left alone)
    b.step(true, 200, m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 90000);
    m.w[kPlayerPos] = 90100;  // (not sailing: left alone, and the next sailing frame starts afresh)
    b.step(false, 200, m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 90100);
    m.w[kPlayerPos] = 90200;
    b.step(true, 200, m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 90200);
    m.w[kPlayerPos] = 90300;  // (Normal: never)
    b.step(true, sail_percent(0), m.peek(), m.poke());
    CHECK(m.w[kPlayerPos] == 90300);
    CHECK(sail_percent(1) == 150 && sail_percent(2) == 200);
}

static void test_hurt() {
    Mem m;
    HurtRumble r;
    const uint32_t hearts = 0x02100000;
    m.w[kHearts] = hearts, m.w[kGameMode] = 2;
    m.w[hearts] = 12 | 12u << 16;  // (3 hearts of 3)
    CHECK(r.step(m.peek()).ms == 0);
    m.w[hearts] = 12 | 10u << 16;  // (half a heart lost)
    Pulse p = r.step(m.peek());
    CHECK(p.ms == 160 + 60 && p.lo == 0x6000 && p.hi == 0x3000);
    m.w[hearts] = 12 | 4u << 16;  // (a heart and a half)
    p = r.step(m.peek());
    CHECK(p.ms == 160 + 180 && p.lo == 0x9000);
    m.w[hearts] = 12 | 0u << 16;  // (fallen)
    p = r.step(m.peek());
    CHECK(p.ms == 600);
    m.w[hearts] = 12 | 12u << 16;  // (healed: nothing)
    CHECK(r.step(m.peek()).ms == 0);
    m.w[kGameMode] = 1;  // (the title: nothing, and the hearts are read afresh after)
    CHECK(r.step(m.peek()).ms == 0);
    m.w[kGameMode] = 2, m.w[hearts] = 12 | 8u << 16;
    CHECK(r.step(m.peek()).ms == 0);
    m.w[kHearts] = 0;  // (no hearts yet)
    CHECK(r.step(m.peek()).ms == 0);
    CHECK(kCannonPulse.ms == 120 && kCannonPulse.lo > 0x7000 && kCannonPulse.lo < 0x7400);
}

int main() {
    test_sail();
    test_hurt();
    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::puts("assist: all checks passed");
    return 0;
}
