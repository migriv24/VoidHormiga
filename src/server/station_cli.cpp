/* server/station_cli.cpp — `voidhormiga-cli server ...`: the station's command
 * line, and the parsing the service units share (run_target, transit_target).
 * Split out of station.cpp on 2026-12-09; station.cpp keeps the model (config,
 * profiles, plans, sites), doctor.cpp the checks. */
#include "server/station.hpp"

#include "server/device_probe.hpp"

#include "json.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#define hz_isatty _isatty
#define hz_fileno _fileno
#define hz_popen _popen
#define hz_pclose _pclose
#else
#include <netdb.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#define hz_isatty isatty
#define hz_fileno fileno
#define hz_popen popen
#define hz_pclose pclose
#endif

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using json = nlohmann::json;

#ifndef HORMIGA_VERSION
#define HORMIGA_VERSION "dev"
#endif

namespace hormiga::station {

/* ── the CLI ──────────────────────────────────────────────────────────────── */

namespace {

struct Args {
    std::vector<std::string> pos;
    std::map<std::string, std::string> opt;  // --key value, or --flag ""
    bool has(const char* k) const { return opt.count(k) > 0; }
    std::string get(const char* k, std::string d = {}) const {
        auto it = opt.find(k);
        return it == opt.end() ? d : it->second;
    }
};

Args parse(int argc, char** argv, int from) {
    static const std::set<std::string> flags = {"--json", "--no-apt", "--accept-custody", "--yes", "--dry-run",
                                               "--always-on", "--dedicated", "--shared"};
    Args a;
    for (int i = from; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--", 0) == 0) {
            if (flags.count(s) || i + 1 >= argc) a.opt[s.substr(2)] = "";
            else a.opt[s.substr(2)] = argv[++i];
        } else {
            a.pos.push_back(s);
        }
    }
    return a;
}

#ifdef _WIN32
/* Membership of Administrators, elevated: what sc.exe create needs. */
bool is_administrator() {
    BOOL member = FALSE;
    SID_IDENTIFIER_AUTHORITY nt = SECURITY_NT_AUTHORITY;
    PSID admins = nullptr;
    if (AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0,
                                 &admins)) {
        if (!CheckTokenMembership(nullptr, admins, &member)) member = FALSE;
        FreeSid(admins);
    }
    return member == TRUE;
}
#endif

Layout layout_of(const Args& a) {
    Layout L;
    if (a.has("root")) L.root = a.get("root");
    else if (const char* e = std::getenv("HORMIGA_STATION_ROOT"); e && *e) L.root = e;
    return L;
}

bool split_site(const std::string& ts, std::string& t, std::string& s) {
    const auto slash = ts.find('/');
    if (slash == std::string::npos) return false;
    t = ts.substr(0, slash);
    s = ts.substr(slash + 1);
    return valid_name(t) && valid_name(s);
}

int fail(const std::string& why, bool as_json) {
    if (as_json) std::cout << json{{"ok", false}, {"error", why}}.dump() << "\n";
    std::cerr << "  [error] " << why << "\n";
    return 1;
}

json steps_json(const std::vector<Step>& steps) {
    json a = json::array();
    for (const auto& s : steps) {
        json js{{"what", s.what}, {"commands", s.commands}, {"needs_person", s.needs_person}, {"files", json::array()}};
        for (const auto& [p, _] : s.files) js["files"].push_back(p.generic_string());
        a.push_back(js);
    }
    return a;
}

void print_steps(const std::vector<Step>& steps) {
    int n = 0;
    for (const auto& s : steps) {
        std::cout << ++n << ". " << s.what << (s.needs_person ? "   [a person decides]" : "") << "\n";
        for (const auto& [p, _] : s.files) std::cout << "     write " << p.generic_string() << "\n";
        for (const auto& c : s.commands) std::cout << "     $ " << c << "\n";
    }
}

const char* kGuide = R"(Hormiga station: the whole setup, as a transcript (okf/concepts/platform/station.md)

  # 1. look first: nothing below changes anything until step 3
  voidhormiga-cli server tenant add ourorg --custody host
  voidhormiga-cli server site add ourorg/www ourorg.example
  voidhormiga-cli server plan

  # 2. DNS (a person, at the registrar): an A/AAAA record for ourorg.example -> this machine

  # 3. do it (root): users, folders, service, Caddy, firewall
  sudo voidhormiga-cli server install

  # 4. Bringing the database (custody host only). From the admin's own computer,
  #    which shares it while an SSH tunnel carries the join to the station:
  #      (admin)   ssh -R 47733:127.0.0.1:47733 you@station
  #      (admin)   in Hormiga: Share database > Share over local network (or: effect lan-share 600)
  #      (station) sudo -u hormiga-ourorg env HORMIGA_PROFILE_DIR=/var/lib/voidhormiga/ourorg/profile \
  #                  voidhormiga-cli effect lan-join 127.0.0.1 47733 /var/lib/voidhormiga/ourorg/db
  #    Both ends show a short code: a PERSON compares them and presses Allow.
  #    Then (as hormiga-ourorg): voidhormiga-cli server adopt ourorg /var/lib/voidhormiga/ourorg/db/<name>.miga
  #          sudo systemctl restart voidhormiga@ourorg
  #    The service prints the line each member adds (journalctl -u voidhormiga@ourorg):
  #          voidhormiga-cli --allow-effects=lan-station effect lan-station add ourorg.example:47734 <key> pq=<pq key>

  # 5. publish the website (render where you look at it, publish the folder)
  voidhormiga-cli server site publish ourorg/www ./site
  voidhormiga-cli server site rollback ourorg/www        # if it was wrong

  # 6. anything wrong? every failure prints the command that fixes it
  voidhormiga-cli server doctor

Lines an agent does not cross alone: custody (step 1's --custody host, and install
asks), DNS, the short code, and any secret (read from a terminal or a file, never
an argument).
)";

}  // namespace

int run_cli(int argc, char** argv, const fs::path& ship_dir) {
    (void)ship_dir;  // install copies the binaries from here (Linux only)
    // argv[0] = "server"
    const std::string verb = argc >= 2 ? argv[1] : "help";
    Args a = parse(argc, argv, 2);
    const bool js = a.has("json");
    const Layout L = layout_of(a);
    Config c;
    std::string err;
    if (verb != "help" && verb != "guide" && verb != "profiles" && verb != "probe" && !load(L, c, err))
        return fail(err, js);

    if (verb == "help" || verb == "--help") {
        std::cout << "voidhormiga-cli server <verb>   (every verb takes --json; --root <dir> for a trial)\n"
                     "  guide                         the whole setup, step by step\n"
                     "  plan [--no-apt] [--for linux|windows]   what install would do, changing nothing\n"
                     "  install [--no-apt] [--accept-custody]   do it (root on Linux; an administrator on Windows)\n"
                     "  status                        organizations, sites, releases\n"
                     "  doctor                        every check, each failure with its fix\n"
                     "  profiles                      tiny | small | large: what each allows\n"
                     "  tenant add <name> [--custody host|none] [--profile P] [--port N] [--state PATH]\n"
                     "  tenant list | tenant remove <name>\n"
                     "  site add <tenant>/<site> <domain>...   | site list | site remove <tenant>/<site>\n"
                     "  site publish <tenant>/<site> <folder>  | site rollback <tenant>/<site>\n"
                     "  set <key> <value>             domain, default_profile, tenant.<t>.<profile|custody|admit|port|state>,\n"
                     "                                site.<t>/<s>.<keep|domains>,\n"
                     "                                reticulum.<port|open|entry_points|rate|month>\n"
                     "  adopt <tenant> <file.miga>    a database joined here becomes the tenant's\n"
                     "  caddy | unit <tenant>         print what install writes\n"
                     "  run [--tenant <name>]         the station itself (systemd starts this)\n"
                     "  transit                       the station's Reticulum node, when reticulum.port is set\n"
                     "  transit status [--json]       its settings, and the counters it writes each minute\n"
                     "  probe [--folder D] [--storage PCT] [--always-on] [--dedicated] [--shared]\n"
                     "                                this machine's specs, and the profile they suggest\n";
        return 0;
    }
    if (verb == "guide") {
        std::cout << kGuide;
        return 0;
    }
    if (verb == "profiles") {
        json arr = json::array();
        for (const auto& p : profiles()) {
            arr.push_back({{"name", p.name}, {"for", p.for_whom}, {"memory_high", p.memory_high},
                           {"memory_max", p.memory_max}, {"links", p.links}, {"handshakes", p.handshakes},
                           {"cpu_weight", p.cpu_weight}, {"nice", p.nice}, {"io_priority", p.io_priority},
                           {"disk_soft_mb", p.disk_soft_mb}, {"disk_hard_mb", p.disk_hard_mb},
                           {"site_quota_mb", p.site_quota_mb}});
            if (!js)
                std::cout << p.name << "  (" << p.for_whom << ")\n    memory " << p.memory_high << " / "
                          << p.memory_max << ", " << p.links << " links, " << p.handshakes
                          << " handshakes at once, CPU weight " << p.cpu_weight << ", nice " << p.nice
                          << ", I/O priority " << p.io_priority << ", " << p.site_quota_mb << " MB per site\n";
        }
        if (js) std::cout << arr.dump(2) << "\n";
        return 0;
    }
    if (verb == "probe") {
        /* The welcome wizard's first page, as a verb (plans/reticulum-everywhere
         * R4): what this device is, and what it can be. Reads nothing private:
         * no host name, no user name (server/device_probe.hpp). */
        namespace dev = hormiga::device;
        const dev::Specs s = dev::probe(a.get("folder", "."));
        dev::Answers ans;
        ans.always_on = a.has("always-on");
        ans.dedicated = a.has("dedicated");
        ans.shared_with_others = a.has("shared");
        ans.storage_percent = std::atoi(a.get("storage", "50").c_str());
        const dev::Recommendation r = dev::recommend(s, ans);
        const double gib = 1024.0 * 1024 * 1024;
        if (js) {
            std::cout << json{{"cores", s.cores}, {"ram_total", s.ram_total}, {"ram_available", s.ram_available},
                              {"disk_total", s.disk_total}, {"disk_free", s.disk_free}, {"battery", s.battery},
                              {"on_ac", s.on_ac}, {"os", s.os}, {"os_version", s.os_version}, {"arch", s.arch},
                              {"profile", r.profile}, {"storage_bytes", r.storage_bytes},
                              {"can_hold_databases", r.can_hold_databases}, {"notes", r.notes}}
                             .dump(2)
                      << "\n";
            return 0;
        }
        char line[256];
        std::snprintf(line, sizeof line, "%s (%s), %d cores, %.1f GiB memory (%.1f free), %.0f GiB disk (%.0f free)%s\n",
                      s.os_version.c_str(), s.arch.c_str(), s.cores, s.ram_total / gib, s.ram_available / gib,
                      s.disk_total / gib, s.disk_free / gib, s.battery ? ", a battery" : "");
        std::cout << line << "suggested profile: " << r.profile << " (voidhormiga-cli server profiles)\n";
        std::snprintf(line, sizeof line, "storage offered: %.1f GiB (%d%% of the free disk; --storage PCT)\n",
                      r.storage_bytes / gib, std::clamp(ans.storage_percent, 1, 90));
        std::cout << line << (r.can_hold_databases ? "it can hold databases\n" : "it cannot hold databases\n");
        for (const auto& n : r.notes) std::cout << "  - " << n << "\n";
        return 0;
    }
    if (verb == "plan" || verb == "install") {
        /* Which machine's plan: this one's, or `--for linux|windows` to read
         * the other's (a plan changes nothing, so it may be any machine's). */
#ifdef _WIN32
        const std::string here = "windows";
#else
        const std::string here = "linux";
#endif
        const std::string target = a.get("for", here);
        if (target != "linux" && target != "windows") return fail("--for linux or --for windows", js);
        const bool windows = target == "windows";
        const fs::path exe = !ship_dir.empty() && windows && here == "windows"
                                 ? ship_dir / "voidhormiga-cli.exe"
                                 : fs::path("C:\\Program Files\\Void Hormiga\\voidhormiga-cli.exe");
        const auto steps = windows ? install_plan_windows(L, c, exe) : install_plan(L, c, !a.has("no-apt"));
        const std::string how = windows ? "voidhormiga-cli server install   (in an administrator terminal)"
                                        : "sudo voidhormiga-cli server install";
        if (verb == "plan" || a.has("dry-run")) {
            if (js) std::cout << json{{"ok", true}, {"for", target}, {"steps", steps_json(steps)}}.dump(2) << "\n";
            else {
                print_steps(steps);
                std::cout << "\nNothing was changed. To do it: " << how << "\n";
            }
            return 0;
        }
        if (target != here) return fail("install does this machine's plan; --for only reads another's", js);
#if !defined(__linux__) && !defined(_WIN32)
        return fail("install runs on Linux (systemd) and Windows (services); `plan` shows what it does", js);
#else
#ifdef _WIN32
        if (L.root.empty() && !is_administrator())
            return fail("install creates services and firewall rules: run it in an administrator terminal", js);
#else
        if (L.root.empty() && geteuid() != 0) return fail("install needs root: sudo voidhormiga-cli server install", js);
#endif
        bool custody = false;
        for (const auto& s : steps) custody = custody || s.needs_person;
        if (custody && !a.has("accept-custody")) {
            if (!hz_isatty(hz_fileno(stdin)))
                return fail("an organization here has custody host: this machine will HOLD its database. A person "
                            "decides that (Q148). Run install at a terminal, or pass --accept-custody once a person "
                            "has said yes",
                            js);
            std::cerr << "\nThis machine will HOLD the database of:";
            for (const auto& t : c.tenants)
                if (t.custody == "host") std::cerr << " " << t.name;
            std::cerr << "\nWhoever administers this machine can read it. Private runes and vault secrets never come here.\n"
                         "Type yes to continue: ";
            std::string answer;
            std::getline(std::cin, answer);
            if (answer != "yes") return fail("stopped: custody was not accepted", js);
        }
        // the binaries, beside the versions before them (update = swap, rollback = swap back)
        const std::string ver = HORMIGA_VERSION;
        const fs::path dst = L.opt() / ver;
        std::vector<Step> all = steps;
        /* Windows: the services run the installed voidhormiga-cli.exe where the
         * installer put it, and the installer's update replaces it in place. */
        if (!windows && !ship_dir.empty() && fs::exists(ship_dir / "voidhormiga-cli"))
            all.insert(all.begin() + 1, Step{"binaries: " + dst.generic_string() + ", and current pointing at it",
                                             {"mkdir -p " + shell_quote(dst.generic_string()),
                                              "cp -a " + shell_quote(ship_dir.generic_string()) + "/. " + shell_quote(dst.generic_string()) + "/",
                                              "ln -sfn " + shell_quote(ver) + " " + shell_quote((L.opt() / "current").generic_string())},
                                             {},
                                             false});
        int n = 0;
        for (const auto& s : all) {
            std::cerr << ++n << ". " << s.what << "\n";
            for (const auto& [p, text] : s.files) {
                std::cerr << "     write " << p.generic_string() << "\n";
                if (!write_file_atomic(p, text, err)) return fail(err, js);
            }
            for (const auto& cmd : s.commands) {
                std::cerr << "     $ " << cmd << "\n";
                if (std::system(cmd.c_str()) != 0) return fail("step " + std::to_string(n) + " failed at: " + cmd, js);
            }
        }
        if (js) std::cout << json{{"ok", true}, {"steps", steps_json(all)}}.dump(2) << "\n";
        std::cerr << "\nDone. Check it: voidhormiga-cli server doctor\n";
        return 0;
#endif
    }
    if (verb == "status") {
        json j{{"ok", true}, {"domain", c.domain}, {"tenants", json::array()}};
        for (const auto& t : c.tenants) {
            json jt{{"name", t.name}, {"custody", t.custody}, {"profile", t.profile}, {"port", t.port},
                    {"state", t.state}, {"admit", t.admit}, {"sites", json::array()}};
            if (t.custody == "host") {
                bool rel = false;
                std::string tier;
                const std::string says = tenant_reliability(L, t, &rel, &tier);
                jt["reliability"] = {{"tier", tier.empty() ? "unmeasured" : tier}, {"reliable", rel}, {"says", says}};
            }
            if (!js) {
                std::cout << t.name << "  custody " << t.custody << ", profile " << t.profile
                          << (t.custody == "host" ? ", sync port " + std::to_string(t.port) : std::string()) << "\n";
                if (t.custody == "host") {
                    const std::string says = jt["reliability"]["says"].get<std::string>();
                    std::cout << "  reliability: "
                              << (says.empty() ? "no record under its folder (a server run in a terminal keeps it in your "
                                                 "profile: voidhormiga-cli reliability)"
                                               : says)
                              << "\n";
                }
            }
            for (const auto& s : t.sites) {
                const std::string cur = current_release(L, t, s);
                const auto rel = releases(L, t, s);
                jt["sites"].push_back({{"name", s.name}, {"domains", s.domains}, {"current", cur}, {"releases", rel}});
                if (!js) {
                    std::cout << "  " << s.name << "  ";
                    for (const auto& d : s.domains) std::cout << d << " ";
                    std::cout << " current: " << (cur.empty() ? "(nothing published)" : cur) << ", " << rel.size()
                              << " release(s)\n";
                }
            }
            j["tenants"].push_back(jt);
        }
        if (js) std::cout << j.dump(2) << "\n";
        else if (c.tenants.empty()) std::cout << "no organizations yet: voidhormiga-cli server guide\n";
        return 0;
    }
    if (verb == "doctor") {
        const auto checks = doctor(L, c);
        int bad = 0;
        json arr = json::array();
        for (const auto& k : checks) {
            if (!k.ok && !k.warn) ++bad;
            arr.push_back({{"id", k.id}, {"ok", k.ok}, {"warn", k.warn}, {"says", k.says}, {"fix", k.fix}});
            if (!js) {
                std::cout << (k.ok ? "  ok   " : k.warn ? "  warn " : "  FAIL ") << k.says << "\n";
                if (!k.fix.empty()) std::cout << "         -> " << k.fix << "\n";
            }
        }
        if (js) std::cout << json{{"ok", bad == 0}, {"checks", arr}}.dump(2) << "\n";
        return bad ? 1 : 0;
    }
    if (verb == "caddy") {
        std::cout << caddy_file(L, c);
        return 0;
    }
    if (verb == "unit") {
        if (a.pos.empty()) {
            std::cout << unit_template();
            return 0;
        }
        Tenant* t = find_tenant(c, a.pos[0]);
        if (!t) return fail("no organization " + a.pos[0] + " (voidhormiga-cli server tenant list)", js);
        const Profile* prof = profile_named(t->profile);
        if (!prof) return fail("organization " + t->name + " has no profile " + t->profile + " (tiny, small, large)", js);
        std::cout << unit_template() << "\n# voidhormiga@" << t->name << ".service.d/profile.conf\n"
                  << unit_dropin(*t, *prof);
        return 0;
    }
    if (verb == "tenant") {
        const std::string sub = a.pos.empty() ? "list" : a.pos[0];
        if (sub == "list") {
            json arr = json::array();
            for (const auto& t : c.tenants) {
                arr.push_back({{"name", t.name}, {"custody", t.custody}, {"profile", t.profile}, {"port", t.port}});
                if (!js) std::cout << t.name << "  " << t.custody << "  " << t.profile << "  " << t.port << "\n";
            }
            if (js) std::cout << arr.dump(2) << "\n";
            return 0;
        }
        if (a.pos.size() < 2) return fail("which organization? voidhormiga-cli server tenant " + sub + " <name>", js);
        const std::string name = a.pos[1];
        if (sub == "add") {
            if (!valid_name(name)) return fail("an organization's name here is [a-z0-9-], up to 32: " + name, js);
            if (find_tenant(c, name)) return fail(name + " is already on this station", js);
            Tenant t;
            t.name = name;
            t.custody = a.get("custody", "none");
            t.profile = a.get("profile", c.default_profile);
            t.port = a.has("port") ? std::atoi(a.get("port").c_str()) : next_port(c);
            t.state = a.get("state");
            c.tenants.push_back(t);
            Config check;
            if (!from_json(to_json(c), check, err) || !save(L, c, err)) return fail(err, js);
            if (js) std::cout << json{{"ok", true}, {"tenant", name}, {"port", t.port}}.dump() << "\n";
            else
                std::cout << "added " << name << " (custody " << t.custody << ", profile " << t.profile
                          << (t.custody == "host" ? ", sync port " + std::to_string(t.port) : std::string())
                          << "). Next: voidhormiga-cli server plan\n";
            return 0;
        }
        if (sub == "remove") {
            auto it = std::find_if(c.tenants.begin(), c.tenants.end(), [&](const Tenant& t) { return t.name == name; });
            if (it == c.tenants.end()) return fail("no organization " + name, js);
            c.tenants.erase(it);
            if (!save(L, c, err)) return fail(err, js);
            std::cerr << "removed " << name << " from the configuration. Its folders are KEPT ("
                      << L.tenant_dir(name).generic_string() << ", " << (L.www() / name).generic_string()
                      << "); delete them yourself once you are sure. Then: sudo voidhormiga-cli server install\n";
            if (js) std::cout << json{{"ok", true}}.dump() << "\n";
            return 0;
        }
        return fail("tenant add | list | remove", js);
    }
    if (verb == "site") {
        const std::string sub = a.pos.empty() ? "list" : a.pos[0];
        if (sub == "list") {
            json arr = json::array();
            for (const auto& t : c.tenants)
                for (const auto& s : t.sites) {
                    arr.push_back({{"site", t.name + "/" + s.name}, {"domains", s.domains},
                                   {"current", current_release(L, t, s)}});
                    if (!js) {
                        std::cout << t.name << "/" << s.name << "  ";
                        for (const auto& d : s.domains) std::cout << d << " ";
                        std::cout << "\n";
                    }
                }
            if (js) std::cout << arr.dump(2) << "\n";
            return 0;
        }
        std::string tn, sn;
        if (a.pos.size() < 2 || !split_site(a.pos[1], tn, sn))
            return fail("name the site as <organization>/<site>, each [a-z0-9-]", js);
        Tenant* t = find_tenant(c, tn);
        if (!t) return fail("no organization " + tn + " (voidhormiga-cli server tenant add " + tn + ")", js);
        Site* s = find_site(*t, sn);
        if (sub == "add") {
            if (s) return fail(tn + "/" + sn + " already exists", js);
            Site ns;
            ns.name = sn;
            for (std::size_t i = 2; i < a.pos.size(); ++i) {
                std::string d = a.pos[i];
                std::transform(d.begin(), d.end(), d.begin(), [](unsigned char ch) { return (char)std::tolower(ch); });
                if (!valid_domain(d)) return fail("\"" + a.pos[i] + "\" is not a domain name", js);
                for (const auto& other : c.tenants)
                    for (const auto& os : other.sites)
                        if (std::find(os.domains.begin(), os.domains.end(), d) != os.domains.end())
                            return fail(d + " is already served by " + other.name + "/" + os.name, js);
                ns.domains.push_back(d);
            }
            t->sites.push_back(ns);
            if (!save(L, c, err)) return fail(err, js);
            if (js) std::cout << json{{"ok", true}}.dump() << "\n";
            else std::cout << "added " << tn << "/" << sn << ". Publish it: voidhormiga-cli server site publish " << tn
                           << "/" << sn << " <folder>; then sudo voidhormiga-cli server install (Caddy learns the domains)\n";
            return 0;
        }
        if (!s) return fail("no site " + tn + "/" + sn + " (voidhormiga-cli server site add)", js);
        if (sub == "publish") {
            if (a.pos.size() < 3) return fail("publish which folder? site publish " + tn + "/" + sn + " <folder>", js);
            const PublishResult r = publish(L, *t, *s, a.pos[2]);
            if (!r.ok) return fail(r.error, js);
            for (const auto& k : r.skipped) std::cerr << "  [warn] skipped " << k << "\n";
            if (js)
                std::cout << json{{"ok", true}, {"release", r.release}, {"files", r.files}, {"bytes", r.bytes},
                                  {"skipped", r.skipped}, {"pruned", r.pruned}}
                                 .dump()
                          << "\n";
            else
                std::cout << "published " << tn << "/" << sn << " as " << r.release << ": " << r.files << " files, "
                          << r.bytes / 1024 << " KB" << (r.pruned.empty() ? "" : ", pruned " + std::to_string(r.pruned.size()))
                          << ". Back out: voidhormiga-cli server site rollback " << tn << "/" << sn << "\n";
            return 0;
        }
        if (sub == "rollback") {
            std::string now;
            if (!rollback(L, *t, *s, now, err)) return fail(err, js);
            if (js) std::cout << json{{"ok", true}, {"current", now}}.dump() << "\n";
            else std::cout << tn << "/" << sn << " is serving " << now << " again\n";
            return 0;
        }
        if (sub == "remove") {
            t->sites.erase(std::find_if(t->sites.begin(), t->sites.end(), [&](const Site& x) { return x.name == sn; }));
            if (!save(L, c, err)) return fail(err, js);
            std::cerr << "removed " << tn << "/" << sn << " from the configuration; its releases are kept in "
                      << L.site_dir(tn, sn).generic_string() << ". Then: sudo voidhormiga-cli server install\n";
            if (js) std::cout << json{{"ok", true}}.dump() << "\n";
            return 0;
        }
        return fail("site add | list | publish | rollback | remove", js);
    }
    if (verb == "set") {
        if (a.pos.size() < 2) return fail("set <key> <value> (voidhormiga-cli server help)", js);
        const std::string key = a.pos[0], val = a.pos[1];
        if (key == "domain") {
            if (!valid_domain(val)) return fail(val + " is not a domain name", js);
            c.domain = val;
        } else if (key == "default_profile") {
            if (!profile_named(val)) return fail("profiles are tiny, small, large", js);
            c.default_profile = val;
        } else if (key.rfind("tenant.", 0) == 0) {
            const auto dot = key.find('.', 7);
            Tenant* t = dot == std::string::npos ? nullptr : find_tenant(c, key.substr(7, dot - 7));
            if (!t) return fail("no such organization in " + key, js);
            const std::string f = key.substr(dot + 1);
            if (f == "profile") {
                if (!profile_named(val)) return fail("profiles are tiny, small, large", js);
                t->profile = val;
            }
            else if (f == "custody") t->custody = val;
            else if (f == "admit") t->admit = val;
            else if (f == "port") t->port = std::atoi(val.c_str());
            else if (f == "state") t->state = fs::absolute(val).generic_string();
            else return fail("tenant fields: profile, custody, admit, port, state", js);
        } else if (key.rfind("site.", 0) == 0) {
            const auto dot = key.rfind('.');
            std::string tn, sn;
            if (dot <= 5 || !split_site(key.substr(5, dot - 5), tn, sn)) return fail("site.<tenant>/<site>.<field>", js);
            Tenant* t = find_tenant(c, tn);
            Site* s = t ? find_site(*t, sn) : nullptr;
            if (!s) return fail("no site " + tn + "/" + sn, js);
            const std::string f = key.substr(dot + 1);
            if (f == "keep") s->keep = std::max(1, std::atoi(val.c_str()));
            else if (f == "domains") {
                s->domains.clear();
                std::istringstream ds(val);
                for (std::string d; ds >> d;) s->domains.push_back(d);
            } else return fail("site fields: keep, domains", js);
        } else if (key.rfind("reticulum.", 0) == 0) {
            Reticulum& r = c.reticulum;
            const std::string f = key.substr(10);
            if (f == "port") r.port = std::atoi(val.c_str());
            else if (f == "open") {
                if (val != "yes" && val != "no") return fail("reticulum.open is yes or no", js);
                r.open = val == "yes";
            } else if (f == "entry_points") {
                r.entry_points.clear();
                std::istringstream es(val);
                for (std::string e; es >> e;) r.entry_points.push_back(e);
            } else if (f == "rate") r.transit_rate = std::atof(val.c_str());
            else if (f == "month") r.transit_month = std::strtoull(val.c_str(), nullptr, 10);
            else return fail("reticulum fields: port, open, entry_points, rate, month", js);
        } else {
            return fail("unknown key " + key + " (voidhormiga-cli server help)", js);
        }
        Config check;
        if (!from_json(to_json(c), check, err)) return fail(err, js);  // validate before it is written
        if (!save(L, c, err)) return fail(err, js);
        if (js) std::cout << json{{"ok", true}}.dump() << "\n";
        else std::cout << key << " = " << val << "\n";
        return 0;
    }
    return fail("unknown verb " + verb + " (voidhormiga-cli server help)", js);
}

RunTarget run_target(int argc, char** argv) {
    RunTarget r;
    Args a = parse(argc, argv, 2);
    const Layout L = layout_of(a);
    Config c;
    if (!load(L, c, r.error)) return r;
    std::string name = a.get("tenant");
    if (name.empty()) {
        int hosts = 0;
        for (const auto& t : c.tenants)
            if (t.custody == "host") ++hosts, name = t.name;
        if (hosts != 1) {
            r.error = hosts == 0 ? "no organization here has custody host (voidhormiga-cli server tenant add <name> --custody host)"
                                 : "more than one organization here: name it with --tenant <name>";
            return r;
        }
    }
    Tenant* t = find_tenant(c, name);
    if (!t) return r.error = "no organization " + name + " on this station", r;
    if (t->custody != "host")
        return r.error = name + " has custody " + t->custody + ": this station keeps no database for it", r;
    if (t->state.empty())
        return r.error = name + " has no database yet (voidhormiga-cli server guide, \"Bringing the database\")", r;
    r.state = t->state;
    r.port = t->port;
    r.admit = t->admit;
    r.tenant = t->name;
    r.host = c.domain;
    r.rns_port = c.reticulum.port;
    r.rns_open = c.reticulum.open;
    r.dir = L.tenant_dir(t->name);
    if (const Profile* p = profile_named(t->profile)) r.handshakes = p->handshakes, r.links = p->links;
    r.ok = true;
    return r;
}

TransitTarget transit_target(int argc, char** argv) {
    TransitTarget r;
    Args a = parse(argc, argv, 2);
    const Layout L = layout_of(a);
    Config c;
    if (!load(L, c, r.error)) return r;
    if (c.reticulum.port <= 0)
        return r.error = "this station is not on Reticulum (voidhormiga-cli server set reticulum.port 4965)", r;
    r.r = c.reticulum;
    /* systemd gives the unit its own state folder (StateDirectory=); by hand,
     * or under --root, it sits beside the tenants' folders. */
    if (const char* sd = std::getenv("STATE_DIRECTORY"); sd && *sd && L.root.empty()) r.dir = sd;
    else r.dir = L.state() / "transit";
    r.ok = true;
    return r;
}

std::string transit_unit() {
    /* No user of its own to create: DynamicUser gives it one for its lifetime,
     * and StateDirectory= a folder only it can write, for its Reticulum
     * identity. It reads station.json and nothing else of the station. */
    return R"([Unit]
Description=Hormiga station: the Reticulum transit (entry point and router for this station's organizations)
Documentation=file:///opt/voidhormiga/current/okf/concepts/platform/station.md
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
DynamicUser=yes
StateDirectory=voidhormiga-transit
StateDirectoryMode=0700
ExecStart=/opt/voidhormiga/current/voidhormiga-cli server transit
Restart=on-failure
RestartSec=5
TimeoutStopSec=15
UMask=0077
MemoryHigh=192M
MemoryMax=256M
TasksMax=128

NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
ProtectKernelTunables=yes
ProtectKernelModules=yes
ProtectKernelLogs=yes
ProtectControlGroups=yes
ProtectClock=yes
ProtectHostname=yes
RestrictSUIDSGID=yes
RestrictRealtime=yes
RestrictNamespaces=yes
LockPersonality=yes
SystemCallArchitectures=native
SystemCallFilter=@system-service
SystemCallFilter=~@privileged
SystemCallErrorNumber=EPERM
MemoryDenyWriteExecute=yes
ProtectProc=invisible
CapabilityBoundingSet=
AmbientCapabilities=
RestrictAddressFamilies=AF_INET AF_INET6 AF_UNIX
ReadOnlyPaths=/etc/voidhormiga

[Install]
WantedBy=multi-user.target
)";
}

}  // namespace hormiga::station
