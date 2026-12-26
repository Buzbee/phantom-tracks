// Real-time lighting on the finished 3D picture, before engine A composites it with its 2D (so the HUD, text and menus
// are never lit): shadows from one sun, and light from what glows in the scene (flames, magic). OpenGL renderer only.
// The shadow map is drawn from the scene's own polygons (ntr/light_capture.h); each pixel's place in the world comes
// from the depth buffer. The maths is in engine/remaster/realtime_light.hpp.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "../../remaster/realtime_light.hpp"

namespace melonDS {
class GPU;
struct FfccLightScene;
}

namespace ntr {

class GlLighting {
public:
    GlLighting() = default;
    GlLighting(const GlLighting&) = delete;
    GlLighting& operator=(const GlLighting&) = delete;
    ~GlLighting();  // needs the GL context current

    // Off by default. While off nothing is captured or drawn. True when it changed (the 3D must be drawn again).
    bool set(bool on);
    bool on() const { return on_; }
    void frame();  // once per emulated frame

    // The hook: the 3D picture in `color`, its depth in `depth` (0: none, nothing is done), `w` x `h` pixels.
    void post(melonDS::GPU& gpu, unsigned color, unsigned depth, int w, int h);
    // The GL context was made again (another renderer): its objects are gone.
    void forget();

private:
    struct Batch {
        uint64_t texture;  // (0: solid)
        uint32_t texparam;
        int first, count;
    };
    struct Look {
        remaster::TextureLook look;
        int age = 0;
    };
    void release();
    bool ensure(int w, int h);
    void build(melonDS::GPU& gpu, const melonDS::FfccLightScene& s, const remaster::Unproject& u);
    const remaster::TextureLook& look_of(melonDS::GPU& gpu, uint32_t texparam, uint32_t texpal);

    bool on_ = false, failed_ = false;
    int steps_ = 0;
    unsigned shadow_program_ = 0, light_program_ = 0, vao_ = 0, empty_vao_ = 0, vbo_ = 0;
    unsigned shadow_tex_ = 0, shadow_fb_ = 0, copy_tex_ = 0, copy_fb_ = 0, fb_ = 0;
    int w_ = 0, h_ = 0;
    std::vector<float> vertices_;
    std::vector<Batch> batches_;
    std::vector<remaster::GlowSpot> spots_;
    std::unordered_map<uint64_t, Look> looks_;
    remaster::LightTracker tracker_;
    float mean_ = 0;  // the mean depth of the scene, eased
    int logged_ = 0;
};

}  // namespace ntr
