// map_draft_smoke — the map as a drafting table, its pure parts (2026-12-24;
// okf/concepts/sections/gis/drafting.md): what a selection box catches, which
// way a label lies, and lengths shown and typed in a canvas's unit.
#include "domain/label_fit.hpp"
#include "domain/map_measure.hpp"
#include "domain/map_select.hpp"

#include <cmath>
#include <cstdio>
#include <string>

static int fails = 0;
static void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++fails;
}
static bool near(double a, double b, double e = 1e-6) { return std::fabs(a - b) <= e; }

int main() {
    namespace ms = hormiga::mapsel;
    // a 10 x 10 square at the origin; a box over its right half
    const std::vector<ms::P> sq{{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    const ms::Box half{5, -5, 20, 20};
    check(near(ms::share_inside(sq, true, half), 0.5), "half a square inside the box: 0.5");
    check(near(ms::share_inside(sq, true, ms::Box{-1, -1, 11, 11}), 1.0), "all of it inside: 1");
    check(ms::share_inside(sq, true, ms::Box{20, 20, 30, 30}) == 0, "none of it: 0");
    // an L (concave): the box over its empty corner catches nothing
    const std::vector<ms::P> ell{{0, 0}, {10, 0}, {10, 4}, {4, 4}, {4, 10}, {0, 10}};
    check(near(ms::share_inside(ell, true, ms::Box{5, 5, 12, 12}), 0.0), "an L's empty corner holds none of it");
    check(ms::share_inside(ell, true, ms::Box{0, 0, 2, 2}) > 0, "its solid corner holds some");
    // tolerance: lower is stricter
    check(ms::caught(0.5, 1.0), "tolerance 100%: overlapping is enough");
    check(!ms::caught(0.5, 0.0), "tolerance 0%: half is not enough");
    check(ms::caught(1.0, 0.0), "tolerance 0%: all of it is");
    check(ms::caught(0.5, 0.5) && !ms::caught(0.4, 0.5), "tolerance 50%: half, not less");
    check(!ms::caught(0.0, 1.0), "nothing inside is never caught");
    // an open line: by length
    const std::vector<ms::P> line{{0, 0}, {10, 0}};
    check(near(ms::share_inside(line, false, ms::Box{0, -1, 2.5, 1}), 0.25), "a quarter of a line inside");
    check(near(ms::share_inside({{3, 3}}, false, ms::Box{0, 0, 5, 5}), 1.0), "a point inside");

    namespace lf = hormiga::labelfit;
    const double pi = 3.14159265358979323846;
    // a tall narrow rectangle, 20 wide, 200 tall; a label 80 x 14
    const std::vector<lf::P> tall{{0, 0}, {20, 0}, {20, 200}, {0, 200}};
    lf::Fit f = lf::fit(tall, 80, 14, 4, 0, 0, 20, 200, "");
    check(f.turned && near(f.angle, -pi / 2, 1e-6), "a tall narrow room: the label reads bottom to top");
    check(near(f.cx, 10, 1e-6) && near(f.cy, 100, 1e-6), "centred in it");
    // a wide room: horizontal, as always
    const std::vector<lf::P> wide{{0, 0}, {200, 0}, {200, 60}, {0, 60}};
    f = lf::fit(wide, 80, 14, 4, 0, 0, 200, 60, "");
    check(!f.turned, "a label that fits stays horizontal");
    f = lf::fit(tall, 80, 14, 4, 0, 0, 20, 200, "horizontal");
    check(!f.turned, "horizontal never turns");
    f = lf::fit(wide, 80, 14, 4, 0, 0, 200, 60, "vertical");
    check(f.turned && near(f.angle, 0, 1e-6), "vertical lies along the long side (here, across)");
    // a diagonal hallway: along its length
    const std::vector<lf::P> diag{{0, 0}, {10, -10}, {110, 90}, {100, 100}};
    f = lf::fit(diag, 80, 14, 2, 0, -10, 110, 100, "");
    check(f.turned && near(f.angle, pi / 4, 1e-6), "a diagonal hallway: the label runs down it");
    // a small square too small either way: stays horizontal
    const std::vector<lf::P> small{{0, 0}, {20, 0}, {20, 20}, {0, 20}};
    check(!lf::fit(small, 80, 14, 4, 0, 0, 20, 20, "").turned, "too small either way: not turned for nothing");

    namespace me = hormiga::measure;
    double v = 0;
    check(me::length(3.25, "m", false) == "3.25 m", "3.25 m");
    check(me::length(12.5, "ft", false) == "12.5 ft", "12.5 ft");
    check(me::length(1500, "", true) == "1.5 km", "Earth past a thousand metres: 1.5 km");
    check(me::length(140, "m", false) == "140 m", "140 m");
    check(me::parse("3.5", "m", v) && near(v, 3.5), "a bare number is the canvas's unit");
    check(me::parse("350 cm", "m", v) && near(v, 3.5), "350 cm on a plan in metres: 3.5");
    check(me::parse("12 ft", "m", v) && near(v, 3.6576), "12 ft in metres");
    check(me::parse("4'6\"", "ft", v) && near(v, 4.5), "4'6\" in feet: 4.5");
    check(me::parse("2 m", "ft", v) && near(v, 2 / 0.3048, 1e-9), "metres on a plan in feet");
    check(me::parse("3", "sq", v) && near(v, 3) && me::parse("3 sq", "sq", v), "squares are squares");
    check(!me::parse("3 m", "sq", v), "metres on a map of squares: refused");
    check(!me::parse("abc", "m", v) && !me::parse("", "m", v), "nonsense: refused");

    std::printf(fails ? "map_draft_smoke: %d failed\n" : "map_draft_smoke: all ok\n", fails);
    return fails ? 1 : 0;
}
