#include "realtime_light.hpp"

#include <algorithm>
#include <cmath>

namespace ntr::remaster {

Vec3 normalized(Vec3 v) {
    const float n = std::sqrt(dot(v, v));
    return n < 1e-9f ? Vec3{0, 1, 0} : v * (1.0f / n);
}

bool make_unproject(const float cam[16], const float proj[16], float x_scale, Unproject& out) {
    // world (row vector, 1) times this 4x3 is (X, Y, w): the X, Y and w columns of camera * projection.
    double c[4][3];
    const int column[3] = {0, 1, 3};
    for (int r = 0; r < 4; r++)
        for (int k = 0; k < 3; k++) {
            double s = 0;
            for (int j = 0; j < 4; j++) s += double(cam[r * 4 + j]) * proj[j * 4 + column[k]];
            c[r][k] = k == 0 ? s * x_scale : s;
        }
    const double det = c[0][0] * (c[1][1] * c[2][2] - c[1][2] * c[2][1]) - c[0][1] * (c[1][0] * c[2][2] - c[1][2] * c[2][0]) +
                       c[0][2] * (c[1][0] * c[2][1] - c[1][1] * c[2][0]);
    if (!(std::fabs(det) > 1e-12)) return false;
    double i[3][3];  // the inverse of its 3x3 part
    for (int r = 0; r < 3; r++)
        for (int k = 0; k < 3; k++) {
            const int r1 = (k + 1) % 3, r2 = (k + 2) % 3, k1 = (r + 1) % 3, k2 = (r + 2) % 3;
            i[r][k] = (c[r1][k1] * c[r2][k2] - c[r1][k2] * c[r2][k1]) / det;
        }
    const auto row = [&](int r) { return Vec3{float(i[r][0]), float(i[r][1]), float(i[r][2])}; };
    out.x = row(0), out.y = row(1), out.depth = row(2);
    double o[3];
    for (int k = 0; k < 3; k++) o[k] = -(c[3][0] * i[0][k] + c[3][1] * i[1][k] + c[3][2] * i[2][k]);
    out.origin = {float(o[0]), float(o[1]), float(o[2])};
    return true;
}

Vec3 Unproject::back(Vec3 p) const {
    const Vec3 v = p - origin;
    const float det = dot(x, cross(y, depth));
    if (det == 0) return {};
    return Vec3{dot(v, cross(y, depth)), dot(x, cross(v, depth)), dot(x, cross(y, v))} * (1 / det);
}

bool Unproject::in_picture(Vec3 p) const {
    const Vec3 c = back(p);
    return c.z > 0 && std::fabs(c.x) < c.z * 0.95f && std::fabs(c.y) < c.z * 0.95f;
}

bool drawn_along(Vec3 a, Vec3 b, Vec3 c, Vec3 travel, bool front, bool back, bool mirrored) {
    // (GPU3D's culling: b . ((a - b) x (c - b)) in (X, Y, w), below 0 for the front)
    float side = dot(travel, cross(a - b, c - b));
    if (mirrored) side = -side;
    return side < 0 ? front : side > 0 && back;
}

bool is_flat_sheet(const Vec3* v, int n) {
    if (n < 3) return false;
    float lo_y = v[0].y, hi_y = v[0].y, span2 = 0;
    for (int i = 0; i < n; i++) {
        lo_y = std::min(lo_y, v[i].y);
        hi_y = std::max(hi_y, v[i].y);
        const Vec3 e = v[(i + 1) % n] - v[i];
        span2 = std::max(span2, dot(e, e));
    }
    return (hi_y - lo_y) < 0.05f && span2 > 12.0f * 12.0f;
}

ShadowView snapped_shadow_view(Vec3 focus, Vec3 to_sun, float extent, float depth, int resolution) {
    const Vec3 forward = normalized(to_sun) * -1.0f;
    const Vec3 up0 = std::fabs(forward.y) > 0.95f ? Vec3{0, 0, 1} : Vec3{0, 1, 0};
    const Vec3 right = normalized(cross(up0, forward)), up = normalized(cross(forward, right));
    ShadowView v;
    v.texel = 2 * extent / float(resolution);
    const float x = std::floor(dot(focus, right) / v.texel) * v.texel, y = std::floor(dot(focus, up) / v.texel) * v.texel;
    const float z = dot(focus, forward), e = 1 / extent, d = 1 / depth;
    const float m[16] = {right.x * e, up.x * e, forward.x * d, 0, right.y * e, up.y * e, forward.y * d, 0,
                         right.z * e, up.z * e, forward.z * d, 0, -x * e,      -y * e,   -z * d,        1};
    std::copy(m, m + 16, v.m);
    return v;
}

float glow_of(const TextureLook& t) {
    const float hi = std::max({t.r, t.g, t.b}), lo = std::min({t.r, t.g, t.b});
    if (hi <= 0) return 0;
    const auto ramp = [](float v, float a, float b) { return std::clamp((v - a) / (b - a), 0.0f, 1.0f); };
    // (pale yellow is sunlit foam, sand or a rail; pale cyan is sea spray or wake: both must be stronger to count)
    const float yellow = t.b < std::min(t.r, t.g) ? ramp(std::min(t.r, t.g) / hi, 0.91f, 0.95f) : 0;
    const float cyan = t.r < std::min(t.g, t.b) ? ramp(std::min(t.g, t.b) / hi, 0.88f, 0.92f) : 0;
    const float from = 0.25f + 0.3f * yellow + 0.45f * cyan;
    return ramp(hi, 0.55f, 0.8f) * ramp((hi - lo) / hi, from, from + 0.25f) * ramp(t.soft, 0.1f, 0.3f);
}

bool fire_coloured(float r, float g, float b) { return r > 0.75f && g < r && b < 0.45f * r; }

bool burns(const TextureLook& t, bool lit, bool moves) { return !lit && t.vivid > (moves ? 0.35f : 0.7f); }

void LightTracker::update(const std::vector<GlowSpot>& spots, int steps, Vec3 focus, const Unproject* view) {
    if (const Vec3 d = focus - focus_; dot(d, d) > kJump * kJump) lights_.clear();
    focus_ = focus;
    struct Cluster {
        Vec3 sum, color;
        float weight = 0, size = 0;
        Vec3 at() const { return sum * (1 / weight); }
    };
    std::vector<Cluster> clusters;
    for (const GlowSpot& s : spots) {
        const float w = s.glow * s.size * s.size;
        if (!(w > 0)) continue;
        Cluster* c = nullptr;
        for (Cluster& k : clusters) {
            const Vec3 d = k.at() - s.at;
            if (dot(d, d) < kMerge * kMerge) {
                c = &k;
                break;
            }
        }
        if (!c) c = &clusters.emplace_back();
        c->sum = c->sum + s.at * w, c->color = c->color + s.color * w, c->weight += w, c->size = std::max(c->size, s.size);
    }
    for (Track& t : lights_) t.seen = false;
    for (const Cluster& c : clusters) {
        const Vec3 at = c.at();
        Vec3 color = c.color * (1 / c.weight);
        color = color * (1 / std::max({color.x, color.y, color.z, 1e-3f}));
        const float radius = std::clamp(c.size * 4.0f, 3.0f, 9.0f);
        Track* best = nullptr;
        float best_d = kMerge * kMerge;
        for (Track& t : lights_) {
            const Vec3 d = t.l.at - at;
            if (!t.seen && dot(d, d) < best_d) best = &t, best_d = dot(d, d);
        }
        if (!best) {
            best = &lights_.emplace_back();
            best->l = {at, color, 0, radius};
        }
        best->seen = true, best->held = 0;
        if (steps > 0) {
            // (a flame's polygons bob about: follow slowly when near, at once when it really moves)
            const float k = best_d < 0.04f ? 0.15f : 0.6f;
            best->l.at = best->l.at + (at - best->l.at) * k;
            best->l.color = best->l.color + (color - best->l.color) * 0.1f;
            best->l.radius += (radius - best->l.radius) * 0.1f;
        }
    }
    if (steps <= 0) return;
    const float step = float(std::min(steps, 8)) / 16.0f;
    for (Track& t : lights_) {
        if (!t.seen) t.held += steps;
        const bool outside = view && t.held < kHold && !view->in_picture(t.l.at);
        if (t.seen || !outside) t.l.strength = std::clamp(t.l.strength + (t.seen ? step : -step), 0.0f, 1.0f);
    }
    std::erase_if(lights_, [](const Track& t) { return !t.seen && t.l.strength <= 0; });
    std::stable_sort(lights_.begin(), lights_.end(), [&](const Track& a, const Track& b) {
        const Vec3 da = a.l.at - focus, db = b.l.at - focus;
        return dot(da, da) < dot(db, db);
    });
}

std::vector<PointLight> LightTracker::lights() const {
    std::vector<PointLight> out;
    for (const Track& t : lights_)
        if (t.l.strength > 0 && int(out.size()) < kMax) out.push_back(t.l);
    return out;
}

}  // namespace ntr::remaster
