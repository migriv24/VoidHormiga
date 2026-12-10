/* doc_giver_smoke.cpp — a Pagina document as a giver (domain/bestow.hpp, "A
 * DOCUMENT GIVES THROUGH ITS EDGES"), checked with no window. 2026-12-08.
 *
 * Meeting notes that give `project:garden` (and a live colour) to what they
 * reference, `met-dec` to the people at the meeting and `followup` to the task
 * assigned in them. The cases that matter:
 *   - BY ROLE: an attendee gets the attendees' list and not the tasks', a task
 *     the tasks' and not the people's; a rune reached two ways gets both, once;
 *   - ONLY THROUGH A DOCUMENT'S OWN EDGES: a note's `mentions` edge gives
 *     nothing, an edge INTO the document gives nothing, a rune with no edge
 *     gets nothing;
 *   - a colour is LIVE and never written, and a layer's colour wins over a
 *     document's;
 *   - the words name the giver (a *document*, *it names*). */
#include "../src/domain/bestow.hpp"

#include <algorithm>
#include <iostream>
#include <set>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            ++failures;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                          \
    } while (0)

namespace bw = hormiga::bestow;

static maiz::SceneNode& node(maiz::Scene& s, const std::string& name, const std::string& glyph) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    s.nodes.push_back(n);
    return s.nodes.back();
}
static void field(maiz::SceneNode& n, const std::string& k, const std::string& v) {
    maiz::SceneField f;
    f.key = k;
    f.value_json = nlohmann::json(v).dump();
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
static std::set<std::string> tags_given(const maiz::Scene& s, const std::string& rune) {
    std::set<std::string> out;
    for (const auto& b : bw::covering(s, *s.find(rune))) out.insert(b.tag);
    return out;
}
static std::set<std::string> as_set(const std::vector<std::string>& v) { return {v.begin(), v.end()}; }

int main() {
    maiz::Scene s;
    s.nodes.reserve(16);
    auto& doc = node(s, "minutes", "pagina");
    field(doc, "title", "December meeting");
    field(doc, "bestows", "project:garden, color:green");
    field(doc, "bestows_attendee", "met-dec");
    field(doc, "bestows_task", "+followup");
    node(s, "seed-library", "organization");
    node(s, "garden-day", "event");
    node(s, "ana-ruiz", "contact");
    node(s, "maria-lopez", "contact");
    node(s, "fix-gate", "task");
    node(s, "bystander", "contact");
    node(s, "a-note", "note");
    wire(s, "minutes", "seed-library", "mentions");
    wire(s, "minutes", "garden-day", "documents");
    wire(s, "minutes", "ana-ruiz", "attendee");
    wire(s, "minutes", "maria-lopez", "chair");
    wire(s, "minutes", "maria-lopez", "mentions"); // named in the text too
    wire(s, "minutes", "fix-gate", "assigned_in");
    wire(s, "a-note", "bystander", "mentions");    // a note gives nothing
    wire(s, "bystander", "minutes", "mentions");   // an edge INTO the document gives nothing
    wire(s, "minutes", "minutes", "mentions");     // nor one to itself

    // ── by role ─────────────────────────────────────────────────────────────
    CHECK(tags_given(s, "ana-ruiz") == std::set<std::string>{"met-dec"});
    CHECK(tags_given(s, "fix-gate") == std::set<std::string>{"followup"});
    CHECK((tags_given(s, "seed-library") == std::set<std::string>{"project:garden", "color:green"}));
    CHECK((tags_given(s, "garden-day") == std::set<std::string>{"project:garden", "color:green"}));
    CHECK((tags_given(s, "maria-lopez") == std::set<std::string>{"met-dec", "project:garden", "color:green"}));
    CHECK(bw::covering(s, *s.find("maria-lopez")).size() == 3); // each once
    CHECK(tags_given(s, "bystander").empty());
    CHECK(tags_given(s, "minutes").empty());
    for (const auto& b : bw::covering(s, *s.find("ana-ruiz"))) {
        CHECK(b.rune == "minutes" && b.glyph == "pagina");
        CHECK(b.how == "the document 'December meeting', which gives it to everyone at the meeting");
    }

    // ── covers, receivers, what is written ──────────────────────────────────
    CHECK(bw::covers(s, doc, *s.find("ana-ruiz")));
    CHECK(!bw::covers(doc, *s.find("ana-ruiz"))); // without the scene: no edge to read
    CHECK(!bw::covers(s, doc, *s.find("bystander")));
    {
        std::set<std::string> names;
        const auto rs = bw::receivers(s, doc);
        for (const auto* r : rs) names.insert(r->name);
        CHECK(rs.size() == names.size()); // each once
        CHECK((names == std::set<std::string>{"seed-library", "garden-day", "ana-ruiz", "maria-lopez", "fix-gate"}));
    }
    CHECK(as_set(bw::written_tags_for(s, doc, *s.find("ana-ruiz"))) == std::set<std::string>{"met-dec"});
    CHECK(as_set(bw::written_tags_for(s, doc, *s.find("seed-library"))) == std::set<std::string>{"project:garden"});
    CHECK((as_set(bw::written_tags_for(s, doc, *s.find("maria-lopez"))) ==
           std::set<std::string>{"met-dec", "project:garden"}));
    CHECK(bw::written_tags_for(s, doc, *s.find("bystander")).empty());
    // an empty list gives nothing, and covers nothing
    {
        maiz::Scene t = s;
        for (auto& f : t.nodes[0].fields) // the document is the first node
            if (f.key == "bestows_attendee") f.value_json = "\"\"";
        CHECK(!bw::covers(t, *t.find("minutes"), *t.find("ana-ruiz")));
        CHECK(tags_given(t, "ana-ruiz").empty());
    }

    // ── a colour: live, never written; a layer's wins ───────────────────────
    {
        const auto g = bw::given_values(s, "color");
        CHECK(g.count("seed-library") && g.at("seed-library") == "green");
        CHECK(g.count("maria-lopez") && g.at("maria-lopez") == "green");
        CHECK(!g.count("ana-ruiz") && !g.count("fix-gate") && !g.count("bystander"));
        maiz::Scene t = s;
        auto& layer = node(t, "events-layer", "calview");
        field(layer, "kind", "events");
        field(layer, "bestows", "color:blue");
        const auto h = bw::given_values(t, "color");
        CHECK(h.count("garden-day") && h.at("garden-day") == "blue"); // the layer's, over the document's
        CHECK(h.at("seed-library") == "green");
    }

    // ── the vocabulary, and the words ───────────────────────────────────────
    {
        std::set<std::string> vocab;
        for (const auto& b : bw::bestowers(s)) vocab.insert(b.tag);
        CHECK((vocab == std::set<std::string>{"project:garden", "color:green", "met-dec", "followup"}));
        CHECK(std::string(bw::giver_noun("pagina")) == "document");
        CHECK(std::string(bw::receivers_phrase("pagina")) == "it names");
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "doc_giver_smoke: ok\n";
    return 0;
}
