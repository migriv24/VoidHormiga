---
type: Index
title: The website
description: "Since 2026-11-18 the website is Hormiga's first output, not the newsletter's afterthought. What a Hormiga website is, the rules every part of it keeps, and where each feature is documented: chrome, blocks, the community calendar, the gallery, themes, templates, privacy, and the recipe an agent follows to build one."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# The website

**A Hormiga website is a static site built from the organization's data.**
`effect render-site` turns one document (a mantle of block runes) into
`site/`: one HTML file per page per language, one stylesheet, one script, the
fonts and the assets. Any static host can serve it. A deploy (the Publish tab,
or an Antfarm host) uploads that folder.

**Since 2026-11-18 the website matters more than the newsletter.** The author:
*"websites should be given special value and documentation in the OKF. they
are no longer an afterthought for newsletters, they are actually now a bit more
important than newsletters."* The newsletter came first, and turning email
blocks into web pages had become the website's bottleneck: every block was
designed for an inbox and then stretched to fit a page. From this folder on,
**website features are designed for the web first.** A block degrades to
something sensible in an email, and the email no longer decides what the block
can be.

## The rules every part keeps

1. **The model is the database; the site is a rendering of it.** Blocks are
   query-backed: an event grid asks for `type:event AND date:future` and is
   right on the day it is built. Nothing is copied into the page by hand.
   ([blocks & domains](/concepts/sections/blocks-and-domains.md))
2. **Progressive enhancement, always.** Everything is in the HTML when it is
   built. `app.js` only adds behaviour: filters, the viewer, Show more, the
   phone menu. With scripting off, every card, photo and answer is still on the
   page, and no control is shown that cannot work. CSS checks for `html.js`
   before hiding anything.
3. **The compute boundary.** The renderer works out the answers (contrast
   colours, a photo's palette, which events are free, chip counts) and writes
   them into the markup as data. The browser only reacts to them.
4. **The render seam is the privacy seam.** Consent tags decide who appears.
   A photo's location never leaves. Internal notes never reach a page. See
   [privacy](/concepts/website/privacy.md).
5. **No third party loads with the page.** Fonts are self-hosted, video is
   click-to-play, there is no CDN and no analytics. The interactive map is the
   one documented exception (it fetches tiles).
6. **Every block is generic.** No block exists for one template or one
   organization. A template is a layout of generic blocks plus a theme
   ([templates](/concepts/website/templates.md)).
7. **Bilingual by construction.** Every page is written in English and
   Spanish (`site_langs()`; the `site.languages` key is not read, and the
   render says so), with a language switch, `hreflang` links, and a
   render-log line counting what fell back to the other language.

## The folder

| page | what it covers |
|---|---|
| [chrome](/concepts/website/chrome.md) | the header that follows and condenses, the phone menu, the page's own section bar, back-to-top, the language switch, footer, 404, sitemap |
| [blocks](/concepts/website/blocks.md) | every block a website can hold, its fields, and what it does on a page and in an email |
| [events](/concepts/website/events.md) | the community calendar: cost, ages, registration, facet chips, Free-only, Show more, the month widget |
| [gallery](/concepts/website/gallery.md) | the photo gallery: views, the viewer, palettes, EXIF, albums, shareable links |
| [motion](/concepts/website/motion.md) | how a site moves: the motion level, entrances, moving headings, loops, hovers, reactions between blocks, depth, count-up, the pointer companion (2026-12-05) |
| [layers](/concepts/website/layers.md) | rows as layered frames of transparent pictures and symbols, decks and pinned rows, the picture and icon blocks, the whole symbol set, `:name:` in text (2026-12-05) |
| [themes](/concepts/website/themes.md) | presets (now including Studio and Hub), tokens, a document's own theme, fonts, `custom.css` |
| [templates](/concepts/website/templates.md) | Community Hub, Studio, Spotlight, Storefront; how a template is made; the cat colony's four test sites |
| [privacy](/concepts/website/privacy.md) | what a website may publish, and the mechanisms that hold it |
| [builder for everyone](/concepts/website/builder-for-everyone.md) | **since 2026-12-22**: Hormiga Pagina builds websites; every website-builder feature and where it is, what is missing, the `site` verbs for an agent, and how a site meets the Antfarm |
| [recipe](/concepts/website/recipe.md) | **for an agent building a website**: the commands, in order, and how to check the result |
| [roadmap](/concepts/website/roadmap.md) | what is built, what is next, and what is honestly not done |

## Where the code is

- `src/render/site.cpp`: the page shell (head, header, nav, section bar, the
  row driver, footer, sitemap, 404) and the older blocks.
- `src/render/web_blocks.hpp`: the context every newer block is written
  against. One file per family: `web_directory.cpp`, `web_events.cpp`,
  `web_gallery.cpp`, `web_extra.cpp` (marquee, FAQ, feature card),
  `web_layers.cpp` (picture, icon, the motion wrapper, bands and row layouts).
- `src/render/web_motion.hpp`: the motion vocabulary every renderer and the
  Builder read. `src/render/icon_codes.hpp`: `:name:` symbols in text.
- `src/ui/builder_motion.cpp`: the Builder's motion, reaction and layer controls.
- `src/render/web/style.css` and `app.js`: the stylesheet and script, real
  files embedded at build time. `src/render/theme.cpp` computes the theme's
  tokens.
- `src/domain/glyphs_blocks.hpp`: every block's fields, declared once. The
  Builder's palette, the inspector and `--describe` all read it.
- `src/domain/site_templates.hpp`: the website templates.
  `src/domain/cat_sites.hpp`: the cat colony's websites.

## How it is tested

- `tests/headless_smoke.sh` builds real sites and checks the output: consent,
  the organization line, carousels, facets, Show more, a past event's
  Register button, albums, the section bar, a document's own theme, CSS math.
- `tests/web_smoke.cpp` covers the pure pieces: short links, initials, "is it
  free", EXIF reading and GPS stripping, a moving heading's label and
  escaping, counts, lengths, `:name:` codes and the symbol table.
- `tools/golden_render.sh` hashes a fixture site. A change to the output is
  recaptured on purpose and recorded in the [log](/log.md).
- `tools/lint_glyph_fields.py`: every declared field is mentioned by every
  output that renders its block. Since 2026-11-18 this includes the block
  glyphs, which it had not read since they moved out of `seed.hpp`.
- `tools/web_probe.py` drives a page in headless Chrome (DevTools protocol)
  and returns what a script measured: press a button, scroll, read a
  scroll position. That is how the carousel arrows were checked.
- To look at a page: render it, then screenshot it with a headless browser
  (`chrome --headless=new --screenshot=… --window-size=1280,3000 file:///…`).
  A grep cannot tell you that a card is white text on white.
