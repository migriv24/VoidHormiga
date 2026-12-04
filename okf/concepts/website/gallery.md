---
type: Concept
title: The gallery — a page about photographs
description: "The gallery block (2026-11-18): justified rows, a feed and a square grid; an immersive viewer with an information panel (colour palette, camera, date, album, the public people in it, file size); colour-family and tag filters; albums by event or month; a shareable link to one photo; GIFs and animated WebP that keep moving; GPS stripped from every published JPEG."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# The gallery

The author: *"we have image grids, and that's fine, but now i want support for
like a whole gallery of images. like a page just dedicated to images and more
information that can be gathered from them. not a simple grid display, but
something bigger"*. They named a photo-sharing app's profile page as the feel,
*"but maybe better"*.

`image_grid` stays: a band of pictures inside a page. **`gallery` is the page.**

## Three ways to look

`views` names which are offered, comma-separated; the first is the default.

- **`justified`**: rows of photos at their own shapes, each row filling the
  width at one height. **Done in CSS**: each photo's flex-grow is its aspect
  ratio (`--ar`, measured host-side), so it works with scripting off.
- **`feed`**: one column, each photo at full width with its caption, date and
  album under it. The profile-page feel.
- **`grid`**: squares, edge to edge, three across on a phone.

The switch is a pill of buttons in the gallery's toolbar. Without scripting
the default view is what you get.

## The viewer

Clicking a photo opens a dark full-screen viewer, not a lightbox:

- the photo large, on its own dominant colour while it loads;
- **an information panel**: the caption (`description`, else `alt`), the date,
  the **album** (the event it is linked to), **featuring** (linked contacts
  and organizations, only `clearance:public` ones), the **camera** and
  exposure (from EXIF), the date the camera recorded, the **palette** (five
  colours) and the photo's **colour families** as chips, its tags as chips,
  and the file's size and dimensions;
- **"Open original"** and **"Copy link"**;
- arrows, the keyboard (← → Esc) and swipe, moving through the photos the
  current filters show;
- **a link to this photo**: the address becomes `#p=<image rune>`, and opening
  that address scrolls to the photo and opens the viewer. A photo can be shared.

On a phone the panel is below the photo instead of beside it.

`info off` keeps the viewer to the caption, date, album and tags, for a gallery
whose camera details are nobody's business.

## What can be gathered (host-side, once per render)

`render/web_gallery.cpp`, cached per file (path, size, time) so the Builder's
live preview does not decode forty photos on every edit:

| fact | from |
|---|---|
| width, height, aspect | the file's header (stb; WebP read by hand) |
| moving? | a GIF with more than one frame; a WebP with the animation flag. Badged "GIF" |
| palette | about 6,000 sampled pixels into 4,096 colour bins; the five most present that are not near each other |
| colour families | black, white, gray, brown, red, orange, yellow, green, teal, blue, purple, pink: each family making up 12% or more of the picture. These become the colour chips |
| camera, lens, focal length, aperture, exposure, ISO, date taken | EXIF (`render/exif.hpp`), JPEG only |
| album, date | the event the image is linked to (any relation) |
| featuring | linked contacts and organizations that are `clearance:public` |

A photo's date is the camera's, else its event's. `sort newest|oldest|name`.

## Filters

Above the photos: **colour chips** (with a swatch dot and a count) and **tag
chips** (the fourteen most used, leaving out the machine's own tags and any
tag every photo carries, which would filter nothing). Tags are OR'd, colours
are OR'd, and the two are AND'd. Clicking a colour or tag chip in the viewer
closes it and filters the gallery to that chip: "more like this".

## Albums

`group event` sections the gallery by the event each photo is linked to,
titled and dated, with the unlinked photos last ("More photos"). `group month`
sections by the month a photo was taken. A filtered-out album disappears whole.

## Moving pictures

GIFs and animated WebPs are served as they are. **Thumbnailing never turns an
animation into a still JPEG**; that used to happen to every GIF in an
`image_grid`, which stood still on the page.

## Privacy

- **No location leaves.** Every JPEG staged into `site/assets/` has its GPS
  block zeroed in place, and an XMP packet carrying a position is blanked.
  The organization's own file is left as it is, and the render log says which
  were cleaned. EXIF reading never returns a coordinate.
- **Only consenting people are named.** A cat, a person or a group linked to a
  photo is named only if they carry `clearance:public`, as in a directory.
- **WebP and PNG metadata is not yet cleaned** (rare, but possible). See the
  [roadmap](/concepts/website/roadmap.md).
- A gallery's photos are **not** reported by the stale-flier check: a photo of a
  past event is an archive, not a flier left up too long.

## In the newsletter

The image grid it degrades to: published images (those with a URL) in a table.
