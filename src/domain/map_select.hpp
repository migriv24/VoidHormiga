/* domain/map_select.hpp — how much of a shape a selection box holds
 * (2026-12-24; okf/concepts/sections/gis/drafting.md §1).
 *
 * The author: the box selected a shape "only if I've selected the ENTIRE
 * object ... the selection area only needs to overlap ... Maybe we can have a
 * 'tolerance' value for this? The lower tolerance, the more strict the area
 * overlap needs to be."
 *
 * So a shape is caught by the SHARE of it inside the box: the area of its
 * outline clipped to the box over its whole area (Sutherland–Hodgman against
 * the box's four edges, exact for any simple ring, concave ones included); an
 * open line by the length of it inside. The tolerance is how much may lie
 * OUTSIDE: 1 = touching is enough, 0 = all of it inside (the old rule).
 *
 * Pure: screen points in, a number out. The map hands it the outline it drew. */
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hormiga::mapsel {

struct P {
    double x = 0, y = 0;
};
struct Box {
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0; // x0 <= x1, y0 <= y1
    bool holds(P p) const { return p.x >= x0 && p.x <= x1 && p.y >= y0 && p.y <= y1; }
};

inline Box box_of(P a, P b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x), std::max(a.y, b.y)}; }

inline double ring_area(const std::vector<P>& r) {
    double s = 0;
    for (std::size_t i = 0, j = r.empty() ? 0 : r.size() - 1; i < r.size(); j = i++) s += r[j].x * r[i].y - r[i].x * r[j].y;
    return std::fabs(s) * 0.5;
}

/* The ring clipped to the box: what of it is inside. */
inline std::vector<P> clip_ring(std::vector<P> r, const Box& b) {
    // edge k: 0 left (x >= x0), 1 right (x <= x1), 2 top (y >= y0), 3 bottom (y <= y1)
    auto in = [&](P p, int k) {
        return k == 0 ? p.x >= b.x0 : k == 1 ? p.x <= b.x1 : k == 2 ? p.y >= b.y0 : p.y <= b.y1;
    };
    auto cut = [&](P a, P c, int k) {
        const double v = k == 0 ? b.x0 : k == 1 ? b.x1 : k == 2 ? b.y0 : b.y1;
        const bool vert = k < 2;
        const double da = vert ? a.x : a.y, dc = vert ? c.x : c.y;
        const double t = dc == da ? 0 : (v - da) / (dc - da);
        return P{a.x + (c.x - a.x) * t, a.y + (c.y - a.y) * t};
    };
    for (int k = 0; k < 4 && !r.empty(); ++k) {
        std::vector<P> out;
        out.reserve(r.size() + 4);
        for (std::size_t i = 0; i < r.size(); ++i) {
            const P cur = r[i], prev = r[(i + r.size() - 1) % r.size()];
            const bool ci = in(cur, k), pi = in(prev, k);
            if (ci) {
                if (!pi) out.push_back(cut(prev, cur, k));
                out.push_back(cur);
            } else if (pi) {
                out.push_back(cut(prev, cur, k));
            }
        }
        r = std::move(out);
    }
    return r;
}

/* The length of the segment a-c inside the box (Liang–Barsky). */
inline double segment_inside(P a, P c, const Box& b) {
    double t0 = 0, t1 = 1;
    const double dx = c.x - a.x, dy = c.y - a.y;
    const double p[4] = {-dx, dx, -dy, dy}, q[4] = {a.x - b.x0, b.x1 - a.x, a.y - b.y0, b.y1 - a.y};
    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0) {
            if (q[i] < 0) return 0;
            continue;
        }
        const double t = q[i] / p[i];
        if (p[i] < 0) t0 = std::max(t0, t);
        else t1 = std::min(t1, t);
        if (t0 > t1) return 0;
    }
    return std::hypot(dx, dy) * (t1 - t0);
}

/* The share (0..1) of a shape inside the box: a closed ring by area, an open
 * line by length, a single point by whether the box holds it. A ring with no
 * area (every point on one line) is measured as a line. */
inline double share_inside(const std::vector<P>& pts, bool closed, const Box& b) {
    if (pts.empty()) return 0;
    if (pts.size() == 1) return b.holds(pts[0]) ? 1 : 0;
    if (closed) {
        const double whole = ring_area(pts);
        if (whole > 1e-9) return std::clamp(ring_area(clip_ring(pts, b)) / whole, 0.0, 1.0);
    }
    double len = 0, in = 0;
    const std::size_t n = closed ? pts.size() : pts.size() - 1;
    for (std::size_t i = 0; i < n; ++i) {
        const P a = pts[i], c = pts[(i + 1) % pts.size()];
        len += std::hypot(c.x - a.x, c.y - a.y);
        in += segment_inside(a, c, b);
    }
    if (len <= 1e-9) return b.holds(pts[0]) ? 1 : 0;
    return std::clamp(in / len, 0.0, 1.0);
}

/* Caught: something of it is inside, and no more than `tolerance` of it lies
 * outside. tolerance 1 = touching is enough; 0 = all of it inside. */
inline bool caught(double share, double tolerance) {
    tolerance = std::clamp(tolerance, 0.0, 1.0);
    return share > 1e-6 && share >= 1.0 - tolerance - 1e-6;
}

} // namespace hormiga::mapsel
