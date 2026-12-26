// Real-time lighting: the maths, with no graphics calls and nothing of the emulator in it, so it is unit tested on its
// own (tests/test_realtime_light.cpp). runtime/src/gl_lighting.cpp draws with it.
// (The snapped shadow matrix comes from the remaster building blocks, enhanced_shadows.cpp.)
// HARD RULE: no melonDS headers in engine/remaster/.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ntr::remaster {

struct Vec3 {
    float x = 0, y = 0, z = 0;
};
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 normalized(Vec3 v);  // (0, 1, 0) for no direction

// ---- from the picture back to the world ----------------------------------------------------------------------------
// The DS draws a point p of the world at clip = p camera projection (row vectors). Everything the lighting reads is in
// (X, Y, w): X and Y the clip coordinates, w the depth the DS keeps in its w-buffer. Unproject takes those to the world:
// world = X x + Y y + w depth + origin. Works for any affine camera and perspective projection.
struct Unproject {
    Vec3 x, y, depth, origin;
    Vec3 operator()(float cx, float cy, float w) const { return x * cx + y * cy + depth * w + origin; }
    Vec3 eye() const { return origin; }        // (the world's point with X = Y = w = 0, when the projection has no offset)
    Vec3 forward() const { return normalized(depth); }
    bool mirrored() const { return dot(x, cross(y, depth)) < 0; }
    Vec3 back(Vec3 p) const;             // the way round: a point of the world as (X, Y, w)
    bool in_picture(Vec3 p) const;       // (a little inside its edges)
};
// `camera` and `projection`: row-major 4x4 as the DS loads them (as numbers, not 20.12); `x_scale`: what X was multiplied
// by after the projection (widescreen). False when they cannot be inverted.
bool make_unproject(const float camera[16], const float projection[16], float x_scale, Unproject& out);

// Whether the DS would draw this side of a polygon to someone looking along `travel` (the light's way): `front`, `back`:
// the sides it draws (attribute bits 7 and 6). The games' rooms have ceilings that are only drawn from below; the player
// looks through them from above, and so must the light.
bool drawn_along(Vec3 a, Vec3 b, Vec3 c, Vec3 travel, bool front, bool back, bool mirrored);
// A huge flat horizontal sheet (an ocean horizon plane, a room's base floor) sits at the bottom of the world and casts
// no real shadow, but where it overlaps an animated wave or terrain mesh it shadows the dips below it.
bool is_flat_sheet(const Vec3* v, int n);

// ---- the sun's shadow map ------------------------------------------------------------------------------------------
struct ShadowView {
    float m[16] = {};      // column-major, world to the shadow map's clip space (-1 to 1)
    float texel = 0;       // the world size of one of its pixels
};
// The light from `to_sun`, over a square of `extent` world units to each side of `focus` and `depth` along the light.
// The square moves in whole pixels of the map, so shadows hold still while the camera moves.
ShadowView snapped_shadow_view(Vec3 focus, Vec3 to_sun, float extent, float depth, int resolution);

// ---- lights found in the scene -------------------------------------------------------------------------------------
// What a texture looks like: its mean colour (weighted by how solid each point is), 0 to 1, and how much of it is
// see-through by degrees (0: all solid or cut out).
struct TextureLook {
    float r = 0, g = 0, b = 0;
    float soft = 0;
    float vivid = 0;  // how much of it is bright and strongly coloured in a fire's colours (red to yellow)
};
bool fire_coloured(float r, float g, float b);
// How much a small see-through picture looks like something that glows, 0 to 1: bright and strongly coloured
// (a flame, a magic light), not white, pale yellow or pale cyan (smoke, sparkles, foam, sea spray) nor dark.
float glow_of(const TextureLook& t);
// Whether a solid surface gives light itself (lava, a solid flame), so that no shadow can be seen on it. `lit`: the game
// lets its own lights shade it; `moves`: its picture slides over it.
bool burns(const TextureLook& t, bool lit, bool moves);

struct GlowSpot {  // one glowing polygon
    Vec3 at;
    float size = 0;  // its longest side
    float glow = 0;
    Vec3 color;
};
struct PointLight {
    Vec3 at;
    Vec3 color;        // (its brightest channel is 1)
    float strength = 0;  // 0 to 1: how far faded in
    float radius = 0;
};

// The lights of a scene from frame to frame: glowing polygons near each other are one light; a light fades in and out
// (a flame's picture blinks, or its polygon is not drawn for a frame), keeps its place in the list, and follows what
// glows without jumping about with the flame's flicker. The games do not draw what is outside the picture: a light that
// is gone from there stays lit for a while, as what it shines on can still be seen.
class LightTracker {
public:
    static constexpr int kMax = 8;
    static constexpr float kMerge = 1.25f;  // world units
    static constexpr int kHold = 600;        // emulated frames an unseen light outside the picture stays
    static constexpr float kJump = 6.0f;     // `focus` going further than this at once: another place, all lights go
    void reset() { lights_.clear(); }
    // `steps`: the emulated frames since the last call (0: the same moment drawn again, places only). `focus`: what the
    // camera looks at (the nearest lights to it are kept when there are too many).
    // `view`: the picture's, to know what is outside it (nullptr: nothing is).
    void update(const std::vector<GlowSpot>& spots, int steps, Vec3 focus, const Unproject* view = nullptr);
    std::vector<PointLight> lights() const;  // at most kMax, all with strength > 0

private:
    struct Track {
        PointLight l;
        bool seen = false;
        int held = 0;  // emulated frames since it was last seen
    };
    std::vector<Track> lights_;
    Vec3 focus_;
};

}  // namespace ntr::remaster
