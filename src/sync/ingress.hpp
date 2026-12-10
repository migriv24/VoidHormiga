#pragma once

// The ingress gate sits between one inbound TCP connection of a public
// Reticulum entry point and the node behind it. The Reticulum reference
// implementation limits announces and path requests per interface; a node
// such as microReticulum does not, so those limits are enforced here, before
// a packet is handed to the node.
//
// The gate reads only the clear Reticulum header (flags, hops, destination).
// It never decrypts anything and never looks at a payload. A packet too
// short to be one, or flagged IFAC (which no interface here uses), is dropped.
//
// Written by a Void Fruta fly against tests/ingress_smoke.cpp (2026-12-07),
// at the thresholds the reference's own Interface class sets.
//
// The caller supplies the clock on every call; the gate reads no clock by
// itself and keeps its state in plain members, so one gate belongs to one
// connection and needs no locking.

#include <cstdint>
#include <string>

namespace hormiga::ingress {

struct Rates {
    double announces_new = 3, announces_settled = 10;          // per second
    double path_requests_new = 3, path_requests_settled = 8;   // per second
    double settle_after = 7200;   // seconds: an interface younger than this is "new"
    double penalty = 15;          // seconds every announce is dropped after an announce drop
    int max_hops = 128;           // an announce with hops >= this is dropped (no penalty)
    std::string path_request_destination;  // 16 bytes; empty = recognise no path requests
};

class Gate {
public:
    // `created`: when the interface came up, on the caller's clock.
    Gate(Rates rates, double created);

    // true: hand the packet to the node. false: drop it.
    bool admit(const std::string& packet, double now);

    bool penalised(double now) const;

    // Every announce admit() refused, for any reason (hops, penalty, bucket).
    std::uint64_t dropped_announces() const;
    std::uint64_t dropped_path_requests() const;

private:
    // A token bucket. `last` is the latest time seen, not merely the time of
    // the last refill: a clock that steps backwards must not be able to mint
    // tokens when it steps forwards again.
    struct Bucket {
        double tokens = 0.0;
        double last = 0.0;
    };

    bool is_new(double now) const;
    bool is_path_request(const std::string& packet, int header_type) const;

    static double capacity_for(double rate);
    static void refill(Bucket& bucket, double rate, double now);
    static bool take(Bucket& bucket, double rate, double now);

    Rates rates_;
    double created_ = 0.0;
    Bucket announces_;
    Bucket path_requests_;
    double penalty_until_ = 0.0;
    bool has_penalty_ = false;
    std::uint64_t dropped_announces_ = 0;
    std::uint64_t dropped_path_requests_ = 0;
};

}  // namespace hormiga::ingress
