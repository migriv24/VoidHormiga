---
type: Discussion
title: The focus that ate the tap
description: "Two touch bugs in Hormiga Calendar 0.5.1, found while building round two on the desktop playing a phone: a window focused every frame swallowed taps on everything behind it, and a text field a few pixels too wide turned every row swipe into a sideways scroll. Hypotheses on why neither was caught before shipping."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-04T00:00:00Z
---

# The focus that ate the tap (2026-12-04)

## What happened

- **The drawer focused itself every frame.** Calendar's drawer called
  `ImGui::SetNextWindowFocus()` each frame it was open. In Dear ImGui, focusing
  a window clears the active item of every other window, so a press that began
  on the scrim (to close the drawer) never completed as a click. The new quick
  sheet copied the same line and showed the bug: a tap outside it did nothing,
  and its title field lost the keyboard. Fixed by focusing once, when it opens.
- **The quick-add field was wider than its row.** Tasks' quick-add input took
  the row's width minus its button but not minus the item spacing between them,
  so the content was a few pixels wider than the window. The window became
  horizontally scrollable, and Void Maiz's touch gate, which gives a moving
  finger to a window that can scroll on that axis, scrolled the whole list
  sideways instead of revealing a row's swipe actions. Fixed in Calendar's
  Tasks; the full app's `phone_tasks.cpp` has the same arithmetic.

Both were in 0.5.1. Both were found by driving the desktop build as a phone
with the harness, while building something else on top of them.

## Hypotheses

1. **0.5.1 was tested by looking, not by touching.** Its checks were
   screenshots of each view and scripted taps on buttons that were known to
   work. Nobody scripted "tap outside to close" or "swipe a row", because those
   were not new in 0.5.1. *Would be wrong if* the 0.5.1 transcripts show such
   a script passing. If this is right, a short list of gestures every
   phone screen must survive (tap the scrim, swipe a row, scroll a list, Back)
   is worth running before each release, not only the new feature's.
2. **ImGui's focus rule is invisible on a desktop.** With a mouse, a click on
   another window usually lands anyway, because the focus change and the click
   happen in an order that hides it; with the touch gate's delayed press it does
   not. A bug that only shows under the gate's timing reads as "the phone is
   flaky". *Would be wrong if* the same scrim tap fails with a plain mouse
   click on the desktop build.
3. **A few pixels of overflow is not something anyone sees.** The list did not
   look wider; only a gesture revealed it. Nothing asserts that a phone screen's
   content fits its width. *A possible check:* in the harness, fail a screen
   whose window has `ScrollMax.x > 0` when it was not meant to scroll sideways.
4. **Copying a working pattern copies its bug.** The sheet copied the drawer's
   focus line because the drawer "worked". The drawer worked only because
   nobody tapped its scrim in a test. *Would be wrong if* the line had been
   written fresh for the sheet.

## What changed, and what is still unknown

- Focus is taken once, on opening, in the drawer, the quick sheet and the edit
  sheet. Calendar's quick-add width subtracts the spacing.
- Unknown: whether other phone screens focus every frame (`grep
  SetNextWindowFocus src/phone` is the place to start), and whether any other
  screen overflows by a few pixels. Neither has been checked.
