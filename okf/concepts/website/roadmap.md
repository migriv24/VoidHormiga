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

## Built (2026-12-05): motion, layers and symbols

- ✅ **Motion** ([motion](/concepts/website/motion.md)):
  - `theme.motion` 0/1/2 and page cross-fades;
  - eleven entrances and ten moving-heading presets (words, letters, lines,
    rotating words, scramble, typewriter, highlight, a drawn underline, a
    gradient sweep, a weight wave);
  - loops, hovers (lift, tilt with glare, spotlight, magnetic...), blends;
  - **reactions between blocks** (`react_to`/`react_on`/`reaction`);
  - parallax and pointer depth;
  - count-up stats;
  - a hero's background video and slow zoom/pan;
  - the reading bar and the pointer companion (`theme.cursor`).
- ✅ **Layers** ([layers](/concepts/website/layers.md)):
  - `band_layout stack` (placed, stacked layers), `deck` (sticky) and `pin`
    (sideways);
  - a band's video, drift and own scroll speed;
  - the `picture` and `icon` blocks;
  - the whole Lucide set (2,184) and `:name:` symbols in text.
- ✅ **In the Builder**:
  - a *Motion & interaction* section on every block (with the layer frame to
    drag);
  - the row's layout, height, video and drift;
  - *Motion* and *Pointer* on the Style tab;
  - symbol search;
  - the canvas paints the document's own accent.
- ✅ **The Storefront template** and `cat-store`.
- ✅ Fixed:
  - map tiles on a page opened from a file (blocked by OpenStreetMap; now a
    plain ground and a note);
  - Save as template and the newsletter preview losing a document's own theme;
  - stats and quotes ignoring a band's colours;
  - gradient text contrast judged against one end;
  - `calendar_embed mode agenda`;
  - stale files left in `site/assets`;
  - a warning for a photo too small for its slot;
  - carousel arrows that cannot move are disabled, and hidden when the row fits;
  - the live preview keeps its scroll and carousel positions across a reload.

## Built (2026-12-22): Pagina builds websites, and agents can too

- ✅ **Hormiga Pagina's Websites**: New website (from a template or a blank
  page), the Builder's own windows under a strip with Check, Preview, Publish
  and the Antfarm ([builder for everyone](/concepts/website/builder-for-everyone.md)).
- ✅ **`site` for agents**: new with a template, outline, page, add, set, move,
  rm, theme, check, connect, preview, publish.
- ✅ **A pre-flight check** read off the model (`site check`).
- ✅ Fixed: a website made from a template was a newsletter to the Antfarm; an
  agent could not apply a template.
- ⬜ **Forms** a visitor sends back (Q213), **several websites on one domain**
  (Q211), editing a website on a phone.

## Next

- ⬜ **Variable fonts**: a weight axis for `weight-wave` and a scroll-driven
  weight. Today `weight-wave` steps between the embedded weights.
- ⬜ **Tabs, a timeline, a vertical span and a type specimen** as blocks, from
  the design client's wishlist.
- ⬜ **A dark/light switch** on the page (today the visitor's system decides).
- ⬜ **Lottie or another vector animation format**: a vendoring question
  ([developer questions](/developer_questions.md)).
- ⬜ **A live motion preview in the Builder canvas.** Today the browser preview
  shows motion, and the canvas shows the fields.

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
- ✅ **A pinned horizontal row** (`band_layout pin`, 2026-12-05).
- 🔨 **Scroll scenes**: per-block `parallax` uses CSS scroll-driven animations
  where the browser has them, with a script fallback (2026-12-05); a whole band
  that fades and scales with scroll progress is not built.
- ⬜ **Split doors**: two large panels that grow on hover (the feature card's
  `bold` style, sized as a band).
- ⬜ **A store-like product row**, from a database's own kind with a `price`.

## Not the website's to fix, but found here

- The Publish tab's WHAT no longer defaults to the sample newsletter (fixed).
  The rest of that field report (hosts read only from the old Antfarm format,
  keys and the `.miga`) is in the [log](/log.md) and
  [developer questions](/developer_questions.md).
