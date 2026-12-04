/* render/extra_blocks.hpp — the marquee, the FAQ and the feature card: what
 * they are made of, and how the NEWSLETTER draws them.
 *
 * Three general blocks added 2026-11-18 when the website stopped being an
 * afterthought of the newsletter (okf/concepts/website/blocks.md). Each is a
 * pattern the reference sites the author named all use — a moving line of
 * names or logos, a list of questions that open, a card with an icon, a
 * heading, two sentences and a link — and none is tied to one kind of site.
 *
 * The PARSING lives here, shared, so the website (render/web_extra.cpp) and the
 * newsletter cannot disagree about what an entry is. The newsletter's markup
 * lives here too because email.cpp is at its length budget; a block's two
 * renderings should never be the reason a file has to be split.
 */
#pragma once

#include "app/app_internal.hpp" // field_value, html_escape
#include "render/text.hpp"        // href_of

#include <functional>
#include <string>
#include <vector>

namespace hormiga::extra {

/* A marquee's items: one per line, or separated by " / " or " · " on one
 * line — the ways people already write a list of names in one field. */
inline std::vector<std::string> marquee_items(const std::string& raw) {
    std::vector<std::string> out;
    std::string cur;
    auto flush = [&] {
        size_t a = 0, b = cur.size();
        while (a < b && (cur[a] == ' ' || cur[a] == '\t' || cur[a] == '\r')) ++a;
        while (b > a && (cur[b - 1] == ' ' || cur[b - 1] == '\t' || cur[b - 1] == '\r')) --b;
        if (b > a) out.push_back(cur.substr(a, b - a));
        cur.clear();
    };
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\n') { flush(); continue; }
        if (raw.compare(i, 3, " / ") == 0) { flush(); i += 2; continue; }
        if (raw.compare(i, 4, " \xc2\xb7 ") == 0) { flush(); i += 3; continue; }
        cur += raw[i];
    }
    flush();
    return out;
}

struct Faq {
    std::string q, a;
};

/* FAQ entries: separated by a blank line; the first line is the question and
 * the rest is its answer. A line starting "Q:" or "A:" is accepted too and the
 * label dropped, because that is how a FAQ arrives when pasted from a document. */
inline std::vector<Faq> faq_items(const std::string& raw) {
    std::vector<Faq> out;
    Faq cur;
    bool have_q = false;
    auto strip = [](std::string s) {
        while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back();
        size_t a = 0;
        while (a < s.size() && s[a] == ' ') ++a;
        s = s.substr(a);
        if (s.size() > 2 && (s[0] == 'Q' || s[0] == 'A' || s[0] == 'P' || s[0] == 'R') && s[1] == ':')
            s = s.substr(s[2] == ' ' ? 3 : 2);
        return s;
    };
    auto push = [&] {
        if (have_q) out.push_back(cur);
        cur = {};
        have_q = false;
    };
    size_t i = 0;
    while (i <= raw.size()) {
        const size_t e = raw.find('\n', i);
        const std::string line = raw.substr(i, e == std::string::npos ? std::string::npos : e - i);
        const std::string s = strip(line);
        if (s.empty()) push();
        else if (!have_q) { cur.q = s; have_q = true; }
        else cur.a += (cur.a.empty() ? "" : "\n") + s;
        if (e == std::string::npos) break;
        i = e + 1;
    }
    push();
    return out;
}

/* ── the newsletter's renderings ───────────────────────────────────────────
 * `text` is the email's language-aware reader; `button` its bulletproof
 * button; `acc` the accent; `meta` the muted ink. */
inline std::string email_html(const maiz::SceneNode& n,
                              const std::function<std::string(const maiz::SceneNode&, const char*)>& text,
                              const std::function<std::string(const std::string&, const std::string&)>& button,
                              const std::string& acc, const std::string& meta) {
    std::string o;
    if (n.glyph == "marquee") {
        // nothing moves in an inbox: the items as one centred line (a `query`
        // of logos is a web strip; the email keeps the words)
        std::string line;
        for (const std::string& it : marquee_items(text(n, "text")))
            line += (line.empty() ? "" : "  \xc2\xb7  ") + it;
        if (!line.empty())
            o += "<p style=\"text-align:center;letter-spacing:.04em;font-weight:700;color:" + acc +
                 ";margin:18px 0\">" + html_escape(line) + "</p>\n";
        (void)field_value(n, "query");
    } else if (n.glyph == "faq") {
        // every answer printed: there is nothing to click open in a newsletter
        for (const Faq& f : faq_items(text(n, "items")))
            o += "<p style=\"margin:14px 0 2px\"><b>" + html_escape(f.q) + "</b></p><p style=\"margin:0 0 10px;color:" +
                 meta + ";white-space:pre-line\">" + html_escape(f.a) + "</p>\n";
    } else if (n.glyph == "feature") {
        o += "<table role=\"presentation\" width=\"100%\" cellpadding=\"0\" cellspacing=\"0\" style=\"margin:12px 0;"
             "border-top:3px solid " + acc + "\"><tr><td style=\"padding:12px 4px\">";
        const std::string hd = text(n, "heading");
        if (!hd.empty()) o += "<b style=\"font-size:17px\">" + html_escape(hd) + "</b><br>";
        const std::string tx = text(n, "text");
        if (!tx.empty()) o += "<span style=\"white-space:pre-line\">" + html_escape(tx) + "</span>";
        const std::string tgt = field_value(n, "target");
        std::string lbl = text(n, "label");
        if (!tgt.empty()) o += button(href_of(tgt), lbl.empty() ? std::string("Learn more") : lbl);
        (void)field_value(n, "icon"); // an icon is an SVG; mail clients drop inline SVG, so the card goes without
        o += "</td></tr></table>\n";
    }
    return o;
}

} // namespace hormiga::extra
