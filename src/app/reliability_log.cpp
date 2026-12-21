/* app/reliability_log.cpp — see the header. */
#include "app/reliability_log.hpp"

#include "domain/reliability_graph.hpp"

#include "json.hpp"
#include "platform/profile.hpp"
#include "server/device_probe.hpp"
#include "voidmaiz/lan.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace hormiga::reliability {

namespace {

struct State {
    std::mutex mu;
    bool beat_once = false;        // this process has beaten (0 is a time too: a clock at 1970)
    bool probed_once = false;
    std::int64_t my_last = 0;      // this process's last heartbeat
    std::uint64_t network = 0;     // the last non-empty network fingerprint: memory only
    std::int64_t probed = 0;       // when the battery and the sizes were last read
    bool on_ac = true;
    Capacity capacity;
    bool declared = false, station_line = false, forwarded = false;  // declared = this is `server run`
};
State& S() {
    static State s;
    return s;
}

long process_id() {
#ifdef _WIN32
    return long(_getpid());
#else
    return long(getpid());
#endif
}

bool disabled() {
    const char* v = std::getenv("HORMIGA_RELIABILITY");
    return v && std::string(v) == "off";
}

std::int64_t wall() { return std::int64_t(std::time(nullptr)); }

/* Every IPv4 interface that is up, its address and prefix, hashed (FNV-1a).
 * 0 = on no network. Two networks are told apart, never named. */
std::uint64_t network_fingerprint() {
    std::vector<std::pair<std::uint32_t, int>> seen;
    for (const auto& i : maiz::lan::interfaces()) {
        if (!i.up || i.address.host == 0 || (i.address.host >> 24) == 127) continue;
        seen.emplace_back(i.address.host, i.prefix());
    }
    if (seen.empty()) return 0;
    std::sort(seen.begin(), seen.end());
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&](std::uint32_t v) {
        for (int b = 0; b < 4; ++b) {
            h ^= (v >> (8 * b)) & 0xff;
            h *= 1099511628211ull;
        }
    };
    for (const auto& [a, p] : seen) mix(a), mix(std::uint32_t(p));
    return h ? h : 1;
}

bool has_entry_points() {
    std::ifstream in(hormiga::profile::dir() / "rns" / "entry_points.txt");
    for (std::string l; std::getline(in, l);)
        if (l.find_first_not_of(" \t\r") != std::string::npos) return true;
    return false;
}

/* A record file, read only if it is a regular file of a sane size: a link to
 * an endless device, or a file grown by hand, is refused (Fruta review). */
constexpr std::uintmax_t kMaxRecord = 1u << 20;
bool slurp(const fs::path& p, std::string& out) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || ec) return false;
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    /* the bound is on the bytes read, not on what the path said a moment ago */
    std::string buf(std::size_t(kMaxRecord) + 1, '\0');
    in.read(buf.data(), std::streamsize(buf.size()));
    const std::size_t got = std::size_t(in.gcount());
    if (got > kMaxRecord || in.bad()) return false;
    buf.resize(got);
    out = std::move(buf);
    return true;
}

/* Written beside, under a name of this process's own, made owner-only, then
 * renamed over: two processes on one device (the app and `server run`)
 * never write one temporary file, and other users of the machine never read
 * when this device was on (Fruta review). */
bool write_record(const fs::path& f, const std::string& text, std::string* error) {
    static std::atomic<unsigned> serial{0};
    std::error_code ec;
    fs::create_directories(f.parent_path(), ec);
    const fs::path tmp = f.string() + "." + std::to_string(process_id()) + "." + std::to_string(serial++) + ".tmp";
    bool wrote = false;
#ifdef _WIN32
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        o << text;
        wrote = bool(o);
    }
#else
    /* owner-only from the moment it exists, not after it is written */
    if (const int fd = ::open(tmp.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600); fd >= 0) {
        std::size_t at = 0;
        while (at < text.size()) {
            const ssize_t n = ::write(fd, text.data() + at, text.size() - at);
            if (n <= 0) break;
            at += std::size_t(n);
        }
        wrote = at == text.size();
        wrote = ::close(fd) == 0 && wrote;
    }
#endif
    if (!wrote) {
        if (error) *error = "could not write " + f.filename().string();
        fs::remove(tmp, ec);
        return false;
    }
    fs::rename(tmp, f, ec);
    if (ec) {
        if (error) *error = "could not replace " + f.filename().string() + ": " + ec.message();
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

/* A file that will not read is kept aside once, under .damaged, before a new
 * one is started: history is never silently thrown away. */
void keep_aside(const fs::path& f) {
    std::error_code ec;
    fs::rename(f, f.string() + ".damaged", ec);
}

std::string date_of(std::int64_t t) {
    const std::time_t tt = std::time_t(t);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &tt);
#else
    localtime_r(&tt, &lt);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", &lt);
    return buf;
}

}  // namespace

fs::path ledger_file() { return hormiga::profile::dir() / "reliability.json"; }

bool load(Ledger& out, std::string* error) {
    std::error_code ec;
    const fs::path f = ledger_file();
    if (!fs::exists(f, ec)) {
        out = Ledger{};
        return true;
    }
    std::string text;
    if (!slurp(f, text)) {
        if (error) *error = "not a readable file under 1 MB";
        return false;
    }
    return from_json(text, out, error);
}

bool save(const Ledger& L, std::string* error) { return write_record(ledger_file(), to_json(L), error); }

/* Local time minus UTC, at `now`: both broken down, both counted as if UTC.
 * Feeding UTC fields to mktime was an hour wrong around a change of daylight
 * time (Fruta review). */
int local_utc_offset(std::int64_t now) {
    const std::time_t t = std::time_t(now);
    std::tm g{}, l{};
#ifdef _WIN32
    gmtime_s(&g, &t);
    localtime_s(&l, &t);
#else
    gmtime_r(&t, &g);
    localtime_r(&t, &l);
#endif
    auto days = [](int y, unsigned m, unsigned d) {  // Howard Hinnant's days_from_civil
        y -= m <= 2;
        const int era = (y >= 0 ? y : y - 399) / 400;
        const unsigned yoe = unsigned(y - era * 400);
        const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        return std::int64_t(era) * 146097 + std::int64_t(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
    };
    auto secs = [&](const std::tm& x) {
        return days(x.tm_year + 1900, unsigned(x.tm_mon + 1), unsigned(x.tm_mday)) * 86400 + x.tm_hour * 3600 +
               x.tm_min * 60 + x.tm_sec;
    };
    const std::int64_t off = secs(l) - secs(g);
    return off > -16 * 3600 && off < 16 * 3600 ? int(off) : 0;
}

void heartbeat() {
    if (disabled()) return;
    State& s = S();
    std::lock_guard<std::mutex> lk(s.mu);
    const std::int64_t now = wall();
    if (s.beat_once && now - s.my_last < kBeat && now >= s.my_last) return;

    if (!s.probed_once || now < s.probed || now - s.probed >= 600) {
        const device::Specs sp = device::probe(hormiga::profile::dir().string());
        s.on_ac = sp.on_ac;
        s.capacity = {sp.cores, sp.ram_total, sp.disk_free, sp.battery};
        s.probed = now;
        s.probed_once = true;
    }
    const std::uint64_t net = network_fingerprint();
    const bool changed = net != 0 && s.network != 0 && net != s.network;
    if (net != 0) s.network = net;

    Ledger L;
    if (!load(L)) {  // damaged: kept aside, and a new record started, rather than stopping the app
        keep_aside(ledger_file());
        L = Ledger{};
    }
    Sample smp;
    smp.now = now;
    smp.utc_offset = local_utc_offset(now);
    smp.on_ac = s.on_ac;
    smp.network_changed = changed;
    smp.continuing = s.beat_once;
    beat(L, smp);
    L.capacity = s.capacity;
    L.reach.entry_points = has_entry_points();
    if (s.declared) {
        L.reach.station_line = s.station_line;
        L.reach.forwarded = s.forwarded;
    }
    save(L);
    s.my_last = now;
    s.beat_once = true;
}

void clean_stop() {
    if (disabled()) return;
    State& s = S();
    std::lock_guard<std::mutex> lk(s.mu);
    if (!s.beat_once) return;  // this process never beat: nothing of ours to close
    Ledger L;
    if (!load(L)) return;
    const std::int64_t now = wall();
    stop(L, now, local_utc_offset(now));
    save(L);
}

void note_inbound(const std::string& from_address) {
    if (disabled()) return;
    State& s = S();
    std::lock_guard<std::mutex> lk(s.mu);
    Ledger L;
    if (!load(L) || L.first == 0) return;
    const std::int64_t now = wall();
    link(L, Sample{now, local_utc_offset(now), s.on_ac, false, true}, true, beyond_lan(from_address));
    save(L);
}

fs::path observations_file() { return hormiga::profile::dir() / "reliability_seen.json"; }

bool load(Observations& out, std::string* error) {
    std::error_code ec;
    const fs::path f = observations_file();
    if (!fs::exists(f, ec)) {
        out = Observations{};
        return true;
    }
    std::string text;
    if (!slurp(f, text)) {
        if (error) *error = "not a readable file under 1 MB";
        return false;
    }
    return from_json(text, out, error);
}

void note_seen(const std::string& id, const std::string& kind, bool ok) {
    if (disabled() || id.empty()) return;
    State& s = S();
    std::lock_guard<std::mutex> lk(s.mu);
    Observations O;
    if (!load(O)) {  // damaged: kept aside, and started again, rather than stop dialing
        keep_aside(observations_file());
        O = Observations{};
    }
    const std::int64_t now = wall();
    observe(O, id, kind, now, local_utc_offset(now), ok);
    write_record(observations_file(), to_json(O), nullptr);
}

namespace {
std::string ago(double seconds) {
    seconds = std::max(0.0, std::min(seconds, 1e9));  // a time from a hand-edited file stays a number
    if (seconds < 90) return std::to_string(int(seconds)) + " s";
    if (seconds < 90 * 60) return std::to_string(int(seconds / 60)) + " min";
    if (seconds < 48 * 3600) return std::to_string(int(seconds / 3600)) + " h";
    return std::to_string(int(seconds / 86400)) + " days";
}
}  // namespace

std::string seen_sentence(const Observed& seen, std::int64_t now) {
    const Observed* o = &seen;
    const View v = view_of(*o, now, local_utc_offset(now));
    if (v.down)
        return "not reached for " + ago(v.hours_down * 3600) + " (" + std::to_string(o->streak) + " tries in a row failed)";
    std::string out = o->last_ok > 0 && o->last_ok <= now ? "reached " + ago(double(now - o->last_ok)) + " ago"
                                                          : "tried, never reached";
    if (v.tried > 0) out += ", " + std::to_string(v.ok) + " of " + std::to_string(v.tried) + " tries in 30 days";
    return out;
}

std::string seen_sentence(const std::string& id) {
    Observations O;
    if (!load(O)) return {};
    const Observed* o = find(O, id);
    return o ? seen_sentence(*o, wall()) : std::string();
}

void declare_reach(bool station_line, bool forwarded) {
    State& s = S();
    std::lock_guard<std::mutex> lk(s.mu);
    s.declared = true;
    s.station_line = station_line;
    s.forwarded = forwarded;
}

namespace {
fs::path publish_flag() { return hormiga::profile::dir() / "reliability_publish"; }
fs::path hours_flag() { return hormiga::profile::dir() / "reliability_publish_hours"; }
std::string today_local() {
    const std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    char b[64];
    return std::strftime(b, sizeof b, "%Y-%m-%d", &lt) ? std::string(b) : std::string();
}
}  // namespace

std::string serves() {
    {
        State& s = S();
        std::lock_guard<std::mutex> lk(s.mu);
        if (s.declared) return "station";
    }
    std::ifstream in(publish_flag());
    std::string w;
    in >> w;
    return w == "on" ? "host" : "";
}

bool publishes_hours() {
    std::ifstream in(hours_flag());
    std::string w;
    in >> w;
    return w == "on" && serves() == "station";
}

bool set_publish_hours(bool on, std::string* error) {
    std::error_code ec;
    if (!on) {
        fs::remove(hours_flag(), ec);  // a missing file is no error
        if (ec && error) *error = "could not remove " + hours_flag().filename().string() + ": " + ec.message();
        return !ec;
    }
    fs::create_directories(hours_flag().parent_path(), ec);
    std::ofstream o(hours_flag(), std::ios::trunc);
    o << "on\n";
    if (!o && error) *error = "could not write " + hours_flag().filename().string();
    return bool(o);
}

bool set_publish(bool on, std::string* error) {
    std::error_code ec;
    if (!on) {
        fs::remove(publish_flag(), ec);  // a missing file is no error
        if (ec && error) *error = "could not remove " + publish_flag().filename().string() + ": " + ec.message();
        return !ec;
    }
    fs::create_directories(publish_flag().parent_path(), ec);
    std::ofstream o(publish_flag(), std::ios::trunc);
    o << "on\n";
    if (!o && error) *error = "could not write " + publish_flag().filename().string();
    return bool(o);
}

std::vector<std::string> publish_commands(const maiz::Scene& network, const std::string& fingerprint, bool being_created) {
    namespace gr = hormiga::reliability::graph;
    if (disabled() || fingerprint.size() < 12) return {};
    const std::string profile = gr::profile_of(fingerprint);
    const std::string as = serves();
    if (as.empty()) return being_created ? std::vector<std::string>{} : gr::withdraw_commands(network, profile);
    Ledger L;
    /* a damaged ledger publishes nothing rather than zeros, and takes back
     * what it published before: an old claim must not outlive its record */
    if (!load(L)) return being_created ? std::vector<std::string>{} : gr::withdraw_commands(network, profile);
    const std::int64_t now = wall();
    /* the hours only for a station whose person asked for them: a laptop
     * that runs `server run` is a station too, and its hours are its
     * person's routine (Fruta's privacy review and threat models, 2026-12-20) */
    return gr::publish_commands(network, profile, summary(L, now, local_utc_offset(now), publishes_hours()), as,
                                today_local(), being_created);
}

std::string today() { return today_local(); }

std::vector<StationRank> rank_stations(const maiz::Scene& network, const std::vector<StationLineRef>& lines) {
    namespace gr = hormiga::reliability::graph;
    Observations O;
    if (!disabled()) load(O);  // a missing or damaged file is no record: the claims and kinds decide
    const std::int64_t now = wall();
    const int off = local_utc_offset(now);
    const std::string today = today_local();
    std::vector<Path> paths;
    std::vector<std::string> said;
    for (const auto& l : lines) {
        Path p;
        p.id = l.fingerprint;
        p.kind = "station";
        std::string sentence;
        if (l.public_key.size() == 32) {
            /* the line holds the key's 32 bytes; a profile is named by their
             * hex (a first version passed the bytes and found nothing) */
            std::string hex;
            for (const unsigned char ch : l.public_key) {
                static const char* hx = "0123456789abcdef";
                hex += hx[ch >> 4];
                hex += hx[ch & 15];
            }
            const gr::Reading r = gr::reading_of(network, gr::profile_of(hex), today);
            if (r.published) {
                p.tier = r.tier;
                sentence = std::string("publishes: ") + tier_name(r.tier) +
                           (r.conflict.empty() ? std::string() : " (" + r.conflict + ")");
            }
        }
        paths.push_back(std::move(p));
        said.push_back(std::move(sentence));
    }
    std::vector<StationRank> out;
    for (const std::size_t i : ladder(paths, O, now, off)) out.push_back({i, said[i]});
    return out;
}

int run_cli(int argc, char** argv) {
    using json = nlohmann::json;
    std::string sub;
    bool js = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--json") js = true;
        else if (a == "reliability") continue;
        else if (sub.empty()) sub = a;
    }
    if (sub == "help" || sub == "--help") {
        std::cout << "voidhormiga-cli reliability [show|seen|summary|publish [hours] [on|off]|forget] [--json]\n"
                     "  show     this device's measures and tier (the default)\n"
                     "  seen     the servers this device tried, as it saw them (kept here, never sent)\n"
                     "  summary  what would be published if this device serves: the tier and six numbers\n"
                     "  publish  whether this device publishes its tier and six numbers into the databases it\n"
                     "           opens (off by default; a station always does). Never its networks or address\n"
                     "  publish hours  whether a station also publishes when it is usually on (off by default:\n"
                     "           on a person's own laptop or desk, those hours are their routine)\n"
                     "  forget   delete this device's record and start again\n"
                     "The record is kept in the profile folder and never leaves this device.\n";
        return 0;
    }
    if (sub == "forget") {
        /* the record, the copies kept aside when one was damaged, and any
         * temporary file a write left behind (Fruta round 2) */
        bool failed = false;
        auto gone = [&](const fs::path& f) {
            std::error_code ec;
            fs::remove(f, ec);  // a missing file is no error
            if (ec) {
                std::cerr << "  [error] could not remove " << f.filename().string() << ": " << ec.message() << "\n";
                failed = true;
            }
        };
        for (const fs::path& f : {ledger_file(), observations_file()}) {
            gone(f);
            gone(f.string() + ".damaged");
            std::error_code ec;
            const std::string stem = f.filename().string() + ".";
            for (fs::directory_iterator it(f.parent_path(), ec), end; !ec && it != end; it.increment(ec)) {
                const std::string name = it->path().filename().string();
                if (name.rfind(stem, 0) == 0 && name.size() > 4 && name.compare(name.size() - 4, 4, ".tmp") == 0)
                    gone(it->path());
            }
        }
        std::cerr << "  forgotten: " << ledger_file().make_preferred().string() << " and "
                  << observations_file().make_preferred().string() << (failed ? " (not all of it)" : "") << "\n";
        return failed ? 1 : 0;
    }
    if (sub == "publish") {
        std::string word;
        bool hours = false;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "on" || a == "off") word = a;
            else if (a == "hours") hours = true;
        }
        if (hours) {
            std::string bad;
            if (!word.empty() && !set_publish_hours(word == "on", &bad)) {
                std::cerr << "  [error] " << bad << "\n";
                return 1;
            }
            std::ifstream in(hours_flag());
            std::string w;
            in >> w;
            const bool asked = w == "on";
            if (js) std::cout << json{{"hours", asked}, {"published", publishes_hours()}}.dump(2) << "\n";
            else
                std::cout << (!asked ? "hours: off. No database learns when this device is usually on\n"
                                     : publishes_hours() ? "hours: on. A database this station opens gets when it is usually on, "
                                                           "as a sentence (\"weekdays 9-17\")\n"
                                                         : "hours: on, but published only while this device runs as a station\n");
            return 0;
        }
        if (!word.empty()) {
            std::string bad;
            if (!set_publish(word == "on", &bad)) {
                std::cerr << "  [error] " << bad << "\n";
                return 1;
            }
        }
        const std::string as = serves();
        if (js) std::cout << json{{"publishes", !as.empty()}, {"serves", as}}.dump(2) << "\n";
        else
            std::cout << (as.empty() ? "publishing: off. This device publishes nothing about its reliability; any it "
                                       "published is removed from each database the next time it opens it\n"
                                     : "publishing: on (as a " + as + "). Each database this device opens gets its tier "
                                       "and six numbers, rounded, and a date: never its networks or address, and its "
                                       "hours only as a station whose person asked (reliability publish hours on). "
                                       "A change is written when it opens the database\n");
        return 0;
    }
    if (sub == "seen") {
        Observations O;
        std::string bad;
        if (!load(O, &bad)) {
            std::cerr << "  [error] " << observations_file().filename().string() << ": " << bad << "\n";
            return 1;
        }
        const std::int64_t now = wall();
        const int off = local_utc_offset(now);
        json arr = json::array();
        for (const Observed& o : O.servers) {
            const View v = view_of(o, now, off);
            arr.push_back({{"id", o.id}, {"kind", o.kind}, {"tried", v.tried}, {"ok", v.ok}, {"success", v.success},
                           {"down", v.down}, {"hours_down", v.hours_down},
                           {"says", seen_sentence(o, now)}});  // relative only: no raw time to paste anywhere
            if (!js)
                std::cout << "  " << o.id << "  " << (o.kind.empty() ? "?" : o.kind) << "  " << seen_sentence(o, now)
                          << "\n";
        }
        if (js) std::cout << arr.dump(2) << "\n";
        else if (O.servers.empty()) std::cout << "  no server tried yet\n";
        return 0;
    }
    Ledger L;
    std::string why;
    if (!load(L, &why)) {
        std::cerr << "  [error] " << ledger_file().filename().string() << ": " << why
                  << " (voidhormiga-cli reliability forget starts again)\n";
        return 1;
    }
    const std::int64_t now = wall();
    const int off = local_utc_offset(now);
    if (sub == "summary") {
        const Summary s = summary(L, now, off, publishes_hours());
        const json j{{"tier", tier_name(s.tier)},     {"availability", s.availability}, {"reach", s.reach},
                     {"mobility", s.mobility},         {"power", s.power},               {"capacity", s.capacity},
                     {"record", s.record},             {"schedule", s.schedule}};
        if (js) std::cout << j.dump(2) << "\n";
        else
            std::cout << "published only by a device that serves (role host, or a station), into the databases it holds:\n"
                      << j.dump(2) << "\nnever published: when it was on hour by hour, the networks it was on, its address\n";
        return 0;
    }
    if (!sub.empty() && sub != "show") {
        std::cerr << "  [error] unknown: reliability " << sub << " (voidhormiga-cli reliability help)\n";
        return 1;
    }
    const Measures m = measure(L, now, off);
    const Tier t = tier(m);
    if (js) {
        const json j{{"file", ledger_file().generic_string()},
                     {"since", L.first},
                     {"tier", tier_name(t)},
                     {"reliable", reliable(t)},
                     {"holding_back", holding_back(m)},
                     {"schedule", schedule(L)},
                     {"usually_on_now", usually_on(L, now, off)},
                     {"reticulum_mode", reticulum_mode(m)},
                     {"measures",
                      {{"availability", m.availability},
                       {"reach", m.reach},
                       {"mobility", m.mobility},
                       {"power", m.power},
                       {"capacity", m.capacity},
                       {"record", m.record}}},
                     {"evidence",
                      {{"known_days", m.known_days},
                       {"mtbf_hours", m.mtbf_hours},
                       {"usual_hours", m.usual_hours},
                       {"usual_share", m.usual_share},
                       {"net_changes_per_day", m.net_changes_per_day},
                       {"suspends_per_day", m.suspends_per_day},
                       {"unclean", m.unclean},
                       {"starts", m.starts}}}};
        std::cout << j.dump(2) << "\n";
        return 0;
    }
    if (L.first == 0) {
        std::cout << "nothing measured yet: Hormiga measures this device while the app, `lan-stay` or `server run` is running\n";
        return 0;
    }
    char line[160];
    auto row = [&](const char* name, double v, const std::string& note) {
        std::snprintf(line, sizeof line, "  %-13s %.2f  ", name, v);
        std::cout << line << note << "\n";
    };
    auto pct = [](double x) { return std::to_string(int(x * 100 + 0.5)) + "%"; };
    std::snprintf(line, sizeof line, "%.1f", m.known_days);
    std::cout << "this device, measured since " << date_of(L.first) << " (" << line << " days)\n"
              << "  tier: " << tier_name(t) << (reliable(t) ? " (a reliable server)" : " (not a reliable server)") << "\n";
    if (const std::string hb = holding_back(m); !hb.empty()) std::cout << "  held back by: " << hb << "\n";
    row("availability", m.availability, "on " + pct(m.availability) + " of the last 30 days");
    row("reach", m.reach,
        m.reach >= 1.0   ? "reached from beyond its network in the last 30 days"
        : m.reach >= 0.7 ? "a name members dial, or a port forwarded"
        : m.reach >= 0.5 ? "dials a Reticulum entry point: reachable by destination, not by address"
                         : "its own network only");
    std::snprintf(line, sizeof line, "changes network %.1f times a day", m.net_changes_per_day);
    row("mobility", m.mobility, line);
    std::snprintf(line, sizeof line, "sleeps %.1f times a day", m.suspends_per_day);
    row("power", m.power, std::string(line) + (L.capacity.battery ? ", has a battery" : ", on mains"));
    row("capacity", m.capacity, "cores, memory and free storage against the large size");
    row("record", m.record, std::to_string(m.unclean) + " stop(s) without a clean shutdown in 30 days");
    std::snprintf(line, sizeof line, "%.1f", m.mtbf_hours);
    std::cout << "  usually on:   " << schedule(L) << (usually_on(L, now, off) ? " (and usually on now)" : "") << "\n"
              << "  between stops: " << line << " hours on average\n"
              << "  Reticulum:    " << reticulum_mode(m) << " (the mode its interfaces should have)\n"
              << "  kept in " << ledger_file().make_preferred().string() << "; it never leaves this device\n";
    return 0;
}

}  // namespace hormiga::reliability
