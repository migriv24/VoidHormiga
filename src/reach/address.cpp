// reach/address.cpp — what kind of address this is, and which ways a server
// can be reached given what it observed (R6: the "can people reach this
// server?" screen). Written by a Void Fruta fly against
// tests/reach_address_smoke.cpp (2026-12-07).
//
// Parsing and classification are done here without inet_pton, so the same
// code builds on Windows, Linux and macOS without extra system libraries.
// Every malformed input becomes invalid, never an exception.
#include "reach/address.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace hormiga::reach {
namespace {

bool parse_hex_group(const std::string& token, std::uint16_t& value) {
    if (token.empty() || token.size() > 4) return false;
    std::uint16_t v = 0;
    for (char c : token) {
        std::uint16_t nibble = 0;
        if (c >= '0' && c <= '9') nibble = static_cast<std::uint16_t>(c - '0');
        else if (c >= 'a' && c <= 'f') nibble = static_cast<std::uint16_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') nibble = static_cast<std::uint16_t>(c - 'A' + 10);
        else return false;
        v = static_cast<std::uint16_t>((v << 4) | nibble);
    }
    value = v;
    return true;
}

bool parse_ipv4(const std::string& text, std::array<unsigned char, 4>& out) {
    std::size_t pos = 0;
    for (int part = 0; part < 4; ++part) {
        if (part != 0) {
            if (pos >= text.size() || text[pos] != '.') return false;
            ++pos;
        }
        if (pos >= text.size() || text[pos] < '0' || text[pos] > '9') return false;
        int value = 0;
        const std::size_t start = pos;
        while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
            value = value * 10 + (text[pos] - '0');
            if (value > 255) return false;
            ++pos;
        }
        if (pos == start) return false;
        out[static_cast<std::size_t>(part)] = static_cast<unsigned char>(value);
    }
    return pos == text.size();
}

bool split_groups(const std::string& text, std::vector<std::uint16_t>& groups) {
    if (text.empty()) return true;
    std::size_t pos = 0;
    while (true) {
        const std::size_t colon = text.find(':', pos);
        const std::string token = text.substr(pos, colon == std::string::npos ? std::string::npos : colon - pos);
        std::uint16_t value = 0;
        if (!parse_hex_group(token, value)) return false;
        groups.push_back(value);
        if (colon == std::string::npos) break;
        pos = colon + 1;
    }
    return true;
}

std::string hex_group(std::uint16_t value) {
    static const char digits[] = "0123456789abcdef";
    std::string out(4, '0');
    for (int i = 3; i >= 0; --i) {
        out[static_cast<std::size_t>(i)] = digits[value & 0x0f];
        value = static_cast<std::uint16_t>(value >> 4);
    }
    return out;
}

bool parse_ipv6(const std::string& text, std::array<unsigned char, 16>& out) {
    std::string address = text;
    const std::size_t dot = address.find('.');
    if (dot != std::string::npos) {
        const std::size_t colon = address.rfind(':');
        if (colon == std::string::npos) return false;
        const std::string tail = address.substr(colon + 1);
        std::array<unsigned char, 4> ipv4{};
        if (!parse_ipv4(tail, ipv4)) return false;
        const std::uint16_t high = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ipv4[0]) << 8) | static_cast<std::uint16_t>(ipv4[1]));
        const std::uint16_t low = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ipv4[2]) << 8) | static_cast<std::uint16_t>(ipv4[3]));
        address = address.substr(0, colon + 1) + hex_group(high) + ":" + hex_group(low);
    }

    std::vector<std::uint16_t> groups;
    const std::size_t compression = address.find("::");
    if (compression == std::string::npos) {
        if (!split_groups(address, groups)) return false;
        if (groups.size() != 8) return false;
    } else {
        if (address.find("::", compression + 2) != std::string::npos) return false;
        const std::string before = address.substr(0, compression);
        const std::string after = address.substr(compression + 2);
        std::vector<std::uint16_t> front;
        std::vector<std::uint16_t> back;
        if (!before.empty() && !split_groups(before, front)) return false;
        if (!after.empty() && !split_groups(after, back)) return false;
        if (front.size() + back.size() > 7) return false;
        groups = front;
        const std::size_t zeros = 8 - front.size() - back.size();
        for (std::size_t i = 0; i < zeros; ++i) groups.push_back(0);
        groups.insert(groups.end(), back.begin(), back.end());
    }

    for (std::size_t i = 0; i < 8; ++i) {
        out[i * 2] = static_cast<unsigned char>(groups[i] >> 8);
        out[i * 2 + 1] = static_cast<unsigned char>(groups[i] & 0xff);
    }
    return true;
}

AddressKind classify_v4(const std::array<unsigned char, 4>& a) {
    const unsigned int b0 = a[0];
    const unsigned int b1 = a[1];
    const unsigned int b2 = a[2];
    const unsigned int b3 = a[3];
    if (b0 == 0 && b1 == 0 && b2 == 0 && b3 == 0) return AddressKind::unspecified;
    if (b0 == 127) return AddressKind::loopback;
    if (b0 == 169 && b1 == 254) return AddressKind::link_local;
    if (b0 == 10) return AddressKind::private_v4;
    if (b0 == 172 && b1 >= 16 && b1 <= 31) return AddressKind::private_v4;
    if (b0 == 192 && b1 == 168) return AddressKind::private_v4;
    if (b0 == 100 && b1 >= 64 && b1 <= 127) return AddressKind::shared_cgnat;
    if ((b0 == 192 && b1 == 0 && b2 == 2) ||
        (b0 == 198 && b1 == 51 && b2 == 100) ||
        (b0 == 203 && b1 == 0 && b2 == 113)) return AddressKind::documentation;
    if (b0 >= 224 && b0 <= 239) return AddressKind::multicast;
    return AddressKind::global_v4;
}

AddressKind classify_v6(const std::array<unsigned char, 16>& a) {
    bool all_zero = true;
    for (unsigned char byte : a) {
        if (byte != 0) {
            all_zero = false;
            break;
        }
    }
    if (all_zero) return AddressKind::unspecified;

    bool loopback = true;
    for (std::size_t i = 0; i < 15; ++i) {
        if (a[i] != 0) {
            loopback = false;
            break;
        }
    }
    if (loopback && a[15] == 1) return AddressKind::loopback;

    if (a[0] == 0xfe && (a[1] & 0xc0) == 0x80) return AddressKind::link_local;
    if ((a[0] & 0xfe) == 0xfc) return AddressKind::unique_local_v6;
    if (a[0] == 0x20 && a[1] == 0x01 && a[2] == 0x0d && a[3] == 0xb8) return AddressKind::documentation;
    if (a[0] == 0xff) return AddressKind::multicast;
    return AddressKind::global_v6;
}

} // namespace

AddressKind classify(const std::string& text) {
    std::array<unsigned char, 4> v4{};
    if (parse_ipv4(text, v4)) return classify_v4(v4);

    std::string address = text;
    const std::size_t percent = address.find('%');
    if (percent != std::string::npos) {
        if (percent == 0 || percent + 1 >= address.size()) return AddressKind::invalid;
        if (address.find('%', percent + 1) != std::string::npos) return AddressKind::invalid;
        address.resize(percent);
    }

    std::array<unsigned char, 16> v6{};
    if (!parse_ipv6(address, v6)) return AddressKind::invalid;

    bool mapped = true;
    for (std::size_t i = 0; i < 10; ++i) {
        if (v6[i] != 0) {
            mapped = false;
            break;
        }
    }
    if (mapped && v6[10] == 0xff && v6[11] == 0xff) {
        const std::array<unsigned char, 4> ipv4 = {v6[12], v6[13], v6[14], v6[15]};
        return classify_v4(ipv4);
    }

    return classify_v6(v6);
}

const char* kind_name(AddressKind k) {
    switch (k) {
        case AddressKind::invalid: return "invalid";
        case AddressKind::unspecified: return "unspecified";
        case AddressKind::loopback: return "loopback";
        case AddressKind::link_local: return "link_local";
        case AddressKind::private_v4: return "private_v4";
        case AddressKind::shared_cgnat: return "shared_cgnat";
        case AddressKind::unique_local_v6: return "unique_local_v6";
        case AddressKind::documentation: return "documentation";
        case AddressKind::multicast: return "multicast";
        case AddressKind::global_v4: return "global_v4";
        case AddressKind::global_v6: return "global_v6";
    }
    return "invalid";
}

bool is_public(AddressKind k) {
    return k == AddressKind::global_v4 || k == AddressKind::global_v6;
}

std::vector<Way> ladder(const Observations& o) {
    bool lan_works = false;
    bool ipv6_direct = false;
    for (const std::string& address : o.local_addresses) {
        const AddressKind kind = classify(address);
        if (kind == AddressKind::private_v4 || kind == AddressKind::shared_cgnat ||
            kind == AddressKind::unique_local_v6 || kind == AddressKind::global_v4 ||
            kind == AddressKind::global_v6) {
            lan_works = true;
        }
        if (kind == AddressKind::global_v6) ipv6_direct = true;
    }

    std::vector<Way> rungs;
    if (o.reachable_from_outside) {
        rungs.push_back({"already-open", true,
                         "An outside test connected back to the open port, so the server is already reachable."});
    }

    rungs.push_back({"lan", lan_works,
                     lan_works
                         ? "A local address is usable on this network, so a device on the same network can connect directly."
                         : "No local address is usable on a LAN, so only this machine can reach itself."});

    rungs.push_back({"ipv6-direct", ipv6_direct,
                     ipv6_direct
                         ? "A global IPv6 address is present, though the router's IPv6 firewall may still need to allow the port."
                         : "No global IPv6 address is present, so there is no direct IPv6 path."});

    Way router_map;
    router_map.id = "router-map";
    router_map.works = o.router_mapping_allowed;
    if (o.router_mapping_allowed) {
        router_map.why = "The router answered and allowed a port mapping, so it can open a path from outside.";
    } else if (o.router_mapping_answered) {
        router_map.why = "The router answered, but it did not allow a port mapping.";
    } else {
        router_map.why = "No router answered a mapping request, so no mapping can be set up.";
    }
    rungs.push_back(router_map);

    Way port_forward;
    port_forward.id = "port-forward";
    const AddressKind external_kind = classify(o.router_external);
    bool cgnat = false;
    if (external_kind == AddressKind::private_v4 || external_kind == AddressKind::shared_cgnat) {
        cgnat = true;
        port_forward.why =
            "The router's outside address is private or in shared CGNAT space, so a port forward cannot work through CGNAT.";
    } else if (!o.router_external.empty() && !o.seen_from_outside.empty() &&
               o.router_external != o.seen_from_outside) {
        cgnat = true;
        port_forward.why =
            "The router's outside address differs from what an outside echo saw, which means CGNAT, so a port forward cannot work.";
    }

    if (cgnat) {
        port_forward.works = false;
    } else if (!o.router_external.empty() && is_public(external_kind)) {
        port_forward.works = true;
        port_forward.why = "The router reports a public outside address, so a port forward can work.";
    } else if (o.router_external.empty() && is_public(classify(o.seen_from_outside))) {
        port_forward.works = true;
        port_forward.why = "An outside echo saw a public address, so a port forward can work.";
    } else {
        port_forward.works = false;
        if (o.router_external.empty() && o.seen_from_outside.empty()) {
            port_forward.why =
                "No router report or outside address is available, so check the router's status page for a usable port forward.";
        } else if (o.router_external.empty()) {
            port_forward.why =
                "The outside echo did not see a public address, so check the router's status page for a usable port forward.";
        } else {
            port_forward.why =
                "The router's outside address is not public, so check the router's status page for a usable port forward.";
        }
    }
    rungs.push_back(port_forward);

    rungs.push_back({"entry-point", lan_works,
                     lan_works
                         ? "It dials out to a Reticulum entry point, so nothing has to be opened."
                         : "It dials out to a Reticulum entry point, but there is no LAN address to dial out from."});

    return rungs;
}

} // namespace hormiga::reach
