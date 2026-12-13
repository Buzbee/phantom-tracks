// The in-game text rules (frontend/src/bmg_text.hpp): parsing, the page CRC, rewriting a message's pages (codes kept,
// tokens named, whole pages padded) and rebuilding a message file. The message file is made up here: no game text.
#include <cstdio>
#include <cstring>
#include <string>

#include "bmg_text.hpp"

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                   \
        }                                                                                 \
    } while (0)

using namespace ntr::bmg;

static Units units(const char* s) {
    Units u;
    for (; *s; s++) u.push_back(uint16_t(uint8_t(*s)));
    return u;
}
static std::string text_of(const Units& u) {  // (codes as '#')
    std::string s;
    for (size_t i = 0; i < u.size(); i++) {
        if (u[i] == 0x1A) {
            const int k = std::max(2, (u[i + 1] & 0xFF) / 2);
            s += '#';
            i += size_t(k) - 1;
            continue;
        }
        s += char(u[i]);
    }
    return s;
}
static uint32_t crc_of(const Units& u, int a, int b) { return page_crc(u.data(), a, b); }
static std::string hex(uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%08x", v);
    return b;
}
static const Names kNames = [](std::string_view t) -> std::string {
    if (t == "A") return "Enter";
    if (t == "B") return "Esc";
    return "";
};

static void test_parse() {
    const auto r = parse_rules("# a comment\n@ main_isl 4 0-1 0000abcd mic\nline one\nline two\n--pad\npad line\n\n"
                               "@ sea 7 2 12345678\nonly\n@ bad header\nignored\n");
    CHECK(r.size() == 2);
    CHECK(r[0].file == "main_isl" && r[0].msg == 4 && r[0].p0 == 0 && r[0].p1 == 1 && r[0].crc == 0xabcd);
    CHECK(r[0].flags == "mic");
    CHECK(r[0].any == "line one\nline two" && r[0].pad == "pad line" && r[0].phone.empty());
    CHECK(r[1].file == "sea" && r[1].p0 == 2 && r[1].p1 == 2 && r[1].any == "only" && r[1].pad.empty());
}

static void test_crc() {
    CHECK(crc32(0, "123456789", 9) == 0xCBF43926u);  // (zlib's check value)
    // A code counts as "{hex}" of its bytes after the length unit.
    Units u = {'a', 0x1A, 0xFF08, 0x0000, 0x0001};  // a, then colour 1 (8 bytes: 1A 00 08 FF 00 00 01 00)
    const char16_t* expect = u"a{08ff00000100}";
    std::string bytes;
    for (const char16_t* p = expect; *p; p++) bytes += char(*p & 0xFF), bytes += char(*p >> 8);
    CHECK(page_crc(u.data(), 0, int(u.size())) == crc32(0, bytes.data(), bytes.size()));
}

static void test_rewrite_message() {
    // Two pages: "Hi there\nTap me\nto talk." and "Bye".
    const Units in = units("Hi there\nTap me\nto talk.\nBye");
    const uint32_t c0 = crc_of(in, 0, 24);  // (page 0: the first three lines, without the third's '\n')
    const std::string text = "@ f 3 0 " + hex(c0) + "\nHi there\n{c2}Press {A}{c0}\nto talk.\n--pad\nPad {A} {Z}\n";
    const auto rules = parse_rules(text);
    Units out;
    CHECK(rewrite_message(rules, "f", 3, in, kKeyboard, kNames, out));
    CHECK(text_of(out) == "Hi there\n#Press Enter#\nto talk.\nBye");
    CHECK(rewrite_message(rules, "f", 3, in, kPad, kNames, out));
    CHECK(text_of(out) == "Pad Enter {Z}\n\n\nBye");  // (a page padded to three lines; an unknown token as it is)
    CHECK(rewrite_message(rules, "f", 3, in, kPhone, kNames, out) && text_of(out) == "Pad Enter {Z}\n\n\nBye");
    const auto phone = parse_rules(text + "--phone\nTouch or {A}\n");
    CHECK(rewrite_message(phone, "f", 3, in, kPhone, kNames, out) && text_of(out) == "Touch or Enter\n\n\nBye");
    CHECK(rewrite_message(phone, "f", 3, in, kPad, kNames, out) && text_of(out) == "Pad Enter {Z}\n\n\nBye");
    CHECK(!rewrite_message(rules, "f", 3, in, kTouch, kNames, out));  // (the stylus: the game's own text)
    CHECK(!rewrite_message(rules, "f", 4, in, kKeyboard, kNames, out));
    CHECK(!rewrite_message(rules, "g", 3, in, kKeyboard, kNames, out));
    const Units other = units("Hi there\nTap you\nto talk.\nBye");  // (another page: the CRC does not match)
    CHECK(!rewrite_message(rules, "f", 3, other, kKeyboard, kNames, out));
    // Each page's CRC, as a rule for it gives it.
    const std::vector<uint32_t> crcs = page_crcs(in);
    CHECK(crcs.size() == 2 && crcs[0] == c0 && crcs[1] == crc_of(in, 25, 28));
    CHECK(page_crcs(Units{}).size() == 1);  // (an empty message: one empty page)
}

// A message file: INF1 (entries of 8 bytes: an offset and an attribute word), DAT1, and a third section after it.
static std::vector<uint8_t> make_file(const std::vector<Units>& msgs) {
    std::vector<uint8_t> dat = {0, 0};  // (offset 0: an empty message first, as the game's files have)
    std::vector<uint32_t> offs;
    for (const Units& m : msgs) {
        offs.push_back(uint32_t(dat.size()));
        for (uint16_t v : m) dat.push_back(uint8_t(v)), dat.push_back(uint8_t(v >> 8));
        dat.push_back(0), dat.push_back(0);
    }
    while ((dat.size() + 8) % 32) dat.push_back(0);
    std::vector<uint8_t> f(0x20, 0);
    std::memcpy(f.data(), "MESGbmg1", 8);
    f[0xC] = 3, f[0x10] = 2;
    const auto put32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) f.push_back(uint8_t(v >> (8 * i))); };
    const uint32_t inf_sz = (0x10 + 8 * uint32_t(offs.size()) + 31) & ~31u;
    const size_t inf = f.size();
    f.insert(f.end(), {'I', 'N', 'F', '1'});
    put32(inf_sz);
    f.push_back(uint8_t(offs.size())), f.push_back(0), f.push_back(8), f.push_back(0);  // (the count, the entry size)
    put32(0);
    for (uint32_t o : offs) put32(o), put32(0x11223344);
    f.resize(inf + inf_sz, 0);
    f.insert(f.end(), {'D', 'A', 'T', '1'});
    put32(uint32_t(dat.size() + 8));
    f.insert(f.end(), dat.begin(), dat.end());
    f.insert(f.end(), {'M', 'I', 'D', '1'});
    put32(16);
    put32(0xCAFEF00D), put32(0x12345678);
    const uint32_t size = uint32_t(f.size());
    for (int i = 0; i < 4; i++) f[8 + i] = uint8_t(size >> (8 * i));
    return f;
}

static Units message_at(const std::vector<uint8_t>& f, int m) {
    uint32_t o = 0x20, inf = 0, dat = 0;
    for (int i = 0; i < 3; i++) {
        uint32_t sz;
        std::memcpy(&sz, &f[o + 4], 4);
        if (!std::memcmp(&f[o], "INF1", 4)) inf = o;
        if (!std::memcmp(&f[o], "DAT1", 4)) dat = o;
        o += sz;
    }
    uint32_t off;
    std::memcpy(&off, &f[inf + 0x10 + 8 * size_t(m)], 4);
    Units u;
    for (size_t p = dat + 8 + off; f[p] || f[p + 1]; p += 2) u.push_back(uint16_t(f[p] | f[p + 1] << 8));
    return u;
}

static void test_rewrite_file() {
    const Units m0 = units("Keep me"), m1 = units("Tap the\nsign to\nread it."), m2 = units("Last");
    const std::vector<uint8_t> f = make_file({m0, m1, m2});
    const uint32_t c = crc_of(m1, 0, int(m1.size()));
    const auto rules = parse_rules("@ sea 1 0 " + hex(c) + "\nPress {A} by the sign\nto read it, a much longer line now.\n");
    Rebuilt out;
    CHECK(!rewrite_file(rules, "land", f.data(), uint32_t(f.size()), kKeyboard, kNames, out));  // (no rules for it)
    CHECK(!rewrite_file(rules, "sea", f.data(), uint32_t(f.size()), kTouch, kNames, out));
    CHECK(rewrite_file(rules, "sea", f.data(), uint32_t(f.size()), kKeyboard, kNames, out));
    const std::vector<uint8_t>& g = out.bytes;
    CHECK(int64_t(g.size()) == int64_t(f.size()) + out.delta && out.delta > 0 && out.delta % 32 == 0);
    CHECK(text_of(message_at(g, 0)) == "Keep me");
    CHECK(text_of(message_at(g, 1)) == "Press Enter by the sign\nto read it, a much longer line now.");
    CHECK(text_of(message_at(g, 2)) == "Last");
    uint32_t sz;
    std::memcpy(&sz, &g[8], 4);
    CHECK(sz == g.size());
    CHECK(!std::memcmp(&g[g.size() - 16], "MID1", 4));  // (the section after the text moved with it)
    CHECK(out.dat_end == f.size() - 16);
    const auto read = [&](uint32_t o) { uint32_t v = 0; if (o + 4 <= g.size()) std::memcpy(&v, &g[o], 4); return v; };
    CHECK(file_size(read) == g.size());
    CHECK(file_size([](uint32_t) { return 0u; }) == 0);
    // The attribute words and the INF1 entries' order are kept.
    uint32_t attr;
    std::memcpy(&attr, &g[0x20 + 0x10 + 8 + 4], 4);
    CHECK(attr == 0x11223344);
    std::vector<uint8_t> not_bmg = f;
    not_bmg[0x10] = 1;  // (not UTF-16)
    CHECK(!rewrite_file(rules, "sea", not_bmg.data(), uint32_t(not_bmg.size()), kKeyboard, kNames, out));
}

int main() {
    test_parse();
    test_crc();
    test_rewrite_message();
    test_rewrite_file();
    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::puts("bmg_text: all checks passed");
    return 0;
}
