/* domain/notes.hpp — what a note's text MEANS: its links, its tasks, its
 * template, its day (2026-11-30, plans/app-split-calendar-maps-notes.md §6).
 *
 * A note stays one rune with one `text` field (plans/notes-identity-and-
 * integration.md §2): richness is markdown INSIDE that field, read here, never
 * a second stored copy. Three readings of it are this file's job:
 *
 *   LINKS. `[[target]]` and `[[target|shown as]]`, as Obsidian writes them. A
 *     target resolves to a rune by its NAME, by the slug of what was typed (a
 *     rune's name follows its title, domain/naming.hpp, so `[[María López]]`
 *     finds `maria-lopez`), or by its TITLE through a TitleIndex - needed
 *     because in a shared database every name carries its device's tag
 *     (`venue-walk-3fa9`), so the slug of a title is not its name. All three
 *     are O(1) lookups; the index is built once per change by its owner. A resolved link is ALSO a real edge, `link <note> <target>
 *     --relation mentions`, so the Connections canvas, Allomone's `linked` and
 *     every "what is this linked to" already see it, and a backlink is the
 *     edge read from the other end (O(degree), maiz::Scene::wires_at).
 *
 *     The edges follow the text, never the reverse, and only by DIFFERENCE:
 *     what the old text linked and the new text does not is unlinked, what the
 *     new text links and no edge says yet is linked. Not "every mentions edge
 *     the text does not resolve", because a target renamed since the text was
 *     written no longer resolves, and that would drop a link nobody removed.
 *
 *   TASKS. A line `- [ ] …` or `- [x] …` (also `*` and `+`) is a to-do. It is
 *     read from the text and toggled by rewriting that one line; there is no
 *     task rune to keep in step.
 *
 *   TEMPLATES and DAYS. A template is a note tagged `template`; making a note
 *     from it copies its text with `{{date}}`, `{{title}}`, `{{weekday}}` and
 *     `{{time}}` filled in. A daily note is a note tagged `daily` whose `date`
 *     is its day, named `daily-YYYY-MM-DD` so the day finds it by name.
 *
 * Pure: strings and a scene in, strings and commands out. */
#pragma once

#include "domain/naming.hpp"      // slug: a typed title finds the rune named after it
#include "domain/scene_value.hpp" // field_value

#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <cstdio>
#include <set>
#include <unordered_map>
#include <string>
#include <string_view>
#include <vector>

namespace hormiga::notes {

inline constexpr const char* kMentions = "mentions"; // the edge a [[link]] makes
inline constexpr const char* kDailyTag = "daily";
inline constexpr const char* kTemplateTag = "template";

// ── LINKS ──────────────────────────────────────────────────────────────────

struct Link {
    std::string target; // as written, trimmed
    std::string shown;  // the alias after `|`, or the target
    std::size_t at = 0, len = 0; // where `[[…]]` sits in the text
};

inline std::string trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
    return std::string(s.substr(a, b - a));
}

/* Every `[[…]]` in the text, in order. A link never spans a line, and an empty
 * one (`[[]]`, `[[|x]]`) is not a link. */
inline std::vector<Link> links_in(std::string_view text) {
    std::vector<Link> out;
    std::size_t i = 0;
    while ((i = text.find("[[", i)) != std::string_view::npos) {
        const std::size_t close = text.find("]]", i + 2);
        if (close == std::string_view::npos) break;
        const std::string_view inner = text.substr(i + 2, close - i - 2);
        if (inner.find('\n') != std::string_view::npos || inner.find("[[") != std::string_view::npos) {
            i += 2; // `[[a [[b]]`: the inner one is the link
            continue;
        }
        Link l;
        const std::size_t bar = inner.find('|');
        l.target = trim(inner.substr(0, bar));
        l.shown = bar == std::string_view::npos ? l.target : trim(inner.substr(bar + 1));
        if (l.shown.empty()) l.shown = l.target;
        l.at = i;
        l.len = close + 2 - i;
        if (!l.target.empty()) out.push_back(std::move(l));
        i = close + 2;
    }
    return out;
}

/* Every titled rune, by the slug of its title (the field naming.hpp says a
 * person reads as its title). The first rune with a title wins: a link to a
 * title two runes share is ambiguous anyway, and link_text writes such a link
 * by name. Built in one pass; its owner rebuilds it when the model changes. */
struct TitleIndex {
    std::unordered_map<std::string, std::string> by_slug; // slug(title) -> name
};
inline TitleIndex index_titles(const maiz::Scene& s) {
    TitleIndex ix;
    for (const auto& n : s.nodes) {
        const std::string f = naming::title_field(n.glyph);
        if (f.empty()) continue;
        const std::string t = field_value(n, f);
        if (t.empty()) continue;
        if (std::string sl = naming::slug(t); !sl.empty()) ix.by_slug.emplace(std::move(sl), n.name);
    }
    return ix;
}

/* The rune a link names, or nullptr: by name, by the slug of the text, then by
 * title (when an index is given). */
inline const maiz::SceneNode* resolve(const maiz::Scene& s, const std::string& target,
                                      const TitleIndex* titles = nullptr) {
    if (const maiz::SceneNode* n = s.find(target)) return n;
    const std::string sl = naming::slug(target);
    if (sl.empty()) return nullptr;
    if (const maiz::SceneNode* n = s.find(sl)) return n;
    if (!titles) return nullptr;
    const auto it = titles->by_slug.find(sl);
    return it == titles->by_slug.end() ? nullptr : s.find(it->second);
}

/* The names the text's links resolve to, each once, never `self`. */
inline std::set<std::string> resolved_targets(const maiz::Scene& s, std::string_view text, const std::string& self,
                                              const TitleIndex* titles = nullptr) {
    std::set<std::string> out;
    for (const Link& l : links_in(text))
        if (const maiz::SceneNode* n = resolve(s, l.target, titles); n && n->name != self) out.insert(n->name);
    return out;
}

/* How to write a link to a rune so it still reads well: `[[Title]]` when the
 * title alone finds it, `[[name|Title]]` when it does not (two "Birthday"s). */
inline std::string link_text(const std::string& name, const std::string& title,
                             const TitleIndex* titles = nullptr) {
    if (title.empty() || title == name) return "[[" + name + "]]";
    const std::string sl = naming::slug(title);
    if (sl == name) return "[[" + title + "]]";
    if (titles) {
        const auto it = titles->by_slug.find(sl);
        if (it != titles->by_slug.end() && it->second == name) return "[[" + title + "]]";
    }
    return "[[" + name + "|" + title + "]]";
}

/* The `link`/`unlink` commands that bring the note's `mentions` edges in step
 * with a text edit (see the header: by difference, never by sweep). */
inline std::vector<std::string> link_commands(const maiz::Scene& s, const std::string& note,
                                              std::string_view old_text, std::string_view new_text,
                                              const TitleIndex* titles = nullptr) {
    const std::set<std::string> was = resolved_targets(s, old_text, note, titles);
    const std::set<std::string> now = resolved_targets(s, new_text, note, titles);
    std::set<std::string> have; // the edges that exist today
    for (const std::size_t wi : s.wires_at(note)) {
        const maiz::SceneWire& w = s.wires[wi];
        if (w.from == note && w.relation == kMentions) have.insert(w.to);
    }
    std::vector<std::string> out;
    for (const std::string& t : was)
        if (!now.count(t) && have.count(t))
            out.push_back("unlink " + note + " " + t + " --relation " + kMentions);
    for (const std::string& t : now)
        if (!have.count(t)) out.push_back("link " + note + " " + t + " --relation " + kMentions);
    return out;
}

/* The runes that link TO this one: every wire into it, `mentions` first. */
struct Backlink {
    std::string from, relation;
};
inline std::vector<Backlink> backlinks(const maiz::Scene& s, const std::string& name) {
    std::vector<Backlink> out;
    for (const std::size_t wi : s.wires_at(name)) {
        const maiz::SceneWire& w = s.wires[wi];
        if (w.to == name && w.from != name) out.push_back({w.from, w.relation});
    }
    std::stable_sort(out.begin(), out.end(), [](const Backlink& a, const Backlink& b) {
        return (a.relation == kMentions) > (b.relation == kMentions);
    });
    return out;
}

/* The `[[` the caret is inside, for completion: the text typed after it so far,
 * or nullopt-as-false when the caret is not in an open link. */
inline bool open_link_at(std::string_view text, std::size_t caret, std::string& typed, std::size_t& start) {
    if (caret > text.size()) return false;
    const std::size_t open = text.rfind("[[", caret >= 2 ? caret - 2 : 0);
    if (open == std::string_view::npos || open + 2 > caret) return false;
    const std::string_view between = text.substr(open + 2, caret - open - 2);
    if (between.find("]]") != std::string_view::npos || between.find('\n') != std::string_view::npos) return false;
    typed = std::string(between);
    start = open;
    return true;
}

// ── TASKS ──────────────────────────────────────────────────────────────────

struct Task {
    std::size_t line = 0;      // 0-based line in the text
    std::size_t box = 0;       // the offset of the character between [ and ]
    bool done = false;
    std::string text;          // what follows the box
    int indent = 0;            // leading spaces (a sub-task)
};

inline std::vector<Task> tasks_in(std::string_view text) {
    std::vector<Task> out;
    std::size_t line = 0, at = 0;
    while (at <= text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string_view::npos) end = text.size();
        std::string_view l = text.substr(at, end - at);
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        std::size_t k = 0;
        int indent = 0;
        while (k < l.size() && (l[k] == ' ' || l[k] == '\t')) indent += l[k++] == '\t' ? 4 : 1;
        if (k + 5 <= l.size() && (l[k] == '-' || l[k] == '*' || l[k] == '+') && l[k + 1] == ' ' &&
            l[k + 2] == '[' && l[k + 4] == ']' && (l[k + 3] == ' ' || l[k + 3] == 'x' || l[k + 3] == 'X')) {
            Task t;
            t.line = line;
            t.box = at + k + 3;
            t.done = l[k + 3] != ' ';
            t.indent = indent;
            t.text = trim(l.size() > k + 5 ? l.substr(k + 5) : std::string_view());
            out.push_back(std::move(t));
        }
        if (end == text.size()) break;
        at = end + 1;
        ++line;
    }
    return out;
}

/* The text with one task ticked or unticked (by its box offset). */
inline std::string set_task(std::string text, std::size_t box, bool done) {
    if (box < text.size() && (text[box] == ' ' || text[box] == 'x' || text[box] == 'X')) text[box] = done ? 'x' : ' ';
    return text;
}

// ── TEMPLATES AND DAYS ─────────────────────────────────────────────────────

struct Day {
    int y = 0, m = 0, d = 0;
};

inline std::string iso(const Day& d) {
    char b[16];
    std::snprintf(b, sizeof b, "%04d-%02d-%02d", d.y, d.m, d.d);
    return b;
}

/* THE DAY ITSELF (2026-12-18). A calendar day is a rune, `day-YYYY-MM-DD`
 * (glyph `day`, seed.hpp; the desktop calendar tags days through it), and a
 * daily note is linked `on_day` to it, so the note, the calendar and anything
 * else about that day meet at ONE rune, not at a matching string (the author:
 * "the daily note is connected to the same 'day' rune as things in the calendar
 * app"). Its name carries no device tag, on purpose: every device names a day
 * the same, so two that make it offline make one. */
inline constexpr const char* kOnDay = "on_day";
inline std::string day_rune(const Day& d) { return "day-" + iso(d); }
/* The commands that make the day's rune when `exists` is false (none when it
 * is there already), exactly as the calendar makes it. */
inline std::vector<std::string> day_rune_commands(const Day& d, bool exists) {
    if (exists) return {};
    const std::string rn = day_rune(d), s = iso(d);
    return {"rune new day " + rn, "set " + rn + " date \"" + s + "\"", "set " + rn + " name \"" + s + "\"",
            "tag " + rn + " +type:day"};
}

inline bool parse_iso(std::string_view s, Day& out) {
    int y = 0, m = 0, d = 0;
    if (std::sscanf(std::string(s).c_str(), "%d-%d-%d", &y, &m, &d) != 3) return false;
    if (m < 1 || m > 12 || d < 1 || d > 31) return false;
    out = {y, m, d};
    return true;
}

inline const char* weekday_name(const Day& d) {
    // Sakamoto's method: 0 = Sunday
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = d.y - (d.m < 3);
    const int w = (y + y / 4 - y / 100 + y / 400 + t[d.m - 1] + d.d) % 7;
    static const char* names[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    return names[w];
}

/* The day `z` days after 1970-01-01 (Howard Hinnant's civil_from_days, the
 * inverse of date_query.hpp's days_from_civil). */
inline Day day_from_days(long long z) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const int d = (int)(doy - (153 * mp + 2) / 5 + 1);
    const int m = (int)(mp < 10 ? mp + 3 : mp - 9);
    return {(int)(yoe + era * 400) + (m <= 2), m, d};
}

inline std::string daily_name(const Day& d) { return "daily-" + iso(d); }

/* A template's text with its placeholders filled in. Unknown `{{…}}` are kept
 * as they are, so a template can carry braces for some other purpose. */
inline std::string fill(std::string_view tpl, const Day& day, const std::string& title, const std::string& time) {
    std::string out;
    out.reserve(tpl.size());
    std::size_t i = 0;
    while (i < tpl.size()) {
        const std::size_t open = tpl.find("{{", i);
        if (open == std::string_view::npos) break;
        const std::size_t close = tpl.find("}}", open + 2);
        if (close == std::string_view::npos) break;
        out.append(tpl.substr(i, open - i));
        const std::string key = trim(tpl.substr(open + 2, close - open - 2));
        if (key == "date") out += iso(day);
        else if (key == "title") out += title;
        else if (key == "weekday") out += weekday_name(day);
        else if (key == "time") out += time;
        else out.append(tpl.substr(open, close + 2 - open));
        i = close + 2;
    }
    out.append(tpl.substr(i));
    return out;
}

inline bool is_template(const maiz::SceneNode& n) {
    return n.glyph == "note" && std::find(n.tags.begin(), n.tags.end(), kTemplateTag) != n.tags.end();
}
/* A day's note: tagged `daily`, with its day in `date`. A template tagged
 * `daily` is the template daily notes are made from, not one of them. */
inline bool is_daily(const maiz::SceneNode& n) {
    return n.glyph == "note" && std::find(n.tags.begin(), n.tags.end(), kDailyTag) != n.tags.end() &&
           !is_template(n) && !field_value(n, "date").empty();
}
/* The template daily notes are made from: a template also tagged `daily`. */
inline bool is_daily_template(const maiz::SceneNode& n) {
    return is_template(n) && std::find(n.tags.begin(), n.tags.end(), kDailyTag) != n.tags.end();
}

/* The built-in daily template, when the database has none of its own. */
inline const char* kDefaultDaily = "# {{weekday}}, {{date}}\n\n## Today\n- [ ] \n\n## Notes\n";

} // namespace hormiga::notes
