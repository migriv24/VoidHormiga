---
type: Discussion
title: The peer we trusted to be polite
description: "Two exploitable bugs shipped in every release up to 0.4.x: any peer that finished the handshake could overflow a heap buffer, and a crafted .miga could write outside the working copy. Both were found on 2026-12-03 by a swarm told to read the code as a hostile tenant. Hypotheses on why the earlier reviews and tests missed them."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-03T00:00:00Z
---

# The peer we trusted to be polite (2026-12-03)

## What happened

- `Session::receive` (`src/sync/peer.cpp`) decrypted each frame into a buffer
  sized for one 60 KiB chunk. The wire admitted frames up to 1 MiB, and
  libsodium writes the whole plaintext once a frame authenticates. Our own
  `send` never makes a frame bigger than a chunk, so no test ever sent one. A
  peer that finished the handshake could, and the handshake proves nothing
  about who a peer is. Fixed in 9869509.
- `dest_for` (`src/platform/miga.cpp`) checked a bundle's asset path for `..`
  and absoluteness, then stripped `assets/`, and joined the remainder without
  checking it again. The v4 store's `place` (`src/store/bundle.cpp`) had the
  right rule all along. Fixed in 06d44a9.
- Both were found by a Void Fruta swarm whose persona was *a hostile tenant
  and a patient network attacker*, checked by hand, and proven by tests that
  fail without the fix ([log](/log.md), 2026-12-03).

## Hypotheses

1. **The tests spoke our protocol, so they could only send what we send.**
   Every sync test drives two real `Session`s, which are polite by
   construction. A test that speaks the wire by hand is the only kind that can
   send a frame `Session` would never make. *Would be wrong if* a hand-rolled
   peer had existed and simply missed this size.
2. **"Authenticated" was read as "trusted".** The comment beside `kMaxFrame`
   says a length prefix is attacker-controlled. After authentication the code
   relaxed, as if decryption succeeding meant the sender was one of us. But
   `crypto_kx` authenticates only a key, never a member, and before the member
   check (or during a join) that key is anyone's. *Would be wrong if* the
   overflow had also been reachable without authentication, which would make
   it a plain bounds bug rather than a trust confusion.
3. **A rule fixed in one place was not looked for in its twin.** The bundle
   test covers `../`, `/etc/evil` and `C:/Windows/evil.txt`, and `place` was
   written carefully. The older `dest_for` was never given the `assets/`
   prefix cases, because the test was written for the new path. *Would be
   wrong if* `dest_for` predates `place` by less than the time the bundle test
   existed. Not checked.
4. **The LAN made the threat model feel small.** Most of the networking code
   was written for people in one room who know each other. The 2026-12-03
   [network posture](/concepts/foundation/network-posture.md) now says other
   users are assumed hostile. These bugs were there before the posture
   changed; the posture is what made someone look.

## What changed

- Both fixes, each with a regression test that fails without it.
- The [network posture](/concepts/foundation/network-posture.md)'s third test:
  *does it still hold if every other user is hostile?*
- The adversary review is reproducible (`plans/fruta-internet-trust/`).

## Still unknown

- Whether other `Session` callers assume more than the handshake proves. The
  swarm's other findings on that (the short code without a commitment; the
  room proof that any member can mint for any other) are design gaps, recorded
  in `plans/internet-and-trust-2026-12-03.md` §5.
- Whether a fuzzer over the frame and bundle parsers would find more. None has
  been run.
