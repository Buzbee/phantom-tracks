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
    Map,       // the 3D on the top screen, the touch screen 2D (a map to draw on): the map at full height, the 3D beside
    Panels,    // no game being played (title, file select) or menus: both screens side by side, the touch screen right
    Stitched,  // 3D on both screens (one tall view the game splits between them): the two joined, top above bottom
    Story,     // a picture story (Phantom Hourglass's opening): the picture, its narration under it (see compute_single_views)
    Title,     // the title, its logo on the top screen: that screen alone over the whole window, the prompt lettered under
               // the logo; a tap anywhere is a tap on the (unseen) touch screen
    TitleJoined,  // the title over both screens (Spirit Tracks: the logo in the 3D): stitched, the prompt lettered
    Peek,      // the field's map looked at (the Map key hint): the top screen alone, as the Top layout; no touch screen
};

// What the frame is. `playing`: 1 the game is in play (not the title or file select), 0 not, -1 not known (a
// release whose game-mode address is not known: the screens decide alone).
struct SingleFrame {
    bool train = false;     // Spirit Tracks' train (its touch controls on the right edge: the minimap goes left)
    int title = 0;          // the title is up: 1 its logo on the top screen, 2 over both screens (the frontend's test)
    bool story = false;     // the game shows a picture story (the frontend's story test)
    bool dual_3d = false;   // engine A alternates between the screens (3D on both)
    int playing = -1;
    int wide_layer = 1;     // the screen engine A (the 3D) is on: 0 top, 1 touch
    bool peek = false;      // the player asked to look at the map (Field only)
};

inline SingleScene single_scene_of(const SingleFrame& f);

inline SingleScene single_scene(const SingleFrame& f) {
    const SingleScene s = single_scene_of(f);
    return s == SingleScene::Field && f.peek ? SingleScene::Peek : s;
}

inline SingleScene single_scene_of(const SingleFrame& f) {
    if (f.title == 1) return SingleScene::Title;
    if (f.title == 2) return SingleScene::TitleJoined;
    if (f.dual_3d) return SingleScene::Stitched;
    if (f.story) return SingleScene::Story;
    if (f.train) return SingleScene::Field;
    if (f.playing == 0) return SingleScene::Panels;
    if (f.wide_layer == 1) return SingleScene::Field;
    // (3D on the top screen while playing: the touch screen holds a map. Not known to be playing: the title's 3D
    // is on top too, so it is shown as panels.)
    return f.playing == 1 ? SingleScene::Map : SingleScene::Panels;
}

inline const char* single_scene_name(SingleScene s) {
    switch (s) {
        case SingleScene::Field: return "field";
        case SingleScene::Map: return "map";
        case SingleScene::Panels: return "panels";
        case SingleScene::Stitched: return "stitched";
        case SingleScene::Story: return "story";
        case SingleScene::Title: return "title";
        case SingleScene::TitleJoined: return "title (joined)";
        case SingleScene::Peek: return "map peek";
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
    bool touch_unseen = false;  // views.bottom is where touches go but is not drawn (Title: under the top screen)
    bool title_words = false;   // the title's prompt and copyright are lettered (Title, TitleJoined), at `words_y`
    float words_y = 0, copyright_y = 0;  // (window pixels: the prompt's top, the copyright line's)
};

// `wide_extra`: the widescreen's extra DS pixels each side (0: 4:3), `wide_layer` as in Frame (2: both wide).
// `map_allowed`: the minimap may show now (not in dialogue or a cutscene). `at_sea`: Phantom Hourglass's sea, where
// the top-right corner is free and the minimap goes up. `map_left`: Spirit Tracks' train, whose gear lever and whistle
// own the right edge: the minimap sits on the left, under the hearts.
inline SingleViews compute_single_views(float win_w, float win_h, SingleScene scene, int wide_extra, int wide_layer,
                                        bool map_allowed = true, bool at_sea = false, bool map_left = false) {
    SingleViews s;
    s.scene = scene;
    const float top_w = 256.0f + (wide_layer != 1 ? 2.0f * float(wide_extra) : 0.0f);
    const float touch_w = 256.0f + (wide_layer != 0 ? 2.0f * float(wide_extra) : 0.0f);
    switch (scene) {
        case SingleScene::Story:
            // layout.hpp's story view: the picture (the touch screen's 256 pixels) with the narration's band of the
            // top screen under it.
            s.views = compute_story_views(win_w, win_h);
            s.picture = s.views.bottom;
            break;
        case SingleScene::Field: {
            s.views = compute_views(win_w, win_h, Layout::Bottom, false, wide_extra, wide_layer);
            s.picture = s.views.bottom;
            if (s.picture.h > 0) {  // (its place even when it is not shown: the key hints go beside it)
                const Rect& p = s.picture;
                const float h = p.h * kSingleMapHeight, w = h * kSingleMapAspect, m = p.h * 0.025f;
                s.mini = {map_left ? p.x + m : p.x + p.w - w - m, p.y + p.h * (at_sea ? 0.035f : 0.185f), w, h};
                s.mini_shown = map_allowed;
            }
            break;
        }
        case SingleScene::Peek:
            s.views = compute_views(win_w, win_h, Layout::Top, false, wide_extra, wide_layer);
            s.picture = s.views.top;
            break;
        case SingleScene::Stitched:
        case SingleScene::TitleJoined:
            s.views = compute_views(win_w, win_h, Layout::Both, false, wide_extra, 2);
            s.picture = {s.views.top.x, s.views.top.y, std::max(s.views.top.w, s.views.bottom.w),
                         s.views.top.h + s.views.bottom.h};
            if (scene == SingleScene::TitleJoined) {  // (over the lower screen, where the DS's own words were)
                s.title_words = true;
                s.words_y = s.picture.y + s.picture.h * 0.80f;
                s.copyright_y = s.picture.y + s.picture.h * 0.93f;
            }
            break;
        case SingleScene::Title: {
            // The top screen (the logo over its sky; with two-screen 3D its wide picture) covering the window, as
            // LinkFarore's title view does; the touch screen, unseen, covering it the same way, for taps. The prompt
            // under the logo, the copyright line at the bottom (his draw_title_words: 0.735 and 0.885 of the height).
            // (Covering when the shapes are near: a wide picture in a 16:9 window. A 4:3 picture in a wide window would
            // lose a quarter of its height, the logo with it: it is fitted to the height instead.)
            const float w = 256.0f + 2.0f * float(wide_extra);
            const float shape = win_h > 0 ? (win_w / win_h) / (w / 192.0f) : 1.0f;
            const float sc = shape > 1.0f / 1.2f && shape < 1.2f ? std::max(win_w / w, win_h / 192.0f)
                                                               : std::min(win_w / w, win_h / 192.0f);
            Views& v = s.views;
            v.top_shown = v.bottom_shown = true;
            v.top = {(win_w - w * sc) / 2, (win_h - 192.0f * sc) / 2, w * sc, 192.0f * sc};
            v.bottom = v.top;
            s.picture = {0, 0, win_w, win_h};
            s.touch_unseen = true;
            s.title_words = true;
            s.words_y = win_h * 0.735f;
            s.copyright_y = win_h * 0.885f;
            break;
        }
        case SingleScene::Map: {
            // The map at full height on the left (at least a quarter of the width left for the column); the 3D framed
            // in the column to its right, centred.
            const float sc = std::max(0.0f, std::min(win_h / 192.0f, 0.75f * win_w / touch_w));
            const float mw = touch_w * sc, mh = 192.0f * sc;
            Views& v = s.views;
            v.bottom_shown = v.top_shown = true;
            v.bottom = {0, (win_h - mh) / 2, mw, mh};
            const float col = win_w - mw, gap = std::min(col, win_h) * 0.06f;
            const float cs = std::max(0.0f, std::min((col - 2 * gap) / top_w, (win_h - 2 * gap) / 192.0f));
            const float tw = top_w * cs, th = 192.0f * cs;
            v.top = {mw + (col - tw) / 2, (win_h - th) / 2, tw, th};
            s.picture = {0, 0, win_w, win_h};
            s.framed = true;
            break;
        }
        case SingleScene::Panels: {
            // The other screen on the left, the touch screen on the right, each as large as fits, a small gap between.
            const float gap = win_h * 0.03f;
            const float sc = std::max(0.0f, std::min((win_w - 3 * gap) / (top_w + touch_w), (win_h - 2 * gap) / 192.0f));
            const float h = 192.0f * sc, lw = top_w * sc, rw = touch_w * sc;
            const float x = (win_w - lw - rw - gap) / 2, y = (win_h - h) / 2;
            Views& v = s.views;
            v.top_shown = v.bottom_shown = true;
            v.top = {x, y, lw, h};
            v.bottom = {x + lw + gap, y, rw, h};
            s.picture = {x, y, lw + gap + rw, h};
            s.framed = true;
            break;
        }
    }
    return s;
}

// The message box over the field (his single.c): `w` x `h` DS pixels (its mirrored rows included), at the top of the
// picture, a little under reading size (0.8 of the picture's DS scale), at most 62% of its width, centred.
inline Rect place_message_box(const Rect& picture, int w, int h) {
    if (w <= 0 || h <= 0 || picture.h <= 0) return {};
    float s = picture.h / 192.0f * 0.8f;
    if (float(w) * s > picture.w * 0.62f) s = picture.w * 0.62f / float(w);
    return {picture.x + (picture.w - float(w) * s) / 2, picture.y + picture.h * 0.10f, float(w) * s, float(h) * s};
}

// The key hints beside the field's minimap (his single.c, draw_field_hud): "Map" and "Hide" ("Show" when it is off),
// stacked, `h` high, right-aligned just left of the minimap's top-left corner; with the minimap on the left (the train)
// left-aligned to its right. Off, they go into the picture's corner instead. Widths `w_map`, `w_hide`.
struct MiniHintRects {
    Rect map, hide;
};
inline MiniHintRects place_mini_hints(const SingleViews& s, bool mini_on, float w_map, float w_hide, float h) {
    MiniHintRects r;
    const Rect& m = s.mini;
    const Rect& p = s.picture;
    if (m.w <= 0 || p.h <= 0) return r;
    const float gap = h * 0.22f, wmax = std::max(w_map, w_hide), corner = p.h * 0.025f;
    const bool left = m.x + m.w / 2 < p.x + p.w / 2;
    float x;  // (the column's left edge, wmax wide)
    if (left) x = mini_on ? m.x + m.w + gap : p.x + corner;
    else x = mini_on ? m.x - gap - wmax : p.x + p.w - corner - wmax;
    const float a = left ? x : x + wmax - w_map, b = left ? x : x + wmax - w_hide;
    r.map = {a, m.y, w_map, h};
    r.hide = {b, m.y + h + gap, w_hide, h};
    return r;
}

// The key hints a click or a tap can press (his single_click's hit list): drawn by the game thread, read by the
// window's thread before a press goes to the touch screen.
enum class HintAction { None, Map, Hide };
struct HintHits {
    static constexpr int kMax = 8;
    Rect rect[kMax];
    HintAction action[kMax] = {};
    int count = 0;
    void clear() { count = 0; }
    void add(const Rect& r, HintAction a) {
        if (count < kMax && r.w > 0 && r.h > 0) rect[count] = r, action[count] = a, count++;
    }
    HintAction at(float x, float y) const {
        for (int i = count - 1; i >= 0; i--)
            if (rect[i].contains(x, y)) return action[i];
        return HintAction::None;
    }
};

}  // namespace ntr
