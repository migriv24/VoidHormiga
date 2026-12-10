/* sync/peer_internal.hpp — what peer.cpp and handshake.cpp share, and nothing
 * else includes: the socket type, the bounded reads, and the handshake.
 * Split out of peer.cpp on 2026-12-08 when the post-quantum handshake pushed
 * it past its length budget. */
#pragma once

#include "sync/peer.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>  // the default gateways: on a phone's hotspot, the phone
using socket_t = SOCKET;
#define HZ_BAD_SOCKET INVALID_SOCKET
#define hz_close closesocket
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_t = int;
#define HZ_BAD_SOCKET (-1)
#define hz_close ::close
#endif

#include <sodium.h>

#include <chrono>
#include <cstddef>
#include <string>

namespace hormiga::sync::internal {

using Clock = std::chrono::steady_clock;

inline constexpr char kMagic[4] = {'H', 'R', 'M', 'G'};
inline constexpr std::size_t kChunk = 60 * 1024;  // plaintext bytes per sealed frame
inline constexpr unsigned char kProtocol = 3;  // 2026-12-08: post-quantum; 1 is refused (2 was never shipped)

bool sodium_ready();
bool net_ready();
std::string hex(const unsigned char* p, std::size_t n);
bool send_all(socket_t s, const char* p, std::size_t n);
void recv_timeout(socket_t s, long long ms);
/* Exactly n bytes, or false. With a deadline, each recv waits only for the
 * time left, and the read fails once it has passed. */
bool recv_all(socket_t s, char* p, std::size_t n, bool* timed_out = nullptr, Clock::time_point deadline = {});

struct Proven {
    std::string peer_x;    // the peer's long-term X25519 key (padding, and today's fingerprint)
    std::string peer_kem;  // the peer's long-term X-Wing key, which it proved it holds
    std::string sas;
    std::string binding;   // 32 bytes, unique to this session: what a later proof is bound to
};

/* Handshake v3 (handshake.cpp has the whole description). */
bool do_handshake(socket_t s, const KeyPair& self, bool is_client, Proven& out,
                  crypto_secretstream_xchacha20poly1305_state& tx,
                  crypto_secretstream_xchacha20poly1305_state& rx, std::string* error,
                  Clock::time_point deadline);

}  // namespace hormiga::sync::internal
