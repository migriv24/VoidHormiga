/* domain/map_measure.hpp — lengths on a map, shown and typed in its unit
 * (2026-12-24; okf/concepts/sections/gis/drafting.md §4).
 *
 * The author: "Let's consider CAD drawings and such to be big inspirations ...
 * units between shapes and stuff ... This is mostly for floor plans."
 *
 * A plan's numbers are in its canvas's unit (`Canvas::unit`: m unless set; a
 * campaign's map may say ft or sq). A dimension is shown in that unit; Earth's
 * are metres, or kilometres past a thousand. A typed length may carry its own
 * unit (`350 cm`, `12 ft`, `4'6"`) and is converted to the canvas's, when the
 * two are both real lengths; squares and other made-up units convert to
 * nothing but themselves. Pure. */
#pragma once

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace hormiga::measure {

/* Metres in one of a unit; 0 for a unit that is not a real length. */
inline double metres_per(const std::string& u) {
    if (u == "m" || u.empty()) return 1;
    if (u == "cm") return 0.01;
    if (u == "mm") return 0.001;
    if (u == "km") return 1000;
    if (u == "ft" || u == "'") return 0.3048;
    if (u == "in" || u == "\"") return 0.0254;
    if (u == "yd") return 0.9144;
    return 0;
}

/* A number as a drawing shows it: three significant figures or so, no
 * trailing zeros ("3.25", "12.5", "140"). */
inline std::string number(double v) {
    const double a = std::fabs(v);
    char b[48];
    std::snprintf(b, sizeof b, a >= 100 ? "%.0f" : a >= 10 ? "%.1f" : "%.2f", v);
    std::string s = b;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0") s = "0";
    return s;
}

/* A length in the canvas's unit, with the unit: "3.25 m", "12.5 ft". On Earth
 * (earth = true) the value is metres and past a thousand it is kilometres. */
inline std::string length(double v, const std::string& unit, bool earth) {
    if (earth) return std::fabs(v) >= 1000 ? number(v / 1000) + " km" : number(v) + " m";
    return number(v) + " " + (unit.empty() ? std::string("m") : unit);
}

/* A typed length read into the canvas's unit. "" or nonsense: false. A bare
 * number is in the canvas's unit already. Feet and inches may be written
 * together (4'6", 4 ft 6 in). */
inline bool parse(const std::string& text, const std::string& unit, double& out) {
    const double to = metres_per(unit.empty() ? "m" : unit);
    std::size_t i = 0;
    double total_m = 0, bare = 0;
    bool any = false, any_unit = false, have_bare = false;
    auto skip = [&] {
        while (i < text.size() && std::isspace((unsigned char)text[i])) ++i;
    };
    skip();
    while (i < text.size()) {
        const char* start = text.c_str() + i;
        char* end = nullptr;
        const double v = std::strtod(start, &end);
        if (end == start) return false;
        i += (std::size_t)(end - start);
        skip();
        std::string u;
        while (i < text.size() && (std::isalpha((unsigned char)text[i]) || text[i] == '\'' || text[i] == '"')) {
            u += (char)std::tolower((unsigned char)text[i]);
            ++i;
            if (u == "'" || u == "\"") break; // 4'6": one mark at a time
        }
        if (u == "feet" || u == "foot") u = "ft";
        if (u == "inch" || u == "inches") u = "in";
        if (u == "metres" || u == "meters" || u == "metre" || u == "meter") u = "m";
        any = true;
        if (u.empty()) {
            if (have_bare || any_unit) return false;
            have_bare = true;
            bare = v;
        } else {
            const double m = metres_per(u);
            if (m == 0) {
                if (u != unit) return false; // squares are only squares
                bare += v;
                have_bare = true;
            } else {
                total_m += v * m;
                any_unit = true;
            }
        }
        skip();
    }
    if (!any) return false;
    if (any_unit && have_bare) return false;
    if (!any_unit) {
        out = bare;
        return true;
    }
    if (to == 0) return false; // metres typed on a map of squares
    out = total_m / to;
    return true;
}

} // namespace hormiga::measure
