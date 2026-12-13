// Phantom Tracks - the Single layout's pieces drawn from layer renders (single_layers.hpp): the message box cut out of
// the other screen and put over the field (LinkFarore's single.c, message_box and its placing; PH-PC-Recomp 4797c2a,
// GPL-2.0-or-later; rewritten for the GPU: drawn from the layer's texture, not copied).
#pragma once

#include <algorithm>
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

}  // namespace ntr
