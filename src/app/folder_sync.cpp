/* app/folder_sync.cpp — a database in a folder the apps share (2026-12-04).
 *
 * The author: "instead of 'save' we should have a button 'save to folder' where
 * then we select a folder on the phone where the file will be stored ... all
 * the apps should do this, so they can reference the same data and share
 * files." Hormiga, Calendar, Maps and Notes are separate apps on a phone, each
 * with a private folder; a .miga in a folder outside all of them is opened IN
 * PLACE by every one (okf/concepts/sections/sibling-apps.md, "One folder").
 *
 * Two halves:
 *   - move_database_to: "Save to folder". The database changes where it lives
 *     and stays itself (Save As would make a new database with a new identity:
 *     the 2026-10-18 rule). Its copy in this app's private folder goes, so the
 *     same database is never in two places drifting apart.
 *   - resume_from_file: starting, or coming back to the front. An app leaving
 *     the front writes its changes into the file (pause_into_file, on a phone),
 *     so the file holds the last app's changes; this one reads them. Which case
 *     it is: Stale = another app wrote it and nothing is unsaved here (read it
 *     again); Diverged = both changed (merge, write it back). A desktop's
 *     working copy is a Void Rancho cache whose note knows the file's stamp; a
 *     phone's is its own, so the same two facts are kept in `miga-seen.txt`
 *     (found driving two runs on one file: the phone had no note at all, and
 *     never wrote the .miga on leaving the front either). */
#include "app/app.hpp"
#include "platform/app_settings.hpp"
#include "platform/device_paths.hpp"
#include "rancho/authority.hpp"

#include <algorithm>
#include <fstream>

namespace fs = std::filesystem;

namespace {

bool inside(const fs::path& file, const fs::path& dir) {
    if (dir.empty()) return false;
    std::error_code ec;
    const fs::path rel = fs::absolute(file, ec).lexically_normal().lexically_relative(fs::absolute(dir, ec).lexically_normal());
    return !rel.empty() && *rel.begin() != "..";
}

/* Whether the database changed, not who may read it: FNV-1a, stable across
 * runs and builds (std::hash promises neither), never a secret. */
unsigned long long fingerprint(const std::string& s) {
    unsigned long long h = 1469598103934665603ULL;
    for (unsigned char c : s) h = (h ^ c) * 1099511628211ULL;
    return h;
}

struct Stamp {
    long long mtime = 0;
    unsigned long long size = 0;
    bool ok = false;
};

Stamp stamp_of(const std::string& path) {
    Stamp s;
    std::error_code ec;
    const auto t = fs::last_write_time(path, ec);
    if (ec) return s;
    s.mtime = (long long)t.time_since_epoch().count();
    s.size = (unsigned long long)fs::file_size(path, ec);
    s.ok = !ec;
    return s;
}

} // namespace

/* ── A PHONE'S OWN RECORD (no Rancho note there) ─────────────────────────────
 * `miga-seen.txt` beside the working copy: the file, its stamp, and the state
 * this app held when they matched. On disk, because Android ends a process
 * without warning: an app reopened after another changed the file must still
 * know it did. */
static fs::path seen_file(const HormigaApp& app) { return app.base_dir / "miga-seen.txt"; }

static void load_seen(HormigaApp& app) {
    if (app.miga_seen.loaded) return;
    app.miga_seen.loaded = true;
    std::ifstream in(seen_file(app));
    std::string path, mt, sz, st;
    if (std::getline(in, path) && std::getline(in, mt) && std::getline(in, sz) && std::getline(in, st)) {
        try {
            app.miga_seen.path = path;
            app.miga_seen.mtime = std::stoll(mt);
            app.miga_seen.size = std::stoull(sz);
            app.miga_seen.state = std::stoull(st);
        } catch (...) {
            app.miga_seen.path.clear();
        }
    }
}

void HormigaApp::note_miga_seen() {
    miga_seen.loaded = true;
    const Stamp s = cur_miga.empty() ? Stamp() : stamp_of(cur_miga);
    if (!s.ok) {
        miga_seen = MigaSeen{};
        miga_seen.loaded = true;
    } else {
        miga_seen.path = cur_miga;
        miga_seen.mtime = s.mtime;
        miga_seen.size = s.size;
        miga_seen.state = fingerprint(core.export_state());
    }
    // written beside and renamed over: Android may end the process mid-write
    const fs::path f = seen_file(*this), tmp = f.string() + ".writing";
    {
        std::ofstream out(tmp, std::ios::trunc);
        out << miga_seen.path << "\n" << miga_seen.mtime << "\n" << miga_seen.size << "\n" << miga_seen.state << "\n";
        out.close();
        if (!out) return;
    }
    std::error_code ec;
    fs::rename(tmp, f, ec);
}

/* Leaving the front, on a phone: the .miga gets this app's changes, so the
 * other apps read them. Not when another app wrote the file since this one
 * last read it (it would be overwritten): coming back merges first. */
void HormigaApp::pause_into_file() {
    if (!phone || !wc.cache.empty() || cur_miga.empty() || busy.running()) return;
    load_seen(*this);
    const bool matched = miga_seen.path == cur_miga;
    const Stamp now = stamp_of(cur_miga);
    if (matched && now.ok && (now.mtime != miga_seen.mtime || now.size != miga_seen.size)) {
        log.push_back({"warn", "database", "another app changed " + fs::path(cur_miga).filename().string() +
                                               ": this app's changes wait until it comes back and merges them"});
        return;
    }
    if (matched && fingerprint(core.export_state()) == miga_seen.state) return; // nothing new here
    save_database(false); // wc_matched -> note_miga_seen
}

/* TAKING TURNS ON A DESKTOP (2026-12-18). Hormiga's apps open side by side
 * on one .miga, each in a Void Rancho cache of its own. Leaving the front, an
 * app writes what changed here into the file, unless another app changed the
 * file meanwhile (coming back merges first); coming back, it reads the file
 * again, or merges. Hormiga Calendar and Pagina had their own copies of this;
 * the phone-shaped apps on a desktop (Maps, Notes, Plaza) had none, and wrote
 * the .miga only when they closed (found by the release audit). */
void HormigaApp::take_turns(bool focused, bool& was_focused) {
    if (focused == was_focused) return;
    was_focused = focused;
    if (focused) {
        resumed(); // the next frame reads or merges what another app wrote (frame_prelude)
        return;
    }
    if (pagina.st.dirty && !pagina_commit()) return; // a page being written is written first
    if (cur_miga.empty() || wc.cache.empty() || !wc.ahead || busy.running()) return;
    const rancho::CacheState st = rancho::cache_state(wc.cache);
    if (st == rancho::CacheState::Stale || st == rancho::CacheState::Diverged) return; // coming back merges first
    save_database(true);
}

std::string HormigaApp::move_database_to(const fs::path& folder) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (!fs::is_directory(folder, ec)) return "cannot reach " + folder.string();
    const std::string was = cur_miga;
    const std::string stem = was.empty() ? std::string("my-calendar") : fs::path(was).stem().string();
    fs::path dest = folder / (stem + ".miga");
    if (!was.empty() && fs::exists(dest, ec) && fs::equivalent(dest, was, ec)) { // it lives there already
        save_database(false);
        return {};
    }
    for (int i = 2; fs::exists(dest, ec); ++i) dest = folder / (stem + "-" + std::to_string(i) + ".miga");
    save_database_as(dest.string(), false, /*same_database=*/true);
    if (cur_miga != dest.string()) return "could not write " + dest.string() + " (see the log)";
    auto st = hormiga::app_settings::load();
    if (!was.empty()) {
        // the copy in this phone app's own folder goes: one database, one place
        const auto& dev = hormiga::device::get();
        if (dev.kind == hormiga::device::Kind::Phone && inside(was, dev.data)) fs::remove(was, ec);
        const std::string old_abs = fs::absolute(was, ec).lexically_normal().string();
        if (st.default_database == was || st.default_database == old_abs) st.default_database = dest.string();
        st.recent.erase(std::remove_if(st.recent.begin(), st.recent.end(),
                                       [&](const std::string& r) { return r == was || r == old_abs; }),
                        st.recent.end());
    }
    if (st.default_database.empty()) st.default_database = dest.string(); // the one it opens at start
    hormiga::app_settings::save(st);
    hormiga::app_settings::note_recent(dest.string());
    log.push_back({"info", "database", "moved to " + dest.string()});
    return {};
}

void HormigaApp::resume_from_file() {
    if (cur_miga.empty()) return;
    std::error_code ec;
    if (!fs::exists(cur_miga, ec)) return; // gone: the working copy is all there is (Orphan); nothing to read
    const std::string name = fs::path(cur_miga).filename().string();
    rancho::CacheState s = rancho::CacheState::Current;
    if (!wc.cache.empty()) {
        s = rancho::cache_state(wc.cache);
    } else if (phone) { // the phone's own record says the same two things
        load_seen(*this);
        const Stamp now = stamp_of(cur_miga);
        if (!now.ok) return;
        if (miga_seen.path != cur_miga) {
            /* Never matched here (the first start of a version that keeps the
             * record): which side is newer is unknown, so both are kept, by a
             * merge. At worst a thing deleted elsewhere comes back, once. */
            s = rancho::CacheState::Diverged;
        } else if (now.mtime == miga_seen.mtime && now.size == miga_seen.size) {
            return;
        } else {
            s = fingerprint(core.export_state()) == miga_seen.state ? rancho::CacheState::Stale
                                                                     : rancho::CacheState::Diverged;
        }
    } else {
        return;
    }
    if (s == rancho::CacheState::Stale) {
        log.push_back({"info", "database", name + " changed while this app was away: reading it again"});
        begin_open_database(cur_miga);
        return;
    }
    if (s != rancho::CacheState::Diverged) return;
    if (!whole_loaded("merging the changes another app made")) return;
    const SyncReport rep = sync_op("sync-merge", {cur_miga, "apply"}, core.export_state(), true);
    for (const auto& e : rep.lines) log.push_back(e);
    if (rep.rc != 0) {
        toast("another app changed " + name + " and the changes here could not be merged with it - see the log",
              true);
        return;
    }
    if (!rep.merged_state.empty()) {
        pending_state = rep.merged_state; // landed and written back next frame (app.cpp)
        save_after_merge = true;
    } else {
        save_database(false); // nothing new in the file after all: this app's changes go into it
    }
}
