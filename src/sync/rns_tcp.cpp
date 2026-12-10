/* sync/rns_tcp.cpp — Reticulum over TCP (see rns_tcp.hpp). */
#include "sync/rns_tcp.hpp"

// only where Void Palabra's Reticulum is in the build (GCC or Clang; see lan_radio.cpp)
#if __has_include("voidpalabra/reticulum.hpp")
#include "voidpalabra/reticulum.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <ctime>
#include <mutex>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "sync/peer.hpp"  // sender_group

#include <map>

namespace rns = voidpalabra::reticulum;

namespace hormiga::rnstcp {

namespace {

#ifdef _WIN32
using sock_t = SOCKET;
using socklen = int;
const sock_t kBad = INVALID_SOCKET;
void close_sock(sock_t s) { closesocket(s); }
const int kSendFlags = 0;
#else
using sock_t = int;
using socklen = socklen_t;
const sock_t kBad = -1;
void close_sock(sock_t s) { ::close(s); }
const int kSendFlags = MSG_NOSIGNAL;
#endif

/* The reference's TCP interfaces declare 10 Mbit/s; Reticulum sizes its
 * timeouts from this, so a TCP link is never treated like a radio. */
constexpr std::uint32_t kBitrate = 10'000'000;
/* A frame longer than this is dropped by the decoder. Reticulum's MTU is 500;
 * escaping can double it. Generous, and still a cap. */
constexpr std::size_t kMaxFrame = 8192;
/* At most this much is read from one connection per pump, so one busy peer
 * cannot starve the others. */
constexpr std::size_t kReadBudget = 256 * 1024;
constexpr int kConnectSeconds = 5;

double now_s() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void net_init() {
#ifdef _WIN32
    static const bool once = [] {
        WSADATA w;
        return WSAStartup(MAKEWORD(2, 2), &w) == 0;
    }();
    (void)once;
#endif
}

bool set_nonblocking(sock_t s) {
#ifdef _WIN32
    u_long on = 1;
    return ioctlsocket(s, FIONBIO, &on) == 0;
#else
    const int f = fcntl(s, F_GETFL, 0);
    return f >= 0 && fcntl(s, F_SETFL, f | O_NONBLOCK) == 0;
#endif
}

bool would_block() {
#ifdef _WIN32
    const int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS;
#else
    return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS;
#endif
}

/* No Nagle delay (Reticulum's packets are small and latency-bound), and TCP
 * keepalive, so a home or mobile NAT does not forget an idle link. */
void tune(sock_t s) {
    const int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof one);
    setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, (const char*)&one, sizeof one);
#if defined(TCP_KEEPIDLE) && defined(TCP_KEEPINTVL) && defined(TCP_KEEPCNT)
    const int idle = 25, interval = 10, count = 4;
    setsockopt(s, IPPROTO_TCP, TCP_KEEPIDLE, (const char*)&idle, sizeof idle);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPINTVL, (const char*)&interval, sizeof interval);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPCNT, (const char*)&count, sizeof count);
#endif
}

std::string address_text(const sockaddr_storage& a) {
    char buf[INET6_ADDRSTRLEN] = {};
    if (a.ss_family == AF_INET) {
        inet_ntop(AF_INET, &((const sockaddr_in&)a).sin_addr, buf, sizeof buf);
        return buf;
    }
    if (a.ss_family == AF_INET6) {
        inet_ntop(AF_INET6, &((const sockaddr_in6&)a).sin6_addr, buf, sizeof buf);
        std::string s = buf;
        if (s.rfind("::ffff:", 0) == 0 && s.find('.') != std::string::npos) s = s.substr(7); // IPv4, dual-stack
        return s;
    }
    return "?";
}

/* One dial: the name lookup and the connect, off the caller's thread. */
struct DialJob {
    std::mutex mu;
    bool done = false;
    bool abandoned = false;
    sock_t sock = kBad;
    std::string error;
};

void dial(std::shared_ptr<DialJob> job, std::string host, int port) {
    net_init();
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    std::string error;
    sock_t got = kBad;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res) != 0 || !res)
        error = "could not find " + host;
    for (addrinfo* a = res; a && got == kBad; a = a->ai_next) {
        const sock_t s = ::socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == kBad) continue;
        if (!set_nonblocking(s)) {
            close_sock(s);
            continue;
        }
        bool ok = ::connect(s, a->ai_addr, (socklen)a->ai_addrlen) == 0;
        if (!ok && would_block()) {
            /* Wait for the connect. Not select() on POSIX: an fd_set holds
             * descriptors below FD_SETSIZE (1024) only, and a busy station can
             * hold more; FD_SET past it writes off the end of the set (found by
             * the swarm's review, 2026-12-07). Windows' fd_set is a list of
             * sockets, so one socket is always safe there. */
            bool writable = false;
#ifdef _WIN32
            fd_set w, e;
            FD_ZERO(&w);
            FD_ZERO(&e);
            FD_SET(s, &w);
            FD_SET(s, &e);
            timeval tv{kConnectSeconds, 0};
            writable = select(0, nullptr, &w, &e, &tv) > 0 && FD_ISSET(s, &w);
#else
            pollfd p{};
            p.fd = s;
            p.events = POLLOUT;
            writable = ::poll(&p, 1, kConnectSeconds * 1000) > 0 && (p.revents & POLLOUT);
#endif
            if (writable) {
                int so = 0;
                socklen len = sizeof so;
                getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&so, &len);
                ok = so == 0;
            }
        }
        if (ok) {
            got = s;
        } else {
            close_sock(s);
            error = "no answer from " + host + ":" + std::to_string(port);
        }
    }
    if (res) freeaddrinfo(res);
    std::lock_guard<std::mutex> lock(job->mu);
    if (job->abandoned) {
        if (got != kBad) close_sock(got);
        return;
    }
    job->sock = got;
    if (got == kBad) job->error = error.empty() ? "could not connect" : error;
    job->done = true;
}

/* 2 s after a first drop (a blip), then 5, 10, 20 ... up to five minutes. */
double backoff(int failures) {
    if (failures <= 1) return 2;
    return std::min(300.0, 5.0 * (double)(1 << std::min(failures - 2, 6)));
}

} // namespace

std::string Endpoint::text() const {
    return (host.find(':') != std::string::npos ? "[" + host + "]" : host) + ":" + std::to_string(port);
}

bool parse_endpoint(const std::string& text, Endpoint& out, std::string* error) {
    auto fail = [&](const std::string& why) {
        if (error) *error = why;
        return false;
    };
    std::string host, port;
    if (!text.empty() && text[0] == '[') {
        const auto close = text.find(']');
        if (close == std::string::npos || close + 1 >= text.size() || text[close + 1] != ':')
            return fail("expected [address]:port");
        host = text.substr(1, close - 1);
        port = text.substr(close + 2);
    } else {
        const auto colon = text.rfind(':');
        if (colon == std::string::npos) return fail("expected host:port");
        host = text.substr(0, colon);
        port = text.substr(colon + 1);
        if (host.find(':') != std::string::npos) return fail("an IPv6 address needs brackets: [address]:port");
    }
    if (host.empty() || host.size() > 253) return fail("no host");
    for (const char c : host)
        if (!std::isalnum((unsigned char)c) && c != '.' && c != '-' && c != ':' && c != '_')
            return fail("a host is letters, digits, dots and hyphens");
    if (port.empty() || port.size() > 5 || !std::all_of(port.begin(), port.end(), [](char c) { return c >= '0' && c <= '9'; }))
        return fail("the port is a number");
    const int p = std::atoi(port.c_str());
    if (p < 1 || p > 65535) return fail("the port is 1 to 65535");
    out.host = host;
    out.port = p;
    return true;
}

/* ── one connection, either way ─────────────────────────────────────────── */

namespace {
struct Conn {
    InterfaceStats st;
    sock_t sock = kBad;
    rns::Hdlc::Decoder decoder{kMaxFrame};
    std::string out;
    double up_since = 0, last_rx = 0;
    // an inbound one's: from this machine (the station's own organizations), or gated and metered
    bool local = false;
    std::string group;  // the sender, for its limits: an IPv4 address or an IPv6 /64
    std::unique_ptr<ingress::Gate> gate;
    // a client's
    Endpoint endpoint;
    int failures = 0;
    double next_try = 0;
    std::shared_ptr<DialJob> job;
};
} // namespace

/* The swarm's review of 2026-12-07 (adversarial, every finding quoted against
 * this file) found the bounds below missing or leaky; each is now enforced:
 *   - frames per connection per pump (kFramesPerPump), and frames shorter than
 *     a Reticulum header are dropped, so 256 KB of tiny frames cannot become
 *     tens of thousands of packets handed to the node in one pump;
 *   - the outbound buffer is checked per frame, so it never passes its cap by
 *     more than one frame;
 *   - a socket that will not go non-blocking is refused (a blocking recv would
 *     stall the whole node);
 *   - when the entry point is full, the connection silent longest (over 60 s)
 *     gives its slot to the newcomer, so quiet squatters cannot hold every slot.
 *     A plain idle timeout would cut off legitimate quiet Reticulum clients of
 *     other applications, which a station now serves too;
 *   - an entry point that accepts and drops at once walks up the backoff ladder;
 *   - close() is final; a thread the system will not start is retried later. */
constexpr int kFramesPerPump = 512;
constexpr std::size_t kMinPacket = 19;  // Reticulum: 2-byte header, 16-byte address, a context byte
constexpr double kSquatAfter = 60.0;

/* The Reticulum reference's path-request destination: the PLAIN destination
 * "rnstransport.path.request", i.e. SHA-256(SHA-256(name)[:10])[:16]. Checked
 * against the reference (RNS 1.x) on 2026-12-07. */
const std::string kPathRequestDest("\x6b\x9f\x66\x01\x4d\x98\x53\xfa\xab\x22\x0f\xba\x47\xd0\x27\x61", 16);

/* A month number for the meter's monthly cap: it only has to change when the
 * calendar month does (UTC). */
static int month_now() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &now);
#else
    gmtime_r(&now, &tm);
#endif
    return (tm.tm_year + 1900) * 12 + tm.tm_mon;
}

static bool loopback(const std::string& address) {
    return address.rfind("127.", 0) == 0 || address == "::1";
}

struct Tcp::Impl {
    rns::Node& node;
    std::vector<std::unique_ptr<Conn>> clients, inbound;
    sock_t listener = kBad;
    int port = 0;
    ServerLimits limits;
    std::uint64_t refused = 0, accepted = 0;
    bool closed = false;
    meter::Meter meter;
    std::map<std::string, meter::Meter> shares;  // per sender, kept for the month (see ServerLimits)
    std::uint64_t gone_announces = 0, gone_path_requests = 0;  // drops counted by gates already closed

    meter::Meter& share_of(const std::string& group) {
        auto it = shares.find(group);
        if (it != shares.end()) return it->second;
        if (shares.size() >= 4096) {  // bounded: forget senders that hold no connection now
            for (auto s = shares.begin(); s != shares.end();) {
                bool held = false;
                for (const auto& c : inbound) held = held || c->group == s->first;
                s = held ? std::next(s) : shares.erase(s);
            }
        }
        meter::Cap cap;
        if (limits.rate_share > 0 && limits.transit.bytes_per_second > 0)
            cap.bytes_per_second = limits.transit.bytes_per_second / limits.rate_share;
        if (limits.month_share > 0 && limits.transit.bytes_per_month > 0)
            cap.bytes_per_month = limits.transit.bytes_per_month / (std::uint64_t)limits.month_share;
        return shares.emplace(group, meter::Meter(cap)).first->second;
    }

    explicit Impl(rns::Node& n) : node(n) {}

    void up(Conn& c, sock_t s, double t) {
        if (!set_nonblocking(s)) {
            close_sock(s);
            c.sock = kBad;
            c.st.last_error = "the socket would not go non-blocking";
            return;
        }
        tune(s);
        c.sock = s;
        c.out.clear();
        c.decoder = rns::Hdlc::Decoder(kMaxFrame);
        rns::PipeInterface pipe;
        pipe.name = c.st.name;
        pipe.bitrate = kBitrate;
        std::string why;
        if (!node.add_pipe(pipe, &why)) {
            close_sock(s);
            c.sock = kBad;
            c.st.last_error = "the node refused the interface: " + why;
            return;
        }
        c.st.up = true;
        c.st.last_error.clear();
        c.up_since = c.last_rx = t;
    }

    void down(Conn& c, const std::string& why) {
        if (c.gate) {
            gone_announces += c.gate->dropped_announces();
            gone_path_requests += c.gate->dropped_path_requests();
            c.gate.reset();
        }
        if (c.sock != kBad) close_sock(c.sock);
        c.sock = kBad;
        if (c.st.up) node.remove_interface(c.st.name);
        c.st.up = false;
        c.st.last_error = why;
        c.out.clear();
    }

    /* Both directions; false when the connection is gone. */
    bool carry(Conn& c, double t) {
        for (auto& packet : node.pipe_out(c.st.name)) {
            c.out += rns::Hdlc::frame(packet);
            ++c.st.packets_out;
            if (c.out.size() > limits.out_buffer) {
                c.st.last_error = "the other end stopped reading";
                return false;
            }
        }
        while (!c.out.empty()) {
            const int n = (int)::send(c.sock, c.out.data(), (int)std::min<std::size_t>(c.out.size(), 1u << 16), kSendFlags);
            if (n > 0) {
                c.st.bytes_out += (std::uint64_t)n;
                c.out.erase(0, (std::size_t)n);
            } else if (n < 0 && would_block()) {
                break;
            } else {
                return false;
            }
        }
        char buf[16384];
        std::size_t budget = kReadBudget;
        int frames = 0;
        const bool metered = c.st.inbound && !c.local;
        meter::Meter* share = metered ? &share_of(c.group) : nullptr;
        if (metered) {
            const int m = month_now();
            meter.roll(m);
            share->roll(m);
        }
        while (budget > 0 && frames < kFramesPerPump) {
            // spent, for everyone or for this sender: leave it unread, and TCP slows the sender down
            if (metered && (meter.wait_for(sizeof buf, t) > 0 || share->wait_for(sizeof buf, t) > 0)) break;
            const int n = (int)::recv(c.sock, buf, (int)sizeof buf, 0);
            if (n > 0) {
                c.st.bytes_in += (std::uint64_t)n;
                c.last_rx = t;
                if (metered) {
                    meter.take((std::size_t)n, t, month_now());
                    share->take((std::size_t)n, t, month_now());
                }
                budget -= std::min(budget, (std::size_t)n);
                for (auto& packet : c.decoder.feed(std::string(buf, (std::size_t)n))) {
                    ++frames;
                    if (packet.size() < kMinPacket) continue; // not a Reticulum packet
                    if (c.gate && !c.gate->admit(packet, t)) continue;
                    node.pipe_in(c.st.name, packet);
                    ++c.st.packets_in;
                }
            } else if (n == 0) {
                return false;
            } else if (would_block()) {
                break;
            } else {
                return false;
            }
        }
        return true;
    }

    void pump_clients(double t) {
        for (auto& cp : clients) {
            Conn& c = *cp;
            if (c.st.up) {
                if (!carry(c, t)) {
                    down(c, c.st.last_error.empty() ? "the connection closed" : c.st.last_error);
                    // a blip after a long link starts the ladder again; accept-and-drop climbs it
                    c.failures = t - c.up_since > 60.0 ? 1 : c.failures + 1;
                    c.next_try = t + backoff(c.failures);
                }
                continue;
            }
            if (c.job) {
                sock_t s = kBad;
                std::string error;
                bool done = false;
                {
                    std::lock_guard<std::mutex> lock(c.job->mu);
                    done = c.job->done;
                    s = c.job->sock;
                    error = c.job->error;
                }
                if (!done) continue;
                c.job.reset();
                if (s != kBad) up(c, s, t);
                if (!c.st.up) {
                    ++c.failures;
                    c.next_try = t + backoff(c.failures);
                    if (!error.empty()) c.st.last_error = error;
                }
                continue;
            }
            if (t >= c.next_try) {
                c.job = std::make_shared<DialJob>();
                try {
                    std::thread(dial, c.job, c.endpoint.host, c.endpoint.port).detach();
                } catch (...) { // the system would not start a thread now: try again later
                    c.job.reset();
                    ++c.failures;
                    c.next_try = t + backoff(c.failures);
                    c.st.last_error = "could not start a dial";
                }
            }
        }
    }

    void pump_server(double t) {
        if (listener == kBad) return;
        for (int i = 0; i < 16; ++i) {
            sockaddr_storage a{};
            socklen len = sizeof a;
            const sock_t s = ::accept(listener, (sockaddr*)&a, &len);
            if (s == kBad) break;
            const std::string from = address_text(a);
            const std::string group = hormiga::sync::sender_group(from);  // an IPv6 /64 is one sender (review A3)
            int same = 0;
            for (const auto& c : inbound)
                if (c->group == group) ++same;
            if (same >= limits.per_address) {
                close_sock(s);
                ++refused;
                continue;
            }
            if ((int)inbound.size() >= limits.connections) {
                Conn* quiet = nullptr; // full: the longest-silent squatter gives way
                for (auto& c : inbound)
                    if (t - c->last_rx > kSquatAfter && (!quiet || c->last_rx < quiet->last_rx)) quiet = c.get();
                if (!quiet) {
                    close_sock(s);
                    ++refused;
                    continue;
                }
                down(*quiet, "silent while the entry point was full");
                ++refused;
                inbound.erase(std::remove_if(inbound.begin(), inbound.end(), [](const auto& c) { return !c->st.up; }),
                              inbound.end());
            }
            auto c = std::make_unique<Conn>();
            c->st.name = "tcp-in-" + std::to_string(++accepted);
            c->st.remote = from;
            c->group = group;
            c->st.inbound = true;
            c->local = loopback(from);
            if (!c->local) c->gate = std::make_unique<ingress::Gate>(limits.rates, t);
            up(*c, s, t);
            if (c->st.up) inbound.push_back(std::move(c));
        }
        for (auto& c : inbound)
            if (c->st.up && !carry(*c, t)) down(*c, "the connection closed");
        inbound.erase(std::remove_if(inbound.begin(), inbound.end(), [](const auto& c) { return !c->st.up; }),
                      inbound.end());
    }
};

Tcp::Tcp(rns::Node& node) : p_(std::make_unique<Impl>(node)) { net_init(); }

Tcp::~Tcp() { close(); }

void Tcp::add_client(const Endpoint& endpoint, const std::string& name) {
    auto c = std::make_unique<Conn>();
    c->endpoint = endpoint;
    c->st.name = name.empty() ? "tcp-" + endpoint.text() : name;
    c->st.remote = endpoint.text();
    p_->clients.push_back(std::move(c));
}

bool Tcp::listen(int port, const ServerLimits& limits, std::string* error, bool loopback_only) {
    auto fail = [&](const std::string& why) {
        if (error) *error = why;
        return false;
    };
    if (p_->listener != kBad) return fail("already listening");
    p_->limits = limits;
    if (p_->limits.rates.path_request_destination.empty()) p_->limits.rates.path_request_destination = kPathRequestDest;
    p_->meter.set_cap(limits.transit);
    sock_t s = kBad;
    if (!loopback_only) {
        s = ::socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
        if (s != kBad) {
            const int off = 0;
            setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&off, sizeof off);
#ifndef _WIN32
            const int one = 1;
            setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof one);
#endif
            sockaddr_in6 a{};
            a.sin6_family = AF_INET6;
            a.sin6_addr = in6addr_any;
            a.sin6_port = htons((unsigned short)port);
            if (::bind(s, (sockaddr*)&a, sizeof a) != 0) {
                close_sock(s);
                s = kBad;
            }
        }
    }
    if (s == kBad) {
        s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == kBad) return fail("no socket");
#ifndef _WIN32
        const int one = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof one);
#endif
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(loopback_only ? INADDR_LOOPBACK : INADDR_ANY);
        a.sin_port = htons((unsigned short)port);
        if (::bind(s, (sockaddr*)&a, sizeof a) != 0) {
            close_sock(s);
            return fail("port " + std::to_string(port) + " is taken");
        }
    }
    if (::listen(s, 64) != 0 || !set_nonblocking(s)) {
        close_sock(s);
        return fail("could not listen");
    }
    sockaddr_storage got{};
    socklen len = sizeof got;
    getsockname(s, (sockaddr*)&got, &len);
    p_->port = got.ss_family == AF_INET6 ? ntohs(((sockaddr_in6&)got).sin6_port) : ntohs(((sockaddr_in&)got).sin_port);
    p_->listener = s;
    return true;
}

int Tcp::port() const { return p_->port; }

void Tcp::pump() {
    if (p_->closed) return;
    const double t = now_s();
    p_->pump_clients(t);
    p_->pump_server(t);
}

std::vector<InterfaceStats> Tcp::stats() const {
    std::vector<InterfaceStats> out;
    const double t = now_s();
    for (const auto& c : p_->clients) {
        InterfaceStats s = c->st;
        s.retry_in = (!s.up && !c->job) ? std::max(0.0, c->next_try - t) : 0;
        out.push_back(s);
    }
    for (const auto& c : p_->inbound) out.push_back(c->st);
    return out;
}

std::uint64_t Tcp::refused() const { return p_->refused; }

Totals Tcp::totals() const {
    Totals out;
    out.taken_in = p_->meter.total();
    out.taken_this_month = p_->meter.used_this_month();
    out.dropped_announces = p_->gone_announces;
    out.dropped_path_requests = p_->gone_path_requests;
    for (const auto& c : p_->inbound)
        if (c->gate) {
            out.dropped_announces += c->gate->dropped_announces();
            out.dropped_path_requests += c->gate->dropped_path_requests();
        }
    return out;
}

void Tcp::close() {
    if (!p_) return;
    p_->closed = true; // final: nothing is dialed or accepted again
    for (auto& c : p_->clients) {
        if (c->job) {
            std::lock_guard<std::mutex> lock(c->job->mu);
            c->job->abandoned = true;
            if (c->job->done && c->job->sock != kBad) close_sock(c->job->sock);
        }
        c->job.reset();
        p_->down(*c, "closed");
    }
    for (auto& c : p_->inbound) p_->down(*c, "closed");
    p_->inbound.clear();
    if (p_->listener != kBad) close_sock(p_->listener);
    p_->listener = kBad;
}

} // namespace hormiga::rnstcp

#endif // voidpalabra/reticulum.hpp
