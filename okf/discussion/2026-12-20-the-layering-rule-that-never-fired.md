---
type: Discussion
title: The layering rule that never fired
description: "From 2026-09-24 to 2026-12-20, tools/check_layering.py's rule that the phone front-end may not reach desktop panels (ui/) could not fail: its patterns were written with the opening quote of an include, and they were matched against the include's path with the quotes already stripped. In 0.7.0 a phone screen included a ui/ header and the check said 'layering ok'. Found on 2026-12-20 while adding another such include on purpose. Hypotheses on how a check stayed green for three months by being unable to be red."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-20T00:00:00Z
---

# The layering rule that never fired (2026-12-20)

## What happened

`tools/check_layering.py` keeps folders from reaching into each other. One of
its rules (2026-09-24, when `src/phone/` began) says the phone draws its own
screens and may not include a desktop panel: `'phone': ([r'"ui/', ...])`. The
pattern carries the opening quote, as the source spells `#include "ui/...`.
But the checker first takes the path out of the include with a regular
expression that drops the quotes, and matched the patterns against that bare
path. `"ui/` never matches `ui/avatar_draw.hpp`. The same was true of every
quoted pattern in that table, for every folder.

In 0.7.0 (2026-12-19) the phone's Sharing screen included `ui/avatar_draw.hpp`
to draw a station as a box, and the check said *layering ok*. On 2026-12-20 the
plaza's square was about to include the same header; reading the rule to see
why the first one had passed showed that nothing could fail it.

It was fixed the same day: the patterns are matched against the include with
its quote put back, the one include it had let through moved with its header
(`ui/avatar_draw.hpp` is now `app/avatar_draw.hpp`, which both front-ends may
reach), and the check is green again for a reason.

The other half of the checker (`ALLOWED`, which compares the include's first
folder) never had the problem, which is why most of the layering held.

## Why we think it happened (hypotheses)

1. **A check that has never failed has never been tested.** The rule was
   written, the build passed, and passing was read as the rule holding. Nobody
   wrote the include it forbids to watch it fail. A rule earns trust the first
   time it turns something red; this one never had the chance.
2. **Two parsers, written apart.** The patterns were written as the source
   looks; the extraction that feeds them was written as a regular expression
   that keeps only what is inside the quotes. Each is right alone. The bug is in
   the seam between them, and a seam inside one forty-line script is easy to
   read past.
3. **The green was also the expected answer.** For three months the phone did
   not include `ui/`, so "layering ok" was true, and a true answer from a broken
   check looks the same as one from a working check. The day it mattered was
   the first day the answer was false.
4. **The 0.7.0 include was made in good faith**, by an agent who ran the check,
   saw it pass, and took that as leave. A check that cannot fail turns into
   permission.

## What we do now

A new rule in a lint gets one deliberate violation before it is trusted: write
the forbidden thing, watch it fail, take it out. The layering check now says,
beside its matching, why the quote is put back.
