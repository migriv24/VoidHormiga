/* station_smoke.cpp — `voidhormiga-cli server`, on a folder instead of a machine.
 *
 * Everything a station writes is under `--root`, so the configuration, the
 * site releases, the swap, the rollback, the pruning and what install would
 * write are all testable here, on any OS, without root. What is NOT tested
 * here: that systemd, Caddy and ufw accept what install writes. That needs a
 * real Ubuntu machine (okf/concepts/platform/station.md, "Verified").
 */
#include "server/station.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace hormiga::station;

static int failures = 0;
static void ok(bool cond, const char* what) {
    std::printf("  %s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond) ++failures;
}

static void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}
static std::string get(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

/* The CLI, as a person or an agent types it. */
static int cli(const fs::path& root, std::vector<std::string> words) {
    words.insert(words.begin(), "server");
    words.push_back("--root");
    words.push_back(root.string());
    std::vector<char*> argv;
    for (auto& w : words) argv.push_back(w.data());
    return run_cli((int)argv.size(), argv.data(), {});
}

static void test_names() {
    std::printf("names that reach a shell, a path or Caddy\n");
    ok(valid_name("ourorg") && valid_name("org-2") && !valid_name("") && !valid_name("Org") &&
           !valid_name("-x") && !valid_name("a/b") && !valid_name("x;rm") && !valid_name("../etc"),
       "an organization's name is [a-z0-9-]");
    ok(valid_domain("ourorg.example") && valid_domain("www.our-org.example") && !valid_domain("localhost") &&
           !valid_domain("a b.example") && !valid_domain("x.example;reload") && !valid_domain("a..example") &&
           !valid_domain(".example"),
       "a domain is letters, digits, hyphens and dots");
    Config c;
    std::string err;
    ok(!from_json(R"({"tenants":[{"name":"x; rm -rf /","profile":"small"}]})", c, err),
       "a hand-edited station.json with a hostile name is refused on load");
    ok(!from_json(R"({"tenants":[{"name":"ok","profile":"small","sites":[{"name":"www","domains":["a.example}\nimport /etc/passwd"]}]}]})",
                  c, err),
       "and so is a domain that would write a second Caddy directive");
    ok(!from_json(R"({"tenants":[{"name":"ok","profile":"huge"}]})", c, err), "an unknown profile is refused");
}

static void test_config_and_plan(const fs::path& root) {
    std::printf("configuration and the install plan\n");
    ok(cli(root, {"tenant", "add", "ourorg", "--custody", "host", "--profile", "tiny"}) == 0,
       "tenant add: an organization whose database this station holds");
    ok(cli(root, {"tenant", "add", "neighbour"}) == 0, "tenant add: another organization, websites only");
    ok(cli(root, {"tenant", "add", "ourorg"}) != 0, "the same name twice is refused");
    ok(cli(root, {"site", "add", "ourorg/www", "OurOrg.example", "www.ourorg.example"}) == 0,
       "site add, with two domains (case folded)");
    ok(cli(root, {"site", "add", "neighbour/www", "ourorg.example"}) != 0,
       "a domain another organization's site serves is refused");
    ok(cli(root, {"site", "add", "neighbour/www", "neighbour.example"}) == 0, "the neighbour's own site");

    const Layout L{root};
    Config c;
    std::string err;
    ok(load(L, c, err) && c.tenants.size() == 2, "station.json reads back");
    Tenant* t = find_tenant(c, "ourorg");
    ok(t && t->port == 47734 && find_tenant(c, "neighbour")->port == 47736,
       "each organization gets its own sync port, a share port apart");
    ok(t && t->admit == "room" && t->custody == "host", "custody host, admitting by the room (Q158)");

    const std::string unit = unit_template();
    ok(unit.find("User=hormiga-%i") != std::string::npos && unit.find("ProtectSystem=strict") != std::string::npos &&
           unit.find("ReadWritePaths=/var/lib/voidhormiga/%i") != std::string::npos &&
           unit.find("Type=notify") != std::string::npos,
       "the unit: one user per organization, read-only system, its own folder writable, notify");
    const std::string drop = unit_dropin(*t, *profile_named("tiny"));
    ok(drop.find("MemoryMax=128M") != std::string::npos && drop.find("HORMIGA_SYNC_PORT=47734") != std::string::npos &&
           drop.find("Nice=10") != std::string::npos,
       "the tiny profile's limits and the port reach systemd");

    const std::string caddy = caddy_file(L, c);
    ok(caddy.find("ourorg.example, www.ourorg.example {") != std::string::npos &&
           caddy.find("neighbour.example {") != std::string::npos &&
           caddy.find("ourorg/www/current") != std::string::npos,
       "Caddy serves each site's current release, by its domains");
    ok(caddy.find("Strict-Transport-Security") != std::string::npos &&
           caddy.find("frame-ancestors 'self'") != std::string::npos && caddy.find("-Server") != std::string::npos,
       "every site gets HSTS and a CSP no Hormiga page trips over, and no Server header (review D)");
    ok(unit.find("SystemCallFilter=@system-service") != std::string::npos &&
           unit.find("MemoryDenyWriteExecute=yes") != std::string::npos &&
           unit.find("ProtectProc=invisible") != std::string::npos,
       "the unit filters system calls and forbids writable code (review D)");

    const auto steps = install_plan(L, c, true);
    bool person = false, user = false, enable_neighbour = false;
    for (const auto& s : steps) {
        if (s.needs_person && s.what.find("ourorg") != std::string::npos) person = true;
        for (const auto& cmd : s.commands) {
            if (cmd.find("useradd") != std::string::npos && cmd.find("hormiga-ourorg") != std::string::npos) user = true;
            if (cmd.find("enable voidhormiga@neighbour") != std::string::npos) enable_neighbour = true;
        }
    }
    ok(person, "holding a database is marked as a person's decision (Q148)");
    ok(user, "each organization gets its own system user");
    ok(!enable_neighbour, "a websites-only organization gets no sync service at all");
    { // the same station on Windows (2026-12-18): a service per organization that holds a database
        const auto win = install_plan_windows(L, c, "C:\\Program Files\\Void Hormiga\\voidhormiga-cli.exe");
        bool w_person = false, w_create = false, w_neighbour = false, w_sid = false, w_acl = false, w_restart = false;
        for (const auto& s : win) {
            if (s.needs_person && s.what.find("ourorg") != std::string::npos) w_person = true;
            for (const auto& cmd : s.commands) {
                if (cmd.find("sc.exe create voidhormiga-ourorg") != std::string::npos &&
                    cmd.find("--service voidhormiga-ourorg") != std::string::npos &&
                    cmd.find("LocalService") != std::string::npos)
                    w_create = true;
                if (cmd.find("voidhormiga-neighbour") != std::string::npos) w_neighbour = true;
                if (cmd.find("sidtype voidhormiga-ourorg unrestricted") != std::string::npos) w_sid = true;
                if (cmd.find("NT SERVICE\\voidhormiga-ourorg") != std::string::npos &&
                    cmd.find(fs::path(L.tenant_dir("ourorg")).make_preferred().string()) != std::string::npos)
                    w_acl = true;
                if (cmd.find("failure voidhormiga-ourorg") != std::string::npos) w_restart = true;
            }
        }
        ok(w_person, "Windows: holding a database is a person's decision there too (Q148)");
        ok(w_create, "Windows: the organization is a service running as LocalService");
        ok(w_sid && w_acl, "Windows: its own service SID, let into its own folder only");
        ok(w_restart, "Windows: the Service Control Manager restarts it on failure");
        ok(!w_neighbour, "Windows: a websites-only organization gets no service");
        ok(cli(root, {"plan", "--for", "windows"}) == 0 && cli(root, {"plan", "--for", "mac"}) != 0,
           "plan --for windows reads the Windows plan from any machine; an unknown machine is refused");
    }
    ok(cli(root, {"plan"}) == 0, "plan --json runs and changes nothing");
    ok(!fs::exists(L.systemd()), "plan wrote no unit");

    ok(cli(root, {"set", "tenant.ourorg.profile", "enormous"}) != 0, "set validates before it writes");
    ok(cli(root, {"set", "site.ourorg/www.keep", "2"}) == 0, "set site.<t>/<s>.keep");
}

static void test_sites(const fs::path& root) {
    std::printf("hosting: releases, the swap, rollback, pruning\n");
    const Layout L{root};
    const fs::path src = root / "render";
    put(src / "index.html", "<h1>one</h1>");
    put(src / "events" / "index.html", "<h1>events</h1>");
    put(src / ".git" / "config", "[core]");
    std::error_code ec;
    fs::create_symlink(root / "etc" / "voidhormiga" / "station.json", src / "leak.json", ec);
    const bool linked = !ec;

    ok(cli(root, {"site", "publish", "ourorg/www", src.string()}) == 0, "publish a rendered folder");
    const fs::path cur = L.site_dir("ourorg", "www") / "current";
    ok(get(cur / "index.html") == "<h1>one</h1>" && get(cur / "events" / "index.html") == "<h1>events</h1>",
       "current serves the release, subfolders and all");
    ok(!fs::exists(cur / ".git"), "a repository's history is not published");
    if (linked)
        ok(!fs::exists(cur / "leak.json"), "a link in the folder is skipped, never followed into a public file");
    else
        std::printf("  (skipped: this system will not make a symlink, so the link check cannot run)\n");

    Config c;
    std::string err;
    load(L, c, err);
    Tenant& t = *find_tenant(c, "ourorg");
    Site& s = *find_site(t, "www");
    const std::string first = current_release(L, t, s);
    ok(!first.empty(), "the release is named and recorded");

    put(src / "index.html", "<h1>two</h1>");
    ok(cli(root, {"site", "publish", "ourorg/www", src.string()}) == 0, "publish again");
    ok(get(cur / "index.html") == "<h1>two</h1>", "the new release is what is served");
    ok(cli(root, {"site", "rollback", "ourorg/www"}) == 0 && get(cur / "index.html") == "<h1>one</h1>",
       "rollback serves the previous release again");
    ok(current_release(L, t, s) == first, "and says so");
    ok(cli(root, {"site", "rollback", "ourorg/www"}) != 0, "there is nothing older than the oldest");

    for (int i = 3; i <= 5; ++i) {
        put(src / "index.html", "<h1>" + std::to_string(i) + "</h1>");
        cli(root, {"site", "publish", "ourorg/www", src.string()});
    }
    ok(releases(L, t, s).size() == 2, "keep 2: older releases are pruned");
    ok(get(cur / "index.html") == "<h1>5</h1>", "and the newest is served");

    ok(cli(root, {"site", "publish", "ourorg/www", (root / "nothing-here").string()}) != 0,
       "publishing a folder that does not exist is refused");
    ok(cli(root, {"site", "publish", "neighbour/www", src.string()}) == 0 &&
           get(L.site_dir("neighbour", "www") / "current" / "index.html") == "<h1>5</h1>",
       "another organization's site lives in its own folder");
}

static void test_doctor(const fs::path& root) {
    std::printf("the doctor\n");
    const Layout L{root};
    Config c;
    std::string err;
    load(L, c, err);
    const auto checks = doctor(L, c);
    auto find = [&](const std::string& id) -> const Check* {
        for (const auto& k : checks)
            if (k.id == id) return &k;
        return nullptr;
    };
    ok(find("config") && find("config")->ok, "the configuration is found");
    ok(find("ourorg/www.release") && find("ourorg/www.release")->ok, "a published site is seen as serving");
    const Check* db = find("ourorg.database");
    ok(db && !db->ok && db->fix.find("server adopt ourorg") != std::string::npos,
       "a station holding no database yet says so, with the command that fixes it");
    bool every_fix = true;
    for (const auto& k : checks)
        if (!k.ok && k.fix.empty()) every_fix = false;
    ok(every_fix, "every failing check carries a fix");

    RunTarget none = [&] {
        std::vector<std::string> w = {"server", "run", "--root", root.string()};
        std::vector<char*> a;
        for (auto& s : w) a.push_back(s.data());
        return run_target((int)a.size(), a.data());
    }();
    ok(!none.ok && none.error.find("no database yet") != std::string::npos,
       "server run refuses, and says why, until the database is here");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("station smoke\n");
    const fs::path root = fs::temp_directory_path() / "hormiga_station_smoke";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    test_names();
    test_config_and_plan(root);
    test_sites(root);
    test_doctor(root);
    fs::remove_all(root, ec);
    std::printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
