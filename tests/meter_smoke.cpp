/* meter_smoke.cpp — sync/meter: the rate and the monthly cap on what a station relays.
 * Written as the exact check for a Void Fruta swarm (2026-12-07): the module passed it
 * before it was taken. */
#include "sync/meter.hpp"

#include <cmath>
#include <cstdio>

using namespace hormiga::meter;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}

int main() {
    Meter open;  // no cap
    ok(open.take(1u << 30, 0, 0) && open.take(1u << 30, 0, 0), "no cap: everything goes");
    ok(open.total() == 2ull << 30, "and is counted");

    Cap c;
    c.bytes_per_second = 100000;  // 100 kB/s, so the burst is max(2 s of rate, 64 KiB) = 200000
    Meter m(c);
    ok(m.take(200000, 10.0, 1), "starts full: one burst goes at once");
    ok(!m.take(1, 10.0, 1), "then the bucket is empty");
    ok(std::fabs(m.wait_for(50000, 10.0) - 0.5) < 1e-6, "wait_for: 50 kB at 100 kB/s is half a second");
    ok(m.take(50000, 10.5, 1), "and after it, they go");
    ok(!m.take(300000, 100.0, 1), "more than a burst never goes in one take");
    ok(std::isinf(m.wait_for(300000, 100.0)), "and wait_for says never");
    ok(m.take(200000, 1000.0, 1), "a long idle refills only up to the burst");
    ok(!m.take(1000, 1000.0, 1), "not beyond it");
    ok(!m.take(10, 999.0, 1), "time going backwards adds nothing");

    Cap small;
    small.bytes_per_second = 1000;  // burst = 64 KiB = 65536
    Meter s(small);
    ok(s.take(65536, 0, 1) && !s.take(1, 0, 1), "the burst is at least 64 KiB");

    Cap monthly;
    monthly.bytes_per_month = 1000;
    Meter q(monthly);
    ok(q.take(600, 0, 5) && !q.take(600, 0, 5), "a monthly quota refuses what would pass it");
    ok(q.used_this_month() == 600, "used_this_month counts what went");
    ok(std::isinf(q.wait_for(600, 0)), "wait_for: the quota is spent until the month turns");
    ok(q.take(600, 0, 6) && q.used_this_month() == 600, "a new month starts again");
    ok(q.total() == 1200, "total keeps counting across months");
    /* A reader that asks wait_for before it reads never calls take once the
     * quota is spent; roll() is how it sees the month end (2026-12-08). */
    Meter w(monthly);
    w.take(1000, 0, 7);
    ok(std::isinf(w.wait_for(10, 0)), "a spent month says never");
    w.roll(7);
    ok(std::isinf(w.wait_for(10, 0)), "rolling to the same month changes nothing");
    w.roll(8);
    ok(w.wait_for(10, 0) == 0.0 && w.used_this_month() == 0, "rolling to a new month opens it again");

    Meter r(c);
    r.take(200000, 0, 1);
    Cap faster;
    faster.bytes_per_second = 1000000;
    r.set_cap(faster);
    ok(!r.take(1, 0, 1), "set_cap does not refill what was spent");
    ok(r.take(1000000, 1.0, 1), "but the new rate applies from now");
    r.set_cap(Cap{});
    ok(r.take(1u << 30, 1.0, 1), "and no cap is no cap again");

    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
