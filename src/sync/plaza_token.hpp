/* sync/plaza_token.hpp — the crypto under a Plaza bestowal (2026-12-09).
 * okf/concepts/sections/plaza.md §4; the book itself is domain/plaza.hpp.
 *
 * Symmetric only, so it stands under the 2026-12-08 ruling (classical public
 * keys are padding): BLAKE2b and HMAC-SHA-512-256, libsodium's.
 *
 *   master    = BLAKE2b-256(key = the profile's X-Wing seed,
 *                           "hormiga-plaza-master-v1")
 *   tag key   = BLAKE2b-256(key = master, "hormiga-plaza-tag-v1|" tag_id)
 *   token     = crypto_auth(tag key,
 *                           "hormiga-bestowal-v1|" tag_id "|" pin "|" epoch)
 *
 * WHY FROM THE SEED: a person's other devices get the whole profile
 * (profile::take_person), so they compute the same tag keys with no new
 * secret to copy, and nothing new to lose. WHY A KEY PER TAG: a station that
 * acts for me while my phone sleeps is handed only the keys of the tags whose
 * grants it serves, never the master. WHY THE PIN IS IN IT: a token is bound to
 * the receiver's post-quantum key, so a copied token is useless to anyone who
 * cannot complete a protocol-3 handshake as that key. WHY AN EPOCH: moving it
 * on revokes every token of the tag at once (domain/plaza.hpp retire_tokens).
 *
 * A token travels only inside a protocol-3 session, never on the open plaza. */
#pragma once

#include <string>

namespace hormiga::sync::plaza {

std::string new_tag_id();                                  // 32 hex, from randombytes
std::string master_key(const std::string& kem_secret);     // 32 bytes; "" if the seed is not 32 bytes
std::string tag_key(const std::string& master, const std::string& tag_id);  // 32 bytes; "" on bad input
std::string token(const std::string& tag_key, const std::string& tag_id, const std::string& pin, int epoch);  // 64 hex
bool verify(const std::string& tag_key, const std::string& tag_id, const std::string& pin, int epoch,
            const std::string& token_hex);  // constant time

}  // namespace hormiga::sync::plaza
