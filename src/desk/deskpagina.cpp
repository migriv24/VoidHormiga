/* desk/deskpagina.cpp — HORMIGA PAGINA ON A DESKTOP, as its own app (2026-12-18,
 * Q168; okf/concepts/sections/pagina.md, "The surfaces").
 *
 * `voidhormiga-pagina` (and `--app pagina`) is the same binary as Hormiga,
 * started as Pagina: no docks, no Data tab, no Builder; the rail of documents
 * and the page, filling the window, under a menu that holds the database. The
 * page is the full application's Pagina window body (ui/pagina_tab.cpp), so
 * the two never drift. Like Hormiga Calendar's desktop window (deskcal.cpp) it
 * works in a cache of its own and takes turns with the other apps through the
 * .miga. `--phone` still plays the phone's Pagina. */
#include "app/app_internal.hpp"
#include "platform/app_settings.hpp"
#include "app/lan_share.hpp"     // LanRuntime: who else is here
#include "rancho/authority.hpp" // cache_state: did another app change the .miga?

namespace fs = std::filesystem;

namespace {

struct DeskPagina {
    bool was_focused = true;
    bool keys_open = false;
};
DeskPagina& desk() {
    static DeskPagina d;
    return d;
}

} // namespace

void HormigaApp::enable_desk_pagina() {
    desk_pagina = true;
    phone_flavor = hormiga::phone::Flavor::Pagina; // Pagina's teal (apply_theme, app_palette)
    if (ImGui::GetCurrentContext()) apply_theme();
}

void HormigaApp::desk_pagina_frame() {
    DeskPagina& d = desk();
    ImGuiIO& io = ImGui::GetIO();
    // the page is written before anything that reads or replaces the database
    auto write_page = [this] { return !pagina.st.dirty || pagina_commit(); };

    // ── keys: Ctrl+S saves even while typing (the page first), Ctrl+Q quits ──
    if (io.KeyCtrl && !io.KeyAlt) {
        if (ImGui::IsKeyPressed(ImGuiKey_S, false) && write_page()) save_database(!cur_miga.empty());
        else if (ImGui::IsKeyPressed(ImGuiKey_Q, false) && on_quit && write_page()) on_quit();
    }

    // ── the menu: the database, then the page ───────────────────────────────
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Pagina")) {
            ImGui::TextDisabled("%s", cur_miga.empty() ? "a new database (not saved yet)"
                                                       : fs::path(cur_miga).filename().string().c_str());
            if (ImGui::MenuItem("New database") && write_page())
                run_busy("Creating a new database…", [this] { new_database(); });
            if (ImGui::MenuItem("Open database...") && on_pick_file && write_page()) {
                const std::string p = on_pick_file("");
                if (!p.empty()) begin_open_database(p);
            }
            if (ImGui::BeginMenu("Recent databases")) {
                const auto recent = hormiga::app_settings::load().recent;
                if (recent.empty()) ImGui::MenuItem("(none yet)", nullptr, false, false);
                for (const auto& r : recent) {
                    const bool here = r == cur_miga;
                    if (ImGui::MenuItem(fs::path(r).filename().string().c_str(), here ? "open" : nullptr, false, !here) &&
                        write_page())
                        begin_open_database(r);
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", r.c_str());
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save", "Ctrl+S") && write_page()) save_database(!cur_miga.empty());
            if (ImGui::MenuItem("Save to folder...") && on_pick_folder && write_page()) {
                const std::string dir = on_pick_folder();
                if (!dir.empty()) {
                    const std::string err = move_database_to(dir);
                    toast(err.empty() ? "Saved in " + dir : err, !err.empty());
                }
            }
            if (ImGui::MenuItem("Save as a copy...") && on_save_file && write_page()) {
                const std::string p =
                    on_save_file(cur_miga.empty() ? "my-documents.miga" : fs::path(cur_miga).filename().string());
                if (!p.empty()) run_busy("Saving database…", [this, p] { save_database_as(p, true); });
            }
            if (ImGui::MenuItem("Databases...")) win_databases = true;
            ImGui::SeparatorText("Sharing");
            if (ImGui::MenuItem("Share this database...")) win_share = true;
            if (ImGui::MenuItem("Join a shared database...")) win_discover = true;
            if (ImGui::MenuItem("Profile...")) win_profile = true;
            ImGui::Separator();
            if (ImGui::MenuItem("Quit", "Ctrl+Q") && on_quit && write_page()) on_quit();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit")) {
            // the page is written first, so an undo takes back a whole step the
            // core knows; the page then follows the store
            if (ImGui::MenuItem("Undo the last change") && write_page()) dispatch_and_reproject("undo");
            if (ImGui::MenuItem("Redo") && write_page()) dispatch_and_reproject("redo");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("Keyboard shortcuts")) d.keys_open = true;
            ImGui::EndMenu();
        }
        LanRuntime::draw_presence_strip(*this); // who else is here, as Hormiga's menu bar shows them
        ImGui::EndMainMenuBar();
    }

    // ── the page, filling the window ─────────────────────────────────────────
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##pagina-desk", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    draw_pagina_body();
    ImGui::End();

    if (d.keys_open) {
        ImGui::SetNextWindowSize(ImVec2(420, 0), ImGuiCond_Appearing);
        if (ImGui::Begin("Keyboard shortcuts##pagina", &d.keys_open, ImGuiWindowFlags_NoCollapse)) {
            static const char* rows[][2] = {
                {"Ctrl+B / Ctrl+I", "bold, italic"},     {"Ctrl+Shift+X", "strike through"},
                {"Ctrl+E", "code"},                      {"Tab / Shift+Tab", "indent a list"},
                {"[[", "reference anything by name"},    {"Ctrl+Enter", "write the page now"},
                {"Ctrl+Z / Ctrl+Y", "undo, redo typing"}, {"Ctrl+S", "save the database"},
            };
            for (const auto& r : rows) {
                ImGui::TextUnformatted(r[0]);
                ImGui::SameLine(170);
                ImGui::TextDisabled("%s", r[1]);
            }
        }
        ImGui::End();
    }

    // the desktop's own windows (sharing, profile, the databases) and what every frame needs
    hormiga::pagina_site_windows(*this); // a website's: templates, style, check, publish (ui/pagina_site.cpp)
    draw_databases();
    draw_share_window(); // also ticks the LAN: members' changes arrive through it
    draw_vault_modal();
    updates_drain();
    devices_frame();
    draw_update_modal();
    draw_job_overlay();
    draw_busy_overlay();
    draw_toasts();

    /* TAKING TURNS THROUGH THE .miga, as Hormiga Calendar does (deskcal.cpp):
     * leaving the front writes what changed here, unless another app changed
     * the file meanwhile; coming back reads it again, or merges. */
    const bool focused = !io.AppFocusLost;
    if (focused != d.was_focused) {
        d.was_focused = focused;
        if (focused) {
            resumed();
        } else if (write_page() && !cur_miga.empty() && !wc.cache.empty() && wc.ahead && !busy.running()) {
            const rancho::CacheState st = rancho::cache_state(wc.cache);
            if (st != rancho::CacheState::Stale && st != rancho::CacheState::Diverged) save_database(true);
        }
    }
}
