// reach/natpmp: NAT-PMP and PCP MAP, byte for byte, and the UDP exchange against a pretend gateway on
// loopback (R6). Written first, as the exact check a Void Fruta fly's code had to pass (2026-12-07).
#include "reach/natpmp.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

using namespace hormiga::reach;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}
static std::string bytes(std::initializer_list<int> b) {
    std::string s;
    for (int x : b) s += (char)(unsigned char)x;
    return s;
}
static std::string hex(const std::string& s) {
    std::string h;
    char t[4];
    for (unsigned char c : s) {
        std::snprintf(t, sizeof t, "%02x", c);
        h += t;
    }
    return h;
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    // ── NAT-PMP (RFC 6886) ──
    ok(natpmp::external_address_request() == bytes({0, 0}), "NAT-PMP: the external address request is 0,0");
    PortMapping m;
    ok(natpmp::parse_external_address(bytes({0, 128, 0, 0, 0, 0, 0x12, 0x34, 203, 0, 113, 7}), m), "parses a reply");
    ok(m.ok && m.result == 0 && m.epoch == 0x1234 && m.external_address == "203.0.113.7", "address, epoch, success");
    PortMapping bad;
    ok(natpmp::parse_external_address(bytes({0, 128, 0, 2, 0, 0, 0, 1, 0, 0, 0, 0}), bad) && !bad.ok && bad.result == 2,
       "a refusal parses, with ok false and the result code");
    PortMapping junk;
    ok(!natpmp::parse_external_address(bytes({0, 129, 0, 0}), junk), "a short or wrong reply does not parse");
    ok(!natpmp::parse_external_address(bytes({0, 129, 0, 0, 0, 0, 0, 1, 1, 2, 3, 4}), junk), "the wrong opcode does not parse");

    ok(hex(natpmp::map_request(true, 4242, 4243, 7200)) == "0002000010921093" "00001c20", "NAT-PMP: a TCP map request, byte for byte");
    ok(hex(natpmp::map_request(false, 53, 0, 0)) == "000100000035000000000000", "a UDP delete (lifetime 0), byte for byte");
    PortMapping mm;
    ok(natpmp::parse_map_reply(bytes({0, 130, 0, 0, 0, 0, 0, 9, 0x10, 0x92, 0x10, 0x93, 0, 0, 0x1c, 0x20}), mm), "parses a TCP map reply");
    ok(mm.ok && mm.tcp && mm.internal_port == 4242 && mm.external_port == 4243 && mm.lifetime == 7200 && mm.epoch == 9,
       "ports, lifetime, epoch, protocol");
    PortMapping mu;
    ok(natpmp::parse_map_reply(bytes({0, 129, 0, 0, 0, 0, 0, 9, 0, 53, 0, 53, 0, 0, 0, 0}), mu) && !mu.tcp, "a UDP map reply");
    ok(!natpmp::parse_map_reply(bytes({0, 128, 0, 0, 0, 0, 0, 9, 0, 53, 0, 53, 0, 0, 0, 0}), mu), "an address reply is not a map reply");

    // ── PCP (RFC 6887) MAP ──
    std::array<std::uint8_t, 12> nonce{};
    for (int i = 0; i < 12; ++i) nonce[i] = (std::uint8_t)(0xa0 + i);
    const std::string req = pcp::map_request(nonce, true, 4242, 4243, 7200, "192.168.1.20");
    ok(req.size() == 60, "PCP: a MAP request is 60 bytes");
    ok(hex(req) ==
           "02010000" "00001c20" "00000000000000000000ffffc0a80114"  // version 2, MAP, lifetime, client ::ffff:192.168.1.20
           "a0a1a2a3a4a5a6a7a8a9aaab" "06000000" "1092" "1093"  // nonce, TCP, reserved, ports
           "00000000000000000000ffff00000000",                    // suggested external: ::ffff:0.0.0.0 (IPv4, any)
       "PCP: the MAP request, byte for byte");
    const std::string req6 = pcp::map_request(nonce, false, 80, 0, 600, "2001:db8::5");
    ok(req6.size() == 60 && hex(req6.substr(8, 16)) == "20010db8000000000000000000000005", "an IPv6 client address goes in as is");
    ok(hex(req6.substr(40, 4)) == "00500000" && (unsigned char)req6[36] == 17, "UDP is protocol 17; no suggested port is 0");
    ok(hex(req6.substr(44, 16)) == std::string(32, '0'), "an IPv6 request suggests :: (any)");
    ok(pcp::map_request(nonce, true, 1, 1, 1, "not an address").empty(), "a bad client address gives an empty request");

    std::string rep = bytes({2, 0x81, 0, 0, 0, 0, 0x1c, 0x20, 0, 0, 0, 5});
    rep += std::string(12, '\0');
    for (int i = 0; i < 12; ++i) rep += (char)(0xa0 + i);
    rep += bytes({6, 0, 0, 0, 0x10, 0x92, 0x10, 0x93});
    rep += bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 198, 51, 100, 9});
    PortMapping pm;
    ok(pcp::parse_map_reply(rep, nonce, pm), "PCP: parses a MAP success");
    ok(pm.ok && pm.result == 0 && pm.lifetime == 7200 && pm.epoch == 5 && pm.internal_port == 4242 &&
           pm.external_port == 4243 && pm.external_address == "198.51.100.9" && pm.tcp,
       "lifetime, epoch, ports, the IPv4-mapped external address");
    std::string rep6 = rep;
    const std::string v6 = bytes({0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x42});
    rep6.replace(44, 16, v6);
    PortMapping pm6;
    ok(pcp::parse_map_reply(rep6, nonce, pm6) && pm6.external_address == "2001:db8::42", "an IPv6 external address, compressed");
    std::array<std::uint8_t, 12> other = nonce;
    other[0] ^= 1;
    PortMapping pn;
    ok(!pcp::parse_map_reply(rep, other, pn), "a reply to another nonce is not ours");
    std::string fail = rep;
    fail[3] = 8;  // NO_RESOURCES
    PortMapping pf;
    ok(pcp::parse_map_reply(fail, nonce, pf) && !pf.ok && pf.result == 8, "an error result parses with ok false");
    PortMapping old;
    ok(!pcp::parse_map_reply(bytes({0, 0x81, 0, 1, 0, 0, 0, 7}), nonce, old) && old.try_natpmp,
       "a NAT-PMP server answering 'unsupported version' says: try NAT-PMP");
    PortMapping shortr;
    ok(!pcp::parse_map_reply(rep.substr(0, 50), nonce, shortr) && !shortr.try_natpmp, "a short reply does not parse");

    ok(std::string(result_text(false, 2)).find("efused") != std::string::npos ||
           std::string(result_text(false, 2)).find("uthori") != std::string::npos,
       "NAT-PMP result 2 reads as refused / not authorized");
    ok(std::string(result_text(true, 8)).find("esource") != std::string::npos, "PCP result 8 reads as no resources");
    ok(std::string(result_text(true, 999)).size() > 0, "an unknown code still reads as something");

    // ── the UDP exchange, against a pretend gateway on loopback ──
    int fd = (int)::socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = 0;
    ::bind(fd, (sockaddr*)&a, sizeof a);
    socklen_t len = sizeof a;
    ::getsockname(fd, (sockaddr*)&a, &len);
    const int port = ntohs(a.sin_port);
    std::thread gw([fd] {
        char buf[256];
        sockaddr_in from{};
        socklen_t fl = sizeof from;
        // ignore the first datagram, as a lossy network would: the client must retry
        int n = (int)::recvfrom(fd, buf, sizeof buf, 0, (sockaddr*)&from, &fl);
        fl = sizeof from;
        n = (int)::recvfrom(fd, buf, sizeof buf, 0, (sockaddr*)&from, &fl);
        if (n == 2) {
            const std::string r = bytes({0, 128, 0, 0, 0, 0, 0, 1, 10, 0, 0, 1});
            ::sendto(fd, r.data(), (int)r.size(), 0, (sockaddr*)&from, fl);
        }
    });
    const auto t0 = std::chrono::steady_clock::now();
    const std::string got = udp_transact("127.0.0.1", port, natpmp::external_address_request(), 4);
    gw.join();
    PortMapping lm;
    ok(natpmp::parse_external_address(got, lm) && lm.external_address == "10.0.0.1", "udp_transact: retries after a lost datagram");
    const auto t1 = std::chrono::steady_clock::now();
    const std::string none = udp_transact("127.0.0.1", port, natpmp::external_address_request(), 2);
    const double waited = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
    ok(none.empty(), "no answer: empty");
    ok(waited > 0.6 && waited < 2.0, "two tries wait about 250 + 500 ms");
    ok(std::chrono::duration<double>(t1 - t0).count() < 2.0, "the retry came after about 250 ms");
    ok(udp_transact("not a host name at all", port, "x", 1).empty(), "a bad host: empty, quickly");
#ifdef _WIN32
    ::closesocket(fd);
#else
    ::close(fd);
#endif
    std::printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
