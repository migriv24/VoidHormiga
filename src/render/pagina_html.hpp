/* render/pagina_html.hpp — a Pagina document as one file: HTML a browser shows
 * or prints, or plain text (2026-12-08, okf/concepts/sections/pagina.md; the
 * first milestone's item 5, and Q175's lean: v1's "print" is static HTML with a
 * print stylesheet, printed or saved as PDF by the browser).
 *
 * A SNAPSHOT: every chip is resolved once, now, through render/chips.hpp, which
 * is the only gate. Nothing here reads a chip's target, so nothing here can
 * name one the gate held back; the template's roles (*Chair: …*) are chips
 * too, made from the document's edges, and pass the same gate. Who reads it
 * (`chips::Options::audience`) and what it names (`filter`) are the caller's,
 * chosen at export; `Export::held` says how many chips were held back, so the
 * export screen can say so before anything is sent.
 *
 * Paragraphs come in reading order (pagina::sort_paras); an empty one is left
 * out (a template's starting bullets); consecutive bullets, numbers and to-dos
 * are one list each; a to-do is ticked by its task when it is one
 * (pagina::ticked). Indent is a class, not nesting: a list that changes depth
 * stays one list, which prints the same and cannot be malformed.
 *
 * Pure and view-free. Tested in tests/pagina_html_smoke.cpp. */
#pragma once

#include "domain/page_templates.hpp"
#include "domain/pagina.hpp"
#include "render/chips.hpp"

#include "voidmaiz/scene.hpp"

#include <string>
#include <vector>

namespace hormiga::pagina_html {

struct Export {
    std::string text; // the HTML document, or plain text for Modality::Plain
    int held = 0;     // chips the gate held back (withheld, filtered, removed)
};

namespace detail {

inline constexpr const char* kCss = R"css(
body { font: 16px/1.55 Georgia, "Times New Roman", serif; color: #1d1d1f; margin: 0; }
article { max-width: 44rem; margin: 2.5rem auto; padding: 0 1.5rem; }
h1.doc-title { font-size: 2rem; margin: 0 0 .5rem; }
.roles { margin: 0 0 1.5rem; color: #444; }
.roles p { margin: .15rem 0; }
.role-label { font-weight: 600; margin-right: .4em; }
h1, h2, h3 { line-height: 1.25; margin: 1.4em 0 .4em; }
blockquote { margin: .8em 0; padding-left: 1em; border-left: 3px solid #ccc; color: #444; }
pre { background: #f4f4f4; padding: .8em 1em; overflow-x: auto; white-space: pre-wrap; }
ul.todo { list-style: none; padding-left: .2em; }
ul.todo .box { display: inline-block; width: 1.4em; }
li.done > .body { text-decoration: line-through; color: #666; }
.indent-1 { margin-left: 1.5em; } .indent-2 { margin-left: 3em; } .indent-3 { margin-left: 4.5em; }
.indent-4 { margin-left: 6em; } .indent-5 { margin-left: 7.5em; } .indent-6 { margin-left: 9em; }
.chip { font-weight: 600; }
.chip-withheld { font-weight: normal; font-style: italic; color: #666; }
.chip-line, .chip time { font-weight: normal; color: #555; }
a { color: #1a5fb4; }
@page { margin: 2cm; }
@media print {
  body { font-size: 11pt; }
  article { margin: 0; max-width: none; padding: 0; }
  a { color: inherit; text-decoration: none; }
  h1, h2, h3 { break-after: avoid; }
  li, blockquote, pre { break-inside: avoid; }
}
)css";

/* The list a style belongs to: "ul", "ol", "todo", or "" for none. */
inline std::string list_of(const std::string& style) {
    if (style == "li") return "ul";
    if (style == "ol") return "ol";
    if (style == "todo") return "todo";
    return {};
}

/* The template's roles as header lines, each a chip through the gate. */
inline std::vector<std::pair<std::string, std::string>> roles(const maiz::Scene& s, const maiz::SceneNode& doc,
                                                              const chips::Options& o) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const pagina::Role& role : pagina::template_of(doc).roles) {
        std::string line;
        for (const std::size_t wi : s.wires_at(doc.name)) {
            const maiz::SceneWire& w = s.wires[wi];
            if (w.from != doc.name || w.relation != role.relation) continue;
            const std::string c = chips::render_chip(pagina::chip(w.to, "name"), s, o);
            if (c.empty()) continue;
            line += (line.empty() ? "" : ", ") + c;
            if (!role.many) break;
        }
        if (!line.empty()) out.emplace_back(role.label, line);
    }
    return out;
}

} // namespace detail

/* The document `doc`, as of now. `paras` is its paragraphs when the caller
 * keeps an index of them (the app does); otherwise they are found by one pass. */
inline Export render(const maiz::Scene& s, const std::string& doc, chips::Options o,
                     const std::vector<const maiz::SceneNode*>* paras = nullptr) {
    Export out;
    const maiz::SceneNode* d = s.find(doc);
    if (!d || !pagina::is_doc(*d)) return out;
    o.held = &out.held;
    std::vector<const maiz::SceneNode*> found;
    if (paras) {
        found = *paras;
        pagina::sort_paras(found);
    } else {
        found = pagina::paras_of(s, doc);
    }
    const std::string title = pagina::title_of(*d);
    const auto roles = detail::roles(s, *d, o);

    if (o.modality == chips::Modality::Plain) {
        std::string& t = out.text;
        t = title + "\n";
        for (const auto& [label, line] : roles) t += label + std::string(": ") + line + "\n";
        int number = 0;
        std::string prev_list;
        for (const maiz::SceneNode* p : found) {
            const pagina::Runs runs = pagina::runs_of(*p);
            if (runs.empty()) continue;
            const std::string style = pagina::style_of(*p);
            const std::string list = detail::list_of(style);
            number = list == "ol" ? (prev_list == "ol" ? number + 1 : 1) : 0;
            if (list.empty() || list != prev_list) t += "\n";
            prev_list = list;
            t += std::string(2 * pagina::indent_of(*p), ' ');
            if (style == "li") t += "- ";
            else if (style == "ol") t += std::to_string(number) + ". ";
            else if (style == "todo") t += pagina::ticked(s, *p) ? "[x] " : "[ ] ";
            else if (style == "quote") t += "> ";
            t += chips::render_runs(runs, s, o) + "\n";
        }
        return out;
    }

    std::string& h = out.text;
    h = "<!DOCTYPE html>\n<html lang=\"" + chips::escape(o.lang) + "\">\n<head>\n<meta charset=\"utf-8\">\n" +
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>" + chips::escape(title) +
        "</title>\n<style>" + detail::kCss + "</style>\n</head>\n<body>\n<article class=\"pagina\">\n" +
        "<h1 class=\"doc-title\">" + chips::escape(title) + "</h1>\n";
    if (!roles.empty()) {
        h += "<div class=\"roles\">\n";
        for (const auto& [label, line] : roles)
            h += "<p><span class=\"role-label\">" + chips::escape(label) + "</span>" + line + "</p>\n";
        h += "</div>\n";
    }
    std::string open; // the list open now: "ul", "ol", "todo" or ""
    auto close = [&] {
        if (!open.empty()) h += open == "ol" ? "</ol>\n" : "</ul>\n";
        open.clear();
    };
    for (const maiz::SceneNode* p : found) {
        const pagina::Runs runs = pagina::runs_of(*p);
        if (runs.empty()) continue;
        const std::string style = pagina::style_of(*p);
        const std::string list = detail::list_of(style);
        const int indent = pagina::indent_of(*p);
        const std::string cls = indent > 0 ? " class=\"indent-" + std::to_string(indent) + "\"" : std::string();
        const std::string body = chips::render_runs(runs, s, o);
        if (list != open) {
            close();
            if (!list.empty()) h += list == "ol" ? "<ol>\n" : list == "todo" ? "<ul class=\"todo\">\n" : "<ul>\n";
            open = list;
        }
        if (style == "todo") {
            const bool done = pagina::ticked(s, *p);
            h += "<li class=\"" + std::string(done ? "done" : "open") + (indent > 0 ? " indent-" + std::to_string(indent) : "") +
                 "\"><span class=\"box\">" + (done ? "\xe2\x98\x91" : "\xe2\x98\x90") + "</span><span class=\"body\">" +
                 body + "</span></li>\n";
        } else if (!list.empty()) {
            h += "<li" + cls + ">" + body + "</li>\n";
        } else if (style == "h1" || style == "h2" || style == "h3") {
            h += "<" + style + cls + ">" + body + "</" + style + ">\n";
        } else if (style == "quote") {
            h += "<blockquote" + cls + ">" + body + "</blockquote>\n";
        } else if (style == "code") {
            h += "<pre" + cls + "><code>" + body + "</code></pre>\n";
        } else {
            h += "<p" + cls + ">" + body + "</p>\n";
        }
    }
    close();
    h += "</article>\n</body>\n</html>\n";
    return out;
}

} // namespace hormiga::pagina_html
