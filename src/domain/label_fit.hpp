/* domain/label_fit.hpp — which way a shape's label lies (2026-12-24;
 * okf/concepts/sections/gis/drafting.md §3).
 *
 * The author: "I find myself sometimes making very tall and narrow rectangles.
 * I would like for the name of the shape to still be visible ... it can be
 * rotated such that the area of the text itself fits into the shape. If this
 * can be generalized to polygons that would be great. But I also would like the
 * default to be normal horizontal if possible."
 *
 * So: horizontal whenever the text fits across the shape. Otherwise along the
 * shape's long side: the long side of the smallest rectangle that holds it at
 * any angle (found over the edges of its convex hull, where that rectangle
 * always has a side), turned so it reads left to right or bottom to top, as a
 * CAD drawing writes a vertical dimension. `orient` "horizontal" never turns,
 * "vertical" always lies along the long side. Pure: screen points in. */
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace hormiga::labelfit {

struct P {
    double x = 0, y = 0;
};

struct Fit {
    double angle = 0;       // radians, screen (y down); 0 = horizontal, -pi/2 = reading bottom to top
    double cx = 0, cy = 0;  // where the text's centre goes when turned
    bool turned = false;    // false: lay it out as before (label_pos)
    double room_w = 0, room_h = 0; // the room along and across the text's direction
};

inline std::vector<P> hull(std::vector<P> p) {
    std::sort(p.begin(), p.end(), [](P a, P b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    if (p.size() < 3) return p;
    auto cross = [](P o, P a, P b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); };
    std::vector<P> h(2 * p.size());
    std::size_t k = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        while (k >= 2 && cross(h[k - 2], h[k - 1], p[i]) <= 0) --k;
        h[k++] = p[i];
    }
    for (std::size_t i = p.size() - 1, t = k + 1; i > 0; --i) {
        while (k >= t && cross(h[k - 2], h[k - 1], p[i - 1]) <= 0) --k;
        h[k++] = p[i - 1];
    }
    h.resize(k - 1);
    return h;
}

/* The smallest rectangle holding the points at any angle: its angle (of the
 * LONG side), its long and short side, its centre. */
struct Oriented {
    double angle = 0, len = 0, wid = 0, cx = 0, cy = 0;
};
inline Oriented min_rect(const std::vector<P>& pts) {
    Oriented best;
    const std::vector<P> h = hull(pts);
    if (h.size() < 2) return best;
    double best_area = 1e300;
    for (std::size_t i = 0; i < h.size(); ++i) {
        const P a = h[i], b = h[(i + 1) % h.size()];
        const double ex = b.x - a.x, ey = b.y - a.y, el = std::hypot(ex, ey);
        if (el < 1e-9) continue;
        const double ux = ex / el, uy = ey / el; // along the edge; (-uy, ux) across it
        double mn_u = 1e300, mx_u = -1e300, mn_v = 1e300, mx_v = -1e300;
        for (const P& q : h) {
            const double u = q.x * ux + q.y * uy, v = -q.x * uy + q.y * ux;
            mn_u = std::min(mn_u, u), mx_u = std::max(mx_u, u), mn_v = std::min(mn_v, v), mx_v = std::max(mx_v, v);
        }
        const double w = mx_u - mn_u, t = mx_v - mn_v, area = w * t;
        if (area < best_area - 1e-9) {
            best_area = area;
            const double cu = (mn_u + mx_u) / 2, cv = (mn_v + mx_v) / 2;
            best.cx = cu * ux - cv * uy;
            best.cy = cu * uy + cv * ux;
            if (w >= t) best.angle = std::atan2(uy, ux), best.len = w, best.wid = t;
            else best.angle = std::atan2(ux, -uy), best.len = t, best.wid = w; // the other side is the long one
        }
    }
    // read left to right, or bottom to top: an angle in (-pi/2, pi/2], vertical as -pi/2
    const double pi = 3.14159265358979323846;
    while (best.angle > pi / 2 + 1e-9) best.angle -= pi;
    while (best.angle <= -pi / 2 + 1e-9) best.angle += pi;
    if (std::fabs(best.angle - pi / 2) < 1e-6) best.angle = -pi / 2;
    return best;
}

/* Is the point inside the ring (even-odd)? */
inline bool inside(const std::vector<P>& r, double x, double y) {
    bool in = false;
    for (std::size_t i = 0, j = r.empty() ? 0 : r.size() - 1; i < r.size(); j = i++)
        if ((r[i].y > y) != (r[j].y > y) && x < (r[j].x - r[i].x) * (y - r[i].y) / (r[j].y - r[i].y) + r[i].x) in = !in;
    return in;
}

/* Does a horizontal label of w x h, centred at (cx, cy) with `pad` around it,
 * lie inside the outline? Its corners and the middles of its sides are tested:
 * enough for the rooms and halls a plan is drawn of. */
inline bool flat_fits(const std::vector<P>& r, double cx, double cy, double w, double h, double pad) {
    if (r.size() < 3) return true;
    const double hw = w / 2 + pad, hh = h / 2 + pad * 0.5;
    const double xs[3] = {cx - hw, cx, cx + hw}, ys[3] = {cy - hh, cy, cy + hh};
    for (double x : xs)
        for (double y : ys)
            if (!inside(r, x, y)) return false;
    return true;
}

/* text_w, text_h: the label's size; pad: the margin a label keeps inside its
 * shape's edge; box: the shape's bounding box on screen (x0, y0, x1, y1). */
inline Fit fit(const std::vector<P>& outline, double text_w, double text_h, double pad, double x0, double y0, double x1,
               double y1, const std::string& orient) {
    Fit f;
    f.room_w = (x1 - x0) - 2 * pad;
    f.room_h = (y1 - y0) - 2 * pad;
    if (orient == "horizontal" || outline.size() < 2) return f;
    const bool fits_across = text_w <= f.room_w && text_h <= f.room_h &&
                             flat_fits(outline, (x0 + x1) / 2, (y0 + y1) / 2, text_w, text_h, pad);
    if (orient != "vertical" && fits_across) return f; // the default: as it always was
    const Oriented o = min_rect(outline);
    if (o.len <= 0) return f;
    const double along = o.len - 2 * pad;
    // auto turns only when that is better: more of the text fits along the long side
    if (orient != "vertical") {
        if (std::fabs(o.angle) < 1e-3) return f; // the long side is horizontal already
        const double gain_turned = std::min(1.0, along / std::max(1.0, text_w));
        const double gain_flat = fits_across ? 1.0 : std::min(1.0, f.room_w / std::max(1.0, text_w)) * 0.999;
        if (gain_turned <= gain_flat + 1e-6) return f;
    }
    f.turned = true;
    f.angle = o.angle;
    f.cx = o.cx;
    f.cy = o.cy;
    f.room_w = along;
    f.room_h = o.wid - 2 * pad;
    return f;
}

} // namespace hormiga::labelfit
