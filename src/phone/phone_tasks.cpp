/* phone/phone_tasks.cpp — Tasks: Hormiga Calendar's second half (2026-12-03).
 *
 * The author: the Calendar should "double as a tasks app ... some events aren't
 * tasks. some tasks aren't events, this should be flexible and to the user's
 * discretion." What a task is lives in domain/tasks.hpp: three switches on any
 * rune (a task, done, on the calendar) and one choice of who may see it. This
 * file is the two places a person flips them:
 *
 *   the TASKS screen  — overdue, today, coming up, someday, and done; a line
 *                       to add one; the open to-dos in notes, one tap away
 *   the SWITCHES      — on an event's or a task's detail, so an event becomes
 *                       a task and back, a task leaves the calendar and back,
 *                       and a private task becomes the organization's event
 *
 * and the box a task wears wherever it is listed (here, and the calendar's day). */
#include "phone/phone_ui.hpp"

#include "domain/date_query.hpp" // today_days
#include "domain/notes.hpp"      // day_from_days, weekday_name, the notes' to-dos
#include "domain/tasks.hpp"

#include <cfloat>

using namespace hormiga::phone;
namespace tk = hormiga::tasks;
namespace nt = hormiga::notes;

namespace {

const char* const kMon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/* "Wed 3 Dec", or "Today"/"Tomorrow"/"Yesterday" when it is one of them. */
std::string when_label(const maiz::SceneNode& n, long long today) {
    long long day = 0;
    if (!tk::day_of(n, day)) return "Someday";
    std::string s = day == today ? "Today" : day == today + 1 ? "Tomorrow" : day == today - 1 ? "Yesterday" : "";
    if (s.empty()) {
        const nt::Day d = nt::day_from_days(day);
        s = std::string(nt::weekday_name(d)).substr(0, 3) + " " + std::to_string(d.d) + " " + kMon[d.m - 1];
    }
    const std::string t = hormiga::temper::field_value(n, "start_time");
    if (!t.empty()) s += "  " + t;
    if (!hormiga::temper::field_value(n, "rrule").empty()) s += "  " ICON_FA_REPEAT;
    return s;
}

} // namespace

/* A TASK'S BOX. Ticking a recurring private task moves it to its next day
 * rather than finishing it (domain/tasks.hpp, done_commands). */
bool HormigaApp::PhoneUi::task_box(HormigaApp& app, Frame& f, const maiz::SceneNode& n) {
    bool done = tk::is_done(n);
    ImGui::PushID(("box:" + n.name).c_str());
    const bool hit = ImGui::Checkbox("##done", &done);
    ImGui::PopID();
    if (hit) f.out.push_back(app.task_done_batch(n, done));
    return hit;
}

/* ── THE TASKS SCREEN ─────────────────────────────────────────────────────── */
void HormigaApp::PhoneUi::tasks(HormigaApp& app, PhoneUi& ph, Frame& f) {
    const float dp = ph.dp;
    const long long today = hormiga::today_days();

    // one line adds one, to the day the chips say (someday unless told)
    static const char* kWhen[] = {"Someday", "Today", "Tomorrow"};
    ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Add").x - ImGui::GetStyle().FramePadding.x * 2 - ImGui::GetStyle().ItemSpacing.x); // not "- 10": over by a few pixels, the list scrolled sideways and ate the swipe
    const bool go = ImGui::InputTextWithHint("##task-quick", "Add a task: Call the venue", ph.task_quick,
                                             sizeof ph.task_quick, ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Go);
    ImGui::SameLine();
    if ((ImGui::Button("Add") || go) && ph.task_quick[0]) {
        int y = 0, m = 0, d = 0;
        if (ph.task_when > 0) {
            const nt::Day day = nt::day_from_days(today + (ph.task_when == 2 ? 1 : 0));
            y = day.y, m = day.m, d = day.d;
        }
        if (!app.task_new(ph.task_quick, y, m, d).empty()) ph.task_quick[0] = 0;
    }
    for (int i = 0; i < 3; ++i) {
        if (i) ImGui::SameLine();
        const bool on = ph.task_when == i;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(kWhen[i])) ph.task_when = i;
        if (on) ImGui::PopStyleColor();
    }

    // every task, in the order a person works through them
    std::vector<const maiz::SceneNode*> by[5];
    for (const maiz::SceneNode* n : app.task_list()) by[(int)tk::bucket(*n, today)].push_back(n);
    for (auto& list : by)
        std::stable_sort(list.begin(), list.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            const std::string da = hormiga::temper::field_value(*a, "date"), db = hormiga::temper::field_value(*b, "date");
            if (da != db) return da < db;
            return hormiga::temper::field_value(*a, "start_time") < hormiga::temper::field_value(*b, "start_time");
        });

    const float row_h = 52.0f * dp;
    auto row = [&](const maiz::SceneNode& n) {
        ImGui::PushID(n.name.c_str());
        const ImVec2 top = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(top.x, top.y + (row_h - ImGui::GetFrameHeight()) * 0.5f));
        task_box(app, f, n);
        ImGui::SameLine();
        const ImVec2 r0(ImGui::GetCursorScreenPos().x, top.y);
        ImGui::SetCursorScreenPos(r0);
        const bool open = ImGui::Selectable("##row", false, 0, ImVec2(0, row_h));
        const ImVec2 r1 = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const bool done = tk::is_done(n);
        const std::string title = title_of(n);
        const ImU32 ink = ImGui::GetColorU32(done ? ImGuiCol_TextDisabled : ImGuiCol_Text);
        const float ty = top.y + 6.0f * dp;
        dl->PushClipRect(r0, r1, true);
        dl->AddText(ImVec2(r0.x + 4.0f * dp, ty), ink, title.c_str());
        if (done) { // struck through: finished, still there to untick
            const float w = ImGui::CalcTextSize(title.c_str()).x, my = ty + ImGui::GetFontSize() * 0.55f;
            dl->AddLine(ImVec2(r0.x + 4.0f * dp, my), ImVec2(r0.x + 4.0f * dp + w, my), ink, 1.5f * dp);
        }
        // when, and whose: an event is the organization's, said so
        std::string sub = when_label(n, today);
        // its phase, when it is past the first (2026-12-04), and its parts' progress
        const tk::Phase phase = tk::phase_of(n);
        if (phase == tk::Phase::Started || phase == tk::Phase::Rethinking)
            sub += std::string("   ") + tk::phase_label(phase);
        if (const auto parts = tk::parts_of(app.scene, n); !parts.empty()) {
            int got = 0;
            for (const auto* p : parts) got += tk::is_done(*p);
            sub += "   " + std::to_string(got) + "/" + std::to_string(parts.size()) + " parts";
        }
        if (!tk::is_private(n)) sub += "   " ICON_FA_CALENDAR_DAYS " " + hormiga::kinds::current().title(n.glyph);
        const ImU32 late = IM_COL32(214, 84, 64, 255);
        long long day = 0;
        const bool overdue = !done && tk::day_of(n, day) && day < today;
        dl->AddText(ImVec2(r0.x + 4.0f * dp, ty + ImGui::GetFontSize() * 1.35f),
                    overdue ? late : ImGui::GetColorU32(ImGuiCol_TextDisabled), sub.c_str());
        dl->PopClipRect();
        ImGui::PopID();
        if (open) f.stack->push("detail:" + n.name);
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
        maiz::dim_wrapped("Nothing to do. Add a task above, or open any event and switch on \"A task\": it gets a "
                          "box to tick and shows up here.");

    /* THE TO-DOS IN NOTES are tasks too, kept in their note's text (a `- [ ]`
     * line, domain/notes.hpp): counted here, ticked where they are written. */
    int open_todos = 0;
    for (const auto& n : app.scene.nodes) {
        if (n.glyph != "note" || nt::is_template(n)) continue;
        for (const nt::Task& t : nt::tasks_in(hormiga::temper::field_value(n, "text")))
            open_todos += !t.done && !t.text.empty();
    }
    // Hormiga Calendar has no notes of its own (the author, 2026-12-04): Notes is its own app
    if (open_todos && ph.flavor != hormiga::phone::Flavor::Calendar) {
        ImGui::Spacing();
        if (ImGui::Button((std::string(ICON_FA_NOTE_STICKY "  ") + std::to_string(open_todos) +
                           (open_todos == 1 ? " open to-do in notes" : " open to-dos in notes"))
                              .c_str(),
                          ImVec2(-FLT_MIN, 0))) {
            ph.note_view = 2; // the notes' own Tasks list
            ph.screen = kNotes;
        }
    }

    const auto& done = by[(int)tk::Bucket::Done];
    if (!done.empty()) {
        ImGui::Spacing();
        if (ImGui::SmallButton(((ph.task_show_done ? "Hide done  " : "Show done  ") + std::to_string(done.size())).c_str()))
            ph.task_show_done = !ph.task_show_done;
        if (ph.task_show_done) {
            ImGui::SeparatorText("Done");
            for (auto it = done.rbegin(); it != done.rend(); ++it) row(**it); // the latest first
        }
    }
    ImGui::Dummy(ImVec2(0, row_h));
}

/* ── THE SWITCHES ON ONE RUNE ─────────────────────────────────────────────── */
void HormigaApp::PhoneUi::task_facets(HormigaApp& app, PhoneUi& ph, Frame& f, const maiz::SceneNode& n) {
    (void)ph;
    const bool convertible = tk::convertible(n);
    const bool dated_kind = convertible || hormiga::kinds::current().dated(n.glyph);
    if (!convertible && !dated_kind) return;
    ImGui::SeparatorText("What it is");
    bool task = tk::is_task(n);
    if (ImGui::Checkbox("A task  (a box to tick, in Tasks)", &task)) f.out.push_back(tk::set_task(n.name, task));
    if (task) {
        bool done = tk::is_done(n);
        if (ImGui::Checkbox("Done", &done)) f.out.push_back(app.task_done_batch(n, done));
    }
    if (!convertible) return; // a database's own dated kind keeps its own date field and kind
    bool dated = !hormiga::temper::field_value(n, "date").empty();
    if (ImGui::Checkbox("On the calendar", &dated)) {
        const nt::Day d = nt::day_from_days(hormiga::today_days());
        f.out.push_back("set " + n.name + " date \"" + (dated ? nt::iso(d) : std::string()) + "\"");
    }
    if (!dated && !task)
        maiz::dim_wrapped("Neither a task nor on the calendar: it is only in Data.");
    ImGui::Spacing();
    if (tk::is_private(n)) {
        maiz::dim_wrapped(ICON_FA_LOCK "  Private: never on the website, the newsletter or an export.");
        if (ImGui::Button(ICON_FA_CALENDAR_DAYS "  Make it a public event", ImVec2(-FLT_MIN, 0)))
            f.out.push_back(app.task_convert_batch(n));
    } else {
        maiz::dim_wrapped(ICON_FA_GLOBE "  The organization's event: published where its tags say.");
        if (ImGui::Button(ICON_FA_LOCK "  Make it a private task", ImVec2(-FLT_MIN, 0)))
            f.out.push_back(app.task_convert_batch(n));
    }
}
