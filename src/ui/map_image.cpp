/* ui/map_image.cpp — pictures on the map (2026-12-24;
 * okf/concepts/sections/gis/drafting.md §5). The author: "Image overlays for
 * maps. Images to be place on top of a map, and on a layer and stuff. Very
 * similar to a shape. Able to be stretched and cropped and stuff as well."
 *
 * A picture IS a shape: a `mapshape` of kind `image`, with its file (`image`,
 * a managed asset), the part of it shown (`crop`, "u0,v0,u1,v1" of the file,
 * blank for all of it) and how strongly it shows (`opacity`). So it has a box,
 * handles, a layer, tags and a label like any shape, and every reader that
 * knows only boxes still reads it right. Stretch is its handles; crop is the
 * same handles with Crop on, which move the frame over a picture that stays
 * put. Rotation and placing it by known points wait (drafting.md). */
#include "ui/map_draft.hpp"
#include "domain/shape_geom.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

bool card_begin(const char* id, const char* caption, bool removable); // ui/inspector.cpp
void card_end();

namespace hormiga {

namespace {

struct Crop {
    float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
};
Crop crop_of(const maiz::SceneNode& n) {
    Crop c;
    const std::string s = temper::field_value(n, "crop");
    Crop t;
    if (std::sscanf(s.c_str(), "%f,%f,%f,%f", &t.u0, &t.v0, &t.u1, &t.v1) == 4 && t.u0 >= 0 && t.v0 >= 0 &&
        t.u1 <= 1 && t.v1 <= 1 && t.u1 - t.u0 > 0.001f && t.v1 - t.v0 > 0.001f)
        c = t;
    return c;
}
float opacity_of(const maiz::SceneNode& n) {
    const std::string s = temper::field_value(n, "opacity");
    return s.empty() ? 1.0f : std::clamp((float)std::atof(s.c_str()), 0.05f, 1.0f);
}

/* The frame moved from [mn0, mx0] to [mn, mx] over a picture that stays where it
 * was: the part of the file now inside it. The frame is held to the picture's
 * edges (it cannot crop past them), so `mn`/`mx` may come back changed. */
Crop recrop(Crop c, ImVec2 mn0, ImVec2 mx0, ImVec2& mn, ImVec2& mx) {
    const float sx = (mx0.x - mn0.x) / (c.u1 - c.u0), sy = (mx0.y - mn0.y) / (c.v1 - c.v0); // pixels a file width
    if (sx <= 0 || sy <= 0) return c;
    Crop o;
    o.u0 = std::clamp(c.u0 + (mn.x - mn0.x) / sx, 0.0f, 1.0f);
    o.u1 = std::clamp(c.u1 + (mx.x - mx0.x) / sx, 0.0f, 1.0f);
    o.v0 = std::clamp(c.v0 + (mn.y - mn0.y) / sy, 0.0f, 1.0f);
    o.v1 = std::clamp(c.v1 + (mx.y - mx0.y) / sy, 0.0f, 1.0f);
    if (o.u1 - o.u0 < 0.01f || o.v1 - o.v0 < 0.01f) return c;
    mn = ImVec2(mn0.x + (o.u0 - c.u0) * sx, mn0.y + (o.v0 - c.v0) * sy);
    mx = ImVec2(mx0.x + (o.u1 - c.u1) * sx, mx0.y + (o.v1 - c.v1) * sy);
    return o;
}
bool moved_whole(ImVec2 mn0, ImVec2 mx0, ImVec2 mn, ImVec2 mx) { // the frame carried, not resized
    return std::fabs((mx.x - mn.x) - (mx0.x - mn0.x)) < 0.5f && std::fabs((mx.y - mn.y) - (mx0.y - mn0.y)) < 0.5f;
}

} // namespace

std::string MapDraft::pick_picture(HormigaApp& a) {
    if (!a.on_pick_file) return {};
    const std::string picked = a.on_pick_file("");
    if (picked.empty()) return {};
    const std::string path = a.ingest_asset(picked);
    if (path.empty()) return {};
    int w = 0, h = 0;
    if (!site_image_size(a.resolve_file(path), &w, &h) || w <= 0 || h <= 0) {
        a.toast("that file is not a picture Hormiga can show (PNG, JPEG, GIF, BMP)", true);
        return {};
    }
    return path;
}

/* Draws the picture of a `kind=image` shape in its box; false for any other
 * shape. `fade` is its layer's when the layer is not the one being edited. */
bool MapDraft::draw_picture(HormigaApp& a, ImDrawList* dl, const maiz::SceneNode& n, ImVec2 mn, ImVec2 mx,
                            float fade) {
    if (temper::field_value(n, "kind") != "image") return false;
    Crop c = crop_of(n);
    // being cropped: the picture stays where it is while its frame moves
    if (a.draft.crop_shape == n.name && a.map_shape_edit == n.name && ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
        !moved_whole(a.map_shape_mn0, a.map_shape_mx0, mn, mx)) {
        ImVec2 fmn = a.map_shape_mn0, fmx = a.map_shape_mx0; // the whole file, ghosted
        const float sx = (fmx.x - fmn.x) / (c.u1 - c.u0), sy = (fmx.y - fmn.y) / (c.v1 - c.v0);
        fmn = ImVec2(fmn.x - c.u0 * sx, fmn.y - c.v0 * sy);
        fmx = ImVec2(fmn.x + sx, fmn.y + sy);
        const auto t = a.texture_for(temper::field_value(n, "image"));
        if (t.id) dl->AddImage((ImTextureID)(intptr_t)t.id, fmn, fmx, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 60));
        c = recrop(c, a.map_shape_mn0, a.map_shape_mx0, mn, mx);
    }
    const std::string path = temper::field_value(n, "image");
    const auto t = path.empty() ? HormigaApp::HostTexture{} : a.texture_for(path);
    if (!t.id) { // not loaded yet, or missing: say so in its place
        dl->AddRectFilled(mn, mx, IM_COL32(220, 220, 220, (int)(150 * fade)));
        const char* msg = path.empty() ? "no picture chosen" : "picture";
        const ImVec2 ts = ImGui::CalcTextSize(msg);
        if (mx.x - mn.x > ts.x + 8)
            dl->AddText(ImVec2((mn.x + mx.x - ts.x) * 0.5f, (mn.y + mx.y - ts.y) * 0.5f), IM_COL32(90, 90, 90, 255), msg);
        return true;
    }
    dl->AddImage((ImTextureID)(intptr_t)t.id, mn, mx, ImVec2(c.u0, c.v0), ImVec2(c.u1, c.v1),
                 IM_COL32(255, 255, 255, (int)(255 * opacity_of(n) * fade)));
    return true;
}

/* The picture tool (I): pick a file, and it lands in the middle of the view at
 * its own proportions, about half the view across, on the layer being edited. */
void MapDraft::place_picture(HormigaApp& a, const DraftView& v) {
    const std::string path = pick_picture(a);
    if (path.empty()) return;
    int w = 0, h = 0;
    site_image_size(a.resolve_file(path), &w, &h);
    float bw = v.sz.x * 0.5f, bh = bw * (float)h / (float)w;
    if (bh > v.sz.y * 0.5f) bh = v.sz.y * 0.5f, bw = bh * (float)w / (float)h;
    const ImVec2 c(v.p0.x + v.sz.x * 0.5f, v.p0.y + v.sz.y * 0.5f);
    double la1, lo1, la2, lo2;
    v.F.to_geo(ImVec2(c.x - bw * 0.5f, c.y - bh * 0.5f), la1, lo1);
    v.F.to_geo(ImVec2(c.x + bw * 0.5f, c.y + bh * 0.5f), la2, lo2);
    std::string name;
    for (int i = 1;; ++i)
        if (name = "picture-" + std::to_string(i); !a.scene.find(name)) break;
    const bool layered = !canvas::join_layer(a.scene, a.map_layers(), a.map_sel, name).empty();
    a.pending_cmds.push_back(maiz::compile_commit(
        {"rune new mapshape " + name, "set " + name + " kind \"image\"", "set " + name + " image " + text_arg(path),
         "set " + name + " geo1 " + text_arg(gis::format_geo(la1, lo1)),
         "set " + name + " geo2 " + text_arg(gis::format_geo(la2, lo2)),
         "set " + name + " canvas " + text_arg(a.map_canvas),
         "tag " + name + " +type:mapshape" + (layered ? " +layer:" + a.map_sel : std::string())}));
    a.ed.selection = {name};
    a.map_draw_shape = 0;
}

/* A reshape let go: with Crop on for this picture, the frame's new box is the
 * part of the file shown, so the picture does not stretch. Returns the command
 * that writes the crop ("" when nothing is cropped); `mn`/`mx` are held to the
 * picture's edges. A frame carried whole is a move, not a crop. */
std::string MapDraft::crop_release(HormigaApp& a, const std::string& name, ImVec2 mn0, ImVec2 mx0, ImVec2& mn,
                                   ImVec2& mx) {
    if (a.draft.crop_shape != name || moved_whole(mn0, mx0, mn, mx)) return {};
    const maiz::SceneNode* n = a.scene.find(name);
    if (!n || temper::field_value(*n, "kind") != "image") return {};
    const Crop c = recrop(crop_of(*n), mn0, mx0, mn, mx);
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f,%.4f,%.4f,%.4f", c.u0, c.v0, c.u1, c.v1);
    return "set " + name + " crop " + text_arg(buf);
}

/* The Picture card in the map's Inspector: change it, crop it, fade it. */
void MapDraft::picture_card(HormigaApp& a, const maiz::SceneNode& n, std::vector<std::string>& out) {
    if (n.glyph != "mapshape" || temper::field_value(n, "kind") != "image") return;
    card_begin("w-picture", ICON_FA_IMAGE "  Picture", false);
    const std::string path = temper::field_value(n, "image");
    const std::string file = path.substr(path.find_last_of("/\\") == std::string::npos ? 0 : path.find_last_of("/\\") + 1);
    ImGui::TextDisabled("%s", file.empty() ? "no picture chosen" : file.c_str());
    if (ImGui::Button(ICON_FA_FOLDER_OPEN "  Change picture"))
        if (const std::string p = pick_picture(a); !p.empty()) out.push_back("set " + n.name + " image " + text_arg(p));
    bool cropping = a.draft.crop_shape == n.name;
    if (ImGui::Checkbox("Crop with the handles", &cropping)) a.draft.crop_shape = cropping ? n.name : std::string();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("on: the handles move the frame over the picture, which stays put\n"
                          "off: the handles stretch the picture");
    const bool cropped = !temper::field_value(n, "crop").empty();
    ImGui::SameLine();
    ImGui::BeginDisabled(!cropped);
    if (ImGui::SmallButton("Show all of it")) out.push_back("set " + n.name + " crop \"\"");
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("undo the crop: the whole file again, in the same frame");
    static std::string live_for;
    static float live = 1;
    if (live_for != n.name || !ImGui::IsAnyItemActive()) live_for = n.name, live = opacity_of(n);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::SliderFloat("##opacity", &live, 0.05f, 1.0f, "opacity %.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "%.2f", live);
        out.push_back("set " + n.name + " opacity " + text_arg(live >= 0.999f ? "" : buf));
    }
    card_end();
    ImGui::Spacing();
}

} // namespace hormiga
