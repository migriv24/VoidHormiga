/* main/miga_read.cpp — see miga_read.hpp. */
#include "main/miga_read.hpp"

#include "app/plaza_search.hpp" // index_for: the per-user index of one .miga
#include "domain/sensitive.hpp"
#include "main/guide_text.hpp"
#include "main/miga_cli.hpp"    // open_by_person, is_database_file
#include "platform/app_settings.hpp"
#include "platform/device_paths.hpp"
#include "rancho/authority.hpp"
#include "store/bundle.hpp"

#include "json.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace hormiga {
namespace {

namespace fs = std::filesystem;
using json = nlohmann::json;
namespace sv = hormiga::sensitive;

const char* kHelp =
    "miga: read a person's database a piece at a time (okf/concepts/foundation/agents-and-databases.md)\n"
    "  miga info <db> [--json]                 what it holds: size, format, who has it open, its sections\n"
    "  miga list <db> [--mantle M] [--kind K] [--tag EXPR] [--name TEXT]   (M: the data, unless named)\n"
    "                 [--offset N] [--limit N] [--count] [--json]     one page of cards (25 by default)\n"
    "  miga show <db> <card> [--mantle M] [--fields a,b] [--reveal personal,internal|all] [--full] [--json]\n"
    "  miga forget <db>|--all                  remove the index this machine keeps to read it\n"
    "<db> is a path to a .miga, or a name `plaza databases` lists.\n"
    "Everything here only reads. To change a database: voidhormiga-cli --state <db> <command>.\n"
    "Personal fields (email, phone, address...) and private writing (notes, a page's text) are hidden\n"
    "unless --reveal names them; keys and passwords are never shown. Read what the task needs, not more.\n";

int fail(const std::string& why, bool as_json) {
    if (as_json) std::cout << json{{"ok", false}, {"error", why}}.dump() << '\n';
    else std::cerr << "  [error] " << why << '\n';
    return 1;
}

struct Args {
    std::vector<std::string> pos;
    std::map<std::string, std::string> opt;
    std::set<std::string> flags;
    std::string bad;
};

Args parse(int argc, char** argv, int from) {
    static const std::set<std::string> kFlags = {"--json", "--count", "--full", "--all"};
    Args a;
    for (int i = from; i < argc; ++i) {
        const std::string t = argv[i];
        if (kFlags.count(t)) a.flags.insert(t.substr(2));
        else if (t.rfind("--", 0) == 0) {
            if (i + 1 < argc) a.opt[t.substr(2)] = argv[++i];
            else a.bad = t + " needs a value";
        } else a.pos.push_back(t);
    }
    return a;
}

/* A path, or the name of a database this device knows. */
fs::path find_db(const std::string& said, std::string& why) {
    std::error_code ec;
    if (fs::exists(said, ec)) return fs::path(said);
    for (const auto& k : hormiga::app_settings::known_databases({hormiga::device::get().databases.string()}))
        if (fs::path(k.path).filename().string() == said || fs::path(k.path).stem().string() == said)
            return fs::path(k.path);
    why = "no database " + said + " (a path to a .miga, or a name `plaza databases` lists)";
    return {};
}

std::string human_bytes(long long b) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(1);
    if (b >= 1LL << 30) o << (double)b / (1LL << 30) << " GB";
    else if (b >= 1LL << 20) o << (double)b / (1LL << 20) << " MB";
    else if (b >= 1LL << 10) o << (double)b / (1LL << 10) << " KB";
    else o << b << " bytes";
    return o.str();
}

std::string label_of(const json& rune) {
    const auto c = rune.find("content");
    if (c != rune.end() && c->is_object())
        for (const char* k : {"display_name", "title", "title_en", "name", "label", "heading_en"}) {
            const auto v = c->find(k);
            if (v != c->end() && v->is_string() && !v->get<std::string>().empty()) return v->get<std::string>();
        }
    return {};
}

/* The organization's data mantle (`kDataMantle`, app/app_internal.hpp, which
 * this reader does not include): where a person's cards are. A database
 * without one: its largest mantle. */
std::string data_mantle(rancho::Store& st) {
    const auto names = st.mantle_names();
    if (std::find(names.begin(), names.end(), "demo-org") != names.end()) return "demo-org";
    std::string best;
    long long most = -1;
    for (const auto& m : st.estimates())
        if (m.runes > most) {
            most = m.runes;
            best = m.name;
        }
    return best;
}

/* One rune's JSON, by mantle and name; null when it is not there. */
json rune_json(rancho::Store& st, const std::string& mantle, const std::string& name) {
    const long long m = st.mantle_row(mantle);
    if (m < 0) return nullptr;
    const auto rid = st.live_rune_id(m, name);
    if (!rid) return nullptr;
    const auto js = st.rune_by_id(st.mantle_key(m), *rid);
    if (!js) return nullptr;
    json j = json::parse(*js, nullptr, false);
    return j.is_object() ? j : json(nullptr);
}

/* The index, opened. Says on stderr when it reads the .miga first. */
bool open_index(const fs::path& db, fs::path& idx, std::string& why, bool& built) {
    const rancho::CacheState was = rancho::cache_state(rancho::working_copy_for(db, rancho::cache_root("hormiga-search")));
    if (was != rancho::CacheState::Current)
        std::cerr << "  reading " << db.filename().string() << " once, into an index on this machine...\n";
    idx = hormiga::plazasearch::index_for(db, built, why);
    return !idx.empty();
}

int info(const fs::path& db, bool as_json) {
    std::error_code ec;
    const auto kind = store::bundle_kind(db);
    if (!migacli::is_database_file(db))
        return fail(db.string() + (kind == store::BundleKind::V3 ? " is a JSON file, not a .miga envelope"
                                                                 : " is not a .miga database Hormiga can read"),
                    as_json);
    const long long size = (long long)fs::file_size(db, ec);
    const auto mtime = fs::last_write_time(db, ec);
    const auto sys = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        mtime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
    const std::time_t t = std::chrono::system_clock::to_time_t(sys);
    char when[32] = {};
    std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", std::localtime(&t));
    std::string who;
    const bool held = migacli::open_by_person(db, who);
    const fs::path cli = rancho::working_copy_for(db, rancho::cache_root("hormiga-cli"));
    const bool waiting = rancho::cache_state(cli) == rancho::CacheState::Ahead;

    fs::path idx;
    std::string why;
    bool built = false;
    if (!open_index(db, idx, why, built)) return fail("could not read it: " + why, as_json);
    rancho::Store st(idx);
    if (!st.ok()) return fail(st.error(), as_json);
    std::vector<rancho::MantleInfo> ms = st.estimates();
    json sections = json::array();
    for (const auto& m : ms) {
        json kinds = json::object();
        std::vector<std::pair<long long, std::string>> by;
        for (const auto& [g, n] : st.glyph_counts(m.name)) by.emplace_back(n, g.empty() ? "(none)" : g);
        std::sort(by.rbegin(), by.rend());
        for (const auto& [n, g] : by) kinds[g] = n;
        sections.push_back({{"mantle", m.name}, {"cards", m.runes}, {"links", m.edges}, {"bytes", m.bytes}, {"kinds", kinds}});
    }
    const json out{{"ok", true},
                   {"database", db.filename().string()},
                   {"path", db.string()},
                   {"bytes", size},
                   {"format", kind == store::BundleKind::V4 ? "v4 (a SQLite store)" : "v3 (one JSON envelope)"},
                   {"modified", when},
                   {"open_by_a_person", held ? who : std::string()},
                   {"agent_edits_waiting", waiting},
                   {"sections", sections}};
    if (as_json) {
        std::cout << out.dump(2) << '\n';
        return 0;
    }
    std::cout << db.filename().string() << "  " << human_bytes(size) << ", " << out["format"].get<std::string>()
              << ", saved " << when << "\n"
              << "  " << db.string() << "\n";
    if (held) std::cout << "  OPEN in " << who << ": an agent may read it, not change it, until it is closed\n";
    if (waiting) std::cout << "  an agent's edits are waiting to be saved into it (the next --state run saves them)\n";
    std::cout << "sections:\n";
    for (const auto& s : sections) {
        std::cout << "  " << std::left << std::setw(14) << s["mantle"].get<std::string>() << std::right << std::setw(9)
                  << s["cards"].get<long long>() << " card(s)  " << human_bytes(s["bytes"].get<long long>()) << "\n";
        int shown = 0;
        std::string line;
        for (auto it = s["kinds"].begin(); it != s["kinds"].end() && shown < 8; ++it, ++shown)
            line += (line.empty() ? "" : ", ") + std::to_string(it.value().get<long long>()) + " " + it.key();
        if (s["kinds"].size() > 8) line += ", ...";
        if (!line.empty()) std::cout << "      " << line << "\n";
    }
    std::cout << "next: miga list " << db.filename().string() << " --kind <kind> --limit 20   (one page at a time)\n";
    return 0;
}

int list(const fs::path& db, const Args& a) {
    const bool as_json = a.flags.count("json");
    auto opt = [&](const char* k) { return a.opt.count(k) ? a.opt.at(k) : std::string(); };
    long long limit = 25, offset = 0;
    try {
        if (!opt("limit").empty()) limit = std::stoll(opt("limit"));
        if (!opt("offset").empty()) offset = std::stoll(opt("offset"));
    } catch (...) {
        return fail("--limit and --offset take numbers", as_json);
    }
    limit = std::clamp(limit, 1LL, 500LL);
    offset = std::max(0LL, offset);
    fs::path idx;
    std::string why;
    bool built = false;
    if (!open_index(db, idx, why, built)) return fail("could not read it: " + why, as_json);
    rancho::Store st(idx);
    if (!st.ok()) return fail(st.error(), as_json);
    const std::string mantle = opt("mantle").empty() ? data_mantle(st) : opt("mantle");
    if (st.mantle_row(mantle) < 0) return fail("no section " + mantle + " (miga info lists them)", as_json);
    std::string expr;
    if (!opt("kind").empty()) expr = "glyph:" + opt("kind");
    if (!opt("tag").empty()) expr = expr.empty() ? opt("tag") : expr + " & (" + opt("tag") + ")";
    if (a.flags.count("count")) {
        const long long n = expr.empty() ? st.rune_count(mantle) : st.count(mantle, expr);
        if (as_json) std::cout << json{{"ok", true}, {"mantle", mantle}, {"count", n}}.dump() << '\n';
        else std::cout << n << '\n';
        return 0;
    }
    std::vector<std::string> names;
    if (!opt("name").empty()) names = st.find_names(mantle, opt("name"), rancho::NameMatch::Contains, limit + 1, offset);
    else if (!expr.empty()) names = st.select(mantle, expr, limit + 1, offset);
    else names = st.page(mantle, offset, ~0ULL >> 2, limit + 1).names;
    const bool more = (long long)names.size() > limit;
    if (more) names.resize((std::size_t)limit);
    json cards = json::array();
    for (const auto& n : names) {
        const json j = rune_json(st, mantle, n);
        if (j.is_null()) continue;
        const std::string glyph = j.value("glyph", "");
        if (!opt("name").empty() && !opt("kind").empty() && glyph != opt("kind")) continue;
        json tags = json::array();
        if (j.contains("tags") && j["tags"].is_array())
            for (const auto& t : j["tags"])
                if (t.is_string() && tags.size() < 12) tags.push_back(t);
        cards.push_back({{"name", n}, {"kind", glyph}, {"label", label_of(j)}, {"tags", tags}});
    }
    if (as_json) {
        json out{{"ok", true}, {"mantle", mantle}, {"offset", offset}, {"cards", cards}};
        if (more) out["next_offset"] = offset + limit;
        std::cout << out.dump(2) << '\n';
        return 0;
    }
    if (cards.empty()) std::cout << "  nothing here" << (offset ? " (past the end)" : "") << "\n";
    for (const auto& c : cards) {
        std::cout << "  " << c["name"].get<std::string>() << "  (" << c["kind"].get<std::string>() << ")";
        if (!c["label"].get<std::string>().empty() && c["label"] != c["name"])
            std::cout << "  " << c["label"].get<std::string>();
        std::cout << "\n";
    }
    if (more)
        std::cout << "  more: the same with --offset " << offset + limit << "  (or --count for how many)\n";
    return 0;
}

int show(const fs::path& db, const Args& a) {
    const bool as_json = a.flags.count("json"), full = a.flags.count("full");
    if (a.pos.size() < 3) return fail("usage: miga show <db> <card> [--mantle M] [--fields a,b] [--reveal ...]", as_json);
    const std::string name = a.pos[2];
    std::set<std::string> reveal, only;
    auto split = [](const std::string& s, std::set<std::string>& into) {
        std::string cur;
        for (char c : s + ",")
            if (c == ',') {
                if (!cur.empty()) into.insert(cur);
                cur.clear();
            } else if (c != ' ') cur += c;
    };
    if (a.opt.count("reveal")) split(a.opt.at("reveal"), reveal);
    if (a.opt.count("fields")) split(a.opt.at("fields"), only);
    const bool all = reveal.count("all");
    fs::path idx;
    std::string why;
    bool built = false;
    if (!open_index(db, idx, why, built)) return fail("could not read it: " + why, as_json);
    rancho::Store st(idx);
    if (!st.ok()) return fail(st.error(), as_json);
    std::vector<std::string> where;
    if (a.opt.count("mantle")) where.push_back(a.opt.at("mantle"));
    else {
        const std::string home = data_mantle(st);
        where.push_back(home);
        for (const auto& m : st.mantle_names())
            if (m != home) where.push_back(m);
    }
    json j;
    std::string mantle;
    for (const auto& m : where) {
        j = rune_json(st, m, name);
        if (!j.is_null()) {
            mantle = m;
            break;
        }
    }
    if (j.is_null()) return fail("no card " + name + " (miga list, or plaza search)", as_json);
    const std::string glyph = j.value("glyph", "");
    json fields = json::object();
    std::map<std::string, int> hidden;
    if (j.contains("content") && j["content"].is_object())
        for (auto it = j["content"].begin(); it != j["content"].end(); ++it) {
            if (!only.empty() && !only.count(it.key())) continue;
            std::string v = it.value().is_string() ? it.value().get<std::string>() : it.value().dump();
            if (v.empty() || v == "null") continue;
            const sv::Class c = sv::of(glyph, it.key());
            if (c == sv::Class::Secret || (c != sv::Class::Plain && !all && !reveal.count(sv::name(c)))) {
                fields[it.key()] = sv::withheld(c, v.size());
                ++hidden[sv::name(c)];
                continue;
            }
            if (!full && v.size() > 400) v = v.substr(0, 400) + "... (" + std::to_string(v.size() - 400) + " more bytes; --full)";
            fields[it.key()] = v;
        }
    json tags = j.contains("tags") ? j["tags"] : json::array();
    if (as_json) {
        std::cout << json{{"ok", true}, {"mantle", mantle}, {"name", name}, {"kind", glyph}, {"tags", tags},
                          {"fields", fields}, {"hidden", hidden}}
                         .dump(2)
                  << '\n';
        return 0;
    }
    std::cout << name << "  (" << glyph << ", in " << mantle << ")\n";
    if (!tags.empty()) {
        std::string line;
        for (const auto& t : tags)
            if (t.is_string()) line += (line.empty() ? "" : " ") + t.get<std::string>();
        std::cout << "  tags: " << line << "\n";
    }
    for (auto it = fields.begin(); it != fields.end(); ++it)
        std::cout << "  " << it.key() << ": " << it.value().get<std::string>() << "\n";
    for (const auto& [c, n] : hidden)
        std::cout << "  (" << n << " " << c << " field(s) hidden" << (c == "secret" ? ")" : "; --reveal " + c + " if the task needs them)")
                  << "\n";
    return 0;
}

int forget(const Args& a) {
    const fs::path root = rancho::cache_root("hormiga-search");
    int n = 0;
    if (a.flags.count("all")) {
        for (const auto& c : rancho::caches(root)) {
            rancho::forget(c, root);
            ++n;
        }
    } else {
        std::string why;
        const fs::path db = a.pos.size() > 1 ? find_db(a.pos[1], why) : fs::path();
        if (db.empty()) return fail(why.empty() ? "usage: miga forget <db>|--all" : why, false);
        const fs::path c = rancho::working_copy_for(db, root);
        std::error_code ec;
        if (fs::exists(c, ec)) {
            rancho::forget(c, root);
            ++n;
        }
    }
    std::cout << "removed " << n << " index(es) from " << root.string()
              << " (the .miga files are untouched; the next read builds one again)\n";
    return 0;
}

/* The first word that is not an option. */
int first_word(int argc, char** argv) {
    int i = 1;
    while (i < argc && std::string_view(argv[i]).rfind("--", 0) == 0) {
        const std::string_view o = argv[i];
        i += (o == "--state" || o == "--actor") ? 2 : 1;
    }
    return i;
}

} // namespace

int miga_read_main(int argc, char** argv) {
    const int at = first_word(argc, argv);
    if (at >= argc) return -1;
    const std::string_view word = argv[at];
    if (word == "guide") {
        const std::string topic = at + 1 < argc ? argv[at + 1] : "";
        const char* text = guide_text(topic);
        if (!text) {
            std::cerr << "no guide topic " << topic << "; the topics: " << guide_topics() << "\n";
            return 2;
        }
        std::cout << text;
        return 0;
    }
    if (word != "miga") return -1;
    const Args a = parse(argc, argv, at + 1);
    const bool as_json = a.flags.count("json");
    if (!a.bad.empty()) return fail(a.bad, as_json);
    const std::string verb = a.pos.empty() ? "help" : a.pos[0];
    if (verb == "help") {
        std::cout << kHelp;
        return 0;
    }
    if (verb == "forget") return forget(a);
    if (a.pos.size() < 2) return fail("which database? (" + verb + " <db>)", as_json);
    std::string why;
    const fs::path db = find_db(a.pos[1], why);
    if (db.empty()) return fail(why, as_json);
    if (verb == "info") return info(db, as_json);
    if (verb == "list") return list(db, a);
    if (verb == "show") return show(db, a);
    std::cerr << kHelp;
    return 2;
}

} // namespace hormiga
