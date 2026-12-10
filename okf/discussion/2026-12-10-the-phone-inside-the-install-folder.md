---
type: Discussion
title: The phone inside the install folder
description: "Hormiga Maps and Hormiga Notes, started from the Windows Start menu, were a different person from Void Hormiga on the same computer: phone-shaped mode set up a simulated phone in the working folder, and the shortcuts start in the version's install folder. Found on 2026-12-10, when Hormiga Plaza showed a stranger's pin and an empty book. Hypotheses on why a test fixture became the product."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-10T00:00:00Z
---

# The phone inside the install folder (2026-12-10)

## What happened

The desktop sibling apps are the full binary under other names, and Maps and
Notes have no desktop layout, so they start **phone-shaped**
([sibling apps](/concepts/sections/sibling-apps.md)). Phone-shaped mode on a
desktop was written for the phone harness (`--phone`, `--phone-screen`,
`--script`): it plays a *second device*, so `main/desktop.cpp` pointed the
device paths at a simulated phone in the run's folder, with its own
`profile/` and `databases/`. That is right for a test: two harness runs are
two phones.

But the same branch ran whenever the window was phone-shaped, and
`--app maps` (the Start menu's shortcut) and `voidhormiga-maps` make it
phone-shaped without asking for a phone. The installer's shortcuts start in
`$INSTDIR\voidhormiga-<version>`, so since 0.5.0 **Hormiga Maps and Hormiga
Notes on Windows used a profile and a database folder inside the version's
install folder**. That was another person from Void Hormiga on the same
computer, with a new key, and both were left behind by the next update.
Hormiga Calendar escaped by accident: its desktop window (0.5.4) turns
phone mode off before that branch.

It was found building Hormiga Plaza, whose whole point is the person: the
harness showed a pin that was not the CLI's and an empty book. Fixed the same
day: the simulated phone is set up only when a phone was asked for
(`asked_phone`); a sibling app started as itself keeps the desktop's paths.

## Hypotheses

- **A test fixture took a product decision.** "Phone-shaped" and "a second
  device" were one flag because the harness needed both, and the flag was
  then reused for a product that wanted only the first. *Would be wrong if*
  the simulated device had been chosen on purpose for desktop Maps; nothing
  in the log says so.
- **Nobody ran Maps or Notes from the Start menu with data in it.** The
  harness and `--app` from a terminal in the repository both start in a
  folder where a stray `profile/` goes unnoticed. The bug needed an install,
  a shortcut, and a person who looked at whose profile it was.
- **Identity was invisible until Plaza.** Maps and Notes never show the
  person's pin; a different key changed nothing on screen except the
  network's view of them. Plaza puts the pin first, and the mistake showed at
  once. *Suggests* that a screen showing who you are is a cheap test of every
  app that shares.

## What changed, and what is unknown

- `main/desktop.cpp`: the simulated phone only with `--phone`, `--touch`,
  `--phone-screen` or `--safe`.
- Unknown: whether anyone has data in a version folder's `profile/` or
  `databases/` from 0.5.x Maps or Notes. Nothing moves it; a person who made
  notes there would find them in `%LOCALAPPDATA%\VoidHormiga\voidhormiga-0.5.x\databases`.
