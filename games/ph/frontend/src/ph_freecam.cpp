// The free camera (ph_freecam.hpp). Ported from LinkFarore's PH-PC-Recomp (commit 4797c2a), runtime/src/assist.c.
#include "ph_freecam.hpp"

#include <cmath>

#include "ntr/recomp.h"

namespace ph::freecam {

namespace {
FreeCam g_state;
bool g_enabled = false;
}  // namespace

FreeCam& state() { return g_state; }
void set_enabled(bool on) { g_enabled = on; }
bool enabled() { return g_enabled; }

}  // namespace ph::freecam

// Overlay 0 0x02087040 (AZEE): the camera's update, after it ran (args[0]: the camera).
extern "C" void ph_camera_update(NtrCpu* c, const uint32_t* args) {
    using namespace ph::freecam;
    const FreeCam& fc = g_state;
    const uint32_t cam = args[0];
    if (!g_enabled || fc.weight() < 0.002f || !detail::in_ram(cam)) return;
    const Peek peek = [c](uint32_t a) { return ntr_rd32(c, a); };
    if (cam != active_camera(peek)) return;
    // only the controller that ran in play (a scene that hands the camera to another, a cutscene's, is left as the
    // game frames it)
    if (fc.has_ctrl() && ntr_rd32(c, cam + 0x160) != fc.ctrl()) return;
    float p[3], l[3], np[3];
    for (int i = 0; i < 3; i++)
        p[i] = detail::q12(ntr_rd32(c, cam + 0x260 + 4 * i)), l[i] = detail::q12(ntr_rd32(c, cam + 0x26C + 4 * i));
    int32_t m[12];
    if (!orbit(p, l, fc.yaw() * fc.weight(), fc.height() * fc.weight(), np, m)) return;
    for (int k = 0; k < 12; k++) ntr_wr32(c, cam + 0x1C + 4 * k, uint32_t(m[k]));
    for (int i = 0; i < 3; i++) ntr_wr32(c, cam + 0x260 + 4 * i, uint32_t(detail::to_q12(np[i])));
}
