// sync/ingress: the per-connection gate an entry point puts in front of its
// Reticulum node (R3). Written first, as the exact check a Void Fruta fly's
// code had to pass (2026-12-07); kept as the gate's test.
#include "sync/ingress.hpp"

#include <cstdio>
#include <string>

using namespace hormiga::ingress;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}

// A Reticulum packet: flags byte, hops byte, [transport id 16], destination 16, context 1, data.
static std::string packet(int header_type, int packet_type, int hops, char dest_fill, bool ifac = false) {
    std::string p;
    p += (char)((ifac ? 0x80 : 0) | (header_type << 6) | (packet_type & 0x03));
    p += (char)hops;
    if (header_type == 1) p += std::string(16, 'T');
    p += std::string(16, dest_fill);
    p += '\0';
    p += "payload";
    return p;
}

int main() {
    const std::string path_dest(16, 'P');
    Rates r;
    r.path_request_destination = path_dest;
    Gate g(r, 0.0);  // created at t = 0: a new interface

    const std::string data = packet(0, 0, 0, 'D');
    const std::string ann = packet(0, 1, 0, 'A');
    const std::string pathreq = packet(0, 0, 0, 'P');

    int pass = 0;
    for (int i = 0; i < 1000; ++i) pass += g.admit(data, 1.0);
    ok(pass == 1000, "data packets are never limited");

    pass = 0;
    for (int i = 0; i < 3; ++i) pass += g.admit(ann, 10.0);
    ok(pass == 3, "a new interface: 3 announces in one second go");
    ok(!g.admit(ann, 10.0), "the 4th in that second is dropped");
    ok(g.dropped_announces() == 1, "and counted");
    ok(!g.admit(ann, 20.0), "within the 15 s penalty every announce is dropped");
    ok(g.penalised(20.0), "penalised() says so");
    ok(g.admit(data, 20.0), "but data still flows during a penalty");
    ok(!g.penalised(25.5), "the penalty ends 15 s after the drop that started it (10 + 15)");
    ok(g.admit(ann, 25.5), "and announces go again");

    // A settled interface (older than settle_after) gets the higher rate.
    Gate old(r, 0.0);
    pass = 0;
    for (int i = 0; i < 10; ++i) pass += old.admit(ann, 8000.0);
    ok(pass == 10, "settled: 10 announces in one second go");
    ok(!old.admit(ann, 8000.0), "the 11th is dropped");

    // The bucket refills at the rate: one announce per 1/3 s on a new interface.
    Gate q(r, 0.0);
    for (int i = 0; i < 3; ++i) q.admit(ann, 100.0);
    ok(!q.admit(ann, 100.1), "empty right after a burst");  // starts a penalty
    Gate q2(r, 0.0);
    for (int i = 0; i < 3; ++i) q2.admit(ann, 100.0);
    ok(q2.admit(ann, 100.34), "a third of a second later one more goes (refill at 3/s)");
    ok(!q2.admit(ann, 100.34), "but only one");

    // Path requests: their own bucket, 3/s new, 8/s settled.
    Gate p(r, 0.0);
    pass = 0;
    for (int i = 0; i < 3; ++i) pass += p.admit(pathreq, 5.0);
    ok(pass == 3 && !p.admit(pathreq, 5.0), "path requests: 3 a second on a new interface");
    ok(p.dropped_path_requests() == 1, "the drop is counted as a path request");
    ok(p.admit(ann, 5.0), "a path request flood does not penalise announces");
    Gate p8(r, 0.0);
    pass = 0;
    for (int i = 0; i < 9; ++i) pass += p8.admit(pathreq, 9000.0);
    ok(pass == 8, "path requests: 8 a second when settled");

    // Header type 2: the destination comes after a 16-byte transport id.
    Gate h2(r, 0.0);
    const std::string pr2 = packet(1, 0, 3, 'P');
    pass = 0;
    for (int i = 0; i < 4; ++i) pass += h2.admit(pr2, 1.0);
    ok(pass == 3, "a path request in a header-2 packet is found after the transport id");
    const std::string ann2 = packet(1, 1, 2, 'A');
    ok(h2.admit(ann2, 1.0), "header-2 announces are announces too");

    // Hops: an announce that has travelled 128 hops or more is dropped (the reference's PATHFINDER_M).
    Gate hp(r, 0.0);
    ok(!hp.admit(packet(0, 1, 128, 'A'), 1.0), "an announce at 128 hops is dropped");
    ok(!hp.penalised(1.0), "without a penalty");
    ok(hp.admit(packet(0, 1, 127, 'A'), 1.0), "at 127 it goes");

    // What it cannot read, it passes on, except what is too short to be a packet.
    Gate s(r, 0.0);
    ok(!s.admit(std::string("\x01", 1), 1.0), "one byte is not a packet");
    ok(!s.admit(std::string(), 1.0), "nor is nothing");
    pass = 0;
    for (int i = 0; i < 20; ++i) pass += s.admit(packet(0, 1, 0, 'A', true), 1.0);
    ok(pass == 0, "an IFAC packet (flag 0x80): no interface here uses IFAC, so it is dropped, not waved past the limits");
    ok(s.admit(packet(0, 2, 0, 'L'), 1.0) && s.admit(packet(0, 3, 0, 'L'), 1.0), "link requests and proofs pass");

    // No path-request destination configured: path requests are just data.
    Gate n(Rates{}, 0.0);
    pass = 0;
    for (int i = 0; i < 50; ++i) pass += n.admit(pathreq, 1.0);
    ok(pass == 50, "without a configured path-request destination nothing is a path request");

    // Time going backwards adds nothing and breaks nothing.
    Gate b(r, 0.0);
    for (int i = 0; i < 3; ++i) b.admit(ann, 50.0);
    ok(!b.admit(ann, 40.0), "time going backwards refills nothing");
    ok(b.admit(ann, 80.0), "and later time still works");

    // Custom rates.
    Rates fast = r;
    fast.announces_new = 1;
    Gate f(fast, 0.0);
    ok(f.admit(ann, 1.0) && !f.admit(ann, 1.0), "rates are configurable");

    std::printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
