---
type: Discussion
title: The starting history nobody read
description: "From 2026-09-19 to 2026-12-20, a device that joined a database through a share started its sync history empty: the host's history, handed over with the copy so that deletions stay deleted, was read and thrown away by the older sync path, and the path that actually syncs never looked for it. A card the host deleted between the copy and the first sync came back on both devices. Found on 2026-12-20 by the reliability end-to-end test, while chasing a different bug. Hypotheses on how a handover went unread for three months."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-20T00:00:00Z
---

# The starting history nobody read (2026-12-20)

## What happened

When a member shares a database, the joiner gets two things: the copy, and the
host's sync history (`sync-start.replica.json`, since 2026-09-17). The history
is what lets the two devices agree on what was deleted. Without it, the
joiner's first sync sees every card it holds as new, and a card the host
deleted in the meantime is offered back to the host as a fresh one, which the
host accepts.

On 2026-09-19 sync moved to the Void Hammer network replica (`net_open`). The
older path (`SharedReplica`) stayed in the build. It still found the starting
history on its first open, merged it into a replica that no longer synced, and
deleted the file. `net_open` never looked for a starting history at all. A
station, which runs only the new path, left the file sitting unread beside its
copy.

So for three months every joiner started its history empty. The window is
narrow (a deletion between the copy and the first sync), which is likely why
nobody saw a card come back. It was found on 2026-12-20, because the
reliability end-to-end test (`hormiga_station_seen`) was being run dozens of
times to chase a merge conflict that turned out to have another cause (Void
Palabra's, see the [log](/log.md)). Reading the station's folder showed the
history file still there after the station had synced.

## Hypotheses

- **A handover with two readers is read by the wrong one.** The file was
  written for one path, and a second path was added beside it rather than in
  its place. Each path, read alone, was correct. Nothing said which of them
  owned the file. *What would show it wrong:* finding the same kind of fault
  where only one path ever existed.
- **A test of "it syncs" cannot see "it started from the right place".** Every
  sync test let both devices converge, and they did: an empty history still
  converges, just to the wrong set. Only a test that deletes something in the
  window between the copy and the first meeting can tell the two apart. None
  did until today (`net_smoke` in Void Hammer now does, and so does
  `hormiga_station_seen`, with `rm ana`).
- **Deleting a file you consumed hides that you were not the consumer that
  mattered.** If the older path had left the file, the station's folder would
  have shown it unread on 2026-09-19 too, but every desktop's folder was
  clean. *Speculative:* a consumed handover could be renamed rather than
  removed, until the path that owns it says so.

## What changed

- The history handed over is now the network replica's own, as the database
  shares it (`Network::starting_history()` in Void Hammer: private cards
  removed, as any sync removes them).
- `net_open` reads it into a new replica, saves that replica, and only then
  removes the file. A HAVE_NET build's older path no longer touches the file.
- Both tests above delete a card in the window and check it stays deleted.

## Still unknown

- Whether a joiner in those three months had a deleted card come back. The
  window is short, and a card that came back looks like one nobody deleted.
