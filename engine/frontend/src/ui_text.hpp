// The menu's text (menu.cpp, GlPresenter::ui_text): its sizes, widths and line breaks, in the game's HD font (Inter
// Bold, hd_text.hpp), or in the 8x8 font when there is none. No OpenGL here: the main thread lays the menu out with
// these as the game thread draws it.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct stbtt_fontinfo;

namespace ntr {

// Without the HD font, the 8x8 font's letters are this much of `px` (as wide as they are tall).
constexpr float kUiFallbackScale = 0.62f;

std::vector<uint32_t> utf8_codepoints(const std::string& s);  // (a bad byte: U+FFFD)
int ui_font_px(float px);                                     // the size glyphs are made at (whole pixels)
float ui_font_scale(const stbtt_fontinfo* font, float px);    // font units to pixels
float ui_cap_height(const stbtt_fontinfo* font, float px);    // a capital's height, pixels
// How far the next letter is after this one (an icon's too: button_icons.hpp), pixels.
float ui_advance(const stbtt_fontinfo* font, float px, uint32_t codepoint);
// The text size at which a button's icon is `height` pixels high.
float ui_icon_px(float height);
// How wide `s` is at `px`.
float ui_text_width(float px, const std::string& s);
// Small letters that stay sharp: the font's shapes fitted to the pixels. A capital, a small letter and a stem are each a
// whole number of pixels, and a letter starts on one. `cap`: the capitals' height (crisp_cap()'s).
int crisp_cap(const stbtt_fontinfo* font, float cap);  // the height near `cap` (up to a sixth more) whose stems fit best
float crisp_advance(const stbtt_fontinfo* font, int cap, uint32_t codepoint, uint32_t next);  // (with the kerning)
// Its coverage, w x h, for stbtt_FreeBitmap (null: nothing to draw); xoff, yoff from the pen on the baseline.
unsigned char* crisp_bitmap(const stbtt_fontinfo* font, int cap, uint32_t codepoint, int* w, int* h, int* xoff, int* yoff);
// `s` broken into lines no wider than `width` (at spaces; a word too long alone is cut); "\n" breaks too.
std::vector<std::string> ui_wrap(float px, float width, const std::string& s);
// `s` cut to fit `width`, with "..." at the end when it is cut.
std::string ui_fit(float px, float width, const std::string& s);

}  // namespace ntr
