/* app/avatar_draw.hpp — draws render/avatar.hpp's ant and box with ImDrawList.
 *
 * `draw_ant` fills a disc of the person's colour and draws their ant on it;
 * `draw_station` a rounded square and its crate. Both take the square they fill
 * (top-left and size, as LanRuntime::draw_avatar does). Nothing is stored: the
 * look is grown from the seed each frame, O(1). */
#pragma once

#include "domain/collab.hpp" // rgb_of: "#rrggbb" as a number
#include "render/avatar.hpp"

#include "imgui.h"
#include <algorithm>
#include <vector>

namespace hormiga::avatar {

inline void draw_prims(ImDrawList* dl, const std::vector<Prim>& prims, ImVec2 c, float half, ImU32 figure, ImU32 mark) {
    const float min_line = 1.0f;
    for (const Prim& p : prims) {
        const ImU32 col = p.ink ? mark : figure;
        const ImVec2 a(c.x + p.x * half, c.y + p.y * half);
        if (p.kind == Prim::Ellipse) {
            dl->AddEllipseFilled(a, ImVec2(std::max(0.5f, p.a * half), std::max(0.5f, p.b * half)), col);
        } else if (p.kind == Prim::Segment) {
            dl->AddLine(a, ImVec2(c.x + p.a * half, c.y + p.b * half), col, std::max(min_line, p.w * half * 2.0f));
        } else {
            dl->AddRectFilled(a, ImVec2(c.x + p.a * half, c.y + p.b * half), col, p.w * half);
        }
    }
}

inline ImU32 color_of_hex(const std::string& hex) {
    const unsigned v = hormiga::collab::rgb_of(hex);
    return IM_COL32((v >> 16) & 255, (v >> 8) & 255, v & 255, 255);
}

/* A person: their ant on a disc of their colour. */
inline void draw_ant(ImDrawList* dl, float x, float y, float size, ImU32 color, const std::string& seed) {
    const ImVec2 c(x + size * 0.5f, y + size * 0.5f);
    dl->AddCircleFilled(c, size * 0.5f, color);
    draw_prims(dl, ant_shape(ant_look(seed)), c, size * 0.5f * 0.86f, IM_COL32(255, 255, 255, 240), color);
}

/* A station: its crate on a rounded square of its colour. Never round: a box
 * is how a station is told from a person at a glance. */
inline void draw_station(ImDrawList* dl, float x, float y, float size, ImU32 color, const std::string& seed) {
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + size, y + size), color, size * 0.22f);
    const ImVec2 c(x + size * 0.5f, y + size * 0.5f);
    draw_prims(dl, box_shape(box_look(seed)), c, size * 0.5f * 0.72f, IM_COL32(255, 255, 255, 235), color);
}

/* A person (2026-12-20): head and shoulders in their look's colours, the
 * shirt's pattern on it. No disc behind: the figure stands on whatever it is
 * drawn on (the plaza's ground, a card). `size` is the square it fills. */
inline ImU32 rgb_u32(unsigned v, int alpha = 255) {
    return IM_COL32((v >> 16) & 255, (v >> 8) & 255, v & 255, alpha);
}
inline void draw_person(ImDrawList* dl, float x, float y, float size, const PersonLook& L, float alpha = 1.0f) {
    const float half = size * 0.5f;
    const ImVec2 c(x + half, y + half);
    const int a = (int)(255 * std::max(0.0f, std::min(1.0f, alpha)));
    const ImU32 col[4] = {rgb_u32(head_rgb(L.head), a), rgb_u32(shirt_rgb(L.shirt), a),
                          rgb_u32(shirt_rgb(L.pattern_color), a), IM_COL32(0, 0, 0, a * 60 / 255)};
    const float line = std::max(1.0f, size * 0.02f);
    for (const Shape& s : person_shape(L)) {
        const ImVec2 p(c.x + s.x * half, c.y + s.y * half);
        if (s.kind == Shape::Disc) {
            dl->AddCircleFilled(p, s.r * half, col[s.slot & 3], 32);
            if (s.slot == 0) dl->AddCircle(p, s.r * half, col[3], 32, line);
        } else if (s.kind == Shape::HalfDisc) {
            dl->PathClear();
            dl->PathArcTo(p, s.r * half, 3.14159265f, 2.0f * 3.14159265f, 32);
            dl->PathFillConvex(col[s.slot & 3]);
            dl->PathArcTo(p, s.r * half, 3.14159265f, 2.0f * 3.14159265f, 32);
            dl->PathStroke(col[3], ImDrawFlags_Closed, line);
        } else if (s.pts.size() >= 6) {
            std::vector<ImVec2> v;
            v.reserve(s.pts.size() / 2);
            for (std::size_t i = 0; i + 1 < s.pts.size(); i += 2) v.emplace_back(c.x + s.pts[i] * half, c.y + s.pts[i + 1] * half);
            dl->AddConvexPolyFilled(v.data(), (int)v.size(), col[s.slot & 3]);
        }
    }
}

} // namespace hormiga::avatar
