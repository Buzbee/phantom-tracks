// Phantom Tracks - the Single layout's pieces drawn from layer renders (single_layers.hpp): the message box cut out of
// the other screen and put over the field (LinkFarore's single.c, message_box and its placing; PH-PC-Recomp 4797c2a,
// GPL-2.0-or-later; rewritten for the GPU: drawn from the layer's texture, not copied).
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "gl_present.hpp"
#include "single_layers.hpp"
#include "single_screen.hpp"

namespace ntr {

// The rows of the first and last HD line on `layer` (DS pixels; -1 when none): where a message's lines are when the
// game's own letters are not drawn.
inline void hd_text_rows(int layer, int* first, int* last) {
    static thread_local std::vector<HdGlyph> glyphs;
    glyphs.clear();
    game::hd_text_draw_list(layer, glyphs);
    *first = *last = -1;
    for (const HdGlyph& g : glyphs) {
        const int top = int(g.ds_y) + 2, bottom = int(g.ds_y + g.baseline);
        *first = *first < 0 ? top : std::min(*first, top);
        *last = std::max(*last, bottom);
    }
}

// The Single layout's message box, kept by the game thread: the job it reads, the box found in its last picture.
struct SingleMessage {
    LayerJob job;
    MessageBoxFinder finder;
    MessageBoxCut cut;
    bool shown = false;
    // Once a game frame, in the Field scene: asks for the other screen's picture (2D, no backdrop, read back) and looks
    // for a message in the one this frame brought. Outside Field (or software renderer) none.
    void update(LayerWants& wants, const Frame& frame, bool field, bool count_game_frame) {
        if (!field || !frame.gl_texture) {
            shown = false;
            return;
        }
        job = LayerJob{engine_of_screen(0, frame.wide_layer), LayerJob::ALL, false, false, true};
        wants.add(job);
        if (!count_game_frame) return;
        int width = 0;
        const uint32_t* px = find_layer_pixels(frame, job, &width);
        shown = false;
        if (px && classify_top(px, width) == TopKind::Text) {
            int first = -1, last = -1;
            hd_text_rows(0, &first, &last);
            cut = finder.find(px, width, first, last);
            shown = cut.ok;
        }
    }
    Rect place(const Rect& picture) const { return place_message_box(picture, cut.w, cut.h + cut.extra); }
};

// Draws the box `cut` of the screen-0 layer picture `job` at `where` (place_message_box), its mirrored rows under it,
// and the screen's HD letters placed with it, kept to the box. `top_extra`: the widescreen extra of that screen's
// picture (0 unless engine A is on it). False when the frame has no such picture (nothing drawn).
inline bool draw_message_box(GlPresenter& gl, const Frame& frame, const LayerJob& job, const MessageBoxCut& cut,
                             const Rect& where, bool smooth, int top_extra) {
    const int index = find_layer(frame, job);
    if (index < 0 || !cut.ok || where.w <= 0) return false;
    const float s = where.w / float(cut.w);
    const float u0 = float(cut.x0) / 256.0f, u1 = float(cut.x0 + cut.w) / 256.0f;
    const float v0 = float(cut.y0) / 192.0f, v1 = float(cut.y0 + cut.h) / 192.0f;
    const Rect box{where.x, where.y, where.w, float(cut.h) * s};
    if (!gl.layer(frame, index, box, smooth, false, u0, v0, u1, v1, 0.98f)) return false;
    if (cut.extra > 0)  // (the top rows upside down: the lower border)
        gl.layer(frame, index, {where.x, box.y + box.h, where.w, float(cut.extra) * s}, smooth, false, u0,
                 float(cut.y0 + cut.extra) / 192.0f, u1, v0, 0.98f);
    const float e = float(top_extra);
    const Rect whole{where.x - (float(cut.x0) + e) * s, where.y - float(cut.y0) * s, (256.0f + 2 * e) * s, 192.0f * s};
    gl.draw_hd_text(0, whole, top_extra, nullptr, 0, &box);
    return true;
}

// A key hint (his pill): a dark rounded box `h` high with the control's keycap (`key`; none when empty: a tap on it)
// and what it does. Returns the width (with `draw` false, only that).
inline float hint_pill(GlPresenter& gl, float x, float y, float h, const std::string& key, const std::string& word,
                       float alpha = 1.0f, bool draw = true) {
    const float pad = h * 0.2f, cap = h * 0.36f, kcap = h * 0.30f, kh = h * 0.70f;
    const float kw = key.empty() ? 0.0f : gl.label(0, 0, kcap, key, 0, 0, 0, 0, 1, false) + h * 0.36f;
    const float ww = gl.label(0, 0, cap, word, 0, 0, 0, 0, 1, false);
    const float w = pad + (kw > 0 ? kw + pad : 0.0f) + ww + pad;
    if (!draw || ww <= 0) return ww > 0 ? w : 0.0f;
    const auto a = [&](uint32_t argb) { return (uint32_t(float(argb >> 24) * alpha) << 24) | (argb & 0xFFFFFFu); };
    gl.round_box({x, y, w, h}, h * 0.3f, a(0xC81B1D24u));
    float cx = x + pad;
    if (kw > 0) {
        const float ky = y + (h - kh) / 2;
        gl.round_box({cx, ky + kh * 0.08f, kw, kh}, kh * 0.22f, a(0xBE15130Fu));
        gl.round_box({cx, ky, kw, kh * 0.92f}, kh * 0.22f, a(0xFFEDE6D2u));
        gl.label(cx + h * 0.18f, ky + (kh * 0.92f - kcap) / 2, kcap, key, 0xFF2A241Au, 0, 0, 0, alpha);
        cx += kw + pad;
    }
    gl.label(cx, y + (h - cap) / 2, cap, word, 0xFFF6F1E4u, 0, 0, 0, alpha);
    return w;
}

// The controls the key hints name (the window's thread works them out, as the title's Start): "" for none (touch:
// the hint is tapped). `act`: the A button's name with Button actions (the action prompt's "Space Read").
struct HintKeys {
    std::string map, hide, act;
    bool operator==(const HintKeys&) const = default;
};

// The field's key hints beside its minimap: "Map" (look at the map) and "Hide" / "Show" (the minimap), their places
// added to `hits`. `mini_on`: the player's minimap setting.
inline void draw_mini_hints(GlPresenter& gl, const SingleViews& s, bool mini_on, const HintKeys& keys, HintHits& hits) {
    const float h = s.picture.h * 0.062f;
    if (h <= 0 || s.mini.w <= 0) return;
    const char* word = mini_on ? "Hide" : "Show";
    const float wm = hint_pill(gl, 0, 0, h, keys.map, "Map", 1, false);
    const float wh = hint_pill(gl, 0, 0, h, keys.hide, word, 1, false);
    if (wm <= 0) return;  // (no HD font)
    const MiniHintRects r = place_mini_hints(s, mini_on && s.mini_shown, wm, wh, h);
    const float alpha = mini_on && s.mini_shown ? 0.9f : 0.75f;
    hint_pill(gl, r.map.x, r.map.y, h, keys.map, "Map", alpha);
    hint_pill(gl, r.hide.x, r.hide.y, h, keys.hide, word, alpha);
    hits.add(r.map, HintAction::Map);
    hits.add(r.hide, HintAction::Hide);
}

}  // namespace ntr
