// NAT-PMP (RFC 6886) and PCP (RFC 6887) MAP: ask the home gateway to open a
// port and report the public address it forwards that port to. The declarations
// below are the whole surface Hormiga Server needs; the protocol bytes and the
// UDP exchange live in natpmp.cpp.

#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace hormiga::reach {

// One decoded answer, from either protocol. `ok` means the gateway reported
// success; `result` keeps the raw code so callers can log or explain it.
struct PortMapping {
    bool ok = false;          // the router said success (result code 0)
    int result = 0;           // the protocol's result code
    std::uint32_t epoch = 0, lifetime = 0;
    std::uint16_t internal_port = 0, external_port = 0;
    std::string external_address;   // dotted IPv4, or compressed lowercase IPv6 text (inet_ntop style)
    bool tcp = true;
    bool try_natpmp = false;  // a PCP request was answered by a NAT-PMP-only router: ask again in NAT-PMP
};

namespace natpmp {
std::string external_address_request();                       // the 2-byte request
bool parse_external_address(const std::string& reply, PortMapping& out);  // 12 bytes, opcode 128
std::string map_request(bool tcp, std::uint16_t internal_port, std::uint16_t suggested_external,
                        std::uint32_t lifetime);                // 12 bytes; opcode 1 UDP, 2 TCP
bool parse_map_reply(const std::string& reply, PortMapping& out);  // 16 bytes, opcode 129 or 130
}  // namespace natpmp

namespace pcp {
std::string map_request(const std::array<std::uint8_t, 12>& nonce, bool tcp, std::uint16_t internal_port,
                        std::uint16_t suggested_external, std::uint32_t lifetime,
                        const std::string& client_address);    // empty if client_address is not an IP
bool parse_map_reply(const std::string& reply, const std::array<std::uint8_t, 12>& nonce, PortMapping& out);
}  // namespace pcp

const char* result_text(bool pcp, int code);   // a short English phrase for the code; never null

/* Send `request` to host:port over UDP and return the first reply (up to 1100 bytes); retry per RFC 6886:
 * wait 250 ms, then 500, 1000... doubling, `tries` sends in all. Empty on timeout or any error. On Windows
 * it calls WSAStartup itself. It must not block longer than the waits add up to (plus a little). */
std::string udp_transact(const std::string& host, int port, const std::string& request, int tries = 4);

}  // namespace hormiga::reach
