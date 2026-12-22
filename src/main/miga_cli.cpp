/* main/miga_cli.cpp — see miga_cli.hpp. */
#include "main/miga_cli.hpp"

#include "app/app.hpp"
#include "app/paths.hpp"
#include "platform/miga.hpp"
#include "rancho/authority.hpp"
#include "rancho/json_stream.hpp"
#include "store/bundle.hpp"

#include "json.hpp"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#endif

namespace fs = std::filesystem;

namespace hormiga::migacli {

namespace {

const char* kHost = "hormiga-cli";

/* Every app that may hold the same .miga in a working copy of its own
 * (app/working_copy.hpp wc_cache_app, main/desktop.cpp). */
const char* kApps[] = {"hormiga", "hormiga-calendar", "hormiga-maps", "hormiga-notes", "hormiga-plaza", "hormiga-pagina"};

/* The same judgement Void Maiz's session makes of a claim from this machine:
 * a process that is gone holds nothing. A pid we cannot ask about is alive. */
bool alive(long long pid) {
    if (pid <= 0) return true;
#ifdef _WIN32
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
    if (!h) return GetLastError() == ERROR_ACCESS_DENIED;
    DWORD code = 0;
    const bool a = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return a;
#else
    return kill((pid_t)pid, 0) == 0 || errno == EPERM;
#endif
}

bool same_file(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    const bool eq = fs::equivalent(a, b, ec);
    return !ec && eq;
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

/* Whether a person has `miga` open in an app: a live "human" claim on a state
 * document in that app's working copy of it. Says who and since when. */
bool person_has_open(const fs::path& miga, std::string& who) {
    for (const char* app : kApps) {
        const fs::path root = rancho::cache_root(app);
        std::error_code ec;
        if (!fs::is_directory(root, ec)) continue;
        for (const auto& c : rancho::caches(root)) {
            const auto note = rancho::read_note(c);
            if (!note || !same_file(note->authority, miga)) continue;
            for (const auto& e : fs::directory_iterator(c, ec)) {
                if (e.path().extension() != ".lock") continue;
                const auto j = nlohmann::json::parse(slurp(e.path()), nullptr, false);
                if (!j.is_object() || j.value("kind", "") != "human") continue;
                if (!alive(j.value("pid", 0LL))) continue;
                who = std::string(app == std::string("hormiga") ? "Void Hormiga" : app) + ", since " +
                      j.value("opened", std::string("unknown"));
                return true;
            }
        }
    }
    return false;
}

} // namespace

bool open_by_person(const fs::path& miga, std::string& who) { return person_has_open(miga, who); }

namespace {

std::string stamp_now() {
    char s[32];
    const std::time_t t = std::time(nullptr);
    std::strftime(s, sizeof s, "%Y%m%d-%H%M%S", std::localtime(&t));
    return s;
}

/* Where the app keeps its backups and keepsakes (app/database.cpp). */
fs::path backups() { return rancho::keep_root("hormiga") / "backups"; }

/* The .miga as it is, among the backups, newest ten of its name kept: what
 * the app does before every save (app/database.cpp back_up_bundle). */
bool back_up(const fs::path& miga, std::string& err) {
    std::error_code ec;
    const fs::path dir = backups();
    fs::create_directories(dir, ec);
    const std::string stem = miga.stem().string();
    if (!fs::copy_file(miga, dir / (stem + "-" + stamp_now() + ".miga"), fs::copy_options::overwrite_existing, ec)) {
        err = "could not back it up first: " + ec.message();
        return false;
    }
    std::vector<fs::path> mine;
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (e.path().filename().string().rfind(stem + "-", 0) == 0 && e.path().extension() == ".miga")
            mine.push_back(e.path());
    std::sort(mine.begin(), mine.end());
    for (size_t i = 0; i + 10 < mine.size(); ++i) fs::remove(mine[i], ec);
    return true;
}

/* Edits no .miga will get: kept as a state document among the backups. */
fs::path keep_aside(const Run& r, const char* why) {
    std::error_code ec;
    fs::create_directories(backups(), ec);
    const fs::path to = backups() / (r.miga.stem().string() + "-" + why + "-" + stamp_now() + ".state.json");
    fs::copy_file(r.doc, to, fs::copy_options::overwrite_existing, ec);
    return ec ? fs::path() : to;
}

/* The working copy, from the .miga: its state document and its pictures. */
bool fill(Run& r, std::string& err) {
    std::error_code ec;
    fs::create_directories(r.cache, ec);
    if (!r.v4) {
        const auto o = hormiga::miga::open(r.miga, r.cache, r.cache / "assets");
        if (!o.ok || o.state.empty()) {
            err = o.error.empty() ? "it holds no database" : o.error;
            return false;
        }
        std::ofstream out(r.doc, std::ios::binary | std::ios::trunc);
        out << o.state;
        if (!out) err = "could not write " + r.doc.string();
        return (bool)out;
    }
    const fs::path st = r.cache / "opened.db";
    const auto b = hormiga::store::open_bundle(r.miga, st, r.cache, r.cache / "assets");
    if (!b.ok) {
        err = b.error;
        return false;
    }
    bool ok = false;
    {
        rancho::Store s(st);
        std::ofstream out(r.doc, std::ios::binary | std::ios::trunc);
        ok = s.ok() && s.write_state(out) && (bool)out;
        if (!ok) err = "could not read the database out of " + r.miga.filename().string();
    }
    for (const char* sfx : {"", "-wal", "-shm"}) fs::remove(st.string() + sfx, ec);
    return ok;
}

void remember_doc(Run& r) {
    std::error_code ec;
    r.doc_size = (long long)fs::file_size(r.doc, ec);
    r.doc_time = fs::last_write_time(r.doc, ec);
    r.log_size = (long long)fs::file_size(r.doc.string() + ".log", ec);
    if (ec) r.log_size = 0;
}

/* WHETHER THE RUN CHANGED THE DATABASE: a command it logged. Every change is a
 * logged, replayable dispatcher command (the project's rule), and a read is
 * not logged. The document's bytes are no test: every session rewrites it
 * (`config.actor`, an empty `scripts` and `_baseline`), so a plain `ls`
 * repacked the .miga and backed it up (found on a database packed elsewhere,
 * 2026-12-21). */
bool logged_a_change(const Run& r) {
    std::ifstream in(r.doc.string() + ".log", std::ios::binary);
    if (!in) return false;
    in.seekg(r.log_size);
    for (std::string line; std::getline(in, line);)
        if (line.find("] INFO ") != std::string::npos && line.find(" session (") == std::string::npos) return true;
    return false;
}

} // namespace

bool is_database_file(const fs::path& p) {
    const auto k = hormiga::store::bundle_kind(p);
    if (k == hormiga::store::BundleKind::V4) return true;
    if (k != hormiga::store::BundleKind::V3) return false;
    /* bundle_kind calls any JSON v3; a .miga is the envelope, "magic":"MIGA"
     * near the top (a plain state document is not one, found by running it). */
    std::ifstream in(p, std::ios::binary);
    char head[512] = {};
    in.read(head, sizeof head - 1);
    const std::string s(head, (size_t)in.gcount());
    const size_t m = s.find("\"magic\"");
    return m != std::string::npos && s.find("\"MIGA\"", m) != std::string::npos;
}

bool open(const fs::path& given, bool no_save, Run& r) {
    std::error_code ec;
    r.miga = fs::absolute(given, ec).lexically_normal();
    r.v4 = hormiga::store::bundle_kind(r.miga) == hormiga::store::BundleKind::V4;
    r.read_only = no_save;
    const std::string name = r.miga.filename().string();

    std::string who;
    if (person_has_open(r.miga, who) && !no_save) {
        std::cerr << name << " is open in " << who << ".\n"
                  << "A person is working on it; an agent does not save over a database a person has open.\n"
                  << "Ask them to close it there, or add --no-save to read it without writing.\n";
        return false;
    }

    const fs::path root = rancho::cache_root(kHost);
    fs::create_directories(root, ec);
    r.cache = rancho::working_copy_for(r.miga, root);
    r.doc = r.cache / (r.miga.stem().string() + ".state.json");
    const rancho::CacheState s = rancho::cache_state(r.cache);

    if (s == rancho::CacheState::Diverged) { // our unsaved edits, and the file saved elsewhere since
        const fs::path kept = keep_aside(r, "agent-edits");
        std::cerr << "note: edits an earlier run could not save into " << name << " were overtaken by a newer save of it;\n"
                  << "      they are kept in " << (kept.empty() ? std::string("(could not keep them)") : kept.string())
                  << ", and this run starts from the file as it is now.\n";
    }
    if (s == rancho::CacheState::Ahead && fs::exists(r.doc, ec)) {
        std::cerr << "note: edits an earlier run could not save into " << name
                  << " are here; this run saves them with its own.\n";
    } else if (s != rancho::CacheState::Current || !fs::exists(r.doc, ec)) {
        if (s != rancho::CacheState::New) {
            rancho::forget(r.cache, root);
            r.cache = rancho::working_copy_for(r.miga, root);
            r.doc = r.cache / (r.miga.stem().string() + ".state.json");
        }
        const rancho::Stamp before = rancho::stamp_of(r.miga);
        std::string err;
        if (!fill(r, err)) {
            std::cerr << "could not open " << name << ": " << err << "\n";
            rancho::forget(r.cache, root);
            return false;
        }
        if (rancho::stamp_of(r.miga) != before) {
            std::cerr << name << " changed while it was being read; run it again.\n";
            rancho::forget(r.cache, root);
            return false;
        }
        rancho::mark_matched(r.cache);
    }
    remember_doc(r);
    std::cerr << "note: working on " << name << " through the command line's own working copy;\n"
              << (no_save ? "      --no-save: nothing is written into it.\n"
                          : "      a change is saved back into it when the run ends (a backup of it first).\n");
    return true;
}

bool redirect(std::vector<char*>& args, std::string& given_state, Run& r) {
    std::error_code ec;
    if (!given_state.empty() && fs::path(given_state).extension() == ".miga" && !fs::exists(given_state, ec)) {
        // the session would start an empty JSON document under a .miga's name
        std::cerr << "no database at " << given_state << ". To make a new one, name a "
                  << "<name>.state.json and pack it with `effect pack-database`.\n";
        return false;
    }
    if (given_state.empty() || !is_database_file(given_state)) return true;
    bool no_save = false;
    for (const char* a : args) no_save |= a && std::string(a) == "--no-save";
    if (!open(given_state, no_save, r)) return false;
    static std::string doc;
    doc = r.doc.string();
    for (size_t i = 1; i + 1 < args.size(); ++i)
        if (std::string(args[i]) == "--state") args[i + 1] = doc.data();
    given_state = doc;
    return true;
}

int finish(const Run& r, int rc, const std::function<void(HormigaApp&)>& wire) {
    if (r.cache.empty() || r.read_only) return rc;
    std::error_code ec;
    const bool rewritten =
        (long long)fs::file_size(r.doc, ec) != r.doc_size || fs::last_write_time(r.doc, ec) != r.doc_time;
    if (!rewritten || !logged_a_change(r)) return rc; // nothing changed: the .miga is left exactly as it was
    rancho::mark_ahead(r.cache); // from here a crash leaves the edits waiting, not lost
    const std::string name = r.miga.filename().string();
    if (rc != 0) {
        std::cerr << "  [info] " << name << ": the run failed, so its changes were not saved into it; they wait "
                  << "in the working copy for the next run.\n";
        return rc;
    }
    std::string who;
    if (person_has_open(r.miga, who)) {
        std::cerr << "  [info] " << name << " was opened in " << who << " during this run: the changes wait in "
                  << "the working copy and are saved into it the next time it is free.\n";
        return rc;
    }
    if (rancho::cache_state(r.cache) == rancho::CacheState::Diverged) {
        const fs::path kept = keep_aside(r, "agent-edits");
        rancho::forget(r.cache, rancho::cache_root(kHost));
        std::cerr << "  [error] " << name << " was saved by someone else during this run; nothing was written into it.\n"
                  << "  This run's database is kept in " << kept.string() << ".\n";
        return 1;
    }
    std::string err;
    if (!back_up(r.miga, err)) {
        std::cerr << "  [error] " << name << ": " << err << "; nothing was written into it.\n";
        return 1;
    }
    const std::string state = slurp(r.doc);
    HormigaApp refs;
    wire(refs);
    refs.base_dir = r.cache;
    const auto files = refs.referenced_files(state);
    maiz::Core probe(state);
    const fs::path assets = hormiga::resolve_data_dir(probe, r.cache, "assets");
    bool ok = false;
    if (!r.v4) {
        const auto p = hormiga::miga::pack(state, r.cache, r.miga, r.miga.stem().string(), assets, files);
        ok = p.ok;
        err = p.error;
    } else {
        const fs::path st = r.cache / "packing.db";
        for (const char* sfx : {"", "-wal", "-shm"}) fs::remove(st.string() + sfx, ec);
        {
            rancho::Store s(st);
            rancho::JsonStream js(r.doc.string());
            const auto imp = s.ok() ? s.import(js) : rancho::ImportStats{};
            std::vector<std::string> extra;
            for (const auto& [rel, abs] : files) extra.push_back(rel);
            const auto b = imp.ok ? hormiga::store::pack_v4(s, r.cache, assets, extra, r.miga, r.miga.stem().string())
                                  : hormiga::store::BundleResult{};
            ok = b.ok;
            err = !s.ok() ? s.error() : !imp.ok ? imp.error : b.error;
        }
        for (const char* sfx : {"", "-wal", "-shm"}) fs::remove(st.string() + sfx, ec);
    }
    if (!ok) {
        std::cerr << "  [error] could not save into " << name << ": " << err
                  << ". It is as it was; the changes wait in the working copy.\n";
        return 1;
    }
    rancho::mark_matched(r.cache);
    std::cerr << "  [info] saved into " << name << " (the file before is among the backups in "
              << backups().string() << ")\n";
    return rc;
}

} // namespace hormiga::migacli
