---
type: Concept
title: Motion and interaction
description: "How a Hormiga website moves: the site-wide motion level, a block's entrance, a heading's text preset, loops, hovers, reactions between blocks, parallax and pointer depth, count-up numbers, the pointer companion and page cross-fades. Words decided by the renderer, reacted to by the script, and none of it for a visitor who asks for less."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-05T00:00:00Z
---

# Motion and interaction

**Since 2026-12-05 a website can move, and its blocks can answer each other.**
A design client asked what a studio-grade site needs. A store client wants a
"very professional" site with a lot of visuals. The author asked for
"animations, reactions to each other (like live reactions between them
somehow)". This page is the vocabulary that came out of that, and the rules it
keeps. Layers (pictures stacked in one frame) are on
[their own page](/concepts/website/layers.md).

## The rules

1. **The renderer decides, the script reacts.** Every effect is a *word* the
   renderer writes into the markup (`data-motion="words"`,
   `data-loop="float"`, `data-reaction="jump"`). The words come from one list,
   `src/render/web_motion.hpp`. A field holding anything else is dropped and
   the render log says so. Nothing a field holds reaches the page as written.
   Numbers are clamped, and lengths are checked against a short list of units
   (`css_length`).
2. **The page is complete without the script.** Every heading's sentence,
   every count's final number and every layer's place are in the HTML.
   `<noscript>` shows each one at its final state.
3. **Less motion means none.** A visitor whose system asks for reduced motion
   gets no entrances, loops, parallax, pointer effects, count-ups, rotating
   words or background video, and a pinned row becomes a swipeable track.
   `theme.motion 0` does the same for everyone (`body.still`).
4. **A moving heading is still one sentence.** A split heading carries
   `aria-label` with the whole sentence, and its pieces are `aria-hidden`.
   Anywhere that is not the heading itself (`<title>`, `og:title`, the section
   bar, an email) prints it with the marks removed (`plain()`).
5. **The element that is watched never moves out of sight.** The script
   watches the outer wrapper to learn when a block scrolls into view, and
   Chrome counts that element's own `clip-path`. So the wipe (`clip`) runs one
   element inside, and its window reaches 140px past the block, so it does
   not cut a picture's drop shadow off square. Once a block has arrived,
   nothing clips it.
6. **A block with nothing that moves is not wrapped.** A site that sets none
   of this renders byte for byte as before.
7. **Everything is a command.** Every control in the Builder writes these
   fields with `set`, so a hand-made motion replays headless like any other
   edit.

## The site's level: `theme.motion`

| value | what moves |
|---|---|
| `0` Still | nothing: every entrance and loop is off, even ones a block asked for |
| `1` Gentle (default) | blocks fade up as they scroll in; pages cross-fade |
| `2` Expressive | every kind of block gets its own entrance: a hero's words rise, a section header slides in line by line, numbers count up, pictures wipe in, a quote comes into focus |

At `1` and `2`, pages cross-fade into each other with the browser's own view
transitions (`@view-transition`, CSS only). It is off under reduced motion.

`theme.cursor` adds a companion that trails the mouse on a computer:
`1` a dot, `2` a ring, `3` a blending disc. It is never shown on a touch screen
or under reduced motion. It grows over anything that can be pressed. Both keys
are on the Style tab's Layout page and can be a document's own
(`<doc>:theme.motion`).

## A block's fields

Every block carries these. They are hidden from the generic inspector and
edited in the Builder's **Motion & interaction** section
(`src/ui/builder_motion.cpp`).

| field | words | what it does |
|---|---|---|
| `motion` | `none fade-up fade scale clip blur slide-left slide-right rise flip` | how the block arrives as it scrolls in (blank = the site's level decides) |
| `motion` (headed blocks) | `words letters lines rotate-words scramble typewriter highlight underline-draw gradient-sweep weight-wave` | a **text preset**: the heading itself moves (below) |
| `motion_delay` | 0–10000 ms | waits before arriving |
| `motion_stagger` | 0–2000 ms | its cards, tiles or words arrive one after another; on the first block of a row, the row's blocks do too |
| `loop` | `float bob sway spin spin-fast pulse breathe wiggle drift bounce` | keeps moving once it has arrived |
| `hover` | `lift grow tilt glow spotlight magnetic` | answers the pointer |
| `react_to` | a block on the same page | the block whose touch this one answers |
| `react_on` | `hover click view` | hovered or focused; clicked (toggles); scrolled into view (once) |
| `reaction` | `lift jump grow shrink spin flip tilt shake pulse glow show hide fly color` | what it does then |
| `parallax` | −2…2 | moves at its own speed as the page scrolls |
| `depth` | 0…3 | drifts toward the pointer; layers given different amounts read as depth |
| `blend` | `multiply screen overlay soft-light darken lighten difference luminosity` | how it mixes with what is beneath |

### Text presets

A text preset needs a heading. Hero, section header, narrative, image + text,
feature and quote have one. On any other block it falls back to `fade-up`, and
the render log says so. Two presets read marks in the text:

- `rotate-words`: `Small things, [made well / chosen well]`. The slot cycles
  through the options and keeps the width of the widest. Everywhere else
  prints the first option.
- `highlight`: `Find your *shelf*`. A marker sweeps under the starred words, or
  under the whole heading if none are starred.

Splitting is done by the renderer, in whole UTF-8 characters, so an accented
letter is never cut in half. The script only numbers the lines for `lines`,
because which line a word lands on depends on the width.

### Reactions: blocks that answer each other

A block names another with `react_to`. When that block is touched (`react_on`),
this one does its `reaction`. `jump`, `shake` and `pulse` play again on every
touch. The others hold while the trigger is hovered, or toggle on each click.
Example from the Storefront template: hovering *Plan a visit* makes the cat
symbol jump and the map pin appear. A `react_to` that names a block not on the
page is reported in the render log and dropped. The inspector lists, under
each block, which others react to it, so nobody deletes a trigger by surprise.

## Other moving parts

- **Count-up.** A `stat` with `count on` (or `auto` at level 2) counts up to
  its number as it scrolls in. The number is parsed by the renderer
  (`parse_count`: `1,200+`, `$4.5k`, `4.9`); one it cannot read (`24/7`) does
  not count. The final text is in the HTML.
- **Hero.** `video_bg` is a silent looping video behind the hero, with the
  banner image as its poster. `image_motion` gives the photo a slow `zoom`
  (Ken Burns) or `pan`. `parallax` on a hero moves its photo, not the block.
- **Bands.** `band_video`, `band_drift` and `band_speed` do the same for a
  row's background ([layers](/concepts/website/layers.md)).
- **Background video** never plays under reduced motion or Save-Data, and
  pauses off screen.
- **Reading progress.** A thin bar along the top on any page with a section
  bar.

## In an email

An email does not move. The newsletter prints a text-preset heading as its
sentence. It draws a `picture` as an image with its caption, an `icon` as the
curated list's emoji and its words, and a `stat` as its final number. Every
motion field is web-only, by physics (`tools/lint_glyph_fields.py` EXEMPT).

## Where the code is

- `src/render/web_motion.hpp`: the vocabulary, the defaults per level, the
  splitter, `plain()`, `parse_count`, `css_length`.
- `src/render/web_layers.cpp`: the wrapper (`fx_open`), the reaction targets,
  bands and row layouts.
- `src/render/web/style.css` (section *MOTION, INTERACTION AND LAYERS*) and
  `app.js` (the last block): the effects. Both are embedded at build time.
- `src/ui/builder_motion.cpp`: the Builder's controls. `src/ui/style.cpp`:
  `theme.motion`, `theme.cursor`.
- `tests/web_smoke.cpp`: the label, the escaping, UTF-8 splitting, `plain`,
  `parse_count`, `css_length`.
- `tools/web_probe.py`: loads a rendered page in headless Chrome and asks it
  questions, or with `--shots` takes one screen at a time while scrolling. A
  motion that "looks right" in a full-page screenshot has not been seen at all:
  nothing has scrolled, and `vh` is as tall as the page.
