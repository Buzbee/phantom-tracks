// The 3D texture filters (third_party/texfilter): each mode's size, texels that stay in melonDS's RGB6A5 range,
// on / off transparency kept on / off, the hidden colour of see-through texels not bleeding in, and the soft
// see-through pictures left alone.
#include <cstdint>
#include <cstdio>
#include <vector>

#include "texfilter.h"

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                   \
        }                                                                                 \
    } while (0)

namespace {

struct Tex {
    int w, h;
    std::vector<uint8_t> px;  // RGB6A5
    Tex(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * size_t(h_) * 4) {}
    void set(int x, int y, int r, int g, int b, int a) {
        uint8_t* p = &px[(size_t(y) * size_t(w) + size_t(x)) * 4];
        p[0] = uint8_t(r), p[1] = uint8_t(g), p[2] = uint8_t(b), p[3] = uint8_t(a);
    }
};

const int kModes[] = {TF_XBR2, TF_XBR3, TF_XBR4, TF_HQ2, TF_HQ3, TF_HQ4};

}  // namespace

int main() {
    // How much larger each mode makes a texture.
    const int scales[TF_COUNT] = {1, 1, 2, 3, 4, 2, 3, 4};
    for (int m = 0; m < TF_COUNT; m++) {
        CHECK(texfilter_scale(m) == scales[m]);
        CHECK(k_tex_filter_names[m] != nullptr && k_tex_filter_names[m][0] != 0);
    }
    CHECK(texfilter_scale(-1) == 1 && texfilter_scale(TF_COUNT) == 1);

    uint8_t* out = nullptr;
    int ow = 0, oh = 0;

    // Off and Smooth enlarge nothing; neither does an empty texture.
    Tex flat(8, 8);
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) flat.set(x, y, 63, 63, 63, 31);
    CHECK(texfilter_run(TF_OFF, flat.px.data(), 8, 8, 1, &out, &ow, &oh) == 0);
    CHECK(texfilter_run(TF_SMOOTH, flat.px.data(), 8, 8, 1, &out, &ow, &oh) == 0);
    CHECK(texfilter_run(TF_XBR2, flat.px.data(), 0, 8, 1, &out, &ow, &oh) == 0);

    // The brightest texel (63, 63, 63, 31) everywhere: every mode gives the size asked for and the same texel back,
    // so 6 bits go to 8 and back with nothing lost or wrapped.
    for (const int m : kModes) {
        const int k = texfilter_scale(m);
        CHECK(texfilter_run(m, flat.px.data(), 8, 8, 1, &out, &ow, &oh) == 1);
        CHECK(ow == 8 * k && oh == 8 * k);
        bool same = true;
        for (int i = 0; i < ow * oh; i++)
            same = same && out[i * 4] == 63 && out[i * 4 + 1] == 63 && out[i * 4 + 2] == 63 && out[i * 4 + 3] == 31;
        CHECK(same);
    }

    // A picture with every level in it (a 16 x 12 gradient with a diagonal edge, not square): in range, any mode.
    Tex grad(16, 12);
    for (int y = 0; y < 12; y++)
        for (int x = 0; x < 16; x++) grad.set(x, y, x * 4 + 3, y * 5, x > y ? 63 : 0, 31);
    for (const int m : kModes) {
        const int k = texfilter_scale(m);
        CHECK(texfilter_run(m, grad.px.data(), 16, 12, 1, &out, &ow, &oh) == 1);
        CHECK(ow == 16 * k && oh == 12 * k);
        bool in_range = true, opaque = true;
        for (int i = 0; i < ow * oh; i++) {
            in_range = in_range && out[i * 4] <= 63 && out[i * 4 + 1] <= 63 && out[i * 4 + 2] <= 63 && out[i * 4 + 3] <= 31;
            opaque = opaque && out[i * 4 + 3] == 31;
        }
        CHECK(in_range);
        CHECK(opaque);  // (nothing see-through went in)
    }

    // A cut-out (on / off transparency): a white disc on see-through black. Every texel out is fully on or off, and no
    // visible texel is darkened by the hidden black around it.
    Tex disc(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            const int dx = 2 * x - 15, dy = 2 * y - 15;
            const bool in = dx * dx + dy * dy < 13 * 13;
            disc.set(x, y, in ? 63 : 0, in ? 63 : 0, in ? 63 : 0, in ? 31 : 0);
        }
    for (const int m : kModes) {
        CHECK(texfilter_run(m, disc.px.data(), 16, 16, 1, &out, &ow, &oh) == 1);
        bool on_off = true, bright = true;
        int on = 0, off = 0;
        for (int i = 0; i < ow * oh; i++) {
            const int a = out[i * 4 + 3];
            on_off = on_off && (a == 0 || a == 31);
            if (a == 31) {
                on++;
                bright = bright && out[i * 4] >= 60 && out[i * 4 + 1] >= 60 && out[i * 4 + 2] >= 60;
            } else {
                off++;
            }
        }
        CHECK(on_off);
        CHECK(bright);  // (the see-through texels took their neighbours' colour first: no dark fringe)
        CHECK(on > 0 && off > 0);
    }
    // The same disc as a see-through format (not on / off): the outline may blend, in range.
    for (const int m : kModes) {
        CHECK(texfilter_run(m, disc.px.data(), 16, 16, 0, &out, &ow, &oh) == 1);
        bool in_range = true;
        for (int i = 0; i < ow * oh; i++) in_range = in_range && out[i * 4 + 3] <= 31 && out[i * 4] <= 63;
        CHECK(in_range);
    }

    // A soft see-through picture (a glow: more than a quarter of it partly see-through) is not enlarged; with on / off
    // transparency it would be, and one with few such texels is.
    Tex glow(8, 8);
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) glow.set(x, y, 63, 50, 20, (x + y) * 2 + 1);  // (alpha 1..29: all partly see-through)
    for (const int m : kModes) {
        CHECK(texfilter_run(m, glow.px.data(), 8, 8, 0, &out, &ow, &oh) == 0);
        CHECK(texfilter_run(m, glow.px.data(), 8, 8, 1, &out, &ow, &oh) == 1);
    }
    Tex few(8, 8);
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) few.set(x, y, 63, 50, 20, (x == 0 && y < 4) ? 15 : 31);  // (4 of 64 partly see-through)
    CHECK(texfilter_run(TF_XBR2, few.px.data(), 8, 8, 0, &out, &ow, &oh) == 1);
    CHECK(ow == 16 && oh == 16);

    // Animated textures (texfilter_changing): a place whose picture changes twice, each change within 120 frames of
    // the one before, is left unenlarged; one change, or changes 120 frames or more apart, are not; the same picture
    // again is no change; places are told apart by key and palette, key 0 included.
    static tf_anim anim;  // (zeroed: 1024 places, kept by the caller across texture cache resets)
    CHECK(sizeof anim.slot / sizeof anim.slot[0] == TF_ANIM_SLOTS);
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 1, 10) == 0);    // first seen
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 1, 20) == 0);    // same picture
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 2, 30) == 0);    // one change
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 3, 149) == 1);   // a second within 120 frames: animated
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 3, 400) == 1);   // (stays so while the picture holds)
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 4, 600) == 0);   // a change 120+ frames later starts over
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 5, 720) == 0);   // 120 frames later: still not animated
    CHECK(texfilter_changing(&anim, 0x1234, 0x40, 6, 721) == 1);   // then two quick ones: animated again
    CHECK(texfilter_changing(&anim, 0x5678, 0x40, 9, 722) == 0);   // another place
    CHECK(texfilter_changing(&anim, 0, 0, 7, 723) == 0);           // key 0 is a place like any other
    CHECK(texfilter_changing(&anim, 0, 0, 8, 724) == 0);
    CHECK(texfilter_changing(&anim, 0, 0, 9, 725) == 1);
    // Many places: the table stays its fixed size, and each place still answers sensibly (one change is never animated).
    for (uint32_t k = 0; k < 4 * TF_ANIM_SLOTS; k++) {
        CHECK(texfilter_changing(&anim, 0x10000 + k * 8, k & 0xFFF, k, 800) == 0);
        CHECK(texfilter_changing(&anim, 0x10000 + k * 8, k & 0xFFF, k + 1, 801) == 0);
    }

    if (failures) return std::fprintf(stderr, "%d failure(s)\n", failures), 1;
    std::printf("texfilter: ok\n");
    return 0;
}
