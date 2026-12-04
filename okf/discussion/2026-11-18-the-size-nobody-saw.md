---
type: Discussion
title: The size nobody saw
description: "Every fluid font size in the website's stylesheet was invalid CSS (no spaces around + inside clamp), so every Hormiga website since the first rendered its headings at the browser default, and the bold presets looked plain. Found on 2026-11-18 by screenshotting a template and measuring one computed size. Hypotheses on why months of tests and field reports missed it."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-11-18T00:00:00Z
---

# The size nobody saw (2026-11-18)

## What happened

- `src/render/web/style.css` wrote its fluid sizes as
  `clamp(2.1rem,1.2rem+3.6vw,4rem)`. Inside `calc()`/`clamp()`, `+` and `-`
  must have spaces around them. Without them the value is invalid and the
  browser **drops the whole declaration**, with no error anywhere.
- Fourteen declarations: the `h1`, section headings, stat numbers, the bold
  preset's `h1`, pull-quotes, and others. Every one fell back to an earlier
  rule or to the browser default (`h1` at 32px).
- It was found while building the Studio template: the screenshot showed a
  "giant" headline at ordinary size. Measuring the computed `font-size` in
  headless Chrome gave 32px, and the rule was there in the file.
- It had been this way since the stylesheet was written. The Bold preset's
  "huge uppercase" headings were never huge.

## Hypotheses

1. **Every check read the output as text.** The smoke tests grep the HTML and
   CSS for what should be there, and the rule *was* there. A grep cannot know
   the browser threw it away. *Would be wrong if* an earlier check had loaded
   a page in a browser and measured anything. None did.
2. **The failure looked like a design choice.** Headings at 32px look like a
   restrained theme, not a broken one. A missing image is obviously a bug; a
   heading 40% smaller than intended is not. The field reports covered
   leaking URLs, contrast and missing fields, all things that look wrong.
3. **The stylesheet was a C++ string literal until 2026-08-20.** Without a CSS
   editor or linter, nothing underlines an invalid value. When it moved to a
   real `.css` file, no CSS validator was added.
4. **Templates force a design to be seen at its extremes.** Studio exists to
   have giant type, so a small one was obvious. Only the extreme preset made
   the default's failure visible.

## What changed

- The fourteen declarations were fixed. A smoke check pins one, and a grep in
  the review found none left in `style.css` or the computed half in
  `theme.cpp`.
- [The website's index](/concepts/website/index.md) and
  [recipe](/concepts/website/recipe.md) now say: **render, then screenshot**,
  because a grep cannot tell you a card is white on white.
- The same session found a second instance of hypothesis 1: on a dark ground
  with the dark-mode switch off, cards were still `#fff`. Only the screenshot
  showed it.

## Still unknown

- Whether a CSS validator belongs in CI (it would be a vendored tool, or a
  small checker for this one class of mistake), or whether a screenshot-diff
  check is the better net. The second catches more, and costs a browser in
  CI.
