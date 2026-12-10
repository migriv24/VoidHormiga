// Implementation of the per-connection ingress gate declared in ingress.hpp.
// The order of the checks follows the Reticulum reference: a hop-count drop
// is cheap and starts no penalty, a drop during a penalty does not extend it,
// and only a drop caused by an empty announce bucket starts one.

#include "sync/ingress.hpp"

#include <cstddef>

namespace hormiga::ingress {

namespace {

// Where the 16-byte destination sits, counted from the start of the packet.
constexpr std::size_t kHeader1Destination = 2;
constexpr std::size_t kHeader2Destination = 18;
constexpr std::size_t kDestinationSize = 16;

constexpr unsigned char kIfacFlag = 0x80;
constexpr unsigned char kHeaderTypeFlag = 0x40;
constexpr unsigned char kPacketTypeMask = 0x03;

constexpr int kData = 0;
constexpr int kAnnounce = 1;

}  // namespace

double Gate::capacity_for(double rate) {
    // Every limited interface gets at least one token of headroom, even when
    // its configured rate is below one per second.
    return rate > 1.0 ? rate : 1.0;
}

void Gate::refill(Bucket& bucket, double rate, double now) {
    // A backwards or frozen clock changes nothing: no tokens are added and
    // the mark they are counted from does not move, so later forward time is
    // still measured from the latest moment seen.
    if (!(now > bucket.last)) return;
    if (rate > 0.0) {
        const double added = (now - bucket.last) * rate;
        if (added > 0.0) bucket.tokens += added;
    }
    const double capacity = capacity_for(rate);
    if (bucket.tokens > capacity) bucket.tokens = capacity;
    bucket.last = now;
}

bool Gate::take(Bucket& bucket, double rate, double now) {
    refill(bucket, rate, now);
    if (bucket.tokens >= 1.0) {
        bucket.tokens -= 1.0;
        return true;
    }
    return false;
}

Gate::Gate(Rates rates, double created)
    : rates_(rates), created_(created) {
    // Buckets start full at the "new" rate: a fresh interface may spend its
    // whole allowance at once.
    announces_.last = created;
    announces_.tokens = capacity_for(rates_.announces_new);
    path_requests_.last = created;
    path_requests_.tokens = capacity_for(rates_.path_requests_new);
    penalty_until_ = created;  // not in force while has_penalty_ is false
}

bool Gate::is_new(double now) const {
    return (now - created_) < rates_.settle_after;
}

bool Gate::is_path_request(const std::string& packet, int header_type) const {
    if (rates_.path_request_destination.size() != kDestinationSize) return false;
    const std::size_t at = header_type == 1 ? kHeader2Destination : kHeader1Destination;
    // Read the destination only when the packet actually holds all 16 bytes.
    if (packet.size() < at + kDestinationSize) return false;
    return packet.compare(at, kDestinationSize, rates_.path_request_destination) == 0;
}

bool Gate::penalised(double now) const {
    return has_penalty_ && now < penalty_until_;
}

std::uint64_t Gate::dropped_announces() const { return dropped_announces_; }

std::uint64_t Gate::dropped_path_requests() const { return dropped_path_requests_; }

bool Gate::admit(const std::string& packet, double now) {
    // Fewer than two bytes cannot hold the flags and hops bytes, so this is
    // not a packet at all and is not charged to any limit.
    if (packet.size() < 2u) return false;

    const unsigned char flags = static_cast<unsigned char>(packet[0]);

    // IFAC (interface access codes) is never set on Hormiga's TCP interfaces,
    // and the reference drops a flagged packet on an interface without it.
    // Passing it would let anyone skip every limit here by setting one bit
    // (found importing this file, 2026-12-07), so it is dropped.
    if ((flags & kIfacFlag) != 0) return false;

    const int header_type = (flags & kHeaderTypeFlag) != 0 ? 1 : 0;
    const int packet_type = static_cast<int>(flags & kPacketTypeMask);
    const int hops = static_cast<unsigned char>(packet[1]);

    if (packet_type == kAnnounce) {
        // An announce that has already crossed the whole path has no value
        // left; it is dropped without a token and without starting a penalty.
        if (hops >= rates_.max_hops) {
            ++dropped_announces_;
            return false;
        }
        if (penalised(now)) {
            // Dropping again inside a penalty must not push its end further
            // out, or a steady flood could silence announces for ever.
            ++dropped_announces_;
            return false;
        }
        const double rate = is_new(now) ? rates_.announces_new : rates_.announces_settled;
        if (take(announces_, rate, now)) return true;
        ++dropped_announces_;
        // Only an empty announce bucket starts the penalty; after it every
        // announce is dropped for `penalty` seconds.
        if (rates_.penalty > 0.0) {
            penalty_until_ = now + rates_.penalty;
            has_penalty_ = true;
        }
        return false;
    }

    if (packet_type == kData && is_path_request(packet, header_type)) {
        // Path requests have their own bucket and never cause a penalty: a
        // burst of them must not stop announces from being forwarded.
        const double rate = is_new(now) ? rates_.path_requests_new : rates_.path_requests_settled;
        if (take(path_requests_, rate, now)) return true;
        ++dropped_path_requests_;
        return false;
    }

    // Data, link requests, proofs and anything we cannot read: pass on.
    return true;
}

}  // namespace hormiga::ingress
