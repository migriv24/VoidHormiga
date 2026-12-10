/* chips_smoke.cpp — a Pagina chip, per modality, through one gate
 * (render/chips.hpp), checked with no window. 2026-12-08.
 *
 * The case that matters most: a paragraph that names a private person, a task,
 * a note, a trashed thing, another document, a database's own kind without
 * consent and an event the Allomone rule hides is rendered in EVERY modality
 * that leaves the device, and not one of their titles or rune names appears in
 * any output, in any attribute. Then the other side: what may be shown is
 * shown, interactive shows everything, and a trashed chip finds its receipt. */
#include "../src/render/chips.hpp"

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
static bool contains(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

static const ch::Modality kOut[] = {ch::Modality::Web, ch::Modality::Email, ch::Modality::Print,
                                    ch::Modality::Plain};

int main() {
    maiz::Scene s;
    s.nodes.reserve(32); // node() returns references into it
    // what may be shown
    field(node(s, "ana-ruiz", "contact", {"clearance:public"}), "display_name", "Ana Ruiz");
    field(s.nodes.back(), "role", "Coordinator");
    field(s.nodes.back(), "notes", "SECRET-NOTE-ANA");
    field(s.nodes.back(), "email", "ana@example.org");
    field(node(s, "garden-day", "event"), "title_en", "Garden Day");
    field(s.nodes.back(), "title_es", "Dia del Jardin");
    field(s.nodes.back(), "date", "2026-12-12");
    field(node(s, "seed-library", "organization", {"clearance:public"}), "display_name", "Seed Library");
    field(s.nodes.back(), "abbreviation", "SL");
    // what may NOT be shown outside the device
    field(node(s, "maria-lopez", "contact", {"board"}), "display_name", "Maria Lopez");
    field(s.nodes.back(), "role", "PRIVATE-ROLE");
    field(node(s, "call-landlord", "task", {"task"}), "title", "Call the landlord");
    field(node(s, "intake-note", "note"), "title", "Intake conversation");
    field(node(s, "other-doc", "pagina"), "title", "Board minutes");
    field(node(s, "quiet-group", "organization"), "display_name", "Quiet Group");
    field(node(s, "secret-party", "event"), "title_en", "Secret Party");
    // consent on a kind that is withheld ALWAYS changes nothing (kinds::withheld)
    field(node(s, "public-task", "task", {"task", "clearance:public"}), "title", "Pay the deposit");
    field(node(s, "public-note", "note", {"clearance:public"}), "title", "Visit debrief");
    field(node(s, "public-doc", "pagina", {"clearance:public"}), "title", "Draft budget");
    // trashed: only a receipt remains
    auto& rc = node(s, "trash-1", "trashed", {"type:trashed"});
    field(rc, "title", "Old Volunteer");
    field(rc, "was", "contact");
    field(rc, "rune", "old-volunteer");

    const std::vector<std::string> shown = {"ana-ruiz", "garden-day", "seed-library"};
    const std::vector<std::string> held = {"maria-lopez", "call-landlord", "intake-note", "other-doc",
                                           "quiet-group", "secret-party", "old-volunteer",
                                           "public-task", "public-note", "public-doc"};
    const std::vector<std::string> held_words = {"Maria Lopez", "Maria", "PRIVATE-ROLE", "Call the landlord",
                                                 "landlord", "Intake conversation", "Board minutes", "Quiet Group",
                                                 "Secret Party", "Old Volunteer", "Pay the deposit",
                                                 "Visit debrief", "Draft budget", "SECRET-NOTE-ANA", "ana@example.org"};
    const auto receipts = ch::receipts(s);

    // ── THE GATE: no withheld target leaves, by title, by name, by any hint ──
    for (const char* hint : {"name", "full", "date", "card"}) {
        pg::Runs runs = {pg::text_span("Met with ")};
        for (const auto& r : shown) runs.push_back(pg::chip(r, hint)), runs.push_back(pg::text_span(", "));
        for (const auto& r : held) runs.push_back(pg::chip(r, hint)), runs.push_back(pg::text_span(", "));
        for (const ch::Modality m : kOut) {
            ch::Options o;
            o.modality = m;
            o.receipts = &receipts;
            o.hidden = [](const std::string& n) { return n == "secret-party"; };
            o.href = [](const maiz::SceneNode& n) { return "https://example.org/" + n.name; };
            const std::string html = ch::render_runs(runs, s, o);
            for (const auto& w : held_words)
                if (contains(html, w)) {
                    ++failures;
                    std::cerr << "FAIL leaked \"" << w << "\" in " << ch::modality_key(m) << " (" << hint
                              << "): " << html << "\n";
                }
            for (const auto& r : held)
                if (contains(html, r)) {
                    ++failures;
                    std::cerr << "FAIL leaked the name " << r << " in " << ch::modality_key(m) << ": " << html
                              << "\n";
                }
            // ...and what may be shown is
            CHECK(contains(html, "Ana Ruiz"));
            CHECK(contains(html, "Garden Day"));
            CHECK(contains(html, "Seed Library"));
            CHECK(contains(html, "someone"));
            CHECK(contains(html, "a task"));
            CHECK(contains(html, "a note"));
            CHECK(contains(html, "a document"));
        }
    }

    // ── no filter widens the public, and web and email are never private ────
    for (const char* filter : {"", "task", "board", "contact", "!nothing", "board | task | note | pagina"})
        for (const ch::Modality m : kOut)
            for (const ch::Audience asked : {ch::Audience::Public, ch::Audience::Private}) {
                const bool may_be_private = m == ch::Modality::Print || m == ch::Modality::Plain;
                if (asked == ch::Audience::Private && may_be_private) continue; // private: below
                ch::Options o;
                o.modality = m;
                o.audience = asked;
                o.filter = filter;
                o.receipts = &receipts;
                o.hidden = [](const std::string& n) { return n == "secret-party"; };
                pg::Runs runs;
                for (const auto& r : held) runs.push_back(pg::chip(r, "card")), runs.push_back(pg::text_span(" "));
                const std::string out = ch::render_runs(runs, s, o);
                for (const auto& w : held_words)
                    if (contains(out, w)) {
                        ++failures;
                        std::cerr << "FAIL filter \"" << filter << "\" widened " << ch::modality_key(m) << " to \""
                                  << w << "\": " << out << "\n";
                    }
            }
    {
        ch::Options o;
        o.modality = ch::Modality::Web;
        o.audience = ch::Audience::Private;
        CHECK(ch::audience_of(o) == ch::Audience::Public);
        o.modality = ch::Modality::Email;
        CHECK(ch::audience_of(o) == ch::Audience::Public);
        o.modality = ch::Modality::Print;
        CHECK(ch::audience_of(o) == ch::Audience::Private);
        o.audience = ch::Audience::Public; // the default
        CHECK(ch::audience_of(ch::Options{}) == ch::Audience::Public);
    }

    // ── a private print names everything, and links nothing ─────────────────
    {
        ch::Options o;
        o.modality = ch::Modality::Print;
        o.audience = ch::Audience::Private;
        o.receipts = &receipts;
        o.href = [](const maiz::SceneNode& n) { return "https://example.org/" + n.name; };
        pg::Runs runs;
        for (const auto& r : held) runs.push_back(pg::chip(r)), runs.push_back(pg::text_span(" / "));
        const std::string out = ch::render_runs(runs, s, o);
        for (const char* w : {"Maria Lopez", "Call the landlord", "Intake conversation", "Board minutes", "Quiet Group",
                              "Secret Party", "Old Volunteer, in the trash", "Pay the deposit"})
            if (!contains(out, w)) {
                ++failures;
                std::cerr << "FAIL private print lost \"" << w << "\": " << out << "\n";
            }
        CHECK(!contains(out, "href"));
        const auto r = ch::resolve(pg::chip("old-volunteer"), s, o);
        CHECK(r.state == ch::Resolved::Trashed && r.receipt.empty() && r.ref.empty()); // nothing to click on paper
        CHECK(ch::resolve(pg::chip("maria-lopez"), s, o).ref.empty());
        o.modality = ch::Modality::Plain;
        CHECK(ch::render_chip(pg::chip("call-landlord"), s, o) == "Call the landlord");
    }

    // ── a filter selects what a private print names ─────────────────────────
    {
        ch::Options o;
        o.modality = ch::Modality::Plain;
        o.audience = ch::Audience::Private;
        o.receipts = &receipts;
        o.filter = "board";
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o) == "Maria Lopez");
        CHECK(ch::render_chip(pg::chip("ana-ruiz"), s, o) == "someone");
        CHECK(ch::render_chip(pg::chip("call-landlord"), s, o) == "a task");
        CHECK(ch::render_chip(pg::chip("old-volunteer"), s, o) == "someone"); // nothing left to filter: held
        o.filter = "!board";
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o) == "someone");
        CHECK(ch::render_chip(pg::chip("ana-ruiz"), s, o) == "Ana Ruiz");
        o.withheld = ch::Withheld::Nothing;
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o).empty());
        // the editor itself is never filtered
        o.modality = ch::Modality::Interactive;
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o) == "Maria Lopez");
    }

    // ── Core reads a half-typed filter leniently: it still only narrows ────
    for (const char* typed : {"(board", "board)", "!", "board &", "!!board"}) {
        ch::Options o;
        o.modality = ch::Modality::Print; // public by default: nothing typed widens it
        o.filter = typed;
        o.receipts = &receipts;
        const std::string out = ch::render_chip(pg::chip("maria-lopez"), s, o) +
                                ch::render_chip(pg::chip("call-landlord"), s, o);
        CHECK(!contains(out, "Maria") && !contains(out, "landlord"));
        o.audience = ch::Audience::Private; // private: read as Core reads it
        o.modality = ch::Modality::Plain;
        const bool named = ch::render_chip(pg::chip("maria-lopez"), s, o) == "Maria Lopez";
        CHECK(named == maiz::Core::tag_match(typed, maiz::filter_bag(*s.find("maria-lopez"))));
    }

    // ── Withheld::Nothing: a held chip is no text at all ────────────────────
    {
        ch::Options o;
        o.withheld = ch::Withheld::Nothing;
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o).empty());
        CHECK(ch::render_chip(pg::chip("call-landlord"), s, o).empty());
        CHECK(!ch::render_chip(pg::chip("ana-ruiz"), s, o).empty());
    }

    // ── interactive sees everything, and says what is gone ──────────────────
    {
        ch::Options o;
        o.modality = ch::Modality::Interactive;
        o.receipts = &receipts;
        auto r = ch::resolve(pg::chip("maria-lopez"), s, o);
        CHECK(r.state == ch::Resolved::Live && r.label == "Maria Lopez" && r.ref == "maria-lopez");
        r = ch::resolve(pg::chip("call-landlord"), s, o);
        CHECK(r.state == ch::Resolved::Live && r.label == "Call the landlord");
        r = ch::resolve(pg::chip("old-volunteer"), s, o);
        CHECK(r.state == ch::Resolved::Trashed && r.receipt == "trash-1" && r.label == "Old Volunteer, in the trash");
        r = ch::resolve(pg::chip("never-was"), s, o);
        CHECK(r.state == ch::Resolved::Gone && r.ref == "never-was");
        // no receipt index given: a trashed chip is merely gone, never a scan
        o.receipts = nullptr;
        CHECK(ch::resolve(pg::chip("old-volunteer"), s, o).state == ch::Resolved::Gone);
    }

    // ── hints: full and card add the directory line, never a guarded field ──
    {
        ch::Options o;
        o.modality = ch::Modality::Plain;
        CHECK(ch::render_chip(pg::chip("ana-ruiz", "name"), s, o) == "Ana Ruiz");
        CHECK(ch::render_chip(pg::chip("ana-ruiz", "full"), s, o) == "Ana Ruiz (Coordinator)");
        CHECK(ch::render_chip(pg::chip("seed-library", "full"), s, o) == "Seed Library (SL)");
        CHECK(ch::render_chip(pg::chip("garden-day", "date"), s, o) == "Garden Day (2026-12-12)");
        o.date = [](const std::string& iso) { return iso == "2026-12-12" ? "Dec 12" : iso; };
        CHECK(ch::render_chip(pg::chip("garden-day", "date"), s, o) == "Garden Day (Dec 12)");
        o.lang = "es";
        CHECK(ch::render_chip(pg::chip("garden-day"), s, o) == "Dia del Jardin");
        CHECK(ch::render_chip(pg::chip("maria-lopez"), s, o) == "alguien"); // a visitor's language
        CHECK(ch::render_chip(pg::chip("call-landlord"), s, o) == "una tarea");
        o.modality = ch::Modality::Web;
        o.lang = "en";
        const std::string card = ch::render_chip(pg::chip("garden-day", "card"), s, o);
        CHECK(contains(card, "chip-card") && contains(card, "<time datetime=\"2026-12-12\">Dec 12</time>"));
        o.modality = ch::Modality::Plain; // an event's line IS its date: said once
        CHECK(ch::render_chip(pg::chip("garden-day", "card"), s, o) == "Garden Day (Dec 12)");
    }

    // ── links: web links a shown chip; print never; email inline ────────────
    {
        ch::Options o;
        o.href = [](const maiz::SceneNode& n) { return "https://example.org/" + n.name; };
        o.modality = ch::Modality::Web;
        CHECK(ch::render_chip(pg::chip("ana-ruiz"), s, o) ==
              "<a class=\"chip chip-contact\" href=\"https://example.org/ana-ruiz\">Ana Ruiz</a>");
        o.modality = ch::Modality::Print;
        CHECK(ch::render_chip(pg::chip("ana-ruiz"), s, o) == "<span class=\"chip chip-contact\">Ana Ruiz</span>");
        o.modality = ch::Modality::Email;
        CHECK(ch::render_chip(pg::chip("ana-ruiz"), s, o) ==
              "<a href=\"https://example.org/ana-ruiz\"><strong>Ana Ruiz</strong></a>");
        CHECK(!contains(ch::render_chip(pg::chip("ana-ruiz"), s, o), "class="));
        // an href that is not http(s) is not a link
        o.modality = ch::Modality::Web;
        o.href = [](const maiz::SceneNode&) { return std::string("javascript:alert(1)"); };
        CHECK(!contains(ch::render_chip(pg::chip("ana-ruiz"), s, o), "javascript"));
    }

    // ── runs: marks, escaping, external references ──────────────────────────
    {
        ch::Options o;
        const pg::Runs runs = {pg::text_span("a<b>&", {"b", "i"}), pg::text_span(" x", {"code"}),
                               pg::url_span("https://example.org/?a=1&b=\"2\"", "Site"),
                               pg::url_span("javascript:alert(1)", "bad")};
        const std::string html = ch::render_runs(runs, s, o);
        CHECK(contains(html, "<strong><em>a&lt;b&gt;&amp;</em></strong>"));
        CHECK(contains(html, "<code> x</code>"));
        CHECK(contains(html, "<a href=\"https://example.org/?a=1&amp;b=&quot;2&quot;\">Site</a>"));
        CHECK(!contains(html, "javascript"));
        CHECK(contains(html, "bad"));
        o.modality = ch::Modality::Plain;
        CHECK(ch::render_runs(runs, s, o) == "a<b>& xSite (https://example.org/?a=1&b=\"2\")bad (javascript:alert(1))");
        // a class never spells a database's own kind: `own`
        CHECK(ch::kind_class("patient") == "own");
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "chips_smoke: ok\n";
    return 0;
}
