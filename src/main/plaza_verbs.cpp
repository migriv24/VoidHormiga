/* main/plaza_verbs.cpp — see plaza_verbs.hpp, and okf/concepts/sections/plaza.md.
 *
 *   plaza me [--json]                         the card I show, and my pin (as words)
 *   plaza pin [--hex] [--json]                my pin, as twelve words (or the 32 hex)
 *   plaza look [--json]                       how I am drawn: head, shirt, pattern, its colour
 *   plaza look set [head=N] [shirt=N] [pattern=NAME|N] [pattern-color=N]   the maker, typed
 *   plaza look reset                          grown from my pin again
 *   plaza device phone|tablet|laptop|desktop|auto   what this device is, on the plaza
 *   plaza tag new <label> --local             a tag only I see: never sent, no token
 *   plaza book [--json]                       everything in the book
 *   plaza tag new <label> [--color #rrggbb]   a tag I can give
 *   plaza tag retire <label>                  every token of it stops verifying
 *   plaza give <label> <pin> [--name <note>] [--dry-run]   give it, saying first what it opens
 *                                             (a pin: its twelve words, or the 32 hex)
 *   plaza take-back <label> <pin>
 *   plaza grant <label> <db,...|*> --right online-view|view|edit|share [--except db,...] [--and-new]
 *                                             `*` is the databases here now; --and-new keeps it open to later ones (Q190)
 *   plaza ungrant <label> --right online-view|view|edit|share
 *   plaza access <pin> [--json]               what the book opens to that person here
 *   plaza who <db> [--json]                   everyone the book opens a database to
 *   plaza databases [--json]                  each database here: does it reach a station?
 *
 * Every change is a dispatcher command on the book (a Void Core document at
 * <profile>/plaza.json), written atomically. Nothing here touches a network:
 * delivering a gift's token and acting on a grant are the plaza's transport,
 * which is not built (plaza.md §8). */
#include "main/plaza_verbs.hpp"

#include "app/plaza_device.hpp"  // the book file, and what this device holds
#include "app/plaza_search.hpp"  // `plaza search`: a card in every database here
#include "domain/plaza.hpp"
#include "platform/device_paths.hpp"
#include "platform/profile.hpp"
#include "platform/app_settings.hpp"
#include "sync/peer.hpp"
#include "sync/plaza_token.hpp"
#include "sync/sign.hpp"
#include "sync/pin_words.hpp"
#include "domain/look.hpp"
#include "render/avatar.hpp"  // person_seed

#include "json.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hormiga {
namespace {

namespace fs = std::filesystem;
namespace pz = hormiga::plaza;
using json = nlohmann::json;

using pz::book_file;
using pz::open_book;

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string today() { return pz::iso_today(); }

/* The databases on this device that it may pass on, by file name: what `*`
 * means here. One held with view or edit is left out (plaza_device.hpp). */
std::vector<std::string> on_device() { return pz::passable_databases(); }

/* ── the databases on this device, as the transfer page sees them ─────────
 * Each database shared from or joined to this device has a keyring in the
 * profile (`databases/<id>/`): `home.txt` says where its bundle is,
 * `lan-room.key` that it has a room, `members` who is in it, `stations.txt`
 * which stations it dials (app/lan_sync.cpp). Read here, written nowhere. */
struct DeviceDatabase {
    std::string name, path, id;
    bool shared = false;
    int members = 0, stations = 0;
    pz::Right held = pz::Right::share;  // what this device was given (plaza_device.hpp)
};

std::string trim_line(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
    while (!s.empty() && s.front() == ' ') s.erase(s.begin());
    return s;
}

std::vector<DeviceDatabase> device_databases() {
    std::map<std::string, fs::path> ring_of;  // a bundle's normalized path -> its keyring
    std::error_code ec;
    const fs::path rings = hormiga::profile::dir() / "databases";
    if (fs::is_directory(rings, ec))
        for (const auto& e : fs::directory_iterator(rings, ec)) {
            if (!e.is_directory(ec)) continue;
            const std::string home = trim_line(slurp(e.path() / "home.txt"));
            if (!home.empty()) ring_of[fs::absolute(fs::path(home), ec).lexically_normal().string()] = e.path();
        }
    std::vector<DeviceDatabase> out;
    for (const auto& k : hormiga::app_settings::known_databases({hormiga::device::get().databases.string()})) {
        DeviceDatabase d;
        d.path = k.path;
        d.name = fs::path(k.path).filename().string();
        auto it = ring_of.find(fs::absolute(fs::path(k.path), ec).lexically_normal().string());
        if (it != ring_of.end()) {
            const fs::path ring = it->second;
            d.id = ring.filename().string();
            d.held = pz::held(d.id);
            d.shared = fs::exists(ring / "lan-room.key", ec);
            std::istringstream st(slurp(ring / "stations.txt"));
            for (std::string line; std::getline(st, line);) {
                line = trim_line(line);
                if (!line.empty() && line[0] != '#') ++d.stations;
            }
            const std::string reg = slurp(ring / "members");
            if (!reg.empty()) {
                maiz::Core c(reg);
                maiz::ProjectOptions po;
                po.mantle = "members";
                for (const auto& n : maiz::project_scene(c, po).nodes) d.members += n.glyph == "member";
            }
        }
        out.push_back(std::move(d));
    }
    return out;
}

struct Flags {
    std::vector<std::string> pos;
    bool json = false, dry_run = false, and_new = false, local = false, hex = false, tag = false;
    std::string color, name, right, except, in, limit, per_db;
    std::string bad;
};

Flags parse(int argc, char** argv, int from) {
    Flags f;
    for (int i = from; i < argc; ++i) {
        const std::string a = argv[i];
        auto val = [&](std::string& into) {
            if (i + 1 < argc) into = argv[++i];
            else f.bad = a + " needs a value";
        };
        if (a == "--json") f.json = true;
        else if (a == "--dry-run") f.dry_run = true;
        else if (a == "--and-new") f.and_new = true;
        else if (a == "--local") f.local = true;
        else if (a == "--hex") f.hex = true;
        else if (a == "--tag") f.tag = true;
        else if (a == "--in") val(f.in);
        else if (a == "--limit") val(f.limit);
        else if (a == "--per-db") val(f.per_db);
        else if (a == "--color") val(f.color);
        else if (a == "--name") val(f.name);
        else if (a == "--right") val(f.right);
        else if (a == "--except") val(f.except);
        else if (a.rfind("--", 0) == 0) f.bad = "unknown flag " + a;
        else f.pos.push_back(a);
    }
    return f;
}

int fail(const std::string& why, bool as_json) {
    if (as_json) std::cout << json{{"ok", false}, {"error", why}}.dump() << '\n';
    else std::cerr << "  [error] " << why << '\n';
    return 1;
}

int change(maiz::Core& c, const pz::Commands& cmds, const std::string& said, bool as_json) {
    std::string err;
    if (!pz::change_book(c, cmds, err)) return fail(err, as_json);
    if (as_json) std::cout << json{{"ok", true}, {"did", said}, {"commands", cmds.cmds}}.dump() << '\n';
    else std::cerr << "  " << said << '\n';
    return 0;
}

json book_json(const pz::Book& b) {
    json tags = json::array(), gifts = json::array(), grants = json::array(), given = json::array();
    for (const auto& t : b.tags) {
        int holders = 0;
        for (const auto& g : b.gifts) holders += g.tag_id == t.id && !g.revoked;
        tags.push_back({{"label", t.label}, {"color", t.color}, {"epoch", t.epoch}, {"holders", holders}, {"local", t.local}});
    }
    auto label_of = [&](const std::string& id) {
        const pz::Tag* t = b.tag_by_id(id);
        return t ? t->label : std::string("?");
    };
    for (const auto& g : b.gifts)
        gifts.push_back({{"tag", label_of(g.tag_id)}, {"to", g.to}, {"to_name", g.to_name}, {"given", g.given},
                         {"taken_back", g.revoked}});
    for (const auto& g : b.grants)
        grants.push_back({{"tag", label_of(g.tag_id)}, {"databases", g.databases}, {"except", g.except},
                          {"right", pz::right_name(g.right)}});
    for (const auto& g : b.given)  // never the token: it is theirs to check, not ours to print
        given.push_back({{"from", g.from}, {"from_name", g.from_name}, {"label", g.label}, {"received", g.received}});
    return {{"tags", tags}, {"gifts", gifts}, {"grants", grants}, {"given_to_me", given}};
}

std::string look_seed(const hormiga::profile::Profile& p, const std::string& pin) {
    /* the same seed the figure is grown from on every screen */
    return hormiga::avatar::person_seed(pin, p.username, p.color);
}
std::string look_of(const hormiga::profile::Profile& p) { return p.look.empty() ? std::string("grown") : p.look; }

int usage() {
    std::cerr << "  usage: voidhormiga-cli plaza me | pin [--hex] | look [set k=v ...|reset] | device <kind> |\n"
                 "         book | tags | tag new <label> [--color #rrggbb] [--local] |\n"
                 "         tag retire <label> | give <label> <pin> [--name <note>] [--dry-run] | take-back <label> <pin> |\n"
                 "         grant <label> <db,...|*> --right online-view|view|edit|share [--except db,...] [--and-new] |\n"
                 "         ungrant <label> --right <right> | access <pin> | who <db> | databases |\n"
                 "         search <text> [--tag] [--in db,...] [--limit N] [--per-db N]   (each takes --json)\n";
    return 2;
}

}  // namespace

int plaza_verbs_main(int argc, char** argv) {
    if (argc < 2 || std::string_view(argv[1]) != "plaza") return -1;
    if (argc < 3) return usage();
    const std::string verb = argv[2];
    Flags f = parse(argc, argv, 3);
    if (!f.bad.empty()) return fail(f.bad, f.json);

    if (verb == "me") {
        std::string err;
        const auto p = hormiga::profile::load_or_create(&err);
        if (p.kem_public.empty()) return fail(err.empty() ? "this device has no profile key yet" : err, f.json);
        const std::string pin = hormiga::sync::kem_fingerprint_of(p.kem_public);
        const std::string sign_pin = hormiga::sync::sign::pin_of(hormiga::sync::sign::public_of(p.sign_secret));  // Q191
        if (f.json) {
            std::cout << json{{"name", hormiga::profile::display_name(p)}, {"color", p.color}, {"pin", pin},
                              {"pin_words", hormiga::pinwords::pin_as_words(pin)}, {"sign_pin", sign_pin},
                              {"look", look_of(p)}, {"device", p.device.empty() ? "auto" : p.device}}.dump(2)
                      << '\n';
        } else {
            std::cerr << "  " << hormiga::profile::display_name(p) << " (" << p.color << ")\n"
                      << "  pin: " << hormiga::pinwords::pin_as_words(pin) << "\n"
                      << "       " << pin << "\n"
                      << "  signing key: " << (sign_pin.empty() ? std::string("(none yet)") : sign_pin)
                      << " (ML-DSA-65 + Ed25519)\n"
                      << "  (the pin is what someone gives a tag to; a name anyone can copy)\n";
        }
        return 0;
    }

    /* ── my pin as words, my look, my device: the profile, not the book ── */
    if (verb == "pin" || verb == "look" || verb == "device") {
        std::string err;
        auto p = hormiga::profile::load_or_create(&err);
        if (p.kem_public.empty()) return fail(err.empty() ? "this device has no profile key yet" : err, f.json);
        const std::string pin = hormiga::sync::kem_fingerprint_of(p.kem_public);
        if (verb == "pin") {
            const std::string words = hormiga::pinwords::pin_as_words(pin);
            if (f.json) std::cout << json{{"pin", pin}, {"words", words}}.dump(2) << '\n';
            else std::cout << (f.hex ? pin : words) << '\n';
            return 0;
        }
        if (verb == "device") {
            if (f.pos.size() != 1) return fail("say: plaza device phone|tablet|laptop|desktop|auto", f.json);
            const std::string k = f.pos[0];
            if (k != "auto" && k != "phone" && k != "tablet" && k != "laptop" && k != "desktop")
                return fail("a device is phone, tablet, laptop, desktop, or auto (guessed)", f.json);
            p.device = k == "auto" ? std::string() : k;
            if (!hormiga::profile::save(p, &err)) return fail(err, f.json);
            if (f.json) std::cout << json{{"ok", true}, {"device", k}}.dump() << '\n';
            else std::cerr << "  on the plaza this device is shown as a " << k << '\n';
            return 0;
        }
        // look
        hormiga::avatar::PersonLook L;
        const bool chosen = hormiga::avatar::look_from_hex(p.look, L);
        if (!chosen) L = hormiga::avatar::look_from_seed(look_seed(p, pin));
        if (!f.pos.empty() && f.pos[0] == "reset") {
            p.look.clear();
            if (!hormiga::profile::save(p, &err)) return fail(err, f.json);
            std::cerr << "  your figure is grown from your pin again\n";
            return 0;
        }
        if (!f.pos.empty() && f.pos[0] == "set") {
            for (std::size_t i = 1; i < f.pos.size(); ++i) {
                const std::string& kv = f.pos[i];
                const auto eq = kv.find('=');
                if (eq == std::string::npos) return fail("each change is key=value: " + kv, f.json);
                const std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
                const bool num = !v.empty() && v.find_first_not_of("0123456789") == std::string::npos && v.size() < 4;
                const int n = num ? std::stoi(v) : -1;
                if (k == "head" && num && n < hormiga::avatar::kHeadColors) L.head = n;
                else if (k == "shirt" && num && n < hormiga::avatar::kShirtColors) L.shirt = n;
                else if (k == "pattern-color" && num && n < hormiga::avatar::kShirtColors) L.pattern_color = n;
                else if (k == "pattern" && num && n < hormiga::avatar::kPatterns) L.pattern = n;
                else if (k == "pattern" && hormiga::avatar::pattern_by_name(v) >= 0) L.pattern = hormiga::avatar::pattern_by_name(v);
                else
                    return fail("unknown " + kv + ": head=0-" + std::to_string(hormiga::avatar::kHeadColors - 1) + ", shirt=0-" +
                                    std::to_string(hormiga::avatar::kShirtColors - 1) +
                                    ", pattern=plain|stripes|dots|chevron|band|diagonal|diamond|split, pattern-color=0-" +
                                    std::to_string(hormiga::avatar::kShirtColors - 1),
                                f.json);
            }
            p.look = hormiga::avatar::look_hex(L);
            if (!hormiga::profile::save(p, &err)) return fail(err, f.json);
        } else if (!f.pos.empty() && f.pos[0] != "show") {
            return usage();
        }
        if (f.json) {
            std::cout << json{{"head", L.head}, {"shirt", L.shirt}, {"pattern", hormiga::avatar::pattern_name(L.pattern)},
                              {"pattern_color", L.pattern_color}, {"hex", hormiga::avatar::look_hex(L)},
                              {"chosen", chosen || (!f.pos.empty() && f.pos[0] == "set")}}.dump(2)
                      << '\n';
        } else {
            std::cerr << "  head " << L.head << ", shirt " << L.shirt << ", " << hormiga::avatar::pattern_name(L.pattern)
                      << " in " << L.pattern_color << (chosen || (!f.pos.empty() && f.pos[0] == "set") ? "" : " (grown from your pin)")
                      << '\n';
        }
        return 0;
    }

    maiz::Core c = open_book();
    const pz::Book b = pz::book_of(c);
    /* a person named by their pin: the twelve words, or the 32 hex */
    auto pin_arg = [&](std::size_t i) -> bool {
        if (i >= f.pos.size()) return true;
        std::string why;
        const std::string pin = hormiga::pinwords::pin_from_typed_words(f.pos[i], &why);
        if (pin.empty()) {
            f.bad = why;
            return false;
        }
        f.pos[i] = pin;
        return true;
    };
    if ((verb == "give" || verb == "take-back") && f.pos.size() == 2 && !pin_arg(1)) return fail(f.bad, f.json);
    if (verb == "access" && f.pos.size() == 1 && !pin_arg(0)) return fail(f.bad, f.json);

    if (verb == "book" || verb == "tags") {
        const json j = book_json(b);
        if (f.json) {
            std::cout << (verb == "tags" ? j["tags"] : j).dump(2) << '\n';
            return 0;
        }
        if (b.tags.empty()) std::cerr << "  no tags yet: voidhormiga-cli plaza tag new <label>\n";
        for (const auto& t : j["tags"])
            std::cerr << "  tag \"" << t["label"].get<std::string>() << "\": given to " << t["holders"].get<int>()
                      << ", epoch " << t["epoch"].get<int>() << '\n';
        if (verb == "tags") return 0;
        for (const auto& g : j["grants"]) {
            std::cerr << "  \"" << g["tag"].get<std::string>() << "\" opens " << pz::join_list(g["databases"].get<std::vector<std::string>>())
                      << (g["except"].empty() ? std::string() : " except " + pz::join_list(g["except"].get<std::vector<std::string>>())) << " to "
                      << g["right"].get<std::string>() << '\n';
        }
        for (const auto& g : j["gifts"])
            if (!g["taken_back"].get<bool>())
                std::cerr << "  gave \"" << g["tag"].get<std::string>() << "\" to " << g["to"].get<std::string>()
                          << (g["to_name"].get<std::string>().empty() ? "" : " (" + g["to_name"].get<std::string>() + ")")
                          << '\n';
        for (const auto& g : j["given_to_me"])
            std::cerr << "  " << g["from"].get<std::string>() << " gave me \"" << g["label"].get<std::string>()
                      << "\"\n";
        return 0;
    }

    if (verb == "tag" && f.pos.size() == 2 && f.pos[0] == "new") {
        const std::string id = hormiga::sync::plaza::new_tag_id();
        if (id.empty()) return fail("no randomness (libsodium did not start)", f.json);
        return change(c, pz::new_tag(b, id, f.pos[1], f.color, today(), f.local),
                      "made the tag \"" + f.pos[1] + "\"" + (f.local ? " (local: only you see it; it is never sent)" : ""),
                      f.json);
    }
    if (verb == "tag" && f.pos.size() == 2 && f.pos[0] == "retire")
        return change(c, pz::retire_tokens(b, f.pos[1]),
                      "every token of \"" + f.pos[1] + "\" stops verifying; holders get new ones at next contact",
                      f.json);
    /* WHAT A GIFT OPENS, BEFORE IT IS GIVEN (the Plaza red team, 2026-12-09):
     * `*` grants and tags that add mean one small tag can open most of a
     * device. So `give` says what the person will be able to reach once it is
     * given, and `--dry-run` says it without giving. */
    if (verb == "give" && f.pos.size() == 2) {
        const pz::Commands cmds = pz::give(b, f.pos[0], f.pos[1], f.name, today());
        if (!cmds.ok()) return fail(cmds.error, f.json);
        const pz::Tag* given = b.tag_by_label(f.pos[0]);
        if (!given) return fail("no tag \"" + f.pos[0] + "\" here", f.json);
        pz::Book after = b;
        after.gifts.push_back({"", given->id, f.pos[1], f.name, today(), false});
        const auto opens = pz::resolve(after, f.pos[1], on_device());
        int strong = 0;
        for (const auto& [db, a] : opens) strong += a.right >= pz::Right::edit;
        const std::string what = std::to_string(opens.size()) + " database(s) here, " + std::to_string(strong) +
                                 " with edit or share";
        if (f.dry_run) {
            if (f.json) {
                json o = json::object();
                for (const auto& [db, a] : opens) o[db] = pz::right_name(a.right);
                std::cout << json{{"ok", true}, {"dry_run", true}, {"opens", o}}.dump(2) << '\n';
            } else {
                std::cerr << "  with \"" << f.pos[0] << "\", their tags would open " << what << " (nothing given: --dry-run)\n";
                for (const auto& [db, a] : opens) std::cerr << "    " << db << ": " << pz::right_name(a.right) << '\n';
            }
            return 0;
        }
        return change(c, cmds, "gave \"" + f.pos[0] + "\" to " + f.pos[1] + "; their tags now open " + what +
                                   " (delivered at next contact)", f.json);
    }
    /* TAKING BACK IS NOT YET REVOKING (the Plaza red team, 2026-12-09): the
     * book stops opening anything new to them, but what they already joined
     * stays on their device with its room key until the room key rotates
     * (Q80, plaza.md §5). Said every time, so nobody believes otherwise. */
    if (verb == "take-back" && f.pos.size() == 2)
        return change(c, pz::take_back(b, f.pos[0], f.pos[1], today()),
                      "took \"" + f.pos[0] + "\" back from " + f.pos[1] +
                          ": the book opens nothing new to them, but databases they already joined stay on their "
                          "device, room key and all, until that room's key rotates (not built: Q80)",
                      f.json);
    if (verb == "grant" && f.pos.size() == 2) {
        if (pz::parse_right(f.right) == pz::Right::none) return fail("say --right online-view, view, edit or share", f.json);
        /* A database this device holds below share cannot be granted: granting
         * is passing it on. `*` leaves such databases out (on_device). */
        for (const auto& name : pz::split_list(f.pos[1]))
            for (const auto& d : device_databases())
                if (d.name == name)
                    if (const std::string why = pz::send_refusal(d.held, d.name); !why.empty()) return fail(why, f.json);
        std::vector<std::string> dbs = pz::split_list(f.pos[1]), except = pz::split_list(f.except);
        const bool all = std::find(dbs.begin(), dbs.end(), "*") != dbs.end();
        if (f.and_new && !all) return fail("--and-new only means something with * (all databases)", f.json);
        if (all && !f.and_new) { // Q190: the ones here now, by name
            if (!except.empty() && dbs.size() > 1) return fail("give * alone with --except", f.json);
            dbs = pz::freeze(dbs, except, on_device());
            except.clear();
            if (dbs.empty()) return fail("no database here to open: * means the ones on this device now", f.json);
        }
        return change(c, pz::grant(b, f.pos[0], dbs, except, pz::parse_right(f.right)),
                      "\"" + f.pos[0] + "\" opens " + (all && !f.and_new ? pz::join_list(dbs) : f.pos[1]) +
                          (f.except.empty() || !f.and_new ? std::string() : " except " + f.except) +
                          (all && f.and_new ? " and any made later" : "") + " to " + f.right,
                      f.json);
    }
    if (verb == "ungrant" && f.pos.size() == 1) {
        if (pz::parse_right(f.right) == pz::Right::none)
            return fail("say which --right to remove: online-view, view, edit or share", f.json);
        return change(c, pz::ungrant(b, f.pos[0], pz::parse_right(f.right)),
                      "\"" + f.pos[0] + "\" no longer opens anything to " + f.right, f.json);
    }
    if (verb == "access" && f.pos.size() == 1) {
        if (!pz::valid_pin(f.pos[0])) return fail("a person is named by their pin: 32 hex characters", f.json);
        const auto r = pz::resolve(b, f.pos[0], on_device());
        if (f.json) {
            json out = json::object();
            for (const auto& [db, a] : r) out[db] = {{"right", pz::right_name(a.right)}, {"because", a.because}};
            std::cout << out.dump(2) << '\n';
        } else if (r.empty()) {
            std::cerr << "  nothing on this device is open to them\n";
        } else {
            for (const auto& [db, a] : r)
                std::cerr << "  " << db << ": " << pz::right_name(a.right) << " (" << pz::join_list(a.because) << ")\n";
        }
        return 0;
    }
    /* The transfer page's first line, per database (plaza.md §7, §8): does it
     * reach a station? Then: is it shared at all, how many members, and whom
     * the book opens it to. Which path carries it NOW is the running app's to
     * know; this reads only what is on disk. */
    if (verb == "databases" && f.pos.empty()) {
        json out = json::array();
        for (const auto& d : device_databases()) {
            json open = json::object();
            for (const auto& [pin, r] : pz::who_may(b, d.name)) open[pin] = pz::right_name(r);
            out.push_back({{"name", d.name},
                           {"path", d.path},
                           {"id", d.id},
                           {"shared", d.shared},
                           {"members", d.members},
                           {"stations", d.stations},
                           {"reaches_station", d.stations > 0},
                           {"held", pz::right_name(d.held)},
                           {"book_opens_to", open}});
        }
        if (f.json) {
            std::cout << out.dump(2) << '\n';
            return 0;
        }
        if (out.empty()) std::cerr << "  no databases on this device yet\n";
        for (const auto& d : out) {
            const int st = d["stations"].get<int>();
            std::cerr << "  " << d["name"].get<std::string>() << ": "
                      << (st > 0 ? "reaches a station (" + std::to_string(st) + ")"
                                 : std::string(d["shared"].get<bool>() ? "NO STATION: members only meet on the LAN or "
                                                                         "Bluetooth"
                                                                       : "on this device only"))
                      << (d["shared"].get<bool>() ? "; " + std::to_string(d["members"].get<int>()) + " member(s)" : "")
                      << (d["held"] == "share" ? std::string()
                                               : "; you hold it with " + d["held"].get<std::string>() +
                                                     " (you may not pass it on)")
                      << (d["book_opens_to"].empty() ? ""
                                                     : "; the book opens it to " +
                                                           std::to_string(d["book_opens_to"].size()) + " person(s)")
                      << '\n';
        }
        return 0;
    }
    /* A card in every database on this device (app/plaza_search.hpp): by part
     * of its name, or by tag expression with --tag. Read-only; each database
     * through an index in the per-user cache, built the first time. */
    if (verb == "search" && f.pos.size() == 1) {
        hormiga::plazasearch::Options o;
        o.text = f.pos[0];
        o.tag = f.tag;
        try {
            if (!f.limit.empty()) o.total = std::stoll(f.limit);
            if (!f.per_db.empty()) o.per_db = std::stoll(f.per_db);
        } catch (...) {
            return fail("--limit and --per-db take a number", f.json);
        }
        const auto only = f.in.empty() ? std::vector<std::string>{} : pz::split_list(f.in);
        std::vector<std::pair<std::string, std::string>> dbs;
        for (const auto& d : device_databases())
            if (only.empty() || std::find(only.begin(), only.end(), d.name) != only.end()) dbs.emplace_back(d.name, d.path);
        if (dbs.empty()) return fail(only.empty() ? "no databases on this device yet" : "no database here by that name", f.json);
        const auto r = hormiga::plazasearch::search(dbs, o, [](const std::string& db) {
            std::cerr << "  reading " << db << " once, to search it...\n";
        });
        json hits = json::array(), searched = json::array();
        for (const auto& h : r.hits)
            hits.push_back({{"database", h.database}, {"path", h.path}, {"mantle", h.mantle}, {"name", h.name},
                            {"kind", h.kind}, {"label", h.label}});
        for (const auto& d : r.databases)
            searched.push_back({{"database", d.database}, {"status", d.status}, {"found", d.found}, {"more", d.more}});
        if (f.json) {
            std::cout << json{{"ok", true}, {"hits", hits}, {"databases", searched}, {"stopped", r.stopped}}.dump(2) << '\n';
            return 0;
        }
        if (r.hits.empty()) std::cerr << "  nothing matches in " << dbs.size() << " database(s)\n";
        std::string last;
        for (const auto& h : r.hits) {
            if (h.database != last) std::cerr << "  " << (last = h.database) << "\n";
            std::cerr << "    " << h.name << (h.kind.empty() ? "" : "  (" + h.kind + ")")
                      << (h.label.empty() || h.label == h.name ? "" : "  " + h.label) << '\n';
        }
        for (const auto& d : r.databases) {
            if (d.status.rfind("not searched", 0) == 0) std::cerr << "  " << d.database << ": " << d.status << '\n';
            else if (d.more) std::cerr << "  " << d.database << ": more than " << d.found << "; --per-db to see them\n";
        }
        if (r.stopped) std::cerr << "  stopped at " << o.total << "; --limit to go on\n";
        return 0;
    }
    if (verb == "who" && f.pos.size() == 1) {
        const auto w = pz::who_may(b, f.pos[0]);
        if (f.json) {
            json out = json::object();
            for (const auto& [pin, r] : w) out[pin] = pz::right_name(r);
            std::cout << out.dump(2) << '\n';
        } else if (w.empty()) {
            std::cerr << "  the book opens " << f.pos[0] << " to nobody\n";
        } else {
            for (const auto& [pin, r] : w) std::cerr << "  " << pin << ": " << pz::right_name(r) << '\n';
        }
        return 0;
    }
    return usage();
}

}  // namespace hormiga
