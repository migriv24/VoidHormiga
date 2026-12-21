/* server/station.hpp — `voidhormiga-cli server`: Hormiga on a machine that never
 * sleeps and has an address (okf/concepts/platform/station.md).
 *
 * A STATION DOES TWO JOBS, and they have different trust:
 *
 *   1. IT KEEPS AN ORGANIZATION'S DATABASE IN SYNC for members in other places.
 *      That is custody, so it is one organization per process, per OS user,
 *      per state folder, per port: the operating system keeps two organizations
 *      apart, not only our code (plans/internet-and-trust-2026-12-03.md §5).
 *
 *   2. IT HOSTS WEBSITES. A published site is public by definition, so one
 *      station can host the sites of many organizations without holding any of
 *      their data. Caddy serves them (TLS, certificates); Hormiga owns the
 *      folders, the releases and the swap. Hormiga never runs an
 *      internet-facing HTTP server of its own.
 *
 * An organization on a station is a TENANT: a name, a port, a profile (how much
 * of the machine it may use), a custody setting, and its sites.
 *
 * EVERY VERB IS FOR A PERSON AND AN AGENT ALIKE. Each prints what it will do;
 * each has `--json`; `plan` is `install` with nothing done; every doctor
 * failure carries the command that fixes it; and the steps a machine must not
 * take alone (custody, secrets, the short code, DNS) are refused without a
 * person. No secret is ever an argument.
 *
 * Nothing here needs a session or Void Core: like `update` and `report`, it is
 * a verb of the process, so it works when a database will not open. `server
 * run` is the one exception, and main() hands it to the session.
 */
#pragma once

#include <cstdint>
#include <atomic>
#include <filesystem>
#include <string>
#include <vector>

namespace hormiga::station {

/* ── how much of the machine a tenant may use ─────────────────────────────── */

struct Profile {
    std::string name;            // tiny | small | large
    std::string for_whom;        // in a person's words
    std::string memory_high;     // systemd MemoryHigh (reclaim pressure starts)
    std::string memory_max;      // systemd MemoryMax (the hard ceiling)
    int links = 0;               // member links at once
    int handshakes = 0;          // handshakes in flight
    int cpu_weight = 0;          // systemd CPUWeight
    int nice = 0;                // systemd Nice
    int io_priority = 0;         // systemd IOSchedulingPriority (0 best .. 7 idle)
    std::int64_t disk_soft_mb = 0;  // warn, prune, refuse new large files
    std::int64_t disk_hard_mb = 0;  // read-only for sync, refuse publishes
    int site_quota_mb = 0;       // largest release a site may publish
};
const std::vector<Profile>& profiles();
const Profile* profile_named(const std::string& name);

/* ── the configuration (station.json) ───────────────────────────────────────── */

struct Site {
    std::string name;                  // [a-z0-9-], unique within its tenant
    std::vector<std::string> domains;  // what Caddy answers for
    int keep = 5;                      // releases kept for rollback
};

struct Tenant {
    std::string name;                  // [a-z0-9-]{1,32}: user hormiga-<name>, unit voidhormiga@<name>
    int port = 0;                      // member sync (TCP)
    std::string profile = "small";
    /* "host": this station holds the database and keeps it in sync (Q148:
     * only on a station the organization runs for itself). "none": the
     * station only hosts this tenant's websites. "blind" is reserved for
     * seeding sealed objects it cannot open (Palabra's authored deltas). */
    std::string custody = "none";
    std::string state;                 // the database's state document, under the tenant's folder
    /* "registry": only devices in the station's members list may sync.
     * "room": any device that proves it holds the room key and is not marked
     * left (Q158). The room key is what actually admits a device today; the
     * registry is per device and is not synced, so a station that only knew
     * its own copy would refuse every member who joined elsewhere. */
    std::string admit = "room";
    std::vector<Site> sites;
};

/* The station on Reticulum (R3, plans/reticulum-everywhere-2026-12-07.md).
 * Palabra's node is one per process and every tenant is its own process, so
 * they cannot share a public port: ONE transit process (`server transit`,
 * unit voidhormiga-transit) is the station's Reticulum transport node. It
 * listens on `port`, on every interface when the port is open to the internet
 * (`open`) and on loopback otherwise, and dials the upstream entry points;
 * each tenant dials it on 127.0.0.1. Its ingress gate and transit meter apply
 * to everyone but the tenants beside it. */
struct Reticulum {
    int port = 0;                           // 0 = the station is not on Reticulum
    bool open = false;                      // forwarded or public: an entry point for anyone
    std::vector<std::string> entry_points;  // upstream "host:port" the transit dials
    double transit_rate = 0;                // bytes a second carried for others; 0 = no cap
    std::uint64_t transit_month = 0;        // bytes a month carried for others; 0 = no cap
};

struct Config {
    int format = 1;
    std::string domain;                // the station's own name, for members' station lines
    std::string default_profile = "small";
    std::vector<Tenant> tenants;
    Reticulum reticulum;
};

/* Where everything lives. On a real station these are the FHS paths; `--root
 * <dir>` (or HORMIGA_STATION_ROOT) puts all of them under one folder, which is
 * how the tests run and how somebody tries a station without root. */
struct Layout {
    std::filesystem::path root;        // "" = the real filesystem
    std::filesystem::path etc() const;      // /etc/voidhormiga
    std::filesystem::path state() const;    // /var/lib/voidhormiga
    std::filesystem::path www() const;      // /var/www/voidhormiga
    std::filesystem::path opt() const;      // /opt/voidhormiga
    std::filesystem::path systemd() const;  // /etc/systemd/system
    std::filesystem::path caddy() const;    // /etc/caddy
    std::filesystem::path config_file() const { return etc() / "station.json"; }
    std::filesystem::path tenant_dir(const std::string& t) const { return state() / t; }
    std::filesystem::path site_dir(const std::string& t, const std::string& s) const { return www() / t / s; }
};

bool valid_name(const std::string& s);    // [a-z0-9][a-z0-9-]{0,31}
bool valid_domain(const std::string& s);  // letters, digits, dots, hyphens; at least one dot
bool valid_endpoint(const std::string& s);  // host:port or [v6]:port

bool load(const Layout& L, Config& out, std::string& error);  // a missing file is an empty config
bool save(const Layout& L, const Config& c, std::string& error);
std::string to_json(const Config& c);
bool from_json(const std::string& text, Config& out, std::string& error);

Tenant* find_tenant(Config& c, const std::string& name);
Site* find_site(Tenant& t, const std::string& name);
int next_port(const Config& c);  // 47734, then every second port: a share port sits beside each

/* ── what install writes ────────────────────────────────────────────────────── */

std::string unit_template();                                   // voidhormiga@.service
std::string unit_dropin(const Tenant& t, const Profile& p);    // its limits, port, user
std::string caddy_file(const Layout& L, const Config& c);      // every tenant's sites

/* One step of an install: what it is, for a person, and the commands or files
 * that do it. `plan` prints these; `install` does them, in order. */
struct Step {
    std::string what;
    std::vector<std::string> commands;   // run with /bin/sh -c, each shown first
    std::vector<std::pair<std::filesystem::path, std::string>> files;  // written atomically
    bool needs_person = false;           // refused unless a person is at a terminal
};
std::vector<Step> install_plan(const Layout& L, const Config& c, bool apt);
/* The same on Windows (station_windows.cpp): one service per organization,
 * `exe` being the voidhormiga-cli.exe the services run. Compiles everywhere. */
std::vector<Step> install_plan_windows(const Layout& L, const Config& c, const std::filesystem::path& exe);
std::string service_name(const std::string& tenant);  // voidhormiga-<tenant>
/* For `install` itself (Linux only): a word quoted for /bin/sh, and a Step's
 * file written beside its destination and renamed over it. */
std::string shell_quote(const std::string& s);
bool write_file_atomic(const std::filesystem::path& p, const std::string& text, std::string& error);

/* ── sites: releases and an atomic swap ────────────────────────────────────── */

struct PublishResult {
    bool ok = false;
    std::string error;
    std::string release;            // its name
    std::uint64_t files = 0, bytes = 0;
    std::vector<std::string> skipped;  // links and special files, never followed
    std::vector<std::string> pruned;
};
/* Copy `from` into a new release and make it current. Symbolic links in `from`
 * are skipped, never followed: a link to /etc/passwd in a folder somebody
 * hands over must not become a public file. Refuses a release over the
 * tenant's site quota. */
PublishResult publish(const Layout& L, const Tenant& t, const Site& s, const std::filesystem::path& from);
bool rollback(const Layout& L, const Tenant& t, const Site& s, std::string& now_current, std::string& error);
std::vector<std::string> releases(const Layout& L, const Tenant& t, const Site& s);  // oldest first
std::string current_release(const Layout& L, const Tenant& t, const Site& s);

/* ── the doctor ─────────────────────────────────────────────────────────────── */

struct Check {
    std::string id;        // stable, for an agent
    bool ok = false;
    bool warn = false;     // not a failure, but worth reading
    std::string says;      // one line for a person
    std::string fix;       // the command that fixes it ("" when ok)
};
std::vector<Check> doctor(const Layout& L, const Config& c);

/* How much this tenant's `server run` can be counted on (okf/concepts/
 * platform/reliability.md): its own record, in its profile under the tenant's
 * folder (a service's; a `server run` in a terminal keeps it in the person's
 * profile instead: `voidhormiga-cli reliability`). One line for a person,
 * "" when there is no record; `reliable` is set when the tier is dependable
 * or always, `tier` to its name. */
std::string tenant_reliability(const Layout& L, const Tenant& t, bool* reliable = nullptr, std::string* tier = nullptr);

/* ── systemd's notify socket, without libsystemd ───────────────────────────── */

/* READY=1, WATCHDOG=1, STOPPING=1, STATUS=... to $NOTIFY_SOCKET when systemd
 * gave us one; nothing otherwise (and nothing on Windows). Twenty lines,
 * instead of a dependency (ground rule 5). */
void notify(const std::string& line);

/* `voidhormiga-cli server <verb> ...`, every verb but `run`. Returns the exit
 * code; output on stdout (JSON with --json), notes on stderr. */
int run_cli(int argc, char** argv, const std::filesystem::path& ship_dir);

/* `server run [--tenant <name>]`: what main() needs to start the session —
 * the state document and the port — or an error to print. */
struct RunTarget {
    bool ok = false;
    std::string error;
    std::filesystem::path state;
    int port = 0;
    std::string admit;
    std::string tenant;
    std::string host;  // the station's name, for the line members add
    int rns_port = 0;  // the station's transit, which the tenant dials on loopback; 0 = none
    bool rns_open = false;  // its port is forwarded or public (reticulum.open): for the reliability record's reach
    std::filesystem::path dir;     // its folder: the profile lives in dir/profile
    int handshakes = 0, links = 0; // its profile's limits (systemd's drop-in sets them on Linux)
};
RunTarget run_target(int argc, char** argv);

/* `server transit`: what the transit process runs with (station.json's
 * reticulum block), for the CLI that owns the Reticulum node. */
struct TransitTarget {
    bool ok = false;
    std::string error;
    Reticulum r;
    std::filesystem::path dir;  // where the transit keeps its Reticulum identity
};
TransitTarget transit_target(int argc, char** argv);
std::string transit_unit();  // voidhormiga-transit.service

/* ── stopping, and the supervisor (station_windows.cpp) ─────────────────────
 * Every long-running station loop watches stop_flag(). SIGTERM and SIGINT set
 * it (catch_stop_signals), and so does the Service Control Manager's Stop on
 * Windows. notify() speaks to systemd on Linux and to the SCM on Windows. */
std::atomic<bool>& stop_flag();
void catch_stop_signals();
/* Windows: hand this process to the SCM as service `name` (`--service`).
 * False, with why, when the SCM did not start it, and always elsewhere. */
bool become_service(const std::string& name, std::string& why);
void service_report(const std::string& line);  // notify()'s Windows half
void service_stopped(int exit_code);           // the last report: the SCM may restart on an error

}  // namespace hormiga::station
