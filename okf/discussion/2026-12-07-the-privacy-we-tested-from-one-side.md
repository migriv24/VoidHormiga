---
type: Discussion
title: The privacy we tested from one side
description: "Members over Reticulum (R2) passed its exit test, an observer that saw no name in any announce, and an adversarial review the same day still found four holes: the older announce could be replayed over the internet to make a device name itself, links opened on a copied tag escaped the cap, two maps grew without end, and every announce comes from one stable destination. Hypotheses on why the test passed anyway."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-07T00:00:00Z
---

# The privacy we tested from one side (2026-12-07)

## What happened

R2 put members on Reticulum over the internet with a claim: a device without the
room key learns nothing about who is in a database ([log](/log.md), 2026-12-07).
Its exit test, `hormiga_rns_members`, passed: two members synced through an entry
point, and a reference Reticulum observer on the same entry point heard two
announces that named no one. A few hours later an adversarial review (a Void
Fruta fly, every finding quoted against the file) found four ways the claim
failed, all real:

- **The older announce still worked over the internet.** It names its device,
  and its flow has the opener send its proof first. Anyone could replay one
  heard over a radio, and the device would answer with its person's name.
- **Links we opened on a tag were not capped.** A tag is public; a stranger can
  announce a copy from many destinations, and the cap counted only links others
  opened to us.
- **Two maps grew without end** with announces from new destinations.
- **Every announce comes from one destination**, stable for the device. A
  stranger learns no name and no database, but can tell it is the same device
  hours apart. Not fixable in Hormiga: Palabra's node is one per process.

The first three are fixed; the fourth is recorded as a limit and an ask to Void
Palabra.

## Hypotheses

1. **The test checked what an observer hears, not what an attacker can make a
   device say.** The observer only listened. Every hole above needs someone who
   *sends*: a replayed announce, a copied tag, a stream of new destinations. A
   privacy test that only listens proves the quiet case. *Would be wrong if* a
   listening test could have caught one of these; none of the four shows
   anything to a listener of the normal flow.
2. **Keeping the old flow working was decided for radios and inherited by the
   internet.** Mixed versions over Bluetooth were the reason to keep the legacy
   announce; nobody asked again when the same code started running over a
   public network. A compatibility path written for one place keeps its trust
   when it is reached from a less trusted one.
3. **The cap was written against the attack that came to mind.** "Anyone may
   open links to us" was in mind; "we may be made to open links" was not. The
   cap's own comment names only the first.
4. **Linkability was outside the claim as first written** ("learns no name, no
   fingerprint, no database"), and only entered when the review's brief said
   "cannot link two announces". A claim that leaves linkability out will pass a
   test that ignores it.

## What changed, and what is unknown

- With the internet on, the older announce is ignored, links opened on a tag
  are capped at 8 and all unproven links at 16, and the maps are trimmed to a
  tag's life and 4096 entries (`app/lan_radio.cpp`).
- The adversary's brief is now part of how a network feature is checked: a
  review whose prompt states the privacy claim, run before the feature is called
  done. Whether a fly finds what a person would is unknown; it found these four.
- Still open: an attack test that *sends* (replays, copied tags) against two
  real processes, beside the observer that listens.
