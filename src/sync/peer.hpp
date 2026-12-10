/* peer.hpp — finding another Hormiga on the LAN, proving it is the one you
 * meant, and moving an opaque blob to it privately.
 *
 * okf/concepts/platform/collaboration.md §3-4. Void Palabra's second pillar is
 * "Speaking — device-to-device communication, LAN first" and it is not built
 * (`reconciliation` and `peer-and-tier` are still `status:planned` on their
 * side). The author needs multi-device now, so this layer is ours for the
 * meantime, and it is written to be THROWN AWAY:
 *
 *     Nothing here knows what a rune is.
 *
 * That ignorance is the design. It finds an address, proves an identity, and
 * moves bytes; the moment Palabra's Phase 4 lands, this file is deleted and the
 * two call sites move, exactly the way `src/platform/miga.*` is written to be
 * displaced by their container.
 *
 * ── WHAT IS HAND-ROLLED AND WHAT IS NOT ────────────────────────────────────
 *
 * The DISCOVERY BEACON is hand-rolled, on purpose. The job is "find another
 * Hormiga on this subnet"; both ends are ours, there is no Bonjour browser to
 * interoperate with, and vendoring an mDNS implementation would buy a protocol
 * we do not need. Ground rule 5 is "vendor, don't depend", and the cheapest way
 * to obey it is to not need the dependency. If interop ever matters,
 * `mjansson/mdns` is a single-header public-domain implementation and this is a
 * small swap.
 *
 * The CRYPTO is not hand-rolled and never will be. Ground rule 6: libsodium
 * only. X25519 key agreement (`crypto_kx`), XChaCha20-Poly1305 `secretstream`
 * for the channel -- the same primitive `platform/backup.cpp` uses, chosen there
 * because it detects TRUNCATION, which is exactly what a network transfer wants
 * for exactly the same reason a file does. A beacon is a datagram format. That
 * is the whole distinction.
 */
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hormiga::sync {

/* The fixed multicast group and port the beacon uses. Administratively-scoped
 * IPv4 multicast (239.0.0.0/8) -- routers do not forward it off the local
 * network, which is the containment we want: a beacon that escaped the subnet
 * would be advertising the existence of an organization's database to strangers. */
inline constexpr const char* kBeaconGroup = "239.77.73.71";  // "MIGA"
inline constexpr std::uint16_t kBeaconPort = 47731;
inline constexpr std::uint16_t kStreamPortDefault = 47732;

/* What a beacon advertises. Deliberately the minimum, and deliberately NOT the
 * organization's name: a datagram on the local network is readable by everyone
 * on it, so this carries only what a peer needs in order to decide whether to
 * start a handshake.
 *
 * `version` is Palabra's cut name (`v:…`). It is the load-bearing field: two
 * devices that are already in sync see equal versions and do nothing at all,
 * which is the common case and costs no connection. */
struct PeerInfo {
    std::string peer_id;      // stable, per device+database (a mint prefix)
    std::string display;      // what a human calls this device
    std::string version;      // Palabra cut name of the sender's state
    std::string fingerprint;  // short hash of the public key, for recognition
    std::uint16_t port = kStreamPortDefault;
    std::string address;      // filled in by the receiver, never by the sender
    std::int64_t last_seen = 0;
    /* How many of its datagrams this device has received (2026-09-25). A peer
     * announces every 3 seconds, so how fast this grows is how much of what it
     * sends arrives: the Migos screen's connection strength. */
    std::uint32_t heard = 0;
    /* OPAQUE TO THIS LAYER (2026-09-16). The application's own announcement --
     * a share offer, or presence sealed to a room key -- as printable text
     * (base64). This file carries it and never reads it, which is what keeps
     * it replaceable (collaboration.md §3). Kept small: a beacon is one
     * datagram, and the whole thing must stay under `kMaxBeacon`. */
    std::string extra;
};

/* A beacon larger than this is refused on both ends. One Ethernet frame is
 * ~1500 bytes; this allows a sealed presence body without fragmenting on any
 * ordinary network. */
inline constexpr std::size_t kMaxBeacon = 1400;

/* --- the beacon --------------------------------------------------------- */

std::string encode_beacon(const PeerInfo& self);
/* Returns false on anything that is not a well-formed beacon from our own
 * protocol version. A malformed datagram on an open UDP port is the expected
 * case, not an exceptional one -- anything on the network may send here. */
bool decode_beacon(const std::string& datagram, PeerInfo& out);

class Beacon {
public:
    Beacon();
    ~Beacon();
    Beacon(const Beacon&) = delete;
    Beacon& operator=(const Beacon&) = delete;

    /* Begin announcing `self` and listening for others. Idempotent. An EMPTY
     * `peer_id` listens without announcing -- "Discover databases" looks around
     * without telling the network it is there.
     *
     * ON EVERY LAN INTERFACE (2026-10-14). The group is joined, and each
     * announcement sent, on the default interface AND on each of Void Maiz's
     * `lan_interfaces()`, re-read every few seconds, with each interface's
     * subnet broadcast and 255.255.255.255 beside the multicast. The default
     * interface alone was wrong whenever there are two: a hotspot (a laptop's
     * default route is the venue's Wi-Fi, a phone's is mobile data), a VPN, a
     * WSL adapter. Broadcast is there because many access points drop multicast
     * they have no subscriber list for but must pass broadcast (ARP needs it).
     * Every copy stays on the local link: TTL 1, and broadcast is not routed.
     *
     * So one announcement goes, every 3 s, by every path there is:
     *   1. the group, out of the default interface (what 0.1 to 0.2 did);
     *   2. the group, out of each LAN interface;
     *   3. each LAN interface's subnet broadcast, and 255.255.255.255;
     *   4. on a /24 or smaller, by unicast to this device's gateway and the
     *      subnet's .1: where a hotspot's owner sits;
     *   5. by unicast to whatever `tell_directly` was given: members already
     *      heard, and addresses a person typed.
     * A receiver counts it once (`PeerInfo::heard`). */
    bool start(const PeerInfo& self, std::string* error = nullptr);
    void stop();
    bool running() const { return running_; }

    /* Update what we advertise -- called when the database changes, so peers
     * see a new version name without waiting for a restart. */
    void announce(const PeerInfo& self);

    /* Also send every announcement straight to these addresses (dotted IPv4,
     * at most 16), on top of the multicast and the broadcasts (2026-10-14).
     * The application passes the members it has already heard and proven: a
     * phone without Android's multicast lock, or a Wi-Fi that drops multicast
     * in one direction, hears nothing from the group, but it hears unicast. So
     * one side hearing the other is enough for both. Replaces the last list. */
    void tell_directly(const std::vector<std::string>& addresses);

    /* Peers heard from within `stale_seconds`. Sorted by display name so a UI
     * does not reorder under the user. */
    std::vector<PeerInfo> peers(int stale_seconds = 30) const;

private:
    struct Impl;
    Impl* p_ = nullptr;
    bool running_ = false;
};

/* --- identity and the short authentication string ------------------------ */

struct KeyPair {
    std::string public_key;  // 32 raw bytes, X25519: an identifier, and padding under the X-Wing key
    std::string secret_key;  // 32 raw bytes -- NEVER transmitted, never logged
    /* 2026-12-08: the key that authenticates. X-Wing (ML-KEM-768 + X25519),
     * drawn independently of the X25519 pair above. The secret is the 32-byte
     * seed; the public half is 1216 bytes and follows from it. */
    std::string kem_public;  // 1216 raw bytes
    std::string kem_secret;  // 32 raw bytes -- NEVER transmitted, never logged
};

KeyPair generate_keypair();  // both pairs
std::string new_kem_secret();                               // a fresh 32-byte seed
std::string kem_public_of(const std::string& kem_secret);  // "" if the seed is malformed
std::string fingerprint_of(const std::string& public_key);  // 16 hex, the X25519 key's (a name, not a proof)
/* 32 hex characters naming an X-Wing public key: what a registry row or a
 * station line PINS. Since the ruling that elliptic curves may fall, the
 * X25519 fingerprint above can be claimed by anyone who can break X25519; a
 * peer is who it is by the X-Wing key it proved in the handshake. */
std::string kem_fingerprint_of(const std::string& kem_public);

/* The SAS (short authentication string): six characters both ends compute
 * from the handshake, compared by two humans in the same room at a join.
 *
 * Not a pairing code: a code one device shows and the other types travels over
 * the channel being attacked. The SAS is compared OFF the channel. Since
 * protocol 3 it is a hash of the whole transcript and of two nonces, the
 * dialler's committed before the listener's is seen and revealed after
 * (MANA-IV, as Bluetooth's numeric comparison does), so a machine in the
 * middle gets one blind guess in 31^6 at making the two screens agree, rather
 * than a search over keys. It comes from Session::connect/adopt; there is no
 * function of two public keys any more. Alphabet excludes 0/O/1/I/L because
 * these characters get read aloud. */

/* --- reaching and being reached (2026-12-05) ------------------------------ */

/* ── A PORT ON THE INTERNET IS TALKED TO BY STRANGERS ───────────────────────
 *
 * Until a station existed, every listener here faced one Wi-Fi: it bound, took
 * ONE connection, closed, and bound again, and it ran the handshake with no
 * deadline. On a public address an internet scanner opens the port and says
 * nothing, and that one silence held the listener -- so no member could connect
 * until a restart (station review B1, B2). Now:
 *
 *   - one socket, bound once, with a real backlog, dual-stack where the system
 *     has IPv6;
 *   - `wait` only ACCEPTS. The handshake runs wherever the caller puts it (its
 *     own thread), under `kHandshakeDeadlineMs`, so a silent peer costs one
 *     slot for five seconds and nothing else;
 *   - slots are capped in total and per address, and a connection over either
 *     cap is closed at once, before a byte is read.
 *
 * A slot is held from accept until the caller says the peer has proven it
 * belongs (`Session::release_slot`, after the room proof) or the session
 * closes. The handshake alone proves nothing: anyone can complete it, so
 * freeing the slot there left every stranger past it uncounted (security
 * review A1, 2026-12-08). Members are then capped by the caller's own count. */
inline constexpr int kHandshakeDeadlineMs = 5000;
inline constexpr int kConnectDeadlineMs = 5000;

class Session;

/* An accepted connection that has not been through the handshake yet. Move
 * only; closes its socket and frees its slot if nobody adopts it. */
class Accepted {
public:
    Accepted() = default;
    ~Accepted();
    Accepted(Accepted&& o) noexcept;
    Accepted& operator=(Accepted&& o) noexcept;
    Accepted(const Accepted&) = delete;
    Accepted& operator=(const Accepted&) = delete;
    bool valid() const;
    std::string address;  // the peer's, as text (an IPv4-mapped IPv6 is shown as IPv4)

private:
    friend class Listener;
    friend class Session;
    std::uintptr_t sock_ = ~std::uintptr_t(0);
    std::shared_ptr<void> slot_;
};

/* What a per-sender limit counts: an IPv4 address as it is, an IPv6 address
 * by its /64 ("2001:db8:1:2::/64"), since one machine is given a whole /64. */
std::string sender_group(const std::string& address);

/* At namespace scope, not nested: GCC refuses `= {}` as a default argument
 * for a nested struct with member initialisers inside its own class. */
struct ListenerLimits {
    int in_flight = 32;    // handshakes at once, from anyone
    int per_address = 4;   // handshakes at once, from one address
};

class Listener {
public:
    using Limits = ListenerLimits;
    Listener();
    ~Listener();
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;

    /* Bind `port` on every address (IPv6 and IPv4 where the system allows both,
     * else IPv4) and listen. Port 0 picks a free one; `port()` says which. */
    bool open(std::uint16_t port, std::string* error = nullptr, Limits limits = {});
    void close();
    bool is_open() const;
    std::uint16_t port() const;

    /* Wait up to `timeout_ms` for a connection within the limits. False on a
     * timeout (`error` empty) or a failure (`error` says what). Connections over
     * a limit are closed here and counted in `refused()`, never returned. */
    bool wait(Accepted& out, int timeout_ms, std::string* error = nullptr);
    std::uint64_t refused() const;

private:
    struct Impl;
    std::shared_ptr<Impl> p_;
};

/* --- the sealed stream --------------------------------------------------- */

/* One side of a connection. `Session` owns a socket and two secretstream
 * states; it moves length-prefixed sealed messages and nothing else. */
class Session {
public:
    Session();
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    /* Dial a peer and complete the handshake. On success `sas` holds the six
     * characters for the humans to compare -- the caller MUST NOT send anything
     * sensitive before that comparison happens.
     *
     * `host` is an IPv4 or IPv6 literal or a NAME (2026-12-05: a station has a
     * domain). Each address the name resolves to is tried in turn; each gets
     * `kConnectDeadlineMs` to answer and `kHandshakeDeadlineMs` to finish the
     * greeting. The session comes back with no timeout set, as before. */
    bool connect(const std::string& host, std::uint16_t port, const KeyPair& self,
                 std::string& peer_public_key, std::string& sas, std::string* error = nullptr);

    /* Accept one inbound connection on `port` and complete the handshake.
     * Blocks up to `timeout_ms` for a connection, then up to
     * `kHandshakeDeadlineMs` for the greeting. For the join's short-lived port;
     * a member listener uses `Listener` and `adopt`. */
    bool accept_one(std::uint16_t port, const KeyPair& self, std::string& peer_public_key,
                    std::string& sas, int timeout_ms, std::string* error = nullptr);

    /* Run the server side of the handshake on a connection `Listener::wait`
     * accepted, within `deadline_ms` in all (not per read). On failure the
     * connection's slot is freed; on success the session keeps it until
     * `release_slot()` or `close()`, because the handshake proves nothing. */
    bool adopt(Accepted&& in, const KeyPair& self, std::string& peer_public_key, std::string& sas,
               std::string* error = nullptr, int deadline_ms = kHandshakeDeadlineMs);

    /* The X-Wing public key the peer proved it holds in the handshake (1216
     * bytes; empty when closed). `peer_public_key` from connect/adopt is the
     * X25519 key it NAMED; this is the one it could not have faked without
     * breaking ML-KEM as well. Pin `kem_fingerprint_of(peer_kem_key())`. */
    const std::string& peer_kem_key() const;

    /* 32 bytes that only the two ends of THIS session know, fresh each time
     * (the handshake's exporter). A proof made inside the session (the room
     * proof) is bound to it, so a recorded proof is worth nothing on another
     * connection; the six-character SAS is too short to bind to. */
    const std::string& channel_binding() const;

    /* Ask the operating system to probe an idle link (TCP keepalive: first probe
     * after ~25 s of silence). A member link to a station crosses home and
     * mobile NAT, which forgets a quiet connection in 30 s to 5 min; the probes
     * keep its mapping alive and find a dead peer without our protocol saying
     * anything (station review B4). */
    void keep_alive();

    /* Called after each sealed chunk with the bytes moved so far and the whole
     * message's size (0 while receiving: the stream does not say how long a
     * message is until it ends). A large picture is many chunks, so this is
     * what a loading bar reads (2026-09-25). */
    using Progress = std::function<void(std::size_t done, std::size_t total)>;
    bool send(const std::string& payload, std::string* error = nullptr, const Progress* progress = nullptr);
    /* `max_bytes` (0 = no limit) refuses a message larger than the caller
     * expects -- a peer decides how much it sends, so a receiver that holds a
     * whole message in memory needs its own ceiling (2026-09-16). */
    bool receive(std::string& payload, std::string* error = nullptr, std::size_t max_bytes = 0,
                 const Progress* progress = nullptr);

    /* Receive and send give up after `ms` of silence; 0 = wait forever (the
     * default). A join waits on a person to click Allow, and a thread that can
     * never time out is a thread that can never be cancelled. */
    void set_timeout_ms(int ms);
    /* One deadline for every `receive` from now: after `ms`, a receive fails
     * however slowly bytes keep arriving. 0 clears it. For a step a stranger
     * may stall on purpose, such as the room proof (2026-12-08). */
    void set_deadline_ms(int ms);
    /* A session that `adopt` made still holds its listener slot, so strangers
     * who finished the handshake (which proves nothing) are still counted.
     * Release it once the peer has proven it belongs. */
    void release_slot();
    void close();
    bool open() const;

private:
    struct Impl;
    Impl* p_ = nullptr;
};

/* Seal / open a payload with an explicit key, for the paths that are not a live
 * socket -- writing a sync bundle to a USB stick or an S3 rendezvous object.
 * Same primitive as the stream, so there is one format and one set of failure
 * modes. Returns false on a wrong key, a tampered byte, or a TRUNCATED input,
 * which is the failure the single-shot seal cannot see. */
bool seal_blob(const std::string& plain, const std::string& key32, std::string& out);
bool open_blob(const std::string& sealed, const std::string& key32, std::string& out,
               std::string* error = nullptr);

}  // namespace hormiga::sync
