/* domain/reliability.hpp — how much a device can be counted on as a server,
 * MEASURED, never declared (okf/concepts/platform/reliability.md).
 *
 * The author (2026-12-19): *"we need multiple different classes of server.
 * Specifically, a 'reliable' and 'unreliable' type of server. Reliability
 * itself needs to have different forms of measurements and tiers ... when is
 * it on. how mobile it is."*
 *
 * A device keeps a LEDGER about itself: a heartbeat each minute while Hormiga
 * runs, folded at once into a fixed-size record (168 hourly slots of a week,
 * 30 days of counters, a weighted mean run length), so the file is the same
 * size after a day and after ten years (the infinite-dataset premise). From
 * the ledger come six MEASURES from 0 to 1 and a TIER:
 *
 *     unknown < occasional < scheduled < dependable < always
 *
 * "Reliable" is a tier (dependable or always), not an install.
 *
 * THE THRESHOLDS (Q197, decided 2026-12-19 from research): Tor's directory
 * authorities face the same question for relays and answer it by measuring:
 * Stable needs a weighted mean time between failures of at least 7 days, Guard
 * a weighted fractional uptime of at least 98% after about 8 days known. So
 * `always` is Tor's Guard bar (98%, 7 days between failures), not a datacenter
 * SLA; 99.5% would refuse every home machine that reboots for updates. A
 * week of history before any tier, because a schedule is weekly.
 *
 * Pure: no clock, no files, no network. The caller hands in the time and the
 * facts (app/reliability_log.cpp); a test hands in a fake clock.
 *
 * PRIVACY (§5): the slots and the day counters never leave the device. What
 * may be published is `Summary`: the tier and six numbers, never an address,
 * a network name or a schedule unless the device serves.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hormiga::reliability {

constexpr int kSlots = 168;               // hours in a week, Monday 00:00 local first
constexpr int kDays = 30;                 // days of counters kept
constexpr std::int64_t kBeat = 60;        // seconds between heartbeats
constexpr std::int64_t kGap = 150;        // a longer silence means the device was off
constexpr double kWeekKeep = 0.7;         // a week's weight in a slot, relative to the week after it
constexpr double kRunKeep = 0.95;         // Tor's: a past run's weight, per 12 hours
constexpr std::int64_t kRunDecay = 12 * 3600;
constexpr std::int64_t kKnownDays = 7;    // under this, the tier is unknown

/* One day's counters, in the device's local time. */
struct Day {
    std::int64_t day = -1;                 // local days since 1970-01-01; -1 = empty
    std::int32_t on = 0;                   // seconds on
    std::int32_t on_battery = 0;           // of them, on battery
    std::uint16_t net_changes = 0;         // network attachment changed (counted, never named)
    std::uint16_t suspends = 0;            // the process slept and woke (a laptop's lid)
    std::uint16_t starts = 0;              // came on after being off
    std::uint16_t shutdowns = 0;           // of them, after a clean stop
    std::uint16_t unclean = 0;             // of them, after no stop at all: a crash, a power cut, a kill
    std::uint32_t links_tried = 0, links_ok = 0;  // links this device dialed or was dialed for
};

/* What others can reach. Facts the caller knows; nothing here is an address. */
struct Reach {
    bool entry_points = false;      // dials a Reticulum entry point: reachable by destination from anywhere
    bool forwarded = false;         // a port forwarded or public (the person said so: reticulum.open)
    bool station_line = false;      // a station with a name members dial
    std::int64_t inbound_internet = 0;  // the last link accepted from beyond the LAN (unix seconds); 0 = never
};

struct Capacity {
    int cores = 0;
    std::uint64_t ram = 0, disk_free = 0;  // bytes
    bool battery = false;                  // has one at all
};

struct Ledger {
    int format = 1;
    std::int64_t first = 0;         // the first heartbeat ever (unix seconds); 0 = none
    std::int64_t last = 0;          // the latest heartbeat
    std::int64_t stopped = 0;       // the latest clean stop
    std::int64_t run_start = 0;     // the current run's first heartbeat
    double run_sum = 0, run_weight = 0;  // completed runs, seconds, Tor-weighted
    std::int64_t run_decayed = 0;   // when run_sum and run_weight were last decayed
    std::int64_t hour = -1;         // the local hour being filled (hours since 1970)
    std::int32_t hour_on = 0;       // seconds on in it
    std::array<float, kSlots> slot_v{}, slot_w{};  // per week hour: decayed on-share, and its weight
    std::array<Day, kDays> days{};
    Reach reach;
    Capacity capacity;
};

/* What a heartbeat carries. */
struct Sample {
    std::int64_t now = 0;           // unix seconds
    int utc_offset = 0;             // seconds east of UTC, for a person's hours
    bool on_ac = true;              // false only while on battery
    bool network_changed = false;   // the caller compared a fingerprint it holds in memory only
    bool continuing = false;        // THIS process beat before (a gap is then a sleep, not a stop)
};

enum class Gap { none, first, shutdown, suspend, unclean, skipped };
const char* gap_name(Gap g);

/* A heartbeat. `skipped` when another process on the device already counted
 * this minute (the app and `server run` share a profile). */
Gap beat(Ledger& L, const Sample& s);
/* A clean stop: the next gap is a shutdown, not a crash. The offset puts the
 * last part-minute in the right local day. */
void stop(Ledger& L, std::int64_t now, int utc_offset = 0);
/* A link this device tried (dialed, or accepted and ran a handshake for). */
void link(Ledger& L, const Sample& s, bool ok, bool from_internet);

/* ── what the ledger says ─────────────────────────────────────────────────── */

enum class Tier { unknown, occasional, scheduled, dependable, always };
const char* tier_name(Tier t);
bool reliable(Tier t);  // dependable or always

struct Measures {
    double availability = 0;  // share of the last 30 days on (or since first seen)
    double reach = 0;         // 1 = anyone can dial it
    double mobility = 0;      // 1 = never changes network
    double power = 0;         // 1 = mains, never sleeps
    double capacity = 0;      // 1 = the large size
    double record = 0;        // 1 = every link succeeds, never crashes
    /* the evidence behind them, for a person and for the tier */
    double known_days = 0;
    double mtbf_hours = 0;    // weighted mean time between failures, the current run included
    int usual_hours = 0;      // week hours it is usually on (slot share >= 0.5)
    double usual_share = 0;   // how much of those hours it is on
    double net_changes_per_day = 0, suspends_per_day = 0;
    int unclean = 0, starts = 0;
};

Measures measure(const Ledger& L, std::int64_t now, int utc_offset);
Tier tier(const Measures& m);
/* Why the tier is not one higher, in a person's words ("" at always). */
std::string holding_back(const Measures& m);

/* Is this device usually on in the hour that holds `now`? (The ladder's
 * question about a scheduled host: "the office PC will be on at 9".) */
bool usually_on(const Ledger& L, std::int64_t now, int utc_offset);
double slot_share(const Ledger& L, int slot);  // -1 when never observed
int slot_of(std::int64_t now, int utc_offset);
/* "weekdays 9–17", "every day 8–23", "all the time", "no regular hours yet". */
std::string schedule(const Ledger& L);

/* Reticulum's interface mode for this device's outward interfaces (Q201): a
 * device that keeps changing network is `roaming` (paths through it expire in
 * 6 hours, not 7 days), any other `gateway` (what Void Palabra sets today). */
std::string reticulum_mode(const Measures& m);

/* What may leave the device (§5): the tier and the six numbers, rounded. No
 * slot, no counter, no address. Built only for a device that serves, or whose
 * person turned publishing on. */
struct Summary {
    Tier tier = Tier::unknown;
    double availability = 0, reach = 0, mobility = 0, power = 0, capacity = 0, record = 0;
    std::string schedule;  // only when the device serves at those hours; "" otherwise
};
Summary summary(const Ledger& L, std::int64_t now, int utc_offset, bool serves);

/* ── a member's view of the servers it tries (phase 2, §2 "two points of view")
 *
 * A device measures itself; members measure it too, from where they are. A
 * station that is up but cannot be reached from a member's network is up in
 * its own record and down in the member's, and both are true. The member's
 * view ranks the member's own ladder and NEVER leaves the member's device
 * (Q198): otherwise a hostile member could write that a good station is down.
 *
 * Bounded: at most kObservedMax servers, the least recently tried dropped,
 * and 30 days of counts each. A server is named by its link fingerprint, never
 * by an address. */

constexpr std::size_t kObservedMax = 64;

struct Tries {
    std::int64_t day = -1;  // local days since 1970; -1 = empty
    std::uint32_t tried = 0, ok = 0;
};

struct Observed {
    std::string id;           // the server's link fingerprint (16 hex)
    std::string kind;         // "station" | "lan" | "radio"
    std::int64_t last_try = 0, last_ok = 0, last_fail = 0;
    std::uint32_t streak = 0; // failures since the last success
    std::int64_t streak_since = 0;  // the first of them
    std::array<Tries, kDays> days{};
};

struct Observations {
    int format = 1;
    std::vector<Observed> servers;  // most recently tried first
};

/* One attempt to reach a server: a dial that reached it and proved the room
 * (ok), or one that did not. */
void observe(Observations& O, const std::string& id, const std::string& kind, std::int64_t now, int utc_offset, bool ok);
const Observed* find(const Observations& O, const std::string& id);

struct View {
    int tried = 0, ok = 0;      // in the last 30 days
    double success = 1;         // recent days weigh more (0.8 per day of age); 1 with no tries
    bool down = false;          // two tries in a row failed since it was last reached
    double hours_down = 0;      // since it was last reached (or first tried), while down
};
View view_of(const Observed& o, std::int64_t now, int utc_offset);

/* ── the ladder (plaza §7, reliability §6) ──────────────────────────────────
 * The paths to one database, best first. A path that this device has found
 * down goes below every path that is not; then a path this device has reached
 * (in 30 days) goes above every path it has not, whatever that one claims;
 * then the published tier, a scheduled host counting as dependable in its
 * usual hours; then the kind of link (station, LAN, radio); then how often it
 * was reached. So a station down for a day falls below the LAN, and is back
 * on top the first time it answers.
 *
 * The published tier is a CLAIM: deltas are unsigned, so any holder of the
 * room key could have written it. It orders paths this device has no record
 * of, and among reached paths it counts only while this device's own success
 * rate is 0.9 or more (otherwise it is read as unknown). A forged "always"
 * can therefore never lift a path above one the member reaches reliably. */
struct Path {
    std::string id;                 // link fingerprint
    std::string kind;               // "station" | "lan" | "radio"
    Tier tier = Tier::unknown;      // what the server published about itself
    bool usually_on_now = false;    // its published schedule says it is on this hour
};
std::vector<std::size_t> ladder(const std::vector<Path>& paths, const Observations& O, std::int64_t now, int utc_offset);

/* Is this address beyond the local network (not loopback, private,
 * link-local or unique-local)? For `Reach::inbound_internet`. */
bool beyond_lan(const std::string& address);

std::string to_json(const Observations& O);
bool from_json(const std::string& text, Observations& out, std::string* error = nullptr);

/* ── the file (reliability.json) ──────────────────────────────────────────── */

std::string to_json(const Ledger& L);
bool from_json(const std::string& text, Ledger& out, std::string* error = nullptr);

}  // namespace hormiga::reliability
