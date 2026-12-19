/* server/station_windows.cpp — the station on Windows (2026-12-18;
 * okf/concepts/platform/station.md §"On Windows").
 *
 * TWO THINGS, and only these:
 *
 *   1. `install_plan_windows`: what `server install` does on Windows, as Steps
 *      (the same struct the Linux plan uses, so `plan` prints either and the
 *      test reads either). It compiles everywhere: `server plan --for windows`
 *      shows the Windows install from any machine, and the station test checks
 *      it on Linux CI too. Built-in tools only (sc.exe, icacls, netsh); no
 *      service wrapper (CLAUDE.md rule 5, and NSSM/WinSW would be one).
 *
 *   2. The service runtime (Windows only): `become_service` hands this process
 *      to the Service Control Manager, `notify` (station.cpp) reports to it as
 *      it reports to systemd on Linux, and the SCM's Stop sets the same flag
 *      SIGTERM sets. The station loop does not know which supervisor it has.
 *
 * Each organization is its own service, `voidhormiga-<name>`, running as
 * LocalService with its own service SID (sc sidtype unrestricted), which is
 * granted its own folder and nothing else: the Windows form of the Linux
 * per-organization user. The SCM restarts it on failure (5 s, 30 s, 60 s). */
#include "server/station.hpp"

#include <atomic>
#include <csignal>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <chrono>
#include <mutex>
#include <thread>
#endif

namespace fs = std::filesystem;

namespace hormiga::station {

/* ── the stop every station loop watches ───────────────────────────────────── */

std::atomic<bool>& stop_flag() {
    static std::atomic<bool> stop{false};
    return stop;
}

namespace {
extern "C" void on_stop_signal(int) { stop_flag() = true; }
}  // namespace

void catch_stop_signals() {
    std::signal(SIGTERM, on_stop_signal);
    std::signal(SIGINT, on_stop_signal);
}

/* ── the install plan ──────────────────────────────────────────────────────── */

namespace {
/* For cmd.exe: a path in double quotes. A Windows path cannot hold a double
 * quote, and every name that reaches here passed valid_name ([a-z0-9-]). */
std::string dq(const fs::path& p) { return "\"" + fs::path(p).make_preferred().string() + "\""; }
std::string dq(const std::string& s) { return "\"" + s + "\""; }

std::string mkdir_cmd(const fs::path& p) { return "if not exist " + dq(p) + " mkdir " + dq(p); }

/* Create the service if it is not there, then (re)configure it, so install
 * run twice, or after the binary moved, ends in the same place. */
void service_commands(std::vector<std::string>& cmds, const std::string& svc, const std::string& display,
                      const std::string& command_line, const std::string& about) {
    const std::string bin = "binPath= \"" + command_line + "\"";
    cmds.push_back("sc.exe query " + svc + " >nul 2>&1 || sc.exe create " + svc + " " + bin +
                   " start= auto obj= \"NT AUTHORITY\\LocalService\" DisplayName= " + dq(display));
    cmds.push_back("sc.exe config " + svc + " " + bin + " start= auto obj= \"NT AUTHORITY\\LocalService\"");
    cmds.push_back("sc.exe sidtype " + svc + " unrestricted");
    cmds.push_back("sc.exe failure " + svc + " reset= 86400 actions= restart/5000/restart/30000/restart/60000");
    cmds.push_back("sc.exe failureflag " + svc + " 1"); // a stop with an error is a failure too: restart it
    cmds.push_back("sc.exe description " + svc + " " + dq(about));
}

/* The exe inside binPath= "...": its own quotes escaped for sc.exe's parser. */
std::string service_line(const fs::path& exe, const std::string& args) {
    return "\\\"" + exe.string() + "\\\" " + args;
}

void firewall(std::vector<std::string>& cmds, const std::string& rule, const std::string& ports) {
    cmds.push_back("netsh advfirewall firewall delete rule name=" + dq(rule) + " >nul 2>&1 & netsh advfirewall firewall "
                   "add rule name=" + dq(rule) + " dir=in action=allow protocol=TCP localport=" + ports);
}
}  // namespace

std::string service_name(const std::string& tenant) { return "voidhormiga-" + tenant; }

std::vector<Step> install_plan_windows(const Layout& L, const Config& c, const fs::path& exe) {
    std::vector<Step> steps;
    /* SYSTEM (S-1-5-18) and Administrators (S-1-5-32-544) only: the state
     * folder holds the databases; each organization's service is let into its
     * own folder below, and nowhere else. */
    /* The configuration and the websites: readable by everyone here (Users,
     * and LocalService, which the services run as), written by SYSTEM and
     * Administrators only. ProgramData's own ACL lets any user create files
     * in a new folder, which station.json must not inherit. */
    const std::string admins = " /inheritance:r /grant:r *S-1-5-18:(OI)(CI)F *S-1-5-32-544:(OI)(CI)F";
    const std::string readers = " *S-1-5-32-545:(OI)(CI)RX *S-1-5-19:(OI)(CI)RX";
    steps.push_back({"folders: configuration, websites and Caddy's file (read by all, written by "
                     "administrators), and the state (administrators only)",
                     {mkdir_cmd(L.etc()), mkdir_cmd(L.state()), mkdir_cmd(L.www()), mkdir_cmd(L.caddy()),
                      "icacls " + dq(L.etc()) + admins + readers + " >nul",
                      "icacls " + dq(L.www()) + admins + readers + " >nul",
                      "icacls " + dq(L.state()) + admins + " >nul"},
                     {},
                     false});

    for (const auto& t : c.tenants) {
        const Profile* p = profile_named(t.profile);
        if (!p) continue;
        const std::string svc = service_name(t.name);
        Step s{"organization " + t.name + ": its folder" +
                   (t.custody == "host" ? ", and its own service " + svc + " (" + p->name + ")" : std::string()),
               {mkdir_cmd(L.tenant_dir(t.name)), mkdir_cmd(L.tenant_dir(t.name) / "profile"),
                mkdir_cmd(L.www() / t.name)},
               {},
               false};
        if (t.custody == "host") {
            s.what += "; this machine HOLDS its database";
            s.needs_person = true;  // Q148: custody is a person's decision
            service_commands(s.commands, svc, "Hormiga station: " + t.name,
                             service_line(exe, "server run --tenant " + t.name + " --service " + svc),
                             "Keeps " + t.name + "'s Hormiga database and syncs it with its members.");
            // /T: also onto what is already inside (its profile folder, a database brought earlier)
            s.commands.push_back("icacls " + dq(L.tenant_dir(t.name)) + " /grant \"NT SERVICE\\" + svc +
                                 "\":(OI)(CI)M /T >nul");
            if (t.port > 0) firewall(s.commands, "Hormiga " + t.name, std::to_string(t.port));
            // started once its database is here (server guide, "Bringing the database")
            if (!t.state.empty())
                s.commands.push_back("if exist " + dq(t.state) + " (net stop " + svc + " >nul 2>&1 & net start " + svc +
                                     ")");
        }
        steps.push_back(s);
    }

    if (c.reticulum.port > 0) {
        Step tr{"the Reticulum transit on port " + std::to_string(c.reticulum.port) +
                    (c.reticulum.open ? ", open to the internet: an entry point for anyone"
                                      : ", for this station's organizations only (loopback)"),
                {mkdir_cmd(L.state() / "transit")},
                {},
                false};
        service_commands(tr.commands, "voidhormiga-transit", "Hormiga station: Reticulum transit",
                         service_line(exe, "server transit --service voidhormiga-transit"),
                         "Routes Reticulum for this station's organizations.");
        tr.commands.push_back("icacls " + dq(L.state() / "transit") +
                              " /grant \"NT SERVICE\\voidhormiga-transit\":(OI)(CI)M >nul");
        if (c.reticulum.open) firewall(tr.commands, "Hormiga transit", std::to_string(c.reticulum.port));
        tr.commands.push_back("net stop voidhormiga-transit >nul 2>&1 & net start voidhormiga-transit");
        steps.push_back(tr);
    }

    /* Caddy is not packaged on Windows the way apt packages it: the person
     * installs it, and imports this file. The doctor says whether it answers. */
    steps.push_back({"Caddy's file for every site (install Caddy yourself, as a service, and import " +
                         (L.caddy() / "voidhormiga.caddy").string() + " from its Caddyfile)",
                     {},
                     {{L.caddy() / "voidhormiga.caddy", caddy_file(L, c)}},
                     false});
    std::vector<std::string> web;
    firewall(web, "Hormiga websites", "80,443");
    steps.push_back({"firewall: the web (80, 443), for Caddy", web, {}, false});
    return steps;
}

/* ── the service runtime ───────────────────────────────────────────────────── */

#ifdef _WIN32
namespace {
struct Svc {
    std::wstring name;
    SERVICE_STATUS_HANDLE handle = nullptr;
    SERVICE_STATUS status{};
    std::mutex mu;
    HANDLE registered = nullptr;  // signalled once ServiceMain has its handle (or failed)
    HANDLE stopped = nullptr;     // signalled when the station has reported its stop
    bool ok = false;
};
Svc& svc() {
    static Svc s;
    return s;
}

void report(DWORD state, DWORD exit_code = NO_ERROR, DWORD wait_ms = 0) {
    Svc& s = svc();
    std::lock_guard<std::mutex> lk(s.mu);
    if (!s.handle) return;
    static DWORD checkpoint = 1;
    s.status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    s.status.dwCurrentState = state;
    s.status.dwWin32ExitCode = exit_code;
    s.status.dwWaitHint = wait_ms;
    s.status.dwControlsAccepted = state == SERVICE_START_PENDING ? 0 : SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    s.status.dwCheckPoint = (state == SERVICE_RUNNING || state == SERVICE_STOPPED) ? 0 : checkpoint++;
    SetServiceStatus(s.handle, &s.status);
}

DWORD WINAPI on_control(DWORD control, DWORD, LPVOID, LPVOID) {
    if (control == SERVICE_CONTROL_STOP || control == SERVICE_CONTROL_SHUTDOWN) {
        report(SERVICE_STOP_PENDING, NO_ERROR, 15000);  // the loop's last write, then STOPPED
        stop_flag() = true;
        return NO_ERROR;
    }
    return control == SERVICE_CONTROL_INTERROGATE ? NO_ERROR : ERROR_CALL_NOT_IMPLEMENTED;
}

void WINAPI service_main(DWORD, LPWSTR*) {
    Svc& s = svc();
    s.handle = RegisterServiceCtrlHandlerExW(s.name.c_str(), on_control, nullptr);
    s.ok = s.handle != nullptr;
    if (s.ok) report(SERVICE_START_PENDING, NO_ERROR, 10000);
    SetEvent(s.registered);
    /* The station runs on the process's main thread, as it does under
     * systemd, and reports through notify(). ServiceMain stays until it has
     * stopped: the SCM expects it to return only then. */
    if (s.ok) WaitForSingleObject(s.stopped, INFINITE);
}
}  // namespace

bool become_service(const std::string& name, std::string& why) {
    Svc& s = svc();
    s.name.assign(name.begin(), name.end());  // a service name is [a-z0-9-]: ASCII
    s.registered = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    s.stopped = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    /* The dispatcher blocks its thread for the life of the service, so it gets
     * one of its own; the station's loop keeps the main thread. */
    std::thread([] {
        Svc& s = svc();
        SERVICE_TABLE_ENTRYW table[] = {{s.name.data(), service_main}, {nullptr, nullptr}};
        if (!StartServiceCtrlDispatcherW(table)) SetEvent(s.registered);  // not started by the SCM
    }).detach();
    if (WaitForSingleObject(s.registered, 30000) != WAIT_OBJECT_0 || !s.ok) {
        why = "not started by the Service Control Manager: run it with `sc.exe start " + name +
              "`, or without --service at a terminal";
        return false;
    }
    stop_flag() = false;
    return true;
}

void service_report(const std::string& line) {
    if (!svc().handle) return;
    if (line.find("READY=1") != std::string::npos) report(SERVICE_RUNNING);
    else if (line.find("STOPPING=1") != std::string::npos) report(SERVICE_STOP_PENDING, NO_ERROR, 15000);
}

void service_stopped(int exit_code) {
    Svc& s = svc();
    if (!s.handle) return;
    report(SERVICE_STOPPED, exit_code == 0 ? NO_ERROR : ERROR_SERVICE_SPECIFIC_ERROR);
    SetEvent(s.stopped); // ServiceMain may return now
}
#else
bool become_service(const std::string&, std::string& why) {
    why = "--service is for Windows; on Linux systemd runs the station (voidhormiga@<name>)";
    return false;
}
void service_report(const std::string&) {}
void service_stopped(int) {}
#endif

}  // namespace hormiga::station
