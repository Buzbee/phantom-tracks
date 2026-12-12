// What a map object is (ph_mapobj.hpp). Ported from LinkFarore's PH-PC-Recomp (commit 4797c2a), runtime/src/mapobj.c
// and romfs.c.
#include "ph_mapobj.hpp"

#include <cstring>

namespace ph::mapobj {

namespace {
bool in_ram(uint32_t a) { return a >= 0x02000000u && a < 0x02400000u; }
uint32_t le32(std::span<const uint8_t> d, size_t p) {
    return uint32_t(d[p]) | uint32_t(d[p + 1]) << 8 | uint32_t(d[p + 2]) << 16 | uint32_t(d[p + 3]) << 24;
}
uint32_t le16(std::span<const uint8_t> d, size_t p) { return uint32_t(d[p]) | uint32_t(d[p + 1]) << 8; }
bool magic(std::span<const uint8_t> d, size_t p, const char* m) {
    return p + 4 <= d.size() && std::memcmp(d.data() + p, m, 4) == 0;
}
uint32_t byte_at(const Peek& peek, uint32_t a) { return (peek(a & ~3u) >> (8 * (a & 3))) & 0xFF; }
}  // namespace

std::vector<uint8_t> lz10_decode(std::span<const uint8_t> d) {
    std::vector<uint8_t> out;
    if (d.size() < 4 || d[0] != 0x10) return out;
    const uint32_t size = uint32_t(d[1]) | uint32_t(d[2]) << 8 | uint32_t(d[3]) << 16;
    out.reserve(size);
    size_t p = 4;
    while (out.size() < size && p < d.size()) {
        const uint8_t flags = d[p++];
        for (int b = 0; b < 8 && out.size() < size; b++) {
            if (flags & (0x80 >> b)) {
                if (p + 1 >= d.size()) return {};
                const uint32_t v = uint32_t(d[p]) << 8 | d[p + 1];
                p += 2;
                const uint32_t len = (v >> 12) + 3, off = (v & 0xFFF) + 1;
                if (off > out.size()) return {};
                for (uint32_t k = 0; k < len && out.size() < size; k++) out.push_back(out[out.size() - off]);
            } else {
                if (p >= d.size()) return {};
                out.push_back(d[p++]);
            }
        }
    }
    return out.size() == size ? out : std::vector<uint8_t>{};
}

namespace {
// The NARC's file table (BTAF) and data (GMIF) chunks; 0 if not found.
void narc_chunks(std::span<const uint8_t> d, size_t& fatb, size_t& gmif) {
    fatb = gmif = 0;
    if (d.size() < 0x10 || !magic(d, 0, "NARC")) return;
    size_t p = le16(d, 0xC);
    while (p + 8 <= d.size()) {
        const uint32_t sz = le32(d, p + 4);
        if (magic(d, p, "BTAF")) fatb = p;
        if (magic(d, p, "GMIF")) gmif = p;
        if (sz < 8) break;
        p += sz;
    }
}
}  // namespace

int narc_count(std::span<const uint8_t> d) {
    size_t fatb, gmif;
    narc_chunks(d, fatb, gmif);
    return fatb && fatb + 12 <= d.size() ? int(le16(d, fatb + 8)) : 0;
}

std::span<const uint8_t> narc_member(std::span<const uint8_t> d, int i) {
    size_t fatb, gmif;
    narc_chunks(d, fatb, gmif);
    if (!fatb || !gmif || i < 0 || i >= narc_count(d) || fatb + 20 + 8 * size_t(i) > d.size()) return {};
    const uint32_t a = le32(d, fatb + 12 + 8 * size_t(i)), b = le32(d, fatb + 16 + 8 * size_t(i));
    if (b < a || gmif + 8 + size_t(b) > d.size()) return {};
    return d.subspan(gmif + 8 + a, b - a);
}

bool parse_map_file(std::span<const uint8_t> file, std::vector<Entry>& out) {
    out.clear();
    const std::vector<uint8_t> unpacked = lz10_decode(file);
    const std::span<const uint8_t> nd = unpacked.empty() ? file : std::span<const uint8_t>(unpacked);
    const int count = narc_count(nd);
    for (int i = 0; i < count; i++) {
        const std::span<const uint8_t> f = narc_member(nd, i);
        if (f.size() < 0x28 || !magic(f, 0, "BPAM")) continue;
        for (size_t p = 0x20; p + 8 <= f.size();) {
            const uint32_t sz = le32(f, p + 4);
            if (magic(f, p, "BOPM") && p + 12 <= f.size()) {  // ("MPOB", stored backwards)
                const uint32_t k = le16(f, p + 8);
                for (uint32_t j = 0; j < k && p + 12 + 28 * size_t(j + 1) <= f.size(); j++) {
                    const size_t q = p + 12 + 28 * size_t(j);
                    out.push_back({f[q], f[q + 4], f[q + 5]});
                }
                return true;
            }
            if (sz < 8) break;
            p += sz;
        }
        return false;  // (the first BPAM is the map's)
    }
    return false;
}

bool map_file_path(const std::string& path, std::string& course, int& index) {
    if (path.rfind("Map/", 0) != 0) return false;
    const size_t slash = path.find('/', 4);
    if (slash == std::string::npos || slash == 4) return false;
    const std::string name = path.substr(slash + 1);
    if (name.size() < 8 || name.rfind("map", 0) != 0 || name.substr(name.size() - 4) != ".bin") return false;
    const std::string digits = name.substr(3, name.size() - 7);
    if (digits.empty() || digits.size() > 3) return false;
    for (char ch : digits)
        if (ch < '0' || ch > '9') return false;
    course = path.substr(4, slash - 4), index = std::stoi(digits);
    return course.find('/') == std::string::npos;
}

Library build_library(const std::vector<std::string>& paths, const ReadFile& read) {
    Library lib;
    for (size_t i = 0; i < paths.size(); i++) {
        std::string course;
        int index = 0;
        if (!map_file_path(paths[i], course, index)) continue;
        if (const auto it = lib.find(course); it != lib.end() && it->second.size() >= 64) continue;
        MapList m;
        m.index = index;
        if (parse_map_file(read(i), m.entries)) lib[course].push_back(std::move(m));
    }
    return lib;
}

void Typer::frame(const Peek& peek) {
    if (!lib_) return;
    const uint32_t mm = peek(kMapManager);
    if (!in_ram(mm)) return;
    const uint32_t c = peek(mm);
    if (!in_ram(c)) return;
    std::string name;
    for (uint32_t i = 0; i < 16; i++) {
        const char ch = char(byte_at(peek, c + 0xC + i));
        if (!ch) break;
        if (!(ch == '_' || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) return;
        name += ch;
    }
    if (name.empty()) return;
    if (name != course_) course_ = name, sig_ = 0, typed_.clear();
    const uint32_t mgr = peek(kObjManager);
    uint32_t sig = 0;
    if (in_ram(mgr)) {
        const uint32_t arr = peek(mgr + 0xC), n = peek(mgr + 0x10);
        sig = arr * 31u + n * 7u + byte_at(peek, c + 0x1C) * 131u + byte_at(peek, c + 0x1D) * 1031u;
        if (in_ram(arr) && n) sig ^= peek(arr) * 17u ^ peek(arr + 4 * (n - 1)) * 13u;
    }
    if (sig != sig_) sig_ = sig, retype(peek, c);
}

void Typer::retype(const Peek& peek, uint32_t c) {
    typed_.clear();
    const uint32_t mgr = peek(kObjManager);
    if (!in_ram(mgr)) return;
    const uint32_t arr = peek(mgr + 0xC), n = peek(mgr + 0x10);
    if (!in_ram(arr) || n > 512) return;
    const auto found = lib_->find(course_);
    static const std::vector<MapList> kNone;
    const std::vector<MapList>& maps = found == lib_->end() ? kNone : found->second;
    // the map the course's grid says Link is on (+0x1C grid x / y, +0x20 the grid: the map file's number); floors
    // of one dungeon can share most of their layout, so matching by tiles alone could pick a sibling floor.
    // Otherwise (or if it matches badly) the course's map file whose entries match the most.
    int want = -1;
    const uint32_t gx = byte_at(peek, c + 0x1C), gy = byte_at(peek, c + 0x1D);
    if (gx < 10 && gy < 10)
        if (const uint32_t v = byte_at(peek, c + 0x20 + gx * 10 + gy); v != 0xFF) want = int(v);
    const auto score = [&](const MapList& m) {
        int sc = 0;
        for (uint32_t i = 0; i < n; i++) {
            const uint32_t o = peek(arr + 4 * i);
            if (!in_ram(o)) continue;
            const uint32_t tx = byte_at(peek, o + 0x14), tz = byte_at(peek, o + 0x15);
            for (const Entry& e : m.entries)
                if (e.tx == tx && e.tz == tz) {
                    sc++;
                    break;
                }
        }
        return sc;
    };
    int best = -1, best_sc = 0;
    for (size_t m = 0; m < maps.size(); m++)
        if (const int sc = score(maps[m]); sc > best_sc) best_sc = sc, best = int(m);
    for (size_t m = 0; m < maps.size(); m++)
        if (maps[m].index == want && score(maps[m]) * 2 >= best_sc) best = int(m);  // (the grid's, unless plainly wrong)
    std::vector<bool> used(best >= 0 ? maps[size_t(best)].entries.size() : 0, false);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t o = peek(arr + 4 * i);
        if (!in_ram(o)) continue;
        const uint32_t tx = byte_at(peek, o + 0x14), tz = byte_at(peek, o + 0x15);
        int type = -1;
        if (best >= 0) {  // the first unused entry on that tile (the entries keep the objects' order)
            const std::vector<Entry>& es = maps[size_t(best)].entries;
            for (size_t k = 0; k < es.size(); k++)
                if (!used[k] && es[k].tx == tx && es[k].tz == tz) {
                    type = es[k].type, used[k] = true;
                    break;
                }
        }
        typed_.push_back({o, peek(o), type});
    }
    // objects the map file did not place (spawned later): by their class
    for (Typed& t : typed_)
        if (t.type < 0)
            for (const Typed& u : typed_)
                if (u.type >= 0 && u.vt == t.vt) {
                    t.type = u.type;
                    break;
                }
}

int Typer::type(uint32_t obj, const Peek& peek) const {
    for (const Typed& t : typed_)
        if (t.obj == obj) return t.vt == peek(obj) ? t.type : -1;  // (freed, or another object there now)
    return -1;
}

}  // namespace ph::mapobj
