/* phone/phone_folders.cpp — the folder browser, and the profile the apps share.
 *
 * The author, 2026-12-04: "instead of 'save' we should have a button 'save to
 * folder' where then we select a folder on the phone where the file will be
 * stored. all the apps should do this, so they can reference the same data and
 * share files ... for profile, we should also have 'get profile info from
 * folder'." (okf/concepts/sections/sibling-apps.md, "One folder".)
 *
 * ONE BROWSER, FOUR ERRANDS: save the database here, open a .miga from here,
 * put the person here, take the person from here. It is drawn IN PLACE of the
 * Databases or Profile screen, so both shells (the full app's screens and the
 * Calendar's own layout) have it without a route of their own; Back closes it.
 *
 * The places it starts from: the folder the apps share (Documents/Hormiga, the
 * one every Hormiga app looks in without being told), the phone's storage, this
 * app's own folder, and the folders used lately. A folder outside the app's own
 * needs all-files access on Android 11+ (Q156): the browser says so and opens
 * the system's switch, rather than failing to write.
 *
 * THE PERSON FOLLOWS ITSELF. Once a folder holds the person (person_sync): a
 * change made on Profile here is put there, and coming back to the front takes
 * a newer one from there, so a name changed in Calendar is Maps' name too. */
#include "phone/phone_ui.hpp"

#include "platform/device_paths.hpp"
#include "platform/profile.hpp"

#include <algorithm>
#include <cfloat>
#include <sstream>

using namespace hormiga::phone;
namespace fs = std::filesystem;

namespace {

std::string pref(const char* key) {
    const auto st = hormiga::app_settings::load();
    const auto it = st.prefs.find(key);
    return it == st.prefs.end() ? std::string() : it->second;
}

void set_pref(const char* key, const std::string& value) {
    auto st = hormiga::app_settings::load();
    st.prefs[key] = value;
    hormiga::app_settings::save(st);
}

/* The folders used lately, newest first (a device's, never a database's). */
std::vector<fs::path> recent_folders() {
    std::vector<fs::path> out;
    std::istringstream in(pref("folders.recent"));
    for (std::string line; std::getline(in, line);)
        if (!line.empty()) out.emplace_back(line);
    return out;
}

void note_folder(const fs::path& dir) {
    std::error_code ec;
    const std::string d = fs::absolute(dir, ec).lexically_normal().string();
    std::string joined = d;
    int n = 1;
    for (const auto& r : recent_folders())
        if (r.string() != d && n < 5) joined += "\n" + r.string(), ++n;
    set_pref("folders.recent", joined);
}

bool inside(const fs::path& file, const fs::path& dir) {
    if (dir.empty()) return false;
    std::error_code ec;
    const fs::path rel = fs::absolute(file, ec).lexically_normal().lexically_relative(fs::absolute(dir, ec).lexically_normal());
    return !rel.empty() && *rel.begin() != "..";
}

/* A folder as a person reads it: from the place it is in, not from "/". */
std::string shown(const fs::path& p) {
    const auto& dev = hormiga::device::get();
    std::error_code ec;
    const fs::path a = fs::absolute(p, ec).lexically_normal();
    auto under = [&](const fs::path& root, const char* name) -> std::string {
        if (root.empty()) return {};
        const fs::path r = fs::absolute(root, ec).lexically_normal();
        if (a == r) return name;
        if (!inside(a, r)) return {};
        std::string s = name;
        for (const auto& part : a.lexically_relative(r)) s += "  \xE2\x80\xBA  " + part.string(); // ›
        return s;
    };
    for (auto [root, name] : {std::pair<fs::path, const char*>{dev.data, "This app's own folder"},
                              std::pair<fs::path, const char*>{dev.storage, "This phone"}})
        if (std::string s = under(root, name); !s.empty()) return s;
    return a.string();
}

std::string person_key(const hormiga::profile::Profile& p) { return p.username + "\n" + p.color + "\n" + p.avatar; }

} // namespace

bool HormigaApp::PhoneUi::files_access(HormigaApp& app, PhoneUi& ph) {
    if (ImGui::GetTime() - ph.folders.access_at > 1.0) {
        ph.folders.access_at = ImGui::GetTime();
        ph.folders.access = app.files_access();
    }
    return ph.folders.access;
}

void HormigaApp::PhoneUi::open_folders(HormigaApp& app, PhoneUi& ph, int mode) {
    auto& F = ph.folders;
    F.mode = mode;
    F.read_at = -100.0;
    F.access_at = -100.0;
    F.new_folder[0] = 0;
    const auto& dev = hormiga::device::get();
    std::error_code ec;
    // where it starts: the folder already chosen for this errand, else the shared one
    fs::path start;
    if (mode == kPersonPut || mode == kPersonTake) start = pref("profile.folder");
    if (start.empty() && (mode == kSaveHere || mode == kOpenFrom) && !app.cur_miga.empty() &&
        !inside(app.cur_miga, dev.data))
        start = fs::path(app.cur_miga).parent_path();
    if (start.empty() || !fs::is_directory(start, ec)) start = dev.shared;
    if (start.empty()) start = dev.databases;
    if (start == dev.shared && files_access(app, ph)) fs::create_directories(start, ec); // the apps' meeting place
    if (!fs::is_directory(start, ec)) start = dev.storage.empty() ? dev.databases : dev.storage;
    F.at = start;
}

bool HormigaApp::PhoneUi::folders_back(PhoneUi& ph) {
    if (ph.folders.mode == kFoldersClosed) return false;
    const auto& dev = hormiga::device::get();
    // Back goes up a folder first, the way a file manager's does, and closes at a place
    for (const fs::path& root : {dev.storage, dev.data, dev.shared})
        if (!root.empty() && ph.folders.at.lexically_normal() == root.lexically_normal()) {
            ph.folders.mode = kFoldersClosed;
            return true;
        }
    if (ph.folders.at.has_parent_path() && ph.folders.at.parent_path() != ph.folders.at) {
        ph.folders.at = ph.folders.at.parent_path();
        return true;
    }
    ph.folders.mode = kFoldersClosed;
    return true;
}

bool HormigaApp::PhoneUi::folders_page(HormigaApp& app, PhoneUi& ph) {
    auto& F = ph.folders;
    if (F.mode == kFoldersClosed) return false;
    const float dp = ph.dp;
    const auto& dev = hormiga::device::get();
    std::error_code ec;
    LanRuntime& rt = LanRuntime::of(app);

    const char* ask = F.mode == kSaveHere    ? "Keep this database in which folder?"
                      : F.mode == kOpenFrom  ? "Open a database from which folder?"
                      : F.mode == kPersonPut ? "Share your profile into which folder?"
                                             : "Take your profile from which folder?";
    ImGui::TextUnformatted(ask);
    if (F.mode == kSaveHere || F.mode == kOpenFrom)
        maiz::dim_wrapped("A database in Documents/Hormiga is opened in place by every Hormiga app on this phone: "
                          "Calendar, Maps, Notes and Hormiga itself all work on the same file.");

    // ── all-files access (Android 11+), when a folder outside the app's own is shown ──
    const bool own = inside(F.at, dev.data);
    if (!own && !files_access(app, ph)) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram));
        ImGui::TextWrapped(ICON_FA_LOCK "  Hormiga needs to be allowed to reach your files to use a folder "
                           "outside its own.");
        ImGui::PopStyleColor();
        if (ImGui::Button("Allow access to files", ImVec2(-FLT_MIN, 0))) {
            if (app.on_ask_files_access) app.on_ask_files_access();
            F.access_at = -100.0;
        }
        maiz::dim_wrapped("Android opens its own switch, \"Allow access to manage all files\": turn it on and come "
                          "back. Hormiga only reads and writes the folders you choose here.");
    }

    // ── places ───────────────────────────────────────────────────────────────
    ImGui::Spacing();
    auto place = [&](const char* icon, const char* label, const fs::path& p) {
        if (p.empty()) return;
        const bool here = F.at.lexically_normal() == p.lexically_normal();
        if (here) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::Button((std::string(icon) + "  " + label).c_str())) {
            if (p == dev.shared && files_access(app, ph)) fs::create_directories(p, ec);
            F.at = p;
            F.read_at = -100.0;
        }
        if (here) ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::GetCursorPosX() > ImGui::GetContentRegionMax().x * 0.55f) ImGui::NewLine();
    };
    place(ICON_FA_SHARE_NODES, "Shared by the apps", dev.shared);
    place(ICON_FA_MOBILE_SCREEN, "This phone", dev.storage);
    place(ICON_FA_LOCK, "Only this app", F.mode == kPersonPut || F.mode == kPersonTake ? fs::path() : dev.databases);
    ImGui::NewLine();
    for (const auto& r : recent_folders())
        if (fs::is_directory(r, ec) && r != dev.shared && r != dev.storage && r != dev.databases) {
            if (ImGui::SmallButton((std::string(ICON_FA_FOLDER "  ") + r.filename().string()).c_str())) {
                F.at = r;
                F.read_at = -100.0;
            }
            ImGui::SameLine();
        }
    ImGui::NewLine();

    // ── where it is ──────────────────────────────────────────────────────────
    ImGui::SeparatorText(shown(F.at).c_str());
    if (F.read_for != F.at || ImGui::GetTime() - F.read_at > 2.0) {
        F.read_for = F.at;
        F.read_at = ImGui::GetTime();
        F.rows.clear();
        for (fs::directory_iterator it(F.at, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            std::error_code e2;
            if (it->is_directory(e2)) F.rows.push_back({name, true});
            else if (it->path().extension() == ".miga") F.rows.push_back({name, false});
        }
        std::sort(F.rows.begin(), F.rows.end(), [](const auto& a, const auto& b) {
            if (a.second != b.second) return a.second; // folders first
            return a.first < b.first;
        });
    }

    // the body: its own scrolling list, leaving room for the action at the bottom
    const float action_h = ImGui::GetFrameHeightWithSpacing() * 1.6f;
    ImGui::BeginChild("##folder_rows", ImVec2(0, std::max(120.0f * dp, ImGui::GetContentRegionAvail().y - action_h)),
                      ImGuiChildFlags_None);
    const float row_h = 44.0f * dp;
    const bool at_root = (!dev.storage.empty() && F.at.lexically_normal() == dev.storage.lexically_normal()) ||
                         F.at.parent_path() == F.at;
    if (!at_root && ImGui::Selectable(ICON_FA_TURN_UP "  Up a folder", false, 0, ImVec2(0, row_h))) {
        F.at = F.at.parent_path();
        F.read_at = -100.0;
    }
    if (F.rows.empty()) ImGui::TextDisabled(ec ? "Hormiga cannot read this folder." : "Nothing here yet.");
    fs::path go_into;
    for (const auto& [name, is_dir] : F.rows) {
        ImGui::PushID(name.c_str());
        if (is_dir) {
            const bool person = fs::exists(hormiga::profile::person_file(F.at / name), ec);
            std::string label = std::string(ICON_FA_FOLDER "  ") + name;
            if (name == "hormiga-profile") label += "   (a shared profile)";
            else if (person && (F.mode == kPersonPut || F.mode == kPersonTake)) label += "   (has a profile)";
            if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, row_h))) go_into = F.at / name;
        } else {
            const bool openable = F.mode == kOpenFrom;
            const fs::path file = F.at / name;
            const bool is_open = !app.cur_miga.empty() && fs::exists(app.cur_miga, ec) && fs::equivalent(file, app.cur_miga, ec);
            std::string label = std::string(ICON_FA_DATABASE "  ") + fs::path(name).stem().string();
            if (is_open) label += "   (open now)";
            ImGui::BeginDisabled(!openable || is_open);
            if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, row_h))) {
                const std::string path = file.string();
                note_folder(F.at);
                F.mode = kFoldersClosed;
                switch_database(app, "Opening " + fs::path(name).stem().string(), [&app, path] {
                    app.open_database(path);
                    hormiga::app_settings::note_recent(path);
                });
            }
            ImGui::EndDisabled();
        }
        ImGui::PopID();
    }
    if (!go_into.empty()) {
        F.at = go_into;
        F.read_at = -100.0;
    }
    // a new folder, here
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-ImGui::CalcTextSize(ICON_FA_FOLDER_PLUS "  Make").x -
                            ImGui::GetStyle().FramePadding.x * 2 - ImGui::GetStyle().ItemSpacing.x);
    const bool make = ImGui::InputTextWithHint("##newfolder", "A new folder here", F.new_folder, sizeof F.new_folder,
                                               ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Go);
    ImGui::SameLine();
    if ((ImGui::Button(ICON_FA_FOLDER_PLUS "  Make") || make) && F.new_folder[0]) {
        std::string n = F.new_folder;
        n.erase(std::remove_if(n.begin(), n.end(), [](char ch) { return ch == '/' || ch == '\\' || ch == ':'; }), n.end());
        if (!n.empty() && n != "." && n != "..") {
            fs::create_directories(F.at / n, ec);
            if (ec) maiz::show_snackbar(ph.snack, "Could not make it: " + ec.message());
            else F.at = F.at / n, F.read_at = -100.0;
        }
        F.new_folder[0] = 0;
    }
    ImGui::EndChild();

    // ── the errand ───────────────────────────────────────────────────────────
    ImGui::Separator();
    const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button("Cancel", ImVec2(F.mode == kOpenFrom ? -FLT_MIN : half, 0))) F.mode = kFoldersClosed;
    if (F.mode == kOpenFrom) return true;
    ImGui::SameLine();
    const bool person_here = fs::exists(hormiga::profile::person_file(F.at), ec);
    const char* act = F.mode == kSaveHere ? ICON_FA_FLOPPY_DISK "  Keep it here"
                      : F.mode == kPersonPut ? ICON_FA_CHECK "  Share it here"
                                             : ICON_FA_CHECK "  Take it from here";
    ImGui::BeginDisabled((F.mode == kPersonTake && !person_here) || (!own && !files_access(app, ph)));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.06f, 0.06f, 0.06f, 1.0f));
    const bool go = ImGui::Button(act, ImVec2(-FLT_MIN, 0));
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();
    if (F.mode == kPersonTake && !person_here)
        maiz::dim_wrapped("No shared profile in this folder. Another Hormiga app puts one there with \"Share it\" on "
                          "its Profile.");
    if (!go) return true;

    const fs::path dir = F.at;
    const int mode = F.mode;
    F.mode = kFoldersClosed;
    note_folder(dir);
    if (mode == kSaveHere) {
        if (app.phone) flush_note(app, *app.phone); // a note being typed belongs in the file
        app.run_busy("Saving it in the folder", [&app, dir] {
            const std::string err = app.move_database_to(dir);
            if (!app.phone) return;
            PhoneUi& p = *app.phone;
            p.listed_at = -100.0;
            p.packed_for = app.cur_miga;
            p.packed_hash = std::hash<std::string>{}(app.core.export_state());
            maiz::show_snackbar(p.snack, err.empty() ? "Now kept in " + dir.filename().string()
                                                     : "Not saved: " + err);
        });
    } else if (mode == kPersonPut) {
        std::string err;
        if (hormiga::profile::share_person(rt.me, dir, &err)) {
            set_pref("profile.folder", dir.string());
            ph.person_shared = person_key(rt.me);
            maiz::show_snackbar(ph.snack, "Profile shared in " + dir.filename().string());
        } else {
            maiz::show_snackbar(ph.snack, "Not shared: " + err);
        }
    } else if (mode == kPersonTake) {
        std::string err;
        if (hormiga::profile::take_person(rt.me, dir, &err)) {
            set_pref("profile.folder", dir.string());
            ph.person_shared = person_key(rt.me);
            rt.members_read_at = -100.0;
            maiz::show_snackbar(ph.snack, "You are " + hormiga::profile::display_name(rt.me) + " here too");
        } else {
            maiz::show_snackbar(ph.snack, "Not taken: " + err);
        }
    }
    return true;
}

/* THE PERSON FOLLOWS ITSELF, once a folder holds it: on start and on coming
 * back to the front a newer one there is taken; a change made here is put. */
void HormigaApp::PhoneUi::person_sync(HormigaApp& app, PhoneUi& ph) {
    if (ph.resumes_seen == app.resumes && ImGui::GetFrameCount() % 30 != 0) return; // cheap: twice a second at most
    const std::string folder = pref("profile.folder");
    LanRuntime& rt = LanRuntime::of(app);
    if (folder.empty()) {
        ph.resumes_seen = app.resumes;
        return;
    }
    std::error_code ec;
    if (ph.resumes_seen != app.resumes) { // started, or back at the front: theirs, if it differs
        ph.resumes_seen = app.resumes;
        const auto there = hormiga::profile::peek_person(folder);
        /* A change made here and not yet put there goes there first: taking
         * theirs over it would lose it. And the picture counts: a new picture
         * alone is a change too (release audit, 2026-12-18). */
        if (!ph.person_shared.empty() && person_key(rt.me) != ph.person_shared) {
            std::string err;
            if (hormiga::profile::share_person(rt.me, folder, &err)) ph.person_shared = person_key(rt.me);
            return;
        }
        if (!there.username.empty() || !there.color.empty()) {
            if (person_key(there) != person_key(rt.me) || ph.person_shared.empty()) {
                std::string err;
                if (hormiga::profile::take_person(rt.me, folder, &err)) rt.members_read_at = -100.0;
            }
            ph.person_shared = person_key(rt.me);
        }
        return;
    }
    // a change made here (Profile's name, colour or picture): put it there
    if (!ph.person_shared.empty() && person_key(rt.me) != ph.person_shared) {
        std::string err;
        if (hormiga::profile::share_person(rt.me, folder, &err)) ph.person_shared = person_key(rt.me);
        else app.log.push_back({"warn", "profile", "could not share the profile into " + folder + ": " + err});
    }
}

/* Profile's own section: where the person is shared, and the two errands. */
void HormigaApp::PhoneUi::profile_folder(HormigaApp& app, PhoneUi& ph) {
    ImGui::SeparatorText("Your other Hormiga apps on this phone");
    const std::string folder = pref("profile.folder");
    if (folder.empty()) {
        maiz::dim_wrapped("Calendar, Maps, Notes and Hormiga each keep a profile. Share this one into a folder and "
                          "take it in the others, and your name, colour and picture are the same in all of them. "
                          "Your keys stay in each app.");
    } else {
        maiz::dim_wrapped(("Shared through " + shown(folder) +
                           ". A change made here goes there, and a newer one there is taken when this app comes back.")
                              .c_str());
    }
    const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button(ICON_FA_RIGHT_TO_BRACKET "  Get from folder", ImVec2(half, 0))) open_folders(app, ph, kPersonTake);
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_SHARE_NODES "  Share to folder", ImVec2(-FLT_MIN, 0))) open_folders(app, ph, kPersonPut);
    if (!folder.empty() && ImGui::SmallButton("Stop sharing it")) {
        set_pref("profile.folder", "");
        ph.person_shared.clear();
    }
}
