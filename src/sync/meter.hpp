// Caps what this station relays for others over Reticulum: a token bucket
// (one token is one byte) for the rate and a counter for the month. The caller
// passes `now` (monotonic seconds) and `month` (any integer that changes when
// the month changes), so this file reads no clock and is easy to test.
#pragma once

#include <cstddef>
#include <cstdint>

namespace hormiga::meter {

struct Cap {
    double bytes_per_second = 0;        // 0 = no rate cap
    std::uint64_t bytes_per_month = 0;  // 0 = no monthly cap
};

class Meter {
public:
    explicit Meter(Cap cap = {});

    // Takes effect from now. What was already spent from the bucket or from
    // this month's quota stays spent.
    void set_cap(Cap cap);

    // May `bytes` go now? If yes they are counted and true is returned.
    bool take(std::size_t bytes, double now, int month);

    // A new month starts the month's quota again. take() does this itself; a
    // caller that asks wait_for() first must call it too, or a month whose
    // quota ran out is never seen to end (security review, 2026-12-08).
    void roll(int month);

    // Seconds until take(bytes) could succeed under the rate (0 if now), or
    // +infinity if it never can (bigger than one burst, or the month's quota
    // cannot fit it). Does not change any state.
    double wait_for(std::size_t bytes, double now) const;

    std::uint64_t used_this_month() const;
    std::uint64_t total() const;  // everything ever taken

private:
    // Biggest number of bytes the bucket holds: two seconds of the rate, but
    // at least 64 KiB so a small setting can still relay one packet.
    static double burst_for(double bytes_per_second);
    // Bucket contents after refilling up to `now`, without changing anything.
    double tokens_at(double now) const;
    // Refill the bucket up to `now`.
    void refill_to(double now);

    Cap cap_;
    double tokens_ = 0.0;           // bytes in the bucket right now
    double last_now_ = 0.0;         // the `now` the bucket was last refilled at
    bool has_last_ = false;         // false until the bucket has been anchored
    std::uint64_t used_month_ = 0;  // bytes taken in month_
    std::uint64_t total_ = 0;       // bytes taken since construction
    int month_ = 0;                 // month of the last take
    bool has_month_ = false;        // false until the first take names a month
};

}  // namespace hormiga::meter
