/* sync/sign.cpp — see sign.hpp. */
#include "sync/sign.hpp"

#include <sodium.h>

extern "C" {
#include "mldsa_native.h"  // built with sync/mldsa_config.h (MLD_CONFIG_FILE), ML-DSA-65
}

#include <cstring>

static_assert(MLDSA65_PUBLICKEYBYTES == hormiga::sync::sign::kMlPublicBytes, "ML-DSA-65 public key size");
static_assert(MLDSA65_BYTES == hormiga::sync::sign::kMlSigBytes, "ML-DSA-65 signature size");

namespace hormiga::sync::sign {

namespace {

const unsigned char* u(const std::string& s) { return reinterpret_cast<const unsigned char*>(s.data()); }

/* BLAKE2b-256 keyed by the seed over a label: the two halves' own seeds. */
bool derive(const std::string& seed, const char* what, unsigned char out[32]) {
    if (sodium_init() < 0 || seed.size() != kSeedBytes) return false;
    return crypto_generichash(out, 32, reinterpret_cast<const unsigned char*>(what), std::strlen(what), u(seed),
                              seed.size()) == 0;
}

constexpr const char* kEdLabel = "hormiga-sign-ed25519-v1";
constexpr const char* kMlLabel = "hormiga-sign-mldsa65-v1";

std::string context_of(std::string_view label) { return "hormiga/" + std::string(label); }

/* The two key pairs of a seed. The secret halves are wiped by the caller. */
struct Pair {
    unsigned char ed_pk[crypto_sign_PUBLICKEYBYTES];
    unsigned char ed_sk[crypto_sign_SECRETKEYBYTES];
    unsigned char ml_pk[MLDSA65_PUBLICKEYBYTES];
    unsigned char ml_sk[MLDSA65_SECRETKEYBYTES];
};

bool pair_of(const std::string& seed, Pair& p) {
    unsigned char ed_seed[32], ml_seed[32];
    bool ok = derive(seed, kEdLabel, ed_seed) && derive(seed, kMlLabel, ml_seed);
    ok = ok && crypto_sign_seed_keypair(p.ed_pk, p.ed_sk, ed_seed) == 0;
    ok = ok && hz_mldsa65_keypair_internal(p.ml_pk, p.ml_sk, ml_seed) == 0;
    sodium_memzero(ed_seed, sizeof ed_seed);
    sodium_memzero(ml_seed, sizeof ml_seed);
    return ok;
}

}  // namespace

bool valid_label(std::string_view label) {
    if (label.empty() || label.size() > 200) return false;
    for (char c : label)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    return true;
}

std::string new_seed() {
    if (sodium_init() < 0) return {};
    std::string s(kSeedBytes, '\0');
    randombytes_buf(s.data(), s.size());
    return s;
}

std::string public_of(const std::string& seed) {
    Pair p;
    if (!pair_of(seed, p)) {
        sodium_memzero(&p, sizeof p);
        return {};
    }
    std::string out(1, static_cast<char>(kVersion));
    out.append(reinterpret_cast<const char*>(p.ed_pk), sizeof p.ed_pk);
    out.append(reinterpret_cast<const char*>(p.ml_pk), sizeof p.ml_pk);
    sodium_memzero(&p, sizeof p);
    return out;
}

std::string sign(const std::string& seed, std::string_view label, std::string_view message) {
    if (!valid_label(label)) return {};
    Pair p;
    if (!pair_of(seed, p)) {
        sodium_memzero(&p, sizeof p);
        return {};
    }
    const std::string ctx = context_of(label);
    std::string ed_msg = ctx;
    ed_msg.push_back('\0');
    ed_msg.append(message);

    std::string out(kSignatureBytes, '\0');
    out[0] = static_cast<char>(kVersion);
    auto* sig = reinterpret_cast<unsigned char*>(out.data());
    unsigned long long edlen = 0;
    bool ok = crypto_sign_detached(sig + 1, &edlen, u(ed_msg), ed_msg.size(), p.ed_sk) == 0 && edlen == kEdSigBytes;
    ok = ok && hz_mldsa65_signature(sig + 1 + kEdSigBytes, reinterpret_cast<const uint8_t*>(message.data()),
                                    message.size(), reinterpret_cast<const uint8_t*>(ctx.data()), ctx.size(),
                                    p.ml_sk) == 0;
    sodium_memzero(&p, sizeof p);
    if (!ok) return {};
    return out;
}

bool verify(const std::string& public_key, std::string_view label, std::string_view message,
            const std::string& signature) {
    if (sodium_init() < 0 || !valid_label(label)) return false;
    if (public_key.size() != kPublicBytes || signature.size() != kSignatureBytes) return false;
    if (static_cast<unsigned char>(public_key[0]) != kVersion || static_cast<unsigned char>(signature[0]) != kVersion)
        return false;
    const std::string ctx = context_of(label);
    std::string ed_msg = ctx;
    ed_msg.push_back('\0');
    ed_msg.append(message);
    const unsigned char* pk = u(public_key) + 1;
    const unsigned char* sig = u(signature) + 1;
    const bool ed = crypto_sign_verify_detached(sig, u(ed_msg), ed_msg.size(), pk) == 0;
    const bool ml = hz_mldsa65_verify(sig + kEdSigBytes, reinterpret_cast<const uint8_t*>(message.data()),
                                      message.size(), reinterpret_cast<const uint8_t*>(ctx.data()), ctx.size(),
                                      pk + kEdPublicBytes) == 0;
    return ed && ml;  // both, always: neither half is enough alone
}

std::string pin_of(const std::string& public_key) {
    if (sodium_init() < 0 || public_key.size() != kPublicBytes) return {};
    unsigned char h[16];
    crypto_generichash(h, sizeof h, u(public_key), public_key.size(), nullptr, 0);
    char hex[33];
    sodium_bin2hex(hex, sizeof hex, h, sizeof h);
    return hex;
}

}  // namespace hormiga::sync::sign
