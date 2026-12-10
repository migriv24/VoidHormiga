/* sync/sign.hpp — Hormiga's post-quantum signature: ML-DSA-65 and Ed25519,
 * both always, both must verify.
 *
 * The author, 2026-12-09 (Q191): vendor mldsa-native for signatures, never
 * liboqs. The 2026-12-08 ruling makes Ed25519 padding: it is kept so a flaw
 * found in ML-DSA alone still leaves a classical signature to break, and a
 * signature here is accepted only when BOTH halves verify.
 *
 * WHAT A SIGNATURE IS FOR (okf/concepts/sections/plaza.md §10): who wrote a
 * change, so every peer can drop a change whose author lacks edit; who wrote
 * a report; whether a station line or a release is genuine. The sync
 * handshake stays KEM-only: decapsulation already proves a key.
 *
 * ONE 32-BYTE SEED, two keys. The seed is a profile secret like the X-Wing
 * seed (never in a .miga, a log or an orchard); the Ed25519 seed and the
 * ML-DSA seed are BLAKE2b-256 keyed by it over their own labels, so neither
 * key's secret says anything about the other's. The expanded ML-DSA secret
 * key (4032 bytes) exists only inside one call and is wiped after.
 *
 * WIRE, version 1:
 *   public key  = 0x01 || Ed25519 public (32) || ML-DSA-65 public (1952)   1985 bytes
 *   signature   = 0x01 || Ed25519 sig (64)    || ML-DSA-65 sig (3309)      3374 bytes
 * Both halves sign the same LABELLED message: ML-DSA takes "hormiga/<label>"
 * as its FIPS 204 context string, and Ed25519 signs
 * "hormiga/<label>" 0x00 <message>. A label names what is being signed
 * ("change-v1", "station-line-v1", ...), so a signature over one kind of
 * thing can never be presented as another. Labels are 1..200 bytes of
 * [a-z0-9-]. */
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace hormiga::sync::sign {

inline constexpr std::size_t kSeedBytes = 32;
inline constexpr std::size_t kEdPublicBytes = 32, kMlPublicBytes = 1952;
inline constexpr std::size_t kEdSigBytes = 64, kMlSigBytes = 3309;
inline constexpr std::size_t kPublicBytes = 1 + kEdPublicBytes + kMlPublicBytes;  // 1985
inline constexpr std::size_t kSignatureBytes = 1 + kEdSigBytes + kMlSigBytes;     // 3374
inline constexpr unsigned char kVersion = 0x01;

/* A fresh signing seed from libsodium's CSPRNG. */
std::string new_seed();

/* The public key a seed signs for; "" for a seed that is not 32 bytes. */
std::string public_of(const std::string& seed);

/* Sign `message` under `label`; "" on a bad seed or label (never a partial
 * signature). */
std::string sign(const std::string& seed, std::string_view label, std::string_view message);

/* True only if both halves verify for this public key, label and message. */
bool verify(const std::string& public_key, std::string_view label, std::string_view message,
            const std::string& signature);

/* BLAKE2b-128 of the public key, 32 hex characters: how a member row or a
 * Plaza card names a signing key, the way `kem` names an X-Wing key. */
std::string pin_of(const std::string& public_key);

/* A label is 1..200 bytes of [a-z0-9-]. */
bool valid_label(std::string_view label);

}  // namespace hormiga::sync::sign
