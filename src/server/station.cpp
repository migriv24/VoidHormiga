/* server/station.cpp — see station.hpp. */
#include "server/station.hpp"

#include "server/device_probe.hpp"

#include "json.hpp"

#ifdef _WIN32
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

/* ── profiles ─────────────────────────────────────────────────────────────── */

/* The numbers are a starting point, argued in plans/internet-and-trust
 * §4 from Syncthing's defaults (nice 9, I/O best-effort 5) and from what one
 * process holding one replica costs. Memory is systemd's to enforce, so a
 * tenant that misbehaves is slowed (MemoryHigh) and then stopped (MemoryMax)
 * without touching its neighbours. */
const std::vector<Profile>& profiles() {
    static const std::vector<Profile> p = {
        {"tiny", "a Raspberry Pi or an old laptop; a club of a few people", "96M", "128M", 8, 8, 25, 10, 7,
         2048, 4096, 100},
        {"small", "a home mini PC or a small VPS; most organizations", "192M", "256M", 32, 32, 50, 5, 4, 8192,
         16384, 500},
        {"large", "a VPS for a large organization", "768M", "1G", 256, 128, 100, 0, 4, 65536, 131072, 4096},
    };
    return p;
}

const Profile* profile_named(const std::string& name) {
    for (const auto& p : profiles())
        if (p.name == name) return &p;
    return nullptr;
}

/* ── layout ───────────────────────────────────────────────────────────────── */

namespace {
fs::path under(const fs::path& root, const char* abs) {
    return root.empty() ? fs::path(abs) : root / fs::path(abs).relative_path();
}
}  // namespace

/* On Windows the real filesystem is %ProgramData%\voidhormiga (2026-12-18):
 * "/etc/voidhormiga" there is C:\etc, which no Windows machine has. Under a
 * --root the layout is the Linux one on every machine, so a test reads the
 * same tree everywhere. */
#ifdef _WIN32
namespace {
fs::path windows_home() {
    const char* pd = std::getenv("ProgramData");
    return fs::path(pd && *pd ? pd : "C:\\ProgramData") / "voidhormiga";
}
}  // namespace
#define HZ_WIN(sub) \
    if (root.empty()) return windows_home() / sub
#else
#define HZ_WIN(sub)
#endif

fs::path Layout::etc() const {
#ifdef _WIN32
    if (root.empty()) return windows_home();
#endif
    return under(root, "/etc/voidhormiga");
}
fs::path Layout::state() const { HZ_WIN("state"); return under(root, "/var/lib/voidhormiga"); }
fs::path Layout::www() const { HZ_WIN("www"); return under(root, "/var/www/voidhormiga"); }
fs::path Layout::opt() const { HZ_WIN("bin"); return under(root, "/opt/voidhormiga"); }
fs::path Layout::systemd() const { HZ_WIN("systemd"); return under(root, "/etc/systemd/system"); }
fs::path Layout::caddy() const { HZ_WIN("caddy"); return under(root, "/etc/caddy"); }
#undef HZ_WIN

/* ── names: everything that reaches a shell or a path is checked here ─────── */

bool valid_name(const std::string& s) {
    if (s.empty() || s.size() > 32) return false;
    if (!((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= '0' && s[0] <= '9'))) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    return true;
}

bool valid_domain(const std::string& s) {
    if (s.empty() || s.size() > 253 || s.find('.') == std::string::npos) return false;
    if (s.front() == '.' || s.back() == '.' || s.front() == '-') return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.')) return false;
    return s.find("..") == std::string::npos;
}

bool valid_endpoint(const std::string& s) {
    /* "host:port" or "[v6]:port". It reaches a unit file and a dial, never a
     * shell, but a hand-edited station.json is checked as strictly as a verb. */
    const auto colon = s.rfind(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 >= s.size() || s.size() > 260) return false;
    const std::string host = s.substr(0, colon), port = s.substr(colon + 1);
    if (port.size() > 5 || port.find_first_not_of("0123456789") != std::string::npos) return false;
    const int n = std::atoi(port.c_str());
    if (n < 1 || n > 65535) return false;
    if (host.front() == '[') {
        if (host.size() < 3 || host.back() != ']') return false;
        return host.find_first_not_of("0123456789abcdefABCDEF:.", 1) == host.size() - 1;
    }
    for (char c : host)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.'))
            return false;
    return true;
}

/* ── config ───────────────────────────────────────────────────────────────── */

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool write_atomic(const fs::path& p, const std::string& text, std::string& error) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    const fs::path tmp = p.string() + ".writing";
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        o << text;
        o.close(); // a full disk shows on the last flush: seen here, before the rename puts a short file in place
        if (!o) {
            error = "cannot write " + tmp.string();
            return false;
        }
    }
    fs::rename(tmp, p, ec);
    if (ec) {
        /* Never remove the destination to make room (station review B6): the
         * file that is there is the last good one. Leave the new one beside
         * it and say where. */
        error = "cannot replace " + p.string() + " (" + ec.message() + "); the new copy is " + tmp.string();
        return false;
    }
    return true;
}

}  // namespace

std::string to_json(const Config& c) {
    json j;
    j["format"] = c.format;
    j["domain"] = c.domain;
    j["default_profile"] = c.default_profile;
    j["tenants"] = json::array();
    for (const auto& t : c.tenants) {
        json jt{{"name", t.name}, {"port", t.port}, {"profile", t.profile}, {"custody", t.custody},
                {"state", t.state}, {"admit", t.admit}, {"sites", json::array()}};
        for (const auto& s : t.sites) jt["sites"].push_back({{"name", s.name}, {"domains", s.domains}, {"keep", s.keep}});
        j["tenants"].push_back(jt);
    }
    const Reticulum& r = c.reticulum;
    if (r.port > 0 || !r.entry_points.empty() || r.open || r.transit_rate > 0 || r.transit_month > 0)
        j["reticulum"] = {{"port", r.port}, {"open", r.open}, {"entry_points", r.entry_points},
                          {"transit_bytes_per_second", r.transit_rate}, {"transit_bytes_per_month", r.transit_month}};
    return j.dump(2) + "\n";
}

bool from_json(const std::string& text, Config& out, std::string& error) {
    out = Config{};
    json j = json::parse(text, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        error = "station.json is not a JSON object";
        return false;
    }
    try {
        out.format = j.value("format", 1);
        out.domain = j.value("domain", std::string());
        out.default_profile = j.value("default_profile", std::string("small"));
        if (j.contains("tenants"))
            for (const auto& jt : j["tenants"]) {
                Tenant t;
                t.name = jt.value("name", std::string());
                t.port = jt.value("port", 0);
                t.profile = jt.value("profile", out.default_profile);
                t.custody = jt.value("custody", std::string("none"));
                t.state = jt.value("state", std::string());
                t.admit = jt.value("admit", std::string("room"));
                if (jt.contains("sites"))
                    for (const auto& js : jt["sites"]) {
                        Site s;
                        s.name = js.value("name", std::string());
                        s.keep = js.value("keep", 5);
                        if (js.contains("domains"))
                            for (const auto& d : js["domains"]) s.domains.push_back(d.get<std::string>());
                        t.sites.push_back(std::move(s));
                    }
                out.tenants.push_back(std::move(t));
            }
        if (j.contains("reticulum") && j["reticulum"].is_object()) {
            const json& jr = j["reticulum"];
            out.reticulum.port = jr.value("port", 0);
            out.reticulum.open = jr.value("open", false);
            out.reticulum.transit_rate = jr.value("transit_bytes_per_second", 0.0);
            out.reticulum.transit_month = jr.value("transit_bytes_per_month", (std::uint64_t)0);
            if (jr.contains("entry_points"))
                for (const auto& e : jr["entry_points"]) out.reticulum.entry_points.push_back(e.get<std::string>());
        }
    } catch (const std::exception& e) {
        error = std::string("station.json: ") + e.what();
        return false;
    }
    /* A hand edit is allowed (it is a person's file), so everything that
     * reaches a shell, a path or Caddy is checked again on the way in. */
    const Reticulum& r = out.reticulum;
    if (r.port < 0 || r.port > 65535) return error = "station.json: reticulum.port out of range", false;
    if (r.transit_rate < 0) return error = "station.json: reticulum.transit_bytes_per_second is negative", false;
    for (const auto& e : r.entry_points)
        if (!valid_endpoint(e)) return error = "station.json: \"" + e + "\" is not host:port", false;
    for (const auto& t : out.tenants) {
        if (r.port > 0 && t.port == r.port)
            return error = "station.json: tenant " + t.name + " and reticulum.port share a port", false;
        if (!valid_name(t.name)) return error = "station.json: tenant name \"" + t.name + "\" is not [a-z0-9-]", false;
        if (!profile_named(t.profile)) return error = "station.json: tenant " + t.name + " has no profile " + t.profile, false;
        if (t.custody != "host" && t.custody != "none" && t.custody != "blind")
            return error = "station.json: tenant " + t.name + " custody must be host, none or blind", false;
        if (t.admit != "room" && t.admit != "registry")
            return error = "station.json: tenant " + t.name + " admit must be room or registry", false;
        if (t.port < 0 || t.port > 65535) return error = "station.json: tenant " + t.name + " port out of range", false;
        for (const auto& s : t.sites) {
            if (!valid_name(s.name)) return error = "station.json: site name \"" + s.name + "\" is not [a-z0-9-]", false;
            for (const auto& d : s.domains)
                if (!valid_domain(d)) return error = "station.json: \"" + d + "\" is not a domain name", false;
        }
    }
    return true;
}

bool load(const Layout& L, Config& out, std::string& error) {
    std::error_code ec;
    if (!fs::exists(L.config_file(), ec)) {
        out = Config{};
        return true;
    }
    return from_json(slurp(L.config_file()), out, error);
}

bool save(const Layout& L, const Config& c, std::string& error) {
    return write_atomic(L.config_file(), to_json(c), error);
}

Tenant* find_tenant(Config& c, const std::string& name) {
    for (auto& t : c.tenants)
        if (t.name == name) return &t;
    return nullptr;
}

Site* find_site(Tenant& t, const std::string& name) {
    for (auto& s : t.sites)
        if (s.name == name) return &s;
    return nullptr;
}

int next_port(const Config& c) {
    for (int p = 47734;; p += 2) {
        bool used = false;
        for (const auto& t : c.tenants) used = used || t.port == p;
        if (!used) return p;
    }
}

/* ── what install writes ──────────────────────────────────────────────────── */

std::string unit_template() {
    /* One unit per tenant, one OS user per tenant (plans/internet-and-trust §5:
     * two organizations on one machine are kept apart by the operating
     * system, not only by us). Everything the hardening list can switch off,
     * is: the process needs its own folder, the network, and nothing else. */
    return R"(# written by voidhormiga-cli server install; change station.json, not this file
[Unit]
Description=Hormiga station: %i
Documentation=file:///opt/voidhormiga/current/okf/concepts/platform/station.md
After=network-online.target
Wants=network-online.target

[Service]
Type=notify
NotifyAccess=main
User=hormiga-%i
Group=hormiga-%i
Environment=HORMIGA_PROFILE_DIR=/var/lib/voidhormiga/%i/profile
WorkingDirectory=/var/lib/voidhormiga/%i
ExecStart=/opt/voidhormiga/current/voidhormiga-cli server run --tenant %i
Restart=on-failure
RestartSec=5
WatchdogSec=60
TimeoutStopSec=30
UMask=0077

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
ReadWritePaths=/var/lib/voidhormiga/%i
ReadOnlyPaths=/etc/voidhormiga

[Install]
WantedBy=multi-user.target
)";
}

std::string unit_dropin(const Tenant& t, const Profile& p) {
    std::ostringstream o;
    o << "# written by voidhormiga-cli server install: profile " << p.name << " (" << p.for_whom << ")\n"
      << "[Service]\n"
      << "Environment=HORMIGA_SYNC_PORT=" << t.port << "\n"
      << "Environment=HORMIGA_HANDSHAKES=" << p.handshakes << "\n"
      << "Environment=HORMIGA_LINKS=" << p.links << "\n"
      << "MemoryHigh=" << p.memory_high << "\n"
      << "MemoryMax=" << p.memory_max << "\n"
      << "CPUWeight=" << p.cpu_weight << "\n"
      << "Nice=" << p.nice << "\n"
      << "IOSchedulingClass=best-effort\n"
      << "IOSchedulingPriority=" << p.io_priority << "\n"
      << "TasksMax=" << (p.links + p.handshakes + 32) << "\n";
    return o.str();
}

std::string caddy_file(const Layout& L, const Config& c) {
    std::ostringstream o;
    o << "# written by voidhormiga-cli server; change station.json, not this file\n";
    for (const auto& t : c.tenants)
        for (const auto& s : t.sites) {
            if (s.domains.empty()) continue;
            o << "\n# " << t.name << "/" << s.name << "\n";
            for (std::size_t i = 0; i < s.domains.size(); ++i) o << (i ? ", " : "") << s.domains[i];
            o << " {\n"
              << "\troot * " << (L.site_dir(t.name, s.name) / "current").generic_string() << "\n"
              << "\tfile_server\n"
              << "\tencode zstd gzip\n"
              << "\theader {\n"
              << "\t\tX-Content-Type-Options nosniff\n"
              << "\t\tReferrer-Policy strict-origin-when-cross-origin\n"
              << "\t\tX-Frame-Options SAMEORIGIN\n"
              /* 2026-12-08 (security review D): HTTPS for a year once seen, no
               * subdomains (they may not be ours) and no preload list (hard
               * to leave). The CSP restricts only what no Hormiga page uses:
               * plugins, a changed base URL, being framed by another site. */
              << "\t\tStrict-Transport-Security \"max-age=31536000\"\n"
              << "\t\tContent-Security-Policy \"object-src 'none'; base-uri 'self'; frame-ancestors 'self'\"\n"
              << "\t\t-Server\n"
              << "\t}\n"
              << "}\n";
        }
    return o.str();
}

namespace {
std::string q(const std::string& s) {  // single-quoted for /bin/sh
    std::string o = "'";
    for (char ch : s) o += ch == '\'' ? std::string("'\\''") : std::string(1, ch);
    return o + "'";
}
}  // namespace

std::string shell_quote(const std::string& s) { return q(s); }
bool write_file_atomic(const fs::path& p, const std::string& text, std::string& error) {
    return write_atomic(p, text, error);
}

std::vector<Step> install_plan(const Layout& L, const Config& c, bool apt) {
    std::vector<Step> steps;
    const std::string etc = L.etc().generic_string(), st = L.state().generic_string(), www = L.www().generic_string();

    Step pk{"packages: Caddy serves the websites and fetches their certificates", {}, {}, false};
    /* libgl1 only until the server build has no window library linked in
     * (station review B5): without it the binary does not load at all. */
    if (apt)
        pk.commands.push_back("apt-get install -y caddy libgl1");
    else
        pk.what += " (--no-apt: install caddy and libgl1 yourself)";
    steps.push_back(pk);

    steps.push_back({"folders: configuration, state (private), websites (public)",
                     {"mkdir -p " + q(etc) + " " + q(st) + " " + q(www),
                      "chmod 0755 " + q(etc) + " " + q(www), "chmod 0711 " + q(st)},
                     {},
                     false});
    steps.push_back({"the service template, one instance per organization",
                     {},
                     {{L.systemd() / "voidhormiga@.service", unit_template()}},
                     false});

    for (const auto& t : c.tenants) {
        const Profile* p = profile_named(t.profile);
        if (!p) continue;
        const std::string user = "hormiga-" + t.name, dir = L.tenant_dir(t.name).generic_string(),
                          web = (L.www() / t.name).generic_string();
        Step s{"organization " + t.name + ": its own user, folder and limits (" + p->name + ")",
               {"id -u " + user + " >/dev/null 2>&1 || useradd --system --user-group --home-dir " + q(dir) +
                    " --shell /usr/sbin/nologin " + user,
                "mkdir -p " + q(dir) + " " + q(web), "chown -R " + user + ":" + user + " " + q(dir),
                "chmod 0700 " + q(dir), "chmod 0755 " + q(web)},
               {{L.systemd() / ("voidhormiga@" + t.name + ".service.d") / "profile.conf", unit_dropin(t, *p)}},
               false};
        if (t.custody == "host") {
            s.what += "; this machine HOLDS its database";
            s.needs_person = true;  // Q148: custody is a person's decision
            s.commands.push_back("systemctl daemon-reload");
            s.commands.push_back("systemctl enable voidhormiga@" + t.name);
            // started once its database is here (server guide, "Bringing the database")
            if (!t.state.empty())
                s.commands.push_back("if [ -f " + q(t.state) + " ]; then systemctl restart voidhormiga@" + t.name +
                                     "; fi");
        }
        steps.push_back(s);
    }

    /* An ABSOLUTE import: Caddy reads a relative one against its working
     * directory, which is not /etc/caddy under every service manager. */
    const std::string conf_d = (L.caddy() / "conf.d").generic_string(), imp = "import " + conf_d + "/*.caddy",
                      caddyfile = (L.caddy() / "Caddyfile").generic_string();
    steps.push_back({"Caddy: every site's domains, served from its current release",
                     {"mkdir -p " + q(conf_d),
                      "grep -qsF " + q(imp) + " " + q(caddyfile) + " || printf '\\n%s\\n' " + q(imp) + " >> " +
                          q(caddyfile),
                      "systemctl reload caddy || systemctl restart caddy"},
                     {{L.caddy() / "conf.d" / "voidhormiga.caddy", caddy_file(L, c)}},
                     false});

    if (c.reticulum.port > 0)
        steps.push_back({"the Reticulum transit on port " + std::to_string(c.reticulum.port) +
                             (c.reticulum.open ? ", open to the internet: an entry point for anyone"
                                               : ", for this station's organizations only (loopback)"),
                         {"systemctl daemon-reload", "systemctl enable voidhormiga-transit",
                          "systemctl restart voidhormiga-transit"},
                         {{L.systemd() / "voidhormiga-transit.service", transit_unit()}},
                         false});

    Step fw{"firewall (only if ufw is on): the web, and each organization's sync port", {}, {}, false};
    std::string ports = "ufw allow 80,443/tcp";
    for (const auto& t : c.tenants)
        if (t.custody == "host" && t.port > 0) ports += " && ufw allow " + std::to_string(t.port) + "/tcp";
    if (c.reticulum.port > 0 && c.reticulum.open) ports += " && ufw allow " + std::to_string(c.reticulum.port) + "/tcp";
    fw.commands.push_back("if ufw status 2>/dev/null | grep -q 'Status: active'; then " + ports + "; fi");
    steps.push_back(fw);
    return steps;
}

/* ── sites ────────────────────────────────────────────────────────────────── */

std::vector<std::string> releases(const Layout& L, const Tenant& t, const Site& s) {
    std::vector<std::string> out;
    std::error_code ec;
    const fs::path dir = L.site_dir(t.name, s.name) / "releases";
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (e.is_directory(ec) && !e.is_symlink(ec)) out.push_back(e.path().filename().string());
    std::sort(out.begin(), out.end());  // names are UTC timestamps: sorted is oldest first
    return out;
}

std::string current_release(const Layout& L, const Tenant& t, const Site& s) {
    const std::string marker = slurp(L.site_dir(t.name, s.name) / "current.txt");
    std::string name = marker.substr(0, marker.find_first_of("\r\n"));
    return valid_name(name) || (!name.empty() && name.find_first_not_of("0123456789-") == std::string::npos) ? name
                                                                                                              : "";
}

namespace {

std::string release_name(const Layout& L, const Tenant& t, const Site& s) {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &now);
#else
    gmtime_r(&now, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%d-%H%M%S", &tm);
    std::string name = buf;
    std::error_code ec;
    // two publishes in one second: -02, -03 ... (two digits, so sorted is still oldest first)
    for (int n = 2; fs::exists(L.site_dir(t.name, s.name) / "releases" / name, ec) && n < 100; ++n)
        name = std::string(buf) + (n < 10 ? "-0" : "-") + std::to_string(n);
    return name;
}

/* Point `current` at a release. On POSIX: a new symlink renamed over the old
 * one, which is atomic, so a visitor is served the old site or the new one and
 * never half of each. Where a symlink cannot be made (Windows without
 * developer mode) `current` is a copy, swapped by two renames. */
bool make_current(const fs::path& site, const std::string& release, std::string& error) {
    std::error_code ec;
    const fs::path cur = site / "current";
    const fs::path tmp = site / ("current.next");
    fs::remove_all(tmp, ec);
    ec.clear();
    fs::create_directory_symlink(fs::path("releases") / release, tmp, ec);
    if (!ec) {
        fs::rename(tmp, cur, ec);
        if (ec) {
            /* A `current` that is a real folder (left by the fallback) cannot
             * be replaced by a rename on POSIX; move it aside first. */
            std::error_code e2;
            const fs::path old = site / "current.old";
            fs::remove_all(old, e2);
            fs::rename(cur, old, e2);
            fs::rename(tmp, cur, ec);
            fs::remove_all(old, e2);
        }
    } else {
        ec.clear();
        fs::copy(site / "releases" / release, tmp, fs::copy_options::recursive, ec);
        if (ec) return error = "cannot stage the release: " + ec.message(), false;
        const fs::path old = site / "current.old";
        std::error_code e2;
        fs::remove_all(old, e2);
        if (fs::exists(cur, e2)) fs::rename(cur, old, ec);
        if (!ec) fs::rename(tmp, cur, ec);
        fs::remove_all(old, e2);
    }
    if (ec) return error = "cannot switch the site to " + release + ": " + ec.message(), false;
    std::string werr;
    if (!write_atomic(site / "current.txt", release + "\n", werr)) return error = werr, false;
    return true;
}

}  // namespace

PublishResult publish(const Layout& L, const Tenant& t, const Site& s, const fs::path& from) {
    PublishResult r;
    std::error_code ec;
    if (!fs::is_directory(from, ec)) return r.error = "nothing to publish: " + from.string() + " is not a folder", r;
    const Profile* p = profile_named(t.profile);
    const std::uint64_t quota = (std::uint64_t)(p ? p->site_quota_mb : 500) * 1024 * 1024;

    /* Look first, copy second: a release over the quota is refused before a
     * byte is written, so a full disk never holds half a site. */
    struct Item {
        fs::path rel;
        bool dir;
    };
    std::vector<Item> items;
    for (fs::recursive_directory_iterator it(from, fs::directory_options::none, ec), end; !ec && it != end;
         it.increment(ec)) {
        const fs::path rel = fs::relative(it->path(), from, ec);
        if (it->is_symlink(ec)) {
            r.skipped.push_back(rel.generic_string() + " (a link: never followed)");
            if (it->is_directory(ec)) it.disable_recursion_pending();
            continue;
        }
        if (it->is_directory(ec)) {
            if (rel.filename() == ".git") {
                it.disable_recursion_pending();
                r.skipped.push_back(rel.generic_string() + " (a repository's history is not part of a site)");
                continue;
            }
            items.push_back({rel, true});
        } else if (it->is_regular_file(ec)) {
            r.bytes += (std::uint64_t)it->file_size(ec);
            ++r.files;
            items.push_back({rel, false});
        } else {
            r.skipped.push_back(rel.generic_string() + " (not a file)");
        }
    }
    if (ec) return r.error = "cannot read " + from.string() + ": " + ec.message(), r;
    if (r.files == 0) return r.error = from.string() + " holds no files", r;
    if (r.bytes > quota)
        return r.error = "the release is " + std::to_string(r.bytes / (1024 * 1024)) + " MB; profile " +
                         (p ? p->name : std::string("?")) + " allows " + std::to_string(quota / (1024 * 1024)) +
                         " MB per site (change it: voidhormiga-cli server set tenant." + t.name + ".profile large)",
               r;

    const fs::path site = L.site_dir(t.name, s.name);
    r.release = release_name(L, t, s);
    const fs::path dst = site / "releases" / r.release;
    fs::create_directories(dst, ec);
    if (ec) return r.error = "cannot create " + dst.string() + ": " + ec.message(), r;
    for (const auto& item : items) {
        const fs::path out = dst / item.rel;
        if (item.dir)
            fs::create_directories(out, ec);
        else
            fs::copy_file(from / item.rel, out, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            std::error_code e2;
            fs::remove_all(dst, e2);
            return r.error = "cannot copy " + item.rel.generic_string() + ": " + ec.message(), r;
        }
    }
    if (!make_current(site, r.release, r.error)) return r;

    // prune: keep the newest `keep`, and always the one being served
    const auto all = releases(L, t, s);
    const std::size_t keep = (std::size_t)std::max(1, s.keep);
    for (std::size_t i = 0; i + keep < all.size(); ++i) {
        if (all[i] == r.release) continue;
        fs::remove_all(site / "releases" / all[i], ec);
        if (!ec) r.pruned.push_back(all[i]);
    }
    r.ok = true;
    return r;
}

bool rollback(const Layout& L, const Tenant& t, const Site& s, std::string& now_current, std::string& error) {
    const auto all = releases(L, t, s);
    const std::string cur = current_release(L, t, s);
    auto it = std::find(all.begin(), all.end(), cur);
    if (it == all.end() || it == all.begin()) {
        error = all.size() < 2 ? "there is no earlier release to go back to"
                               : "the current release is the oldest one kept";
        return false;
    }
    now_current = *(it - 1);
    return make_current(L.site_dir(t.name, s.name), now_current, error);
}

/* ── systemd notify ───────────────────────────────────────────────────────── */

void notify(const std::string& line) {
#ifndef _WIN32
    const char* path = std::getenv("NOTIFY_SOCKET");
    if (!path || !*path) return;
    sockaddr_un a{};
    a.sun_family = AF_UNIX;
    std::string p = path;
    if (p.size() >= sizeof a.sun_path) return;
    std::memcpy(a.sun_path, p.data(), p.size());
    socklen_t len = (socklen_t)(offsetof(sockaddr_un, sun_path) + p.size());
    if (p[0] == '@') a.sun_path[0] = '\0';  // the abstract namespace
    else ++len;
    const int s = ::socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0) return;
    ::sendto(s, line.data(), line.size(), 0, (const sockaddr*)&a, len);
    ::close(s);
#else
    service_report(line); // the Service Control Manager, when this process is a service
#endif
}

}  // namespace hormiga::station
