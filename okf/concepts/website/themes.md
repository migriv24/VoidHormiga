---
type: Concept
title: Website themes — presets, tokens, and a document's own theme
description: "How a Hormiga website looks: the theme keys, the seven presets (Clean, Soft, Bold, Editorial, Glass, Studio, Hub), the tokens the renderer computes (contrast, card and rule colours from the ground), a document wearing its own theme with <doc>:theme.* keys, fonts, custom.css, and the CSS-math bug that hid every fluid type size until 2026-11-18."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Themes

A theme is **config**: `theme.*` keys, set with `config set` (logged and
replayable) or from the Style tab. The renderer turns them into CSS custom
properties, and `style.css` reads only those.

## The keys

| key | values |
|---|---|
| `theme.accent`, `theme.accent2` | hex. `accent_lite`/`accent_dark` are derived unless set |
| `theme.bg`, `theme.ink` | the page ground and text |
| `theme.preset` | 0 clean, 1 soft, 2 bold, 3 editorial, 4 glass, **5 studio, 6 hub** |
| `theme.font`, `theme.bodyfont` | 0 Inter, 1 Source Serif, 2 Space Grotesk, 3 system, 4 Georgia, 5 mono |
| `theme.font_custom` | the organization's own family; its `.woff2` files go in `fonts/` beside the database |
| `theme.scale` | type scale 0-4 |
| `theme.radius` | corners 0-4 |
| `theme.texture` | 0 none, 1 dots, 2 grid, 3 hatch |
| `theme.dark` | 1 = follow the visitor's dark mode |
| `theme.contrast` | 0 off, 1 AA, 2 AAA: the floor the renderer walks colours to |
| `theme.banner_filter`, `theme.banner_dim` | the treatment and scrim over a photo behind text |
| `theme.grid_gap`, `theme.grid_even` | spacing step; equal-height cards per row |
| `theme.icons` | icons beside facts (also decides the phone menu's icon) |
| `theme.motion` | 0 still, **1 gentle** (default), 2 expressive: how much the site moves, and whether pages cross-fade ([motion](/concepts/website/motion.md), 2026-12-05) |
| `theme.cursor` | 0 the visitor's pointer, 1 dot, 2 ring, 3 blend: a companion that trails the mouse on a computer |

## A document can wear its own theme (2026-11-18)

**`config set <document>:theme.<key> <value>` wins for that document**, and any
key it does not state falls through to the organization's `theme.<key>`. The
same keys, the same `config` verb, nothing new to learn. It exists because the
theme was one per database, so a database could not hold a community hub and a
studio portfolio at once, and the cat colony could not test more than one
template.

The Style tab still edits the organization's keys. When the open document
has its own, the tab says so, so an edit there does not seem to do nothing.
Editing a document's own keys from the Style tab is on the
[roadmap](/concepts/website/roadmap.md). Until then they are `config` lines.

## The presets

Each is a body class (`body.<name>`) over the same tokens.

- **Clean**: cards and soft shadows. The default.
- **Soft**: neumorphic.
- **Bold**: hard edges, huge uppercase headings, an accent offset shadow.
- **Editorial**: print-like hairlines and no card shadows.
- **Glass**: frosted cards.
- **Studio** (2026-11-18): for a portfolio, a studio, an artist. Giant tight
  headings (up to ~7rem) with a gradient on the hero title, full-width
  hairlines under section headings, bordered cards that lift and glow in the
  accent on hover, pill buttons with an arrow, big stats. Pair it with a dark
  `theme.bg`. Learned from a design agency's site the author named, which is
  not copied.
- **Hub** (2026-11-18): for an outreach organization, a library, a parents'
  network. Big soft corners, a hand-drawn wavy underline under each heading
  (in `accent2`), a hero with soft colour blooms, event cards with a thick top
  rule in the event's colour, a facet bar in the dark accent. Learned from a
  regional family hub's site, which is not copied.

## What the renderer computes

`src/render/theme.cpp`, host-side, so the page decides nothing:

- **Contrast**: the text colour on every generated background (`--on-accent`
  and friends) by WCAG luminance, walked to the `contrast` floor.
- **`--muted` and `--prose`** are rescued against the actual ground.
- **`--card` and `--line` follow the ground** (2026-11-18). They were `#fff`
  and a cream grey whatever the background, so a dark-ground site with
  `theme.dark 0` put light text on white cards. A dark ground now gets cards a
  shade lighter than itself.
- The dark variant (`theme.dark 1`) re-derives the same tokens for the
  visitor's dark mode.

## Fonts and the operator's own CSS

The vendored faces ship in `site/fonts/`, with no CDN. The organization's own
are staged from `fonts/` beside the database (`mandali-700.woff2`: the weight
is read from the name). A `custom.css` beside the database is linked after the
built stylesheet, for the two lines a theme cannot express. Deleting it turns
it off.

## The CSS-math lesson (2026-11-18)

`clamp(2.1rem,1.2rem+3.6vw,4rem)` is **invalid CSS**: `+` and `-` inside
`calc()`/`clamp()` need spaces around them, and a browser drops the whole
declaration without a word. Every fluid size in `style.css` was written that
way, so **every Hormiga website since the first rendered its headings at the
browser's default size**, and the Bold and Studio presets looked like Clean.
It was found by screenshotting the Studio template and measuring the computed
`h1` size (32px). Fixed in fourteen declarations and pinned by a smoke check.
See the [discussion](/discussion/2026-11-18-the-size-nobody-saw.md).
