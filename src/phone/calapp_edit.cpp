/* phone/calapp_edit.cpp — one entry's page in Hormiga Calendar (2026-12-04).
 *
 * An event or a task, as a calendar edits one: its title; WHEN (a first day
 * and, for a span, a last day, each with a time unless it is all day); how it
 * repeats; its layer; where; notes. For a task: its PHASE (not started, in
 * progress, rethinking, done; domain/tasks.hpp), the parts it was split into
 * and the task it is part of. Then who may see it, and delete.
 *
 * Every change is a dispatcher command (one `set` or `tag`), committed when a
 * field is left, so each is one undo and syncs like any edit. A database's own
 * dated kinds and incidents keep Hormiga's generic page (PhoneUi::detail):
 * their fields are theirs. */
#include "phone/calapp.hpp"

#include "domain/date_query.hpp"
#include "domain/naming.hpp"
#include "domain/rrule.hpp"

#include <cfloat>
#include <cstring>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;

namespace {

std::string field(const maiz::SceneNode& n, const char* k) { return hormiga::temper::field_value(n, k); }

bool day_from(const std::string& iso, long long& out) {
    int y = 0, m = 0, d = 0;
    if (!hormiga::parse_iso_date(iso, y, m, d)) return false;
    out = hormiga::days_from_civil(y, m, d);
    return true;
}
std::string iso_of(long long day) {
    const tl::Ymd d = tl::ymd_of(day);
    return tk::iso(d.y, d.m, d.d);
}
std::string long_day(long long day) {
    const tl::Ymd d = tl::ymd_of(day);
    return std::string(tl::weekday_short(tl::weekday(day))) + " " + std::to_string(d.d) + " " + tl::month_short(d.m) +
           " " + std::to_string(d.y);
}

/* The repeats a person picks from (the subset every calendar honours,
 * domain/rrule.hpp); a richer rule from a feed is shown, never rewritten. */
struct Repeat {
    const char* label;
    std::string rule;
};
std::vector<Repeat> repeats_for(long long day) {
    static const char* const code[] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
    static const char* const full[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    const tl::Ymd d = tl::ymd_of(day);
    static std::string wk, mo;
    wk = std::string("Every week on ") + full[tl::weekday(day)];
    mo = "Every month on day " + std::to_string(d.d);
    return {{"Does not repeat", ""},
            {"Every day", "FREQ=DAILY"},
            {wk.c_str(), std::string("FREQ=WEEKLY;BYDAY=") + code[tl::weekday(day)]},
            {mo.c_str(), "FREQ=MONTHLY;BYMONTHDAY=" + std::to_string(d.d)},
            {"Every year", "FREQ=YEARLY"}};
}

} // namespace

/* A small month to tap a day in. True the frame a day is chosen. */
bool CalUi::day_picker(CalUi& c, long long& day, float dp) {
    if (!c.pick_month) c.pick_month = day;
    const tl::Ymd a = tl::ymd_of(c.pick_month);
    if (ImGui::ArrowButton("##pprev", ImGuiDir_Left)) c.pick_month = tl::day_of(tl::add_months({a.y, a.m, 1}, -1));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::Text("%s %d", tl::month_name(a.m), a.y);
    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::GetFrameHeight());
    if (ImGui::ArrowButton("##pnext", ImGuiDir_Right)) c.pick_month = tl::day_of(tl::add_months({a.y, a.m, 1}, 1));
    const long long first = tl::month_first_cell(a.y, a.m, c.week_start);
    const int rows = tl::month_rows(a.y, a.m, c.week_start);
    const float cw = ImGui::GetContentRegionAvail().x / 7.0f, ch = std::max(ImGui::GetFrameHeight(), 44.0f * dp);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < 7; ++i) {
        const char* l = tl::weekday_letter(c.week_start + i);
        dl->AddText(ImVec2(p.x + cw * (i + 0.5f) - ImGui::CalcTextSize(l).x * 0.5f, p.y),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), l);
    }
    const float top = p.y + ImGui::GetFontSize() * 1.4f;
    bool chosen = false;
    const long long today = hormiga::today_days();
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < 7; ++i) {
            const long long d = first + r * 7 + i;
            const tl::Ymd y = tl::ymd_of(d);
            const ImVec2 q(p.x + cw * i, top + ch * r);
            ImGui::SetCursorScreenPos(q);
            ImGui::PushID((int)(d & 0x7fffffff));
            if (ImGui::InvisibleButton("##pd", ImVec2(cw, ch))) {
                day = d;
                chosen = true;
            }
            ImGui::PopID();
            const ImVec2 cc(q.x + cw * 0.5f, q.y + ch * 0.5f);
            if (d == day) dl->AddCircleFilled(cc, ch * 0.42f, ImGui::GetColorU32(ImGuiCol_CheckMark));
            else if (d == today) dl->AddCircle(cc, ch * 0.42f, ImGui::GetColorU32(ImGuiCol_CheckMark), 0, 1.5f * dp);
            const std::string n = std::to_string(y.d);
            const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
            dl->AddText(ImVec2(cc.x - ns.x * 0.5f, cc.y - ns.y * 0.5f),
                        d == day ? IM_COL32(255, 255, 255, 255)
                        : y.m != a.m ? ImGui::GetColorU32(ImGuiCol_TextDisabled)
                                     : ImGui::GetColorU32(ImGuiCol_Text),
                        n.c_str());
        }
    ImGui::SetCursorScreenPos(ImVec2(p.x, top + ch * rows + 4.0f * dp));
    ImGui::Dummy(ImVec2(0, 0));
    return chosen;
}

void CalUi::entry_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n) {
    if (n.glyph != "event" && n.glyph != tk::kGlyph) { // its own kind's fields: Hormiga's page
        PhoneUi::detail(app, ph, f, n);
        return;
    }
    const float dp = ph.dp;
    const bool is_event = n.glyph == "event";
    const std::string tf = hormiga::naming::title_field(n.glyph), nf = is_event ? "summary_en" : "details";
    if (c.editing != n.name) { // a page newly opened: its fields into the boxes
        c.editing = n.name;
        std::snprintf(c.title_buf, sizeof c.title_buf, "%s", field(n, tf.c_str()).c_str());
        std::snprintf(c.where_buf, sizeof c.where_buf, "%s", field(n, "venue").c_str());
        std::snprintf(c.notes_buf.data(), c.notes_buf.size(), "%s", field(n, nf.c_str()).c_str());
        const int t0 = tl::parse_minutes(field(n, "start_time")), t1 = tl::parse_minutes(field(n, "end_time"));
        std::snprintf(c.start_buf, sizeof c.start_buf, "%s", t0 >= 0 ? tl::clock_label(t0, app.clock24).c_str() : "");
        std::snprintf(c.end_buf, sizeof c.end_buf, "%s", t1 >= 0 ? tl::clock_label(t1, app.clock24).c_str() : "");
        c.picking = 0;
        c.split_open = false;
        c.split_buf[0] = 0;
        c.confirm_delete.clear();
    }
    auto set = [&](const std::string& k, const std::string& v) { f.out.push_back("set " + n.name + " " + k + " " + text_arg(v)); };

    // ── the title ───────────────────────────────────────────────────────────
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.3f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (c.title_buf[0] == 0 && ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputTextWithHint("##title", "Add a title", c.title_buf, sizeof c.title_buf);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    if (ImGui::IsItemDeactivatedAfterEdit()) set(tf, c.title_buf);
    ImGui::PopFont();

    // a task: its box and its phase, first, because that is what a task is about
    const bool task = tk::is_task(n);
    if (task) {
        ImGui::SeparatorText("Task");
        int ph_i = (int)tk::phase_of(n);
        if (maiz::segmented("##phase", {"Not started", "In progress", "Rethinking", "Done"}, ph_i) &&
            ph_i != (int)tk::phase_of(n)) {
            const auto cmds = tk::phase_commands(n, (tk::Phase)ph_i, hormiga::local_stamp());
            if (!cmds.empty()) f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
        }
        maiz::dim_wrapped(tk::phase_blurb(tk::phase_of(n)));
        if (tk::is_done(n) && !field(n, tk::kDoneAt).empty())
            ImGui::TextDisabled("Done %s", field(n, tk::kDoneAt).c_str());

        // the task it came from, and the parts it became
        if (const maiz::SceneNode* whole = tk::whole_of(app.scene, n)) {
            if (ImGui::Selectable((std::string(ICON_FA_ARROW_LEFT "  Part of: ") + title_of(*whole)).c_str(), false, 0,
                                  ImVec2(0, ImGui::GetFrameHeight())))
                f.stack->push("detail:" + whole->name);
        }
        const auto parts = tk::parts_of(app.scene, n);
        if (!parts.empty()) {
            int done = 0;
            for (const auto* p : parts) done += tk::is_done(*p);
            ImGui::Text("%d of %d parts done", done, (int)parts.size());
            ImGui::ProgressBar(parts.empty() ? 0.0f : (float)done / (float)parts.size(), ImVec2(-FLT_MIN, 4.0f * dp), "");
            for (const auto* p : parts) {
                ImGui::PushID(p->name.c_str());
                PhoneUi::task_box(app, f, *p);
                ImGui::SameLine();
                if (ImGui::Selectable(title_of(*p).c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight())))
                    f.stack->push("detail:" + p->name);
                ImGui::PopID();
            }
        }
        /* REEVALUATION's commonest act: split it into smaller tasks. The
         * whole stays, and its progress is its parts'. */
        if (!c.split_open) {
            if (ImGui::Button(ICON_FA_SCISSORS "  Split into smaller tasks")) c.split_open = true;
        } else {
            maiz::dim_wrapped("One smaller task per line:");
            ImGui::InputTextMultiline("##split", c.split_buf, sizeof c.split_buf,
                                      ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 5));
            if (ImGui::Button("Split")) {
                std::vector<std::pair<std::string, std::string>> made;
                std::string line;
                std::set<std::string> taken;
                auto add = [&](std::string t) {
                    while (!t.empty() && (t.back() == ' ' || t.back() == '\r')) t.pop_back();
                    while (!t.empty() && (t.front() == ' ' || t.front() == '-')) t.erase(t.begin());
                    if (t.empty()) return;
                    std::string name = hormiga::naming::slug(t);
                    name = name.empty() ? app.mint_name(tk::kGlyph)
                                        : hormiga::naming::unique(app.scene, name, {}, app.device_tag());
                    for (int k = 2; taken.count(name); ++k) name = hormiga::naming::slug(t) + "-" + std::to_string(k);
                    taken.insert(name);
                    made.emplace_back(name, t);
                };
                for (const char ch : std::string(c.split_buf)) {
                    if (ch == '\n') add(line), line.clear();
                    else line += ch;
                }
                add(line);
                if (!made.empty()) {
                    std::vector<std::string> cmds = tk::split_commands(n, made);
                    if (tk::phase_of(n) == tk::Phase::New || tk::phase_of(n) == tk::Phase::Rethinking) {
                        const auto ph_cmds = tk::phase_commands(n, tk::Phase::Started);
                        cmds.insert(cmds.end(), ph_cmds.begin(), ph_cmds.end());
                    }
                    f.out.push_back(maiz::compile_commit(cmds));
                    c.split_buf[0] = 0;
                    c.split_open = false;
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) c.split_open = false;
        }
    }

    // ── when ────────────────────────────────────────────────────────────────
    ImGui::SeparatorText("When");
    long long d0 = 0, d1 = 0;
    const bool dated = day_from(field(n, "date"), d0);
    if (!dated) {
        maiz::dim_wrapped(task ? "Someday: not on the calendar. It finds its moment when it is done."
                               : "Not on the calendar yet.");
        if (ImGui::Button(ICON_FA_CALENDAR_DAY "  Put it on a day")) set("date", iso_of(hormiga::today_days()));
    } else {
        if (!day_from(field(n, "end_date"), d1) || d1 < d0) d1 = d0;
        const bool all_day = tl::parse_minutes(field(n, "start_time")) < 0;
        bool ad = all_day;
        if (ImGui::Checkbox("All day", &ad)) {
            if (ad) f.out.push_back(maiz::compile_commit({"set " + n.name + " start_time \"\"", "set " + n.name + " end_time \"\""}));
            else f.out.push_back(maiz::compile_commit({"set " + n.name + " start_time \"09:00\"", "set " + n.name + " end_time \"10:00\""}));
            c.editing.clear();
        }
        const float lw = ImGui::CalcTextSize("Starts ").x + 8.0f * dp;
        auto when_row = [&](const char* label, int which, long long day, char* buf, std::size_t bufsz, const char* key) {
            ImGui::PushID(which);
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", label);
            ImGui::SameLine(lw);
            const float tw = all_day ? 0.0f : ImGui::CalcTextSize("12:00 AMM").x + ImGui::GetStyle().FramePadding.x * 2;
            if (ImGui::Button(long_day(day).c_str(), ImVec2(std::max(96.0f * dp, ImGui::GetContentRegionAvail().x - tw -
                                                                (all_day ? 0.0f : ImGui::GetStyle().ItemSpacing.x)),
                                                            0))) {
                c.picking = c.picking == which ? 0 : which;
                c.pick_month = day;
            }
            if (!all_day) {
                ImGui::SameLine();
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputText("##time", buf, bufsz);
                maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
                if (ImGui::IsItemDeactivatedAfterEdit()) {
                    const int m = tl::parse_minutes(buf);
                    if (m >= 0) set(key, tl::hhmm(m));
                    c.editing.clear(); // shown again as the clock says it
                }
            }
            ImGui::PopID();
        };
        when_row("Starts", 1, d0, c.start_buf, sizeof c.start_buf, "start_time");
        if (c.picking == 1) {
            long long pick = d0;
            if (day_picker(c, pick, dp)) {
                std::vector<std::string> cmds = {"set " + n.name + " date \"" + iso_of(pick) + "\""};
                if (d1 > d0) cmds.push_back("set " + n.name + " end_date \"" + iso_of(pick + (d1 - d0)) + "\""); // keeps its length
                f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
                c.picking = 0;
            }
        }
        when_row("Ends", 2, d1, c.end_buf, sizeof c.end_buf, "end_time");
        if (c.picking == 2) {
            long long pick = d1;
            if (day_picker(c, pick, dp)) {
                set("end_date", pick > d0 ? iso_of(pick) : std::string());
                c.picking = 0;
            }
        }
        // how long it is, said plainly
        const tl::Span sp{d0, d1, tl::parse_minutes(field(n, "start_time")), tl::parse_minutes(field(n, "end_time"))};
        if (sp.days() > 1)
            ImGui::TextDisabled("%s  \xc2\xb7  %s", tl::span_label(sp).c_str(), tl::length_label(sp).c_str());
        if (task && ImGui::Button(ICON_FA_CALENDAR_XMARK "  Take it off the calendar (someday)", ImVec2(-FLT_MIN, 0)))
            f.out.push_back(maiz::compile_commit({"set " + n.name + " date \"\"", "set " + n.name + " end_date \"\""}));

        // how it repeats
        const std::string rr = field(n, "rrule");
        const auto opts = repeats_for(d0);
        int cur = -1;
        for (int i = 0; i < (int)opts.size(); ++i)
            if (opts[i].rule == rr) cur = i;
        const std::string shown = cur >= 0 ? opts[cur].label : hormiga::rrule::describe(hormiga::rrule::parse(rr));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled(ICON_FA_REPEAT);
        ImGui::SameLine(lw);
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::BeginCombo("##repeat", shown.c_str())) {
            for (int i = 0; i < (int)opts.size(); ++i)
                if (ImGui::Selectable(opts[i].label, i == cur)) set("rrule", opts[i].rule);
            ImGui::EndCombo();
        }
    }

    // ── its layer ───────────────────────────────────────────────────────────
    {
        const auto ls = layers(app, c);
        std::vector<const hormiga::phone::cal::Layer*> taggable;
        for (const auto& L : ls)
            if (!L.filter.empty() && L.filter.find_first_of(" ()!") == std::string::npos) taggable.push_back(&L);
        if (!taggable.empty()) {
            ImGui::SeparatorText("Layer");
            for (std::size_t i = 0; i < taggable.size(); ++i) {
                const auto& L = *taggable[i];
                const bool on = tk::tagged(n, L.filter.c_str());
                if (i) ImGui::SameLine();
                const float chip_w = ImGui::CalcTextSize((std::string(ICON_FA_CHECK "  ") + L.title).c_str()).x +
                                     ImGui::GetStyle().FramePadding.x * 2;
                if (i && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + chip_w >
                             ImGui::GetWindowPos().x + ImGui::GetContentRegionMax().x)
                    ImGui::NewLine();
                ImGui::PushID(L.name.c_str());
                /* On the layer: the chip in the layer's colour with a tick. Off it:
                 * a plain chip that says "+", since a filled square read as ticked. */
                const ImU32 col = L.col;
                const float lum = 0.299f * (col & 0xff) + 0.587f * ((col >> 8) & 0xff) + 0.114f * ((col >> 16) & 0xff);
                ImGui::PushStyleColor(ImGuiCol_Button, on ? ImGui::ColorConvertU32ToFloat4(col)
                                                          : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
                ImGui::PushStyleColor(ImGuiCol_Text, on ? (lum > 160.0f ? IM_COL32(20, 20, 24, 255) : IM_COL32_WHITE)
                                                        : ImGui::GetColorU32(ImGuiCol_Text));
                if (ImGui::Button(((on ? ICON_FA_CHECK "  " : ICON_FA_PLUS "  ") + L.title).c_str()))
                    f.out.push_back("tag " + n.name + (on ? " -" : " +") + L.filter);
                ImGui::PopStyleColor(2);
                ImGui::PopID();
            }
        }
    }

    // ── where, and notes ────────────────────────────────────────────────────
    ImGui::SeparatorText("Details");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##where", "Where", c.where_buf, sizeof c.where_buf);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    if (ImGui::IsItemDeactivatedAfterEdit()) set("venue", c.where_buf);
    ImGui::InputTextMultiline("##notes", c.notes_buf.data(), c.notes_buf.size(),
                              ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 5));
    if (ImGui::IsItemDeactivatedAfterEdit()) set(nf, c.notes_buf.data());
    if (!c.notes_buf[0] && !ImGui::IsItemActive()) {
        const ImVec2 r = ImGui::GetItemRectMin();
        ImGui::GetWindowDrawList()->AddText(ImVec2(r.x + ImGui::GetStyle().FramePadding.x, r.y + ImGui::GetStyle().FramePadding.y),
                                            ImGui::GetColorU32(ImGuiCol_TextDisabled), "Notes");
    }

    // ── what it is, and who may see it ──────────────────────────────────────
    ImGui::SeparatorText("Who sees it");
    /* THE SECOND TAP OF A DOUBLE TAP is not a second decision: a button that
     * changes under the finger (private <-> the organization's, Delete ->
     * Delete it) takes no tap for a moment after it changes. */
    const double now = ImGui::GetTime();
    const bool settling = now < c.settle_until;
    ImGui::BeginDisabled(settling);
    bool as_task = task;
    if (ImGui::Checkbox("A task (a box to tick)", &as_task)) f.out.push_back(tk::set_task(n.name, as_task));
    if (tk::is_private(n)) {
        maiz::dim_wrapped(ICON_FA_LOCK "  Private: on your calendar only, never on the website, the newsletter or an "
                                       "export.");
        if (ImGui::Button(ICON_FA_GLOBE "  Make it the organization's event", ImVec2(-FLT_MIN, 0))) {
            f.out.push_back(app.task_convert_batch(n));
            c.editing.clear();
            c.settle_until = now + 0.5;
        }
    } else {
        maiz::dim_wrapped(ICON_FA_GLOBE "  The organization's event: published where its tags say.");
        if (ImGui::Button(ICON_FA_LOCK "  Make it private", ImVec2(-FLT_MIN, 0))) {
            f.out.push_back(app.task_convert_batch(n));
            c.editing.clear();
            c.settle_until = now + 0.5;
        }
    }

    ImGui::Spacing();
    if (c.confirm_delete == n.name) {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(190, 60, 50, 255));
        if (ImGui::Button(ICON_FA_TRASH "  Delete it", ImVec2(-FLT_MIN, 0))) {
            f.out.push_back("rm " + n.name);
            f.stack->pop();
            maiz::show_snackbar(ph.snack, "Deleted " + (c.title_buf[0] ? std::string(c.title_buf) : n.name), "UNDO");
            c.confirm_delete.clear();
        }
        ImGui::PopStyleColor();
    } else if (ImGui::Button(ICON_FA_TRASH "  Delete", ImVec2(-FLT_MIN, 0))) {
        c.confirm_delete = n.name;
        c.settle_until = now + 0.5;
    }
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, 40.0f * dp));
}
