/* pagina_smoke.cpp — what a Pagina document is (domain/pagina.hpp,
 * domain/page_templates.hpp), checked with no window. 2026-12-08.
 *
 * The cases that matter most:
 *   - the EDIT FORM round-trips: a paragraph opened for editing and committed
 *     unchanged writes exactly the runs it read, whatever its marks, escapes
 *     and chips (or every edit would quietly rewrite the document);
 *   - a CHIP WHOSE TARGET IS GONE stays a chip through an edit;
 *   - ORDER KEYS stay strictly ordered under any sequence of inserts;
 *   - CHIP EDGES follow the text by difference across the WHOLE document: a
 *     paragraph that stops naming a rune unlinks it only if no other paragraph
 *     still names it. */
#include "../src/domain/page_templates.hpp"
#include "../src/domain/pagina.hpp"

#include <iostream>
#include <random>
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

static maiz::SceneNode node(const std::string& name, const std::string& glyph) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    return n;
}
static void field(maiz::SceneNode& n, const std::string& k, const std::string& v) {
    maiz::SceneField f;
    f.key = k;
    f.value_json = nlohmann::json(v).dump();
    f.is_string = true;
    n.fields.push_back(f);
}
static void raw(maiz::SceneNode& n, const std::string& k, const std::string& json) {
    maiz::SceneField f;
    f.key = k;
    f.value_json = json;
    f.is_string = false;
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
    maiz::Scene s;
    s.nodes.push_back(node("maria-lopez", "contact"));
    field(s.nodes.back(), "display_name", "María López");
    s.nodes.push_back(node("food-drive", "event"));
    field(s.nodes.back(), "title_en", "Food Drive");
    s.nodes.push_back(node("birthday", "event"));
    field(s.nodes.back(), "title_en", "Birthday");
    s.nodes.push_back(node("birthday-2", "event"));
    field(s.nodes.back(), "title_en", "Birthday");
    s.nodes.push_back(node("minutes", "pagina"));
    field(s.nodes.back(), "title", "Minutes");
    const hormiga::notes::TitleIndex ix = hormiga::notes::index_titles(s);

    // ── RUNS: JSON in and out ────────────────────────────────────────────────
    {
        pg::Runs r = {pg::text_span("Hello "), pg::text_span("bold", {"b"}), pg::text_span(""),
                      pg::chip("maria-lopez"), pg::url_span("https://example.org", "Example", "2026-12-08")};
        const std::string j = pg::dump_runs(r);
        CHECK(j == R"([{"t":"Hello "},{"m":["b"],"t":"bold"},{"as":"name","ref":"maria-lopez"},)"
                   R"({"seen":"2026-12-08","title":"Example","url":"https://example.org"}])");
        CHECK(pg::parse_runs(j) == pg::normalize(r));
        // adjacent spans with the same marks are one span; marks sorted, once
        const pg::Runs m = pg::normalize({pg::text_span("a", {"i", "b", "b"}), pg::text_span("b", {"b", "i"})});
        CHECK(m.size() == 1 && m[0].text == "ab" && m[0].marks == (std::vector<std::string>{"b", "i"}));
        // never throws: what cannot be read is shown as stored
        const pg::Runs bad = pg::parse_runs("{not json");
        CHECK(bad.size() == 1 && bad[0].text == "{not json");
        CHECK(pg::parse_runs("").empty());
        CHECK(pg::refs_in(r) == (std::set<std::string>{"maria-lopez"}));
        CHECK(pg::plain(r, &s) == "Hello boldMaría LópezExample");
        // a paragraph's field, stored as an array or as a string holding one
        maiz::SceneNode p = node("p1", "para");
        raw(p, "runs", j);
        CHECK(pg::runs_of(p) == pg::normalize(r));
        maiz::SceneNode q = node("p2", "para");
        field(q, "runs", j);
        CHECK(pg::runs_of(q) == pg::normalize(r));
    }

    // ── THE EDIT FORM ────────────────────────────────────────────────────────
    {
        // typed text in, runs out
        const pg::Runs r = pg::from_edit("met [[María López]] at **the [[Food Drive]]** and *read* `a*b` ~~old~~",
                                         s, &ix);
        CHECK(r.size() == 11);
        CHECK(r[1].kind == pg::Span::Chip && r[1].ref == "maria-lopez" && r[1].as == "name");
        CHECK(r[3] == pg::text_span("the ", {"b"}));
        CHECK(r[4].kind == pg::Span::Chip && r[4].ref == "food-drive"); // a chip has no marks
        CHECK(r[6] == pg::text_span("read", {"i"}));
        CHECK(r[8] == pg::text_span("a*b", {"code"}));
        CHECK(r[10] == pg::text_span("old", {"s"}));
        // an opener with no closer is a literal: "5 * 3" stays itself
        CHECK(pg::from_edit("5 * 3 = 15", s) == pg::Runs{pg::text_span("5 * 3 = 15")});
        // a [[link]] naming nothing stays words, as in notes
        CHECK(pg::from_edit("see [[nobody]]", s) == pg::Runs{pg::text_span("see [[nobody]]")});
        // an ambiguous title is written by name, and comes back as the same chip
        const pg::Runs two = {pg::chip("birthday-2")};
        CHECK(pg::to_edit(two, s, &ix) == "[[birthday-2|Birthday]]");
        CHECK(pg::from_edit(pg::to_edit(two, s, &ix), s, &ix, two) == two);
        // a url reference keeps the day its title was read
        const pg::Runs u = {pg::url_span("https://example.org/a", "A page", "2026-12-01")};
        CHECK(pg::to_edit(u, s) == "[[https://example.org/a|A page]]");
        CHECK(pg::from_edit("[[https://example.org/a|A page]]", s, nullptr, u) == u);
        // a chip keeps its presentation hint through an edit
        const pg::Runs card = {pg::text_span("host: "), pg::chip("maria-lopez", "card")};
        const pg::Runs back = pg::from_edit(pg::to_edit(card, s, &ix) + " (confirmed)", s, &ix, card);
        CHECK(back.size() == 3 && back[1].as == "card");
        // A CHIP WHOSE TARGET IS GONE stays a chip, never turns into words
        const pg::Runs gone = {pg::text_span("with "), pg::chip("deleted-person")};
        CHECK(pg::to_edit(gone, s) == "with [[deleted-person]]");
        CHECK(pg::from_edit(pg::to_edit(gone, s), s, &ix, gone) == gone);
        // a document never chips itself
        CHECK(pg::from_edit("[[Minutes]]", s, &ix, {}, "minutes") == pg::Runs{pg::text_span("[[Minutes]]")});
    }
    {
        // TYPED ONCE, OPENED AGAIN: never drifts (found by the first check of the
        // break-it swarm's own oracle: marks closed and reopened at a span's edge
        // fused into `**`, 2026-12-08)
        for (const char* typed : {"**a *b** c*", "*a **b* c**", "***x*** y", "~~a **b~~ c**", "`a **b` c**"}) {
            const pg::Runs r1 = pg::from_edit(typed, s, &ix);
            const pg::Runs r2 = pg::from_edit(pg::to_edit(r1, s, &ix), s, &ix, r1);
            if (!(r1 == r2)) std::cerr << "  drifted: " << typed << "\n";
            CHECK(r1 == r2);
        }
        // ROUND TRIPS: committed unchanged, every one of these writes what it read
        const std::vector<pg::Runs> cases = {
            {pg::text_span("plain")},
            {pg::text_span("a*b**c\\d`e~~f[[g]]h~i[j")},           // every marker, escaped
            {pg::text_span("x", {"b", "i"}), pg::text_span("y", {"b"})}, // *** then a change
            {pg::text_span("a", {"i"}), pg::text_span("b", {"b"})},
            {pg::text_span("a", {"b"}), pg::text_span("b", {"i"})},
            {pg::text_span("a", {"b", "i"}), pg::text_span("b", {"b"}), pg::text_span("c")},
            {pg::text_span("x*y`z\\w[[v]]", {"code"})},           // code holding markers
            {pg::text_span("s", {"s"}), pg::text_span("both", {"b", "code", "i", "s"})},
            {pg::chip("maria-lopez"), pg::text_span(" and "), pg::chip("birthday"), pg::chip("birthday-2")},
            {pg::text_span("trailing backslash \\")},
            {pg::text_span("ñandú — “quoted” 🐜")},
            {pg::url_span("https://example.org")},
            {pg::url_span("https://example.org/p", "Page | Site [draft]", "2026-12-08")}, // a title the brackets cannot hold
            {pg::text_span("ends with a bracket ["), pg::chip("maria-lopez"), pg::text_span("~")},
            {pg::text_span("a", {"code"}), pg::text_span("b", {"b", "code"}), pg::chip("food-drive"),
             pg::text_span("c", {"b"})},
        };
        for (const pg::Runs& c : cases) {
            const pg::Runs n = pg::normalize(c);
            const std::string e = pg::to_edit(n, s, &ix);
            const pg::Runs b = pg::from_edit(e, s, &ix, n);
            if (!(b == n)) std::cerr << "  round trip lost: " << e << "  ->  " << pg::dump_runs(b) << "\n";
            CHECK(b == n);
        }
    }

    // ── ORDER KEYS ───────────────────────────────────────────────────────────
    {
        CHECK(pg::key_between("", "") == "V");
        CHECK(pg::key_between("V", "") > "V");
        CHECK(pg::key_between("", "V") < "V");
        const std::string m = pg::key_between("V", "W");
        CHECK(m > "V" && m < "W");
        CHECK(pg::key_between("a", "a1") > "a" && pg::key_between("a", "a1") < "a1");
        // crossed keys (two people's): after `a`, never lost
        CHECK(pg::key_between("x", "b") > "x");
        // a fuzz: 2000 inserts at random places stay strictly ordered, none end in 0
        std::mt19937 rng(7);
        std::vector<std::string> keys;
        for (int i = 0; i < 2000; ++i) {
            const std::size_t at = keys.empty() ? 0 : rng() % (keys.size() + 1);
            const std::string lo = at == 0 ? "" : keys[at - 1];
            const std::string hi = at == keys.size() ? "" : keys[at];
            const std::string k = pg::key_between(lo, hi);
            CHECK(!k.empty() && k.back() != '0');
            CHECK(lo.empty() || lo < k);
            CHECK(hi.empty() || k < hi);
            keys.insert(keys.begin() + (long)at, k);
        }
        std::size_t longest = 0;
        for (const auto& k : keys) longest = std::max(longest, k.size());
        CHECK(longest < 40); // random inserts keep keys short
        const auto ks = pg::keys_between("", "", 8);
        CHECK(ks.size() == 8 && std::is_sorted(ks.begin(), ks.end()));
    }

    // ── A DOCUMENT'S PARAGRAPHS AND ITS EDGES ────────────────────────────────
    {
        maiz::Scene d = s;
        auto para = [&](const std::string& name, const std::string& order, const pg::Runs& r,
                        const std::string& style = "p", const std::string& doc = "minutes") {
            d.nodes.push_back(node(name, "para"));
            field(d.nodes.back(), "doc", doc);
            field(d.nodes.back(), "order", order);
            field(d.nodes.back(), "style", style);
            raw(d.nodes.back(), "runs", pg::dump_runs(r));
        };
        para("p-b", "V", {pg::chip("maria-lopez")});
        para("p-a", "F", {pg::text_span("first")}, "h2");
        para("p-c", "V", {pg::chip("maria-lopez"), pg::chip("food-drive")}); // a tie, broken by name
        para("other", "A", {pg::chip("birthday")}, "p", "another-doc");
        const auto ps = pg::paras_of(d, "minutes");
        CHECK(ps.size() == 3 && ps[0]->name == "p-a" && ps[1]->name == "p-b" && ps[2]->name == "p-c");
        CHECK(pg::style_of(*ps[0]) == "h2");
        CHECK(pg::refs_of(ps) == (std::set<std::string>{"food-drive", "maria-lopez"}));
        CHECK(pg::refs_of(ps, "p-c") == (std::set<std::string>{"maria-lopez"}));
        wire(d, "minutes", "maria-lopez", "mentions");
        wire(d, "minutes", "food-drive", "mentions");
        wire(d, "minutes", "birthday", "about"); // not the text's to remove
        // p-c stops naming María: p-b still does, so nothing is unlinked
        auto c = pg::link_commands(d, "minutes", {"maria-lopez", "food-drive"}, {"food-drive"},
                                   pg::refs_of(ps, "p-c"));
        CHECK(c.empty());
        // p-c stops naming the food drive: nobody else does, so it goes
        c = pg::link_commands(d, "minutes", {"maria-lopez", "food-drive"}, {"maria-lopez"}, pg::refs_of(ps, "p-c"));
        CHECK(c.size() == 1 && c[0] == "unlink minutes food-drive --relation mentions");
        // a new name is linked; one already linked is not linked twice; a ref to nothing is not linked
        c = pg::link_commands(d, "minutes", {}, {"birthday", "maria-lopez", "deleted-person"}, {});
        CHECK(c.size() == 1 && c[0] == "link minutes birthday --relation mentions");
        // a paragraph removed: now = {}
        c = pg::link_commands(d, "minutes", {"maria-lopez"}, {}, {});
        CHECK(c.size() == 1 && c[0] == "unlink minutes maria-lopez --relation mentions");
    }
    {
        const auto c = pg::para_new("p9", "minutes", "todo", "V", {pg::text_span("call Ana")}, 2, "Notes");
        CHECK(has(c, "rune new para p9") && has(c, "set p9 doc minutes") && has(c, "set p9 style todo"));
        CHECK(has(c, "setjson p9 indent 2") && has(c, "setjson p9 tab '\"Notes\"'"));
        CHECK(has(c, "setjson p9 runs '[{\"t\":\"call Ana\"}]'"));
        // an apostrophe survives the dispatcher's quoting
        CHECK(pg::set_runs("p", {pg::text_span("Ana's")}) == "setjson p runs '[{\"t\":\"Ana\\'s\"}]'");
        CHECK(pg::para_new("p", "d", "bogus", "V", {})[4] == "set p style p");
    }
    {
        // ASSIGNING: a real task, in the same batch, and a chip to it
        const auto c = pg::assign("minutes", "p9", "call-ana", "Call Ana", "maria-lopez");
        CHECK(has(c, "rune new task call-ana") && has(c, "tag call-ana +type:task +task"));
        CHECK(has(c, "link minutes call-ana --relation assigned_in"));
        CHECK(has(c, "link call-ana maria-lopez --relation assignee"));
        CHECK(has(c, "setjson p9 runs '[{\"as\":\"name\",\"ref\":\"call-ana\"}]'"));
        // and the task is the truth for the tick
        maiz::Scene d = s;
        d.nodes.push_back(node("call-ana", "task"));
        d.nodes.back().tags = {"task"};
        d.nodes.push_back(node("p9", "para"));
        field(d.nodes.back(), "style", "todo");
        raw(d.nodes.back(), "runs", pg::dump_runs({pg::chip("call-ana")}));
        field(d.nodes.back(), "checked", "true"); // ignored: the task says
        CHECK(pg::task_of(d, d.nodes.back()) && !pg::ticked(d, d.nodes.back()));
        d.nodes[d.nodes.size() - 2].tags.push_back("status:done");
        CHECK(pg::ticked(d, d.nodes.back()));
    }

    // ── A NOTE, READ AS PARAGRAPHS ───────────────────────────────────────────
    {
        const auto ds = pg::drafts_from_markdown(
            "# Walk\nmet [[María López]]\nat the hall\n\n## Next\n- [ ] call Ana\n- [x] book room\n  - sub\n"
            "1. first\n> said so\n```\nint x;\n**not bold**\n```\n- [ ]\n");
        CHECK(ds.size() == 10);
        CHECK(ds[0].style == "h1" && ds[0].text == "Walk");
        CHECK(ds[1].style == "p" && ds[1].text == "met [[María López]] at the hall"); // two lines, one paragraph
        CHECK(ds[2].style == "h2");
        CHECK(ds[3].style == "todo" && !ds[3].checked && ds[3].text == "call Ana");
        CHECK(ds[4].style == "todo" && ds[4].checked);
        CHECK(ds[5].style == "li" && ds[5].indent == 1);
        CHECK(ds[6].style == "ol" && ds[6].text == "first");
        CHECK(ds[7].style == "quote");
        CHECK(ds[8].style == "code" && ds[8].text == "int x;\n**not bold**");
        CHECK(ds[9].style == "todo" && ds[9].text.empty());
        // the note's markdown IS the edit form: its link becomes a chip
        const pg::Runs r = pg::from_edit(ds[1].text, s, &ix);
        CHECK(r.size() == 3 && r[1].kind == pg::Span::Chip && r[1].ref == "maria-lopez");
    }

    // ── TEMPLATES ────────────────────────────────────────────────────────────
    {
        const pg::Template* m = pg::find_template("meeting-notes");
        CHECK(m && m->roles.size() == 4 && !m->builder_kind);
        CHECK(m->roles[0].relation == std::string("documents") && m->roles[3].many);
        CHECK(pg::find_template("website") && pg::find_template("website")->builder_kind);
        for (const auto& t : pg::templates())
            for (const auto& st : t.starts) CHECK(pg::valid_style(st.style));
        maiz::SceneNode doc = node("d", "pagina");
        field(doc, "template", "from-a-newer-device");
        CHECK(pg::template_of(doc).key == std::string("prose")); // it still opens
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "pagina_smoke: ok\n";
    return 0;
}
