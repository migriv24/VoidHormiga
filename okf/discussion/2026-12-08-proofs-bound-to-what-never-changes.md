---
type: Discussion
title: Proofs bound to what never changes
description: "A security review before Hormiga Server faces the internet, run by a swarm of agents and checked by hand, found shipped mistakes with one shape: a proof or a check tied to something fixed or something claimed. The room proof was a MAC over a code computed from two public keys, so a recorded proof was good for ever. A key file named in a database could be any path. `lan-share approve` admitted whoever came, with nobody comparing the code. A spent monthly meter could never see a new month. Hypotheses on why."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-08T00:00:00Z
---

# Proofs bound to what never changes (2026-12-08)

## What happened

The author asked for Hormiga Server's readiness to be checked before it faces
the internet, "not just about getting on the internet, but providing
protection AFTER", and ruled that elliptic curves are to be treated as padding.
A swarm of agents (Void Fruta) read 34 files as an adversary and as a quantum
attacker; every finding was then checked by hand. Most of its "critical" and
"high" findings were already fixed, or false, or by design. These were real,
shipped, and are fixed (the [log](/log.md), 2026-12-08):

- **The room proof was replayable.** A member link proves the room with a MAC
  over the short code and a fingerprint. The code was a hash of the two
  devices' public keys, so for a given pair of devices the proof never
  changed. Recorded once, it was good on any later connection that could get
  past the handshake, which, with X25519 assumed broken, any could. It is now
  bound to a 32-byte channel binding, fresh each session.
- **A database could name any file to be written.** `LanRuntime::database_file`
  joined a name from the database to the keyring folder, and an absolute name
  replaced the folder. A crafted database's `key_file` could overwrite a file
  anywhere the user could write.
- **`lan-share approve` approved without looking.** It allowed whoever
  connected in the next two minutes. The short code exists so a human compares
  it; the flag compared nothing. It now asks for the code to be typed.
- **A meter that could not see the month end.** The transit reader asked
  `wait_for` before reading; only `take` rolled the month, and a spent month
  meant `take` was never called again.
- And three of the plainer kind: an avatar file name and a bundle path that
  could leave their folders (one through an embedded NUL), and a UPnP reply that
  could make `substr` throw.

## Hypotheses

1. **"Derived from the keys" read as "bound to the session".** The code and
   the proof were designed when the handshake used long-term keys only, so
   everything derived from it was, in fact, per pair. The comment said the
   proof "names the pair it was made for", which is true and was taken for the
   property that mattered (that it names *this connection*). *Would be wrong
   if* the replay had been considered and accepted; nothing in the log says so.
2. **A check written for the threat of its day.** The room proof was added
   (2026-10-18) to stop a device in another database from merging into this
   one, an accident between friends, and for that a fixed proof is enough. The
   threat changed (a public port, a quantum recorder) and the proof did not
   get re-read. A list of "what each check assumes about the attacker", kept
   beside the checks, might have flagged it when the station was designed.
3. **Paths and flags from the trusted side.** `database_file`, the bundle's
   extra files and the avatar name all took a string from data Hormiga itself
   writes, and "Hormiga wrote it" stood in for "it is safe". Once databases
   travel between members, data Hormiga wrote can be data someone crafted.
   `approve` is the same at the CLI: a convenience for a test script became a
   documented verb.
4. **Tests that exercise the path, not the edge.** The meter had a test that
   the month rolls over, through `take`. No test drove it the way its only
   caller does. *Would be checked by* asking, for each unit test, whether its
   calls are in the caller's order.
5. **Many readers, cheaply, find what one careful reader skips.** The swarm's
   severities ran high and most findings were noise, but the replay was
   reported three times, from two different files. Whether cheap readers keep
   finding what matters when nobody checks them afterwards is unknown; here
   every finding was checked by hand.

## What changed

The fixes, with tests (`sync_smoke`, `meter_smoke`, `igd_smoke`); the
handshake rebuilt post-quantum (protocol 3, [security](/concepts/platform/security.md)
§4a), which removes the X25519 assumption the replay leaned on; and the
review's plan file beside the code. Still unknown: what else is bound to
something that never changes. The room key itself is (Q80).
