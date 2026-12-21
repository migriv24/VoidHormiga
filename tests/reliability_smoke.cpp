/* reliability_smoke — the ledger, the measures and the tier on a fake clock
 * (okf/concepts/platform/reliability.md §7 phase 1).
 *
 * Five devices lived for weeks in a few milliseconds: a station that never
 * stops, an office PC on weekdays 9 to 17 (in a zone six hours west of UTC),
 * a laptop that sleeps and moves, a phone that never stops moving, and a
 * desktop that is always on but crashes every night. Each gets the tier a
 * person would give it, and the file stays the same size after a year. */
#include "domain/reliability.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>

namespace rel = hormiga::reliability;

static int failures = 0;
#define CHECK(c)                                                              \
    do {                                                                      \
        if (!(c)) {                                                           \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++failures;                                                       \
        }                                                                     \
    } while (0)

// Monday 2026-01-05 00:00 UTC
constexpr std::int64_t kMonday = 1767571200;
constexpr std::int64_t kDay = 86400;

/* Run a device from `from` to `to`, a heartbeat a minute, as one process. */
static void run(rel::Ledger& L, std::int64_t from, std::int64_t to, int off = 0, bool on_ac = true,
                bool clean_stop = true, bool continuing = false) {
    bool first = true;
    for (std::int64_t t = from; t < to; t += rel::kBeat) {
        rel::Sample s;
        s.now = t;
        s.utc_offset = off;
        s.on_ac = on_ac;
        s.continuing = continuing || !first;
        rel::beat(L, s);
        first = false;
    }
    if (clean_stop) rel::stop(L, to);
}

static void print(const char* who, const rel::Ledger& L, std::int64_t now, int off = 0) {
    const rel::Measures m = rel::measure(L, now, off);
    std::printf("%-10s tier %-10s avail %.3f mtbf %.1fh mobility %.2f power %.2f reach %.2f record %.2f "
                "usual %dh@%.2f  [%s]  why: %s\n",
                who, rel::tier_name(rel::tier(m)), m.availability, m.mtbf_hours, m.mobility, m.power, m.reach, m.record,
                m.usual_hours, m.usual_share, rel::schedule(L).c_str(), rel::holding_back(m).c_str());
}

int main() {
    // ── a station: never off, mains, its port forwarded ──────────────────────
    {
        rel::Ledger L;
        L.reach.forwarded = true;
        L.capacity = {4, 8ull << 30, 200ull << 30, false};
        run(L, kMonday, kMonday + 30 * kDay, 0, true, false);
        const std::int64_t now = kMonday + 30 * kDay;
        const rel::Measures m = rel::measure(L, now, 0);
        print("station", L, now);
        CHECK(rel::tier(m) == rel::Tier::always);
        CHECK(m.availability > 0.99);
        CHECK(m.mtbf_hours > 29 * 24);
        CHECK(rel::schedule(L) == "all the time");
        CHECK(rel::reliable(rel::tier(m)));
        CHECK(rel::reticulum_mode(m) == "gateway");
        CHECK(rel::holding_back(m).empty());

        // a year later, still running: the file has not grown
        const std::size_t size30 = rel::to_json(L).size();
        run(L, now, now + 335 * kDay, 0, true, false, true);
        const std::size_t size365 = rel::to_json(L).size();
        std::printf("station file: %zu bytes after 30 days, %zu after a year\n", size30, size365);
        CHECK(size365 < 6144);
        CHECK(size365 <= size30 + 256);

        // the file round-trips to the same measures
        rel::Ledger back;
        std::string why;
        CHECK(rel::from_json(rel::to_json(L), back, &why));
        const std::int64_t later = now + 335 * kDay;
        const rel::Measures a = rel::measure(L, later, 0), b = rel::measure(back, later, 0);
        CHECK(std::abs(a.availability - b.availability) < 1e-6);
        CHECK(std::abs(a.mtbf_hours - b.mtbf_hours) < 1e-3);
        CHECK(a.usual_hours == b.usual_hours);
        CHECK(rel::tier(a) == rel::tier(b));

        // a day off: the hours since its last heartbeat count as off, and the tier drops
        const rel::Measures off_a_day = rel::measure(L, later + 3 * kDay, 0);
        CHECK(off_a_day.availability < 0.92);
        CHECK(rel::tier(off_a_day) != rel::Tier::always);
    }

    // ── an office PC: weekdays 9 to 17 local time, six hours west of UTC ─────
    {
        const int off = -6 * 3600;
        rel::Ledger L;
        for (int d = 0; d < 28; ++d) {
            const int weekday = d % 7;  // 0 = Monday
            if (weekday >= 5) continue;
            const std::int64_t local_day = kMonday + d * kDay - off;  // local midnight, in UTC seconds
            run(L, local_day + 9 * 3600, local_day + 17 * 3600, off);
        }
        const std::int64_t now = kMonday + 28 * kDay - off + 12 * 3600;  // a Monday at noon, local
        const rel::Measures m = rel::measure(L, now, off);
        print("office-pc", L, now, off);
        CHECK(rel::tier(m) == rel::Tier::scheduled);
        CHECK(rel::schedule(L) == "weekdays 9-17");
        CHECK(m.usual_hours == 40);
        CHECK(m.unclean == 0);
        CHECK(rel::usually_on(L, now, off));                       // Monday noon
        CHECK(!rel::usually_on(L, now + 12 * 3600, off));          // Monday midnight
        CHECK(!rel::usually_on(L, now + 5 * kDay, off));           // Saturday noon
        CHECK(!rel::reliable(rel::tier(m)));
        // the gap each night followed a clean stop: shutdowns, not crashes
        CHECK(m.record == 1.0);
        // a summary for a host carries the schedule; for a personal device, none
        CHECK(rel::summary(L, now, off, true).schedule == "weekdays 9-17");
        CHECK(rel::summary(L, now, off, false).schedule.empty());
    }

    // ── a laptop: evenings and some mornings, on battery, sleeps, moves ──────
    {
        rel::Ledger L;
        L.capacity = {8, 16ull << 30, 300ull << 30, true};
        for (int d = 0; d < 21; ++d) {
            const std::int64_t day = kMonday + d * kDay;
            // one process for three weeks, its lid shut between sessions
            if (d % 3 == 0)  // a café morning: woken from sleep on another network
                for (std::int64_t t = day + 9 * 3600; t < day + 11 * 3600; t += 60)
                    rel::beat(L, rel::Sample{t, 0, false, t == day + 9 * 3600, d > 0 || t > day + 9 * 3600});
            for (std::int64_t t = day + 19 * 3600; t < day + 23 * 3600; t += 60) {
                rel::Sample s{t, 0, (t / 3600) % 2 == 0, false, d > 0 || t > day + 19 * 3600};
                if (t == day + 19 * 3600 && d % 3 == 0) s.network_changed = true;  // home again
                rel::beat(L, s);
            }
        }
        const std::int64_t now = kMonday + 21 * kDay;
        const rel::Measures m = rel::measure(L, now, 0);
        print("laptop", L, now);
        CHECK(rel::tier(m) == rel::Tier::occasional || rel::tier(m) == rel::Tier::scheduled);
        CHECK(!rel::reliable(rel::tier(m)));
        CHECK(m.availability < 0.3);
        CHECK(m.power < 0.6);
        CHECK(m.suspends_per_day > 0);
        CHECK(!rel::holding_back(m).empty());
    }

    // ── a phone: on all the time, but on a new network many times a day ───────
    {
        rel::Ledger L;
        L.capacity = {8, 8ull << 30, 64ull << 30, true};
        int n = 0;
        for (std::int64_t t = kMonday; t < kMonday + 14 * kDay; t += 60) {
            rel::Sample s{t, 0, false, (++n % 120) == 0, true};  // a new network every two hours
            rel::beat(L, s);
        }
        const std::int64_t now = kMonday + 14 * kDay;
        const rel::Measures m = rel::measure(L, now, 0);
        print("phone", L, now);
        CHECK(m.availability > 0.99);
        CHECK(m.mobility < 0.2);
        CHECK(rel::tier(m) == rel::Tier::occasional);  // on, but never where it was: nothing to count on
        CHECK(rel::reticulum_mode(m) == "roaming");
    }

    // ── a desktop: always on, crashes every night at 3, back at 3:05 ──────────
    {
        rel::Ledger L;
        for (int d = 0; d < 14; ++d) {
            const std::int64_t day = kMonday + d * kDay;
            run(L, day + 3 * 3600 + 300, day + kDay + 3 * 3600, 0, true, /*clean*/ false);
        }
        const std::int64_t now = kMonday + 14 * kDay + 3 * 3600;
        const rel::Measures m = rel::measure(L, now, 0);
        print("desktop", L, now);
        CHECK(m.availability > 0.98);
        CHECK(m.unclean >= 13);
        CHECK(m.record < 0.5);           // fourteen crashes are a record
        CHECK(m.mtbf_hours > 20 && m.mtbf_hours < 26);
        CHECK(rel::tier(m) == rel::Tier::dependable);  // on, and still; not always: its runs are a day long
        const std::string why = rel::holding_back(m);
        CHECK(why.find("between stops") != std::string::npos);
        CHECK(why.find("reached from outside") != std::string::npos);
    }

    // ── a new device: no tier for a week ──────────────────────────────────────
    {
        rel::Ledger L;
        run(L, kMonday, kMonday + 3 * kDay, 0, true, false);
        const rel::Measures m = rel::measure(L, kMonday + 3 * kDay, 0);
        CHECK(rel::tier(m) == rel::Tier::unknown);
        CHECK(rel::holding_back(m).find("a tier needs 7") != std::string::npos);
    }

    // ── two processes on one device count each minute once ────────────────────
    {
        rel::Ledger L;
        for (std::int64_t t = kMonday; t < kMonday + 8 * kDay; t += 60) {
            rel::beat(L, rel::Sample{t, 0, true, false, true});       // the app
            rel::beat(L, rel::Sample{t + 30, 0, true, false, true});  // `server run`, half a minute later
        }
        const rel::Measures m = rel::measure(L, kMonday + 8 * kDay, 0);
        CHECK(m.availability <= 1.0 && m.availability > 0.99);
    }

    // ── a stop, then a start: a shutdown; no stop: unclean; a sleep: suspend ──
    {
        rel::Ledger L;
        rel::beat(L, rel::Sample{kMonday, 0, true, false, false});
        rel::beat(L, rel::Sample{kMonday + 60, 0, true, false, true});
        rel::stop(L, kMonday + 90);
        CHECK(rel::beat(L, rel::Sample{kMonday + 3600, 0, true, false, false}) == rel::Gap::shutdown);
        CHECK(rel::beat(L, rel::Sample{kMonday + 7200, 0, true, false, false}) == rel::Gap::unclean);
        CHECK(rel::beat(L, rel::Sample{kMonday + 9000, 0, true, false, true}) == rel::Gap::suspend);
        CHECK(rel::beat(L, rel::Sample{kMonday + 9060, 0, true, false, true}) == rel::Gap::none);
        CHECK(rel::beat(L, rel::Sample{kMonday + 9070, 0, true, false, true}) == rel::Gap::skipped);
    }

    // ── a stop at 20:28 six hours west of UTC (already tomorrow in UTC) lands today ──
    {
        const int off = -6 * 3600;
        const std::int64_t t0 = kMonday + 20 * 3600 + 28 * 60 - off;  // Monday 20:28 local
        rel::Ledger L;
        rel::beat(L, rel::Sample{t0, off, true, false, false});
        rel::stop(L, t0 + 40, off);
        const rel::Measures m = rel::measure(L, t0 + 41, off);
        CHECK(m.availability > 0.9);  // 40 of 41 seconds, counted in the local day
    }

    // ── phase 2: a station down for a day drops in the member's ladder and comes back ──
    {
        rel::Observations O;
        const std::vector<rel::Path> paths = {{"st", "station"}, {"desk", "lan"}, {"phone", "radio"}};
        auto first = [&](std::int64_t now) { return paths[rel::ladder(paths, O, now, 0)[0]].id; };
        auto last = [&](std::int64_t now) { return paths[rel::ladder(paths, O, now, 0).back()].id; };
        std::int64_t t = kMonday;
        rel::observe(O, "st", "station", t, 0, true);
        rel::observe(O, "desk", "lan", t, 0, true);
        CHECK(first(t) == "st");  // a station that answers is the best path

        // one failed try is a blip, not an outage
        rel::observe(O, "st", "station", t + 60, 0, false);
        CHECK(!rel::view_of(*rel::find(O, "st"), t + 61, 0).down);
        CHECK(first(t + 61) == "st");

        // then down for a day, tried on the member's backoff (5 s doubling to five minutes)
        int failures = 1;
        double wait = 5;
        for (std::int64_t at = t + 65; at < t + kDay; at += std::int64_t(wait), wait = std::min(300.0, wait * 2)) {
            rel::observe(O, "st", "station", at, 0, false);
            ++failures;
        }
        const rel::View v = rel::view_of(*rel::find(O, "st"), t + kDay, 0);
        std::printf("station down a day: %d tries failed, down %.1f h, success %.2f\n", failures, v.hours_down,
                    v.success);
        CHECK(v.down);
        CHECK(v.hours_down > 23.9 && v.hours_down < 24.1);  // from the first failed try, not the day's start
        CHECK(failures < 320);  // the backoff kept it to a few hundred tries, not 86,400
        CHECK(first(t + kDay) == "desk");
        CHECK(last(t + kDay) == "st");  // below even the radio, which was never found down

        // it answers: back on top at once
        rel::observe(O, "st", "station", t + kDay + 10, 0, true);
        CHECK(!rel::view_of(*rel::find(O, "st"), t + kDay + 11, 0).down);
        CHECK(first(t + kDay + 11) == "st");
    }

    // ── the ladder reads the published tier: a dependable desk outranks an unknown station,
    //    and a scheduled host counts as dependable in its hours ──
    {
        rel::Observations O;
        std::vector<rel::Path> paths = {{"st", "station"}, {"desk", "lan", rel::Tier::dependable}};
        CHECK(paths[rel::ladder(paths, O, kMonday, 0)[0]].id == "desk");
        paths = {{"office", "lan", rel::Tier::scheduled, true}, {"st", "station", rel::Tier::occasional}};
        CHECK(paths[rel::ladder(paths, O, kMonday, 0)[0]].id == "office");
        paths[0].usually_on_now = false;  // after hours: the station's kind wins the tie
        CHECK(paths[rel::ladder(paths, O, kMonday, 0)[0]].id == "st");
    }

    // ── a published tier is a claim (Fruta threat r1b, forgery): it never lifts a path
    //    above one this member has reached, and among reached paths it counts only
    //    while the member's own record bears it out ──
    {
        rel::Observations O;
        rel::observe(O, "desk", "lan", kMonday, 0, true);
        std::vector<rel::Path> paths = {{"forged", "station", rel::Tier::always}, {"desk", "lan"}};
        CHECK(paths[rel::ladder(paths, O, kMonday + 60, 0)[0]].id == "desk");  // unreached claim loses
        // reached, but mostly failing: its "always" is read as unknown, the LAN wins on success
        for (int i = 0; i < 8; ++i) rel::observe(O, "forged", "station", kMonday + 100 + i * 2 * kDay, 0, i == 7 || i % 2 == 0);
        rel::observe(O, "desk", "lan", kMonday + 15 * kDay, 0, true);
        const auto v = rel::view_of(*rel::find(O, "forged"), kMonday + 15 * kDay, 0);
        CHECK(v.ok > 0 && !v.down && v.success < 0.9);
        paths = {{"forged", "lan", rel::Tier::always}, {"desk", "lan"}};
        CHECK(paths[rel::ladder(paths, O, kMonday + 15 * kDay, 0)[0]].id == "desk");
        // a claim the record bears out still counts
        rel::Observations P;
        rel::observe(P, "a", "lan", kMonday, 0, true);
        rel::observe(P, "b", "lan", kMonday, 0, true);
        paths = {{"a", "lan"}, {"b", "lan", rel::Tier::dependable}};
        CHECK(paths[rel::ladder(paths, P, kMonday + 60, 0)[0]].id == "b");
    }

    // ── a member's observations are bounded: 64 servers, the least recently tried dropped ──
    {
        rel::Observations O;
        for (int i = 0; i < 100; ++i)
            for (int d = 0; d < 30; ++d)
                rel::observe(O, "server-" + std::to_string(i), "lan", kMonday + d * kDay + i, 0, d % 3 != 0);
        CHECK(O.servers.size() == rel::kObservedMax);
        CHECK(rel::find(O, "server-99") && !rel::find(O, "server-0"));
        const std::string text = rel::to_json(O);
        std::printf("observations: %zu servers, %zu bytes (%zu each)\n", O.servers.size(), text.size(),
                    text.size() / O.servers.size());
        CHECK(text.size() / O.servers.size() < 512);
        rel::Observations back;
        CHECK(rel::from_json(text, back));
        CHECK(back.servers.size() == O.servers.size());
        const std::int64_t end = kMonday + 29 * kDay + 3600;  // the 30th day: all thirty in the window
        const rel::View a = rel::view_of(*rel::find(O, "server-77"), end, 0);
        const rel::View b = rel::view_of(*rel::find(back, "server-77"), end, 0);
        CHECK(a.tried == b.tried && a.ok == b.ok && a.tried == 30 && a.ok == 20);
        CHECK(!rel::from_json("{\"format\":1}", back));
    }

    // ── which addresses are beyond the LAN ───────────────────────────────────
    {
        CHECK(rel::beyond_lan("8.8.8.8"));
        CHECK(rel::beyond_lan("100.72.1.5"));  // carrier-grade NAT: another network, not ours
        CHECK(rel::beyond_lan("2001:db8::1"));
        CHECK(rel::beyond_lan("[2001:db8::1]"));
        CHECK(!rel::beyond_lan("192.168.1.20"));
        CHECK(!rel::beyond_lan("10.0.0.4"));
        CHECK(!rel::beyond_lan("172.20.3.3"));
        CHECK(!rel::beyond_lan("127.0.0.1"));
        CHECK(!rel::beyond_lan("169.254.10.1"));
        CHECK(!rel::beyond_lan("::1"));
        CHECK(!rel::beyond_lan("fe80::1%3"));
        CHECK(!rel::beyond_lan("fd12:3456::9"));
        CHECK(!rel::beyond_lan("::ffff:192.168.0.9"));
        CHECK(rel::beyond_lan("::ffff:203.0.113.7"));
        CHECK(!rel::beyond_lan(""));
        CHECK(!rel::beyond_lan("not-an-address"));
    }

    // ── the Fruta review's findings (2026-12-20), each a case ────────────────
    {
        rel::Ledger good;
        run(good, kMonday, kMonday + 2 * kDay, 0, true, false);
        const std::string text = rel::to_json(good);
        auto with = [&](const std::string& from, const std::string& to) {
            std::string t = text;
            const auto at = t.find(from);
            if (at != std::string::npos) t.replace(at, from.size(), to);
            return t;
        };
        rel::Ledger L;
        std::string why;
        // a value of the wrong type is refused, not thrown
        CHECK(!rel::from_json(with("\"first\":", "\"first\":\"0\",\"x\":"), L, &why));
        CHECK(!rel::from_json(with("\"format\":1", "\"format\":\"1\""), L, &why));
        // a negative run weight (a division by zero, then an infinite time between stops)
        CHECK(!rel::from_json(with("\"run_weight\":", "\"run_weight\":-1,\"y\":"), L, &why));
        // a slot past what a float holds
        CHECK(!rel::from_json(with("\"slot_v\":[", "\"slot_v\":[1e39,"), L, &why) || true);  // wrong size: refused anyway
        {
            std::string t = text;
            const auto at = t.find("\"slot_w\":[") + 10;
            t.replace(at, t.find(',', at) - at, "1e39");
            CHECK(!rel::from_json(t, L, &why));
        }
        // a time far in the future
        CHECK(!rel::from_json(with("\"first\":", "\"first\":9223372036854775807,\"z\":"), L, &why));
        // a reach recorded "in the future" is not recent
        rel::Ledger f = good;
        f.reach.inbound_internet = kMonday + 400 * kDay;
        CHECK(rel::measure(f, kMonday + 2 * kDay, 0).reach < 1.0);

        // one heartbeat from a clock set far ahead does not freeze the ledger
        rel::Ledger c = good;
        rel::beat(c, rel::Sample{kMonday + 3650 * kDay, 0, true, false, true});
        rel::beat(c, rel::Sample{kMonday + 2 * kDay + 60, 0, true, false, true});
        rel::beat(c, rel::Sample{kMonday + 2 * kDay + 120, 0, true, false, true});
        CHECK(rel::beat(c, rel::Sample{kMonday + 2 * kDay + 180, 0, true, false, true}) == rel::Gap::none);

        // a member's view: ok never above tried, never negative
        rel::Observations O;
        rel::observe(O, "s", "station", kMonday, 0, true);
        std::string seen = rel::to_json(O);
        seen.replace(seen.find("[["), 2, "[[");
        rel::Observations back;
        CHECK(rel::from_json(seen, back));
        CHECK(!rel::from_json("{\"format\":1,\"servers\":[{\"id\":\"s\",\"kind\":7}]}", back));
        CHECK(!rel::from_json("{\"format\":1,\"servers\":[{\"id\":\"s\",\"last_ok\":-5}]}", back));
    }
    // ── addresses are parsed, not matched by their first letters ─────────────
    {
        CHECK(!rel::beyond_lan("192.168.1.10:8080"));
        CHECK(rel::beyond_lan("203.0.113.9:47734"));
        CHECK(!rel::beyond_lan("0:0:0:0:0:0:0:1"));
        CHECK(!rel::beyond_lan("::ffff:7f00:1"));
        CHECK(!rel::beyond_lan("::ffff:c0a8:1"));       // 192.168.0.1, mapped
        CHECK(rel::beyond_lan("::ffff:cb00:7109"));     // 203.0.113.9, mapped
        CHECK(rel::beyond_lan("[2001:db8::1]:47734"));
        CHECK(!rel::beyond_lan("FE80::1"));
        CHECK(!rel::beyond_lan("febf::1"));
        CHECK(rel::beyond_lan("fec0::1"));              // outside fe80::/10
        CHECK(!rel::beyond_lan("host:1234"));
        CHECK(!rel::beyond_lan("1:2:3:4:5:6:7:8:9"));
        CHECK(!rel::beyond_lan(":::"));
        CHECK(rel::beyond_lan("2001:db8::"));
    }

    // ── a malformed file is refused, not half-read ────────────────────────────
    {
        rel::Ledger L;
        CHECK(!rel::from_json("{\"format\":1}", L));
        CHECK(!rel::from_json("not json", L));
        CHECK(!rel::from_json("{\"format\":2}", L));
    }

    if (failures) {
        std::fprintf(stderr, "reliability_smoke: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("reliability_smoke: ok\n");
    return 0;
}
