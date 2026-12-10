/* render/web_extra.cpp — the marquee, the FAQ and the feature card, on the
 * website (render/extra_blocks.hpp holds what they are made of and the
 * newsletter's rendering).
 *
 *   marquee  a line of words, or a strip of logos (`query` images), moving
 *            sideways in a loop. Two copies of the run, so the seam never
 *            shows; with reduced motion it stops and wraps instead.
 *   faq      <details>/<summary>: opens and closes with no script at all, is
 *            reachable by keyboard and read correctly by a screen reader —
 *            the platform's accordion rather than one rebuilt in JavaScript.
 *   feature  an icon, a heading, a few lines and a link, as a card. Put three
 *            on one row for the "what we do" band every community site has.
 */
#include "render/extra_blocks.hpp"
#include "render/text.hpp"
#include "render/web_blocks.hpp"
#include "domain/date_query.hpp"
#include "lucide_icons.hpp" // vendored SVG icon paths (ISC; vendor/icons)
#include "render/icon_codes.hpp" // :name: inside text (2026-12-05)
#include "render/web_motion.hpp" // a heading preset splits the card's heading

namespace hormiga::web {

void marquee(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    std::string speed = field_value(n, "speed");
    if (speed != "slow" && speed != "fast") speed = "normal";
    const bool right = field_value(n, "direction") == "right";
    std::string style = field_value(n, "style");
    if (style != "outline" && style != "accent" && style != "small") style = "solid";
    std::string run;
    for (const std::string& it : hormiga::extra::marquee_items(c.text(n, "text")))
        run += "<span class=\"mq-item\">" + html_escape(it) + "</span><span class=\"mq-sep\" aria-hidden=\"true\">"
               "\xe2\x9c\xa6</span>"; // ✦
    // a logo strip: images by query, language-filtered like every image block
    const std::string q = field_value(n, "query");
    if (!q.empty())
        for (const auto& dn : c.data.nodes) {
            if (dn.glyph != "image" || !hormiga::query_matches(q, c.data, dn, c.today) || c.hidden(dn.name) ||
                !lang_matches(dn, c.lang))
                continue;
            const std::string src = c.stage(field_value(dn, "path"));
            if (src.empty()) continue;
            if (c.published_images) c.published_images->insert(dn.name);
            run += "<span class=\"mq-item logo\"><img loading=\"lazy\" src=\"" + html_escape(src) + "\" alt=\"" +
                   html_escape(lang_text(dn, "alt", c.lang)) + "\"></span>";
        }
    if (run.empty()) return;
    h << "<div class=\"marquee " << style << " sp-" << speed << (right ? " rtl" : "") << "\" role=\"marquee\">"
      << "<div class=\"mq-track\"><div class=\"mq-run\">" << run << "</div><div class=\"mq-run\" aria-hidden=\"true\">"
      << run << "</div></div></div>\n";
}

void faq(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string open = field_value(n, "open"); // first | all | none (default none)
    const auto items = hormiga::extra::faq_items(c.text(n, "items"));
    if (items.empty()) return;
    h << "<div class=\"faq reveal\">\n";
    for (size_t i = 0; i < items.size(); ++i) {
        const bool o = open == "all" || (open == "first" && i == 0);
        h << "<details class=\"faq-item\"" << (o ? " open" : "") << "><summary>" << html_escape(items[i].q)
          << "</summary>" << web_prose_block(items[i].a, "prose pre-line") << "</details>\n";
    }
    h << "</div>\n";
}

void feature(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    std::string style = field_value(n, "style");
    if (style != "plain" && style != "tint" && style != "bold") style = "card";
    const std::string ico = c.th.icons ? hormiga::icons::svg(field_value(n, "icon"), "ico") : std::string();
    const std::string tgt = field_value(n, "target");
    std::string lbl = c.text(n, "label");
    if (lbl.empty() && !tgt.empty()) lbl = c.ui("Learn more", "Saber mas");
    h << "<article class=\"feature " << style << " reveal\">";
    if (!ico.empty()) h << "<span class=\"feature-ico\">" << ico << "</span>";
    if (const std::string hd = c.text(n, "heading"); !hd.empty()) {
        // a heading preset splits it (render/web_motion.hpp); otherwise as written
        const auto mh = hormiga::motion::heading(hd, c.preset ? *c.preset : std::string());
        h << "<h3" << mh.attr << ">" << hormiga::icon_codes_web(mh.inner) << "</h3>";
    }
    if (const std::string tx = c.text(n, "text"); !tx.empty())
        h << hormiga::icon_codes_web(web_prose_block(tx, "prose pre-line"));
    if (!tgt.empty())
        h << "<a class=\"feature-link\" href=\"" << html_escape(c.link(tgt)) << "\">" << html_escape(lbl)
          << " <span aria-hidden=\"true\">\xe2\x86\x92</span></a>"; // →
    h << "</article>\n";
}

} // namespace hormiga::web
