/* ui/pagina_tab.cpp — Hormiga Pagina on the desktop (2026-12-18,
 * okf/concepts/sections/pagina.md, "The surfaces").
 *
 * A quiet rail of documents on the left, the page on the right: the document's
 * title, the template's roles as its header lines ("Chair: Ana Ruiz"), and the
 * paragraphs in Void Maiz's prose editor, chips drawn from what they point at,
 * live. Nothing here writes to the model directly: a commit is the editor's
 * list of changes turned into one batch of commands (domain/pagina_prose.hpp),
 * dispatched through the one door, so a page typed here replays headless.
 *
 * A document is not the Builder: no canvas, no grid, no palette. A WEBSITE is
 * (2026-12-22): the rail lists them, and one opened is the Builder's own windows
 * under Pagina's strip (ui/pagina_site.cpp). */
#include "app/app_internal.hpp"
#include "domain/date_query.hpp" // local_stamp
#include "domain/page_templates.hpp"
#include "domain/pagina.hpp"
#include "domain/pagina_prose.hpp"
#include "render/pagina_html.hpp" // Copy as text: the export, private, plain

#include <algorithm>

namespace pg = hormiga::pagina;

using hormiga::pagina_index;
using hormiga::pagina_paras;

/* A new document from the `tpl`th of pagina::document_templates(), opened;
 * its name, or "" when the core refused it. The page that was open is the
 * caller's to write first. */
std::string HormigaApp::pagina_new(const std::string& title_in, int tpl) {
    const auto offered = pg::document_templates();
    if (offered.empty()) return {};
    const std::string title = title_in.empty() ? "Untitled" : title_in;
    std::string name = hormiga::naming::slug(title);
    name = name.empty() ? mint_name("doc") : hormiga::naming::unique(scene, name, {}, device_tag());
    std::set<std::string> minted;
    int next = 1;
    auto mint = [&] {
        for (;;) {
            std::string n = mint_name("para", next++);
            if (minted.insert(n).second) return n;
        }
    };
    const auto cmds =
        pg::new_document(scene, name, title, *offered[(std::size_t)std::clamp(tpl, 0, (int)offered.size() - 1)], mint);
    if (cmds.empty()) return {};
    if (scene.mantle != kDataMantle) dispatch_and_reproject(std::string("use ") + kDataMantle);
    if (!dispatch_and_reproject(maiz::compile_commit(cmds)).ok) return {};
    pagina_open(name);
    return name;
}

void HormigaApp::pagina_open(const std::string& doc) {
    pagina_index(pagina, scene, (long long)model_gen);
    pagina.doc = doc;
    pagina.st.load(pg::blocks_of(scene, pagina_paras(pagina, scene, doc)));
    pagina.checked_gen = (long long)model_gen;
    pagina.title_for.clear();
    pagina.error.clear();
}

/* The page's changes as one batch; true when there was nothing to write or the
 * core took it. A refused batch leaves the page as it is, still to be written. */
bool HormigaApp::pagina_commit() {
    if (pagina.doc.empty() || !scene.find(pagina.doc)) return false;
    pagina_index(pagina, scene, (long long)model_gen);
    const auto changes = maiz::prose_changes(pagina.st);
    if (changes.empty()) {
        pagina.st.clear_dirty();
        return true;
    }
    std::set<std::string> minted;
    int next = 1;
    auto mint = [&] {
        for (;;) {
            std::string n = mint_name("para", next++);
            if (minted.insert(n).second) return n;
        }
    };
    const pg::Commit c = pg::commit(scene, pagina.doc, pagina_paras(pagina, scene, pagina.doc), changes,
                                    pagina.st.save(), mint, hormiga::local_stamp());
    if (!c.commands.empty()) {
        if (scene.mantle != kDataMantle) dispatch_and_reproject(std::string("use ") + kDataMantle);
        const maiz::Result r =
            dispatch_and_reproject(c.commands.size() == 1 ? c.commands.front() : maiz::compile_commit(c.commands));
        if (!r.ok) {
            pagina.error = "Not saved: " + r.text();
            return false;
        }
    }
    pg::committed(pagina.st, c); // made blocks, and any whose name was taken, carry their names
    // compare with the store on the next frame and follow it where it differs:
    // a to-do given a chip to a task already done reads as ticked, because the
    // task is the truth, not the box
    pagina.checked_gen = -1;
    pagina.error.clear();
    return true;
}

void HormigaApp::draw_pagina_body() {
    if (hormiga::pagina_site_frame(*this)) return; // a website is open: the Builder, under Pagina's strip (ui/pagina_site.cpp)
    pagina_index(pagina, scene, (long long)model_gen);
    // before another page opens: this one's title and paragraphs are written,
    // and a page the core refused stays open with its error (review swarm,
    // 2026-12-18: switching once dropped a refused page's edits)
    auto leave = [this] {
        const maiz::SceneNode* d = pagina.doc.empty() ? nullptr : scene.find(pagina.doc);
        if (d && pagina.title_for == d->name && pagina.title != hormiga::field_value(*d, "title"))
            dispatch_and_reproject(pg::set_field(d->name, "title", pagina.title));
        return !pagina.st.dirty || pagina_commit();
    };

    // ── the rail: documents, and a new one from a template ──────────────────
    ImGui::BeginChild("pagina-rail", ImVec2(220, 0), ImGuiChildFlags_Borders);
    if (ImGui::Button(ICON_FA_SQUARE_PLUS " New document", ImVec2(-1, 0))) ImGui::OpenPopup("pagina-new");
    if (ImGui::BeginPopup("pagina-new")) {
        const std::vector<const pg::Template*> offered = pg::document_templates();
        pagina.new_template = std::clamp(pagina.new_template, 0, (int)offered.size() - 1);
        ImGui::SetNextItemWidth(260);
        ImGui::InputTextWithHint("##pagina-new-title", "Title", pagina.new_title, sizeof pagina.new_title);
        for (int i = 0; i < (int)offered.size(); ++i) {
            if (ImGui::RadioButton(offered[(std::size_t)i]->label, pagina.new_template == i)) pagina.new_template = i;
            ImGui::SameLine();
            ImGui::TextDisabled("%s", offered[(std::size_t)i]->blurb);
        }
        ImGui::TextDisabled("A website: New website, below.");
        if (ImGui::Button("Make it") && leave() && !pagina_new(pagina.new_title, pagina.new_template).empty()) {
            pagina.new_title[0] = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    hormiga::pagina_websites_rail(*this, leave); // New website, and the websites (ui/pagina_site.cpp)
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##pagina-search", kSearchHint, pagina.search, sizeof pagina.search);
    ImGui::Separator();
    // filtered once per search or model change, and only the rows in view drawn
    const std::vector<std::size_t>& shown = hormiga::pagina_shown(pagina, scene);
    std::string open_next; // switched to after the list: opening one rebuilds it
    ImGuiListClipper clip;
    clip.Begin((int)shown.size());
    while (clip.Step())
        for (int row = clip.DisplayStart; row < clip.DisplayEnd; ++row) {
            const maiz::SceneNode& d = scene.nodes[shown[(std::size_t)row]];
            ImGui::PushID(d.name.c_str());
            if (ImGui::Selectable(pg::title_of(d).c_str(), d.name == pagina.doc) && d.name != pagina.doc) open_next = d.name;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", pg::template_of(d).label);
            ImGui::PopID();
        }
    clip.End();
    if (pagina.docs.empty()) ImGui::TextDisabled("No documents yet.");
    if (!open_next.empty() && leave()) pagina_open(open_next);
    ImGui::EndChild();
    ImGui::SameLine();

    ImGui::BeginChild("pagina-page", ImVec2(0, 0));
    draw_pagina_page(false);
    ImGui::EndChild();
}

/* THE PAGE: the title, the roles, the paragraphs. The desktop draws it beside
 * its rail; the phone (phone/phone_pagina.cpp) draws it as a screen, with no
 * toolbar, and opens what a tap on a chip or a role names (`pagina.clicked`). */
void HormigaApp::draw_pagina_page(bool phone) {
    pagina_index(pagina, scene, (long long)model_gen);
    // what a chip looks like: the rune it points at, read every frame
    if (!pagina.registry_ready) {
        pagina.registry.add(pg::kChipAtom, [this](const maiz::ProseAtom& a) {
            maiz::ProseAtomLook l;
            const auto [ref, as] = pg::chip_value(a.value);
            if (const maiz::SceneNode* n = scene.find(ref)) {
                l.label = pg::title_of(*n);
                if (n->has_color) l.bg = n->rgb;
                l.tooltip = n->label + " \xc2\xb7 " + n->name + "  (click: select it)";
            } else {
                l.label = ref + " (gone)";
                l.bg = 0x5a5a5a;
                l.tooltip = "Nothing is called " + ref + " any more; it may be in the trash.";
            }
            return l;
        });
        pagina.registry.add(pg::kUrlAtom, [](const maiz::ProseAtom& a) {
            maiz::ProseAtomLook l;
            const pg::Span s = pg::span_of({"", {}, pg::kUrlAtom, a.value});
            l.label = s.text.empty() ? s.url : s.text;
            l.bg = 0x35506b;
            l.tooltip = s.url;
            return l;
        });
        pagina.registry_ready = true;
    }

    const maiz::SceneNode* doc = pagina.doc.empty() ? nullptr : scene.find(pagina.doc);
    if (!doc) {
        if (!pagina.doc.empty()) pagina.doc.clear(); // deleted elsewhere
        ImGui::TextDisabled(phone ? "This document was removed, here or on another device."
                                  : "Open a document on the left, or make a new one.");
        return;
    }

    // someone else changed it (another device, the console, an agent): a page
    // with nothing unwritten follows the store; one being written keeps going,
    // and its commit sets the paragraphs it changed (Q171: per paragraph)
    if (pagina.checked_gen != (long long)model_gen) {
        pagina.checked_gen = (long long)model_gen;
        if (!pagina.st.dirty) {
            const auto stored = pg::blocks_of(scene, pagina_paras(pagina, scene, pagina.doc));
            maiz::ProseEditorState t;
            t.load(stored);
            if (t.save() != pagina.st.base) {
                const maiz::ProsePos caret = pagina.st.caret;
                pagina.st.load(stored);
                pagina.st.caret = pagina.st.anchor = caret; // the editor clamps it
            }
        }
    }

    // a phone whose keyboard is up is writing: the page gets the screen, and
    // the title and roles come back when the caret leaves it
    const bool writing = phone && pagina.st.focused;

    // the title, written when the field is left
    if (pagina.title_for != doc->name) {
        std::snprintf(pagina.title, sizeof pagina.title, "%s", hormiga::field_value(*doc, "title").c_str());
        pagina.title_for = doc->name;
    }
    if (!writing) {
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##pagina-title", "Title", pagina.title, sizeof pagina.title);
        if (ImGui::IsItemDeactivatedAfterEdit() && pagina.title != hormiga::field_value(*doc, "title"))
            dispatch_and_reproject(pg::set_field(doc->name, "title", pagina.title));
        doc = scene.find(pagina.doc);
        if (!doc) return;
    }

    // the template's roles: header lines, each an edge from the document
    const pg::Template& tpl = pg::template_of(*doc);
    for (const pg::Role& role : tpl.roles) {
        if (writing) break;
        ImGui::PushID(role.relation);
        ImGui::TextDisabled("%s:", role.label);
        std::vector<std::string> have;
        for (const std::size_t wi : scene.wires_at(doc->name)) {
            const maiz::SceneWire& w = scene.wires[wi];
            if (w.from == doc->name && w.relation == role.relation) have.push_back(w.to);
        }
        for (const std::string& r : have) {
            ImGui::SameLine();
            const maiz::SceneNode* n = scene.find(r);
            // a desktop takes it off here; a phone opens its card (no hover to warn first)
            const std::string label = (n ? pg::title_of(*n) : r) + (phone ? "" : " " ICON_FA_XMARK);
            ImGui::PushID(r.c_str());
            if (ImGui::SmallButton(label.c_str())) {
                if (phone) pagina.clicked = r;
                else dispatch_and_reproject("unlink " + doc->name + " " + r + " --relation " + role.relation);
            }
            if (!phone && ImGui::IsItemHovered())
                ImGui::SetTooltip("Take %s off this document", n ? pg::title_of(*n).c_str() : r.c_str());
            ImGui::PopID();
        }
        if (role.many || have.empty()) {
            ImGui::SameLine();
            if (ImGui::SmallButton(ICON_FA_PLUS)) {
                pagina.role_for = role.relation;
                pagina.role_query[0] = 0;
                ImGui::OpenPopup("role-pick");
            }
        }
        if (ImGui::BeginPopup("role-pick")) {
            ImGui::SetNextItemWidth(240);
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::InputTextWithHint("##q", "Type a name", pagina.role_query, sizeof pagina.role_query);
            for (const maiz::SceneNode* n : pg::picks(pagina.picks, scene, pagina.role_query, doc->name, 12)) {
                if (role.glyph && *role.glyph && n->glyph != role.glyph) continue;
                ImGui::PushID(n->name.c_str()); // two people may share a name
                if (ImGui::Selectable(pg::title_of(*n).c_str())) {
                    std::vector<std::string> c;
                    if (!role.many)
                        for (const std::string& r : have) c.push_back("unlink " + doc->name + " " + r + " --relation " + role.relation);
                    c.push_back("link " + doc->name + " " + n->name + " --relation " + role.relation);
                    dispatch_and_reproject(c.size() == 1 ? c.front() : maiz::compile_commit(c));
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s \xc2\xb7 %s", n->label.c_str(), n->name.c_str());
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }

    // the toolbar: what the keys already do, for whoever does not know them.
    // A button takes the focus, so what was typed is written first, then the
    // button's change as its own step, and the caret goes back to the page.
    {
        maiz::ProseEditorState& st = pagina.st;
        const std::size_t bi = std::min(st.caret.block, st.blocks.empty() ? 0 : st.blocks.size() - 1);
        const std::string style = st.blocks.empty() ? "p" : st.blocks[bi].style;
        uint8_t on = st.typing_set ? st.typing_marks : 0; // the marks typing would get
        if (!st.typing_set && !st.blocks.empty()) {
            const auto& cells = st.blocks[bi].cells;
            const std::size_t at = std::min(st.caret.at, cells.size());
            if (at > 0) on = cells[at - 1].marks;
            else if (!cells.empty()) on = cells[0].marks;
        }
        auto tool = [&](const char* id, const char* icon, const char* tip, bool active, auto&& act) {
            ImGui::PushID(id);
            if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            const bool hit = ImGui::SmallButton(icon);
            if (active) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
            ImGui::PopID();
            ImGui::SameLine();
            if (hit && !st.blocks.empty()) {
                act();
                pagina_commit();
                st.want_focus = true;
            }
        };
        struct S { const char* style; const char* icon; const char* tip; };
        static const S styles[] = {
            {"p", ICON_FA_PARAGRAPH, "Text"},
            {"h1", ICON_FA_HEADING "1", "Heading"},
            {"h2", ICON_FA_HEADING "2", "Subheading"},
            {"h3", ICON_FA_HEADING "3", "Small heading"},
            {"li", ICON_FA_LIST_UL, "Bulleted list"},
            {"ol", ICON_FA_LIST_OL, "Numbered list"},
            {"todo", ICON_FA_SQUARE_CHECK, "To-do (a chip to a task ticks the task)"},
            {"quote", ICON_FA_QUOTE_LEFT, "Quote"},
            {"code", ICON_FA_FILE_LINES, "Code block"},
        };
        // a phone's width holds the styles a person writes with most, and bold
        // and italic (the concept's phone: no toolbar of everything)
        for (const S& s : styles)
            if (!phone || s.style == std::string("p") || s.style == std::string("h2") || s.style == std::string("li") ||
                s.style == std::string("todo"))
                tool(s.style, s.icon, s.tip, style == s.style, [&] { maiz::prose_set_style(st, s.style); });
        ImGui::TextDisabled("|");
        ImGui::SameLine();
        struct M { uint8_t bit; const char* icon; const char* tip; };
        static const M marks[] = {
            {maiz::kProseBold, ICON_FA_BOLD, "Bold (Ctrl+B)"},
            {maiz::kProseItalic, ICON_FA_ITALIC, "Italic (Ctrl+I)"},
            {maiz::kProseStrike, ICON_FA_STRIKETHROUGH, "Strike through (Ctrl+Shift+X)"},
            {maiz::kProseCode, ICON_FA_CODE, "Code (Ctrl+E)"},
        };
        for (const M& m : marks)
            if (!phone || m.bit == maiz::kProseBold || m.bit == maiz::kProseItalic)
                tool(m.tip, m.icon, m.tip, (on & m.bit) != 0, [&] { maiz::prose_toggle_mark(st, m.bit); });
        if (!phone) {
            ImGui::TextDisabled("|");
            ImGui::SameLine();
            tool("out", ICON_FA_OUTDENT, "Less indent (Shift+Tab)", false, [&] { maiz::prose_indent(st, -1); });
            tool("in", ICON_FA_INDENT, "More indent (Tab)", false, [&] { maiz::prose_indent(st, +1); });
        }
        ImGui::NewLine();
    }

    // a strip: what is unwritten, what was refused, and the page as text
    if (pagina.st.dirty && !phone) {
        ImGui::TextDisabled(ICON_FA_PEN " editing (written when you click away, or Ctrl+Enter)");
        ImGui::SameLine();
    }
    if (!pagina.error.empty()) {
        ImGui::TextColored(ImVec4(0.9f, 0.45f, 0.35f, 1), "%s", pagina.error.c_str());
        ImGui::SameLine();
    }
    if (!phone && ImGui::SmallButton(ICON_FA_COPY " Copy as text")) {
        // the export, for this person: private, plain (render/pagina_html.hpp)
        hormiga::chips::Options o;
        o.modality = hormiga::chips::Modality::Plain;
        o.audience = hormiga::chips::Audience::Private;
        const auto paras = pagina_paras(pagina, scene, pagina.doc);
        ImGui::SetClipboardText(hormiga::pagina_html::render(scene, pagina.doc, o, &paras).text.c_str());
    }
    ImGui::Separator();

    // the paragraphs
    maiz::ProseEditorOptions opts;
    opts.registry = &pagina.registry;
    opts.marks = pg::kProseMarks; // a paragraph keeps no underline
    if (mono_font) opts.fonts.mono = mono_font;
    const std::string self = pagina.doc;
    opts.complete = [this, self](std::string_view q) {
        std::vector<maiz::ProseCompletion> out;
        for (const maiz::SceneNode* n : pg::picks(pagina.picks, scene, q, self))
            out.push_back({pg::title_of(*n), n->label, {pg::kChipAtom, n->name}});
        return out;
    };
    opts.atom_text = [this](const maiz::ProseAtom& a) {
        if (a.kind == pg::kUrlAtom) return pg::span_of({"", {}, pg::kUrlAtom, a.value}).url;
        const maiz::SceneNode* n = scene.find(pg::chip_value(a.value).first);
        return n ? pg::title_of(*n) : pg::chip_value(a.value).first;
    };
    const maiz::ProseEditorIO io = maiz::prose_editor("pagina-editor", pagina.st, opts, 0, 0);
    if (io.clicked && io.clicked_atom.kind == pg::kChipAtom) {
        const std::string ref = pg::chip_value(io.clicked_atom.value).first;
        if (scene.find(ref)) {
            if (phone) pagina.clicked = ref; // the phone opens its card
            else ed.selection = {ref};       // the inspector shows it
        }
    }
    if (io.commit) pagina_commit();
}
