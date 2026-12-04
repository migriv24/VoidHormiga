/* render/web_blocks.hpp — website blocks that live outside the page shell.
 *
 * `render/site.cpp` held the page shell AND every block's markup in one
 * lambda, and its line budget had been recording "NEXT SPLIT: per-glyph emit
 * away from the page shell" since August. This is that split, done the day the
 * website stopped being the newsletter's afterthought (2026-11-18,
 * okf/concepts/website/index.md): the blocks the website grows from here on
 * are written here, one file per family, against this one context.
 *
 * THE CONTEXT IS THE PAGE SHELL'S ANSWERS, NOT ITS STATE. Everything a block
 * needs from the render — the page's language, the theme, the data mantle, the
 * clock, the language-aware text reader, asset staging, the web-hide predicate
 * and the render log — arrives as a value or a function. A block cannot reach
 * past it into HormigaApp, which is what keeps the privacy seam auditable:
 * the only data a block sees is `data`, and `data` has already been through
 * the Antfarm grant (render_site applies it before any block runs).
 */
#pragma once

#include "app/app_internal.hpp" // SiteTheme, field_value
#include "render/web_text.hpp"   // the pure helpers

#include <filesystem>
#include <functional>
#include <ostream>
#include <set>
#include <string>
#include <string_view>

namespace hormiga::web {

struct Ctx {
    std::string_view lang;           // the page being written: "en" | "es"
    const SiteTheme& th;
    const maiz::Scene& data;         // the data mantle, already granted
    long long today = 0;             // one clock per render (date_query.hpp)
    // the page's language-aware field: `text(n, "title")` reads title_<lang>,
    // falling back to the other language (and counting the fallback)
    std::function<std::string(const maiz::SceneNode&, const char*)> text;
    // a fixed phrase of chrome in the page's language
    std::function<std::string(const char*, const char*)> ui;
    // Allomone's web-hide: true drops a rune from every query-backed block
    std::function<bool(const std::string&)> hidden;
    // copy a file beside the database into site/assets/; "" = not found
    std::function<std::string(const std::string&)> stage;
    // a downscaled JPEG derivative of a staged image; "" = use the original
    std::function<std::string(const std::string&, int)> thumb;
    // the render log: ("warn" | "info", message)
    std::function<void(const std::string&, const std::string&)> log;
    // write site/index/dir-<block>.html (a live directory's fragment)
    std::function<bool(const std::string&, const std::string&)> live_fragment;
    // every image this render put on a page (the stale-flier check reads it)
    std::set<std::string>* published_images = nullptr;
    // the site folder: a staged "assets/x.jpg" is site_dir / "assets/x.jpg"
    std::filesystem::path site_dir;
    // a link target as an href: a page slug becomes that page's file in this
    // language; a URL is itself (site.cpp's link_href)
    std::function<std::string(const std::string&)> link;

    // a data rune's printed title: title_<lang>, else the humanized slug
    std::string title_of(const maiz::SceneNode& n) const;
    // an icon when the theme shows icons, else nothing
    std::string icon(const char* name, const char* cls = "ico") const;
};

/* ── the blocks ─────────────────────────────────────────────────────────────
 * Each writes one block's markup to `h`. `n` is the block rune. */
void directory(std::ostream& h, const maiz::SceneNode& n, const Ctx& c);  // web_directory.cpp
void event_grid(std::ostream& h, const maiz::SceneNode& n, const Ctx& c); // web_events.cpp
void gallery(std::ostream& h, const maiz::SceneNode& n, const Ctx& c);    // web_gallery.cpp
void marquee(std::ostream& h, const maiz::SceneNode& n, const Ctx& c);    // web_extra.cpp
void faq(std::ostream& h, const maiz::SceneNode& n, const Ctx& c);        // web_extra.cpp
void feature(std::ostream& h, const maiz::SceneNode& n, const Ctx& c);    // web_extra.cpp

/* ── small pure helpers, shared and tested ──────────────────────────────── */

/* short_link, initials, monogram_color, is_system_tag: render/web_text.hpp */

/* The monogram itself: a circle carrying the initials, sized by the same CSS
 * class as a photograph, so a card with no photo keeps its shape and its name
 * stays where a reader expects it. */
std::string monogram(const std::string& name, const char* cls = "avatar mono");


} // namespace hormiga::web
