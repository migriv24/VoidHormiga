---
type: Concept
title: Website chrome — what surrounds the blocks
description: "The parts of every page no block authors: the sticky header that condenses on scroll, the phone menu, the page's own sticky section bar with scroll-spy (the 'second hub that follows you'), back-to-top, the language switch, the footer and colophon, 404 and sitemap, Open Graph. Generated, so no site has to build them."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# Chrome

**Chrome is what the renderer writes around the blocks**: navigation and other
page furniture. A site does not author it, because every site needs it and a
site that has to build its own header will build a worse one.

## The header follows, and gets out of the way

`<header class="site-head">` is `position:sticky`. It holds the brand (the
home page hero's title, plus `org.logo`/`org.logo_dark` when set), the nav
(pages with `in_nav 1`, in `order`) and the language switch.

**It has stuck only since 2026-12-05.** The page's `overflow-x:hidden` (meant to
stop sideways scrolling) made the body a scroll container, so every sticky
element on every site scrolled away. The page now uses `overflow-x:clip` where
the browser has it, which cuts the same overflow and makes no scroll container.
Anything added later must not put `overflow` other than `visible` or `clip` on
an ancestor of a sticky element ([the header that never
stuck](/discussion/2026-12-05-the-header-that-never-stuck.md)).

- **It condenses on scroll** (2026-11-18). Once the page has moved 24px,
  `app.js` adds `.scrolled`: less padding, a smaller logo, a shadow. This is the
  pattern of a regional family hub's site the author pointed at: a full header
  at the top, a slimmer one that follows you down.
- **Its height is a CSS variable.** `app.js` measures it into `--head-h` (and
  the section bar into `--sub-h`) with a ResizeObserver, so everything sticky
  sits right under it: the section bar, the facet bar, and the scroll target
  of a heading (`scroll-margin-top`).
- **On a phone it has a menu button** (`.menu-btn`, under 640px, only with
  scripting on). The nav opens as a sheet under the header, and tapping a link
  closes it. With scripting off the nav simply wraps, as before.

## The page's own section bar (the "second hub")

The author, on that hub site's About page: *"there's almost 2 hubs. like
there's the top bar, and then another one sort of forms and follows the user."*

The header is the **site's** map. The section bar (`<nav class="subnav">`) is
the **page's** map, built from the page's `section_header` blocks:

- **It is automatic on a page with three or more sections**, because that is
  when a page is long enough to get lost in. A page's `subnav` field overrides
  it: `on` shows it from one section, `off` never shows it.
- **It sits under the page's hero** (or first, when there is no hero), and is
  sticky at `top: var(--head-h)`, so it forms below the header and then
  follows.
- **Scroll-spy**: an IntersectionObserver lights the link of the section being
  read, and scrolls the bar sideways to keep that link in view on a phone.
- A single-page site (no `page` runes) already puts its sections in the header
  nav, so it gets no section bar.

## Back to top

A round accent button bottom-right (`.totop`), shown after 700px of scroll.
It respects the phone's safe-area inset. Hidden without scripting, where it
could never appear at the right time anyway.

## The language switch

Chrome rather than content (2026-08-19): it links to *this page's* twin in the
other language. A `link` block cannot do that, because its target is
single-valued.

## The footer and colophon

The `footer` block's text is collected and written after `</main>`, wherever
the block sits in the chain. Under it is the colophon: `config site.colophon`,
defaulting to "Built with Void Hormiga", or `none` to hide it.

## Head, sharing, search engines

- `<title>` is `page title - site title`. `meta description` comes from the
  page's `meta_desc`, else its first narrative, else `site.desc`.
- **Open Graph**: `og:title` (the page's `social_title`, else the composed
  title), `og:image` (the page's hero banner, when `site.base_url` is set),
  and `hreflang` alternates for every language.
- **Favicon**: `org.logo`, else a generated accent square with the site's
  initial.
- **`sitemap.xml` and `404.html`** are written by the English pass. There is no
  sitemap without `site.base_url`: a relative `<loc>` is invalid, and the
  render says so.
- **A deleted page leaves the site**: `site/` is a mirror of the document,
  not an accumulation of renders.

## Not chrome

Bands (a row's background, full-bleed, photo backgrounds) are layout, and
belong to [blocks](/concepts/website/blocks.md). The phone *app* is a different
front-end ([mobile](/concepts/sections/mobile.md)). This page is about the
public website on a phone's browser.
