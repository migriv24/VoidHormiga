---
type: Concept
title: Hormiga Pagina as a website builder — for a person and an agent
description: "Since 2026-12-22. Pagina builds websites: the website builder's features and where each one is, what Hormiga adds, and what is honestly missing; Pagina's Websites screen (the Builder's own windows under a strip with Check, Preview, Publish and the Antfarm); the CLI's `site` verbs that do the same for an agent; how a website meets the Antfarm (marked a website, connected, one website per domain root); and the two faults found on the way."
tags: [status:built, audience:all, audience:agent, confidence:asserted]
timestamp: 2026-12-22T00:00:00Z
---

# The brief

The author, 2026-12-22: *"make sure that in this release that hormiga pagina is
also properly set up to actually work with antfarms and stuff and that it
should be able to act as a true website builder now, with all the features of
a website builder (plus the things for hormiga). both for a user and an
agent."*

Pagina was a document editor ([pagina](/concepts/sections/pagina.md)); its
`website` template only said *"Opens the Builder"* and was hidden. The Builder,
in the full Hormiga, had nearly everything a website builder has. What was
missing was the door: Pagina could not reach it, and an agent could not apply
a template at all. **So Pagina does not get a second website builder: it opens
the one Hormiga has, and both it and the CLI build through one module**
(`domain/site_build.hpp`).

# A website builder's features, and where they are

| feature | in Hormiga | where |
|---|---|---|
| start from a template | Community Hub, Studio, Spotlight, Storefront, Modern Community Site, or a blank home page | [templates](/concepts/website/templates.md); `site new --template` |
| pages and the menu | page runes: slug, titles in two languages, order, shown or hidden in the menu | the Builder's page manager; `site page add` |
| a palette of blocks | 26 web blocks: hero, text, image and text, feature cards, FAQ, quote, stats, marquee, picture, icon, video, audio, download, link/button, divider, footer, and the database's own (below) | [blocks](/concepts/website/blocks.md); `site blocks` |
| layout | rows of twelfths, full-bleed bands, layered frames, decks, pinned rows | [layers](/concepts/website/layers.md); `site add --row --span`, `site move` |
| text editing, two languages | every visible string `_en` and `_es`, a language switch, `hreflang` | the inspector; `site set`; `effect translation-report` |
| images and galleries | the gallery with a viewer, albums, palettes, EXIF; GPS stripped from every published JPEG | [gallery](/concepts/website/gallery.md) |
| the look | seven presets, colours, fonts (the organization's own face too), corner radius, type scale, dark mode, `custom.css`, a site's own theme beside the organization's | [themes](/concepts/website/themes.md); the Style window; `site theme` |
| motion | entrances, moving headings, loops, hovers, blocks that react to each other, parallax, count-up | [motion](/concepts/website/motion.md) |
| search engines and sharing | a page's description, its share title and picture, `og:` and `twitter:` cards, a sitemap, a favicon from the logo | [chrome](/concepts/website/chrome.md) |
| preview | the site built and served on this device | Pagina's Preview; `site preview` |
| publish, custom domain | GitHub Pages, Cloudflare Pages, an S3 website; a custom name | the Antfarm's web domain; Pagina's Publish; `site publish` |
| history and rollback | every publish a `deployment` card, kept by Hormiga, not the vendor | `farm rollback <domain>` |
| undo | every change is a logged batch: Ctrl+Z in the app, `undo` in a session | |
| several people at once | the database syncs between members (LAN, Bluetooth, a station) | [collaboration](/concepts/platform/collaboration.md) |
| a pre-flight check | pages with no hero or footer, missing translations, pictures with no alt text, links to pages that do not exist, a block on no page, no description | Pagina's Check; `site check` |

## What Hormiga adds

- **Blocks that read the database.** An event grid asks for
  `type:event AND date:future` and is right on the day it is built; the
  directory, the gallery, the calendar and the map read the same way. Nothing is
  copied into the page by hand ([blocks & domains](/concepts/sections/blocks-and-domains.md)).
- **Consent at the seam.** A person appears only with `clearance:public`, their
  email and phone only with `clearance:contact`; notes never
  ([privacy](/concepts/website/privacy.md)).
- **The Antfarm's grant.** What a website may contain is decided in the Antfarm,
  whatever a block asks for ([documents](/concepts/platform/antfarm/v2/documents.md) §5).
- **No third party on the page.** Self-hosted fonts, no analytics, no CDN.

## Honestly missing

- **Forms.** A visitor cannot send anything back yet: a submission is a
  proposed command transcript ([web platform](/concepts/platform/web-platform.md)
  §4) and needs a host that receives it, which is not built. Meanwhile a `link`
  block can point at an outside form. Q213.
- **Search across the site, dropdown menus, a list/map toggle on the
  calendar**: on the [roadmap](/concepts/website/roadmap.md).
- **Several websites on one domain.** Every website renders into `site/` at `/`,
  so a domain serves one (below).
- **Editing a website on a phone.** Pagina's phone screens edit documents; a
  website is built on a desktop.

# In Pagina (`ui/pagina_site.cpp`)

The rail has **New website** (a name, then a template or a blank home page) and
the database's websites above its documents. Opening one shows:

- **A strip**: the site's name and pages; **Check** (the findings, each one
  selecting its block when clicked); **Templates…** and **Style…** (the Builder's
  windows); **Preview**; **Publish…**, which asks first, in words, and says how
  many things Check would fix; and **the Antfarm line**, which says where the
  site goes (*"Antfarm: site-our-garden · previews on preview-here · publishes
  to garden-web"*), or what it lacks, with **Connect**.
- **Under it, the Builder's own four windows** (Document options, Blocks,
  Document, Inspector), the same code Hormiga's Builder tab draws, so the two
  never differ.

**← Documents** goes back to the documents. Pagina as a window of the full
Hormiga opens a website in the Builder tab instead, which is already there.

# For an agent: `site` (`main/site_cli.cpp`)

Each with `--state <db>.miga` (or a state document). Every change is one batch,
attributed and undoable; `guide website` prints this in short.

| verb | does |
|---|---|
| `site templates` / `site blocks` / `site list` | read: what a site can start from, every block, the websites and where each goes |
| `site new <title> [--template <id>] [--name <mantle>]` | a website in its own mantle, marked as one, with the template's pages, blocks and theme as **its own** theme (`<site>:theme.*`), the home hero titled with `<title>`; the Antfarm's chambers brought in step |
| `site outline <site>` | pages, rows, blocks and their first words |
| `site page <site> add <slug> [--title-en] [--title-es] [--hidden]` | a page, last in the menu |
| `site add <site> <block> [--page] [--row] [--span] [field=value ...]` | a block on a new row at the end of the page, or beside a row's others |
| `site set <site> <rune> field=value ...` | fields of a block or a page |
| `site move <site> <block> up\|down\|<page>` | its row swaps with the next, or the block moves to another page |
| `site rm <site> <block>` | removed (undo brings it back) |
| `site theme <site> [key=value ...]` | read, or set, the site's own look |
| `site mark <site>` | a site made before 2026-12-22 says it is a website |
| `site check <site>` | the findings; exit 1 when one is a warning |
| `site connect <site> [--to <web-domain>]` | its place in the Antfarm (below) |
| `site preview <site>` | `effect farm-preview`, granted with `--allow-effects=farm-preview` |
| `site publish <site>` | `effect farm-publish`, granted with `--allow-effects=farm-publish`. **Ask the person first.** |

The [recipe](/concepts/website/recipe.md) is the order to use them in.

# A website and the Antfarm

**A website says it is one.** The Antfarm's Documents chamber decides what each
document is from its `document` rune's `kind`. Only the Antfarm's showcase wrote
one, so every site made from a template or the Builder's New was filed as a
newsletter ([the discussion](/discussion/2026-12-22-the-websites-filed-as-newsletters.md)).
Now `site new` and Pagina write `kind website`, applying a website template in
the Builder adds it, and the chamber (and `farm migrate`) counts a document
with pages as a website whatever its rune says, so sites made before are
recognised when the database is opened.

**Connecting** (`farmhost::connect_site`, one function for Pagina and the CLI),
every step through `farm add` and `farm plug` and their checks:

1. a `website` node named `site-<site>`, its `document` the site's mantle, if it
   has none;
2. its `data` granted from what the other documents are granted (the default
   colony's `public` filter), or else the Data chamber;
3. its `preview` wired to the local domain;
4. its `publish` wired to the web domain named, or to the only one there is.
   With none it says how to add one (a web domain, then its key, typed on
   standard input).

**One website at a domain's root.** Every website renders into `site/` and
mounts at `/`, so a domain serves one (its face fails *"two documents are
mounted at /"* otherwise). A **preview** is the person looking at the site in
front of them, so Preview hands the local domain to that site: the site it
previewed before loses only its preview wire. A **publish** is the world's
address and is never taken over: a web domain that already publishes another
website is refused, naming it. Several sites on one domain, each at its own
mount, waits on rendering a site under a path (Q211).
