/* ui/profile_window.cpp — the Profile window: the person at this computer.
 *
 * okf/concepts/platform/lan-sharing.md §1. Not a database's setting: the author
 * asked for *"information that exists for any database"* -- a username, a
 * picture, a colour -- and for the device facts to be *"automatically"* checked.
 * The facts are detected each time the window opens; the rest is saved in the
 * profile folder the moment it changes.
 *
 * EVERY CHANGE IS WRITTEN TO THE LOG (2026-09-19): the author changed a picture
 * and a username and saw nothing in the log panel. They are deliberately NOT
 * dispatcher commands -- the journal travels with a shared database, and a
 * replayed `set username` would rewrite the other member's profile. Whether
 * device-level settings get a journal of their own is a developer question.
 *
 * 2026-12-20: the figure's maker heads it (the author: "the profile screen ...
 * should be a lot more userfriendly ... inspiration from the mii maker"), the
 * pin is shown as twelve words, and log out moved to Settings > Advanced
 * ("logging out should be hidden in an advance settings tab").
 */
#include "voidmaiz/mobile.hpp" // dim_wrapped: hints that wrap, on a phone and in a narrow window
#include "app/app_internal.hpp"
#include "app/avatar_draw.hpp"   // draw_person: the maker's figures
#include "app/lan_share.hpp"
#include "app/plaza_device.hpp"  // my_pin
#include "app/plaza_live.hpp"    // my_look
#include "sync/pin_words.hpp"    // the pin as words
#include "sync/plaza_token.hpp"  // new_tag_id: sixteen random bytes for "Surprise me"
#include "IconsFontAwesome6.h"

#include <algorithm>
#include <cstring>
#include <functional>

void LanRuntime::draw_profile(HormigaApp& app) {
    ImGui::SetNextWindowSize(ImVec2(470, 560), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Profile", &app.win_profile)) draw_profile_body(app);
    ImGui::End();
}

/* The window's content, shared with the phone's Me screen (phone/phone.cpp). */
void LanRuntime::draw_profile_body(HormigaApp& app) {
    LanRuntime& rt = of(app);
    const bool phone = app.phone != nullptr;
    maiz::dim_wrapped(phone ? "You, on this phone. The same for every database you open."
                            : "You, on this computer. The same for every database you open.");
    ImGui::Spacing();

    draw_look_maker(app); // the figure others see on the plaza
    ImGui::Spacing();

    // ── username ─────────────────────────────────────────────────────────────
    ImGui::SeparatorText("Username");
    static char buf[64];
    static bool loaded = false;
    if (!loaded || ImGui::IsWindowAppearing()) {
        std::snprintf(buf, sizeof buf, "%s", rt.me.username.c_str());
        loaded = true;
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##username", "how others see you, e.g. cool_username_123", buf, sizeof buf);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        rt.me.username = buf;
        std::string err;
        if (!hormiga::profile::save(rt.me, &err)) app.toast(err, true);
        else {
            app.toast("username saved");
            app.log.push_back({"info", "profile", "username set to " + rt.me.username});
        }
    }
    maiz::dim_wrapped("No password yet. Your key below is what proves this computer is you.");

    // ── colour ───────────────────────────────────────────────────────────────
    ImGui::SeparatorText("Colour");
    maiz::dim_wrapped("What you are highlighted in when others see you working.");
    for (int i = 0; i < 12; ++i) {
        const std::string hex = hormiga::collab::kPalette[i];
        const unsigned v = hormiga::collab::rgb_of(hex);
        const ImVec4 c(((v >> 16) & 255) / 255.0f, ((v >> 8) & 255) / 255.0f, (v & 255) / 255.0f, 1);
        ImGui::PushID(i);
        if (i) ImGui::SameLine(0, 4);
        const bool mine = hex == rt.me.color;
        if (ImGui::ColorButton(mine ? "yours" : hex.c_str(), c, ImGuiColorEditFlags_NoTooltip, ImVec2(26, 26))) {
            rt.me.color = hex;
            hormiga::profile::save(rt.me);
            app.log.push_back({"info", "profile", "colour set to " + hex});
        }
        if (mine) {
            const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRect(ImVec2(mn.x - 2, mn.y - 2), ImVec2(mx.x + 2, mx.y + 2),
                                                ImGui::GetColorU32(ImGuiCol_Text), 3.0f, 0, 2.0f);
        }
        ImGui::PopID();
    }
    const std::string shown = color_of(rt, fingerprint(rt));
    if (shown != "#888888" && shown != rt.me.color)
        ImGui::TextWrapped("Right now others see you in %s: someone who joined earlier uses a colour close "
                           "to yours, and no two people are shown in the same colour.",
                           shown.c_str());

    // ── picture: shown where people work together (the presence strip) ──────
    ImGui::SeparatorText("Picture");
    const ImVec2 at = ImGui::GetCursorScreenPos();
    draw_avatar(app, hormiga::profile::avatar_path(rt.me).string(),
                rt.me.username.empty() ? "?" : rt.me.username, rt.me.color, at.x, at.y, 76);
    ImGui::Dummy(ImVec2(76, 76));
    ImGui::SameLine();
    ImGui::BeginGroup();
    if (app.on_pick_file && ImGui::Button("Choose a picture...")) { // only where there is a file dialog
        const std::string picked = app.on_pick_file("");
        std::string err;
        if (!picked.empty() && !hormiga::profile::set_avatar(rt.me, picked, &err)) app.toast(err, true);
        else if (!picked.empty()) app.log.push_back({"info", "profile", "picture set from " + picked});
        rt.members_read_at = -100.0;
    }
    if (!rt.me.avatar.empty() && ImGui::Button("Use the default picture")) {
        std::string err;
        if (hormiga::profile::set_avatar(rt.me, {}, &err))
            app.log.push_back({"info", "profile", "picture reset to the default"});
    }
    maiz::dim_wrapped("Where you work together in a database.\nWithout one, your initial on your colour.");
    ImGui::EndGroup();


    // ── this computer (a desktop's diagnostics; a phone's person does not need them)
    if (!phone) {
    ImGui::SeparatorText("This computer");
    static std::vector<hormiga::profile::Fact> facts;
    if (facts.empty() || ImGui::IsWindowAppearing()) {
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        char win[48];
        std::snprintf(win, sizeof win, "%.0f x %.0f", vp->Size.x, vp->Size.y);
        facts = hormiga::profile::device_facts(
            {{"Void Core", std::string(maiz::Core::core_version())}, {"Window", win}});
    }
    if (ImGui::BeginTable("facts", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        for (const auto& f : facts) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", f.label.c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(f.value.c_str());
        }
        ImGui::EndTable();
    }
    if (ImGui::SmallButton("Copy these")) {
        std::string all;
        for (const auto& f : facts) all += f.label + ": " + f.value + "\n";
        ImGui::SetClipboardText(all.c_str());
    }
    } // !phone

    // ── the pin: who this device is, said in words ──────────────────────────
    ImGui::SeparatorText(ICON_FA_LOCK "  Your pin");
    {
        const std::string pin = hormiga::plaza::my_pin();
        const std::string words = hormiga::pinwords::pin_as_words(pin);
        if (words.empty()) {
            ImGui::TextDisabled("Not made yet.");
        } else {
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.1f);
            ImGui::TextWrapped("%s", words.c_str());
            ImGui::PopFont();
            if (!phone && ImGui::SmallButton("Copy the words")) ImGui::SetClipboardText(words.c_str());
        }
    }
    maiz::dim_wrapped((std::string("Twelve words that say who you are. Not a password: read them to someone who "
                                   "gives you a tag, and they know the tag reached you. Your key, the secret half, "
                                   "never leaves this ") +
                       (phone ? "phone." : "computer."))
                          .c_str());
    ImGui::TextDisabled("Fingerprint %s  ·  made %s", fingerprint(rt).c_str(), rt.me.created.c_str());
    if (app.on_open && ImGui::SmallButton("Show the profile folder")) // only where there is a file browser
        app.on_open(hormiga::profile::dir().string());
    if (!rt.profile_error.empty())
        ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.35f, 1), "%s", rt.profile_error.c_str());

    // ── more than one device: the same tags, not the same person ────────────
    ImGui::SeparatorText(ICON_FA_ARROWS_ROTATE "  On your other devices");
    maiz::dim_wrapped("Each device is its own: its own key, its own pin. To use a database from several of yours, "
                      "give each of them the same tags, and they can do the same things.");
}

/* ── LOG OUT, IN SETTINGS > ADVANCED (2026-12-20) ─────────────────────────────
 * The author: "logging out should be hidden in an advance settings tab ... i
 * don't think this should even be a thing anymore, considering how important
 * profiles are now ... however, we still need the ability just in case." */
void LanRuntime::draw_log_out(HormigaApp& app) {
    LanRuntime& rt = of(app);
    // ── log out: deliberate, because there is no way back in yet ─────────────
    ImGui::SeparatorText(ICON_FA_RIGHT_FROM_BRACKET "  Log out");
    maiz::dim_wrapped("Removes you from this device: your key, your picture, and every saved credential "
                      "sealed with your key. Your databases stay.");
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.22f, 0.20f, 1.0f));
    if (ImGui::Button("Log out...")) ImGui::OpenPopup("Log out?");
    ImGui::PopStyleColor();
    static char typed[32] = {};
    if (ImGui::BeginPopupModal("Log out?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26.0f);
        ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.35f, 1), "There is currently no way to log back in.");
        ImGui::TextWrapped("You will lose your credentials for every database on this device, and this "
                           "profile's key. A new profile is made. To be in a shared database again, "
                           "ask for it to be shared with your new profile.");
        ImGui::PopTextWrapPos();
        ImGui::TextUnformatted("Type  log out  to continue:");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##typed", typed, sizeof typed);
        const bool sure = std::string(typed) == "log out";
        ImGui::BeginDisabled(!sure);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.22f, 0.20f, 1.0f));
        if (ImGui::Button("Log out")) {
            leave_database(app); // this identity is no longer who the members let in
            std::string err;
            if (hormiga::profile::erase(&err)) {
                // the credentials sealed with the old key: this database's vault goes too
                app.vault.lock();
                std::error_code ec;
                std::filesystem::remove(app.vault_path(), ec);
                app.imgbb_key.clear();
                app.secrets_locked = false;
                rt.me = hormiga::profile::load_or_create(&rt.profile_error);
                const std::string k = hormiga::profile::credentials_key(rt.me);
                if (!k.empty() && app.vault.create(k)) app.vault.save(app.vault_path().string());
                refresh_self(app);
                rt.members_read_at = -100.0;
                app.toast("logged out: this device has a new profile");
                app.log.push_back({"info", "profile", "logged out; a new profile was made"});
            } else {
                app.toast(err, true);
            }
            typed[0] = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor();
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            typed[0] = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

/* ── THE MAKER: my figure, chosen (the Profile screen's top) ─────────────────
 * The author: "we should get inspiration from the mii maker, however, just with
 * 2D graphics for now." A big figure, then each part as a row of figures to
 * tap, so a choice is seen, not named. Saved to the profile at once; the
 * beacon carries the new look within five seconds. The same as
 * `voidhormiga-cli plaza look set`. Drawn at the top of the Profile, on the
 * phone and the desktop alike. */
void LanRuntime::draw_look_maker(HormigaApp& app) {
    LanRuntime& rt = of(app);
    const float dp = app.phone ? app.density : 1.0f;
    namespace av = hormiga::avatar;
    av::PersonLook L = hormiga::plazalive::my_look(app);
    const av::PersonLook was = L;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float w = ImGui::GetContentRegionAvail().x;
    {
        const float size = 150.0f * dp;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        dl->AddRectFilled(at, ImVec2(at.x + w, at.y + size + 16 * dp),
                          app.light_mode ? IM_COL32(226, 236, 214, 255) : IM_COL32(38, 46, 40, 255), 14 * dp);
        av::draw_person(dl, at.x + (w - size) * 0.5f, at.y + 8 * dp, size, L);
        ImGui::Dummy(ImVec2(w, size + 16 * dp));
    }
    // one row of choices: each drawn as the figure it would make
    auto row = [&](const char* title, int count, int& v, const std::function<void(av::PersonLook&, int)>& set) {
        ImGui::TextDisabled("%s", title);
        const float cell = 46.0f * dp, gap = 6.0f * dp;
        const int per = std::max(1, (int)((w + gap) / (cell + gap)));
        for (int i = 0; i < count; ++i) {
            if (i % per) ImGui::SameLine(0, gap);
            ImGui::PushID(title);
            ImGui::PushID(i);
            const ImVec2 at = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##part", ImVec2(cell, cell))) v = i;
            av::PersonLook t = L;
            set(t, i);
            dl->AddRectFilled(at, ImVec2(at.x + cell, at.y + cell), ImGui::GetColorU32(ImGuiCol_FrameBg), 8 * dp);
            av::draw_person(dl, at.x + 3 * dp, at.y + 3 * dp, cell - 6 * dp, t);
            if (v == i)
                dl->AddRect(at, ImVec2(at.x + cell, at.y + cell), ImGui::GetColorU32(ImGuiCol_CheckMark), 8 * dp, 0, 2.5f * dp);
            ImGui::PopID();
            ImGui::PopID();
        }
    };
    row("Head", av::kHeadColors, L.head, [](av::PersonLook& t, int i) { t.head = i; });
    row("Shirt", av::kShirtColors, L.shirt, [](av::PersonLook& t, int i) { t.shirt = i; });
    row("Pattern", av::kPatterns, L.pattern, [](av::PersonLook& t, int i) { t.pattern = i; });
    if (L.pattern != 0) row("Pattern colour", av::kShirtColors, L.pattern_color, [](av::PersonLook& t, int i) { t.pattern_color = i; });
    const float half = (w - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button(ICON_FA_SHUFFLE "  Surprise me", ImVec2(half, 0))) {
        const std::string id = hormiga::sync::plaza::new_tag_id(); // 16 random bytes, as hex
        if (!id.empty()) L = av::look_from_seed("person:" + id);
    }
    ImGui::SameLine();
    if (ImGui::Button("Back to my own", ImVec2(-FLT_MIN, 0)) && !rt.me.look.empty()) {
        rt.me.look.clear(); // grown from the pin again
        hormiga::profile::save(rt.me);
        app.log.push_back({"info", "profile", "look reset to the one grown from the pin"});
        return;
    }
    if (L.head != was.head || L.shirt != was.shirt || L.pattern != was.pattern || L.pattern_color != was.pattern_color) {
        rt.me.look = av::look_hex(L);
        std::string err;
        if (!hormiga::profile::save(rt.me, &err)) app.toast(err, true);
        else app.log.push_back({"info", "profile", "look set to " + rt.me.look});
    }

    // what kind of device this is, as others see it on the plaza
    ImGui::TextDisabled("This device, on the plaza");
    static const char* kinds[] = {"Tell by itself", "Phone", "Tablet", "Laptop", "Computer"};
    static const char* keys[] = {"", "phone", "tablet", "laptop", "desktop"};
    int k = 0;
    for (int i = 1; i < 5; ++i)
        if (rt.me.device == keys[i]) k = i;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::Combo("##device", &k, kinds, 5)) {
        rt.me.device = keys[k];
        hormiga::profile::save(rt.me);
        app.log.push_back({"info", "profile", std::string("device set to ") + (k ? keys[k] : "auto")});
    }
}
