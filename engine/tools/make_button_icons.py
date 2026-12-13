#!/usr/bin/env python3
"""Makes engine/frontend/res/fonts/KenneyInputPrompts.ttf: the button and key icons the program shows (button_icons.hpp),
taken from the fonts of Kenney's "Input Prompts" pack (CC0, https://kenney.nl/assets/input-prompts), only those used.

    python engine/tools/make_button_icons.py <the unpacked pack's folder>

ICONS is in the order of button_icons.hpp's Icon: each icon's character is FIRST plus its place here. Needs no modules.
"""
import os
import struct
import sys

FIRST = 0xF200
KB = ("Keyboard & Mouse", "kenney_input_keyboard_&_mouse", "keyboard_")
XB = ("Xbox Series", "kenney_input_xbox_series", "xbox_")
PS = ("PlayStation Series", "kenney_input_playstation_series", "playstation_")
NS = ("Nintendo Switch", "kenney_input_nintendo_switch", "switch_")

DPAD = ["dpad_up_outline", "dpad_down_outline", "dpad_left_outline", "dpad_right_outline"]
ICONS = (
    # The pads: each family's icons in the same order (PadIcon).
    [(XB, n) for n in ["button_a", "button_b", "button_x", "button_y", "lb", "rb", "button_menu", "button_view", "ls",
                       "stick_l", "dpad_none"] + DPAD]
    + [(PS, n) for n in ["button_cross", "button_circle", "button_square", "button_triangle", "trigger_l1_alternative",
                         "trigger_r1_alternative", None, None, "button_l3", "stick_l", "dpad_none"] + DPAD]
    + [(NS, n) for n in ["button_a", "button_b", "button_x", "button_y", "button_l", "button_r", "button_plus",
                         "button_minus", "stick_l_press", "stick_l", "dpad_none"] + DPAD]
    # The keyboard: letters, digits, F1-F12, then the others (button_icons.cpp's kKeyIcons).
    + [(KB, c) for c in "abcdefghijklmnopqrstuvwxyz"]
    + [(KB, c) for c in "1234567890"]
    + [(KB, "f%d" % i) for i in range(1, 13)]
    + [(KB, n) for n in ["return", "escape", "backspace_icon_alternative", "tab_icon", "space_icon", "minus", "equals",
                         "bracket_open", "bracket_close", "slash_back", "semicolon", "apostrophe", "comma", "period",
                         "slash_forward", "insert", "delete", "end", "arrow_right", "arrow_left", "arrow_down",
                         "arrow_up", "arrows_none"]]
)


class Font:
    """One of the pack's TrueType fonts: its glyphs by their names (the pack's *_map.txt)."""

    def __init__(self, folder, base):
        path = os.path.join(folder, "Fonts", base)
        with open(path + ".ttf", "rb") as f:
            data = f.read()
        self.tables = {}
        for i in range(struct.unpack(">H", data[4:6])[0]):
            tag, _, off, size = struct.unpack(">4sIII", data[12 + 16 * i:28 + 16 * i])
            self.tables[tag.decode()] = data[off:off + size]
        t = self.tables
        self.upem = struct.unpack(">H", t["head"][18:20])[0]
        count = struct.unpack(">H", t["maxp"][4:6])[0]
        if struct.unpack(">h", t["head"][50:52])[0]:
            self.loca = struct.unpack(">%dI" % (count + 1), t["loca"][:4 * count + 4])
        else:
            self.loca = [2 * v for v in struct.unpack(">%dH" % (count + 1), t["loca"][:2 * count + 2])]
        self.hmetrics = struct.unpack(">H", t["hhea"][34:36])[0]
        chars = self.characters(t["cmap"])
        self.glyphs = {}
        with open(path + "_map.txt", encoding="utf-8") as f:
            for line in f:
                name, _, code = line.strip().partition(": U+")
                if code and int(code, 16) in chars:
                    self.glyphs[name] = chars[int(code, 16)]

    @staticmethod
    def characters(cmap):
        out = {}
        for i in range(struct.unpack(">H", cmap[2:4])[0]):
            o = struct.unpack(">I", cmap[8 + 8 * i:12 + 8 * i])[0]
            if struct.unpack(">H", cmap[o:o + 2])[0] != 4:
                continue
            n = struct.unpack(">H", cmap[o + 6:o + 8])[0] // 2
            at = lambda base, k: struct.unpack(">H", cmap[base + 2 * k:base + 2 * k + 2])[0]
            ends, starts = o + 14, o + 16 + 2 * n
            deltas, ranges = starts + 2 * n, starts + 4 * n
            for k in range(n):
                for c in range(at(starts, k), at(ends, k) + 1):
                    r = at(ranges, k)
                    g = c if r == 0 else at(ranges + 2 * k + r, c - at(starts, k))
                    if g:
                        out[c] = (g + at(deltas, k)) & 0xFFFF
        return out

    def glyph(self, name):
        """(its outline, its advance)."""
        g = self.glyphs[name]
        outline = self.tables["glyf"][self.loca[g]:self.loca[g + 1]]
        if len(outline) < 10 or struct.unpack(">h", outline[:2])[0] <= 0:
            raise SystemExit("%s: not a simple glyph" % name)
        m = 4 * min(g, self.hmetrics - 1)
        return outline, struct.unpack(">H", self.tables["hmtx"][m:m + 2])[0]


def checksum(data):
    data += b"\0" * (-len(data) % 4)
    return sum(struct.unpack(">%dI" % (len(data) // 4), data)) & 0xFFFFFFFF


def name_table():
    texts = [(0, "Created by Kenney (www.kenney.nl). Creative Commons Zero, CC0"), (1, "Kenney Input Prompts (Phantom Tracks)"),
             (2, "Regular"), (4, "Kenney Input Prompts (Phantom Tracks)"), (6, "KenneyInputPrompts-PhantomTracks"),
             (13, "Creative Commons Zero, CC0"), (14, "http://creativecommons.org/publicdomain/zero/1.0/")]
    records = strings = b""
    for i, text in texts:
        s = text.encode("utf-16-be")
        records += struct.pack(">6H", 3, 1, 0x409, i, len(s), len(strings))
        strings += s
    return struct.pack(">3H", 0, len(texts), 6 + len(records)) + records + strings


def build(pack):
    fonts, glyphs = {}, [(b"", 1024)]  # (glyph 0: none)
    for source, name in ICONS:
        if name is None:  # (no icon of this: the name is written)
            glyphs.append((b"", 0))
            continue
        folder, base, prefix = source
        if folder not in fonts:
            fonts[folder] = Font(os.path.join(pack, folder), base)
        glyphs.append(fonts[folder].glyph(prefix + name))
    if {f.upem for f in fonts.values()} != {2048}:
        raise SystemExit("the fonts' units differ")
    glyf, loca, boxes = b"", [0], []
    for outline, _ in glyphs:
        glyf += outline + b"\0" * (-len(outline) % 4)
        loca.append(len(glyf))
        if outline:
            boxes.append(struct.unpack(">4h", outline[2:10]))
    box = (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))
    n, last = len(glyphs), FIRST + len(ICONS) - 1
    first = fonts[XB[0]].tables
    sub = struct.pack(">7H", 4, 32, 0, 4, 4, 1, 0) + struct.pack(">2H", last, 0xFFFF) + struct.pack(">H", 0)
    sub += struct.pack(">2H", FIRST, 0xFFFF) + struct.pack(">2H", (1 - FIRST) & 0xFFFF, 1) + struct.pack(">2H", 0, 0)
    head = bytearray(first["head"])
    head[8:12] = b"\0" * 4
    head[36:44] = struct.pack(">4h", *box)
    head[50:52] = struct.pack(">h", 1)
    hhea = bytearray(first["hhea"])
    hhea[4:8] = struct.pack(">2h", box[3], box[1])
    hhea[34:36] = struct.pack(">H", n)
    maxp = bytearray(first["maxp"])
    for f in fonts.values():  # (each limit: the largest of the fonts')
        for at in range(6, 32, 2):
            v = max(struct.unpack(">H", maxp[at:at + 2])[0], struct.unpack(">H", f.tables["maxp"][at:at + 2])[0])
            maxp[at:at + 2] = struct.pack(">H", v)
    maxp[4:6] = struct.pack(">H", n)
    os2 = bytearray(first["OS/2"])
    os2[64:68] = struct.pack(">2H", FIRST, last)
    tables = {
        "OS/2": bytes(os2), "cmap": struct.pack(">2H2HI", 0, 1, 3, 1, 12) + sub, "glyf": glyf, "head": bytes(head),
        "hhea": bytes(hhea),
        "hmtx": b"".join(struct.pack(">Hh", adv, struct.unpack(">h", o[2:4])[0] if o else 0) for o, adv in glyphs),
        "loca": struct.pack(">%dI" % len(loca), *loca), "maxp": bytes(maxp), "name": name_table(),
        "post": struct.pack(">IIhhIIIII", 0x00030000, 0, 0, 0, 0, 0, 0, 0, 0),
    }
    power = 1
    while power * 2 <= len(tables):
        power *= 2
    out = struct.pack(">I4H", 0x00010000, len(tables), power * 16, power.bit_length() - 1, (len(tables) - power) * 16)
    at, body = 12 + 16 * len(tables), b""
    head_at = 0
    for tag in sorted(tables):
        data = tables[tag]
        if tag == "head":
            head_at = at + len(body)
        out += struct.pack(">4sIII", tag.encode(), checksum(data), at + len(body), len(data))
        body += data + b"\0" * (-len(data) % 4)
    out = bytearray(out + body)
    out[head_at + 8:head_at + 12] = struct.pack(">I", (0xB1B0AFBA - checksum(bytes(out))) & 0xFFFFFFFF)
    return bytes(out)


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    fonts = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "frontend", "res", "fonts")
    data = build(sys.argv[1])
    with open(os.path.join(fonts, "KenneyInputPrompts.ttf"), "wb") as f:
        f.write(data)
    print("%d icons, %d bytes" % (sum(1 for _, n in ICONS if n), len(data)))


if __name__ == "__main__":
    main()
