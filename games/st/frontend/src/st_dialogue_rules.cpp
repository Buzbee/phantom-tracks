// Spirit Tracks's "Button names in text" rules (st_dialogue.hpp; the format: engine bmg_text.hpp), and the message
// files' names. Each rule names a page of the game's messages by file (the INF1 group below), message and page, holds
// the CRC-32 of that page in the English text of the USA release, and our replacement lines, written for Button actions
// (st_actions.hpp, st_pad.cpp): {A} talks, lifts, throws and attacks in front of Link, {A} with a way rolls, {B}
// slashes, {X} spins. Each token is the key or controller button the player bound to that DS button; {MOVE} is how
// Link walks. The first block is the keyboard's (the mouse is still the stylus), the --pad block a controller's (and
// the phone's on-screen buttons, when there is no --phone block).
//
// The pages (file, message, page, CRC), the codes kept in them and the line layout follow LinkFarore's ST-PC-Recomp
// (runtime/data/dialogue.txt, its Spirit Tracks section, commit 3c9ab82); the wording is this program's own, written
// for its controls (ST-PC-Recomp's X, Y and B are other buttons than ours). No game text is kept here beyond a line
// for context: a page whose CRC does not match is shown as the game has it (so on a European ROM most pages are).
//
// Left for later, with the assist each one describes (don't add them before it is in): Phantom Zelda (castle 193-197,
// dungeon 69-71, tower 100 and 34, dungeon 78: they name a key for her); the train and the rail map (train 16, 17,
// train_extra); the rabbit net and pushing blocks (village 328, 333; dungeon 156). Not taken: the item pages (one item
// button upstream; here L or R and item aiming), the menu bar's, the Spirit Flute's, the mic's, and pages that are the
// game's own text with no control in them.
//
// To add one: run with --dev, read the game's instruction on screen, and take its "text: <file> <message> page <n>
// crc <crc32>" line from the log; check every rule in play with each control scheme (keyboard, controller, phone)
// and that its lines fit the message box.
#include "st_dialogue.hpp"

namespace st::dialogue {

const char* const kRules = R"RULES(
# ---- the field: walking, talking, lifting (Aboda) ----
@ village 138 2 351b058a
Use {c2}{MOVE}{c0} to walk, or
{c2}click{c0} where you want to
go. It's as easy as that!
--pad
Use {c2}{MOVE}{c0} to walk
where you want to go.
It's as easy as that!
--phone
Use {c2}{MOVE}{c0} to walk,
or {c2}touch{c0} where you want
to go. It's easy as that!

@ village 138 3 c694f86c
To talk to someone or use
an object, face it and
press {c2}{A}{c0}!

@ village 183 1 15a3c680
To chat, just walk up to
someone and press {c2}{A}{c0}.

@ village 183 6 6ddd37a1
To grab something, walk
up to it and press {c2}{A}{c0}!

@ village 183 7 b5bb4bcf
Then press {c2}{A}{c0} again to
throw it the way you face.
Now, get to work!

@ village 121 4 a07a975e
Press {c2}{A}{c0} while you walk
with {c2}{MOVE}{c0} to roll
that way.

# ---- boarding the train: talk to the one who pops up ----
@ village 200 0 d861c6b2
Oh, that's right{08000a000600}...{08000a000100} When you
want to board the train,
just {c2}talk to me{c0}.

@ castle_town 110 0 a4be165f
Oh, by the way{08000a000600}...{08000a000100} Whenever
you want to take the train
somewhere, {c2}talk to me{c0}!

@ forest 64 1 a3f6a96d
When you want to get on
the train, just {c2}talk to me{c0}!

# ---- the sword ----
@ castle 77 0 e32cc163
To do a targeted attack,
face the target and
press {c2}{A}{c0}!

@ castle 78 0 168fec58
Doing a side-slash attack is
simple! Just press {c2}{B}{c0}
while you face the target!

@ castle 214 0 9a55a920
You got the {c1}recruit's sword{c0}!
Press {c2}{B}{c0} to slash, or
{c2}{X}{c0} for a spin attack.

@ castle 79 0 de9f82e0
To do a spin attack, press
{08ff00000200}{X}{08ff00000000}, or circle round
yourself with the mouse.
--pad
To do a spin attack,
just press {08ff00000200}{X}{08ff00000000}!

@ village 155 1 1c534153
To pull it off, press {08ff00000200}{X}{08ff00000000}
(or circle round yourself
three times). Neat, huh?
--pad
To pull it off, just press
{08ff00000200}{X}{08ff00000000}. Pretty neat, huh?

@ maingame 78 2 780b9a50
{08ff00000200}Press {X} {08ff00000000}(or circle
round yourself three times)
to execute the attack!
--pad
{08ff00000200}Press {X} {08ff00000000}to execute
the attack!

# ---- doors ----
@ maingame 5 1 d4581232
Walk up to a door and
press {c2}{A}{c0}. You can only
use the key once.

# ---- shops and the Collection: pick what you want ----
@ shop 18 0 e5ff0e11
If you see something you
want, go ahead and give it
a little {c2}look{c0}.

@ shop 19 0 5b46bff0
Um... If you see something
you want, please {c2}pick {c0}it.

@ shop 20 0 77251c7b
See somethin' ya want?
Then {c2}pick {c0}it already!

@ shop 21 0 4aa67b78
If there's something you
want, go ahead and {c2}pick{c0} it!

@ shop 22 0 0b65f25c
If you see something you
need, please {c2}pick {c0}it!

@ intrain 119 0 c8b8eb79
What can I interest you in?
Just pick whatever catches
your eye.

@ collect 7 1 db418de0
the top of the castle. {c2}Pick
{c0}the {c1}map icon{c0} to copy the
location to your map.
)RULES";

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
