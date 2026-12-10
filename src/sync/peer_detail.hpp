/* sync/peer_detail.hpp — the handshake on a bare socket, for tests and fuzzing.
 *
 * Session runs the handshake and then speaks only well-formed sealed frames.
 * A test that plays a HOSTILE peer must finish a real handshake and then say
 * what Session never would (a frame too big, a proof dripped a byte at a
 * time); before protocol 3 those tests carried their own copy of the
 * handshake, which is how a copy of a protocol goes stale. Nothing in the app
 * includes this header. */
#pragma once

#include "sync/peer.hpp"

#include <sodium.h>

#include <cstdint>
#include <string>

namespace hormiga::sync::detail {

/* Run handshake v3 on `sock` (a connected socket the caller owns and closes),
 * as the dialler when `dialled`. On success `tx`/`rx` are the two sealed
 * streams and the peer's keys and the SAS are filled. */
bool handshake_on(std::uintptr_t sock, const KeyPair& self, bool dialled, std::string& peer_x,
                  std::string& peer_kem, std::string& sas, crypto_secretstream_xchacha20poly1305_state& tx,
                  crypto_secretstream_xchacha20poly1305_state& rx, std::string* error = nullptr,
                  int deadline_ms = kHandshakeDeadlineMs);

}  // namespace hormiga::sync::detail
