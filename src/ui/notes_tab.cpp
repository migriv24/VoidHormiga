/* ui/notes_tab.cpp — the desktop's Notes tab. Split out of ui/data.cpp on
 * 2026-11-30, when notes became a workspace of their own (Hormiga Notes): the
 * tab now also opens today's note and lists what links to a note, and the
 * phone's Notes screen is phone/phone_notes.cpp. What a note's text MEANS is
 * domain/notes.hpp; the batches that write it, app/notes_app.cpp. */
#include "app/app_internal.hpp"
#include "app/lan_share.hpp"    // the private tag
#include "domain/date_query.hpp" // today_days
#include "domain/notes.hpp"      // links, daily notes

// ── Notes (author 2026-08-03): a bare-bones dedicated tab. A list of `note`
// runes + a plain text editor — deliberately minimal; the real Notes engine
// (markdown/Obsidian interop, Allomone text mechanics, "note → newsletter") is
// a far-future build (Q22). Everything is still a dispatcher command. ────────
void HormigaApp::draw_notes_body() {
    // the Antfarm says which tag keeps a note on this computer (lan-sharing.md §7)
    // once per change (share_settings_now): projecting the Antfarm every frame cost ~5 ms (lan_share.cpp)
    const auto& share = share_settings_now();
    const std::string private_tag = share.private_tags.empty() ? "private" : share.private_tags.front();
    auto notes_private_tag = [&private_tag] { return private_tag; };
    // top: name search + the SAME tag-filter builder as the Data tab (author
    // 2026-08-03: notes get tags + filter searching too)
    ImGui::SetNextItemWidth(160);
    ImGui::InputTextWithHint("##notesearch", kSearchHint, notes_search,
                             sizeof notes_search);
    ImGui::SameLine();
    if (ImGui::SmallButton("clear")) {
        notes_search[0] = 0;
        notes_filter_terms.clear();
        notes_filter_expr[0] = 0;
    }
    draw_tag_filter("notes", notes_filter_terms, notes_filter_join,
                    notes_filter_expr, sizeof notes_filter_expr, notes_filter_add,
                    sizeof notes_filter_add);
    ImGui::Separator();

    // left: the filtered note list + create
    ImGui::BeginChild("notes-list", ImVec2(190, 0), ImGuiChildFlags_Borders);
    maiz::presence_focus_if_active(surfaces, "list:notes");
    if (ImGui::Button(ICON_FA_SQUARE_PLUS " New note", ImVec2(-1, 0)))
        new_rune("note");
    // TODAY'S NOTE (2026-11-30, Hormiga Notes): made from the daily template once
    if (ImGui::Button(ICON_FA_CALENDAR_DAY " Today's note", ImVec2(-1, 0))) {
        const hormiga::notes::Day d = hormiga::notes::day_from_days(hormiga::today_days());
        if (const std::string made = note_daily(d.y, d.m, d.d, true); !made.empty()) {
            ed.selection = {made};
            ImGui::EndChild();
            return; // the list was drawn from the projection that just changed
        }
    }
    ImGui::Separator();
    std::vector<const maiz::SceneNode*> listed;
    for (const auto& n : scene.nodes) {
        if (n.glyph != "note") continue;
        if (!search_match(n, notes_search) && !contains_ci(hormiga::temper::field_value(n, "text"), notes_search))
            continue;
        if (!maiz::node_matches(notes_filter_expr, n)) continue;
        listed.push_back(&n);
    }
    const int shown = (int)listed.size();
    maiz::ListSelect ls; // every list selects the same way (okf/concepts/platform/conventions.md)
    ls.begin(ed.selection, (long)listed.size(), [&listed](long i) { return listed[(size_t)i]->name; });
    for (long i = 0; i < (long)listed.size(); ++i) {
        const maiz::SceneNode& n = *listed[(size_t)i];
        const bool priv = std::find(n.tags.begin(), n.tags.end(), notes_private_tag()) != n.tags.end();
        // listed by its NAME (or first line), not its handle (2026-10-05)
        ImGui::Selectable(((priv ? ICON_FA_LOCK " " : "") + marker_caption(n) + "##" + n.name).c_str(),
                          ls.item(i, n.name));
        maiz::presence_item(surfaces, roster, net_settings.show, "list:notes", n.id,
                            maiz::Mark::Badge, share_now && !share_now(n));
    }
    ls.end();
    delete_selected_on_key(); // Delete: what is selected, one batch (conventions.md)
    if (shown == 0)
        ImGui::TextDisabled(notes_search[0] || notes_filter_expr[0]
                                ? "no notes match"
                                : "no notes yet");
    ImGui::EndChild();

    // right: the selected note's tags + text
    ImGui::SameLine();
    ImGui::BeginChild("notes-edit", ImVec2(0, 0));
    const maiz::SceneNode* sel =
        ed.selection.empty() ? nullptr : scene.find(ed.selection.front());
    if (!sel || sel->glyph != "note") {
        ImGui::TextDisabled("select a note on the left, or press + New note");
    } else {
        /* THE NOTE'S NAME IS EDITABLE HERE (2026-09-02). It was `TextDisabled`,
         * and `draw_data_body` -- the only place with a rename box -- skips
         * `note` runes because notes have this tab. So a note was the one kind
         * of rune that could not be renamed, which is what the author reported.
         * One control, in widgets.cpp, for both. */
        if (rune_rename_control(*sel, 220)) {
            ImGui::EndChild();
            return; // sel points at the old projection - bail cleanly
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(note)");
        // its NAME (author, 2026-10-05): what the list, the map and search call
        // it; blank, the first line stands in. The handle above stays the handle.
        for (const auto& fl : sel->fields)
            if (fl.key == "title") {
                ImGui::SetNextItemWidth(-1);
                maiz::WidgetContext wctx{scene, pending_cmds, std::string(), 0.0f};
                maiz::widget_field(wctx, widgets, *sel, fl);
            }
        /* PRIVATE OR SHARED (2026-09-16, lan-sharing.md §7). The author: *"the
         * notes should have the option of making private and shared notes."* A
         * private note carries the Antfarm's private tag, and every share and
         * LAN sync withholds it at the seam. The command lands next frame, like
         * the tag editor's below. */
        {
            const std::string tag = notes_private_tag();
            const bool priv = std::find(sel->tags.begin(), sel->tags.end(), tag) != sel->tags.end();
            ImGui::SameLine(0, 14);
            if (ImGui::SmallButton(priv ? ICON_FA_LOCK "  Private" : ICON_FA_USERS "  Shared"))
                pending_cmds.push_back("tag " + sel->name + (priv ? " -" : " +") + tag);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", priv ? "Only on this computer - never sent when the database is shared.\n"
                                               "Click to share it with the database's members."
                                             : "Shared with everyone this database is shared with.\n"
                                               "Click to keep it on this computer only.");
        }
        /* THE SAME TAG EDITOR AS DATA, AND NOTHING DISPATCHED WHILE `sel` IS HELD
         * (2026-09-15). The author: adding `color:blue` from the suggestions
         * crashed Hormiga on Linux. This tab dispatched in two places while still
         * holding `sel`, a pointer into the projection a dispatch replaces:
         * removing a tag did it INSIDE the loop over that note's tags, and adding
         * one read `sel->name` again two lines later. Windows survived the freed
         * memory by luck; Linux did not. The editor collects commands and they
         * land next frame, the way the Data tab's always have, which also brings
         * the colon tags and the suggestions a note never showed. */
        std::vector<std::string> tag_cmds;
        draw_tag_editor(*sel, tag_cmds);
        for (auto& c : tag_cmds) pending_cmds.push_back(std::move(c));
        ImGui::Separator();
        // stage the text; commit ONE setjson on blur (handles quotes/newlines)
        if (notes_edit_for != sel->name) {
            notes_edit_for = sel->name;
            std::snprintf(notes_buf, sizeof notes_buf, "%s",
                          hormiga::temper::field_value(*sel, "text").c_str());
        }
        /* LINKED HERE (2026-11-30): what links to this note, by [[link]] or any
         * edge, one click from it. Read before the editor, which may dispatch. */
        const auto back = hormiga::notes::backlinks(scene, sel->name);
        const float foot = back.empty() ? 0.0f : ImGui::GetFrameHeightWithSpacing() * 1.6f;
        const std::string me = sel->name;
        ImGui::InputTextMultiline("##notetext", notes_buf, sizeof notes_buf,
                                  ImVec2(-1, -1 - foot));
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            // the text and its [[link]] edges, ONE undo frame (app/notes_app.cpp)
            dispatch_and_reproject(note_text_batch(me, notes_buf));
        } else if (!back.empty()) {
            ImGui::TextDisabled(ICON_FA_LINK " Linked here:");
            for (const auto& b : back) {
                const maiz::SceneNode* from = scene.find(b.from);
                if (!from) continue;
                ImGui::SameLine();
                if (ImGui::SmallButton((marker_caption(*from) + "##bl" + b.from).c_str())) {
                    const bool note = from->glyph == "note";
                    if (!note) switch_section(Data); // resets the selection: switch, then select
                    ed.selection = {b.from};
                    break; // the projection may have moved
                }
            }
        }
    }
    ImGui::EndChild();
}
