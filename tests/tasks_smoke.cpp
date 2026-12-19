/* tasks_smoke.cpp — tasks and events as facets (domain/tasks.hpp), checked with
 * no window. Hormiga Calendar, 2026-12-03.
 *
 * What matters: the three switches are independent (an event can be a task, a
 * task need not be dated), a recurring private task moves on when ticked while
 * a recurring event is only marked, and converting between the kinds loses
 * nothing a person typed. */
#include "../src/domain/date_query.hpp"
#include "../src/domain/tasks.hpp"

#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            ++failures;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                          \
    } while (0)

namespace tk = hormiga::tasks;

static maiz::SceneNode node(const std::string& name, const std::string& glyph) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    return n;
}
static void field(maiz::SceneNode& n, const std::string& k, const std::string& v, const std::string& label = "") {
    maiz::SceneField f;
    f.key = k;
    f.value_json = "\"" + v + "\"";
    f.label = label;
    n.fields.push_back(f);
}
static std::string value(const tk::Converted& c, const std::string& k) {
    for (const auto& [key, v] : c.fields)
        if (key == k) return v;
    return "<none>";
}

int main() {
    const long long today = hormiga::days_from_civil(2026, 12, 3);

    // ── THE SWITCHES ARE INDEPENDENT ──────────────────────────────────────────
    {
        maiz::SceneNode ev = node("food-drive", "event");
        field(ev, "date", "2026-12-05");
        CHECK(!tk::is_task(ev) && !tk::is_private(ev) && tk::convertible(ev));
        ev.tags = {"type:event", "task"}; // an event somebody has to do something about
        CHECK(tk::is_task(ev) && tk::bucket(ev, today) == tk::Bucket::Upcoming);
        ev.tags.push_back("status:done");
        CHECK(tk::bucket(ev, today) == tk::Bucket::Done);

        maiz::SceneNode t = node("call-the-venue", "task");
        t.tags = {"type:task", "task"};
        CHECK(tk::is_private(t) && tk::bucket(t, today) == tk::Bucket::Someday); // no date: someday
        field(t, "date", "2026-12-01");
        CHECK(tk::bucket(t, today) == tk::Bucket::Overdue);
        t.fields.back().value_json = "\"2026-12-03\"";
        CHECK(tk::bucket(t, today) == tk::Bucket::Today);
        t.fields.back().value_json = "\"\""; // off the calendar again
        CHECK(tk::bucket(t, today) == tk::Bucket::Someday);

        CHECK(tk::set_task("x", true) == "tag x +task");
        CHECK(tk::set_task("x", false) == "tag x -task");
        CHECK(!tk::convertible(node("maria", "contact")));
    }

    // ── TICKING: a recurring private task moves on, an event is only marked ──
    {
        maiz::SceneNode t = node("water-plants", "task");
        field(t, "date", "2026-12-07"); // a Monday
        field(t, "rrule", "FREQ=WEEKLY");
        const auto cmds = tk::done_commands(t, true);
        CHECK(cmds.size() == 1 && cmds[0] == "set water-plants date \"2026-12-14\"");
        CHECK(tk::next_occurrence(t) == "2026-12-14");

        maiz::SceneNode once = node("buy-chairs", "task");
        field(once, "date", "2026-12-07");
        CHECK(tk::done_commands(once, true) == std::vector<std::string>{"tag buy-chairs +status:done"});
        CHECK(tk::done_commands(once, false) == std::vector<std::string>{"tag buy-chairs -status:done"});

        maiz::SceneNode ev = node("monthly-meeting", "event");
        field(ev, "date", "2026-12-07");
        field(ev, "rrule", "FREQ=MONTHLY");
        CHECK(tk::done_commands(ev, true) == std::vector<std::string>{"tag monthly-meeting +status:done"});
    }

    // ── CONVERTING keeps what was typed ───────────────────────────────────────
    {
        maiz::SceneNode ev = node("food-drive", "event");
        field(ev, "title_en", "Food drive");
        field(ev, "date", "2026-12-05");
        field(ev, "start_time", "15:00");
        field(ev, "summary_en", "Bring bags");
        field(ev, "cost", "Free", "Cost");
        field(ev, "ext_uid", "abc@source");
        field(ev, "title_es", "");
        ev.tags = {"type:event", "task", "clearance:public"};
        const tk::Converted c = tk::convert(ev);
        CHECK(c.glyph == "task");
        CHECK(value(c, "title") == "\"Food drive\"");
        CHECK(value(c, "date") == "\"2026-12-05\"" && value(c, "start_time") == "\"15:00\"");
        CHECK(value(c, "details") == "\"Bring bags\\nCost: Free\""); // no place for cost: kept in the prose
        CHECK(value(c, "ext_uid") == "<none>" && value(c, "title_es") == "<none>");
        bool typed = false, kept = false, old = false;
        for (const auto& t : c.tags) {
            typed |= t == "type:task";
            kept |= t == "task";
            old |= t == "type:event";
        }
        CHECK(typed && kept && !old);

        maiz::SceneNode t = node("call-the-venue", "task");
        field(t, "title", "Call \\\"the\\\" venue"); // as stored: JSON, its quotes escaped
        field(t, "details", "ask about chairs");
        const tk::Converted back = tk::convert(t);
        CHECK(back.glyph == "event");
        CHECK(value(back, "title_en") == "\"Call \\\"the\\\" venue\"");
        CHECK(value(back, "summary_en") == "\"ask about chairs\"");

        // its private log moves AS a field, never into the event's public summary (2026-12-18)
        field(t, "history", "2026-12-03 10:00|made|");
        const tk::Converted logged = tk::convert(t);
        CHECK(value(logged, "history") == "\"2026-12-03 10:00|made|\"");
        CHECK(value(logged, "summary_en").find("made") == std::string::npos);
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "tasks smoke: ok\n";
    return 0;
}
