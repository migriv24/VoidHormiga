/* server/doctor.cpp — the station's doctor: what `server doctor` checks, on
 * the station and on the host under it. Split out of station.cpp on 2026-12-09
 * when the host checks (firewall, SSH, updates, stray ports) pushed it past
 * its length budget. */
#include "server/station.hpp"

#include "domain/reliability.hpp"

#ifdef _WIN32
#define hz_popen _popen
#define hz_pclose _pclose
#else
#include <netdb.h>
#include <sys/socket.h>
#define hz_popen popen
#define hz_pclose pclose
#endif

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace hormiga::station {

/* ── doctor ───────────────────────────────────────────────────────────────── */

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool on_linux() {
#ifdef __linux__
    return true;
#else
    return false;
#endif
}

std::string capture(const std::string& cmd) {
    std::string out;
    if (FILE* f = hz_popen(cmd.c_str(), "r")) {
        char buf[512];
        while (std::fgets(buf, sizeof buf, f)) out += buf;
        hz_pclose(f);
    }
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out;
}

bool resolves(const std::string& host) {
#ifndef _WIN32
    addrinfo hints{}, *res = nullptr;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) return false;
    freeaddrinfo(res);
    return true;
#else
    (void)host;
    return true;  // not checked on Windows: a station is Linux
#endif
}

int utc_offset_now(std::int64_t now) {
    const std::time_t t = std::time_t(now);
    std::tm g{};
#ifdef _WIN32
    gmtime_s(&g, &t);
#else
    gmtime_r(&t, &g);
#endif
    g.tm_isdst = -1;
    const std::time_t back = std::mktime(&g);
    return back == std::time_t(-1) ? 0 : int(std::int64_t(t) - std::int64_t(back));
}

}  // namespace

std::string tenant_reliability(const Layout& L, const Tenant& t, bool* reliable_out, std::string* tier_out) {
    namespace rel = hormiga::reliability;
    if (reliable_out) *reliable_out = false;
    if (tier_out) tier_out->clear();
    const fs::path f = L.tenant_dir(t.name) / "profile" / "reliability.json";
    std::error_code ec;
    if (!fs::exists(f, ec)) return {};
    rel::Ledger led;
    std::string why;
    if (!rel::from_json(slurp(f), led, &why)) return "its record is damaged (" + why + "); it starts again on the next start";
    const std::int64_t now = std::int64_t(std::time(nullptr));
    const rel::Measures m = rel::measure(led, now, utc_offset_now(now));
    const rel::Tier tr = rel::tier(m);
    if (reliable_out) *reliable_out = rel::reliable(tr);
    if (tier_out) *tier_out = rel::tier_name(tr);
    char line[96];
    std::snprintf(line, sizeof line, ", on %d%% of the last 30 days, %.1f hours between stops",
                  int(m.availability * 100 + 0.5), m.mtbf_hours);
    std::string out = std::string(rel::tier_name(tr)) + line;
    if (const std::string hb = rel::holding_back(m); !hb.empty()) out += "; held back by: " + hb;
    return out;
}

std::vector<Check> doctor(const Layout& L, const Config& c) {
    std::vector<Check> out;
    auto add = [&](std::string id, bool ok, std::string says, std::string fix = {}, bool warn = false) {
        out.push_back({std::move(id), ok, warn && !ok, std::move(says), ok ? std::string() : std::move(fix)});
    };
    std::error_code ec;
    add("config", fs::exists(L.config_file(), ec), "configuration at " + L.config_file().generic_string(),
        "voidhormiga-cli server tenant add <name> --custody host   (or: --custody none for websites only)");
    add("tenants", !c.tenants.empty(), std::to_string(c.tenants.size()) + " organization(s) on this station",
        "voidhormiga-cli server tenant add <name>", true);
    /* WHAT THE TRANSIT KEEPS (Q195, 2026-12-09: "it can't be too nosy"), said
     * as it is today, never as designed: Void Palabra builds microReticulum
     * with its disk stores off (paths and known destinations live in memory),
     * Reticulum's own log prints errors only, and transit.cpp writes
     * whole-station totals once a minute. Change this line only with them. */
    if (c.reticulum.port > 0)
        add("privacy.transit", true,
            "privacy: the transit relays sealed traffic for other people; it cannot read it, keeps where "
            "packets go only in memory, and logs only whole-station totals, never a person or a destination");

    for (const auto& t : c.tenants) {
        const std::string unit = "voidhormiga@" + t.name;
        if (t.custody == "host") {
            const bool have = !t.state.empty() && fs::exists(t.state, ec);
            add(t.name + ".database", have,
                t.name + ": database " + (t.state.empty() ? std::string("(not set)") : t.state),
                "bring it here (voidhormiga-cli server guide, \"Bringing the database\"), then: "
                "voidhormiga-cli server adopt " + t.name + " <the joined .miga>");
            /* MEASURED, NOT DECLARED (reliability.md): a warning, never a
             * failure. A laptop that serves while it is open is a server too;
             * members are told what they can count on, not refused. */
            {
                bool rel = false;
                std::string tier;
                const std::string says = tenant_reliability(L, t, &rel, &tier);
                if (!says.empty())
                    add(t.name + ".reliability", rel, t.name + ": reliability " + says,
                        "keep it on mains and awake (and see voidhormiga-cli reliability on this machine); members "
                        "in other places cannot sync while it is off",
                        true);
            }
            if (on_linux()) {
                const std::string st = capture("systemctl is-active " + unit + " 2>/dev/null");
                add(t.name + ".service", st == "active", t.name + ": service " + unit + " is " + (st.empty() ? "unknown" : st),
                    "sudo systemctl enable --now " + unit + "   then: journalctl -u " + unit + " -n 50");
            }
#ifdef _WIN32
            if (L.root.empty()) { // its Windows service (station_windows.cpp)
                const std::string svc = service_name(t.name), st = capture("sc.exe query " + svc + " 2>nul");
                const bool running = st.find("RUNNING") != std::string::npos;
                add(t.name + ".service", running,
                    t.name + ": service " + svc + (running ? " is running" : st.empty() ? " is not installed" : " is not running"),
                    st.empty() ? "voidhormiga-cli server install   (in an administrator terminal)"
                               : "sc.exe start " + svc + "   then, in Event Viewer: Windows Logs > System");
            }
#endif
        }
        for (const auto& s : t.sites) {
            const fs::path cur = L.site_dir(t.name, s.name) / "current";
            const bool live = fs::exists(cur / "index.html", ec);
            add(t.name + "/" + s.name + ".release", live,
                t.name + "/" + s.name + ": " +
                    (live ? "serving release " + current_release(L, t, s) : std::string("nothing published")),
                "voidhormiga-cli server site publish " + t.name + "/" + s.name + " <folder-with-index.html>");
            for (const auto& d : s.domains)
                add(t.name + "/" + s.name + ".dns." + d, resolves(d), d + " resolves",
                    "at the domain's registrar, add an A (and AAAA) record for " + d +
                        " pointing at this machine's public address",
                    true);
        }
    }

    const fs::space_info sp = fs::space(fs::exists(L.www(), ec) ? L.www() : L.root.empty() ? fs::path("/") : L.root, ec);
    if (!ec && sp.capacity > 0) {
        const double free_pct = 100.0 * (double)sp.available / (double)sp.capacity;
        char line[96];
        std::snprintf(line, sizeof line, "disk: %.0f%% free (%llu MB)", free_pct,
                      (unsigned long long)(sp.available / (1024 * 1024)));
        add("disk", free_pct >= 10.0, line,
            "free space: old releases go first (voidhormiga-cli server set site.<tenant>/<site>.keep 2)", free_pct >= 5.0);
    }

#ifdef _WIN32
    if (L.root.empty()) {
        const std::string want = caddy_file(L, c), have = slurp(L.caddy() / "voidhormiga.caddy");
        add("caddy.config", want == have, "Caddy's site list matches station.json",
            "voidhormiga-cli server install   (in an administrator terminal; then reload Caddy)");
    }
#endif
    if (on_linux() && L.root.empty()) {
        const bool caddy = !capture("command -v caddy 2>/dev/null").empty();
        add("caddy.installed", caddy, "Caddy is installed", "sudo apt-get install -y caddy");
        if (caddy) {
            const std::string st = capture("systemctl is-active caddy 2>/dev/null");
            add("caddy.running", st == "active", "Caddy is " + (st.empty() ? std::string("unknown") : st),
                "sudo systemctl enable --now caddy   then: journalctl -u caddy -n 50");
        }
        const std::string want = caddy_file(L, c), have = slurp(L.caddy() / "conf.d" / "voidhormiga.caddy");
        add("caddy.config", want == have, "Caddy's site list matches station.json",
            "sudo voidhormiga-cli server install   (rewrites it and reloads Caddy)");
        const std::string ntp = capture("timedatectl show -p NTPSynchronized --value 2>/dev/null");
        add("clock", ntp == "yes", "clock synchronized", "sudo timedatectl set-ntp true", true);

        /* ── THE MACHINE AROUND HORMIGA (security review D, 2026-12-08) ──────
         * On a fresh VPS what is attacked first is not Hormiga but the host:
         * SSH by password, a port nobody meant to open, a month of missed
         * security updates. Each check reads; none changes anything. Some need
         * root to read, and say so rather than guess. */
        const bool root = capture("id -u 2>/dev/null") == "0";
        const std::string ufw = capture("ufw status 2>/dev/null | head -n 1");
        if (ufw.empty())
            add("host.firewall", false,
                root ? "no firewall (ufw) found" : "firewall: not readable without sudo (run: sudo voidhormiga-cli server doctor)",
                "sudo apt-get install -y ufw && sudo ufw allow OpenSSH && sudo voidhormiga-cli server install && sudo ufw enable",
                true);
        else
            add("host.firewall", ufw.find("inactive") == std::string::npos && ufw.find("active") != std::string::npos,
                "firewall: " + ufw,
                "sudo ufw allow OpenSSH && sudo voidhormiga-cli server install && sudo ufw enable   (install adds "
                "Hormiga's ports only while ufw is on)");

        const std::string pw = capture("sshd -T 2>/dev/null | grep -i '^passwordauthentication ' | cut -d' ' -f2");
        if (!pw.empty() || root)
            add("host.ssh", pw == "no", "SSH password login: " + (pw.empty() ? std::string("unknown") : pw),
                "use keys, then set PasswordAuthentication no in /etc/ssh/sshd_config.d/ and: sudo systemctl reload ssh");
        else
            add("host.ssh", false, "SSH password login: not readable without sudo", "sudo voidhormiga-cli server doctor", true);

        const std::string uu = capture("systemctl is-enabled unattended-upgrades 2>/dev/null");
        const bool periodic =
            slurp("/etc/apt/apt.conf.d/20auto-upgrades").find("Unattended-Upgrade \"1\"") != std::string::npos;
        add("host.updates", uu == "enabled" && periodic,
            std::string("automatic security updates: ") + (uu == "enabled" && periodic ? "on" : "off"),
            "sudo apt-get install -y unattended-upgrades && sudo dpkg-reconfigure -plow unattended-upgrades", true);

        /* Ports open to more than this machine, against the ones the station
         * means to have: SSH, Caddy, each tenant's sync port and the transit. */
        std::set<int> meant = {22, 80, 443};
        for (const auto& t : c.tenants)
            if (t.port > 0) meant.insert(t.port);
        if (c.reticulum.port > 0) meant.insert(c.reticulum.port);
        std::string extra;
        std::istringstream ls(capture("ss -Htln 2>/dev/null | awk '{print $4}'"));
        for (std::string addr; std::getline(ls, addr);) {
            const auto colon = addr.rfind(':');
            if (colon == std::string::npos) continue;
            const std::string host = addr.substr(0, colon);
            if (host.rfind("127.", 0) == 0 || host == "[::1]" || host.find("%lo") != std::string::npos) continue;
            const int port = std::atoi(addr.c_str() + colon + 1);
            if (port > 0 && !meant.count(port) && extra.find(" " + std::to_string(port) + " ") == std::string::npos)
                extra += " " + std::to_string(port) + " ";
        }
        add("host.ports", extra.empty(),
            extra.empty() ? "listening ports: only the station's own" : "listening on ports the station did not open:" + extra,
            "find the program (sudo ss -tlnp), then stop it or keep it behind the firewall", true);
    }
    return out;
}

}  // namespace hormiga::station
