/* domain/site_build.hpp — a website, built and read as commands
 * (2026-12-22; okf/concepts/website/builder-for-everyone.md).
 *
 * The author: Hormiga Pagina "should be able to act as a true website builder
 * now, with all the features of a website builder (plus the things for
 * hormiga). both for a user and an agent." The Builder had all of it but two
 * doors: an agent could not apply a template (the recipe sent it to read
 * `site_templates.hpp` and replay it by hand), and nothing marked a website
 * AS a website, so the Antfarm filed every template-built site as a
 * newsletter. This header is what Pagina's website screen and the CLI's
 * `site` verbs both call, so the two never build a site two ways.
 *
 * Pure: a scene in, commands or a report out. Nothing here dispatches.
 *
 * A website is a document mantle (ui/documents.cpp) holding:
 *   - one `document` rune, `kind` website (what the Antfarm's Documents
 *     chamber reads to decide what it is);
 *   - `page` runes: slug, title_en/_es, order, in_nav, meta_desc;
 *   - blocks, each naming its page by slug (`page`, empty = the home page,
 *     which is the first by order) and its place by `row`, `col`, `span`. */
#pragma once

#include "domain/naming.hpp"      // slug
#include "domain/scene_value.hpp" // field_value
#include "domain/templates.hpp"   // builtin_templates

#include "voidmaiz/embed.hpp" // maiz::arg, Void Core's own quoter
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace hormiga::site {

/* ── the templates a website can start from ─────────────────────────────── */

struct Template {
    std::string id;   // what `site new --template` takes: the name, slugged
    DocTemplate t;
};

inline std::vector<Template> templates() {
    std::vector<Template> out;
    for (auto& t : builtin_templates())
        if (t.kind == "website") out.push_back({naming::slug(t.name), std::move(t)});
    return out;
}

/* By id, or by name in any case. */
inline const Template* find_template(const std::vector<Template>& all, const std::string& want) {
    std::string w = want;
    for (char& c : w) c = (char)std::tolower((unsigned char)c);
    for (const auto& t : all) {
        std::string n = t.t.name;
        for (char& c : n) c = (char)std::tolower((unsigned char)c);
        if (t.id == w || n == w) return &t;
    }
    return nullptr;
}

/* ── what a document is ────────────────────────────────────────────────── */

inline const maiz::SceneNode* document_rune(const maiz::Scene& doc) {
    for (const auto& n : doc.nodes)
        if (n.glyph == "document") return &n;
    return nullptr;
}

/* A website: its document rune says so, or (a document made before
 * 2026-12-22, which none said) it has pages. A newsletter has none. */
inline bool is_website(const maiz::Scene& doc) {
    if (const maiz::SceneNode* d = document_rune(doc); d && !field_value(*d, "kind").empty())
        return field_value(*d, "kind") == "website";
    for (const auto& n : doc.nodes)
        if (n.glyph == "page") return true;
    return false;
}

/* The commands that mark `doc` (the active mantle) a website: its document
 * rune made or corrected. None when it already says so. */
inline std::vector<std::string> mark_website(const maiz::Scene& doc, const std::string& title = {}) {
    std::vector<std::string> out;
    const maiz::SceneNode* d = document_rune(doc);
    std::string name = d ? d->name : "site-doc";
    if (!d) {
        while (doc.find(name)) name += "-1";
        out.push_back("rune new document " + name);
    }
    if (!d || field_value(*d, "kind") != "website") out.push_back("set " + name + " kind " + maiz::arg("website"));
    if (!title.empty() && (!d || field_value(*d, "title").empty()))
        out.push_back("set " + name + " title " + maiz::arg(title));
    return out;
}

/* A mantle name a person can type: letters, digits and '-'. */
inline std::string mantle_name(const std::string& title) {
    std::string m = naming::slug(title);
    return m.empty() ? std::string("website") : m;
}

/* The theme a template carries, as this DOCUMENT's own keys (`<doc>:theme.*`,
 * okf/concepts/website/themes.md), so two sites in one database can differ. */
inline std::vector<std::string> theme_commands(const std::string& mantle, const DocTemplate& t) {
    std::vector<std::string> out;
    auto set = [&](const std::string& k, const std::string& v) {
        if (!v.empty()) out.push_back("config set " + mantle + ":theme." + k + " " + maiz::arg(v));
    };
    set("accent", t.accent);
    set("bg", t.bg);
    set("ink", t.ink);
    if (t.preset >= 0) set("preset", std::to_string(t.preset));
    if (t.font >= 0) set("font", std::to_string(t.font));
    if (t.dark >= 0) set("dark", t.dark ? "1" : "0");
    for (const auto& [k, v] : t.theme_extra) set(k, v);
    return out;
}

/* A new website called `title`, in a new mantle `mantle`: marked a website,
 * then the template's pages and blocks and its theme, or (no template) a home
 * page with a hero and a footer. Ends back in `back` (the data mantle). One
 * batch for the caller to dispatch, so one undo takes it all back. */
inline std::vector<std::string> new_site(const std::string& mantle, const std::string& title, const DocTemplate* t,
                                         const std::string& back) {
    std::vector<std::string> out{"mantle new " + mantle, "rune new document site-doc",
                                 "set site-doc kind " + maiz::arg("website"),
                                 "set site-doc title " + maiz::arg(title)};
    if (t) {
        for (const auto& c : t->commands) out.push_back(c);
        for (auto& c : theme_commands(mantle, *t)) out.push_back(std::move(c));
        // the home page's hero names the site (render/site.cpp): the person's title, not the template's
        for (const auto& c : t->commands)
            if (c.rfind("rune new hero ", 0) == 0) {
                out.push_back("set " + c.substr(14) + " title_en " + maiz::arg(title));
                break;
            }
    } else {
        out.insert(out.end(), {"rune new page home", "set home slug " + maiz::arg("home"),
                               "set home title_en " + maiz::arg("Home"), "set home title_es " + maiz::arg("Inicio"),
                               "set home order " + maiz::arg("0"), "set home in_nav " + maiz::arg("1"),
                               "rune new hero hero-1", "set hero-1 title_en " + maiz::arg(title),
                               "set hero-1 row " + maiz::arg("0"), "rune new footer footer-1",
                               "set footer-1 text_en " + maiz::arg(title), "set footer-1 row " + maiz::arg("1")});
    }
    if (!back.empty()) out.push_back("use " + back);
    return out;
}

/* ── reading a site: its outline ───────────────────────────────────────── */

inline int int_field(const maiz::SceneNode& n, const char* key, int def) {
    const std::string v = field_value(n, key);
    if (v.empty()) return def;
    try {
        return std::stoi(v);
    } catch (...) {
        return def;
    }
}

struct Block {
    std::string name, glyph, label;
    int row = 0, col = 0, span = 0;
};

struct Page {
    std::string name, slug, title;
    int order = 0;
    bool in_nav = true, home = false;
    std::vector<Block> blocks; // by row, then column
};

struct Outline {
    std::string title;          // the document rune's, else the home hero's
    bool website = false;
    std::vector<Page> pages;    // by order; one unnamed page for a site without page runes
    std::vector<Block> nowhere; // blocks whose `page` names no page: never published
};

/* What a person would call a block: its first words. */
inline std::string block_label(const maiz::SceneNode& n) {
    for (const char* k : {"title_en", "heading_en", "label_en", "caption_en", "text_en", "title_es", "heading_es",
                          "query", "image", "icon"}) {
        std::string v = field_value(n, k);
        if (v.empty()) continue;
        if (const auto nl = v.find('\n'); nl != std::string::npos) v.resize(nl);
        if (v.size() > 60) v = v.substr(0, 57) + "...";
        return v;
    }
    return {};
}

inline bool is_block(const maiz::SceneNode& n) { return n.glyph != "page" && n.glyph != "document"; }

inline Outline outline(const maiz::Scene& doc) {
    Outline o;
    o.website = is_website(doc);
    if (const maiz::SceneNode* d = document_rune(doc)) o.title = field_value(*d, "title");
    for (const auto& n : doc.nodes)
        if (n.glyph == "page") {
            Page p;
            p.name = n.name;
            p.slug = field_value(n, "slug").empty() ? n.name : field_value(n, "slug");
            p.title = field_value(n, "title_en").empty() ? field_value(n, "title_es") : field_value(n, "title_en");
            p.order = int_field(n, "order", 0);
            p.in_nav = field_value(n, "in_nav") != "0";
            o.pages.push_back(std::move(p));
        }
    std::stable_sort(o.pages.begin(), o.pages.end(), [](const Page& a, const Page& b) { return a.order < b.order; });
    if (o.pages.empty()) o.pages.push_back(Page{"", "", "(one page)", 0, true, true, {}});
    o.pages.front().home = true;
    for (const auto& n : doc.nodes) {
        if (!is_block(n)) continue;
        Block b{n.name, n.glyph, block_label(n), int_field(n, "row", 0), int_field(n, "col", 0),
                int_field(n, "span", 0)};
        const std::string pg = field_value(n, "page");
        Page* at = nullptr;
        for (auto& p : o.pages)
            if ((pg.empty() && p.home) || (!pg.empty() && p.slug == pg)) at = &p;
        (at ? at->blocks : o.nowhere).push_back(std::move(b));
    }
    for (auto& p : o.pages)
        std::stable_sort(p.blocks.begin(), p.blocks.end(),
                         [](const Block& a, const Block& b) { return a.row != b.row ? a.row < b.row : a.col < b.col; });
    if (o.title.empty())
        for (const auto& b : o.pages.front().blocks)
            if (b.glyph == "hero") {
                o.title = b.label;
                break;
            }
    return o;
}

/* The page a slug names; nullptr for none. "" is the home page. */
inline const Page* find_page(const Outline& o, const std::string& slug) {
    for (const auto& p : o.pages)
        if ((slug.empty() && p.home) || p.slug == slug || p.name == slug) return &p;
    return nullptr;
}

/* ── changing a site ───────────────────────────────────────────────────── */

/* A name for a new rune of `glyph`, free in this document. */
inline std::string free_name(const maiz::Scene& doc, const std::string& glyph) {
    for (int i = 1;; ++i) {
        std::string n = glyph + "-" + std::to_string(i);
        for (char& c : n)
            if (c == '_') c = '-';
        if (!doc.find(n)) return n;
    }
}

/* A new page: its slug, titles and place in the menu (last, unless `order`). */
inline std::vector<std::string> add_page(const maiz::Scene& doc, const std::string& slug_in, const std::string& title_en,
                                         const std::string& title_es, int order = -1, bool in_nav = true) {
    const std::string slug = naming::slug(slug_in.empty() ? title_en : slug_in);
    if (slug.empty()) return {};
    for (const auto& n : doc.nodes)
        if (n.glyph == "page" && (n.name == slug || field_value(n, "slug") == slug)) return {};
    int last = -1;
    for (const auto& n : doc.nodes)
        if (n.glyph == "page") last = std::max(last, int_field(n, "order", 0));
    const std::string name = doc.find(slug) ? free_name(doc, "page") : slug;
    std::vector<std::string> out{"rune new page " + name, "set " + name + " slug " + maiz::arg(slug),
                                 "set " + name + " title_en " + maiz::arg(title_en.empty() ? slug : title_en),
                                 "set " + name + " order " + maiz::arg(std::to_string(order >= 0 ? order : last + 1)),
                                 "set " + name + " in_nav " + maiz::arg(in_nav ? "1" : "0")};
    if (!title_es.empty()) out.push_back("set " + name + " title_es " + maiz::arg(title_es));
    return out;
}

/* A new block on `page` (a slug; "" the home page): on a new row at the end
 * of the page unless `row` says which (then beside what is there), with
 * `fields` set. `name` "" mints one. Empty when the page does not exist. */
inline std::vector<std::string> add_block(const maiz::Scene& doc, const std::string& glyph, const std::string& page,
                                          int row, int span, const std::vector<std::pair<std::string, std::string>>& fields,
                                          std::string name = {}) {
    const Outline o = outline(doc);
    const Page* p = find_page(o, page);
    if (!p || glyph.empty()) return {};
    if (name.empty() || doc.find(name)) name = free_name(doc, glyph);
    int last_row = -1, col = 0;
    for (const auto& b : p->blocks) last_row = std::max(last_row, b.row);
    if (row < 0) row = last_row + 1;
    for (const auto& b : p->blocks)
        if (b.row == row) col = std::max(col, b.col + 1);
    std::vector<std::string> out{"rune new " + glyph + " " + name};
    if (!p->home) out.push_back("set " + name + " page " + maiz::arg(p->slug)); // empty = home
    out.push_back("set " + name + " row " + maiz::arg(std::to_string(row)));
    if (col > 0) out.push_back("set " + name + " col " + maiz::arg(std::to_string(col)));
    if (span > 0) out.push_back("set " + name + " span " + maiz::arg(std::to_string(span)));
    for (const auto& [k, v] : fields) out.push_back("set " + name + " " + k + " " + maiz::arg(v));
    return out;
}

/* Move a block's whole ROW one place up or down its page (the rows swap), or
 * the block alone to another page (at its end). Empty when there is nowhere
 * to go. */
inline std::vector<std::string> move_block(const maiz::Scene& doc, const std::string& block, const std::string& where) {
    const maiz::SceneNode* n = doc.find(block);
    if (!n || !is_block(*n)) return {};
    const Outline o = outline(doc);
    const std::string pg = field_value(*n, "page");
    const Page* p = find_page(o, pg);
    if (where == "up" || where == "down") {
        if (!p) return {};
        const int row = int_field(*n, "row", 0);
        std::set<int> rows;
        for (const auto& b : p->blocks) rows.insert(b.row);
        auto it = rows.find(row);
        if (it == rows.end()) return {};
        int other;
        if (where == "up") {
            if (it == rows.begin()) return {};
            other = *std::prev(it);
        } else {
            if (std::next(it) == rows.end()) return {};
            other = *std::next(it);
        }
        std::vector<std::string> out;
        for (const auto& b : p->blocks) {
            if (b.row == row) out.push_back("set " + b.name + " row " + maiz::arg(std::to_string(other)));
            if (b.row == other) out.push_back("set " + b.name + " row " + maiz::arg(std::to_string(row)));
        }
        return out;
    }
    const Page* to = find_page(o, where);
    if (!to || to == p) return {};
    int last_row = -1;
    for (const auto& b : to->blocks) last_row = std::max(last_row, b.row);
    return {"set " + block + " page " + maiz::arg(to->home ? std::string() : to->slug),
            "set " + block + " row " + maiz::arg(std::to_string(last_row + 1)), "set " + block + " col " + maiz::arg("0")};
}

/* ── checking a site: what the recipe's checklist asks, read off the model ── */

struct Finding {
    std::string level; // "warn": will look wrong or leak nothing but fail; "note": worth a look
    std::string where; // a page slug or a block name
    std::string text;
};

inline bool looks_external(const std::string& t) {
    return t.find("://") != std::string::npos || t.rfind("mailto:", 0) == 0 || t.rfind("tel:", 0) == 0 ||
           t.rfind("#", 0) == 0 || t.rfind("/", 0) == 0;
}

inline std::vector<Finding> check(const maiz::Scene& doc) {
    std::vector<Finding> out;
    const Outline o = outline(doc);
    if (!o.website) out.push_back({"warn", "", "not marked a website: the Antfarm will not publish it as one"});
    const maiz::SceneNode* d = document_rune(doc);
    if (o.website && (!d || field_value(*d, "kind") != "website"))
        out.push_back({"note", "", "it has pages but no `document` rune saying `kind website` (`site mark` adds it)"});
    std::set<std::string> slugs;
    for (const auto& p : o.pages) {
        if (!p.slug.empty() && !slugs.insert(p.slug).second)
            out.push_back({"warn", p.slug, "two pages share this slug: one of them will never be reached"});
        bool hero = false, footer = false;
        for (const auto& b : p.blocks) {
            hero = hero || b.glyph == "hero";
            footer = footer || b.glyph == "footer";
        }
        const std::string at = p.slug.empty() ? std::string("home") : p.slug;
        if (p.blocks.empty()) out.push_back({"warn", at, "an empty page"});
        else {
            if (!hero) out.push_back({"note", at, "no hero: the page starts without a heading"});
            if (!footer) out.push_back({"note", at, "no footer"});
        }
        if (p.home && !hero) out.push_back({"warn", at, "no hero on the home page: the site is titled \"Community Site\""});
    }
    for (const auto& n : doc.nodes)
        if (n.glyph == "page" && field_value(n, "meta_desc").empty())
            out.push_back({"note", field_value(n, "slug").empty() ? n.name : field_value(n, "slug"),
                           "no meta_desc: search engines and share cards show the first words they find"});
    for (const auto& b : o.nowhere)
        out.push_back({"warn", b.name, "its `page` names no page: it is never published"});
    for (const auto& n : doc.nodes) {
        if (!is_block(n)) continue;
        std::vector<std::string> missing_es, missing_en;
        for (const auto& f : n.fields) {
            const std::string& k = f.key;
            if (k.size() < 4) continue;
            const std::string stem = k.substr(0, k.size() - 3), lang = k.substr(k.size() - 3);
            if (lang == "_en" && !field_value(n, k).empty() && field_value(n, stem + "_es").empty())
                missing_es.push_back(stem);
            if (lang == "_es" && !field_value(n, k).empty() && field_value(n, stem + "_en").empty())
                missing_en.push_back(stem);
        }
        auto join = [](const std::vector<std::string>& v) {
            std::string s;
            for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
            return s;
        };
        if (!missing_es.empty()) out.push_back({"note", n.name, "no Spanish for " + join(missing_es)});
        if (!missing_en.empty()) out.push_back({"note", n.name, "no English for " + join(missing_en)});
        const bool has_alt = std::any_of(n.fields.begin(), n.fields.end(), [](const auto& f) { return f.key == "alt_en"; });
        if (has_alt && !field_value(n, "image").empty() && field_value(n, "alt_en").empty() &&
            field_value(n, "alt_es").empty())
            out.push_back({"warn", n.name, "a picture with no alt text: a screen reader says nothing"});
        if ((n.glyph == "picture" || n.glyph == "image_text") && field_value(n, "image").empty())
            out.push_back({"warn", n.name, "no image chosen"});
        for (const char* k : {"target", "link_to"}) {
            const std::string t = field_value(n, k);
            if (t.empty() || looks_external(t)) continue;
            if (!find_page(o, t)) out.push_back({"warn", n.name, std::string(k) + " names no page: \"" + t + "\""});
        }
    }
    return out;
}

} // namespace hormiga::site
