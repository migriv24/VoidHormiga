/* domain/pagina.hpp — what a Pagina document IS, with no window (2026-12-08,
 * okf/concepts/sections/pagina.md).
 *
 * A document is a `pagina` rune in the data mantle (Q167's lean), and its
 * content is `para` runes beside it, one per paragraph, each naming its
 * document in `doc` and its place in `order`. A paragraph's words are `runs`:
 * a JSON array of spans, each one of three things, and never HTML or Markdown:
 *
 *   {"t": "words", "m": ["b","i"]}          text, with its marks
 *   {"ref": "maria-lopez", "as": "name"}    a CHIP: a pointer to a rune and a
 *                                           presentation hint, never its name
 *   {"url": "https://…", "title": "…", "seen": "2026-12-08"}
 *                                           an external reference
 *
 * A chip is ALSO an edge, `link <pagina> <rune> --relation mentions`, from the
 * DOCUMENT (so "what does this document reference" is one wires_at), kept by
 * DIFFERENCE with the text as notes keep theirs (domain/notes.hpp): what a
 * paragraph stopped naming is unlinked only if no other paragraph of the same
 * document still names it, and nothing the text never named is touched.
 *
 * THE EDIT FORM. Until the prose editor (Q173) exists, a paragraph is edited as
 * a line of text in which a chip is written `[[Title]]` (or `[[name|Title]]`
 * when the title alone is ambiguous, notes::link_text), an external reference
 * `[[https://…|title]]`, and the marks `**b**`, `*i*`, `~~s~~` and `` `code` ``.
 * It is a VIEW of the runs, converted back on commit, never stored; `\` escapes
 * a marker. It round-trips: from_edit(to_edit(r)) == r for any runs made of
 * those four marks, which the tests check. It is also exactly what a note's
 * markdown already is, which is what makes converting a note lossless.
 *
 * THE ORDER. `order` is a fractional key (key_between): inserting between two
 * paragraphs never renumbers a third, so two people inserting at once both get
 * a place, and a tie is broken by the rune's name. Void Core rune order is not
 * meaningful, and a prev/next chain rewritten by two people breaks.
 *
 * Pure: strings and a scene in, strings and commands out. */
#pragma once

#include "domain/naming.hpp"
#include "domain/notes.hpp"       // resolve, link_text, TitleIndex, kMentions
#include "domain/scene_value.hpp" // field_value
#include "domain/tasks.hpp"       // json_cmd_arg, the task's tags

#include "json.hpp"
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace hormiga::pagina {

inline constexpr const char* kDoc = "pagina";
inline constexpr const char* kPara = "para";
inline constexpr const char* kMentions = notes::kMentions;
// the meeting's people and event are EDGES from the document (Q172's lean):
// queryable both ways, and never a tag that would outlive the meeting
inline constexpr const char* kChair = "chair";
inline constexpr const char* kAttendee = "attendee";
inline constexpr const char* kNoteTaker = "note_taker";
inline constexpr const char* kDocuments = "documents"; // document -> the event it records
inline constexpr const char* kAssignee = "assignee";   // task -> the contact it is for
inline constexpr const char* kAssignedIn = "assigned_in"; // document -> a task assigned in it

// ── STYLES ─────────────────────────────────────────────────────────────────

inline constexpr const char* kStyles[] = {"p", "h1", "h2", "h3", "li", "ol", "todo", "quote", "code"};
inline bool valid_style(std::string_view s) {
    for (const char* k : kStyles)
        if (s == k) return true;
    return false;
}
inline const char* style_label(std::string_view s) {
    if (s == "h1") return "Title";
    if (s == "h2") return "Heading";
    if (s == "h3") return "Subheading";
    if (s == "li") return "Bullet";
    if (s == "ol") return "Numbered";
    if (s == "todo") return "To-do";
    if (s == "quote") return "Quote";
    if (s == "code") return "Code";
    return "Text";
}

// ── SPANS ──────────────────────────────────────────────────────────────────

struct Span {
    enum Kind { Text, Chip, Url } kind = Text;
    std::string text;               // Text: the words. Url: its cached title
    std::vector<std::string> marks; // Text only, sorted and unique
    std::string ref, as;            // Chip: the rune's name, the presentation hint
    std::string url, seen;          // Url: the address, the day its title was read
    bool operator==(const Span& o) const {
        return kind == o.kind && text == o.text && marks == o.marks && ref == o.ref && as == o.as && url == o.url &&
               seen == o.seen;
    }
};
using Runs = std::vector<Span>;

inline Span text_span(std::string t, std::vector<std::string> marks = {}) {
    Span s;
    s.text = std::move(t);
    s.marks = std::move(marks);
    return s;
}
inline Span chip(std::string ref, std::string as = "name") {
    Span s;
    s.kind = Span::Chip;
    s.ref = std::move(ref);
    s.as = as.empty() ? "name" : std::move(as);
    return s;
}
inline Span url_span(std::string url, std::string title = {}, std::string seen = {}) {
    Span s;
    s.kind = Span::Url;
    s.url = std::move(url);
    s.text = std::move(title);
    s.seen = std::move(seen);
    return s;
}

/* Adjacent text with the same marks becomes one span; empty text goes; marks
 * are sorted and unique. Every writer normalizes, so equal content is equal
 * JSON, and an edit that changed nothing writes nothing. */
inline Runs normalize(Runs in) {
    Runs out;
    for (Span& s : in) {
        if (s.kind == Span::Text) {
            std::sort(s.marks.begin(), s.marks.end());
            s.marks.erase(std::unique(s.marks.begin(), s.marks.end()), s.marks.end());
            if (s.text.empty()) continue;
            if (!out.empty() && out.back().kind == Span::Text && out.back().marks == s.marks) {
                out.back().text += s.text;
                continue;
            }
        }
        out.push_back(std::move(s));
    }
    return out;
}

inline std::string dump_runs(const Runs& runs) {
    nlohmann::json a = nlohmann::json::array();
    for (const Span& s : normalize(runs)) {
        nlohmann::json o = nlohmann::json::object();
        if (s.kind == Span::Chip) {
            o["ref"] = s.ref;
            o["as"] = s.as.empty() ? "name" : s.as;
        } else if (s.kind == Span::Url) {
            o["url"] = s.url;
            if (!s.text.empty()) o["title"] = s.text;
            if (!s.seen.empty()) o["seen"] = s.seen;
        } else {
            o["t"] = s.text;
            if (!s.marks.empty()) o["m"] = s.marks;
        }
        a.push_back(std::move(o));
    }
    return a.dump();
}

/* Never throws: what cannot be read is kept as one plain span of its text, so a
 * malformed field shows what is stored rather than nothing. */
inline Runs parse_runs(std::string_view json) {
    Runs out;
    if (json.empty()) return out;
    nlohmann::json a = nlohmann::json::parse(json.begin(), json.end(), nullptr, false);
    if (a.is_discarded() || !a.is_array()) {
        out.push_back(text_span(std::string(json)));
        return out;
    }
    for (const auto& o : a) {
        if (!o.is_object()) continue;
        auto str = [&](const char* k) {
            const auto it = o.find(k);
            return it != o.end() && it->is_string() ? it->get<std::string>() : std::string();
        };
        if (o.contains("ref")) out.push_back(chip(str("ref"), str("as")));
        else if (o.contains("url")) out.push_back(url_span(str("url"), str("title"), str("seen")));
        else {
            std::vector<std::string> marks;
            if (const auto m = o.find("m"); m != o.end() && m->is_array())
                for (const auto& x : *m)
                    if (x.is_string()) marks.push_back(x.get<std::string>());
            out.push_back(text_span(str("t"), std::move(marks)));
        }
    }
    return normalize(std::move(out));
}

/* A paragraph's runs, as stored (a JSON array; a string holding one is read too). */
inline Runs runs_of(const maiz::SceneNode& p) {
    for (const auto& f : p.fields)
        if (f.key == "runs") return parse_runs(f.is_string ? field_value(p, "runs") : f.value_json);
    return {};
}

inline std::set<std::string> refs_in(const Runs& runs) {
    std::set<std::string> out;
    for (const Span& s : runs)
        if (s.kind == Span::Chip && !s.ref.empty()) out.insert(s.ref);
    return out;
}

/* What a rune reads as: its title field's value, else its name. */
inline std::string title_of(const maiz::SceneNode& n) {
    const std::string f = naming::title_field(n.glyph);
    std::string t = f.empty() ? std::string() : field_value(n, f);
    if (t.empty() && n.glyph == kDoc) t = field_value(n, "title");
    return t.empty() ? n.name : t;
}

/* The paragraph as plain words, each chip as its target's title (or its name
 * when the target is gone). For search, a list's preview, and the `plain`
 * modality. */
inline std::string plain(const Runs& runs, const maiz::Scene* s = nullptr) {
    std::string out;
    for (const Span& sp : runs) {
        if (sp.kind == Span::Text) out += sp.text;
        else if (sp.kind == Span::Url) out += sp.text.empty() ? sp.url : sp.text;
        else {
            const maiz::SceneNode* n = s ? s->find(sp.ref) : nullptr;
            out += n ? title_of(*n) : sp.ref;
        }
    }
    return out;
}

// ── THE EDIT FORM ──────────────────────────────────────────────────────────

namespace detail {
struct Tok {
    enum Kind { Words, Mark, Link } kind = Words;
    std::string raw;   // as typed (Words: already unescaped)
    std::string mark;  // Mark: b i s code
    std::string inner; // Link: what is between [[ and ]]
};
inline std::string marker_for(const std::string& m) {
    if (m == "b") return "**";
    if (m == "i") return "*";
    if (m == "s") return "~~";
    if (m == "code") return "`";
    return {};
}
inline std::vector<Tok> tokenize(std::string_view t) {
    std::vector<Tok> out;
    auto words = [&](std::string_view w) {
        if (!out.empty() && out.back().kind == Tok::Words) out.back().raw += w;
        else out.push_back({Tok::Words, std::string(w), {}, {}});
    };
    for (std::size_t i = 0; i < t.size();) {
        const char c = t[i];
        if (c == '\\' && i + 1 < t.size()) {
            const char e = t[i + 1];
            if (e == '\\' || e == '*' || e == '`' || e == '~' || e == '[') {
                words(t.substr(i + 1, 1));
                i += 2;
                continue;
            }
        }
        if (c == '[' && i + 1 < t.size() && t[i + 1] == '[') {
            const std::size_t close = t.find("]]", i + 2);
            if (close != std::string_view::npos) {
                const std::string_view inner = t.substr(i + 2, close - i - 2);
                if (inner.find('\n') == std::string_view::npos && inner.find("[[") == std::string_view::npos &&
                    !notes::trim(inner).empty()) {
                    out.push_back({Tok::Link, std::string(t.substr(i, close + 2 - i)), {}, std::string(inner)});
                    i = close + 2;
                    continue;
                }
            }
        }
        if (c == '*') {
            const bool two = i + 1 < t.size() && t[i + 1] == '*';
            out.push_back({Tok::Mark, two ? "**" : "*", two ? "b" : "i", {}});
            i += two ? 2 : 1;
            continue;
        }
        if (c == '~' && i + 1 < t.size() && t[i + 1] == '~') {
            out.push_back({Tok::Mark, "~~", "s", {}});
            i += 2;
            continue;
        }
        if (c == '`') {
            out.push_back({Tok::Mark, "`", "code", {}});
            ++i;
            continue;
        }
        words(t.substr(i, 1));
        ++i;
    }
    return out;
}
/* A `[` is escaped when another `[` follows it, or when it ends the span (a
 * chip may follow). Outside code every `*`, `` ` ``, `~` and `\` is escaped,
 * so no marker a span ends with can fuse with the next one's. */
inline std::string escape(std::string_view s, bool in_code) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        const bool bracket = c == '[' && (i + 1 == s.size() || s[i + 1] == '[');
        if (in_code) {
            if (c == '`' || c == '\\' || bracket) out += '\\';
        } else if (c == '\\' || c == '*' || c == '`' || c == '~' || bracket) {
            out += '\\';
        }
        out += c;
    }
    return out;
}
inline bool is_url(std::string_view s) { return s.rfind("https://", 0) == 0 || s.rfind("http://", 0) == 0; }
/* Can this sit between `[[` and `]]` and read back as itself? */
inline bool fits(std::string_view s) {
    return !s.empty() && s.find("[[") == std::string_view::npos && s.find("]]") == std::string_view::npos &&
           s.find('\n') == std::string_view::npos && s.back() != ']' && notes::trim(s) == s;
}
} // namespace detail

/* The runs as a person edits them (see THE EDIT FORM above). A text span's
 * marks other than b/i/s/code have no edit form yet; nothing makes them yet. */
/* MARKS ARE WRITTEN WHERE THEY CHANGE, never closed and reopened at a span's
 * edge: closing `*` and opening `*` at one place would read back as `**`. So
 * at each boundary a mark toggles at most once, and any run of asterisks there
 * reads one way (1 = i, 2 = b, 3 = b and i). Code is innermost: inside it
 * markers are literal, so it closes before any other mark changes and reopens
 * after. A chip carries no marks and leaves them as they are around it. A
 * chip's title that would not survive the brackets is written by name. */
inline std::string to_edit(const Runs& runs, const maiz::Scene& s, const notes::TitleIndex* titles = nullptr) {
    static const char* kOuter[] = {"b", "i", "s"};
    std::string out;
    std::set<std::string> on; // b i s open now (code tracked apart)
    bool code = false;
    auto want = [](const Span& sp, const char* m) {
        return std::find(sp.marks.begin(), sp.marks.end(), m) != sp.marks.end();
    };
    auto shift = [&](const std::set<std::string>& to, bool to_code) {
        bool outer_changes = false;
        for (const char* m : kOuter) outer_changes |= on.count(m) != to.count(m);
        if (code && (!to_code || outer_changes)) {
            out += '`';
            code = false;
        }
        for (const char* m : kOuter)
            if (on.count(m) && !to.count(m)) out += detail::marker_for(m);
        for (const char* m : kOuter)
            if (!on.count(m) && to.count(m)) out += detail::marker_for(m);
        on = to;
        if (to_code && !code) {
            out += '`';
            code = true;
        }
    };
    for (const Span& sp : normalize(runs)) {
        if (sp.kind == Span::Text) {
            std::set<std::string> to;
            for (const char* m : kOuter)
                if (want(sp, m)) to.insert(m);
            shift(to, want(sp, "code"));
            out += detail::escape(sp.text, code);
            continue;
        }
        if (code) shift(on, false); // a chip never sits inside code
        if (sp.kind == Span::Chip) {
            const maiz::SceneNode* n = s.find(sp.ref);
            std::string t = n ? notes::link_text(n->name, title_of(*n), titles) : "[[" + sp.ref + "]]";
            if (n) { // written by title only if that text finds this rune again
                const std::string inner = t.substr(2, t.size() - 4);
                const std::string target = notes::trim(std::string_view(inner).substr(0, inner.find('|')));
                const maiz::SceneNode* back = detail::fits(inner) ? notes::resolve(s, target, titles) : nullptr;
                if (!back || back->name != n->name) t = "[[" + n->name + "]]";
            }
            out += t;
        } else { // a title that cannot sit in the brackets is kept from `prev` (from_edit)
            out += "[[" + sp.url + (sp.text.empty() || !detail::fits(sp.text) ? std::string() : "|" + sp.text) + "]]";
        }
    }
    shift({}, false);
    return out;
}

/* The edit form read back into runs. `prev` is what the paragraph held before:
 * a chip keeps its presentation hint, and a chip whose target is gone (trashed,
 * renamed away) stays a chip to the same name rather than turning into text.
 * A `[[…]]` that names nothing is kept as words, as notes keep it. */
inline Runs from_edit(std::string_view text, const maiz::Scene& s, const notes::TitleIndex* titles = nullptr,
                      const Runs& prev = {}, const std::string& self = {}) {
    using detail::Tok;
    const std::vector<Tok> toks = detail::tokenize(text);
    Runs out;
    std::vector<std::string> on; // marks open now
    auto marks_now = [&] { return on; };
    auto hint_for = [&](const std::string& ref) {
        for (const Span& p : prev)
            if (p.kind == Span::Chip && p.ref == ref) return p.as;
        return std::string("name");
    };
    auto prev_url = [&](const std::string& url) -> const Span* {
        for (const Span& p : prev)
            if (p.kind == Span::Url && p.url == url) return &p;
        return nullptr;
    };
    auto had_ref = [&](const std::string& ref) {
        for (const Span& p : prev)
            if (p.kind == Span::Chip && p.ref == ref) return true;
        return false;
    };
    auto open = [&](const std::string& m) { return std::find(on.begin(), on.end(), m) != on.end(); };
    for (std::size_t i = 0; i < toks.size(); ++i) {
        const Tok& t = toks[i];
        if (open("code") && !(t.kind == Tok::Mark && t.mark == "code")) {
            out.push_back(text_span(t.raw, marks_now())); // literal inside code
            continue;
        }
        if (t.kind == Tok::Words) {
            out.push_back(text_span(t.raw, marks_now()));
        } else if (t.kind == Tok::Mark) {
            if (open(t.mark)) {
                on.erase(std::find(on.begin(), on.end(), t.mark));
                continue;
            }
            // an opener counts only if a closer follows; else it is a literal
            bool closes = false;
            for (std::size_t k = i + 1; k < toks.size() && !closes; ++k)
                closes = toks[k].kind == Tok::Mark && toks[k].mark == t.mark;
            if (closes) on.push_back(t.mark);
            else out.push_back(text_span(t.raw, marks_now()));
        } else {
            const std::size_t bar = t.inner.find('|');
            const std::string target = notes::trim(std::string_view(t.inner).substr(0, bar));
            const std::string shown =
                bar == std::string::npos ? std::string() : notes::trim(std::string_view(t.inner).substr(bar + 1));
            if (detail::is_url(target)) {
                const Span* p = prev_url(target);
                // no title written: the one it had (it may not fit the brackets)
                out.push_back(url_span(target, bar == std::string::npos && p ? p->text : shown, p ? p->seen : ""));
                continue;
            }
            const maiz::SceneNode* n = notes::resolve(s, target, titles);
            if (n && n->name != self) out.push_back(chip(n->name, hint_for(n->name)));
            else if (!n && had_ref(target)) out.push_back(chip(target, hint_for(target)));
            else out.push_back(text_span(t.raw, marks_now()));
        }
    }
    return normalize(std::move(out));
}

// ── ORDER KEYS ─────────────────────────────────────────────────────────────

namespace detail {
inline constexpr std::string_view kDigits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
inline int digit(char c) {
    const std::size_t p = kDigits.find(c);
    return p == std::string_view::npos ? 0 : (int)p;
}
/* A key strictly between a and b, read as base-62 fractions (b == "" is 1).
 * Neither ends in '0', and neither does the result (D. Greenspan's
 * fractional indexing, without the integer part). */
inline std::string midpoint(std::string_view a, std::string_view b) {
    if (!b.empty()) {
        std::size_t n = 0;
        while (n < b.size() && (n < a.size() ? a[n] : '0') == b[n]) ++n;
        if (n > 0) return std::string(b.substr(0, n)) + midpoint(a.size() > n ? a.substr(n) : "", b.substr(n));
    }
    const int da = a.empty() ? 0 : digit(a[0]);
    const int db = b.empty() ? (int)kDigits.size() : digit(b[0]);
    if (db - da > 1) return std::string(1, kDigits[(da + db) / 2]);
    if (b.size() > 1) return std::string(b.substr(0, 1));
    return std::string(1, kDigits[da]) + midpoint(a.empty() ? "" : a.substr(1), "");
}
} // namespace detail

/* A key that sorts after `a` and before `b`; "" for either means the open end.
 * When a >= b (two people's keys crossed), after `a` wins: nothing is lost,
 * and the tie-break by name still gives one order on every device. */
inline std::string key_between(const std::string& a, const std::string& b) {
    std::string lo = a;
    while (!lo.empty() && lo.back() == '0') lo.pop_back(); // a key never ends in 0
    if (!b.empty() && !(lo < b)) return key_between(lo, "");
    return detail::midpoint(lo, b);
}
/* `n` keys in order after `a` and before `b`, evenly enough for a template. */
inline std::vector<std::string> keys_between(const std::string& a, const std::string& b, std::size_t n) {
    std::vector<std::string> out;
    std::string lo = a;
    for (std::size_t i = 0; i < n; ++i) {
        lo = key_between(lo, b);
        out.push_back(lo);
    }
    return out;
}

// ── A DOCUMENT'S PARAGRAPHS ────────────────────────────────────────────────

inline bool is_doc(const maiz::SceneNode& n) { return n.glyph == kDoc; }
inline bool is_para(const maiz::SceneNode& n) { return n.glyph == kPara; }
inline std::string doc_of(const maiz::SceneNode& p) { return field_value(p, "doc"); }
inline std::string order_of(const maiz::SceneNode& p) { return field_value(p, "order"); }
inline std::string style_of(const maiz::SceneNode& p) {
    std::string s = field_value(p, "style");
    return valid_style(s) ? s : "p";
}
inline int indent_of(const maiz::SceneNode& p) {
    const std::string v = field_value(p, "indent");
    return v.empty() ? 0 : std::max(0, std::min(6, std::atoi(v.c_str())));
}
inline bool checked(const maiz::SceneNode& p) {
    const std::string v = field_value(p, "checked");
    return v == "true" || v == "1";
}
/* A to-do that is a task's chip is ticked by its task (status:done), never by
 * its own field: the task is the truth, and a task ticked on a phone's calendar
 * is ticked in the minutes. */
inline const maiz::SceneNode* task_of(const maiz::Scene& s, const maiz::SceneNode& p) {
    if (style_of(p) != "todo") return nullptr;
    for (const Span& sp : runs_of(p))
        if (sp.kind == Span::Chip)
            if (const maiz::SceneNode* t = s.find(sp.ref); t && tasks::is_task(*t)) return t;
    return nullptr;
}
inline bool ticked(const maiz::Scene& s, const maiz::SceneNode& p) {
    if (const maiz::SceneNode* t = task_of(s, p)) return tasks::is_done(*t);
    return checked(p);
}

/* In reading order: by order key, a tie by name, the same on every device. */
inline void sort_paras(std::vector<const maiz::SceneNode*>& ps) {
    std::stable_sort(ps.begin(), ps.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
        const std::string oa = order_of(*a), ob = order_of(*b);
        return oa != ob ? oa < ob : a->name < b->name;
    });
}

/* A document's paragraphs, in order, found by one pass over the scene. The app
 * keeps an index of these per change (app/pagina_app.cpp); this is for tests
 * and one-off tools. */
inline std::vector<const maiz::SceneNode*> paras_of(const maiz::Scene& s, const std::string& doc) {
    std::vector<const maiz::SceneNode*> out;
    for (const auto& n : s.nodes)
        if (is_para(n) && doc_of(n) == doc) out.push_back(&n);
    sort_paras(out);
    return out;
}

/* Every rune the document's paragraphs name, but `skip`'s. */
inline std::set<std::string> refs_of(const std::vector<const maiz::SceneNode*>& paras, const std::string& skip = {}) {
    std::set<std::string> out;
    for (const maiz::SceneNode* p : paras)
        if (p->name != skip)
            for (const auto& r : refs_in(runs_of(*p))) out.insert(r);
    return out;
}

// ── COMMANDS ───────────────────────────────────────────────────────────────

inline std::string set_runs(const std::string& para, const Runs& runs) {
    return "setjson " + para + " runs " + tasks::json_cmd_arg(dump_runs(runs));
}
inline std::string set_field(const std::string& rune, const std::string& field, const std::string& value) {
    return "setjson " + rune + " " + field + " " + tasks::json_cmd_arg(tasks::json_text(value));
}

/* The `mentions` edges from the document, brought in step when one paragraph
 * changes from naming `was` to naming `now`, while the document's OTHER
 * paragraphs name `others`. By difference: only what this paragraph stopped
 * naming, and no other paragraph names, is unlinked; only what is named and
 * not yet linked is linked. */
inline std::vector<std::string> link_commands(const maiz::Scene& s, const std::string& doc,
                                              const std::set<std::string>& was, const std::set<std::string>& now,
                                              const std::set<std::string>& others) {
    std::set<std::string> have;
    for (const std::size_t wi : s.wires_at(doc)) {
        const maiz::SceneWire& w = s.wires[wi];
        if (w.from == doc && w.relation == kMentions) have.insert(w.to);
    }
    std::vector<std::string> out;
    for (const std::string& t : was)
        if (!now.count(t) && !others.count(t) && have.count(t))
            out.push_back("unlink " + doc + " " + t + " --relation " + kMentions);
    for (const std::string& t : now)
        if (t != doc && !have.count(t) && s.find(t)) out.push_back("link " + doc + " " + t + " --relation " + kMentions);
    return out;
}

/* A new paragraph: one rune, tagged as its kind, in its document, at its place. */
inline std::vector<std::string> para_new(const std::string& name, const std::string& doc, const std::string& style,
                                         const std::string& order, const Runs& runs, int indent = 0,
                                         const std::string& tab = {}) {
    std::vector<std::string> c = {"rune new " + std::string(kPara) + " " + name, "tag " + name + " +type:para",
                                  "set " + name + " doc " + doc, "set " + name + " order " + order,
                                  "set " + name + " style " + (valid_style(style) ? style : std::string("p"))};
    if (indent > 0) c.push_back("setjson " + name + " indent " + std::to_string(indent));
    if (!tab.empty()) c.push_back(set_field(name, "tab", tab));
    if (!runs.empty()) c.push_back(set_runs(name, runs));
    return c;
}

/* ── ASSIGNING A TO-DO (meeting notes; Q172's lean) ──────────────────────────
 * A to-do paragraph becomes an ordinary private task: made in the same batch,
 * linked `assigned_in` from the document and `assignee` to its contact (when
 * one is named), and the paragraph's runs become a chip to the task, so the
 * minutes read the task's live title and ticking either ticks both. */
inline std::vector<std::string> assign(const std::string& doc, const std::string& para, const std::string& task,
                                       const std::string& title, const std::string& contact = {}) {
    std::vector<std::string> c = {"rune new " + std::string(tasks::kGlyph) + " " + task,
                                  "tag " + task + " +type:" + tasks::kGlyph + " +" + tasks::kTaskTag,
                                  "set " + task + " title " + tasks::quoted(title),
                                  "link " + doc + " " + task + " --relation " + kAssignedIn};
    if (!contact.empty()) c.push_back("link " + task + " " + contact + " --relation " + kAssignee);
    c.push_back(set_runs(para, {chip(task, "name")}));
    c.push_back("set " + para + " style todo");
    return c;
}

// ── A NOTE, READ AS PARAGRAPHS (Q169's lean: convert on first edit) ────────

struct Draft {
    std::string style = "p";
    std::string text; // the edit form: a note's markdown already is one
    int indent = 0;
    bool checked = false;
};

/* A note's markdown as paragraph drafts: `#`..`###` headings, `- [ ]` to-dos,
 * `-`/`*`/`+` bullets, `1.` numbers, `>` quotes, ``` fences as one code
 * paragraph, and a blank line between paragraphs (lines in one paragraph join
 * with a space, as markdown reads them). */
inline std::vector<Draft> drafts_from_markdown(std::string_view md) {
    std::vector<Draft> out;
    bool in_fence = false, open_p = false;
    std::size_t at = 0;
    while (at <= md.size()) {
        std::size_t end = md.find('\n', at);
        if (end == std::string_view::npos) end = md.size();
        std::string_view l = md.substr(at, end - at);
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        const bool last = end == md.size();
        at = end + 1;
        std::size_t k = 0;
        int indent = 0;
        while (k < l.size() && (l[k] == ' ' || l[k] == '\t')) indent += l[k++] == '\t' ? 4 : 1;
        const std::string_view body = l.substr(k);
        if (body.rfind("```", 0) == 0) {
            if (in_fence) in_fence = false;
            else {
                in_fence = true;
                out.push_back({"code", "", 0, false});
            }
            open_p = false;
        } else if (in_fence) {
            if (!out.back().text.empty()) out.back().text += '\n';
            out.back().text += std::string(l);
        } else if (notes::trim(body).empty()) {
            open_p = false;
        } else {
            Draft d;
            d.indent = indent / 2;
            std::string_view rest = body;
            auto starts = [&](std::string_view p) {
                if (rest.rfind(p, 0) != 0) return false;
                rest.remove_prefix(p.size());
                return true;
            };
            if (starts("### ")) d.style = "h3";
            else if (starts("## ")) d.style = "h2";
            else if (starts("# ")) d.style = "h1";
            else if (starts("- [ ] ") || starts("* [ ] ") || starts("+ [ ] ")) d.style = "todo";
            else if (starts("- [x] ") || starts("- [X] ") || starts("* [x] ") || starts("* [X] ")) {
                d.style = "todo";
                d.checked = true;
            } else if (rest == "- [ ]" || rest == "- [x]" || rest == "- [X]") {
                d.style = "todo";
                d.checked = rest != "- [ ]";
                rest = {};
            } else if (starts("- ") || starts("* ") || starts("+ ")) d.style = "li";
            else if (starts("> ")) d.style = "quote";
            else {
                std::size_t n = 0;
                while (n < rest.size() && rest[n] >= '0' && rest[n] <= '9') ++n;
                if (n > 0 && n + 1 < rest.size() && rest[n] == '.' && rest[n + 1] == ' ') {
                    d.style = "ol";
                    rest.remove_prefix(n + 2);
                }
            }
            d.text = notes::trim(rest);
            if (d.style == "p" && open_p && !out.empty() && out.back().style == "p") {
                out.back().text += " " + d.text; // one paragraph over several lines
            } else {
                out.push_back(std::move(d));
            }
            open_p = out.back().style == "p";
        }
        if (last) break;
    }
    return out;
}

} // namespace hormiga::pagina
