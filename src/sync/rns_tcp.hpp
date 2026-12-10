/* sync/rns_tcp.hpp — Reticulum over TCP: the interface that reaches past the LAN.
 *
 * Void Palabra's Reticulum node opens no sockets: a host carries a pipe's
 * packets over whatever it has, framed with `Hdlc` on a byte stream. This is
 * that host code for TCP, shaped like the reference's own TCP interfaces so it
 * speaks to them (measured 2026-12-07: an `rnsd` TCPServerInterface, and two of
 * our nodes linking through a reference transport node):
 *
 *   - a CLIENT keeps a connection to one entry point (a public Reticulum node,
 *     an organization's station, a friend's), dialing again with backoff when
 *     it drops. This is how a device with no open port joins the network: it
 *     dials out, and is then reachable by its destination from anywhere.
 *   - a SERVER accepts many connections; each one is its own pipe, so the node
 *     routes per connection exactly as the reference's TCPServerInterface
 *     spawns one interface per client. This is an entry point: only on a
 *     machine with an open port (forwarded, or public IPv6).
 *
 * The defences that live here, because the host carries every byte
 * (plans/reticulum-everywhere-2026-12-07.md §4): connection caps in total and
 * per address, closed before a byte is read; an outbound buffer cap, so a peer
 * that stops reading is dropped instead of growing our memory; a frame size cap
 * in the decoder; byte and packet counters per interface for the caps that
 * come next. Nothing here reads a packet: Reticulum seals them.
 *
 * Threads: everything runs on the caller's thread through `pump()`, except the
 * dial (name lookup and connect), which runs on its own short thread per
 * attempt so a slow DNS answer never stalls the node.
 */
#pragma once

#include "sync/ingress.hpp"
#include "sync/meter.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace voidpalabra::reticulum {
class Node;
}

namespace hormiga::rnstcp {

struct Endpoint {
    std::string host;
    int port = 0;
    std::string text() const;
};

/* "host:port", "[v6 address]:port", or "v4.address:port". False with a reason. */
bool parse_endpoint(const std::string& text, Endpoint& out, std::string* error = nullptr);

struct ServerLimits {
    int connections = 64;                    // accepted connections at once
    int per_address = 4;                     // from one address at once
    std::size_t out_buffer = 1u << 20;       // bytes waiting for one slow peer before it is dropped
    /* What this entry point takes in from the internet, rate and month (R3:
     * the owner's control over what a station carries). When it is spent,
     * connections are simply not read until it refills, so TCP slows the
     * senders down; nothing is dropped. */
    meter::Cap transit;
    /* ONE SENDER, ONE SHARE (2026-12-08). With one bucket for everybody, one
     * stranger could spend the whole month in a day and leave the station's
     * own members in other states unread until the month turned (security
     * review A4). A sender (an IPv4 address, or an IPv6 /64) may take at most
     * 1/rate_share of the rate and 1/month_share of the month. 0 = no share. */
    int rate_share = 4;
    int month_share = 16;
    /* Announces and path requests per connection, at the reference's own
     * thresholds (sync/ingress.hpp). Its path-request destination is filled
     * in by listen() when left empty. */
    ingress::Rates rates;
};

/* Everything a server has done, for the station's screen and its log. Loopback
 * connections (the station's own organizations) are not metered or gated, and
 * are not counted here. */
struct Totals {
    std::uint64_t taken_in = 0;          // bytes read from the internet, ever
    std::uint64_t taken_this_month = 0;
    std::uint64_t dropped_announces = 0, dropped_path_requests = 0;
};

struct InterfaceStats {
    std::string name;      // the pipe's name in the node
    std::string remote;    // the endpoint dialed, or the address that connected
    bool inbound = false;
    bool up = false;
    std::uint64_t bytes_in = 0, bytes_out = 0, packets_in = 0, packets_out = 0;
    std::string last_error;
    double retry_in = 0;   // seconds until the next dial, for a client that is down
};

class Tcp {
public:
    explicit Tcp(voidpalabra::reticulum::Node& node);
    ~Tcp();
    Tcp(const Tcp&) = delete;
    Tcp& operator=(const Tcp&) = delete;

    /* Keep a connection to an entry point. `name` defaults to "tcp-<host>:<port>". */
    void add_client(const Endpoint& endpoint, const std::string& name = {});

    /* Accept connections on `port` (0 = any free port; see port()). Dual-stack
     * where the system has IPv6. `loopback_only` binds 127.0.0.1 (tests). */
    bool listen(int port, const ServerLimits& limits = {}, std::string* error = nullptr, bool loopback_only = false);
    int port() const;

    /* Move bytes both ways, accept, dial, notice drops. Never blocks. */
    void pump();

    std::vector<InterfaceStats> stats() const;
    std::uint64_t refused() const;   // connections closed for being over a cap
    Totals totals() const;

    /* Close everything and remove every pipe this made from the node. Final:
     * after it, pump() does nothing (nothing is dialed or accepted again). */
    void close();

private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

} // namespace hormiga::rnstcp
