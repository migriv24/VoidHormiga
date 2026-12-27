/* desk/deskmaps.cpp — HORMIGA MAPS ON A DESKTOP, as its own app (2026-12-24;
 * okf/concepts/sections/gis/drafting.md, "Where it runs").
 *
 * The author asked for the map as a drafting table: box select by overlap,
 * keys for the tools, labels that turn, units and typed sizes, pictures. All
 * of that is the full application's desktop map (ui/map*.cpp), so on a
 * computer `voidhormiga-maps` (and `--app maps`) now opens THAT map, filling
 * its own window under a menu that holds the database, instead of the phone's
 * touch map in a phone-shaped window. `--phone` still plays the phone's Maps.
 * Like Hormiga Calendar and Pagina it works in a cache of its own and takes
 * turns with the other apps through the .miga. */
#include "app/app_internal.hpp"
#include "platform/app_settings.hpp"
#include "app/lan_share.hpp"     // LanRuntime: who else is here
#include "rancho/authority.hpp" // cache_state: did another app change the .miga?
#include "ui/map_draft.hpp"      // the map's keys, for Help

namespace fs = std::filesystem;

namespace {
struct DeskMaps {
    bool was_focused = true;
    bool keys_open = false;
};
DeskMaps& desk() {
    static DeskMaps d;
    return d;
}
} // namespace

void HormigaApp::enable_desk_maps() {
    draft.desk = true;
    phone_flavor = hormiga::phone::Flavor::Maps; // Maps' own colour (apply_theme, app_palette)
    if (ImGui::GetCurrentContext()) apply_theme();
}

void HormigaApp::desk_maps_frame() {
    DeskMaps& d = desk();
    ImGuiIO& io = ImGui::GetIO();

    // ── keys: Ctrl+S saves, Ctrl+Q quits, Ctrl+Z / Ctrl+Y undo and redo (never while typing) ──
    if (io.KeyCtrl && !io.KeyAlt) {
        if (ImGui::IsKeyPressed(ImGuiKey_S, false)) save_database(!cur_miga.empty());
        else if (ImGui::IsKeyPressed(ImGuiKey_Q, false) && on_quit) on_quit();
        else if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Z, false))
            dispatch_and_reproject(io.KeyShift ? "redo" : "undo");
        else if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Y, false))
            dispatch_and_reproject("redo");
    }

    // ── the menu: the database, then the map ────────────────────────────────
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Maps")) {
            ImGui::TextDisabled("%s", cur_miga.empty() ? "a new database (not saved yet)"
                                                       : fs::path(cur_miga).filename().string().c_str());
            if (ImGui::MenuItem("New database")) run_busy("Creating a new database…", [this] { new_database(); });
            if (ImGui::MenuItem("Open database...") && on_pick_file) {
                const std::string p = on_pick_file("");
                if (!p.empty()) begin_open_database(p);
            }
            if (ImGui::BeginMenu("Recent databases")) {
                const auto recent = hormiga::app_settings::load().recent;
                if (recent.empty()) ImGui::MenuItem("(none yet)", nullptr, false, false);
                for (const auto& r : recent) {
                    const bool here = r == cur_miga;
                    if (ImGui::MenuItem(fs::path(r).filename().string().c_str(), here ? "open" : nullptr, false, !here))
                        begin_open_database(r);
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", r.c_str());
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save", "Ctrl+S")) save_database(!cur_miga.empty());
            if (ImGui::MenuItem("Save to folder...") && on_pick_folder) {
                const std::string dir = on_pick_folder();
                if (!dir.empty()) {
                    const std::string err = move_database_to(dir);
                    toast(err.empty() ? "Saved in " + dir : err, !err.empty());
                }
            }
            if (ImGui::MenuItem("Save as a copy...") && on_save_file) {
                const std::string p =
                    on_save_file(cur_miga.empty() ? "my-maps.miga" : fs::path(cur_miga).filename().string());
                if (!p.empty()) run_busy("Saving database…", [this, p] { save_database_as(p, true); });
            }
            if (ImGui::MenuItem("Databases...")) win_databases = true;
            ImGui::SeparatorText("Sharing");
            if (ImGui::MenuItem("Share this database...")) win_share = true;
            if (ImGui::MenuItem("Join a shared database...")) win_discover = true;
            if (ImGui::MenuItem("Profile...")) win_profile = true;
            ImGui::Separator();
            if (ImGui::MenuItem("Quit", "Ctrl+Q") && on_quit) on_quit();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo the last change", "Ctrl+Z")) dispatch_and_reproject("undo");
            if (ImGui::MenuItem("Redo", "Ctrl+Y")) dispatch_and_reproject("redo");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("Keys on the map")) d.keys_open = true;
            ImGui::EndMenu();
        }
        LanRuntime::draw_presence_strip(*this); // who else is here, as Hormiga's menu bar shows them
        ImGui::EndMainMenuBar();
    }

    // ── the map, filling the window: the full application's, docks and all ───
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##maps-desk", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    draw_map_section();
    ImGui::End();

    if (d.keys_open) {
        ImGui::SetNextWindowSize(ImVec2(460, 0), ImGuiCond_Appearing);
        if (ImGui::Begin("Keys on the map##maps", &d.keys_open, ImGuiWindowFlags_NoCollapse)) {
            hormiga::MapDraft::keys_table();
            ImGui::Separator();
            ImGui::TextUnformatted("Ctrl+S");
            ImGui::SameLine(150);
            ImGui::TextDisabled("save the database");
            ImGui::TextUnformatted("Ctrl+Z / Ctrl+Y");
            ImGui::SameLine(150);
            ImGui::TextDisabled("undo, redo");
        }
        ImGui::End();
    }

    // the desktop's own windows and what every frame needs
    draw_rule_editor(); // a layer's rules (the Layers window opens it)
    draw_namer();       // names a shape the moment it is drawn
    draw_databases();
    draw_share_window(); // also ticks the LAN: members' changes arrive through it
    draw_vault_modal();
    updates_drain();
    devices_frame();
    draw_update_modal();
    draw_job_overlay();
    draw_busy_overlay();
    draw_toasts();

    /* TAKING TURNS THROUGH THE .miga, as Hormiga Calendar and Pagina do:
     * leaving the front writes what changed here, unless another app changed
     * the file meanwhile; coming back reads it again, or merges. */
    const bool focused = !io.AppFocusLost;
    if (focused != d.was_focused) {
        d.was_focused = focused;
        if (focused) {
            resumed();
        } else if (!cur_miga.empty() && !wc.cache.empty() && wc.ahead && !busy.running()) {
            const rancho::CacheState st = rancho::cache_state(wc.cache);
            if (st != rancho::CacheState::Stale && st != rancho::CacheState::Diverged) save_database(true);
        }
    }
}
