---
type: Concept
title: Layers, pictures and symbols
description: "A row can be one frame of layers: cut-out pictures with transparent backgrounds, symbols and words placed and stacked, each drifting at its own depth. Plus the picture and icon blocks, the whole Lucide symbol set, :name: codes in text, sticky decks and pinned sideways rows."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-05T00:00:00Z
---

# Layers, pictures and symbols

**Since 2026-12-05 Hormiga assumes a website has visual assets.** The author,
about a store client: *"a lot of images, and visuals ... going forward, we
should try to assume that a website will have assets for it. like background
images and such. We should also support the layering of these images (assuming
transparent backgrounds)"*, and *"capabilities to include symbols and icons
throughout websites."*

## A row's layout: `band_layout`

The first block of a row sets the row's layout, along with its background
(`band_bg`, `band_image`, `band_full`). The Builder sets the field on every
block of the row.

| value | what the row is |
|---|---|
| (blank) | the grid: blocks side by side by `span` |
| `stack` | **layers**: every block of the row in one frame, placed and stacked |
| `deck` | a sticky deck: each block sticks a little lower than the last, so they pile up as the page scrolls |
| `pin` | a pinned row: the page holds still while the row slides sideways with the scroll |

`band_height` (`80vh`, `560`, `40rem`) sets the frame's height for `stack` and
`pin`. Other row fields:

- `band_video`: a silent `.mp4`/`.webm` behind the row, with `band_image` as its
  poster.
- `band_drift`: the photo's slow `zoom` or `pan`.
- `band_speed` (−2…2): the photo's own scroll speed.

A pinned row is as tall as its sideways travel plus one screen, measured on
the page (`app.js`), so the page holds still for exactly as long as the row has
cards left to show, then moves on. On a phone, and under reduced motion, a deck
is a plain column and a pinned row is a swipeable track. Nothing is ever
unreachable.

A deck and a pinned row are sticky, so they depend on the page's own
`overflow-x:clip` (see [the header that never
stuck](/discussion/2026-12-05-the-header-that-never-stuck.md)). A browser without
`clip` shows them as plain rows.

### Layers

In a `stack` row each block is a layer. It is placed by:

- `layer_x`, `layer_y`: its top-left corner, as a percentage of the frame;
- `layer_w`: its width, as a percentage of the frame;
- `layer_z`: higher sits in front.

A layer with no placement covers the whole frame (a background, or a centred
heading). A text layer that covers the frame keeps a readable width. A text
layer's heading is set at display size, since in a layered frame the words are
the front of the scene.

**On a phone**, a frame that holds pictures or symbols (`has-art`) opens an
art band at its top, about two thirds of the screen's width tall. The
pictures keep their places inside that band, scaled from the frame's own
percentages, and the text layers leave the frame's coordinates and sit in the
flow below the art. That way a long sentence is never cut off by a percentage,
and never covers the picture it is about.

Each layer still has every [motion](/concepts/website/motion.md) field, so one
picture floats, another bobs, a sparkle pulses, and each follows the pointer by
a different `depth`. That is what makes a flat stack read as a scene.

In the Builder, **Motion & interaction → Layer** draws the frame with every
layer of the row as a box. Drag the selected one to move it. It is written on
release, as two `set` commands. Sliders and a "cover the whole frame" button
are below it.

## The picture block

`picture` is one image as an object on the page: a product shot, a cut-out
with a transparent background, a sticker, a decorative shape. Its fields:

- `image`;
- `alt_en`/`alt_es`: blank means **decorative**, written as `alt=""` so a screen
  reader skips it;
- `fit`: `contain`, or `cover` inside its frame;
- `shape`: `rounded circle blob arch`;
- `shadow`: `soft` is a card's shadow, `drop` follows a transparent outline,
  `float` is lifted;
- `caption_en`/`caption_es`.

SVG works, staged like any image (in an `<img>`, so it runs no script). The
renderer writes every staged picture's own `width` and `height` (read from the
file: `site_image_size`, an SVG's attributes or its `viewBox`). That way the
page saves the picture's space before it loads, and a lazily loaded picture is
never a 0-pixel box that the browser decides is off screen. In a newsletter a
picture is an image at the cell's width, with its caption.

## Symbols

- **The whole Lucide set** (2,184 icons, ISC) is vendored since 2026-12-05.
  Before, it was a curated 41. The table is `vendor/icons/lucide_icons.cpp`,
  compiled once, and searched by halves. Three names the old subset used and
  Lucide has since renamed (`building-2`, `music`, `triangle-alert`) are kept.
- **The `icon` block**: one symbol, sized `s`–`xxl`, framed
  `plain circle square outline soft`, coloured by a theme token (`accent`,
  `accent2`, `ink`, `muted`, `white`) or a hex, with optional words under it.
- **`icon` fields** on section headers, links, stats, features and narratives
  put a symbol beside the words.
- **`:name:` in any text** (`Open daily :clock: 10-6`) draws that symbol inline,
  in the text's colour and size, `aria-hidden`. Only a name the set carries is
  replaced. A time like `10:30:00`, or a colon inside a tag, is left exactly as
  written (`render/icon_codes.hpp`).
- **In the Builder** the icon picker's grid is still the curated list (each has
  an emoji for the newsletter and a glyph the app can draw). Under it, a search
  box finds any of the full set by name.
- **In a newsletter** a symbol is the curated list's emoji, or nothing. Gmail
  strips inline SVG.

## Original demo art

`demo-assets/shapes/` holds simple SVGs drawn for Hormiga with transparent
backgrounds, used by the cat colony's store site:

- two blobs, a sparkle, a dashed ring and a paw (shapes);
- a mug, a ball of yarn, a fish toy and a cat bed (cut-out products).

## Where the code is

- `src/render/web_layers.cpp`: the picture and icon blocks, `band_of`,
  `band_open`, `layout_row`.
- `src/render/icon_codes.hpp`: `:name:` in text, for the web and for email.
- `vendor/icons/`: Lucide and `tools/gen_icons.py`.
- `src/ui/builder_motion.cpp`: the row and layer controls, and the symbol
  search.
