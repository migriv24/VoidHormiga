/* spine_smoke.cpp — the phase C spine, headless.
 *
 * 1. SQLite round-trip: seed an org, save it through the Storage holiday
 *    (state blob + normalized rows), reload the blob into a fresh core, and
 *    the projected scenes must fingerprint identically. Stats must count
 *    what the seed built.
 * 2. CSV import: a messy spreadsheet (quoted commas, name collisions,
 *    unknown columns, a tags column) compiles to commands; dispatched as ONE
 *    compile_commit batch it lands the runes tagged and fielded — and one
 *    `undo` removes the entire import.
 */
#include "../src/domain/doc_actions.hpp"
#include "../src/domain/import.hpp"
#include "../src/domain/map_actions.hpp"
#include "../src/domain/rescue_import.hpp"
#include "../src/domain/seed.hpp"
#include "../src/platform/storage.hpp"
#include "../src/domain/temper.hpp"
#include "../src/domain/bestow.hpp"     // regions give categories, per canvas
#include "../src/domain/generated.hpp"  // generated shapes and their recipes
#include "../src/domain/workspaces.hpp" // the demos of the kinds release
#include "../src/domain/date_query.hpp" // date_field_of
#include "../src/domain/naming.hpp"     // names follow titles
#include "../src/domain/submission.hpp" // the decoder follow_title reads with

#include "voidmaiz/embed.hpp"
#include "voidmaiz/gesture.hpp"
#include "voidmaiz/project.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <sstream>

static int failures = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            ++failures;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                          \
    } while (0)

static std::string fingerprint(const maiz::Scene& s) {
    std::ostringstream out;
    out << s.mantle << "\n";
    for (const auto& n : s.nodes) {
        out << n.name << "|" << n.glyph << "|";
        for (const auto& t : n.tags) out << "@" << t;
        for (const auto& f : n.fields) out << f.key << "=" << f.value_json << ";";
        out << "\n";
    }
    for (const auto& w : s.wires)
        out << w.from << ">" << w.to << "|" << w.relation << "\n";
    return out.str();
}

static maiz::Scene project(maiz::Core& c, const char* mantle) {
    maiz::ProjectOptions po;
    po.mantle = mantle;
    return maiz::project_scene(c, po);
}

int main() {
    namespace fs = std::filesystem;

    // ── seed an org ─────────────────────────────────────────────────────────
    maiz::Core a;
    hormiga::register_glyphs(a);
    hormiga::register_block_glyphs(a);
    hormiga::register_antfarm_glyphs(a);
    for (const auto& cmd : hormiga::seed_transcript()) a.dispatch(cmd);
    for (const auto& cmd : hormiga::seed_issue_transcript()) a.dispatch(cmd);

    // ── 1: the SQLite round-trip ────────────────────────────────────────────
    fs::path db = fs::temp_directory_path() / "hormiga-spine-smoke.db";
    fs::remove(db);
    {
        hormiga::Storage st(db);
        CHECK(st.ok());
        std::vector<maiz::Scene> mantles = {project(a, "demo-org"),
                                            project(a, "issue-demo")};
        CHECK(st.save(a.export_state(), mantles));
        auto stats = st.stats();
        CHECK(stats.runes == (long long)(mantles[0].nodes.size() +
                                         mantles[1].nodes.size()));
        CHECK(stats.tags > 0);
        CHECK(stats.links > 0);
        CHECK(!stats.saved_at.empty());
        CHECK(stats.bytes > 0);

        maiz::Core b(st.load_state());
        hormiga::register_glyphs(b);
        hormiga::register_block_glyphs(b);
        CHECK(fingerprint(project(b, "demo-org")) == fingerprint(project(a, "demo-org")));
        CHECK(fingerprint(project(b, "issue-demo")) ==
              fingerprint(project(a, "issue-demo")));
    }
    fs::remove(db);

    // ── 2: the CSV import ───────────────────────────────────────────────────
    std::string csv =
        "Name,Role,Email,nickname,tags\r\n"
        "Luz Maria,\"presenter, host\",luz@example.org,,lang:es status:active\r\n"
        "ray,coordinator,ray2@example.org,Ray,status:active\r\n" // collides with seed's ray
        ",organizer,,,\r\n";                                     // nameless row
    maiz::Scene before = project(a, "demo-org");
    auto res = hormiga::compile_csv_import(
        csv, "contact", hormiga::glyph_fields(a, "contact"),
        [&](const std::string& n) { return before.find(n) != nullptr; });
    CHECK(res.error.empty());
    CHECK(res.rows == 3);
    CHECK(res.notes.size() == 1); // "nickname" column ignored, reported

    a.dispatch("use demo-org");
    maiz::Result r = a.dispatch(maiz::compile_commit(res.commands));
    CHECK(r.ok);
    maiz::Scene after = project(a, "demo-org");
    const maiz::SceneNode* luz = after.find("luz-maria");
    CHECK(luz != nullptr);
    if (luz) {
        CHECK(std::find(luz->tags.begin(), luz->tags.end(), "lang:es") != luz->tags.end());
        CHECK(std::find(luz->tags.begin(), luz->tags.end(), "type:contact") !=
              luz->tags.end());
        bool role_ok = false;
        for (const auto& f : luz->fields)
            if (f.key == "role" && f.value_json.find("presenter, host") != std::string::npos)
                role_ok = true;
        CHECK(role_ok); // the quoted comma survived
    }
    CHECK(after.find("ray-2") != nullptr);      // collision suffixed, seed's ray intact
    CHECK(after.find("contact-row3") != nullptr); // nameless row got a slug
    CHECK((int)after.nodes.size() == (int)before.nodes.size() + 3);

    // the whole import is ONE undo frame
    a.dispatch("undo");
    maiz::Scene undone = project(a, "demo-org");
    CHECK((int)undone.nodes.size() == (int)before.nodes.size());
    CHECK(undone.find("luz-maria") == nullptr);

    // ── 3: the rescue import (synthetic dump — no real data in this repo) ──
    std::string orgs_j = R"([{"name":"Casa Comunal","website":"https://cc.example",)"
                         R"("contact_email":"hola@cc.example","description":"A center."}])";
    std::string contacts_j =
        R"([{"name":"Luz Maria","title":"host","email":"luz@cc.example",)"
        R"("office_phone":"","work_cell":"555-1","organization":"Casa Comunal",)"
        R"("receive_newsletter":true,"notes":"internal note"},)"
        R"({"name":"","email":"Email"}])"; // header-echo row: must be skipped
    std::string events_j =
        R"([{"title":"Cafecito","days":"Tuesday","start_time":"10:00",)"
        R"("end_time":"11:00","location":"Patio","organization":"Casa Comunal"}])";
    std::string presenters_j =
        R"([{"name":"Dr. Soto","presentation_month":"July","organization":"Nowhere Org"}])";

    maiz::Scene pre = project(a, "demo-org");
    auto ri = hormiga::compile_rescue_import(
        contacts_j, orgs_j, events_j, presenters_j,
        [&](const std::string& n) { return pre.find(n) != nullptr; });
    CHECK(ri.error.empty());
    CHECK(ri.contacts == 1 && ri.organizations == 1 && ri.events == 1 &&
          ri.presenters == 1);
    CHECK(ri.links == 2);          // luz-maria + cafecito → casa-comunal-2
    CHECK(ri.notes.size() == 1);   // dr-soto's unknown org, reported not fatal
    a.dispatch("use demo-org");
    CHECK(a.dispatch(maiz::compile_commit(ri.commands)).ok);
    maiz::Scene post = project(a, "demo-org");
    CHECK(post.find("casa-comunal-2") != nullptr); // seed collision suffixed
    const maiz::SceneNode* luz2 = post.find("luz-maria");
    CHECK(luz2 != nullptr);
    if (luz2) {
        CHECK(std::find(luz2->tags.begin(), luz2->tags.end(), "newsletter:yes") !=
              luz2->tags.end());
        bool phone_ok = false;
        for (const auto& f : luz2->fields)
            if (f.key == "phone" && f.value_json.find("555-1") != std::string::npos)
                phone_ok = true;
        CHECK(phone_ok); // work_cell fallback when office_phone empty
    }
    bool edge_ok = false;
    for (const auto& w : post.wires)
        if (w.from == "luz-maria" && w.to == "casa-comunal-2" &&
            w.relation == "member-of")
            edge_ok = true;
    CHECK(edge_ok);
    a.dispatch("undo"); // the whole rescue lands (and leaves) as ONE frame
    CHECK(project(a, "demo-org").find("luz-maria") == nullptr);

    // ── 3b: the json_store second pass (graph/images/jobs/meta) ────────────
    a.dispatch("use demo-org");
    a.dispatch("rune new organization casa-comunal-2"); // synthetic org for the job
    a.dispatch(R"(tag casa-comunal-2 +type:org)");
    std::string contacts_j2 =
        R"([{"id":1,"name":"Luz Maria"},{"id":2,"name":"Ray Coord"}])";
    std::string events_j2 = R"([{"id":10,"title":"Cafecito"}])";
    std::string presenters_j2 = R"([])";
    std::string graph_j =
        R"({"nodes":{"c1":{"type":"contact","label":"Luz Maria"},)"
        R"("c2":{"type":"contact","label":"Ray Coord"},)"
        R"("c3":{"type":"contact","label":"Nobody Here"}},)"
        R"("edges":[{"relation":"connected_to","from_id":"c1","to_id":"c2"},)"
        R"({"relation":"connected_to","from_id":"c1","to_id":"c3"},)"
        R"({"relation":"member_of","from_id":"c1","to_id":"c2"}]})"; // member_of ignored
    std::string images_j =
        R"({"images":[{"id":"abc123","name":"Cafecito Flyer",)"
        R"("url":"https://i.ibb.co/x/flyer.png","alt":"a flyer",)"
        R"("tags":["july","reoccuring"],"event_ids":["10"]}]})";
    std::string jobs_j =
        R"({"jobs":[{"id":"j1","title":"Coordinator","org":"Casa Comunal 2",)"
        R"("pay":"$20/hr","active":true,"tags":["healthcare"]}]})";
    std::string cmeta_j = R"({"1":{"tags":["march","reoccurring"]}})";
    std::string emeta_j = R"({"10":{"tags":["healthcare"]}})";

    // rune names must match slug(graph label) / slug(source name) exactly —
    // that IS the resolution strategy under test (no fuzzy matching)
    a.dispatch("rune new contact luz-maria");
    a.dispatch("tag luz-maria +type:contact");
    a.dispatch("rune new contact ray-coord");
    a.dispatch("tag ray-coord +type:contact");
    a.dispatch("rune new event cafecito");
    a.dispatch("tag cafecito +type:event");

    maiz::Scene before2 = project(a, "demo-org");
    auto js = hormiga::compile_json_store_import(
        graph_j, images_j, jobs_j, cmeta_j, emeta_j, "{}", contacts_j2, events_j2,
        presenters_j2,
        [&](const std::string& n) { return before2.find(n) != nullptr; },
        [&](const std::string& n) {
            const maiz::SceneNode* nd = before2.find(n);
            return nd ? nd->glyph : std::string();
        });
    CHECK(js.error.empty());
    CHECK(js.images == 1);
    CHECK(js.jobs == 1);
    CHECK(js.graph_edges == 1); // "nobody-here" edge dropped, one note
    CHECK(js.notes.size() >= 1);
    CHECK(a.dispatch(maiz::compile_commit(js.commands)).ok);
    maiz::Scene after2 = project(a, "demo-org");

    const maiz::SceneNode* flyer = after2.find("cafecito-flyer");
    CHECK(flyer != nullptr);
    if (flyer)
        CHECK(std::find(flyer->tags.begin(), flyer->tags.end(), "recurring") !=
              flyer->tags.end()); // "reoccuring" normalized
    bool flyer_edge = false, connect_edge = false, job_edge = false;
    for (const auto& w : after2.wires) {
        if (w.from == "cafecito-flyer" && w.to == "cafecito" && w.relation == "flyer-of")
            flyer_edge = true;
        if (w.from == "luz-maria" && w.to == "ray-coord" && w.relation == "connected-to")
            connect_edge = true;
        if (w.from == "coordinator" && w.to == "casa-comunal-2" &&
            w.relation == "posted-by")
            job_edge = true;
    }
    CHECK(flyer_edge);
    CHECK(connect_edge);
    CHECK(job_edge);
    // per-row meta landed on the right runes (id → slug resolution, positive path)
    const maiz::SceneNode* luz3 = after2.find("luz-maria");
    CHECK(luz3 != nullptr);
    if (luz3) {
        CHECK(std::find(luz3->tags.begin(), luz3->tags.end(), "march") != luz3->tags.end());
        CHECK(std::find(luz3->tags.begin(), luz3->tags.end(), "recurring") !=
              luz3->tags.end()); // "reoccurring" normalized too
    }
    const maiz::SceneNode* caf = after2.find("cafecito");
    CHECK(caf != nullptr);
    if (caf)
        CHECK(std::find(caf->tags.begin(), caf->tags.end(), "healthcare") != caf->tags.end());

    // ── 3c: the date-tag temper pass (event date → month/season) ───────────
    a.dispatch("use demo-org");
    // seed's junta-junio is 2026-06-12 (June → summer); taller-julio 2026-07-25
    maiz::Scene ds = project(a, "demo-org");
    auto dtags = hormiga::temper::compile_date_tags(ds);
    CHECK(!dtags.empty());
    CHECK(a.dispatch(maiz::compile_commit(dtags)).ok);
    maiz::Scene tagged = project(a, "demo-org");
    const maiz::SceneNode* jj = tagged.find("junta-junio");
    CHECK(jj != nullptr);
    if (jj) {
        CHECK(std::find(jj->tags.begin(), jj->tags.end(), "month:june") != jj->tags.end());
        CHECK(std::find(jj->tags.begin(), jj->tags.end(), "season:summer") !=
              jj->tags.end());
    }
    // idempotent: a second pass emits nothing
    auto dtags2 = hormiga::temper::compile_date_tags(tagged);
    CHECK(dtags2.empty());
    // @season:summer now matches dated summer events
    int summer = 0;
    for (const auto& n : tagged.nodes)
        if (n.glyph == "event" && maiz::node_matches("season:summer", n)) ++summer;
    CHECK(summer >= 2); // junta-junio + taller-julio at least

    // ── 4: the antfarm colony replays like everything else ─────────────────
    for (const auto& cmd : hormiga::seed_antfarm_transcript()) a.dispatch(cmd);
    maiz::Scene farm = project(a, "antfarm");
    // core + 5 LOCAL holidays (no cloud default) + Share over LAN and Members
    // (2026-09-16, lan-sharing.md §5: every new database is shareable by default)
    // + This device and Device paths (2026-09-25: the Antfarm syncs, and a node
    // must be able to ask which device it is on)
    CHECK(farm.nodes.size() == 10);
    CHECK(farm.wires.size() == 7);  // records×3, assets×1, publisher.site→server, core→this-device

    // ── 5: map actions (one definition → batch → located rune; declines) ───
    a.dispatch("use demo-org");
    maiz::ActionRegistry acts = hormiga::make_map_actions();
    CHECK(acts.manifest().find("\"place\"") != std::string::npos); // discoverable
    maiz::Scene before_map = project(a, "demo-org");
    auto place = acts.run("place", before_map,
                          {{"glyph", "contact"},
                           {"name", "casa-hq"},
                           {"geo", "45.5231,-122.6765"}});
    CHECK(place.size() == 3); // rune new + set geo + tag
    CHECK(a.dispatch(maiz::compile_commit(place)).ok);
    maiz::Scene after_map = project(a, "demo-org");
    const maiz::SceneNode* hq = after_map.find("casa-hq");
    CHECK(hq != nullptr);
    if (hq) {
        CHECK(hormiga::temper::field_value(*hq, "geo").find("45.5231") !=
              std::string::npos);
        CHECK(std::find(hq->tags.begin(), hq->tags.end(), "located") !=
              hq->tags.end());
    }
    // move updates geo; place declines a taken name; run() declines unknowns
    auto mv = acts.run("move", after_map,
                       {{"name", "casa-hq"}, {"geo", "45.6,-122.7"}});
    CHECK(mv.size() == 1); // already tagged located → just the set
    CHECK(a.dispatch(maiz::compile_commit(mv)).ok);
    CHECK(acts.run("place", after_map,
                   {{"glyph", "contact"}, {"name", "casa-hq"},
                    {"geo", "1,1"}})
              .empty()); // name taken
    CHECK(acts.run("nope", after_map, {}).empty()); // unknown action
    a.dispatch("undo"); // the whole move is one frame; place likewise
    a.dispatch("undo");
    CHECK(project(a, "demo-org").find("casa-hq") == nullptr);

    // ── 6: the near-query math (the effect's engine) ────────────────────────
    // Portland city hall → Powell's Books ≈ 1.1 km; the geometry must agree
    double d = hormiga::geo_distance_m(45.5155, -122.6793, 45.5231, -122.6812);
    CHECK(d > 700 && d < 1000); // ~850 m as the crow flies
    double zero = hormiga::geo_distance_m(45.5, -122.6, 45.5, -122.6);
    CHECK(zero < 0.001);
    double lat, lon;
    CHECK(hormiga::parse_geo("45.5,-122.6", lat, lon) && lat == 45.5);
    CHECK(!hormiga::parse_geo("not-a-place", lat, lon));

    // ── 7: the JSON-argument round-trip (map RULES corruption regression) ───
    // The dispatcher's arg tokenizer STRIPS bare quote characters, so raw JSON
    // reaches `setjson` with its quotes gone → cJSON rejects it → it lands as a
    // broken string and the map's rules silently vanish (found 2026-07-22, when
    // a rule named with a space refused to apply). The fix: single-quote-wrap
    // structured JSON args (app.cpp json_arg). This test pins BOTH ends: the
    // bare form is provably corrupted, the wrapped form provably survives — so
    // the bug can never quietly return. json_arg is replicated here (it's a
    // pure string transform; keeping the test standalone beats exporting it).
    auto json_arg = [](const std::string& j) {
        std::string out = "'";
        for (char c : j) { if (c == '\'') out += "\\'"; out += c; }
        return out + "'";
    };
    a.dispatch("use demo-org");
    a.dispatch("rune new map rules-probe");
    // a rule whose NAME contains a space — the exact shape that first broke
    const std::string rules_json =
        R"([{"name":"test one","tags":["vip"],"icon":"users","color":"green"}])";
    // BARE: the tokenizer eats the quotes; cJSON can't parse it back
    a.dispatch("setjson rules-probe rules " + rules_json);
    std::string bare = a.dispatch("get rules-probe rules").data;
    CHECK(bare.find("\"name\"") == std::string::npos); // quotes gone → corrupt
    // WRAPPED: quotes survive, JSON parses, the value comes back intact
    a.dispatch("setjson rules-probe rules " + json_arg(rules_json));
    std::string good = a.dispatch("get rules-probe rules").data;
    CHECK(good.find("\"name\"") != std::string::npos);
    CHECK(good.find("test one") != std::string::npos); // the space survived
    CHECK(good.find("\"green\"") != std::string::npos);

    // ── 8: the Builder's grid model (B1) — `doc migrate` converts the demo
    // issue's adjacency chain to rows, and the RENDER ORDER is EQUIVALENT
    // before and after (the pivot's exit test, okf/concepts/sections/builder.md) ─────
    a.dispatch("use issue-demo");
    maiz::Scene issue_before = project(a, "issue-demo");
    auto chain_before = hormiga::doc_chain(issue_before);
    CHECK(chain_before.size() >= 5); // the seeded newsletter is a real chain
    maiz::ActionRegistry docs = hormiga::make_doc_actions();
    CHECK(docs.manifest().find("\"migrate\"") != std::string::npos);
    auto mig = docs.run("migrate", issue_before, {});
    CHECK(!mig.empty()); // every legacy block gets row+col+span (3 sets each)
    CHECK(a.dispatch(maiz::compile_commit(mig)).ok);
    maiz::Scene issue_after = project(a, "issue-demo");
    auto order_after = hormiga::doc_order(issue_after);
    // equivalence: same components, same order, now grid-driven
    std::vector<std::string> names_before, names_after;
    for (auto* n : chain_before)
        if (n->glyph != "document") names_before.push_back(n->name);
    for (auto* n : order_after) names_after.push_back(n->name);
    CHECK(names_before == names_after);
    // re-running migrate is a no-op (all placed)
    CHECK(docs.run("migrate", issue_after, {}).empty());
    // place/move/resize compile against the grid
    auto pl = docs.run("place", issue_after,
                       {{"glyph", "narrative"}, {"name", "b1-note"},
                        {"row", "99"}, {"col", "0"}, {"span", "6"}});
    CHECK(pl.size() == 4); // rune new + row + col + span
    CHECK(a.dispatch(maiz::compile_commit(pl)).ok);
    maiz::Scene issue2 = project(a, "issue-demo");
    CHECK(hormiga::doc_order(issue2).back()->name == "b1-note"); // sorts last
    auto rs = docs.run("resize", issue2, {{"name", "b1-note"}, {"span", "20"}});
    CHECK(rs.size() == 1 &&
          rs[0].find("\"12\"") != std::string::npos); // clamped to the grid
    a.dispatch("undo"); // the whole place is one frame
    CHECK(project(a, "issue-demo").find("b1-note") == nullptr);

    /* ---- 9: A DECLARED GLYPH SURVIVES THE STORAGE ROUND-TRIP -------------
     *
     * Void Core 0.2.14 put glyph DECLARATIONS in the state document
     * (`state.glyphs`) and asked us one question directly:
     *
     *   "If Hormiga ever RECONSTRUCTS a state document rather than
     *    round-tripping the JSON it was given, it will drop `glyphs` and the
     *    declarations with it."
     *
     * Reading the code answers that with "we round-trip": `Storage::save`
     * stores `export_state()` verbatim in `meta.state` and `load_state` hands
     * back exactly those bytes. But "we currently round-trip" is a property of
     * today's code, and the failure it guards against is invisible -- a dropped
     * declaration does not error, it turns an organization's own record type
     * back into runes nobody can read. So it is pinned here instead of trusted.
     *
     * The second Core REGISTERS NOTHING, and that is the whole assertion: a
     * type declared into the document is legible to a manager that was never
     * told about it, which is what makes a `.miga` self-describing and what
     * unblocks Q59. `glyph_fields` reads it exactly like one of ours. */
    {
        maiz::Core d;
        hormiga::register_glyphs(d);
        /* Through `declare_glyph`, not `dispatch`, and that is half the point:
         * the descriptor is ONE SPEC 6.1 argument and "Garden bed" has a space
         * in it. Written by hand this is three arguments and a refusal. */
        CHECK(hormiga::declare_glyph(
                  d, R"({"glyph":"garden_bed","label":"Garden bed",)"
                     R"("kind":"entity","fields":["crop","planted","area_m2"]})")
                  .ok);
        d.dispatch("mantle new plots");
        d.dispatch("use plots");
        CHECK(d.dispatch("rune new garden_bed north-bed").ok);

        fs::path db2 = fs::temp_directory_path() / "hormiga-declared-glyph.db";
        fs::remove(db2);
        {
            hormiga::Storage st2(db2);
            CHECK(st2.ok());
            CHECK(st2.save(d.export_state(), {project(d, "plots")}));

            maiz::Core b(st2.load_state());   // registers NOTHING
            const auto fields = hormiga::glyph_fields(b, "garden_bed");
            CHECK(fields.size() == 3);
            CHECK(!fields.empty() && fields[0] == "crop");
            CHECK(hormiga::glyph_kind(b, "garden_bed") == "entity");
            // the descriptor says WHERE it came from, so a declaration
            // shadowing a registration is never silent (0.2.14 section 2)
            const maiz::Result gr = b.dispatch("glyphs garden_bed");
            CHECK(gr.ok && gr.data.find("document") != std::string::npos);
            CHECK(project(b, "plots").find("north-bed") != nullptr);
        }
        fs::remove(db2);

        /* The other half, and the reason this is two assertions rather than
         * one: a merely-REGISTERED glyph must NOT travel. Host config that
         * travelled would be a different bug -- one machine's registration
         * silently becoming another machine's data. `contact` is registered on
         * `d` and declared by nobody. */
        maiz::Core c2(d.export_state());
        CHECK(hormiga::glyph_fields(c2, "contact").empty());
    }

    // ── WHY A DATABASE'S KINDS ARE REGISTERED, NOT DECLARED (2026-10-06) ────
    // Measured: a glyph the document DECLARES shadows the same glyph the app
    // REGISTERS, so the position channels the app adds for the database's
    // canvases would be dropped. Kinds are therefore registered from their
    // `kind` runes (domain/kinds.hpp), as layer channels always were. If Void
    // Core ever widens a declaration with a registration, this check fails and
    // the decision is worth revisiting (kinds.md).
    {
        maiz::Core k;
        hormiga::register_glyphs(k);
        CHECK(hormiga::declare_glyph(k, R"({"glyph":"gadget","label":"Gadget","fields":["title","price"]})").ok);
        k.register_glyph(R"({"glyph":"gadget","label":"Gadget","fields":["title","price","geo_cv_floor"]})");
        k.dispatch("mantle new things");
        k.dispatch("use things");
        CHECK(k.dispatch("rune new gadget g1").ok);
        CHECK(k.dispatch("set g1 geo_cv_floor \"2,3\"").ok);
        const maiz::Scene ts = project(k, "things");
        const maiz::SceneNode* g1 = ts.find("g1");
        const std::string pos = g1 ? hormiga::temper::field_value(*g1, "geo_cv_floor") : "";
        CHECK(pos.empty()); // the declaration wins: see above
    }

    // ── KINDS ARE DATA: the three demos of the kinds release (2026-10-06) ───
    // Each demo defines its kinds as `kind` runes, which kinds::apply registers;
    // nothing about a store, a home or a campaign is in C++. Replayed here
    // exactly as New database runs them: kinds, registration, data.
    auto replay = [&](const hormiga::demos::Transcript& t, maiz::Core& core) {
        hormiga::register_glyphs(core);
        core.dispatch("mantle new kinds");
        for (const auto& c : t.kinds) {
            const auto r = core.dispatch(c);
            if (!r.ok) std::cerr << "  kind refused: " << c << "\n";
            CHECK(r.ok);
        }
        core.dispatch("mantle new demo-org");
        hormiga::kinds::apply(core, {});
        for (const auto& c : t.data) {
            const auto r = core.dispatch(c);
            if (!r.ok) std::cerr << "  refused: " << c << "\n";
            CHECK(r.ok);
        }
        // the canvas channel is registered as reproject() would
        std::vector<std::string> chans;
        for (const auto& n : project(core, "demo-org").nodes)
            if (n.glyph == "canvas") chans.push_back("geo_cv_" + n.name);
        hormiga::register_glyphs(core, chans);
        hormiga::kinds::apply(core, chans);
        return project(core, "demo-org");
    };
    auto count = [](const maiz::Scene& s, const char* g) {
        int n = 0;
        for (const auto& x : s.nodes) n += x.glyph == g;
        return n;
    };
    {
        maiz::Core core;
        const maiz::Scene s = replay(hormiga::demos::mart(), core);
        const auto& reg = hormiga::kinds::current();
        CHECK(reg.find("vendor") && !reg.find("vendor")->builtin && reg.find("vendor")->listed);
        CHECK(reg.find("sale") && reg.dated("sale"));
        CHECK(reg.located("product") && !reg.located("vendor"));
        CHECK(count(s, "product") == 18 && count(s, "vendor") == 5 && count(s, "customer") == 5);
        CHECK(count(s, "sale") == 6 && count(s, "purchase_order") == 2);
        const maiz::SceneNode* milk = s.find("cat-milk");
        CHECK(milk && hormiga::temper::field_value(*milk, "geo_cv_mart-floor") == "1.7,14");
        CHECK(milk && hormiga::temper::field_value(*milk, "price") == "3.49"); // a data-defined field projects
        CHECK(milk && hormiga::temper::field_value(*milk, "geo").empty());     // and is not on Earth
        if (milk) {
            bool dairy = false;
            for (const auto& b : hormiga::bestow::covering(s, *milk)) dairy = dairy || b.tag == "dept:dairy";
            CHECK(dairy);
        }
        const maiz::SceneNode* sale = s.find("sale-0003");
        CHECK(sale && reg.date_of(*sale) == "2026-10-02");
        /* A layer of everything holds what the calendar shows, a database's own
         * dated kind included, and the giver agrees (2026-12-07: the calendar's
         * drawer once had its own answer, which said yes where the giver said no). */
        {
            maiz::SceneNode every; // a calview with no filter and kind all
            every.name = "every";
            every.glyph = "calview";
            CHECK(sale && hormiga::bestow::on_calendar(*sale) && hormiga::bestow::on_layer(every, *sale));
            CHECK(milk && !hormiga::bestow::on_calendar(*milk) && !hormiga::bestow::on_layer(every, *milk));
        }
        const auto cv = hormiga::canvas::find(s, "mart-floor");
        CHECK(cv.plan() && cv.w == 24 && cv.h == 16 && cv.unit == "m");
        // a directory may list a database's own LISTED kind (render/published.hpp
        // asks domain/kinds.hpp; its consent gates are pinned by the golden render)
        if (const auto* fish = s.find("big-fish")) {
            CHECK(hormiga::kinds::in_directory(*fish, "vendor"));
            CHECK(hormiga::kinds::in_directory(*fish, "both"));
            CHECK(!hormiga::kinds::in_directory(*fish, "contact"));
            CHECK(hormiga::kinds::directory_line(*fish) == "Net 15"); // its subtitle field
        }
        if (const auto* salmon = s.find("salmon-fillet")) CHECK(!hormiga::kinds::in_directory(*salmon, "")); // not listed
        // a kind whose subtitle is its notes never shows them in a directory (rule 6)
        CHECK(core.dispatch("use kinds").ok);
        core.dispatch("set vendor subtitle_field \"notes\"");
        core.dispatch("use demo-org");
        hormiga::kinds::apply(core, {});
        const maiz::Scene s_notes = project(core, "demo-org"); // kept alive: find() points into it
        if (const auto* fish = s_notes.find("big-fish"))
            CHECK(hormiga::kinds::directory_line(*fish).empty());
        std::cout << "  Whisker Mart: " << count(s, "product") << " products, " << count(s, "vendor")
                  << " vendors, " << count(s, "sale") << " sales, all of kinds it made itself\n";

        // ── A DATABASE WITH ITS OWN KINDS, SAVED AND OPENED AGAIN ────────────
        // The document carries the `kind` runes, not the glyphs (those are
        // registered by the app). Opened by a core that knows only the
        // built-ins, every rune of the database's own kinds must still be
        // there, with every field, once its kinds are applied.
        const std::string saved = core.export_state();
        maiz::Core back(saved);
        hormiga::register_glyphs(back);
        std::vector<std::string> chans = {"geo_cv_mart-floor"};
        hormiga::register_glyphs(back, chans);
        hormiga::kinds::apply(back, chans);
        const maiz::Scene sb = project(back, "demo-org");
        CHECK(count(sb, "product") == 18 && count(sb, "vendor") == 5 && count(sb, "sale") == 6);
        if (const auto* m2 = sb.find("cat-milk")) {
            CHECK(hormiga::temper::field_value(*m2, "price") == "3.49");
            CHECK(hormiga::temper::field_value(*m2, "geo_cv_mart-floor") == "1.7,14");
        } else {
            CHECK(!"cat-milk lost on reload");
        }
        // and through the SQLite mirror, which is how the app opens a working copy
        {
            fs::path kdb = fs::temp_directory_path() / "hormiga-kinds-reload.db";
            fs::remove(kdb);
            {
                hormiga::Storage st(kdb);
                CHECK(st.ok());
                CHECK(st.save(saved, {project(core, "demo-org"), project(core, "kinds")}));
                maiz::Core again(st.load_state());
                hormiga::register_glyphs(again, chans);
                hormiga::kinds::apply(again, chans);
                const maiz::Scene sa = project(again, "demo-org");
                CHECK(count(sa, "product") == 18);
                const maiz::SceneNode* v = sa.find("big-fish");
                CHECK(v && hormiga::temper::field_value(*v, "terms") == "Net 15");
            }
            fs::remove(kdb);
        }
        // a rune of an own kind can be EDITED after reload, and undone
        CHECK(back.dispatch("use demo-org").ok);
        CHECK(back.dispatch("set cat-milk price \"3.99\"").ok);
        CHECK(back.dispatch("undo").ok);
        const maiz::Scene s_undo = project(back, "demo-org");
        if (const auto* m3 = s_undo.find("cat-milk"))
            CHECK(hormiga::temper::field_value(*m3, "price") == "3.49");
        CHECK(back.dispatch("rune new vendor new-vendor").ok); // and made fresh

        // ── ...AND ARRIVING FROM A MEMBER ─────────────────────────────────────
        // Void Maiz's Network splices a merge with `replace_state` (src/net/
        // net.cpp, splice_merged): the same state-level door as opening a
        // file, into a core that may never have seen these kinds. Then the
        // app re-projects, which applies them.
        {
            maiz::Core peer;
            hormiga::register_glyphs(peer, chans);
            peer.dispatch("mantle new demo-org");
            CHECK(peer.replace_state(back.export_state()));
            hormiga::kinds::apply(peer, chans);
            const maiz::Scene sp = project(peer, "demo-org");
            CHECK(count(sp, "product") == 18 && sp.find("new-vendor") != nullptr);
            CHECK(hormiga::kinds::current().find("vendor") && hormiga::kinds::current().listed("vendor"));
        }
    }
    {
        maiz::Core core;
        const maiz::Scene s = replay(hormiga::demos::campaign(), core);
        const auto& reg = hormiga::kinds::current();
        CHECK(count(s, "character") == 7 && count(s, "creature") == 7 && count(s, "session") == 4);
        const maiz::SceneNode* mittens = s.find("mittens");
        CHECK(mittens && hormiga::temper::field_value(*mittens, "race") == "Tabaxi");
        CHECK(mittens && hormiga::temper::field_value(*mittens, "dex") == "18");
        const auto cv = hormiga::canvas::find(s, "whiskerwood");
        CHECK(cv.unit == "ft" && cv.span() >= 2400); // a forest in feet fits at the first zooms
        const maiz::SceneNode* q = s.find("q-missing-yarn");
        CHECK(q && reg.date_of(*q) == "2026-10-24"); // a quest's deadline is its date
        // an event grid shows a database's own dated kind only when it consents
        if (const auto* s1 = s.find("session-1")) {
            CHECK(!hormiga::kinds::in_event_grid(*s1, "session")); // no clearance:public yet
            CHECK(!hormiga::kinds::in_event_grid(*s1, ""));        // a blank grid shows events
            CHECK(hormiga::kinds::grid_date(*s1) == "2026-10-03");
        }
        CHECK(core.dispatch("tag session-1 +clearance:public").ok);
        const maiz::Scene s_tagged = project(core, "demo-org");
        if (const auto* s1 = s_tagged.find("session-1"))
            CHECK(hormiga::kinds::in_event_grid(*s1, "session"));
        if (const auto* item = s.find("bag-of-holding")) CHECK(!hormiga::kinds::in_event_grid(*item, "item")); // undated
        std::cout << "  the Whiskerwood: " << count(s, "character") << " characters of 5e races, "
                  << count(s, "creature") << " creatures, on a map in feet\n";
    }
    {
        maiz::Core core;
        const maiz::Scene s = replay(hormiga::demos::home(), core);
        const auto& reg = hormiga::kinds::current();
        CHECK(count(s, "device") == 11 && count(s, "supply") == 8 && count(s, "chore") == 5);
        const maiz::SceneNode* milk = s.find("cat-milk");
        CHECK(milk && reg.date_of(*milk) == "2026-10-15"); // an expiration date puts it on the calendar
        CHECK(milk && hormiga::date_field_of(*milk) == "2026-10-15");
        // a home's residents and devices never reach a public map without consent
        if (const auto* g = s.find("garfield")) CHECK(!hormiga::kinds::on_public_map(*g));
        if (milk) { // every public output withholds an own kind until it consents
            CHECK(hormiga::kinds::is_own(*milk) && hormiga::kinds::withheld(*milk));
        }
        CHECK(core.dispatch("tag cat-milk +clearance:public").ok);
        const maiz::Scene s_consent = project(core, "demo-org");
        if (const auto* m2 = s_consent.find("cat-milk")) CHECK(!hormiga::kinds::withheld(*m2));
        if (const auto* d = s.find("door-sensor")) CHECK(!hormiga::kinds::on_public_map(*d));
        const maiz::SceneNode* feeder = s.find("feeder");
        if (feeder) {
            bool kitchen = false;
            for (const auto& b : hormiga::bestow::covering(s, *feeder)) kitchen = kitchen || b.tag == "room:kitchen";
            CHECK(kitchen);
        }
        std::cout << "  the House of Cats: " << count(s, "device") << " devices, " << count(s, "supply")
                  << " supplies with expiration dates, " << count(s, "chore") << " chores\n";
    }
    // renaming a built-in kind changes what it is called, never what is stored
    {
        maiz::Core core;
        hormiga::register_glyphs(core);
        core.dispatch("mantle new kinds");
        core.dispatch("rune new kind contact");
        core.dispatch("set contact title \"Customer\"");
        core.dispatch("set contact icon \"paw\"");
        core.dispatch("mantle new demo-org");
        hormiga::kinds::apply(core, {});
        CHECK(core.dispatch("rune new contact c1").ok); // still glyph contact
        const auto& reg = hormiga::kinds::current();
        CHECK(reg.title("contact") == "Customer" && reg.plural("contact") == "Customers");
        CHECK(reg.find("contact")->builtin && reg.located("contact")); // keeps what it can do
        const maiz::Scene s_c1 = project(core, "demo-org");
        if (const auto* c1n = s_c1.find("c1"))
            CHECK(!hormiga::kinds::on_public_map(*c1n)); // a contact never, renamed or not
        CHECK(hormiga::canvas::config_name("\"x\"\n") == "x");

        // Q109: a built-in's field relabelled, and a field of the database's own
        core.dispatch("use kinds");
        core.dispatch("setjson contact fields '[{\"key\":\"role\",\"label\":\"Favourite fish\",\"editor\":\"\"},"
                      "{\"key\":\"loyalty\",\"label\":\"Loyalty points\",\"editor\":\"\"}]'");
        core.dispatch("use demo-org");
        hormiga::kinds::apply(core, {});
        CHECK(core.dispatch("set c1 loyalty \"42\"").ok);
        CHECK(core.dispatch("set c1 role \"Sardines\"").ok);
        const maiz::Scene cs = project(core, "demo-org");
        const maiz::SceneNode* c1 = cs.find("c1");
        CHECK(c1 && hormiga::temper::field_value(*c1, "loyalty") == "42"); // the extra field projects
        CHECK(c1 && hormiga::temper::field_value(*c1, "role") == "Sardines"); // the key never changed
        const auto gd = core.dispatch("glyphs contact");
        CHECK(gd.ok && gd.data.find("Favourite fish") != std::string::npos);
        CHECK(gd.data.find("email") != std::string::npos); // the application's fields are all still there
        // the database says nothing any more: the application's own again
        core.dispatch("use kinds");
        core.dispatch("setjson contact fields '[]'");
        core.dispatch("use demo-org");
        hormiga::kinds::apply(core, {});
        CHECK(core.dispatch("glyphs contact").data.find("Favourite fish") == std::string::npos);
    }
    // ── A 0.1.12 GROCERY DATABASE OPENS WHOLE IN 0.2.0 (2026-10-07) ───────────
    // 0.1.12 registered `product` in C++ (its descriptor is copied here as it
    // shipped); 0.2.0 does not. Opened by 0.2.0, Corner Market's products
    // must keep every field: `product` is a legacy kind (domain/kinds.hpp).
    {
        maiz::Core old;
        hormiga::register_glyphs(old);
        old.register_glyph(
            R"({"glyph":"product","label":"Product",)"
            R"("fields":["title","price","unit","sku","stock","notes","image_url","geo","ref","ref_off","geo_cv_store-floor"],)"
            R"("hints":{"color":"#3f7d3a","face":{"w":190,"h":58},"category":"Store"}})");
        old.dispatch("mantle new demo-org");
        CHECK(old.dispatch("rune new product milk").ok);
        old.dispatch("set milk title \"Whole milk\"");
        old.dispatch("set milk price \"3.29\"");
        old.dispatch("set milk geo_cv_store-floor \"1.5,13\"");
        old.dispatch("tag milk +type:product +located");
        maiz::Core now(old.export_state()); // 0.2.0: no `product` glyph of its own
        hormiga::register_glyphs(now, {"geo_cv_store-floor"});
        hormiga::kinds::apply(now, {"geo_cv_store-floor"});
        const maiz::Scene s_now = project(now, "demo-org");
        const maiz::SceneNode* m = s_now.find("milk");
        CHECK(m && hormiga::temper::field_value(*m, "price") == "3.29");
        CHECK(m && hormiga::temper::field_value(*m, "title") == "Whole milk");
        CHECK(m && hormiga::temper::field_value(*m, "geo_cv_store-floor") == "1.5,13");
        const auto* pk = hormiga::kinds::current().find("product");
        CHECK(pk && pk->legacy && pk->located && !pk->palette); // known, offered only where used
        CHECK(now.dispatch("rune new product eggs").ok);         // and a new one can still be made
        CHECK(m && hormiga::kinds::withheld(*m));               // the consent rule applies to it
    }

    // ── A KIND NAMED LIKE ONE OF THE APPLICATION'S GLYPHS IS NEVER REGISTERED ─
    // `note` is the application's (the Notes tab), not a kind of thing a
    // database names. A kind rune called `note` arriving from anywhere must
    // leave the application's glyph exactly as it was.
    {
        maiz::Core core;
        hormiga::register_glyphs(core);
        core.dispatch("mantle new kinds");
        core.dispatch("rune new kind note");
        core.dispatch("set note title \"Invoice\"");
        core.dispatch("setjson note fields '[{\"key\":\"amount\",\"label\":\"Amount\",\"editor\":\"\"}]'");
        core.dispatch("mantle new demo-org");
        hormiga::kinds::apply(core, {});
        const auto& reg = hormiga::kinds::current();
        CHECK(reg.clashes.size() == 1 && reg.clashes[0] == "note");
        CHECK(!reg.find("note"));                                         // not treated as data
        const auto gd = core.dispatch("glyphs note");
        CHECK(gd.ok && gd.data.find("amount") == std::string::npos);      // the application's glyph untouched
        CHECK(gd.data.find("text") != std::string::npos);
        // and a database's kind registered by this process is not a clash on the next apply
        core.dispatch("use kinds");
        core.dispatch("rune new kind invoice");
        core.dispatch("use demo-org");
        hormiga::kinds::apply(core, {});
        hormiga::kinds::apply(core, {});
        CHECK(hormiga::kinds::current().find("invoice") != nullptr);
    }
    hormiga::kinds::current() = hormiga::kinds::Registry{hormiga::kinds::builtins()};

    // ── names follow titles (2026-10-15, domain/naming.hpp) ─────────────────
    {
        namespace nm = hormiga::naming;
        CHECK(nm::slug("José García") == "jose-garcia");
        CHECK(nm::slug("  Food Drive: 3pm!! ") == "food-drive-3pm");
        CHECK(nm::slug("Ñandú & Straße") == "nandu-strasse");
        CHECK(nm::slug("Garfield's Birthday") == "garfields-birthday");
        // a title keeps to a title's characters; a description is not cleaned (Q112)
        CHECK(nm::clean_title("Ana's \"big\" day") == "Ana's \xE2\x80\x9C" "big\xE2\x80\x9D day");
        CHECK(nm::clean_title("  Food\r\n  drive <b>{now}</b>\\ ") == "Food drive bnow/b");
        CHECK(nm::clean_title("José García - 50% off! (Sat.)") == "José García - 50% off! (Sat.)");
        CHECK(nm::clean_title(std::string(200, 'a')).size() == 120);
        CHECK(nm::clean_title("ñ" + std::string(130, 'x')).size() == 121); // 120 characters, one of them two bytes
        CHECK(nm::slug("Ana’s Day") == "anas-day");
        CHECK(nm::stem_of("birthday", "birthday"));
        CHECK(nm::stem_of("birthday-12", "birthday"));
        CHECK(nm::stem_of("birthday-3fa9-2", "birthday"));
        CHECK(nm::stem_of("birthday-3fa9", "birthday")); // a device tag alone
        CHECK(!nm::stem_of("birthdays", "birthday"));
        CHECK(nm::title_field("event") == "title_en");
        CHECK(nm::title_field("contact") == "display_name");
        CHECK(nm::title_field("map").empty() && nm::title_field("refpoint").empty());

        maiz::Core c;
        hormiga::register_glyphs(c);
        hormiga::register_block_glyphs(c);
        c.dispatch("mantle new names");
        c.dispatch("use names");
        for (const char* cmd : {"rune new event event-1", "rune new event birthday",
                                "rune new event party-time", "set party-time title_en \"Retreat\"",
                                "rune new contact jgarcia", "set jgarcia display_name \"José García\""})
            CHECK(c.dispatch(cmd).ok);
        maiz::Scene s = project(c, "names");
        // a minted name follows; a taken title gets a suffix
        CHECK(nm::follow(s, *s.find("event-1"), "title_en", "Birthday") == "birthday-2");
        // in a shared database, the device tag rides along as mint_name does
        CHECK(nm::follow(s, *s.find("event-1"), "title_en", "Birthday", "3fa9") == "birthday-3fa9");
        // a name that is its title's slug follows it; no title yet = its own name
        CHECK(nm::follow(s, *s.find("birthday"), "title_en", "Big Birthday") == "big-birthday");
        // a hand-typed name that is NOT its title's slug stays
        CHECK(nm::follow(s, *s.find("party-time"), "title_en", "Spring Retreat").empty());
        CHECK(nm::follow(s, *s.find("jgarcia"), "display_name", "Jose Garcia Lopez").empty());
        // the wrong field, or a title that already fits, moves nothing
        CHECK(nm::follow(s, *s.find("event-1"), "venue", "Birthday").empty());
        CHECK(nm::follow(s, *s.find("birthday"), "title_en", "birthday!").empty());
        // uniqueness never counts the rune itself
        CHECK(nm::unique(s, "birthday", "birthday") == "birthday");

        // what Void Core's decoder hands follow_title is what `set` stores
        {
            const std::string cmd = "set event-1 title_en 'Ana\\'s \"big\" day'"; // json_arg's spelling
            const auto rev = hormiga::submission::review(cmd);
            CHECK(rev.ok && rev.commands.size() == 1 && rev.commands[0].argv.size() == 4);
            CHECK(c.dispatch(cmd).ok);
            s = project(c, "names");
            if (rev.ok && !rev.commands.empty() && rev.commands[0].argv.size() == 4)
                CHECK(rev.commands[0].argv[3] == "Ana's \"big\" day" &&
                      hormiga::temper::field_value(*s.find("event-1"), "title_en") == rev.commands[0].argv[3]);
            CHECK(c.dispatch("set event-1 title_en \"\"").ok);
        }
        // the batch app.cpp sends: one undo takes back the title and the name
        CHECK(c.dispatch(maiz::compile_commit({"set event-1 title_en \"Birthday\"",
                                               "rune rename event-1 birthday-2"})).ok);
        s = project(c, "names");
        const maiz::SceneNode* b2 = s.find("birthday-2");
        CHECK(b2 && hormiga::temper::field_value(*b2, "title_en") == "Birthday" && !s.find("event-1"));
        CHECK(c.dispatch("undo").ok);
        s = project(c, "names");
        CHECK(s.find("event-1") && !s.find("birthday-2"));
        // a featured-event block points at its event by NAME, which a rename
        // does not repoint; block_repoints writes what does, for the same batch
        CHECK(c.dispatch("mantle new names-doc").ok);
        CHECK(c.dispatch("use names-doc").ok);
        CHECK(c.dispatch("rune new event_feature spot").ok);
        CHECK(c.dispatch("set spot event \"event-1\"").ok);
        CHECK(c.dispatch("use names").ok);
        {
            std::vector<std::string> b = {"set event-1 title_en \"Fair\"", "rune rename event-1 fair", "use names-doc"};
            for (auto& x : nm::block_repoints(project(c, "names-doc"), "event-1", "fair")) b.push_back(x);
            b.push_back("use names");
            CHECK(b.size() == 5);
            CHECK(c.dispatch(maiz::compile_commit(b)).ok);
            maiz::Scene d = project(c, "names-doc");
            CHECK(d.find("spot") && hormiga::temper::field_value(*d.find("spot"), "event") == "fair");
            CHECK(c.dispatch("undo").ok); // all of it, in one
            d = project(c, "names-doc");
            CHECK(d.find("spot") && hormiga::temper::field_value(*d.find("spot"), "event") == "event-1");
            CHECK(project(c, "names").find("event-1") != nullptr);
        }
        // renaming onto a name another rune holds is refused by the core (the
        // GUI makes it unique first; widgets.cpp)
        CHECK(!c.dispatch("rune rename event-1 birthday").ok);

        // ── overlapping shapes give each other their tags (bestow.hpp) ──────
        for (const char* cmd : {"rune new mapshape north", "set north geo1 \"10,0\"", "set north geo2 \"0,10\"",
                                "set north bestows \"zone-a\"",
                                "rune new mapshape east", "set east geo1 \"8,8\"", "set east geo2 \"2,20\"",
                                "set east bestows \"zone-b\"",
                                // an ellipse whose BOX touches north's corner, but not its area
                                "rune new mapshape round", "set round kind \"ellipse\"",
                                "set round geo1 \"-9,-9\"", "set round geo2 \"0.5,0.5\"",
                                "set round bestows \"zone-c\"",
                                "rune new mapshape aisle", "set aisle geo1 \"10,0\"", "set aisle geo2 \"0,10\"",
                                "set aisle canvas \"store\"", "set aisle bestows \"aisle-1\""})
            CHECK(c.dispatch(cmd).ok);
        s = project(c, "names");
        const maiz::SceneNode *north = s.find("north"), *east = s.find("east"), *round = s.find("round"),
                              *aisle = s.find("aisle");
        CHECK(north && east && round && aisle);
        if (north && east && round && aisle) {
            namespace bw = hormiga::bestow;
            CHECK(bw::shapes_overlap(*north, *east) && bw::shapes_overlap(*east, *north));
            CHECK(!bw::shapes_overlap(*north, *round)); // boxes meet, the ellipse does not reach the corner
            CHECK(!bw::shapes_overlap(*north, *aisle)); // same numbers, another canvas
            auto tags_of = [&](const maiz::SceneNode& r) {
                std::string t;
                for (const auto& b : bw::covering(s, r)) t += b.tag + " ";
                return t;
            };
            CHECK(tags_of(*north) == "zone-b ");
            CHECK(tags_of(*east) == "zone-a ");
            CHECK(tags_of(*round).empty());
            const auto rec = bw::receivers(s, *north);
            CHECK(rec.size() == 1 && rec[0]->name == "east"); // never itself
        }
        // a colour a shape gives reaches what it covers live; the smallest shape wins
        for (const char* cmd : {"rune new event picnic", "set picnic geo \"5,5\"",
                                "set north bestows \"zone-a, color:e07a1f\"",
                                "rune new mapshape tiny", "set tiny geo1 \"6,4\"", "set tiny geo2 \"4,6\"",
                                "set tiny bestows \"color:teal\""})
            CHECK(c.dispatch(cmd).ok);
        s = project(c, "names");
        {
            const auto g = hormiga::bestow::given_values(s, "color");
            CHECK(g.count("picnic") && g.at("picnic") == "teal");     // inside both: the smaller gives
            CHECK(g.count("east") && g.at("east") == "e07a1f");       // north overlaps east
            CHECK(!g.count("north"));  // never itself, and never from a smaller shape inside it
        }
        /* POLYGONS AND PERIMETERS (2026-11-14, domain/shape_geom.hpp). An L: the
         * point in its notch is inside its box and NOT inside it. Its vertices go
         * through the dispatcher as written by every tool (shape::vertex_commands),
         * so a `pts` full of ';' must come back whole. A perimeter of the same
         * outline gives exactly what an area does. */
        {
            const std::vector<hormiga::gis::Coord> ell = {{20, 20}, {20, 30}, {24, 30}, {24, 24}, {30, 24}, {30, 20}};
            std::vector<std::string> cmds = {"rune new mapshape ell", "set ell kind \"polygon\"",
                                             "set ell bestows \"zone-l\"", "rune new mapshape ring",
                                             "set ring kind \"polygon\"", "set ring style \"perimeter\"",
                                             "set ring bestows \"zone-p\"", "rune new event in-l",
                                             "set in-l geo \"22,28\"", "rune new event in-notch",
                                             "set in-notch geo \"28,28\""};
            for (auto& v : hormiga::shape::vertex_commands("ell", ell)) cmds.push_back(v);
            for (auto& v : hormiga::shape::vertex_commands("ring", ell)) cmds.push_back(v);
            for (const auto& cmd : cmds) CHECK(c.dispatch(cmd).ok);
        }
        s = project(c, "names");
        {
            namespace bw = hormiga::bestow;
            const maiz::SceneNode* el = s.find("ell");
            CHECK(el && hormiga::shape::vertices(*el).size() == 6); // the ';'s survived the command language
            CHECK(el && hormiga::temper::field_value(*el, "geo1") == "20,20"); // its box, kept beside it
            CHECK(el && hormiga::temper::field_value(*el, "geo2") == "30,30");
            CHECK(el && bw::shape_contains(*el, 22, 28));
            CHECK(el && !bw::shape_contains(*el, 28, 28)); // inside the box, outside the L
            auto tags_of = [&](const char* n) {
                std::string t;
                for (const auto& b : bw::covering(s, *s.find(n))) t += b.tag + " ";
                return t;
            };
            CHECK(tags_of("in-l") == "zone-l zone-p "); // a perimeter gives as an area does
            CHECK(tags_of("in-notch").empty());
            CHECK(hormiga::shape::is_perimeter(*s.find("ring")) && !hormiga::shape::is_perimeter(*el));
            CHECK(std::fabs(hormiga::shape::area(*el) - 64.0) < 1e-9); // 100 less the 6x6 notch
            /* ONCE PER CHANGE (2026-11-17): the parsed vertices are kept until the
             * stored text differs, so an edit is seen at once and an unchanged
             * shape is not parsed again; the memos of "inside it" and "given by"
             * answer what the scans do. */
            const auto g1 = hormiga::shape::geometry(*el), g2 = hormiga::shape::geometry(*el);
            CHECK(g1 && g1 == g2);                    // the same parse, handed out twice
            CHECK(g1 && g1->triangles().size() == 12); // six corners: four triangles
            const auto& memo = bw::receivers_memo(s, *el, 7);
            CHECK(memo.size() == bw::receivers(s, *el).size());
            CHECK(bw::covering_memo(s, *s.find("in-l"), 7).size() == 2);
        }
        CHECK(c.dispatch("set ell pts \"20,20;20,30;30,30;30,20\"").ok); // the notch filled in
        s = project(c, "names");
        CHECK(hormiga::shape::vertices(*s.find("ell")).size() == 4);
        CHECK(hormiga::bestow::shape_contains(*s.find("ell"), 28, 28)); // the notch is inside now
        {
            std::vector<std::string> cmds;
            const std::vector<hormiga::gis::Coord> ell = {{20, 20}, {20, 30}, {24, 30}, {24, 24}, {30, 24}, {30, 20}};
            for (auto& v : hormiga::shape::vertex_commands("ell", ell)) CHECK(c.dispatch(v).ok); // and back
        }
        s = project(c, "names");
        /* GENERATED SHAPES (2026-11-14, domain/generated.hpp): `map generate` writes a
         * path through three events with a link to each, `stop-1` .. `stop-3`; its
         * recipe reads back in order; a stop moved and the recipe run again moves the
         * path; and a path with a reach gives its tags to what lies that close. */
        for (const char* cmd : {"rune new event g-a", "set g-a geo \"44.050,-123.100\"", "rune new event g-b",
                                "set g-b geo \"44.052,-123.096\"", "rune new event g-c", "set g-c geo \"44.049,-123.092\""})
            CHECK(c.dispatch(cmd).ok);
        s = project(c, "names");
        {
            const auto acts = hormiga::make_map_actions();
            const auto cmds = acts.run("generate", s, {{"which", "path"}, {"name", "route"}, {"seeds", "g-a,g-c,g-b"}});
            CHECK(!cmds.empty());
            CHECK(c.dispatch(maiz::compile_commit(cmds)).ok);
        }
        s = project(c, "names");
        {
            const maiz::SceneNode* route = s.find("route");
            CHECK(route && hormiga::shape::is_line(*route) && hormiga::shape::vertices(*route).size() == 3);
            const auto r = route ? hormiga::generated::recipe_of(s, *route) : hormiga::generated::Recipe{};
            CHECK(r.which == "path" && r.ground == "free");
            CHECK(r.seeds == (std::vector<std::string>{"g-a", "g-c", "g-b"})); // the order chosen, kept by the links
            CHECK(route && hormiga::shape::vertices(*route)[1].lon > -123.093); // through g-c second
        }
        CHECK(c.dispatch("set g-c geo \"44.060,-123.092\"").ok);
        s = project(c, "names");
        {
            const auto rg = hormiga::generated::regenerate(s, *s.find("route"), hormiga::generated::stored_place(""), 0, 0);
            CHECK(rg.error.empty() && !rg.commands.empty());
            CHECK(c.dispatch(maiz::compile_commit(rg.commands)).ok);
        }
        for (const char* cmd : {"set route reach \"40\"", "set route bestows \"route:north\"", "rune new event g-near",
                                "set g-near geo \"44.0510,-123.0990\"", "rune new event g-far", "set g-far geo \"44.040,-123.100\""})
            CHECK(c.dispatch(cmd).ok);
        s = project(c, "names");
        {
            const maiz::SceneNode* route = s.find("route");
            CHECK(route && std::fabs(hormiga::shape::vertices(*route)[1].lat - 44.060) < 1e-9); // it followed its stop
            auto gives = [&](const char* n) {
                for (const auto& b : hormiga::bestow::covering(s, *s.find(n)))
                    if (b.tag == "route:north") return true;
                return false;
            };
            CHECK(gives("g-near"));  // about 14 m from the first leg, within its 40 m reach
            CHECK(!gives("g-far"));  // over a kilometre away
        }
        // a layer holds what was made on it (domain/canvas.hpp)
        for (const char* cmd : {"rune new map base", "set base order \"0\"", "rune new map upper", "set upper order \"1\"",
                                "rune new map floor-layer", "set floor-layer canvas \"store\"",
                                "tag east +layer:upper", "tag picnic +layer:gone", "tag tiny +layer:floor-layer"})
            CHECK(c.dispatch(cmd).ok);
        s = project(c, "names");
        {
            namespace cv = hormiga::canvas;
            const auto ls = cv::layers(s, "");
            CHECK(ls.size() == 2 && ls[0]->name == "base" && ls[1]->name == "upper"); // bottom first
            CHECK(cv::layer_of(*s.find("east"), ls) == "upper");
            CHECK(cv::layer_of(*s.find("north"), ls) == "base");  // untagged: the bottom layer
            CHECK(cv::layer_of(*s.find("picnic"), ls) == "base"); // a layer that is gone: the bottom
            CHECK(cv::layer_of(*s.find("tiny"), ls) == "base");   // another canvas's layer: not this one's
            CHECK(cv::move_to_layer(*s.find("east"), ls, "base") == "tag east -layer:upper");
            CHECK(cv::move_to_layer(*s.find("north"), ls, "upper") == "tag north +layer:upper");
            CHECK(cv::move_to_layer(*s.find("tiny"), ls, "upper") == "tag tiny +layer:upper"); // keeps its floor's
            CHECK(cv::join_layer(s, ls, "upper", "brand-new") == "tag brand-new +layer:upper");
            CHECK(cv::join_layer(s, ls, "base", "brand-new").empty());
        }
    }

    if (failures == 0) {
        std::cout << "OK — sqlite round-trip + csv import + rescue import + "
                     "antfarm colony + map actions + geo math + json-arg + "
                     "doc grid + declared glyphs travel\n";
        return 0;
    }
    std::cerr << failures << " check(s) failed\n";
    return 1;
}
