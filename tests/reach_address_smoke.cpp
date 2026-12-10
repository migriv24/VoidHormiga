// reach/address: address kinds and the reachability ladder (R6). Written first, as the exact check a
// Void Fruta fly's code had to pass (2026-12-07); kept as its test.
#include "reach/address.hpp"

#include <cstdio>
#include <string>

using namespace hormiga::reach;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}
static bool is(const char* a, AddressKind k) {
    const bool r = classify(a) == k;
    if (!r) std::printf("     %s classified as %s\n", a, kind_name(classify(a)));
    return r;
}
static const Way* find(const std::vector<Way>& w, const std::string& id) {
    for (const auto& x : w)
        if (x.id == id) return &x;
    return nullptr;
}

int main() {
    // ── classify ──
    ok(is("192.168.1.20", AddressKind::private_v4) && is("10.0.0.1", AddressKind::private_v4) &&
           is("172.16.0.1", AddressKind::private_v4) && is("172.31.255.255", AddressKind::private_v4),
       "RFC 1918 is private");
    ok(is("172.32.0.1", AddressKind::global_v4) && is("172.15.0.1", AddressKind::global_v4), "the edges of 172.16/12");
    ok(is("100.64.0.1", AddressKind::shared_cgnat) && is("100.127.255.254", AddressKind::shared_cgnat) &&
           is("100.63.255.255", AddressKind::global_v4) && is("100.128.0.0", AddressKind::global_v4),
       "100.64/10 is the carrier's shared space (CGNAT), and only that");
    ok(is("127.0.0.1", AddressKind::loopback) && is("::1", AddressKind::loopback), "loopback");
    ok(is("169.254.3.4", AddressKind::link_local) && is("fe80::1", AddressKind::link_local) &&
           is("fe80::1%eth0", AddressKind::link_local) && is("FE80::abcd%12", AddressKind::link_local),
       "link-local, with a zone or not, any case");
    ok(is("0.0.0.0", AddressKind::unspecified) && is("::", AddressKind::unspecified), "unspecified");
    ok(is("224.0.0.251", AddressKind::multicast) && is("239.255.255.250", AddressKind::multicast) &&
           is("ff02::1", AddressKind::multicast),
       "multicast");
    ok(is("192.0.2.1", AddressKind::documentation) && is("198.51.100.9", AddressKind::documentation) &&
           is("203.0.113.7", AddressKind::documentation) && is("2001:db8::5", AddressKind::documentation),
       "documentation ranges");
    ok(is("fd12:3456:789a::1", AddressKind::unique_local_v6) && is("fc00::1", AddressKind::unique_local_v6), "fc00::/7");
    ok(is("8.8.8.8", AddressKind::global_v4) && is("2a01:4f8::1", AddressKind::global_v6) &&
           is("2600:1700:abcd::12", AddressKind::global_v6),
       "global");
    ok(is("::ffff:192.168.0.1", AddressKind::private_v4) && is("::ffff:8.8.8.8", AddressKind::global_v4),
       "an IPv4-mapped IPv6 address is classified as its IPv4");
    ok(is("", AddressKind::invalid) && is("256.1.1.1", AddressKind::invalid) && is("1.2.3", AddressKind::invalid) &&
           is("[::1]", AddressKind::invalid) && is("example.com", AddressKind::invalid) && is("1:2:3", AddressKind::invalid) &&
           is("01.2.3.4x", AddressKind::invalid),
       "anything else is invalid");
    ok(is_public(AddressKind::global_v4) && is_public(AddressKind::global_v6) && !is_public(AddressKind::shared_cgnat) &&
           !is_public(AddressKind::private_v4) && !is_public(AddressKind::documentation),
       "is_public: only global");
    ok(std::string(kind_name(AddressKind::shared_cgnat)) == "shared_cgnat" &&
           std::string(kind_name(AddressKind::global_v6)) == "global_v6",
       "kind_name is the enumerator's name");

    // ── the ladder ──
    // A home behind CGNAT: the router's own outside address is in 100.64/10; no IPv6.
    Observations cg;
    cg.local_addresses = {"192.168.1.20", "127.0.0.1", "fe80::5%3"};
    cg.router_external = "100.72.1.9";
    cg.router_mapping_answered = true;
    cg.seen_from_outside = "73.12.40.2";
    auto w = ladder(cg);
    ok(w.size() >= 5, "the ladder has every rung");
    ok(!w.empty() && w[0].id == "lan" && w[0].works, "first: the LAN works (a private address)");
    ok(find(w, "ipv6-direct") && !find(w, "ipv6-direct")->works, "no global IPv6: no direct IPv6");
    ok(find(w, "port-forward") && !find(w, "port-forward")->works &&
           find(w, "port-forward")->why.find("CGNAT") != std::string::npos,
       "CGNAT: a port forward cannot work, and the reason says CGNAT");
    ok(find(w, "router-map") && !find(w, "router-map")->works, "the router answered but mapped nothing");
    ok(w.back().id == "entry-point" && w.back().works, "last: an entry point always works (it dials out)");
    ok(!find(w, "already-open"), "nothing is open: no already-open rung");

    // The same CGNAT seen only from outside: the router said nothing, the outside saw a different address.
    Observations cg2;
    cg2.local_addresses = {"192.168.1.20"};
    cg2.router_external = "8.8.4.4";
    cg2.seen_from_outside = "1.1.1.1";
    auto w2 = ladder(cg2);
    ok(find(w2, "port-forward") && !find(w2, "port-forward")->works &&
           find(w2, "port-forward")->why.find("CGNAT") != std::string::npos,
       "the router's outside address differs from what the outside saw: CGNAT");

    // A plain home router that allows mapping, with IPv6.
    Observations home;
    home.local_addresses = {"192.168.0.31", "2600:1700:abcd::31", "fd00::31"};
    home.router_external = "8.8.4.4";
    home.router_mapping_answered = true;
    home.router_mapping_allowed = true;
    home.seen_from_outside = "8.8.4.4";
    auto w3 = ladder(home);
    ok(find(w3, "ipv6-direct") && find(w3, "ipv6-direct")->works, "a global IPv6 address: direct IPv6 may work");
    ok(find(w3, "router-map") && find(w3, "router-map")->works, "the router mapped a port");
    ok(find(w3, "port-forward") && find(w3, "port-forward")->works, "a public outside address: a forward can work");
    ok(find(w3, "entry-point") && find(w3, "entry-point")->works, "an entry point still works");

    // No router answered and nothing seen from outside: a forward is possible but unknown; it is not 'works'.
    Observations quiet;
    quiet.local_addresses = {"10.0.0.8"};
    auto w4 = ladder(quiet);
    ok(find(w4, "port-forward") && !find(w4, "port-forward")->works && !find(w4, "port-forward")->why.empty(),
       "nothing known: a forward is not claimed to work, and says why");
    ok(find(w4, "router-map") && !find(w4, "router-map")->works, "no router answered: no mapping");

    // The router said nothing, but the outside saw a public address: a forward can work.
    Observations seen;
    seen.local_addresses = {"10.0.0.8"};
    seen.seen_from_outside = "8.8.4.4";
    ok(find(ladder(seen), "port-forward")->works, "outside saw a public address, no router report: a forward can work");

    // Already reachable: an outside test connected back.
    Observations open = home;
    open.reachable_from_outside = true;
    auto w5 = ladder(open);
    ok(!w5.empty() && w5[0].id == "already-open" && w5[0].works, "reachable from outside: already-open comes first");

    // No network at all.
    Observations none;
    none.local_addresses = {"127.0.0.1", "::1"};
    auto w6 = ladder(none);
    ok(!w6.empty() && w6[0].id == "lan" && !w6[0].works, "only loopback: the LAN does not work");
    ok(w6.back().id == "entry-point" && !w6.back().works, "and neither does an entry point (nothing to dial out on)");

    for (const auto& x : w3) ok(!x.why.empty(), ("every rung says why: " + x.id).c_str());
    std::printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
