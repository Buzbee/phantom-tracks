// The action prompt's shared parts (the "Action prompt" setting, both games): the verbs and their labels, spelled
// alike in Phantom Hourglass and Spirit Tracks, and the label's drawing - a dark box above the target with a small
// pointer under it, "A " in front of the verb with Button actions. Each game finds its own target (ph_prompt.hpp,
// st_prompt.hpp). Header only, no SDL (engine/tests/test_action_prompt.cpp).
//
// The labels and the drawing follow LinkFarore's PH-PC-Recomp (commit 4797c2a) and ST-PC-Recomp (commit 3c9ab82):
// runtime/src/assist.c, assist_st.c (k_sverb) and single.c (draw_prompt).
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>

#include "button_icons.hpp"

namespace ntr::prompt {

// (Phantom Hourglass's first ten keep their order: ph_prompt.hpp's tests and tables use them.)
enum class Verb { None, Speak, Read, Lift, Open, Grab, Check, Throw, Attack, Blow, Stamp, Ride };

inline const char* verb_name(Verb v) {
    static const char* const kNames[] = {"",      "Speak", "Read",   "Lift", "Open",  "Grab",
                                         "Check", "Throw", "Attack", "Blow", "Stamp", "Ride"};
    const int i = int(v);
    return i >= 0 && i < int(sizeof kNames / sizeof kNames[0]) ? kNames[i] : "";
}

// The label as shown: "A Speak" with Button actions (A acts on it), else "Speak" (a touch on it does). `key`: the
// control that is A, shown instead of the letter when it is an icon (Button icons, button_icons.hpp).
inline std::string label(Verb v, bool button_actions, const std::string& key = "") {
    if (!button_actions) return verb_name(v);
    return (icons::starts_with_icon(key) ? key : std::string("A")) + " " + verb_name(v);
}

// The label drawn above (x, y), the target's point on the touch screen (DS pixels; with a wide picture x runs from
// -extra to 256 + extra), on `bottom` (the touch screen's rectangle in the window), `ui` the window's scale. Kept inside
// the rectangle. `G`: the presenter (gl_present.hpp: fill, text); `R`: its rectangle.
template <class G, class R>
void draw_label(G& gl, const R& bottom, int extra, float ui, float x, float y, const std::string& text) {
    const float px = bottom.w / (256.0f + 2.0f * float(extra)), py = bottom.h / 192.0f;
    const float X = bottom.x + (x + float(extra)) * px, Y = bottom.y + y * py;
    const float size = 10 * ui, bw = size * icons::cells(text) + 10 * ui, bh = size + 8 * ui;
    const float bx = std::clamp(X - bw / 2, bottom.x, std::max(bottom.x, bottom.x + bottom.w - bw));
    const float by = std::clamp(Y - bh - 5 * ui, bottom.y, std::max(bottom.y, bottom.y + bottom.h - bh));
    gl.fill({bx, by, bw, bh}, 0xE01B1D24u);
    gl.fill({std::clamp(X, bx + 3 * ui, bx + bw - 3 * ui) - 3 * ui, by + bh, 6 * ui, 4 * ui}, 0xE01B1D24u);
    gl.text(bx + 5 * ui, by + 4 * ui, size, text, 0xFFF6F1E4u);
}

}  // namespace ntr::prompt
