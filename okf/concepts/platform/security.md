---
type: Concept
title: Security
description: "E2EE as a pillar: libsodium as the crypto dependency, plus mldsa-native for post-quantum signatures, passphrase-sealed registry and at-rest encryption, privacy enforced at the render seam, three E2EE collaboration modes over the command log, signed releases."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-07-16T00:00:00Z
---

Author's directive at founding: **end-to-end encryption is a MAJOR aspect of
development, especially for collaboration.** An outreach org's database is
people — names, contacts, internal notes about them. The design consequences,
ordered by when they bite:

# 1. One crypto dependency: libsodium

Vendored, audited, misuse-resistant. No home-rolled primitives, no OpenSSL
sprawl. The suite: **argon2id** (passphrase KDF), **XChaCha20-Poly1305
secretstream** (files/blobs), **Ed25519** (signatures), **X25519** (key
agreement), and since 2026-12-08 **X-Wing** (ML-KEM-768 + X25519, the
post-quantum KEM), which authenticates the sync handshake (§4a), with the
elliptic curves kept as padding. Vendored as **source** (1.0.22, its signature
checked) and built by our own CMake on every platform (Q67).

# 2. At rest (v1)

- **Credentials are always encrypted, with nothing to turn on (2026-09-25).**
  The author: an "Encrypt credentials" option *"would imply to a user that they
  aren't automatically encrypted ... they shouldn't need to [manage
  encryption]."* The vault is sealed with a key the PROFILE holds: derived from
  the profile's X25519 secret key by libsodium's KDF (`crypto_kdf_derive_from_key`,
  subkey 1, context `hrmgcred`), never stored, used as the vault's passphrase
  (`profile::credentials_key`). A database opens its vault by itself; a vault
  made earlier under a typed passphrase still asks for it (File > Unlock
  credentials). **The threat model changed, and this is it:** whoever can read
  this person's profile folder can open the vault, which is the model of saved
  logins in most applications, and weaker than a passphrase only a person
  knows. **Log out** (Settings > Advanced since 2026-12-20, typed to confirm) deletes the profile,
  so every credential sealed with it becomes unrecoverable, which is what the
  author asked logging out to mean. No hardcoded fallback secret exists, ever:
  the key is random per profile.
- The data store is encryptable at the app level — content columns sealed
  with a master key derived at unlock — with **"encrypt everything" as an
  org-level switch** (loudly offered at org creation; the perf cost is honest
  and measured). Internal-notes fields are encrypted regardless of the switch.
- OS keychain integration for convenience unlock is an open question, not an
  assumption ([developer questions](/developer_questions.md)).

**Built (2026-07-20): the credential vault** — `src/platform/vault.{hpp,cpp}` +
`tests/vault_smoke.cpp`, libsodium vendored from source. The `.miga` v2 file
is a small JSON envelope: `{magic:"MIGA", version:2, kdf:"argon2id", ops,
mem, salt, nonce, ct}` — everything to re-derive the key EXCEPT the
passphrase. **argon2id** (`crypto_pwhash`, interactive limits) derives the
key from passphrase + per-vault salt; **XChaCha20-Poly1305**
(`crypto_aead_xchacha20poly1305_ietf`) seals the secrets JSON with a fresh
nonce — authenticated, so a wrong passphrase or a tampered file fails cleanly
with no oracle (verified: wrong-pass and byte-flip both rejected). Plaintext
and derived key live only in memory while unlocked, `sodium_memzero`'d on
lock; save is write-temp-then-rename (a crash never corrupts the vault). The
secret never touches the command log or exported state.

**Opt-in, off by default** (this section's own rule): with no `org.miga`, the
plaintext `imgbb.key` (dev) is used; **File → Encrypt credentials** creates
the vault under a new passphrase and retires the plaintext; a vault's presence
prompts **Unlock** on boot (skippable → offline, ImgBB dormant). This is the
first slice — the vault currently holds the ImgBB key; collaboration keys
(§4–5) and the whole-store switch build on the same `crypto_pwhash` +
AEAD spine. Container-format growth (topology, templates, notes, media refs —
the "org bundle") is [Q17](/developer_questions.md).

**Where a key FILE is looked for (2026-09-16).** The other door — a
`token_file`, `key_file` or `secret_file` on an Antfarm node, or a plain
`imgbb.key` — keeps the secret out of the database on purpose, which means the
database names the file and the file stays on this machine. A relative name is
looked for in order: **the priority folder** (chosen in Niche Tools > Where is
this database?), **beside the `.miga` that was opened or saved**, then **the
working folder**; a failure names every path tried, and Niche Tools lists each
Antfarm key file with where it was found. Until this date "beside the database"
meant the folder the program was launched from, and one database published or
"asked for keys" depending on how Hormiga was started. The priority folder and
the `.miga` are remembered in `<state>.local.json` beside the working copy,
never in `config` — config travels inside the database, and a path into
somebody's Documents folder must not travel with it. One resolver,
`find_key_file` (`app/paths.hpp`), serves deploy, rollback, the host check, the
Publish panel, the object store and ImgBB.

**Credentials given to members are meant to expire (2026-09-16).** Joining a
shared database hands over the Antfarm's keys, and Hormiga cannot take a vendor's
key back from a device. The author's answer is operational rather than
cryptographic: short-lived API keys, rotated at the vendor, with the host's
Antfarm winning when members meet so the new ones reach whoever keeps showing up
([LAN sharing](/concepts/platform/lan-sharing.md) §3a). A vault secret is never
written to a joiner's disk in plaintext; a joiner without a vault is asked to
make one.

# 3. Privacy is a property of the seam, not the app

The public-bio / internal-notes split is enforced where data leaves:
**internal notes are a field that no Output-interface holiday ever receives**
— checked at the render/export seam, testable, not a template convention. The
same mechanism later expresses "this data may not leave the device" for
location-grade PII. Corollary at the repo level: **the repo root is a public
artifact** — no member data, exports, or credentials beside the code, ever.

## The seam has two halves, and the second one is opt-IN (2026-08-19)

Everything above is **subtractive**: publishing is the default and `notes` is
carved out of it. That is the right shape for an event, a job posting or a
flier, all of which exist in order to be seen.

It is the wrong shape for a person. The `directory` block — the first block that
can publish a contact — is therefore **additive**: a rune reaches an output only
if it carries `clearance:public`, and its `email`/`phone` only with a separate
`clearance:contact`. No query, field or flag overrides either.

**Why the rule lives in the block and not in the query.** A query is authored to
select, and the natural query for a directory is `type:contact`. If selection
were sufficient, the first person to write the obvious thing would publish
dozens of people's phone numbers and be told it worked. A privacy rule that a correct-
looking query can step around is not a seam; it is a convention with a good
reputation.

**Why two tags rather than a level.** [web-platform](/concepts/platform/web-platform.md) §4:
clearance is an annotation, not a rank. "You may list me" and "you may print my
phone number" are independent grants, and a hierarchy would force one to imply
the other. Two tags also compose the way everything else in this system does —
mergeable, conflict-surfacing, readable off the rune.

**And the withheld count is part of the seam.** The render reports how many
runes it declined to publish. Silence would make a working privacy rule look
like a broken block, and the pressure to "fix" it by tagging everybody is
exactly the pressure the rule exists to resist.

# 4. Collaboration (later, designed-for now)

Different protocols for different work, all behind the Auth/Peer interface,
all E2EE. **The sync unit is the command log** — the thing the core already
gives us; log-shipping between peers (with materialized snapshots for
bootstrap) is the CRDT-adjacent starting point.

- **LAN mode** — **built.** A UDP beacon on the local network (not mDNS —
  [collaboration](/concepts/platform/collaboration.md) §4 says why), X25519 and a
  short authentication string compared on both screens, `secretstream` for the
  channel. Joining a shared database, presence and private data ride the same
  primitives ([LAN sharing](/concepts/platform/lan-sharing.md)). It needs no
  server.
- **Station mode** — **designed 2026-12-03, not built.** Members in different
  states sync through a peer that never sleeps and has an address, over the same
  sealed session ([network posture](/concepts/foundation/network-posture.md)).
  A station the organization runs may hold a readable copy **by the
  organization's explicit choice** ([Q148](/developer_questions.md)), or only
  sealed data (below). It is a peer, never the only path to being correct.
- **Login mode** — a shared relay for distributed teams that stores and
  forwards **ciphertext only**. The server is dumb by design: running one is
  not a position of power over the org's data. This stays the rule for any
  relay or store the organization does *not* run.
- **Mesh mode** — the MeshDB path, when multi-editor demand is real.

Conflict UX is a declared hard problem — localized behind the seam, not
solved on paper here.

## 4a. Elliptic curves are padding (the ruling of 2026-12-08)

The author, on Hormiga Server facing the internet: *"assume for RSA and ECC
based cryptography to not be very secure anymore. we can still use them, but
let's assume that its just like, extra padding layer."* So every secret and
every authentication Hormiga relies on must hold **without** X25519 or Ed25519,
and they stay only as a second lock. Symmetric primitives (XChaCha20-Poly1305,
BLAKE2b, HMAC, Argon2id) are unaffected: 256-bit keys keep a wide margin
against a quantum computer.

**The sync handshake, protocol 3** (`src/sync/peer.cpp`), is the first piece
built to it. Protocol 1 was `crypto_kx` between the two devices' long-term
X25519 keys: no forward secrecy, nothing post-quantum, and a short code that
was a function of the two public keys. Protocol 3:

- **X-Wing** (ML-KEM-768 + X25519, libsodium 1.0.22's `crypto_kem_*`) for
  every key. Each device has an X-Wing key **drawn on its own**, never derived
  from its X25519 key (a seed that follows from an elliptic-curve secret falls
  with it): `profile.kem` beside `profile.key`, and the third 32 bytes of a
  `.peerkey`.
- **Authentication by decapsulation, KEMTLS-style.** libsodium has no
  post-quantum signature, so a device proves who it is by opening a challenge
  sealed to its X-Wing key. Five messages; identities travel sealed. Where a
  signature is the only answer (who wrote a change, a report, a station line,
  a release), **mldsa-native** is vendored (Q191, answered 2026-12-09):
  ML-DSA-65 with Ed25519 as padding, both must verify, through
  `src/sync/sign.hpp` only, never liboqs ([Q191](/developer_questions.md),
  [plaza](/concepts/sections/plaza.md) §10). Each profile has a signing seed;
  nothing signs yet.
- **Forward secrecy** from an ephemeral X-Wing key per connection.
- **X25519 as padding**: a DH of the two long-term X25519 keys is mixed into
  the key schedule, so breaking ML-KEM alone is not enough either.
- **The short code** is a hash of the transcript and of two nonces, one
  committed before the other is seen (MANA-IV, as Bluetooth's numeric
  comparison): a man in the middle gets one blind guess in 31^6, not a search.
- **A channel binding** (32 bytes per session) is what the room proof is
  bound to now. It was bound to the code, a function of two public keys, so a
  recorded proof could be replayed for ever.
- **Who a peer is** is the X-Wing key it proved. A member row gains `kem`, its
  32-hex fingerprint, written at the join from the key the joiner *proved*; a
  station line gains `pq=`. A link whose proven key differs from the pin is
  refused. Rows from before have no pin and are admitted as before, by the room
  proof (Q180).
- **Protocol 1 is refused** (Q150), with a message an older Hormiga prints as
  "a different sync protocol".

Tested in `tests/sync_smoke.cpp`: a full man in the middle (different codes,
and each side proves the middle's key), a bit flipped in each of the five
messages, a device claiming another's X-Wing key, protocol 1, and fresh codes
between the same two devices. **Not yet reviewed outside this project (Q152).**

**Still classical, and in the open list:**

- the **Reticulum path** (Palabra's links, X25519 and AES): the X-Wing inner
  seal is designed in Palabra, not built;
- the **room key**, which never rotates (Q80).

**`credentials_key`** (the key that seals saved logins) was derived from the
X25519 secret alone, so whoever could compute that secret from the public key
could open them. Since 2026-12-08 it comes from both secrets, the X-Wing seed
and the X25519 one. A vault sealed the old way opens once with the old key and
is resealed at once (`profile::unlock_credentials`).

# 5. Trust topology

The host builds the Antfarm and lets people in; members hold **keys, not
passwords-to-a-cloud** — a profile key per computer, and a record in the
database's members registry (2026-09-16, [LAN sharing](/concepts/platform/lan-sharing.md)
§1, §4). Everyone is an admin until changes are signed. Key loss = data loss is
a real trade; recovery codes at org creation are the mitigation lean.

# 6. Releases are signed

Ed25519 signatures on release artifacts (under the 2026-12-08 ruling that is
padding; a post-quantum release signature can now use `sync/sign.hpp`, not yet wired); the self-updater verifies before it
swaps anything, keeps N-1 as rollback, and the update is a visible, logged
event like everything else. No silent updates.
