/* tests/sign_smoke.cpp — the post-quantum signature (Q191, 2026-12-09).
 *
 * First mldsa-native as vendored and configured here (ML-DSA-65, libsodium's
 * randomness, portable C) against its own known answers: the deterministic
 * key pair must match byte for byte, and its signature must verify. Then
 * Hormiga's hybrid (sync/sign.hpp): both halves, the label, and every way a
 * signature must fail. */
#include "sync/sign.hpp"

#include <sodium.h>

extern "C" {
#include "mldsa_native.h"
}
#include "mldsa65_kat.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>

namespace sg = hormiga::sync::sign;

static int failures = 0, before = 0;
#define CHECK(c)                                                                  \
    do {                                                                          \
        if (!(c)) {                                                               \
            ++failures;                                                           \
            std::cerr << "  FAILED " << __FILE__ << ":" << __LINE__ << "  " #c "\n"; \
        }                                                                         \
    } while (0)
static void ok(const char* what) {
    std::cout << (failures == before ? "  ok   " : "  FAIL ") << what << "\n";
    before = failures;
}

static void known_answers() {
    uint8_t pk[MLDSA65_PUBLICKEYBYTES], sk[MLDSA65_SECRETKEYBYTES];
    CHECK(hz_mldsa65_keypair_internal(pk, sk, test_vector_rnd) == 0);
    CHECK(std::memcmp(pk, test_vector_pk, sizeof pk) == 0);
    CHECK(std::memcmp(sk, test_vector_sk, sizeof sk) == 0);
    CHECK(hz_mldsa65_verify(test_vector_sig, (const uint8_t*)TEST_VECTOR_MSG, TEST_VECTOR_MSG_LEN,
                            (const uint8_t*)TEST_VECTOR_CTX, TEST_VECTOR_CTX_LEN, test_vector_pk) == 0);
    uint8_t bad[MLDSA65_BYTES];
    std::memcpy(bad, test_vector_sig, sizeof bad);
    bad[100] ^= 1;
    CHECK(hz_mldsa65_verify(bad, (const uint8_t*)TEST_VECTOR_MSG, TEST_VECTOR_MSG_LEN,
                            (const uint8_t*)TEST_VECTOR_CTX, TEST_VECTOR_CTX_LEN, test_vector_pk) != 0);
    ok("mldsa-native as built here matches its ML-DSA-65 known answers");
}

static void hybrid() {
    const std::string seed = sg::new_seed(), other = sg::new_seed();
    CHECK(seed.size() == sg::kSeedBytes && seed != other);
    const std::string pub = sg::public_of(seed);
    CHECK(pub.size() == sg::kPublicBytes && pub == sg::public_of(seed));  // a seed always gives the same key
    CHECK(sg::public_of(other) != pub);
    CHECK(sg::public_of("short").empty());
    const std::string pin = sg::pin_of(pub);
    CHECK(pin.size() == 32 && pin != sg::pin_of(sg::public_of(other)));
    ok("one seed, one public key (1985 bytes), and its pin");

    const std::string msg = "rune new contact ana";
    const std::string sig = sg::sign(seed, "change-v1", msg);
    CHECK(sig.size() == sg::kSignatureBytes);
    CHECK(sg::verify(pub, "change-v1", msg, sig));
    CHECK(sg::sign(seed, "change-v1", msg) != sig);  // randomized ML-DSA: two signatures differ, both verify
    CHECK(sg::verify(pub, "change-v1", msg, sg::sign(seed, "change-v1", msg)));
    ok("a signature (3374 bytes) verifies for its key, label and message");

    CHECK(!sg::verify(pub, "station-line-v1", msg, sig));          // another label
    CHECK(!sg::verify(pub, "change-v1", msg + " ", sig));          // another message
    CHECK(!sg::verify(sg::public_of(other), "change-v1", msg, sig));  // another key
    std::string ed_broken = sig, ml_broken = sig;
    ed_broken[10] ^= 1;                        // inside the Ed25519 half
    ml_broken[1 + sg::kEdSigBytes + 50] ^= 1;  // inside the ML-DSA half
    CHECK(!sg::verify(pub, "change-v1", msg, ed_broken));
    CHECK(!sg::verify(pub, "change-v1", msg, ml_broken));
    CHECK(!sg::verify(pub, "change-v1", msg, sig.substr(0, sig.size() - 1)));
    std::string v2 = sig;
    v2[0] = 2;
    CHECK(!sg::verify(pub, "change-v1", msg, v2));
    ok("another label, message or key fails, and so does either half broken alone");

    /* Neither half is enough: a signature whose ML-DSA half comes from another
     * key's (valid) signature fails, and so does one with a valid ML-DSA half
     * under an Ed25519 half from elsewhere. */
    const std::string theirs = sg::sign(other, "change-v1", msg);
    std::string mixed_ml = sig, mixed_ed = sig;
    mixed_ml.replace(1 + sg::kEdSigBytes, sg::kMlSigBytes, theirs.substr(1 + sg::kEdSigBytes));
    mixed_ed.replace(1, sg::kEdSigBytes, theirs.substr(1, sg::kEdSigBytes));
    CHECK(!sg::verify(pub, "change-v1", msg, mixed_ml));
    CHECK(!sg::verify(pub, "change-v1", msg, mixed_ed));
    ok("both halves must verify: a mixed signature is refused");

    CHECK(sg::sign(seed, "Change", msg).empty());
    CHECK(sg::sign(seed, "", msg).empty());
    CHECK(sg::sign(seed, std::string(201, 'a'), msg).empty());
    CHECK(sg::sign("short", "change-v1", msg).empty());
    CHECK(!sg::verify(pub, "Change", msg, sig));
    ok("a bad label or seed signs nothing");
}

/* Not a check: what one signature costs here, for the designs that sign
 * every change (plaza.md §10). Portable C, no assembly backends. */
static void timing() {
    using clk = std::chrono::steady_clock;
    const std::string seed = sg::new_seed(), pub = sg::public_of(seed), msg(200, 'x');
    std::string sig;
    auto t0 = clk::now();
    for (int i = 0; i < 20; ++i) sig = sg::sign(seed, "change-v1", msg);
    auto t1 = clk::now();
    bool all = true;
    for (int i = 0; i < 50; ++i) all = sg::verify(pub, "change-v1", msg, sig) && all;
    auto t2 = clk::now();
    CHECK(all);
    const double s_ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / 20;
    const double v_ms = std::chrono::duration<double, std::milli>(t2 - t1).count() / 50;
    std::cout << "  time sign " << s_ms << " ms, verify " << v_ms << " ms (both halves, this machine)\n";
}

int main() {
    if (sodium_init() < 0) return 1;
    std::cout << "sign smoke (ML-DSA-65 + Ed25519)\n";
    known_answers();
    hybrid();
    timing();
    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "\nall passed\n";
    return 0;
}
