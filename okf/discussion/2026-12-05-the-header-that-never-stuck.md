---
type: Discussion
title: The header that never stuck
description: "Every published site's header, section bar and facet bar was written to stay at the top of the screen, and none ever did: one line from 0.1 made the body a scroll container. Found three months later, only because a pinned row drew a blank screen. Hypotheses on why nobody saw it, and the same day's two smaller misses of the same kind."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-05T00:00:00Z
---

# The header that never stuck (2026-12-05)

## What happened

- The first commit (0.1, 2026-09-01) had both `.site-head{position:sticky;top:0}`
  and `html,body{max-width:100%;overflow-x:hidden}`, "so the page never scrolls
  sideways". `hidden` on both elements makes the browser give html's value to
  the viewport and keep body's for body. Body becomes a scroll container that
  never scrolls, and a sticky element sticks to its nearest scroll container. So
  the header scrolled away with the page.
- Later work kept writing against the sticky header: the section bar, the
  gallery's facet bar and the scroll-to-top all assumed it. None of them stuck
  either.
- It was found on 2026-12-05, when the new `pin` row (a sticky frame that slides
  sideways) drew a blank screen in a headless browser, and `getBoundingClientRect`
  showed the sticky element leaving the top. The fix is one line:
  `overflow-x:clip` where the browser has it. It cuts the same overflow and makes
  no scroll container.

## Hypotheses

1. **Every check was a full-page screenshot.** A screenshot of the whole page is
   taken with nothing scrolled, and a sticky element looks the same there whether
   or not it sticks. *Fits* every check in the log before this day. *Wrong if* a
   check that scrolled and then looked was ever run on a site.
2. **A missing feature makes no error.** A header that scrolls away is an
   ordinary website. Nothing on the page looked broken, so nobody would think to
   check it. *Fits* the author never mentioning it. *Wrong if* a reader or the
   author had noticed and assumed it was meant that way.
3. **The line was a fix, and a fix is not reread.** `overflow-x:hidden` stopped a
   real bug (a wide block pushing the page sideways on a phone). It was written
   once and then trusted. Each later sticky element was tested on its own terms,
   never against that line. *Wrong if* the line came after the header.

## The same day, the same kind

Two smaller misses were found the same way, by loading the page and asking it
questions:

- **The wipe that hid the paw.** The `clip` entrance clipped the element the
  scroll observer watches. Chrome counts an element's own `clip-path` when it
  decides whether the element is on screen, so a block clipped to nothing never
  counted as visible and never appeared. The wipe now runs one element inside.
- **The image with no size.** A lazily loaded picture with no `width`/`height` is
  0 pixels tall until it loads. Under a clip it never counted as on screen, so it
  never loaded. The renderer now writes every staged image's own size
  (`site_image_size`).
- **The shadow cut square.** After the wipe, every revealed block kept
  `clip-path:inset(0)`, which cut a picture's drop shadow off at its box: a faint
  rectangle around every cut-out. A block that has arrived is no longer clipped,
  and the wipe's window is wider than any shadow.

## What changed

- `overflow-x:clip` under `@supports`. Older browsers keep `hidden`, and their
  headers still scroll away, as before.
- `tools/web_probe.py --shots` captures one screen at a time while scrolling,
  so motion and sticky elements are seen as a reader sees them. A full-page
  capture also makes `vh` as tall as the page.
- "Looks right in a screenshot" is no longer enough for anything that moves,
  sticks or loads late. The probe has to scroll to it.

## Still unknown

Whether a deployed site's readers ever noticed. Firefox and Safari were not
tested. The two lines are standard CSS and should behave the same there, but
nobody has checked that.
