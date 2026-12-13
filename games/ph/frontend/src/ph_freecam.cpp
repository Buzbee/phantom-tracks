// The free camera (ph_freecam.hpp). Ported from LinkFarore's PH-PC-Recomp (commit 4797c2a), runtime/src/assist.c.
#include "ph_freecam.hpp"

#include <cmath>

#include "ntr/recomp.h"

namespace ph::freecam {

namespace {
FreeCam g_state;
bool g_enabled = false;
float g_applied = 0;  // the turn on the active camera (applied_yaw)
}  // namespace

FreeCam& state() { return g_state; }
void set_enabled(bool on) { g_enabled = on; }
bool enabled() { return g_enabled; }
float applied_yaw() { return g_enabled ? g_applied : 0.0f; }

}  // namespace ph::freecam

// Overlay 0 0x02087040 (AZEE): the camera's update, after it ran (args[0]: the camera).
extern "C" void ph_camera_update(NtrCpu* c, const uint32_t* args) {
    using namespace ph::freecam;
    const FreeCam& fc = g_state;
    const uint32_t cam = args[0];
    if (!g_enabled || !detail::in_ram(cam)) return;
    const Peek peek = [c](uint32_t a) { return ntr_rd32(c, a); };
    if (cam != active_camera(peek)) return;
    g_applied = 0;
    if (fc.weight() < 0.002f) return;
    // only the controller that ran in play (a scene that hands the camera to another, a cutscene's, is left as the
    // game frames it)
    if (fc.has_ctrl() && ntr_rd32(c, cam + 0x160) != fc.ctrl()) return;
    float p[3], l[3], np[3];
    for (int i = 0; i < 3; i++)
        p[i] = detail::q12(ntr_rd32(c, cam + 0x260 + 4 * i)), l[i] = detail::q12(ntr_rd32(c, cam + 0x26C + 4 * i));
    int32_t m[12];
    const float yaw = fc.yaw() * fc.weight();
    if (!orbit(p, l, yaw, fc.height() * fc.weight(), np, m)) return;
    g_applied = yaw;
    for (int k = 0; k < 12; k++) ntr_wr32(c, cam + 0x1C + 4 * k, uint32_t(m[k]));
    for (int i = 0; i < 3; i++) ntr_wr32(c, cam + 0x260 + 4 * i, uint32_t(detail::to_q12(np[i])));
}

// ldrsh rN, [r0, #0x26] (r0: the camera + 0x200), the camera's angle: the free camera's turn goes with it.
static int load_camera_angle(NtrCpu* c, int reg) {
    const float yaw = ph::freecam::applied_yaw();
    if (yaw == 0) return 0;
    const int angle = int(ntr_rd16(c, c->r[0] + 0x26)) + ph::freecam::game_angle(yaw);
    c->r[reg] = uint32_t(int32_t(int16_t(angle & 0xFFFF)));
    return 1;
}

// Overlay 0 0x020B7BA4 (AZEE), PlayerControl's touch: the game adds the angle to the stylus's way from Link on the screen.
extern "C" int ph_freecam_touch_angle(NtrCpu* c) { return load_camera_angle(c, 5); }

// Main 0x0202B988 and 0x0202B998 (AZEE), a touch on a point of the world (someone to talk to, a thing to lift)? The area
// it takes is laid out square to the camera: without the turn it shrinks to nothing a quarter turn round.
extern "C" int ph_freecam_point_angle(NtrCpu* c) { return load_camera_angle(c, 0); }
