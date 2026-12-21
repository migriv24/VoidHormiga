/* phone/phone_more.cpp — the phone's Antfarm, Settings and Profile. (Notes
 * moved to phone_notes.cpp on 2026-11-30, when they became Hormiga Notes.)
 *
 * THE ANTFARM. The author set it aside for phones until its redesign
 * (2026-09-23), then listed it among the screens a person may put on the bar
 * (2026-09-25), right after it began syncing between members. So the phone
 * gets what it can do well: a list of the nodes with what each says, each
 * node's fields, and the graph itself on a canvas a finger can pan. */
#include "phone/phone_ui.hpp"

#include "json.hpp"
#include "platform/device_paths.hpp"
#include "report/report.hpp"     // Something wrong? > Report a problem
/* The share sheet and the browser, where a shell installed them. Void Maiz's
 * portable shell (device.hpp) is not on its released branch yet: without it
 * the report is shown to select and copy, as on this app's own shell. */
#if __has_include("voidmaiz/device.hpp")
#include "voidmaiz/device.hpp"
#define HORMIGA_HAS_MAIZ_DEVICE 1
#endif

#include <cfloat>

using namespace hormiga::phone;

/* ── THE ANTFARM: one, the same as the desktop's (phone_farm.cpp) ─────────
 * The old graph's screen and its "Try Antfarm v2" button were removed on
 * 2026-10-19: a database is converted when it opens, so there is no older
 * Antfarm to choose. */
void HormigaApp::PhoneUi::antfarm(HormigaApp& app, PhoneUi& ph, Frame& f) { farm(app, ph, f); }

/* ── SETTINGS: this app, on this phone ─────────────────────────────────── */
void HormigaApp::PhoneUi::settings(HormigaApp& app, PhoneUi& ph, Frame&) {
    /* No Look section (2026-12-20, the author: "no dark mode for now"): the
     * theme code stays, the toggle went. The bar moved to Advanced ("modifying
     * the navigation bar is like, a perk ... i don't think the average user will
     * really want to use it"). */
    if (folders_page(app, ph)) return; // Advanced's profile folder, being chosen
    ImGui::SeparatorText("Files from others");
    bool cautious = app.net_settings.cautious_files;
    if (ImGui::Checkbox("Ask before downloading pictures", &cautious)) {
        app.net_settings.cautious_files = cautious;
        LanRuntime::save_net_settings(app);
    }
    maiz::dim_wrapped("On mobile data, a picture someone adds can wait until you tap it. Applies to the next "
                      "connection.");

    ImGui::SeparatorText("This phone");
    const auto& dev = hormiga::device::get();
#ifdef HORMIGA_VERSION
    ImGui::TextDisabled("Void Hormiga %s  (%s)", HORMIGA_VERSION, dev.platform.c_str());
#endif
    ImGui::TextDisabled("Databases: %s", dev.databases.string().c_str());
    if (ImGui::Button(ICON_FA_FLOPPY_DISK "  Save now")) app.do_save();
    maiz::dim_wrapped("The Builder and the Map are on the desktop. A phone keeps the organization's people, "
                      "dates and notes with you, and in sync.");

    /* REPORT A PROBLEM, ON A PHONE (2026-10-25, Void Mago okf/concepts/audiences.md).
     * The organizer on a phone is the person least likely to have a GitHub account
     * and most likely to have somebody who helps them, so the first door is the
     * system's share sheet (a message, an email) and the form is the second. Both
     * come from the Device a Void Maiz shell installs; this app's own Android
     * shell installs none yet, so there the report is shown to select and copy,
     * and the share sheet arrives with the move to Void Maiz's portable shell. */
    ImGui::SeparatorText("Something wrong?");
    static bool show_report = false;
    const std::string txt = hormiga::report::text(hormiga::report::Kind::Bug);
#ifdef HORMIGA_HAS_MAIZ_DEVICE
    maiz::Device* device = maiz::device();
    if (ImGui::Button(ICON_FA_BUG "  Report a problem")) {
        maiz::ShareItem item;
        item.subject = "Void Hormiga: a problem";
        item.text = txt;
        if (!(device && device->share(item))) show_report = !show_report;
    }
    if (device) {
        ImGui::SameLine();
        if (ImGui::Button("Open the form")) device->open_url(hormiga::report::issue_url(hormiga::report::Kind::Bug));
    }
#else
    if (ImGui::Button(ICON_FA_BUG "  Report a problem")) show_report = !show_report;
#endif
    if (show_report) {
        ImGui::InputTextMultiline("##phone-report", const_cast<char*>(txt.c_str()), txt.size() + 1,
                                  ImVec2(-1, ImGui::GetTextLineHeight() * 12), ImGuiInputTextFlags_ReadOnly);
        maiz::dim_wrapped("Send this to whoever helps you with Hormiga. It says which Hormiga this is and "
                          "nothing about your database.");
    }
    advanced(app, ph);
}

/* ── PROFILE: the desktop's own body, the maker at its top ──────────────── */
void HormigaApp::PhoneUi::profile(HormigaApp& app, PhoneUi& ph, Frame&) {
    if (folders_page(app, ph)) return; // choosing the folder the person is shared through
    LanRuntime::draw_profile_body(app);
}

/* ── SETTINGS > ADVANCED (2026-12-20): what most people never need ────────
 * Arranging the bar, the profile the Hormiga apps on this phone share, and
 * logging out. Closed until opened. */
void HormigaApp::PhoneUi::advanced(HormigaApp& app, PhoneUi& ph) {
    const float dp = ph.dp;
    ImGui::Spacing();
    if (!ImGui::CollapsingHeader(ICON_FA_SCREWDRIVER_WRENCH "  Advanced")) return;
    if (ph.flavor != Flavor::Plaza) { // Hormiga Plaza's bar is fixed
        /* THE NAVIGATION BAR (the author, 2026-09-25): "should be customizable ...
         * in the mobile settings", any of the screens, with the centre button
         * locked. A preview, then every screen with a pin and arrows. The choice
         * is this phone's, saved with its settings, never the database's. */
        ImGui::SeparatorText("Navigation bar");
        maiz::dim_wrapped("Up to four screens sit on the bar, two each side of the Hormiga button. The button "
                          "itself always stays in the middle, and opens every screen.");
        bool changed = false;
        for (int s : flavor_screens(ph.flavor)) {
            const ScreenInfo& in = screen_info(s);
            auto it = std::find(ph.bar.begin(), ph.bar.end(), s);
            const bool on = it != ph.bar.end();
            const int at = on ? (int)(it - ph.bar.begin()) : -1;
            ImGui::PushID(s);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(in.icon);
            ImGui::SameLine(34.0f * dp + ImGui::GetStyle().WindowPadding.x);
            ImGui::TextUnformatted(in.label);
            if (on) {
                ImGui::SameLine();
                ImGui::TextDisabled("(%d)", at + 1);
            }
            const float bw = ImGui::GetFrameHeight();
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - bw * 3 - ImGui::GetStyle().ItemSpacing.x * 2);
            ImGui::BeginDisabled(!on || at == 0);
            if (ImGui::Button(ICON_FA_ARROW_UP, ImVec2(bw, 0))) {
                std::swap(ph.bar[at], ph.bar[at - 1]);
                changed = true;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(!on || at == (int)ph.bar.size() - 1);
            if (ImGui::Button(ICON_FA_ARROW_DOWN, ImVec2(bw, 0))) {
                std::swap(ph.bar[at], ph.bar[at + 1]);
                changed = true;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            if (ImGui::Button(ICON_FA_THUMBTACK, ImVec2(bw, 0))) {
                if (on) {
                    ph.bar.erase(it);
                    changed = true;
                } else if (ph.bar.size() >= 4) {
                    maiz::show_snackbar(ph.snack, "The bar holds four. Unpin one first.");
                } else {
                    ph.bar.push_back(s);
                    changed = true;
                }
            }
            if (on) ImGui::PopStyleColor();
            ImGui::PopID();
        }
        if (ImGui::Button("Back to the defaults")) {
            ph.bar = flavor_default_bar(ph.flavor);
            changed = true;
        }
        if (changed) save_bar(ph.bar, ph.flavor);

    }
    /* THE PROFILE THE APPS SHARE, here and no longer on Profile (2026-12-20, the
     * author: "let's actually just not include 'share user' to have 'the same
     * user' on multiple devices"). It is for this phone's Hormiga apps; the keys
     * stay in each. Several devices get the same tags instead. */
    profile_folder(app, ph);
    LanRuntime::draw_log_out(app);
}
