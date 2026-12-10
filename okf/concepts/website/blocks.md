---
type: Concept
title: Website blocks — every block, on a page and in an inbox
description: "The catalog: every block a Hormiga website can hold, the fields that matter, what it does on a page, and what it becomes in the newsletter. Layout (rows, columns, spans, bands, link_to) first; then content, data, media, interactive. Includes the 2026-11-18 additions (gallery, marquee, faq, feature) and the directory's fixes."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Blocks

The source of truth for every field is `src/domain/glyphs_blocks.hpp`
(`voidhormiga-cli --describe` prints it). This page says what each block is
**for**, how it behaves on a page, and what the newsletter does with it.
`tools/lint_glyph_fields.py` holds both outputs to every declared field. A
field that is web-only by physics is exempted there, with its reason.

## Layout: what every block carries

| field | meaning |
|---|---|
| `page` | the page slug the block belongs to; empty = the home page |
| `row` | grid row on its page, 0 at the top. Blocks sharing a row sit side by side |
| `col` | order within the row (0-11) |
| `span` | width in twelfths (1-12). Three blocks of `span 4` = a three-up band |
| `link_to` | makes the whole block a link (page slug or URL) |
| `band_bg` | the row's background: `tint`, `accent`, `card`, `dark`, `gradient` (the row's first block decides) |
| `band_full` | `1` = edge to edge |
| `band_image` / `band_filter` | a photo behind the row, and its treatment |
| `band_layout` | the row as a grid (blank), `stack` (layers in one frame), `deck` (sticky), or `pin` (slides sideways); with `band_height`, `band_video`, `band_drift`, `band_speed`. See [layers](/concepts/website/layers.md) |
| `layer_x` `layer_y` `layer_w` `layer_z` | a block's place in a `stack` row, in percent of the frame |
| `motion` `motion_delay` `motion_stagger` `loop` `hover` `react_to` `react_on` `reaction` `parallax` `depth` `blend` | how it arrives, moves, answers the pointer and other blocks. See [motion](/concepts/website/motion.md) |

On a phone every row stacks into one column.

## Content

| block | on a page | in an email |
|---|---|---|
| `hero` | the page's banner: title, subtitle, optional `image` (background with a scrim; `image_motion zoom/pan`), `video_bg` (silent, looping, the image as poster) and `portrait` (round inset). The home hero's title is the site's name | a masthead |
| `section_header` | an `h2` with an anchor. Three or more on a page make the [section bar](/concepts/website/chrome.md) | a heading |
| `narrative` | prose with an optional `icon` and `heading`. Lines starting `-` or `1.` become lists, URLs become links, line breaks are kept | the same |
| `image_text` | a picture and its words side by side (`side left/right`) | stacked |
| `quote` | a pull-quote with attribution. Large and unitalicised in Studio | the same |
| `stat` | a big number and a label, an optional `icon`; `count on` counts up to it as it scrolls in (`auto` at `theme.motion 2`) | the number |
| `divider` | `line`, `dots`, `space`, or `bar` (coloured swatches from `colors`) | the same, **including `bar`** since 2026-11-18 |
| `link` | a button (`link_style button`) or a plain link (`text`) to a page slug or URL | a bulletproof button; `text` is a plain link since 2026-11-18 |
| **`feature`** (2026-11-18) | a card: `icon`, `heading`, `text`, and a link (`label` → `target`). `style card`/`plain`/`tint`/`bold`. Three on a row is the "what we do" band every community site has | a bordered card with a button |
| **`marquee`** (2026-11-18) | a line of words (`text`, one per line or separated by ` / `) or a strip of logos (`query` images) moving sideways in a seamless loop. `speed`, `direction`, `style solid/outline/accent/small`. Pauses on hover; stops and wraps for visitors who ask for less motion | the words on one centred line |
| **`faq`** (2026-11-18) | questions that open: `items` is entries separated by a blank line, first line the question. `Q:`/`A:` prefixes are accepted. `open none/first/all`. Real `<details>`, so no script is needed and screen readers and keyboards work | every question and answer |
| `footer` | the site footer (one per page; collected wherever it sits) | the sign-off |

## Data (query-backed)

A query is tags with `AND`/`OR`/`NOT`, plus the `date:` predicates
(`date:future`, `date:past`, `date:today`, `date:recurring`, `date:undated`).
Check one with `effect query '<expr>'`. Every data block respects Allomone's
`web-hide`.

| block | on a page | in an email |
|---|---|---|
| `event_grid` | **the community calendar**: see [events](/concepts/website/events.md). Cards with date, time, venue, ages, cost, a Free badge and a Register button; `facets` chips; `page_size` with Show more; `columns`, `sort`, `limit`, `detail` | cards with the same facts and a Register button |
| `event_feature` | one event, showcased over its flier or an image | the event card |
| `event_flier` | one event beside its flier (in the page's language) | the card and the flier, the named `flier` when one is set |
| `job_grid` | job postings; `deadline` makes `date:future` mean "still open" | the same |
| `image_grid` | a grid, masonry wall or carousel of images with a lightbox; `fit`, `columns` | a table of images (published URLs only) |
| **`gallery`** (2026-11-18) | **a page about photographs**: see [gallery](/concepts/website/gallery.md). Justified rows, a feed and a square grid; a viewer with an information panel; albums; tag and colour filters | the image grid it degrades to |
| `directory` | people or organizations who consented (see below) | names, roles and bios only |

### The directory (fixed and extended 2026-11-18)

`directory` lists contacts (`kind contact`), organizations, or a database's own
listed kind. **Only runes tagged `clearance:public` appear**, and
`clearance:contact` separately releases an email and a phone. The render logs
how many it withheld. `display card` (a wall), `list`, or `carousel`. `live on`
re-fetches a small fragment, so a contact change needs only that file
republished.

What changed on 2026-11-18, from the author and a field report:

- **The carousel's arrows work.** The script wired `.gallery.carousel` only, so
  a directory carousel drew arrows that did nothing. It now finds any
  `.carousel` track.
- **Long websites print short.** The text is `example.org/programs/…` (cut at a
  path boundary; the domain is never cut) and the full URL is the `href` and
  the tooltip.
- **No photo, no hole.** A monogram with the person's initials, in a colour
  stable for their name, keeps the card's shape so the name stays where a
  reader expects it.
- **The organization a person belongs to is printed**: any `member-of`,
  `works-at`, `works-for`, `staff-of`, `employed-by`, `part-of` or
  `volunteers-at` edge to an organization. **Only when that organization is
  itself `clearance:public`** (see [privacy](/concepts/website/privacy.md)).
- A phone number is a `tel:` link.
- `:name:` in any text draws that symbol inline (`Open :clock: 10-6`); see
  [layers](/concepts/website/layers.md#symbols).
- The card wall's container is no longer itself styled as a card. The display
  mode name used to become its CSS class, and `card` is the class that draws one.

## Media

| block | on a page | in an email |
|---|---|---|
| `video` | a poster and a play button. The YouTube/Vimeo iframe is created on click, never before | a poster and a "Watch" button |
| `audio` | the organization's own file in a native player, `preload="none"` | a link to the website |
| **`picture`** (2026-12-05) | one image as an object: a product shot, a transparent cut-out, a shape. `alt` (blank = decorative), `fit`, `shape`, `shadow`, `caption`. The building block of [layers](/concepts/website/layers.md) | the image at the cell's width and its caption |
| **`icon`** (2026-12-05) | one symbol from the whole Lucide set, `icon_size` `icon_style` `icon_color`, optional words under it | the curated emoji and the words |
| `download` | a button or card for a file; several on a row with `platform` become a platform set (the visitor's computer is moved first, none hidden) | a link (needs `site.base_url`) |

## Interactive (read-only)

| block | on a page | in an email |
|---|---|---|
| `map_embed` | a slippy map of a saved view's markers and shapes. Contacts never appear | **the caption only**. The static PNG the older docs promised is not built ([roadmap](/concepts/website/roadmap.md)) |
| `calendar_embed` | a month/week/3-day widget with add-to-Google links and an `.ics` download; an agenda on a phone | a static month table |

## Adding a block

1. Declare it in `glyphs_blocks.hpp` with `block(...)`: fields, editors,
   labels, palette category. The Builder's palette, inspector and
   `--describe` pick it up.
2. Write its web markup as a function in a `src/render/web_*.cpp` file
   against `hormiga::web::Ctx` (`render/web_blocks.hpp`), and dispatch it from
   the `emit` chain in `site.cpp` with one line.
3. Give the newsletter something: the same idea degraded, or an `EXEMPT` line
   in the field linter saying why it cannot.
4. Style it in `style.css` using the theme's tokens only.
5. A headless smoke check, and a line on this page.
