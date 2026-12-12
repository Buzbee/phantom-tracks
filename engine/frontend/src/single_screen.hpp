// The Single screen layout: both DS screens made into one picture, scene by scene, as if the game had been made for
// one screen. The touch screen is the main view; the other screen becomes what it is for (a minimap in the field, a
// window beside the map, the other half of a tall view, the other page of a menu).
//
// The design and the scene rules are LinkFarore's (PH-PC-Recomp, docs/single-screen-design.md and
// runtime/src/single.c, GPL-2.0-or-later); this is a re-implementation for Phantom Tracks' presenter, which gets the
// two finished screens (not his per-layer renders), so each scene here is made of whole screens.
//
// No SDL and no GL: the frontend gives the window's size and what the frame is (tests/test_single_screen.cpp). The
// same function lays the scene out for drawing (game thread) and for input (the window's thread), so a click or a
// finger lands on what is seen: `views.bottom` is always where the touch screen is (to_ds maps through it).
#pragma once

#include <algorithm>

#include "layout.hpp"

namespace ntr {

enum class SingleScene {
    Field,     // the 3D on the touch screen (land, sea, dungeons): it fills the picture, wide; the top screen a minimap
    Touch,     // a vehicle with its own touch controls (Spirit Tracks' train): the Touch layout, unchanged
};

// What the frame is. `playing`: 1 the game is in play (not the title or file select), 0 not, -1 not known (a
// release whose game-mode address is not known: the screens decide alone).
struct SingleFrame {
    bool vehicle = false;   // a vehicle's touch controls are in use (ntr::pad::vehicle_mode)
    bool dual_3d = false;   // engine A alternates between the screens (3D on both): the touch screen alone for now
    int playing = -1;
    int wide_layer = 1;     // the screen engine A (the 3D) is on: 0 top, 1 touch
};

inline SingleScene single_scene(const SingleFrame& f) {
    if (f.vehicle || f.dual_3d) return SingleScene::Touch;
    if (f.playing == 0) return SingleScene::Touch;  // (menus: the touch screen for now)
    if (f.wide_layer == 1) return SingleScene::Field;
    // (3D on the top screen: the touch screen alone for now.)
    return SingleScene::Touch;
}

inline const char* single_scene_name(SingleScene s) {
    switch (s) {
        case SingleScene::Field: return "field";
        case SingleScene::Touch: return "touch";
    }
    return "?";
}

// The minimap's part of the top screen: the map without its parchment margin (his single.c: 6, 6, 244 x 170), in
// the DS picture's 0..1 texture coordinates.
constexpr float kSingleMapU0 = 6.0f / 256.0f, kSingleMapV0 = 6.0f / 192.0f;
constexpr float kSingleMapU1 = 250.0f / 256.0f, kSingleMapV1 = 176.0f / 192.0f;
constexpr float kSingleMapAspect = 244.0f / 170.0f;
constexpr float kSingleMapHeight = 0.34f;  // of the picture's height (his "Normal")

struct SingleViews {
    SingleScene scene = SingleScene::Field;
    Views views;          // .bottom: the touch screen; .top: the other screen when shown whole
    Rect picture;         // the main picture (Field: the touch screen; else all the panes together)
    Rect mini;            // Field: the minimap's place (the top screen's map), when mini_shown
    bool mini_shown = false;
    bool framed = false;  // the panes are framed (Map, Panels): the presenter draws a border round each
};

// `wide_extra`: the widescreen's extra DS pixels each side (0: 4:3), `wide_layer` as in Frame (2: both wide).
// `map_allowed`: the minimap may show now (not in dialogue or a cutscene). `at_sea`: Phantom Hourglass's sea, where
// the top-right corner is free and the minimap goes up.
inline SingleViews compute_single_views(float win_w, float win_h, SingleScene scene, int wide_extra, int wide_layer,
                                        bool map_allowed = true, bool at_sea = false) {
    SingleViews s;
    s.scene = scene;
    switch (scene) {
        case SingleScene::Field:
        case SingleScene::Touch: {
            s.views = compute_views(win_w, win_h, Layout::Bottom, false, wide_extra, wide_layer);
            s.picture = s.views.bottom;
            if (scene == SingleScene::Field && map_allowed && s.picture.h > 0) {
                const Rect& p = s.picture;
                const float h = p.h * kSingleMapHeight, w = h * kSingleMapAspect, m = p.h * 0.025f;
                s.mini = {p.x + p.w - w - m, p.y + p.h * (at_sea ? 0.035f : 0.185f), w, h};
                s.mini_shown = true;
            }
            break;
        }
    }
    return s;
}

}  // namespace ntr
