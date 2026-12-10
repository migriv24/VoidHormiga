/* peer.cpp — the LAN transport's guts: a multicast beacon, a post-quantum
 * handshake with an out-of-band short authentication string, and a sealed
 * length-prefixed stream. The keys and the handshake are in handshake.cpp.
 *
 * See peer.hpp for why the beacon is hand-rolled and the crypto is not.
 */
#include "sync/peer.hpp"

#include "voidmaiz/lan.hpp"  // which interfaces are the LAN: the beacon goes out on each

#include "sync/peer_internal.hpp"  // the socket type, the shared helpers, the handshake

#include <sodium.h>

#include <algorithm>
#include <cerrno>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <thread>

namespace hormiga::sync {
using namespace internal;
namespace {

constexpr std::size_t kMaxFrame = 1 << 20;  // refuse an absurd length prefix

std::int64_t now_s() {
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}


/* Winsock needs a process-wide startup and the preview server may or may not
 * have done it. WSAStartup is reference-counted, so calling it once here from a
 * function-local static is correct regardless of who else called it. */


/* --- a deliberately tiny JSON writer/reader for the beacon ---------------
 *
 * The beacon is a flat map of short strings on an untrusted UDP port. Pulling
 * a JSON library into a datagram parser that anything on the network can feed
 * is a larger attack surface than the format deserves, and the format is five
 * fields. Values are escaped for the two characters that can appear in a
 * device name a person typed. */
std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') o.push_back('\\');
        if ((unsigned char)c < 0x20) continue;  // no control bytes in a beacon
        o.push_back(c);
    }
    return o;
}

/* Reads `"key":"value"` out of a flat object. Returns false if absent. */
bool field(const std::string& src, const std::string& key, std::string& out) {
    const std::string pat = "\"" + key + "\":\"";
    auto i = src.find(pat);
    if (i == std::string::npos) return false;
    i += pat.size();
    std::string v;
    while (i < src.size() && src[i] != '"') {
        if (src[i] == '\\' && i + 1 < src.size()) i++;
        v.push_back(src[i++]);
    }
    if (i >= src.size()) return false;  // unterminated: refuse, do not salvage
    out = v;
    return true;
}

}  // namespace

/* --- beacon payload ------------------------------------------------------ */

std::string encode_beacon(const PeerInfo& self) {
    std::string o = "{\"app\":\"voidhormiga\",\"p\":1";
    o += ",\"id\":\"" + esc(self.peer_id) + "\"";
    o += ",\"n\":\"" + esc(self.display) + "\"";
    o += ",\"v\":\"" + esc(self.version) + "\"";
    o += ",\"f\":\"" + esc(self.fingerprint) + "\"";
    if (!self.extra.empty()) o += ",\"x\":\"" + esc(self.extra) + "\"";
    o += ",\"port\":" + std::to_string(self.port) + "}";
    return o;
}

bool decode_beacon(const std::string& d, PeerInfo& out) {
    if (d.size() < 20 || d.size() > kMaxBeacon) return false;
    if (d.find("\"app\":\"voidhormiga\"") == std::string::npos) return false;
    if (d.find("\"p\":1") == std::string::npos) return false;  // our version only

    PeerInfo p;
    if (!field(d, "id", p.peer_id) || p.peer_id.empty()) return false;
    if (!field(d, "v", p.version)) return false;
    field(d, "n", p.display);
    field(d, "f", p.fingerprint);
    field(d, "x", p.extra);

    auto i = d.find("\"port\":");
    if (i == std::string::npos) return false;
    long port = std::strtol(d.c_str() + i + 7, nullptr, 10);
    if (port <= 0 || port > 65535) return false;
    p.port = (std::uint16_t)port;

    p.last_seen = now_s();
    out = p;
    return true;
}

/* --- the beacon ---------------------------------------------------------- */

struct Beacon::Impl {
    std::thread rx, tx;
    std::atomic<bool> stop{false};
    socket_t listen_sock = HZ_BAD_SOCKET;  // under `mu` once running: the tx thread joins groups on it
    mutable std::mutex mu;
    std::map<std::string, PeerInfo> seen;  // peer_id -> latest
    std::string payload;                   // what we announce
    std::string self_id;
    std::vector<std::uint32_t> direct;     // tell_directly, network byte order
    /* ONE ANNOUNCEMENT ARRIVES SEVERAL TIMES now (the group, a broadcast, a
     * unicast, per interface). `heard` is the Migos screen's connection
     * strength, so it counts announcements, not copies: a datagram from a peer
     * counted less than a second ago is the same one. A peer announces every 3 s. */
    std::map<std::string, std::chrono::steady_clock::time_point> counted;
};

namespace {

/* This device's default gateways, network byte order. On a phone's hotspot the
 * gateway IS the phone, and Android puts it anywhere in the subnet (a Pixel:
 * 10.97.116.119, measured 2026-10-14), so it is read rather than guessed.
 * Windows asks the adapters; Linux reads /proc/net/route, which Android 10+
 * refuses an app -- a phone falls back on the .1 guess below. */
std::vector<std::uint32_t> default_gateways() {
    std::vector<std::uint32_t> out;
#ifdef _WIN32
    ULONG size = 16 * 1024;
    std::vector<unsigned char> buf;
    ULONG rc = ERROR_BUFFER_OVERFLOW;
    for (int tries = 0; tries < 3 && rc == ERROR_BUFFER_OVERFLOW; ++tries) {
        buf.resize(size);
        rc = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST |
                                               GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                                  nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data()), &size);
    }
    if (rc != NO_ERROR) return out;
    for (auto* ad = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data()); ad; ad = ad->Next) {
        if (ad->OperStatus != IfOperStatusUp) continue;
        for (auto* g = ad->FirstGatewayAddress; g; g = g->Next)
            if (g->Address.lpSockaddr && g->Address.lpSockaddr->sa_family == AF_INET)
                out.push_back(reinterpret_cast<sockaddr_in*>(g->Address.lpSockaddr)->sin_addr.s_addr);
    }
#else
    std::FILE* f = std::fopen("/proc/net/route", "r");
    if (!f) return out;
    char line[256];
    std::fgets(line, sizeof line, f);  // the header
    while (std::fgets(line, sizeof line, f)) {
        char ifname[64];
        unsigned dest = 0, gw = 0;
        if (std::sscanf(line, "%63s %x %x", ifname, &dest, &gw) == 3 && dest == 0 && gw != 0)
            out.push_back(gw);  // already network byte order, as the kernel prints it
    }
    std::fclose(f);
#endif
    return out;
}

/* One interface to announce on, in network byte order. Void Maiz's ranking:
 * up, private, not loopback or link-local.
 *
 * `hosts` are where a hotspot's owner sits, on a /24 or smaller (a venue's
 * network is larger and its gateway is a router): this device's gateway on that
 * subnet, and the subnet's .1 -- a Windows laptop's Mobile hotspot is always
 * 192.168.137.1. Unicast reaches them when the multicast and broadcast do not,
 * and on an ordinary home network the gateway is the router, which drops one
 * small datagram every 3 s on a port it does not serve. */
struct LanIf {
    std::uint32_t address = 0, broadcast = 0;
    std::vector<std::uint32_t> hosts;
};

std::vector<LanIf> lan_addresses() {
    std::vector<LanIf> out;
    const std::vector<std::uint32_t> gateways = default_gateways();
    for (const auto& i : maiz::lan::lan_interfaces()) {
        LanIf l{htonl(i.address.host), htonl(i.broadcast().host), {}};
        if (i.prefix() >= 24) {
            auto add = [&](std::uint32_t host_order) {
                const std::uint32_t n = htonl(host_order);
                if (host_order != i.address.host && std::find(l.hosts.begin(), l.hosts.end(), n) == l.hosts.end())
                    l.hosts.push_back(n);
            };
            for (const std::uint32_t g : gateways)
                if ((ntohl(g) & i.netmask.host) == (i.address.host & i.netmask.host)) add(ntohl(g));
            add((i.address.host & i.netmask.host) | 1u);
        }
        out.push_back(std::move(l));
    }
    return out;
}

/* Join the group on each interface not joined yet. A membership dies with its
 * interface, so `joined` is trimmed to the interfaces that exist, and one that
 * comes back is joined again. A refusal (already a member) is harmless. */
void join_groups(socket_t s, const std::vector<LanIf>& ifs, std::vector<std::uint32_t>& joined) {
    std::vector<std::uint32_t> now;
    for (const auto& i : ifs) {
        now.push_back(i.address);
        if (std::find(joined.begin(), joined.end(), i.address) != joined.end()) continue;
        ip_mreq m{};
        m.imr_multiaddr.s_addr = inet_addr(kBeaconGroup);
        m.imr_interface.s_addr = i.address;
        setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&m, sizeof m);
    }
    joined = std::move(now);
}

}  // namespace

Beacon::Beacon() : p_(new Impl) {}
Beacon::~Beacon() {
    stop();
    delete p_;
}

bool Beacon::start(const PeerInfo& self, std::string* error) {
    if (running_) {
        announce(self);
        return true;
    }
    if (!net_ready()) {
        if (error) *error = "winsock unavailable";
        return false;
    }
    p_->payload = self.peer_id.empty() ? std::string() : encode_beacon(self);
    p_->self_id = self.peer_id;
    p_->stop = false;

    socket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == HZ_BAD_SOCKET) {
        if (error) *error = "could not open a UDP socket";
        return false;
    }
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof yes);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(kBeaconPort);
    if (bind(s, (sockaddr*)&addr, sizeof addr) != 0) {
        hz_close(s);
        if (error) *error = "another process holds the beacon port";
        return false;
    }
    /* The default interface first, as before; then each LAN interface. Neither
     * is fatal any more: with no group at all, broadcast and unicast still
     * arrive on this port, and an interface that appears later is joined by the
     * tx thread. */
    ip_mreq mreq{};
    mreq.imr_multiaddr.s_addr = inet_addr(kBeaconGroup);
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&mreq, sizeof mreq);
    p_->listen_sock = s;

    p_->rx = std::thread([this, s] {
        char buf[kMaxBeacon + 1];
        while (!p_->stop) {
            /* WAIT AT MOST 200 ms, THEN LOOK AT `stop` AGAIN. stop() used to close
             * the socket to unblock recvfrom, which works on Windows and not on
             * Linux: a close from another thread does not wake a blocked recvfrom
             * there, so stop() waited for a datagram that might never come (CI's
             * Linux runner, 2026-11-13: sync_smoke hung in the second stop()).
             * The socket is closed by stop() only after this thread has left. */
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(s, &fds);
            timeval tv{0, 200 * 1000};
            const int ready = select((int)s + 1, &fds, nullptr, nullptr, &tv);
            if (ready == 0) continue;
            if (ready < 0) break;
            sockaddr_in from{};
#ifdef _WIN32
            int flen = sizeof from;
#else
            socklen_t flen = sizeof from;
#endif
            int n = recvfrom(s, buf, sizeof buf, 0, (sockaddr*)&from, &flen);
            if (n <= 0) break;  // a hard error
            PeerInfo peer;
            if (!decode_beacon(std::string(buf, (std::size_t)n), peer)) continue;
            /* OUR OWN BEACON COMES BACK TO US -- multicast loopback is on by
             * default and we want it on, because two databases on ONE machine
             * (the two-folder case) must be able to find each other. So the
             * filter is by peer id rather than by address. */
            if (peer.peer_id == p_->self_id) continue;
            char ip[INET_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET, &from.sin_addr, ip, sizeof ip);
            peer.address = ip;
            const auto t = std::chrono::steady_clock::now();
            std::lock_guard<std::mutex> lk(p_->mu);
            auto was = p_->seen.find(peer.peer_id);
            auto& last = p_->counted[peer.peer_id];
            const bool fresh = was == p_->seen.end() || t - last >= std::chrono::milliseconds(1000);
            if (fresh) last = t;
            peer.heard = was == p_->seen.end() ? 1 : was->second.heard + (fresh ? 1u : 0u);
            p_->seen[peer.peer_id] = peer;
        }
    });

    p_->tx = std::thread([this] {
        socket_t o = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (o == HZ_BAD_SOCKET) return;
        unsigned char ttl = 1;  // this subnet only; never routed outward
        setsockopt(o, IPPROTO_IP, IP_MULTICAST_TTL, (const char*)&ttl, sizeof ttl);
        int yes = 1;
        setsockopt(o, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof yes);
        auto send_to = [&](std::uint32_t addr, const std::string& msg) {
            sockaddr_in to{};
            to.sin_family = AF_INET;
            to.sin_addr.s_addr = addr;
            to.sin_port = htons(kBeaconPort);
            sendto(o, msg.data(), (int)msg.size(), 0, (sockaddr*)&to, sizeof to);
        };
        auto multicast_from = [&](std::uint32_t iface) {  // INADDR_ANY: the default interface
            in_addr a{};
            a.s_addr = iface;
            setsockopt(o, IPPROTO_IP, IP_MULTICAST_IF, (const char*)&a, sizeof a);
        };
        const std::uint32_t group = inet_addr(kBeaconGroup);
        std::vector<LanIf> ifs;
        std::vector<std::uint32_t> joined;
        auto read_at = std::chrono::steady_clock::now() - std::chrono::hours(1);
        while (!p_->stop) {
            /* A hotspot switched on, a cable plugged in: interfaces come and go
             * while the application runs, so they are re-read every 10 s. */
            if (std::chrono::steady_clock::now() - read_at >= std::chrono::seconds(10)) {
                read_at = std::chrono::steady_clock::now();
                ifs = lan_addresses();
                std::lock_guard<std::mutex> lk(p_->mu);
                if (p_->listen_sock != HZ_BAD_SOCKET) join_groups(p_->listen_sock, ifs, joined);
            }
            std::string msg;
            std::vector<std::uint32_t> direct;
            {
                std::lock_guard<std::mutex> lk(p_->mu);
                msg = p_->payload;
                direct = p_->direct;
            }
            if (!msg.empty() && msg.size() <= kMaxBeacon) {  // empty = listening only
                multicast_from(htonl(INADDR_ANY));
                send_to(group, msg);
                for (const auto& i : ifs) {
                    multicast_from(i.address);
                    send_to(group, msg);
                    send_to(i.broadcast, msg);
                    for (const std::uint32_t h : i.hosts)
                        if (std::find(direct.begin(), direct.end(), h) == direct.end()) send_to(h, msg);
                }
                send_to(htonl(INADDR_BROADCAST), msg);
                for (const std::uint32_t d : direct) send_to(d, msg);
            }
            for (int i = 0; i < 30 && !p_->stop; i++)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        hz_close(o);
    });

    running_ = true;
    return true;
}

void Beacon::stop() {
    if (!running_) return;
    p_->stop = true;  // the rx thread sees it within 200 ms, the tx thread within 100 ms
    if (p_->rx.joinable()) p_->rx.join();
    if (p_->tx.joinable()) p_->tx.join();
    {
        std::lock_guard<std::mutex> lk(p_->mu);  // the tx thread joins groups on it
        if (p_->listen_sock != HZ_BAD_SOCKET) {
            hz_close(p_->listen_sock);  // closed only once nothing reads it
            p_->listen_sock = HZ_BAD_SOCKET;
        }
    }
    running_ = false;
}

void Beacon::announce(const PeerInfo& self) {
    std::lock_guard<std::mutex> lk(p_->mu);
    p_->payload = self.peer_id.empty() ? std::string() : encode_beacon(self);
    p_->self_id = self.peer_id;
}

void Beacon::tell_directly(const std::vector<std::string>& addresses) {
    std::vector<std::uint32_t> out;
    for (const auto& a : addresses) {
        in_addr v{};
        if (out.size() >= 16 || inet_pton(AF_INET, a.c_str(), &v) != 1) continue;
        if (std::find(out.begin(), out.end(), (std::uint32_t)v.s_addr) == out.end()) out.push_back(v.s_addr);
    }
    std::lock_guard<std::mutex> lk(p_->mu);
    p_->direct = std::move(out);
}

std::vector<PeerInfo> Beacon::peers(int stale_seconds) const {
    std::vector<PeerInfo> out;
    const std::int64_t cut = now_s() - stale_seconds;
    {
        std::lock_guard<std::mutex> lk(p_->mu);
        for (const auto& kv : p_->seen)
            if (kv.second.last_seen >= cut) out.push_back(kv.second);
    }
    std::sort(out.begin(), out.end(), [](const PeerInfo& a, const PeerInfo& b) {
        return a.display == b.display ? a.peer_id < b.peer_id : a.display < b.display;
    });
    return out;
}

/* --- sealed frames ------------------------------------------------------- */

namespace {

bool send_frame(socket_t s, const std::string& b) {
    unsigned char len[4] = {(unsigned char)(b.size() >> 24), (unsigned char)(b.size() >> 16),
                            (unsigned char)(b.size() >> 8), (unsigned char)b.size()};
    return send_all(s, (const char*)len, 4) && send_all(s, b.data(), b.size());
}

/* `cap` is the largest frame this read may hold. It is checked BEFORE the
 * buffer is sized: a length prefix is attacker-controlled, and sizing first
 * let any stranger who finished the handshake make the station commit up to
 * 1 MiB per connection while it waited for bytes that never came (security
 * review A1). */
bool recv_frame(socket_t s, std::string& out, bool* timed_out = nullptr, std::size_t cap = kMaxFrame,
                Clock::time_point deadline = {}) {
    unsigned char len[4];
    if (!recv_all(s, (char*)len, 4, timed_out, deadline)) return false;
    std::size_t n = ((std::size_t)len[0] << 24) | ((std::size_t)len[1] << 16) |
                    ((std::size_t)len[2] << 8) | len[3];
    if (n > cap || n > kMaxFrame) return false;
    out.resize(n);
    return n == 0 || recv_all(s, &out[0], n, nullptr, deadline);
}

}  // namespace

/* --- session ------------------------------------------------------------- */

struct Session::Impl {
    socket_t sock = HZ_BAD_SOCKET;
    crypto_secretstream_xchacha20poly1305_state tx{}, rx{};
    bool ready = false;
    /* The listener's slot, held from accept until the caller says the peer
     * has proven it belongs (`release_slot`) or the session closes. Freeing it
     * at the end of the handshake, which proves nothing, left every stranger
     * past it uncounted (security review A1). */
    std::shared_ptr<void> slot;
    Clock::time_point deadline{};  // for `receive`; zero = none
    std::string peer_kem;          // the X-Wing key the peer proved it holds
    std::string binding;           // the handshake's channel binding
};

Session::Session() : p_(new Impl) {}
Session::~Session() {
    close();
    delete p_;
}
bool Session::open() const { return p_ && p_->sock != HZ_BAD_SOCKET && p_->ready; }

void Session::close() {
    if (p_ && p_->sock != HZ_BAD_SOCKET) {
        hz_close(p_->sock);
        p_->sock = HZ_BAD_SOCKET;
    }
    if (p_) {
        p_->ready = false;
        p_->slot.reset();
        p_->deadline = {};
        p_->peer_kem.clear();
        p_->binding.clear();
    }
}

const std::string& Session::channel_binding() const {
    static const std::string none;
    return p_ ? p_->binding : none;
}

const std::string& Session::peer_kem_key() const {
    static const std::string none;
    return p_ ? p_->peer_kem : none;
}

void Session::release_slot() {
    if (p_) p_->slot.reset();
}

void Session::set_deadline_ms(int ms) {
    if (!p_) return;
    p_->deadline = ms > 0 ? Clock::now() + std::chrono::milliseconds(ms) : Clock::time_point{};
}


/* ── reaching and being reached (2026-12-05) ──────────────────────────────── */

namespace {

/* Receive and send give up after `ms`; 0 = never. Set before the greeting so
 * a peer that connects and says nothing cannot hold the thread (station review
 * B1), and cleared after it so a link keeps the old "wait forever" default its
 * callers set for themselves. */
void socket_deadline(socket_t s, int ms) {
#ifdef _WIN32
    DWORD tv = (DWORD)(ms < 0 ? 0 : ms);
#else
    timeval tv{ms / 1000, (ms % 1000) * 1000};
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof tv);
}

void set_blocking(socket_t s, bool blocking) {
#ifdef _WIN32
    u_long nb = blocking ? 0 : 1;
    ioctlsocket(s, FIONBIO, &nb);
#else
    const int f = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, blocking ? (f & ~O_NONBLOCK) : (f | O_NONBLOCK));
#endif
}

/* Connect within `ms`: a blocking connect to an address that drops packets
 * waits for the OS's own timeout, which is minutes on Linux. */
bool connect_within(socket_t s, const sockaddr* a, socklen_t n, int ms) {
    set_blocking(s, false);
    int r = ::connect(s, a, n);
    if (r != 0) {
#ifdef _WIN32
        if (WSAGetLastError() != WSAEWOULDBLOCK) return false;
#else
        if (errno != EINPROGRESS) return false;
#endif
        fd_set w, e;
        FD_ZERO(&w);
        FD_ZERO(&e);
        FD_SET(s, &w);
        FD_SET(s, &e);
        timeval tv{ms / 1000, (ms % 1000) * 1000};
        if (select((int)s + 1, nullptr, &w, &e, &tv) <= 0 || FD_ISSET(s, &e)) return false;
        int err = 0;
        socklen_t len = sizeof err;
        if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&err, &len) != 0 || err != 0) return false;
    }
    set_blocking(s, true);
    return true;
}

std::string address_text(const sockaddr_storage& ss) {
    char buf[INET6_ADDRSTRLEN] = {0};
    if (ss.ss_family == AF_INET) {
        inet_ntop(AF_INET, &((const sockaddr_in*)&ss)->sin_addr, buf, sizeof buf);
    } else if (ss.ss_family == AF_INET6) {
        const in6_addr& a6 = ((const sockaddr_in6*)&ss)->sin6_addr;
        /* A dual-stack socket reports an IPv4 peer as ::ffff:a.b.c.d. Shown
         * and counted as the IPv4 address it is, so the per-address limit
         * does not see two spellings of one sender. */
        static const unsigned char mapped[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};
        if (std::memcmp(a6.s6_addr, mapped, 12) == 0)
            inet_ntop(AF_INET, a6.s6_addr + 12, buf, sizeof buf);
        else
            inet_ntop(AF_INET6, &a6, buf, sizeof buf);
    }
    return buf;
}

}  // namespace

/* ── ONE SENDER, ONE COUNT (2026-12-08) ─────────────────────────────────────
 * A home or office connection is usually given a whole IPv6 /64: 2^64
 * addresses that are, for a limit, one sender. Counting each address alone
 * made "4 per address" no limit at all against one IPv6 machine (security
 * review A3). IPv4 (and IPv4 mapped into IPv6) is counted per address. */
std::string sender_group(const std::string& address) {
    if (address.find(':') == std::string::npos) return address;  // IPv4
    in6_addr a{};
    if (inet_pton(AF_INET6, address.c_str(), &a) != 1) return address;
    std::memset(a.s6_addr + 8, 0, 8);
    char buf[INET6_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET6, &a, buf, sizeof buf);
    return std::string(buf) + "/64";
}

/* Accepted: an owned socket plus a slot in the listener's count. */
Accepted::~Accepted() {
    if (valid()) hz_close((socket_t)sock_);
}
Accepted::Accepted(Accepted&& o) noexcept
    : address(std::move(o.address)), sock_(o.sock_), slot_(std::move(o.slot_)) {
    o.sock_ = ~std::uintptr_t(0);
}
Accepted& Accepted::operator=(Accepted&& o) noexcept {
    if (this != &o) {
        if (valid()) hz_close((socket_t)sock_);
        address = std::move(o.address);
        sock_ = o.sock_;
        slot_ = std::move(o.slot_);
        o.sock_ = ~std::uintptr_t(0);
    }
    return *this;
}
bool Accepted::valid() const { return sock_ != ~std::uintptr_t(0); }

struct Listener::Impl {
    socket_t sock = HZ_BAD_SOCKET;
    std::uint16_t port = 0;
    Limits limits;
    std::mutex mu;
    int in_flight = 0;
    std::map<std::string, int> per_address;
    std::atomic<std::uint64_t> refused{0};
};

Listener::Listener() : p_(std::make_shared<Impl>()) {}
Listener::~Listener() { close(); }
bool Listener::is_open() const { return p_->sock != HZ_BAD_SOCKET; }
std::uint16_t Listener::port() const { return p_->port; }
std::uint64_t Listener::refused() const { return p_->refused.load(); }

void Listener::close() {
    if (p_->sock != HZ_BAD_SOCKET) {
        hz_close(p_->sock);
        p_->sock = HZ_BAD_SOCKET;
    }
}

bool Listener::open(std::uint16_t port, std::string* error, Limits limits) {
    if (!net_ready()) {
        if (error) *error = "winsock unavailable";
        return false;
    }
    close();
    p_->limits = limits;
    const int yes = 1, no = 0;
    /* SO_REUSEADDR, as every listener here has always set: on POSIX it means
     * "a restart may rebind while old connections sit in TIME_WAIT". On
     * Windows it also lets another program of the same user bind the port;
     * SO_EXCLUSIVEADDRUSE would close that, at the price of a restart that
     * cannot rebind for minutes. A station is Linux, so it is left as it was
     * and written down here rather than traded silently. */
    auto prepare = [&](socket_t s) {
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof yes);
    };
    // IPv6 with IPv4 mapped in, where the system allows it ...
    socket_t s = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    bool bound = false;
    if (s != HZ_BAD_SOCKET) {
        prepare(s);
        setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&no, sizeof no);
        sockaddr_in6 a{};
        a.sin6_family = AF_INET6;
        a.sin6_addr = in6addr_any;
        a.sin6_port = htons(port);
        bound = bind(s, (sockaddr*)&a, sizeof a) == 0;
        if (!bound) hz_close(s);
    }
    // ... else IPv4 alone
    if (!bound) {
        s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == HZ_BAD_SOCKET) {
            if (error) *error = "could not open a socket";
            return false;
        }
        prepare(s);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons(port);
        if (bind(s, (sockaddr*)&a, sizeof a) != 0) {
            hz_close(s);
            if (error) *error = "could not listen on port " + std::to_string(port) + " (is it in use?)";
            return false;
        }
    }
    if (listen(s, 64) != 0) {
        hz_close(s);
        if (error) *error = "could not listen on port " + std::to_string(port);
        return false;
    }
    sockaddr_storage ss{};
    socklen_t n = sizeof ss;
    if (getsockname(s, (sockaddr*)&ss, &n) == 0)
        p_->port = ntohs(ss.ss_family == AF_INET6 ? ((sockaddr_in6*)&ss)->sin6_port : ((sockaddr_in*)&ss)->sin_port);
    p_->sock = s;
    return true;
}

bool Listener::wait(Accepted& out, int timeout_ms, std::string* error) {
    if (error) error->clear();
    if (!is_open()) {
        if (error) *error = "the listener is not open";
        return false;
    }
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now()).count();
        if (left <= 0) return false;
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(p_->sock, &fds);
        timeval tv{};  // by field: tv_usec is an int on macOS, a long on Linux
        tv.tv_sec = (decltype(tv.tv_sec))(left / 1000);
        tv.tv_usec = (decltype(tv.tv_usec))((left % 1000) * 1000);
        const int r = select((int)p_->sock + 1, &fds, nullptr, nullptr, &tv);
        if (r == 0) return false;
        if (r < 0) {
            if (error) *error = "the listener failed";
            return false;
        }
        sockaddr_storage ss{};
        socklen_t n = sizeof ss;
        socket_t c = accept(p_->sock, (sockaddr*)&ss, &n);
        if (c == HZ_BAD_SOCKET) continue;
        const std::string shown = address_text(ss);
        const std::string who = sender_group(shown);  // the key for the per-sender limit
        {
            std::lock_guard<std::mutex> lk(p_->mu);
            int& mine = p_->per_address[who];
            if (p_->in_flight >= p_->limits.in_flight || mine >= p_->limits.per_address) {
                if (mine == 0) p_->per_address.erase(who);
                ++p_->refused;
                hz_close(c);
                continue;  // over a limit: closed before a byte is read
            }
            ++mine;
            ++p_->in_flight;
        }
        /* The slot is released by whoever drops the last copy of it: `adopt`
         * when the handshake ends, or `Accepted`'s destructor if nobody adopts.
         * It holds the Impl by shared_ptr, so a listener closed meanwhile is
         * still counted correctly. */
        std::shared_ptr<Impl> impl = p_;
        out = Accepted();
        out.sock_ = (std::uintptr_t)c;
        out.address = shown;
        out.slot_ = std::shared_ptr<void>(nullptr, [impl, who](void*) {
            std::lock_guard<std::mutex> lk(impl->mu);
            --impl->in_flight;
            auto it = impl->per_address.find(who);
            if (it != impl->per_address.end() && --it->second <= 0) impl->per_address.erase(it);
        });
        return true;
    }
}

bool Session::adopt(Accepted&& in, const KeyPair& self, std::string& peer_public_key, std::string& sas,
                    std::string* error, int deadline_ms) {
    Accepted a = std::move(in);  // the slot is freed when this goes out of scope
    if (!a.valid()) {
        if (error) *error = "no connection to adopt";
        return false;
    }
    if (!sodium_ready()) {
        if (error) *error = "crypto unavailable";
        return false;
    }
    close();
    const socket_t c = (socket_t)a.sock_;
    socket_deadline(c, deadline_ms);
    Proven proven;
    if (!do_handshake(c, self, false, proven, p_->tx, p_->rx, error,
                      Clock::now() + std::chrono::milliseconds(deadline_ms > 0 ? deadline_ms : kHandshakeDeadlineMs)))
        return false;  // `a` closes it and frees its slot
    socket_deadline(c, 0);
    a.sock_ = ~std::uintptr_t(0);  // the session owns the socket now
    p_->sock = c;
    p_->ready = true;
    p_->slot = std::move(a.slot_);  // still counted until release_slot()
    peer_public_key = proven.peer_x;
    p_->peer_kem = proven.peer_kem;
    p_->binding = proven.binding;
    sas = proven.sas;
    return true;
}

void Session::keep_alive() {
    if (!p_ || p_->sock == HZ_BAD_SOCKET) return;
    const int yes = 1;
    setsockopt(p_->sock, SOL_SOCKET, SO_KEEPALIVE, (const char*)&yes, sizeof yes);
#if defined(TCP_KEEPIDLE)
    const int idle = 25, interval = 10, count = 4;
    setsockopt(p_->sock, IPPROTO_TCP, TCP_KEEPIDLE, (const char*)&idle, sizeof idle);
#if defined(TCP_KEEPINTVL)
    setsockopt(p_->sock, IPPROTO_TCP, TCP_KEEPINTVL, (const char*)&interval, sizeof interval);
#endif
#if defined(TCP_KEEPCNT)
    setsockopt(p_->sock, IPPROTO_TCP, TCP_KEEPCNT, (const char*)&count, sizeof count);
#endif
#elif defined(TCP_KEEPALIVE)  // macOS spells the idle time this way
    const int idle = 25;
    setsockopt(p_->sock, IPPROTO_TCP, TCP_KEEPALIVE, (const char*)&idle, sizeof idle);
#endif
}

bool Session::connect(const std::string& host, std::uint16_t port, const KeyPair& self,
                      std::string& peer_public_key, std::string& sas, std::string* error) {
    if (!sodium_ready() || !net_ready()) {
        if (error) *error = "crypto or winsock unavailable";
        return false;
    }
    if (self.kem_secret.size() != crypto_kem_SECRETKEYBYTES || self.kem_public.size() != crypto_kem_PUBLICKEYBYTES) {
        if (error) *error = "this device has no post-quantum key";
        return false;
    }
    close();
    /* A NAME OR A LITERAL, v4 OR v6 (2026-12-05). The beacon hands over dotted
     * IPv4, which getaddrinfo takes as it is; a station's row hands over a
     * domain. Each address is tried in the order the resolver gives. */
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* res = nullptr;
    const std::string service = std::to_string(port);
    if (host.empty() || getaddrinfo(host.c_str(), service.c_str(), &hints, &res) != 0 || !res) {
        if (error) *error = "could not find the address of " + (host.empty() ? std::string("(nothing)") : host);
        return false;
    }
    std::string last = "no answer at " + host + ":" + service;
    for (addrinfo* ai = res; ai; ai = ai->ai_next) {
        socket_t s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s == HZ_BAD_SOCKET) continue;
        if (!connect_within(s, ai->ai_addr, (socklen_t)ai->ai_addrlen, kConnectDeadlineMs)) {
            hz_close(s);
            continue;
        }
        socket_deadline(s, kHandshakeDeadlineMs);  // a server that accepts and then says nothing
        std::string why;
        Proven proven;
        if (!do_handshake(s, self, true, proven, p_->tx, p_->rx, &why,
                          Clock::now() + std::chrono::milliseconds(kHandshakeDeadlineMs))) {
            hz_close(s);
            last = why;
            continue;
        }
        socket_deadline(s, 0);
        freeaddrinfo(res);
        p_->sock = s;
        p_->ready = true;
        peer_public_key = proven.peer_x;
        p_->peer_kem = proven.peer_kem;
        p_->binding = proven.binding;
        sas = proven.sas;
        return true;
    }
    freeaddrinfo(res);
    if (error) *error = last;
    return false;
}

bool Session::accept_one(std::uint16_t port, const KeyPair& self, std::string& peer_public_key,
                         std::string& sas, int timeout_ms, std::string* error) {
    if (!sodium_ready() || !net_ready()) {
        if (error) *error = "crypto or winsock unavailable";
        return false;
    }
    close();
    /* The join's port: bound for one accept, as before, but the greeting now
     * has a deadline (station review B1), so a silent connection costs five
     * seconds of one join attempt rather than the join. */
    Listener l;
    if (!l.open(port, error, Listener::Limits{1, 1})) return false;
    Accepted a;
    std::string why;
    if (!l.wait(a, timeout_ms, &why)) {
        if (error) *error = why.empty() ? "no peer connected before the timeout" : why;
        return false;
    }
    l.close();
    return adopt(std::move(a), self, peer_public_key, sas, error);
}

bool Session::send(const std::string& payload, std::string* error, const Progress* progress) {
    if (!open()) {
        if (error) *error = "session is not open";
        return false;
    }
    std::size_t off = 0;
    std::vector<unsigned char> ct(kChunk + crypto_secretstream_xchacha20poly1305_ABYTES);
    do {
        const std::size_t n = std::min(kChunk, payload.size() - off);
        const bool last = (off + n >= payload.size());
        unsigned long long clen = 0;
        crypto_secretstream_xchacha20poly1305_push(
            &p_->tx, ct.data(), &clen, (const unsigned char*)payload.data() + off, n, nullptr,
            0, last ? crypto_secretstream_xchacha20poly1305_TAG_FINAL : 0);
        if (!send_frame(p_->sock, std::string((const char*)ct.data(), (std::size_t)clen))) {
            if (error) *error = "the connection dropped mid-send";
            return false;
        }
        off += n;
        if (progress && *progress) (*progress)(off, payload.size());
    } while (off < payload.size());
    return true;
}

void Session::set_timeout_ms(int ms) {
    if (!p_ || p_->sock == HZ_BAD_SOCKET) return;
#ifdef _WIN32
    DWORD tv = (DWORD)(ms < 0 ? 0 : ms);
#else
    timeval tv{ms / 1000, (ms % 1000) * 1000};
#endif
    setsockopt(p_->sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
    setsockopt(p_->sock, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof tv);
}

bool Session::receive(std::string& payload, std::string* error, std::size_t max_bytes, const Progress* progress) {
    if (!open()) {
        if (error) *error = "session is not open";
        return false;
    }
    payload.clear();
    std::vector<unsigned char> pt(kChunk + crypto_secretstream_xchacha20poly1305_ABYTES);
    /* No frame may be larger than one chunk, nor than the whole message the
     * caller will accept: a 256-byte room proof never needs a 60 KiB frame. */
    const std::size_t frame_cap =
        std::min(kChunk, max_bytes ? max_bytes : kChunk) + crypto_secretstream_xchacha20poly1305_ABYTES;
    for (int chunks = 0;; ++chunks) {
        std::string frame;
        bool timed_out = false;
        if (!recv_frame(p_->sock, frame, &timed_out, frame_cap, p_->deadline)) {
            /* A timeout BETWEEN messages is a quiet socket, and the caller may
             * simply ask again. A timeout in the MIDDLE of one is not: its first
             * chunks are already pulled through the stream state, so the next
             * receive could never authenticate. Said as a failure, so the
             * caller rebuilds the link instead (2026-09-25). */
            if (error) *error = timed_out && chunks == 0 ? "the receive timed out with nothing to read"
                                : timed_out           ? "the connection stalled in the middle of a message"
                                                      : "the connection dropped mid-receive";
            return false;
        }
        /* A FRAME NEVER HOLDS MORE THAN ONE CHUNK (2026-12-03). `send` seals at
         * most kChunk bytes per frame, but `recv_frame` admits up to kMaxFrame,
         * and `pull` writes frame.size() - ABYTES bytes into `pt` once the frame
         * authenticates. Any peer that finished the handshake -- which proves
         * nothing about who it is, so a stranger asking to join qualifies --
         * could write ~1 MiB past this buffer. Found by an adversary review. */
        if (frame.size() > pt.size()) {
            if (error) *error = "the peer sent a frame larger than one chunk";
            return false;
        }
        unsigned long long mlen = 0;
        unsigned char tag = 0;
        if (crypto_secretstream_xchacha20poly1305_pull(
                &p_->rx, pt.data(), &mlen, &tag, (const unsigned char*)frame.data(),
                frame.size(), nullptr, 0) != 0) {
            if (error) *error = "a frame failed authentication";
            return false;
        }
        payload.append((const char*)pt.data(), (std::size_t)mlen);
        if (max_bytes && payload.size() > max_bytes) {
            if (error) *error = "the peer sent a message larger than this step allows";
            return false;
        }
        if (tag == crypto_secretstream_xchacha20poly1305_TAG_FINAL) return true;
        if (progress && *progress) (*progress)(payload.size(), 0);
    }
}

}  // namespace hormiga::sync
