/* ui/calendar_index.cpp — what is on the calendar on a day (split out of
 * ui/calendar.cpp 2026-12-04, when spans of days pushed it over its budget).
 *
 * `cal_entries_on` is the one answer every calendar surface asks: the desktop
 * grid, its export, Hormiga Calendar's views (phone/calapp.cpp), the phone's
 * agenda. A day holds the runes dated on it, the spans that cover it (C3b), the
 * occurrences of recurring runes that fall on it (C3a), and the tasks finished
 * on it (domain/tasks.hpp, `done_at`); each styled by the map's rules, its tags
 * and Allomone's `cal` surface. */
#include "app/app_internal.hpp"
#include "domain/rrule.hpp"    // C3a: recurrence, expanded for the grid
#include "domain/tasks.hpp"    // a done task sits where it happened
#include "domain/timeline.hpp" // spans of days (C3b)

#include <algorithm>
#include <unordered_map>

/* THE DATED RUNES, INDEXED ONCE PER CHANGE (2026-10-25). A month grid asks
 * for 42 days a frame, and each ask read every rune's date: 2×10^7 field reads a
 * frame at 5×10^5 runes, which is seconds a frame. The index holds each dated
 * rune under its own day, and the recurring ones apart, because a rule can put
 * an occurrence on any day. Rebuilt when the model changes or the scene moves. */
namespace {
struct DatedIndex {
    const maiz::SceneNode* base = nullptr;
    std::size_t count = ~std::size_t(0);
    unsigned gen = ~0u;
    std::unordered_map<int, std::vector<std::size_t>> by_day; // y*10000 + m*100 + d
    std::vector<std::size_t> recurring;                        // an understood rule
    std::vector<int> start;                                    // node → its own day key
    /* SPANS OF DAYS (C3b, 2026-12-04): a rune whose `end_date` is after its
     * `date` is on every day between, so a two-day festival is on its second
     * day too. Kept apart, as the recurring ones are: any day may be inside one. */
    std::vector<std::size_t> spans;
    std::vector<int> length; // node → days after its first that it also covers
};
int day_key(int y, int m, int d) { return y * 10000 + m * 100 + d; }
} // namespace

std::vector<HormigaApp::CalEntry> HormigaApp::cal_entries_on(int y, int m,
                                                             int d) const {
    static DatedIndex ix;
    if (ix.base != scene.nodes.data() || ix.count != scene.nodes.size() || ix.gen != model_gen) {
        ix = {};
        ix.base = scene.nodes.data();
        ix.count = scene.nodes.size();
        ix.gen = model_gen;
        ix.start.assign(scene.nodes.size(), 0);
        ix.length.assign(scene.nodes.size(), 0);
        for (std::size_t i = 0; i < scene.nodes.size(); ++i) {
            const auto& node = scene.nodes[i];
            if (node.glyph == "map") continue;
            // `day` runes are date-keyed TAG holders, not scheduled entries — they
            // get a subtle cell indicator (cal_day_tags), never an entry row.
            if (node.glyph == "day") continue;
            // a NOTE about a day sits beside it (HormigaApp::notes_on), never
            // among its entries: these are what the calendar exports and
            // publishes, and a note is the internal-notes class (2026-11-30)
            if (node.glyph == "note") continue;
            int yy, mm, dd;
            std::string ds = hormiga::temper::field_value(node, "date");
            const auto* own = hormiga::kinds::current().find(node.glyph);
            if (own && own->builtin) own = nullptr;
            if (own) ds = hormiga::kinds::current().date_of(node); // its own date field, when it is `dated`
            /* A DONE TASK is where it happened (2026-12-04, domain/tasks.hpp):
             * "a task doesn't have a specific time that it exists in, until it
             * is checked off" — and then it does: its `done_at`. */
            if (long long done = 0; hormiga::tasks::is_task(node) && hormiga::tasks::done_day(node, done)) {
                const hormiga::timeline::Ymd c = hormiga::timeline::ymd_of(done);
                ix.start[i] = day_key(c.y, c.m, c.d);
                ix.by_day[ix.start[i]].push_back(i);
                continue;
            }
            if (std::sscanf(ds.c_str(), "%d-%d-%d", &yy, &mm, &dd) != 3) continue;
            ix.start[i] = day_key(yy, mm, dd);
            ix.by_day[ix.start[i]].push_back(i);
            int ey = 0, em = 0, ed = 0;
            if (std::sscanf(hormiga::temper::field_value(node, "end_date").c_str(), "%d-%d-%d", &ey, &em, &ed) == 3) {
                const long long len = hormiga::days_from_civil(ey, em, ed) - hormiga::days_from_civil(yy, mm, dd);
                ix.length[i] = (int)std::clamp(len, 0LL, 3660LL); // ten years: past that, a typo
            }
            const std::string rr = hormiga::temper::field_value(node, "rrule");
            const hormiga::rrule::Rule rule = hormiga::rrule::parse(rr);
            if (!rr.empty() && rule.freq != hormiga::rrule::Freq::None && rule.understood) ix.recurring.push_back(i);
            else if (ix.length[i] > 0) ix.spans.push_back(i);
        }
    }
    std::vector<std::size_t> cand;
    const int want = day_key(y, m, d);
    if (auto it = ix.by_day.find(want); it != ix.by_day.end()) cand = it->second;
    for (const std::size_t i : ix.recurring)
        if (ix.start[i] != want) cand.push_back(i); // already a candidate on its own day
    const long long want_day = hormiga::days_from_civil(y, m, d);
    for (const std::size_t i : ix.spans) {
        const long long first = hormiga::days_from_civil(ix.start[i] / 10000, ix.start[i] / 100 % 100, ix.start[i] % 100);
        if (first < want_day && want_day <= first + ix.length[i]) cand.push_back(i);
    }
    std::sort(cand.begin(), cand.end()); // the scene's order, as the scan had it

    std::vector<CalEntry> out;
    const maiz::SceneNode* view = scene.find(map_sel);
    std::vector<MapRule> rules;
    if (view) rules = parse_view_rules_of(*view);
    for (const std::size_t ci : cand) {
        const auto& node = scene.nodes[ci];
        const int yy = ix.start[ci] / 10000, mm = ix.start[ci] / 100 % 100, dd = ix.start[ci] % 100;
        const auto* own = hormiga::kinds::current().find(node.glyph);
        if (own && own->builtin) own = nullptr;
        /* RECURRENCE (C3a, 2026-09-11). An entry lands on this day if its own
         * date IS this day, or if its rule puts an occurrence here.
         *
         * Before this, a recurring event appeared on NO day at all: `days` was
         * free text the newsletter printed and the grid could not read, so a
         * standing monthly meeting — the most ordinary thing an outreach
         * organization owns — was invisible on its own calendar while the
         * importer could read somebody else's. The occurrence is a PROJECTION,
         * never a stored rune: `calendar.md`'s standing rule is *recurrence is
         * modeled, not simulated*, and phantom runes are what that forbids. */
        bool hit = (yy == y && mm == m && dd == d);
        /* A recurring span is decided below, by its occurrences; one whose rule
         * cannot be read is a plain span, as the index filed it. */
        if (!hit && ix.length[ci] > 0 && std::binary_search(ix.recurring.begin(), ix.recurring.end(), ci)) {
            // a recurring span: decided below, by its occurrences
        } else if (!hit && ix.length[ci] > 0) {
            const long long first = hormiga::days_from_civil(yy, mm, dd);
            hit = first < want_day && want_day <= first + ix.length[ci];
        }
        if (!hit) {
            const std::string rr = hormiga::temper::field_value(node, "rrule");
            if (rr.empty()) continue;
            const hormiga::rrule::Rule rule = hormiga::rrule::parse(rr);
            if (rule.freq == hormiga::rrule::Freq::None || !rule.understood)
                continue;
            const hormiga::rrule::Date start{yy, mm, dd}, here{y, m, d};
            /* a recurring SPAN is on this day if an occurrence began up to its
             * length before (a weekend retreat every month) */
            const hormiga::timeline::Ymd back = hormiga::timeline::ymd_of(want_day - ix.length[ci]);
            const hormiga::rrule::Date from{back.y, back.m, back.d};
            if (!ix.length[ci] && hormiga::rrule::expand(start, rule, here, here).empty()) continue;
            if (ix.length[ci] && hormiga::rrule::expand(start, rule, from, here).empty()) continue;
            hit = true;
        }
        if (!hit) continue;
        // C4a: kind + tag FILTER (privacy — a published calendar shows only
        // what's chosen; incidents can be sensitive, so hide them by default
        // of the kind filter, never by accident)
        if (cal_kind == 1 && node.glyph != "event") continue;
        if (cal_kind == 2 && node.glyph != "incident") continue;
        if (cal_filter[0] && !maiz::node_matches(cal_filter, node)) continue;
        CalEntry e{&node, nullptr, 0, node.glyph == "incident"};
        e.col = e.incident                ? IM_COL32(200, 50, 50, 255)
                : node.glyph == "event"   ? IM_COL32(63, 111, 174, 255)
                : node.glyph == "task"    ? IM_COL32(47, 127, 216, 255)
                : own                     ? (ImU32)kind_colour_u32(own->color, IM_COL32(110, 110, 118, 255))
                                          : IM_COL32(110, 110, 118, 255);
        if (own) e.icon = kind_icon_named(own->icon);
        for (const auto& r : rules) {
            if (r.tags.empty() || !maiz::node_matches(rule_expr_of(r), node))
                continue;
            color_value(r.color, e.col);
            for (const auto& ic : kMarkerIcons)
                if (r.icon == ic.tag) e.icon = ic.glyph;
            break;
        }
        if (const std::string* g = hormiga::bestow::given_color(node.name)) color_value(*g, e.col); // a shape's
        std::string ct = tag_value(node, "color"); // explicit tags win
        color_value(ct, e.col);
        std::string it = tag_value(node, "icon");
        for (const auto& ic : kMarkerIcons)
            if (it == ic.tag) e.icon = ic.glyph;
        // ALLOMONE, the `cal` surface. `when upcoming "3" then cal-color "…"`
        // is the calendar rule the bespoke engine could never express, because
        // "three days from now" is not a tag — which is the whole argument for
        // the predicate seam, arriving on the surface that needed it most.
        if (const AlloStyle* st = allo_style_for("cal", node.name)) {
            if (st->has_color) e.col = st->rgba;
            for (const auto& ic : kMarkerIcons)
                if (st->icon == ic.tag) e.icon = ic.glyph;
        }
        out.push_back(e);
    }
    // Sorted by `cal.priority` DESCENDING first, then by clock. A day with
    // fifteen entries shows five; which five is a decision, and Max over
    // priority is how a script makes it — the loudest opinion wins, and
    // several scripts can shout without one silencing another.
    std::sort(out.begin(), out.end(), [this](const CalEntry& a, const CalEntry& b) {
        const AlloStyle* pa = allo_style_for("cal", a.node->name);
        const AlloStyle* pb = allo_style_for("cal", b.node->name);
        double wa = pa ? pa->priority : 0, wb = pb ? pb->priority : 0;
        if (wa != wb) return wa > wb;
        // by the clock, not the text: "9:00 AM" before "10:00 AM"
        return hormiga::timeline::parse_minutes(hormiga::temper::field_value(*a.node, "start_time")) <
               hormiga::timeline::parse_minutes(hormiga::temper::field_value(*b.node, "start_time"));
    }); // all-day (no time, -1) first, then by clock
    return out;
}
