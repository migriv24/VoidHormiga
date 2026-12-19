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
 * A TASK HAS PHASES (the author, 2026-12-04): "initialization, progression,
 * reevaluation, completion." An event is placed in time from the start; a task
 * "doesn't have a specific time that it exists in, until it is checked off."
 * So the phases are tags on the same rune, one command each, and COMPLETION is
 * the one that writes a time: `done_at`, the moment it was ticked, which is
 * where a finished task sits on the calendar from then on:
 *
 *   New          tagged `task`, no status         made, not begun
 *   Started      `status:started`                 progress is being made
 *   Rethinking   `status:rethinking`              it may split, shrink or change
 *   Done         `status:done` + `done_at`        it happened, at that moment
 *
 * Reevaluation's commonest act, splitting, is `split_commands`: new tasks
 * linked `part_of` the one they came from, whose progress is theirs. What a
 * rethink CHANGED is the rune's own history (every edit is a logged command;
 * Void Palabra holds the whole partial order), not a field.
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
inline constexpr const char* kStartedTag = "status:started";
inline constexpr const char* kRethinkTag = "status:rethinking";
inline constexpr const char* kDoneAt = "done_at"; // "YYYY-MM-DD HH:MM", local
inline constexpr const char* kPartOf = "part_of"; // a part -> the task it was split from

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

/* ── THE PHASES ───────────────────────────────────────────────────────────── */
enum class Phase { New, Started, Rethinking, Done };
inline constexpr Phase kPhases[] = {Phase::New, Phase::Started, Phase::Rethinking, Phase::Done};
inline Phase phase_of(const maiz::SceneNode& n) {
    if (tagged(n, kDoneTag)) return Phase::Done;
    if (tagged(n, kRethinkTag)) return Phase::Rethinking;
    if (tagged(n, kStartedTag)) return Phase::Started;
    return Phase::New;
}
inline const char* phase_label(Phase p) {
    switch (p) {
    case Phase::New: return "Not started";
    case Phase::Started: return "In progress";
    case Phase::Rethinking: return "Rethinking";
    default: return "Done";
    }
}
inline const char* phase_blurb(Phase p) {
    switch (p) {
    case Phase::New: return "Made, not begun. What doing it means may not be clear yet.";
    case Phase::Started: return "Progress is being made.";
    case Phase::Rethinking: return "It may split into smaller tasks, shrink, or change.";
    default: return "It happened: it sits on the calendar at the moment it was ticked.";
    }
}
inline const char* phase_tag(Phase p) {
    switch (p) {
    case Phase::Started: return kStartedTag;
    case Phase::Rethinking: return kRethinkTag;
    case Phase::Done: return kDoneTag;
    default: return nullptr;
    }
}
/* When it was done, as days since 1970; false when it is not, or says no day. */
inline bool done_day(const maiz::SceneNode& n, long long& out) {
    int y = 0, m = 0, d = 0;
    if (!is_done(n) || std::sscanf(field_value(n, kDoneAt).c_str(), "%d-%d-%d", &y, &m, &d) != 3 || m < 1 ||
        m > 12 || d < 1 || d > 31)
        return false;
    out = days_from_civil(y, m, d);
    return true;
}
/* Its minute of that day, or -1. */
inline int done_minute(const maiz::SceneNode& n) {
    int h = -1, mi = 0;
    const std::string s = field_value(n, kDoneAt);
    const auto sp = s.find(' ');
    if (sp == std::string::npos || std::sscanf(s.c_str() + sp + 1, "%d:%d", &h, &mi) != 2) return -1;
    return h >= 0 && h < 24 && mi >= 0 && mi < 60 ? h * 60 + mi : -1;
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
/* The tags that say a phase other than `keep`, each removed only if there. */
inline std::string phase_tags_off(const maiz::SceneNode& n, Phase keep) {
    std::string t;
    for (const Phase p : kPhases)
        if (p != keep)
            if (const char* tag = phase_tag(p); tag && tagged(n, tag)) t += std::string(" -") + tag;
    return t;
}
inline std::string quoted(const std::string& v) {
    std::string j = "\"";
    for (const char ch : v) {
        if (ch == '"' || ch == '\\') j += '\\', j += ch;
        else if ((unsigned char)ch >= 0x20) j += ch;
    }
    return j + "\"";
}
/* `now` is "YYYY-MM-DD HH:MM" (the caller's clock: this header reads none). */
inline std::vector<std::string> done_commands(const maiz::SceneNode& n, bool done, const std::string& now = {}) {
    std::vector<std::string> c;
    if (done && is_private(n))
        if (const std::string next = next_occurrence(n); !next.empty()) {
            c.push_back("set " + n.name + " date \"" + next + "\"");
            // the next occurrence is a new one: not begun
            if (const std::string off = phase_tags_off(n, Phase::New); !off.empty()) c.push_back("tag " + n.name + off);
            return c;
        }
    if (!done) {
        if (is_done(n)) c.push_back(set_done_tag(n.name, false));
        if (!field_value(n, kDoneAt).empty()) c.push_back("set " + n.name + " " + kDoneAt + " \"\"");
        if (c.empty()) c.push_back(set_done_tag(n.name, false));
        return c;
    }
    std::string t = phase_tags_off(n, Phase::Done);
    if (!is_done(n)) t += std::string(" +") + kDoneTag;
    if (!t.empty()) c.push_back("tag " + n.name + t);
    if (!now.empty()) c.push_back("set " + n.name + " " + kDoneAt + " " + quoted(now));
    if (c.empty()) c.push_back(set_done_tag(n.name, true));
    return c;
}
/* Into a phase: its tag on, the others off; Done through done_commands (its
 * moment), and leaving Done clears the moment. A phase makes a rune a task. */
inline std::vector<std::string> phase_commands(const maiz::SceneNode& n, Phase to, const std::string& now = {}) {
    if (to == Phase::Done) return done_commands(n, true, now);
    std::vector<std::string> c;
    std::string t = phase_tags_off(n, to);
    if (const char* tag = phase_tag(to); tag && !tagged(n, tag)) t += std::string(" +") + tag;
    if (!is_task(n)) t += std::string(" +") + kTaskTag;
    if (!t.empty()) c.push_back("tag " + n.name + t);
    if (!field_value(n, kDoneAt).empty()) c.push_back("set " + n.name + " " + kDoneAt + " \"\"");
    return c;
}

/* SPLITTING (reevaluation): each part a private task of its own, linked
 * `part_of` the task it came from. `parts` are (name, title) pairs whose names
 * are already unique (naming is the app's). */
inline std::vector<std::string> split_commands(const maiz::SceneNode& n,
                                               const std::vector<std::pair<std::string, std::string>>& parts) {
    std::vector<std::string> c;
    for (const auto& [name, title] : parts) {
        c.push_back("rune new " + std::string(kGlyph) + " " + name);
        c.push_back("tag " + name + " +type:" + kGlyph + " +" + kTaskTag);
        c.push_back("set " + name + " title " + quoted(title));
        c.push_back("link " + name + " " + n.name + " --relation " + kPartOf);
    }
    return c;
}
/* The parts a task was split into (the runes linked `part_of` it). */
inline std::vector<const maiz::SceneNode*> parts_of(const maiz::Scene& s, const maiz::SceneNode& n) {
    std::vector<const maiz::SceneNode*> out;
    for (const std::size_t wi : s.wires_at(n.name)) {
        const auto& w = s.wires[wi];
        if (w.relation == kPartOf && w.to == n.name)
            if (const maiz::SceneNode* p = s.find(w.from)) out.push_back(p);
    }
    return out;
}
/* The task a part was split from, or null. */
inline const maiz::SceneNode* whole_of(const maiz::Scene& s, const maiz::SceneNode& n) {
    for (const std::size_t wi : s.wires_at(n.name)) {
        const auto& w = s.wires[wi];
        if (w.relation == kPartOf && w.from == n.name) return s.find(w.to);
    }
    return nullptr;
}

/* ── A TASK'S HISTORY (2026-12-04, round two; Q155 answered) ─────────────
 * The author: "we still track how things went, and how they evolved over time."
 * One line per moment in the rune's `history` field, `when|what|detail`,
 * appended by the batch that makes the change (so it syncs and undoes with it).
 * A field, not the journal: the journal is this device's, compacted, and
 * reading one task's past from it reads everyone's. */
inline constexpr const char* kHistory = "history";

struct Moment {
    std::string when;   // "YYYY-MM-DD HH:MM"
    std::string what;   // made, started, rethinking, new, evolved, split, dropped, done, undone, restored, trashed
    std::string detail; // a title, "old -> new: note", parts' titles
};

inline std::vector<Moment> history_of(const std::string& text) {
    std::vector<Moment> out;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        const std::string line = text.substr(at, nl - at);
        at = nl + 1;
        const auto a = line.find('|');
        if (a == std::string::npos) continue;
        const auto b = line.find('|', a + 1);
        Moment m;
        m.when = line.substr(0, a);
        m.what = line.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
        if (b != std::string::npos) m.detail = line.substr(b + 1);
        if (!m.what.empty()) out.push_back(std::move(m));
    }
    return out;
}
inline std::vector<Moment> history_of(const maiz::SceneNode& n) { return history_of(field_value(n, kHistory)); }

/* A moment as minutes since 1970 (local), -1 when it is not "YYYY-MM-DD HH:MM";
 * and the time between two, said as a person says it ("40 min", "3 h 20 min",
 * "2 days", "5 weeks") — for "how it got here" and time data on what was done. */
inline long long moment_minutes(const std::string& when) {
    int y = 0, m = 0, d = 0, hh = 0, mm = 0;
    if (std::sscanf(when.c_str(), "%d-%d-%d %d:%d", &y, &m, &d, &hh, &mm) != 5) return -1;
    if (m < 1 || m > 12 || d < 1 || d > 31 || hh < 0 || hh > 23 || mm < 0 || mm > 59) return -1;
    return days_from_civil(y, m, d) * 1440 + hh * 60 + mm;
}
inline std::string gap_label(long long minutes) {
    if (minutes < 0) minutes = -minutes;
    if (minutes < 1) return "at once";
    if (minutes < 60) return std::to_string(minutes) + " min";
    if (minutes < 24 * 60) {
        const long long h = minutes / 60, m = minutes % 60;
        return std::to_string(h) + " h" + (m ? " " + std::to_string(m) + " min" : std::string());
    }
    const long long days = (minutes + 12 * 60) / 1440;
    if (days < 14) return std::to_string(days) + (days == 1 ? " day" : " days");
    if (days < 60) return std::to_string((days + 3) / 7) + " weeks";
    return std::to_string((days + 15) / 30) + " months";
}

/* One line: a bar or a line break in the detail would start another field or
 * another moment, so they become a slash and a space. */
inline std::string history_line(const std::string& when, const std::string& what, const std::string& detail = {}) {
    std::string d;
    for (const char ch : detail) d += ch == '|' ? '/' : (ch == '\n' || ch == '\r') ? ' ' : ch;
    return when + "|" + what + "|" + d;
}

/* A JSON string literal for `s`, and that literal as one dispatcher argument
 * (single-quoted; an apostrophe escaped; a trailing run of backslashes left
 * outside the quotes, Void Core SPEC §6.1 — the rule app_shared.cpp's json_arg
 * keeps, restated here so a pure header can write a multi-line field). */
inline std::string json_text(const std::string& s) {
    std::string j = "\"";
    for (const char ch : s) {
        switch (ch) {
        case '"': j += "\\\""; break;
        case '\\': j += "\\\\"; break;
        case '\n': j += "\\n"; break;
        case '\r': break;
        case '\t': j += "\\t"; break;
        default:
            if ((unsigned char)ch < 0x20) j += ' ';
            else j += ch;
        }
    }
    return j + "\"";
}
inline std::string json_cmd_arg(const std::string& json) {
    std::size_t end = json.size();
    while (end > 0 && json[end - 1] == '\\') --end;
    std::string out = "'";
    for (std::size_t i = 0; i < end; ++i) {
        if (json[i] == '\'') out += '\\';
        out += json[i];
    }
    out += '\'';
    out.append(json, end, std::string::npos);
    return out;
}
/* `set` a multi-line text field, through setjson so its line breaks survive. */
inline std::string set_text(const std::string& name, const std::string& field, const std::string& text) {
    return "setjson " + name + " " + field + " " + json_cmd_arg(json_text(text));
}

/* The command that appends these moments to its history. */
inline std::string history_add(const maiz::SceneNode& n, const std::vector<std::string>& lines) {
    std::string h = field_value(n, kHistory);
    for (const auto& l : lines) h += (h.empty() ? "" : "\n") + l;
    return set_text(n.name, kHistory, h);
}
inline std::string history_add(const maiz::SceneNode& n, const std::string& line) {
    return history_add(n, std::vector<std::string>{line});
}

/* What a phase is called in the history. */
inline const char* phase_word(Phase p) {
    switch (p) {
    case Phase::Started: return "started";
    case Phase::Rethinking: return "rethinking";
    case Phase::Done: return "done";
    default: return "new";
    }
}

/* The everyday moves, each with its line: ticking, a phase, splitting. (The
 * history goes in the SAME batch, written once: two `setjson history` in one
 * batch would each start from the old text and the second would win.) */
inline std::vector<std::string> done_batch(const maiz::SceneNode& n, bool done, const std::string& now) {
    auto c = done_commands(n, done, now);
    if (now.empty()) return c;
    std::string detail;
    for (const auto& cmd : c)
        if (cmd.rfind("set " + n.name + " date ", 0) == 0) detail = "next on " + cmd.substr(n.name.size() + 10);
    while (!detail.empty() && detail.back() == '"') detail.pop_back();
    for (std::size_t q; (q = detail.find('"')) != std::string::npos;) detail.erase(q, 1);
    c.push_back(history_add(n, history_line(now, done ? "done" : "undone", detail)));
    return c;
}
inline std::vector<std::string> phase_batch(const maiz::SceneNode& n, Phase to, const std::string& now) {
    if (to == Phase::Done) return done_batch(n, true, now);
    auto c = phase_commands(n, to, now);
    if (!c.empty() && !now.empty() && phase_of(n) != to) c.push_back(history_add(n, history_line(now, phase_word(to))));
    return c;
}
inline std::vector<std::string> split_batch(const maiz::SceneNode& n,
                                            const std::vector<std::pair<std::string, std::string>>& parts,
                                            const std::string& now, const std::string& whole_title) {
    auto c = split_commands(n, parts);
    if (now.empty() || parts.empty()) return c;
    std::string titles;
    for (const auto& [name, title] : parts) {
        c.push_back(set_text(name, kHistory, history_line(now, "made", "a part of " + whole_title)));
        titles += (titles.empty() ? "" : ", ") + title;
    }
    c.push_back(history_add(n, history_line(now, "split", titles)));
    return c;
}

/* EVOLVING (the author: "get groceries" at 10am becomes the grocery list at
 * 2pm, its items its parts). One batch: the new title, the phase after, the new
 * parts (each made, linked `part_of`, and its own history begun), and one
 * `evolved` line on the whole (plus `split` when it gained parts). Dropping a
 * part is the trash's batch (domain/trash.hpp), written alongside. `parts` are
 * (name, title) with names already unique. */
struct Evolution {
    std::string title;                                      // "" or unchanged: not renamed
    std::string note;                                       // what changed, in the person's words
    Phase phase = Phase::Started;
    std::vector<std::pair<std::string, std::string>> parts; // new parts
    std::vector<std::string> dropped;                       // titles of parts dropped alongside (their
                                                            // trash batches, told not to write here)
};
inline std::vector<std::string> evolve_commands(const maiz::SceneNode& n, const std::string& title_field,
                                                const Evolution& e, const std::string& now) {
    std::vector<std::string> c;
    const std::string old_title = field_value(n, title_field);
    const bool renamed = !e.title.empty() && e.title != old_title;
    if (renamed) c.push_back("set " + n.name + " " + title_field + " " + quoted(e.title));
    if (phase_of(n) != e.phase)
        for (auto& cmd : phase_commands(n, e.phase, now)) c.push_back(std::move(cmd));
    for (auto& cmd : split_commands(n, e.parts)) c.push_back(std::move(cmd));
    for (const auto& [name, title] : e.parts)
        c.push_back(set_text(name, kHistory, history_line(now, "made", "a part of " + (renamed ? e.title : old_title))));
    std::string detail = renamed ? old_title + " -> " + e.title : std::string();
    if (!e.note.empty()) detail += (detail.empty() ? "" : ": ") + e.note;
    std::vector<std::string> lines = {history_line(now, "evolved", detail)};
    if (phase_of(n) != e.phase) lines.push_back(history_line(now, phase_word(e.phase)));
    if (!e.parts.empty()) {
        std::string titles;
        for (const auto& [name, title] : e.parts) titles += (titles.empty() ? "" : ", ") + title;
        lines.push_back(history_line(now, "split", titles));
    }
    for (const auto& t : e.dropped) lines.push_back(history_line(now, "dropped", t));
    c.push_back(history_add(n, lines));
    return c;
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
    /* `history` both kinds keep under one name, so it moves AS a field: left to
     * the prose below, a task's private log became the event's public summary
     * (found by the release audit, 2026-12-18). */
    static const char* const kSame[] = {"date", "end_date", "start_time", "end_time", "rrule",
                                        "venue", "geo", "ref", "ref_off", "done_at", "history"};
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
