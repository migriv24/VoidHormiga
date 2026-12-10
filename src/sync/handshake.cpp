/* sync/handshake.cpp — the device keys and handshake v3 (post-quantum, with
 * X25519 as padding), split out of peer.cpp on 2026-12-08. peer.cpp keeps the
 * beacon, the stream and the listener; this file keeps the keys, the bounded
 * reads the handshake needs, the sealed blobs, and the handshake. */
#include "sync/peer_internal.hpp"
#include "sync/peer_detail.hpp"

#include <cstring>

namespace hormiga::sync {
namespace internal {

bool sodium_ready() {
    static const bool ok = (sodium_init() >= 0);
    return ok;
}

bool net_ready() {
#ifdef _WIN32
    static const bool ok = [] {
        WSADATA w;
        return WSAStartup(MAKEWORD(2, 2), &w) == 0;
    }();
    return ok;
#else
    return true;
#endif
}

std::string hex(const unsigned char* p, std::size_t n) {
    static const char* d = "0123456789abcdef";
    std::string out;
    out.reserve(n * 2);
    for (std::size_t i = 0; i < n; i++) {
        out.push_back(d[p[i] >> 4]);
        out.push_back(d[p[i] & 15]);
    }
    return out;
}

bool send_all(socket_t s, const char* p, std::size_t n) {
    while (n) {
        int w = ::send(s, p, (int)n, 0);
        if (w <= 0) return false;
        p += w;
        n -= (std::size_t)w;
    }
    return true;
}

void recv_timeout(socket_t s, long long ms) {
#ifdef _WIN32
    DWORD tv = (DWORD)(ms < 1 ? 1 : ms);
#else
    if (ms < 1) ms = 1;
    timeval tv{};  // by field: tv_usec is an int on macOS, a long on Linux
    tv.tv_sec = (decltype(tv.tv_sec))(ms / 1000);
    tv.tv_usec = (decltype(tv.tv_usec))((ms % 1000) * 1000);
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
}

/* ── A QUIET SOCKET IS NOT A BROKEN ONE (2026-09-19) ─────────────────────────
 *
 * `recv` returning -1 because the receive timeout elapsed and `recv` returning
 * -1 because the peer went away were the same answer here, and every caller
 * read it as "the connection dropped". That was harmless while a receive only
 * ever followed a send -- a request/response exchange is never idle -- and it
 * stopped being harmless the moment a link carried Void Palabra's frames, which
 * arrive when the other side has something to say and not before: the first
 * 700ms of silence tore the link down, and the peer reported that we never said
 * hello. `timed_out` is set when NOTHING had been read and the wait expired;
 * mid-frame silence is still a drop, because a frame that stops halfway is. */


/* ── ONE DEADLINE, NOT ONE PER BYTE (2026-12-08) ────────────────────────────
 * SO_RCVTIMEO bounds each recv() call, not the exchange. A stranger who sends
 * one byte every 4.9 s kept a five-second handshake or room proof going for
 * as long as they liked, holding its thread (security review A1). When a
 * `deadline` is given, each recv() is told only the time that is left, and
 * the read fails once it has passed, however the bytes trickle in. */

bool recv_all(socket_t s, char* p, std::size_t n, bool* timed_out, Clock::time_point deadline) {
    const bool bounded = deadline.time_since_epoch().count() != 0;
    bool first = true;
    while (n) {
        if (bounded) {
            const long long left =
                std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
            if (left <= 0) {
                if (timed_out) *timed_out = first;
                return false;
            }
            recv_timeout(s, left);
        }
        int r = ::recv(s, p, (int)n, 0);
        if (r <= 0) {
            if (timed_out && first && r < 0) {
#ifdef _WIN32
                *timed_out = WSAGetLastError() == WSAETIMEDOUT;
#else
                *timed_out = errno == EAGAIN || errno == EWOULDBLOCK;
#endif
            }
            return false;
        }
        first = false;
        p += r;
        n -= (std::size_t)r;
    }
    return true;
}

}  // namespace internal

using namespace internal;

/* --- sealed blobs (the room's presence, a radio frame) ------------------- */

bool seal_blob(const std::string& plain, const std::string& key32, std::string& out) {
    if (!sodium_ready() || key32.size() != crypto_secretstream_xchacha20poly1305_KEYBYTES)
        return false;
    crypto_secretstream_xchacha20poly1305_state st;
    unsigned char hdr[crypto_secretstream_xchacha20poly1305_HEADERBYTES];
    crypto_secretstream_xchacha20poly1305_init_push(&st, hdr,
                                                    (const unsigned char*)key32.data());
    out.assign((char*)hdr, sizeof hdr);

    std::size_t off = 0;
    std::vector<unsigned char> ct(kChunk + crypto_secretstream_xchacha20poly1305_ABYTES);
    do {
        const std::size_t n = std::min(kChunk, plain.size() - off);
        const bool last = (off + n >= plain.size());
        unsigned long long clen = 0;
        crypto_secretstream_xchacha20poly1305_push(
            &st, ct.data(), &clen, (const unsigned char*)plain.data() + off, n, nullptr, 0,
            last ? crypto_secretstream_xchacha20poly1305_TAG_FINAL : 0);
        /* Each chunk keeps its own 4-byte length, so `open_blob` can tell a
         * truncated stream from a complete one -- the whole reason this is a
         * secretstream and not a single-shot seal. */
        const std::size_t c = (std::size_t)clen;
        unsigned char len[4] = {(unsigned char)(c >> 24), (unsigned char)(c >> 16),
                                (unsigned char)(c >> 8), (unsigned char)c};
        out.append((const char*)len, 4);
        out.append((const char*)ct.data(), c);
        off += n;
    } while (off < plain.size());
    return true;
}

bool open_blob(const std::string& sealed, const std::string& key32, std::string& out,
               std::string* error) {
    auto fail = [&](const char* why) {
        if (error) *error = why;
        return false;
    };
    if (!sodium_ready() || key32.size() != crypto_secretstream_xchacha20poly1305_KEYBYTES)
        return fail("bad key");
    const std::size_t H = crypto_secretstream_xchacha20poly1305_HEADERBYTES;
    if (sealed.size() < H) return fail("truncated: no header");

    crypto_secretstream_xchacha20poly1305_state st;
    if (crypto_secretstream_xchacha20poly1305_init_pull(
            &st, (const unsigned char*)sealed.data(), (const unsigned char*)key32.data()) != 0)
        return fail("bad header");

    out.clear();
    std::size_t off = H;
    bool saw_final = false;
    std::vector<unsigned char> pt(kChunk + crypto_secretstream_xchacha20poly1305_ABYTES);
    while (off < sealed.size()) {
        if (off + 4 > sealed.size()) return fail("truncated: partial length");
        const unsigned char* L = (const unsigned char*)sealed.data() + off;
        const std::size_t c = ((std::size_t)L[0] << 24) | ((std::size_t)L[1] << 16) |
                              ((std::size_t)L[2] << 8) | L[3];
        off += 4;
        if (c > pt.size() || off + c > sealed.size()) return fail("truncated: partial chunk");
        unsigned long long mlen = 0;
        unsigned char tag = 0;
        if (crypto_secretstream_xchacha20poly1305_pull(
                &st, pt.data(), &mlen, &tag, (const unsigned char*)sealed.data() + off, c,
                nullptr, 0) != 0)
            return fail("wrong key or tampered ciphertext");
        out.append((const char*)pt.data(), (std::size_t)mlen);
        off += c;
        if (tag == crypto_secretstream_xchacha20poly1305_TAG_FINAL) {
            saw_final = true;
            break;
        }
    }
    /* THE POINT OF ALL THIS. A stream that decrypts cleanly but never reached
     * its FINAL tag was cut short, and returning its prefix as though it were
     * the message is precisely the quiet failure this design exists to refuse. */
    if (!saw_final) return fail("truncated: stream never terminated");
    return true;
}

/* --- identity ------------------------------------------------------------ */

KeyPair generate_keypair() {
    KeyPair kp;
    if (!sodium_ready()) return kp;
    unsigned char pk[crypto_kx_PUBLICKEYBYTES], sk[crypto_kx_SECRETKEYBYTES];
    crypto_kx_keypair(pk, sk);
    kp.public_key.assign((char*)pk, sizeof pk);
    kp.secret_key.assign((char*)sk, sizeof sk);
    sodium_memzero(sk, sizeof sk);
    /* The X-Wing key is drawn on its own, never derived from the X25519 one:
     * a key whose seed follows from an elliptic-curve secret falls with it,
     * and the ruling is that elliptic curves may fall. */
    unsigned char seed[crypto_kem_SEEDBYTES];
    randombytes_buf(seed, sizeof seed);
    kp.kem_secret.assign((char*)seed, sizeof seed);
    sodium_memzero(seed, sizeof seed);
    kp.kem_public = kem_public_of(kp.kem_secret);
    return kp;
}

std::string kem_public_of(const std::string& kem_secret) {
    if (!sodium_ready() || kem_secret.size() != crypto_kem_SEEDBYTES) return {};
    unsigned char pk[crypto_kem_PUBLICKEYBYTES], sk[crypto_kem_SECRETKEYBYTES];
    if (crypto_kem_seed_keypair(pk, sk, (const unsigned char*)kem_secret.data()) != 0) return {};
    sodium_memzero(sk, sizeof sk);
    return std::string((char*)pk, sizeof pk);
}

std::string new_kem_secret() {
    if (!sodium_ready()) return {};
    std::string s(crypto_kem_SEEDBYTES, '\0');
    randombytes_buf(&s[0], s.size());
    return s;
}

std::string fingerprint_of(const std::string& public_key) {
    if (!sodium_ready() || public_key.size() != crypto_kx_PUBLICKEYBYTES) return {};
    unsigned char h[8];
    crypto_generichash(h, sizeof h, (const unsigned char*)public_key.data(),
                       public_key.size(), nullptr, 0);
    return hex(h, sizeof h);
}

std::string kem_fingerprint_of(const std::string& kem_public) {
    if (!sodium_ready() || kem_public.size() != crypto_kem_PUBLICKEYBYTES) return {};
    unsigned char h[16];
    static const char kLabel[] = "hormiga-kem-pin";
    crypto_generichash_state st;
    crypto_generichash_init(&st, nullptr, 0, sizeof h);
    crypto_generichash_update(&st, (const unsigned char*)kLabel, sizeof kLabel - 1);
    crypto_generichash_update(&st, (const unsigned char*)kem_public.data(), kem_public.size());
    crypto_generichash_final(&st, h, sizeof h);
    return hex(h, sizeof h);
}

namespace {

/* ── HANDSHAKE v3: POST-QUANTUM, WITH X25519 AS PADDING (2026-12-08) ────────
 *
 * The author's ruling of 2026-12-08: RSA and elliptic-curve cryptography are
 * to be assumed not very secure any more; they may stay as an extra layer,
 * but every secret and every authentication must hold without them. Protocol
 * 1 was crypto_kx between the two devices' long-term X25519 keys: no forward
 * secrecy, nothing post-quantum, and a short code a man in the middle could
 * grind. It is refused now; every peer must speak this.
 *
 * KEMTLS-style mutual authentication (Schwabe, Stebila, Wiggers 2020): a
 * party proves who it is by decapsulating, not by signing, because libsodium
 * 1.0.22 has the X-Wing KEM (ML-KEM-768 + X25519) and no post-quantum
 * signature. I dials, R listens.
 *
 *   M1 I->R  "HRMG" 3 | E_pk                       I's EPHEMERAL X-Wing key
 *   M2 R->I  "HRMG" 3 | ct_e | box1(R_kem, R_x)    ss_e = Encaps(E_pk)
 *   M3 I->R  ct_r | box2(I_kem, I_x, C_I)          ss_r = Encaps(R_kem)
 *   M4 R->I  ct_i | box3(N_R)                      ss_i = Encaps(I_kem)
 *   M5 I->R  box4(N_I)
 *
 * - Every key comes from a chaining key fed by HKDF-SHA256-Extract with
 *   ss_e, then ss_r and the X25519 padding (DH of the long-term X25519
 *   keys), then ss_i; each is expanded with a label and the BLAKE2b-512
 *   transcript of everything sent so far. Breaking X25519 removes only the
 *   padding: the keys still rest on ML-KEM-768.
 * - Forward secrecy: ss_e is from a key I deletes; stealing both long-term
 *   keys later opens nothing recorded.
 * - R is authenticated by box3 (its key needs ss_r: only R_kem's holder has
 *   it), I by box4 (needs ss_i). Who R and I ARE is the caller's question:
 *   a station's pin, a member's row; this returns the keys they proved.
 * - Identities travel sealed (box1, box2): a passive recorder sees neither.
 * - The short code shown at a join: SAS = H(transcript, N_I, N_R), with N_I
 *   committed in M3 (C_I) before N_R is seen and revealed in M5 after. A man
 *   in the middle commits blind in one direction and reveals blind in the
 *   other, so matching the two codes is one guess in 2^30 (the MANA-IV and
 *   Bluetooth numeric-comparison construction), not a search.
 * - Each box is XChaCha20-Poly1305 under a key used once (so a zero nonce),
 *   with the transcript so far as associated data.
 *
 * Not yet reviewed by anybody outside this project (Q152); written to
 * published patterns, from libsodium calls only. */
constexpr std::size_t kKemPk = crypto_kem_PUBLICKEYBYTES;     // 1216
constexpr std::size_t kKemCt = crypto_kem_CIPHERTEXTBYTES;    // 1120
constexpr std::size_t kKemSs = crypto_kem_SHAREDSECRETBYTES;  // 32
constexpr std::size_t kTag = crypto_aead_xchacha20poly1305_ietf_ABYTES;
constexpr std::size_t kId = kKemPk + crypto_kx_PUBLICKEYBYTES;  // a sealed identity: X-Wing + X25519
constexpr std::size_t kNonce = 32;

struct Transcript {
    crypto_generichash_state st;
    Transcript() {
        static const char kLabel[] = "hormiga handshake v3";
        crypto_generichash_init(&st, nullptr, 0, 64);
        absorb("start", (const unsigned char*)kLabel, sizeof kLabel - 1);
    }
    void absorb(const char* label, const unsigned char* p, std::size_t n) {
        const unsigned char len[4] = {(unsigned char)(n >> 24), (unsigned char)(n >> 16), (unsigned char)(n >> 8),
                                      (unsigned char)n};
        crypto_generichash_update(&st, (const unsigned char*)label, std::strlen(label) + 1);
        crypto_generichash_update(&st, len, 4);
        if (n) crypto_generichash_update(&st, p, n);
    }
    void absorb(const char* label, const std::string& s) { absorb(label, (const unsigned char*)s.data(), s.size()); }
    std::string now() const {  // the hash of everything so far, without ending it
        crypto_generichash_state copy = st;
        unsigned char h[64];
        crypto_generichash_final(&copy, h, sizeof h);
        return std::string((const char*)h, sizeof h);
    }
};

struct Chain {
    unsigned char ck[crypto_kdf_hkdf_sha256_KEYBYTES];
    Chain() { crypto_generichash(ck, sizeof ck, (const unsigned char*)"hormiga-hs3-chain", 17, nullptr, 0); }
    ~Chain() { sodium_memzero(ck, sizeof ck); }
    void mix(const unsigned char* ikm, std::size_t n) {
        unsigned char prk[crypto_kdf_hkdf_sha256_KEYBYTES];
        crypto_kdf_hkdf_sha256_extract(prk, ck, sizeof ck, ikm, n);
        std::memcpy(ck, prk, sizeof ck);
        sodium_memzero(prk, sizeof prk);
    }
    void key(unsigned char out[32], const char* label, const std::string& transcript) const {
        std::string info = std::string(label) + '\0' + transcript;
        crypto_kdf_hkdf_sha256_expand(out, 32, info.data(), info.size(), ck);
    }
};

const unsigned char kZeroNonce[crypto_aead_xchacha20poly1305_ietf_NPUBBYTES] = {0};

std::string box(const unsigned char key[32], const std::string& plain, const std::string& ad) {
    std::string out(plain.size() + kTag, '\0');
    unsigned long long n = 0;
    crypto_aead_xchacha20poly1305_ietf_encrypt((unsigned char*)&out[0], &n, (const unsigned char*)plain.data(),
                                               plain.size(), (const unsigned char*)ad.data(), ad.size(), nullptr,
                                               kZeroNonce, key);
    out.resize((std::size_t)n);
    return out;
}

bool unbox(const unsigned char key[32], const std::string& sealed, const std::string& ad, std::string& plain) {
    if (sealed.size() < kTag) return false;
    plain.assign(sealed.size() - kTag, '\0');
    unsigned long long n = 0;
    return crypto_aead_xchacha20poly1305_ietf_decrypt((unsigned char*)&plain[0], &n, nullptr,
                                                      (const unsigned char*)sealed.data(), sealed.size(),
                                                      (const unsigned char*)ad.data(), ad.size(), kZeroNonce,
                                                      key) == 0;
}

std::string sas_of(const std::string& transcript, const std::string& n_i, const std::string& n_r) {
    std::string in = "voidhormiga-sas-v3";
    in += transcript;
    in += n_i;
    in += n_r;
    unsigned char h[16];
    crypto_generichash(h, sizeof h, (const unsigned char*)in.data(), in.size(), nullptr, 0);
    /* No 0/O/1/I/L: read aloud by two people in a room (as in v1). */
    static const char* abc = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
    std::string sas;
    for (int i = 0; i < 6; i++) sas.push_back(abc[h[i] % 31]);
    return sas;
}


}  // namespace

/* Run handshake v3 and start both secretstreams. Every read is bounded by
 * `deadline` as a whole. `is_client` is I, the side that dialled.
 *
 * The key schedule, the same on both sides (T is the transcript so far):
 *   absorb m1, ct_e;  mix ss_e;      box1 = seal(key "r-id", T)
 *   absorb box1, ct_r; mix ss_r;     C_I is over T here; box2 = seal(key "i-id", T)
 *   absorb box2;       mix DH(x, x)  -- the padding: only now does R know I's X25519 key
 *   absorb ct_i;       mix ss_i;     box3 = seal(key "r-fin", T)
 *   absorb box3;                     box4 = seal(key "i-fin", T)
 *   absorb box4;                     SAS, and the stream keys "i2r", "r2i", from T
 * box2 is keyed by ss_e and ss_r, never by the padding alone, so I's identity
 * is open only to the holder of R's X-Wing key. */
bool internal::do_handshake(socket_t s, const KeyPair& self, bool is_client, Proven& out,
                  crypto_secretstream_xchacha20poly1305_state& tx,
                  crypto_secretstream_xchacha20poly1305_state& rx, std::string* error,
                  Clock::time_point deadline) {
    static_assert(crypto_kem_SECRETKEYBYTES == crypto_kem_SEEDBYTES, "an X-Wing secret key is its seed");
    auto fail = [&](const std::string& why) {
        if (error) *error = why;
        return false;
    };
    if (self.public_key.size() != crypto_kx_PUBLICKEYBYTES || self.secret_key.size() != crypto_kx_SECRETKEYBYTES)
        return fail("this peer has no usable keypair");
    if (self.kem_secret.size() != crypto_kem_SECRETKEYBYTES || self.kem_public.size() != kKemPk)
        return fail("this peer has no post-quantum key");

    auto send_str = [&](const std::string& b) { return send_all(s, b.data(), b.size()); };
    auto recv_str = [&](std::size_t n, std::string& b) {
        b.assign(n, '\0');
        return recv_all(s, &b[0], n, nullptr, deadline);
    };
    std::string greeting(kMagic, 4);
    greeting.push_back((char)kProtocol);
    /* Protocol 1 read 5 + 32 bytes; a refusal pads to that length so an older
     * Hormiga reads our version byte and says "a different sync protocol"
     * instead of "closed during the greeting". */
    const std::string refusal = greeting + std::string(crypto_kx_PUBLICKEYBYTES, '\0');
    auto greeting_ok = [&](const std::string& g, std::string& why) {
        if (std::memcmp(g.data(), kMagic, 4) != 0) {
            why = "not a Hormiga peer";
            return false;
        }
        if ((unsigned char)g[4] != kProtocol) {
            why = (unsigned char)g[4] < kProtocol
                      ? "the other device runs an older Hormiga, whose sync is not post-quantum: update it"
                      : "the other device runs a newer Hormiga: update this one";
            return false;
        }
        return true;
    };

    struct Secrets {  // wiped however this returns
        unsigned char k[32], ss[kKemSs], dh[32], esk[crypto_kem_SECRETKEYBYTES], n_i[kNonce];
        ~Secrets() { sodium_memzero(this, sizeof *this); }
    } x;
    auto pad = [&](const std::string& peer_x) {
        return crypto_scalarmult(x.dh, (const unsigned char*)self.secret_key.data(),
                                 (const unsigned char*)peer_x.data()) == 0;
    };
    auto commit_of = [&](const std::string& n_i, const std::string& at) {
        std::string in = "voidhormiga-commit-v3" + n_i + at;
        unsigned char c[32];
        crypto_generichash(c, sizeof c, (const unsigned char*)in.data(), in.size(), nullptr, 0);
        return std::string((const char*)c, sizeof c);
    };
    const std::string my_id = self.kem_public + self.public_key;
    const unsigned char* my_kem_sk = (const unsigned char*)self.kem_secret.data();
    Transcript T;
    Chain C;
    std::string why, plain, n_i, n_r;

    if (is_client) {
        // M1 ->  an ephemeral X-Wing key: what makes this forward-secret
        unsigned char epk[kKemPk];
        crypto_kem_keypair(epk, x.esk);
        const std::string e_pk((const char*)epk, sizeof epk);
        if (!send_str(greeting + e_pk)) return fail("could not send the greeting");
        T.absorb("m1", e_pk);

        // M2 <-  their encapsulation to it, and who they are, sealed
        std::string g, ct_e, box1;
        if (!recv_str(5, g)) return fail("peer closed during the greeting");
        if (!greeting_ok(g, why)) return fail(why);
        if (!recv_str(kKemCt, ct_e) || !recv_str(kId + kTag, box1)) return fail("peer closed during the handshake");
        T.absorb("ct_e", ct_e);
        if (crypto_kem_dec(x.ss, (const unsigned char*)ct_e.data(), x.esk) != 0)
            return fail("the handshake's first key would not open");
        sodium_memzero(x.esk, sizeof x.esk);
        C.mix(x.ss, sizeof x.ss);
        C.key(x.k, "r-id", T.now());
        if (!unbox(x.k, box1, T.now(), plain)) return fail("the peer's identity did not open: tampered, or not Hormiga");
        T.absorb("box1", box1);
        out.peer_kem = plain.substr(0, kKemPk);
        out.peer_x = plain.substr(kKemPk);

        // M3 ->  encapsulate to their long-term key; who we are, and a commitment to N_I
        unsigned char ct_r[kKemCt];
        if (crypto_kem_enc(ct_r, x.ss, (const unsigned char*)out.peer_kem.data()) != 0)
            return fail("the peer's post-quantum key is not usable");
        T.absorb("ct_r", ct_r, sizeof ct_r);
        C.mix(x.ss, sizeof x.ss);
        randombytes_buf(x.n_i, sizeof x.n_i);
        n_i.assign((const char*)x.n_i, sizeof x.n_i);
        const std::string c_i = commit_of(n_i, T.now());
        C.key(x.k, "i-id", T.now());
        const std::string box2 = box(x.k, my_id + c_i, T.now());
        if (!send_str(std::string((const char*)ct_r, sizeof ct_r) + box2)) return fail("could not send the handshake");
        T.absorb("box2", box2);
        if (!pad(out.peer_x)) return fail("the peer's X25519 key is not usable");
        C.mix(x.dh, sizeof x.dh);

        // M4 <-  their encapsulation to OUR long-term key, and N_R: proves they hold R's key
        std::string ct_i, box3;
        if (!recv_str(kKemCt, ct_i) || !recv_str(kNonce + kTag, box3)) return fail("peer closed during the handshake");
        T.absorb("ct_i", ct_i);
        if (crypto_kem_dec(x.ss, (const unsigned char*)ct_i.data(), my_kem_sk) != 0)
            return fail("the peer's challenge would not open");
        C.mix(x.ss, sizeof x.ss);
        C.key(x.k, "r-fin", T.now());
        if (!unbox(x.k, box3, T.now(), n_r)) return fail("the peer did not prove its key: not who it says, or tampered");
        T.absorb("box3", box3);

        // M5 ->  reveal N_I: proves we hold ours
        C.key(x.k, "i-fin", T.now());
        const std::string box4 = box(x.k, n_i, T.now());
        if (!send_str(box4)) return fail("could not send the handshake");
        T.absorb("box4", box4);
    } else {
        // M1 <-
        std::string g, e_pk;
        if (!recv_str(5, g)) return fail("peer closed during the greeting");
        if (!greeting_ok(g, why)) {
            send_str(refusal);
            return fail(why);
        }
        if (!recv_str(kKemPk, e_pk)) return fail("peer closed during the greeting");
        T.absorb("m1", e_pk);

        // M2 ->
        unsigned char ct_e[kKemCt];
        if (crypto_kem_enc(ct_e, x.ss, (const unsigned char*)e_pk.data()) != 0) return fail("the peer's key is not usable");
        T.absorb("ct_e", ct_e, sizeof ct_e);
        C.mix(x.ss, sizeof x.ss);
        C.key(x.k, "r-id", T.now());
        const std::string box1 = box(x.k, my_id, T.now());
        if (!send_str(greeting + std::string((const char*)ct_e, sizeof ct_e) + box1))
            return fail("could not send the handshake");
        T.absorb("box1", box1);

        // M3 <-
        std::string ct_r, box2;
        if (!recv_str(kKemCt, ct_r) || !recv_str(kId + 32 + kTag, box2)) return fail("peer closed during the handshake");
        T.absorb("ct_r", ct_r);
        if (crypto_kem_dec(x.ss, (const unsigned char*)ct_r.data(), my_kem_sk) != 0)
            return fail("the peer's challenge would not open");
        C.mix(x.ss, sizeof x.ss);
        const std::string at_commit = T.now();
        C.key(x.k, "i-id", T.now());
        if (!unbox(x.k, box2, T.now(), plain)) return fail("the peer's identity did not open: tampered");
        T.absorb("box2", box2);
        out.peer_kem = plain.substr(0, kKemPk);
        out.peer_x = plain.substr(kKemPk, crypto_kx_PUBLICKEYBYTES);
        const std::string c_i = plain.substr(kId, 32);
        if (!pad(out.peer_x)) return fail("the peer's X25519 key is not usable");
        C.mix(x.dh, sizeof x.dh);

        // M4 ->  encapsulate to THEIR long-term key; N_R, sealed so only we could have sent it
        unsigned char ct_i[kKemCt];
        if (crypto_kem_enc(ct_i, x.ss, (const unsigned char*)out.peer_kem.data()) != 0)
            return fail("the peer's post-quantum key is not usable");
        T.absorb("ct_i", ct_i, sizeof ct_i);
        C.mix(x.ss, sizeof x.ss);
        unsigned char nr[kNonce];
        randombytes_buf(nr, sizeof nr);
        n_r.assign((const char*)nr, sizeof nr);
        C.key(x.k, "r-fin", T.now());
        const std::string box3 = box(x.k, n_r, T.now());
        if (!send_str(std::string((const char*)ct_i, sizeof ct_i) + box3)) return fail("could not send the handshake");
        T.absorb("box3", box3);

        // M5 <-  N_I: proves they hold their key, and must match what they committed to
        std::string box4;
        if (!recv_str(kNonce + kTag, box4)) return fail("peer closed during the handshake");
        C.key(x.k, "i-fin", T.now());
        if (!unbox(x.k, box4, T.now(), n_i)) return fail("the peer did not prove its key: not who it says, or tampered");
        T.absorb("box4", box4);
        if (sodium_memcmp(commit_of(n_i, at_commit).data(), c_i.data(), 32) != 0)
            return fail("the peer broke its commitment: someone is in the middle");
    }
    out.sas = sas_of(T.now(), n_i, n_r);
    sodium_memzero(&n_i[0], n_i.size());

    {
        unsigned char b[32];
        C.key(b, "binding", T.now());
        out.binding.assign((const char*)b, sizeof b);
        sodium_memzero(b, sizeof b);
    }

    /* The two streams, one key each way; headers cross before any payload. */
    unsigned char i2r[32], r2i[32];
    C.key(i2r, "i2r", T.now());
    C.key(r2i, "r2i", T.now());
    unsigned char myhdr[crypto_secretstream_xchacha20poly1305_HEADERBYTES];
    crypto_secretstream_xchacha20poly1305_init_push(&tx, myhdr, is_client ? i2r : r2i);
    bool ok = send_all(s, (const char*)myhdr, sizeof myhdr);
    unsigned char theirhdr[crypto_secretstream_xchacha20poly1305_HEADERBYTES];
    if (ok && !recv_all(s, (char*)theirhdr, sizeof theirhdr, nullptr, deadline)) {
        ok = false;
        why = "no header from the peer";
    } else if (!ok) {
        why = "could not send the header";
    }
    if (ok && crypto_secretstream_xchacha20poly1305_init_pull(&rx, theirhdr, is_client ? r2i : i2r) != 0) {
        ok = false;
        why = "the peer's stream header was rejected";
    }
    sodium_memzero(i2r, sizeof i2r);
    sodium_memzero(r2i, sizeof r2i);
    return ok ? true : fail(why);
}

namespace detail {
bool handshake_on(std::uintptr_t sock, const KeyPair& self, bool dialled, std::string& peer_x,
                  std::string& peer_kem, std::string& sas, crypto_secretstream_xchacha20poly1305_state& tx,
                  crypto_secretstream_xchacha20poly1305_state& rx, std::string* error, int deadline_ms) {
    if (!sodium_ready() || !net_ready()) {
        if (error) *error = "crypto or winsock unavailable";
        return false;
    }
    Proven proven;
    if (!do_handshake((socket_t)sock, self, dialled, proven, tx, rx, error,
                      Clock::now() + std::chrono::milliseconds(deadline_ms)))
        return false;
    peer_x = proven.peer_x;
    peer_kem = proven.peer_kem;
    sas = proven.sas;
    return true;
}
}  // namespace detail

}  // namespace hormiga::sync
