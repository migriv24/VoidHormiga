/* sync_smoke.cpp — the merge and the LAN transport, tested against the ways
 * they can be quietly wrong.
 *
 * This is the phase F suite that okf/concepts/platform/data-planes.md §7 asked
 * for: "two folders on one machine and a file passed between them. No second
 * computer, no network, no encryption, no Phase 4. If the merge is wrong, that
 * is where it is cheapest to find out." The author's own stated fear was
 * duplicated data, so that is what most of this is about.
 *
 * THREE THINGS HERE ARE PINS RATHER THAN ASPIRATIONS, and they are marked:
 *
 *   1. A DELETION DOES NOT PROPAGATE. This increment enriches from bare state
 *      on every merge, so it has no memory of what this peer once observed, and
 *      "I removed it" is indistinguishable from "you added it". The test
 *      asserts the CURRENT behaviour on purpose — so the day someone adopts
 *      Palabra's container and fixes it, this test fails and tells them the
 *      limitation is gone rather than letting it change unnoticed.
 *   2. The one-sided report is the mitigation for (1) and is asserted to be
 *      complete, because it is the only thing standing between a volunteer and
 *      a resurrected contact.
 *   3. A truncated sealed payload must FAIL, not return its prefix — the same
 *      property backup_smoke.cpp exists to defend, at the network seam.
 *
 * The socket half runs on loopback in one process, two threads. That proves the
 * handshake, the key agreement, the SAS agreement and the framing; it does NOT
 * prove two machines on one Wi-Fi, and the concept page says so.
 */
#include "sync/merge.hpp"
#include "sync/peer.hpp"

#include <sodium.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using hz_test_socket = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using hz_test_socket = int;
#endif

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

using namespace hormiga::sync;

static int failures = 0;
static void ok(bool cond, const char* what) {
    std::printf("  %s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond) ++failures;
}

/* A minimal but REAL Void Core state document — the shape `export_state()`
 * produces, down to the keys the merge must preserve (`config`, `domains`)
 * and the ones it must replace (`mantles`). */
static std::string state(const std::string& runes, const char* base_url = "https://a.example") {
    return std::string("{\"active\":\"org\",\"version\":1,") +
           "\"config\":{\"actor\":\"human:hormiga\",\"site\":{\"base_url\":\"" + base_url +
           "\"}}," + "\"domains\":[],\"bindings\":[],\"scripts\":[]," +
           "\"mantles\":[{\"name\":\"org\",\"domain\":\"\",\"tags\":[],\"runes\":[" + runes +
           "]}]}";
}
static std::string rune(const char* id, const char* name, const char* phone,
                        const char* tags = "\"type:contact\"") {
    return std::string("{\"spirit\":{\"id\":\"") + id + "\",\"name\":\"" + name +
           "\"},\"glyph\":\"contact\",\"relations\":[],\"placement\":null," +
           "\"content\":{\"phone\":\"" + phone + "\"},\"tags\":[" + tags + "]}";
}

static bool has_conflict_on(const MergeResult& r, const char* field) {
    for (const auto& c : r.conflicts)
        if (c.field.find(field) != std::string::npos) return true;
    return false;
}
static bool reports_one_sided(const MergeResult& r, const char* rune_id, bool on_local) {
    for (const auto& o : r.one_sided)
        if (o.rune == rune_id && o.on_local == on_local) return true;
    return false;
}
static bool state_mentions(const std::string& s, const char* needle) {
    return s.find(needle) != std::string::npos;
}

/* ── 1. version names ───────────────────────────────────────────────────── */
static void test_version_names() {
    std::printf("version names\n");
    const std::string a = state(rune("rune_1", "ada", "555-0001"));

    ok(!version_name(a).empty(), "a real state document has a version name");
    ok(version_name(a) == version_name(a), "the same document names itself the same way");
    ok(version_name(a).rfind("v:", 0) == 0, "the name is a Palabra cut name (v:...)");

    /* THE POINT OF THE BEACON. Two peers who reached the same content by
     * different routes must agree; a different rune ORDER is the same content
     * (Void Core SPEC 4: rune order is preserved but not semantic). */
    const std::string two_ab =
        state(rune("rune_1", "ada", "555-0001") + "," + rune("rune_2", "bo", "555-0002"));
    const std::string two_ba =
        state(rune("rune_2", "bo", "555-0002") + "," + rune("rune_1", "ada", "555-0001"));
    ok(version_name(two_ab) == version_name(two_ba),
       "rune order does not change the version name");

    const std::string edited = state(rune("rune_1", "ada", "555-9999"));
    ok(version_name(a) != version_name(edited), "one edited field changes the version name");

    /* config is peer-local resolution and is NOT in the versioned slice, so a
     * device with a different site URL is still the same cut. */
    ok(version_name(a) == version_name(state(rune("rune_1", "ada", "555-0001"),
                                             "https://different.example")),
       "config is outside the versioned slice, so it does not move the name");

    std::string err;
    ok(version_name("{not json", &err).empty() && !err.empty(),
       "a malformed document reports rather than crashes");
}

/* ── 2. the merge ───────────────────────────────────────────────────────── */
static void test_merge_basics() {
    std::printf("merge\n");
    const std::string a = state(rune("rune_1", "ada", "555-0001"));

    MergeResult same = merge_states(a, a, "peerA", "peerB");
    ok(same.ok && same.identical, "two identical states report identical, and merge trivially");
    ok(same.conflicts.empty(), "identical states produce no conflicts");

    /* THE GUARD ON THE MINT. Two peers minting the same tags is a corruption
     * that presents as a silent drop, so it is refused rather than defaulted. */
    MergeResult bad = merge_states(a, a, "peerA", "peerA");
    ok(!bad.ok && !bad.error.empty(), "identical peer ids are refused, not accommodated");
    ok(!merge_states(a, "{oops", "peerA", "peerB").ok, "a malformed peer document is refused");
}

static void test_merge_one_sided_edit() {
    std::printf("merge: one side edited\n");
    const std::string a = state(rune("rune_1", "ada", "555-0001"));
    const std::string b = state(rune("rune_1", "ada", "555-7777"));

    MergeResult r = merge_states(a, b, "peerA", "peerB");
    ok(r.ok, "the merge completes");
    ok(!r.identical, "different states are not reported identical");
    ok(r.runes == 1, "one rune in, one rune out - no duplication");

    /* The author's stated fear, asserted directly: a merge must not turn one
     * contact into two. */
    ok(!state_mentions(r.merged_state, "rune_1\",\"name\":\"ada\"},\"glyph\":\"contact\","
                                       "\"relations\":[],\"placement\":null,\"content\":"
                                       "{\"phone\":\"555-0001\"}}"),
       "the merged document does not carry both copies of the rune verbatim");
}

static void test_merge_conflict() {
    std::printf("merge: concurrent edits to one field\n");
    /* Both peers changed the SAME field to DIFFERENT values. Neither is right,
     * and the system's whole posture is that a human settles it. */
    const std::string a = state(rune("rune_1", "ada", "555-1111"));
    const std::string b = state(rune("rune_1", "ada", "555-2222"));

    MergeResult r = merge_states(a, b, "peerA", "peerB");
    ok(r.ok, "a conflicting merge still completes - a conflict is a value, not an error");
    ok(!r.conflicts.empty(), "the conflict is REPORTED rather than resolved silently");
    ok(has_conflict_on(r, "phone"), "the conflict names the field that diverged");
    if (!r.conflicts.empty()) {
        ok(r.conflicts[0].sides.size() == 2, "both surviving values are carried");
        ok(!r.conflicts[0].hash.empty(),
           "the conflict has its own content address, so two peers name it identically");
    }
}

static void test_merge_addition() {
    std::printf("merge: an addition on one side\n");
    const std::string a = state(rune("rune_1", "ada", "555-0001"));
    const std::string b =
        state(rune("rune_1", "ada", "555-0001") + "," + rune("rune_2", "bo", "555-0002"));

    MergeResult r = merge_states(a, b, "peerA", "peerB");
    ok(r.ok && r.runes == 2, "the peer's new rune arrives");
    ok(state_mentions(r.merged_state, "rune_2"), "and is present in the merged document");
    ok(reports_one_sided(r, "rune_2", /*on_local=*/false),
       "and is reported as having come from the peer");
    ok(r.conflicts.empty(), "an addition is not a conflict");
}

/* ── 3. THE PIN: deletions do not propagate, and the report is the mitigation */
static void test_deletion_does_not_propagate() {
    std::printf("merge: deletion (KNOWN LIMITATION, pinned)\n");
    /* Local deleted rune_2. The peer still has it. A stateless join cannot tell
     * this apart from "the peer just added rune_2", so the rune comes back. */
    const std::string local = state(rune("rune_1", "ada", "555-0001"));
    const std::string peer =
        state(rune("rune_1", "ada", "555-0001") + "," + rune("rune_2", "bo", "555-0002"));

    MergeResult r = merge_states(local, peer, "peerA", "peerB");
    ok(r.ok, "the merge completes");
    ok(state_mentions(r.merged_state, "rune_2"),
       "PINNED: the deleted rune RETURNS - a fresh enrich has no memory of the removal");
    ok(reports_one_sided(r, "rune_2", /*on_local=*/false),
       "but it is reported one-sided, which is the only reason this is shippable");

    /* Symmetry: the same observation from the other direction. */
    MergeResult back = merge_states(peer, local, "peerA", "peerB");
    ok(back.ok && reports_one_sided(back, "rune_2", /*on_local=*/true),
       "and from the other side it is reported as ours alone");
    ok(r.version_merged == back.version_merged,
       "the merge is commutative: both orders reach the same cut");
}

/* ── 4. what must NOT be merged ─────────────────────────────────────────── */
static void test_config_is_not_merged() {
    std::printf("merge: peer-local resolution stays local\n");
    const std::string a = state(rune("rune_1", "ada", "555-0001"), "https://ours.example");
    const std::string b = state(rune("rune_1", "ada", "555-7777"), "https://theirs.example");

    MergeResult r = merge_states(a, b, "peerA", "peerB");
    ok(r.ok, "the merge completes");
    ok(state_mentions(r.merged_state, "https://ours.example"),
       "our own site.base_url survives the merge");
    ok(!state_mentions(r.merged_state, "https://theirs.example"),
       "the peer's config does NOT arrive - syncing cannot move a device's backends");
    ok(state_mentions(r.merged_state, "\"active\":\"org\""),
       "the rest of the local document is preserved around the spliced mantles");
}

/* ── 5. the short authentication string ─────────────────────────────────── */
static void test_sas() {
    std::printf("short authentication string\n");
    KeyPair a = generate_keypair(), b = generate_keypair(), c = generate_keypair();
    ok(a.public_key.size() == 32 && a.secret_key.size() == 32, "keypairs are X25519-sized");
    ok(a.public_key != b.public_key, "two keypairs differ");

    const std::string ab = short_auth_string(a.public_key, b.public_key);
    ok(ab.size() == 6, "the SAS is six characters - short enough to read aloud");
    /* THE PROPERTY THAT MAKES IT COMPARABLE OUT OF BAND: both ends compute it
     * without agreeing who goes first. */
    ok(ab == short_auth_string(b.public_key, a.public_key),
       "the SAS is symmetric, so both ends compute the same string");
    ok(ab != short_auth_string(a.public_key, c.public_key),
       "a substituted key changes it - which is what makes a machine-in-the-middle visible");

    for (char ch : ab)
        if (ch == '0' || ch == 'O' || ch == '1' || ch == 'I' || ch == 'L')
            ok(false, "the alphabet excludes characters that are misheard aloud");
    ok(true, "the alphabet excludes characters that are misheard aloud");
    ok(short_auth_string("short", b.public_key).empty(), "a malformed key yields no SAS");
    ok(fingerprint_of(a.public_key).size() == 16 &&
           fingerprint_of(a.public_key) != fingerprint_of(b.public_key),
       "fingerprints are short and distinguish keys");
}

/* ── 6. the sealed blob, including the failure a single-shot seal misses ── */
static void test_seal() {
    std::printf("sealed payloads\n");
    std::string key(32, '\0');
    for (int i = 0; i < 32; i++) key[i] = (char)(i * 7 + 1);
    std::string other = key;
    other[0] = (char)0x55;

    /* Multi-chunk on purpose: framing bugs live at the boundaries. */
    std::string plain;
    for (int i = 0; i < 200000; i++) plain.push_back((char)('a' + (i % 26)));

    std::string sealed, out, err;
    ok(seal_blob(plain, key, sealed), "a payload seals");
    ok(sealed.size() > plain.size(), "the sealed form carries its header and tags");
    ok(open_blob(sealed, key, out, &err) && out == plain, "and round-trips exactly");

    ok(!open_blob(sealed, other, out, &err), "a wrong key is refused");
    std::string tampered = sealed;
    tampered[tampered.size() / 2] ^= 0x01;
    ok(!open_blob(tampered, key, out, &err), "a single flipped byte is refused");

    /* THE ONE THAT MATTERS. Every byte of a truncated stream is authentic, so
     * per-chunk authentication cannot see it; only the FINAL tag can. Returning
     * a plausible prefix of somebody's database is the quiet failure. */
    std::string cut = sealed.substr(0, sealed.size() / 2);
    out.clear();
    err.clear();
    ok(!open_blob(cut, key, out, &err), "a TRUNCATED payload is refused, not returned in part");
    ok(err.find("truncated") != std::string::npos, "and it says truncated, so the log is useful");
}

/* ── 7. the beacon payload ──────────────────────────────────────────────── */
static void test_beacon_payload() {
    std::printf("beacon payload\n");
    PeerInfo self;
    self.peer_id = "ada-laptop";
    self.display = "Ada's laptop";
    self.version = "v:deadbeefcafe";
    self.fingerprint = "0011223344556677";
    self.port = 47732;

    PeerInfo got;
    ok(decode_beacon(encode_beacon(self), got), "a beacon round-trips");
    ok(got.peer_id == self.peer_id && got.version == self.version && got.port == self.port,
       "and carries the id, the cut name and the port");
    ok(got.display == self.display, "including a display name with an apostrophe in it");
    ok(got.last_seen > 0, "the receiver stamps when it heard it");

    /* An open UDP port receives whatever is on the network. Malformed input is
     * the expected case here, not the exceptional one. */
    ok(!decode_beacon("", got), "an empty datagram is rejected");
    ok(!decode_beacon("hello there", got), "random text is rejected");
    ok(!decode_beacon("{\"app\":\"somethingelse\",\"p\":1,\"id\":\"x\",\"v\":\"y\",\"port\":1}",
                      got),
       "another application's datagram is rejected");
    ok(!decode_beacon("{\"app\":\"voidhormiga\",\"p\":99,\"id\":\"x\",\"v\":\"y\",\"port\":1}",
                      got),
       "a future protocol version is rejected rather than half-parsed");
    ok(!decode_beacon("{\"app\":\"voidhormiga\",\"p\":1,\"v\":\"y\",\"port\":1}", got),
       "a beacon with no peer id is rejected");
    ok(!decode_beacon("{\"app\":\"voidhormiga\",\"p\":1,\"id\":\"x\",\"v\":\"y\",\"port\":99999}",
                      got),
       "an out-of-range port is rejected");
    ok(!decode_beacon(std::string("{\"app\":\"voidhormiga\",\"p\":1,\"id\":\"") +
                          std::string(4000, 'x') + "\",\"v\":\"y\",\"port\":1}",
                      got),
       "an oversized datagram is rejected before it is parsed");
}

/* ── 8. a real handshake and transfer, on loopback ──────────────────────── */
static void test_loopback_session() {
    std::printf("loopback session\n");
    const std::uint16_t port = 47799;
    KeyPair server = generate_keypair(), client = generate_keypair();

    std::string s_peer_pk, s_sas, s_err, s_got;
    bool s_ok = false, s_recv = false, s_send = false;
    std::thread listener([&] {
        Session in;
        s_ok = in.accept_one(port, server, s_peer_pk, s_sas, 5000, &s_err);
        if (!s_ok) return;
        s_recv = in.receive(s_got, &s_err);
        s_send = in.send("pong: " + s_got, &s_err);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    Session out;
    std::string c_peer_pk, c_sas, c_err;
    /* A payload larger than one chunk, because a state document is. */
    const std::string payload(150000, 'q');
    bool c_ok = out.connect("127.0.0.1", port, client, c_peer_pk, c_sas, &c_err);
    bool c_send = c_ok && out.send(payload, &c_err);
    std::string reply;
    bool c_recv = c_send && out.receive(reply, &c_err);
    out.close();
    listener.join();

    ok(c_ok, c_ok ? "the client connects and completes the handshake" : c_err.c_str());
    ok(s_ok, s_ok ? "the listener accepts and completes the handshake" : s_err.c_str());
    if (c_ok && s_ok) {
        ok(c_peer_pk == server.public_key && s_peer_pk == client.public_key,
           "each side learned the other's real public key");
        /* The whole security property, asserted: both ends independently
         * compute the same six characters for two humans to compare. */
        ok(!c_sas.empty() && c_sas == s_sas, "both ends derive the SAME short auth string");
        ok(c_sas == short_auth_string(client.public_key, server.public_key),
           "and it matches the SAS computed from the two public keys directly");
        ok(c_send && s_recv && s_got == payload,
           "a multi-chunk payload crosses the sealed channel intact");
        ok(c_recv && reply == "pong: " + payload, "and the reverse direction works too");
    }

    Session dead;
    std::string pk, sas, err;
    ok(!dead.connect("127.0.0.1", 1, client, pk, sas, &err) && !err.empty(),
       "connecting to a closed port reports rather than hangs");
    ok(!dead.send("x", &err), "a session that never opened refuses to send");
}

/* ── 8b. a hostile peer's oversized frame (2026-12-03) ──────────────────────
 * `send` never seals more than one chunk per frame, but the wire admits frames
 * up to 1 MiB, and `receive` used to pull any authenticated frame into a
 * one-chunk buffer: a heap overflow any peer that finished the handshake could
 * cause, and the handshake proves nothing about who that is. This client
 * speaks the real protocol by hand so it can send what `Session` never would.
 * Without the guard the receive SUCCEEDS (and has already written past the
 * buffer); with it, the receive refuses. */
static void test_oversized_frame_refused() {
    std::printf("an oversized frame from a hostile peer\n");
    const std::uint16_t port = 47798;
    KeyPair server = generate_keypair(), evil = generate_keypair();
    std::string s_pk, s_sas, s_err, s_got;
    bool s_ok = false, s_recv = true;
    std::thread listener([&] {
        Session in;
        s_ok = in.accept_one(port, server, s_pk, s_sas, 5000, &s_err);
        if (s_ok) s_recv = in.receive(s_got, &s_err);
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(250));  // the listener also starts winsock

    hz_test_socket s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    bool sent = ::connect(s, (sockaddr*)&a, sizeof a) == 0;
    auto put = [&](const void* p, std::size_t n) {
        sent = sent && ::send(s, (const char*)p, (int)n, 0) == (int)n;
    };
    auto get = [&](void* p, std::size_t n) {
        std::size_t got = 0;
        while (sent && got < n) {
            const int r = ::recv(s, (char*)p + got, (int)(n - got), 0);
            if (r <= 0) sent = false;
            else got += (std::size_t)r;
        }
    };
    // the greeting: magic, protocol 1, public key; then the peer's
    std::string hello = std::string("HRMG") + char(1) + evil.public_key;
    put(hello.data(), hello.size());
    unsigned char theirs[5 + crypto_kx_PUBLICKEYBYTES];
    get(theirs, sizeof theirs);
    unsigned char rxk[crypto_kx_SESSIONKEYBYTES], txk[crypto_kx_SESSIONKEYBYTES];
    sent = sent && crypto_kx_client_session_keys(rxk, txk, (const unsigned char*)evil.public_key.data(),
                                                 (const unsigned char*)evil.secret_key.data(),
                                                 theirs + 5) == 0;
    crypto_secretstream_xchacha20poly1305_state tx;
    unsigned char hdr[crypto_secretstream_xchacha20poly1305_HEADERBYTES];
    crypto_secretstream_xchacha20poly1305_init_push(&tx, hdr, txk);
    put(hdr, sizeof hdr);
    get(hdr, sizeof hdr);  // theirs; not needed to send
    // ONE frame carrying 200 KB: valid, authenticated, and far over a chunk
    const std::string big(200 * 1024, 'x');
    std::vector<unsigned char> ct(big.size() + crypto_secretstream_xchacha20poly1305_ABYTES);
    unsigned long long clen = 0;
    crypto_secretstream_xchacha20poly1305_push(&tx, ct.data(), &clen, (const unsigned char*)big.data(),
                                               big.size(), nullptr, 0,
                                               crypto_secretstream_xchacha20poly1305_TAG_FINAL);
    const unsigned char len[4] = {(unsigned char)(clen >> 24), (unsigned char)(clen >> 16),
                                  (unsigned char)(clen >> 8), (unsigned char)clen};
    put(len, 4);
    put(ct.data(), (std::size_t)clen);
    listener.join();
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
    ok(sent && s_ok, sent && s_ok ? "a hand-rolled peer completes the handshake" : s_err.c_str());
    ok(!s_recv && s_got.empty(), "a frame larger than one chunk is refused, not decrypted into the buffer");
}

/* ── 9. two live beacons, every path at once (2026-10-14) ────────────────
 * The beacon now sends each announcement by several paths (the group per
 * interface, broadcasts, unicast to gateways and members), so a receiver gets
 * several copies. `heard` is the Migos screen's connection strength and must
 * count announcements, not copies. A machine that delivers no multicast or
 * broadcast to itself (some CI) cannot run this, and says so rather than
 * failing. */
static void test_live_beacons() {
    std::printf("live beacons\n");
    PeerInfo a, b;
    a.peer_id = "smoke-beacon-a";
    a.display = "A";
    a.version = "v:a";
    b.peer_id = "smoke-beacon-b";
    b.display = "B";
    b.version = "v:b";
    Beacon ba, bb;
    std::string err;
    if (!ba.start(a, &err) || !bb.start(b, &err)) {
        std::printf("  skip the beacon port is not available here (%s)\n", err.c_str());
        return;
    }
    // tell_directly takes what it can use and ignores the rest
    ba.tell_directly({"127.0.0.1", "not an address", "", "999.1.1.1"});
    std::this_thread::sleep_for(std::chrono::milliseconds(4500)); // announcements at ~0 s and ~3 s
    auto find = [](const Beacon& at, const char* id) {
        for (const auto& p : at.peers(30))
            if (p.peer_id == id) return p;
        return PeerInfo{};
    };
    const PeerInfo heard_a = find(bb, "smoke-beacon-a"), heard_b = find(ba, "smoke-beacon-b");
    ba.stop();
    bb.stop();
    if (heard_a.peer_id.empty() && heard_b.peer_id.empty()) {
        std::printf("  skip nothing is delivered to this machine's own beacon port\n");
        return;
    }
    ok(!heard_a.peer_id.empty() && !heard_b.peer_id.empty(), "two beacons hear each other");
    ok(heard_a.heard >= 1 && heard_a.heard <= 2 && heard_b.heard >= 1 && heard_b.heard <= 2,
       "two announcements, however many copies arrived, count as at most two");
    ok(find(ba, "smoke-beacon-a").peer_id.empty(), "a beacon does not list itself");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // a test killed on a timeout still shows how far it got
    std::printf("sync smoke\n");
    test_version_names();
    test_merge_basics();
    test_merge_one_sided_edit();
    test_merge_conflict();
    test_merge_addition();
    test_deletion_does_not_propagate();
    test_config_is_not_merged();
    test_sas();
    test_seal();
    test_beacon_payload();
    test_loopback_session();
    test_oversized_frame_refused();
    test_live_beacons();
    std::printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
