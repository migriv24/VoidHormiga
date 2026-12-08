/* desk/deskcal_views.cpp — Hormiga Calendar's views on a desktop (2026-12-07).
 *
 *   Month     weeks down the window, scrolled by the wheel a week at a time
 *             (the phone's "scroll in the month view", for a wheel); the month
 *             most of the window is in names the toolbar. Drag across days: a
 *             span of days. Drag an entry: to another day.
 *   Day, 3 days, Week   hours down the window, whole days in a strip above.
 *             Press and drag on empty time: a block (no hold first: a mouse does
 *             not scroll by dragging, so nothing has to arm). Drag a block: it
 *             moves, across days too; drag its lower edge: it stretches.
 *   Schedule  what is coming, day by day, a row each.
 *   Year      the phone's linear years, drawn by CalUi::year as they are.
 *
 * A task dragged out of the Tasks pane lands on a day (all day) or an hour.
 * The layout arithmetic is domain/timeline.hpp's, as the phone's is; what is on
 * the calendar is CalUi::range, the phone's. */
#include "desk/deskcal.hpp"

#include "domain/bestow.hpp" // on_layer: an entry's layers, for its tooltip
#include "domain/date_query.hpp"

#include <cfloat>
#include <cmath>
#include <tuple>

using namespace hormiga::phone;
using DeskCal = HormigaApp::DeskCal;
using hormiga::phone::cal::Layer;
using hormiga::phone::cal::Occ;
namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;

namespace {

constexpr float kDragPx = 4.0f; // a press that moves less than this is a click

ImU32 alpha(ImU32 c, float a) { return (c & 0x00FFFFFFu) | ((ImU32)(std::clamp(a, 0.0f, 1.0f) * 255.0f) << 24); }

ImU32 ink_on(ImU32 c) {
    const float r = (float)(c & 0xff), g = (float)((c >> 8) & 0xff), b = (float)((c >> 16) & 0xff);
    return 0.299f * r + 0.587f * g + 0.114f * b > 160.0f ? IM_COL32(20, 20, 24, 255) : IM_COL32(255, 255, 255, 255);
}

std::vector<tl::Span> spans_of(const std::vector<Occ>& occ) {
    std::vector<tl::Span> s;
    s.reserve(occ.size());
    for (const Occ& o : occ) s.push_back(o.span);
    return s;
}

/* What a person made and can still move: not a ticked task (it sits where it
 * was done), not an incident (a database's own kind) — as on the phone. */
bool movable(const Occ& o) { return !o.done && !o.incident && (o.node->glyph == "event" || o.node->glyph == "task"); }

/* Something drawn that the pointer can be over. */
struct Hit {
    ImVec2 a, b;
    int occ = -1;      // the entry, or -1
    int part = 0;      // 0 an entry, 1 a block's lower edge, 2 a day's number, 3 "+N more"
    long long day = 0; // the day it is on (a repeat's occurrence)
};
bool inside(ImVec2 m, ImVec2 a, ImVec2 b) { return m.x >= a.x && m.x < b.x && m.y >= a.y && m.y < b.y; }
/* The topmost: what was drawn last, a lower edge before its block. */
const Hit* hit_at(const std::vector<Hit>& hits, ImVec2 m) {
    const Hit* best = nullptr;
    for (const Hit& h : hits)
        if (inside(m, h.a, h.b) && (!best || h.part == 1 || best->part != 1)) best = &h;
    return best;
}

std::string day_label(long long day) {
    const tl::Ymd y = tl::ymd_of(day);
    return std::string(tl::weekday_short(tl::weekday(day))) + " " + std::to_string(y.d) + " " + tl::month_short(y.m);
}

void today_disc(ImDrawList* dl, ImVec2 c, float r) { dl->AddCircleFilled(c, r, ImGui::GetColorU32(ImGuiCol_CheckMark)); }

/* A block on the hours: its colour, its title, and its times when there is room. */
void block(ImDrawList* dl, ImVec2 b0, ImVec2 b1, ImU32 col, float fill, const std::string& title, const std::string& when,
           bool task, bool done) {
    dl->AddRectFilled(b0, b1, alpha(col, fill), 4.0f);
    dl->PushClipRect(b0, b1, true);
    const ImU32 ink = fill < 0.5f ? ImGui::GetColorU32(ImGuiCol_Text) : ink_on(col);
    std::string t = title;
    if (task) t = std::string(done ? ICON_FA_SQUARE_CHECK " " : ICON_FA_SQUARE " ") + t;
    dl->AddText(ImVec2(b0.x + 5.0f, b0.y + 2.0f), ink, t.c_str());
    if (!when.empty() && b1.y - b0.y > ImGui::GetFontSize() * 2.1f)
        dl->AddText(nullptr, ImGui::GetFontSize() * 0.86f, ImVec2(b0.x + 5.0f, b0.y + 3.0f + ImGui::GetFontSize()),
                    alpha(ink, 0.85f), when.c_str());
    dl->PopClipRect();
}

const char* task_payload(const ImGuiPayload* p) { return p && p->Data ? (const char*)p->Data : ""; }

} // namespace

/* ── AN ENTRY'S TOOLTIP ───────────────────────────────────────────────────── */
void DeskCal::entry_tip(HormigaApp& app, DeskCal& d, const Occ& o) {
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(o.title.empty() ? "(no title)" : o.title.c_str());
    std::string when;
    if (o.done && o.span.t0 >= 0) when = "Done " + day_label(o.span.d0) + ", " + tl::clock_label(o.span.t0, app.clock24);
    else if (o.span.days() > 1) when = tl::span_label(o.span) + "   (" + tl::length_label(o.span) + ")";
    else if (o.span.t0 >= 0)
        when = day_label(o.span.d0) + ",  " + tl::clock_label(o.span.t0, app.clock24) + " \xe2\x80\x93 " +
               tl::clock_label(o.span.t1, app.clock24);
    else when = day_label(o.span.d0) + ", all day";
    ImGui::TextDisabled("%s", when.c_str());
    if (o.task) ImGui::TextDisabled("Task \xc2\xb7 %s", tk::phase_label(tk::phase_of(*o.node)));
    if (!hormiga::temper::field_value(*o.node, "rrule").empty()) ImGui::TextDisabled(ICON_FA_REPEAT "  repeats");
    if (const std::string v = hormiga::temper::field_value(*o.node, "venue"); !v.empty())
        ImGui::TextDisabled(ICON_FA_LOCATION_DOT "  %s", v.c_str());
    for (const Layer& L : CalUi::layers(app, d.cal()))
        if (L.node && hormiga::bestow::on_layer(*L.node, *o.node)) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(L.col), ICON_FA_CIRCLE);
            ImGui::SameLine();
            ImGui::TextUnformatted(L.title.c_str());
        }
    if (movable(o)) ImGui::TextDisabled("Click to open \xc2\xb7 drag to move");
    ImGui::EndTooltip();
}

/* ── WHAT A RELEASED GESTURE DOES ─────────────────────────────────────────── */
void DeskCal::land(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    Gesture g = d.g;
    d.g = Gesture{};
    const ImVec2 at = ImGui::GetIO().MousePos;
    switch (g.kind) {
    case kDraw: {
        int t0, t1;
        if (g.moved) std::tie(t0, t1) = tl::drawn_block(g.pressed, g.now);
        else t0 = g.pressed / 30 * 30, t1 = std::min(t0 + 60, 24 * 60); // a click: an hour, on its half hour
        open_add(d, false, g.day0, t0, t1, at);
        break;
    }
    case kDays: {
        if (g.on_number && !g.moved) {
            go(d, View::Day, g.day0);
            break;
        }
        const long long lo = std::min(g.day0, g.day), hi = std::max(g.day0, g.day);
        open_add(d, false, lo, 9 * 60, 10 * 60, at, hi > lo ? hi : -1);
        c.add.all_day = true; // a day's cell is a whole day; unticked, it is 9 to 10
        break;
    }
    case kMove: {
        if (!g.moved || g.locked) {
            open(d, f, g.name);
            break;
        }
        const maiz::SceneNode* n = app.scene.find(g.name);
        if (!n) break;
        using hormiga::temper::field_value;
        const tl::MoveFields was{field_value(*n, "date"), field_value(*n, "end_date"), field_value(*n, "start_time"),
                                 field_value(*n, "end_time")};
        const auto cmds = tl::move_commands(n->name, was, g.day - g.day0, g.whole ? -1 : g.at);
        if (cmds.empty()) break;
        f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
        std::string said = "Moved to " + day_label(g.day);
        if (!g.whole) said += ", " + tl::clock_label(g.at, app.clock24);
        if (!field_value(*n, "rrule").empty() && g.day != g.day0) said += " (every repeat moves with it)";
        maiz::show_snackbar(d.ph.snack, said, "UNDO");
        break;
    }
    case kResize: {
        if (!g.moved) {
            open(d, f, g.name);
            break;
        }
        const int end = std::clamp(g.now, g.t0 + 15, 24 * 60 - 1);
        if (end == g.t1) break;
        f.out.push_back("set " + g.name + " end_time \"" + tl::hhmm(end) + "\"");
        maiz::show_snackbar(d.ph.snack, "Now until " + tl::clock_label(end, app.clock24), "UNDO");
        break;
    }
    default: break;
    }
}

/* A TASK DROPPED ON THE CALENDAR is planned there: its day (and, on an hour, an
 * hour of it). A task with a last day keeps its length. One batch, undone in one. */
void DeskCal::plan_task(HormigaApp& app, DeskCal& d, Frame& f, const std::string& name, long long day, int t0) {
    const maiz::SceneNode* n = app.scene.find(name);
    if (!n) return;
    using hormiga::temper::field_value;
    std::vector<std::string> cmds;
    auto set = [&](const char* k, const std::string& v) { cmds.push_back("set " + name + " " + k + " \"" + v + "\""); };
    const tl::Ymd y = tl::ymd_of(day);
    long long was = 0;
    const bool had = tk::day_of(*n, was);
    set("date", tk::iso(y.y, y.m, y.d));
    if (const std::string e = field_value(*n, "end_date"); !e.empty() && had) {
        int ey = 0, em = 0, ed = 0;
        if (hormiga::parse_iso_date(e, ey, em, ed)) {
            const tl::Ymd z = tl::ymd_of(hormiga::days_from_civil(ey, em, ed) + (day - was));
            set("end_date", tk::iso(z.y, z.m, z.d));
        }
    }
    if (t0 >= 0) {
        set("start_time", tl::hhmm(t0));
        set("end_time", tl::hhmm(std::min(t0 + 60, 24 * 60 - 1)));
    } else if (!field_value(*n, "start_time").empty()) {
        set("start_time", "");
        set("end_time", "");
    }
    f.out.push_back(maiz::compile_commit(cmds));
    maiz::show_snackbar(d.ph.snack,
                        "Planned for " + day_label(day) + (t0 >= 0 ? ", " + tl::clock_label(t0, app.clock24) : std::string()),
                        "UNDO");
}

/* ── MONTH: weeks down the window, a wheel notch a week ───────────────────── */
void DeskCal::month(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    const ImGuiIO& io = ImGui::GetIO();
    const long long today = hormiga::today_days();
    const tl::Ymd t = tl::ymd_of(today);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float W = avail.x, H = avail.y;
    const float hh = ImGui::GetFontSize() * 1.9f; // the weekdays
    const float body = std::max(120.0f, H - hh);
    int n = 6; // weeks on screen: six where they fit, as a desktop month shows them
    while (n > 3 && body / (float)n < 84.0f) --n;
    const float row = body / (float)n, cw = W / 7.0f;

    // a new anchor (Today, Find a month, ‹ ›, a view switched to) puts its month at the top
    if (d.top_for != c.anchor) {
        const tl::Ymd a = tl::ymd_of(c.anchor);
        d.top_week = tl::week_of(hormiga::days_from_civil(a.y, a.m, 1), c.week_start);
        d.top_for = c.anchor;
        d.wheel = 0.0f;
    }
    if (ImGui::IsWindowHovered() && io.MouseWheel != 0.0f && !io.KeyCtrl && d.g.kind == kNone) {
        d.wheel -= io.MouseWheel;
        const int k = (int)d.wheel;
        if (k) d.top_week += 7LL * k, d.wheel -= (float)k;
    }
    // the toolbar names the month most of the window is in, and the anchor follows it
    const tl::Ymd mm = tl::ymd_of(d.top_week + 7LL * (n / 2) + 3);
    if (const tl::Ymd a = tl::ymd_of(c.anchor); a.y != mm.y || a.m != mm.m) {
        c.anchor = mm.y == t.y && mm.m == t.m ? today : hormiga::days_from_civil(mm.y, mm.m, 1);
        d.top_for = c.anchor;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_Border), dim = ImGui::GetColorU32(ImGuiCol_TextDisabled),
                txt = ImGui::GetColorU32(ImGuiCol_Text), acc = ImGui::GetColorU32(ImGuiCol_CheckMark);
    for (int i = 0; i < 7; ++i) {
        const char* wd = tl::weekday_short(c.week_start + i);
        const ImVec2 s = ImGui::CalcTextSize(wd);
        dl->AddText(ImVec2(p0.x + cw * (i + 0.5f) - s.x * 0.5f, p0.y + (hh - s.y) * 0.5f), dim, wd);
    }
    const float top = p0.y + hh;
    dl->AddLine(ImVec2(p0.x, top - 1.0f), ImVec2(p0.x + W, top - 1.0f), grid);

    const long long d0 = d.top_week, d1 = d.top_week + 7LL * n - 1;
    const auto& occ = CalUi::range(app, c, d0, d1);
    const auto spans = spans_of(occ);
    const float num_h = ImGui::GetFontSize() * 1.55f, lane_h = ImGui::GetFontSize() + 4.0f, gap = 2.0f;
    const int lanes_fit = std::max(1, (int)std::floor((row - num_h - gap - 2.0f) / (lane_h + gap)));
    auto day_at = [&](ImVec2 m) {
        const int i = std::clamp((int)((m.x - p0.x) / cw), 0, 6), r = std::clamp((int)((m.y - top) / row), 0, n - 1);
        return d.top_week + 7LL * r + i;
    };
    std::vector<Hit> hits;

    // the cells: another month's days shaded, the first of a month named, today on a disc
    for (int r = 0; r < n; ++r)
        for (int i = 0; i < 7; ++i) {
            const long long day = d.top_week + 7LL * r + i;
            const tl::Ymd y = tl::ymd_of(day);
            const ImVec2 a(p0.x + cw * i, top + row * r), b(a.x + cw, a.y + row);
            if (y.m != mm.m || y.y != mm.y) dl->AddRectFilled(a, b, alpha(txt, 0.045f)); // another month's: a shade darker, in either theme
            if (i) dl->AddLine(a, ImVec2(a.x, b.y), alpha(grid, 0.6f));
            dl->AddLine(ImVec2(a.x, b.y - 1.0f), ImVec2(b.x, b.y - 1.0f), alpha(grid, 0.6f));
            const std::string label = y.d == 1 ? std::string(tl::month_short(y.m)) + " 1" : std::to_string(y.d);
            const ImVec2 ls = ImGui::CalcTextSize(label.c_str());
            const ImVec2 lc(a.x + 8.0f + ls.x * 0.5f, a.y + num_h * 0.5f + 1.0f);
            if (day == today) today_disc(dl, lc, std::max(ls.x * 0.5f + 5.0f, num_h * 0.42f));
            dl->AddText(ImVec2(lc.x - ls.x * 0.5f, lc.y - ls.y * 0.5f),
                        day == today ? IM_COL32_WHITE : y.m != mm.m ? dim : txt, label.c_str());
            hits.push_back({ImVec2(a.x + 2.0f, a.y + 1.0f), ImVec2(a.x + ls.x + 16.0f, a.y + num_h), -1, 2, day});
        }
    // what is on them, in lanes; "+N more" where there is more than fits
    for (int r = 0; r < n; ++r) {
        const long long w0 = d.top_week + 7LL * r;
        const float y0 = top + row * r;
        const auto segs = tl::run_segments(spans, w0, 7);
        int deepest = -1;
        for (const auto& g : segs) deepest = std::max(deepest, g.lane);
        const int vis = deepest >= lanes_fit ? lanes_fit - 1 : lanes_fit;
        for (const auto& g : segs) {
            if (g.lane >= vis) continue;
            const Occ& o = occ[g.span];
            const float by = y0 + num_h + gap + g.lane * (lane_h + gap);
            const ImVec2 b0(p0.x + cw * g.c0 + 3.0f, by), b1(p0.x + cw * (g.c1 + 1) - 3.0f, by + lane_h);
            const bool lifted = d.g.kind == kMove && d.g.moved && !d.g.locked && d.g.name == o.node->name;
            if (lifted) dl->AddRectFilled(b0, b1, alpha(o.col, 0.2f), 3.0f);
            else CalUi::bar(dl, b0, b1, o, 1.0f, g.cut_before, g.cut_after);
            if (o.node->name == d.selected) dl->AddRect(ImVec2(b0.x - 1, b0.y - 1), ImVec2(b1.x + 1, b1.y + 1), txt, 3.0f, 0, 1.5f);
            hits.push_back({b0, b1, (int)g.span, 0, w0 + g.c0});
        }
        if (deepest >= lanes_fit) {
            const auto more = tl::hidden_per_column(segs, 7, vis);
            for (int i = 0; i < 7; ++i)
                if (more[i]) {
                    const std::string m = "+" + std::to_string(more[i]) + " more";
                    const ImVec2 a(p0.x + cw * i + 6.0f, y0 + num_h + gap + vis * (lane_h + gap));
                    const ImVec2 b(a.x + ImGui::CalcTextSize(m.c_str()).x + 4.0f, a.y + lane_h);
                    dl->AddText(ImVec2(a.x, a.y + 1.0f), dim, m.c_str());
                    hits.push_back({a, b, -1, 3, w0 + i});
                }
        }
    }

    // ── the pointer: one button over the grid, and what is under it decides ──
    ImGui::SetCursorScreenPos(ImVec2(p0.x, top));
    ImGui::InvisibleButton("##month-grid", ImVec2(W, row * n));
    const ImVec2 m = io.MousePos;
    if (ImGui::IsItemActivated()) {
        d.g = Gesture{};
        const Hit* h = hit_at(hits, m);
        if (h && h->part == 3) {
            d.more_day = h->day;
            ImGui::OpenPopup("##more-day");
        } else if (h && h->part == 0) {
            const Occ& o = occ[h->occ];
            d.g.kind = kMove;
            d.g.name = o.node->name;
            d.g.day0 = d.g.day = day_at(m);
            d.g.whole = true; // in Month an entry moves by days, keeping its time
            d.g.locked = !movable(o);
            d.g.col = o.col;
            d.g.title = o.title;
        } else {
            d.g.kind = kDays;
            d.g.day0 = d.g.day = day_at(m);
            d.g.on_number = h && h->part == 2;
        }
    }
    if (ImGui::IsItemActive() && d.g.kind != kNone) {
        if (!d.g.moved && ImGui::IsMouseDragging(0, kDragPx)) d.g.moved = true;
        if (d.g.moved) d.g.day = day_at(m);
        if (d.g.kind == kMove && d.g.moved && !d.g.locked) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    }
    if (ImGui::IsItemDeactivated() && d.g.kind != kNone) land(app, d, f);
    if (ImGui::IsItemHovered() && !ImGui::IsItemActive()) {
        if (const Hit* h = hit_at(hits, m); h && h->part == 0) entry_tip(app, d, occ[h->occ]);
        else if (h && h->part == 2) ImGui::SetTooltip("Open %s", day_label(h->day).c_str());
        else if (h && h->part == 3) ImGui::SetTooltip("Everything on %s", day_label(h->day).c_str());
    }
    // a run of days being drawn, or an entry on its way: the days it would cover
    auto light = [&](long long a, long long b, const std::string& label) {
        for (long long day = std::max(a, d0); day <= std::min(b, d1); ++day) {
            const int k = (int)(day - d.top_week), r = k / 7, i = k % 7;
            const ImVec2 q0(p0.x + cw * i + 1.0f, top + row * r + 1.0f), q1(q0.x + cw - 2.0f, q0.y + row - 2.0f);
            dl->AddRectFilled(q0, q1, alpha(acc, 0.16f), 4.0f);
            dl->AddRect(q0, q1, alpha(acc, 0.8f), 4.0f, 0, 1.5f);
            if (day == std::max(a, d0) && !label.empty()) {
                dl->PushClipRect(q0, q1, true);
                dl->AddText(ImVec2(q0.x + 6.0f, q1.y - ImGui::GetFontSize() - 4.0f), txt, label.c_str());
                dl->PopClipRect();
            }
        }
    };
    if (d.g.kind == kDays && d.g.moved) light(std::min(d.g.day0, d.g.day), std::max(d.g.day0, d.g.day), "");
    if (d.g.kind == kMove && d.g.moved && !d.g.locked)
        for (const Occ& o : occ)
            if (o.node->name == d.g.name) {
                const long long delta = d.g.day - d.g.day0;
                light(o.span.d0 + delta, o.span.d1 + delta, o.title);
                break;
            }
    // a task from the Tasks pane, dropped on a day
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload(kDeskTaskDrag, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                       ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) {
            const long long day = day_at(m);
            light(day, day, "");
            if (pl->IsDelivery()) plan_task(app, d, f, task_payload(pl), day, -1);
        }
        ImGui::EndDragDropTarget();
    }
    // "+N more": everything on that day
    ImGui::SetNextWindowSizeConstraints(ImVec2(240, 0), ImVec2(420, 480));
    if (ImGui::BeginPopup("##more-day")) {
        ImGui::TextUnformatted(day_label(d.more_day).c_str());
        ImGui::Separator();
        for (std::size_t k = 0; k < occ.size(); ++k) {
            const Occ& o = occ[k];
            if (o.span.d0 > d.more_day || o.span.d1 < d.more_day) continue;
            ImGui::PushID((int)k);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(o.col), ICON_FA_CIRCLE);
            ImGui::SameLine();
            std::string label = o.title;
            if (o.span.t0 >= 0 && !tl::spans_days(o.span)) label = tl::clock_label(o.span.t0, app.clock24) + "  " + label;
            if (ImGui::Selectable(label.c_str())) open(d, f, o.node->name);
            ImGui::PopID();
        }
        ImGui::Spacing();
        if (ImGui::SmallButton(ICON_FA_CALENDAR_DAY "  Open the day")) {
            go(d, View::Day, d.more_day);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

/* ── DAY, 3 DAYS, WEEK: hours down the window ─────────────────────────────── */
void DeskCal::hours(HormigaApp& app, DeskCal& d, Frame& f, int ndays) {
    CalUi& c = d.cal();
    const ImGuiIO& io = ImGui::GetIO();
    const long long today = hormiga::today_days();
    const long long first = tl::view_first(c.view, c.anchor, c.week_start);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float W = avail.x;
    const float sb = ImGui::GetStyle().ScrollbarSize; // the hours' own scrollbar: the heads line up with the columns
    const float gw = ImGui::CalcTextSize("12 AM").x + 18.0f;
    const float cw = std::max(40.0f, (W - gw - sb) / (float)ndays);
    /* DAY keeps room right of its blocks (round three on the phone: "a little bit
     * of space to the right of events in the day view ... so we can put new
     * things in"); the wider desktop gives it a little more. */
    const float room = ndays == 1 ? 56.0f : 6.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_Border), dim = ImGui::GetColorU32(ImGuiCol_TextDisabled),
                txt = ImGui::GetColorU32(ImGuiCol_Text), acc = ImGui::GetColorU32(ImGuiCol_CheckMark);

    const auto& occ = CalUi::range(app, c, first, first + ndays - 1);
    std::vector<tl::Span> whole;
    std::vector<int> whole_occ;
    for (std::size_t i = 0; i < occ.size(); ++i)
        if (tl::spans_days(occ[i].span)) whole.push_back(occ[i].span), whole_occ.push_back((int)i);

    // the days' heads: weekday and number; a click opens that day
    const float head_h = ImGui::GetFontSize() * 3.0f;
    for (int i = 0; i < ndays; ++i) {
        const long long day = first + i;
        const float x0 = p0.x + gw + cw * i;
        const char* wd = tl::weekday_short(tl::weekday(day));
        const ImVec2 ws = ImGui::CalcTextSize(wd);
        dl->AddText(ImVec2(x0 + cw * 0.5f - ws.x * 0.5f, p0.y + 4.0f), day == today ? acc : dim, wd);
        const std::string num = std::to_string(tl::ymd_of(day).d);
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.35f);
        const ImVec2 ns = ImGui::CalcTextSize(num.c_str());
        const ImVec2 nc(x0 + cw * 0.5f, p0.y + ws.y + 8.0f + ns.y * 0.5f);
        if (day == today) today_disc(dl, nc, ns.y * 0.62f);
        dl->AddText(ImVec2(nc.x - ns.x * 0.5f, nc.y - ns.y * 0.5f), day == today ? IM_COL32_WHITE : txt, num.c_str());
        ImGui::PopFont();
        if (ndays > 1) {
            ImGui::SetCursorScreenPos(ImVec2(x0, p0.y));
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##head", ImVec2(cw, head_h))) go(d, View::Day, day);
            if (ImGui::IsItemHovered()) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImGui::SetTooltip("Open %s", day_label(day).c_str());
            }
            ImGui::PopID();
        }
    }

    // ── the whole days, in a strip above the hours ───────────────────────────
    const auto segs = tl::run_segments(whole, first, ndays);
    int deepest = -1;
    for (const auto& g : segs) deepest = std::max(deepest, g.lane);
    const int fit = c.strip_all ? std::max(3, deepest + 1) : 3, vis = deepest >= fit ? fit - 1 : fit;
    const int used = std::max(1, std::min(deepest + 1, fit)); // one lane at least: room to click a whole day into being
    const float lane_h = ImGui::GetFontSize() + 6.0f, gap = 2.0f;
    const float strip_y = p0.y + head_h, strip_h = used * (lane_h + gap) + 6.0f;
    std::vector<Hit> strip_hits;
    for (const auto& g : segs) {
        if (g.lane >= vis) continue;
        const Occ& o = occ[whole_occ[g.span]];
        const float by = strip_y + 2.0f + g.lane * (lane_h + gap);
        const ImVec2 b0(p0.x + gw + cw * g.c0 + 2.0f, by), b1(p0.x + gw + cw * (g.c1 + 1) - 2.0f, by + lane_h);
        const bool lifted = d.g.kind == kMove && d.g.moved && d.g.whole && d.g.name == o.node->name;
        if (lifted) dl->AddRectFilled(b0, b1, alpha(o.col, 0.2f), 3.0f);
        else CalUi::bar(dl, b0, b1, o, 1.0f, g.cut_before, g.cut_after);
        if (o.node->name == d.selected) dl->AddRect(ImVec2(b0.x - 1, b0.y - 1), ImVec2(b1.x + 1, b1.y + 1), txt, 3.0f, 0, 1.5f);
        strip_hits.push_back({b0, b1, whole_occ[g.span], 0, first + g.c0});
    }
    if (deepest >= fit) {
        const auto more = tl::hidden_per_column(segs, ndays, vis);
        for (int i = 0; i < ndays; ++i)
            if (more[i]) {
                const ImVec2 a(p0.x + gw + cw * i + 4.0f, strip_y + 2.0f + vis * (lane_h + gap));
                const std::string label = "+" + std::to_string(more[i]);
                dl->AddText(ImVec2(a.x, a.y + 2.0f), dim, label.c_str());
                strip_hits.push_back({a, ImVec2(a.x + ImGui::CalcTextSize(label.c_str()).x + 6.0f, a.y + lane_h), -1, 3, first + i});
            }
    }
    dl->AddText(ImVec2(p0.x + 4.0f, strip_y + 4.0f), dim, "all day");
    auto strip_day = [&](ImVec2 m) { return first + std::clamp((int)((m.x - p0.x - gw) / cw), 0, ndays - 1); };
    ImGui::SetCursorScreenPos(ImVec2(p0.x + gw, strip_y));
    ImGui::InvisibleButton("##strip", ImVec2(cw * ndays, strip_h));
    {
        const ImVec2 m = io.MousePos;
        if (ImGui::IsItemActivated()) {
            d.g = Gesture{};
            const Hit* h = hit_at(strip_hits, m);
            if (h && h->part == 3) {
                c.strip_all = true;
            } else if (h && h->part == 0) {
                const Occ& o = occ[h->occ];
                d.g.kind = kMove;
                d.g.name = o.node->name;
                d.g.day0 = d.g.day = strip_day(m);
                d.g.whole = true;
                d.g.locked = !movable(o);
                d.g.col = o.col;
                d.g.title = o.title;
            } else {
                d.g.kind = kDays;
                d.g.day0 = d.g.day = strip_day(m);
            }
        }
        if (ImGui::IsItemActive() && d.g.kind != kNone) {
            if (!d.g.moved && ImGui::IsMouseDragging(0, kDragPx)) d.g.moved = true;
            if (d.g.moved) d.g.day = strip_day(m);
        }
        if (ImGui::IsItemDeactivated() && d.g.kind != kNone) land(app, d, f);
        if (ImGui::IsItemHovered() && !ImGui::IsItemActive()) {
            if (const Hit* h = hit_at(strip_hits, m); h && h->part == 0) entry_tip(app, d, occ[h->occ]);
            else if (!h) ImGui::SetTooltip("Click for a whole-day event; drag across days for several");
        }
        // what is being drawn or moved along the strip
        long long a = 0, b = -1;
        if (d.g.kind == kDays && d.g.moved && d.g.whole == false && ImGui::IsItemActive())
            a = std::min(d.g.day0, d.g.day), b = std::max(d.g.day0, d.g.day);
        if (d.g.kind == kMove && d.g.moved && d.g.whole && !d.g.locked)
            for (const Occ& o : occ)
                if (o.node->name == d.g.name) a = o.span.d0 + (d.g.day - d.g.day0), b = o.span.d1 + (d.g.day - d.g.day0);
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload(kDeskTaskDrag, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                           ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) {
                a = b = strip_day(m);
                if (pl->IsDelivery()) plan_task(app, d, f, task_payload(pl), a, -1);
            }
            ImGui::EndDragDropTarget();
        }
        for (long long day = std::max(a, first); day <= std::min(b, first + ndays - 1); ++day) {
            const ImVec2 q0(p0.x + gw + cw * (float)(day - first) + 1.0f, strip_y + 1.0f), q1(q0.x + cw - 2.0f, strip_y + strip_h - 1.0f);
            dl->AddRectFilled(q0, q1, alpha(acc, 0.18f), 4.0f);
            dl->AddRect(q0, q1, alpha(acc, 0.8f), 4.0f, 0, 1.5f);
        }
    }
    const float top = strip_y + strip_h;
    dl->AddLine(ImVec2(p0.x, top), ImVec2(p0.x + W, top), grid);

    // ── the hours, in a scroll of their own, opening on the working day (or now) ─
    ImGui::SetCursorScreenPos(ImVec2(p0.x, top + 1.0f));
    const float body_h = p0.y + avail.y - top - 1.0f;
    const float hh = 48.0f;
    const bool dragging = d.g.kind == kDraw || d.g.kind == kResize || (d.g.kind == kMove && !d.g.whole);
    ImGui::BeginChild("##hours", ImVec2(W, body_h), ImGuiChildFlags_None, ImGuiWindowFlags_AlwaysVerticalScrollbar);
    CalUi::pin_sideways();
    if (!c.hours_scrolled) {
        c.hours_scrolled = true;
        const int h = first <= today && today < first + ndays ? std::max(0, std::atoi(hormiga::local_stamp().c_str() + 11) - 1) : 7;
        ImGui::SetScrollY(hh * (float)h);
    }
    // a sideways wheel (a touchpad's) steps the view, as the phone's swipe does
    if (ImGui::IsWindowHovered() && io.MouseWheelH != 0.0f && !dragging) {
        static float acc_h = 0.0f;
        acc_h += io.MouseWheelH;
        if (std::fabs(acc_h) >= 1.0f) {
            c.anchor = tl::view_step(c.view, c.anchor, acc_h > 0 ? -1 : 1);
            acc_h = 0.0f;
        }
    }
    ImDrawList* hl = ImGui::GetWindowDrawList();
    const ImVec2 q0 = ImGui::GetCursorScreenPos();
    for (int i = 0; i < ndays; ++i) // the weekend a shade apart
        if (const int wd = tl::weekday(first + i); (wd == 0 || wd == 6) && ndays > 1)
            hl->AddRectFilled(ImVec2(q0.x + gw + cw * i, q0.y), ImVec2(q0.x + gw + cw * (i + 1), q0.y + hh * 24),
                              alpha(txt, 0.03f));
    for (int h = 0; h < 24; ++h) {
        const float y = q0.y + hh * h;
        hl->AddLine(ImVec2(q0.x + gw - 6.0f, y), ImVec2(q0.x + gw + cw * ndays, y), alpha(grid, 0.6f));
        hl->AddLine(ImVec2(q0.x + gw, y + hh * 0.5f), ImVec2(q0.x + gw + cw * ndays, y + hh * 0.5f), alpha(grid, 0.22f));
        if (h) {
            const std::string l = tl::clock_label(h * 60, app.clock24);
            const ImVec2 ls = ImGui::CalcTextSize(l.c_str());
            hl->AddText(ImVec2(q0.x + gw - 10.0f - ls.x, y - ls.y * 0.5f), dim, l.c_str());
        }
    }
    for (int i = 0; i <= ndays; ++i)
        hl->AddLine(ImVec2(q0.x + gw + cw * i, q0.y), ImVec2(q0.x + gw + cw * i, q0.y + hh * 24), alpha(grid, 0.5f));
    auto minute_at = [&](float y) { return std::clamp((int)((y - q0.y) / hh * 60.0f), 0, 24 * 60 - 1); };
    auto day_at = [&](ImVec2 m) { return first + std::clamp((int)((m.x - q0.x - gw) / cw), 0, ndays - 1); };
    auto when_of = [&](int a, int b) {
        return tl::clock_label(a, app.clock24) + " \xe2\x80\x93 " + tl::clock_label(b, app.clock24);
    };

    std::vector<Hit> hits;
    for (int i = 0; i < ndays; ++i) {
        const long long day = first + i;
        std::vector<int> mine;
        std::vector<std::pair<int, int>> blocks;
        for (std::size_t k = 0; k < occ.size(); ++k)
            if (!tl::spans_days(occ[k].span) && occ[k].span.d0 == day)
                mine.push_back((int)k), blocks.push_back({occ[k].span.t0, std::max(occ[k].span.t1, occ[k].span.t0 + 15)});
        const auto cols = tl::overlap_columns(blocks);
        for (std::size_t j = 0; j < mine.size(); ++j) {
            const Occ& o = occ[mine[j]];
            const float colw = (cw - 3.0f - room) / (float)cols[j].cols;
            const ImVec2 b0(q0.x + gw + cw * i + 2.0f + colw * cols[j].col, q0.y + hh * blocks[j].first / 60.0f + 1.0f);
            const ImVec2 b1(b0.x + colw - 2.0f, std::max(b0.y + ImGui::GetFontSize() + 4.0f, q0.y + hh * blocks[j].second / 60.0f - 1.0f));
            const bool lifted = (d.g.kind == kMove || d.g.kind == kResize) && d.g.moved && !d.g.locked && !d.g.whole &&
                                d.g.name == o.node->name && d.g.day0 == day;
            const std::string when = o.done ? "done " + tl::clock_label(o.span.t0, app.clock24) : when_of(o.span.t0, o.span.t1);
            block(hl, b0, b1, o.col, lifted ? 0.2f : o.done ? 0.4f : 0.92f, o.title, when, o.task, o.done);
            if (o.node->name == d.selected) hl->AddRect(ImVec2(b0.x - 1, b0.y - 1), ImVec2(b1.x + 1, b1.y + 1), txt, 4.0f, 0, 2.0f);
            hits.push_back({b0, b1, mine[j], 0, day});
            if (movable(o)) hits.push_back({ImVec2(b0.x, b1.y - 5.0f), ImVec2(b1.x, b1.y + 2.0f), mine[j], 1, day});
        }
        if (day == today) { // now: a line across today
            const std::string now = hormiga::local_stamp();
            const float y = q0.y + hh * (std::atoi(now.c_str() + 11) * 60 + std::atoi(now.c_str() + 14)) / 60.0f;
            hl->AddLine(ImVec2(q0.x + gw + cw * i, y), ImVec2(q0.x + gw + cw * (i + 1), y), IM_COL32(220, 60, 50, 255), 2.0f);
            hl->AddCircleFilled(ImVec2(q0.x + gw + cw * i, y), 4.5f, IM_COL32(220, 60, 50, 255));
        }
    }

    // ── the pointer ──────────────────────────────────────────────────────────
    ImGui::SetCursorScreenPos(ImVec2(q0.x, q0.y));
    ImGui::InvisibleButton("##hours-grid", ImVec2(gw + cw * ndays, hh * 24));
    const ImVec2 m = io.MousePos;
    if (ImGui::IsItemActivated()) {
        d.g = Gesture{};
        const Hit* h = hit_at(hits, m);
        if (h) {
            const Occ& o = occ[h->occ];
            d.g.kind = h->part == 1 ? kResize : kMove;
            d.g.name = o.node->name;
            d.g.day0 = d.g.day = h->day;
            d.g.t0 = o.span.t0;
            d.g.t1 = std::max(o.span.t1, o.span.t0 + 15);
            d.g.now = d.g.t1;
            d.g.grab = minute_at(m.y) - o.span.t0;
            d.g.locked = !movable(o);
            d.g.col = o.col;
            d.g.title = o.title;
        } else if (m.x > q0.x + gw) {
            d.g.kind = kDraw;
            d.g.day0 = d.g.day = day_at(m);
            d.g.pressed = d.g.now = minute_at(m.y);
        }
    }
    if (ImGui::IsItemActive() && d.g.kind != kNone) {
        if (!d.g.moved && ImGui::IsMouseDragging(0, kDragPx)) d.g.moved = true;
        if (d.g.moved) {
            if (d.g.kind == kDraw) d.g.now = minute_at(m.y);
            else if (d.g.kind == kMove && !d.g.locked) {
                d.g.day = day_at(m);
                d.g.at = tl::moved_start(minute_at(m.y), d.g.grab, d.g.t1 - d.g.t0);
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            } else if (d.g.kind == kResize) {
                d.g.now = std::max(d.g.t0 + 15, (minute_at(m.y) + 7) / 15 * 15);
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            }
            // near an edge, the hours scroll under the pointer
            const float wy0 = ImGui::GetWindowPos().y, wy1 = wy0 + ImGui::GetWindowHeight();
            if (m.y < wy0 + 24.0f) ImGui::SetScrollY(ImGui::GetScrollY() - 10.0f);
            else if (m.y > wy1 - 24.0f) ImGui::SetScrollY(ImGui::GetScrollY() + 10.0f);
        }
    }
    if (ImGui::IsItemDeactivated() && d.g.kind != kNone) land(app, d, f);
    if (ImGui::IsItemHovered() && !ImGui::IsItemActive()) {
        if (const Hit* h = hit_at(hits, m)) {
            if (h->part == 1) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            else entry_tip(app, d, occ[h->occ]);
        }
    }
    // the block being drawn, moved, stretched, dropped, or waiting in the popover: a ghost, with its times
    auto ghost = [&](long long day, int a, int b, ImU32 col, const std::string& title, bool lifted) {
        if (day < first || day >= first + ndays) return;
        const int i = (int)(day - first);
        const ImVec2 b0(q0.x + gw + cw * i + 2.0f, q0.y + hh * a / 60.0f);
        const ImVec2 b1(q0.x + gw + cw * (i + 1) - 2.0f - room, std::max(b0.y + ImGui::GetFontSize() + 4.0f, q0.y + hh * b / 60.0f));
        if (lifted) hl->AddRectFilled(ImVec2(b0.x + 3, b0.y + 4), ImVec2(b1.x + 3, b1.y + 4), IM_COL32(0, 0, 0, 50), 4.0f);
        hl->AddRectFilled(b0, b1, alpha(col, lifted ? 0.95f : 0.35f), 4.0f);
        hl->AddRect(b0, b1, lifted ? txt : col, 4.0f, 0, 2.0f);
        hl->PushClipRect(b0, b1, true);
        const ImU32 ink = lifted ? ink_on(col) : txt;
        float y = b0.y + 2.0f;
        if (!title.empty()) hl->AddText(ImVec2(b0.x + 5.0f, y), ink, title.c_str()), y += ImGui::GetFontSize() + 1.0f;
        hl->AddText(nullptr, ImGui::GetFontSize() * 0.86f, ImVec2(b0.x + 5.0f, y), ink, when_of(a, b).c_str());
        hl->PopClipRect();
    };
    if (d.g.kind == kDraw && d.g.moved) {
        const auto [a, b] = tl::drawn_block(d.g.pressed, d.g.now);
        ghost(d.g.day0, a, b, acc, "", false);
    } else if (d.g.kind == kMove && d.g.moved && !d.g.locked && !d.g.whole) {
        ghost(d.g.day, d.g.at, d.g.at + (d.g.t1 - d.g.t0), d.g.col, d.g.title, true);
    } else if (d.g.kind == kResize && d.g.moved) {
        ghost(d.g.day0, d.g.t0, d.g.now, d.g.col, d.g.title, true);
    } else if (c.add.open && !c.add.all_day && !c.add.someday && c.add.t0 >= 0 && c.add.day >= 0) {
        ghost(c.add.day, c.add.t0, std::max(c.add.t1, c.add.t0 + 15), acc, "", false);
    }
    // a task from the Tasks pane, dropped on an hour: an hour of it, on the quarter hour
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload(kDeskTaskDrag, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                       ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) {
            const long long day = day_at(m);
            const int t0 = std::min(23 * 60, minute_at(m.y) / 15 * 15);
            const maiz::SceneNode* tn = app.scene.find(task_payload(pl));
            ghost(day, t0, t0 + 60, acc, tn ? title_of(*tn) : std::string(), false);
            if (pl->IsDelivery()) plan_task(app, d, f, task_payload(pl), day, t0);
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::EndChild();
}

/* ── SCHEDULE: what is coming, a row each ─────────────────────────────────── */
void DeskCal::schedule(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    const long long today = hormiga::today_days();
    if (ImGui::Button(ICON_FA_CHEVRON_UP "  Earlier")) c.anchor -= 30;
    ImGui::SameLine();
    ImGui::TextDisabled("From %s, %d days", tl::span_label({c.anchor, c.anchor}).c_str(), c.schedule_days);
    const long long from = c.anchor, to = from + c.schedule_days - 1;
    const auto& occ = CalUi::range(app, c, from, to);
    struct Row {
        long long day;
        int k;
    };
    std::vector<Row> rows;
    // a span of a week or less on each of its days; a longer one on its first day in view and each month's first
    for (std::size_t k = 0; k < occ.size(); ++k)
        for (long long day = std::max(occ[k].span.d0, from); day <= std::min(occ[k].span.d1, to); ++day)
            if (occ[k].span.days() <= 7 || day == std::max(occ[k].span.d0, from) || tl::ymd_of(day).d == 1)
                rows.push_back({day, (int)k});
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
        if (a.day != b.day) return a.day < b.day;
        return occ[a.k].span.t0 < occ[b.k].span.t0;
    });
    const auto ls = CalUi::layers(app, c);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float W = ImGui::GetContentRegionAvail().x;
    const float date_w = 120.0f, time_w = 150.0f, rh = ImGui::GetFontSize() * 2.0f;
    int last_month = -1;
    long long last_day = -1;
    for (const Row& r : rows) {
        const tl::Ymd y = tl::ymd_of(r.day);
        if (y.y * 12 + y.m != last_month) {
            last_month = y.y * 12 + y.m;
            ImGui::Spacing();
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
            ImGui::TextUnformatted((std::string(tl::month_name(y.m)) + " " + std::to_string(y.y)).c_str());
            ImGui::PopFont();
            ImGui::Separator();
        }
        const Occ& o = occ[r.k];
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::PushID((int)(r.day * 7919 + r.k));
        const bool hit = ImGui::InvisibleButton("##row", ImVec2(W, rh));
        const bool hov = ImGui::IsItemHovered();
        ImGui::PopID();
        if (hov) entry_tip(app, d, o);
        if (o.node->name == d.selected || hov)
            dl->AddRectFilled(p, ImVec2(p.x + W, p.y + rh),
                              ImGui::GetColorU32(o.node->name == d.selected ? ImGuiCol_Header : ImGuiCol_HeaderHovered), 4.0f);
        const float ty = p.y + (rh - ImGui::GetFontSize()) * 0.5f;
        if (r.day != last_day) { // the date, once per day
            last_day = r.day;
            const std::string num = std::to_string(y.d);
            const ImVec2 ns = ImGui::CalcTextSize(num.c_str());
            const ImVec2 nc(p.x + 16.0f, p.y + rh * 0.5f);
            if (r.day == today) today_disc(dl, nc, rh * 0.36f);
            dl->AddText(ImVec2(nc.x - ns.x * 0.5f, nc.y - ns.y * 0.5f),
                        r.day == today ? IM_COL32_WHITE : ImGui::GetColorU32(ImGuiCol_Text), num.c_str());
            const std::string wd = std::string(tl::month_short(y.m)) + ", " + tl::weekday_short(tl::weekday(r.day));
            dl->AddText(ImVec2(p.x + 36.0f, ty), ImGui::GetColorU32(r.day == today ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled),
                        wd.c_str());
        }
        std::string when;
        if (o.span.days() > 1) when = "Day " + std::to_string(r.day - o.span.d0 + 1) + " of " + std::to_string(o.span.days());
        else if (o.done && o.span.t0 >= 0) when = "Done " + tl::clock_label(o.span.t0, app.clock24);
        else if (o.span.t0 >= 0) when = tl::clock_label(o.span.t0, app.clock24) + " \xe2\x80\x93 " + tl::clock_label(o.span.t1, app.clock24);
        else when = "All day";
        dl->AddText(ImVec2(p.x + date_w, ty), ImGui::GetColorU32(ImGuiCol_TextDisabled), when.c_str());
        const float x = p.x + date_w + time_w;
        dl->AddCircleFilled(ImVec2(x + 6.0f, p.y + rh * 0.5f), 5.0f, alpha(o.col, o.done ? 0.45f : 1.0f));
        std::string t = o.title.empty() ? "(no title)" : o.title;
        if (o.task) t = std::string(o.done ? ICON_FA_SQUARE_CHECK "  " : ICON_FA_SQUARE "  ") + t;
        const ImU32 ink = ImGui::GetColorU32(o.done ? ImGuiCol_TextDisabled : ImGuiCol_Text);
        dl->PushClipRect(ImVec2(x, p.y), ImVec2(p.x + W, p.y + rh), true);
        dl->AddText(ImVec2(x + 18.0f, ty), ink, t.c_str());
        const float tw = ImGui::CalcTextSize(t.c_str()).x;
        if (o.done) dl->AddLine(ImVec2(x + 18.0f, ty + ImGui::GetFontSize() * 0.55f), ImVec2(x + 18.0f + tw, ty + ImGui::GetFontSize() * 0.55f), ink, 1.2f);
        CalUi::tag_pills(dl, ls, *o.node, x + 30.0f + tw, ty, p.x + W - 6.0f, 1.0f);
        dl->PopClipRect();
        if (hit) open(d, f, o.node->name);
    }
    if (rows.empty())
        maiz::dim_wrapped(("Nothing from " + tl::span_label({from, from}) + " for " + std::to_string(c.schedule_days) +
                           " days. Press C for a new event, or drag on the hours in Day or Week.")
                              .c_str());
    ImGui::Spacing();
    if (c.schedule_days < 730 && ImGui::Button(ICON_FA_PLUS "  Show more", ImVec2(-FLT_MIN, 0)))
        c.schedule_days = std::min(730, c.schedule_days + 120);
}
