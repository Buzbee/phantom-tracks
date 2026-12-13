// The Single screen layout's layer renders (frontend/src/single_layers.hpp): the jobs it asks for, finding their
// pictures in a frame, and the 2D engine registers it reads (the backdrop background, a fade).
#include <cstdio>
#include <vector>

#include "single_layers.hpp"

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                   \
        }                                                                                 \
    } while (0)

using namespace ntr;

static LayerJob job(int engine, uint8_t layers, bool backdrop = false) {
    LayerJob j;
    j.engine = engine;
    j.layers = layers;
    j.backdrop = backdrop;
    return j;
}

static void test_wants() {
    LayerWants w;
    CHECK(w.count() == 0);
    CHECK(w.add(job(0, LayerJob::BG1 | LayerJob::OBJ)));
    CHECK(w.add(job(0, LayerJob::BG1 | LayerJob::OBJ)));  // (once)
    CHECK(w.count() == 1);
    CHECK(w.add(job(0, LayerJob::BG1 | LayerJob::OBJ, true)));  // (another: with the backdrop)
    CHECK(w.add(job(1, LayerJob::BG1 | LayerJob::OBJ)));        // (another: the other engine)
    CHECK(w.count() == 3);
    for (int i = 0; i < kMaxLayerJobs; i++) w.add(job(1, uint8_t(i + 1)));
    CHECK(w.count() == kMaxLayerJobs);
    CHECK(!w.add(job(0, 0x1F, true)));  // (full)
    LayerWants a, b;
    a.add(job(0, 1));
    b.add(job(0, 1));
    CHECK(a == b);
    b.add(job(1, 1));
    CHECK(a != b);
    b.clear();
    CHECK(b.count() == 0);
}

struct FakeRuntime {
    std::vector<int> sent;
    void set_layer_jobs(const LayerJob*, int count) { sent.push_back(count); }
};

static void test_requester() {
    FakeRuntime rt;
    LayerRequester req;
    LayerWants w;
    w.add(job(0, 2));
    req.send(rt, w);
    req.send(rt, w);  // (unchanged: not sent again)
    CHECK(rt.sent.size() == 1 && rt.sent[0] == 1);
    w.add(job(1, 4));
    req.send(rt, w);
    CHECK(rt.sent.size() == 2 && rt.sent[1] == 2);
    req.stop(rt);
    req.stop(rt);  // (once)
    CHECK(rt.sent.size() == 3 && rt.sent[2] == 0);
    LayerRequester fresh;  // (a first stop is sent: the runtime may hold jobs from before)
    fresh.stop(rt);
    CHECK(rt.sent.size() == 4);
}

static void test_find() {
    Frame f;
    const LayerJob logo = job(1, LayerJob::BG1 | LayerJob::BG2 | LayerJob::OBJ);
    const LayerJob sky = job(0, LayerJob::BG0, true);
    CHECK(find_layer(f, logo) == -1);  // (no pictures: the software renderer)
    f.layer_count = 2;
    f.layer[0].job = sky;
    f.layer[0].gl_texture = 7;
    f.layer[0].width = 342;
    f.layer[1].job = logo;
    f.layer[1].gl_texture = 0;  // (asked for, not drawn yet)
    CHECK(find_layer(f, sky) == 0);
    CHECK(find_layer(f, logo) == -1);
    f.layer[1].gl_texture = 9;
    f.layer[1].width = 256;
    CHECK(find_layer(f, logo) == 1);
    LayerJob other = logo;
    other.no_bitmap = true;
    CHECK(find_layer(f, other) == -1);
    int w = 0;
    CHECK(find_layer_pixels(f, logo, &w) == nullptr);
    uint32_t px[4] = {};
    f.layer[1].pixels = px;
    f.layer[1].pixels_width = 256;
    CHECK(find_layer_pixels(f, logo, &w) == px && w == 256);
}

static void test_registers() {
    Frame f;
    // Engine B: BG1 (priority 1) and BG3 (priority 3) on: the backdrop is BG3.
    f.dispcnt[1] = (1u << 9) | (1u << 11);
    f.bgcnt[1][1] = 1;
    f.bgcnt[1][3] = 3;
    CHECK(backdrop_bg(f, 1) == 3);
    // The same priority: the higher background is drawn under (the DS's order).
    f.bgcnt[1][1] = 3;
    CHECK(backdrop_bg(f, 1) == 3);
    f.dispcnt[1] = 0;
    CHECK(backdrop_bg(f, 1) == -1);
    // Engine A with its 3D on BG0: the 3D is not a backdrop.
    f.dispcnt[0] = 8u | (1u << 8) | (1u << 10);
    f.bgcnt[0][0] = 3;
    f.bgcnt[0][2] = 2;
    CHECK(engine_has_3d(f, 0));
    CHECK(!engine_has_3d(f, 1));
    CHECK(backdrop_bg(f, 0) == 2);
    // The screen each engine is on.
    CHECK(engine_of_screen(1, 1) == 0 && engine_of_screen(0, 1) == 1);
    CHECK(engine_of_screen(0, 0) == 0 && engine_of_screen(1, 0) == 1);
    // A fade: MASTER_BRIGHT mode 2 (down) at 8 of 16 is half.
    bool white = true;
    f.master_bright[0] = uint16_t((2 << 14) | 8);
    CHECK(master_fade(f, 0, &white) > 0.49f && master_fade(f, 0, &white) < 0.51f && !white);
    f.master_bright[0] = uint16_t((1 << 14) | 31);  // (up, past 16: all the way)
    CHECK(master_fade(f, 0, &white) == 0.0f && white);
    CHECK(master_fade(f, 1) == 1.0f);
}

static void test_title() {
    // A 1x picture, 256 wide: a logo-sized block opaque.
    std::vector<uint32_t> px(256 * 192, 0);
    CHECK(opaque_share(px.data(), 256) == 0.0f);
    for (int y = 20; y < 100; y++)
        for (int x = 40; x < 216; x++) px[size_t(y) * 256 + size_t(x)] = 0xFF804020u;
    const float s = opaque_share(px.data(), 256);
    CHECK(s > 0.25f && s < 0.32f);  // (176 x 80 of 256 x 192: 28.6 %)
    CHECK(title_logo_share(s));
    CHECK(!title_logo_share(0.0f) && !title_logo_share(0.95f));  // (no 2D: the opening; a full panel: a menu)
    // A wide picture: only its DS 256 columns count.
    std::vector<uint32_t> wide(342 * 192, 0xFF000000u);
    for (int y = 0; y < 192; y++)
        for (int x = 43; x < 299; x++) wide[size_t(y) * 342 + size_t(x)] = 0;
    CHECK(opaque_share(wide.data(), 342) == 0.0f);
    CHECK(opaque_share(nullptr, 256) == 0.0f && opaque_share(px.data(), 100) == 0.0f);
    // The banner: many sprites on an engine that is not faded out.
    Frame f;
    f.obj_count[1] = 46;
    CHECK(title_banner(f));
    f.master_bright[1] = uint16_t((2 << 14) | 12);  // (fading to black)
    CHECK(!title_banner(f));
    f.master_bright[1] = 0;
    f.obj_count[1] = 6;
    CHECK(!title_banner(f));
    // Recently: on while seen within `hold` frames; frames that cannot tell keep counting.
    Recently r;
    CHECK(!r.on(4));
    r.frame(true);
    CHECK(r.on(4));
    r.skip();
    r.frame(false);
    r.skip();
    CHECK(r.on(4));
    r.frame(false);
    CHECK(!r.on(4));
    r.frame(true);
    r.reset();
    CHECK(!r.on(4));
}

int main() {
    test_wants();
    test_title();
    test_requester();
    test_find();
    test_registers();
    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("single_layers: all checks passed\n");
    return 0;
}
