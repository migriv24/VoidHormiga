/* render/web_events.cpp — the website's EVENT GRID.
 *
 * Moved out of render/site.cpp on 2026-11-18 and grown into a community
 * calendar (okf/concepts/website/events.md). What it learned from a hub's
 * activity calendar the author pointed at — the patterns, not the page:
 *
 *   - a card answers cost, ages and "how do I sign up" before the summary
 *     (render/event_facts.hpp), and a free event says FREE where the eye lands;
 *   - a FACET BAR: chips built from the events' own tags (`facets` names the tag
 *     prefixes, e.g. `region,age`), each with a count, plus a Free-only switch,
 *     a search box, the number of results, and a way back to everything. It
 *     sticks under the header while the visitor scrolls the list it filters;
 *   - SHOW MORE instead of a wall: `page_size` cards, then a button.
 *
 * Everything is in the page at build time. The chips, the switch and the
 * button are progressive enhancement: with scripting off every card is shown
 * and nothing is hidden behind a control that cannot work.
 *
 * The resolution and the ordering are IDENTICAL to the email's by
 * construction: same query matcher, same sort, same fallbacks. */
#include "render/event_facts.hpp"
#include "render/published.hpp" // dated_card: a database's own dated kind
#include "render/text.hpp"
#include "render/web_blocks.hpp"
#include "domain/date_query.hpp"
#include "domain/kinds.hpp"

#include <map>
#include <sstream>

namespace hormiga::web {

namespace {

std::vector<std::string> split_csv(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s + ",") {
        if (ch == ',') {
            while (!cur.empty() && cur.back() == ' ') cur.pop_back();
            size_t a = 0;
            while (a < cur.size() && cur[a] == ' ') ++a;
            if (a < cur.size()) out.push_back(cur.substr(a));
            cur.clear();
        } else {
            cur += (char)std::tolower((unsigned char)ch);
        }
    }
    return out;
}

// a facet value as a person reads it: "eugene-metro" -> "Eugene Metro", "0-4" stays
std::string facet_label(const std::string& v) {
    bool digit = false;
    for (char ch : v) digit = digit || std::isdigit((unsigned char)ch);
    return digit ? v : humanize(v);
}

} // namespace

void event_grid(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string q = field_value(n, "query");
    const std::string cap = c.text(n, "caption");
    const std::string detail = field_value(n, "detail");
    const int limit = hormiga::doc_field_int(n, "limit", 0);
    const int page = hormiga::doc_field_int(n, "page_size", 0);
    const std::string sort = field_value(n, "sort");
    const std::string ekind = field_value(n, "kind"); // "" = events (domain/kinds.hpp)

    std::vector<const maiz::SceneNode*> evs;
    for (const auto& dn : c.data.nodes)
        if (hormiga::kinds::in_event_grid(dn, ekind) && hormiga::query_matches(q, c.data, dn, c.today) &&
            !c.hidden(dn.name))
            evs.push_back(&dn);
    if (sort == "name") {
        std::stable_sort(evs.begin(), evs.end(), [&](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            return c.title_of(*a) < c.title_of(*b);
        });
    } else {
        const bool desc = sort == "date-desc";
        std::stable_sort(evs.begin(), evs.end(), [&](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            const std::string da = hormiga::kinds::grid_date(*a), db = hormiga::kinds::grid_date(*b);
            // an undated event holds its place at the end rather than jumping to the front as ""
            if (da.empty() != db.empty()) return db.empty();
            return desc ? db < da : da < db;
        });
    }
    if (limit > 0 && (int)evs.size() > limit) evs.resize((size_t)limit);

    /* ── THE FACETS, read off the events that are actually shown ─────────── */
    std::vector<std::string> facet_keys;
    bool want_free = false;
    for (const std::string& f : split_csv(field_value(n, "facets"))) {
        if (f == "free" || f == "cost") want_free = true;
        else facet_keys.push_back(f);
    }
    // prefix -> value -> count, in first-seen order of prefixes
    std::map<std::string, std::map<std::string, int>> counts;
    int n_free = 0;
    auto facets_of = [&](const maiz::SceneNode& dn) {
        std::string out;
        for (const std::string& t : dn.tags)
            for (const std::string& k : facet_keys)
                if (t.size() > k.size() + 1 && t.compare(0, k.size(), k) == 0 && t[k.size()] == ':')
                    out += (out.empty() ? "" : " ") + t;
        return out;
    };
    for (const auto* ev : evs) {
        for (const std::string& t : ev->tags)
            for (const std::string& k : facet_keys)
                if (t.size() > k.size() + 1 && t.compare(0, k.size(), k) == 0 && t[k.size()] == ':')
                    ++counts[k][t.substr(k.size() + 1)];
        if (hormiga::events::is_free(field_value(*ev, "cost"))) ++n_free;
    }
    const bool facet_bar = !counts.empty() || (want_free && n_free > 0);
    if (!facet_keys.empty() && counts.empty())
        c.log("info", n.name + ": no shown event carries a tag under '" + field_value(n, "facets") +
                          "' - tag events like `region:north` to get filter chips");

    if (!cap.empty()) h << "<p class=\"meta caption\">" << html_escape(cap) << "</p>\n";
    /* THE SEARCH BOX IS OPTIONAL (2026-08-20): `auto` shows it once there are
     * five or more cards — below that a visitor's eye beats the keyboard. With a
     * facet bar it lives IN the bar, so there is one place to narrow the list. */
    const std::string ev_search = field_value(n, "search");
    const bool ev_filter = ev_search == "on" || (ev_search != "off" && evs.size() >= 5);
    const std::string gid = "eg-" + n.name;
    if (facet_bar) {
        h << "<div class=\"facetbar reveal\" data-for=\"" << html_escape(gid) << "\" role=\"search\">"
          << "<div class=\"facet-row\">";
        if (ev_filter)
            h << "<input class=\"facet-search\" type=\"search\" placeholder=\""
              << html_escape(c.ui("Search events", "Buscar eventos")) << "\" aria-label=\""
              << html_escape(c.ui("Search events", "Buscar eventos")) << "\">";
        if (want_free && n_free > 0)
            h << "<label class=\"chip toggle\"><input type=\"checkbox\" class=\"facet-free\"> "
              << html_escape(c.ui("Free only", "Solo gratis")) << " <span class=\"n\">" << n_free
              << "</span></label>";
        h << "<span class=\"facet-count\" data-one=\"" << html_escape(c.ui("event", "evento"))
          << "\" data-many=\"" << html_escape(c.ui("events", "eventos")) << "\">" << evs.size() << " "
          << html_escape(evs.size() == 1 ? c.ui("event", "evento") : c.ui("events", "eventos")) << "</span>"
          << "<button type=\"button\" class=\"facet-clear\" hidden>" << html_escape(c.ui("Clear", "Borrar"))
          << "</button></div>\n";
        for (const std::string& k : facet_keys) {
            auto it = counts.find(k);
            if (it == counts.end()) continue;
            h << "<div class=\"facet-row chips\" data-facet=\"" << html_escape(k) << "\"><span class=\"facet-name\">"
              << html_escape(humanize(k)) << "</span>";
            for (const auto& [v, cnt] : it->second)
                h << "<button type=\"button\" class=\"chip\" aria-pressed=\"false\" data-value=\""
                  << html_escape(k + ":" + v) << "\">" << html_escape(facet_label(v)) << " <span class=\"n\">"
                  << cnt << "</span></button>";
            h << "</div>\n";
        }
        h << "</div>\n";
    }
    h << "<div id=\"" << html_escape(gid) << "\" class=\"cards events" << grid_cols_class(n)
      << (ev_filter && !facet_bar ? " filterable" : "") << (facet_bar ? " faceted" : "") << " reveal\""
      << (page > 0 ? " data-page=\"" + std::to_string(page) + "\"" : "") << ">\n";
    int idx = 0;
    for (const maiz::SceneNode* ev : evs) {
        const maiz::SceneNode& dn = *ev;
        const bool more = page > 0 && idx++ >= page; // beyond the first page: shown by "Show more"
        if (dn.glyph != "event") { // a database's own dated kind: its name, date and line only
            h << hormiga::published::dated_card(dn, human_date(hormiga::kinds::grid_date(dn), c.lang),
                                                c.icon("calendar"), c.icon("tag"));
            continue;
        }
        const std::string st = field_value(dn, "start_time");
        const std::string et = field_value(dn, "end_time");
        const std::string cost = field_value(dn, "cost");
        const bool free = hormiga::events::is_free(cost);
        // the search box searches the visible prose as well as the tags
        std::string tagbag = c.title_of(dn) + " " + field_value(dn, "venue") + " " + cost + " ";
        for (const auto& t : dn.tags) tagbag += t + " ";
        const std::string bar = field_value(dn, "color");
        h << "<article class=\"card event" << (free ? " is-free" : "") << "\" data-tags=\""
          << html_escape(tagbag) << "\"";
        if (const std::string fs = facets_of(dn); !fs.empty()) h << " data-facets=\"" << html_escape(fs) << "\"";
        if (free) h << " data-free=\"1\"";
        if (more) h << " data-more=\"1\"";
        if (bar.size() >= 4 && bar[0] == '#') h << " style=\"--card-accent:" << html_escape(bar) << "\"";
        h << ">";
        // the first facet's value is the card's eyebrow: where, or for whom
        if (!facet_keys.empty())
            for (const std::string& t : dn.tags)
                if (t.rfind(facet_keys.front() + ":", 0) == 0) {
                    h << "<p class=\"eyebrow\">" << html_escape(facet_label(t.substr(facet_keys.front().size() + 1)))
                      << "</p>";
                    break;
                }
        if (free) h << "<span class=\"badge free\">" << html_escape(c.ui("Free", "Gratis")) << "</span>";
        h << "<h3>" << html_escape(c.title_of(dn)) << "</h3>";
        /* THREE FACTS, THREE ROWS (2026-08-20): a date, a time and a place are
         * different kinds of fact; each its own line and its own mark. */
        const std::string date_s = field_value(dn, "date").empty() ? lang_text(dn, "days", c.lang) : field_value(dn, "date");
        auto row = [&](const char* icon, const std::string& text, const char* cls = "") {
            if (text.empty()) return;
            h << "<p class=\"meta-row " << cls << "\">" << c.icon(icon) << "<span>" << html_escape(text)
              << "</span></p>";
        };
        row("calendar", human_date(date_s, c.lang), "when");
        if (!st.empty()) row("clock", st + (et.empty() ? std::string() : " \xe2\x80\x93 " + et));
        row("map-pin", field_value(dn, "venue"));
        row("baby", hormiga::events::ages_label(field_value(dn, "ages"), c.lang));
        if (!free) row("circle-dollar-sign", hormiga::events::cost_label(cost, c.lang));
        if (!field_value(dn, "virtual").empty())
            row("video", c.ui("Online option available", "Opcion en linea disponible"));
        if (detail != "title") {
            std::string sum = c.text(dn, "summary");
            if (sum.empty()) sum = field_value(dn, "summary");
            if (detail != "full") sum = clip(sum, 220);
            if (!sum.empty()) h << "<p>" << html_escape(sum) << "</p>";
        }
        // nobody can register for yesterday: a past event keeps its facts and loses the button
        int py = 0, pm = 0, pd = 0;
        const bool past = hormiga::parse_iso_date(field_value(dn, "date"), py, pm, pd) &&
                          hormiga::days_from_civil(py, pm, pd) < c.today;
        if (const std::string reg = field_value(dn, "register"); !reg.empty() && !past)
            h << "<p class=\"card-cta\"><a class=\"btn small\" href=\"" << html_escape(href_of(reg))
              << "\" rel=\"noopener\">" << c.icon("ticket") << html_escape(c.ui("Register", "Inscribirse"))
              << "</a></p>";
        h << "</article>\n";
    }
    h << "</div>\n";
    if (page > 0 && (int)evs.size() > page)
        h << "<p class=\"more-wrap\"><button type=\"button\" class=\"btn ghost show-more\" data-for=\""
          << html_escape(gid) << "\">" << html_escape(c.ui("Show more", "Ver mas")) << "</button></p>\n";
    if (facet_bar)
        h << "<p class=\"empty facet-empty\" data-for=\"" << html_escape(gid) << "\" hidden>"
          << html_escape(c.ui("No events match these filters.", "Ningun evento coincide con estos filtros."))
          << "</p>\n";
    if (evs.empty())
        h << "<p class=\"empty\">"
          << html_escape(c.ui("Nothing scheduled right now.", "No hay nada programado por ahora.")) << "</p>\n";
}

} // namespace hormiga::web
