/* phone/calapp_tasks.cpp — Hormiga Calendar's Tasks (2026-12-04, round two).
 *
 * The author: "for tasks, i would like to be able to use the swipe gesture to
 * delete a task or 'evolve' a task. so deletion and completion are not the
 * same"; "with the swipe gesture ... we should see an 'edit' option ... a simple
 * rename of a task ... also to add tags to tasks, or extra notes"; a "trash
 * folder ... and the ability to clear the trash permanently"; and evolving is
 * "another screen that pops up", where "we still track how things went, and how
 * they evolved over time".
 *
 *   the list      overdue, today, coming up, someday, done; a line to add one;
 *                 the box ticks, a tap opens, a swipe left shows
 *                 Edit / Evolve / Delete
 *   Edit          a sheet: the title, its tags, its notes; one batch on Save
 *   Evolve        a page: what it becomes, what changed, its parts (keep or
 *                 drop each, add new ones a line each), its phase after; below,
 *                 HOW IT GOT HERE: its history and its parts', newest first,
 *                 with the time between
 *   Trash         what was deleted, newest first: restore, delete forever,
 *                 empty the trash
 *
 * History, evolving and the trash are pure (domain/tasks.hpp, domain/trash.hpp,
 * tests/trash_smoke.cpp); this file draws them. */
#include "phone/calapp.hpp"

#include "domain/date_query.hpp"
#include "domain/naming.hpp"
#include "domain/priority.hpp"
#include "domain/trash.hpp"

#include <cfloat>
#include <map>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;
namespace tr = hormiga::trash;

std::vector<std::pair<std::string, std::string>> CalUi::new_parts(HormigaApp& app, const std::string& lines) {
    std::vector<std::pair<std::string, std::string>> made;
    std::set<std::string> taken;
    auto add = [&](std::string t) {
        while (!t.empty() && (t.back() == ' ' || t.back() == '\r' || t.back() == '\t')) t.pop_back();
        while (!t.empty() && (t.front() == ' ' || t.front() == '-' || t.front() == '*' || t.front() == '\t'))
            t.erase(t.begin());
        if (t.rfind("[ ] ", 0) == 0) t.erase(0, 4);
        if (t.empty()) return;
        const std::string base = hormiga::naming::slug(t);
        std::string name = base.empty() ? app.mint_name(tk::kGlyph)
                                        : hormiga::naming::unique(app.scene, base, {}, app.device_tag());
        // a second line of the same words: the next free name, free here AND in the database
        for (int k = 2; taken.count(name) || (k > 2 && app.scene.find(name)); ++k)
            name = base.empty() ? app.mint_name(tk::kGlyph) + "-" + std::to_string(k) : base + "-" + std::to_string(k);
        taken.insert(name);
        made.emplace_back(name, t);
    };
    std::string line;
    for (const char ch : lines) {
        if (ch == '\n') add(line), line.clear();
        else line += ch;
    }
    add(line);
    return made;
}

namespace {

std::string field(const maiz::SceneNode& n, const char* k) { return hormiga::temper::field_value(n, k); }
std::string notes_field(const maiz::SceneNode& n) { return n.glyph == "event" ? "summary_en" : "details"; }


const char* const kMon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/* "Wed 3 Dec", or Today / Tomorrow / Yesterday. */
std::string day_word(long long day, long long today) {
    if (day == today) return "Today";
    if (day == today + 1) return "Tomorrow";
    if (day == today - 1) return "Yesterday";
    const tl::Ymd d = tl::ymd_of(day);
    return std::string(tl::weekday_short(tl::weekday(day))) + " " + std::to_string(d.d) + " " + kMon[d.m - 1];
}
/* A moment "YYYY-MM-DD HH:MM" as "Today 14:20" / "Fri 4 Dec 10:00". */
std::string moment_label(const std::string& when, long long today, bool clock24) {
    const long long m = tk::moment_minutes(when);
    if (m < 0) return when;
    return day_word(m / 1440, today) + "  " + tl::clock_label((int)(m % 1440), clock24);
}

} // namespace

/* ── DELETE IS NOT DONE ───────────────────────────────────────────────────── */
void CalUi::to_trash(HormigaApp& app, PhoneUi& ph, Frame& f, const maiz::SceneNode& n) {
    const std::string title = title_of(n);
    const auto cmds = tr::trash_commands(app.scene, n, app.mint_name(tr::kGlyph), title, hormiga::local_stamp());
    f.out.push_back(maiz::compile_commit(cmds));
    maiz::show_snackbar(ph.snack, "Moved to the trash: " + (title.empty() ? n.name : title), "UNDO");
}

/* ── FILTER, ORDER, PRIORITY (2026-12-18) ────────────────────────────────────
 * The author: "filters are the most useful. Also being able to include
 * 'negate' filters. like filtering tags i don't want to see"; and "being able
 * to ORDER tasks ... a small button ... and then i go into 'order' mode, where
 * i can move tasks up and down in priority." The phone's list and the
 * desktop's pane call these, so the two cannot drift. */
void CalUi::task_tools(CalUi& c) {
    const ImGuiStyle& st = ImGui::GetStyle();
    const std::size_t nf = c.task_filter.size() + c.task_exclude.size();
    const std::string flabel = nf ? std::string(ICON_FA_FILTER "  Filter \xc2\xb7 ") + std::to_string(nf)
                                  : std::string(ICON_FA_FILTER "  Filter");
    const std::string olabel = c.task_order ? std::string(ICON_FA_CHECK "  Done") : std::string(ICON_FA_ARROW_DOWN_WIDE_SHORT "  Order");
    const float w = ImGui::CalcTextSize(flabel.c_str()).x + ImGui::CalcTextSize(olabel.c_str()).x +
                    st.FramePadding.x * 4 + st.ItemSpacing.x;
    ImGui::SameLine();
    if (const float room = ImGui::GetContentRegionAvail().x; room > w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + room - w);
    auto lit_button = [](const std::string& label, bool lit) {
        if (lit) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool hit = ImGui::SmallButton(label.c_str());
        if (lit) ImGui::PopStyleColor();
        return hit;
    };
    if (lit_button(olabel, c.task_order)) c.task_order = !c.task_order;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip) && !c.task_order)
        ImGui::SetTooltip("Order: move tasks up and down in priority");
    ImGui::SameLine();
    if (lit_button(flabel, c.filter_open || nf)) c.filter_open = !c.filter_open;
}

void CalUi::task_filter_chips(CalUi& c, const std::vector<hormiga::phone::cal::Layer>& ls,
                              const std::vector<const maiz::SceneNode*>& all, bool small, const char* none) {
    std::map<std::string, int> count;
    for (const maiz::SceneNode* n : all)
        for (const auto& t : n->tags) ++count[t];
    const ImGuiStyle& st = ImGui::GetStyle();
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    bool first = true;
    auto option = [&](const std::string& tag, const std::string& label, ImU32 col) {
        const int state = c.task_filter.count(tag) ? 1 : c.task_exclude.count(tag) ? 2 : 0;
        const std::string text = (state == 1 ? ICON_FA_CHECK "  " : state == 2 ? ICON_FA_BAN "  " : "") + label;
        const float w = ImGui::CalcTextSize(text.c_str()).x + st.FramePadding.x * 2;
        if (!first && ImGui::GetItemRectMax().x + st.ItemSpacing.x + w < right) ImGui::SameLine();
        first = false;
        const ImU32 fill = state == 1   ? (col ? col : ImGui::GetColorU32(ImGuiCol_CheckMark))
                           : state == 2 ? IM_COL32(150, 62, 56, 255)
                                        : ImGui::GetColorU32(ImGuiCol_FrameBg);
        ImGui::PushStyleColor(ImGuiCol_Button, fill);
        ImGui::PushStyleColor(ImGuiCol_Text, state ? IM_COL32_WHITE : col ? col : ImGui::GetColorU32(ImGuiCol_Text));
        ImGui::PushID(tag.c_str());
        const bool hit = small ? ImGui::SmallButton(text.c_str()) : ImGui::Button(text.c_str());
        const bool hide = ImGui::IsItemClicked(ImGuiMouseButton_Right); // a mouse's shortcut to "hide these"
        if (small && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
            ImGui::SetTooltip(state == 0   ? "Click: only tasks with it. Right-click: hide tasks with it."
                              : state == 1 ? "Click again: hide tasks with it."
                                           : "Click again: stop filtering by it.");
        ImGui::PopID();
        ImGui::PopStyleColor(2);
        if (hide) {
            c.task_filter.erase(tag);
            if (state == 2) c.task_exclude.erase(tag);
            else c.task_exclude.insert(tag);
        } else if (hit) {
            if (state == 0) c.task_filter.insert(tag);
            else if (state == 1) c.task_filter.erase(tag), c.task_exclude.insert(tag);
            else c.task_exclude.erase(tag);
        }
    };
    for (const auto& L : ls)
        if (hormiga::phone::cal::simple_tag(L.filter) && count.count(L.filter)) option(L.filter, L.title, L.col);
    for (const auto& [t, k] : count)
        if (shown_tag(ls, t)) option(t, t + "  " + std::to_string(k), 0);
    // what is filtered by but no task carries any more stays, so it can be let go
    for (const std::set<std::string>* s : {&c.task_filter, &c.task_exclude})
        for (const auto& t : std::set<std::string>(*s))
            if (!count.count(t)) option(t, t + "  0", 0);
    if (first) {
        maiz::dim_wrapped(none);
        return;
    }
    if (!c.task_filter.empty() || !c.task_exclude.empty()) {
        if (ImGui::SmallButton(ICON_FA_XMARK "  Clear the filter")) c.task_filter.clear(), c.task_exclude.clear();
    } else {
        maiz::dim_wrapped(small ? "Click a tag to show only tasks with it; again to hide them."
                                : "Tap a tag to show only tasks with it; tap again to hide them.");
    }
}

bool CalUi::task_passes(const CalUi& c, const maiz::SceneNode& n) {
    for (const auto& t : c.task_filter)
        if (!tk::tagged(n, t.c_str())) return false;
    for (const auto& t : c.task_exclude)
        if (tk::tagged(n, t.c_str())) return false;
    return true;
}

void CalUi::task_buckets(const HormigaApp& app, const CalUi& c, const std::vector<const maiz::SceneNode*>& all,
                         long long today, std::vector<const maiz::SceneNode*> (&by)[5]) {
    for (auto& list : by) list.clear();
    for (const maiz::SceneNode* n : all)
        if (task_passes(c, *n)) by[(int)tk::bucket(*n, today)].push_back(n);
    for (int b = 0; b < 5; ++b) {
        auto& list = by[b];
        std::stable_sort(list.begin(), list.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            const std::string da = field(*a, "date"), db = field(*b, "date");
            if (da != db) return da < db;
            return field(*a, "start_time") < field(*b, "start_time");
        });
        if (b != (int)tk::Bucket::Done) hormiga::priority::sort(app.scene, list); // the ordered first
    }
}

void CalUi::order_row(HormigaApp& app, Frame& f, const std::vector<const maiz::SceneNode*>& list, std::size_t i,
                      float h, float dp, bool phone) {
    const maiz::SceneNode& n = *list[i];
    const long long today = hormiga::today_days();
    ImGui::PushID(n.name.c_str());
    const ImVec2 r0 = ImGui::GetCursorScreenPos();
    const float W = ImGui::GetContentRegionAvail().x;
    const float bw = phone ? 44.0f * dp : ImGui::GetFrameHeight() * 1.2f; // a finger's width on a phone
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r0, ImVec2(r0.x + W, r0.y + h - 2.0f * dp), ImGui::GetColorU32(ImGuiCol_FrameBg), 6.0f * dp);
    const auto w = hormiga::priority::weight_of(app.scene, n.name);
    const char* grip = ICON_FA_GRIP_LINES;
    const float gy = r0.y + (h - ImGui::GetFontSize()) * 0.5f;
    dl->AddText(ImVec2(r0.x + 8.0f * dp, gy), ImGui::GetColorU32(w ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled), grip);
    const float tx = r0.x + 8.0f * dp + ImGui::CalcTextSize(grip).x + 10.0f * dp;
    dl->PushClipRect(ImVec2(tx, r0.y), ImVec2(r0.x + W - 2 * bw - 8.0f * dp, r0.y + h), true);
    const std::string title = title_of(n);
    const float ty = r0.y + h * 0.5f - ImGui::GetFontSize() * 1.05f;
    dl->AddText(ImVec2(tx, ty), ImGui::GetColorU32(ImGuiCol_Text), title.empty() ? "(no title)" : title.c_str());
    long long day = 0;
    std::string sub = tk::day_of(n, day) ? day_word(day, today) : std::string("No day");
    if (!w) sub += "   not ordered yet";
    dl->AddText(ImVec2(tx, ty + ImGui::GetFontSize() * 1.25f), ImGui::GetColorU32(ImGuiCol_TextDisabled), sub.c_str());
    dl->PopClipRect();
    auto move = [&](std::size_t to) {
        std::vector<std::string> names;
        names.reserve(list.size());
        for (const auto* p : list) names.push_back(p->name);
        const auto cmds = hormiga::priority::move_commands(app.scene, names, i, to);
        if (!cmds.empty()) f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
    };
    ImGui::SetCursorScreenPos(ImVec2(r0.x + W - 2 * bw - 4.0f * dp, r0.y + (h - bw) * 0.5f - 1.0f * dp));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::BeginDisabled(i == 0);
    if (ImGui::Button(ICON_FA_ARROW_UP "##up", ImVec2(bw, bw))) move(i - 1);
    ImGui::EndDisabled();
    if (!phone && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) ImGui::SetTooltip("Higher");
    ImGui::SameLine(0, 2.0f * dp);
    ImGui::BeginDisabled(i + 1 >= list.size());
    if (ImGui::Button(ICON_FA_ARROW_DOWN "##down", ImVec2(bw, bw))) move(i + 1);
    ImGui::EndDisabled();
    if (!phone && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) ImGui::SetTooltip("Lower");
    ImGui::PopStyleColor();
    ImGui::SetCursorScreenPos(ImVec2(r0.x, r0.y + h));
    ImGui::Dummy(ImVec2(W, 0));
    ImGui::PopID();
}

/* ── THE LIST ─────────────────────────────────────────────────────────────── */
void CalUi::tasks_screen(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    if (f.route.rfind("evolve:", 0) == 0 || f.route == "trash") return; // the shell routes those
    const float dp = ph.dp;
    const long long today = hormiga::today_days();

    /* One line adds one, on the selected layers, with no day: the author
     * (2026-12-18) took the Someday / Today / Tomorrow chips away. A day is
     * given on the task's page, or by dragging it onto the calendar. */
    ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Add").x - ImGui::GetStyle().FramePadding.x * 2 - ImGui::GetStyle().ItemSpacing.x);
    const bool go = ImGui::InputTextWithHint("##task-quick", "Add a task: Call the venue", c.task_quick,
                                             sizeof c.task_quick, ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Go);
    ImGui::SameLine();
    if ((ImGui::Button("Add") || go) && c.task_quick[0]) {
        if (!make(app, c, true, -1, -1, -1, c.task_quick, c.into).empty()) {
            c.task_quick[0] = 0;
            c.fresh.clear(); // titled: it stays
        }
    }

    /* ORDER and FILTER (round three: "a 'filter' button"; 2026-12-18: negate
     * filters, and Order mode). Read after the add: make() dispatched at once,
     * and a list of nodes taken before it would point at freed ones. */
    const auto ls = layers(app, c);
    const std::vector<const maiz::SceneNode*>& all = app.task_list();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled(c.task_order ? "Move them up and down" : "");
    task_tools(c);
    if (c.filter_open) task_filter_chips(c, ls, all, false, "No task has a tag yet. Swipe one left and Edit it to give it some.");

    std::vector<const maiz::SceneNode*> by[5];
    task_buckets(app, c, all, today, by);

    const float row_h = 56.0f * dp, box_w = 44.0f * dp;
    const std::vector<std::string> actions = {ICON_FA_PEN "  Edit", ICON_FA_SEEDLING "  Evolve", ICON_FA_TRASH_CAN "  Delete"};
    auto row = [&](const maiz::SceneNode& n) {
        const int act = maiz::begin_swipe_row(c.swipe, n.name.c_str(), actions, row_h);
        const bool tapped = ImGui::IsItemDeactivated() && ImGui::GetIO().MouseDragMaxDistanceSqr[0] < 36.0f * dp * dp;
        const ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(r0, r1, ImGui::GetColorU32(ImGui::IsItemActive() ? ImGuiCol_FrameBgActive : ImGuiCol_WindowBg));
        const bool done = tk::is_done(n);
        // the box, drawn: a tap on it ticks
        {
            const float s = ImGui::GetFrameHeight() * 0.8f;
            const ImVec2 b0(r0.x + (box_w - s) * 0.5f, (r0.y + r1.y - s) * 0.5f);
            const ImU32 ink = ImGui::GetColorU32(done ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled);
            if (done) {
                dl->AddRectFilled(b0, ImVec2(b0.x + s, b0.y + s), ink, 4.0f * dp);
                const char* tick = ICON_FA_CHECK;
                const ImVec2 ts = ImGui::CalcTextSize(tick);
                dl->AddText(ImVec2(b0.x + (s - ts.x) * 0.5f, b0.y + (s - ts.y) * 0.5f), IM_COL32_WHITE, tick);
            } else {
                dl->AddRect(b0, ImVec2(b0.x + s, b0.y + s), ink, 4.0f * dp, 0, 2.0f * dp);
            }
        }
        const float tx = r0.x + box_w;
        const std::string title = title_of(n);
        const ImU32 ink = ImGui::GetColorU32(done ? ImGuiCol_TextDisabled : ImGuiCol_Text);
        const float ty = r0.y + 7.0f * dp;
        dl->PushClipRect(ImVec2(tx, r0.y), r1, true);
        dl->AddText(ImVec2(tx, ty), ink, title.empty() ? "(no title)" : title.c_str());
        if (done) {
            const float w = ImGui::CalcTextSize(title.c_str()).x, my = ty + ImGui::GetFontSize() * 0.55f;
            dl->AddLine(ImVec2(tx, my), ImVec2(tx + w, my), ink, 1.5f * dp);
        }
        long long day = 0;
        std::string sub = tk::day_of(n, day) ? day_word(day, today) : std::string("Someday");
        if (const std::string t = field(n, "start_time"); !t.empty()) sub += "  " + t;
        if (!field(n, "rrule").empty()) sub += "  " ICON_FA_REPEAT;
        const tk::Phase phase = tk::phase_of(n);
        if (phase == tk::Phase::Started || phase == tk::Phase::Rethinking) sub += std::string("   ") + tk::phase_label(phase);
        if (const auto parts = tk::parts_of(app.scene, n); !parts.empty()) {
            int got = 0;
            for (const auto* p : parts) got += tk::is_done(*p);
            sub += "   " + std::to_string(got) + "/" + std::to_string(parts.size()) + " parts";
        }
        if (const maiz::SceneNode* whole = tk::whole_of(app.scene, n)) sub += "   " ICON_FA_ARROW_LEFT " " + title_of(*whole);
        if (!tk::is_private(n)) sub += "   " ICON_FA_CALENDAR_DAYS;
        const bool overdue = !done && tk::day_of(n, day) && day < today;
        const float sy = ty + ImGui::GetFontSize() * 1.35f;
        dl->AddText(ImVec2(tx, sy), overdue ? IM_COL32(214, 84, 64, 255) : ImGui::GetColorU32(ImGuiCol_TextDisabled),
                    sub.c_str());
        // its layers and tags, small, after the line ("a task's subtitle should have little tags in them")
        tag_pills(dl, ls, n, tx + ImGui::CalcTextSize(sub.c_str()).x + 8.0f * dp, sy - 1.0f * dp, r1.x - 4.0f * dp, dp);
        dl->PopClipRect();
        ImGui::SetCursorScreenPos(ImVec2(ImGui::GetWindowPos().x + ImGui::GetStyle().WindowPadding.x, r1.y));
        maiz::end_swipe_row(c.swipe);
        if (act == 0) {
            c.edit_task = n.name;
            c.edit_focus = true;
            std::snprintf(c.edit_title, sizeof c.edit_title, "%s", title.c_str());
            c.edit_tags = n.tags; // the field shows only a person's own (calapp_tags.cpp)
            std::snprintf(c.edit_notes.data(), c.edit_notes.size(), "%s", field(n, notes_field(n).c_str()).c_str());
        } else if (act == 1) {
            c.evolving.clear(); // the page loads it
            f.stack->push("evolve:" + n.name);
        } else if (act == 2) {
            to_trash(app, ph, f, n);
        } else if (tapped && c.swipe.open_id.empty()) {
            if (ImGui::GetIO().MousePos.x < tx) f.out.push_back(app.task_done_batch(n, !done));
            else f.stack->push("detail:" + n.name);
        }
    };

    bool any = false;
    for (const tk::Bucket b : {tk::Bucket::Overdue, tk::Bucket::Today, tk::Bucket::Upcoming, tk::Bucket::Someday}) {
        const auto& list = by[(int)b];
        if (list.empty()) continue;
        any = true;
        ImGui::SeparatorText((std::string(tk::bucket_label(b)) + "  " + std::to_string(list.size())).c_str());
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (c.task_order) order_row(app, f, list, i, row_h, dp, true);
            else row(*list[i]);
        }
    }
    if (!any)
        maiz::dim_wrapped(c.task_filter.empty() && c.task_exclude.empty()
                              ? "Nothing to do. Add a task above, or with the +. On the calendar, any event can become "
                                "a task from its page."
                              : "No task passes the filter.");
    else if (c.task_order)
        maiz::dim_wrapped("The arrows move a task within its group; the order is kept with the database, so every "
                          "device sees it. Press Done to go back.");
    else
        maiz::dim_wrapped("Swipe a task left to edit, evolve or delete it. Deleting puts it in the trash; ticking it "
                          "is not deleting it.");

    const auto& done = by[(int)tk::Bucket::Done];
    ImGui::Spacing();
    if (!done.empty() &&
        ImGui::SmallButton(((c.task_show_done ? "Hide done  " : "Show done  ") + std::to_string(done.size())).c_str()))
        c.task_show_done = !c.task_show_done;
    const auto bin = tr::receipts(app.scene);
    if (!bin.empty()) {
        if (!done.empty()) ImGui::SameLine();
        if (ImGui::SmallButton((std::string(ICON_FA_TRASH_CAN "  Trash  ") + std::to_string(bin.size())).c_str()))
            f.stack->push("trash");
    }
    if (c.task_show_done && !done.empty()) {
        ImGui::SeparatorText("Done");
        for (auto it = done.rbegin(); it != done.rend(); ++it) row(**it); // the latest first
    }
    ImGui::Dummy(ImVec2(0, row_h * 1.5f)); // room under the last for the +
}

/* ── EDIT: a sheet ────────────────────────────────────────────────────────── */
void CalUi::edit_sheet(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const maiz::SceneNode* n = app.scene.find(c.edit_task);
    if (!n) {
        c.edit_task.clear();
        return;
    }
    const float dp = ph.dp;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float bottom = vp->WorkPos.y + vp->WorkSize.y - keyboard_cover(ph);
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::Begin("##edit-scrim", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    ImGui::GetWindowDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                              IM_COL32(0, 0, 0, 60));
    ImGui::SetCursorScreenPos(vp->Pos);
    if (ImGui::InvisibleButton("##edit-scrim-b", vp->Size)) c.edit_task.clear();
    ImGui::End();
    if (c.edit_task.empty()) return;

    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, bottom), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 0));
    if (c.edit_focus) ImGui::SetNextWindowFocus(); // once, when it opens (see add_sheet)
    c.edit_focus = false;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f * dp);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f * dp, 12.0f * dp));
    ImGui::Begin("##edit-sheet", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PopStyleVar(2);
    ImGui::TextDisabled(ICON_FA_PEN "  Edit");
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##et", "Title", c.edit_title, sizeof c.edit_title);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    ImGui::PopFont();
    // its tags, as chips, kept here until Save (calapp_tags.cpp)
    if (const std::string ch = tag_field(app, ph, c, f, *n, c.edit_tags); !ch.empty()) {
        const std::string t = ch.substr(1);
        auto it = std::find(c.edit_tags.begin(), c.edit_tags.end(), t);
        if (ch[0] == '+' && it == c.edit_tags.end()) c.edit_tags.push_back(t);
        else if (ch[0] == '-' && it != c.edit_tags.end()) c.edit_tags.erase(it);
    }
    ImGui::InputTextMultiline("##enotes", c.edit_notes.data(), c.edit_notes.size(),
                              ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 4));
    if (!c.edit_notes[0] && !ImGui::IsItemActive()) {
        const ImVec2 r = ImGui::GetItemRectMin();
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(r.x + ImGui::GetStyle().FramePadding.x, r.y + ImGui::GetStyle().FramePadding.y),
            ImGui::GetColorU32(ImGuiCol_TextDisabled), "Notes");
    }
    ImGui::Spacing();
    const float bw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
    if (ImGui::Button("Cancel", ImVec2(bw, 0))) c.edit_task.clear();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
    if (ImGui::Button("Save", ImVec2(bw, 0))) {
        std::vector<std::string> cmds;
        const std::string tf = hormiga::naming::title_field(n->glyph), nf = notes_field(*n);
        const std::string old_title = field(*n, tf.c_str());
        if (old_title != c.edit_title) cmds.push_back("set " + n->name + " " + tf + " " + tk::quoted(c.edit_title));
        if (field(*n, nf.c_str()) != c.edit_notes.data()) cmds.push_back(tk::set_text(n->name, nf, c.edit_notes.data()));
        const auto& was = n->tags;
        const auto& now = c.edit_tags;
        std::string tag;
        for (const auto& t : now)
            if (std::find(was.begin(), was.end(), t) == was.end()) tag += " +" + t;
        for (const auto& t : was)
            if (std::find(now.begin(), now.end(), t) == now.end()) tag += " -" + t;
        if (!tag.empty()) cmds.push_back("tag " + n->name + tag);
        if (old_title != c.edit_title && !old_title.empty())
            cmds.push_back(tk::history_add(*n, tk::history_line(hormiga::local_stamp(), "renamed",
                                                                 old_title + " -> " + c.edit_title)));
        if (!cmds.empty()) f.out.push_back(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds));
        c.edit_task.clear();
    }
    ImGui::PopStyleColor(2);
    ImGui::End();
}

/* ── EVOLVE ───────────────────────────────────────────────────────────────── */
void CalUi::evolve_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n) {
    const float dp = ph.dp;
    const std::string tf = hormiga::naming::title_field(n.glyph);
    const auto parts = tk::parts_of(app.scene, n);
    if (c.evolving != n.name) {
        c.evolving = n.name;
        std::snprintf(c.evo_title, sizeof c.evo_title, "%s", field(n, tf.c_str()).c_str());
        c.evo_note[0] = 0;
        c.evo_parts[0] = 0;
        c.evo_drop.clear();
        const tk::Phase p = tk::phase_of(n);
        c.evo_phase = p == tk::Phase::Done ? 1 : (int)p;
    }
    maiz::dim_wrapped("Evolving keeps what it was. Rename it, say what changed, give it parts (a list pasted here "
                      "becomes one part a line), drop the parts that no longer fit.");
    ImGui::SeparatorText("What it becomes");
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##evt", "Its title", c.evo_title, sizeof c.evo_title);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    ImGui::PopFont();
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##evn", "What changed (got the list; needs a band)", c.evo_note, sizeof c.evo_note);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);

    if (!parts.empty()) {
        ImGui::SeparatorText("Its parts");
        for (const auto* p : parts) {
            ImGui::PushID(p->name.c_str());
            bool keep = !c.evo_drop.count(p->name);
            if (ImGui::Checkbox("##keep", &keep)) {
                if (keep) c.evo_drop.erase(p->name);
                else c.evo_drop.insert(p->name);
            }
            ImGui::SameLine();
            const std::string t = title_of(*p) + (tk::is_done(*p) ? "   " ICON_FA_CHECK " done" : "");
            if (keep) ImGui::TextUnformatted(t.c_str());
            else ImGui::TextDisabled("%s   (dropped)", t.c_str());
            ImGui::PopID();
        }
    }
    ImGui::SeparatorText("New parts, one a line");
    ImGui::InputTextMultiline("##evp", c.evo_parts, sizeof c.evo_parts, ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 5));
    ImGui::SeparatorText("Then it is");
    maiz::segmented("##evph", {"Not started", "In progress", "Rethinking"}, c.evo_phase);

    ImGui::Spacing();
    const auto fresh_parts = new_parts(app, c.evo_parts);
    const bool renamed = !std::string(c.evo_title).empty() && field(n, tf.c_str()) != c.evo_title;
    const bool changes = renamed || c.evo_note[0] || !fresh_parts.empty() || !c.evo_drop.empty() ||
                         c.evo_phase != (int)tk::phase_of(n);
    ImGui::BeginDisabled(!changes);
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
    if (ImGui::Button(ICON_FA_SEEDLING "  Evolve it", ImVec2(-FLT_MIN, 0))) {
        const std::string now = hormiga::local_stamp();
        tk::Evolution e;
        e.title = c.evo_title;
        e.note = c.evo_note;
        e.phase = (tk::Phase)c.evo_phase;
        e.parts = fresh_parts;
        std::vector<std::string> trash;
        for (const auto* p : parts)
            if (c.evo_drop.count(p->name)) {
                e.dropped.push_back(title_of(*p));
                for (auto& cmd : tr::trash_commands(app.scene, *p, app.mint_name(tr::kGlyph) + "-" + p->name,
                                                    title_of(*p), now, false))
                    trash.push_back(std::move(cmd));
            }
        auto cmds = tk::evolve_commands(n, tf, e, now);
        cmds.insert(cmds.end(), trash.begin(), trash.end());
        f.out.push_back(maiz::compile_commit(cmds));
        maiz::show_snackbar(ph.snack, "Evolved", "UNDO");
        c.evolving.clear();
        f.stack->pop();
    }
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();

    /* HOW IT GOT HERE: its moments and its parts', newest first, each with the
     * time since the one before — when it was made, split, rethought, what was
     * done when, and how long the whole took. */
    struct Line {
        long long at;
        std::string when, who, what, detail;
    };
    std::vector<Line> lines;
    for (const auto& m : tk::history_of(n)) lines.push_back({tk::moment_minutes(m.when), m.when, "", m.what, m.detail});
    for (const auto* p : parts)
        for (const auto& m : tk::history_of(*p))
            if (m.what != "made") lines.push_back({tk::moment_minutes(m.when), m.when, title_of(*p), m.what, m.detail});
    std::stable_sort(lines.begin(), lines.end(), [](const Line& a, const Line& b) { return a.at < b.at; });
    ImGui::SeparatorText("How it got here");
    if (lines.empty()) {
        maiz::dim_wrapped("Nothing recorded yet: things made from now on keep their story.");
        return;
    }
    {
        const long long first = lines.front().at, last = lines.back().at;
        if (first >= 0 && last > first)
            ImGui::TextDisabled("%s from the first moment to the last", tk::gap_label(last - first).c_str());
    }
    const long long today = hormiga::today_days();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (std::size_t i = lines.size(); i-- > 0;) {
        const Line& L = lines[i];
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float x = p.x + 8.0f * dp;
        dl->AddCircleFilled(ImVec2(x, p.y + ImGui::GetFontSize() * 0.6f), 4.0f * dp,
                            ImGui::GetColorU32(L.who.empty() ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled));
        if (i) dl->AddLine(ImVec2(x, p.y + ImGui::GetFontSize() * 1.1f), ImVec2(x, p.y + ImGui::GetFontSize() * 3.4f),
                           ImGui::GetColorU32(ImGuiCol_Border), 1.5f * dp);
        ImGui::Indent(22.0f * dp);
        std::string head = (L.who.empty() ? "" : L.who + ": ") + L.what;
        if (!L.detail.empty()) head += "  " + L.detail;
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(head.c_str());
        ImGui::PopTextWrapPos();
        std::string sub = moment_label(L.when, today, app.clock24);
        if (i && L.at >= 0 && lines[i - 1].at >= 0 && L.at > lines[i - 1].at)
            sub += "   · " + tk::gap_label(L.at - lines[i - 1].at) + " later";
        ImGui::TextDisabled("%s", sub.c_str());
        ImGui::Unindent(22.0f * dp);
        ImGui::Spacing();
    }
}

/* ── THE TRASH ────────────────────────────────────────────────────────────── */
void CalUi::trash_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const auto bin = tr::receipts(app.scene);
    if (bin.empty()) {
        maiz::dim_wrapped("The trash is empty. What is deleted waits here until it is restored or deleted forever.");
        return;
    }
    maiz::dim_wrapped("Deleted things wait here. Restore brings one back as it was, its links and its story too.");
    const long long today = hormiga::today_days();
    for (const maiz::SceneNode* r : bin) {
        ImGui::PushID(r->name.c_str());
        ImGui::Separator();
        const std::string was = field(*r, "was");
        ImGui::TextUnformatted(field(*r, "title").c_str());
        ImGui::TextDisabled("%s   deleted %s", was == "task" ? "a task" : was == "event" ? "an event" : was.c_str(),
                            moment_label(field(*r, "trashed_at"), today, app.clock24).c_str());
        if (ImGui::SmallButton(ICON_FA_TRASH_CAN_ARROW_UP "  Restore")) {
            std::string why;
            const auto cmds = tr::restore_commands(app.scene, *r, hormiga::local_stamp(), &why);
            if (cmds.empty()) app.toast(why, true);
            else {
                f.out.push_back(maiz::compile_commit(cmds));
                maiz::show_snackbar(ph.snack, "Restored " + field(*r, "title"), "UNDO");
            }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(ICON_FA_XMARK "  Delete forever")) {
            f.out.push_back("rm " + r->name);
            maiz::show_snackbar(ph.snack, "Deleted forever", "UNDO");
        }
        ImGui::PopID();
    }
    ImGui::Separator();
    ImGui::Spacing();
    if (c.trash_confirm_empty) {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(190, 60, 50, 255));
        if (ImGui::Button((std::string(ICON_FA_TRASH "  Delete all ") + std::to_string(bin.size()) + " forever").c_str(),
                          ImVec2(-FLT_MIN, 0))) {
            std::vector<std::string> cmds;
            for (const auto* r : bin) cmds.push_back("rm " + r->name);
            f.out.push_back(maiz::compile_commit(cmds));
            c.trash_confirm_empty = false;
            maiz::show_snackbar(ph.snack, "The trash is empty", "UNDO");
        }
        ImGui::PopStyleColor();
        if (ImGui::Button("Keep them", ImVec2(-FLT_MIN, 0))) c.trash_confirm_empty = false;
    } else if (ImGui::Button(ICON_FA_TRASH "  Empty the trash", ImVec2(-FLT_MIN, 0))) {
        c.trash_confirm_empty = true;
    }
    (void)ph;
}
