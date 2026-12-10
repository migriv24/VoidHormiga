/* render/web_layers.cpp — the picture and the icon, the two blocks a layered
 * band is mostly made of (2026-12-05, okf/concepts/website/layers.md).
 *
 *   picture  one image as a thing on the page: a product shot, a cut-out with
 *            a transparent background, a sticker, a decorative shape. In a row
 *            whose `band_layout` is `stack` the row driver places it as a layer
 *            (site.cpp); here it is only the image and its caption.
 *   icon     one symbol from the vendored Lucide set, sized and coloured from
 *            the theme, with optional words under it.
 *
 * Neither knows anything about motion: the row driver wraps a block that has
 * an entrance, a loop, a hover, a reaction or a place in a frame, so every
 * block gets those the same way and none of them is special.
 */
#include "render/text.hpp"
#include "render/web_blocks.hpp"
#include "render/icon_codes.hpp"
#include "render/web_motion.hpp"
#include "lucide_icons.hpp"
#include "domain/doc_actions.hpp" // doc_field_int

#include <algorithm>

namespace hormiga::web {

void picture(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string src = c.stage(field_value(n, "image"));
    const std::string alt = c.text(n, "alt");
    const std::string cap = c.text(n, "caption");
    std::string fit = field_value(n, "fit");
    if (fit != "cover") fit = "contain";
    std::string cls = "picture fit-" + fit;
    const std::string shape = hormiga::motion::known(hormiga::motion::kShapes, field_value(n, "shape"));
    if (!shape.empty()) cls += " shape-" + shape;
    const std::string shadow = hormiga::motion::known(hormiga::motion::kShadows, field_value(n, "shadow"));
    if (!shadow.empty()) cls += " shadow-" + shadow;
    if (src.empty()) {
        /* Said, not drawn: an empty frame on a public page reads as broken,
         * and the person who can fix it is reading the render log. */
        if (!field_value(n, "image").empty())
            c.log("warn", n.name + ": its image '" + field_value(n, "image") +
                              "' is not on this machine, so the picture was left out");
        return;
    }
    if (c.published_images) c.published_images->insert(field_value(n, "image"));
    h << "<figure class=\"" << cls << "\">";
    /* A picture with no alt is DECORATION, said as `alt=""` so a screen reader
     * skips it: in a layered band most layers are exactly that, and reading
     * "image, image, image" over a heading is worse than silence. */
    h << "<img src=\"" << html_escape(src) << "\" alt=\"" << html_escape(alt) << "\"";
    /* Its shape before it loads (render/assets.cpp, site_image_size): a lazy
     * image with no size is 0 pixels tall and, under a clipping entrance, is
     * never seen and never loaded. */
    if (int iw = 0, ih = 0; site_image_size(c.site_dir / src, &iw, &ih))
        h << " width=\"" << iw << "\" height=\"" << ih << "\"";
    h << " loading=\"lazy\" decoding=\"async\" draggable=\"false\">";
    if (!cap.empty())
        h << "<figcaption>" << hormiga::icon_codes_web(web_prose(cap)) << "</figcaption>";
    h << "</figure>\n";
}

void icon_block(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string name = field_value(n, "icon");
    const std::string svg = hormiga::icons::svg(name, "ico");
    if (svg.empty()) {
        if (!name.empty())
            c.log("warn", n.name + ": no icon called '" + name +
                              "' in the vendored set (vendor/icons); nothing was drawn");
        return;
    }
    std::string size = field_value(n, "icon_size");
    if (size != "s" && size != "m" && size != "xl" && size != "xxl") size = "l";
    std::string style = field_value(n, "icon_style");
    if (style != "circle" && style != "square" && style != "outline" && style != "soft") style = "plain";
    /* The colour is a theme TOKEN by name, or a validated hex. Never a
     * free string: it lands in a style attribute. */
    const std::string col = field_value(n, "icon_color");
    std::string colour;
    if (col == "accent2" || col == "ink" || col == "muted") colour = "var(--" + col + ")";
    else if (col == "white") colour = "#fff";
    else if (col.size() == 7 && col[0] == '#' &&
             col.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos)
        colour = col;
    const std::string label = c.text(n, "label");
    h << "<div class=\"icon-blk is-" << size << " st-" << style << "\"";
    if (!colour.empty()) h << " style=\"--ic:" << colour << "\"";
    h << "><span class=\"icon-glyph\">" << svg << "</span>";
    if (!label.empty()) h << "<span class=\"icon-label\">" << html_escape(label) << "</span>";
    h << "</div>\n";
}

/* ── THE MOTION WRAPPER (motion.md) ──────────────────────────────────────────
 *
 *   <div class="fx" id="b-NAME" data-motion data-loop data-hover
 *        data-react-to data-react-on data-reaction style="--md --ms --pl --depth">
 *     <div class="fx-p">   scroll parallax and pointer depth (translate)
 *       <div class="fx-l"> loop, hover and reaction (their own properties)
 *         ...the block, exactly as it renders anywhere else...
 *
 * Three elements because each moves a different way at the same time, and one
 * `transform` cannot hold an entrance, a loop and a reaction at once. A block
 * with none of these is NOT wrapped: every site written before this renders
 * byte for byte as it did (tools/golden_render.sh). Every value is a word from
 * render/web_motion.hpp's lists or a clamped number; nothing a field holds
 * reaches the page as written. Moved out of site.cpp's row driver 2026-12-05. */
std::set<std::string> react_targets(const std::vector<const maiz::SceneNode*>& page, const Ctx& c) {
    std::set<std::string> out;
    for (const auto* b : page) {
        const std::string t = field_value(*b, "react_to");
        if (t.empty()) continue;
        bool here = false;
        for (const auto* o : page) here = here || o->name == t;
        if (here) out.insert(t);
        else c.log("warn", b->name + ": react_to '" + t + "' is not a block on this page, so it will never react");
    }
    return out;
}

Fx fx_open(const maiz::SceneNode& b, const Ctx& c, int motion_level, int k_in_row, int row_stagger,
           const std::string& extra_cls, const std::string& extra_style, const std::set<std::string>& targets) {
    namespace mo = hormiga::motion;
    static const std::set<std::string> kHeaded = {"hero", "section_header", "narrative",
                                                  "image_text", "feature", "quote"};
    std::string m = field_value(b, "motion");
    const bool own_motion = !m.empty();
    if (m.empty()) m = mo::default_for(b.glyph, motion_level);
    bool tp = mo::is_text_preset(m);
    if (tp && !kHeaded.count(b.glyph)) { // a text preset needs a heading
        if (own_motion)
            c.log("info", b.name + ": motion '" + m + "' animates a heading, and a " + b.glyph +
                              " has none; it fades up instead");
        m = "fade-up";
        tp = false;
    }
    std::string ent = tp ? m : mo::known(mo::kEntrances, m);
    if (own_motion && ent.empty()) c.log("warn", b.name + ": motion '" + m + "' is not a motion Hormiga knows");
    if (ent == "none" && !own_motion) ent.clear(); // a still site: body.still already holds it
    const std::string loop = mo::known(mo::kLoops, field_value(b, "loop"));
    const std::string hov = mo::known(mo::kHovers, field_value(b, "hover"));
    const std::string reac = mo::known(mo::kReactions, field_value(b, "reaction"));
    std::string ron = mo::known(mo::kTriggers, field_value(b, "react_on"));
    if (ron.empty()) ron = "hover";
    std::string rto = field_value(b, "react_to");
    if (!targets.count(rto)) rto.clear(); // not on this page (said by react_targets)
    if (!rto.empty() && reac.empty())
        c.log("warn", b.name + ": react_to '" + rto + "' has no reaction to do; set `reaction`");
    const std::string blend = mo::known(mo::kBlends, field_value(b, "blend"));
    // a hero moves its PHOTO, not itself (the parallax is read in its markup)
    const double par = b.glyph == "hero" ? 0 : mo::clamp_num(field_value(b, "parallax"), -2, 2, 0);
    const double dep = mo::clamp_num(field_value(b, "depth"), 0, 3, 0);
    const int delay = (int)mo::clamp_num(field_value(b, "motion_delay"), 0, 10000, 0) + k_in_row * row_stagger;
    int stg = (int)mo::clamp_num(field_value(b, "motion_stagger"), 0, 2000, -1);
    if (stg < 0) stg = tp ? ((m == "letters" || m == "typewriter" || m == "weight-wave") ? 35 : 90) : 0;
    const bool target = targets.count(b.name) > 0;
    const bool need = !ent.empty() || !loop.empty() || !hov.empty() || (!rto.empty() && !reac.empty()) ||
                      !blend.empty() || par != 0 || dep != 0 || target || !extra_cls.empty() || delay > 0;
    Fx fx;
    if (!need) return fx;
    fx.preset = tp ? m : std::string();
    std::string cls = "fx";
    if (!ent.empty() && ent != "none") cls += " reveal";
    if (tp) cls += " fx-t";
    if (!extra_cls.empty()) cls += " " + extra_cls;
    std::string style = extra_style;
    auto add = [&](const std::string& kv) { style += (style.empty() ? "" : ";") + kv; };
    if (delay > 0) add("--md:" + std::to_string(delay) + "ms");
    if (stg > 0) add("--ms:" + std::to_string(stg) + "ms");
    if (par != 0) add("--pl:" + mo::num_str(par));
    if (dep != 0) add("--depth:" + mo::num_str(dep));
    if (!blend.empty()) add("mix-blend-mode:" + blend);
    std::string& h = fx.open;
    h = "<div class=\"" + cls + "\" id=\"b-" + html_escape(b.name) + "\"";
    if (!ent.empty()) h += " data-motion=\"" + ent + "\"";
    if (stg > 0 && !tp) h += " data-stagger=\"1\"";
    if (!loop.empty()) h += " data-loop=\"" + loop + "\"";
    if (!hov.empty()) h += " data-hover=\"" + hov + "\"";
    if (!rto.empty() && !reac.empty())
        h += " data-react-to=\"b-" + html_escape(rto) + "\" data-react-on=\"" + ron + "\" data-reaction=\"" + reac +
             "\"";
    if (par != 0) h += " data-parallax=\"1\"";
    if (dep != 0) h += " data-depth=\"1\"";
    if (!style.empty()) h += " style=\"" + html_escape(style) + "\"";
    h += "><div class=\"fx-p\"><div class=\"fx-l\">\n";
    return fx;
}

/* ── A ROW'S BAND ────────────────────────────────────────────────────────────
 * BAND styling (W1): the row's leader can give the whole row a background and
 * go full-bleed -- the alternating-section look of a modern site. Hero has its
 * own banner; it never gets a band. Since 2026-12-05 also its LAYOUT (layers, a
 * sticky deck, a pinned sideways row), a silent video behind it, the photo's
 * own scroll speed and a slow drift. */
Band band_of(const maiz::SceneNode& n, const Ctx& c, const std::string& staged_img, const char* theme_filter,
             int count) {
    namespace mo = hormiga::motion;
    Band b;
    b.count = count;
    if (n.glyph == "hero") return b;
    b.bg = field_value(n, "band_bg");
    if (b.bg == "none") b.bg.clear();
    b.full = field_value(n, "band_full") == "1";
    b.img = staged_img;
    if (n.glyph != "footer") b.layout = mo::known(mo::kBandLayouts, field_value(n, "band_layout"));
    b.vid = c.stage(field_value(n, "band_video"));
    if (!field_value(n, "band_video").empty() && b.vid.empty())
        c.log("warn", n.name + ": its band_video '" + field_value(n, "band_video") +
                          "' is not on this machine; the band shows without it");
    b.drift = mo::known(mo::kDrifts, field_value(n, "band_drift"));
    b.speed = mo::clamp_num(field_value(n, "band_speed"), -2, 2, 0);
    b.height = mo::css_length(field_value(n, "band_height"));
    std::string fil = field_value(n, "band_filter");
    if (fil.empty() || fil == "theme") fil = theme_filter;
    else if (fil == "none") fil.clear();
    else fil = "f-" + fil;
    b.filter = fil;
    b.on = !b.bg.empty() || b.full || !b.img.empty() || !b.vid.empty() || b.layout == "pin";
    return b;
}

std::string band_open(const Band& b) {
    namespace mo = hormiga::motion;
    const bool media = !b.img.empty() || !b.vid.empty();
    std::string h = "<section class=\"band";
    if (media) h += " imaged"; // photo or video bg -> white text
    else if (!b.bg.empty()) h += " " + b.bg;
    if (b.full || media || b.layout == "pin") h += " full";
    if (b.layout == "pin") h += " pin";
    h += "\"";
    if (b.layout == "pin") h += " style=\"--pn:" + std::to_string(b.count) + "\"";
    h += ">";
    if (!b.img.empty())
        h += "<div class=\"band-bg " + b.filter + (b.drift.empty() ? "" : " drift-" + b.drift) +
             (b.speed != 0 ? " par" : "") + "\" style=\"background-image:url('" + html_escape(b.img) + "')" +
             (b.speed != 0 ? ";--pl:" + mo::num_str(b.speed) : std::string()) + "\"></div>";
    if (!b.vid.empty()) {
        const bool webm = b.vid.size() > 5 && b.vid.substr(b.vid.size() - 5) == ".webm";
        h += "<video class=\"bgvid\" autoplay muted loop playsinline preload=\"metadata\" "
             "aria-hidden=\"true\" tabindex=\"-1\"";
        if (!b.img.empty()) h += " poster=\"" + html_escape(b.img) + "\"";
        h += std::string("><source src=\"") + html_escape(b.vid) + "\" type=\"video/" + (webm ? "webm" : "mp4") +
             "\"></video>";
    }
    if (media) h += "<div class=\"band-shade\"></div>";
    h += "<div class=\"band-inner\">\n";
    if (b.layout == "pin") h += "<div class=\"pin-stick\">";
    return h;
}

std::string band_close(const Band& b) {
    return std::string(b.layout == "pin" ? "</div>" : "") + "</div></section>\n";
}

bool layout_row(std::ostream& h, const Band& band, const std::vector<const maiz::SceneNode*>& row, int rstg,
                const EmitFx& emit_fx) {
    namespace mo = hormiga::motion;
    const std::string& bheight = band.height;
    if (band.layout == "stack") {
        /* LAYERS (layers.md): every block of the row in ONE frame, each placed
         * by its layer_* fields as percentages of the frame, in the order of
         * layer_z. A layer with no placement covers the frame (a background, a
         * centred heading). */
        /* `has-art`: at least one picture or symbol is placed. On a phone such
         * a frame keeps its art in a band across the top and puts its words
         * under it, so a sentence never runs across a picture. */
        bool has_art = false;
        for (const auto* b : row)
            has_art = has_art || ((b->glyph == "picture" || b->glyph == "icon") &&
                                  (!field_value(*b, "layer_x").empty() || !field_value(*b, "layer_y").empty()));
        h << "<div class=\"wrow stack" << (has_art ? " has-art" : "") << "\""
          << (bheight.empty() ? "" : " style=\"--sh:" + bheight + "\"") << ">\n";
        for (size_t k = 0; k < row.size(); ++k) {
            const maiz::SceneNode* b = row[k];
            const std::string lx = mo::css_length(field_value(*b, "layer_x"), "%");
            const std::string ly = mo::css_length(field_value(*b, "layer_y"), "%");
            const std::string lw = mo::css_length(field_value(*b, "layer_w"), "%");
            const int lz = (int)mo::clamp_num(field_value(*b, "layer_z"), -50, 50, (double)k);
            std::string st = "--lz:" + std::to_string(lz);
            if (!lx.empty()) st += ";--lx:" + lx;
            if (!ly.empty()) st += ";--ly:" + ly;
            // the same place as a bare number, for the phone's art band to scale
            if (!ly.empty() && ly.back() == '%') st += ";--lyn:" + ly.substr(0, ly.size() - 1);
            if (!lw.empty()) st += ";--lw:" + lw;
            const bool placed = !lx.empty() || !ly.empty() || !lw.empty();
            const bool texty = b->glyph != "picture" && b->glyph != "icon";
            emit_fx(b, (int)k, rstg, std::string("layer") + (placed ? " placed" : " fill") + (texty ? " texty" : ""),
                    st);
        }
        h << "</div>\n";
        return true;
    }
    if (band.layout == "deck") {
        /* A STICKY DECK: each block sticks a little lower than the last, so they
         * pile up on each other as the page scrolls. CSS only; a phone and
         * reduced motion get a plain column. */
        h << "<div class=\"wrow deck\">\n";
        for (size_t k = 0; k < row.size(); ++k) emit_fx(row[k], 0, 0, "deck-card", "--k:" + std::to_string(k));
        h << "</div>\n";
        return true;
    }
    if (band.layout == "pin") {
        /* A PINNED ROW: the band is as tall as its row is wide, its inside
         * sticks, and app.js slides the row sideways with the page's scroll.
         * With no script, or less motion, the row is a swipeable track
         * instead: nothing is unreachable. */
        h << "<div class=\"wrow pin-row\"" << (bheight.empty() ? "" : " style=\"--sh:" + bheight + "\"") << ">\n";
        for (size_t k = 0; k < row.size(); ++k) {
            const int span = std::clamp(hormiga::doc_field_int(*row[k], "span", 6), 1, 12);
            h << "<div class=\"wcol\" style=\"--span:" << span << "\">\n";
            emit_fx(row[k], (int)k, rstg, "", "");
            h << "</div>\n";
        }
        h << "</div>\n";
        return true;
    }
    return false;
}

} // namespace hormiga::web
