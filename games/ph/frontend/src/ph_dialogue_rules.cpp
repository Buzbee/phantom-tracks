// The rules for Phantom Hourglass's text that names the player's controls (ph_dialogue.hpp; format: engine
// bmg_text.hpp). Each rule names a page of the game's messages by file, message and page and holds the CRC-32 of that
// page in the English text of the USA release, and our replacement lines, written for Button actions
// (ph_actions.hpp): {A} talks, lifts, opens and attacks in front of Link, {B} slashes, {X} spins, {A} with a way rolls.
// Each token is the key or controller button the player bound to that DS button; {MOVE} is how Link walks (the keys
// bound to the D-pad, the left stick). The first block is the keyboard's (the mouse is still the stylus), the --pad
// block a controller's (and the phone's on-screen buttons, when there is no --phone block).
//
// The pages (file, message, page, CRC) and the line layout follow LinkFarore's PH-PC-Recomp (runtime/data/dialogue.txt,
// commit 4797c2a); its wording is kept where it suits this program's controls and changed where they differ. No game
// text is here: a page whose CRC does not match is shown as the game has it.
#include "ph_dialogue.hpp"

namespace ph::dialogue {

const char* const kRules = R"RULES(
# ---- first steps (Mercay Island) ----
@ demo 49 0-1 86c623f2
Oh...can you walk?

{c2}Use {MOVE}{c0} to walk,
or {c2}click{c0} where you want
to go with the {c1}mouse{c0}.
--pad
Oh...can you walk?

Walk with {c2}{MOVE}{c0}.
--phone
Oh...can you walk?

Walk with {c2}{MOVE}{c0},
or {c2}touch{c0} where you want
to go.

@ main_isl 4 0 b5c76928
Ho, there, friend!
Click on me, or walk up
and press {c2}{A}{c0}!
--pad
Ho, there, friend!
Walk up to me and
press {c2}{A}{c0}!

@ main_isl 6 0 33969df2
Yep! That's how it's done!
{c2}Click{c0} on people, or press
{c2}{A}{c0} by them, to speak.
--pad
Yep! That's how it's done!
Just press {c2}{A}{c0} near people
to speak with them.

@ main_isl 7 2-3 4308c2c6
Would you mind moving
them? Walk up to a rock
and press {c2}{A}{c0} to lift it.
Then press {c2}{A}{c0} again to
throw it.{0aff0200014a3000}

@ main_isl 8 0 e831f564
Press {A} by other things
too, like signs and barrels!

@ main_isl 0 0 746356ee
You got{c1} Oshus's sword{c0}!
Click an enemy to attack,
or press {c2}{B}{c0} to slash.
--pad
You got{c1} Oshus's sword{c0}!
Press {c2}{A}{c0} near an enemy
to attack, or {c2}{B}{c0} to slash.

@ main_isl 45 1-2 e672d357
Press {c2}{B}{c0} to slash, {c2}{X}{c0} for a
spin attack, and {c2}{A}{c0} to hit
the enemy in front of you.
Quick, well-timed strikes
are the key to deft
swordplay.

# ---- Oshus's sword lesson ----
@ main_isl 62 2 06dcf1a5
Just press {c2}{A}{c0} near a {c1}target{c0}
to lock on and close in for
the attack. Try it now.

@ main_isl 66 0 ce7399c7
Practice the {c1}targeted
attack{c0}: press {A} near any
target.

@ main_isl 67 0-1 e7cceb93
Now for the {c1}side slash{c0}.
Just press {c2}{B}{c0} while facing
your target.
Go! Slash at each target!

@ main_isl 71 3-4 ff45ace6
Just press {c2}{B}{c0} while facing
your target to slash
at it.
This move takes a little
practice. Press {B} to
slash!

@ main_isl 72 0 8011dc01
Yes, like that! And to keep
slashing, just press
{B} again and again!

@ main_isl 73 0 93c86833
What's that? {c2}Press {B}{c0}
while facing your target
to slash!

@ main_isl 75 0 ee01e6c4
That's not it! {c2}Press {B}
{c0}while facing your
target!

@ main_isl 68 0 748d5c47
For the {c1}spin attack{c0}, just
press {c2}{X}{c0}!

@ main_isl 74 1 68d83a6a
Just press {A} near your
targets. Try again!

@ main_isl 76 1 e6beea2d
If you're having a hard
time unleashing the move,
just press {c2}{X}{c0}!

@ main_isl 77 4 ef784a46
{c2}Press {X}{c0} to spin attack,
{NAME}.

@ main_isl 78 0 dd5759e0
Yes! Press {X} to unleash
the spin attack!

@ main_isl 79 0 81ec348d
What are you doing? You
must press {c2}{X}{c0}!

@ main_isl 41 1 d2a96978
Want to do a {c1}somersault{c0}?
Press {c2}{A}{c0} as you run, or
{c2}{A}{c0} with a way to go!

# ---- doors and things to touch ----
@ demo 77 0-1 e4bd02e3
You got a {c1}small key{c0}! It will
open a locked door.
Walk up to the door and
press {A} to unlock it!

@ system 88 1 e15c7d12
Face a door and press {A}
to open it. You can only
use it once.

@ brave 89 2 d787e2b7
Walk up to the door and
press {A}, {NAME}!

@ brave 91 1 6b896aaa
Walk up to the book and
press {c2}{A}{c0} to read it!

@ flame 14 1 64f122e1
Come on, {NAME}!
Walk up to the door and
press {c2}{A}{c0} to open it!

@ flame 151 0 87e9479d
To look at the map hanging
beside the door, walk up
and press {c2}{A}{c0}{080114000300}...

@ kaitei 56 1 73005704
Face the{c2} door{c0}, press {c2}{A}{c0},
and let's go even deeper
into the temple!

@ kaitei 91 1 9cbb3ae4
Are you ready? Then face
the {c2}door{c0} and press {c2}{A}{c0}!

@ kaitei 111 1 e2bcc527
Come on, {NAME}!
Get your courage up, face
it, and press {c2}{A}{c0}!
)RULES";

}  // namespace ph::dialogue
