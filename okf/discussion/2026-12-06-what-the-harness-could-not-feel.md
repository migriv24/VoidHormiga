---
type: Discussion
title: What the harness could not feel
description: "Two touch bugs the author met in Hormiga Calendar 0.5.2: Save in the quick sheet had to be pressed twice, and a Tasks swipe sometimes scrolled the screen sideways. The first was the keyboard going down under a finger, which the harness had no keyboard to show; the second came back after a fix and was not reproduced. Hypotheses on why both shipped."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-06T00:00:00Z
---

# What the harness could not feel (2026-12-06)

## What happened

- **Save had to be pressed twice.** The quick sheet (and the task Edit sheet)
  stands on the on-screen keyboard. Pressing Save ends the title field, the
  platform hides the keyboard at once, and the sheet drops by the keyboard's
  height **while the finger is still down**. Dear ImGui counts a click only when
  press and release land on the same widget, so the release, now over the hours
  behind the sheet, clicked nothing. The second press worked because the
  keyboard was already down. Shipped in 0.5.1 and 0.5.2.
- **A swipe on Tasks sometimes scrolled the screen sideways.** The 2026-12-04
  fix ([the focus that ate the tap](/discussion/2026-12-04-the-focus-that-ate-the-tap.md))
  removed the overflow that caused it in one field. The author still met it in
  0.5.2, *"maybe because of some text wrapping issues"*. It was not reproduced:
  a new harness verb (`probe`) that lists every window a sideways drag could
  scroll found none on Tasks, but did find that the hour views could scroll
  sideways by a scrollbar's width.
- **Before shipping, one more of the same kind:** the tag suggestions in round
  three were drawn in colour 0, which is transparent, so they were buttons
  nobody could see. Caught in the harness this time, by a chip that sat a
  chip's width from the left edge.

## Hypotheses

1. **The harness had no keyboard, so it could not show a keyboard's bugs.**
   Every phone test before round three typed into fields with nothing covering
   the screen, so a layout that moves when the keyboard leaves never moved.
   The bug was in the space between the press and the release, which a
   screenshot cannot see either. *Would be wrong if* a 0.5.1 or 0.5.2 run with
   a simulated keyboard had pressed Save once and passed. If this is right, the
   harness should run its scripts with the keyboard on by default, since a real
   phone always has one.
2. **A bug the author reports as a feeling ("sometimes", "maybe text
   wrapping") was fixed where it was first seen, not where it could be.** The
   12-04 fix took the one field that overflowed; nothing stopped another window
   from doing it. *Would be wrong if* the author sees the sideways scroll again
   now that the Calendar's windows pin their sideways scroll to nothing. If it
   comes back, the cause is not overflow, and the touch gate's choice of axis is
   the next suspect.
3. **0 meaning "the default" in one argument and "transparent" in the colour
   it becomes is a trap.** `chip`'s `fill` 0 meant "the plain colour" for a
   filled chip, and became the ink of an outlined one. A sentinel value that
   passes through to a real colour will be drawn as one. *Would be wrong if*
   it took a careless edit, not the sentinel, to cause it.

## What changed, and what is still unknown

- `CalUi::keyboard_cover` holds the keyboard's height from a press until its
  release; the harness has a keyboard (`HORMIGA_SIM_KEYBOARD=<dp>`). With the
  hold removed, one tap on Save wrote nothing in the harness; with it, one tap
  saves.
- `CalUi::pin_sideways` makes the Calendar's body and hours unable to scroll
  sideways, and `probe` reports any window that still can.
- An outlined chip with no colour is drawn in the text colour.
- Unknown: what the author's sideways swipe was. Other phone screens outside
  the Calendar have not been probed, and the harness does not yet run with a
  keyboard by default.
