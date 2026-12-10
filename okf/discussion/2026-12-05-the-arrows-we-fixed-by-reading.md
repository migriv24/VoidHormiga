---
type: Discussion
title: The arrows we fixed by reading
description: "The directory carousel's arrows were declared fixed on 2026-11-18 from reading the script, and on 2026-12-05 the author reported them not working. A headless browser that pressed them could not make them fail. Hypotheses on what the author saw, and why 'fixed' was claimed without anything pressing a button."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-05T00:00:00Z
---

# The arrows we fixed by reading (2026-12-05)

## What happened

- On 2026-11-18 the [roadmap](/concepts/website/roadmap.md) recorded "Directory:
  working carousel arrows". The fix was a change to `app.js`, checked by
  reading it and by a screenshot. A screenshot shows that arrows exist. It
  cannot show what pressing one does.
- On 2026-12-05 the author, in passing: *"the left and right buttons on the
  carousel view for contacts don't work right now."*
- `tools/web_probe.py` was written that day to press them in headless Chrome
  over the DevTools protocol. On the cat colony's sites, at 1280 and 512 pixels
  wide, the arrows were the element under the pointer and every press moved
  the row (0 → 888, and 0 → 472 → 944 → 472). **The failure was not
  reproduced.**

## Hypotheses

1. **The live preview undid the press.** The app re-renders after every landed
   edit, and the preview reloads the page. A reload put every carousel back
   at its first card. An arrow pressed a moment before a re-render looks like
   it did nothing. *Fits* an author editing and checking at the same time.
   *Wrong if* the arrows fail in a deployed site, or in a preview with no edits
   happening.
2. **An arrow with nowhere to go looked pressable.** At either end of the row,
   or when every card already fits (three people on a wide screen), one or both
   arrows did nothing and looked exactly like arrows that work. *Wrong if* the
   failure was in the middle of a long row.
3. **Something we did not test**: another browser, a touch screen, a page
   whose directory is `live` and swaps its cards after load. *Not ruled out.*

## What changed

- The preview keeps the page's scroll and each carousel's position across a
  reload (`platform/preview_server.cpp`).
- An arrow that cannot move is disabled and dimmed, both arrows go when the
  row fits, and the state follows a live directory's swapped cards (`app.js`).
- `tools/web_probe.py` exists. A claim that something on a page *works* can now
  be checked by pressing it.

## Still unknown

Which hypothesis it was. The author can tell us where they saw it, and if it
recurs, a `web_probe.py` script for that page is the first thing to write.
