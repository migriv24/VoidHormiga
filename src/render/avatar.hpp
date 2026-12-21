/* render/avatar.hpp — the drawn avatars: an ant for a person, a box for a
 * station (2026-12-18; okf/concepts/sections/plaza.md §3, "the plaza's box
 * figures"; the author: "a custom 'ant' avatar thing, so it fits more with
 * 'hormiga'", "different looking ones for servers").
 *
 * WHAT IT IS. A person with no picture is drawn as a small ant on a disc of
 * their colour; a station is drawn as a crate on a rounded square. The shape is
 * not chosen, it is grown from a seed: a person's pin when we know it (so the
 * same person looks the same on every device), else their name and colour. Two
 * people who pick the same colour still look different.
 *
 * WHAT IT IS NOT. An identity. A look can be copied as easily as a name; the
 * pin and its pattern are what cannot (plaza §8), and Plaza shows both.
 *
 * Pure and view-free (render/ holds no ImGui, tools/check_layering.py): the
 * look is numbers, and `ant_shape` / `box_shape` turn it into primitives in a
 * unit square ([-1, 1] on both axes, y down). app/avatar_draw.hpp draws them with
 * ImDrawList; a rasteriser could draw the same list into a PNG later.
 * O(1) per avatar: cheap at any number of people. */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/look.hpp"  // the look's bytes, and seed_bytes

namespace hormiga::avatar {

inline std::string person_seed(const std::string& pin, const std::string& name, const std::string& color) {
    return pin.empty() ? "name:" + name + "|" + color : "pin:" + pin;
}

/* Every proportion of the ant, in sd_ant's units (render/app_icon.hpp): the
 * launcher's ant is the default look, and a person's ant varies around it. */
struct AntLook {
    float head_rx = 1.5f, head_ry = 1.3f;
    float thorax_rx = 1.1f, thorax_ry = 1.7f;
    float gaster_rx = 2.1f, gaster_ry = 2.8f;
    int nodes = 1;            // the waist: one petiole node, or two (as real ants have)
    float leg_reach = 1.0f;   // how far the legs spread
    float leg_bend = 0.0f;    // the knees forward (+) or back (-)
    float antenna_len = 1.0f;
    float antenna_curl = 0.0f;
    float mandibles = 0.0f;   // 0 = none shown, up to 1 = large
    int stripes = 0;          // 0-3 bands across the gaster
    float tilt = 0.0f;        // radians: a slight turn, so a row of ants is not a stamp
};

inline float lerp_b(std::uint8_t b, float lo, float hi) { return lo + (hi - lo) * (float)b / 255.0f; }

inline AntLook ant_look(const std::string& seed) {
    const auto b = seed_bytes(seed);
    AntLook a;
    a.head_rx = lerp_b(b[0], 1.25f, 1.85f);
    a.head_ry = a.head_rx * lerp_b(b[1], 0.78f, 0.98f);
    a.thorax_rx = lerp_b(b[2], 0.9f, 1.3f);
    a.thorax_ry = lerp_b(b[3], 1.4f, 2.0f);
    a.gaster_rx = lerp_b(b[4], 1.8f, 2.6f);
    a.gaster_ry = lerp_b(b[5], 2.4f, 3.2f);
    a.nodes = b[6] < 96 ? 2 : 1;
    a.leg_reach = lerp_b(b[7], 0.85f, 1.12f);
    a.leg_bend = lerp_b(b[8], -0.8f, 0.8f);
    a.antenna_len = lerp_b(b[9], 0.85f, 1.15f);
    a.antenna_curl = lerp_b(b[10], -0.9f, 0.9f);
    a.mandibles = b[11] < 110 ? 0.0f : lerp_b(b[11], 0.4f, 1.0f);
    a.stripes = b[12] % 4;
    a.tilt = lerp_b(b[13], -0.18f, 0.18f);
    return a;
}

/* What to draw. `ink` 0 is the figure (drawn light on the colour), 1 is a mark
 * on the figure (drawn in the colour). Coordinates are in the unit square. */
struct Prim {
    enum Kind { Ellipse, Segment, Box } kind = Ellipse;
    float x = 0, y = 0, a = 0, b = 0; // Ellipse: centre, radii. Segment/Box: from (x, y) to (a, b)
    float w = 0;                      // Segment: thickness. Box: corner radius
    int ink = 0;
};

/* The ant, head up, fitted to the unit square with a margin. */
inline std::vector<Prim> ant_shape(const AntLook& L) {
    std::vector<Prim> out;
    const float u = 1.0f / 9.4f;  // sd_ant spans about -8.4..+6.4 units tall
    const float oy = 0.9f;        // ...so its middle sits at y = -1
    const float cs = std::cos(L.tilt), sn = std::sin(L.tilt);
    auto P = [&](float x, float y, float& ox, float& oy_) {
        const float X = x * u, Y = (y + oy) * u;
        ox = X * cs - Y * sn, oy_ = X * sn + Y * cs;
    };
    auto ellipse = [&](float x, float y, float rx, float ry, int ink) {
        Prim p;
        p.kind = Prim::Ellipse, p.ink = ink, p.a = rx * u, p.b = ry * u;
        P(x, y, p.x, p.y);
        out.push_back(p);
    };
    auto seg = [&](float x0, float y0, float x1, float y1, float th, int ink) {
        Prim p;
        p.kind = Prim::Segment, p.ink = ink, p.w = th * u;
        P(x0, y0, p.x, p.y);
        P(x1, y1, p.a, p.b);
        out.push_back(p);
    };
    const float th = 0.42f;
    // the body's stations along y, from the head down
    const float head_y = -4.6f, thorax_y = -1.2f;
    const float waist_y = thorax_y + L.thorax_ry + 0.35f;
    const float gaster_y = waist_y + (L.nodes == 2 ? 1.2f : 0.6f) + L.gaster_ry * 0.92f;
    // legs first, under the body: three a side, from the thorax
    for (int s = -1; s <= 1; s += 2) {
        const float k = (float)s, r = L.leg_reach, bend = L.leg_bend;
        const float legs[3][6] = {{0.8f, -2.0f, 3.6f, -3.4f + bend * 0.5f, 5.0f, -5.4f},
                                  {0.9f, -1.2f, 4.2f, -0.8f + bend * 0.4f, 5.8f, 0.2f},
                                  {0.8f, -0.4f, 3.4f, 1.8f + bend * 0.4f, 4.6f, 5.2f}};
        for (const auto& l : legs) {
            seg(k * l[0], l[1], k * l[2] * r, l[3], th, 0);
            seg(k * l[2] * r, l[3], k * l[4] * r, l[5] * (l[5] < 0 ? r : 1.0f), th, 0);
        }
        // the antennae: elbowed, out from the head
        const float al = L.antenna_len, c = L.antenna_curl;
        seg(k * 0.6f, head_y - 1.0f, k * 1.4f * al, head_y - 2.8f * al, th * 0.9f, 0);
        seg(k * 1.4f * al, head_y - 2.8f * al, k * (3.2f + c * 0.8f) * al, head_y - (3.4f - c * 0.9f) * al, th * 0.9f, 0);
        if (L.mandibles > 0)
            seg(k * 0.5f, head_y - L.head_ry * 0.8f, k * 0.15f, head_y - L.head_ry - 0.9f * L.mandibles, th * 1.1f, 0);
    }
    ellipse(0, head_y, L.head_rx, L.head_ry, 0);
    ellipse(0, thorax_y, L.thorax_rx, L.thorax_ry, 0);
    ellipse(0, waist_y + 0.2f, 0.55f, 0.55f, 0);
    if (L.nodes == 2) ellipse(0, waist_y + 1.0f, 0.6f, 0.55f, 0);
    ellipse(0, gaster_y, L.gaster_rx, L.gaster_ry, 0);
    for (int i = 0; i < L.stripes; ++i) { // bands across the gaster, in the disc's colour
        const float y = gaster_y - L.gaster_ry * 0.25f + (float)i * L.gaster_ry * 0.42f;
        const float half = L.gaster_rx * std::sqrt(std::max(0.0f, 1.0f - std::pow((y - gaster_y) / L.gaster_ry, 2.0f)));
        seg(-half * 0.78f, y, half * 0.78f, y, 0.32f, 1);
    }
    return out;
}

/* A station: a crate. Its proportions, vents and light come from its seed. */
struct BoxLook {
    float aspect = 1.0f;   // width / height of the crate
    int vents = 3;         // slots across the front
    float lid = 0.18f;     // the lid band's height, of the crate's
    bool antenna = false;  // a mast on the lid
    int light = 0;         // which corner the light sits in, 0-3
};

inline BoxLook box_look(const std::string& seed) {
    const auto b = seed_bytes("station:" + seed);
    BoxLook x;
    x.aspect = lerp_b(b[0], 0.78f, 1.3f);
    x.vents = 2 + b[1] % 3;
    x.lid = lerp_b(b[2], 0.14f, 0.24f);
    x.antenna = b[3] >= 128;
    x.light = b[4] % 4;
    return x;
}

inline std::vector<Prim> box_shape(const BoxLook& L) {
    std::vector<Prim> out;
    const float h = 1.08f / std::max(1.0f, L.aspect * 0.92f), w = h * L.aspect;
    const float x0 = -w * 0.5f, x1 = w * 0.5f, y0 = -h * 0.5f + 0.08f, y1 = h * 0.5f + 0.08f;
    auto box = [&](float ax, float ay, float bx, float by, float r, int ink) {
        Prim p;
        p.kind = Prim::Box, p.x = ax, p.y = ay, p.a = bx, p.b = by, p.w = r, p.ink = ink;
        out.push_back(p);
    };
    auto seg = [&](float ax, float ay, float bx, float by, float t, int ink) {
        Prim p;
        p.kind = Prim::Segment, p.x = ax, p.y = ay, p.a = bx, p.b = by, p.w = t, p.ink = ink;
        out.push_back(p);
    };
    if (L.antenna) {
        seg(x1 - w * 0.22f, y0, x1 - w * 0.22f, y0 - 0.22f, 0.045f, 0);
        Prim tip;
        tip.kind = Prim::Ellipse, tip.x = x1 - w * 0.22f, tip.y = y0 - 0.24f, tip.a = tip.b = 0.05f;
        out.push_back(tip);
    }
    box(x0, y0, x1, y1, 0.07f, 0);
    const float lid = y0 + h * L.lid;
    seg(x0 + 0.04f, lid, x1 - 0.04f, lid, 0.05f, 1);
    const float top = lid + h * 0.16f, bottom = y1 - h * 0.16f;
    for (int i = 0; i < L.vents; ++i) {
        const float y = L.vents == 1 ? (top + bottom) * 0.5f : top + (bottom - top) * (float)i / (float)(L.vents - 1);
        seg(x0 + w * 0.22f, y, x1 - w * 0.22f, y, 0.05f, 1);
    }
    Prim led;
    led.kind = Prim::Ellipse, led.ink = 1, led.a = led.b = 0.055f;
    led.x = (L.light & 1) ? x1 - 0.12f : x0 + 0.12f;
    led.y = (L.light & 2) ? y1 - 0.12f : (y0 + lid) * 0.5f;
    out.push_back(led);
    return out;
}

/* ── the person figure (2026-12-20, Q209): its look is data, in domain/look.hpp;
 * here, the shapes that draw it. ── */
/* What to draw, in the unit square ([-1, 1], y down). `slot` picks the colour:
 * 0 the head, 1 the shirt, 2 the pattern, 3 a soft outline. Shapes are convex
 * polygons, discs and the shoulders' half-disc, so any 2D renderer can draw
 * them without clipping. */
struct Shape {
    enum Kind { Disc, HalfDisc, Poly } kind = Disc;
    float x = 0, y = 0, r = 0;   // Disc, HalfDisc (the upper half of a disc)
    std::vector<float> pts;      // Poly: x0, y0, x1, y1, ... (convex)
    int slot = 0;
};

namespace detail_person {
inline constexpr float kHeadX = 0.0f, kHeadY = -0.36f, kHeadR = 0.32f;  // resting on the shoulders (2026-12-20: it floated)
inline constexpr float kBodyY = 0.78f, kBodyR = 0.86f;  // the shoulders: the top half of this disc
/* the half-disc's width at height y (y above kBodyY), as half a chord */
inline float half_chord(float y) {
    const float d = kBodyY - y;
    return d <= 0 || d >= kBodyR ? 0.0f : std::sqrt(kBodyR * kBodyR - d * d);
}
/* a band of the shirt between two heights, as one convex polygon (the arc
 * sampled), inset by `in` from the edge */
inline Shape band(float y0, float y1, float in, int slot) {
    Shape s;
    s.kind = Shape::Poly, s.slot = slot;
    const int n = 6;
    for (int i = 0; i <= n; ++i) {  // down the right edge
        const float y = y0 + (y1 - y0) * (float)i / n;
        s.pts.push_back(std::max(0.0f, half_chord(y) - in)), s.pts.push_back(y);
    }
    for (int i = n; i >= 0; --i) {  // up the left
        const float y = y0 + (y1 - y0) * (float)i / n;
        s.pts.push_back(-std::max(0.0f, half_chord(y) - in)), s.pts.push_back(y);
    }
    return s;
}
inline Shape quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, int slot) {
    Shape s;
    s.kind = Shape::Poly, s.slot = slot, s.pts = {ax, ay, bx, by, cx, cy, dx, dy};
    return s;
}
}  // namespace detail_person

inline std::vector<Shape> person_shape(const PersonLook& L) {
    using namespace detail_person;
    std::vector<Shape> out;
    Shape body;
    body.kind = Shape::HalfDisc, body.x = 0, body.y = kBodyY, body.r = kBodyR, body.slot = 1;
    out.push_back(body);
    const float top = kBodyY - kBodyR;  // the shoulders' highest point
    switch (L.pattern % kPatterns) {
    case 1:  // stripes: three across
        for (int i = 0; i < 3; ++i) {
            const float y = top + 0.16f + 0.2f * (float)i;
            out.push_back(band(y, y + 0.08f, 0.0f, 2));
        }
        break;
    case 2: {  // dots, inside the shirt
        const float d[][2] = {{-0.42f, 0.62f}, {0.0f, 0.5f}, {0.42f, 0.62f}, {-0.22f, 0.8f}, {0.22f, 0.8f}, {0.0f, 0.25f}};
        for (auto& p : d) {
            Shape c;
            c.kind = Shape::Disc, c.x = p[0], c.y = p[1], c.r = 0.065f, c.slot = 2;
            out.push_back(c);
        }
        break;
    }
    case 3:  // chevron: a V on the chest, as two bars
        out.push_back(quad(-0.42f, 0.38f, -0.32f, 0.33f, 0.05f, 0.62f, -0.05f, 0.7f, 2));
        out.push_back(quad(0.42f, 0.38f, 0.32f, 0.33f, -0.05f, 0.62f, 0.05f, 0.7f, 2));
        break;
    case 4:  // band: one wide band across the chest
        out.push_back(band(top + 0.34f, top + 0.52f, 0.0f, 2));
        break;
    case 5:  // diagonal: a sash from the left shoulder down
        out.push_back(quad(-0.5f, 0.33f, -0.34f, 0.24f, 0.55f, 0.9f, 0.3f, 0.92f, 2));
        break;
    case 6:  // diamond: an emblem on the chest
        out.push_back(quad(0.0f, 0.36f, 0.15f, 0.54f, 0.0f, 0.72f, -0.15f, 0.54f, 2));
        break;
    case 7: {  // split: the left half another colour
        Shape s;
        s.kind = Shape::Poly, s.slot = 2;
        s.pts = {0.0f, kBodyY, 0.0f, top};
        for (int i = 1; i <= 8; ++i) {  // the left quarter's arc, from the top round to the side
            const float a = 3.14159265f * 0.5f + 3.14159265f * 0.5f * (float)i / 8.0f;
            s.pts.push_back(kBodyR * std::cos(a)), s.pts.push_back(kBodyY - kBodyR * std::sin(a));
        }
        out.push_back(s);
        break;
    }
    default: break;  // plain
    }
    Shape head;
    head.kind = Shape::Disc, head.x = kHeadX, head.y = kHeadY, head.r = kHeadR, head.slot = 0;
    out.push_back(head);
    return out;
}

} // namespace hormiga::avatar
