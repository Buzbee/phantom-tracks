// In-game text that names the player's controls: the pages of a game's messages that describe the DS's stylus, touch
// screen and buttons are rewritten to name the keys or controller buttons the player bound (games/<game>/frontend's
// rules). Applied to the message files (BMG, "MESGbmg1", UTF-16) of the player's own ROM as the game loads them, so no
// game text is part of the program: a rule holds only our replacement lines and the CRC-32 of the page it replaces,
// and a page that does not match (another language, another release) is left alone.
//
// Plain data and logic, no game memory (tests/test_bmg_text.cpp); the game's side finds the loaded files and points
// the game at a rewritten copy (Phantom Hourglass: ph_dialogue.cpp). Ported from LinkFarore's PH-PC-Recomp
// (runtime/src/dialogue.c and the rule format of runtime/data/dialogue.txt, commit 4797c2a).
//
// Rules:
//   @ <file> <message> <page>[-<last page>] <crc32 of the original page(s)> [flags]
//   replacement lines (any scheme)
//   --pad
//   replacement lines for a controller (optional: else the lines above)
//   --phone
//   replacement lines for a phone's on-screen controls (optional: else the controller's)
// A page is three lines, as the message box shows them. Lines starting with # are comments. In replacement lines:
//   {c0} {c1} {c2} {c3}   the default colour, red, blue, green
//   {NAME}                the player's name (the game's own code)
//   {A} {B} ... {MIC}     a control by its token: the frontend's Names gives what to write ("X", "Enter", "B")
//   {0aff0200...}         any other message code, in hex (copied from the original page)
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace ntr::bmg {

// Which controls the text names. Touch: none (the game's own text: the stylus is the finger or the mouse).
// Phone: its on-screen controls, no controller connected (a finger on the picture is the stylus).
enum Scheme { kTouch = 0, kKeyboard = 1, kPad = 2, kPhone = 3 };

struct Rule {
    std::string file;  // the message file's name ("main_isl")
    int msg = 0, p0 = 0, p1 = 0;
    uint32_t crc = 0;
    std::string any, pad, phone;  // replacement lines, '\n' between them (pad empty: `any`; phone empty: as pad)
    std::string flags;
};

std::vector<Rule> parse_rules(std::string_view text);

// zlib's CRC-32.
uint32_t crc32(uint32_t crc, const void* data, size_t n);

// A control's name for a token ("A", "MIC") in the scheme in use; empty: not known (the token is written as it is).
using Names = std::function<std::string(std::string_view token)>;

// A message as UTF-16 units; a code is 0x1A, then its length in bytes (the whole code) in the next unit's low byte.
using Units = std::vector<uint16_t>;

// The CRC of units [a, b) as the rules give it (a code as "{hex}" of its bytes after the length, in UTF-16LE).
uint32_t page_crc(const uint16_t* u, int a, int b);

// The CRC of each page of a message (three lines a page), as a rule for that page gives it: for writing rules from
// a developer's log (the game's own text stays on the player's machine).
std::vector<uint32_t> page_crcs(const Units& in);

// One message (message `msg` of `file`): its pages replaced by the rules that match. True (and `out`) if any did.
bool rewrite_message(const std::vector<Rule>& rules, std::string_view file, int msg, const Units& in, Scheme scheme,
                     const Names& names, Units& out);

// Does any rule name this file?
bool has_rules(const std::vector<Rule>& rules, std::string_view file);

// A whole message file rewritten: the text section rebuilt in message order with the rewritten messages in place of
// the old (the game expects the offsets to increase from one message to the next), the other sections as they were.
// False if nothing changed or the file is not a UTF-16 BMG. `dat_end`: where the old text section ended (offsets
// past it moved by `delta` in the new file).
struct Rebuilt {
    std::vector<uint8_t> bytes;
    uint32_t dat_end = 0;
    int32_t delta = 0;
};
bool rewrite_file(const std::vector<Rule>& rules, std::string_view file, const uint8_t* f, uint32_t size,
                  Scheme scheme, const Names& names, Rebuilt& out);

// The size of a BMG file from its sections (the header's own size field leaves out some sections in some files);
// 0 if it does not look like one. `read` gives the file's bytes (at least 0x20 + the sections' headers).
uint32_t file_size(const std::function<uint32_t(uint32_t offset)>& read32);

}  // namespace ntr::bmg
