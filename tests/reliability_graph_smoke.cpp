/* reliability_graph_smoke — phase 3, publishing (okf/concepts/platform/
 * reliability.md §4): a serving device links its profile to six measure runes
 * through a real Void Core; quiet writes; withdrawing; and a member reading
 * defensively (stale, self-contradicting and claimed-but-unmeasured). */
#include <algorithm>
#include "domain/chambers.hpp"
#include "domain/kinds.hpp"
#include "domain/reliability_graph.hpp"

#include "voidmaiz/project.hpp"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

namespace rel = hormiga::reliability;
namespace gr = hormiga::reliability::graph;

static maiz::Scene project(maiz::Core& core) {
    maiz::ProjectOptions po;
    po.mantle = gr::kMantle;
    return maiz::project_scene(core, po);
}
static bool run(maiz::Core& core, const std::vector<std::string>& cmds) {
    for (const auto& c : cmds) {
        const auto r = core.dispatch(c);
        if (!r.ok) {
            std::printf("  refused: %s\n", c.c_str());
            return false;
        }
    }
    return true;
}

int main() {
    maiz::Core core;
    hormiga::chambers::register_glyphs(core);
    CHECK(run(core, {"mantle new network", "use network"}));
    const std::string fp = "1e4642668865a1c8", me = gr::profile_of(fp);
    CHECK(me == "p-1e4642668865");
    hormiga::chambers::Self self{fp, "station", "#336699", "station", "linux", true, "2026-12-20"};
    CHECK(run(core, hormiga::chambers::upsert_self(project(core), self)));

    rel::Summary s;
    s.tier = rel::Tier::always;
    s.availability = 0.993, s.reach = 0.7, s.mobility = 1, s.power = 1, s.capacity = 0.55, s.record = 0.97;
    s.schedule = "all the time";

    // ── the first publish makes the six runes and every edge ──────────────────
    auto c = gr::publish_commands(project(core), me, s, "station", "2026-12-20");
    CHECK(run(core, c));
    maiz::Scene sc = project(core);
    for (const char* m : gr::kMeasures) {
        const auto* r = sc.find(gr::rune_of(m));
        CHECK(r && r->glyph == "reliability");
        CHECK(r && hormiga::kinds::withheld(*r));  // never an output, by kind
    }
    CHECK(hormiga::kinds::withheld(*sc.find(me)));
    CHECK(gr::weight_of(sc, me, "availability") == 0.99);
    CHECK(gr::weight_of(sc, me, "capacity") == 0.55);
    auto p = gr::read(sc, me);
    CHECK(p && p->complete && p->summary.tier == rel::Tier::always && p->serves == "station");
    CHECK(p && p->measured == "2026-12-20" && p->summary.schedule == "all the time");

    // ── quiet: the same numbers write nothing; a small wobble writes nothing ──
    CHECK(gr::publish_commands(sc, me, s, "station", "2026-12-21").empty());
    rel::Summary wobble = s;
    wobble.availability = 0.985, wobble.record = 0.98;
    CHECK(gr::publish_commands(sc, me, wobble, "station", "2026-12-23").empty());

    // ── a real change writes only its edge, and the date ──────────────────────
    rel::Summary moved = s;
    moved.availability = 0.95, moved.tier = rel::Tier::dependable;
    c = gr::publish_commands(sc, me, moved, "station", "2026-12-24");
    std::printf("a change: %zu command(s)\n", c.size());
    CHECK(c.size() == 3);  // the availability edge, the tier, the date
    CHECK(run(core, c));
    sc = project(core);
    CHECK(gr::weight_of(sc, me, "availability") == 0.95);
    CHECK(gr::read(sc, me)->measured == "2026-12-24");

    // ── a week later with nothing changed: only the date, so it is not read as stale ──
    c = gr::publish_commands(sc, me, moved, "station", "2026-12-31");
    CHECK(c.size() == 1 && c[0].find("measured") != std::string::npos);
    CHECK(run(core, c));
    sc = project(core);

    // ── a member reads it ─────────────────────────────────────────────────────
    auto r = gr::reading_of(sc, me, "2027-01-02");
    CHECK(r.published && r.serves && !r.stale && !r.inconsistent && r.tier == rel::Tier::dependable);
    CHECK(r.conflict.empty());
    r = gr::reading_of(sc, me, "2027-01-20");  // 20 days after it was measured: stale
    CHECK(r.stale && r.tier == rel::Tier::unknown && !r.conflict.empty());

    // ── a forgery that contradicts itself is not believed ─────────────────────
    CHECK(run(core, {"set " + me + " tier \"always\""}));  // a hostile member's edit; availability is 0.95
    sc = project(core);
    r = gr::reading_of(sc, me, "2027-01-02");
    std::printf("forged: %s\n", r.conflict.c_str());
    CHECK(r.inconsistent && r.tier == rel::Tier::unknown);
    CHECK(run(core, {"set " + me + " tier \"dependable\""}));
    sc = project(core);

    // ── a claim beside a measurement that does not back it ────────────────────
    hormiga::chambers::Self laptop{"77aa55bb22cc11dd", "ana", "#aa3366", "desktop", "windows", true, "2026-12-20"};
    const std::string lp = gr::profile_of(laptop.fingerprint);
    CHECK(run(core, hormiga::chambers::upsert_self(sc, laptop)));
    CHECK(run(core, {"set " + lp + " always_on \"yes\""}));
    sc = project(core);
    r = gr::reading_of(sc, lp, "2026-12-20");
    CHECK(!r.published && r.tier == rel::Tier::unknown && r.conflict.find("says always on") != std::string::npos);
    rel::Summary occ;
    occ.tier = rel::Tier::occasional, occ.availability = 0.3, occ.reach = 0.2, occ.mobility = 0.8, occ.power = 0.4,
    occ.capacity = 0.7, occ.record = 1;
    CHECK(run(core, gr::publish_commands(sc, lp, occ, "host", "2026-12-20")));
    sc = project(core);
    r = gr::reading_of(sc, lp, "2026-12-21");
    std::printf("claim: %s\n", r.conflict.c_str());
    CHECK(r.published && r.tier == rel::Tier::occasional && r.conflict == "says always on; measured occasional");
    // the second publisher did not make the runes again
    int runes = 0;
    for (const auto& n : sc.nodes) runes += n.glyph == "reliability";
    CHECK(runes == 6);

    // ── off: every edge and field goes, in one batch ──────────────────────────
    c = gr::withdraw_commands(sc, lp);
    CHECK(c.size() == 6 + 3);  // six edges; tier, serves, measured (it never had a schedule)
    CHECK(run(core, c));
    sc = project(core);
    CHECK(!gr::read(sc, lp));
    for (const char* m : gr::kMeasures) CHECK(!gr::weight_of(sc, lp, m));
    CHECK(gr::withdraw_commands(sc, lp).empty());
    CHECK(gr::read(sc, me).has_value());  // the station's own is untouched

    // ── Fruta round 2: what is there is repaired, not only what moved ─────────
    {
        maiz::Core c2;
        hormiga::chambers::register_glyphs(c2);
        CHECK(run(c2, {"mantle new network", "use network"}));
        CHECK(run(c2, hormiga::chambers::upsert_self(project(c2), self)));
        CHECK(run(c2, gr::publish_commands(project(c2), me, s, "station", "2026-12-20")));
        // a nudge under the 0.02 that keeps writes quiet, across the line "always" needs
        CHECK(run(c2, {"link " + me + " " + gr::rune_of("availability") + " --relation reliability --weight 0.975"}));
        auto sc2 = project(c2);
        CHECK(gr::reading_of(sc2, me, "2026-12-21").inconsistent);
        auto fix = gr::publish_commands(sc2, me, s, "station", "2026-12-21");
        CHECK(fix.size() == 2);  // the availability edge back to 0.99, and the date
        CHECK(run(c2, fix));
        sc2 = project(c2);
        CHECK(gr::weight_of(sc2, me, "availability") == 0.99 && !gr::reading_of(sc2, me, "2026-12-21").inconsistent);
        // a date from the future is due, not left standing
        CHECK(run(c2, {"set " + me + " measured \"2031-01-01\""}));
        fix = gr::publish_commands(project(c2), me, s, "station", "2026-12-21");
        CHECK(fix.size() == 1 && fix[0] == "set " + me + " measured \"2026-12-21\"");
        // `today` that is not a date writes nothing at all
        CHECK(gr::publish_commands(project(c2), me, s, "station", "21:04 on the 21st").empty());
        // hours only from a device that serves
        fix = gr::publish_commands(project(c2), me, s, "", "2026-12-21");
        CHECK(std::find(fix.begin(), fix.end(), "set " + me + " schedule \"\"") != fix.end());
    }

    // ── phase 4: who holds this database, and can they be counted on ──────────
    {
        maiz::Core c3;
        hormiga::chambers::register_glyphs(c3);
        CHECK(run(c3, {"mantle new network", "use network"}));
        auto h = gr::holding_of(project(c3), "2026-12-20");
        CHECK(h.holders.empty() && !h.dependable && h.sentence.find("not known") != std::string::npos);

        // a laptop that hosts, occasional
        hormiga::chambers::Self lap{"aaaaaaaaaaaa", "ana", "#336699", "laptop", "linux", true, "2026-12-20"};
        CHECK(run(c3, hormiga::chambers::upsert_self(project(c3), lap)));
        rel::Summary occ;
        occ.tier = rel::Tier::occasional;
        occ.availability = 0.3, occ.reach = 0.2, occ.mobility = 0.6, occ.power = 0.5, occ.capacity = 0.4, occ.record = 0.9;
        CHECK(run(c3, gr::publish_commands(project(c3), "p-aaaaaaaaaaaa", occ, "host", "2026-12-20")));
        h = gr::holding_of(project(c3), "2026-12-20");
        CHECK(h.holders.size() == 1 && !h.dependable);
        CHECK(h.sentence == "no dependable holder: if ana's laptop (occasional) is off, members in other places cannot sync");

        // a station that is dependable: now there is someone to count on, named first
        hormiga::chambers::Self st{"bbbbbbbbbbbb", "org", "#993366", "station", "linux", true, "2026-12-20"};
        CHECK(run(c3, hormiga::chambers::upsert_self(project(c3), st)));
        rel::Summary dep;
        dep.tier = rel::Tier::dependable;
        dep.availability = 0.95, dep.reach = 0.7, dep.mobility = 1, dep.power = 1, dep.capacity = 0.5, dep.record = 0.9;
        CHECK(run(c3, gr::publish_commands(project(c3), "p-bbbbbbbbbbbb", dep, "station", "2026-12-20")));
        h = gr::holding_of(project(c3), "2026-12-20");
        CHECK(h.holders.size() == 2 && h.dependable && h.holders[0].profile == "p-bbbbbbbbbbbb");
        CHECK(h.sentence == "the station org holds this database and is dependable");

        // a month later nobody has refreshed: stale claims count for nothing
        h = gr::holding_of(project(c3), "2027-01-31");
        CHECK(!h.dependable && h.sentence.rfind("no dependable holder", 0) == 0);
        // a member who does not serve is not a holder
        hormiga::chambers::Self me{"cccccccccccc", "bo", "#000000", "phone", "android", false, "2026-12-20"};
        CHECK(run(c3, hormiga::chambers::upsert_self(project(c3), me)));
        CHECK(gr::holding_of(project(c3), "2026-12-20").holders.size() == 2);
    }

    // ── a profile that is not one, or missing, publishes nothing ──────────────
    CHECK(gr::publish_commands(sc, "p-000000000000", s, "host", "2026-12-20").empty());
    CHECK(gr::publish_commands(sc, gr::rune_of("reach"), s, "host", "2026-12-20").empty());
    // ...unless the batch these follow makes it: a station's first start publishes at once
    {
        const auto first = gr::publish_commands(sc, "p-000000000000", s, "station", "2026-12-20", true);
        int links = 0;
        for (const auto& x : first) links += x.rfind("link p-000000000000 ", 0) == 0;
        CHECK(links == 6);
        CHECK(std::find(first.begin(), first.end(), "set p-000000000000 measured \"2026-12-20\"") != first.end());
        CHECK(gr::publish_commands(sc, gr::rune_of("reach"), s, "station", "2026-12-20", true).empty());
    }
    CHECK(!gr::detail::days_of("2026-13-01") && !gr::detail::days_of("yesterday"));
    CHECK(*gr::detail::days_of("1970-01-01") == 0 && *gr::detail::days_of("2026-12-20") == 20807);

    if (failures) {
        std::printf("reliability_graph_smoke: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("reliability_graph_smoke: ok\n");
    return 0;
}
