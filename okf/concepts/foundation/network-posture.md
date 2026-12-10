---
type: Concept
title: Network posture — local-first, mesh-optimal, internet-capable
description: "The author's ruling of 2026-12-03: local data stays the resting state and a Reticulum mesh of peers stays the network Hormiga is designed for, but the internet is now a first-class, supported path, because organizations need members in different states to work together. What loosens, what does not move at all, the three tests every networking feature must pass, and why another Hormiga user is assumed to be hostile."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-03T00:00:00Z
---

# The ruling

> while local data is much more prefered, and generally preferable than
> communicating over the internet. many of our clients simply NEED the ability
> to communicate over the internet and long distance. … We should still
> internally acknoledge, that the best network would be a mesh network of peers
> over reticulum. like, that is what hormiga should still be designed for.
> however, our clients want easy access from across multiple states … we should
> still loosen the restrictions on "local only" but still, having a mesh network
> is optimal.
> — the author, 2026-12-03

Until this date, much of the OKF read as if the network were a reluctant
exception: *local-only* was written as a rule, a server could only ever hold
ciphertext, and the internet was something to avoid. That was a preference
worded as a law. The order of preference is unchanged, but the internet is now
a supported path:

| | where the data is | status |
|---|---|---|
| 1 | **on this device** | the resting state; every feature works here first, with no network at all |
| 2 | **a mesh of peers** (Reticulum: LAN, radios, and any link the mesh can use) | **the network Hormiga is designed for**: no centre, no vendor, keeps working when the internet does not |
| 3 | **the internet** | **supported and first-class.** It is one more interface the mesh uses (Reticulum over TCP, a station that stays awake), not a different architecture |

A **station** (`device: station`) is a peer that never sleeps and has an
address. It may seed a database to members in other states, host the website,
and keep backups. It is **a peer, not "the server"**: the design never lets
members depend on it to be correct, only to be faster and more available.

# The ruling of 2026-12-07: one network, and a server is always nearby

> Hormiga server is NOT needed to actually share hormiga files with other
> people, it just makes things a lot easier. … A server essentially acts as a
> device that's always nearby. it bridges physical location … if 4 buddies are
> lost in the woods together … they should still be able to reach each other's
> devices. … i just want to really make sure we are treating the server as a
> reliable node, not like, the CENTER or the BRAIN of everything.
> — the author, 2026-12-07

- **Reticulum is the network** ([Q114](/developer_questions.md), answered):
  LAN, radios, and the internet are interfaces under one node; a member cannot
  tell which one carried a link. The sealed LAN session stays as the fallback
  until Reticulum is proven on phones and with large files.
- **Two ways of sharing, one architecture**: device to device (nearby, always
  the priority, and the one that must work with no Wi-Fi and no data plan) and
  device to server. A server is a member that is reliable and reachable, so it
  bridges distance and time; it never decides what is true. A group that goes
  offline together keeps working and merges back.
- **A server with an open port helps every Reticulum user**, not only Hormiga's,
  as an entry point, with its transit capped by the person who runs it
  ([Q164](/developer_questions.md)). Without an open port it dials out and is
  still reachable by its destination; it loses only the entry-point role.
- **Nothing an announce carries names anyone** before an interface reaches past
  the local network.

The plan and its phases: `plans/reticulum-everywhere-2026-12-07.md`.

# What loosens

- "The network is something an admin adds" stays true, but it is now
  *expected*, not exceptional. A database that several people share across
  distances is a normal case.
- A station may hold a readable copy of a database, **by an explicit choice of
  the organization made at setup** ([Q148](/developer_questions.md)), or hold
  only sealed data it cannot read (a blind seeder). Both are supported shapes.
  The relay-only posture is no longer the only acceptable one.
- Joining without being in the same room is supported (invites,
  [Q149](/developer_questions.md)), at a cost that is stated, not hidden.

# What does not move at all

The posture loosens *where data may travel*. It does not loosen *how it is
protected*:

- **End-to-end encryption.** Everything between devices is sealed; a link
  that is not sealed is a bug.
- **Private runes never leave the device**, whatever the transport.
- **The privacy seams.** Internal-notes-class fields never reach an output,
  over any network.
- **A third-party cloud never holds plaintext rows.** An object store, a
  hosting vendor or a relay we do not run holds ciphertext only
  ([data planes](/concepts/platform/data-planes.md)). A station the
  organization runs and chose to trust is the one exception, and choosing it is
  explicit.
- **libsodium only; never hand-rolled.**
- **Membership needs an admin's approval**, made in the room or in advance.

# The three tests for any networking feature

1. **Does it still work with no network?** If a feature stops the person at
   the keyboard when the internet is down, it is designed wrong.
2. **Does it still work on a mesh with no station?** The station speeds things
   up and keeps things available; it is never the only path to being correct.
   Two members on a LAN or a radio must still converge without it.
3. **Does it still hold if every other user is hostile?** See below.

# Other users are assumed hostile

Hormiga is a tool, and it is agnostic about who uses it. Organizations that use
it are not necessarily friends, and some may share one station. So every design
assumes that a member of another database, a removed member, a station's
operator and an outsider recording traffic are all adversaries. That includes
an outsider with a future quantum computer, who may be recording today. The
railguards and the work to make the cryptography post-quantum are in
`plans/internet-and-trust-2026-12-03.md`.

# Where this is carried out

- [Networking stack](/concepts/platform/networking-stack.md): Reticulum as the
  mesh, with the internet as one of its interfaces.
- [Security](/concepts/platform/security.md) and
  [data planes](/concepts/platform/data-planes.md): what each kind of host may
  hold.
- [LAN sharing](/concepts/platform/lan-sharing.md): joining and syncing,
  which no longer assume one network.
