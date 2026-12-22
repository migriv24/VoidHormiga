---
type: Guide
title: Building a website with Hormiga — the recipe for an agent
description: "Step by step, with commands: start from a template or a blank document, shape the data the blocks will read (consent, event facts, facet tags, image runes and their links), lay out pages and rows, give the document its own theme, render, look at it, and publish. The checks that catch what a grep cannot."
tags: [status:current, audience:agent, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Building a website: the recipe

For an agent driving `voidhormiga-cli` (or the console inside the app) on an
organization's database. Everything here is a logged dispatcher command, so a
site's construction is a transcript you can keep and replay.

## 0. Look before building

    voidhormiga-cli --describe            # every block and its fields
    voidhormiga-cli mantles               # which documents exist
    voidhormiga-cli effect query 'type:event AND date:future'   # what a block would show

`effect query` is the date-aware door. `ls --tag` cannot see `date:` predicates.

## 1. Start from a template, or from nothing

From a template (since 2026-12-22; before, a template could only be applied
from the app's window, and this step told an agent to replay it from the source):

    voidhormiga-cli --state <db> site templates
    voidhormiga-cli --state <db> site new "Org Site" --template community-hub

That makes a mantle (`org-site`) marked as a website, with the template's
pages, blocks and theme as the site's own (`org-site:theme.*`), and the home
hero titled with your title. `--template blank` (or none) is a home page with a
hero and a footer. Hormiga Pagina's **New website** does the same. The `site`
verbs are in [the builder](/concepts/website/builder-for-everyone.md); the raw
commands below still work, and are what those verbs compile to.

From nothing, by hand: `mantle new org-site`, `use org-site`,
`rune new document site-doc`, `set site-doc kind website` (without it the
Antfarm reads a site with no pages as a newsletter), then pages and blocks
(step 3).

## 2. Shape the data the blocks will read

A website shows the database. Most "the site looks empty" problems are data
problems, and the render log names them.

- **People and organizations need consent.** `tag <rune> +clearance:public`,
  plus `+clearance:contact` to release email and phone. Give them a
  `display_name`, a `role` and a `bio_en`/`bio_es`. Link people to their
  organization (`link <person> <org> --relation member-of`). The line prints
  only if the organization is public too.
- **Events**: `title_en`/`title_es`, `date` (ISO) or `days`, `start_time`,
  `end_time`, `venue`, `summary_en`/`summary_es`, and the three facts: `cost`
  (`Free`, `$5`), `ages` (`0-4`, `All ages`), `register` (a URL). Tag facets:
  `+region:north`, `+age:0-4`.
- **Photos are `image` runes** with a `path` to a file beside the database,
  `description_en`/`_es` and `alt_en`/`_es`, tags for the gallery's chips, and
  links: to the event it was taken at (an album) and to the people in it
  (named only if they consent).
- Check: `effect query '<the block query>'` returns what you expect.

## 3. Pages and rows

One command per line, in a `--script` file:

    rune new page home
    set home slug home
    set home title_en Home
    set home title_es Inicio
    set home order 0
    rune new page events
    set events slug events
    set events title_en Activities
    set events order 1

A block belongs to a page (`page`, empty = home) and a row (`row`). Blocks on
one row sit side by side by `span` (twelfths):

    rune new feature f1
    set f1 row 1
    set f1 col 0
    set f1 span 4
    set f1 icon calendar
    set f1 heading_en 'Find an activity'
    set f1 target events

A common page shape: hero, three features, a section header, a query-backed
block, a full-bleed band (`band_bg tint`, `band_full 1`) with a call to
action, footer. Three or more `section_header`s give the page its sticky
section bar. See [blocks](/concepts/website/blocks.md) for every block.

**Layers, motion and reactions** (since 2026-12-05). A row can be one frame of
layers. Its first block sets `band_layout stack`, and each block is placed in
percent of the frame:

    set win band_layout stack
    set win band_height 80vh
    rune new picture shot
    set shot row 1
    set shot image assets/product.png    # a transparent cut-out
    set shot layer_x 55
    set shot layer_y 10
    set shot layer_w 35
    set shot loop float
    set shot depth 1
    rune new icon spark
    set spark row 1
    set spark icon sparkles
    set spark react_to buy               # jumps when the `buy` link is hovered
    set spark reaction jump

Headings move with a text preset (`set h motion words`; `[a / b]` for
`rotate-words`, `*x*` for `highlight`), stats count up (`count on`), and
`theme.motion 2` gives every block its own entrance. Any `:name:` from the
Lucide set in text draws a symbol. Words outside the lists are dropped and the
log says so. See [motion](/concepts/website/motion.md) and
[layers](/concepts/website/layers.md). **Check motion with a browser that
moves**: `tools/web_probe.py` runs a script in the page and returns what it
measured, and a screenshot needs `--virtual-time-budget` to let entrances
finish.

## 4. The theme, for this document

    config set org-site:theme.preset 6        # hub
    config set org-site:theme.accent '#6b2fa0'
    config set org-site:theme.accent2 '#f2a900'
    config set org-site:theme.bg '#fbf8f3'
    config set org-site:theme.ink '#24212b'
    config set org-site:theme.motion 2         # 0 still, 1 gentle, 2 expressive

Without the `org-site:` prefix it is the organization's theme, shared by every
document. See [themes](/concepts/website/themes.md).

## 5. Render, read the log, look at it

    voidhormiga-cli --allow-effects=render-site effect render-site org-site

No language argument builds every language. **Read the log**: withheld
directory entries, images with no file on this machine, a facet no event
carries, untranslated text with a ready-made script
(`effect translation-report es`), stale fliers.

Then **look**. Screenshot the pages:

    chrome --headless=new --hide-scrollbars --window-size=1280,3000 --screenshot=home.png file:///…/site/index-en.html
    chrome --headless=new --window-size=512,3000 --screenshot=phone.png file:///…/site/index-en.html

(Headless Chrome will not make a viewport narrower than about 500px: a
`--window-size=400` screenshot is a 512px page cropped, and looks cut off when
it is not. 512 is under every phone breakpoint in the stylesheet, so it shows
the phone layout.)

Things only a picture shows: white text on white, a card that is a hole, a row
that stacks wrong, a heading at the wrong size.

## 6. Publish

Through the Antfarm (since 2026-12-22, one step):

    voidhormiga-cli --state <db> site connect org-site [--to <web-domain>]
    voidhormiga-cli --state <db> --allow-effects=farm-preview site preview org-site
    voidhormiga-cli --state <db> --allow-effects=farm-publish site publish org-site

`site connect` gives the site its Antfarm node, its data, the local preview and
the web domain, each through `farm plug`'s checks, and says what is missing (a
web domain and its key: `guide antfarm`). The Publish tab and `effect
deploy-site` still work. A deploy is a one-way door: say so to the person
before you take it.

## Checklist

`site check <site>` reads most of this off the model (and exits 1 on a warning);
the screenshots it cannot take.

- [ ] every page has a hero and a footer; the home hero's title is the site's name
- [ ] every visible string has `_en` and `_es`
- [ ] people and organizations shown carry `clearance:public`, deliberately
- [ ] "coming up" grids use `date:future`; past events have no Register button (automatic)
- [ ] images have `alt` text
- [ ] rendered with no warnings you cannot explain
- [ ] screenshots at desktop and phone width look right
