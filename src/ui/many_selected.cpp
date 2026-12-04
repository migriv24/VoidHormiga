/* ui/many_selected.cpp — several selected, one panel, and the bulk edits it
 * offers (split out of ui/widgets.cpp 2026-12-03, when the bulk-editing engine,
 * domain/bulk.hpp, grew it past that file's budget). */
#include "app/app_internal.hpp"
#include "domain/bulk.hpp" // the bulk-operation engine (plan §6, §12)

#include <algorithm>

/* SEVERAL SELECTED, ONE PANEL (2026-11-17; okf/concepts/platform/conventions.md).
 * Every list selects several the same way, so every detail pane shows several
 * the same way: how many, which, and what can be done to all of them at once,
 * each as ONE batch (one undo). A tab adds its own actions under it (the map:
 * colour, icon, remove from the map). False, and nothing drawn, when fewer
 * than two are selected. */
bool HormigaApp::draw_many_selected() {
    if (ed.selection.size() < 2) return false;
    ImGui::Text("%d selected", (int)ed.selection.size());
    ImGui::SameLine();
    if (ImGui::SmallButton("deselect all")) ed.selection.clear();
    if (ed.selection.empty()) return true;
    ImGui::BeginChild("##many", ImVec2(0, std::min(140.0f, ImGui::GetTextLineHeightWithSpacing() * (float)(ed.selection.size() + 1))),
                      ImGuiChildFlags_Borders);
    ImGuiListClipper clip;
    clip.Begin((int)ed.selection.size());
    while (clip.Step())
        for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i) {
            const std::string& nm = ed.selection[(size_t)i];
            const maiz::SceneNode* n = scene.find(nm);
            ImGui::BulletText("%s%s", n ? rune_title(*n).c_str() : nm.c_str(), n ? ("  (" + n->glyph + ")").c_str() : "");
        }
    ImGui::EndChild();
    ImGui::TextDisabled("to all of them:");
    static char tag_buf[64] = {};
    if (const std::string t = tag_picker("##manytag", tag_buf, sizeof tag_buf, "tag all selected..."); !t.empty()) {
        hormiga::bulk::BulkOp op;
        op.op = hormiga::bulk::Op::TagAdd;
        op.payload = t;
        op.targets = ed.selection;
        const hormiga::bulk::BulkPlan plan = hormiga::bulk::compile(op, scene);
        for (const auto& s : plan.skip) log.push_back({"warn", "bulk", s.target + ": " + s.reason});
        if (!plan.commands.empty()) pending_cmds.push_back(maiz::compile_commit(plan.commands));
        toast(std::to_string(plan.changed()) + " tagged" +
              (plan.skip.empty() ? "" : " - " + std::to_string(plan.skip.size()) + " skipped"));
    }
    if (ImGui::Button(ICON_FA_TRASH "  Delete all selected")) {
        hormiga::bulk::BulkOp op;
        op.op = hormiga::bulk::Op::Delete;
        op.targets = ed.selection;
        const hormiga::bulk::BulkPlan plan = hormiga::bulk::compile(op, scene);
        if (!plan.commands.empty()) pending_cmds.push_back(maiz::compile_commit(plan.commands));
        toast("deleted " + std::to_string(plan.changed()) + " - undo brings them back");
        ed.selection.clear();
    }

    /* ── a shared field, when every target declares the same key (plan §4/§6).
     * The key list is the intersection of the selection's declared fields, minus
     * the refused (internal-class and machinery) set; a field only some targets
     * have is simply not offered, so the engine's per-target skip never has to
     * fire for a divergent key. ─────────────────────────────────────────── */
    std::vector<std::string> shared;
    if (const maiz::SceneNode* first = scene.find(ed.selection.front()))
        for (const auto& f : first->fields)
            if (!hormiga::bulk::refused_field(f.key)) shared.push_back(f.key);
    for (const auto& nm : ed.selection) {
        const maiz::SceneNode* n = scene.find(nm);
        if (!n) { shared.clear(); break; }
        std::vector<std::string> keep;
        for (const auto& k : shared) {
            bool has = false;
            for (const auto& f : n->fields)
                if (f.key == k) { has = true; break; }
            if (has && !hormiga::bulk::refused_field(k)) keep.push_back(k);
        }
        shared = std::move(keep);
    }
    std::sort(shared.begin(), shared.end());
    shared.erase(std::unique(shared.begin(), shared.end()), shared.end());

    auto apply_bulk = [&](hormiga::bulk::BulkOp op, const std::string& done) {
        op.targets = ed.selection;
        const hormiga::bulk::BulkPlan plan = hormiga::bulk::compile(op, scene);
        for (const auto& s : plan.skip) log.push_back({"warn", "bulk", s.target + ": " + s.reason});
        if (!plan.commands.empty()) pending_cmds.push_back(maiz::compile_commit(plan.commands));
        toast(std::to_string(plan.changed()) + " " + done +
              (plan.skip.empty() ? "" : " - " + std::to_string(plan.skip.size()) + " skipped"));
    };

    if (!shared.empty()) {
        ImGui::TextDisabled("edit a shared field:");
        static int field_idx = 0;
        if (field_idx >= (int)shared.size()) field_idx = 0;
        ImGui::SetNextItemWidth(180.0f);
        if (ImGui::BeginCombo("##bulkfield", shared[(size_t)field_idx].c_str())) {
            for (int i = 0; i < (int)shared.size(); ++i)
                if (ImGui::Selectable(shared[(size_t)i].c_str(), i == field_idx)) field_idx = i;
            ImGui::EndCombo();
        }
        static char field_value_buf[256] = {};
        ImGui::SetNextItemWidth(180.0f);
        ImGui::InputTextWithHint("##bulkfieldvalue", "value (empty = clear)", field_value_buf,
                                 sizeof field_value_buf);
        ImGui::SameLine();
        if (ImGui::SmallButton("Set")) {
            hormiga::bulk::BulkOp op;
            op.op = hormiga::bulk::Op::FieldSet;
            op.payload = shared[(size_t)field_idx];
            op.value = field_value_buf;
            apply_bulk(std::move(op), "updated");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear")) {
            hormiga::bulk::BulkOp op;
            op.op = hormiga::bulk::Op::FieldClear;
            op.payload = shared[(size_t)field_idx];
            apply_bulk(std::move(op), "cleared");
        }
    }

    ImGui::TextDisabled("style widgets:");
    if (ImGui::SmallButton("Color all")) ImGui::OpenPopup("##bulkcolor");
    ImGui::SameLine();
    if (ImGui::SmallButton("Icon all")) ImGui::OpenPopup("##bulkicon");
    if (ImGui::BeginPopup("##bulkcolor")) {
        for (const auto& c : kMarkerColors) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(c.col));
            const bool pick = ImGui::MenuItem(c.tag);
            ImGui::PopStyleColor();
            if (pick) {
                hormiga::bulk::BulkOp op;
                op.op = hormiga::bulk::Op::TagSwap;
                op.payload = std::string("color:") + c.tag;
                apply_bulk(std::move(op), "colored");
            }
        }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopup("##bulkicon")) {
        for (const auto& ic : kMarkerIcons) {
            const std::string lbl = std::string(ic.glyph) + "  " + ic.label;
            if (ImGui::MenuItem(lbl.c_str())) {
                hormiga::bulk::BulkOp op;
                op.op = hormiga::bulk::Op::TagSwap;
                op.payload = std::string("icon:") + ic.tag;
                apply_bulk(std::move(op), "re-iconed");
            }
        }
        ImGui::EndPopup();
    }
    return true;
}

