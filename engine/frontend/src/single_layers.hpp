// The Single screen layout's layer renders (ntr::LayerJob): which pictures of chosen 2D layers it asks the runtime to
// make with the next frame, and finding them in the frame that has them.
//
// Each frame the layout decides what it will want next (LayerWants), from the frame it just laid out: the pictures come
// with the next frame, as LinkFarore's single.c asks for its layer jobs one frame ahead (request_jobs; PH-PC-Recomp,
// GPL-2.0-or-later). A scene draws a piece from a picture only when the frame has it (find_layer): with the software
// renderer, or on the first frame of a scene, there is none and the scene falls back to whole screens.
//
// No GL and no SDL (tests/test_single_layers.cpp).
#pragma once

#include <algorithm>

#include "ntr/runtime.hpp"

namespace ntr {

// The engine shown on a screen: `wide_layer` (Frame::wide_layer, the screen engine A is on: 0 top, 1 touch).
inline int engine_of_screen(int screen, int wide_layer) { return screen == wide_layer ? 0 : 1; }

// The 2D engines' registers (Frame::dispcnt, bgcnt) as a scene reads them.
inline bool engine_has_3d(const Frame& f, int engine) { return engine == 0 && (f.dispcnt[0] & 8u) != 0; }
inline bool bg_on(const Frame& f, int engine, int bg) { return (f.dispcnt[engine & 1] >> (8 + bg)) & 1u; }
inline int bg_priority(const Frame& f, int engine, int bg) { return f.bgcnt[engine & 1][bg & 3] & 3; }
// The backdrop of a 2D screen: its lowest-priority background that is on (the DS draws it under everything, a menu's
// parchment or wood); -1 if none. (The 3D of engine A is not a background here.) His single.c `bg_layer`.
inline int backdrop_bg(const Frame& f, int engine) {
    int best = -1, prio = -1;
    for (int bg = 0; bg < 4; bg++) {
        if (!bg_on(f, engine, bg) || (bg == 0 && engine_has_3d(f, engine))) continue;
        if (bg_priority(f, engine, bg) >= prio) {
            prio = bg_priority(f, engine, bg);
            best = bg;
        }
    }
    return best;
}
// MASTER_BRIGHT as a colour factor (the layer jobs are made before the screens' fade): 1 none, 0 faded out. `white`
// says which way (brightness up fades to white).
inline float master_fade(const Frame& f, int engine, bool* white = nullptr) {
    const uint16_t mb = f.master_bright[engine & 1];
    const int mode = mb >> 14, k = std::min(16, int(mb & 31));
    if (white) *white = mode == 1;
    return (mode == 1 || mode == 2) ? 1.0f - float(k) / 16.0f : 1.0f;
}

// ---- what a picture shows (LayerJob::cpu pixels, 1x, `width` x 192) ----

// The share (0..1) of the DS's 256 columns (the middle of a wide picture) that the picture's not see-through pixels
// cover, every other pixel sampled. (LinkFarore's a_2d_coverage.)
inline float opaque_share(const uint32_t* px, int width) {
    if (!px || width < 256) return 0.0f;
    const int x0 = (width - 256) / 2;
    int n = 0;
    for (int y = 0; y < 192; y += 2)
        for (int x = 0; x < 256; x += 2) n += (px[size_t(y) * size_t(width) + size_t(x0 + x)] >> 24) != 0;
    return float(n) / float(128 * 96);
}

// The title, its logo on the top screen over the sky (Phantom Hourglass): engine A's 2D there, without its 3D, covers
// part of the screen (3-70 %); the opening at sea before the title, the same two-screen 3D, has none.
inline bool title_logo_share(float share) { return share >= 0.03f && share <= 0.70f; }
// The title's banner (Spirit Tracks: "Touch the screen" and the copyright line are about 46 sprites, the opening
// flight before it has few), shown on an engine not faded out. (LinkFarore's single.c, place_one_camera: 20 or more.)
inline bool title_banner(const Frame& f) {
    for (int e = 0; e < 2; e++)
        if (f.obj_count[e] >= 20 && master_fade(f, e) >= 0.75f) return true;
    return false;
}

// Something seen in some frames (a picture drawn every other frame, a test only possible on alternate ones): on until
// `hold` frames have passed without it.
class Recently {
public:
    void frame(bool seen) { since_ = seen ? 0 : std::min(since_ + 1, 1 << 20); }
    void skip() { since_ = std::min(since_ + 1, 1 << 20); }  // (a frame that could not tell)
    bool on(int hold) const { return since_ < hold; }
    void reset() { since_ = 1 << 20; }

private:
    int since_ = 1 << 20;
};

// The jobs wanted for the next frame, each once, at most kMaxLayerJobs (more are dropped).
class LayerWants {
public:
    void clear() { n_ = 0; }
    // Adds `job` (nothing if it is already there or the list is full); false if it could not be added.
    bool add(const LayerJob& job) {
        for (int i = 0; i < n_; i++)
            if (jobs_[i] == job) return true;
        if (n_ >= kMaxLayerJobs) return false;
        jobs_[n_++] = job;
        return true;
    }
    int count() const { return n_; }
    const LayerJob* jobs() const { return jobs_; }
    bool operator==(const LayerWants& o) const {
        if (n_ != o.n_) return false;
        for (int i = 0; i < n_; i++)
            if (jobs_[i] != o.jobs_[i]) return false;
        return true;
    }
    bool operator!=(const LayerWants& o) const { return !(*this == o); }

private:
    LayerJob jobs_[kMaxLayerJobs]{};
    int n_ = 0;
};

// The index of the frame's picture of `job` (Frame::layer), drawn this frame; -1 if it has none.
inline int find_layer(const Frame& f, const LayerJob& job) {
    for (int i = 0; i < f.layer_count && i < kMaxLayerJobs; i++)
        if (f.layer[i].job == job && f.layer[i].gl_texture && f.layer[i].width > 0) return i;
    return -1;
}
// Its pixels at 1x (LayerJob::cpu, from the frame before), and their width; null if none yet.
inline const uint32_t* find_layer_pixels(const Frame& f, const LayerJob& job, int* width) {
    for (int i = 0; i < f.layer_count && i < kMaxLayerJobs; i++)
        if (f.layer[i].job == job && f.layer[i].pixels) {
            if (width) *width = f.layer[i].pixels_width;
            return f.layer[i].pixels;
        }
    return nullptr;
}

// Sends the wants to the runtime when they change (asking is cheap, but the runtime resets its reads on a change).
class LayerRequester {
public:
    template <class Runtime>
    void send(Runtime& rt, const LayerWants& w) {
        if (sent_ && w == last_) return;
        rt.set_layer_jobs(w.jobs(), w.count());
        last_ = w;
        sent_ = true;
    }
    template <class Runtime>
    void stop(Runtime& rt) {
        if (sent_ && last_.count() == 0) return;
        last_.clear();
        rt.set_layer_jobs(nullptr, 0);
        sent_ = true;
    }

private:
    LayerWants last_;
    bool sent_ = false;
};

}  // namespace ntr
