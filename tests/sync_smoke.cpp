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
#include "sync/peer_detail.hpp"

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

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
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

/* ── 5. the keys (the short code is the handshake's now: §8d) ──────────── */
static void test_sas() {
    std::printf("keys\n");
    KeyPair a = generate_keypair(), b = generate_keypair();
    ok(a.public_key.size() == 32 && a.secret_key.size() == 32, "the X25519 pair is X25519-sized");
    ok(a.kem_public.size() == 1216 && a.kem_secret.size() == 32,
       "the post-quantum pair is X-Wing: a 1216-byte public key from a 32-byte seed");
    ok(a.public_key != b.public_key && a.kem_public != b.kem_public, "two keypairs differ");
    ok(kem_public_of(a.kem_secret) == a.kem_public, "the X-Wing public key follows from its seed");
    ok(kem_public_of("short").empty(), "a malformed seed yields no key");
    ok(new_kem_secret().size() == 32 && new_kem_secret() != new_kem_secret(), "fresh seeds are random");
    ok(fingerprint_of(a.public_key).size() == 16 &&
           fingerprint_of(a.public_key) != fingerprint_of(b.public_key),
       "fingerprints are short and distinguish keys");
    ok(kem_fingerprint_of(a.kem_public).size() == 32 &&
           kem_fingerprint_of(a.kem_public) != kem_fingerprint_of(b.kem_public) &&
           kem_fingerprint_of(a.public_key).empty(),
       "a post-quantum fingerprint is 128 bits, and only of an X-Wing key");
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

    std::string s_peer_pk, s_sas, s_err, s_got, s_kem;
    bool s_ok = false, s_recv = false, s_send = false;
    std::thread listener([&] {
        Session in;
        s_ok = in.accept_one(port, server, s_peer_pk, s_sas, 5000, &s_err);
        if (!s_ok) return;
        s_kem = in.peer_kem_key();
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
    const std::string c_kem = out.peer_kem_key();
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
        ok(c_kem == server.kem_public && s_kem == client.kem_public,
           "each side learned the post-quantum key the other PROVED it holds");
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
#ifdef SO_NOSIGPIPE
    { const int one = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one); }  // macOS: no MSG_NOSIGNAL
#endif
    bool sent = ::connect(s, (sockaddr*)&a, sizeof a) == 0;
    auto put = [&](const void* p, std::size_t n) {
#ifdef MSG_NOSIGNAL
        const int flags = MSG_NOSIGNAL;  // the listener may close first: no SIGPIPE
#else
        const int flags = 0;
#endif
        sent = sent && ::send(s, (const char*)p, (int)n, flags) == (int)n;
    };
    auto get = [&](void* p, std::size_t n) {
        std::size_t got = 0;
        while (sent && got < n) {
            const int r = ::recv(s, (char*)p + got, (int)(n - got), 0);
            if (r <= 0) sent = false;
            else got += (std::size_t)r;
        }
    };
    // the real handshake, by the test-only door; then a frame Session never sends
    crypto_secretstream_xchacha20poly1305_state tx, rx;
    std::string epk, ekem, esas, eerr;
    sent = sent && detail::handshake_on((std::uintptr_t)s, evil, true, epk, ekem, esas, tx, rx, &eerr);
    /* What the handshake did, kept apart from the big send below: the listener
     * refuses the frame and closes while it is still arriving, so the rest of
     * that send may fail, rightly. On macOS it did, and the test read it as a
     * failed handshake (CI, 2026-12-20). */
    const bool shook = sent;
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
    ok(shook && s_ok, shook && s_ok ? "a hand-rolled peer completes the handshake"
                                    : (shook ? s_err.c_str() : ("the hand-rolled handshake failed: " + eerr).c_str()));
    ok(!s_recv && s_got.empty(), "a frame larger than one chunk is refused, not decrypted into the buffer");
}

/* ── 8c. a listener on the internet (2026-12-05, station review B1/B2) ─────
 * Before: one accept at a time, the handshake on the listener's own thread with
 * no deadline. One connection that says nothing -- an internet scanner, a phone
 * that lost its signal mid-dial -- held the port, and no member could connect
 * until a restart. Now the listener only accepts, each handshake has its own
 * thread and a deadline, and slots are capped per address. The real client
 * here dials by NAME ("localhost"), which also proves the resolver and the
 * dual-stack socket. */
static hz_test_socket silent_connect(std::uint16_t port) {
    hz_test_socket s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    ::connect(s, (sockaddr*)&a, sizeof a);
    return s;  // and then it says nothing
}
static void hz_test_close(hz_test_socket s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

static void test_listener_survives_silence() {
    std::printf("a listener on the internet: silence, caps, a name\n");
    KeyPair server = generate_keypair(), member = generate_keypair();
    Listener l;
    std::string err;
    ListenerLimits limits;
    limits.per_address = 2;
    const bool opened = l.open(0, &err, limits);
    ok(opened && l.port() != 0, opened ? "the listener binds once, on a port it chose" : err.c_str());
    if (!opened) return;
    const std::uint16_t port = l.port();

    std::atomic<bool> done{false};
    std::atomic<int> served{0};
    std::vector<std::thread> workers;
    std::mutex wmu;
    std::thread acceptor([&] {
        while (!done) {
            Accepted in;
            if (!l.wait(in, 100)) continue;
            std::lock_guard<std::mutex> lk(wmu);
            workers.emplace_back([&, in = std::move(in)]() mutable {
                Session s;
                std::string pk, sas, why, got;
                if (!s.adopt(std::move(in), server, pk, sas, &why, 1000)) return;  // a 1 s greeting, for the test
                s.set_timeout_ms(2000);
                if (s.receive(got, &why) && s.send("pong: " + got, &why)) ++served;
            });
        }
    });

    auto member_round_trip = [&](const char* host) {
        Session out;
        std::string pk, sas, e, reply;
        const auto t0 = std::chrono::steady_clock::now();
        const bool ok_ = out.connect(host, port, member, pk, sas, &e) && out.send("hello", &e) &&
                         (out.set_timeout_ms(3000), out.receive(reply, &e)) && reply == "pong: hello";
        const double ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (!ok_) std::printf("      (%s)\n", e.c_str());
        return ok_ && ms < 2500.0;
    };

    hz_test_socket quiet = silent_connect(port);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    ok(member_round_trip("localhost"),
       "a member dialling by NAME is served at once while a silent connection sits on the port");

    // the same address opens three more silent connections: over its cap of two
    std::vector<hz_test_socket> flood;
    for (int i = 0; i < 3; ++i) flood.push_back(silent_connect(port));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    ok(l.refused() >= 1, "connections over the per-address cap are refused before a byte is read");

    // every silent connection's greeting expires (1 s), and its slot comes back
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    ok(member_round_trip("127.0.0.1"), "once the silent ones time out, the address may connect again");

    hz_test_close(quiet);
    for (auto s : flood) hz_test_close(s);
    done = true;
    acceptor.join();
    for (auto& w : workers) w.join();
    ok(served == 2, "both members were answered");

    Session nobody;
    std::string pk, sas;
    ok(!nobody.connect("no-such-host.invalid", port, member, pk, sas, &err) && !err.empty(),
       "a name that does not resolve is reported, not hung on");
}

/* ── 8d. a stranger who stalls on purpose (2026-12-08, security review A1-A3) ──
 * SO_RCVTIMEO bounds one recv(), not an exchange: a peer that sent one byte
 * just inside each timeout kept a five-second greeting or room proof going for
 * as long as it liked. And the listener's slot was freed at the end of the
 * handshake, which proves nothing, so strangers past it were never counted.
 * Each check below fails on the code before the fix. */
static hz_test_socket dial_raw(std::uint16_t port) {
    hz_test_socket s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    ::connect(s, (sockaddr*)&a, sizeof a);
    return s;
}

static double ms_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

static void test_stalling_stranger() {
    std::printf("a stranger who stalls on purpose\n");
    KeyPair server = generate_keypair(), evil = generate_keypair(), member = generate_keypair();

    // 1. a greeting dripped one byte every 300 ms: 1221 bytes would take six minutes
    {
        Listener l;
        std::string err;
        ok(l.open(0, &err), "a listener for the drip");
        const std::uint16_t port = l.port();
        std::atomic<bool> stop{false};
        std::thread drip([&] {
            hz_test_socket s = dial_raw(port);
            const std::string hello = std::string("HRMG") + char(3) + evil.kem_public;
            for (char c : hello) {
                if (stop) break;
                ::send(s, &c, 1, 0);
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
            }
            hz_test_close(s);
        });
        Accepted in;
        const bool got = l.wait(in, 3000);
        Session s;
        std::string pk, sas, why;
        const auto t0 = std::chrono::steady_clock::now();
        const bool adopted = got && s.adopt(std::move(in), server, pk, sas, &why, 1000);
        const double took = ms_since(t0);
        stop = true;
        drip.join();
        ok(got && !adopted && took < 2500.0,
           "a dripped greeting is cut off at its deadline, not kept alive byte by byte");
    }

    // 2. the slot stays counted after the handshake, until the room is proven
    {
        Listener l;
        std::string err;
        ListenerLimits limits;
        limits.in_flight = 8;
        limits.per_address = 1;
        ok(l.open(0, &err, limits), "a listener with one slot per address");
        const std::uint16_t port = l.port();
        Session out;
        std::string opk, osas, oerr;
        std::thread dialer([&] { out.connect("127.0.0.1", port, member, opk, osas, &oerr); });
        Accepted in;
        const bool got = l.wait(in, 3000);
        Session s;
        std::string pk, sas, why;
        const bool adopted = got && s.adopt(std::move(in), server, pk, sas, &why);
        dialer.join();
        ok(adopted, adopted ? "the handshake completes" : why.c_str());

        const std::uint64_t before = l.refused();
        hz_test_socket second = dial_raw(port);  // same address, while the first is unproven
        Accepted again;
        l.wait(again, 500);
        ok(!again.valid() && l.refused() > before,
           "a handshaken but unproven session still holds its address's slot");
        hz_test_close(second);

        s.release_slot();  // the caller says: proven
        hz_test_socket third = dial_raw(port);
        Accepted later;
        ok(l.wait(later, 1000) && later.valid(), "once released, the address may connect again");
        hz_test_close(third);
    }

    // 3. a room proof dripped, and a room proof that announces a huge frame
    auto evil_session = [&](std::uint16_t port, std::function<void(hz_test_socket,
                                                                      crypto_secretstream_xchacha20poly1305_state&)> then) {
        return std::thread([=] {
            hz_test_socket s = dial_raw(port);
            crypto_secretstream_xchacha20poly1305_state tx, rx;
            std::string epk, ekem, esas;
            detail::handshake_on((std::uintptr_t)s, evil, true, epk, ekem, esas, tx, rx);
            then(s, tx);
            hz_test_close(s);
        });
    };
    for (int variant = 0; variant < 2; ++variant) {
        Listener l;
        std::string err;
        l.open(0, &err);
        const std::uint16_t port = l.port();
        std::atomic<bool> stop{false};
        std::thread t = evil_session(port, [&](hz_test_socket s, crypto_secretstream_xchacha20poly1305_state&) {
            if (variant == 0) {
                // a length of 200 bytes, then one byte every 300 ms
                const unsigned char len[4] = {0, 0, 0, 200};
                ::send(s, (const char*)len, 4, 0);
                for (int i = 0; i < 200 && !stop; ++i) {
                    ::send(s, "x", 1, 0);
                    std::this_thread::sleep_for(std::chrono::milliseconds(300));
                }
            } else {
                // a length of 1 MiB, then nothing: the receiver must not wait for it
                const unsigned char len[4] = {0, 16, 0, 0};
                ::send(s, (const char*)len, 4, 0);
                while (!stop) std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        });
        Accepted in;
        Session s;
        std::string pk, sas, why, got;
        const bool adopted = l.wait(in, 3000) && s.adopt(std::move(in), server, pk, sas, &why);
        s.set_timeout_ms(5000);
        s.set_deadline_ms(1000);
        const auto t0 = std::chrono::steady_clock::now();
        const bool received = adopted && s.receive(got, &why, 256);
        const double took = ms_since(t0);
        stop = true;
        s.close();
        t.join();
        if (variant == 0)
            ok(adopted && !received && took < 2500.0, "a dripped room proof fails at its deadline");
        else
            ok(adopted && !received && took < 500.0,
               "a frame longer than the message allows is refused before any of it is read");
    }

    // 4. what a per-sender limit counts
    ok(sender_group("192.0.2.7") == "192.0.2.7", "an IPv4 address is one sender");
    ok(sender_group("2001:db8:1:2:aaaa:bbbb:cccc:dddd") == "2001:db8:1:2::/64" &&
           sender_group("2001:db8:1:2::1") == sender_group("2001:db8:1:2:ffff::9"),
       "an IPv6 /64 is one sender, whatever its last 64 bits");
}

/* ── 8e. handshake v3: what it must refuse (2026-12-08) ───────────────────
 * The author's ruling: assume RSA and elliptic curves are not very secure any
 * more, and keep them only as padding. Protocol 3 authenticates with X-Wing
 * (ML-KEM-768 + X25519) and refuses protocol 1. Each case here is an attack
 * the handshake exists to stop; none of them may come back as a session. */
static bool read_n(hz_test_socket s, void* p, std::size_t n) {
    std::size_t got = 0;
    while (got < n) {
        const int r = ::recv(s, (char*)p + got, (int)(n - got), 0);
        if (r <= 0) return false;
        got += (std::size_t)r;
    }
    return true;
}

/* A man in the middle on the wire: relays both ways, and may flip ONE byte at
 * `flip_at` of the stream in direction `flip_dir` (0 = listener to dialler). */
struct Relay {
    hz_test_socket front;
    std::uint16_t port = 0;
    std::thread t;
    void start(std::uint16_t back_port, int flip_dir, std::size_t flip_at) {
        front = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
        socklen_t n = sizeof a;
        bind(front, (sockaddr*)&a, sizeof a);
        listen(front, 1);
        getsockname(front, (sockaddr*)&a, &n);
        port = ntohs(a.sin_port);
        t = std::thread([this, back_port, flip_dir, flip_at] {
            hz_test_socket a = accept(front, nullptr, nullptr);
            hz_test_close(front);
            hz_test_socket b = dial_raw(back_port);
            auto pump = [&](hz_test_socket from, hz_test_socket to, int dir) {
                std::size_t at = 0;
                char buf[4096];
                for (;;) {
                    const int r = ::recv(from, buf, sizeof buf, 0);
                    if (r <= 0) break;
                    for (int i = 0; i < r; ++i, ++at)
                        if (dir == flip_dir && at == flip_at) buf[i] ^= 0x01;
                    if (::send(to, buf, r, 0) != r) break;
                }
                hz_test_close(to);  // wakes the other pump
            };
            std::thread up([&] { pump(a, b, 1); });
            pump(b, a, 0);
            up.join();
        });
    }
};

static void test_handshake_v3() {
    std::printf("handshake v3: post-quantum, ECC as padding\n");
    KeyPair server = generate_keypair(), client = generate_keypair(), mallory = generate_keypair();

    auto serve_once = [&](Listener& l, const KeyPair& who, std::string& sas, std::string& why, std::string* kem = nullptr) {
        Accepted in;
        Session s;
        std::string pk;
        const bool r = l.wait(in, 3000) && s.adopt(std::move(in), who, pk, sas, &why, 3000);
        if (r && kem) *kem = s.peer_kem_key();
        return r;
    };

    // 1. protocol 1 is refused, and an old client is told in a form it understands
    {
        Listener l;
        std::string err, why, sas;
        l.open(0, &err);
        std::thread srv([&] { serve_once(l, server, sas, why); });
        hz_test_socket s = dial_raw(l.port());
        const std::string hello = std::string("HRMG") + char(1) + client.public_key;
        ::send(s, hello.data(), (int)hello.size(), 0);
        unsigned char back[37] = {0};
        const bool got = read_n(s, back, sizeof back);
        hz_test_close(s);
        srv.join();
        ok(got && std::memcmp(back, "HRMG", 4) == 0 && back[4] == 3,
           "a protocol-1 peer reads a whole greeting naming protocol 3 (and says: a different protocol)");
        ok(why.find("older Hormiga") != std::string::npos, "and this side says the other runs an older Hormiga");
    }

    // 2. two honest runs between the same two devices: same keys, different codes
    {
        std::string a1, a2;
        for (std::string* sas : {&a1, &a2}) {
            Listener l;
            std::string err, why, ssas;
            l.open(0, &err);
            std::thread srv([&] { serve_once(l, server, ssas, why); });
            Session out;
            std::string pk;
            out.connect("127.0.0.1", l.port(), client, pk, *sas, &err);
            srv.join();
            if (*sas != ssas) sas->clear();
        }
        ok(!a1.empty() && !a2.empty() && a1 != a2,
           "the code is fresh each time (nonces), so it cannot be ground offline");
    }

    // 3. a relay that is a full man in the middle: two handshakes, its own keys
    {
        Listener real, fake;
        std::string err;
        real.open(0, &err);
        fake.open(0, &err);
        std::string s_sas, s_why, m_sas_in, m_why, m_sas_out, c_sas, c_err, s_kem;
        std::thread srv([&] { serve_once(real, server, s_sas, s_why, &s_kem); });
        std::thread mitm([&] {
            serve_once(fake, mallory, m_sas_in, m_why);  // to the client, mallory poses as the server
            Session onward;
            std::string pk;
            onward.connect("127.0.0.1", real.port(), mallory, pk, m_sas_out, &m_why);
        });
        Session out;
        std::string pk;
        const bool c_ok = out.connect("127.0.0.1", fake.port(), client, pk, c_sas, &c_err);
        const std::string c_kem = out.peer_kem_key();
        mitm.join();
        srv.join();
        ok(c_ok && !s_sas.empty(), "a machine in the middle can run both halves");
        ok(c_sas != s_sas, "but the two humans see DIFFERENT codes (one blind guess in 31^6 to match)");
        ok(c_kem != server.kem_public && s_kem != client.kem_public,
           "and each side proved the middle's post-quantum key, not its peer's: a pin catches it with no humans");
    }

    // 4. one byte flipped on the wire, anywhere in either direction, fails the handshake
    const std::size_t kem_ct = 1120, id = 1216 + 32 + 16;
    struct Case { int dir; std::size_t at; const char* what; };
    const Case cases[] = {
        {0, 5 + 7, "a flipped bit in the listener's encapsulation (M2)"},
        {0, 5 + kem_ct + 40, "a flipped bit in the listener's sealed identity (M2)"},
        {1, 5 + 1216 + 3, "a flipped bit in the dialler's encapsulation (M3)"},
        {1, 5 + 1216 + kem_ct + id - 2, "a flipped bit in the dialler's identity and commitment (M3)"},
        {0, 5 + kem_ct + id + kem_ct + 4, "a flipped bit in the listener's proof (M4)"},
        {1, 5 + 1216 + kem_ct + id + 32 + 3, "a flipped bit in the dialler's proof (M5)"},
    };
    for (const Case& c : cases) {
        Listener real;
        std::string err, s_why, s_sas, c_sas, c_err;
        real.open(0, &err);
        Relay relay;
        relay.start(real.port(), c.dir, c.at);
        bool s_ok = false;
        std::thread srv([&] { s_ok = serve_once(real, server, s_sas, s_why); });
        Session out;
        std::string pk;
        const bool c_ok = out.connect("127.0.0.1", relay.port, client, pk, c_sas, &c_err);
        out.close();
        srv.join();
        relay.t.join();
        ok(!(c_ok && s_ok), c.what);
    }

    // 5. a device that NAMES someone else's post-quantum key cannot finish
    {
        KeyPair liar = mallory;
        liar.kem_public = client.kem_public;  // claims the client's key; holds only its own seed
        Listener l;
        std::string err, why, sas;
        l.open(0, &err);
        bool s_ok = true;
        std::thread srv([&] { s_ok = serve_once(l, server, sas, why); });
        Session out;
        std::string pk, csas, cerr;
        const bool c_ok = out.connect("127.0.0.1", l.port(), liar, pk, csas, &cerr);
        out.close();
        srv.join();
        ok(!c_ok && !s_ok, "claiming another's X-Wing key fails: the challenge to it cannot be opened");
    }

    // 6. a device with no post-quantum key does not start
    {
        KeyPair old{client.public_key, client.secret_key, {}, {}};
        Session out;
        std::string pk, sas, err;
        ok(!out.connect("127.0.0.1", 1, old, pk, sas, &err) && err.find("post-quantum") != std::string::npos,
           "a keypair without X-Wing is refused before dialling");
    }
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
    test_listener_survives_silence();
    test_stalling_stranger();
    test_handshake_v3();
    test_live_beacons();
    std::printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
