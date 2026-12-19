/* pagina_prose_smoke.cpp — a Pagina document in the prose editor, through a REAL
 * Void Core (2026-12-10, domain/pagina_prose.hpp).
 *
 * The loop the desktop Pagina runs: the document's paragraphs load into the
 * editor's model (voidmaiz/prose.hpp), the model is edited, its commit becomes
 * commands (pagina::commit), Void Core takes them, and the scene projected
 * again must read back as exactly the page the editor shows: the same
 * paragraphs in the same order, with the same words, marks, chips, styles and
 * boxes, and the document's `mentions` edges equal to the chips it holds.
 *
 * By example first (a split, a chip added and one removed, a word made bold, a
 * paragraph deleted and an undo across the commit that deleted it, a to-do that
 * is a task's chip ticking the task), then a seeded random walk of edits with a
 * commit every few steps, the read-back checked after each. */
#include "domain/kinds.hpp"
#include "domain/pagina.hpp"
#include "domain/pagina_prose.hpp"
#include "domain/tasks.hpp"

#include "voidmaiz/project.hpp"
#include "voidmaiz/prose.hpp"

#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            ++failures;                                                               \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
        }                                                                             \
    } while (0)

namespace pg = hormiga::pagina;

static maiz::Scene project(maiz::Core& core) {
    maiz::ProjectOptions po;
    po.mantle = "data";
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
/* The page as the editor would hold it after its own load and save, with a box
 * only where a box is drawn: the form both sides are compared in. */
static std::vector<maiz::ProseBlock> norm(const std::vector<maiz::ProseBlock>& in) {
    maiz::ProseEditorState t;
    t.load(in);
    auto out = t.save();
    for (auto& b : out)
        if (b.style != "todo") b.checked = false;
    return out;
}
static std::vector<maiz::ProseBlock> stored(const maiz::Scene& s, const std::string& doc) {
    return norm(pg::blocks_of(s, pg::paras_of(s, doc)));
}
static std::set<std::string> mentions(const maiz::Scene& s, const std::string& doc) {
    std::set<std::string> out;
    for (const auto wi : s.wires_at(doc))
        if (s.wires[wi].from == doc && s.wires[wi].relation == pg::kMentions) out.insert(s.wires[wi].to);
    return out;
}
static std::set<std::string> chips(const std::vector<maiz::ProseBlock>& bs) {
    std::set<std::string> out;
    for (const auto& b : bs)
        for (const auto& in : b.inlines)
            if (in.kind == pg::kChipAtom) out.insert(pg::chip_value(in.value).first);
    return out;
}

/* The same page but for to-do boxes. */
static bool only_boxes_differ(std::vector<maiz::ProseBlock> a, std::vector<maiz::ProseBlock> b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) a[i].checked = b[i].checked = false;
    return a == b;
}

struct Page {
    maiz::Core& core;
    std::string doc;
    maiz::ProseEditorState st;
    int minted = 0;
    std::vector<std::pair<std::string, std::string>> renamed;

    void open() { st.load(pg::blocks_of(project(core), pg::paras_of(project(core), doc))); }
    /* One commit, the way the app does it; true when the core took every command. */
    bool commit() {
        const maiz::Scene s = project(core);
        const auto paras = pg::paras_of(s, doc);
        const auto c = pg::commit(s, doc, paras, maiz::prose_changes(st), st.save(),
                                  [&] { return "para-" + std::to_string(++minted); }, "2026-12-10 09:00");
        renamed.insert(renamed.end(), c.renamed.begin(), c.renamed.end());
        if (!run(core, c.commands)) return false;
        pg::committed(st, c);
        // what the app does after a commit: compare with the store and follow
        // it where it differs (a to-do given a chip to a done task reads as
        // ticked, because the task is the truth); anything else differing is a
        // bug that reads_back reports
        const auto have = stored(project(core), doc), want = norm(st.save());
        if (have != want && only_boxes_differ(have, want)) open();
        return true;
    }
    bool reads_back() {
        const maiz::Scene s = project(core);
        const auto have = stored(s, doc), want = norm(st.save());
        const bool same = have == want;
        if (!same) {
            std::printf("  stored %zu paragraphs, the editor shows %zu\n", have.size(), want.size());
            for (std::size_t i = 0; i < std::max(have.size(), want.size()); ++i)
                std::printf("   %-12s | %-12s\n", i < have.size() ? have[i].id.c_str() : "-",
                            i < want.size() ? want[i].id.c_str() : "-");
        }
        const bool edges = mentions(s, doc) == chips(want);
        if (!edges) std::printf("  the mentions edges are not the chips on the page\n");
        return same && edges;
    }
};

int main() {
    maiz::Core core;
    core.register_glyph(R"({"glyph":"contact","label":"Contact","kind":"entity","fields":["display_name"]})");
    core.register_glyph(R"({"glyph":"task","label":"Task","kind":"entity",)"
                        R"("fields":["title","date","details","done_at","history"]})");
    core.register_glyph(R"({"glyph":"pagina","label":"Document","kind":"entity","fields":["title","template"]})");
    core.register_glyph(R"({"glyph":"para","label":"Paragraph","kind":"entity",)"
                        R"("fields":["doc","order","style","indent","checked","runs","tab"]})");
    core.dispatch("mantle new data");
    core.dispatch("use data");

    CHECK(run(core, {"rune new contact ana", "set ana display_name \"Ana Ruiz\"", "rune new contact bea",
                     "set bea display_name \"Bea Soto\"", "rune new pagina minutes", "set minutes title \"December\""}));
    {
        const auto keys = pg::keys_between("", "", 4);
        std::vector<std::string> c;
        auto add = [&](const std::vector<std::string>& more) { c.insert(c.end(), more.begin(), more.end()); };
        add(pg::para_new("p1", "minutes", "h1", keys[0], {pg::text_span("December meeting")}));
        add(pg::para_new("p2", "minutes", "p", keys[1],
                         {pg::text_span("Chair: "), pg::chip("ana"), pg::text_span(", with a plan")}));
        add(pg::para_new("p3", "minutes", "li", keys[2], {pg::text_span("Count the seeds")}));
        add(pg::para_new("p4", "minutes", "todo", keys[3], {pg::text_span("call the city")}));
        c.push_back("link minutes ana --relation mentions");
        CHECK(run(core, c));
    }
    // both kinds are the internal-notes class: withheld from every public
    // output, even when someone tags them clearance:public (CLAUDE.md rule 6)
    {
        CHECK(run(core, {"tag minutes +clearance:public", "tag p2 +clearance:public"}));
        const maiz::Scene s = project(core);
        CHECK(hormiga::kinds::withheld(*s.find("minutes")) && hormiga::kinds::withheld(*s.find("p2")));
        CHECK(!hormiga::kinds::on_public_map(*s.find("minutes")) && !hormiga::kinds::on_public_map(*s.find("p2")));
    }
    Page pg_{core, "minutes"};
    Page& page = pg_;
    page.open();
    CHECK(page.st.blocks.size() == 4 && page.st.blocks[1].id == "p2");
    CHECK(page.reads_back()); // what loads is what is stored
    CHECK(maiz::prose_changes(page.st).empty());

    // ── a split, a chip added, a word made bold ───────────────────────────
    {
        auto& st = page.st;
        st.caret = st.anchor = {2, 5}; // "Count| the seeds"
        maiz::prose_split(st);
        maiz::prose_insert_text(st, "and plant ");
        st.caret = st.anchor = {3, 0};
        maiz::prose_insert_atom(st, {pg::kChipAtom, "bea"});
        st.anchor = {0, 0};
        st.caret = {0, 8}; // "December"
        maiz::prose_toggle_mark(st, maiz::kProseBold);
        CHECK(page.commit());
        CHECK(page.reads_back());
        const maiz::Scene s = project(core);
        CHECK(mentions(s, "minutes") == (std::set<std::string>{"ana", "bea"}));
        CHECK(page.st.blocks[3].id == "para-1"); // the editor holds the name Hormiga gave it
        CHECK(maiz::prose_changes(page.st).empty());
        // the new paragraph sits between p3 and p4 by its key alone
        const auto paras = pg::paras_of(s, "minutes");
        CHECK(paras.size() == 5 && paras[3]->name == "para-1" && paras[4]->name == "p4");
    }

    // ── a chip taken away: its edge goes, because nothing else names it ───
    {
        auto& st = page.st;
        st.anchor = {1, 7};
        st.caret = {1, 8}; // the chip after "Chair: "
        maiz::prose_erase_selection(st);
        CHECK(page.commit());
        CHECK(page.reads_back());
        CHECK(!mentions(project(core), "minutes").count("ana"));
    }

    // ── a paragraph merged away, then brought back by undo across the commit ─
    {
        auto& st = page.st;
        const std::size_t before = pg::paras_of(project(core), "minutes").size();
        st.caret = st.anchor = {2, 0};
        maiz::prose_backspace(st); // li -> p
        maiz::prose_backspace(st); // merged into p2: p3 goes
        CHECK(page.commit());
        CHECK(page.reads_back());
        CHECK(!project(core).find("p3") && pg::paras_of(project(core), "minutes").size() == before - 1);
        maiz::prose_undo(st);
        maiz::prose_undo(st);
        CHECK(page.commit()); // p3 is made again, under its own name, in its place
        CHECK(page.reads_back());
        CHECK(project(core).find("p3") != nullptr);
    }

    // ── a to-do that is a task's chip ticks the task ──────────────────────
    {
        CHECK(run(core, pg::assign("minutes", "p4", "call-city", "Call the city")));
        page.open();
        const std::size_t at = 4;
        CHECK(page.st.blocks[at].id == "p4" && !page.st.blocks[at].checked);
        maiz::prose_toggle_check(page.st, at);
        CHECK(page.commit());
        const maiz::Scene s = project(core);
        CHECK(hormiga::tasks::is_done(*s.find("call-city")));
        CHECK(hormiga::field_value(*s.find("p4"), "checked").empty()); // the task is the truth, not the field
        CHECK(page.reads_back());
    }

    // ── found by a review swarm (2026-12-18), each pinned ─────────────────
    {
        // a chip to a DONE task typed into an open to-do does not reopen it
        CHECK(run(core, {"rune new task paid", "tag paid +type:task +task +status:done", "set paid title \"Pay the hall\""}));
        CHECK(run(core, pg::para_new("p9", "minutes", "todo", pg::key_between(pg::order_of(*project(core).find("p4")), ""),
                                     {pg::text_span("then ")})));
        page.open();
        auto& st = page.st;
        const std::size_t at = st.blocks.size() - 1;
        CHECK(st.blocks[at].id == "p9" && !st.blocks[at].checked);
        st.caret = st.anchor = {at, st.blocks[at].cells.size()};
        maiz::prose_insert_atom(st, {pg::kChipAtom, "paid"});
        CHECK(page.commit());
        CHECK(hormiga::tasks::is_done(*project(core).find("paid"))); // still done
        CHECK(page.reads_back() && page.st.blocks[at].checked);       // and the page follows the task

        // a paragraph an undo brings back whose name was taken meanwhile (by
        // a contact) is made again under a fresh name, with its text and its
        // chip's edge, and the editor's block follows the new name (refusing
        // it lost the text once the page followed the store: swarm, 2026-12-18)
        CHECK(run(core, {"rune new contact zed"}));
        page.open();
        const std::size_t last = page.st.blocks.size() - 1;
        page.st.caret = page.st.anchor = {last, page.st.blocks[last].cells.size()};
        maiz::prose_split(page.st);
        maiz::prose_insert_text(page.st, "ask ");
        maiz::prose_insert_atom(page.st, {pg::kChipAtom, "zed"});
        CHECK(page.commit());
        const std::string made = page.st.blocks.back().id;
        CHECK(!made.empty() && project(core).find(made));
        maiz::prose_backspace(page.st); // the chip, the text, then the block itself
        while (page.st.blocks.size() > last + 1) maiz::prose_backspace(page.st);
        CHECK(page.commit() && !project(core).find(made));
        CHECK(run(core, {"rune new contact " + made})); // its name taken
        while (maiz::prose_undo(page.st)) {
            if (page.st.blocks.size() > last + 1 && page.st.blocks.back().cells.size() >= 5) break;
        }
        const std::size_t before = page.renamed.size();
        CHECK(page.commit());
        CHECK(page.renamed.size() == before + 1 && page.renamed.back().first == made);
        const std::string fresh = page.renamed.back().second;
        // the scene held in a name: a pointer into project()'s temporary dangled,
        // which Windows read intact and Linux and macOS did not (CI, 2026-12-19)
        const maiz::Scene held = project(core);
        const maiz::SceneNode* again = held.find(fresh);
        CHECK(again && pg::is_para(*again) && pg::doc_of(*again) == "minutes");
        CHECK(page.st.blocks.back().id == fresh);       // the editor follows it
        CHECK(mentions(project(core), "minutes").count("zed")); // the chip's edge is there
        CHECK(page.reads_back());
        CHECK(page.commit());                           // and a second commit does not make it again
        CHECK(page.renamed.size() == before + 1);
    }

    // ── a new document from a template, and what [[ offers ─────────────────
    {
        int n = 0;
        const maiz::Scene s0 = project(core);
        const auto c = pg::new_document(s0, "board-dec", "Board, December", *pg::find_template("meeting-notes"),
                                        [&] { return "start-" + std::to_string(++n); });
        CHECK(run(core, c));
        const maiz::Scene s = project(core);
        const auto paras = pg::paras_of(s, "board-dec");
        CHECK(paras.size() == pg::find_template("meeting-notes")->starts.size());
        CHECK(paras.size() == 8 && pg::style_of(*paras[0]) == "h2" && pg::style_of(*paras[7]) == "todo");
        CHECK(pg::title_of(*s.find("board-dec")) == "Board, December");
        CHECK(pg::new_document(s, "x", "X", *pg::find_template("website"), [] { return std::string("y"); }).empty());
        // it opens in the editor and reads back
        Page fresh{core, "board-dec"};
        fresh.open();
        CHECK(fresh.st.blocks.size() == 8 && fresh.reads_back());

        const pg::PickIndex ix = pg::index_picks(s);
        auto names = [&](std::string_view q, const std::string& self = {}) {
            std::vector<std::string> out;
            for (const auto* p : pg::picks(ix, s, q, self)) out.push_back(p->name);
            return out;
        };
        CHECK(names("ana") == std::vector<std::string>{"ana"});
        CHECK(names("RUIZ") == std::vector<std::string>{"ana"});   // any word, any case
        CHECK(names("dec").size() == 2);                         // "December" and "Board, December"
        CHECK(names("dec")[0] == "minutes");                     // a title's start comes first
        CHECK(names("dec", "minutes") == std::vector<std::string>{"board-dec"}); // never the open document
        CHECK(names("count").empty());                           // paragraphs are not offered
        CHECK(names("").empty());
        // many titles with a word in common: the answer is bounded, starts first
        {
            std::vector<std::string> c;
            for (int i = 0; i < 300; ++i)
                c.push_back("rune new contact c" + std::to_string(i)),
                    c.push_back("set c" + std::to_string(i) + " display_name \"Zoe Garden" + std::to_string(i) + "\"");
            c.push_back("rune new contact gardener");
            c.push_back("set gardener display_name \"Garden Keeper\"");
            CHECK(run(core, c));
            const maiz::Scene big = project(core);
            const pg::PickIndex bix = pg::index_picks(big);
            const auto got = pg::picks(bix, big, "g", {}, 8);
            CHECK(got.size() == 8 && got[0]->name == "gardener"); // the title that starts with it, first
        }
    }

    // ── a seeded random walk: edits, commits, and the read-back each time ──
    {
        std::mt19937 rng(20261210);
        auto pick = [&](int n) { return (int)(rng() % (unsigned)n); };
        auto& st = page.st;
        static const char* words[] = {"a", "word ", " ", "caf\xc3\xa9 ", "two\nlines", "x"};
        static const char* styles[] = {"p", "h1", "h2", "li", "ol", "todo", "quote", "code"};
        static const uint8_t marks[] = {maiz::kProseBold, maiz::kProseItalic, maiz::kProseStrike, maiz::kProseCode};
        static const char* refs[] = {"ana", "bea", "call-city"};
        int commits = 0;
        for (int i = 0; i < 600; ++i) {
            auto rand_pos = [&] {
                maiz::ProsePos p;
                p.block = (std::size_t)pick((int)st.blocks.size());
                p.at = (std::size_t)pick((int)st.blocks[p.block].cells.size() + 1);
                return p;
            };
            st.caret = rand_pos();
            st.anchor = pick(4) == 0 ? rand_pos() : st.caret;
            switch (pick(11)) {
            case 0: case 1: maiz::prose_insert_text(st, words[pick(6)]); break;
            case 2: maiz::prose_insert_atom(st, {pg::kChipAtom, refs[pick(3)]}); break;
            case 3: maiz::prose_backspace(st, pick(2)); break;
            case 4: maiz::prose_delete(st, pick(2)); break;
            case 5: maiz::prose_split(st); break;
            case 6: maiz::prose_toggle_mark(st, marks[pick(4)]); break;
            case 7: maiz::prose_set_style(st, styles[pick(8)]); break;
            case 8: maiz::prose_indent(st, pick(2) ? 1 : -1); break;
            case 9: maiz::prose_undo(st); break;
            case 10: maiz::prose_redo(st); break;
            }
            if (pick(5) == 0) {
                ++commits;
                if (!page.commit() || !page.reads_back()) {
                    std::printf("FAIL the random walk broke at step %d (commit %d)\n", i, commits);
                    ++failures;
                    break;
                }
            }
        }
        CHECK(commits > 50);
        CHECK(page.renamed.size() == 1); // only the pinned case above: the walk takes no name
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("pagina_prose_smoke: ok\n");
    return 0;
}
