/* device_probe_smoke.cpp — server/device_probe: what this device is, and the profile it suggests.
 * Written as the exact check for a Void Fruta swarm (2026-12-07): the module passed it
 * before it was taken. Runs on any OS; the recommendation cases are fixed inputs. */
#include "server/device_probe.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace hormiga::device;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}
static const std::uint64_t GiB = 1024ull * 1024 * 1024;

int main() {
    const Specs s = probe(".");
    ok(s.cores > 0, "probe: cores");
    ok(s.ram_total > 0 && s.ram_available > 0 && s.ram_available <= s.ram_total, "probe: memory, available <= total");
    ok(s.disk_total > 0 && s.disk_free <= s.disk_total, "probe: disk of the folder");
#ifdef _WIN32
    ok(s.os == "windows", "probe: os is windows here");
#endif
    ok(!s.os_version.empty() && !s.arch.empty(), "probe: os_version and arch");
    for (const char* var : {"COMPUTERNAME", "USERNAME", "USER", "HOSTNAME"}) {
        const char* v = std::getenv(var);
        if (v && std::string(v).size() >= 3)
            ok(s.os_version.find(v) == std::string::npos, "probe: os_version names no host or user");
    }
    const Specs none = probe("Z:/this/folder/does/not/exist/anywhere");
    ok(none.cores > 0 && none.disk_total == 0 && none.disk_free == 0, "probe: a missing folder gives no disk, and no throw");

    Specs pi;
    pi.cores = 4; pi.ram_total = 1 * GiB; pi.ram_available = GiB / 2; pi.disk_total = 32 * GiB; pi.disk_free = 20 * GiB;
    pi.os = "linux"; pi.os_version = "Debian 12"; pi.arch = "arm64";
    Answers a;
    a.always_on = true; a.dedicated = true; a.storage_percent = 50;
    Recommendation r = recommend(pi, a);
    ok(r.profile == "tiny", "recommend: under 2 GiB of memory is tiny");
    ok(r.storage_bytes == 10 * GiB, "recommend: storage is the percent of free disk");
    ok(r.can_hold_databases, "recommend: a Pi with 20 GiB free can hold databases");

    Specs desk = pi;
    desk.cores = 8; desk.ram_total = 16 * GiB; desk.ram_available = 10 * GiB; desk.disk_free = 400 * GiB; desk.arch = "x86_64";
    r = recommend(desk, a);
    ok(r.profile == "large", "recommend: 8 GiB+, 4+ cores and dedicated is large");
    Answers shared = a;
    shared.dedicated = false; shared.shared_with_others = true; shared.always_on = false;
    r = recommend(desk, shared);
    ok(r.profile == "small", "recommend: the same machine, not dedicated, is small");
    bool note_shared = false, note_on = false;
    for (const auto& n : r.notes) {
        if (n.find("Other people") != std::string::npos) note_shared = true;
        if (n.find("on all the time") != std::string::npos) note_on = true;
    }
    ok(note_shared && note_on, "recommend: notes for a shared machine and one not always on");

    Specs lap = desk;
    lap.battery = true; lap.ram_total = 4 * GiB; lap.cores = 2;
    r = recommend(lap, a);
    bool note_batt = false;
    for (const auto& n : r.notes) note_batt = note_batt || n.find("battery") != std::string::npos;
    ok(r.profile == "tiny" && note_batt, "recommend: 2 cores is tiny, and a battery is said");

    Specs tiny_disk = pi;
    tiny_disk.disk_free = GiB / 2;
    r = recommend(tiny_disk, a);
    ok(!r.can_hold_databases, "recommend: under 1 GiB free cannot hold databases");
    Answers greedy = a;
    greedy.storage_percent = 150;
    r = recommend(pi, greedy);
    ok(r.storage_bytes == 18 * GiB, "recommend: the percent is clamped to 90");
    greedy.storage_percent = 0;
    r = recommend(pi, greedy);
    ok(r.storage_bytes == pi.disk_free / 100, "recommend: and to at least 1");

    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
