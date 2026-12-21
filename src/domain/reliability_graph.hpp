/* domain/reliability_graph.hpp — reliability in the database: phase 3,
 * publishing (okf/concepts/platform/reliability.md §4).
 *
 * A device that serves others links its profile rune (`p-<12 hex>`, in the
 * `network` mantle) to six measure runes, the weight of each edge its measured
 * value, the same shape as a task's priority (Void Core SPEC §3.7.1):
 *
 *     p-1e4642668865 --[reliability, 0.97]--> rel-availability
 *     p-1e4642668865 --[reliability, 0.70]--> rel-reach        ... and four more
 *
 * and sets on its profile `tier` (what it measured itself to be), `serves`
 * (station or host), `measured` (a date, never a time) and `schedule` (only
 * because it serves at those hours). Nothing else leaves the device: no slot,
 * no counter, no address, no network (§5).
 *
 * QUIET WRITES. Only what changed is written: a measure that moved by 0.02 or
 * more, a new tier, a new schedule; `measured` only with such a change or once
 * it is 7 days old. A steady station writes about once a week, so neither the
 * database nor the sync traffic says when it was looked at.
 *
 * READING IS DEFENSIVE, because deltas are not signed yet and any member who
 * holds the room key can write any device's profile (known limit, §5): a
 * summary older than 14 days, or one that contradicts itself (a tier its own
 * availability does not reach), is read as unknown. And a member's own view
 * outranks any publication in the ladder (a path it found down is last).
 *
 * Pure: a scene in, commands out. Tested by tests/reliability_graph_smoke.cpp. */
#pragma once

#include "domain/reliability.hpp"
#include "domain/scene_value.hpp"
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace hormiga::reliability::graph {

inline constexpr const char* kMantle = "network";
inline constexpr const char* kGlyph = "reliability";
inline constexpr const char* kRelation = "reliability";
inline constexpr std::array<const char*, 6> kMeasures = {"availability", "reach", "mobility", "power", "capacity", "record"};
inline constexpr double kMoved = 0.02;          // a smaller change is not written
inline constexpr int kRefreshDays = 7;          // `measured` is rewritten at least this often while publishing
inline constexpr int kStaleDays = 14;           // an older summary is read as unknown

inline std::string rune_of(const std::string& measure) { return "rel-" + measure; }
/* A device's profile rune, from its link fingerprint (chambers::profile_name). */
inline std::string profile_of(const std::string& fingerprint) { return "p-" + fingerprint.substr(0, 12); }

namespace detail {
inline std::string q(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        if ((unsigned char)c >= 0x20) o += c;
    }
    return o + "\"";
}
inline std::string number(double w) {
    char b[32];
    const auto r = std::to_chars(b, b + sizeof b, w);
    return std::string(b, r.ptr);
}
inline double r2(double x) { return std::round(x * 100.0) / 100.0; }
/* "YYYY-MM-DD" to days since 1970-01-01; nothing when it is not a date. */
inline std::optional<long> days_of(const std::string& d) {
    int y = 0, m = 0, dd = 0;
    char tail = 0;
    if (d.size() != 10 || std::sscanf(d.c_str(), "%4d-%2d-%2d%c", &y, &m, &dd, &tail) != 3) return std::nullopt;
    if (m < 1 || m > 12 || dd < 1 || dd > 31 || y < 1970 || y > 9999) return std::nullopt;
    // Howard Hinnant's days_from_civil
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = unsigned(y - era * 400);
    const unsigned doy = unsigned((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + long(doe) - 719468;
}
}  // namespace detail

inline std::optional<Tier> tier_named(const std::string& s) {
    for (Tier t : {Tier::unknown, Tier::occasional, Tier::scheduled, Tier::dependable, Tier::always})
        if (s == tier_name(t)) return t;
    return std::nullopt;
}

/* The weight `profile` gives `measure`, or nothing. */
inline std::optional<double> weight_of(const maiz::Scene& s, const std::string& profile, const std::string& measure) {
    const std::string to = rune_of(measure);
    for (const std::size_t wi : s.wires_at(profile)) {
        const auto& w = s.wires[wi];
        if (w.from == profile && w.to == to && w.relation == kRelation) return w.weight;
    }
    return std::nullopt;
}

/* What a profile has published, as written: nothing when it has no tier. */
struct Published {
    Summary summary;
    std::string serves, measured;
    bool complete = false;  // every one of the six edges is there
};
/* A tier its own numbers cannot reach: a mistake or a forgery. */
inline bool inconsistent(const Published& p) {
    const Summary& m = p.summary;
    return !p.complete || (m.tier == Tier::always && (m.availability < 0.98 || m.power < 0.95 || m.reach < 0.5)) ||
           (m.tier == Tier::dependable && m.availability < 0.90);
}
inline std::optional<Published> read(const maiz::Scene& s, const std::string& profile) {
    const maiz::SceneNode* n = s.find(profile);
    if (!n || n->glyph != "profile") return std::nullopt;
    const auto t = tier_named(field_value(*n, "tier"));
    if (!t) return std::nullopt;
    Published p;
    p.summary.tier = *t;
    p.summary.schedule = field_value(*n, "schedule");
    p.serves = field_value(*n, "serves");
    p.measured = field_value(*n, "measured");
    double* slot[6] = {&p.summary.availability, &p.summary.reach, &p.summary.mobility,
                       &p.summary.power,        &p.summary.capacity, &p.summary.record};
    p.complete = true;
    for (std::size_t i = 0; i < kMeasures.size(); ++i) {
        const auto w = weight_of(s, profile, kMeasures[i]);
        if (w && std::isfinite(*w)) *slot[i] = std::min(1.0, std::max(0.0, *w));
        else p.complete = false;
    }
    return p;
}

/* The six measure runes, when the database has none yet. */
inline std::vector<std::string> ensure_commands(const maiz::Scene& s) {
    static const char* titles[6] = {"Availability", "Reach", "Mobility", "Power", "Capacity", "Record"};
    std::vector<std::string> c;
    for (std::size_t i = 0; i < kMeasures.size(); ++i) {
        const std::string r = rune_of(kMeasures[i]);
        if (s.find(r)) continue;
        c.push_back("rune new " + std::string(kGlyph) + " " + r);
        c.push_back("tag " + r + " +type:" + kGlyph);
        c.push_back("set " + r + " title " + detail::q(titles[i]));
    }
    return c;
}

/* Publishing `sum` for `profile`, which must exist, or be made by the batch
 * these commands follow (`being_created`: the device's first upsert, so a
 * station publishes on its first start rather than an hour later). Only what
 * changed; empty when nothing did. `today` YYYY-MM-DD. */
inline std::vector<std::string> publish_commands(const maiz::Scene& s, const std::string& profile, const Summary& sum,
                                                 const std::string& serves, const std::string& today,
                                                 bool being_created = false) {
    const maiz::SceneNode* n = s.find(profile);
    if (n ? n->glyph != "profile" : !being_created) return {};
    auto had_field = [&](const char* key) { return n ? field_value(*n, key) : std::string(); };
    const auto today_d = detail::days_of(today);
    if (!today_d) return {};  // `measured` is a date or nothing (Fruta round 2)
    std::vector<std::string> c = ensure_commands(s);
    const bool fresh_runes = !c.empty();
    /* What is there contradicts its own tier (an edit under the 0.02 that
     * keeps writes quiet can still cross a threshold): every edge that
     * differs once rounded is put back, not only those that moved 0.02. */
    const auto there = n ? read(s, profile) : std::nullopt;
    const double moved = there && inconsistent(*there) ? 0.005 : kMoved;
    const double now[6] = {sum.availability, sum.reach, sum.mobility, sum.power, sum.capacity, sum.record};
    bool changed = false;
    for (std::size_t i = 0; i < kMeasures.size(); ++i) {
        const double want = detail::r2(std::min(1.0, std::max(0.0, std::isfinite(now[i]) ? now[i] : 0.0)));
        const auto had = weight_of(s, profile, kMeasures[i]);
        if (fresh_runes || !had || !std::isfinite(*had) || std::fabs(*had - want) >= moved - 1e-9) {
            c.push_back("link " + profile + " " + rune_of(kMeasures[i]) + " --relation " + kRelation + " --weight " +
                        detail::number(want));
            changed = true;
        }
    }
    auto field = [&](const char* key, const std::string& v) {
        if (had_field(key) == v) return;
        c.push_back("set " + profile + " " + key + " " + detail::q(v));
        changed = true;
    };
    field("tier", tier_name(sum.tier));
    field("serves", serves);
    field("schedule", serves.empty() ? std::string() : sum.schedule);  // hours only from a device that serves
    const auto then = detail::days_of(had_field("measured"));
    const bool due = !then || *then > *today_d + 1 || *today_d - *then >= kRefreshDays;  // a future date is due too
    if ((changed || due) && had_field("measured") != today)
        c.push_back("set " + profile + " measured " + detail::q(today));
    return c;
}

/* Publishing turned off: the edges and the fields go, in one batch. */
inline std::vector<std::string> withdraw_commands(const maiz::Scene& s, const std::string& profile) {
    const maiz::SceneNode* n = s.find(profile);
    if (!n) return {};
    std::vector<std::string> c;
    for (const char* m : kMeasures)
        if (weight_of(s, profile, m)) c.push_back("unlink " + profile + " " + rune_of(m));
    for (const char* key : {"tier", "serves", "measured", "schedule"})
        if (!field_value(*n, key).empty()) c.push_back("set " + profile + " " + key + " \"\"");
    return c;
}

/* How a member reads a device for the ladder: the published tier, unless it
 * is stale, incomplete or contradicts itself; and what to show a person. */
struct Reading {
    Tier tier = Tier::unknown;  // what the ladder uses
    bool published = false;
    bool stale = false;         // measured more than kStaleDays ago
    bool inconsistent = false;  // the tier its own numbers do not reach
    bool serves = false;
    bool usually_on_now = false;  // phase 4 reads the schedule; false until then
    std::string conflict;       // a sentence for a person, "" when none
};

inline Reading reading_of(const maiz::Scene& s, const std::string& profile, const std::string& today) {
    Reading r;
    const maiz::SceneNode* n = s.find(profile);
    if (!n) return r;
    const bool claims_always_on = field_value(*n, "always_on") == "yes";
    const auto p = read(s, profile);
    if (!p) {
        if (claims_always_on) r.conflict = "says always on; nothing measured is published";
        return r;
    }
    r.published = true;
    r.serves = !p->serves.empty();
    const Summary& m = p->summary;
    const auto then = detail::days_of(p->measured), now = detail::days_of(today);
    r.stale = !then || !now || *now - *then > kStaleDays || *then > *now + 1;
    /* a tier is a claim about the numbers beside it: one they cannot reach
     * is a mistake or a forgery, and either way it is not believed */
    r.inconsistent = inconsistent(*p);
    r.tier = r.stale || r.inconsistent ? Tier::unknown : m.tier;
    if (r.inconsistent)
        r.conflict = std::string("published ") + tier_name(m.tier) + ", which its own numbers do not reach: read as unknown";
    else if (r.stale)
        r.conflict = std::string("published ") + tier_name(m.tier) + " on " + (p->measured.empty() ? "no date" : p->measured) +
                     ": too old, read as unknown";
    else if (claims_always_on && !reliable(m.tier))
        r.conflict = std::string("says always on; measured ") + tier_name(m.tier);
    return r;
}

/* ── who holds this database, and can they be counted on (phase 4, §6) ───────
 * Every profile in the `network` mantle that publishes that it serves (a
 * station, or a device whose person turned publishing on), each read
 * defensively, most dependable first. `dependable` is true when at least one
 * of them reads dependable or always: the one thing a person can fix, so the
 * one thing shown ("no dependable holder"). A database whose holders publish
 * nothing has `holders` empty: nothing is known, which is said as such. */
struct Holder {
    std::string profile, username, device, serves;
    Reading reading;
};
struct Holding {
    std::vector<Holder> holders;
    bool dependable = false;
    std::string sentence;  // for a person, always set
};

inline int tier_order(Tier t) {
    switch (t) {
    case Tier::always: return 0;
    case Tier::dependable: return 1;
    case Tier::scheduled: return 2;
    case Tier::occasional: return 3;
    case Tier::unknown: return 4;
    }
    return 4;
}

inline Holding holding_of(const maiz::Scene& s, const std::string& today) {
    Holding h;
    for (const maiz::SceneNode& n : s.nodes) {
        if (n.glyph != "profile" || field_value(n, "serves").empty()) continue;
        Holder x;
        x.profile = n.name;  // the profile's name, which reading_of looks up: not n.id, the rune's immutable id
        x.username = field_value(n, "username");
        x.device = field_value(n, "device");
        x.serves = field_value(n, "serves");
        x.reading = reading_of(s, n.name, today);
        if (reliable(x.reading.tier)) h.dependable = true;
        h.holders.push_back(std::move(x));
    }
    std::stable_sort(h.holders.begin(), h.holders.end(), [](const Holder& a, const Holder& b) {
        if (tier_order(a.reading.tier) != tier_order(b.reading.tier))
            return tier_order(a.reading.tier) < tier_order(b.reading.tier);
        return a.profile < b.profile;
    });
    auto who = [](const Holder& x) {
        const std::string name = x.username.empty() ? x.profile : x.username;
        if (x.serves == "station")  // a station's username is often just "station"
            return name == "station" ? std::string("the station") : "the station " + name;
        return name + "'s " + (x.device.empty() ? "device" : x.device);
    };
    if (h.holders.empty()) {
        h.sentence = "no device says it holds this database: how much it can be counted on is not known";
    } else if (h.dependable) {
        const Holder& best = h.holders.front();
        h.sentence = who(best) + " holds this database and is " + tier_name(best.reading.tier);
    } else {
        std::string names;
        for (std::size_t i = 0; i < h.holders.size() && i < 3; ++i)
            names += (i ? (i + 1 == h.holders.size() || i == 2 ? " and " : ", ") : "") + who(h.holders[i]) + " (" +
                     tier_name(h.holders[i].reading.tier) + ")";
        h.sentence = "no dependable holder: if " + names +
                     (h.holders.size() == 1 ? " is" : " are") + " off, members in other places cannot sync";
    }
    return h;
}

}  // namespace hormiga::reliability::graph
