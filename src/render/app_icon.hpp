/* render/app_icon.hpp — each application's icon, drawn from shapes (2026-12-03).
 *
 * The author: "let's just use basic shapes and colors? Green Circle = maps,
 * blue square = calander, purple triangle = notes, hormiga sybmol = hormiga".
 * Plaza (2026-12-10) is a coral diamond: a box on its corner.
 * So the icon is GEOMETRY, not a file: one function draws any of the four at
 * any size, antialiased by signed distance, and every place an icon is needed
 * takes it from here —
 *
 *   the desktop window's icon        main/desktop.cpp, at run time
 *   Android's launcher mipmaps       tools/app_icons.cpp writes them into
 *                                    android/res/<flavor>/ (committed)
 *
 * — so the window and the launcher can never disagree. The ant is the phone's
 * Hormiga button (phone/nav.cpp, draw_ant_button), the same strokes.
 *
 * Pure: no ImGui, no GL. RGBA, row-major, straight (not premultiplied) alpha. */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hormiga::app_icon {

// the flavours' keys (phone/flavor.hpp): "full", "calendar", "maps", "notes", "plaza", "pagina"
inline std::uint32_t colour_of(const std::string& key) {
    if (key == "calendar") return 0x2f7fd8;
    if (key == "maps") return 0x2e9e5b;
    if (key == "notes") return 0x8a5cd1;
    if (key == "plaza") return 0xe0533d; // coral (2026-12-10)
    if (key == "pagina") return 0x1f8a8a; // teal (2026-12-18)
    return 0xd4a017; // Hormiga's amber (theme.accent's default)
}

namespace detail {
struct V {
    double x, y;
};
inline double len(V a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline double sd_circle(V p, V c, double r) { return len({p.x - c.x, p.y - c.y}) - r; }
inline double sd_round_box(V p, V c, double half, double round) {
    const double qx = std::fabs(p.x - c.x) - half + round, qy = std::fabs(p.y - c.y) - half + round;
    return len({std::max(qx, 0.0), std::max(qy, 0.0)}) + std::min(std::max(qx, qy), 0.0) - round;
}
inline double sd_segment(V p, V a, V b, double r) {
    const V pa{p.x - a.x, p.y - a.y}, ba{b.x - a.x, b.y - a.y};
    const double h = std::clamp((pa.x * ba.x + pa.y * ba.y) / (ba.x * ba.x + ba.y * ba.y), 0.0, 1.0);
    return len({pa.x - ba.x * h, pa.y - ba.y * h}) - r;
}
// an ellipse, closely enough for a shape a few pixels across (scaled circle)
inline double sd_ellipse(V p, V c, double rx, double ry) {
    const double k = std::min(rx, ry);
    return (len({(p.x - c.x) / rx, (p.y - c.y) / ry}) - 1.0) * k;
}
// a triangle with rounded corners: the polygon's distance, less `round`
inline double sd_triangle(V p, V a, V b, V c, double round) {
    const V e0{b.x - a.x, b.y - a.y}, e1{c.x - b.x, c.y - b.y}, e2{a.x - c.x, a.y - c.y};
    const V v0{p.x - a.x, p.y - a.y}, v1{p.x - b.x, p.y - b.y}, v2{p.x - c.x, p.y - c.y};
    auto clampd = [](V v, V e) {
        const double h = std::clamp((v.x * e.x + v.y * e.y) / (e.x * e.x + e.y * e.y), 0.0, 1.0);
        return V{v.x - e.x * h, v.y - e.y * h};
    };
    const V q0 = clampd(v0, e0), q1 = clampd(v1, e1), q2 = clampd(v2, e2);
    const double s = e0.x * e2.y - e0.y * e2.x > 0 ? 1.0 : -1.0;
    const double d = std::min({q0.x * q0.x + q0.y * q0.y, q1.x * q1.x + q1.y * q1.y, q2.x * q2.x + q2.y * q2.y});
    const double w = std::min({s * (v0.x * e0.y - v0.y * e0.x), s * (v1.x * e1.y - v1.y * e1.x),
                               s * (v2.x * e2.y - v2.y * e2.x)});
    return -std::sqrt(d) * (w > 0 ? 1.0 : -1.0) - round;
}
// the ant, in the units draw_ant_button uses (r = 10 units), centred on c
inline double sd_ant(V p, V c, double u) {
    auto P = [&](double x, double y) { return V{c.x + x * u, c.y + y * u}; };
    const double th = std::max(0.5, u * 0.42);
    double d = sd_ellipse(p, P(0, -4.6), 1.5 * u, 1.3 * u);
    d = std::min(d, sd_ellipse(p, P(0, -1.2), 1.1 * u, 1.7 * u));
    d = std::min(d, sd_circle(p, P(0, 0.9), 0.55 * u));
    d = std::min(d, sd_ellipse(p, P(0, 3.4), 2.1 * u, 2.8 * u));
    for (int s = -1; s <= 1; s += 2) {
        const double k = s;
        const V legs[4][3] = {{P(k * 0.8, -2.0), P(k * 3.6, -3.4), P(k * 5.0, -5.4)},
                              {P(k * 0.9, -1.2), P(k * 4.2, -0.8), P(k * 5.8, 0.2)},
                              {P(k * 0.8, -0.4), P(k * 3.4, 1.8), P(k * 4.6, 5.2)},
                              {P(k * 0.6, -5.6), P(k * 1.4, -7.4), P(k * 3.2, -8.0)}}; // the last: antennae
        for (const auto& l : legs)
            d = std::min({d, sd_segment(p, l[0], l[1], th), sd_segment(p, l[1], l[2], th)});
    }
    return d;
}
} // namespace detail

/* The icon for `key`, `size` pixels square. The shape fills the square with a
 * small margin, because a launcher draws its own mask and padding around it. */
inline std::vector<std::uint8_t> render(const std::string& key, int size) {
    using namespace detail;
    std::vector<std::uint8_t> px((std::size_t)size * size * 4, 0);
    const double S = size, m = S * 0.06, half = S * 0.5 - m;
    const V c{S * 0.5, S * 0.5};
    const std::uint32_t col = colour_of(key);
    const double cr = (col >> 16) & 0xFF, cg = (col >> 8) & 0xFF, cb = col & 0xFF;
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const V p{x + 0.5, y + 0.5};
            double shape, ink = 1e9; // the shape, and (Hormiga) the white ant on it
            if (key == "calendar") {
                shape = sd_round_box(p, c, half * 0.92, S * 0.07);
            } else if (key == "plaza") {
                /* A box turned on its corner (2026-12-10): the plaza's box
                 * figures (plaza.md §3), in the author's shapes and colours. */
                const double k = std::sqrt(0.5);
                const V q{c.x + (p.x - c.x + p.y - c.y) * k, c.y + (p.y - c.y - (p.x - c.x)) * k};
                shape = sd_round_box(q, c, half * 0.70, S * 0.06);
            } else if (key == "pagina") {
                /* A page standing up, with three lines of writing (2026-12-18). */
                const double hx = half * 0.70, hy = half * 0.94, r = S * 0.06;
                const double qx = std::fabs(p.x - c.x) - hx + r, qy = std::fabs(p.y - c.y) - hy + r;
                shape = len({std::max(qx, 0.0), std::max(qy, 0.0)}) + std::min(std::max(qx, qy), 0.0) - r;
                const double t = S * 0.035, x0 = c.x - hx * 0.55, x1 = c.x + hx * 0.55;
                ink = std::min({sd_segment(p, {x0, c.y - hy * 0.45}, {x1, c.y - hy * 0.45}, t),
                                sd_segment(p, {x0, c.y}, {x1, c.y}, t),
                                sd_segment(p, {x0, c.y + hy * 0.45}, {c.x + hx * 0.15, c.y + hy * 0.45}, t)});
            } else if (key == "notes") {
                const double h = half * 1.62, w = h / std::sqrt(3.0); // equilateral, point up
                const double top = c.y - h * 0.55;                     // its weight on the centre
                shape = sd_triangle(p, {c.x, top}, {c.x + w, top + h}, {c.x - w, top + h}, S * 0.03);
            } else {
                shape = sd_circle(p, c, half);
                if (key != "maps") ink = sd_ant(p, {c.x, c.y + S * 0.03}, half / 10.0 * 0.92);
            }
            const double a = std::clamp(0.5 - shape, 0.0, 1.0);   // coverage, from the distance
            const double w = std::clamp(0.5 - ink, 0.0, 1.0) * a; // the ant, inside the disc
            std::uint8_t* o = &px[((std::size_t)y * size + x) * 4];
            o[0] = (std::uint8_t)std::lround(cr + (255 - cr) * w);
            o[1] = (std::uint8_t)std::lround(cg + (255 - cg) * w);
            o[2] = (std::uint8_t)std::lround(cb + (255 - cb) * w);
            o[3] = (std::uint8_t)std::lround(255 * a);
        }
    return px;
}

} // namespace hormiga::app_icon
