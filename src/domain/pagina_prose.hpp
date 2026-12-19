/* domain/pagina_prose.hpp — a Pagina document in Void Maiz's prose editor, and
 * the editor's commit as Pagina's commands (2026-12-10,
 * okf/concepts/sections/pagina.md, "The surfaces"; Q173).
 *
 * The editor (voidmaiz/prose.hpp) edits blocks that a host loads and takes back.
 * Here a block IS a `para` rune: its id is the rune's name, its style, indent
 * and box are the rune's fields, and its inlines are the rune's `runs`:
 *
 *   {"t": "words", "m": [...]}   text with marks          (marks b, i, s, code)
 *   {"ref": r, "as": "name"}     atom kind "chip", value r
 *   {"ref": r, "as": h}          atom kind "chip", value "r|h"
 *   {"url": ...}                 atom kind "url", value the span's JSON
 *
 * A commit comes back as maiz::ProseChange (set, make between, remove) and
 * leaves here as dispatcher commands, so typing a page is as logged and
 * replayable as any edit (ground rule 3):
 *
 *   Set     the fields that changed: runs, style, indent; a box ticked on a
 *           to-do that is a task's chip ticks the TASK (the task is the truth)
 *   New     `rune new para`, with an order key between the paragraph before it
 *           (held or placed in this commit) and the next one the scene holds:
 *           keys are given walking the page top to bottom, so several in one
 *           gap, or a new one beside one coming back, keep the page's order
 *   Set of a name the scene no longer holds (an undo across a commit brought a
 *           removed paragraph back): made again under its own name, or under
 *           a fresh one when that name has since been taken (`renamed`, so the
 *           editor's block follows it; refusing it lost the text once the page
 *           followed the store: review swarm, 2026-12-18)
 *   Remove  `rm`: a paragraph deleted while writing is an edit to the document,
 *           not a thing put in the trash (the document goes to the trash whole)
 *
 * and then the `mentions` edges from the document, by difference over the
 * WHOLE document (pagina::link_commands): what no paragraph names any more is
 * unlinked, what one names and is not linked is linked, nothing else is touched.
 *
 * Pure: a scene in, commands out. Tested in tests/pagina_prose_smoke.cpp against
 * a real Void Core: load, edit in the editor's model, commit, apply, load again. */
#pragma once

#include "domain/naming.hpp"
#include "domain/page_templates.hpp"
#include "domain/pagina.hpp"
#include "domain/tasks.hpp"

#include "json.hpp"
#include "voidmaiz/prose.hpp"
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace hormiga::pagina {

inline constexpr const char* kChipAtom = "chip";
inline constexpr const char* kUrlAtom = "url";

/* The marks a paragraph keeps (the edit form's four; there is no underline). */
inline constexpr uint8_t kProseMarks = maiz::kProseBold | maiz::kProseItalic | maiz::kProseStrike | maiz::kProseCode;

// ── SPANS <-> INLINES ──────────────────────────────────────────────────────

inline maiz::ProseInline inline_of(const Span& s) {
    maiz::ProseInline in;
    if (s.kind == Span::Chip) {
        in.kind = kChipAtom;
        in.value = s.as.empty() || s.as == "name" ? s.ref : s.ref + "|" + s.as;
    } else if (s.kind == Span::Url) {
        in.kind = kUrlAtom;
        nlohmann::json o = {{"url", s.url}};
        if (!s.text.empty()) o["title"] = s.text;
        if (!s.seen.empty()) o["seen"] = s.seen;
        in.value = o.dump();
    } else {
        in.text = s.text;
        in.marks = s.marks;
    }
    return in;
}

/* A chip atom's value as its rune and hint. */
inline std::pair<std::string, std::string> chip_value(const std::string& v) {
    const std::size_t bar = v.find('|');
    if (bar == std::string::npos) return {v, "name"};
    return {v.substr(0, bar), v.substr(bar + 1)};
}

inline Span span_of(const maiz::ProseInline& in) {
    if (in.kind == kChipAtom) {
        auto [ref, as] = chip_value(in.value);
        return chip(std::move(ref), std::move(as));
    }
    if (in.kind == kUrlAtom) {
        const nlohmann::json o = nlohmann::json::parse(in.value, nullptr, false);
        auto str = [&](const char* k) {
            return o.is_object() && o.contains(k) && o[k].is_string() ? o[k].get<std::string>() : std::string();
        };
        return url_span(str("url"), str("title"), str("seen"));
    }
    if (!in.kind.empty()) return text_span(in.value); // an atom this host never makes: keep its words
    std::vector<std::string> marks;
    for (const auto& m : in.marks)
        if (m == "b" || m == "i" || m == "s" || m == "code") marks.push_back(m);
    return text_span(in.text, std::move(marks));
}

inline Runs runs_of_block(const maiz::ProseBlock& b) {
    Runs r;
    for (const auto& in : b.inlines) r.push_back(span_of(in));
    return normalize(std::move(r));
}

// ── A DOCUMENT AS BLOCKS ───────────────────────────────────────────────────

inline maiz::ProseBlock block_of(const maiz::Scene& s, const maiz::SceneNode& p) {
    maiz::ProseBlock b;
    b.id = p.name;
    b.style = style_of(p);
    b.indent = indent_of(p);
    b.checked = ticked(s, p);
    for (const Span& sp : runs_of(p)) b.inlines.push_back(inline_of(sp));
    return b;
}

/* The document's paragraphs, in reading order, as the editor loads them. */
inline std::vector<maiz::ProseBlock> blocks_of(const maiz::Scene& s, const std::vector<const maiz::SceneNode*>& paras) {
    std::vector<maiz::ProseBlock> out;
    out.reserve(paras.size());
    for (const maiz::SceneNode* p : paras) out.push_back(block_of(s, *p));
    return out;
}

// ── A COMMIT AS COMMANDS ───────────────────────────────────────────────────

/* The task a to-do's words point at (its first task chip), or nullptr. */
inline const maiz::SceneNode* task_in(const maiz::Scene& s, const Runs& runs) {
    for (const Span& sp : runs)
        if (sp.kind == Span::Chip)
            if (const maiz::SceneNode* n = s.find(sp.ref); n && tasks::is_task(*n)) return n;
    return nullptr;
}

struct Commit {
    std::vector<std::string> commands;                   // one batch
    std::vector<std::pair<unsigned, std::string>> named; // the editor's key -> the paragraph made for it
    std::vector<std::pair<std::string, std::string>> renamed; // a block's id was taken: made again as this
};

/* `paras` is the document's paragraphs as the scene holds them (in order);
 * `after` is the editor's save(); `mint` gives a fresh paragraph name each call
 * (the app's mint_name("para")); `now` is "YYYY-MM-DD HH:MM" for a task ticked
 * from its to-do. */
inline Commit commit(const maiz::Scene& s, const std::string& doc, const std::vector<const maiz::SceneNode*>& paras,
                     const std::vector<maiz::ProseChange>& changes, const std::vector<maiz::ProseBlock>& after,
                     const std::function<std::string()>& mint, const std::string& now = {}) {
    Commit out;
    std::map<std::string, const maiz::SceneNode*> mine; // this document's paragraphs by name
    for (const maiz::SceneNode* p : paras) mine[p->name] = p;
    std::set<std::string> removed;
    for (const auto& c : changes)
        if (c.what == maiz::ProseChange::Remove) removed.insert(c.id);
    auto held = [&](const maiz::ProseBlock& b) { return !b.id.empty() && mine.count(b.id) && !removed.count(b.id); };

    // every block to be placed gets its key here, top to bottom: after the block
    // before it (held, or placed a moment ago), before the next block held
    std::vector<std::string> key(after.size());
    {
        std::vector<std::string> next_held(after.size() + 1);
        for (std::size_t i = after.size(); i-- > 0;)
            next_held[i] = held(after[i]) ? order_of(*mine[after[i].id]) : next_held[i + 1];
        std::string lo;
        for (std::size_t i = 0; i < after.size(); ++i) {
            key[i] = held(after[i]) ? order_of(*mine[after[i].id]) : key_between(lo, next_held[i + 1]);
            lo = key[i];
        }
    }
    auto place = [&](const maiz::ProseChange& c, const std::string& name, const maiz::ProseBlock& b) {
        for (auto& cmd : para_new(name, doc, b.style, key[c.index], runs_of_block(b), b.indent))
            out.commands.push_back(std::move(cmd));
        // a to-do that is a task's chip is ticked by its task, never by a field
        // that would be ignored; a placed block never ticks a task itself
        if (b.style == "todo" && b.checked && !task_in(s, runs_of_block(b)))
            out.commands.push_back("setjson " + name + " checked true");
    };

    for (const auto& c : changes) {
        if (c.what == maiz::ProseChange::Remove || c.index >= after.size()) continue;
        const maiz::ProseBlock& b = after[c.index];
        if (c.what == maiz::ProseChange::New) {
            const std::string name = mint();
            out.named.push_back({c.key, name});
            place(c, name, b);
            continue;
        }
        // Set: a paragraph of this document, or one an undo brought back
        const auto it = mine.find(c.id);
        if (it == mine.end() || removed.count(c.id)) {
            if (s.find(c.id)) { // the name is something else's now: a fresh one
                const std::string name = mint();
                out.renamed.push_back({c.id, name});
                place(c, name, b);
                continue;
            }
            place(c, c.id, b);
            continue;
        }
        const maiz::SceneNode& p = *it->second;
        const Runs now_runs = runs_of_block(b);
        if (dump_runs(now_runs) != dump_runs(runs_of(p))) out.commands.push_back(set_runs(p.name, now_runs));
        if (b.style != style_of(p))
            out.commands.push_back("set " + p.name + " style " + (valid_style(b.style) ? b.style : std::string("p")));
        if (b.indent != indent_of(p)) out.commands.push_back("setjson " + p.name + " indent " + std::to_string(b.indent));
        // the box, only when the person changed it (a chip to a done task
        // typed into an open to-do must not reopen the task: review swarm,
        // 2026-12-18): a task's chip ticks the task; any other to-do keeps its
        // own field
        if (b.style == "todo" && b.checked != ticked(s, p)) {
            const maiz::SceneNode* t = task_in(s, now_runs);
            if (t) {
                if (b.checked != tasks::is_done(*t))
                    for (auto& cmd : tasks::done_batch(*t, b.checked, now)) out.commands.push_back(std::move(cmd));
            } else if (b.checked != checked(p)) {
                out.commands.push_back("setjson " + p.name + " checked " + (b.checked ? "true" : "false"));
            }
        }
    }
    for (const auto& c : changes)
        if (c.what == maiz::ProseChange::Remove && mine.count(c.id)) out.commands.push_back("rm " + c.id);

    // the document's references, by difference over the whole document
    std::set<std::string> was = refs_of(paras), now_refs;
    for (const auto& b : after)
        for (const auto& r : refs_in(runs_of_block(b))) now_refs.insert(r);
    for (auto& cmd : link_commands(s, doc, was, now_refs, {})) out.commands.push_back(std::move(cmd));
    return out;
}

/* After the core took `c`: the editor's blocks carry the names they were
 * written under (a made block its new name, a block whose name was taken its
 * fresh one, in the undo history too, so an undo does not make it a third
 * time), and what it holds becomes the base the next commit compares with. */
inline void committed(maiz::ProseEditorState& st, const Commit& c) {
    if (!c.renamed.empty()) {
        const std::map<std::string, std::string> to(c.renamed.begin(), c.renamed.end());
        auto follow = [&](std::vector<maiz::ProseEditBlock>& blocks) {
            for (maiz::ProseEditBlock& b : blocks)
                if (const auto it = to.find(b.id); it != to.end()) b.id = it->second;
        };
        follow(st.blocks);
        for (auto* stack : {&st.undo_stack, &st.redo_stack})
            for (auto& snap : *stack) follow(snap.blocks);
    }
    maiz::prose_committed(st, c.named);
}

// ── A NEW DOCUMENT, FROM A TEMPLATE ────────────────────────────────────────

/* The templates a document is made from here, in order: every one but the
 * Builder's kinds (the desktop's rail and the phone offer the same list). */
inline std::vector<const Template*> document_templates() {
    std::vector<const Template*> out;
    for (const Template& t : templates())
        if (!t.builder_kind) out.push_back(&t);
    return out;
}

/* The batch that makes `name`: the document rune, then the template's starting
 * paragraphs in order (`mint` names each). A Builder kind (website,
 * newsletter) makes nothing here: the Builder makes those (Q176). */
inline std::vector<std::string> new_document(const maiz::Scene& s, const std::string& name, const std::string& title,
                                             const Template& t, const std::function<std::string()>& mint) {
    if (t.builder_kind) return {};
    std::vector<std::string> c = {"rune new " + std::string(kDoc) + " " + name, "tag " + name + " +type:" + kDoc,
                                  set_field(name, "title", title), set_field(name, "template", t.key)};
    const auto keys = keys_between("", "", t.starts.size());
    for (std::size_t i = 0; i < t.starts.size(); ++i) {
        const Runs runs = t.starts[i].text && *t.starts[i].text ? from_edit(t.starts[i].text, s) : Runs{};
        for (auto& cmd : para_new(mint(), name, t.starts[i].style, keys[i], runs)) c.push_back(std::move(cmd));
    }
    return c;
}

// ── WHAT `[[` OFFERS ───────────────────────────────────────────────────────

/* Every rune that can be referenced, by every word of its title: built once per
 * model change, then a query is a binary search, never a pass over the
 * database (the infinite-dataset premise). Paragraphs, documents' own
 * paragraphs and the trash's receipts are not offered; documents are. */
struct PickIndex {
    std::vector<std::pair<std::string, std::string>> titles; // (slug of the whole title, rune name), sorted
    std::vector<std::pair<std::string, std::string>> words;  // (slug from its 2nd, 3rd... word on, rune name), sorted
};
inline PickIndex index_picks(const maiz::Scene& s) {
    PickIndex ix;
    for (const auto& n : s.nodes) {
        if (n.glyph == kPara || n.glyph == "trashed") continue;
        const std::string t = title_of(n);
        const std::string sl = naming::slug(t, 96);
        if (sl.empty()) continue;
        ix.titles.push_back({sl, n.name});
        for (std::size_t dash = sl.find('-'); dash != std::string::npos; dash = sl.find('-', dash + 1))
            ix.words.push_back({sl.substr(dash + 1), n.name}); // the title from each later word on
    }
    std::sort(ix.titles.begin(), ix.titles.end());
    std::sort(ix.words.begin(), ix.words.end());
    return ix;
}
/* The runes whose title has a word starting with the query (a title's start
 * first), each once, at most `limit`, never `self`. */
inline std::vector<const maiz::SceneNode*> picks(const PickIndex& ix, const maiz::Scene& s, std::string_view query,
                                                 const std::string& self = {}, std::size_t limit = 8) {
    std::vector<const maiz::SceneNode*> out;
    const std::string q = naming::slug(query, 96);
    if (q.empty()) return out;
    std::set<std::string> seen;
    // each range is read only until `limit` are found, so a one-letter query
    // costs a binary search and a handful of steps, not the database (review
    // swarm, 2026-12-18: a single range read to its end did)
    auto take = [&](const std::vector<std::pair<std::string, std::string>>& v) {
        for (auto it = std::lower_bound(v.begin(), v.end(), std::make_pair(q, std::string()));
             it != v.end() && out.size() < limit && it->first.compare(0, q.size(), q) == 0; ++it) {
            if (it->second == self || !seen.insert(it->second).second) continue;
            if (const maiz::SceneNode* n = s.find(it->second)) out.push_back(n);
        }
    };
    take(ix.titles); // a title's start first
    take(ix.words);
    return out;
}

} // namespace hormiga::pagina
