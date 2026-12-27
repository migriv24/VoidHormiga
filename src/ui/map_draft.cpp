/* ui/map_draft.cpp — the map as a drafting table (2026-12-24;
 * okf/concepts/sections/gis/drafting.md). The author: "Let's consider CAD
 * drawings and such to be big inspirations for Mapa ... I'm mostly wanting this
 * so that I can maintain ratio distance, even if I move multiple objects."
 *
 * Everything here ends in commands through the one door: a group move is one
 * batch, a typed size is one batch, the box's tolerance is a `config set`. The
 * pure arithmetic is in domain/ (map_select.hpp, map_measure.hpp) and tested
 * headless (tests/map_draft_smoke.cpp); this file is the canvas around it. */
#include "ui/map_draft.hpp"
#include "domain/map_measure.hpp"
#include "domain/map_select.hpp"
#include "domain/shape_geom.hpp"
#include "voidmaiz/mobile.hpp" // dim_wrapped

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

bool card_begin(const char* id, const char* caption, bool removable); // ui/inspector.cpp
void card_end();

namespace hormiga {

namespace {

bool plan_of(const DraftView& v) { return v.cvs.plan(); }

// a length between two screen points, in the canvas's unit (a plan) or metres (Earth)
double length_between(const DraftView& v, ImVec2 p, ImVec2 q) {
    double la1, lo1, la2, lo2;
    v.F.to_geo(p, la1, lo1);
    v.F.to_geo(q, la2, lo2);
    return plan_of(v) ? std::hypot(lo2 - lo1, la2 - la1) : gis::haversine_m(la1, lo1, la2, lo2);
}
std::string shown(const DraftView& v, double len) {
    return measure::length(len, plan_of(v) ? v.cvs.unit : "m", !plan_of(v));
}

// a dimension's figure: dark text on a white tab, centred on `at`
void tag(ImDrawList* dl, ImVec2 at, const std::string& t, ImU32 ink = IM_COL32(30, 60, 110, 255)) {
    const ImVec2 ts = ImGui::CalcTextSize(t.c_str());
    const ImVec2 a(at.x - ts.x * 0.5f - 3, at.y - ts.y * 0.5f - 1), b(at.x + ts.x * 0.5f + 3, at.y + ts.y * 0.5f + 1);
    dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 230), 3.0f);
    dl->AddRect(a, b, IM_COL32(30, 60, 110, 120), 3.0f);
    dl->AddText(ImVec2(a.x + 3, a.y + 1), ink, t.c_str());
}
void dashed(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float w = 1.2f) {
    const float len = std::hypot(b.x - a.x, b.y - a.y);
    if (len < 1) return;
    const ImVec2 u((b.x - a.x) / len, (b.y - a.y) / len);
    for (float t = 0; t < len; t += 10.0f) {
        const float e = std::min(len, t + 6.0f);
        dl->AddLine(ImVec2(a.x + u.x * t, a.y + u.y * t), ImVec2(a.x + u.x * e, a.y + u.y * e), col, w);
    }
}
// a CAD dimension: the measured edge `a`-`b`, drawn `off` pixels to one side, ticks at both ends
void dimension(ImDrawList* dl, ImVec2 a, ImVec2 b, ImVec2 off, const std::string& t) {
    const ImU32 col = IM_COL32(30, 60, 110, 200);
    const ImVec2 a2(a.x + off.x, a.y + off.y), b2(b.x + off.x, b.y + off.y);
    dl->AddLine(a, a2, IM_COL32(30, 60, 110, 90), 1.0f);
    dl->AddLine(b, b2, IM_COL32(30, 60, 110, 90), 1.0f);
    dl->AddLine(a2, b2, col, 1.2f);
    const float on = std::hypot(off.x, off.y);
    const ImVec2 n = on > 0 ? ImVec2(off.x / on * 4, off.y / on * 4) : ImVec2(0, 4);
    dl->AddLine(ImVec2(a2.x - n.x, a2.y - n.y), ImVec2(a2.x + n.x, a2.y + n.y), col, 1.5f);
    dl->AddLine(ImVec2(b2.x - n.x, b2.y - n.y), ImVec2(b2.x + n.x, b2.y + n.y), col, 1.5f);
    tag(dl, ImVec2((a2.x + b2.x) * 0.5f, (a2.y + b2.y) * 0.5f), t);
}

ImVec2 centre_of(const DraftView& v, const std::string& name, bool& found) {
    found = true;
    if (const DraftMark* m = v.mark(name)) return m->s;
    if (const DraftShape* s = v.shape(name)) return ImVec2((s->mn.x + s->mx.x) * 0.5f, (s->mn.y + s->mx.y) * 0.5f);
    found = false;
    return {};
}

} // namespace

/* ── THE BOX'S CATCH (§1) ─────────────────────────────────────────────────────
 * The author: "If my selection area covers the whole thing, then it selects,
 * but it shouldn't be that way. I think the selection area only needs to
 * overlap with the shapes on a specific layer. Maybe we can have a
 * 'tolerance' value for this?" A shape is caught by the share of it inside the
 * box (its area; a line's length); the tolerance is how much may lie outside.
 * Only the layer being edited is caught; a Shift-click still reaches anything. */
void MapDraft::box_select(HormigaApp& a, const DraftView& v, ImVec2 from, ImVec2 to, bool a_click) {
    auto& sel = a.ed.selection;
    if (a_click && !a.map_box_shape.empty()) { // a Shift-click on a shape toggles it
        auto it = std::find(sel.begin(), sel.end(), a.map_box_shape);
        if (it != sel.end()) sel.erase(it);
        else sel.push_back(a.map_box_shape);
        return;
    }
    const mapsel::Box box = mapsel::box_of({from.x, from.y}, {to.x, to.y});
    if (box.x1 - box.x0 < 3 && box.y1 - box.y0 < 3) return;
    load_tolerance(a);
    std::vector<std::pair<std::string, ImVec2>> got;
    for (const auto& m : v.marks)
        if (m.mine && m.on_screen && box.holds({m.s.x, m.s.y}) && !a.ed.selected(m.node->name))
            got.push_back({m.node->name, m.s});
    for (const auto& s : v.shapes) {
        if (!s.mine || a.ed.selected(s.node->name)) continue;
        if (s.mx.x < box.x0 || s.mn.x > box.x1 || s.mx.y < box.y0 || s.mn.y > box.y1) continue; // nowhere near
        std::vector<mapsel::P> pts;
        for (const ImVec2& p : shape_screen_ring(*s.node, s.mn, s.mx, v.F.to_screen)) pts.push_back({p.x, p.y});
        if (!mapsel::caught(mapsel::share_inside(pts, !shape::is_line(*s.node), box), a.draft.select_tol)) continue;
        got.push_back({s.node->name, ImVec2((s.mn.x + s.mx.x) * 0.5f, (s.mn.y + s.mx.y) * 0.5f)});
    }
    /* THE ORDER THEY JOIN IN IS A PATH'S ORDER (2026-11-14): a box adds many at
     * once, so they are chained nearest-first from what was selected last (or
     * the corner the box was started from). */
    ImVec2 at = from;
    bool found = false;
    if (!sel.empty())
        if (const ImVec2 c = centre_of(v, sel.back(), found); found) at = c;
    while (!got.empty()) {
        size_t best = 0;
        float bd = 1e30f;
        for (size_t k = 0; k < got.size(); ++k) {
            const float d = (got[k].second.x - at.x) * (got[k].second.x - at.x) +
                            (got[k].second.y - at.y) * (got[k].second.y - at.y);
            if (d < bd) bd = d, best = k;
        }
        at = got[best].second;
        sel.push_back(got[best].first);
        got.erase(got.begin() + (long)best);
    }
}

/* ── MOVING SEVERAL KEEPS THEIR SPACING (§4) ──────────────────────────────────
 * A press on one of several selected things picks them all up; they move by one
 * offset and land in one batch, so the distances between them are what they
 * were. With snap on, the pressed one lands on the grid and the others keep
 * their places relative to it. A click without a drag selects just it. */
bool MapDraft::press(HormigaApp& a, const DraftView& v, const maiz::SceneNode* hit,
                     const maiz::SceneNode* shape_hit, bool shift) {
    if (shift || a.ed.selection.size() < 2) return false;
    const maiz::SceneNode* on = hit ? hit : shape_hit;
    if (!on || !a.ed.selected(on->name)) return false;
    auto& d = a.draft;
    if (const DraftMark* m = v.mark(on->name)) d.move_from = m->s;
    else if (const DraftShape* s = v.shape(on->name)) d.move_from = s->mn;
    else return false;
    d.moving = true;
    d.move_names = a.ed.selection;
    d.move_pressed = on->name;
    d.move_grab = v.F.mouse;
    return true;
}

bool MapDraft::move_frame(HormigaApp& a, const DraftView& v) {
    auto& d = a.draft;
    if (!d.moving) return false;
    const ImVec2 raw(v.F.mouse.x - d.move_grab.x, v.F.mouse.y - d.move_grab.y);
    const ImVec2 at = v.F.snap(ImVec2(d.move_from.x + raw.x, d.move_from.y + raw.y));
    const ImVec2 dd(at.x - d.move_from.x, at.y - d.move_from.y);
    double la0, lo0, la1, lo1;
    v.F.to_geo(d.move_from, la0, lo0);
    v.F.to_geo(at, la1, lo1);
    double dlat = la1 - la0, dlon = lo1 - lo0;
    if (plan_of(v) && a.map_snap && v.cvs.grid > 0) // whole steps of the grid, exactly
        dlat = gis::snap_to(dlat, v.cvs.grid), dlon = gis::snap_to(dlon, v.cvs.grid);
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) { // where they will land
        ImDrawList* dl = v.F.dl;
        const ImU32 col = IM_COL32(30, 90, 170, 230);
        for (const auto& nm : d.move_names) {
            if (const DraftShape* s = v.shape(nm)) {
                std::vector<ImVec2> ring = shape_screen_ring(*s->node, s->mn, s->mx, v.F.to_screen);
                for (auto& p : ring) p = ImVec2(p.x + dd.x, p.y + dd.y);
                if (ring.size() >= 2)
                    dl->AddPolyline(ring.data(), (int)ring.size(), col, shape::is_line(*s->node) ? 0 : ImDrawFlags_Closed,
                                    2.0f);
            } else if (const DraftMark* m = v.mark(nm)) {
                dl->AddCircle(ImVec2(m->s.x + dd.x, m->s.y + dd.y), 9.0f, col, 0, 2.0f);
            }
        }
        const double ex = plan_of(v) ? dlon : gis::haversine_m(la0, lo0, la0, lo1) * (dlon < 0 ? -1 : 1);
        const double ny = plan_of(v) ? dlat : gis::haversine_m(la0, lo0, la1, lo0) * (dlat < 0 ? -1 : 1);
        tag(dl, ImVec2(v.F.mouse.x + 18, v.F.mouse.y + 22),
            "moved " + shown(v, ex) + ", " + shown(v, ny) + "  (" + std::to_string(d.move_names.size()) + ")");
        return false;
    }
    d.moving = false;
    if (std::fabs(raw.x) + std::fabs(raw.y) < 4) { // a click, not a drag
        a.ed.selection = {d.move_pressed};
        return true;
    }
    auto cmds = move_commands(a, v, d.move_names, dd, dlat, dlon);
    if (!cmds.empty()) a.pending_cmds.push_back(maiz::compile_commit(cmds));
    return true;
}

/* The commands that move these by one offset: on a plan an offset in its own
 * units (exact, so spacing is kept to the digit); on Earth an offset on screen,
 * which is what the person saw. A marker fanned around a reference point
 * follows its point and is not moved itself. */
std::vector<std::string> MapDraft::move_commands(HormigaApp& a, const DraftView& v,
                                                 const std::vector<std::string>& names, ImVec2 d, double dlat,
                                                 double dlon) {
    const bool plan = plan_of(v);
    auto shift = [&](double& la, double& lo) {
        if (plan) {
            la += dlat, lo += dlon;
            return;
        }
        const ImVec2 s = v.F.to_screen(la, lo);
        v.F.to_geo(ImVec2(s.x + d.x, s.y + d.y), la, lo);
    };
    std::vector<std::string> cmds;
    for (const auto& name : names) {
        const maiz::SceneNode* n = a.scene.find(name);
        if (!n) continue;
        if (n->glyph == "mapshape") {
            if (const auto g = shape::geometry(*n)) {
                auto pts = g->v;
                for (auto& c : pts) shift(c.lat, c.lon);
                auto rings = shape::extra_rings(*n);
                for (auto& r : rings)
                    for (auto& c : r) shift(c.lat, c.lon);
                for (auto& c : shape::vertex_commands(name, pts, shape::is_line(*n), rings)) cmds.push_back(std::move(c));
            } else {
                gis::Coord p1, p2;
                if (!shape::box_of(*n, p1, p2)) continue;
                shift(p1.lat, p1.lon);
                shift(p2.lat, p2.lon);
                cmds.push_back("set " + name + " geo1 " + text_arg(gis::format_geo(p1)));
                cmds.push_back("set " + name + " geo2 " + text_arg(gis::format_geo(p2)));
            }
        } else if (n->glyph == "refpoint") {
            double la, lo;
            if (!gis::parse_geo(temper::field_value(*n, "geo"), la, lo)) continue;
            shift(la, lo);
            cmds.push_back("set " + name + " geo " + text_arg(gis::format_geo(la, lo)));
        } else {
            const DraftMark* m = v.mark(name);
            if (!m) continue; // not drawn here (a hidden layer)
            if (const std::string ref = temper::field_value(*n, "ref"); !ref.empty())
                if (const maiz::SceneNode* rp = a.scene.find(ref); rp && rp->glyph == "refpoint") continue;
            double la, lo;
            if (!gis::parse_geo(HormigaApp::view_geo(*n, m->channel), la, lo)) continue;
            shift(la, lo);
            for (auto& c : a.map_actions.run("move", a.scene,
                                             {{"name", name},
                                              {"geo", gis::format_geo(la, lo)},
                                              {"field", HormigaApp::geo_field_for(m->channel)}}))
                cmds.push_back(std::move(c));
        }
    }
    return cmds;
}

/* ── THE KEYS (§2) ────────────────────────────────────────────────────────────
 * Only while the pointer is over the map and nothing is being typed, so a
 * letter in a name never changes the tool. */
void MapDraft::keys(HormigaApp& a, const DraftView& v) {
    const ImGuiIO& io = ImGui::GetIO();
    if (!v.F.hovered || io.WantTextInput || a.draft.moving || a.map_shape_dragging) return;
    auto pressed = [](ImGuiKey k, bool repeat = false) { return ImGui::IsKeyPressed(k, repeat); };
    if (!io.KeyCtrl && !io.KeyAlt && !io.KeySuper) {
        auto arm = [&](int t) {
            if (t != 3) a.map_poly_draft.clear(); // a half-drawn polygon is dropped, as Esc would
            a.map_draw_shape = t;
        };
        if (pressed(ImGuiKey_V)) arm(0);
        else if (pressed(ImGuiKey_R)) arm(1);
        else if (pressed(ImGuiKey_E)) arm(2);
        else if (pressed(ImGuiKey_P)) arm(3);
        else if (pressed(ImGuiKey_I)) place_picture(a, v);
        else if (pressed(ImGuiKey_G) && plan_of(v)) a.map_snap = !a.map_snap;
    }
    auto& sel = a.ed.selection;
    if (io.KeyCtrl && pressed(ImGuiKey_A)) { // everything on the layer being edited
        sel.clear();
        for (const auto& m : v.marks)
            if (m.mine) sel.push_back(m.node->name);
        for (const auto& s : v.shapes)
            if (s.mine) sel.push_back(s.node->name);
        return;
    }
    if (sel.empty() || a.map_draw_shape != 0) return;
    if (pressed(ImGuiKey_Delete)) { // shapes and pictures; a marker is a person or a place, deleted elsewhere
        std::vector<std::string> cmds, kept;
        for (const auto& nm : sel) {
            const maiz::SceneNode* n = a.scene.find(nm);
            if (n && n->glyph == "mapshape") cmds.push_back("rm " + nm);
            else kept.push_back(nm);
        }
        if (!cmds.empty()) {
            a.pending_cmds.push_back(maiz::compile_commit(cmds));
            sel = kept;
        }
        return;
    }
    /* Arrows nudge: a plan by its grid step (Shift: ten), Earth by a pixel. */
    const int ax = pressed(ImGuiKey_RightArrow, true) - pressed(ImGuiKey_LeftArrow, true);
    const int ay = pressed(ImGuiKey_DownArrow, true) - pressed(ImGuiKey_UpArrow, true);
    if ((!ax && !ay) || io.KeyCtrl) return;
    const float k = io.KeyShift ? 10.0f : 1.0f;
    double dlat = 0, dlon = 0;
    if (plan_of(v)) {
        const double step = (v.cvs.grid > 0 ? v.cvs.grid : 1) * k;
        const bool up_is_north = v.F.to_screen(1, 0).y < v.F.to_screen(0, 0).y;
        dlon = ax * step;
        dlat = -ay * step * (up_is_north ? 1 : -1);
    }
    auto cmds = move_commands(a, v, sel, ImVec2(ax * k, ay * k), dlat, dlon);
    if (!cmds.empty()) a.pending_cmds.push_back(maiz::compile_commit(cmds));
}

/* Shift on a corner handle keeps the shape's proportions: the corner opposite
 * stays, the dragged one goes as far as the farther of its two moves. `mn`/`mx`
 * are the reshape's two corners before they are put in order. */
void MapDraft::keep_aspect(ImVec2& mn, ImVec2& mx, ImVec2 mn0, ImVec2 mx0, int h) {
    if (h % 2 || h > 6) return;
    const float w0 = mx0.x - mn0.x, h0 = mx0.y - mn0.y;
    if (w0 < 1 || h0 < 1) return;
    float& dx = (h == 0 || h == 6) ? mn.x : mx.x; // the dragged corner's two coordinates
    float& dy = (h == 0 || h == 2) ? mn.y : mx.y;
    const float fx = (h == 0 || h == 6) ? mx0.x : mn0.x, fy = (h == 0 || h == 2) ? mx0.y : mn0.y;
    const float s = std::max(std::fabs(dx - fx) / w0, std::fabs(dy - fy) / h0);
    dx = fx + std::copysign(w0 * s, dx - fx);
    dy = fy + std::copysign(h0 * s, dy - fy);
}

/* ── DIMENSIONS (§4) ──────────────────────────────────────────────────────────
 * One shape selected: its width and height (a polygon or a line: each edge, up
 * to forty). Two selected: the distance between their centres. In the canvas's
 * unit on a plan, metres on Earth. */
void MapDraft::dimensions(HormigaApp& a, const DraftView& v) {
    const auto& sel = a.ed.selection;
    if (a.draft.moving || sel.empty() || sel.size() > 2) return;
    ImDrawList* dl = v.F.dl;
    if (sel.size() == 2) {
        bool f1 = false, f2 = false;
        const ImVec2 p = centre_of(v, sel[0], f1), q = centre_of(v, sel[1], f2);
        if (!f1 || !f2) return;
        dashed(dl, p, q, IM_COL32(30, 60, 110, 200));
        tag(dl, ImVec2((p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f), shown(v, length_between(v, p, q)));
        return;
    }
    const DraftShape* s = v.shape(sel[0]);
    if (!s) return;
    if (const auto g = shape::geometry(*s->node)) {
        const auto& pts = g->v;
        if (pts.size() < 2 || pts.size() > 40) return;
        const bool closed = !shape::is_line(*s->node);
        const size_t n = closed ? pts.size() : pts.size() - 1;
        for (size_t i = 0; i < n; ++i) {
            const auto& c1 = pts[i];
            const auto& c2 = pts[(i + 1) % pts.size()];
            const ImVec2 p = v.F.to_screen(c1.lat, c1.lon), q = v.F.to_screen(c2.lat, c2.lon);
            if (std::hypot(q.x - p.x, q.y - p.y) < 28) continue; // too short to read beside
            const double len = plan_of(v) ? std::hypot(c2.lon - c1.lon, c2.lat - c1.lat)
                                          : gis::haversine_m(c1.lat, c1.lon, c2.lat, c2.lon);
            tag(dl, ImVec2((p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f), shown(v, len));
        }
        return;
    }
    if (s->mx.x - s->mn.x < 2 || s->mx.y - s->mn.y < 2) return;
    dimension(dl, s->mn, ImVec2(s->mx.x, s->mn.y), ImVec2(0, -16),
              shown(v, length_between(v, s->mn, ImVec2(s->mx.x, s->mn.y))));
    dimension(dl, s->mn, ImVec2(s->mn.x, s->mx.y), ImVec2(-16, 0),
              shown(v, length_between(v, s->mn, ImVec2(s->mn.x, s->mx.y))));
}

void MapDraft::load_tolerance(HormigaApp& a) {
    if (a.draft.tol_loaded) return;
    a.draft.tol_loaded = true;
    const std::string t = unjson_str(a.core.dispatch("config get view.map.select_tolerance").data);
    char* end = nullptr;
    const double v = std::strtod(t.c_str(), &end);
    if (end != t.c_str()) a.draft.select_tol = (float)std::clamp(v, 0.0, 1.0);
}

/* Under the tool strip: a picture, the box's catch, the keys. */
void MapDraft::tool_extras(HormigaApp& a, const DraftView& v, float b) {
    load_tolerance(a);
    if (ImGui::Button(ICON_FA_IMAGE, ImVec2(b, b))) place_picture(a, v);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Put a picture on the map (I)\n"
                          "a floor plan, a photo, a scan: stretch it with its handles,\n"
                          "crop it and fade it in the Inspector");
    if (ImGui::Button(ICON_FA_OBJECT_GROUP, ImVec2(b, b))) ImGui::OpenPopup("##map-catch");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("What a Shift-drag box catches: %.0f%% of a shape may lie outside it\n"
                          "(only the layer you are editing)",
                          a.draft.select_tol * 100);
    if (ImGui::BeginPopup("##map-catch")) {
        ImGui::TextDisabled("Shift-drag a box: what it catches");
        float pct = a.draft.select_tol * 100;
        ImGui::SetNextItemWidth(260);
        if (ImGui::SliderFloat("##tol", &pct, 0, 100, "%.0f%% may lie outside")) a.draft.select_tol = pct / 100;
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            char buf[16];
            std::snprintf(buf, sizeof buf, "%.2f", a.draft.select_tol);
            a.pending_cmds.push_back(std::string("config set view.map.select_tolerance ") + json_str(buf));
        }
        maiz::dim_wrapped("100%: touching it is enough. 0%: only what is wholly inside. Only what is on the "
                          "layer you are editing is caught; Shift-click still picks anything.");
        ImGui::EndPopup();
    }
    if (ImGui::Button(ICON_FA_KEYBOARD, ImVec2(b, b))) ImGui::OpenPopup("##map-keys");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Keys on the map");
    if (ImGui::BeginPopup("##map-keys")) {
        keys_table();
        ImGui::EndPopup();
    }
}

void MapDraft::keys_table() {
    static const char* rows[][2] = {
        {"V", "select and move"},        {"R", "rectangle"},
        {"E", "ellipse"},                {"P", "polygon (Enter ends, Backspace undoes a corner)"},
        {"I", "put a picture"},          {"G", "snap to the grid (a plan)"},
        {"Esc", "stop the tool; select nothing"},
        {"Delete", "delete the selected shapes and pictures"},
        {"Ctrl+A", "select all on the layer you are editing"},
        {"Arrows", "nudge the selection: a grid step (Shift: ten)"},
        {"Shift-drag", "box select; Shift-click adds or takes away"},
        {"Shift + corner", "keep proportions while resizing"},
        {"Middle drag", "pan, whatever tool is in hand"}};
    if (ImGui::BeginTable("##keys", 2, ImGuiTableFlags_SizingFixedFit)) {
        for (const auto& r : rows) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(r[0]);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", r[1]);
        }
        ImGui::EndTable();
    }
}

/* ── SIZE AND PLACE (§4) ──────────────────────────────────────────────────────
 * A shape's centre and size, typed. On a plan in its canvas's unit (`350 cm`
 * or `4'6"` is converted when both are lengths); on Earth the centre in degrees
 * and the size in metres. A polygon is scaled about its centre. */
void MapDraft::size_card(HormigaApp& a, const maiz::SceneNode& n, std::vector<std::string>& out) {
    if (n.glyph != "mapshape") return;
    gis::Coord p1, p2;
    if (!shape::box_of(n, p1, p2)) return;
    const canvas::Canvas cvs = canvas::find(a.scene, a.map_canvas);
    const bool plan = cvs.plan();
    const std::string unit = plan ? cvs.unit : "m";
    const double cy = (p1.lat + p2.lat) * 0.5, cx = (p1.lon + p2.lon) * 0.5;
    const double w = plan ? std::fabs(p2.lon - p1.lon) : gis::haversine_m(cy, p1.lon, cy, p2.lon);
    const double h = plan ? std::fabs(p2.lat - p1.lat) : gis::haversine_m(p1.lat, cx, p2.lat, cx);
    auto& d = a.draft;
    if (d.typed_for != n.name || !d.typing) {
        d.typed_for = n.name;
        if (plan) {
            std::snprintf(d.tx, sizeof d.tx, "%s", measure::number(cx).c_str());
            std::snprintf(d.ty, sizeof d.ty, "%s", measure::number(cy).c_str());
        } else {
            std::snprintf(d.tx, sizeof d.tx, "%.6f", cy); // Earth: latitude first, as every geo is written
            std::snprintf(d.ty, sizeof d.ty, "%.6f", cx);
        }
        std::snprintf(d.tw, sizeof d.tw, "%s", measure::number(w).c_str());
        std::snprintf(d.th, sizeof d.th, "%s", measure::number(h).c_str());
    }
    card_begin("w-size", ICON_FA_RULER_COMBINED "  Size and place", false);
    bool done = false, active = false;
    const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    auto field = [&](const char* label, char* buf, const char* tip) {
        ImGui::TextDisabled("%s", label);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(half - ImGui::CalcTextSize(label).x - ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushID(label);
        ImGui::InputText("##v", buf, 32);
        ImGui::PopID();
        active |= ImGui::IsItemActive();
        done |= ImGui::IsItemDeactivatedAfterEdit();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
    };
    const std::string u = " (" + unit + ")";
    field(plan ? "X" : "lat", d.tx, plan ? "its centre, across" : "its centre's latitude");
    ImGui::SameLine();
    field(plan ? "Y" : "lon", d.ty, plan ? "its centre, up and down" : "its centre's longitude");
    field("W", d.tw, ("its width" + u + "; another length converts: 350 cm, 12 ft, 4'6\"").c_str());
    ImGui::SameLine();
    field("H", d.th, ("its height" + u + "; another length converts: 350 cm, 12 ft, 4'6\"").c_str());
    ImGui::Checkbox("keep proportions", &d.keep_ratio);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("a new width sets the height to match, and the other way round");
    ImGui::SameLine();
    ImGui::TextDisabled("in %s", plan ? unit.c_str() : "degrees and metres");
    d.typing = active;
    if (done) {
        d.typing = false;
        double nx = 0, ny = 0, nw = 0, nh = 0;
        bool ok = true;
        if (plan) {
            ok = measure::parse(d.tx, unit, nx) && measure::parse(d.ty, unit, ny);
        } else {
            char* e1 = nullptr;
            char* e2 = nullptr;
            ny = std::strtod(d.tx, &e1), nx = std::strtod(d.ty, &e2);
            ok = e1 != d.tx && e2 != d.ty && std::fabs(ny) <= 85 && std::fabs(nx) <= 180;
        }
        ok = ok && measure::parse(d.tw, unit, nw) && measure::parse(d.th, unit, nh) && nw > 0 && nh > 0;
        if (!ok) {
            a.toast("not a place or a size here: a number, or a length such as 350 cm", true);
        } else {
            if (d.keep_ratio && w > 0 && h > 0) {
                if (std::fabs(nw - w) > 1e-9 && std::fabs(nh - h) <= 1e-9) nh = nw * h / w;
                else if (std::fabs(nh - h) > 1e-9 && std::fabs(nw - w) <= 1e-9) nw = nh * w / h;
            }
            // half the size in the stored coordinates
            const double hx = plan ? nw / 2 : nw / 2 / (111320.0 * std::cos(ny * 3.14159265358979 / 180));
            const double hy = plan ? nh / 2 : nh / 2 / 111320.0;
            std::vector<std::string> cmds;
            if (const auto g = shape::geometry(n)) { // about its centre: scaled, then carried
                const double gw = std::fabs(p2.lon - p1.lon), gh = std::fabs(p2.lat - p1.lat);
                const double sx = gw > 0 ? 2 * hx / gw : 1, sy = gh > 0 ? 2 * hy / gh : 1;
                auto put = [&](gis::Coord& c) { c.lon = nx + (c.lon - cx) * sx, c.lat = ny + (c.lat - cy) * sy; };
                auto pts = g->v;
                for (auto& c : pts) put(c);
                auto rings = shape::extra_rings(n);
                for (auto& r : rings)
                    for (auto& c : r) put(c);
                cmds = shape::vertex_commands(n.name, pts, shape::is_line(n), rings);
            } else {
                cmds = {"set " + n.name + " geo1 " + text_arg(gis::format_geo(ny - hy, nx - hx)),
                        "set " + n.name + " geo2 " + text_arg(gis::format_geo(ny + hy, nx + hx))};
            }
            if (!cmds.empty()) out.push_back(maiz::compile_commit(cmds));
        }
    }
    card_end();
    ImGui::Spacing();
}

} // namespace hormiga
