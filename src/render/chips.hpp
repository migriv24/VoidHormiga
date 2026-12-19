/* render/chips.hpp — a Pagina paragraph's chips, per modality, through ONE gate
 * (2026-12-08, okf/concepts/sections/pagina.md, "Presentations, per modality";
 * the first milestone's item 3).
 *
 * A chip (domain/pagina.hpp) is a pointer and a hint, never a copied name. What
 * it READS AS depends on where it is read:
 *
 *   interactive   Pagina and the phone: live, anything this device can see
 *   web           a published page, resolved at each render
 *   email         a newsletter: the same, with inline styles and no classes
 *   print         the print snapshot (Q175's lean: HTML a browser prints)
 *   plain         words only: a copy to the clipboard, a .txt
 *
 * WHO READS IT is a second axis, the AUDIENCE (the author, 2026-12-08: *"prints
 * aren't necessarily public, they could be private as well, like on a personal
 * printer"*):
 *
 *   public    a page anyone can open, a newsletter's list: `web` and `email`
 *             ALWAYS, and `print` or `plain` when the person chose it
 *   private   this person, or people they hand it to: `interactive` always,
 *             and `print` or `plain` when chosen. Every name is shown.
 *
 * `Options::audience` is the choice; `audience_of` is the answer, and it never
 * lets `web` or `email` be private. The default is public: an export that
 * forgets to ask is the safe one.
 *
 * AND WHAT IT NAMES is a third: a TAG FILTER (`Options::filter`, the block
 * grammar, `date:` included), so a person selects the chips they want named
 * (*"only `board`"*, *"not `volunteer`"*). For a private audience the filter
 * alone decides. For a public one it can only NARROW the gate below, never
 * widen it: the query is not trusted, as a directory's is not
 * (render/published.hpp). Void Core reads ANY expression leniently and never
 * rejects one (`(board` reads as `board`, and a lone `!` matches everything;
 * measured 2026-12-08), so a half-typed filter can name more than meant. That
 * is why it may only narrow: at worst a PRIVATE export the person chose names
 * more of what they could already see, never a public one.
 *
 * THE GATE IS `resolve`, AND IT IS THE ONLY ONE. For a public audience a chip
 * names its target only when the target may be published:
 *
 *   - never what kinds::withheld holds back (a note, a task, a trash receipt, a
 *     database's own kind without `clearance:public`), nor a Pagina document or
 *     paragraph (they are private writing until published as a website);
 *   - an event, as every public output treats one: published unless the
 *     Allomone `web-hide` rule (`Options::hidden`) hides it;
 *   - ANYTHING ELSE only with `clearance:public`: a contact, an organization, a
 *     map shape, a layer. This is the directory's rule (render/published.hpp),
 *     and its default is the safe one: nothing leaves unless it says so.
 *
 * A chip the gate holds back reads as a neutral word for its kind (*someone*,
 * *a task*), or as nothing (`Withheld::Nothing`). It carries NO trace of the
 * rune: not its title, not its name (a slug like `maria-lopez` IS the name),
 * not a class or an attribute that spells either. THE SHAPE IS THE
 * ENFORCEMENT, as in published.hpp: the renderers below see only a `Resolved`,
 * which carries a label, a line under it and a date, and a public `Resolved`
 * is built from the fields that may leave: the title, `kinds::directory_line`
 * (never notes, email or phone), and a date. A field that is not on the type
 * cannot be printed by a future renderer that forgets.
 *
 * WHERE PRESENTATIONS ATTACH. Void Core keeps `presentations.<modality>` on a
 * glyph's descriptor and interprets nothing (pagina.md §2). Hormiga declares
 * none yet; `resolve` is where `presentations.<modality>.chip` will be read
 * when a kind declares one. Today a chip's look comes from its hint alone.
 *
 * Pure and view-free (tools/check_layering.py): a scene and runs in, a string
 * out. Tested in tests/chips_smoke.cpp, whose central case is that no withheld
 * target's title or name appears in any public output, whatever the filter. */
#pragma once

#include "domain/date_query.hpp" // the filter: the block grammar, date: included
#include "domain/kinds.hpp"      // withheld: the one public-output check
#include "domain/pagina.hpp" // Span, Runs, title_of
#include "domain/scene_value.hpp"
#include "domain/trash.hpp" // the receipt a trashed chip resolves to

#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

namespace hormiga::chips {

enum class Modality { Interactive, Web, Email, Print, Plain };

inline const char* modality_key(Modality m) {
    switch (m) {
    case Modality::Interactive: return "interactive";
    case Modality::Web: return "web";
    case Modality::Email: return "email";
    case Modality::Print: return "print";
    case Modality::Plain: return "plain";
    }
    return "plain";
}
enum class Audience { Public, Private };
enum class Withheld { Noun, Nothing };

struct Options {
    Modality modality = Modality::Web;
    /* Who will read it; honoured for `print` and `plain` only (audience_of). */
    Audience audience = Audience::Public;
    /* A tag expression over chip targets: only what it matches is named. ""
     * names everything the audience allows. It only ever narrows, and only an
     * OUTPUT: the interactive screen is the person's own page and is never
     * filtered (chips_smoke says so; a review swarm read the line before this
     * one as a bug, 2026-12-18). */
    std::string filter;
    Withheld withheld = Withheld::Noun;
    std::string lang = "en"; // an event's title_<lang>, when it has one
    /* The Allomone `web-hide` predicate, by rune name (published.hpp's). */
    std::function<bool(const std::string&)> hidden;
    /* Where a shown chip links on a published page (an event's page, a
     * directory's anchor); "" for no link. Only ever asked about a rune the
     * gate showed. Never used by `print` or `plain`. */
    std::function<std::string(const maiz::SceneNode&)> href;
    /* An ISO date as a person reads it (the site passes human_date); the ISO
     * date as it is when absent. */
    std::function<std::string(const std::string&)> date;
    /* The trash's receipts by the name they were trashed under (`receipts`);
     * a trashed chip is looked up here, never by a scan per chip. */
    const std::unordered_map<std::string, const maiz::SceneNode*>* receipts = nullptr;
    /* Counts the chips held back (withheld, filtered out, removed), so an
     * export can say so before it is sent, as a directory reports its own. */
    int* held = nullptr;
};

/* One pass over the scene, once per render: a receipt by the rune it was. */
inline std::unordered_map<std::string, const maiz::SceneNode*> receipts(const maiz::Scene& s) {
    std::unordered_map<std::string, const maiz::SceneNode*> out;
    for (const auto& n : s.nodes)
        if (n.glyph == trash::kGlyph)
            if (std::string r = field_value(n, "rune"); !r.empty()) out.emplace(std::move(r), &n);
    return out;
}

// ── THE GATE ───────────────────────────────────────────────────────────────

/* `web` and `email` are public whatever was asked; `interactive` is private. */
inline Audience audience_of(const Options& o) {
    if (o.modality == Modality::Web || o.modality == Modality::Email) return Audience::Public;
    if (o.modality == Modality::Interactive) return Audience::Private;
    return o.audience;
}

/* Does the filter admit this rune? The block grammar, date: included. Should
 * Core ever reject an expression (the ABI's -1, today only for a malformed tag
 * bag), it admits nothing, where a block's query_matches admits all. */
inline bool admits(std::string_view expr, const maiz::Scene& s, const maiz::SceneNode& n) {
    if (expr.empty()) return true;
    try {
        return maiz::Core::tag_match(expr, mentions_date(expr) ? query_bag(s, n, today_days()) : maiz::filter_bag(n));
    } catch (const std::invalid_argument&) {
        return false;
    }
}

/* May this rune be NAMED to the public? */
inline bool publishable(const maiz::SceneNode& n, const Options& o) {
    if (kinds::withheld(n)) return false;
    if (n.glyph == pagina::kDoc || n.glyph == pagina::kPara) return false;
    if (o.hidden && o.hidden(n.name)) return false;
    if (n.glyph == "event") return true;
    return has_tag(n, "clearance:public");
}

/* The word a withheld chip reads as: its kind at most, never which one. A
 * database's own kind is `something`, because what a database calls its kinds
 * (a clinic's `patient`) can say more than the word should. A visitor reads
 * it, so it is in the page's language (English, or Spanish for "es"). */
inline const char* neutral_noun(const std::string& glyph, std::string_view lang = "en") {
    const bool es = lang == "es";
    if (glyph == "contact") return es ? "alguien" : "someone";
    if (glyph == "organization") return es ? "una organizaci\xc3\xb3n" : "an organization";
    if (glyph == "event") return es ? "un evento" : "an event";
    if (glyph == "task") return es ? "una tarea" : "a task";
    if (glyph == "note") return es ? "una nota" : "a note";
    if (glyph == pagina::kDoc || glyph == pagina::kPara) return es ? "un documento" : "a document";
    return es ? "algo" : "something";
}

struct Resolved {
    enum State {
        Live,     // the rune exists and may be shown here
        Withheld, // this audience may not name it, or the filter left it out
        Trashed,  // it is in the trash (private only): `receipt` restores it
        Gone,     // nothing by that name, and no receipt
    } state = Gone;
    std::string label;   // what the chip reads as
    std::string line;    // under or after it: a role, an abbreviation (`full`, `card`)
    std::string date;    // a date, as the modality prints it (`date`, `card`)
    std::string iso;     // the same date, as stored (for <time datetime>)
    std::string glyph;   // Live only: the kind, for a class
    std::string href;    // Live, web and email only
    std::string ref;     // interactive only: the rune to open
    std::string receipt; // Trashed, interactive only: the receipt to restore
};

namespace detail {
inline std::string title_in(const maiz::SceneNode& n, const std::string& lang) {
    if (n.glyph == "event" && !lang.empty() && lang != "en")
        if (std::string t = field_value(n, ("title_" + lang).c_str()); !t.empty()) return t;
    return pagina::title_of(n);
}
inline std::string date_of(const maiz::SceneNode& n) {
    if (n.glyph == "event" || n.glyph == "task" || n.glyph == "note") return field_value(n, "date");
    if (kinds::is_own(n)) return kinds::grid_date(n);
    return {};
}
} // namespace detail

/* The chip as this audience may read it. The one place a chip's target is read. */
inline Resolved resolve(const pagina::Span& sp, const maiz::Scene& s, const Options& o) {
    Resolved r;
    const bool pub = audience_of(o) == Audience::Public;
    const bool live = o.modality == Modality::Interactive; // the editor: open, restore
    auto withhold = [&](const std::string& glyph) {
        if (o.held) ++*o.held;
        r.state = Resolved::Withheld;
        r.label = o.withheld == Withheld::Nothing ? "" : neutral_noun(glyph, o.lang);
        return r;
    };
    const maiz::SceneNode* n = sp.ref.empty() ? nullptr : s.find(sp.ref);
    if (!n) {
        const maiz::SceneNode* rc = nullptr;
        if (o.receipts) {
            if (const auto it = o.receipts->find(sp.ref); it != o.receipts->end()) rc = it->second;
        }
        // a removed thing is never named to the public (a receipt is withheld by
        // kind), nor past a filter, which has no tags of it left to read
        if (pub || (!live && !o.filter.empty())) return withhold(rc ? field_value(*rc, "was") : std::string());
        if (rc) {
            r.state = Resolved::Trashed;
            std::string t = field_value(*rc, "title");
            r.label = (t.empty() ? sp.ref : t) + ", in the trash";
            if (live) r.receipt = rc->name, r.ref = sp.ref;
            return r;
        }
        r.state = Resolved::Gone;
        r.label = "a reference to something removed";
        if (live) r.ref = sp.ref;
        return r;
    }
    if (pub && !publishable(*n, o)) return withhold(n->glyph);
    if (!live && !admits(o.filter, s, *n)) return withhold(n->glyph);
    r.state = Resolved::Live;
    r.glyph = n->glyph;
    r.label = detail::title_in(*n, o.lang);
    if (sp.as == "full" || sp.as == "card") r.line = kinds::directory_line(*n); // never notes, email or phone
    if (sp.as == "date" || sp.as == "card") {
        r.iso = detail::date_of(*n);
        r.date = r.iso.empty() ? "" : (o.date ? o.date(r.iso) : r.iso);
        if (r.line == r.iso) r.line.clear(); // a dated kind's line can be its date: said once
    }
    if (live) r.ref = n->name;
    if ((o.modality == Modality::Web || o.modality == Modality::Email) && o.href) r.href = o.href(*n);
    return r;
}

// ── RENDERING ──────────────────────────────────────────────────────────────

inline std::string escape(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (const char c : s) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += c;
        }
    }
    return out;
}
/* Only http(s) becomes a link; anything else (javascript:, data:) is words. */
inline bool linkable(std::string_view url) {
    return url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0;
}
/* A glyph is a rune-name-shaped word, but a class is built only from known
 * kinds or `own`, so no database's kind name reaches the markup either. */
inline std::string kind_class(const std::string& glyph) {
    static const char* known[] = {"contact", "organization", "event", "mapshape", "layer",
                                  "image",   "task",         "note",  "pagina"};
    for (const char* k : known)
        if (glyph == k) return k;
    return "own";
}

/* One chip, in this modality. */
inline std::string render_chip(const pagina::Span& sp, const maiz::Scene& s, const Options& o) {
    const Resolved r = resolve(sp, s, o);
    const Modality m = o.modality;
    if (r.state == Resolved::Withheld && r.label.empty()) return {};
    if (m == Modality::Plain || m == Modality::Interactive) {
        std::string extra = r.line;
        if (!r.date.empty()) extra += (extra.empty() ? "" : ", ") + r.date;
        return extra.empty() ? r.label : r.label + " (" + extra + ")";
    }
    if (r.state != Resolved::Live) { // withheld: the word and nothing else
        if (m == Modality::Email) return escape(r.label);
        return "<span class=\"chip chip-withheld\">" + escape(r.label) + "</span>";
    }
    const bool card = sp.as == "card";
    std::string inner;
    if (m == Modality::Email) {
        inner = "<strong>" + escape(r.label) + "</strong>";
        if (!r.line.empty()) inner += " <span style=\"color:#666\">" + escape(r.line) + "</span>";
        if (!r.date.empty()) inner += " <span style=\"color:#666\">" + escape(r.date) + "</span>";
        if (!r.href.empty() && linkable(r.href)) return "<a href=\"" + escape(r.href) + "\">" + inner + "</a>";
        return inner;
    }
    inner = card ? "<strong class=\"chip-label\">" + escape(r.label) + "</strong>" : escape(r.label);
    if (!r.line.empty()) inner += " <span class=\"chip-line\">" + escape(r.line) + "</span>";
    if (!r.date.empty()) inner += " <time datetime=\"" + escape(r.iso) + "\">" + escape(r.date) + "</time>";
    const std::string cls = std::string("chip chip-") + kind_class(r.glyph) + (card ? " chip-card" : "");
    if (m == Modality::Web && !r.href.empty() && linkable(r.href))
        return "<a class=\"" + cls + "\" href=\"" + escape(r.href) + "\">" + inner + "</a>";
    return "<span class=\"" + cls + "\">" + inner + "</span>";
}

/* A paragraph's runs, in this modality: marks as elements (plain: as nothing),
 * external references as links (only http and https), chips through the gate. */
inline std::string render_runs(const pagina::Runs& runs, const maiz::Scene& s, const Options& o) {
    std::string out;
    const bool text = o.modality == Modality::Plain || o.modality == Modality::Interactive;
    for (const pagina::Span& sp : runs) {
        if (sp.kind == pagina::Span::Chip) {
            out += render_chip(sp, s, o);
        } else if (sp.kind == pagina::Span::Url) {
            const std::string shown = sp.text.empty() ? sp.url : sp.text;
            if (text) out += sp.text.empty() ? sp.url : sp.text + " (" + sp.url + ")";
            else if (o.modality == Modality::Print || !linkable(sp.url)) out += escape(shown);
            else out += "<a href=\"" + escape(sp.url) + "\">" + escape(shown) + "</a>";
        } else if (text) {
            out += sp.text;
        } else {
            static const std::pair<const char*, const char*> tags[] = {
                {"code", "code"}, {"b", "strong"}, {"i", "em"}, {"u", "u"}, {"s", "s"}};
            std::string open, close;
            for (const auto& [mark, tag] : tags)
                if (std::find(sp.marks.begin(), sp.marks.end(), mark) != sp.marks.end()) {
                    open += std::string("<") + tag + ">";
                    close = std::string("</") + tag + ">" + close;
                }
            out += open + escape(sp.text) + close;
        }
    }
    return out;
}

} // namespace hormiga::chips
