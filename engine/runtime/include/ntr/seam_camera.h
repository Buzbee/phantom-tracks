// The seam camera: a scene the DS splits over both screens (boss fights, some cutscenes: the game draws the top
// screen's view one frame and the touch screen's the next) shown in the Single layout as ONE 3D picture.
//
// One screen's view (screen `k`: 0 top, 1 touch) is widened by `s` and moved by `cy` screen heights towards the other
// screen, so that it takes in both: in clip space x' = x / s and y' = (y - c * w) / s, with c = +cy when the touch
// screen's view is used (moved up) and -cy for the top screen's (moved down). The geometry engine's clip matrix is
// rewritten so (melonDS GPU3D.cpp, engine/third_party/CMakeLists.txt), and the game's box and position tests see the
// same matrix, so its own culling follows the wider view. Only that screen's list is drawn: the other screen's 3D
// renders are skipped (melonDS GPU.cpp), so engine A's 3D always holds this view.
//
// The design is LinkFarore's (PH-PC-Recomp runtime/src/gpu3d.c `update_clip`, `g_3d_skip_parity`; single.c, the
// SEAM CAMERA block; GPL-2.0-or-later); this is a re-implementation for melonDS. His "union" (both screens' lists
// merged through a fitted 4x4 map) is not here: see games/ph/NOTICE.md.
//
// Plain C (melonDS's patched sources include it; so do the frontends and tests/test_seam_camera.cpp).
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The view the game thread asks for (set between frames; read by the geometry engine): `k` -1 off, else the screen
// whose list is drawn; `s` and `cy` in 20.12 fixed point. melonDS keeps them (GPU3D.cpp).
extern int ffcc_seam_k;
extern int32_t ffcc_seam_s, ffcc_seam_cy;

// The clip matrix (melonDS's layout: m[row * 4 + column], column 0 x, 1 y, 3 w; 20.12) moved to the seam camera's view.
static inline void ffcc_seam_clip(int32_t* m, int32_t s, int32_t cy, int k) {
    if (s < 0x400) s = 0x400;  // (at least a quarter: never a division by zero)
    const int64_t c = k ? (int64_t)cy : -(int64_t)cy;
    for (int r = 0; r < 4; r++) {
        int32_t* row = m + r * 4;
        row[0] = (int32_t)(((int64_t)row[0] * 4096) / s);
        row[1] = (int32_t)(((int64_t)row[1] * 4096 - c * (int64_t)row[3]) / s);
    }
}

// Which 3D renders are made. The render starting now (VCount 215) is shown in the next frame, on the screen engine A
// is on then (POWCNT1 bit 15, `swap` 1: the top). The game sets that during VBlank, and with the recompiled ARM9 it may
// do so before or after the render starts; so each render's guess is checked against the screen engine A showed it on,
// and after 3 wrong guesses in a row the guess is turned round.
typedef struct {
    int flip;    // the guess is the other screen
    int last;    // the screen the last render was guessed for (-1: none)
    int misses;  // wrong guesses in a row
} FfccSeamSkip;

// `swap_now`: POWCNT1's swap bit now; `swap_drawn`: the one the frame just shown was drawn with. 1: make this render.
static inline int ffcc_seam_render(FfccSeamSkip* st, int k, int swap_now, int swap_drawn) {
    if (k < 0) {
        st->last = -1, st->misses = 0;
        return 1;
    }
    if (st->last >= 0) {
        const int drawn = swap_drawn ? 0 : 1;
        st->misses = drawn != st->last ? st->misses + 1 : 0;
        if (st->misses >= 3) st->flip ^= 1, st->misses = 0;
    }
    const int screen = (swap_now ? 0 : 1) ^ st->flip;
    st->last = screen;
    return screen == k;
}

#ifdef __cplusplus
}
#endif
