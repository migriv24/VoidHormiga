---
type: Concept
title: Website templates — Community Hub, Studio, Spotlight
description: "What a website template is (a named transcript of generic blocks, generic queries, and a theme), the three built in on 2026-11-18, how the cat colony builds one site per template to test every feature, how to make a new template, and where a template ends and an intentional, one-off design begins."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Templates

The author: *"We have email templates, we should work on website templates as
well … we should have a variety of templates, and we should be able to test
them with our cat database."* And the constraint, in their words: a template
must be *"advanced enough to be a template, but easy enough such that it can
apply to many other situations."*

## What a template is

**A named transcript**: dispatcher commands that build a document's pages and
blocks, plus a theme. Applying one from the Builder (Templates…) clears the
current document and replays it as **one undoable batch**. Saving a document
as a template writes the same shape to `templates/<name>.json`.

A template is three things, kept apart so it can travel:

1. **A layout of generic blocks.** No block exists for one template.
2. **Generic queries.** They ask for kinds (`type:event AND date:future`,
   `type:image`, `type:contact`), never for one organization's tags. The site
   is live on any database the moment it is applied, with every page
   populated from whatever the database already holds.
3. **A theme**: a preset and colours. From the Builder it becomes the
   organization's theme. A seed can write it as the document's own instead
   (`<doc>:theme.*`, see [themes](/concepts/website/themes.md)).

The website templates live in `src/domain/site_templates.hpp`, written as rows
of blocks (`Build::block(glyph, name, page, row, fields, col, span)`) so a
template reads as a layout. `templates.hpp` lists them beside the newsletter
templates.

## The four

### Community Hub (preset Hub)

A friendly front door with a real calendar. Five pages:

- **Home**: a hero; three feature cards (find an activity, see the photos,
  meet the network); "Coming up" (6 cards, three across); a photo carousel; a
  tinted full-bleed "stay in the loop" band with a button.
- **Activities**: the [community calendar](/concepts/website/events.md) with
  region/age/free facets and Show more, the month widget, and past activities
  (no Register buttons on them).
- **Photos**: the [gallery](/concepts/website/gallery.md), albums by event.
- **About**: mission, what we do (three tinted feature cards), by the numbers
  (three stats), questions (FAQ). Four sections, so it gets the sticky
  section bar.
- **Our network**: organizations as a list, people as a card wall.

### Studio (preset Studio)

A dark portfolio where the site is the work. Index, Work, Studio:

- a giant gradient headline; a slow outline marquee of capabilities; "Selected
  work" as a gallery (rows/grid) with the viewer; three plain feature cards;
  three big stats; two large quotes; a small reversed marquee of clients; a
  FAQ; a full-bleed accent call-to-action band.
- Work: every image, albums by event. Studio: about, the team as a carousel,
  where to find us.

### Spotlight (preset Bold, dark ground)

One subject told in pictures. Home, Journal, Calendar:

- a portrait hero over a banner; a fast small ticker; a first-person
  statement; two alternating photo-and-words sections; a "hall of fame"
  gallery grid; two big doors (a bold card and a tinted one); "next up"; the
  crew as a carousel.
- Journal: every photo, feed-first, grouped by month. Calendar: the month
  widget and every date with a Free-only switch.

### Storefront (preset Clean, warm ground; 2026-12-05)

A shop that looks like one, and the template that uses the
[motion](/concepts/website/motion.md) and [layer](/concepts/website/layers.md)
vocabulary on purpose. It was written for a store client who wants a very
professional site with a lot of visuals. Three pages:

- **Home**
  - a layered front window: a rotating-words heading, a button that drifts
    toward the pointer, a shape, two product cut-outs and a sparkle, each
    floating at its own depth;
  - a ticker;
  - four promises as symbols that arrive one by one;
  - a pinned shelf of departments that slides sideways;
  - three numbers that count up on an accent band;
  - a sticky deck of how the shop works;
  - a quote;
  - a "come say hello" band in layers whose cat symbol jumps, and whose map pin
    appears, when the button is hovered.
- **Shop**: the gallery and a FAQ.
- **Visit**: three facts as symbols and the calendar as a list.

`theme.motion 2`. **Every picture field is empty.** A template carries no assets,
so a store fills them with its own product shots. A picture with no file is not
drawn, which leaves the symbols and words standing on day one.

## The cat colony's four sites

`src/domain/cat_sites.hpp` gives the [Cat Colony](/concepts/projects/cat-dataset.md)
what a website needs to show every feature, then builds **`cat-hub`,
`cat-studio`, `cat-spotlight` and `cat-store`**, one per template, each with its own
theme. A fresh database gets them. An existing cat database can replay them:

    catgen --script cat-sites.txt
    voidhormiga-cli --script cat-sites.txt
    voidhormiga-cli --allow-effects=render-site effect render-site cat-hub

Exercised by them: monograms (two people with no photo), shortened links,
organization lines and a private organization that must not appear, consent
and contact consent, cost/ages/register/region/age on events, a season of
future events, fifty photos as image runes linked to their cats and some to
events (albums), the moving GIFs when `demo-assets/gifs/` is present, palettes
and colour chips, marquees, FAQs, feature cards, stats, quotes, bands, the
section bar, the calendar widget, carousels, three presets on one database.
`cat-store` adds layered transparent cut-outs (`demo-assets/shapes/`, drawn
for Hormiga), reactions, a deck, a pinned row and count-up numbers.

## Making a new template

1. Sketch the pages and, for each, its rows: which generic blocks, how wide.
2. Write it in `site_templates.hpp` with `Build`. Use generic queries and
   placeholder copy that says what goes there ("Tell your story here…"), in
   both languages.
3. Choose a theme: a preset and four colours. Check the contrast with a
   render, not by eye.
4. Add it to `site_templates::all()`, add a cat site for it in
   `cat_sites.hpp` with colony-specific copy, and render it.
5. **Screenshot it** at 1280 and 400 wide, with and without reduced motion.

## A template, or a design?

The author also named an athlete's personal site as *"an eventual goal …
quite advanced"*, and the agency site as one that *"should be advanced
enough to be a template as well"*. The difference is real.

- **A template** is a layout plus a theme that works on any data. Spotlight is
  the template-sized version of the athlete-site direction: one subject,
  big type, a ticker, photo-and-caption sequences, a hall of fame, two doors.
- **An intentional design** is one site's art direction: scroll-driven scenes,
  a horizontal-scrolling chapter, a helmet that swaps on hover, a cursor that
  reacts. These are not templates. They are **blocks and theme features not
  yet built**, and each would be built generically (a "scroll scene" band, a
  hover-swap on `image_grid`, a pinned horizontal row) so that one site's
  design becomes everyone's vocabulary. They are listed on the
  [roadmap](/concepts/website/roadmap.md) in that order.
