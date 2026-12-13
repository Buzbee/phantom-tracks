// Phantom Tracks - the Single layout's title lettering: "Press <key> to start" under the logo and the copyright line,
// as LinkFarore's single-screen title draws them (PH-PC-Recomp / ST-PC-Recomp runtime/src/single.c, draw_title_words,
// GPL-2.0-or-later; rewritten here). His words are in the game's own font; ours in the HD font (GlPresenter::label).
#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "gl_present.hpp"
#include "single_screen.hpp"

namespace ntr {

// The prompt: `before` [key] `after`, the key drawn as a keycap (a button's icon as it is:
// button_icons.hpp); with `key` empty only `before` ("Tap to start").
struct TitlePrompt {
    std::string before = "Press", key = "Start", after = "to start";
};

// His colours (ARGB): the prompt's upper and lower halves and its outline, per game; the copyright line's.
struct TitleColours {
    uint32_t top, bottom, outline;
};
constexpr TitleColours kTitleColoursPH{0xFFB8461Eu, 0xFFF0A040u, 0xFF2E160Au};
constexpr TitleColours kTitleColoursST{0xFFFFE27Au, 0xFFD8961Eu, 0xFF0E3422u};
constexpr uint32_t kCopyrightTop = 0xFF1E2C9Cu, kCopyrightBottom = 0xFF2A3CC8u, kCopyrightOutline = 0xFFFFFFFFu;

// The prompt's blink (his): shown for 72% of each 1.6 s, then faded out and back in along a cosine.
inline float title_blink(double seconds) {
    const double p = std::fmod(std::max(0.0, seconds), 1.6) / 1.6;
    if (p < 0.72) return 1.0f;
    return float(0.5 + 0.5 * std::cos(2.0 * 3.14159265358979 * (p - 0.72) / 0.28));
}

// Draws the words of `s` (when s.title_words), centred on `s.picture`. `band`: a soft dark band behind the prompt
// (Spirit Tracks' joined view, where the DS's own banner is still under it).
inline void draw_title_words(GlPresenter& gl, const SingleViews& s, const TitlePrompt& prompt, const TitleColours& c,
                             const std::string& copyright, double seconds, bool band = false) {
    if (!s.title_words || s.picture.h <= 0) return;
    const Rect& p = s.picture;
    const float cap = std::max(8.0f, p.h * 0.042f), out = std::max(1.0f, cap * 0.09f);
    const float alpha = title_blink(seconds);
    const float gap = cap * 0.45f, pad = cap * 0.38f;
    const float w_before = gl.label(0, 0, cap, prompt.before, 0, 0, 0, 0, 1, false);
    const bool keyed = !prompt.key.empty();
    const bool icon = icons::starts_with_icon(prompt.key);
    const float key_cap = cap * (icon ? 1.1f : 0.72f);
    const float w_key = keyed ? gl.label(0, 0, key_cap, prompt.key, 0, 0, 0, 0, 1, false) + (icon ? 0.0f : 2 * pad) : 0.0f;
    const float w_after = keyed ? gl.label(0, 0, cap, prompt.after, 0, 0, 0, 0, 1, false) : 0.0f;
    const float total = w_before + (keyed ? gap + w_key + gap + w_after : 0.0f);
    if (total <= 0) return;  // (no HD font)
    float x = p.x + (p.w - total) / 2;
    const float y = s.words_y;
    if (band) gl.round_box({x - cap, y - cap * 0.5f, total + 2 * cap, cap * 2.0f}, cap * 0.6f, 0x90000000u);
    if (alpha > 0.01f) {
        x += gl.label(x, y, cap, prompt.before, c.bottom, c.top, c.outline, out, alpha);
        if (keyed && icon) {
            x += gap;
            gl.label(x, y + (cap - key_cap) / 2, key_cap, prompt.key, 0xFFF6F1E4u, 0, c.outline, out, alpha);
            x += w_key + gap;
            gl.label(x, y, cap, prompt.after, c.bottom, c.top, c.outline, out, alpha);
        } else if (keyed) {
            x += gap;
            const float kh = cap * 1.45f;
            const auto a = [&](uint32_t argb) {
                return (uint32_t(float(argb >> 24) * alpha) << 24) | (argb & 0xFFFFFFu);
            };
            gl.round_box({x - out, y - (kh - cap) / 2 - out, w_key + 2 * out, kh + 2 * out}, cap * 0.3f, a(c.outline));
            gl.round_box({x, y - (kh - cap) / 2, w_key, kh}, cap * 0.25f, a(0xFFF6F1E4u));
            gl.label(x + pad, y + (cap - key_cap) / 2, key_cap, prompt.key, c.outline, 0, 0, 0, alpha);
            x += w_key + gap;
            gl.label(x, y, cap, prompt.after, c.bottom, c.top, c.outline, out, alpha);
        }
    }
    if (!copyright.empty()) {
        const float cc = cap * 0.5f;
        const float cw = gl.label(0, 0, cc, copyright, 0, 0, 0, 0, 1, false);
        gl.label(p.x + (p.w - cw) / 2, s.copyright_y, cc, copyright, kCopyrightBottom, kCopyrightTop,
                 kCopyrightOutline, std::max(1.0f, cc * 0.12f));
    }
}

}  // namespace ntr
