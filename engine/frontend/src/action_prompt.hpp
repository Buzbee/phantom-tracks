// The action prompt's shared parts (the "Action prompt" setting, both games): the verbs and their labels, spelled
// alike in Phantom Hourglass and Spirit Tracks, and the label's drawing above the target, the A button in front of the verb
// with Button actions, in the "Prompt style" setting's look: the game's own speech bubble (from the player's ROM:
// rom_art.hpp), a smooth one, a dark one, or no box. Each game finds its own target (ph_prompt.hpp, st_prompt.hpp). Header only, no SDL (engine/tests/test_action_prompt.cpp).
//
// The labels, and the plain box drawn without the HD font, follow LinkFarore's PH-PC-Recomp (commit 4797c2a) and ST-PC-Recomp (commit 3c9ab82):
// runtime/src/assist.c, assist_st.c (k_sverb) and single.c (draw_prompt).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "button_icons.hpp"
#include "rom_art.hpp"

namespace ntr::prompt {

// (Phantom Hourglass's first ten keep their order: ph_prompt.hpp's tests and tables use them.)
enum class Verb { None, Speak, Read, Lift, Open, Grab, Check, Throw, Attack, Blow, Stamp, Ride };

inline const char* verb_name(Verb v) {
    static const char* const kNames[] = {"",      "Speak", "Read",   "Lift", "Open",  "Grab",
                                         "Check", "Throw", "Attack", "Blow", "Stamp", "Ride"};
    const int i = int(v);
    return i >= 0 && i < int(sizeof kNames / sizeof kNames[0]) ? kNames[i] : "";
}

// What the label has in front of the verb: "A" with Button actions (A acts on it), "" without (a touch on it does).
// `key`: the control that is A, shown instead of the letter when it is an icon (Button icons, button_icons.hpp) or
// `named` (the Single layout: "Space Read").
inline std::string label_key(bool button_actions, const std::string& key, bool named = false) {
    if (!button_actions) return "";
    return icons::starts_with_icon(key) || (named && !key.empty()) ? key : std::string("A");
}

// The game's speech bubble `art` made `w` x `h` (its own pixels; the pointer's kTip rows are under that), its pointer's
// tip at column `tip`: the corners as they are, the edges and the middle repeated. Both games draw it alike: 32 wide,
// round corners, the pointer under the middle, its sides going up through the lower edge. Empty when `art` is not that.
constexpr int kTip = 6, kCorner = 5, kArtTip = 16;
inline RomPicture bubble(const RomPicture& art, int w, int h, int tip) {
    RomPicture out;
    const int body = art.h - kTip;
    if (art.w != 32 || body < 2 * kCorner + 2 || w < 4 * kCorner || h < 2 * kCorner) return out;
    tip = std::clamp(tip, 2 * kCorner - 1, w - 2 * kCorner);
    out.w = w, out.h = h + kTip;
    out.argb.assign(size_t(out.w) * size_t(out.h), 0);
    const auto from = [&](int x, int y) { return art.argb[size_t(y) * size_t(art.w) + size_t(x)]; };
    for (int y = 0; y < out.h; y++) {
        const int sy = y < kCorner ? y : y >= h - kCorner ? y - h + body : kCorner;
        for (int x = 0; x < w; x++) {
            const int sx = x < kCorner ? x : x >= w - kCorner ? x - w + art.w : kCorner + 2;
            uint32_t c = y < h ? from(sx, sy) : 0;
            if (y >= h - 2 && std::abs(x - tip) <= 4) c = from(x - tip + kArtTip, sy);
            out.argb[size_t(y) * size_t(w) + size_t(x)] = c;
        }
    }
    return out;
}

// The "Prompt style" setting. (GameBubble without the ROM's bubble: SmoothBubble.)
enum Style { kGameBubble, kSmoothBubble, kDarkBubble, kNoBox, kStyles };

// The bubble last given to the presenter, kept by the caller.
struct Bubble {
    int w = 0, h = 0, tip = 0;
};
constexpr int kBubbleSlot = 6;  // (the presenter's UI image: MenuArt's slots are the others)

// The label drawn above (x, y), the target's point on the touch screen (DS pixels; with a wide picture x runs from
// -extra to 256 + extra), on `bottom` (the touch screen's rectangle in the window), `ui` the window's scale. Kept inside
// the rectangle. `key`: label_key()'s. `style`: a Style. `art`: the game's speech bubble, `made` its last size. `G`: the
// presenter (gl_present.hpp); `R`: its rectangle.
template <class G, class R>
void draw_label(G& gl, const R& bottom, int extra, float ui, float x, float y, const std::string& key,
                const std::string& verb, int style, const RomPicture& art, Bubble& made) {
    const float px = bottom.w / (256.0f + 2.0f * float(extra)), py = bottom.h / 192.0f;
    const float X = bottom.x + (x + float(extra)) * px, Y = bottom.y + y * py;
    if (style == kGameBubble && bubble(art, 4 * kCorner, 14, 2 * kCorner).empty()) style = kSmoothBubble;
    // The game's bubble: about 14 of its pixels high, each a whole number of the window's, sharp as the game's own are.
    const float want = std::max(20 * ui, bottom.h * 0.052f);
    const float dot = style == kGameBubble ? std::max(1.0f, std::round(want / 14.0f)) : 1.0f;
    const int rows = int(std::lround(want / dot));
    const float h = float(rows) * dot, cap = h * 0.38f;
    const float icap = h * (!icons::starts_with_icon(key) ? 0.38f : style == kNoBox ? 0.60f : 0.48f);
    const float vw = gl.label(0, 0, cap, verb, 0, 0, 0, 0, 1, false);
    if (vw > 0) {
        const float kw = key.empty() ? 0.0f : gl.label(0, 0, icap, key, 0, 0, 0, 0, 1, false) + h * 0.2f;
        const float inside = kw + vw;
        const int cols = std::max(4 * kCorner, int(std::ceil((inside + h * 0.7f) / dot)));
        const float w = float(cols) * dot, tip = style == kGameBubble ? float(kTip) * dot : style == kNoBox ? 0 : h * 0.28f;
        const float bx = std::round(std::clamp(X - w / 2, bottom.x, std::max(bottom.x, bottom.x + bottom.w - w)));
        const float by = std::round(std::clamp(Y - h - tip - h * 0.1f, bottom.y,
                                               std::max(bottom.y, bottom.y + bottom.h - h - tip)));
        uint32_t ink = 0xFF1C1A16u, key_ink = 0xFF1E7A14u, edge = 0;  // (the button green, as in the messages)
        if (style == kGameBubble) {
            const int at = std::clamp(int((X - bx) / dot), 2 * kCorner - 1, cols - 2 * kCorner);
            if (made.w != cols || made.h != rows || made.tip != at || !gl.has_ui_image(kBubbleSlot)) {
                const RomPicture p = bubble(art, cols, rows, at);
                gl.set_ui_image(kBubbleSlot, p.w, p.h, p.argb.data());
                made = {cols, rows, at};
            }
            gl.ui_image(kBubbleSlot, {bx, by, w, h + tip});
        } else if (style == kNoBox) {
            ink = key_ink = 0xFFFFFFFFu, edge = 0xD0101014u;
        } else {
            const bool dark = style == kDarkBubble;
            const float r = dark ? h / 2 : h * 0.3f, tx = std::clamp(X, bx + h * 0.7f, bx + w - h * 0.7f);
            // (`grow`: that much larger all round, the line; `down`: the shadow)
            const auto shape = [&](float grow, float down, uint32_t argb) {
                gl.round_rect({bx - grow, by - grow + down, w + 2 * grow, h + 2 * grow}, r + grow, argb);
                const float yb = by + h + grow + down, t = tip + grow * 0.4f;
                gl.triangle(tx - t, yb, tx + t, yb, tx, yb + t, argb);
            };
            const float line = dark ? 0.0f : std::max(1.5f, h * 0.06f);
            shape(line, h * 0.07f, dark ? 0x50000000u : 0x40000000u);
            if (!dark) shape(line, 0, 0xFF8E8C84u);
            shape(0, 0, dark ? 0xE614161Cu : 0xFFF8F6EEu);
            if (dark) ink = 0xFFF6F1E4u, key_ink = 0xFFFFFFFFu;
        }
        const float tx = bx + (w - inside) / 2, outline = edge ? std::max(1.2f, h * 0.07f) : 0.0f;
        if (!key.empty()) gl.label(tx, by + (h - icap) / 2, icap, key, key_ink, 0, edge, outline);
        gl.label(tx + kw, by + (h - cap) / 2, cap, verb, ink, 0, edge, outline);
        return;
    }
    const std::string text = key.empty() ? verb : key + " " + verb;
    const float size = 10 * ui, bw = size * icons::cells(text) + 10 * ui, bh = size + 8 * ui;
    const float bx = std::clamp(X - bw / 2, bottom.x, std::max(bottom.x, bottom.x + bottom.w - bw));
    const float by = std::clamp(Y - bh - 5 * ui, bottom.y, std::max(bottom.y, bottom.y + bottom.h - bh));
    gl.fill({bx, by, bw, bh}, 0xE01B1D24u);
    gl.fill({std::clamp(X, bx + 3 * ui, bx + bw - 3 * ui) - 3 * ui, by + bh, 6 * ui, 4 * ui}, 0xE01B1D24u);
    gl.text(bx + 5 * ui, by + 4 * ui, size, text, 0xFFF6F1E4u);
}

}  // namespace ntr::prompt
