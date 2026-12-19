/* notes_smoke.cpp — what a note's text means (domain/notes.hpp), checked with no
 * window: its [[links]] and the edges they keep in step, its to-dos, its
 * template, its day. Hormiga Notes, 2026-11-30.
 *
 * The case that matters most is the RENAME: a link whose target was renamed
 * since the text was written no longer resolves, and the edge it made must NOT
 * be swept away by the next edit of some other line. Edges follow the text by
 * difference, never by sweep. */
#include "../src/domain/date_query.hpp"
#include "../src/domain/notes.hpp"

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

namespace nt = hormiga::notes;

static maiz::SceneNode node(const std::string& name, const std::string& glyph) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    return n;
}
static void field(maiz::SceneNode& n, const std::string& k, const std::string& v) {
    maiz::SceneField f;
    f.key = k;
    f.value_json = "\"" + v + "\"";
    f.is_string = true;
    n.fields.push_back(f);
}
static void wire(maiz::Scene& s, const std::string& a, const std::string& b, const std::string& rel) {
    maiz::SceneWire w;
    w.from = a;
    w.to = b;
    w.relation = rel;
    s.wires.push_back(w);
}
static bool has(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

int main() {
    // ── LINKS ────────────────────────────────────────────────────────────────
    {
        const auto l = nt::links_in("see [[maria-lopez]] and [[Food Drive|the drive]], not [[]] or [[a\nb]]");
        CHECK(l.size() == 2);
        CHECK(l[0].target == "maria-lopez" && l[0].shown == "maria-lopez");
        CHECK(l[1].target == "Food Drive" && l[1].shown == "the drive");
        const auto nested = nt::links_in("[[a [[b]]");
        CHECK(nested.size() == 1 && nested[0].target == "b");
        CHECK(nt::links_in("[[unclosed").empty());
    }
    maiz::Scene s;
    s.nodes.push_back(node("maria-lopez", "contact"));
    field(s.nodes.back(), "display_name", "María López");
    s.nodes.push_back(node("food-drive", "event"));
    s.nodes.push_back(node("birthday-2", "event"));
    s.nodes.push_back(node("walk", "note"));
    s.nodes.push_back(node("venue", "note"));
    {
        // by name, and by the slug of a title typed by hand
        CHECK(nt::resolve(s, "maria-lopez") && nt::resolve(s, "maria-lopez")->name == "maria-lopez");
        CHECK(nt::resolve(s, "María López") && nt::resolve(s, "María López")->name == "maria-lopez");
        CHECK(nt::resolve(s, "Food Drive") && nt::resolve(s, "Food Drive")->name == "food-drive");
        CHECK(!nt::resolve(s, "nobody"));
        // a self-link is no link
        CHECK(nt::resolved_targets(s, "[[walk]] [[venue]]", "walk").size() == 1);
        // written so it still reads well, and still finds its rune
        CHECK(nt::link_text("maria-lopez", "María López") == "[[María López]]");
        CHECK(nt::link_text("birthday-2", "Birthday") == "[[birthday-2|Birthday]]");
        CHECK(nt::link_text("venue", "") == "[[venue]]");
    }
    {
        // a new link is linked; nothing is unlinked that was never there
        const auto c = nt::link_commands(s, "walk", "", "met [[María López]] at [[Food Drive]]");
        CHECK(c.size() == 2);
        CHECK(has(c, "link walk maria-lopez --relation mentions"));
        CHECK(has(c, "link walk food-drive --relation mentions"));
    }
    wire(s, "walk", "maria-lopez", "mentions");
    wire(s, "walk", "food-drive", "mentions");
    wire(s, "walk", "renamed-since", "mentions"); // its target was renamed: the text no longer resolves it
    {
        // the same links: nothing to do
        CHECK(nt::link_commands(s, "walk", "met [[María López]] at [[Food Drive]]",
                                "met [[maria-lopez]] at [[Food Drive]] today")
                  .empty());
        // one link removed: exactly that one unlinked; the renamed target's edge kept
        const auto c = nt::link_commands(s, "walk", "met [[María López]] at [[Food Drive]] [[old-name]]",
                                         "met [[María López]] [[old-name]]");
        CHECK(c.size() == 1 && c[0] == "unlink walk food-drive --relation mentions");
        // an edge the text never named (made by hand, another relation) is not the text's to remove
        wire(s, "walk", "venue", "about");
        CHECK(nt::link_commands(s, "walk", "[[venue]]", "").empty()); // no `mentions` edge to venue
    }
    {
        // A SHARED DATABASE: every name carries its device's tag, so a title's
        // slug is not its name, and only the title index finds the rune
        maiz::Scene sh;
        sh.nodes.push_back(node("venue-walk-3fa9", "note"));
        field(sh.nodes.back(), "title", "Venue walk");
        sh.nodes.push_back(node("ana-ruiz-3fa9", "contact"));
        field(sh.nodes.back(), "display_name", "Ana Ruiz");
        sh.nodes.push_back(node("birthday-3fa9", "event"));
        field(sh.nodes.back(), "title_en", "Birthday");
        sh.nodes.push_back(node("birthday-3fa9-2", "event"));
        field(sh.nodes.back(), "title_en", "Birthday");
        sh.nodes.push_back(node("layer", "maplayer")); // a view rune: no title field, never indexed
        field(sh.nodes.back(), "title", "Venue walk");
        const nt::TitleIndex ix = nt::index_titles(sh);
        CHECK(!nt::resolve(sh, "Venue walk")); // no index: not found
        CHECK(nt::resolve(sh, "Venue walk", &ix) && nt::resolve(sh, "Venue walk", &ix)->name == "venue-walk-3fa9");
        CHECK(nt::resolve(sh, "Ana Ruiz", &ix) && nt::resolve(sh, "Ana Ruiz", &ix)->name == "ana-ruiz-3fa9");
        CHECK(nt::link_text("venue-walk-3fa9", "Venue walk", &ix) == "[[Venue walk]]");
        // two runes share a title: the second is written by name, and still found
        CHECK(nt::link_text("birthday-3fa9-2", "Birthday", &ix) == "[[birthday-3fa9-2|Birthday]]");
        CHECK(nt::resolve(sh, "birthday-3fa9-2", &ix)->name == "birthday-3fa9-2");
        const auto c = nt::link_commands(sh, "venue-walk-3fa9", "", "with [[Ana Ruiz]]", &ix);
        CHECK(c.size() == 1 && c[0] == "link venue-walk-3fa9 ana-ruiz-3fa9 --relation mentions");
        // the daily note's tagged name keeps its title's slug as its stem: it never renames
        CHECK(hormiga::naming::stem_of("daily-2026-11-30-3fa9", "daily-2026-11-30"));
    }
    {
        const auto back = nt::backlinks(s, "maria-lopez");
        CHECK(back.size() == 1 && back[0].from == "walk" && back[0].relation == "mentions");
        CHECK(nt::backlinks(s, "nobody").empty());
    }
    {
        std::string typed;
        std::size_t start = 0;
        const std::string t = "see [[Mar";
        CHECK(nt::open_link_at(t, t.size(), typed, start) && typed == "Mar" && start == 4);
        CHECK(!nt::open_link_at("see [[done]] after", 18, typed, start));
        CHECK(!nt::open_link_at("no link here", 5, typed, start));
    }

    // ── TASKS ────────────────────────────────────────────────────────────────
    {
        const std::string t = "# Today\n- [ ] call Ana\n  - [x] sub done\n* [X] star\nnot - [ ] a task\n- [] nope";
        const auto tasks = nt::tasks_in(t);
        CHECK(tasks.size() == 3);
        CHECK(!tasks[0].done && tasks[0].text == "call Ana" && tasks[0].line == 1);
        CHECK(tasks[1].done && tasks[1].indent == 2);
        CHECK(tasks[2].done);
        const std::string ticked = nt::set_task(t, tasks[0].box, true);
        CHECK(ticked.find("- [x] call Ana") != std::string::npos);
        CHECK(nt::tasks_in(ticked)[0].done);
        CHECK(nt::set_task(ticked, tasks[0].box, false) == t);
        CHECK(nt::set_task(t, 0, true) == t); // not a box: unchanged
    }

    // ── TEMPLATES AND DAYS ───────────────────────────────────────────────────
    {
        const nt::Day d{2026, 11, 30};
        CHECK(nt::iso(d) == "2026-11-30");
        CHECK(std::string(nt::weekday_name(d)) == "Monday");
        CHECK(nt::daily_name(d) == "daily-2026-11-30");
        CHECK(nt::fill("{{weekday}} {{date}} {{ title }} {{time}} {{other}}", d, "Walk", "09:30") ==
              "Monday 2026-11-30 Walk 09:30 {{other}}");
        nt::Day p;
        CHECK(nt::parse_iso("2026-02-03", p) && p.y == 2026 && p.m == 2 && p.d == 3);
        CHECK(!nt::parse_iso("soon", p));
        const nt::Day back = nt::day_from_days(hormiga::days_from_civil(2026, 11, 30));
        CHECK(back.y == 2026 && back.m == 11 && back.d == 30);
        const nt::Day leap = nt::day_from_days(hormiga::days_from_civil(2024, 2, 29));
        CHECK(leap.y == 2024 && leap.m == 2 && leap.d == 29);
        // the daily name is the slug of the daily title, so the name never moves
        CHECK(hormiga::naming::slug("Daily " + nt::iso(d)) == nt::daily_name(d));
        // the day itself: one rune every device names the same, made only when missing (2026-12-18)
        CHECK(nt::day_rune(d) == "day-2026-11-30");
        CHECK(nt::day_rune_commands(d, true).empty());
        const auto made = nt::day_rune_commands(d, false);
        CHECK(made.size() == 4 && made[0] == "rune new day day-2026-11-30" && made[3] == "tag day-2026-11-30 +type:day");
    }
    {
        maiz::SceneNode daily = node("daily-2026-11-30", "note");
        daily.tags = {"daily"};
        field(daily, "date", "2026-11-30");
        maiz::SceneNode tpl = node("daily-template", "note");
        tpl.tags = {"template", "daily"};
        maiz::SceneNode undated = node("x", "note");
        undated.tags = {"daily"};
        CHECK(nt::is_daily(daily) && !nt::is_template(daily));
        CHECK(nt::is_template(tpl) && nt::is_daily_template(tpl) && !nt::is_daily(tpl));
        CHECK(!nt::is_daily(undated));
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "notes_smoke: ok\n";
    return 0;
}
