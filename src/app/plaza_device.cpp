/* app/plaza_device.cpp — see plaza_device.hpp. */
#include "app/plaza_device.hpp"

#include "platform/app_settings.hpp"
#include "platform/device_paths.hpp"
#include "platform/profile.hpp"
#include "sync/peer.hpp"  // kem_fingerprint_of: the pin

#include <ctime>
#include <fstream>
#include <sstream>

namespace hormiga::plaza {

namespace fs = std::filesystem;

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string first_line(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    if (const auto nl = s.find('\n'); nl != std::string::npos) s.resize(nl);
    return s;
}

fs::path from_u8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

fs::path ring(const std::string& id) { return hormiga::profile::dir() / "databases" / id; }

/* A sync id is what database_id() makes ("db-" and hex); anything with a
 * separator could name a file outside the keyrings. */
bool plain_id(const std::string& id) {
    return !id.empty() && id != "." && id != ".." && id.find_first_of("/\\:") == std::string::npos;
}

}  // namespace

fs::path book_file() { return hormiga::profile::dir() / "plaza.json"; }

maiz::Core open_book() {
    const std::string doc = slurp(book_file());
    maiz::Core c = doc.empty() ? maiz::Core() : maiz::Core(doc);
    register_plaza_glyphs(c);
    return c;
}

Book load_book() {
    std::error_code ec;
    if (!fs::exists(book_file(), ec)) return {};
    maiz::Core c = open_book();
    return book_of(c);
}

Right held(const std::string& database_id) {
    /* No id: a database of this device's own, never shared or joined, which it
     * holds whole. An id no right can be filed under (a path character in it)
     * came from somewhere else, and hold() refused it: held at view, never
     * raised to share by the refusal (release review, 2026-12-18). */
    if (database_id.empty()) return Right::share;
    if (!plain_id(database_id)) return Right::view;
    const fs::path f = ring(database_id) / "right";
    std::error_code ec;
    const bool exists = fs::exists(f, ec);
    return parse_held(exists ? slurp(f) : std::string(), exists);
}

bool hold(const std::string& database_id, Right r, std::string& error) {
    if (!plain_id(database_id) || r == Right::none) {
        error = "nothing to hold";
        return false;
    }
    std::error_code ec;
    fs::create_directories(ring(database_id), ec);
    const fs::path f = ring(database_id) / "right", tmp = ring(database_id) / "right.writing";
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        o << right_name(r) << "\n";
        o.close(); // a write that fails on its last flush is seen here, not after the rename
        if (!o) {
            error = "cannot write " + tmp.string();
            return false;
        }
    }
    /* Renamed OVER the old one, never removed first: no file means share, so a
     * crash between a remove and the rename would have raised a view-only
     * device to share (release audit, 2026-12-18). */
    fs::rename(tmp, f, ec);
    if (ec) {
        error = "cannot write " + f.string() + " (" + ec.message() + ")";
        return false;
    }
#ifndef _WIN32  // owner-only; on Windows the profile's AppData ACL already is
    fs::permissions(f, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, ec);
#endif
    return true;
}

std::string id_of_miga(const std::string& miga) {
    std::error_code ec;
    if (miga.empty()) return {};
    const fs::path want = fs::weakly_canonical(from_u8(miga), ec);
    for (const auto& e : fs::directory_iterator(hormiga::profile::dir() / "databases", ec)) {
        if (!e.is_directory(ec)) continue;
        const std::string home = first_line(slurp(e.path() / "home.txt"));
        if (home.empty()) continue;
        std::error_code hec;
        if (fs::weakly_canonical(from_u8(home), hec) == want && !hec) return e.path().filename().string();
    }
    return {};
}

std::string refuse_sending(const std::string& miga) {
    const std::u8string n = from_u8(miga).filename().u8string();
    return send_refusal(held(id_of_miga(miga)), std::string(n.begin(), n.end()));
}

bool change_book(maiz::Core& book, const Commands& cmds, std::string& error) {
    if (!apply(book, cmds, error)) return false;
    if (cmds.cmds.empty()) return true;
    std::error_code ec;
    const fs::path f = book_file(), tmp = f.string() + ".writing";
    fs::create_directories(f.parent_path(), ec);
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        o << book.export_state();
        o.close(); // seen before the rename puts a short book over the good one
        if (!o) {
            error = "cannot write " + tmp.string();
            return false;
        }
    }
    fs::rename(tmp, f, ec);
    if (ec) {
        error = "cannot write " + f.string() + " (" + ec.message() + ")";
        return false;
    }
#ifndef _WIN32  // owner-only; on Windows the profile's AppData ACL already is
    fs::permissions(f, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, ec);
#endif
    return true;
}

std::vector<std::string> passable_databases() {
    std::vector<std::string> out;
    for (const auto& k : hormiga::app_settings::known_databases({hormiga::device::get().databases.string()}))
        if (held(id_of_miga(k.path)) == Right::share) {
            const std::u8string n = from_u8(k.path).filename().u8string();
            out.emplace_back(n.begin(), n.end());
        }
    return out;
}

std::string iso_today() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm);
    return buf;
}

std::string my_pin() {
    std::string err;
    const auto p = hormiga::profile::load_or_create(&err);
    return p.kem_public.empty() ? std::string() : hormiga::sync::kem_fingerprint_of(p.kem_public);
}

}  // namespace hormiga::plaza
