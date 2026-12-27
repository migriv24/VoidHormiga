/* ui/map_draft.hpp — the map as a drafting table (2026-12-24;
 * okf/concepts/sections/gis/drafting.md). What the desktop map canvas
 * (ui/map.cpp) hands the drafting tools each frame, and the tools themselves:
 * the box's catch, the keys, moving several, dimensions, typed sizes
 * (ui/map_draft.cpp) and pictures (ui/map_image.cpp). `MapDraft` is a friend of
 * HormigaApp, as `PaginaSite` is, so the canvas's own state stays where it is. */
#pragma once

#include "app/app_internal.hpp"
#include "domain/canvas.hpp"
#include "ui/map_shapes.hpp"

#include <string>
#include <vector>

namespace hormiga {

struct DraftMark { // a marker as drawn this frame
    const maiz::SceneNode* node;
    ImVec2 s;
    bool on_screen;
    bool mine;           // on the layer being edited (or the canvas has no layers)
    std::string channel; // whose positions it is drawn from
};
struct DraftShape { // a shape as drawn this frame (its box; off screen too)
    const maiz::SceneNode* node;
    ImVec2 mn, mx;
    bool mine;
};
struct DraftView {
    const MapFrame& F;
    const canvas::Canvas& cvs;
    ImVec2 p0, sz; // the canvas on screen
    std::vector<DraftMark> marks;
    std::vector<DraftShape> shapes;
    const DraftMark* mark(const std::string& name) const {
        for (const auto& m : marks)
            if (m.node->name == name) return &m;
        return nullptr;
    }
    const DraftShape* shape(const std::string& name) const {
        for (const auto& s : shapes)
            if (s.node->name == name) return &s;
        return nullptr;
    }
};

struct MapDraft {
    // ── ui/map_draft.cpp ──
    static void box_select(HormigaApp& a, const DraftView& v, ImVec2 from, ImVec2 to, bool a_click);
    static bool press(HormigaApp& a, const DraftView& v, const maiz::SceneNode* hit, const maiz::SceneNode* shape_hit,
                      bool shift);                              // true: several started moving
    static bool move_frame(HormigaApp& a, const DraftView& v); // true the frame a move ended
    static void keys(HormigaApp& a, const DraftView& v);
    static void keep_aspect(ImVec2& mn, ImVec2& mx, ImVec2 mn0, ImVec2 mx0, int handle);
    static void dimensions(HormigaApp& a, const DraftView& v);
    static void tool_extras(HormigaApp& a, const DraftView& v, float b); // under the tool strip
    static void keys_table(); // the map's keys, for the strip's popup and Hormiga Maps' Help
    static void size_card(HormigaApp& a, const maiz::SceneNode& n, std::vector<std::string>& out);
    // ── ui/map_image.cpp ──
    static bool draw_picture(HormigaApp& a, ImDrawList* dl, const maiz::SceneNode& n, ImVec2 mn, ImVec2 mx,
                             float fade);
    static void place_picture(HormigaApp& a, const DraftView& v);
    static std::string crop_release(HormigaApp& a, const std::string& name, ImVec2 mn0, ImVec2 mx0, ImVec2& mn,
                                    ImVec2& mx);
    static void picture_card(HormigaApp& a, const maiz::SceneNode& n, std::vector<std::string>& out);

  private:
    static void load_tolerance(HormigaApp& a);       // once, from the database's view settings
    static std::string pick_picture(HormigaApp& a); // a file chosen and brought in; "" = none
    static std::vector<std::string> move_commands(HormigaApp& a, const DraftView& v,
                                                  const std::vector<std::string>& names, ImVec2 d, double dlat,
                                                  double dlon);
};

} // namespace hormiga
