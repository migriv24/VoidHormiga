/* domain/reliability.cpp — the ledger, the measures and the tier. See the header. */
#include "domain/reliability.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include "json.hpp"

namespace hormiga::reliability {

namespace {

using json = nlohmann::json;

std::int64_t floor_div(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}
std::int64_t pmod(std::int64_t a, std::int64_t b) { return a - floor_div(a, b) * b; }

std::int64_t hour_of(std::int64_t t, int off) { return floor_div(t + off, 3600); }
std::int64_t day_of(std::int64_t t, int off) { return floor_div(t + off, 86400); }
/* 1970-01-01 was a Thursday: day 0 is weekday 3 counting Monday as 0. */
int slot_of_hour(std::int64_t h) {
    const std::int64_t d = floor_div(h, 24);
    return int(pmod(d + 3, 7) * 24 + pmod(h, 24));
}
double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

Day& day_at(Ledger& L, std::int64_t d) {
    Day& x = L.days[std::size_t(pmod(d, kDays))];
    if (x.day != d) {
        x = Day{};
        x.day = d;
    }
    return x;
}

void finalize_hour(Ledger& L, std::int64_t h, std::int32_t on) {
    const int s = slot_of_hour(h);
    const double x = std::min(1.0, on / 3600.0);
    L.slot_v[std::size_t(s)] = float(L.slot_v[std::size_t(s)] * kWeekKeep + x);
    L.slot_w[std::size_t(s)] = float(L.slot_w[std::size_t(s)] * kWeekKeep + 1.0);
}

/* Close every hour before `h`; the hours with no heartbeat were off. */
void roll_to(Ledger& L, std::int64_t h) {
    if (L.hour < 0) {
        L.hour = h;
        L.hour_on = 0;
        return;
    }
    if (h <= L.hour) return;
    finalize_hour(L, L.hour, L.hour_on);
    constexpr std::int64_t kYear = std::int64_t(kSlots) * 52;
    std::int64_t next = L.hour + 1;
    if (h - next > kYear) {
        // a year of silence: every slot is where a year of zeros leaves it
        for (int s = 0; s < kSlots; ++s) {
            L.slot_v[std::size_t(s)] = 0;
            L.slot_w[std::size_t(s)] = float(1.0 / (1.0 - kWeekKeep));
        }
        next = h;
    }
    for (; next < h; ++next) finalize_hour(L, next, 0);
    L.hour = h;
    L.hour_on = 0;
}

/* The device was on from `from` to `to` (at most a few minutes). */
void credit(Ledger& L, std::int64_t from, std::int64_t to, bool on_ac, int off) {
    while (from < to) {
        const std::int64_t h = hour_of(from, off);
        const std::int64_t end = (h + 1) * 3600 - off;
        const std::int64_t seg = std::min(to, end);
        roll_to(L, h);
        const auto sec = std::int32_t(seg - from);
        L.hour_on += sec;
        Day& d = day_at(L, day_of(from, off));
        d.on += sec;
        if (!on_ac) d.on_battery += sec;
        from = seg;
    }
}

void close_run(Ledger& L, std::int64_t length, std::int64_t now) {
    const double f = std::pow(kRunKeep, double(std::max<std::int64_t>(0, now - L.run_decayed)) / double(kRunDecay));
    L.run_sum = L.run_sum * f + double(std::max<std::int64_t>(0, length));
    L.run_weight = L.run_weight * f + 1.0;
    L.run_decayed = now;
}

std::string hours_text(int from, int to) {
    if (from == 0 && to == 24) return "all day";
    return std::to_string(from) + "-" + std::to_string(to);
}

}  // namespace

const char* gap_name(Gap g) {
    switch (g) {
    case Gap::none: return "none";
    case Gap::first: return "first";
    case Gap::shutdown: return "shutdown";
    case Gap::suspend: return "suspend";
    case Gap::unclean: return "unclean";
    case Gap::skipped: return "skipped";
    }
    return "none";
}

const char* tier_name(Tier t) {
    switch (t) {
    case Tier::unknown: return "unknown";
    case Tier::occasional: return "occasional";
    case Tier::scheduled: return "scheduled";
    case Tier::dependable: return "dependable";
    case Tier::always: return "always";
    }
    return "unknown";
}

bool reliable(Tier t) { return t == Tier::dependable || t == Tier::always; }

int slot_of(std::int64_t now, int utc_offset) { return slot_of_hour(hour_of(now, utc_offset)); }

Gap beat(Ledger& L, const Sample& s) {
    if (L.first == 0) {
        L.first = L.last = L.run_start = L.run_decayed = s.now;
        roll_to(L, hour_of(s.now, s.utc_offset));
        ++day_at(L, day_of(s.now, s.utc_offset)).starts;
        return Gap::first;
    }
    const std::int64_t dt = s.now - L.last;
    if (dt < 0) {
        /* The clock went back. A little: count nothing twice. A lot (one
         * sample from a clock set in the future, then corrected): start a new
         * run from now, or every later heartbeat would be skipped until the
         * real time caught up with the false one (Fruta review, 2026-12-20). */
        if (dt < -kGap) {
            L.last = L.run_start = L.run_decayed = s.now;
            L.stopped = std::min(L.stopped, s.now);
            roll_to(L, hour_of(s.now, s.utc_offset));
        }
        return Gap::skipped;
    }
    if (dt < kBeat - 15) {            // another process on this device counted this minute
        if (s.network_changed) ++day_at(L, day_of(s.now, s.utc_offset)).net_changes;
        return Gap::skipped;
    }
    Gap g = Gap::none;
    if (dt <= kGap) {
        credit(L, L.last, s.now, s.on_ac, s.utc_offset);
    } else {
        g = s.continuing ? Gap::suspend : L.stopped >= L.last ? Gap::shutdown : Gap::unclean;
        close_run(L, L.last - L.run_start, s.now);
        L.run_start = s.now;
        roll_to(L, hour_of(s.now, s.utc_offset));
        Day& d = day_at(L, day_of(s.now, s.utc_offset));
        if (g == Gap::suspend) ++d.suspends;
        else {
            ++d.starts;
            if (g == Gap::shutdown) ++d.shutdowns;
            else ++d.unclean;
        }
    }
    if (s.network_changed) ++day_at(L, day_of(s.now, s.utc_offset)).net_changes;
    L.last = s.now;
    return g;
}

void stop(Ledger& L, std::int64_t now, int utc_offset) {
    if (L.first == 0) return;
    // the last part-minute counts, in the local day it fell in
    if (now >= L.last && now - L.last <= kGap) {
        credit(L, L.last, now, true, utc_offset);
        L.last = now;
    }
    L.stopped = std::max(now, L.last);
}

void link(Ledger& L, const Sample& s, bool ok, bool from_internet) {
    Day& d = day_at(L, day_of(s.now, s.utc_offset));
    ++d.links_tried;
    if (ok) ++d.links_ok;
    if (ok && from_internet) L.reach.inbound_internet = s.now;
}

double slot_share(const Ledger& L, int slot) {
    if (slot < 0 || slot >= kSlots) return -1;
    const float w = L.slot_w[std::size_t(slot)];
    if (w < 0.5f) return -1;
    return clamp01(double(L.slot_v[std::size_t(slot)]) / double(w));
}

Measures measure(const Ledger& L0, std::int64_t now, int off) {
    Measures m;
    if (L0.first == 0) return m;
    Ledger L = L0;
    roll_to(L, hour_of(now, off));  // the hours since the last heartbeat were off

    m.known_days = double(now - L.first) / 86400.0;
    const std::int64_t today = day_of(now, off);
    const std::int64_t window_start = std::max(L.first, (today - (kDays - 1)) * 86400 - off);
    const double observed = double(std::max<std::int64_t>(1, now - window_start));
    std::int64_t on = 0, on_batt = 0, net = 0, susp = 0, tried = 0, ok = 0;
    int days_on = 0;
    for (const Day& d : L.days) {
        if (d.day < 0 || d.day < today - (kDays - 1) || d.day > today) continue;
        on += d.on;
        on_batt += d.on_battery;
        net += d.net_changes;
        susp += d.suspends;
        tried += d.links_tried;
        ok += d.links_ok;
        m.unclean += d.unclean;
        m.starts += d.starts;
        if (d.on > 0) ++days_on;
    }
    m.availability = clamp01(double(on) / observed);

    m.net_changes_per_day = double(net) / double(std::max(1, days_on));
    m.mobility = clamp01(1.0 - m.net_changes_per_day / 6.0);

    m.suspends_per_day = double(susp) / double(std::max(1, days_on));
    const double mains = on > 0 ? 1.0 - double(on_batt) / double(on) : (L.capacity.battery ? 0.5 : 1.0);
    m.power = clamp01(mains - 0.1 * m.suspends_per_day);

    const double gib = 1024.0 * 1024.0 * 1024.0;
    m.capacity = clamp01(0.5 * std::min(1.0, double(L.capacity.ram) / gib / 8.0) +
                         0.25 * std::min(1.0, L.capacity.cores / 4.0) +
                         0.25 * std::min(1.0, double(L.capacity.disk_free) / gib / 100.0));

    const bool inbound_recent = L.reach.inbound_internet > 0 && L.reach.inbound_internet <= now &&
                                now - L.reach.inbound_internet <= kDays * 86400;
    m.reach = inbound_recent ? 1.0
              : (L.reach.forwarded || L.reach.station_line) ? 0.7
              : L.reach.entry_points ? 0.5
                                     : 0.2;

    const double rate = tried > 0 ? double(ok) / double(tried) : 1.0;
    m.record = clamp01(rate * (1.0 - 0.1 * m.unclean));

    // Tor's weighted MTBF: past runs decay by 0.95 per 12 hours; the current run counts
    const bool running = now >= L.last && now - L.last <= kGap;
    const std::int64_t pending = (running ? now : L.last) - L.run_start;
    const double f = std::pow(kRunKeep, double(std::max<std::int64_t>(0, now - L.run_decayed)) / double(kRunDecay));
    const double w = L.run_weight * f + 1.0;
    const double mtbf = (L.run_sum * f + double(std::max<std::int64_t>(0, pending))) / w / 3600.0;
    m.mtbf_hours = w > 0 && std::isfinite(mtbf) && mtbf >= 0 ? mtbf : 0;

    double sum = 0;
    for (int s = 0; s < kSlots; ++s) {
        const double sh = slot_share(L, s);
        if (sh >= 0.5) {
            ++m.usual_hours;
            sum += sh;
        }
    }
    m.usual_share = m.usual_hours ? sum / m.usual_hours : 0;
    return m;
}

Tier tier(const Measures& m) {
    if (m.known_days < double(kKnownDays)) return Tier::unknown;
    if (m.availability >= 0.98 && m.mtbf_hours >= 7 * 24 && m.power >= 0.95 && m.reach >= 0.5 && m.mobility >= 0.9)
        return Tier::always;
    if (m.availability >= 0.90 && m.mtbf_hours >= 12 && m.mobility >= 0.8) return Tier::dependable;
    if (m.usual_hours >= 10 && m.usual_share >= 0.85 && m.mobility >= 0.5) return Tier::scheduled;
    return Tier::occasional;
}

std::string holding_back(const Measures& m) {
    auto pct = [](double x) { return std::to_string(int(std::lround(x * 100))) + "%"; };
    auto num = [](double x) {
        const long r = std::lround(x * 10);
        return std::to_string(r / 10) + (r % 10 ? "." + std::to_string(r % 10) : "");
    };
    std::vector<std::string> why;
    const Tier t = tier(m);
    if (t == Tier::unknown)
        return "measured for " + num(m.known_days) + " day(s); a tier needs " + std::to_string(kKnownDays);
    if (t == Tier::occasional) {
        if (m.usual_hours < 10) why.push_back("usually on only " + std::to_string(m.usual_hours) + " hour(s) a week (a schedule needs 10)");
        else if (m.usual_share < 0.85) why.push_back("on " + pct(m.usual_share) + " of its usual hours (a schedule needs 85%)");
        else why.push_back("changes network " + num(m.net_changes_per_day) + " times a day (a schedule needs 3 or fewer)");
    }
    if (t <= Tier::scheduled) {
        if (m.availability < 0.90) why.push_back("on " + pct(m.availability) + " of the last 30 days (dependable needs 90%)");
        if (m.mtbf_hours < 12) why.push_back("runs " + num(m.mtbf_hours) + " hours between stops on average (dependable needs 12)");
        if (m.mobility < 0.8 && !(t == Tier::occasional && m.mobility < 0.5))  // said once already, above
            why.push_back("changes network " + num(m.net_changes_per_day) + " times a day (dependable needs 1 or fewer)");
    }
    if (t == Tier::dependable) {
        if (m.availability < 0.98) why.push_back("on " + pct(m.availability) + " of the last 30 days (always needs 98%)");
        if (m.mtbf_hours < 7 * 24) why.push_back("runs " + num(m.mtbf_hours / 24) + " days between stops on average (always needs 7)");
        if (m.power < 0.95) {
            if (m.suspends_per_day >= 0.5) why.push_back("sleeps " + num(m.suspends_per_day) + " times a day");
            else why.push_back("runs on battery part of the time");
        }
        if (m.reach < 0.5) why.push_back("cannot be reached from outside its network (no entry point, no forwarded port)");
        if (m.mobility < 0.9) why.push_back("changes network " + num(m.net_changes_per_day) + " times a day");
    }
    std::string out;
    for (const auto& w : why) out += (out.empty() ? "" : "; ") + w;
    return out;
}

bool usually_on(const Ledger& L, std::int64_t now, int off) { return slot_share(L, slot_of(now, off)) >= 0.8; }

std::string schedule(const Ledger& L) {
    static const char* names[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    int usual = 0, seen = 0;
    std::array<bool, kSlots> u{};
    for (int s = 0; s < kSlots; ++s) {
        const double sh = slot_share(L, s);
        if (sh >= 0) ++seen;
        u[std::size_t(s)] = sh >= 0.5;
        if (u[std::size_t(s)]) ++usual;
    }
    if (seen == 0 || usual == 0) return "no regular hours yet";
    if (usual == kSlots) return "all the time";
    std::array<std::string, 7> day;
    for (int d = 0; d < 7; ++d) {
        std::string text;
        for (int h = 0; h < 24;) {
            if (!u[std::size_t(d * 24 + h)]) {
                ++h;
                continue;
            }
            int e = h;
            while (e < 24 && u[std::size_t(d * 24 + e)]) ++e;
            text += (text.empty() ? "" : ", ") + hours_text(h, e);
            h = e;
        }
        day[std::size_t(d)] = text;
    }
    if (std::all_of(day.begin(), day.end(), [&](const std::string& x) { return x == day[0]; })) return "every day " + day[0];
    const bool weekdays_alike = std::all_of(day.begin(), day.begin() + 5, [&](const std::string& x) { return x == day[0]; });
    if (weekdays_alike && !day[0].empty() && day[5] == day[6])
        return "weekdays " + day[0] + (day[5].empty() ? std::string() : "; weekends " + day[5]);
    std::string out;
    for (int d = 0; d < 7; ++d)
        if (!day[std::size_t(d)].empty()) out += (out.empty() ? "" : "; ") + std::string(names[d]) + " " + day[std::size_t(d)];
    return out;
}

std::string reticulum_mode(const Measures& m) {
    return m.known_days >= 1 && m.mobility < 0.5 ? "roaming" : "gateway";
}

Summary summary(const Ledger& L, std::int64_t now, int off, bool serves) {
    const Measures m = measure(L, now, off);
    auto r2 = [](double x) { return std::round(x * 100) / 100; };
    Summary s;
    s.tier = tier(m);
    s.availability = r2(m.availability);
    s.reach = r2(m.reach);
    s.mobility = r2(m.mobility);
    s.power = r2(m.power);
    s.capacity = r2(m.capacity);
    s.record = r2(m.record);
    if (serves) s.schedule = schedule(L);
    return s;
}

std::string to_json(const Ledger& L) {
    auto slots = [](const std::array<float, kSlots>& a) {
        json j = json::array();
        for (float v : a) j.push_back(std::round(double(v) * 1000) / 1000);
        return j;
    };
    json days = json::array();
    for (const Day& d : L.days) {
        if (d.day < 0) continue;
        // one row a day, in the order of "day_fields"
        days.push_back(json::array({d.day, d.on, d.on_battery, d.net_changes, d.suspends, d.starts, d.shutdowns,
                                    d.unclean, d.links_tried, d.links_ok}));
    }
    const json j{{"format", L.format},
                 {"note", "this device's own record of when it was on: it never leaves this device"},
                 {"first", L.first},
                 {"last", L.last},
                 {"stopped", L.stopped},
                 {"run_start", L.run_start},
                 {"run_sum", L.run_sum},
                 {"run_weight", L.run_weight},
                 {"run_decayed", L.run_decayed},
                 {"hour", L.hour},
                 {"hour_on", L.hour_on},
                 {"slot_v", slots(L.slot_v)},
                 {"slot_w", slots(L.slot_w)},
                 {"day_fields", {"day", "on", "on_battery", "net_changes", "suspends", "starts", "shutdowns", "unclean",
                                 "links_tried", "links_ok"}},
                 {"days", days},
                 {"reach",
                  {{"entry_points", L.reach.entry_points},
                   {"forwarded", L.reach.forwarded},
                   {"station_line", L.reach.station_line},
                   {"inbound_internet", L.reach.inbound_internet}}},
                 {"capacity",
                  {{"cores", L.capacity.cores},
                   {"ram", L.capacity.ram},
                   {"disk_free", L.capacity.disk_free},
                   {"battery", L.capacity.battery}}}};
    return j.dump();
}

namespace {
constexpr std::int64_t kMaxTime = std::int64_t(1) << 40;  // about the year 36,800: past it, a value is damage
bool sane_time(std::int64_t t) { return t >= 0 && t < kMaxTime; }
bool from_json_ledger(const std::string& text, Ledger& out, std::string* error);
bool from_json_seen(const std::string& text, Observations& out, std::string* error);
}  // namespace

/* A hand-edited or damaged file must be refused, never half-read and never a
 * crash: a value of the wrong type throws inside the JSON library, so the
 * readers are wrapped, and every number is checked for its range after
 * (Fruta review, 2026-12-20). */
bool from_json(const std::string& text, Ledger& out, std::string* error) {
    try {
        Ledger L;
        if (!from_json_ledger(text, L, error)) return false;
        const bool times = sane_time(L.first) && sane_time(L.last) && sane_time(L.stopped) && sane_time(L.run_start) &&
                           sane_time(L.run_decayed) && sane_time(L.reach.inbound_internet) && L.hour >= -1 &&
                           L.hour < kMaxTime / 3600 && L.hour_on >= 0 && L.hour_on <= 3600;
        const bool runs = std::isfinite(L.run_sum) && std::isfinite(L.run_weight) && L.run_sum >= 0 &&
                          L.run_weight >= 0 && L.run_sum < 1e12 && L.run_weight < 1e6;
        if (!times || !runs) {
            if (error) *error = !times ? "a time out of range" : "a run length out of range";
            return false;
        }
        const float wmax = float(1.0 / (1.0 - kWeekKeep)) + 0.01f;
        for (int k = 0; k < kSlots; ++k) {
            float& w = L.slot_w[std::size_t(k)];
            float& v = L.slot_v[std::size_t(k)];
            if (!std::isfinite(w) || !std::isfinite(v)) {
                if (error) *error = "a slot out of range";
                return false;
            }
            w = std::min(w, wmax);
            v = std::min(v, w);
        }
        for (Day& d : L.days) d.links_ok = std::min(d.links_ok, d.links_tried);
        out = L;
        return true;
    } catch (const json::exception& e) {
        if (error) *error = std::string("a value of the wrong type (") + e.what() + ")";
        return false;
    }
}

namespace {
bool from_json_ledger(const std::string& text, Ledger& out, std::string* error) {
    const json j = json::parse(text, nullptr, false);
    if (!j.is_object()) {
        if (error) *error = "not a JSON object";
        return false;
    }
    if (j.value("format", 0) != 1) {
        if (error) *error = "unknown format";
        return false;
    }
    Ledger L;
    L.first = j.value("first", std::int64_t(0));
    L.last = j.value("last", std::int64_t(0));
    L.stopped = j.value("stopped", std::int64_t(0));
    L.run_start = j.value("run_start", std::int64_t(0));
    L.run_sum = j.value("run_sum", 0.0);
    L.run_weight = j.value("run_weight", 0.0);
    L.run_decayed = j.value("run_decayed", std::int64_t(0));
    L.hour = j.value("hour", std::int64_t(-1));
    L.hour_on = j.value("hour_on", 0);
    auto slots = [&](const char* k, std::array<float, kSlots>& a) {
        const auto it = j.find(k);
        if (it == j.end() || !it->is_array() || it->size() != std::size_t(kSlots)) return false;
        for (int s = 0; s < kSlots; ++s) {
            const json& v = (*it)[std::size_t(s)];
            if (!v.is_number()) return false;
            a[std::size_t(s)] = float(std::max(0.0, v.get<double>()));
        }
        return true;
    };
    if (!slots("slot_v", L.slot_v) || !slots("slot_w", L.slot_w)) {
        if (error) *error = "slots missing or malformed";
        return false;
    }
    if (const auto it = j.find("days"); it != j.end() && it->is_array())
        for (const json& d : *it) {
            if (!d.is_array() || d.size() != 10) continue;
            bool numbers = true;
            for (const json& v : d) numbers = numbers && v.is_number_integer() && v.get<std::int64_t>() >= 0;
            if (!numbers) continue;
            const std::int64_t n = d[0].get<std::int64_t>();
            Day& x = L.days[std::size_t(pmod(n, kDays))];
            if (x.day > n) continue;  // a newer day already holds the slot
            auto at = [&](std::size_t i) { return d[i].get<std::int64_t>(); };
            x = Day{};
            x.day = n;
            x.on = std::int32_t(std::min<std::int64_t>(at(1), 86400));
            x.on_battery = std::int32_t(std::min<std::int64_t>(at(2), 86400));
            x.net_changes = std::uint16_t(std::min<std::int64_t>(at(3), 65535));
            x.suspends = std::uint16_t(std::min<std::int64_t>(at(4), 65535));
            x.starts = std::uint16_t(std::min<std::int64_t>(at(5), 65535));
            x.shutdowns = std::uint16_t(std::min<std::int64_t>(at(6), 65535));
            x.unclean = std::uint16_t(std::min<std::int64_t>(at(7), 65535));
            x.links_tried = std::uint32_t(std::min<std::int64_t>(at(8), 0xffffffffLL));
            x.links_ok = std::uint32_t(std::min<std::int64_t>(at(9), 0xffffffffLL));
        }
    if (const auto it = j.find("reach"); it != j.end() && it->is_object()) {
        L.reach.entry_points = it->value("entry_points", false);
        L.reach.forwarded = it->value("forwarded", false);
        L.reach.station_line = it->value("station_line", false);
        L.reach.inbound_internet = it->value("inbound_internet", std::int64_t(0));
    }
    if (const auto it = j.find("capacity"); it != j.end() && it->is_object()) {
        L.capacity.cores = it->value("cores", 0);
        L.capacity.ram = it->value("ram", std::uint64_t(0));
        L.capacity.disk_free = it->value("disk_free", std::uint64_t(0));
        L.capacity.battery = it->value("battery", false);
    }
    out = L;
    return true;
}

}  // namespace

/* ── a member's view ─────────────────────────────────────────────────────── */

namespace {

Tries& tries_at(Observed& o, std::int64_t d) {
    Tries& x = o.days[std::size_t(pmod(d, kDays))];
    if (x.day != d) {
        x = Tries{};
        x.day = d;
    }
    return x;
}

int tier_rank(const Path& p) {
    switch (p.tier) {
    case Tier::always: return 4;
    case Tier::dependable: return 3;
    case Tier::scheduled: return p.usually_on_now ? 3 : 1;
    case Tier::unknown: return 2;  // nothing published: neither trusted nor doubted
    case Tier::occasional: return 1;
    }
    return 2;
}

constexpr double kClaimBelieved = 0.9;  // own success rate a claimed tier above unknown needs

int kind_rank(const std::string& k) { return k == "station" ? 3 : k == "lan" ? 2 : k == "radio" ? 1 : 0; }

bool private_v4(unsigned a, unsigned b) {
    return a == 10 || a == 127 || (a == 172 && b >= 16 && b <= 31) || (a == 192 && b == 168) || (a == 169 && b == 254) ||
           a == 0;
}

}  // namespace

void observe(Observations& O, const std::string& id, const std::string& kind, std::int64_t now, int off, bool ok) {
    if (id.empty()) return;
    auto it = std::find_if(O.servers.begin(), O.servers.end(), [&](const Observed& o) { return o.id == id; });
    Observed o;
    if (it != O.servers.end()) {
        o = *it;
        O.servers.erase(it);
    } else {
        o.id = id;
    }
    if (!kind.empty()) o.kind = kind;
    o.last_try = now;
    Tries& t = tries_at(o, day_of(now, off));
    ++t.tried;
    if (ok) {
        ++t.ok;
        o.last_ok = now;
        o.streak = 0;
    } else {
        o.last_fail = now;
        if (o.streak++ == 0) o.streak_since = now;
    }
    O.servers.insert(O.servers.begin(), std::move(o));  // most recently tried first
    if (O.servers.size() > kObservedMax) O.servers.resize(kObservedMax);
}

const Observed* find(const Observations& O, const std::string& id) {
    for (const auto& o : O.servers)
        if (o.id == id) return &o;
    return nullptr;
}

View view_of(const Observed& o, std::int64_t now, int off) {
    View v;
    const std::int64_t today = day_of(now, off);
    double num = 0, den = 0;
    std::uint64_t tried64 = 0, ok64 = 0;
    for (const Tries& t : o.days) {
        if (t.day < 0 || t.day < today - (kDays - 1) || t.day > today) continue;
        tried64 += t.tried;
        ok64 += std::min(t.ok, t.tried);
        const double w = std::pow(0.8, double(today - t.day));
        num += w * std::min(t.ok, t.tried);
        den += w * t.tried;
    }
    v.tried = int(std::min<std::uint64_t>(tried64, 1u << 30));
    v.ok = int(std::min<std::uint64_t>(ok64, 1u << 30));
    v.success = den > 0 ? clamp01(num / den) : 1.0;
    v.down = o.streak >= 2;
    if (v.down && o.streak_since > 0 && o.streak_since <= now) v.hours_down = double(now - o.streak_since) / 3600.0;
    return v;
}

std::vector<std::size_t> ladder(const std::vector<Path>& paths, const Observations& O, std::int64_t now, int off) {
    struct Key {
        int up, reached, tier, kind;
        double success;
    };
    std::vector<Key> keys;
    keys.reserve(paths.size());
    for (const Path& p : paths) {
        View v;
        if (const Observed* o = find(O, p.id)) v = view_of(*o, now, off);
        const int reached = v.ok > 0 ? 1 : 0;
        int tier = tier_rank(p);
        // A published tier is a claim anyone with the room key could have written
        // (deltas are unsigned): believed only as far as this member's own record
        // bears it out.
        if (reached && v.success < kClaimBelieved && tier > 2) tier = 2;
        keys.push_back({v.down ? 0 : 1, reached, tier, kind_rank(p.kind), v.success});
    }
    std::vector<std::size_t> order(paths.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const Key &x = keys[a], &y = keys[b];
        if (x.up != y.up) return x.up > y.up;
        if (x.reached != y.reached) return x.reached > y.reached;
        if (x.tier != y.tier) return x.tier > y.tier;
        if (x.kind != y.kind) return x.kind > y.kind;
        return x.success > y.success;
    });
    return order;
}

namespace {
/* An IPv6 address in text to its 16 bytes (with "::" and a dotted IPv4 tail).
 * False for anything that is not one. */
bool parse_v6(const std::string& a, std::array<unsigned char, 16>& out) {
    std::vector<std::string> head, tail;
    std::vector<std::string>* side = &head;
    std::size_t i = 0;
    bool gap = false;
    if (a.rfind("::", 0) == 0) gap = true, side = &tail, i = 2;
    std::string part;
    for (; i <= a.size(); ++i) {
        const char c = i < a.size() ? a[i] : ':';
        if (c == ':') {
            if (part.empty()) {
                if (i == a.size() && gap && side->empty()) break;  // "x::" ends here
                if (gap || i + 1 > a.size()) return false;
                gap = true;
                side = &tail;
                continue;
            }
            side->push_back(part);
            part.clear();
            if (i + 1 < a.size() && a[i + 1] == ':') {
                if (gap) return false;
                gap = true;
                side = &tail;
                ++i;
            }
        } else {
            part += c;
        }
    }
    std::vector<unsigned> words;
    auto take = [&](std::vector<std::string>& groups, bool last_side, std::vector<unsigned>& w) {
        for (std::size_t k = 0; k < groups.size(); ++k) {
            const std::string& g = groups[k];
            if (g.find('.') != std::string::npos) {  // an IPv4 tail, last only
                unsigned p[4];
                char extra = 0;
                if (!last_side || k + 1 != groups.size() ||
                    std::sscanf(g.c_str(), "%u.%u.%u.%u%c", &p[0], &p[1], &p[2], &p[3], &extra) != 4 || p[0] > 255 ||
                    p[1] > 255 || p[2] > 255 || p[3] > 255)
                    return false;
                w.push_back(p[0] << 8 | p[1]);
                w.push_back(p[2] << 8 | p[3]);
                continue;
            }
            if (g.empty() || g.size() > 4) return false;
            unsigned v = 0;
            for (char c : g) {
                if (!std::isxdigit((unsigned char)c)) return false;
                v = v * 16 + unsigned(std::isdigit((unsigned char)c) ? c - '0' : std::tolower((unsigned char)c) - 'a' + 10);
            }
            w.push_back(v);
        }
        return true;
    };
    std::vector<unsigned> hw, tw;
    if (!take(head, !gap, hw) || !take(tail, true, tw)) return false;
    if (gap ? hw.size() + tw.size() > 7 : hw.size() != 8) return false;
    words = hw;
    words.resize(8 - tw.size(), 0);
    words.insert(words.end(), tw.begin(), tw.end());
    for (int k = 0; k < 8; ++k) out[std::size_t(2 * k)] = (unsigned char)(words[std::size_t(k)] >> 8),
                                out[std::size_t(2 * k + 1)] = (unsigned char)(words[std::size_t(k)] & 0xff);
    return true;
}
}  // namespace

bool beyond_lan(const std::string& address) {
    std::string a = address;
    if (!a.empty() && a.front() == '[') {  // [v6] or [v6]:port
        const auto close = a.find(']');
        if (close == std::string::npos) return false;
        a = a.substr(1, close - 1);
    }
    if (const auto pct = a.find('%'); pct != std::string::npos) a.resize(pct);  // a zone
    if (a.empty()) return false;
    unsigned p[4];
    char tail = 0;
    if (a.find(':') == a.rfind(':') && a.find('.') != std::string::npos) {  // v4, or v4:port
        const std::string host = a.substr(0, a.find(':'));
        if (std::sscanf(host.c_str(), "%u.%u.%u.%u%c", &p[0], &p[1], &p[2], &p[3], &tail) != 4 || p[0] > 255 ||
            p[1] > 255 || p[2] > 255 || p[3] > 255)
            return false;
        return !private_v4(p[0], p[1]);
    }
    std::array<unsigned char, 16> b{};
    if (!parse_v6(a, b)) return false;  // not an address: never counted as the internet
    bool zero10 = true;
    for (int k = 0; k < 10; ++k) zero10 = zero10 && b[std::size_t(k)] == 0;
    if (zero10 && b[10] == 0xff && b[11] == 0xff) return !private_v4(b[12], b[13]);  // IPv4-mapped
    bool all_zero = zero10 && b[10] == 0 && b[11] == 0 && b[12] == 0 && b[13] == 0 && b[14] == 0;
    if (all_zero && (b[15] == 0 || b[15] == 1)) return false;  // :: and ::1
    if (b[0] == 0xfe && (b[1] & 0xc0) == 0x80) return false;   // fe80::/10, link-local
    if ((b[0] & 0xfe) == 0xfc) return false;                   // fc00::/7, unique local
    return true;
}

std::string to_json(const Observations& O) {
    json servers = json::array();
    for (const Observed& o : O.servers) {
        json days = json::array();
        for (const Tries& t : o.days)
            if (t.day >= 0) days.push_back(json::array({t.day, t.tried, t.ok}));
        servers.push_back({{"id", o.id},
                           {"kind", o.kind},
                           {"last_try", o.last_try},
                           {"last_ok", o.last_ok},
                           {"last_fail", o.last_fail},
                           {"streak", o.streak},
                           {"streak_since", o.streak_since},
                           {"days", days}});
    }
    return json{{"format", O.format},
                {"note", "what this device saw of the servers it tried: it never leaves this device"},
                {"servers", servers}}
        .dump();
}

bool from_json(const std::string& text, Observations& out, std::string* error) {
    try {
        Observations O;
        if (!from_json_seen(text, O, error)) return false;
        for (Observed& o : O.servers) {
            if (!sane_time(o.last_try) || !sane_time(o.last_ok) || !sane_time(o.last_fail) || !sane_time(o.streak_since)) {
                if (error) *error = "a time out of range";
                return false;
            }
        }
        out = std::move(O);
        return true;
    } catch (const json::exception& e) {
        if (error) *error = std::string("a value of the wrong type (") + e.what() + ")";
        return false;
    }
}

namespace {
bool from_json_seen(const std::string& text, Observations& out, std::string* error) {
    const json j = json::parse(text, nullptr, false);
    if (!j.is_object() || j.value("format", 0) != 1 || !j.contains("servers") || !j["servers"].is_array()) {
        if (error) *error = "not an observations file";
        return false;
    }
    Observations O;
    for (const json& s : j["servers"]) {
        if (!s.is_object() || !s.contains("id") || !s["id"].is_string()) continue;
        Observed o;
        o.id = s["id"].get<std::string>();
        if (o.id.empty() || o.id.size() > 128) continue;
        o.kind = s.value("kind", std::string());
        o.last_try = s.value("last_try", std::int64_t(0));
        o.last_ok = s.value("last_ok", std::int64_t(0));
        o.last_fail = s.value("last_fail", std::int64_t(0));
        o.streak = s.value("streak", std::uint32_t(0));
        o.streak_since = s.value("streak_since", std::int64_t(0));
        if (const auto d = s.find("days"); d != s.end() && d->is_array())
            for (const json& t : *d) {
                if (!t.is_array() || t.size() != 3 || !t[0].is_number_integer() || !t[1].is_number_integer() ||
                    !t[2].is_number_integer())
                    continue;
                const std::int64_t n = t[0].get<std::int64_t>();
                if (n < 0) continue;
                Tries& x = o.days[std::size_t(pmod(n, kDays))];
                if (x.day > n) continue;
                x.day = n;
                x.tried = std::uint32_t(std::clamp<std::int64_t>(t[1].get<std::int64_t>(), 0, 0xffffffffLL));
                x.ok = std::uint32_t(std::clamp<std::int64_t>(t[2].get<std::int64_t>(), 0, x.tried));
            }
        O.servers.push_back(std::move(o));
        if (O.servers.size() >= kObservedMax) break;
    }
    out = std::move(O);
    return true;
}

}  // namespace

}  // namespace hormiga::reliability
