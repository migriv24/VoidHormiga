/* app/plaza_search.cpp — see plaza_search.hpp. */
#include "app/plaza_search.hpp"

#include "rancho/authority.hpp"
#include "store/bundle.hpp"

#include "json.hpp"

#include <algorithm>

namespace fs = std::filesystem;

namespace hormiga::plazasearch {

namespace {

const char* kHost = "hormiga-search";
const char* kIndex = "index.db";

std::string label_of(const nlohmann::json& rune) {
    const auto content = rune.find("content");
    if (content != rune.end() && content->is_object())
        for (const char* k : {"display_name", "title", "name", "label"}) {
            const auto v = content->find(k);
            if (v != content->end() && v->is_string() && !v->get<std::string>().empty()) return v->get<std::string>();
        }
    return {};
}

} // namespace

fs::path index_for(const fs::path& miga, bool& built, std::string& error) {
    built = false;
    std::error_code ec;
    const fs::path root = rancho::cache_root(kHost);
    fs::create_directories(root, ec);
    fs::path c = rancho::working_copy_for(miga, root);
    rancho::CacheState s = rancho::cache_state(c);
    if (s == rancho::CacheState::Current && fs::exists(c / kIndex, ec)) return c / kIndex;
    if (s != rancho::CacheState::New) { // stale, or anything else: an index is always rebuildable
        rancho::forget(c, root);
        c = rancho::working_copy_for(miga, root);
    }
    fs::create_directories(c, ec);
    const rancho::Stamp before = rancho::stamp_of(miga);
    const auto r = store::open_bundle(miga, c / kIndex, c, fs::path()); // the store only: no pictures
    if (!r.ok) {
        error = r.error.empty() ? "could not read it" : r.error;
        rancho::forget(c, root);
        return {};
    }
    /* Changed while it was read: the index may hold half of each. Keep it for
     * this search, but do not call it current, so the next one reads again. */
    if (rancho::stamp_of(miga) == before) rancho::mark_matched(c);
    built = true;
    return c / kIndex;
}

Result search(const std::vector<std::pair<std::string, std::string>>& databases, const Options& o,
              const std::function<void(const std::string&)>& indexing) {
    Result out;
    const long long per_db = std::max(1LL, o.per_db);
    for (const auto& [name, path] : databases) {
        Searched rep{name, path, "", 0, false};
        const long long room = o.total - (long long)out.hits.size();
        if (room <= 0) {
            out.stopped = true;
            rep.status = "not searched: the limit was reached";
            out.databases.push_back(rep);
            continue;
        }
        std::error_code ec;
        const auto kind = store::bundle_kind(path);
        if (kind != store::BundleKind::V3 && kind != store::BundleKind::V4) {
            rep.status = kind == store::BundleKind::Missing ? "not searched: the file is not there"
                                                            : "not searched: not a .miga database";
            out.databases.push_back(rep);
            continue;
        }
        const rancho::CacheState was =
            rancho::cache_state(rancho::working_copy_for(path, rancho::cache_root(kHost)));
        if (was != rancho::CacheState::Current && indexing) indexing(name);
        bool built = false;
        std::string err;
        const fs::path idx = index_for(path, built, err);
        if (idx.empty()) {
            rep.status = "not searched: " + err;
            out.databases.push_back(rep);
            continue;
        }
        store::Store st(idx);
        if (!st.ok()) {
            rep.status = "not searched: " + st.error();
            out.databases.push_back(rep);
            continue;
        }
        const long long want = std::min(per_db, room);
        auto query = [&](const std::string& mantle, long long n) {
            return o.tag ? st.select(mantle, o.text, n) : st.find_names(mantle, o.text, rancho::NameMatch::Contains, n);
        };
        for (const auto& mantle : st.mantle_names()) {
            if (rep.found >= want) { // full: only whether this mantle has any more
                if (!query(mantle, 1).empty()) {
                    rep.more = true;
                    break;
                }
                continue;
            }
            const long long left = want - rep.found;
            // one more than wanted, to know whether there were more
            const std::vector<std::string> names = query(mantle, left + 1);
            const long long m = st.mantle_row(mantle);
            const std::string mkey = m >= 0 ? st.mantle_key(m) : std::string();
            for (const auto& n : names) {
                if (rep.found >= want) {
                    rep.more = true;
                    break;
                }
                Hit h{name, path, mantle, n, "", ""};
                if (m >= 0)
                    if (const auto rid = st.live_rune_id(m, n))
                        if (const auto js = st.rune_by_id(mkey, *rid)) {
                            const auto j = nlohmann::json::parse(*js, nullptr, false);
                            if (j.is_object()) {
                                if (j.contains("glyph") && j["glyph"].is_string()) h.kind = j["glyph"];
                                h.label = label_of(j);
                            }
                        }
                out.hits.push_back(std::move(h));
                ++rep.found;
            }
        }
        rep.status = built ? "indexed and searched" : "searched";
        out.databases.push_back(rep);
    }
    return out;
}

} // namespace hormiga::plazasearch
