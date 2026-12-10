// NAT-PMP (RFC 6886) and PCP (RFC 6887) MAP.
//
// Written by a Void Fruta fly against tests/natpmp_smoke.cpp (2026-12-07); the
// socket exchange was changed on import (a connected socket, poll()).
//
// Hormiga Server may sit behind a home gateway that only forwards a port after
// being asked: NAT-PMP is the older, tiny request/reply protocol, PCP the newer
// one that also carries IPv6 addresses. Both use short fixed-layout datagrams
// over UDP, so this file is mostly byte counting: build the request, send it,
// wait long enough for a reply, and decode the answer without ever reading past
// the bytes that actually arrived.

#include "reach/natpmp.hpp"

#include <cstddef>
#include <cstring>
#include <mutex>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace hormiga::reach {
namespace {

// The two platforms spell sockets, their length type and their close call
// differently; everything else below is portable.
#ifdef _WIN32
using socket_type = SOCKET;
constexpr socket_type bad_socket = INVALID_SOCKET;
using socklen_type = int;
void close_socket(socket_type s) { ::closesocket(s); }
#else
using socket_type = int;
constexpr socket_type bad_socket = -1;
using socklen_type = socklen_t;
void close_socket(socket_type s) { ::close(s); }
#endif

// All protocol integers travel big-endian; these two read and write that form.
std::uint16_t read16(const std::string& s, std::size_t at) {
    return (std::uint16_t)(((std::uint16_t)(unsigned char)s[at] << 8) | (unsigned char)s[at + 1]);
}

std::uint32_t read32(const std::string& s, std::size_t at) {
    return ((std::uint32_t)(unsigned char)s[at] << 24) |
           ((std::uint32_t)(unsigned char)s[at + 1] << 16) |
           ((std::uint32_t)(unsigned char)s[at + 2] << 8) |
           (std::uint32_t)(unsigned char)s[at + 3];
}

void append16(std::string& s, std::uint16_t v) {
    s += (char)(unsigned char)(v >> 8);
    s += (char)(unsigned char)(v & 0xff);
}

void append32(std::string& s, std::uint32_t v) {
    s += (char)(unsigned char)(v >> 24);
    s += (char)(unsigned char)(v >> 16);
    s += (char)(unsigned char)(v >> 8);
    s += (char)(unsigned char)v;
}

// inet_ntop gives the dotted IPv4 and the compressed lowercase IPv6 text that
// the rest of the project expects; an empty string means the call failed.
std::string text_ipv4(const unsigned char* p) {
    char buf[INET_ADDRSTRLEN] = {};
    if (::inet_ntop(AF_INET, p, buf, sizeof buf) == nullptr) return std::string();
    return std::string(buf);
}

std::string text_ipv6(const unsigned char* p) {
    char buf[INET6_ADDRSTRLEN] = {};
    if (::inet_ntop(AF_INET6, p, buf, sizeof buf) == nullptr) return std::string();
    return std::string(buf);
}

// An IPv4 address carried in a 16-byte PCP field is written ::ffff:a.b.c.d; the
// shape of those first twelve bytes is how we tell the two families apart.
const unsigned char v4_mapped_prefix[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};

}  // namespace

namespace natpmp {

std::string external_address_request() {
    std::string r;
    r += (char)0;  // version 0
    r += (char)0;  // opcode 0: ask for the external address
    return r;
}

bool parse_external_address(const std::string& reply, PortMapping& out) {
    out = PortMapping{};
    if (reply.size() < 12) return false;                     // the reply is exactly 12 bytes
    if ((unsigned char)reply[0] != 0) return false;          // version 0 only
    if ((unsigned char)reply[1] != 128) return false;        // opcode 128: external address reply
    out.result = read16(reply, 2);
    out.epoch = read32(reply, 4);
    out.external_address = text_ipv4((const unsigned char*)reply.data() + 8);
    out.ok = (out.result == 0);
    return true;
}

std::string map_request(bool tcp, std::uint16_t internal_port, std::uint16_t suggested_external,
                        std::uint32_t lifetime) {
    std::string r;
    r.reserve(12);
    r += (char)0;                  // version 0
    r += (char)(tcp ? 2 : 1);      // opcode 1 is UDP, 2 is TCP
    append16(r, 0);                // reserved
    append16(r, internal_port);
    append16(r, suggested_external);
    append32(r, lifetime);         // 0 means: delete the mapping
    return r;
}

bool parse_map_reply(const std::string& reply, PortMapping& out) {
    out = PortMapping{};
    if (reply.size() < 16) return false;                     // the map reply is exactly 16 bytes
    if ((unsigned char)reply[0] != 0) return false;          // version 0 only
    const unsigned char opcode = (unsigned char)reply[1];
    if (opcode != 129 && opcode != 130) return false;        // 129 UDP map reply, 130 TCP map reply
    out.result = read16(reply, 2);
    out.epoch = read32(reply, 4);
    out.internal_port = read16(reply, 8);
    out.external_port = read16(reply, 10);
    out.lifetime = read32(reply, 12);
    out.tcp = (opcode == 130);
    out.ok = (out.result == 0);
    return true;
}

}  // namespace natpmp

namespace pcp {

std::string map_request(const std::array<std::uint8_t, 12>& nonce, bool tcp, std::uint16_t internal_port,
                        std::uint16_t suggested_external, std::uint32_t lifetime,
                        const std::string& client_address) {
    in_addr v4{};
    in6_addr v6{};
    const bool is4 = (::inet_pton(AF_INET, client_address.c_str(), &v4) == 1);
    const bool is6 = !is4 && (::inet_pton(AF_INET6, client_address.c_str(), &v6) == 1);
    if (!is4 && !is6) return std::string();                  // not an IP: no request can be built

    std::string r;
    r.reserve(60);
    r += (char)2;                  // version 2
    r += (char)1;                  // R = 0, opcode 1 (MAP)
    append16(r, 0);                // reserved
    append32(r, lifetime);
    if (is4) {                     // client address, IPv4 written as ::ffff:a.b.c.d
        for (int i = 0; i < 10; ++i) r += (char)0;
        r += (char)0xff;
        r += (char)0xff;
        r.append((const char*)&v4, 4);
    } else {
        r.append((const char*)&v6, 16);
    }
    for (int i = 0; i < 12; ++i) r += (char)nonce[i];
    r += (char)(tcp ? 6 : 17);     // IANA protocol number: 6 TCP, 17 UDP
    r += (char)0;                  // reserved
    r += (char)0;
    r += (char)0;
    append16(r, internal_port);
    append16(r, suggested_external);
    if (is4) {                     // suggested external IPv4: ::ffff:0.0.0.0 (any)
        for (int i = 0; i < 10; ++i) r += (char)0;
        r += (char)0xff;
        r += (char)0xff;
        for (int i = 0; i < 4; ++i) r += (char)0;
    } else {                       // suggested external IPv6: :: (any)
        for (int i = 0; i < 16; ++i) r += (char)0;
    }
    return r;
}

bool parse_map_reply(const std::string& reply, const std::array<std::uint8_t, 12>& nonce, PortMapping& out) {
    out = PortMapping{};

    // A gateway that only speaks NAT-PMP answers a PCP request with its own
    // version-0 header (first byte 0) and UNSUPP_VERSION (1). That is not a
    // malformed reply: it tells the caller to ask again in NAT-PMP.
    if (reply.size() >= 4 && (unsigned char)reply[0] == 0 && read16(reply, 2) == 1) {
        out.result = 1;
        out.try_natpmp = true;
        return false;
    }

    if (reply.size() < 60) return false;                     // 24-byte header plus 36-byte MAP body
    if ((unsigned char)reply[0] != 2) return false;          // version 2 only
    if ((unsigned char)reply[1] != 0x81) return false;       // R = 1, opcode 1 (MAP)
    if (std::memcmp(reply.data() + 24, nonce.data(), 12) != 0) return false;  // not our transaction

    out.result = (unsigned char)reply[3];
    out.lifetime = read32(reply, 4);
    out.epoch = read32(reply, 8);
    out.tcp = ((unsigned char)reply[36] == 6);
    out.internal_port = read16(reply, 40);
    out.external_port = read16(reply, 42);

    const unsigned char* external = (const unsigned char*)reply.data() + 44;
    if (std::memcmp(external, v4_mapped_prefix, 12) == 0) {
        out.external_address = text_ipv4(external + 12);
    } else {
        out.external_address = text_ipv6(external);
    }
    out.ok = (out.result == 0);
    return true;
}

}  // namespace pcp

const char* result_text(bool pcp, int code) {
    if (pcp) {
        switch (code) {
            case 0: return "success";
            case 1: return "unsupported version";
            case 2: return "not authorized";
            case 3: return "malformed request";
            case 4: return "unsupported opcode";
            case 5: return "unsupported option";
            case 6: return "malformed option";
            case 7: return "network failure";
            case 8: return "no resources";
            case 9: return "unsupported protocol";
            case 10: return "user-exceeded quota";
            case 11: return "cannot provide external address";
            case 12: return "address mismatch";
            case 13: return "excessive remote peers";
            default: return "unknown result code";
        }
    }
    switch (code) {
        case 0: return "success";
        case 1: return "unsupported version";
        case 2: return "not authorized / refused";
        case 3: return "network failure";
        case 4: return "out of resources";
        case 5: return "unsupported opcode";
        default: return "unknown result code";
    }
}

std::string udp_transact(const std::string& host, int port, const std::string& request, int tries) {
    if (tries < 1) tries = 1;

#ifdef _WIN32
    // The gateway exchange is the first socket use in a fresh process, so make
    // sure Winsock is up even if the caller never called WSAStartup itself.
    static std::once_flag wsa_once;
    std::call_once(wsa_once, [] {
        WSADATA data;
        WSAStartup(MAKEWORD(2, 2), &data);
    });
#endif

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* resolved = nullptr;
    const std::string service = std::to_string(port);
    if (::getaddrinfo(host.c_str(), service.c_str(), &hints, &resolved) != 0 || resolved == nullptr) {
        return std::string();
    }

    std::string reply;
    for (addrinfo* ai = resolved; ai != nullptr && reply.empty(); ai = ai->ai_next) {
        const socket_type sock = ::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (sock == bad_socket) continue;

        /* Connected, so the system hands us only datagrams from the gateway:
         * RFC 6886 says a reply from any other address is ignored, or anyone on
         * the LAN could answer for the router (found importing this, 2026-12-07). */
        if (::connect(sock, ai->ai_addr, (socklen_type)ai->ai_addrlen) != 0) {
            close_socket(sock);
            continue;
        }
        for (int attempt = 0; attempt < tries && reply.empty(); ++attempt) {
            const int sent = (int)::send(sock, request.data(), (int)request.size(), 0);
            if (sent < 0) break;  // this address family does not work; try the next one

            // RFC 6886: wait 250 ms for the first reply, then double. The cap
            // keeps a silly `tries` value from overflowing the millisecond count.
            int wait_ms = 250;
            for (int k = 0; k < attempt && wait_ms < 60000; ++k) wait_ms *= 2;

            // poll, not select: an fd_set overflows past descriptor 1023 on POSIX
#ifdef _WIN32
            WSAPOLLFD pfd{};
            pfd.fd = sock;
            pfd.events = POLLRDNORM;
            const int ready = ::WSAPoll(&pfd, 1, wait_ms);
#else
            pollfd pfd{};
            pfd.fd = sock;
            pfd.events = POLLIN;
            const int ready = ::poll(&pfd, 1, wait_ms);
#endif
            if (ready < 0) break;     // the socket itself is in trouble
            if (ready == 0) continue; // timeout: send again

            char buf[1100];
            const int got = (int)::recv(sock, buf, (int)sizeof buf, 0);
            if (got > 0) reply.assign(buf, (std::size_t)got);
            /* An ICMP "port unreachable" (no NAT-PMP server there) arrives as
             * an error on a connected socket: nothing will answer, stop. */
            else if (got < 0) break;
        }
        close_socket(sock);
    }

    ::freeaddrinfo(resolved);
    return reply;
}

}  // namespace hormiga::reach
