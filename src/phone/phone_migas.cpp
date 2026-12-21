/* phone/phone_migas.cpp — Migas: the databases on this phone, and every file a
 * phone asks the system for (photos in, .miga files in and out).
 *
 * The author, 2026-09-25: a "database manager" for "managing the creation of
 * databases, opening between other databases, and keeping track of the
 * existing miga files on the device", with a desktop version too
 * (ui/databases.cpp), and "make sure the miga filetype is able to go onto
 * mobile devices". A miga is a crumb, and what an ant carries home; the
 * network screen is Migos, the people you share them with.
 *
 * NOTHING IS LOST BY SWITCHING. Opening another database replaces the working
 * copy, so the one open now is saved into its .miga first, and one that was
 * never saved gets a dated name in this phone's databases folder instead of
 * vanishing.
 *
 * FILES COME AND GO THROUGH THE SYSTEM (voidmaiz/documents.hpp): its picker
 * copies a .miga or a photo into the app's own folder, its save dialog copies a
 * .miga out to wherever the person chose, and "Open with Void Hormiga" on a
 * .miga in a chat or a file manager arrives the same way. Every answer comes
 * back through document_arrived, the one door. */
#include "app/reliability_log.hpp" // seen_sentence: what this device has seen of a station
#include "app/plaza_device.hpp"  // refuse_sending: a copy is a way to pass a database on
#include "phone/phone_ui.hpp"

#include "platform/device_paths.hpp"
#include "domain/workspaces.hpp"      // what a new database can start as

#include <cfloat>
#include <ctime>

using namespace hormiga::phone;
namespace fs = std::filesystem;

namespace {

fs::path incoming_dir(HormigaApp& app) { return app.base_dir / "incoming"; }

std::string when_text(long long t) {
    if (t <= 0) return {};
    const std::time_t tt = (std::time_t)t;
    char b[40];
    std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", std::localtime(&tt));
    return b;
}

/* A free path for `stem`.miga in `dir`: stem, stem-2, stem-3, ... */
fs::path free_path(const fs::path& dir, const std::string& stem) {
    std::error_code ec;
    fs::path p = dir / (stem + ".miga");
    for (int n = 2; fs::exists(p, ec); ++n) p = dir / (stem + "-" + std::to_string(n) + ".miga");
    return p;
}

std::string slug_name(const char* s) {
    std::string out;
    for (const char* c = s; *c; ++c) {
        const unsigned char ch = (unsigned char)*c;
        if (std::isalnum(ch)) out += (char)std::tolower(ch);
        else if ((ch == ' ' || ch == '-' || ch == '_') && !out.empty() && out.back() != '-') out += '-';
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

} // namespace

/* Save what is open before anything replaces it (see the header). */
void HormigaApp::PhoneUi::keep_current(HormigaApp& app) {
    /* UNCHANGED SINCE IT WAS PACKED OR OPENED: nothing to write. Packing is the
     * whole database with every picture in it, and doing it on every switch
     * held a phone's only thread for seconds at a time (2026-09-27). */
    const std::size_t now = std::hash<std::string>{}(app.core.export_state());
    std::error_code ec;
    if (app.phone && !app.cur_miga.empty() && app.phone->packed_for == app.cur_miga &&
        app.phone->packed_hash == now && fs::exists(app.cur_miga, ec))
        return;
    if (!app.cur_miga.empty()) {
        app.save_database();
        if (app.phone) {
            app.phone->packed_for = app.cur_miga;
            app.phone->packed_hash = now;
        }
        return;
    }
    const fs::path dir = hormiga::device::get().databases;
    fs::create_directories(dir, ec);
    char stamp[32];
    const std::time_t t = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "unsaved-%Y%m%d-%H%M", std::localtime(&t));
    app.save_database_as(free_path(dir, stamp).string());
}

/* EVERY SWITCH, ONE WAY (2026-09-27). The author: switching between databases
 * "causes errors, and the app stops responding correctly". The switch ran in
 * the middle of drawing a screen: the database was replaced under the rest of
 * that frame, which then applied the old screen's commands, and a note still
 * being typed, to the new database. Now it is deferred to the start of the next
 * frame (run_busy: "Opening..." shows meanwhile), the open one is kept first,
 * and the phone forgets everything that belonged to the old database. */
void HormigaApp::PhoneUi::switch_database(HormigaApp& app, const std::string& label, std::function<void()> act) {
    if (app.phone) flush_note(app, *app.phone); // a note being typed belongs to the database it was typed in
    app.run_busy(label, [&app, act] {
        PhoneUi::keep_current(app);
        act();
        if (!app.phone) return;
        PhoneUi& ph = *app.phone;
        for (auto& st : ph.stacks) st.reset();
        ph.scroll_at.clear();
        ph.note_for.clear();
        ph.note_dirty = false;
        ph.photo_rune.clear();
        ph.photo_field.clear();
        ph.swipe = maiz::SwipeListState{};
        ph.kind.clear();
        ph.search[0] = 0;
        ph.note_search[0] = 0;
        ph.dial_open = false;
        ph.confirm_remove.clear();
        ph.listed_at = -100.0;
        ph.use_failed_at = -100.0;
        app.ed.selection.clear();
        ph.packed_for = app.cur_miga; // as opened: nothing to pack until it changes
        ph.packed_hash = std::hash<std::string>{}(app.core.export_state());
        ph.screen = kData;
    });
}

void HormigaApp::PhoneUi::migas(HormigaApp& app, PhoneUi& ph, Frame& fr) {
    if (folders_page(app, ph)) return; // phone_folders.cpp: choosing a folder
    /* HORMIGA PLAZA'S DATABASES (2026-12-20, the author: "organizing databases
     * needs to be its own screen and its own focus"): the databases, and how
     * the open one is shared (Migos), one screen with two sides. */
    if (ph.flavor == Flavor::Plaza) {
        int tab = ph.db_tab;
        if (maiz::segmented("##db-tab", {ICON_FA_DATABASE "  Databases", ICON_FA_USERS "  Sharing"}, tab)) ph.db_tab = tab;
        ImGui::Spacing();
        if (ph.db_tab == 1) return migos(app, ph, fr);
    }
    const float dp = ph.dp;
    const auto& dev = hormiga::device::get();
    const fs::path dir = dev.databases;
    const bool shared_ok = !dev.shared.empty() && files_access(app, ph);
    if (ImGui::GetTime() - ph.listed_at > 2.0) { // the folders, re-read every couple of seconds
        ph.listed_at = ImGui::GetTime();
        std::vector<std::string> where = {dir.string()};
        if (shared_ok) where.push_back(dev.shared.string()); // what the other Hormiga apps keep there too
        ph.known = hormiga::app_settings::known_databases(where);
    }
    std::error_code ec;
    const std::string open_now = app.cur_miga.empty() ? std::string() : fs::absolute(app.cur_miga, ec).lexically_normal().string();

    // ── the one open now ─────────────────────────────────────────────────────
    ImGui::SeparatorText("Open now");
    ImGui::TextUnformatted(open_now.empty() ? "An unsaved database" : fs::path(open_now).stem().string().c_str());
    if (!open_now.empty()) ImGui::TextDisabled("%s", human_bytes((long long)fs::file_size(open_now, ec)).c_str());
    const bool in_shared = [&] {
        if (open_now.empty() || dev.shared.empty()) return false;
        const fs::path rel = fs::path(open_now).lexically_relative(fs::absolute(dev.shared, ec).lexically_normal());
        return !rel.empty() && *rel.begin() != "..";
    }();
    if (!open_now.empty())
        maiz::dim_wrapped(in_shared ? "In the folder the Hormiga apps share: Calendar, Maps, Notes and Hormiga all open "
                                      "this same file, and each reads the others' changes when it comes back."
                                    : "Only this app can reach it. Keep it in a folder to open it from the other "
                                      "Hormiga apps too.");
    /* WHETHER IT HAS A STATION (2026-12-20, the author: "weather a database has
     * an associated server also matters"): the stations this device dials for
     * it, and what this device has seen of each. Only the open one: knowing
     * another's would mean opening every file on the phone. */
    {
        const LanRuntime& rt = LanRuntime::of(app);
        if (rt.stations.empty()) {
            maiz::dim_wrapped(ICON_FA_SERVER "  No station: it lives on the devices of the people who share it.");
        } else {
            for (const auto& st : rt.stations) {
                const std::string who = st.label.empty() ? st.host : st.label;
                ImGui::TextUnformatted((std::string(ICON_FA_SERVER "  Station: ") + who).c_str());
                const std::string seen = hormiga::reliability::seen_sentence(st.fingerprint);
                if (!seen.empty()) maiz::dim_wrapped(seen.c_str());
            }
        }
    }
    if (ImGui::TreeNode("Where it lives on this phone")) { // Q119's `home`, read-only
        LanRuntime::draw_home(app);
        ImGui::TreePop();
    }
    /* "SAVE TO FOLDER" IS THE SAVE (2026-12-04, the author: "instead of 'save' we
     * should have a button 'save to folder'"). It saves on leaving the front
     * anyway; what a person decides is where it lives. */
    if (ImGui::Button(ICON_FA_FOLDER_OPEN "  Save to folder...")) open_folders(app, ph, kSaveHere);
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_FILE_EXPORT "  Send a copy...")) {
        PhoneUi::keep_current(app);
        const std::string src = app.cur_miga;
        if (const std::string why = hormiga::plaza::refuse_sending(src); !why.empty())
            maiz::show_snackbar(ph.snack, why);
        else if (!app.on_save_document || !app.on_save_document(kDocExportMiga, src, fs::path(src).filename().string()))
            maiz::show_snackbar(ph.snack, "This device has no save dialog: the file is " + src);
    }

    // ── a new one ────────────────────────────────────────────────────────────
    ImGui::SeparatorText("New database");
    // as what (okf/concepts/platform/workspaces.md): the ones not built yet are shown, not offered
    static int workspace = 0;
    /* HORMIGA CALENDAR MAKES A CALENDAR (2026-12-04, the author: "for 'new
     * database' we don't need those other templates ... a very minimal template
     * that's just events and tasks"). The full app offers them all. */
    if (ph.flavor == Flavor::Calendar) {
        for (int i = 0; i < hormiga::workspaces::kCount; ++i)
            if (std::string(hormiga::workspaces::kAll[i].key) == "calendar") workspace = i;
    } else {
        for (int i = 0; i < hormiga::workspaces::kCount; ++i) {
            const auto& w = hormiga::workspaces::kAll[i];
            ImGui::BeginDisabled(!w.built);
            if (ImGui::RadioButton(w.built ? w.title : (std::string(w.title) + "  (not yet)").c_str(), workspace == i))
                workspace = i;
            ImGui::EndDisabled();
        }
    }
    maiz::dim_wrapped(hormiga::workspaces::kAll[workspace].line);
    ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Create").x - ImGui::GetStyle().FramePadding.x * 2 - 10 * dp);
    const bool go = ImGui::InputTextWithHint("##newdb", "Its name", ph.new_name, sizeof ph.new_name,
                                             ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Go);
    ImGui::SameLine();
    if ((ImGui::Button("Create") || go) && ph.new_name[0]) {
        const std::string stem = slug_name(ph.new_name);
        if (stem.empty()) {
            maiz::show_snackbar(ph.snack, "Give it a name with a letter or a digit in it");
        } else {
            // made in the shared folder when this app may reach it: every Hormiga app sees it from the start
            const fs::path home = shared_ok ? dev.shared : dir;
            const std::string path = (fs::create_directories(home, ec), free_path(home, stem).string());
            const std::string ws = hormiga::workspaces::kAll[workspace].key;
            switch_database(app, "Making " + stem, [&app, path, ws] {
                app.new_database(ws); // leaves a shared database: a new one is nobody's yet
                app.save_database_as(path);
            });
            ph.new_name[0] = 0;
        }
    }
    maiz::dim_wrapped(shared_ok ? "Made in Documents/Hormiga, where your other Hormiga apps find it. Yours alone "
                                  "until you share it on Migos; making it leaves any database you were sharing."
                                : "Empty, and yours alone until you share it on Migos. Making it leaves any database "
                                  "you were sharing.");

    // ── every one this phone has ─────────────────────────────────────────────
    ImGui::SeparatorText(shared_ok ? "On this phone (here and in the shared folder)" : "On this phone");
    if (ph.known.empty()) ImGui::TextDisabled("None saved yet.");
    const float pad = 12.0f * dp;
    for (const auto& k : ph.known) {
        const bool is_open = k.path == open_now;
        ImGui::PushID(k.path.c_str());
        const ImVec2 r0 = ImGui::GetCursorScreenPos();
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0, pad * 0.3f));
        ImGui::Indent(pad);
        ImGui::TextUnformatted((std::string(ICON_FA_DATABASE "  ") + k.name).c_str());
        std::string meta = human_bytes(k.bytes);
        if (k.modified) meta += "  ·  " + when_text(k.modified);
        if (is_open) meta += "  ·  open now";
        if (k.is_default) meta += "  ·  opens at start";
        ImGui::TextDisabled("%s", meta.c_str());
        if (!is_open) {
            if (ImGui::Button(ICON_FA_FOLDER_OPEN "  Open")) {
                const std::string path = k.path;
                switch_database(app, "Opening " + k.name, [&app, path] {
                    app.open_database(path);
                    hormiga::app_settings::note_recent(path);
                });
            }
            ImGui::SameLine();
        }
        if (ImGui::Button(ICON_FA_FILE_EXPORT "##copy")) {
            if (const std::string why = hormiga::plaza::refuse_sending(k.path); !why.empty())
                maiz::show_snackbar(ph.snack, why);
            else if (!app.on_save_document || !app.on_save_document(kDocExportMiga, k.path, fs::path(k.path).filename().string()))
                maiz::show_snackbar(ph.snack, "This device has no save dialog: the file is " + k.path);
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("save a copy to...");
        ImGui::SameLine();
        if (!k.is_default && ImGui::Button(ICON_FA_STAR "##default")) {
            auto st = hormiga::app_settings::load();
            st.default_database = k.path;
            hormiga::app_settings::save(st);
            ph.listed_at = -100.0;
            maiz::show_snackbar(ph.snack, k.name + " opens when Hormiga starts");
        }
        if (!is_open) {
            ImGui::SameLine();
            const bool armed = ph.confirm_remove == k.path;
            if (armed) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.22f, 0.20f, 1.0f));
            if (ImGui::Button(armed ? ICON_FA_TRASH "  Tap again to remove" : ICON_FA_TRASH "##rm")) {
                if (armed) {
                    fs::remove(k.path, ec);
                    ph.confirm_remove.clear();
                    ph.listed_at = -100.0;
                    maiz::show_snackbar(ph.snack, ec ? "Could not remove it: " + ec.message() : "Removed " + k.name);
                } else {
                    ph.confirm_remove = k.path;
                }
            }
            if (armed) ImGui::PopStyleColor();
        }
        ImGui::Unindent(pad);
        ImGui::Dummy(ImVec2(0, pad * 0.3f));
        ImGui::EndGroup();
        const ImVec2 r1(ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x, ImGui::GetItemRectMax().y);
        ImGui::GetWindowDrawList()->AddRect(r0, r1, ImGui::GetColorU32(is_open ? ImGuiCol_CheckMark : ImGuiCol_Border),
                                            10.0f * dp, 0, is_open ? 2.0f * dp : 1.0f);
        ImGui::PopID();
        ImGui::Spacing();
    }

    // ── bringing one in ──────────────────────────────────────────────────────
    ImGui::SeparatorText("Bring one in");
    if (ImGui::Button(ICON_FA_FOLDER_OPEN "  Open from folder...", ImVec2(-FLT_MIN, 0))) open_folders(app, ph, kOpenFrom);
    maiz::dim_wrapped("Opened where it is: changes go into that file, so another app (or a synced folder) sees them.");
    if (ImGui::Button(ICON_FA_FILE_IMPORT "  Import a copy of a .miga", ImVec2(-FLT_MIN, 0))) {
        if (!app.on_pick_document || !app.on_pick_document(kDocImportMiga, "*/*"))
            maiz::show_snackbar(ph.snack, "This device has no file picker");
    }
    maiz::dim_wrapped("From Downloads, a drive or a chat. A .miga sent to you can also be opened straight from "
                      "there with Void Hormiga. Joining one shared on your network is on Migos.");
}

/* ── THE ONE DOOR EVERY SYSTEM ANSWER COMES BACK THROUGH ─────────────────── */
void HormigaApp::document_arrived(int request, const std::string& status, const std::string& path,
                                  const std::string& name) {
    if (status == "cancelled") return;
    if (status != "ok") {
        toast(name.empty() ? "that did not work" : name, true);
        return;
    }
    std::error_code ec;
    const bool ours = !path.empty() && fs::path(path).parent_path() == incoming_dir(*this); // a copy made for us
    if (request == kDocExportMiga) {
        toast("saved a copy");
        return;
    }
    if (request == kDocPhoto) {
        const std::string rune = phone ? phone->photo_rune : std::string();
        const std::string field = phone ? phone->photo_field : std::string();
        const std::string managed = ingest_asset(path);
        if (ours) fs::remove(path, ec); // the asset store has its own copy now
        if (managed.empty()) {
            toast("could not read that picture", true);
            return;
        }
        if (!rune.empty() && !field.empty() && scene.find(rune)) {
            pending_cmds.push_back("set " + rune + " " + field + " " + text_arg(managed));
            toast("photo added");
        }
        return;
    }
    if (request == kDocImportMiga || request == kDocOpened) {
        if (fs::path(name.empty() ? path : name).extension() != ".miga") {
            if (ours) fs::remove(path, ec);
            toast("that is not a .miga database: " + (name.empty() ? path : name), true);
            return;
        }
        const fs::path dir = hormiga::device::get().databases;
        fs::create_directories(dir, ec);
        const fs::path dest = free_path(dir, fs::path(name.empty() ? path : name).stem().string());
        /* A COPY, as the button says: only a file the picker made for us is moved.
         * A desktop's picker or an "Open with" hands over the person's own file,
         * which a rename took out of its folder (release audit, 2026-12-18). The
         * copy is made beside the destination and renamed into place, so a copy
         * cut short is never listed as a database. */
        if (ours) fs::rename(path, dest, ec);
        if (!ours || ec) { // not ours, or across devices, where a rename fails
            ec.clear();
            const fs::path part = dest.string() + ".part";
            fs::copy_file(path, part, fs::copy_options::overwrite_existing, ec);
            if (!ec) fs::rename(part, dest, ec);
            if (ec) {
                std::error_code rm;
                fs::remove(part, rm); // ec keeps the copy's own error, for the toast below
            } else if (ours) {
                fs::remove(path, ec);
            }
        }
        if (ec) {
            toast("could not keep that database: " + ec.message(), true);
            return;
        }
        const std::string path = dest.string();
        PhoneUi::switch_database(*this, "Opening " + dest.stem().string(), [this, path] {
            open_database(path);
            hormiga::app_settings::note_recent(path);
        });
    }
}

/* The image editor's "Choose a photo" (ui/widgets.cpp), on a phone. */
void HormigaApp::phone_pick_photo(const std::string& rune, const std::string& field) {
    if (phone) {
        phone->photo_rune = rune;
        phone->photo_field = field;
    }
    if (on_pick_document && on_pick_document(kDocPhoto, "image/*")) return; // the answer comes later
    // no system picker (a desktop playing a phone): the ordinary dialog, answered now
    if (!on_pick_file) return;
    const std::string p = on_pick_file("");
    if (!p.empty()) document_arrived(kDocPhoto, "ok", p, fs::path(p).filename().string());
}
