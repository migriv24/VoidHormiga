---
type: Index
title: Platform — the machine underneath
description: "Where the data lives, who may see it, how it leaves the device, and how two devices holding the same database agree: the .miga bundle, the Antfarm, security, the data planes, the web platform, identity and collaboration."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-08-27T00:00:00Z
---

**The parts a user never names and every feature rests on.** Storage, the
backend graph, the privacy seams, the network, and — since 2026-08-27 — who is
making a change and how two devices converge on it.

Read in this order the first time:

- [The `.miga` v3 bundle](/concepts/platform/miga-format.md) — the whole
  database as one portable, switchable, backup-able file: every mantle, the
  irreplaceable assets, the encrypted secrets. Working copy vs bundle
  (git-shaped); re-derivable vs irreplaceable; offline load; backups. **The
  most important file the application owns**, and — per
  [Q45](/developer_questions.md) — arguably the best answer to "what is
  Hormiga?".
- [The Antfarm](/concepts/platform/antfarm/index.md) — **a folder since
  2026-09-22**, because it is the structure the author is redesigning. Holidays
  as the visible nervous system: one rune per backend, ports typed by payload,
  every crossing a gated effect, capabilities instead of vendors. The folder
  holds the graph as built, holidays, capabilities, research on how outside APIs
  map on, the Antfarm across devices, **real CLI transcripts**, and the redesign
  workbook. The Antfarm topology *is* the protocol layer the bundle stores,
  which is why a database can be reconstructed from it. **[v2/](/concepts/platform/antfarm/v2/index.md)**
  (2026-09-28) is the redesign: chambers, rivers, shared keys, documents and
  domains, and a migration from v1. Designed, not built.
- [Security](/concepts/platform/security.md) — the E2EE posture: libsodium as
  the one crypto dependency, at-rest encryption, the render-seam privacy rule
  (subtractive for things, **additive for people**), the collaboration modes,
  signed releases.
- [Data planes](/concepts/platform/data-planes.md) — the admin database, the
  publication and the inbox: what is authoritative in each, why they must never
  merge, the two kinds of "cloud save", and why claiming a contact must not
  search the database. **Every security property in the system is a consequence
  of this page.**
- [The web platform](/concepts/platform/web-platform.md) — what is hosted and
  on which vendor; what a visitor is allowed to do; the AWS mapping and the
  order to build it.
- [A database is its own room](/concepts/platform/database-separation.md) —
  **built 2026-10-18.** Separation by construction, after a test colony kept
  syncing into the next database opened: joining is the only way two files are
  the same database and every copy is a new one; a database's room key and
  member list live in this device's keyring under its id; its room is bound to
  the id; every link proves it; a switch ends every link.
- [LAN sharing](/concepts/platform/lan-sharing.md) — **opened 2026-09-16.**
  Profiles, joining a database over the local network, the members registry,
  presence and private data, and the Antfarm nodes that decide them.
- [Radios](/concepts/platform/radios.md) — **opened 2026-10-05.** Members
  near by with no Wi-Fi in common: Bluetooth LE and Wi-Fi Direct carrying
  Reticulum, never a hotspot. The four layers and whose each is, how only
  members connect, why frames are compressed on a radio, what was measured.
- [Workspaces](/concepts/platform/workspaces.md) — **opened 2026-10-06.**
  One application set up for different kinds of work: an outreach
  organization, a grocery store, a smart home, a volunteer organization, a D&D
  campaign. A workspace is where a database starts, not a mode: one data model.
- [The application as data](/concepts/platform/shell.md) — **2026-11-15.** A
  `.miga` carries the application: its tabs, their order, a default layout, and
  *screens*, tabs a client builds in the Builder from lists, forms, inputs and
  buttons whose actions are console lines. Devices are reached through the
  Antfarm's general `device` node.
- [Conventions](/concepts/platform/conventions.md) — **2026-11-17.** Every list
  and canvas behaves the same (click, Ctrl, Shift, Ctrl+A, Escape, click away,
  box select, Delete with undo; wheel, middle button), screens included, on Void
  Maiz's `ListSelect`; one panel for several selected.
- [The application as a program](/concepts/platform/app-as-program.md) —
  **2026-11-17, an investigation.** The lines a database cannot move, how every
  component reaches the phone, what an Allomone script is, and *plans*: the
  write path (derived, previewed, scoped, budgeted, one batch) that makes
  changing data with a script safe. A phased plan; Q138–Q141.
- [Identity](/concepts/platform/identity.md) — **opened 2026-08-27.** Who is
  making a change: the admin profile, the signed-in identity, and the contact.
  Three different things that a conventional design would collapse into one
  users table, and why this one does not.
- [Distribution](/concepts/platform/distribution.md) — **opened 2026-09-04.**
  How the application reaches a machine that is not the developer's, and how the
  person on it learns a newer version exists. The seam with Void Mago (a
  build-time tool that never runs on a user's machine), why the hub is a file
  rather than a program, side-by-side installs, and the rule that shaped the
  whole update client: **a check is a network request a person did not make.**
- [The download page](/concepts/platform/download-page.md) — **half record,
  half plan (2026-09-08).** The other end of distribution: where the `.exe` is
  hosted, why the website's button must never carry a version number, which
  Hormiga blocks build it, and the four things that actually stand between a
  stranger and a working install. Written to be read by the author and run by an
  agent — and it has now been run, which corrected three of its numbers. **§5(d)
  is where the OS detection lives**: `platform` on `download` and `link`, a grid
  row of them as a platform set, the visitor's own moved first and labelled, and
  none of them ever hidden. What is still a plan is the release the button needs.
- [Collaboration](/concepts/platform/collaboration.md) — **opened 2026-08-27.**
  One database, several devices: the merge (Void Palabra's, and correct now),
  the transport (LAN first, a station over the internet for members in
  different states (2026-12-03), S3 as a rendezvous), and the honest statement of
  which half is built.
- [The station](/concepts/platform/station.md) — **Hormiga Server, opened
  2026-12-05.** A member that never sleeps and has an address: it keeps one
  organization's database in sync for members in other states (one process,
  user and port per organization), and hosts websites, which are public, for
  many. `voidhormiga-cli server`, for a person and an agent alike: plan,
  install, publish, rollback, doctor. What is built, what is tested only as
  text, and what is not built.
- [The networking stack](/concepts/platform/networking-stack.md) — **the map,
  dated 2026-10-18.** After Void Maiz moved its engine to Void Hammer: who owns
  reaching a device, the sync engine, what crosses, what networking looks like,
  and who may join; the current APIs; what Hormiga still uses by compatibility;
  the Reticulum announce privacy gate; and the approved order of work. Evidence
  is [the audit](/audits/networking-stack-audit-2026-10-18.md).
- [Scale](/concepts/platform/scale.md) — **2026-10-25, issues #1 and #2**: what a
  database of 10^5 runes costs, measured phase by phase; the bundle as a
  scanner (open 3.1 s to 0.6 s), work off the UI thread with byte-weighted
  progress, the Data tab O(visible), the projection's O(E·N) and the section
  ping-pong gone, and what is Void Core's to fix. Then 5×10^5: what was left on
  the main thread, found by sampling it.
- [Clusters](/concepts/platform/clusters.md) — **proposed 2026-10-25**: smaller
  and smaller clusters as the unit a weak device holds. Leiden hierarchies
  measured on the 5×10^5 stress database, hierarchical aggregation for showing
  them, and what loading by cluster needs from Void Core (Q129).
- [The frontier](/concepts/platform/frontier.md) — **proposed 2026-11-03**:
  the author's premise that every database is infinite and interwoven. Why an
  interwoven graph still loads in pieces (the cut is a constant factor; only
  the radius explodes), answers marked settled, growing or open, four classes
  of question by locality, summaries over the cluster tree, loading as Z-set
  deltas, el lindero (the vocabulary proposed to Void Rancho: corral,
  potrero, mojón, cuenta, rodeo, embarque), exports as complete embarques in
  partidas, and opening any database as a requirement.

# The rule this folder exists to protect

Stated once, here, because four of these pages restate it in their own terms:

> **The admin plane never leaves the device except encrypted, and the
> publication plane only ever carries what cleared the seam.** There is no
> third door.

A change that adds a way for data to leave is a change to this folder, and it
is reviewed as one — not as a feature of whichever section happened to want it.
