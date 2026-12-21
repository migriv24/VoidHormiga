/* ui/share.cpp — the Share database and Discover databases windows, the "wants
 * to join" question, the presence strip in the menu bar, and the highlighting.
 *
 * okf/concepts/platform/lan-sharing.md. The author (2026-09-16): *"there's
 * already a button for 'share database' and when that is clicked, there should
 * be an option to 'share over local LAN' … on the other device, i should have a
 * button to 'discover databases' … upon clicking it, the FIRST device … should
 * recieve a message like 'cool_username_123 is wants to be part of the network,
 * allow?'"*
 *
 * Everything that DOES something is in app/lan_share.cpp; this file draws it and
 * turns clicks into those calls. The author asked for the features to have a GUI
 * and not to worry about its polish yet, so it is plain on purpose.
 */
#include "app/app_internal.hpp"
#include "sync/pin_words.hpp"  // a code as three words
#include "app/avatar_draw.hpp"
#include "app/lan_share.hpp"
#include "app/paths.hpp"
#include "platform/device_paths.hpp" // the device's databases folder
#include "IconsFontAwesome6.h"
#include "voidmaiz/mobile.hpp" // dim_wrapped: hints that wrap, on a phone and in a narrow window
#include "voidmaiz/lan.hpp"    // Ipv4::parse: an address a person typed

#include <algorithm>

#include <cstdlib>
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;

namespace {

ImVec4 hex_color(const std::string& hex, float alpha = 1.0f) {
    const unsigned v = hormiga::collab::rgb_of(hex);
    return ImVec4(((v >> 16) & 255) / 255.0f, ((v >> 8) & 255) / 255.0f, (v & 255) / 255.0f, alpha);
}

std::string unquote(std::string v) {
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
    return v == "null" ? std::string() : v;
}

std::string human(long long b) {
    char buf[32];
    if (b >= 1024 * 1024) std::snprintf(buf, sizeof buf, "%.1f MB", b / (1024.0 * 1024.0));
    else if (b >= 1024) std::snprintf(buf, sizeof buf, "%.0f KB", b / 1024.0);
    else std::snprintf(buf, sizeof buf, "%lld B", b);
    return buf;
}

/* Where a joined database goes: the device's databases folder
 * (platform/device_paths.hpp). This read HOME, which a phone does not have, so
 * the first phone joined into "test/" under "/" and failed (2026-09-25). */
std::string default_dest() { return hormiga::device::get().databases.string(); }

std::string first_letter(const std::string& name) {
    if (name.empty()) return "?";
    std::size_t n = 1;
    const unsigned char c = (unsigned char)name[0];
    if (c >= 0xF0) n = 4;
    else if (c >= 0xE0) n = 3;
    else if (c >= 0xC0) n = 2;
    std::string s = name.substr(0, n);
    if (n == 1) s[0] = (char)std::toupper(c);
    return s;
}

void draw_my_addresses(const LanRuntime& rt, const char* who); // below, beside Discover's help

}  // namespace

bool LanRuntime::wants_screen_on(const HormigaApp& app) {
    return app.lan && (app.lan->sharing || app.lan->joining);
}

void HormigaApp::draw_share_window() {
    LanRuntime::draw_windows(*this);
}

void LanRuntime::draw_windows(HormigaApp& app) {
    if (app.lan) app.lan->discovering = app.win_discover;
    tick(app, ImGui::GetTime());
    if (app.win_profile) draw_profile(app);
    if (app.win_share) draw_share(app);
    if (app.win_discover) draw_discover(app);
    if (app.lan) draw_request(app);
}

void LanRuntime::draw_avatar(HormigaApp& app, const std::string& png_path, const std::string& name,
                             const std::string& color, float x, float y, float size) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c(x + size * 0.5f, y + size * 0.5f);
    HormigaApp::HostTexture t = png_path.empty() ? HormigaApp::HostTexture{} : app.texture_for(png_path);
    if (t.id) {
        dl->AddImageRounded((ImTextureID)(intptr_t)t.id, ImVec2(x, y), ImVec2(x + size, y + size),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, size * 0.5f);
    } else if (size >= 18.0f) { // their ant, grown from what they show (render/avatar.hpp)
        hormiga::avatar::draw_ant(dl, x, y, size, ImGui::ColorConvertFloat4ToU32(hex_color(color)),
                                  hormiga::avatar::person_seed("", name, color));
    } else { // too small for legs to read: the initial
        dl->AddCircleFilled(c, size * 0.5f, ImGui::ColorConvertFloat4ToU32(hex_color(color)));
        const std::string l = first_letter(name);
        ImFont* f = ImGui::GetFont();
        const float fs_ = size * 0.55f;
        const ImVec2 ts = f->CalcTextSizeA(fs_, FLT_MAX, 0, l.c_str());
        dl->AddText(f, fs_, ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), IM_COL32_WHITE, l.c_str());
    }
    dl->AddCircle(c, size * 0.5f, ImGui::ColorConvertFloat4ToU32(hex_color(color)), 0, 2.0f);
}

/* ── the menu bar: who else is here, then you ───────────────────────────────── */

void LanRuntime::draw_presence_strip(HormigaApp& app) {
    LanRuntime& rt = of(app);
    const float size = ImGui::GetFrameHeight() - 2.0f;
    int shown = 0;
    const int others = (int)rt.present.size();
    ImGui::SameLine(0, 18);
    for (const auto& [fp, a] : rt.present) {
        if (shown == 6) {
            ImGui::TextDisabled("+%d", others - 6);
            ImGui::SameLine();
            break;
        }
        ImGui::PushID(fp.c_str());
        const ImVec2 p = ImGui::GetCursorScreenPos();
        auto av = rt.member_avatar.find(fp);
        draw_avatar(app, av != rt.member_avatar.end() ? av->second : "", a.user, color_of(rt, fp), p.x, p.y + 1,
                    size);
        if (ImGui::InvisibleButton("presence", ImVec2(size, size)) && !a.selection.empty())
            app.redirect_to(a.selection.front(), a.mantle, "where " + a.user + " is");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s - in %s%s%s", a.user.c_str(), a.section.c_str(),
                              a.selection.empty() ? "" : ", on ",
                              a.selection.empty() ? "" : a.selection.front().c_str());
        ImGui::PopID();
        ImGui::SameLine(0, 4);
        ++shown;
    }
    {
        // a sync in flight shows as a small bar beside the people it is with
        std::lock_guard<std::mutex> lk(rt.mu);
        for (const auto& [fp, pr] : rt.progress) {
            ImGui::SetNextItemWidth(60);
            ImGui::ProgressBar(pr.total > 0 ? (float)pr.done / (float)pr.total : 0.0f, ImVec2(60, size * 0.5f), "");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("syncing with %s", pr.user.c_str());
            ImGui::SameLine(0, 6);
            break;
        }
    }
    const ImVec2 p = ImGui::GetCursorScreenPos();
    draw_avatar(app, hormiga::profile::avatar_path(rt.me).string(), rt.me.username.empty() ? "?" : rt.me.username,
                color_of(rt, fingerprint(rt)) == "#888888" ? rt.me.color : color_of(rt, fingerprint(rt)), p.x,
                p.y + 1, size);
    if (ImGui::InvisibleButton("##me", ImVec2(size, size))) app.win_profile = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s\nYour profile", hormiga::profile::display_name(rt.me).c_str());
}

/* ── highlighting ───────────────────────────────────────────────────────────
 *
 * GONE, TO VOID MAIZ (2026-09-19). `mark_item` and `outline_nodes` drew
 * presence here, which is why the Data tab had marks, the Builder canvas had
 * outlines and the Map had nothing: each view was wired by hand, or was not.
 * Views now declare what they show into `app.surfaces` and Void Maiz's
 * `presence_item` / `presence_rect` / `CanvasNet` draw every mark, so a peer's
 * colour looks the same on a row, a marker and a node. */

/* ── someone wants to join ──────────────────────────────────────────────────── */

void LanRuntime::draw_request(HormigaApp& app) {
    LanRuntime& rt = *app.lan;
    std::shared_ptr<Pending> p;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        p = rt.pending;
    }
    if (!p || p->answer != 0) return;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f, vp->WorkPos.y + vp->WorkSize.y * 0.35f),
                            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowFocus();
    if (ImGui::Begin("Someone wants to join###lan-request", nullptr,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse)) {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        draw_avatar(app, "", p->req.user, p->req.color, at.x, at.y, 44);
        ImGui::Dummy(ImVec2(44, 44));
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Text("%s wants to join this database.", p->req.user.c_str());
        ImGui::TextDisabled("key %s   Hormiga %s", p->req.fingerprint.substr(0, 8).c_str(), p->req.app.c_str());
        ImGui::EndGroup();
        ImGui::Spacing();
        ImGui::TextWrapped("Their screen should show this code:");
        ImGui::SetWindowFontScale(2.0f);
        ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1), "%s", p->req.sas.c_str());
        ImGui::SetWindowFontScale(1.0f);
        // the same code as three words, easier to say across a room (2026-12-20)
        if (const std::string w = hormiga::pinwords::code_words(p->req.sas); !w.empty()) ImGui::Text("%s", w.c_str());
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 380);
        ImGui::TextDisabled("Only allow if the codes match and you know who this is. Allowing sends "
                            "them the database, its files and its keys, sealed.");
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        if (ImGui::Button(ICON_FA_CHECK "  Allow", ImVec2(120, 0))) answer(app, true);
        ImGui::SameLine();
        if (ImGui::Button("Deny", ImVec2(120, 0))) answer(app, false);
    }
    ImGui::End();
}

/* ── Share database ─────────────────────────────────────────────────────────── */

void LanRuntime::draw_share(HormigaApp& app) {
    LanRuntime& rt = of(app);
    ImGui::SetNextWindowSize(ImVec2(560, 620), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Share database", &app.win_share)) {
        ImGui::End();
        return;
    }
    maiz::ProjectOptions po;
    po.mantle = kAntfarmMantle;
    const maiz::Scene farm = maiz::project_scene(app.core, po);
    const auto share = hormiga::collab::share_settings(farm);

    // ── what this database says about itself ─────────────────────────────────
    ImGui::SeparatorText("This database");
    ImGui::TextDisabled("What someone looking for databases on your network sees.");
    static char name[80], desc[400];
    static std::string loaded_for;
    const std::string key = app.state_name + "|" + app.cur_miga;
    if (loaded_for != key || (!ImGui::IsAnyItemActive() && ImGui::IsWindowAppearing())) {
        loaded_for = key;
        std::snprintf(name, sizeof name, "%s", unquote(app.core.dispatch("config get org.name").data).c_str());
        std::snprintf(desc, sizeof desc, "%s", unquote(app.core.dispatch("config get org.description").data).c_str());
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##dbname", "name", name, sizeof name);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        app.pending_cmds.push_back("config set org.name " + json_str(name));
        std::snprintf(app.org_name, sizeof app.org_name, "%s", name);
    }
    ImGui::InputTextMultiline("##dbdesc", desc, sizeof desc, ImVec2(-1, 54));
    if (ImGui::IsItemDeactivatedAfterEdit()) app.pending_cmds.push_back("config set org.description " + json_str(desc));
    if (!app.org_logo.empty()) {
        HormigaApp::HostTexture t = app.texture_for(app.org_logo);
        if (t.id) {
            ImGui::Image((ImTextureID)(intptr_t)t.id, ImVec2(32.0f * t.w / std::max(1, t.h), 32));
            ImGui::SameLine();
        }
    }
    if (ImGui::SmallButton(app.org_logo.empty() ? "Choose an icon..." : "Change the icon...") && app.on_pick_file) {
        const std::string picked = app.on_pick_file("");
        if (!picked.empty()) {
            const std::string rel = app.ingest_asset(picked);
            if (!rel.empty()) {
                app.pending_cmds.push_back("config set org.logo " + json_str(rel));
                app.org_logo = rel;
            }
        }
    }

    // ── sharing ──────────────────────────────────────────────────────────────
    ImGui::SeparatorText(ICON_FA_WIFI "  Share over the local network");
    if (share.node.empty()) {
        ImGui::TextWrapped("This database's Antfarm has no Share over LAN node, so it cannot be "
                           "shared over the network yet.");
        if (ImGui::Button("Allow LAN sharing (adds Share over LAN and Members to the Antfarm)")) {
            const bool members = hormiga::collab::membership_settings(farm).node.empty();
            std::vector<std::string> cmds{std::string("use ") + kAntfarmMantle};
            for (auto& c : hormiga::collab::default_nodes(true, members)) cmds.push_back(std::move(c));
            cmds.push_back("use " + (app.scene.mantle.empty() ? std::string(kDataMantle) : app.scene.mantle));
            app.dispatch_and_reproject(maiz::compile_commit(cmds));
        }
    } else if (!share.allow) {
        ImGui::TextWrapped("The Antfarm's %s says this database may not be shared (allow: no).", share.node.c_str());
        if (ImGui::Button("Allow it")) {
            const std::string back = app.scene.mantle.empty() ? std::string(kDataMantle) : app.scene.mantle;
            app.dispatch_and_reproject(maiz::compile_commit(
                {std::string("use ") + kAntfarmMantle, "set " + share.node + " allow yes", "use " + back}));
        }
    } else {
        if (rt.me.username.empty()) {
            ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.35f, 1), "Set a username first - it is how others see you.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Open profile")) app.win_profile = true;
        }
        std::string status;
        {
            std::lock_guard<std::mutex> lk(rt.mu);
            status = rt.host_status;
        }
        if (!rt.sharing) {
            const bool partial = app.wstore.partial();
            ImGui::BeginDisabled(rt.me.username.empty() || partial);
            if (ImGui::Button(ICON_FA_SHARE_NODES "  Share over local network", ImVec2(-1, 34))) {
                std::string err;
                app.run_busy("Preparing the database to share", [&app] {
                    std::string e;
                    if (!LanRuntime::start_sharing(app, e)) app.toast(e, true);
                });
                (void)err;
            }
            ImGui::EndDisabled();
            if (partial)
                ImGui::TextWrapped("This database is larger than this computer holds at once, so sharing would "
                                   "send only the loaded part. It is refused until sharing can send the whole "
                                   "database (issue #6).");
            if (ImGui::SmallButton("Show what would be sent")) rt.plan = build_plan(app, nullptr);
        } else {
            ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1), ICON_FA_WIFI "  %s", status.c_str());
            ImGui::TextDisabled("Anyone on this network can see that it is offered. Nothing is sent until you allow someone.");
            draw_my_addresses(rt, "This computer"); // for a device that cannot find it: Discover asks by address
            if (ImGui::Button("Stop sharing", ImVec2(-1, 0))) stop_sharing(app);
        }
        if (!rt.plan.items.empty()) {
            ImGui::Spacing();
            ImGui::Text("What is sent%s", rt.sharing ? "" : " (preview)");
            if (ImGui::BeginTable("plan", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                                 ImGuiTableFlags_SizingFixedFit)) {
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 44);
                ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthFixed, 150);
                ImGui::TableSetupColumn("size", ImGuiTableColumnFlags_WidthFixed, 60);
                ImGui::TableSetupColumn("why", ImGuiTableColumnFlags_WidthStretch);
                for (const auto& it : rt.plan.items) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    if (it.send) ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1), "send");
                    else ImGui::TextDisabled("keep");
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(it.rel.c_str());
                    ImGui::TableNextColumn();
                    if (it.bytes) ImGui::TextDisabled("%s", human(it.bytes).c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextWrapped("%s", it.why.c_str());
                }
                ImGui::EndTable();
            }
            for (const auto& n : rt.plan.notes) ImGui::BulletText("%s", n.c_str());
        }

        draw_sync_section(app);

        if (ImGui::CollapsingHeader(ICON_FA_HOUSE "  Where this database lives")) draw_home(app);

        /* WHO IS HERE, drawn by Void Maiz from the roster: the live half, with
         * what each person is working in. The registry below is the other half
         * -- who was let in, when, by whom -- and it is ours. */
        ImGui::SeparatorText(ICON_FA_SIGNAL "  Here now");
        maiz::draw_member_list(app.roster, app.net_settings.self);
        draw_network_help(app);

        // ── members ──────────────────────────────────────────────────────────
        ImGui::SeparatorText(ICON_FA_USERS "  Members");
        if (rt.member_rows.empty()) {
            ImGui::TextDisabled("Nobody yet. You become the first member the first time you share.");
        } else {
            ImGui::TextDisabled("Everyone is an admin for now (lan-sharing.md §4).");
            bool admin = false; // may this device remove someone (Q121)?
            for (const auto& row : rt.member_rows)
                if (auto f = row.find("fingerprint"), r = row.find("role");
                    f != row.end() && f->second == fingerprint(rt) && r != row.end())
                    admin = r->second == "admin";
            for (const auto& row : rt.member_rows) {
                auto get = [&row](const char* k) {
                    auto i = row.find(k);
                    return i == row.end() ? std::string() : i->second;
                };
                const std::string fp = get("fingerprint");
                ImGui::PushID(fp.c_str());
                const ImVec2 at = ImGui::GetCursorScreenPos();
                auto av = rt.member_avatar.find(fp);
                draw_avatar(app, av != rt.member_avatar.end() ? av->second : "", get("username"),
                            get("color").empty() ? "#888888" : get("color"), at.x, at.y, 26);
                ImGui::Dummy(ImVec2(26, 26));
                ImGui::SameLine();
                const bool here = rt.present.count(fp) || fp == fingerprint(rt);
                ImGui::Text("%s", get("username").c_str());
                ImGui::SameLine();
                ImGui::TextDisabled("%s, joined %s%s%s", get("role").c_str(), get("joined").c_str(),
                                    get("invited_by").empty() ? "" : ", let in by ",
                                    get("invited_by").c_str());
                if (!get("left").empty()) {
                    ImGui::SameLine();
                    ImGui::TextDisabled("- left %s", get("left").c_str());
                } else if (here) {
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1), "here");
                }
                if (admin && fp != fingerprint(rt) && get("left").empty()) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Remove")) {
                        std::string err;
                        if (!remove_member(app, fp, err)) app.toast(err, true);
                        else app.toast("removed " + get("username"));
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("They stay in the record as having left, and can no longer connect.");
                }
                ImGui::PopID();
            }
        }
        // ── leaving for good (Q121): the permanent kind of "log off" ─────────
        ImGui::Spacing();
        static bool confirm_leave = false;
        if (!confirm_leave) {
            if (ImGui::Button(ICON_FA_RIGHT_FROM_BRACKET "  Leave this database..."))
                confirm_leave = true;
        } else {
            ImGui::TextWrapped("This device stops syncing this database for good: its room key is deleted, "
                               "and only a new invitation brings it back. The data stays on this device.");
            if (ImGui::Button("Leave")) {
                std::string err;
                if (!leave_for_good(app, err)) app.toast(err, true);
                else app.toast("left this database on this device");
                confirm_leave = false;
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) confirm_leave = false;
        }
    }
    ImGui::End();
}

/* ── where this database lives (Q119's `home`, read-only) ────────────────────── */

void LanRuntime::draw_home(HormigaApp& app) {
    if (!ImGui::BeginTable("##home", 2, ImGuiTableFlags_SizingStretchProp)) return;
    for (const auto& [k, v] : home_lines(app)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", k.c_str());
        ImGui::TableNextColumn();
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted(v.c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::EndTable();
}

/* ── Discover databases ─────────────────────────────────────────────────────── */

namespace {

/* Where this device is, for the other device's "join by address" (the lines
 * LanRuntime::tick reads every few seconds: "Wi-Fi  10.0.0.42"). */
void draw_my_addresses(const LanRuntime& rt, const char* who) {
    if (rt.my_networks.empty()) {
        maiz::dim_wrapped("This device is not on a local network right now.");
        return;
    }
    ImGui::TextDisabled("%s is at:", who);
    for (const auto& n : rt.my_networks) ImGui::BulletText("%s", n.c_str());
}

void draw_discover_help(HormigaApp& app) {
    LanRuntime& rt = LanRuntime::of(app);
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.95f, 0.7f, 0.3f, 1), ICON_FA_TRIANGLE_EXCLAMATION "  Nothing found yet");
    maiz::dim_wrapped("The sharing device has to stay open on its sharing screen. A phone that goes to sleep, "
                      "or that is switched to another app, stops being findable within seconds.");
    maiz::dim_wrapped("Both devices have to be on the same Wi-Fi: the first numbers of their addresses match "
                      "(10.0.0.x and 10.0.0.y).");
    draw_my_addresses(rt, "This device");
    if (!app.phone)
        maiz::dim_wrapped("On Windows, if a window asked whether to let Hormiga use the network, it has to be "
                          "allowed (Windows Security > Firewall > Allow an app through firewall).");
    maiz::dim_wrapped("Public Wi-Fi (libraries, cafes, hotels) usually keeps devices apart, and no app can get "
                      "past it: put both on one phone's hotspot instead.");

    ImGui::TextDisabled("Or ask by the address the sharing device shows:");
    static char typed[48] = {};
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    const bool enter = ImGui::InputTextWithHint("##join_addr", "10.0.0.42", typed, sizeof typed,
                                                ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    ImGui::BeginDisabled(rt.joining || rt.me.username.empty());
    const bool ask = ImGui::Button("Ask to join##by_addr") || enter;
    ImGui::EndDisabled();
    if (!ask) return;
    std::string a(typed);
    while (!a.empty() && a.back() == ' ') a.pop_back();
    while (!a.empty() && a.front() == ' ') a.erase(a.begin());
    int port = hormiga::collab::kShareStreamPort; // what every Share over LAN node starts with
    if (const auto colon = a.find(':'); colon != std::string::npos) {
        port = std::atoi(a.c_str() + colon + 1);
        a.resize(colon);
    }
    auto said = [&rt](const std::string& why) { // shown under "Joining", below
        std::lock_guard<std::mutex> lk(rt.mu);
        rt.join_status = "could not ask";
        rt.join_error = why;
    };
    if (!maiz::lan::Ipv4::parse(a) || port <= 0 || port > 65535) {
        said("that is not an address like 10.0.0.42");
        return;
    }
    hormiga::lan::Offer o;
    o.peer_id = "typed:" + a;
    o.address = a;
    o.port = port;
    o.user = "the device at " + a;
    o.db = "Shared from " + a;
    std::string err;
    const fs::path dest = fs::path(rt.dest) / hormiga::lan::file_stem(o.db);
    if (!LanRuntime::start_join(app, o, dest, err)) said(err);
}

}  // namespace

void LanRuntime::draw_discover(HormigaApp& app) {
    of(app).discovering = true;
    ImGui::SetNextWindowSize(ImVec2(520, 520), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Discover databases", &app.win_discover)) draw_discover_body(app);
    ImGui::End();
}

/* The window's content, on its own so the phone's Together screen draws the
 * same join flow (phone/phone.cpp): one way to join, whatever the screen. */
void LanRuntime::draw_discover_body(HormigaApp& app) {
    LanRuntime& rt = of(app);
    ImGui::TextWrapped("Databases someone is sharing on this network right now. Ask to join one; "
                       "the person sharing it has to allow you.");
    if (rt.me.username.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.55f, 0.35f, 1));
        ImGui::TextWrapped("Set a username first - the host sees it when you ask.");
        ImGui::PopStyleColor();
        // on a phone this switches to the Me screen (phone/phone.cpp reads it)
        if (ImGui::SmallButton("Open profile")) app.win_profile = true;
    }
    if (!rt.dest[0]) std::snprintf(rt.dest, sizeof rt.dest, "%s", default_dest().c_str());
    if (!app.phone) { // a phone keeps its databases where the device says (platform/device_paths.hpp)
        ImGui::SeparatorText("Where a joined database goes");
        ImGui::SetNextItemWidth(-130);
        ImGui::InputText("##dest", rt.dest, sizeof rt.dest);
        ImGui::SameLine();
        if (ImGui::Button("Choose folder...") && app.on_pick_folder) {
            const std::string picked = app.on_pick_folder();
            if (!picked.empty()) std::snprintf(rt.dest, sizeof rt.dest, "%s", picked.c_str());
        }
        maiz::dim_wrapped("Each database gets its own folder inside this one. The one you have open is backed up first.");
    }

    ImGui::SeparatorText(ICON_FA_WIFI "  On this network");
    const auto found = offers(app);
    if (found.empty()) {
        maiz::dim_wrapped("Looking... (the other device needs Share database > Share over local network)");
    }
    /* NOTHING FOUND, SAID AND ANSWERED (2026-12-07). The author shared from a
     * phone and the laptop showed "Looking..." for good, with nothing to try.
     * After a few seconds this says what keeps devices apart, in the order it
     * happens, and offers the last path: the sharing device's address, which
     * its own sharing screen shows. A join by address is the same join (the
     * code on both screens, the host's Allow); only the finding is skipped. */
    {
        static double opened = -1.0, drawn = -1.0;
        const double now = ImGui::GetTime();
        if (drawn < 0.0 || now - drawn > 1.0) opened = now; // the list was just opened
        drawn = now;
        if (found.empty() && now - opened > 8.0) draw_discover_help(app);
    }
    for (const auto& o : found) {
        ImGui::PushID(o.peer_id.c_str());
        const ImVec2 at = ImGui::GetCursorScreenPos();
        draw_avatar(app, "", o.user, o.color.empty() ? "#888888" : o.color, at.x, at.y + 2, 34);
        ImGui::Dummy(ImVec2(34, 38));
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Text("%s", o.db.c_str());
        ImGui::TextDisabled("shared by %s  -  %s", o.user.c_str(), o.address.c_str());
        if (!o.description.empty()) {
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(o.description.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::BeginDisabled(rt.joining || rt.me.username.empty());
        if (ImGui::Button("Ask to join")) {
            std::string err;
            const fs::path dest = fs::path(rt.dest) / hormiga::lan::file_stem(o.db);
            if (!start_join(app, o, dest, err)) app.toast(err, true);
        }
        ImGui::EndDisabled();
        ImGui::EndGroup();
        ImGui::Separator();
        ImGui::PopID();
    }

    std::string status, sas, error;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        status = rt.join_status;
        sas = rt.join_sas;
        error = rt.join_error;
    }
    if (!status.empty()) {
        ImGui::SeparatorText("Joining");
        if (!sas.empty() && rt.joining) {
            ImGui::TextWrapped("Check that the other screen shows the same code:");
            ImGui::SetWindowFontScale(2.0f);
            ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1), "%s", sas.c_str());
            ImGui::SetWindowFontScale(1.0f);
            if (const std::string w = hormiga::pinwords::code_words(sas); !w.empty()) ImGui::Text("%s", w.c_str());
        }
        ImGui::TextWrapped("%s", status.c_str());
        if (!error.empty()) ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.35f, 1), "%s", error.c_str());
    }
}

/* ── keeping in sync (lan-sharing.md §3b) ───────────────────────────────────── */

/* Shown while presence is on, other members exist, and none is here. The
 * warning waits twenty seconds -- about seven missed announcements, long enough
 * for a member who is merely starting up to appear; the addresses do not. */
void LanRuntime::draw_network_help(HormigaApp& app) {
    LanRuntime& rt = of(app);
    if (rt.alone_since < 0) return;
    if (rt.alone_seconds >= 20.0) {
        ImGui::TextColored(ImVec4(0.95f, 0.7f, 0.3f, 1), ICON_FA_TRIANGLE_EXCLAMATION "  No other member can be heard");
        maiz::dim_wrapped("If they have Hormiga open on this same Wi-Fi, the network is probably keeping devices "
                          "apart. Public Wi-Fi (libraries, cafes, hotels, campuses) usually does, and no app can get "
                          "past it. Put both devices on one hotspot instead: a phone's hotspot, or a Windows "
                          "laptop's Mobile hotspot (Settings > Network & internet). They find each other there on "
                          "their own.");
    }
    if (rt.my_networks.empty()) maiz::dim_wrapped("This device is not on a local network right now.");
    else {
        ImGui::TextDisabled("This device is on:");
        for (const auto& n : rt.my_networks) ImGui::BulletText("%s", n.c_str());
    }

    /* THE LAST PATH: type the other device's address, as the other device shows
     * it in this same list. Only a member's announcement is ever opened, so a
     * wrong address costs one small datagram every 3 s and nothing else. */
    load_typed_addresses(rt);
    static char typed[48] = {};
    ImGui::TextDisabled("Or reach a member's device by its address:");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    const bool enter = ImGui::InputTextWithHint("##lan_addr", "192.168.137.1", typed, sizeof typed,
                                                ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (ImGui::Button("Add") || enter) {
        std::string a(typed);
        while (!a.empty() && a.back() == ' ') a.pop_back();
        while (!a.empty() && a.front() == ' ') a.erase(a.begin());
        if (!maiz::lan::Ipv4::parse(a)) app.toast("that is not an address like 192.168.1.23", true);
        else if (std::find(rt.typed_addresses.begin(), rt.typed_addresses.end(), a) == rt.typed_addresses.end()) {
            if (rt.typed_addresses.size() >= 8) rt.typed_addresses.erase(rt.typed_addresses.begin());
            rt.typed_addresses.push_back(a);
            save_typed_addresses(rt);
        }
        typed[0] = 0;
    }
    for (std::size_t i = 0; i < rt.typed_addresses.size(); ++i) {
        ImGui::PushID((int)i);
        ImGui::BulletText("%s", rt.typed_addresses[i].c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Forget")) {
            rt.typed_addresses.erase(rt.typed_addresses.begin() + (std::ptrdiff_t)i);
            save_typed_addresses(rt);
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }
}

void LanRuntime::draw_sync_section(HormigaApp& app) {
    LanRuntime& rt = of(app);
    ImGui::SeparatorText(ICON_FA_ROTATE "  Keeping in sync");
#ifdef HORMIGA_HAVE_NET
    /* STAGE C: the questions and the answer both belong to Void Maiz now.
     * `draw_conflicts` returns the choice made this frame; `Network::resolve`
     * records it as THIS device's act, so the other member sees the question
     * answered rather than asked again. A stale row is refused rather than
     * overwriting a value nobody saw, which is why the rows are re-read. */
    if (!rt.net) {
        maiz::dim_wrapped("Starts once this database is shared or joined: members who are on the "
                            "same network then keep it in sync on their own.");
        return;
    }
    // the Antfarm has synced since 0.1.8, except nodes naming a credential file
    maiz::dim_wrapped("Members who are here sync automatically, pictures included. Private notes, and "
                        "Antfarm nodes that name a credential file, stay on this device.");
    int open_links = 0;
    for (const auto& l : rt.net->links()) open_links += l.open ? 1 : 0;
    if (open_links)
        ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1), "%d member(s) connected", open_links);
    const maiz::ConflictChoice chose = maiz::draw_conflicts(rt.net->conflicts());
    if (!chose.row.empty() && chose.side >= 0) {
        const double now = ImGui::GetTime();
        if (!rt.net->resolve(chose.row, (std::size_t)chose.side, (maiz::NetMillis)(now * 1000.0)))
            app.toast("that conflict changed while you were reading it - look again", true);
    }
    maiz::draw_anomalies(rt.net->anomalies());
    return;
#else
    if (!rt.replica) {
        maiz::dim_wrapped("Starts once this database is shared or joined: members who are on the "
                            "same network then keep it in sync on their own.");
        return;
    }
    maiz::dim_wrapped("Members who are here sync automatically. Private notes stay on this computer.");
    if (!rt.synced_note.empty()) ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1), "%s", rt.synced_note.c_str());

    std::map<std::string, Progress> progress;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        progress = rt.progress;
    }
    for (const auto& [fp, p] : progress) {
        ImGui::PushID(fp.c_str());
        char label[96];
        if (p.total > 0)
            std::snprintf(label, sizeof label, "%s %s: %s of %s", p.sending ? "sending to" : "receiving from",
                          p.user.c_str(), human(p.done).c_str(), human(p.total).c_str());
        else
            std::snprintf(label, sizeof label, "connecting to %s...", p.user.c_str());
        ImGui::ProgressBar(p.total > 0 ? (float)p.done / (float)p.total : 0.0f, ImVec2(-1, 0), label);
        ImGui::PopID();
    }

    if (rt.conflicts.empty()) {
        maiz::dim_wrapped("No conflicts.");
        return;
    }
    ImGui::TextColored(ImVec4(0.95f, 0.7f, 0.3f, 1), "%d conflict(s) - nothing was decided for you",
                       (int)rt.conflicts.size());
    auto name_of = [&app](const std::string& id) {
        for (const auto& n : app.scene.nodes)
            if (n.id == id) return n.name;
        return id.empty() ? std::string("(the mantle)") : id;
    };
    int i = 0;
    for (const auto& c : rt.conflicts) {
        ImGui::PushID(i++);
        const std::string what = !c.glyph.empty() ? "type " + c.glyph : c.mantle + " / " + name_of(c.rune);
        if (c.kind == "deleted_while_edited") {
            ImGui::TextWrapped("%s: one member deleted it while another was editing it.", what.c_str());
            for (std::size_t s = 0; s < c.sides.size(); ++s) {
                if (s) ImGui::SameLine();
                const std::string label = c.sides[s] == "kept" ? "Keep it" : "Delete it";
                if (ImGui::SmallButton(label.c_str())) {
                    const std::string hash = c.hash;
                    app.run_busy("Settling the conflict", [&app, hash, s] { LanRuntime::resolve_conflict(app, hash, s); });
                }
            }
        } else {
            ImGui::TextWrapped("%s, %s: two different edits.", what.c_str(), c.field.c_str());
            for (std::size_t s = 0; s < c.sides.size(); ++s) {
                std::string shown = c.sides[s].size() > 60 ? c.sides[s].substr(0, 57) + "..." : c.sides[s];
                if (ImGui::SmallButton(("Use: " + shown + "##" + std::to_string(s)).c_str())) {
                    const std::string hash = c.hash;
                    app.run_busy("Settling the conflict", [&app, hash, s] { LanRuntime::resolve_conflict(app, hash, s); });
                }
            }
        }
        ImGui::PopID();
    }
#endif
}
