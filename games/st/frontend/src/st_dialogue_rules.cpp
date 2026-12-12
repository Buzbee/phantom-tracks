// Spirit Tracks's "Button names in text" rules (st_dialogue.hpp; the format: engine bmg_text.hpp), and the message
// files' names. No game text is kept here: a rule holds the port's own replacement lines and the CRC-32 of the page it
// replaces, from the player's own ROM.
//
// There are none yet: LinkFarore's PH-PC-Recomp (whose Phantom Hourglass rules ph_dialogue_rules.cpp follows) has no
// Spirit Tracks rules, and a page's CRC is not taken from the ROM here. To add one: run with --dev, read the game's
// instruction on screen, and take its "text: <file> <message> page <n> crc <crc32>" line from the log; then
//   @ <file> <message> <page> <crc32>
//   our own wording for the keyboard, with {A}, {B}, {X}, {MOVE}
//   --pad
//   our own wording for a controller
// File names are the INF1 groups below. Check every rule in play with each control scheme (keyboard, controller,
// phone) before it ships, and that its lines fit the message box.
#include "st_dialogue.hpp"

namespace st::dialogue {

const char* const kRules = R"(# Spirit Tracks: no rules yet (st_dialogue_rules.cpp's comment says how to add them).
)";

// zeldaret/st include/Message/BMG.hpp, enum BMGGroup_ (the INF1 section's group at +0x0C).
const char* group_name(int group) {
    static const char* const kNames[] = {
        "regular", nullptr, "select", "maingame", "battle_parent", "battle_common", nullptr, "field", "dungeon",
        "train", "demo", "castle", "castle_town", "tower", "tower_lobby", "forest", "snow", "water", "flame",
        "intrain", "village", "collect", "demo01_05", "demo06_10", "demo11_15", "demo16_20", "demo21_25", "shop",
        "flame_fld", "post", "desert", "staff", "train_extra"};
    return group >= 0 && group < int(sizeof kNames / sizeof kNames[0]) ? kNames[group] : nullptr;
}

bool has_rules() {
    static const bool any = !ntr::bmg::parse_rules(kRules).empty();
    return any;
}

}  // namespace st::dialogue
