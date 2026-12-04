/* domain/tasks.hpp — tasks and events as FACETS, not kinds (2026-12-03).
 *
 * The author: Hormiga Calendar should "double as a tasks app ... convert back
 * and forth between tasks and events. some events aren't tasks. some tasks
 * aren't events, this should be flexible and to the user's discretion."
 *
 * So "a task" and "an event" are not two boxes a thing has to live in. Three
 * independent switches on one rune, each a tag or a field the dispatcher
 * already writes, so each switch is one undoable command and syncs like any
 * edit:
 *
 *   ON THE CALENDAR  it has a `date`              (clear it: a someday task)
 *   A TASK           it carries the tag `task`    (a checkbox, the Tasks list)
 *   DONE             it carries `status:done`     (`status:cancelled`'s sibling)
 *
 * and one choice of WHO MAY SEE IT, which is the rune's kind, because privacy
 * is enforced at the public-output seam by kind:
 *
 *   `event`  the organization's event: the website, the newsletter, the .ics
 *   `task`   this person's own entry: never public (kinds::withheld)
 *
 * A `task` rune that is not tagged `task` is a private appointment; an `event`
 * tagged `task` is a public event somebody has to do something about. Moving
 * between the two kinds is `convert` below: Void Core has no retype, so the
 * rune is rebuilt under the SAME name in one batch — fields mapped, tags and
 * edges carried — and every [[link]] and `ref` that names it still finds it.
 *
 * Pure: no app, no ImGui. Tested by tests/tasks_smoke.cpp. */
#pragma once

#include "domain/date_query.hpp"  // days_from_civil
#include "domain/rrule.hpp"       // a recurring task's next occurrence
#include "domain/scene_value.hpp" // field_value

#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace hormiga::tasks {

inline constexpr const char* kGlyph = "task";        // the private kind
inline constexpr const char* kTaskTag = "task";      // the checkbox facet
inline constexpr const char* kDoneTag = "status:done";

inline bool tagged(const maiz::SceneNode& n, const char* t) {
    return std::find(n.tags.begin(), n.tags.end(), t) != n.tags.end();
}
inline bool is_task(const maiz::SceneNode& n) { return tagged(n, kTaskTag); }
inline bool is_done(const maiz::SceneNode& n) { return tagged(n, kDoneTag); }
inline bool is_private(const maiz::SceneNode& n) { return n.glyph == kGlyph; }
/* The kinds the facets are offered on. A database's own dated kinds keep their
 * own date field and meaning, so they take the tag (`task`) but never convert. */
inline bool convertible(const maiz::SceneNode& n) { return n.glyph == "event" || n.glyph == kGlyph; }

/* Its day, as days since 1970-01-01; false when it has none (a someday task). */
inline bool day_of(const maiz::SceneNode& n, long long& out) {
    int y = 0, m = 0, d = 0;
    if (std::sscanf(field_value(n, "date").c_str(), "%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 ||
        d > 31)
        return false;
    out = days_from_civil(y, m, d);
    return true;
}

enum class Bucket { Overdue, Today, Upcoming, Someday, Done };
inline const char* bucket_label(Bucket b) {
    switch (b) {
    case Bucket::Overdue: return "Overdue";
    case Bucket::Today: return "Today";
    case Bucket::Upcoming: return "Upcoming";
    case Bucket::Someday: return "Someday";
    default: return "Done";
    }
}
inline Bucket bucket(const maiz::SceneNode& n, long long today) {
    if (is_done(n)) return Bucket::Done;
    long long day = 0;
    if (!day_of(n, day)) return Bucket::Someday;
    return day < today ? Bucket::Overdue : day == today ? Bucket::Today : Bucket::Upcoming;
}

/* ── THE SWITCHES, as dispatcher commands ─────────────────────────────────── */
inline std::string set_task(const std::string& name, bool on) {
    return "tag " + name + (on ? " +" : " -") + kTaskTag;
}
inline std::string set_done_tag(const std::string& name, bool on) {
    return "tag " + name + (on ? " +" : " -") + kDoneTag;
}
inline std::string iso(int y, int m, int d) {
    char b[16];
    std::snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, d);
    return b;
}

/* The next occurrence after its own date, or "" when it does not recur (or
 * its rule is one we do not expand, which is never guessed at). */
inline std::string next_occurrence(const maiz::SceneNode& n) {
    const rrule::Rule r = rrule::parse(field_value(n, "rrule"));
    if (r.freq == rrule::Freq::None || !r.understood) return {};
    rrule::Date start;
    if (std::sscanf(field_value(n, "date").c_str(), "%d-%d-%d", &start.y, &start.m, &start.d) != 3) return {};
    // the first occurrence after `start`: the window opens ON it (expand takes
    // real dates) and the start itself, if it is one, is skipped
    const rrule::Date to{start.y + 5, start.m, 1};
    for (const rrule::Date& d : rrule::expand(start, r, start, to, 2))
        if (start < d) return iso(d.y, d.m, d.d);
    return {};
}

/* TICKING A TASK. A recurring PRIVATE task moves to its next occurrence instead
 * of being done for ever ("water the plants" every Monday), as every task app
 * does; a recurring EVENT is the organization's series, whose anchor is the
 * first occurrence a website and an .ics carry, so it is only marked done.
 * Unticking removes the mark. */
inline std::vector<std::string> done_commands(const maiz::SceneNode& n, bool done) {
    if (done && is_private(n))
        if (const std::string next = next_occurrence(n); !next.empty())
            return {"set " + n.name + " date \"" + next + "\""};
    return {set_done_tag(n.name, done)};
}

/* ── CONVERTING BETWEEN THE KINDS ─────────────────────────────────────────
 * What the rebuilt rune carries. Fields the other kind has under another name
 * are renamed; fields it has under the same name are copied; fields it has no
 * place for are written into its prose as "Label: value" lines, so nothing a
 * person typed is lost, and a round trip leaves it readable. */
struct Converted {
    std::string glyph;
    std::vector<std::pair<std::string, std::string>> fields; // key, JSON value
    std::vector<std::string> tags;                           // every tag but the old `type:`
};

inline Converted convert(const maiz::SceneNode& n) {
    Converted c;
    const bool to_task = n.glyph != kGlyph;
    c.glyph = to_task ? kGlyph : "event";
    static const char* const kSame[] = {"date", "start_time", "end_time", "rrule", "venue", "geo", "ref", "ref_off"};
    const std::string title_from = to_task ? "title_en" : "title", title_to = to_task ? "title" : "title_en";
    const std::string prose_from = to_task ? "summary_en" : "details", prose_to = to_task ? "details" : "summary_en";
    std::string prose, extra;
    for (const auto& f : n.fields) {
        if (f.value_json.empty() || f.value_json == "\"\"" || f.value_json == "null") continue;
        bool same = false;
        for (const char* k : kSame) same |= f.key == k;
        if (same) c.fields.emplace_back(f.key, f.value_json);
        else if (f.key == title_from) c.fields.emplace_back(title_to, f.value_json);
        else if (f.key == prose_from) prose = field_value(n, f.key.c_str());
        else if (f.key != "ext_uid") // the import's key: the rebuilt rune is no longer that source's
            extra += "\n" + (f.label.empty() ? f.key : f.label) + ": " + field_value(n, f.key.c_str());
    }
    if (!extra.empty()) prose += prose.empty() ? extra.substr(1) : extra;
    if (!prose.empty()) {
        std::string j = "\"";
        for (const char ch : prose) {
            if (ch == '"' || ch == '\\') j += '\\', j += ch;
            else if (ch == '\n') j += "\\n";
            else if ((unsigned char)ch < 0x20) j += ' ';
            else j += ch;
        }
        c.fields.emplace_back(prose_to, j + "\"");
    }
    for (const auto& t : n.tags)
        if (t.rfind("type:", 0) != 0) c.tags.push_back(t);
    c.tags.push_back(std::string("type:") + c.glyph);
    return c;
}

} // namespace hormiga::tasks
