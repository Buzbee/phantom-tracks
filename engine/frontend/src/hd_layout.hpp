// HD dialogue letters at the HD font's own widths (#271). The game lays each line out for its DS font, whose letters
// are wide-set; drawn in a narrower TrueType font at those places, the letters stood apart. So each line is laid out
// again: its letters one after another at the HD font's advances (with kerning), a word gap the HD font's space, and
// the line kept where the game put it: its start, or its middle (a centred line), or its end (a right-aligned one).
// A line never comes out wider than the game's: one that would is squeezed to fit. No OpenGL and no font here
// (tests/test_hd_layout.cpp): the presenter gives each letter's advance in DS pixels.
#pragma once

#include <cmath>
#include <vector>

#include "hd_text.hpp"

namespace ntr::hd_layout {

// A gap this wide (DS pixels) between one letter's pen step and the next letter's pen is a space. (Pens, not slots: a
// DS letter like i, ! or ? starts well into its slot, which is no space.)
constexpr float kSpaceGap = 1.0f;
// A line this far (DS pixels) from its box's left edge, with about as much room on its right, is centred; this far
// from the left with its end at the box's right edge is right-aligned.
constexpr float kAlignedAway = 12.0f;
constexpr float kAlignSlack = 4.0f;

inline bool same_line(const HdGlyph& a, float ax, const HdGlyph& b, float bx) {
    return std::fabs(a.ds_y - b.ds_y) < 0.5f && a.cell_h == b.cell_h && a.box_x0 == b.box_x0 &&
           a.box_y0 == b.box_y0 && a.box_x1 == b.box_x1 && a.box_y1 == b.box_y1 && bx > ax;
}

// `xs`: each letter's DS x (its slot's left, after any HUD move). `adv`: its HD advance in DS pixels (kerning with
// the next letter included). `space`: the HD font's space in DS pixels, at a line's cell height of 16 (scaled for
// others). `out`: the left of each letter's HD advance box, in DS pixels.
inline void tighten(const std::vector<HdGlyph>& gl, const std::vector<float>& xs, const std::vector<float>& adv,
                    float space, std::vector<float>& out) {
    const size_t n = gl.size();
    out.assign(n, 0.0f);
    std::vector<float> pos;
    for (size_t a = 0; a < n;) {
        size_t b = a + 1;
        while (b < n && same_line(gl[b - 1], xs[b - 1], gl[b], xs[b])) ++b;

        const float sp = space * gl[a].cell_h / 16.0f;
        pos.assign(b - a, 0.0f);
        float pen = 0.0f;
        for (size_t i = a; i < b; ++i) {
            pos[i - a] = pen;
            pen += adv[i];
            if (i + 1 < b && (xs[i + 1] - gl[i + 1].ds_left) - (xs[i] - gl[i].ds_left + gl[i].char_w) >= kSpaceGap)
                pen += sp;
        }
        const float ds_start = xs[a];
        const float ds_end = xs[b - 1] + std::fmax(gl[b - 1].slot_w, 1.0f);
        const float ds_w = ds_end - ds_start;
        float w = pen;
        if (w > ds_w && w > 0.0f) {  // (wider than the game's line: squeezed to its width)
            const float f = ds_w / w;
            for (float& p : pos) p *= f;
            w = ds_w;
        }
        const float lgap = ds_start - gl[a].box_x0, rgap = gl[a].box_x1 - ds_end;
        float start = ds_start;
        if (lgap > kAlignedAway && std::fabs(lgap - rgap) <= kAlignSlack) start = ds_start + (ds_w - w) * 0.5f;
        else if (lgap > kAlignedAway && rgap <= kAlignSlack) start = ds_end - w;
        for (size_t i = a; i < b; ++i) out[i] = start + pos[i - a];
        a = b;
    }
}

}  // namespace ntr::hd_layout
