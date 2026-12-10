#pragma once
// Device probing for the Hormiga welcome wizard: reads this machine's specs and
// recommends a server profile from them, together with a few plain sentences
// the wizard can show. Nothing here throws; a value the system will not give
// up stays zero, false or empty.

#include <cstdint>
#include <string>
#include <vector>

namespace hormiga::device {

struct Specs {
    int cores = 0;                                   // logical CPUs
    std::uint64_t ram_total = 0, ram_available = 0;  // bytes
    std::uint64_t disk_total = 0, disk_free = 0;     // bytes, of the volume holding `folder`
    bool battery = false;                            // the machine has a battery (a laptop)
    bool on_ac = true;                               // false only when running on battery right now
    std::string os;          // "windows" | "linux" | "macos" | "android" | "other"
    std::string os_version;  // e.g. "Windows 11 (build 26100)", "Linux Mint 22", "macOS 15.1"
    std::string arch;        // "x86_64" | "arm64" | "x86" | "arm" | "other"
};

// Reads the specs of the machine this runs on. `folder` is the volume the
// server data would live in; a folder that does not exist gives disk 0/0.
Specs probe(const std::string& folder);

struct Answers {
    bool always_on = false;           // the person can keep this machine on all the time
    bool dedicated = false;           // being a server is its main job
    bool shared_with_others = false;  // other people use this computer
    int storage_percent = 50;         // share of the free disk the person allows; clamp to 1..90
};

struct Recommendation {
    std::string profile;              // "tiny" | "small" | "large"
    std::uint64_t storage_bytes = 0;  // disk_free * clamp(storage_percent, 1, 90) / 100
    bool can_hold_databases = false;  // disk_free >= 1 GiB and (ram_total == 0 or ram_total >= 512 MiB)
    std::vector<std::string> notes;   // plain sentences for the wizard, each a fact about THIS device
};

Recommendation recommend(const Specs& s, const Answers& a);

}  // namespace hormiga::device
