---
type: Roadmap
title: Website roadmap
description: "What the website has (✅), what is being built (🔨), and what is next (⬜), including the honest gaps found while building the 2026-11-18 release and the steps toward one-off, intentionally designed sites."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Website roadmap

## Built (2026-11-18)

- ✅ The header condenses on scroll; a phone menu; back-to-top ([chrome](/concepts/website/chrome.md))
- ✅ The page's own sticky section bar with scroll-spy
- ✅ Directory: working carousel arrows, short links, monograms, the
  organization line under its own consent, `tel:` phones
- ✅ Events: `cost`/`ages`/`register`, the Free badge, facet chips with counts,
  Free-only, sticky facet bar, Show more, no Register on past events
  ([events](/concepts/website/events.md))
- ✅ The gallery: three views, the viewer, palettes and colour filters, EXIF,
  albums, shareable photo links ([gallery](/concepts/website/gallery.md))
- ✅ GPS stripped from published JPEGs; animations never thumbnailed to stills
- ✅ `marquee`, `faq`, `feature` blocks
- ✅ Presets Studio and Hub; a document's own theme (`<doc>:theme.*`); card and
  rule colours follow the ground
- ✅ Templates Community Hub, Studio, Spotlight; the cat colony's three sites
- ✅ CSS math fixed (fluid type had never applied)
- ✅ The block glyphs are linted again; the newsletter renders `divider bar`,
  `link_style text` and a named `flier`

## Next

- ⬜ **The Style tab edits a document's own theme**, with a "use the
  organization's" switch. Today the tab only warns.
- ⬜ **Metadata cleaning for WebP and PNG** (EXIF/XMP chunks), as JPEG's is.
- ⬜ **`map_embed` in email**: the static PNG at the view's home viewport,
  which older pages describe and the newsletter does not draw (it prints the
  caption).
- ⬜ **The stale-flier check reads flier relations only.** Today any image
  linked to a past event warns, so an `image_grid` of event photos warns per
  photo. The gallery is already exempt.
- ⬜ **A search across the site** (an index file, built at render, read by a
  small script). The live directory's index is a start.
- ⬜ **Facets for the gallery and directory** in the same bar as events.
- ⬜ **A list/map toggle on the calendar**: located events on the map widget.
- ⬜ **Nav dropdowns**: pages with a `parent` page grouped under it in the
  header (the hub site's mega-menu, generically).
- ⬜ **Decorative dividers**: a `divider` style `wave` and `doodle`, drawn in
  the theme's colours.

## Toward intentional design (the athlete-site direction)

Each built **generically**, so one site's art direction becomes vocabulary
([templates](/concepts/website/templates.md)):

- ⬜ **Hover swap**: an `image_grid`/`gallery` tile that shows a second image
  on hover (a `hover` relation between images).
- ⬜ **A pinned horizontal row**: a band whose blocks scroll sideways while the
  page holds still.
- ⬜ **Scroll scenes**: a band that fades and scales its contents with scroll
  progress (CSS scroll-driven animations, with a reduced-motion fallback).
- ⬜ **Split doors**: two large panels that grow on hover (the feature card's
  `bold` style, sized as a band).
- ⬜ **A store-like product row**, from a database's own kind with a `price`.

## Not the website's to fix, but found here

- The Publish tab's WHAT no longer defaults to the sample newsletter (fixed).
  The rest of that field report (hosts read only from the old Antfarm format,
  keys and the `.miga`) is in the [log](/log.md) and
  [developer questions](/developer_questions.md).
