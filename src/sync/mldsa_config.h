/* sync/mldsa_config.h — how Hormiga builds mldsa-native (vendor/mldsa-native).
 *
 * The author, 2026-12-09 (Q191): post-quantum signatures from mldsa-native,
 * ML-DSA-65, never liboqs. Everything else is mldsa-native's own default
 * configuration (included at the end), with three changes:
 *
 *   - ML-DSA-65 only, its symbols prefixed `hz_mldsa65_` so they can never
 *     meet another copy of mldsa-native linked into the same program;
 *   - randomness from libsodium's randombytes_buf, the one CSPRNG Hormiga
 *     uses (mldsa-native ships none, and libsodium already has a function
 *     called `randombytes` with another signature, so the default hook would
 *     collide);
 *   - zeroization by sodium_memzero.
 *
 * Portable C only: no native backends, so every platform runs the same code
 * (the CBMC-checked C). Turning the assembly backends on is a later, measured
 * choice. */
#ifndef HORMIGA_MLDSA_CONFIG_H
#define HORMIGA_MLDSA_CONFIG_H

#define MLD_CONFIG_PARAMETER_SET 65
#define MLD_CONFIG_NAMESPACE_PREFIX hz_mldsa65

#define MLD_CONFIG_CUSTOM_RANDOMBYTES
#define MLD_CONFIG_CUSTOM_ZEROIZE
#if !defined(__ASSEMBLER__)
#include <stddef.h>
#include <stdint.h>
#include <sodium.h>
static inline int mld_randombytes(uint8_t *out, size_t outlen) {
    randombytes_buf(out, outlen);
    return 0;
}
static inline void mld_zeroize(void *ptr, size_t len) { sodium_memzero(ptr, len); }
#endif

#include "mldsa_native_config.h"  /* the vendored defaults, for everything else */

#endif
