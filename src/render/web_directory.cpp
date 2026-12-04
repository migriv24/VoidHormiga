/* render/web_directory.cpp — THE MEMBER DIRECTORY, on the website.
 *
 * Moved out of render/site.cpp on 2026-11-18 unchanged in its privacy rules,
 * and changed in four things a reader sees (okf/concepts/website/blocks.md):
 *
 *   1. Its carousel arrows work. app.js wired the arrows of `.gallery.carousel`
 *      only, so a directory in `carousel` mode drew two buttons that did
 *      nothing. The track is now found by its role, not by which block made it.
 *   2. A long website prints short. `https://www.example.org/programs/seniors/x`
 *      was the widest thing on a 260px card; the text is now
 *      `example.org/programs/…` and the href is untouched.
 *   3. A person with no photo gets a monogram, not a hole. The card's layout
 *      assumed an image above the name, so a photo-less card put the name where
 *      the face should be and the row of cards stopped lining up.
 *   4. The organization a person belongs to is printed — the line a reader most
 *      wants on a member card — and ONLY when that organization is itself public
 *      (published::directory decides it; see there for why that is a privacy rule).
 *
 * ── WHY THE CONSENT TAG IS NOT OPTIONAL ─────────────────────────────────────
 *
 * A real database holds dozens of contacts, most of them carrying a personal
 * email and a phone. A directory block that published everything its query
 * matched would publish a phone book, and it would do it the first time
 * somebody wrote `type:contact` — which is exactly the query a person writes
 * when they want a directory. So the block does NOT trust the query: a rune
 * reaches a page only if it carries `clearance:public`, and `clearance:contact`
 * is a second, independent consent that releases an email or a phone. The gate
 * is render/published.hpp, shared with the newsletter and the live index.
 * `notes` is not reachable from here at any clearance (CLAUDE.md rule 6). */
#include "render/web_blocks.hpp"
#include "render/published.hpp"
#include "render/text.hpp"

#include <sstream>

namespace hormiga::web {

void directory(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string q = field_value(n, "query");
    std::string kind = field_value(n, "kind");
    if (kind.empty()) kind = "contact";
    std::string dmode = field_value(n, "display");
    if (dmode.empty()) dmode = "card";
    const int dlimit = hormiga::doc_field_int(n, "limit", 0);
    const std::string dcap = c.text(n, "caption");

    auto pub = hormiga::published::directory(c.data, q, kind, c.hidden, c.lang);
    std::vector<hormiga::published::Person>& people = pub.people;
    rank_by_tags(people, field_value(n, "rank_up"), field_value(n, "rank_down"),
                 [](const auto& p) -> const std::vector<std::string>& { return p.tags; });
    if (dlimit > 0 && (int)people.size() > dlimit) people.resize((size_t)dlimit);

    /* SAY WHAT WAS WITHHELD, in the render log. A directory that comes out
     * empty because nobody has been tagged yet is indistinguishable from a
     * broken block, and the person who has to fix it is the one reading this. */
    if (pub.withheld)
        c.log("info", "directory " + n.name + ": " + std::to_string(pub.withheld) +
                          " matching rune(s) withheld - only runes tagged "
                          "`clearance:public` are published. Add `clearance:contact` "
                          "too to publish an email or phone.");

    if (!dcap.empty()) h << "<p class=\"meta caption\">" << html_escape(dcap) << "</p>\n";
    const bool dcaro = dmode == "carousel";
    /* LIVE: the cards are also written as a standalone fragment, and app.js
     * re-fetches it on load, so updating one contact costs one small file
     * republished rather than a site deploy (okf/concepts/platform/data-planes.md).
     * A fragment rather than JSON so there is one card renderer, this one. */
    const bool dlive = field_value(n, "live") == "on";
    const std::string dlive_src = "index/dir-" + n.name + ".html";
    if (dcaro)
        h << "<div class=\"carousel-wrap reveal\">"
             "<button class=\"cbtn prev\" aria-label=\""
          << html_escape(c.ui("previous", "anterior"))
          << "\">&lsaquo;</button>\n<div class=\"cards directory carousel filterable\""
          << (dlive ? " data-live=\"" + dlive_src + "\"" : "") << ">\n";
    else
        /* `card` mode is the class `wall`: the mode name used to become the
         * container's class, and `.card` is the class that draws a CARD, so
         * the whole directory was drawn as one box around its own cards. */
        h << "<div class=\"cards directory " << (dmode == "card" ? std::string("wall") : dmode)
          << " filterable reveal\""
          << (dlive ? " data-live=\"" + dlive_src + "\"" : "") << ">\n";

    std::ostringstream dcards;
    std::ostream& out = dlive ? static_cast<std::ostream&>(dcards) : h;
    for (const hormiga::published::Person& pp : people) {
        const std::string& nm = pp.display;
        // the filter box searches the visible prose too
        std::string bag = nm + " " + pp.role + " " + pp.org + " " + pp.place + " ";
        for (const auto& t : pp.tags) bag += t + " ";
        out << "<article class=\"card person\" data-tags=\"" << html_escape(bag) << "\">";
        const std::string photo = c.stage(pp.avatar);
        if (!photo.empty()) {
            const std::string th = c.thumb(photo, 480);
            out << "<img class=\"avatar\" loading=\"lazy\" src=\""
                << html_escape(th.empty() ? photo : th) << "\" alt=\"" << html_escape(nm) << "\">";
        } else {
            out << monogram(nm);
        }
        out << "<div class=\"person-body\"><h3>" << html_escape(nm) << "</h3>";
        auto row = [&](const char* icon, const std::string& text) {
            if (text.empty()) return;
            out << "<p class=\"meta-row\">" << c.icon(icon) << "<span>" << html_escape(text)
                << "</span></p>";
        };
        row(pp.glyph == "contact" ? "user" : pp.glyph == "organization" ? "building-2" : "info", pp.role);
        row("building-2", pp.org);
        row("map-pin", pp.place);
        if (!pp.bio.empty()) out << "<p class=\"bio\">" << html_escape(clip(pp.bio, 260)) << "</p>";
        // the gate already applied `clearance:contact`; empty means "not consented"
        if (!pp.email.empty())
            out << "<p class=\"meta-row\">" << c.icon("mail") << "<span><a href=\"mailto:"
                << html_escape(pp.email) << "\">" << html_escape(pp.email) << "</a></span></p>";
        if (!pp.phone.empty())
            out << "<p class=\"meta-row\">" << c.icon("phone") << "<span><a href=\"tel:"
                << html_escape(pp.phone) << "\">" << html_escape(pp.phone) << "</a></span></p>";
        if (!pp.website.empty())
            out << "<p class=\"meta-row\">" << c.icon("globe") << "<span><a class=\"short-link\" href=\""
                << html_escape(href_of(pp.website)) << "\" rel=\"noopener\" title=\""
                << html_escape(pp.website) << "\">" << html_escape(short_link(pp.website)) << "</a></span></p>";
        out << "</div></article>\n";
    }
    if (dlive) {
        // the same bytes twice: into the page (JavaScript-off is unaffected)
        // and into the fragment the page refreshes from
        h << dcards.str();
        c.live_fragment(n.name, dcards.str());
    }
    if (dcaro)
        h << "</div>\n<button class=\"cbtn next\" aria-label=\"" << html_escape(c.ui("next", "siguiente"))
          << "\">&rsaquo;</button></div>\n";
    else
        h << "</div>\n";
    if (people.empty())
        h << "<p class=\"empty\">"
          << html_escape(c.ui("This directory is empty. (Entries appear once they are marked as public.)",
                              "Este directorio esta vacio. (Las entradas aparecen cuando se marcan como "
                              "publicas.)"))
          << "</p>\n";
}

} // namespace hormiga::web
