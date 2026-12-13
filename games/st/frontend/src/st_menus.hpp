// Spirit Tracks's touch-screen menu bars, for the touch menus' selector (menu_select.hpp).
//
// Static verification status (zeldaret-st / games/st):
// - Logical button IDs and bar dispatch ARE verified in zeldaret-st:
//   - include/Unknown/Common.hpp: BTN_ID_MENU_OPEN (0x2D)..BTN_ID_MENU_CLOSE_TOP (0x3D) — Close Bottom/Top,
//     Whirlwind, Boomerang, Whip, Bow, Bombs, Sand Rod, Potion Slots 1-2, Save, Map, Collection, Rail Map, Pan Flute.
//   - src/024_MainGame/Game/AdventureModeManager_184_024.cpp: opens ov010 bar managers (func_ov010_020b6520 on land,
//     func_ov010_020b65fc on train, func_ov010_020b88c4).
// - Exact OAM sprite (palette, x, y, w, h) anchors CANNOT be derived statically because ov010 is not decompiled in
//   zeldaret-st (and PH-PC-Recomp/runtime/src/assist_st.c uses pixel-hue clustering rather than OAM anchors).
// - Therefore, all panels below are left dormant (empty `buttons`) and `all()` returns `{}` so `MenuSelect` safely
//   activates nothing until live OAM measurements are captured ("A screen with no matching bar gets no selector").
//
// How to measure with a live ROM (1-minute capture):
// 1. Run with `ST_PAD_DEBUG=1` (or create `pad-debug.txt` in the data dir) with a controller connected and
//    "Choices with D-pad" enabled.
// 2. Open the land Menu bar, Items bar, and Train Menu bar one by one on the touch screen.
// 3. Read the `pad: menu sprites <hash> seq <n>, <count>: [a0 a1 a2 (x,y wxh) p<pal> ...]` lines from the log.
// 4. Populate each `MenuPanel`'s `ObjAnchor` boxes and palettes below, add them to `all()`, and add synthetic
//    verification cases to `games/st/tests/test_menus.cpp`.
#pragma once

#include <vector>

#include "menu_select.hpp"

namespace st::menus {

// A button whose picture is its box: highlighted and tapped there.
inline ntr::MenuButton button(int palette, float x, float y, float w, float h, bool required = false,
                              bool back = false) {
    ntr::MenuButton b;
    b.shows = {palette, x, y, w, h};
    b.box = b.shows.box();
    b.required = required, b.back = back;
    return b;
}

// Land Menu bar (Save, Collection, Map, Pan Flute, Close): dormant until OAM anchors are measured via ST_PAD_DEBUG.
inline ntr::MenuPanel land_menu() {
    ntr::MenuPanel p;
    p.name = "Menu";
    return p;
}

// Train Menu bar (Save, Collection, Rail Map, Map, Route, Pan Flute, Close): dormant until measured via ST_PAD_DEBUG.
inline ntr::MenuPanel train_menu() {
    ntr::MenuPanel p;
    p.name = "Train menu";
    return p;
}

// Items bar (two potion slots, equipped item slots, Close): dormant until measured via ST_PAD_DEBUG.
inline ntr::MenuPanel items() {
    ntr::MenuPanel p;
    p.name = "Items";
    return p;
}

// Empty until panels above have measured OAM anchors (MenuPanel with empty `buttons` also never matches).
inline const std::vector<ntr::MenuPanel>& all() {
    static const std::vector<ntr::MenuPanel> panels = {};
    return panels;
}

}  // namespace st::menus
