// Phantom Hourglass's small helpers that read or change the game's state once a frame (game thread, Host::on_frame):
// faster sailing (the "Sailing speed" setting) and the controller's rumble when Link is hurt (the "Rumble" setting).
// Pure: the game's memory through `peek` / `poke` (tests/test_assist.cpp).
//
// Ported from LinkFarore's PH-PC-Recomp (commit 4797c2a): runtime/src/assist.c sail_boost, and
// runtime/src/frontend_sdl.c rumble_frame's hearts. The addresses are its, for the USA release (AZEE); the Europe
// release's are not known, so main.cpp runs neither there.
#pragma once

#include <cstdint>
#include <functional>

namespace ph::assist {

using Peek = std::function<uint32_t(uint32_t)>;
using Poke = std::function<bool(uint32_t, uint32_t)>;

constexpr uint32_t kPlayerPos = 0x027E0F94;  // gPlayerPos: x, y, z (Q12); at sea, the ship's (the ship follows it)
constexpr uint32_t kGameMode = 0x027E0618;   // 2: in the game (not the title or the file screen)
constexpr uint32_t kHearts = 0x027E0FBC;     // -> +0 most, +2 now (quarter hearts, 16 bits each)

// The setting's 0 Normal, 1 1.5x, 2 2x, as percent.
constexpr int sail_percent(int setting) { return setting == 2 ? 200 : setting == 1 ? 150 : 100; }

// Faster sailing: each frame the ship sails, the game's own step is added again in part, so it covers more sea at
// the same handling; big jumps (a warp, docking) are left alone.
class SailBoost {
public:
    void step(bool sailing, int percent, const Peek& peek, const Poke& poke) {
        int32_t x = int32_t(peek(kPlayerPos)), z = int32_t(peek(kPlayerPos + 8));
        if (sailing && have_ && percent > 100) {
            const int32_t dx = x - px_, dz = z - pz_;
            if (dx > -4096 && dx < 4096 && dz > -4096 && dz < 4096 && (dx || dz)) {
                x += int32_t(int64_t(dx) * (percent - 100) / 100);
                z += int32_t(int64_t(dz) * (percent - 100) / 100);
                poke(kPlayerPos, uint32_t(x)), poke(kPlayerPos + 8, uint32_t(z));
            }
        }
        px_ = x, pz_ = z, have_ = sailing;
    }

private:
    bool have_ = false;
    int32_t px_ = 0, pz_ = 0;
};

// A rumble: low and high motor strength (0..0xFFFF) for `ms` milliseconds; ms 0: none.
struct Pulse {
    uint16_t lo = 0, hi = 0;
    uint32_t ms = 0;
};

// The cannon's shot: 45% for 120 ms.
constexpr Pulse kCannonPulse{uint16_t(45 * 0xFFFF / 100), uint16_t(45 * 0xFFFF / 100), 120};

// Link hurt: harder for more hearts lost, long when he falls.
class HurtRumble {
public:
    Pulse step(const Peek& peek) {
        Pulse p;
        const uint32_t pm = peek(kHearts);
        if (peek(kGameMode) != 2 || pm < 0x02000000u || pm >= 0x02400000u) {
            last_ = -1;
            return p;
        }
        const int most = half(peek, pm), now = half(peek, pm + 2);
        if (last_ >= 0 && now < last_ && most > 0 && most <= 80) {
            const int d = last_ - now;  // (quarter hearts)
            p.lo = uint16_t(d >= 8 ? 0xC000 : d >= 4 ? 0x9000 : 0x6000);
            p.hi = uint16_t(p.lo / 2);
            p.ms = now == 0 ? 600u : uint32_t(160 + 30 * (d > 8 ? 8 : d));
        }
        last_ = now;
        return p;
    }

private:
    static int half(const Peek& peek, uint32_t a) { return int((peek(a & ~3u) >> (8 * (a & 2))) & 0xFFFF); }
    int last_ = -1;
};

}  // namespace ph::assist
