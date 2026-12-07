/* phone/calapp_views.cpp — Hormiga Calendar's views (2026-12-04).
 *
 *   Month     the app opens here: the month you are in, every day a cell, a
 *             span a bar across the days it covers; a day tapped opens it
 *   Year      a LINEAR year: a row per month, a column per day of the month,
 *             spans as labelled bars along the rows, years following years.
 *             The author: "sometimes you want to really stretch out and see a
 *             schedule across multiple years ... a student [could] see their
 *             terms, or their long term plans"
 *   Day, 3 days, Week   hours down the screen, whole-day spans above them
 *   Schedule  what is coming, day by day
 *
 * The layout arithmetic is domain/timeline.hpp's; this file draws it. A
 * horizontal swipe steps any of them (CalUi::swipe_step). */
#include "phone/calapp.hpp"

#include "domain/date_query.hpp"

#include <cfloat>
#include <cmath>
#include <map>
#include <tuple>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
using hormiga::phone::cal::Occ;
namespace tl = hormiga::timeline;

namespace {

/* A tap, not the end of a swipe or a scroll. */
bool tapped_still(float dp) { return ImGui::GetIO().MouseDragMaxDistanceSqr[0] < (12.0f * dp) * (12.0f * dp); }

ImU32 alpha(ImU32 c, float a) { return (c & 0x00FFFFFFu) | ((ImU32)(std::clamp(a, 0.0f, 1.0f) * 255.0f) << 24); }

/* White or near-black, whichever reads on this colour. */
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

/* A circle behind today's number, in the accent. */
void today_disc(ImDrawList* dl, ImVec2 c, float r) {
    dl->AddCircleFilled(c, r, ImGui::GetColorU32(ImGuiCol_CheckMark));
}

} // namespace

/* ── A BAR ─────────────────────────────────────────────────────────────────
 * A span of whole days is a filled bar; an entry with a time of day is a dot
 * and its title (the convention every phone calendar keeps, and it tells the
 * two apart at a glance). A task carries its box; a finished one is faded and
 * struck through. */
void CalUi::bar(ImDrawList* dl, ImVec2 p0, ImVec2 p1, const Occ& o, float dp, bool cut_l, bool cut_r) {
    const float h = p1.y - p0.y;
    const bool filled = tl::spans_days(o.span) && !o.done;
    const float fade = o.done ? 0.45f : 1.0f;
    std::string text = o.title;
    if (o.task) text = std::string(o.done ? ICON_FA_SQUARE_CHECK " " : ICON_FA_SQUARE " ") + text;
    dl->PushClipRect(p0, p1, true);
    ImU32 ink;
    float tx = p0.x + 3.0f * dp;
    if (filled) {
        const float r = 3.0f * dp;
        ImDrawFlags fl = 0;
        if (cut_l && cut_r) fl = ImDrawFlags_RoundCornersNone;
        else if (cut_l) fl = ImDrawFlags_RoundCornersRight;
        else if (cut_r) fl = ImDrawFlags_RoundCornersLeft;
        dl->AddRectFilled(p0, p1, alpha(o.col, fade), r, fl);
        ink = ink_on(o.col);
    } else {
        const float rr = std::min(h * 0.22f, 3.5f * dp);
        dl->AddCircleFilled(ImVec2(p0.x + rr + 2.0f * dp, (p0.y + p1.y) * 0.5f), rr, alpha(o.col, fade));
        tx = p0.x + rr * 2 + 5.0f * dp;
        ink = ImGui::GetColorU32(o.done ? ImGuiCol_TextDisabled : ImGuiCol_Text);
    }
    const float fs = std::min(ImGui::GetFontSize(), h - 1.0f);
    const ImVec2 at(tx, p0.y + (h - fs) * 0.5f);
    dl->AddText(nullptr, fs, at, ink, text.c_str());
    if (o.done) {
        const float w = ImGui::GetFont()->CalcTextSizeA(fs, FLT_MAX, 0.0f, text.c_str()).x;
        dl->AddLine(ImVec2(at.x, at.y + fs * 0.55f), ImVec2(at.x + w, at.y + fs * 0.55f), ink, 1.2f * dp);
    }
    dl->PopClipRect();
}

/* ── MONTH: months stacked down the screen, scrolled continuously ────────────
 * (round two: "i would like to be able to scroll in the month view"). Each
 * month its name, then its weeks; a day outside the month is left blank, so no
 * week is drawn twice. The weekdays stay put above. The top bar names the month
 * at the top of the list (the anchor follows the scroll); a new anchor (today,
 * Find a month, a view switched to) scrolls the list to its month. Months reach
 * five years each way and grow when the scroll nears an end and no finger is on
 * it (the touch gate follows a finger from where it began, so the list must not
 * shift under one). Only the months on screen are drawn. */
void CalUi::month(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    (void)f;
    const float dp = ph.dp;
    const long long today = hormiga::today_days();
    const tl::Ymd t = tl::ymd_of(today);

    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float W = avail.x, H = avail.y;
    const float hh = ImGui::GetFontSize() * 1.7f; // the weekdays' row
    const float head = ImGui::GetFontSize() * 2.2f;
    const float cw = W / 7.0f, row = std::max(64.0f * dp, (H - hh - head) / 5.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 dim = ImGui::GetColorU32(ImGuiCol_TextDisabled), txt = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 acc = ImGui::GetColorU32(ImGuiCol_CheckMark);

    for (int i = 0; i < 7; ++i) {
        const char* wd = tl::weekday_short(c.week_start + i);
        const ImVec2 s = ImGui::CalcTextSize(wd);
        dl->AddText(ImVec2(p0.x + cw * (i + 0.5f) - s.x * 0.5f, p0.y + (hh - s.y) * 0.5f), dim, wd);
    }
    dl->AddLine(ImVec2(p0.x, p0.y + hh - 1.0f), ImVec2(p0.x + W, p0.y + hh - 1.0f), grid);

    // the run of months, and where the list should be
    const tl::Ymd a = tl::ymd_of(c.anchor);
    /* A month's height follows the screen's, so when the screen changes (the
     * first frames, a rotation, the keyboard) the same offset is another month:
     * the list goes back to the anchor's. */
    const bool moved = c.anchor != c.month_seen || c.month_count == 0 || c.month_row != row;
    c.month_row = row;
    if (moved) {
        const int at = tl::month_index(a.y, a.m);
        if (c.month_count == 0 || at < c.month_from + 2 || at > c.month_from + c.month_count - 3)
            c.month_from = at - 60, c.month_count = 121;
    }
    auto tops = tl::month_tops(c.month_from, c.month_count, c.week_start, head, row);
    if (moved) {
        c.month_shift = tops[tl::month_index(a.y, a.m) - c.month_from];
        c.month_seen = c.anchor;
    }
    /* A scroll asked for is asked again until it lands: a window clamps its
     * scroll to what it held last frame, so the first frame of a new list, or
     * one just grown, would stop short. Until it lands, the list neither
     * reports a month nor grows. */
    const bool settling = c.month_shift >= 0.0f;
    if (settling) ImGui::SetNextWindowScroll(ImVec2(0.0f, c.month_shift));
    ImGui::SetNextWindowContentSize(ImVec2(W, tops.back()));
    ImGui::SetCursorScreenPos(ImVec2(p0.x, p0.y + hh));
    ImGui::BeginChild("##months", ImVec2(W, H - hh), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);
    const float sy = ImGui::GetScrollY(), view_h = ImGui::GetWindowHeight();
    if (settling && (std::fabs(sy - c.month_shift) < 1.0f || sy >= ImGui::GetScrollMaxY())) c.month_shift = -1.0f;
    const ImVec2 q0 = ImGui::GetCursorScreenPos(); // the list's top, scrolled
    ImDrawList* ml = ImGui::GetWindowDrawList();

    // the months on screen, and what is on them
    const int k0 = tl::month_at(tops, sy), k1 = tl::month_at(tops, sy + view_h);
    const tl::Ymd f0 = tl::month_of_index(c.month_from + k0), f1 = tl::month_of_index(c.month_from + k1);
    const long long d0 = tl::month_first_cell(f0.y, f0.m, c.week_start);
    const long long d1 = tl::month_first_cell(f1.y, f1.m, c.week_start) + 7LL * tl::month_rows(f1.y, f1.m, c.week_start) - 1;
    const auto& occ = range(app, c, d0, d1);
    const auto spans = spans_of(occ);
    const float num_h = ImGui::GetFontSize() * 1.45f;
    const float lane_h = std::max(ImGui::GetFontSize() * 0.95f, 14.0f * dp), gap = 2.0f * dp;
    const int lanes_fit = std::max(1, (int)std::floor((row - num_h - gap) / (lane_h + gap)));

    for (int k = k0; k <= k1; ++k) {
        const tl::Ymd m = tl::month_of_index(c.month_from + k);
        const long long m0 = hormiga::days_from_civil(m.y, m.m, 1), m1 = m0 + tl::days_in_month(m.y, m.m) - 1;
        const long long first = tl::month_first_cell(m.y, m.m, c.week_start);
        const int rows = tl::month_rows(m.y, m.m, c.week_start);
        const float top = q0.y + tops[k];
        // the month's name, over the column its first day is in
        {
            const std::string name = std::string(tl::month_name(m.m)) + (m.y != t.y ? " " + std::to_string(m.y) : "");
            const int col0 = (int)(m0 - first);
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.15f);
            const float x =
                std::min(p0.x + cw * col0 + 6.0f * dp, p0.x + W - ImGui::CalcTextSize(name.c_str()).x - 6.0f * dp);
            ml->AddText(ImVec2(x, top + (head - ImGui::GetFontSize()) * 0.6f), m.y == t.y && m.m == t.m ? acc : txt,
                        name.c_str());
            ImGui::PopFont();
        }
        for (int r = 0; r < rows; ++r) {
            const float y0 = top + head + row * r;
            const long long w0 = first + 7LL * r;
            const int in0 = (int)std::max(0LL, m0 - w0), in1 = (int)std::min(6LL, m1 - w0); // its columns in the month
            ml->AddLine(ImVec2(p0.x + cw * in0, y0), ImVec2(p0.x + cw * (in1 + 1), y0), grid);
            for (int i = in0; i <= in1; ++i) {
                const long long day = w0 + i;
                const float x0 = p0.x + cw * i;
                if (i > in0) ml->AddLine(ImVec2(x0, y0), ImVec2(x0, y0 + row), alpha(grid, 0.5f));
                const std::string n = std::to_string(tl::ymd_of(day).d);
                const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
                const ImVec2 nc(x0 + cw * 0.5f, y0 + num_h * 0.5f + 1.0f * dp);
                if (day == today) today_disc(ml, nc, num_h * 0.42f);
                ml->AddText(ImVec2(nc.x - ns.x * 0.5f, nc.y - ns.y * 0.5f),
                            day == today ? IM_COL32(255, 255, 255, 255) : txt, n.c_str());
                ImGui::SetCursorScreenPos(ImVec2(x0, y0));
                ImGui::PushID((int)(day & 0x7fffffff));
                if (ImGui::InvisibleButton("##day", ImVec2(cw, row)) && tapped_still(dp)) go(c, View::Day, day);
                ImGui::PopID();
            }
            // what is on them, in lanes, cut to the month's own days; "+N" where more
            const auto segs = tl::run_segments(spans, w0, 7);
            int deepest = -1;
            for (const auto& g : segs) deepest = std::max(deepest, g.lane);
            const int vis = deepest >= lanes_fit ? lanes_fit - 1 : lanes_fit;
            for (const auto& g : segs) {
                if (g.lane >= vis) continue;
                const int c0 = std::max(g.c0, in0), c1 = std::min(g.c1, in1);
                if (c0 > c1) continue;
                const float by = y0 + num_h + gap + g.lane * (lane_h + gap);
                bar(ml, ImVec2(p0.x + cw * c0 + 2.0f * dp, by), ImVec2(p0.x + cw * (c1 + 1) - 2.0f * dp, by + lane_h),
                    occ[g.span], dp, g.cut_before || c0 > g.c0, g.cut_after || c1 < g.c1);
            }
            if (deepest >= lanes_fit) {
                const auto more = tl::hidden_per_column(segs, 7, vis);
                for (int i = in0; i <= in1; ++i)
                    if (more[i])
                        ml->AddText(ImVec2(p0.x + cw * i + 4.0f * dp, y0 + num_h + gap + vis * (lane_h + gap)), dim,
                                    ("+" + std::to_string(more[i])).c_str());
            }
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(q0.x, q0.y + tops.back() - 1.0f));
    ImGui::Dummy(ImVec2(W, 1.0f));

    // the top bar names the month at the top of the list
    if (!settling) {
        const tl::Ymd top_m = tl::month_of_index(c.month_from + tl::month_at(tops, sy + head));
        if (top_m.y != a.y || top_m.m != a.m) {
            c.anchor = top_m.y == t.y && top_m.m == t.m ? today : hormiga::days_from_civil(top_m.y, top_m.m, 1);
            c.month_seen = c.anchor;
        }
    }
    // more months, when the scroll nears an end and nothing is holding it
    const bool held = settling || ImGui::IsMouseDown(0) || maiz::default_touch_gate().scrolling;
    if (!held && sy < view_h * 2.0f) {
        c.month_from -= 60;
        c.month_count += 60;
        tops = tl::month_tops(c.month_from, c.month_count, c.week_start, head, row);
        c.month_shift = sy + tops[60];
    } else if (!held && sy + view_h * 3.0f > tops.back()) {
        c.month_count += 60;
    }
    ImGui::EndChild();
}

/* ── YEAR: the linear calendar, years down the screen ───────────────────── */
void CalUi::year(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const float dp = ph.dp;
    const long long today = hormiga::today_days();
    const tl::Ymd a = tl::ymd_of(c.anchor);
    if (!c.year_from) c.year_from = a.y, c.year_to = a.y + 2;
    // a run of at most twelve years: past that a row is a few dots a day
    ImGui::BeginDisabled(c.year_to - c.year_from >= 11);
    if (ImGui::Button(ICON_FA_CHEVRON_UP "  Earlier years")) c.year_from -= 1;
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("%d \xe2\x80\x93 %d", c.year_from, c.year_to);

    const auto& occ = range(app, c, hormiga::days_from_civil(c.year_from, 1, 1), hormiga::days_from_civil(c.year_to, 12, 31));
    // the spans of days are drawn as bars; single days as how busy each day is
    std::vector<tl::Span> spans;
    std::vector<int> span_occ;
    std::map<long long, int> busy;
    for (std::size_t i = 0; i < occ.size(); ++i) {
        if (occ[i].span.days() >= 2) {
            spans.push_back(occ[i].span);
            span_occ.push_back((int)i);
        } else {
            ++busy[occ[i].span.d0];
        }
    }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float W = ImGui::GetContentRegionAvail().x;
    const float lw = ImGui::CalcTextSize("Mmm").x + 8.0f * dp, cw = (W - lw) / 31.0f;
    const float strip = std::max(10.0f * dp, cw * 0.9f);
    const float small = ImGui::GetFontSize() * 0.78f, lane_h = small + 4.0f * dp;
    const ImU32 txt = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 cell = ImGui::GetColorU32(ImGuiCol_FrameBg), acc = ImGui::GetColorU32(ImGuiCol_CheckMark);

    for (int y = c.year_from; y <= c.year_to; ++y) {
        ImGui::Spacing();
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.4f);
        ImGui::TextUnformatted(std::to_string(y).c_str());
        ImGui::PopFont();
        for (int m = 1; m <= 12; ++m) {
            const long long d0 = hormiga::days_from_civil(y, m, 1);
            const int n = tl::days_in_month(y, m);
            const auto segs = tl::run_segments(spans, d0, n);
            int lanes = 0;
            for (const auto& g : segs) lanes = std::max(lanes, g.lane + 1);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const float row_h = strip + 3.0f * dp + lanes * (lane_h + 2.0f * dp) + 3.0f * dp;
            // the month's name: a door to the month
            ImGui::PushID(y * 100 + m);
            if (ImGui::InvisibleButton("##m", ImVec2(lw, row_h)) && tapped_still(dp)) go(c, View::Month, d0);
            dl->AddText(ImVec2(p.x, p.y + (strip - ImGui::GetFontSize()) * 0.5f),
                        y == tl::ymd_of(today).y && m == tl::ymd_of(today).m ? acc : txt, tl::month_short(m));
            // the days: weekends a shade apart, today ringed, a busy day darker
            for (int i = 0; i < n; ++i) {
                const long long day = d0 + i;
                const ImVec2 q0(p.x + lw + cw * i + 0.5f * dp, p.y), q1(p.x + lw + cw * (i + 1) - 0.5f * dp, p.y + strip);
                const int wd = tl::weekday(day);
                dl->AddRectFilled(q0, q1, alpha(cell, wd == 0 || wd == 6 ? 0.55f : 1.0f), 1.5f * dp);
                if (const auto it = busy.find(day); it != busy.end())
                    dl->AddRectFilled(q0, q1, alpha(acc, std::min(0.25f + 0.2f * (float)it->second, 0.9f)), 1.5f * dp);
                if (day == today) dl->AddRect(q0, q1, txt, 1.5f * dp, 0, 1.5f * dp);
            }
            ImGui::SetCursorScreenPos(ImVec2(p.x + lw, p.y));
            if (ImGui::InvisibleButton("##days", ImVec2(cw * n, strip)) && tapped_still(dp)) {
                const int i = (int)((ImGui::GetIO().MousePos.x - p.x - lw) / cw);
                go(c, View::Day, d0 + std::clamp(i, 0, n - 1));
            }
            // the spans, labelled where they begin (or where the row does)
            for (const auto& g : segs) {
                const Occ& o = occ[span_occ[g.span]];
                const float by = p.y + strip + 3.0f * dp + g.lane * (lane_h + 2.0f * dp);
                const ImVec2 b0(p.x + lw + cw * g.c0, by), b1(p.x + lw + cw * (g.c1 + 1), by + lane_h);
                ImGui::SetCursorScreenPos(b0);
                ImGui::PushID(span_occ[g.span]);
                if (ImGui::InvisibleButton("##span", ImVec2(std::max(1.0f, b1.x - b0.x), lane_h)) && tapped_still(dp))
                    f.stack->push("detail:" + o.node->name);
                ImGui::PopID();
                const ImDrawFlags fl = g.cut_before && g.cut_after ? ImDrawFlags_RoundCornersNone
                                       : g.cut_before              ? ImDrawFlags_RoundCornersRight
                                       : g.cut_after               ? ImDrawFlags_RoundCornersLeft
                                                                   : 0;
                dl->AddRectFilled(b0, b1, alpha(o.col, o.done ? 0.45f : 0.9f), 3.0f * dp, fl);
                dl->PushClipRect(b0, b1, true);
                const std::string label = g.cut_before ? o.title + "  (cont.)" : o.title;
                dl->AddText(nullptr, small, ImVec2(b0.x + 3.0f * dp, by + 2.0f * dp), ink_on(o.col), label.c_str());
                dl->PopClipRect();
            }
            ImGui::PopID();
            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + row_h));
            ImGui::Dummy(ImVec2(W, 0.0f));
        }
    }
    ImGui::Spacing();
    ImGui::BeginDisabled(c.year_to - c.year_from >= 11);
    if (ImGui::Button(ICON_FA_PLUS "  More years", ImVec2(-FLT_MIN, 0))) c.year_to += 1;
    ImGui::EndDisabled();
    maiz::dim_wrapped("A span of days (a trip, a term, a plan) is a bar along the rows it crosses. Give an entry a "
                      "last day on its page to make it one.");
}

/* ── DAY, 3 DAYS, WEEK: hours down the screen ─────────────────────────────── */
void CalUi::hours(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, int ndays) {
    const float dp = ph.dp;
    const long long today = hormiga::today_days();
    const long long first = tl::view_first(c.view, c.anchor, c.week_start);
    /* 3 DAYS AND WEEK: a row to step them (round three: "there should be some
     * buttons at the top to still let us navigate through the weeks and such").
     * The swipe still steps them; a button says that it can be done, and is there
     * when a thumb is busy. Day keeps its head alone, as the author liked it. */
    if (ndays > 1) {
        const float bw = 52.0f * dp, row_y = ImGui::GetCursorScreenPos().y + 2.0f * dp;
        const float x0 = ImGui::GetCursorScreenPos().x + 6.0f * dp, x1 = x0 + ImGui::GetContentRegionAvail().x - 12.0f * dp;
        const tl::Ymd a = tl::ymd_of(first), b = tl::ymd_of(first + ndays - 1);
        std::string label = std::string(tl::month_short(a.m)) + " " + std::to_string(a.d) + " \xe2\x80\x93 " +
                            (a.m == b.m ? std::string() : std::string(tl::month_short(b.m)) + " ") + std::to_string(b.d);
        if (b.y != tl::ymd_of(today).y || a.y != b.y) label += ", " + std::to_string(b.y);
        ImGui::SetCursorScreenPos(ImVec2(x0, row_y));
        int step = 0;
        if (ImGui::Button(ICON_FA_CHEVRON_LEFT "##hprev", ImVec2(bw, 0))) step = -1;
        const bool has_today = first <= today && today < first + ndays;
        const char* back = c.view == View::Week ? "This week" : "Today";
        const float lw = ImGui::CalcTextSize(label.c_str()).x;
        const float bk = has_today ? 0.0f : ImGui::CalcTextSize(back).x + ImGui::GetStyle().FramePadding.x * 2;
        ImGui::SameLine((x0 + x1) * 0.5f - (lw + (bk ? bk + ImGui::GetStyle().ItemSpacing.x : 0.0f)) * 0.5f -
                        ImGui::GetWindowPos().x);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label.c_str());
        if (!has_today) {
            ImGui::SameLine();
            if (ImGui::SmallButton(back)) c.anchor = today, c.hours_scrolled = false;
        }
        ImGui::SameLine(x1 - bw - ImGui::GetWindowPos().x);
        if (ImGui::Button(ICON_FA_CHEVRON_RIGHT "##hnext", ImVec2(bw, 0))) step = 1;
        if (step) {
            c.anchor = tl::view_step(c.view, c.anchor, step);
            c.hours_scrolled = true; // keep the hour the person was looking at
        }
        ImGui::SetCursorScreenPos(ImVec2(x0 - 6.0f * dp, row_y + ImGui::GetFrameHeight() + 2.0f * dp));
    }
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float W = avail.x;
    const float gw = ImGui::CalcTextSize("12 AM").x + 10.0f * dp, cw = (W - gw) / (float)ndays;
    /* DAY: room on the right of every hour (round three: "always a little bit of
     * space to the right of events in the day view, mostly for overlapping
     * events ... so we can put new things in"). A tap there is empty time. Three
     * days and Week keep their columns full: the author liked them as they are. */
    const float gutter = ndays == 1 ? 36.0f * dp : 0.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_Border), dim = ImGui::GetColorU32(ImGuiCol_TextDisabled),
                txt = ImGui::GetColorU32(ImGuiCol_Text);

    const auto& occ = range(app, c, first, first + ndays - 1);
    std::vector<tl::Span> whole;
    std::vector<int> whole_occ;
    for (std::size_t i = 0; i < occ.size(); ++i)
        if (tl::spans_days(occ[i].span)) whole.push_back(occ[i].span), whole_occ.push_back((int)i);

    // the days' heads: weekday and number; a tap opens that day
    const float head_h = ImGui::GetFontSize() * 2.7f;
    for (int i = 0; i < ndays; ++i) {
        const long long day = first + i;
        const float x0 = p0.x + gw + cw * i;
        const char* wd = tl::weekday_short(tl::weekday(day));
        const ImVec2 ws = ImGui::CalcTextSize(wd);
        dl->AddText(ImVec2(x0 + cw * 0.5f - ws.x * 0.5f, p0.y + 2.0f * dp), day == today ? ImGui::GetColorU32(ImGuiCol_CheckMark) : dim, wd);
        const std::string n = std::to_string(tl::ymd_of(day).d);
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.25f);
        const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
        const ImVec2 nc(x0 + cw * 0.5f, p0.y + ws.y + 4.0f * dp + ns.y * 0.5f);
        if (day == today) today_disc(dl, nc, ns.y * 0.62f);
        dl->AddText(ImVec2(nc.x - ns.x * 0.5f, nc.y - ns.y * 0.5f), day == today ? IM_COL32(255, 255, 255, 255) : txt,
                    n.c_str());
        ImGui::PopFont();
        if (ndays > 1) {
            ImGui::SetCursorScreenPos(ImVec2(x0, p0.y));
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##head", ImVec2(cw, head_h)) && tapped_still(dp)) go(c, View::Day, day);
            ImGui::PopID();
        }
    }
    // the whole-day spans, above the hours (three lanes, then "+N")
    const auto segs = tl::run_segments(whole, first, ndays);
    int deepest = -1;
    for (const auto& g : segs) deepest = std::max(deepest, g.lane);
    const int fit = c.strip_all ? std::max(3, deepest + 1) : 3, vis = deepest >= fit ? fit - 1 : fit;
    const int used = std::min(deepest + 1, fit);
    const float lane_h = std::max(ImGui::GetFontSize() * 1.1f, 18.0f * dp), gap = 2.0f * dp;
    const float strip_y = p0.y + head_h;
    for (const auto& g : segs) {
        if (g.lane >= vis) continue;
        const float by = strip_y + g.lane * (lane_h + gap);
        const ImVec2 b0(p0.x + gw + cw * g.c0 + 1.0f * dp, by), b1(p0.x + gw + cw * (g.c1 + 1) - 1.0f * dp, by + lane_h);
        ImGui::SetCursorScreenPos(b0);
        ImGui::PushID(whole_occ[g.span] + 100000);
        if (ImGui::InvisibleButton("##whole", ImVec2(b1.x - b0.x, lane_h)) && tapped_still(dp))
            f.stack->push("detail:" + occ[whole_occ[g.span]].node->name);
        ImGui::PopID();
        bar(dl, b0, b1, occ[whole_occ[g.span]], dp, g.cut_before, g.cut_after);
    }
    if (deepest >= fit) {
        const auto more = tl::hidden_per_column(segs, ndays, vis);
        for (int i = 0; i < ndays; ++i)
            if (more[i]) {
                // "+N" opens the strip to every lane: the hidden spans are a tap away
                const ImVec2 m0(p0.x + gw + cw * i, strip_y + vis * (lane_h + gap));
                ImGui::SetCursorScreenPos(m0);
                ImGui::PushID(200000 + i);
                if (ImGui::InvisibleButton("##more", ImVec2(cw, lane_h)) && tapped_still(dp)) c.strip_all = true;
                ImGui::PopID();
                dl->AddText(ImVec2(m0.x + 3.0f * dp, m0.y), dim, ("+" + std::to_string(more[i])).c_str());
            }
    }
    const float strip_h = used > 0 ? used * (lane_h + gap) + 2.0f * dp : 0.0f;
    const float top = strip_y + strip_h;
    dl->AddLine(ImVec2(p0.x, top), ImVec2(p0.x + W, top), grid);

    // the hours, in a scroll of their own, opening on the working day (or now)
    ImGui::SetCursorScreenPos(ImVec2(p0.x, top + 1.0f));
    const float body_h = p0.y + avail.y - top - 1.0f;
    const float hh = 52.0f * dp;
    /* A press held still ARMS drawing: the hours stop scrolling for that finger,
     * so the touch gate, finding nothing to scroll, hands its movement to ImGui
     * as a drag (voidmaiz/mobile.hpp). A quick press-and-move still scrolls. */
    ImGui::BeginChild("##hours", ImVec2(W, body_h), ImGuiChildFlags_None,
                      c.draw_armed || c.draw_state == 2 || c.move.state >= 2 ? ImGuiWindowFlags_NoScrollWithMouse : 0);
    pin_sideways(); // its full width is laid out under its own scrollbar: never a sideways scroll
    if (!c.hours_scrolled) {
        c.hours_scrolled = true;
        const std::string now = hormiga::local_stamp();
        const int h = first <= today && today < first + ndays ? std::max(0, std::atoi(now.c_str() + 11) - 1) : 7;
        ImGui::SetScrollY(hh * (float)h);
    }
    ImDrawList* hl = ImGui::GetWindowDrawList();
    const ImVec2 q0 = ImGui::GetCursorScreenPos();
    for (int h = 0; h < 24; ++h) {
        const float y = q0.y + hh * h;
        hl->AddLine(ImVec2(q0.x + gw - 4.0f * dp, y), ImVec2(q0.x + W, y), alpha(grid, 0.6f));
        if (h) {
            const std::string l = tl::clock_label(h * 60, app.clock24);
            const ImVec2 ls = ImGui::CalcTextSize(l.c_str());
            hl->AddText(ImVec2(q0.x + gw - 8.0f * dp - ls.x, y - ls.y * 0.5f), dim, l.c_str());
        }
    }
    for (int i = 1; i < ndays; ++i)
        hl->AddLine(ImVec2(q0.x + gw + cw * i, q0.y), ImVec2(q0.x + gw + cw * i, q0.y + hh * 24), alpha(grid, 0.5f));
    std::vector<std::pair<ImVec2, ImVec2>> block_rects;
    const ImVec2 mp = ImGui::GetIO().MousePos;
    auto minute_at = [&](float y) { return std::clamp((int)((y - q0.y) / hh * 60.0f), 0, 24 * 60 - 1); };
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
            const float colw = (cw - 3.0f * dp - gutter) / (float)cols[j].cols;
            const ImVec2 b0(q0.x + gw + cw * i + 1.0f * dp + colw * cols[j].col, q0.y + hh * blocks[j].first / 60.0f + 1.0f);
            const ImVec2 b1(b0.x + colw - 1.5f * dp,
                            std::max(b0.y + ImGui::GetFontSize() + 4.0f * dp, q0.y + hh * blocks[j].second / 60.0f - 1.0f));
            ImGui::SetCursorScreenPos(b0);
            ImGui::PushID(mine[j]);
            const bool hit = ImGui::InvisibleButton("##block", ImVec2(b1.x - b0.x, b1.y - b0.y));
            /* A press on a block may become a move: held still, it lifts (below).
             * Only what a person made and can still move: not a ticked task (it
             * sits where it was done), not an incident (a database's own kind). */
            const bool movable = !o.done && !o.incident && (o.node->glyph == "event" || o.node->glyph == "task");
            if (ImGui::IsItemActivated() && movable) {
                c.move = Moving{};
                c.move.state = 1;
                c.move.name = o.node->name;
                c.move.shown_day = c.move.day = day;
                c.move.t0 = c.move.at = blocks[j].first;
                c.move.t1 = blocks[j].second;
                c.move.grab = minute_at(mp.y) - blocks[j].first;
                c.move.col = o.col;
                c.move.title = o.title;
            }
            if (hit && tapped_still(dp) && c.move.state < 2) f.stack->push("detail:" + o.node->name);
            ImGui::PopID();
            block_rects.push_back({b0, b1});
            const bool lifted = c.move.state >= 2 && c.move.name == o.node->name && c.move.shown_day == day;
            hl->AddRectFilled(b0, b1, alpha(o.col, lifted ? 0.22f : o.done ? 0.4f : 0.92f), 4.0f * dp);
            hl->PushClipRect(b0, b1, true);
            const ImU32 ink = ink_on(o.col);
            std::string t = o.title;
            if (o.task) t = std::string(o.done ? ICON_FA_SQUARE_CHECK " " : ICON_FA_SQUARE " ") + t;
            hl->AddText(ImVec2(b0.x + 4.0f * dp, b0.y + 2.0f * dp), ink, t.c_str());
            if (b1.y - b0.y > ImGui::GetFontSize() * 2.2f) {
                const std::string when = o.done ? "done " + tl::clock_label(o.span.t0, app.clock24)
                                                : tl::clock_label(o.span.t0, app.clock24) + " \xe2\x80\x93 " +
                                                      tl::clock_label(o.span.t1, app.clock24);
                hl->AddText(nullptr, ImGui::GetFontSize() * 0.85f,
                            ImVec2(b0.x + 4.0f * dp, b0.y + 4.0f * dp + ImGui::GetFontSize()), alpha(ink, 0.85f),
                            when.c_str());
            }
            hl->PopClipRect();
        }
        // now: a line across today
        if (day == today) {
            const std::string now = hormiga::local_stamp();
            const int mins = std::atoi(now.c_str() + 11) * 60 + std::atoi(now.c_str() + 14);
            const float y = q0.y + hh * mins / 60.0f;
            hl->AddLine(ImVec2(q0.x + gw + cw * i, y), ImVec2(q0.x + gw + cw * (i + 1), y), IM_COL32(220, 60, 50, 255),
                        2.0f * dp);
            hl->AddCircleFilled(ImVec2(q0.x + gw + cw * i, y), 4.0f * dp, IM_COL32(220, 60, 50, 255));
        }
    }
    /* DRAWING ON THE HOURS (round two). A tap on empty time: a one-hour block
     * on its half hour. A press held still (about a third of a second: a ghost
     * block says it took) and then dragged up or down: a block in quarter hours
     * from the slot pressed to the finger. A quick swipe scrolls the hours;
     * sideways is the view's swipe. Either way the quick sheet opens on the
     * block; nothing is written until Save. */
    ImGui::SetCursorScreenPos(q0);
    ImGui::Dummy(ImVec2(W, hh * 24));
    /* MOVING A BLOCK (round three). Pressed and held still for a moment, the
     * block LIFTS: the hours stop scrolling under that finger (as for drawing),
     * the block dims where it was and follows the finger as a ghost, by the
     * point it was picked up, in quarter hours, across days too. Let go, and it
     * lands: one batch (domain/timeline.hpp, move_commands), undone in one. A
     * press that moves before it lifts was a scroll or a swipe, and stays one. */
    if (c.move.state) {
        if (ImGui::IsMouseDown(0)) {
            const ImVec2 d = ImGui::GetMouseDragDelta(0, 0.0f);
            if (c.move.state == 1) {
                if (std::fabs(d.x) > 8.0f * dp || std::fabs(d.y) > 8.0f * dp) c.move.state = 0;
                else if (ImGui::GetIO().MouseDownDuration[0] >= 0.35f) c.move.state = 2;
            }
            if (c.move.state >= 2) {
                c.swiping = false; // sideways is to another day now, not the next week
                c.move.day = first + std::clamp((int)((mp.x - q0.x - gw) / cw), 0, ndays - 1);
                c.move.at = tl::moved_start(minute_at(mp.y), c.move.grab, c.move.t1 - c.move.t0);
                if (c.move.day != c.move.shown_day || c.move.at != c.move.t0) c.move.state = 3;
                const float wy0 = ImGui::GetWindowPos().y, wy1 = wy0 + ImGui::GetWindowHeight();
                if (mp.y < wy0 + 30.0f * dp) ImGui::SetScrollY(ImGui::GetScrollY() - 8.0f * dp);
                else if (mp.y > wy1 - 30.0f * dp) ImGui::SetScrollY(ImGui::GetScrollY() + 8.0f * dp);
            }
        } else {
            const maiz::SceneNode* n = c.move.state == 3 ? app.scene.find(c.move.name) : nullptr;
            if (n) {
                using hormiga::temper::field_value;
                const tl::MoveFields was{field_value(*n, "date"), field_value(*n, "end_date"),
                                         field_value(*n, "start_time"), field_value(*n, "end_time")};
                const auto cmds = tl::move_commands(n->name, was, c.move.day - c.move.shown_day, c.move.at);
                if (!cmds.empty()) {
                    f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
                    const tl::Ymd y = tl::ymd_of(c.move.day);
                    std::string said = "Moved to " + std::string(tl::weekday_short(tl::weekday(c.move.day))) + " " +
                                       std::to_string(y.d) + " " + tl::month_short(y.m) + ", " +
                                       tl::clock_label(c.move.at, app.clock24);
                    if (!field_value(*n, "rrule").empty() && c.move.day != c.move.shown_day)
                        said += " (every repeat moves with it)";
                    maiz::show_snackbar(ph.snack, said, "UNDO");
                }
            }
            c.move = Moving{};
        }
    }
    auto on_block = [&](ImVec2 m) {
        for (const auto& [b0, b1] : block_rects)
            if (m.x >= b0.x && m.x < b1.x && m.y >= b0.y && m.y < b1.y) return true;
        return false;
    };
    if (ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered() && !c.add.open && mp.x > q0.x + gw && mp.y >= q0.y &&
        mp.y < q0.y + hh * 24 && !on_block(mp)) {
        c.draw_state = 1;
        c.draw_armed = false;
        c.draw_day = first + std::clamp((int)((mp.x - q0.x - gw) / cw), 0, ndays - 1);
        c.draw_pressed = c.draw_now = minute_at(mp.y);
    }
    if (c.draw_state) {
        if (ImGui::IsMouseDown(0)) {
            const ImVec2 d = ImGui::GetMouseDragDelta(0, 0.0f);
            if (c.draw_state == 1 && (std::fabs(d.x) > 8.0f * dp || std::fabs(d.y) > 8.0f * dp))
                c.draw_state = std::fabs(d.y) >= std::fabs(d.x) ? 2 : 0; // sideways: the swipe's
            else if (c.draw_state == 1 && ImGui::GetIO().MouseDownDuration[0] >= 0.3f)
                c.draw_armed = true;
            if (c.draw_state == 2) {
                c.draw_now = minute_at(mp.y);
                c.swiping = false;
                // near an edge, the hours scroll under the finger
                const float wy0 = ImGui::GetWindowPos().y, wy1 = wy0 + ImGui::GetWindowHeight();
                if (mp.y < wy0 + 30.0f * dp) ImGui::SetScrollY(ImGui::GetScrollY() - 8.0f * dp);
                else if (mp.y > wy1 - 30.0f * dp) ImGui::SetScrollY(ImGui::GetScrollY() + 8.0f * dp);
            }
        } else {
            if (c.draw_state == 2) {
                const auto [t0, t1] = tl::drawn_block(c.draw_pressed, c.draw_now);
                open_add(c, false, c.draw_day, t0, t1);
            } else if (c.draw_state == 1 && (c.draw_armed || (tapped_still(dp) && ImGui::IsMousePosValid()))) {
                // a tap (not the end of a scroll, which the gate releases nowhere)
                const int t0 = c.draw_pressed / 30 * 30;
                open_add(c, false, c.draw_day, t0, std::min(t0 + 60, 24 * 60));
            }
            c.draw_state = 0;
            c.draw_armed = false;
        }
    }
    // the block being moved: itself, where it would land, with its new times
    if (c.move.state >= 2 && c.move.day >= first && c.move.day < first + ndays) {
        const int i = (int)(c.move.day - first), len = c.move.t1 - c.move.t0;
        const ImVec2 b0(q0.x + gw + cw * i + 1.0f * dp, q0.y + hh * c.move.at / 60.0f);
        const ImVec2 b1(q0.x + gw + cw * (i + 1) - 2.0f * dp - gutter,
                        std::max(b0.y + ImGui::GetFontSize() + 4.0f * dp, q0.y + hh * (c.move.at + len) / 60.0f));
        hl->AddRectFilled(ImVec2(b0.x + 2.0f * dp, b0.y + 3.0f * dp), ImVec2(b1.x + 2.0f * dp, b1.y + 3.0f * dp),
                          IM_COL32(0, 0, 0, 50), 4.0f * dp); // lifted: a shadow under it
        hl->AddRectFilled(b0, b1, alpha(c.move.col, 0.95f), 4.0f * dp);
        hl->AddRect(b0, b1, ImGui::GetColorU32(ImGuiCol_Text), 4.0f * dp, 0, 1.5f * dp);
        hl->PushClipRect(b0, b1, true);
        const ImU32 ink = ink_on(c.move.col);
        hl->AddText(ImVec2(b0.x + 4.0f * dp, b0.y + 2.0f * dp), ink, c.move.title.c_str());
        const std::string when = tl::clock_label(c.move.at, app.clock24) + " \xe2\x80\x93 " +
                                 tl::clock_label(c.move.at + len, app.clock24);
        hl->AddText(nullptr, ImGui::GetFontSize() * 0.85f, ImVec2(b0.x + 4.0f * dp, b0.y + 4.0f * dp + ImGui::GetFontSize()),
                    ink, when.c_str());
        hl->PopClipRect();
    }
    // the block being drawn, or waiting in the sheet: a ghost, with its times
    {
        long long gday = -1;
        int g0 = -1, g1 = -1;
        if (c.draw_state == 2) {
            gday = c.draw_day;
            std::tie(g0, g1) = tl::drawn_block(c.draw_pressed, c.draw_now);
        } else if (c.draw_state == 1 && c.draw_armed) {
            gday = c.draw_day, g0 = c.draw_pressed / 15 * 15, g1 = std::min(g0 + 60, 24 * 60);
        } else if (c.add.open && !c.add.all_day && !c.add.someday && c.add.t0 >= 0) {
            gday = c.add.day, g0 = c.add.t0, g1 = std::max(c.add.t1, c.add.t0 + 15);
        }
        if (gday >= first && gday < first + ndays) {
            const int i = (int)(gday - first);
            const ImVec2 b0(q0.x + gw + cw * i + 1.0f * dp, q0.y + hh * g0 / 60.0f);
            const ImVec2 b1(q0.x + gw + cw * (i + 1) - 2.0f * dp, q0.y + hh * g1 / 60.0f);
            const ImU32 acc = ImGui::GetColorU32(ImGuiCol_CheckMark);
            hl->AddRectFilled(b0, b1, alpha(acc, 0.35f), 4.0f * dp);
            hl->AddRect(b0, b1, acc, 4.0f * dp, 0, 2.0f * dp);
            const std::string when = tl::clock_label(g0, app.clock24) + " \xe2\x80\x93 " + tl::clock_label(g1, app.clock24);
            hl->PushClipRect(b0, b1, true);
            hl->AddText(ImVec2(b0.x + 4.0f * dp, b0.y + 2.0f * dp), txt, when.c_str());
            hl->PopClipRect();
        }
    }
    ImGui::EndChild();
    if (const int step = swipe_step(c, p0, ImVec2(p0.x + W, p0.y + avail.y), dp)) {
        c.anchor = tl::view_step(c.view, c.anchor, step);
        c.hours_scrolled = true; // keep the hour the person was looking at
    }
}

/* ── SCHEDULE: what is coming, day by day ─────────────────────────────────── */
void CalUi::schedule(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const float dp = ph.dp;
    const long long today = hormiga::today_days();
    if (ImGui::Button(ICON_FA_CHEVRON_UP "  Earlier")) c.anchor -= 30;
    const long long from = c.anchor, to = from + c.schedule_days - 1; // inclusive, as every range is
    const auto& occ = range(app, c, from, to);
    // each day it covers, in order of day and then of time
    struct Row {
        long long day;
        int k;
    };
    std::vector<Row> rows;
    /* A span of a week or less is listed on each of its days; a longer one
     * (a term, a degree) on its first day in view and where each month begins,
     * or Schedule would be one card repeated for years. */
    for (std::size_t k = 0; k < occ.size(); ++k)
        for (long long d = std::max(occ[k].span.d0, from); d <= std::min(occ[k].span.d1, to); ++d)
            if (occ[k].span.days() <= 7 || d == std::max(occ[k].span.d0, from) || tl::ymd_of(d).d == 1)
                rows.push_back({d, (int)k});
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
        if (a.day != b.day) return a.day < b.day;
        return occ[a.k].span.t0 < occ[b.k].span.t0;
    });
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float W = ImGui::GetContentRegionAvail().x;
    const float dw = 52.0f * dp; // the date's column
    int last_month = -1;
    long long last_day = -1;
    for (const Row& r : rows) {
        const tl::Ymd d = tl::ymd_of(r.day);
        if (d.y * 12 + d.m != last_month) { // a month begins: its name across the page
            last_month = d.y * 12 + d.m;
            ImGui::Spacing();
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.25f);
            ImGui::TextUnformatted((std::string(tl::month_name(d.m)) + " " + std::to_string(d.y)).c_str());
            ImGui::PopFont();
        }
        const Occ& o = occ[r.k];
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (r.day != last_day) { // the date, once per day
            last_day = r.day;
            const char* wd = tl::weekday_short(tl::weekday(r.day));
            dl->AddText(ImVec2(p.x, p.y), r.day == today ? ImGui::GetColorU32(ImGuiCol_CheckMark)
                                                         : ImGui::GetColorU32(ImGuiCol_TextDisabled),
                        wd);
            const std::string n = std::to_string(d.d);
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.3f);
            const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
            const ImVec2 nc(p.x + ImGui::CalcTextSize(wd).x * 0.5f, p.y + ImGui::GetFontSize() / 1.3f + ns.y * 0.55f);
            if (r.day == today) today_disc(dl, nc, ns.y * 0.62f);
            dl->AddText(ImVec2(nc.x - ns.x * 0.5f, nc.y - ns.y * 0.5f),
                        r.day == today ? IM_COL32(255, 255, 255, 255) : ImGui::GetColorU32(ImGuiCol_Text), n.c_str());
            ImGui::PopFont();
        }
        // the card
        const float card_h = ImGui::GetFontSize() * 2.6f;
        ImGui::SetCursorScreenPos(ImVec2(p.x + dw, p.y));
        ImGui::PushID((int)(r.day * 7919 + r.k));
        const bool hit = ImGui::InvisibleButton("##card", ImVec2(W - dw, card_h)) && tapped_still(dp);
        ImGui::PopID();
        const ImVec2 b0(p.x + dw, p.y), b1(p.x + W, p.y + card_h);
        dl->AddRectFilled(b0, b1, alpha(o.col, o.done ? 0.35f : 0.9f), 6.0f * dp);
        const ImU32 ink = ink_on(o.col);
        std::string t = o.title;
        if (o.task) t = std::string(o.done ? ICON_FA_SQUARE_CHECK "  " : ICON_FA_SQUARE "  ") + t;
        std::string sub;
        if (o.span.days() > 1)
            sub = "Day " + std::to_string(r.day - o.span.d0 + 1) + " of " + std::to_string(o.span.days()) + "  \xc2\xb7  " +
                  tl::span_label(o.span);
        else if (o.done && o.span.t0 >= 0) sub = "Done at " + tl::clock_label(o.span.t0, app.clock24);
        else if (o.span.t0 >= 0)
            sub = tl::clock_label(o.span.t0, app.clock24) + " \xe2\x80\x93 " + tl::clock_label(o.span.t1, app.clock24);
        else sub = "All day";
        dl->PushClipRect(b0, b1, true);
        dl->AddText(ImVec2(b0.x + 8.0f * dp, b0.y + 4.0f * dp), ink, t.c_str());
        dl->AddText(nullptr, ImGui::GetFontSize() * 0.85f, ImVec2(b0.x + 8.0f * dp, b0.y + 6.0f * dp + ImGui::GetFontSize()),
                    alpha(ink, 0.85f), sub.c_str());
        dl->PopClipRect();
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + card_h + 5.0f * dp));
        ImGui::Dummy(ImVec2(W, 0));
        if (hit) f.stack->push("detail:" + o.node->name);
    }
    if (rows.empty())
        maiz::dim_wrapped(("Nothing scheduled from " + tl::span_label({from, from}) + " for " +
                           std::to_string(c.schedule_days) + " days. Tap + to add an event or a task.")
                              .c_str());
    ImGui::Spacing();
    // at most two years ahead in one list; the month search jumps further
    if (c.schedule_days < 730 && ImGui::Button(ICON_FA_PLUS "  Show more", ImVec2(-FLT_MIN, 0)))
        c.schedule_days = std::min(730, c.schedule_days + 120);
    ImGui::Dummy(ImVec2(0, 64.0f * dp)); // room under the last card for the +
}
