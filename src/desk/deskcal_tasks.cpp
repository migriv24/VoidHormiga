/* desk/deskcal_tasks.cpp — Hormiga Calendar's Tasks pane and quick popover on
 * a desktop (2026-12-07).
 *
 * The author: "mostly tasks, as tasks are unique and not really on the current
 * hormiga desktop thing". So on a desktop Tasks is not a screen you go to but a
 * pane BESIDE the calendar, the way a desktop calendar keeps its to-do list:
 *
 *   a line to add one      Enter adds it (someday, today or tomorrow, as the
 *                          chips say), on the layers selected in the sidebar
 *   the list               overdue, today, coming up, someday; done, on asking
 *   a row                  its box ticks it; a click opens its page in the panel
 *                          (the phone's Edit is that page: title, tags, notes);
 *                          on hover, Evolve and Delete; a right click, the rest
 *   drag a row             onto a day or an hour of the calendar: planned there
 *
 * The swipe is the phone's gesture for the same three actions (calapp_tasks.cpp);
 * a pointer has hover and a right button instead. Deleting is not finishing,
 * here as there: Delete sends it to the Trash. What a task is, its phases, its
 * history and evolving it are the phone's, unchanged (domain/tasks.hpp, the
 * Evolve page).
 *
 * The quick popover is the phone's quick sheet (calapp_add.cpp) where the
 * pointer is: title, event or task, when (times typed, or the block drawn), its
 * layers, Save / More... Nothing is written until Save. */
#include "desk/deskcal.hpp"

#include "domain/date_query.hpp"
#include "domain/trash.hpp"

#include <cfloat>
#include <map>

using namespace hormiga::phone;
using DeskCal = HormigaApp::DeskCal;
using hormiga::phone::cal::Layer;
namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;

namespace {

std::string field(const maiz::SceneNode& n, const char* k) { return hormiga::temper::field_value(n, k); }

std::string day_word(long long day, long long today) {
    if (day == today) return "Today";
    if (day == today + 1) return "Tomorrow";
    if (day == today - 1) return "Yesterday";
    const tl::Ymd d = tl::ymd_of(day);
    return std::string(tl::weekday_short(tl::weekday(day))) + " " + std::to_string(d.d) + " " + tl::month_short(d.m);
}

ImU32 ink_on(ImU32 c) {
    const float r = (float)(c & 0xff), g = (float)((c >> 8) & 0xff), b = (float)((c >> 16) & 0xff);
    return 0.299f * r + 0.587f * g + 0.114f * b > 160.0f ? IM_COL32(20, 20, 24, 255) : IM_COL32(255, 255, 255, 255);
}

} // namespace

/* ── THE TASKS PANE ───────────────────────────────────────────────────────── */
void DeskCal::tasks_pane(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    PhoneUi& ph = d.ph;
    const long long today = hormiga::today_days();
    // the head
    int open_count = 0;
    for (const maiz::SceneNode* n : app.task_list()) open_count += !tk::is_done(*n);
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(ICON_FA_LIST_CHECK "  Tasks");
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%d to do", open_count);
    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::GetFrameHeight());
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    if (ImGui::Button(ICON_FA_XMARK "##hide-tasks", ImVec2(ImGui::GetFrameHeight(), 0))) d.tasks = false, save_prefs(d);
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Hide Tasks  (Ctrl+T)");

    // one line adds one: to the day the chips say, on the selected layers
    static const char* kWhen[] = {"Someday", "Today", "Tomorrow"};
    const float add_w = ImGui::CalcTextSize("Add").x + ImGui::GetStyle().FramePadding.x * 2;
    ImGui::SetNextItemWidth(-add_w - ImGui::GetStyle().ItemSpacing.x);
    const bool go_add = ImGui::InputTextWithHint("##task-quick", ICON_FA_PLUS "  Add a task, Enter to keep it", c.task_quick,
                                                 sizeof c.task_quick, ImGuiInputTextFlags_EnterReturnsTrue);
    if (go_add) ImGui::SetKeyboardFocusHere(-1); // stay in the line: the next one is typed straight after
    ImGui::SameLine();
    if ((ImGui::Button("Add") || go_add) && c.task_quick[0]) {
        const long long day = c.task_when == 0 ? -1 : today + (c.task_when == 2 ? 1 : 0);
        if (!CalUi::make(app, c, true, day, -1, -1, c.task_quick, c.into).empty()) {
            c.task_quick[0] = 0;
            c.fresh.clear(); // titled: it stays
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (i) ImGui::SameLine(0, 4);
        const bool on = c.task_when == i;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(kWhen[i])) c.task_when = i;
        if (on) ImGui::PopStyleColor();
    }
    /* READ AFTER THE ADD: adding dispatches at once (CalUi::make), the scene is
     * reprojected, and a list of its nodes taken before would point at freed
     * ones (found driving it: the second task typed crashed the app). */
    const auto ls = CalUi::layers(app, c);
    const std::vector<const maiz::SceneNode*>& all = app.task_list();
    // FILTER: the layers and tags the tasks carry, as the phone's Tasks has (round three)
    {
        const std::string label = c.task_filter.empty() ? std::string(ICON_FA_FILTER "  Filter")
                                                        : std::string(ICON_FA_FILTER "  Filter \xc2\xb7 ") + std::to_string(c.task_filter.size());
        const float w = ImGui::CalcTextSize(label.c_str()).x + ImGui::GetStyle().FramePadding.x * 2;
        ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - w));
        const bool lit = c.filter_open || !c.task_filter.empty();
        if (lit) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(label.c_str())) c.filter_open = !c.filter_open;
        if (lit) ImGui::PopStyleColor();
    }
    if (c.filter_open) {
        std::map<std::string, int> count;
        for (const maiz::SceneNode* n : all)
            for (const auto& t : n->tags) ++count[t];
        const ImGuiStyle& st = ImGui::GetStyle();
        const float right = ImGui::GetWindowPos().x + ImGui::GetContentRegionMax().x;
        bool first = true;
        auto option = [&](const std::string& tag, const std::string& label, ImU32 col) {
            const bool on = c.task_filter.count(tag) > 0;
            const std::string text = (on ? ICON_FA_CHECK "  " : "") + label;
            const float w = ImGui::CalcTextSize(text.c_str()).x + st.FramePadding.x * 2;
            if (!first && ImGui::GetItemRectMax().x + st.ItemSpacing.x + w < right) ImGui::SameLine();
            first = false;
            ImGui::PushStyleColor(ImGuiCol_Button, on ? (col ? col : ImGui::GetColorU32(ImGuiCol_CheckMark)) : ImGui::GetColorU32(ImGuiCol_FrameBg));
            ImGui::PushStyleColor(ImGuiCol_Text, on ? IM_COL32_WHITE : col ? col : ImGui::GetColorU32(ImGuiCol_Text));
            ImGui::PushID(tag.c_str());
            if (ImGui::SmallButton(text.c_str())) {
                if (on) c.task_filter.erase(tag);
                else c.task_filter.insert(tag);
            }
            ImGui::PopID();
            ImGui::PopStyleColor(2);
        };
        for (const auto& L : ls)
            if (hormiga::phone::cal::simple_tag(L.filter) && count.count(L.filter)) option(L.filter, L.title, L.col);
        for (const auto& [t, k] : count)
            if (CalUi::shown_tag(ls, t)) option(t, t + "  " + std::to_string(k), 0);
        if (first) maiz::dim_wrapped("No task has a tag yet. Open one to give it some.");
        else if (!c.task_filter.empty() && ImGui::SmallButton(ICON_FA_XMARK "  Clear the filter")) c.task_filter.clear();
    }
    auto passes = [&](const maiz::SceneNode& n) {
        for (const auto& t : c.task_filter)
            if (!tk::tagged(n, t.c_str())) return false;
        return true;
    };
    std::vector<const maiz::SceneNode*> by[5];
    for (const maiz::SceneNode* n : all)
        if (passes(*n)) by[(int)tk::bucket(*n, today)].push_back(n);
    for (auto& list : by)
        std::stable_sort(list.begin(), list.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            const std::string da = field(*a, "date"), db = field(*b, "date");
            if (da != db) return da < db;
            return field(*a, "start_time") < field(*b, "start_time");
        });
    ImGui::Separator();

    // ── the list ─────────────────────────────────────────────────────────────
    ImGui::BeginChild("##task-list", ImVec2(0, 0), ImGuiChildFlags_None);
    CalUi::pin_sideways();
    const ImGuiIO& io = ImGui::GetIO();
    const float rh = ImGui::GetFontSize() * 2.75f, box_w = 30.0f;
    std::string hovered_now;
    auto row = [&](const maiz::SceneNode& n) {
        ImGui::PushID(n.name.c_str());
        const bool done = tk::is_done(n);
        const std::string title = title_of(n);
        const ImVec2 r0 = ImGui::GetCursorScreenPos();
        const float W = ImGui::GetContentRegionAvail().x;
        const ImVec2 r1(r0.x + W, r0.y + rh);
        ImGui::SetNextItemAllowOverlap(); // the hover buttons drawn over it take their own clicks
        const bool hit = ImGui::InvisibleButton("##row", ImVec2(W, rh));
        const bool hov = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem);
        if (hov) hovered_now = n.name;
        // drag it onto the calendar to plan it
        if (!done && ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
            ImGui::SetDragDropPayload(kDeskTaskDrag, n.name.c_str(), n.name.size() + 1);
            ImGui::Text(ICON_FA_CALENDAR_PLUS "  %s", title.empty() ? "(no title)" : title.c_str());
            ImGui::TextDisabled("Drop it on a day, or an hour");
            ImGui::EndDragDropSource();
        }
        const bool clicked = hit && io.MouseDragMaxDistanceSqr[0] < 16.0f;
        // a right click: everything a task can be told
        if (ImGui::BeginPopupContextItem("##ctx")) {
            if (ImGui::MenuItem(ICON_FA_PEN "  Open")) open(d, f, n.name);
            if (ImGui::MenuItem(done ? ICON_FA_SQUARE "  Not done" : ICON_FA_SQUARE_CHECK "  Done"))
                f.out.push_back(app.task_done_batch(n, !done));
            if (!done) {
                ImGui::Separator();
                if (ImGui::MenuItem(ICON_FA_CALENDAR_DAY "  Today")) plan_task(app, d, f, n.name, today, -1);
                if (ImGui::MenuItem(ICON_FA_CALENDAR_DAY "  Tomorrow")) plan_task(app, d, f, n.name, today + 1, -1);
                if (ImGui::MenuItem(ICON_FA_CLOUD "  Someday"))
                    f.out.push_back(maiz::compile_commit({"set " + n.name + " date \"\"", "set " + n.name + " end_date \"\"",
                                                          "set " + n.name + " start_time \"\"",
                                                          "set " + n.name + " end_time \"\""}));
            }
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_SEEDLING "  Evolve...")) {
                c.evolving.clear(); // the page loads it
                f.stack->reset();
                f.stack->push("evolve:" + n.name);
            }
            if (ImGui::MenuItem(ICON_FA_TRASH_CAN "  Delete")) CalUi::to_trash(app, ph, f, n);
            ImGui::EndPopup();
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const bool sel = d.selected == n.name;
        if (sel || hov)
            dl->AddRectFilled(r0, r1, ImGui::GetColorU32(sel ? ImGuiCol_Header : ImGuiCol_HeaderHovered), 5.0f);
        // the box: a click on it ticks
        const float s = ImGui::GetFontSize() * 1.05f;
        const ImVec2 b0(r0.x + (box_w - s) * 0.5f + 2.0f, r0.y + 7.0f);
        const bool over_box = hov && io.MousePos.x < r0.x + box_w;
        const ImU32 box_ink = ImGui::GetColorU32(done || over_box ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled);
        if (done) {
            dl->AddRectFilled(b0, ImVec2(b0.x + s, b0.y + s), box_ink, 4.0f);
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 0.8f);
            const ImVec2 ts = ImGui::CalcTextSize(ICON_FA_CHECK);
            dl->AddText(ImVec2(b0.x + (s - ts.x) * 0.5f, b0.y + (s - ts.y) * 0.5f), IM_COL32_WHITE, ICON_FA_CHECK);
            ImGui::PopFont();
        } else {
            dl->AddRect(b0, ImVec2(b0.x + s, b0.y + s), box_ink, 4.0f, 0, 1.8f);
        }
        if (over_box) ImGui::SetTooltip(done ? "Not done yet" : "Done");
        // its title, then a line: when, its phase, its parts, its layers and tags
        const float tx = r0.x + box_w + 6.0f, ty = r0.y + 5.0f;
        const float buttons_w = hov ? 2 * ImGui::GetFrameHeight() + 8.0f : 0.0f;
        dl->PushClipRect(ImVec2(tx, r0.y), ImVec2(r1.x - buttons_w, r1.y), true);
        const ImU32 ink = ImGui::GetColorU32(done ? ImGuiCol_TextDisabled : ImGuiCol_Text);
        dl->AddText(ImVec2(tx, ty), ink, title.empty() ? "(no title)" : title.c_str());
        if (done) {
            const float w = ImGui::CalcTextSize(title.c_str()).x, my = ty + ImGui::GetFontSize() * 0.55f;
            dl->AddLine(ImVec2(tx, my), ImVec2(tx + w, my), ink, 1.4f);
        }
        long long day = 0;
        std::string sub = tk::day_of(n, day) ? day_word(day, today) : std::string("Someday");
        if (const int t = tl::parse_minutes(field(n, "start_time")); t >= 0) sub += "  " + tl::clock_label(t, app.clock24);
        if (!field(n, "rrule").empty()) sub += "  " ICON_FA_REPEAT;
        const tk::Phase phase = tk::phase_of(n);
        if (phase == tk::Phase::Started || phase == tk::Phase::Rethinking) sub += std::string("   ") + tk::phase_label(phase);
        if (const auto parts = tk::parts_of(app.scene, n); !parts.empty()) {
            int got = 0;
            for (const auto* p : parts) got += tk::is_done(*p);
            sub += "   " + std::to_string(got) + "/" + std::to_string(parts.size()) + " parts";
        }
        if (const maiz::SceneNode* whole = tk::whole_of(app.scene, n)) sub += "   " ICON_FA_ARROW_LEFT " " + title_of(*whole);
        const bool overdue = !done && tk::day_of(n, day) && day < today;
        const float sy = ty + ImGui::GetFontSize() * 1.3f;
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 0.9f);
        dl->AddText(ImVec2(tx, sy), overdue ? IM_COL32(214, 84, 64, 255) : ImGui::GetColorU32(ImGuiCol_TextDisabled), sub.c_str());
        const float sw = ImGui::CalcTextSize(sub.c_str()).x;
        ImGui::PopFont();
        CalUi::tag_pills(dl, ls, n, tx + sw + 8.0f, sy - 1.0f, r1.x - buttons_w - 4.0f, 1.0f);
        dl->PopClipRect();
        // on hover: Evolve and Delete (Edit is the row itself)
        bool acted = false;
        if (hov) {
            const float bw = ImGui::GetFrameHeight();
            ImGui::SetCursorScreenPos(ImVec2(r1.x - 2 * bw - 6.0f, r0.y + (rh - bw) * 0.5f));
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (ImGui::Button(ICON_FA_SEEDLING "##evolve", ImVec2(bw, bw))) {
                c.evolving.clear();
                f.stack->reset();
                f.stack->push("evolve:" + n.name);
                acted = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Evolve: what it becomes, and how it got here");
            ImGui::SameLine(0, 2);
            if (ImGui::Button(ICON_FA_TRASH_CAN "##delete", ImVec2(bw, bw))) {
                CalUi::to_trash(app, ph, f, n);
                acted = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Delete: to the Trash (ticking it is not deleting it)");
            ImGui::PopStyleColor();
        }
        ImGui::SetCursorScreenPos(ImVec2(r0.x, r1.y + 2.0f));
        ImGui::Dummy(ImVec2(W, 0));
        if (clicked && !acted) {
            if (io.MousePos.x < r0.x + box_w) f.out.push_back(app.task_done_batch(n, !done));
            else open(d, f, n.name);
        }
        ImGui::PopID();
    };

    bool any = false;
    for (const tk::Bucket b : {tk::Bucket::Overdue, tk::Bucket::Today, tk::Bucket::Upcoming, tk::Bucket::Someday}) {
        const auto& list = by[(int)b];
        if (list.empty()) continue;
        any = true;
        ImGui::SeparatorText((std::string(tk::bucket_label(b)) + "  " + std::to_string(list.size())).c_str());
        for (const maiz::SceneNode* n : list) row(*n);
    }
    if (!any)
        maiz::dim_wrapped("Nothing to do. Add a task above, or press Shift+C. Any event can become a task from its page.");
    const auto& done = by[(int)tk::Bucket::Done];
    ImGui::Spacing();
    if (!done.empty() &&
        ImGui::SmallButton(((c.task_show_done ? "Hide done  " : "Show done  ") + std::to_string(done.size())).c_str()))
        c.task_show_done = !c.task_show_done;
    if (const auto bin = hormiga::trash::receipts(app.scene); !bin.empty()) {
        if (!done.empty()) ImGui::SameLine();
        if (ImGui::SmallButton((std::string(ICON_FA_TRASH_CAN "  Trash  ") + std::to_string(bin.size())).c_str())) {
            f.stack->reset();
            f.stack->push("trash");
        }
    }
    if (c.task_show_done && !done.empty()) {
        ImGui::SeparatorText("Done");
        for (auto it = done.rbegin(); it != done.rend(); ++it) row(**it); // the latest first
    }
    if (any) {
        ImGui::Spacing();
        maiz::dim_wrapped("Drag a task onto a day or an hour to plan it. Right-click one for more.");
    }
    d.hover_task = hovered_now;
    ImGui::EndChild();
}

/* ── THE QUICK POPOVER ────────────────────────────────────────────────────── */
void DeskCal::open_add(DeskCal& d, bool task, long long day, int t0, int t1, ImVec2 at, long long last) {
    CalUi::open_add(d.cal(), task, day, t0, t1);
    d.add_at = at;
    d.add_last = last > day ? last : -1;
    d.add_frames = 0;
    d.add_start[0] = d.add_end[0] = 0;
}

void DeskCal::add_popover(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    if (d.add_frames == 0 && c.add.t0 >= 0) { // the times as a person types them
        std::snprintf(d.add_start, sizeof d.add_start, "%s", tl::clock_label(c.add.t0, app.clock24).c_str());
        std::snprintf(d.add_end, sizeof d.add_end, "%s", tl::clock_label(std::max(c.add.t1, c.add.t0 + 15), app.clock24).c_str());
    }
    const float w = 380.0f, est_h = 300.0f;
    const ImVec2 pos(std::clamp(d.add_at.x + 14.0f, vp->WorkPos.x + 8.0f, vp->WorkPos.x + vp->WorkSize.x - w - 8.0f),
                     std::clamp(d.add_at.y - 40.0f, vp->WorkPos.y + 8.0f, vp->WorkPos.y + vp->WorkSize.y - est_h - 8.0f));
    ImGui::SetNextWindowPos(pos, ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(w, 0));
    if (d.add_frames == 0) ImGui::SetNextWindowFocus();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::Begin("##desk-add", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PopStyleVar(2);
    const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                                ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

    // ── the title ────────────────────────────────────────────────────────────
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (c.add.focus) {
        ImGui::SetKeyboardFocusHere();
        c.add.focus = false;
    }
    const bool enter = ImGui::InputTextWithHint("##add-title", c.add.task ? "What is to do?" : "Add a title", c.add_title,
                                                sizeof c.add_title, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopFont();

    // ── event or task ────────────────────────────────────────────────────────
    int kind = c.add.task ? 1 : 0;
    if (maiz::segmented("##add-kind", {ICON_FA_CALENDAR_DAY "  Event", ICON_FA_SQUARE_CHECK "  Task"}, kind)) c.add.task = kind == 1;

    // ── when ─────────────────────────────────────────────────────────────────
    const bool span = d.add_last > c.add.day && c.add.day >= 0;
    if (c.add.day >= 0 && !c.add.someday) {
        std::string when = std::string(ICON_FA_CLOCK "  ") + tl::weekday_short(tl::weekday(c.add.day)) + " " +
                           std::to_string(tl::ymd_of(c.add.day).d) + " " + tl::month_short(tl::ymd_of(c.add.day).m);
        if (span) {
            const tl::Ymd e = tl::ymd_of(d.add_last);
            when += " \xe2\x80\x93 " + std::string(tl::weekday_short(tl::weekday(d.add_last))) + " " + std::to_string(e.d) + " " +
                    tl::month_short(e.m) + "   (" + std::to_string(d.add_last - c.add.day + 1) + " days)";
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(when.c_str());
        if (!span && !c.add.all_day && c.add.t0 >= 0) {
            // the times, typed: "9", "9:30", "2pm", "14:00"
            ImGui::SetNextItemWidth(96);
            if (ImGui::InputText("##t0", d.add_start, sizeof d.add_start)) {
                if (const int t = tl::parse_minutes(d.add_start); t >= 0) {
                    const int len = std::max(15, c.add.t1 - c.add.t0);
                    c.add.t0 = t;
                    c.add.t1 = std::min(t + len, 24 * 60 - 1);
                }
            }
            if (ImGui::IsItemDeactivated())
                std::snprintf(d.add_end, sizeof d.add_end, "%s", tl::clock_label(c.add.t1, app.clock24).c_str());
            ImGui::SameLine();
            ImGui::TextUnformatted("\xe2\x80\x93");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(96);
            if (ImGui::InputText("##t1", d.add_end, sizeof d.add_end))
                if (const int t = tl::parse_minutes(d.add_end); t > c.add.t0) c.add.t1 = t;
            ImGui::SameLine();
            const int len = c.add.t1 - c.add.t0; // how long, as a person says it
            if (len > 0)
                ImGui::TextDisabled("%s", len < 60 ? (std::to_string(len) + " min").c_str()
                                          : len % 60 ? (std::to_string(len / 60) + " h " + std::to_string(len % 60) + " min").c_str()
                                                     : (std::to_string(len / 60) + (len == 60 ? " hour" : " hours")).c_str());
        }
        if (!span && c.add.t0 >= 0) ImGui::Checkbox("All day", &c.add.all_day);
        if (c.add.task) {
            if (!span && c.add.t0 >= 0) ImGui::SameLine();
            ImGui::Checkbox("Someday", &c.add.someday);
        }
    } else {
        // a task: someday, or today, or tomorrow
        static const char* kWhen[] = {"Someday", "Today", "Tomorrow"};
        const long long today = hormiga::today_days();
        int wi = c.add.someday || c.add.day < 0 ? 0 : c.add.day == today ? 1 : 2;
        if (maiz::segmented("##add-when", {kWhen[0], kWhen[1], kWhen[2]}, wi)) {
            c.add.someday = wi == 0;
            if (wi) c.add.day = today + (wi == 2 ? 1 : 0), c.add.all_day = true;
            else c.add.day = -1;
        }
    }

    // ── its layers: the ones selected in the sidebar already on ──────────────
    const auto ls = CalUi::layers(app, c);
    std::vector<const Layer*> can;
    for (const auto& L : ls)
        if (hormiga::phone::cal::simple_tag(L.filter) || !hormiga::temper::field_value(*L.node, "bestows").empty()) can.push_back(&L);
    if (!can.empty()) {
        ImGui::Spacing();
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        for (std::size_t i = 0; i < can.size(); ++i) {
            const Layer& L = *can[i];
            const bool on = c.add.layers.count(L.name) > 0;
            const std::string label = (on ? ICON_FA_CHECK "  " : ICON_FA_PLUS "  ") + L.title;
            const float bw = ImGui::CalcTextSize(label.c_str()).x + ImGui::GetStyle().FramePadding.x * 2;
            if (i && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + bw < right) ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, on ? ImGui::ColorConvertU32ToFloat4(L.col) : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            ImGui::PushStyleColor(ImGuiCol_Text, on ? ink_on(L.col) : ImGui::GetColorU32(ImGuiCol_Text));
            ImGui::PushID(L.name.c_str());
            if (ImGui::SmallButton(label.c_str())) {
                if (on) c.add.layers.erase(L.name);
                else c.add.layers.insert(L.name);
            }
            ImGui::PopID();
            ImGui::PopStyleColor(2);
        }
    }

    // ── save ─────────────────────────────────────────────────────────────────
    ImGui::Spacing();
    auto save = [&](bool more) {
        std::string title = c.add_title;
        while (!title.empty() && title.back() == ' ') title.pop_back();
        const long long day = c.add.someday ? -1 : c.add.day;
        const int t0 = c.add.all_day || span ? -1 : c.add.t0, t1 = c.add.all_day || span ? -1 : c.add.t1;
        const std::string made =
            CalUi::make(app, c, c.add.task, day, t0, t1, title, c.add.layers, span && day >= 0 ? d.add_last : -1);
        if (made.empty()) return;
        c.add.open = false;
        if (more) open(d, f, made);
        else maiz::show_snackbar(d.ph.snack, (c.add.task ? "Task added: " : "Added: ") + title, "UNDO");
    };
    const float bw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f;
    if (ImGui::Button("Cancel", ImVec2(bw, 0))) c.add.open = false;
    ImGui::SameLine();
    if (ImGui::Button("More\xe2\x80\xa6", ImVec2(bw, 0))) save(true);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Save it and open its page: repeats, where, notes, tags");
    ImGui::SameLine();
    ImGui::BeginDisabled(!c.add_title[0]);
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
    if (ImGui::Button("Save", ImVec2(bw, 0)) || (enter && c.add_title[0])) save(false);
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();
    ImGui::End();

    // a click anywhere else closes it, as a desktop popover does: nothing was written
    if (d.add_frames > 0 && !hovered && (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1))) c.add.open = false;
    ++d.add_frames;
}
