/* pagina_html_smoke.cpp — a Pagina document exported as one file
 * (render/pagina_html.hpp), checked with no window. 2026-12-08.
 *
 * Meeting notes with a chair who has not consented, an attendee who has, the
 * event, an assigned task that is done, a link, code and a template's empty
 * starting bullet, exported every way:
 *   - PUBLIC (print, and web even when asked to be private): no private name or
 *     task title anywhere, the roles' chips included, and the count of what was
 *     held back is right;
 *   - PRIVATE print: everything named, the task's to-do ticked by the task;
 *   - a FILTER narrows a private print;
 *   - PLAIN: readable text, numbered lists counted, to-dos boxed;
 *   - the shape: lists grouped, paragraphs in key order, the empty one left out,
 *     the title escaped. */
#include "../src/render/pagina_html.hpp"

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

namespace pg = hormiga::pagina;
namespace ch = hormiga::chips;
namespace ph = hormiga::pagina_html;

static maiz::SceneNode& node(maiz::Scene& s, const std::string& name, const std::string& glyph,
                             std::vector<std::string> tags = {}) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    n.tags = std::move(tags);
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
static void para(maiz::Scene& s, const std::string& name, const std::string& order, const std::string& style,
                 const pg::Runs& runs, int indent = 0) {
    auto& p = node(s, name, pg::kPara, {"type:para"});
    field(p, "doc", "minutes");
    field(p, "order", order);
    field(p, "style", style);
    if (indent) field(p, "indent", std::to_string(indent));
    maiz::SceneField f;
    f.key = "runs";
    f.value_json = pg::dump_runs(runs);
    f.is_string = false;
    p.fields.push_back(f);
}
static bool contains(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}
static int count(const std::string& hay, const std::string& needle) {
    int n = 0;
    for (std::size_t at = hay.find(needle); at != std::string::npos; at = hay.find(needle, at + 1)) ++n;
    return n;
}

int main() {
    maiz::Scene s;
    s.nodes.reserve(32);
    field(node(s, "minutes", pg::kDoc), "title", "Board <meeting> & minutes");
    field(s.nodes.back(), "template", "meeting-notes");
    field(node(s, "maria-lopez", "contact", {"board"}), "display_name", "Maria Lopez");
    field(node(s, "ana-ruiz", "contact", {"clearance:public"}), "display_name", "Ana Ruiz");
    field(node(s, "garden-day", "event"), "title_en", "Garden Day");
    field(node(s, "fix-gate", "task", {"task", "status:done"}), "title", "Fix the gate");
    wire(s, "minutes", "garden-day", pg::kDocuments);
    wire(s, "minutes", "maria-lopez", pg::kChair);
    wire(s, "minutes", "ana-ruiz", pg::kAttendee);
    wire(s, "minutes", "maria-lopez", pg::kAttendee);
    wire(s, "minutes", "fix-gate", pg::kAssignedIn);

    // written out of order on purpose: the key decides
    para(s, "p4", "V", "li", {pg::text_span("Ask "), pg::chip("maria-lopez"), pg::text_span(" about seeds")});
    para(s, "p1", "4", "h2", {pg::text_span("Agenda")});
    para(s, "p2", "8", "li", {pg::text_span("Budget, with "), pg::chip("ana-ruiz")});
    para(s, "p3", "F", "li", {}); // the template's empty bullet
    para(s, "p5", "Z", "h2", {pg::text_span("Actions")});
    para(s, "p6", "b", "todo", {pg::chip("fix-gate")});
    para(s, "p7", "d", "ol", {pg::text_span("first")});
    para(s, "p8", "e", "ol", {pg::text_span("second")}, 1);
    para(s, "p9", "f", "p", {pg::text_span("See "), pg::url_span("https://example.org/plan", "the plan")});
    para(s, "pA", "g", "code", {pg::text_span("x < 1 && y")});
    para(s, "pB", "h", "quote", {pg::text_span("Plant early.", {"i"})});

    // ── PUBLIC: nothing private, roles included; the count is right ─────────
    for (const ch::Modality m : {ch::Modality::Print, ch::Modality::Web, ch::Modality::Email, ch::Modality::Plain}) {
        ch::Options o;
        o.modality = m;
        o.audience = m == ch::Modality::Web || m == ch::Modality::Email ? ch::Audience::Private // asked; refused
                                                                       : ch::Audience::Public;
        const ph::Export e = ph::render(s, "minutes", o);
        for (const char* w : {"Maria", "maria-lopez", "Fix the gate", "fix-gate"})
            if (contains(e.text, w)) {
                ++failures;
                std::cerr << "FAIL public " << ch::modality_key(m) << " leaked " << w << "\n" << e.text << "\n";
            }
        CHECK(contains(e.text, "Ana Ruiz"));
        CHECK(contains(e.text, "Garden Day"));
        // held: the chair, Maria as an attendee, Maria in the text, the task's to-do
        CHECK(e.held == 4);
    }

    // ── PRIVATE print: everything, the task's to-do ticked by the task ──────
    {
        ch::Options o;
        o.modality = ch::Modality::Print;
        o.audience = ch::Audience::Private;
        const ph::Export e = ph::render(s, "minutes", o);
        CHECK(e.held == 0);
        CHECK(contains(e.text, "<p><span class=\"role-label\">Chair</span><span class=\"chip chip-contact\">Maria Lopez</span></p>"));
        CHECK(contains(e.text, "<span class=\"role-label\">Attendees</span><span class=\"chip chip-contact\">Ana Ruiz</span>, <span class=\"chip chip-contact\">Maria Lopez</span>"));
        CHECK(contains(e.text, "<span class=\"role-label\">Meeting</span><span class=\"chip chip-event\">Garden Day</span>"));
        CHECK(contains(e.text, "<li class=\"done\"><span class=\"box\">\xe2\x98\x91</span><span class=\"body\"><span class=\"chip chip-task\">Fix the gate</span></span></li>"));
        CHECK(!contains(e.text, "href")); // print links nothing
        // the shape
        CHECK(contains(e.text, "<title>Board &lt;meeting&gt; &amp; minutes</title>"));
        CHECK(contains(e.text, "<h1 class=\"doc-title\">Board &lt;meeting&gt; &amp; minutes</h1>"));
        CHECK(count(e.text, "<ul>") == 1 && count(e.text, "<ol>") == 1 && count(e.text, "<ul class=\"todo\">") == 1);
        CHECK(count(e.text, "<li></li>") == 0); // the empty bullet is left out
        const std::size_t agenda = e.text.find("Agenda"), budget = e.text.find("Budget"), ask = e.text.find("Ask "),
                          actions = e.text.find("Actions");
        CHECK(agenda < budget && budget < ask && ask < actions);
        CHECK(contains(e.text, "<li class=\"indent-1\">second</li>"));
        CHECK(contains(e.text, "<pre><code>x &lt; 1 &amp;&amp; y</code></pre>"));
        CHECK(contains(e.text, "<blockquote><em>Plant early.</em></blockquote>"));
        CHECK(contains(e.text, "@media print"));
    }

    // ── a FILTER narrows a private print ────────────────────────────────────
    {
        ch::Options o;
        o.modality = ch::Modality::Print;
        o.audience = ch::Audience::Private;
        o.filter = "!board";
        const ph::Export e = ph::render(s, "minutes", o);
        CHECK(!contains(e.text, "Maria"));
        CHECK(contains(e.text, "Ana Ruiz") && contains(e.text, "Fix the gate"));
        CHECK(e.held == 3);
    }

    // ── PLAIN: readable text ────────────────────────────────────────────────
    {
        ch::Options o;
        o.modality = ch::Modality::Plain;
        o.audience = ch::Audience::Private;
        const std::string t = ph::render(s, "minutes", o).text;
        const std::string want = "Board <meeting> & minutes\n"
                                 "Meeting: Garden Day\n"
                                 "Chair: Maria Lopez\n"
                                 "Attendees: Ana Ruiz, Maria Lopez\n"
                                 "\nAgenda\n"
                                 "\n- Budget, with Ana Ruiz\n"
                                 "- Ask Maria Lopez about seeds\n"
                                 "\nActions\n"
                                 "\n[x] Fix the gate\n"
                                 "\n1. first\n"
                                 "  2. second\n"
                                 "\nSee the plan (https://example.org/plan)\n"
                                 "\nx < 1 && y\n"
                                 "\n> Plant early.\n";
        if (t != want) {
            ++failures;
            std::cerr << "FAIL plain export:\n---\n" << t << "---\nwanted:\n---\n" << want << "---\n";
        }
    }

    // ── not a document: nothing ─────────────────────────────────────────────
    CHECK(ph::render(s, "maria-lopez", ch::Options{}).text.empty());
    CHECK(ph::render(s, "nobody", ch::Options{}).text.empty());

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "pagina_html_smoke: ok\n";
    return 0;
}
