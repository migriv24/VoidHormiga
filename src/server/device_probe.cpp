// src/server/device_probe.cpp
//
// Reads this machine's specs for the Hormiga welcome wizard and turns them into
// a profile suggestion. Only the standard library and the operating system's
// own headers are used, and every OS call falls back to zero, false or an empty
// string when it fails, so none of this can throw or abort the wizard.

#include "server/device_probe.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/mach_init.h>
#include <mach/mach_port.h>
#include <mach/vm_statistics.h>
#include <sys/sysctl.h>
#include <sys/utsname.h>
#include <unistd.h>
#else
#include <sys/utsname.h>
#include <unistd.h>
#endif

namespace hormiga::device {
namespace {

constexpr std::uint64_t kMib = 1024ull * 1024;
constexpr std::uint64_t kGib = 1024ull * kMib;

// Disk numbers come from the volume that holds `folder`. A folder that does not
// exist, or a filesystem that refuses to answer, leaves both at zero, which the
// wizard shows as "unknown" instead of inventing a number.
void read_disk(const std::string& folder, std::uint64_t& total, std::uint64_t& free_bytes) {
    total = 0;
    free_bytes = 0;
    std::error_code ec;
    if (folder.empty() || !std::filesystem::exists(folder, ec) || ec) return;
    const std::filesystem::space_info info = std::filesystem::space(folder, ec);
    if (ec) return;
    total = static_cast<std::uint64_t>(info.capacity);
    free_bytes = static_cast<std::uint64_t>(info.available);
}

}  // namespace

#if defined(_WIN32)
namespace {

// RtlGetVersion is the only honest version call on Windows: GetVersionEx is
// shimmed by the compatibility layer and reports the wrong version unless the
// program carries a matching manifest, which a plain command line tool does not.
struct RtlOsVersionInfoW {
    ULONG size;
    ULONG major;
    ULONG minor;
    ULONG build;
    ULONG platform;
    WCHAR csd[128];
};

using RtlGetVersionFn = LONG(WINAPI*)(RtlOsVersionInfoW*);

std::string windows_version() {
    const HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return {};
    const FARPROC raw = ::GetProcAddress(ntdll, "RtlGetVersion");
    if (!raw) return {};

    // Copy the code pointer bit for bit instead of casting it. A cast between
    // different function types is exactly what -Wcast-function-type flags, and
    // the copy is the same pointer on every compiler we build with.
    RtlGetVersionFn fn = nullptr;
    static_assert(sizeof(fn) == sizeof(raw), "code pointers must be the same size");
    std::memcpy(&fn, &raw, sizeof(fn));

    RtlOsVersionInfoW info{};
    info.size = static_cast<ULONG>(sizeof(info));
    if (fn(&info) != 0) return {};

    std::string name;
    if (info.major == 10) {
        // Same major version for 10 and 11; the build number is what tells them apart.
        name = info.build >= 22000 ? "Windows 11" : "Windows 10";
    } else if (info.major == 6 && info.minor == 3) {
        name = "Windows 8.1";
    } else if (info.major == 6 && info.minor == 2) {
        name = "Windows 8";
    } else if (info.major == 6 && info.minor == 1) {
        name = "Windows 7";
    } else {
        name = "Windows " + std::to_string(info.major) + "." + std::to_string(info.minor);
    }
    return name + " (build " + std::to_string(info.build) + ")";
}

}  // namespace
#elif defined(__APPLE__)
namespace {

std::uint64_t sysctl_u64(const char* name) {
    std::uint64_t value = 0;
    std::size_t len = sizeof(value);
    if (::sysctlbyname(name, &value, &len, nullptr, 0) != 0) return 0;
    return value;
}

int sysctl_int(const char* name) {
    int value = 0;
    std::size_t len = sizeof(value);
    if (::sysctlbyname(name, &value, &len, nullptr, 0) != 0) return 0;
    return value;
}

std::string sysctl_string(const char* name) {
    std::size_t len = 0;
    if (::sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0) return {};
    std::string out(len, '\0');
    if (::sysctlbyname(name, out.data(), &len, nullptr, 0) != 0) return {};
    out.resize(len);
    while (!out.empty() && out.back() == '\0') out.pop_back();
    return out;
}

// Free + inactive + speculative pages, which is roughly what the Finder calls
// available memory on macOS.
std::uint64_t mac_available_ram() {
    const mach_port_t host = ::mach_host_self();
    if (host == MACH_PORT_NULL) return 0;
    vm_statistics64_data_t vm{};
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    const kern_return_t kr = ::host_statistics64(host, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&vm), &count);
    // mach_host_self hands out a send right; give it back so repeated probes
    // do not grow the port table of the process.
    ::mach_port_deallocate(::mach_task_self(), host);
    if (kr != KERN_SUCCESS) return 0;
    const std::uint64_t page = static_cast<std::uint64_t>(::vm_page_size);
    const std::uint64_t pages = static_cast<std::uint64_t>(vm.free_count) +
                                static_cast<std::uint64_t>(vm.inactive_count) +
                                static_cast<std::uint64_t>(vm.speculative_count);
    return pages * page;
}

}  // namespace
#else
namespace {

std::string trim(const std::string& in) {
    std::size_t begin = 0;
    std::size_t end = in.size();
    while (begin < end && (in[begin] == ' ' || in[begin] == '\t' || in[begin] == '\r' || in[begin] == '\n')) ++begin;
    while (end > begin && (in[end - 1] == ' ' || in[end - 1] == '\t' || in[end - 1] == '\r' || in[end - 1] == '\n')) --end;
    return in.substr(begin, end - begin);
}

std::string read_text(const std::string& path) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) return {};
    std::string out;
    char buffer[1024];
    std::size_t got = 0;
    while ((got = std::fread(buffer, 1, sizeof buffer, file)) > 0) out.append(buffer, got);
    std::fclose(file);
    return out;
}

// Value in bytes of a "Key:   1234 kB" line in /proc/meminfo.
std::uint64_t meminfo_bytes(const std::string& text, const std::string& key) {
    const std::string needle = key + ":";
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        if (text.compare(pos, needle.size(), needle) == 0) {
            std::size_t i = pos + needle.size();
            while (i < end && (text[i] == ' ' || text[i] == '\t')) ++i;
            std::uint64_t kb = 0;
            for (; i < end && text[i] >= '0' && text[i] <= '9'; ++i)
                kb = kb * 10 + static_cast<std::uint64_t>(text[i] - '0');
            return kb * 1024;
        }
        pos = end + 1;
    }
    return 0;
}

// Reads KEY=value from /etc/os-release and strips the shell quoting.
std::string os_release_value(const std::string& text, const std::string& key) {
    const std::string needle = key + "=";
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        if (text.compare(pos, needle.size(), needle) == 0) {
            std::string value = trim(text.substr(pos + needle.size(), end - pos - needle.size()));
            if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
                value = value.substr(1, value.size() - 2);
            return value;
        }
        pos = end + 1;
    }
    return {};
}

}  // namespace
#endif

Specs probe(const std::string& folder) {
    Specs s;
    read_disk(folder, s.disk_total, s.disk_free);

#if defined(_WIN32)
    s.os = "windows";
    s.os_version = windows_version();
    if (s.os_version.empty()) s.os_version = "Windows (version unknown)";

    SYSTEM_INFO si{};
    ::GetSystemInfo(&si);
    s.cores = static_cast<int>(si.dwNumberOfProcessors);
    if (s.cores < 1) s.cores = 1;

    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: s.arch = "x86_64"; break;
        case PROCESSOR_ARCHITECTURE_INTEL: s.arch = "x86"; break;
#ifdef PROCESSOR_ARCHITECTURE_ARM64
        case PROCESSOR_ARCHITECTURE_ARM64: s.arch = "arm64"; break;
#endif
#ifdef PROCESSOR_ARCHITECTURE_ARM
        case PROCESSOR_ARCHITECTURE_ARM: s.arch = "arm"; break;
#endif
        default: s.arch = "other"; break;
    }

    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (::GlobalMemoryStatusEx(&mem)) {
        s.ram_total = static_cast<std::uint64_t>(mem.ullTotalPhys);
        s.ram_available = static_cast<std::uint64_t>(mem.ullAvailPhys);
        if (s.ram_available > s.ram_total) s.ram_available = s.ram_total;
    }

    SYSTEM_POWER_STATUS power{};
    if (::GetSystemPowerStatus(&power)) {
        // BatteryFlag 128 means "no system battery"; 255 means the status is unknown.
        s.battery = (power.BatteryFlag & 128) == 0 && power.BatteryFlag != 255;
        s.on_ac = power.ACLineStatus != 0;  // 255 = unknown, taken as wall power
    }
#elif defined(__APPLE__)
    s.os = "macos";
    s.cores = sysctl_int("hw.ncpu");
    if (s.cores < 1) s.cores = 1;

    s.ram_total = sysctl_u64("hw.memsize");
    s.ram_available = mac_available_ram();
    if (s.ram_available == 0 || s.ram_available > s.ram_total) s.ram_available = s.ram_total;

    // No battery detection on macOS: the only supported way is the IOKit power
    // source API, and this program links no frameworks. A Mac laptop is
    // therefore reported as a desktop, which only costs the wizard a warning.
    s.battery = false;
    s.on_ac = true;

    std::string version = sysctl_string("kern.osproductversion");
    if (version.empty()) version = sysctl_string("kern.osrelease");
    s.os_version = version.empty() ? "macOS (version unknown)" : "macOS " + version;

    utsname u{};
    if (::uname(&u) == 0) {
        const std::string machine = u.machine;
        if (machine == "arm64") s.arch = "arm64";
        else if (machine == "x86_64") s.arch = "x86_64";
        else s.arch = "other";
    }
    if (s.arch.empty()) s.arch = "other";
#else
    s.os = "linux";

    const long ncpu = ::sysconf(_SC_NPROCESSORS_ONLN);
    s.cores = ncpu > 0 ? static_cast<int>(ncpu) : 1;

    const std::string meminfo = read_text("/proc/meminfo");
    s.ram_total = meminfo_bytes(meminfo, "MemTotal");
    s.ram_available = meminfo_bytes(meminfo, "MemAvailable");
    if (s.ram_available == 0) {
        // Kernels before 3.14 have no MemAvailable; this is the usual estimate.
        s.ram_available = meminfo_bytes(meminfo, "MemFree") +
                          meminfo_bytes(meminfo, "Buffers") +
                          meminfo_bytes(meminfo, "Cached");
    }
    if (s.ram_available > s.ram_total) s.ram_available = s.ram_total;

    // /sys/class/power_supply holds one directory per supply; its "type" file
    // says whether that supply is a battery or wall power (Mains/AC).
    bool saw_mains = false;
    bool mains_online = false;
    std::error_code ec;
    std::filesystem::directory_iterator it("/sys/class/power_supply", ec);
    const std::filesystem::directory_iterator last;
    while (!ec && it != last) {
        const std::filesystem::path dir = it->path();
        const std::string type = trim(read_text((dir / "type").string()));
        if (type == "Battery") {
            s.battery = true;
        } else if (type == "Mains" || type == "AC") {
            saw_mains = true;
            if (trim(read_text((dir / "online").string())) == "1") mains_online = true;
        }
        it.increment(ec);
    }
    if (saw_mains) s.on_ac = mains_online;

    const std::string osrel = read_text("/etc/os-release");
    s.os_version = os_release_value(osrel, "PRETTY_NAME");
    if (s.os_version.empty()) s.os_version = os_release_value(osrel, "NAME");
    if (s.os_version.empty()) s.os_version = "Linux";

    utsname u{};
    if (::uname(&u) == 0) {
        const std::string machine = u.machine;
        if (machine == "x86_64" || machine == "amd64") s.arch = "x86_64";
        else if (machine == "aarch64" || machine == "arm64") s.arch = "arm64";
        else if (machine == "i386" || machine == "i486" || machine == "i586" || machine == "i686" || machine == "x86") s.arch = "x86";
        else if (machine.rfind("arm", 0) == 0) s.arch = "arm";
        else s.arch = "other";
    }
    if (s.arch.empty()) s.arch = "other";
#endif

    return s;
}

Recommendation recommend(const Specs& s, const Answers& a) {
    Recommendation r;

    int percent = a.storage_percent;
    if (percent < 1) percent = 1;
    if (percent > 90) percent = 90;
    const std::uint64_t share = static_cast<std::uint64_t>(percent);

    // disk_free * share / 100, split into whole hundreds plus the remainder so
    // that a nonsensical free size cannot overflow 64 bits before the divide.
    // 100 * whole + rest is exactly disk_free, and rest * share stays tiny.
    const std::uint64_t whole = s.disk_free / 100;
    const std::uint64_t rest = s.disk_free % 100;
    r.storage_bytes = whole * share + rest * share / 100;

    if (s.ram_total < 2 * kGib || s.cores <= 2) {
        r.profile = "tiny";
    } else if (s.ram_total >= 8 * kGib && s.cores >= 4 && a.dedicated) {
        r.profile = "large";
    } else {
        r.profile = "small";
    }

    r.can_hold_databases = s.disk_free >= kGib && (s.ram_total == 0 || s.ram_total >= 512 * kMib);

    if (s.battery) {
        r.notes.emplace_back("This computer has a battery (a laptop): it may sleep or leave the network, so members should not count on it alone.");
    }
    if (!a.always_on) {
        r.notes.emplace_back("This computer will not be on all the time: members sync while it is on and catch up when it wakes.");
    }
    if (a.shared_with_others) {
        r.notes.emplace_back("Other people use this computer: the server runs as its own user, and changing its settings asks for a password.");
    }
    if (!r.can_hold_databases) {
        r.notes.emplace_back("There is not enough free disk or memory to keep databases here, but it can still host websites and relay for the network.");
    }

    return r;
}

}  // namespace hormiga::device
