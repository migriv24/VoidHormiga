/* phone/phone_pagina.cpp — Pagina on a phone: the phone's, and Hormiga Pagina's
 * (2026-12-18, Q168; okf/concepts/sections/pagina.md, "The surfaces").
 *
 * Two routes. "list": the documents, searched by title, and the + that makes
 * one from a template. "page:<doc>": the document itself, drawn by the same
 * page the desktop draws (HormigaApp::draw_pagina_page, ui/pagina_tab.cpp), so
 * a paragraph typed here is the same batch of commands a desktop writes. The
 * phone's own keyboard types into it: the prose editor declares the caret's
 * paragraph to Void Maiz's keyboard holiday (text_input_custom). A tap on a
 * chip or a role opens that rune's card. Leaving the page writes it
 * (phone.cpp, before the screens draw). */
#include "phone/phone_ui.hpp"

#include "domain/pagina.hpp"
#include "domain/pagina_prose.hpp"

#include <cfloat>

using namespace hormiga::phone;
namespace pg = hormiga::pagina;

void HormigaApp::PhoneUi::pagina(HormigaApp& app, PhoneUi& /*ph*/, Frame& f) {
    hormiga::pagina_index(app.pagina, app.scene, (long long)app.model_gen);

    // ── a document ───────────────────────────────────────────────────────────
    if (f.route.rfind("page:", 0) == 0) {
        const std::string doc = f.route.substr(5);
        if (app.pagina.doc != doc) {
            // the page that was open is written first; one the core refused stays
            // (its error shows), and Back returns to it
            if (app.pagina.st.dirty && !app.pagina_commit()) {
                maiz::dim_wrapped(("The open page could not be written: " + app.pagina.error).c_str());
                return;
            }
            app.pagina_open(doc);
        }
        app.pagina.clicked.clear();
        app.draw_pagina_page(true);
        if (!app.pagina.clicked.empty()) { // a chip or a role: its card, once the page is written
            if (!app.pagina.st.dirty || app.pagina_commit()) f.stack->push("detail:" + app.pagina.clicked);
            app.pagina.clicked.clear();
        }
        return;
    }

    // ── the documents ────────────────────────────────────────────────────────
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##pgsearch", ICON_FA_MAGNIFYING_GLASS "  Search documents", app.pagina.search,
                             sizeof app.pagina.search);
    maiz::text_input_kind(maiz::InputKind::Search);
    const std::vector<std::size_t>& shown = hormiga::pagina_shown(app.pagina, app.scene);
    if (app.pagina.docs.empty()) {
        maiz::dim_wrapped("No documents yet. The + makes one: meeting notes, research, or a blank page.");
        return;
    }
    if (shown.empty()) maiz::dim_wrapped("No document has that in its title.");
    std::string open;
    ImGuiListClipper clip;
    clip.Begin((int)shown.size());
    while (clip.Step())
        for (int row = clip.DisplayStart; row < clip.DisplayEnd; ++row) {
            const maiz::SceneNode& d = app.scene.nodes[shown[(std::size_t)row]];
            ImGui::PushID(d.name.c_str());
            // a row a finger hits: the title, and under it what kind of document it is
            const float line = ImGui::GetTextLineHeightWithSpacing();
            const ImVec2 at = ImGui::GetCursorPos();
            if (ImGui::Selectable("##doc", false, 0, ImVec2(0, line * 2.0f + ImGui::GetStyle().FramePadding.y * 2)))
                open = d.name;
            const ImVec2 after = ImGui::GetCursorPos();
            ImGui::SetCursorPos(ImVec2(at.x + 4, at.y + ImGui::GetStyle().FramePadding.y));
            ImGui::TextUnformatted((std::string(ICON_FA_FILE_LINES "  ") + pg::title_of(d)).c_str());
            ImGui::SetCursorPosX(at.x + 4);
            ImGui::TextDisabled("%s", pg::template_of(d).label);
            ImGui::SetCursorPos(after);
            ImGui::PopID();
        }
    clip.End();
    if (!open.empty()) f.stack->push("page:" + open); // after the list: opening one rebuilds it
}

/* The +: a new document from each template a page is made from. */
void HormigaApp::PhoneUi::pagina_add(HormigaApp& app, PhoneUi& ph, Frame& f) {
    std::vector<std::string> labels;
    const auto offered = pg::document_templates();
    for (const pg::Template* t : offered) labels.push_back(t->label);
    const int pick = maiz::speed_dial("##pagina-add", ICON_FA_PLUS, labels, ph.dial_open);
    if (pick < 0) return;
    ph.dial_open = false;
    if (app.pagina.st.dirty && !app.pagina_commit()) return;
    const std::string made = app.pagina_new("", pick);
    if (!made.empty()) f.stack->push("page:" + made);
}
