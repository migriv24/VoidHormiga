// Byte meter for the relay: a token bucket (one byte per token) caps the rate
// and a counter caps the month. The caller passes `now` and `month` so this
// file never reads a clock, and all state is plain members, so no threads and
// no locks are needed.
#include "sync/meter.hpp"

#include <limits>

namespace hormiga::meter {

namespace {
// Below this a single packet could never fit in the burst, so the bucket is
// never smaller than 64 KiB no matter how low the rate is set.
constexpr double k_min_burst = 65536.0;
}  // namespace

double Meter::burst_for(double bytes_per_second) {
    const double two_seconds = 2.0 * bytes_per_second;
    return two_seconds > k_min_burst ? two_seconds : k_min_burst;
}

Meter::Meter(Cap cap) : cap_(cap) {
    // The bucket is filled lazily: its size depends on the cap and a refill
    // needs the caller's `now` to anchor to. The first refill starts it full,
    // which is what "starts full" means here.
}

void Meter::set_cap(Cap cap) {
    const bool had_rate = cap_.bytes_per_second > 0.0;
    cap_ = cap;
    const bool has_rate = cap_.bytes_per_second > 0.0;
    if (has_rate && !had_rate) {
        // While there was no rate cap nothing was taken from the bucket, so it
        // may start full again; it does so on the next take.
        has_last_ = false;
        tokens_ = 0.0;
    }
}

double Meter::tokens_at(double now) const {
    const double rate = cap_.bytes_per_second;
    if (!(rate > 0.0)) return 0.0;
    const double burst = burst_for(rate);
    if (!has_last_) return burst;
    double tokens = tokens_;
    if (now > last_now_) tokens += (now - last_now_) * rate;
    if (tokens > burst) tokens = burst;
    if (tokens < 0.0) tokens = 0.0;
    return tokens;
}

void Meter::refill_to(double now) {
    const double rate = cap_.bytes_per_second;
    if (!(rate > 0.0)) return;
    const double burst = burst_for(rate);
    if (!has_last_) {
        tokens_ = burst;
        last_now_ = now;
        has_last_ = true;
        return;
    }
    if (now > last_now_) {
        tokens_ += (now - last_now_) * rate;
        last_now_ = now;
    }
    // A smaller rate (or a jump backwards) can leave the bucket over the new
    // burst; it never holds more than the current burst.
    if (tokens_ > burst) tokens_ = burst;
}

void Meter::roll(int month) {
    if (!has_month_ || month != month_) {
        month_ = month;
        used_month_ = 0;
        has_month_ = true;
    }
}

bool Meter::take(std::size_t bytes, double now, int month) {
    roll(month);
    refill_to(now);

    const std::uint64_t want = static_cast<std::uint64_t>(bytes);
    if (cap_.bytes_per_month != 0) {
        const std::uint64_t left =
            used_month_ < cap_.bytes_per_month ? cap_.bytes_per_month - used_month_ : 0;
        if (want > left) return false;
    }
    if (cap_.bytes_per_second > 0.0 && static_cast<double>(bytes) > tokens_) return false;

    if (cap_.bytes_per_second > 0.0) tokens_ -= static_cast<double>(bytes);
    used_month_ += want;
    total_ += want;
    return true;
}

double Meter::wait_for(std::size_t bytes, double now) const {
    if (cap_.bytes_per_month != 0) {
        const std::uint64_t left =
            used_month_ < cap_.bytes_per_month ? cap_.bytes_per_month - used_month_ : 0;
        if (static_cast<std::uint64_t>(bytes) > left) {
            return std::numeric_limits<double>::infinity();
        }
    }
    const double rate = cap_.bytes_per_second;
    if (!(rate > 0.0)) return 0.0;
    const double want = static_cast<double>(bytes);
    if (want > burst_for(rate)) return std::numeric_limits<double>::infinity();
    const double have = tokens_at(now);
    if (want <= have) return 0.0;
    return (want - have) / rate;
}

std::uint64_t Meter::used_this_month() const { return used_month_; }

std::uint64_t Meter::total() const { return total_; }

}  // namespace hormiga::meter
