---
type: Log
title: Log
description: The development history of Void Hormiga — the decisions that still shape the code, condensed by arc rather than by day.
tags: [status:current, audience:dev, confidence:asserted]
timestamp: 2026-09-02T00:00:00Z
---

# How to read this

This was a day-by-day journal: 147 entries and about 8,000 lines written
between 2026-07-15 and 2026-09-01, one per working session.

**It was condensed on 2026-09-01, before the repository went public.** Two
reasons, and the second is the important one:

1. Most of those entries recorded *what happened that afternoon* — a slider
   that snapped back, a palette that was hand-maintained, a batch of Builder
   niceties. That detail is in the code and its comments, which is where it
   belongs and where it cannot go stale in a different direction from the thing
   it describes.
2. A running journal of work done *with a specific partner organization* is not
   this project's history, it is theirs. Hormiga is an application for
   community-outreach organizations in general. Any single one of them is a
   deployment, not a chapter of the design. Where a real deployment found a
   real bug, the *finding* is recorded here and in the code; the organization is
   not named. **The rule the author set for the code holds for the record too:
   Hormiga is not designed for any one organization.**

What survives below is the part a new developer needs: the decisions that are
still load-bearing, the reversals worth knowing about, and the reasons behind
choices that would otherwise look arbitrary. Dates are kept so the order is
recoverable.

The full journal is not in this repository. Nothing that follows is a summary
of a summary — each arc was rewritten from the entries it covers.

---

# The origin: a newsletter tool that had to become an application

**Void Hormiga replaced a working predecessor.** The earlier Hormiga was a
Python application, and its job was narrow and real: **it made a bilingual
community newsletter, and it shipped them.** That is the seed of everything
here. The block model, the render seam, the two output domains — all of it
grows out of "compose an issue out of the organization's data, and send it."

Three earlier decisions were reversed to found this project (2026-07-15):
*no new app*, *keep Python*, and *adopt Void Maiz only as a web protocol*. The
premise changed underneath all three — **Void Maiz existed now**, and an audit
of the predecessor's language-specific surface came back 100% writable in C++
with the vendor-don't-depend policy intact.

`DESIGN.md` at the repo root is the dated founding document and the one place
allowed to reference the predecessor freely. The concepts here describe what
Void Hormiga **is**, not what it replaced.

The predecessor kept publishing newsletters throughout this project's first
two months. It was never a rewrite-and-pray; it was a replacement that had to
earn its exit test.

---

# Founding: built on Void Core and Void Maiz

**2026-07-15 → 2026-07-16.** Void Hormiga is a *client*, and the discipline
that follows from that is the single most consequential structural decision in
the project.

- **The model lives in Void Core; the dispatcher is the only door.** Every
  change — a contact edit, a block snap, a tag pass, a deploy — is a logged,
  replayable dispatcher command. The command bar inside the app, the GUI, and
  any agent are three callers of the same verbs. A feature that cannot be
  expressed as commands, and therefore replayed headless, is designed wrong.
  This is why the headless front-end (below) took a week rather than a quarter.
- **Void Maiz is the view.** We are its client #2 and the first data-heavy one.
  The founding exchange completed same-day: Node Blocks Phase A shipped
  upstream in full (the `block` shape kind, snap/tear/heal/splice as one-batch
  gestures, stack re-flow, C-block containment) along with three of five
  face-widget asks.
- **A conformant client, never an upstream editor.** Gaps go upstream as
  messages, never as patches. This has held for the entire project and is the
  reason four sibling repositories can move independently.

Phase A exited 2026-07-16 with the OKF skeleton written before any C++ —
deliberately. Phase B (the skeleton app that builds, runs, and replays) landed
the same week.

---

# The data spine, and a deadline

**2026-07-19.** Phase C: embedded SQLite, CSV import, and the ingestion path.
The urgent part was a **data rescue** — moving a real organization's records
off a platform before a deadline. It ran copy-only and beat the deadline by two
weeks.

The lesson that outlived it: the rescue exposed how much of the app assumed
data it had authored. Images had no previews because the demo data had no
images, not because the library was missing — the kind of bug that looks like a
gap and is really a fixture problem.

Also from this period: the **ImgBB publish holiday** (opt-in, off by default)
and the first shape of the Antfarm as a real graph.

---

# Territory: the map is native

**2026-07-22.** A native slippy map, built rather than embedded. Over the
following days it grew base-map sources and treatments, layers, PNG export,
box-select, search, marker shapes and icons, and drawable **map shapes** — rune
annotations that are rule-colored and bestow tags, which is what makes the map
a *view of the data* rather than a picture beside it.

**Canvas actions became first-class commands** (2026-07-21), asked of Void Maiz
and delivered: a volunteer's click and an agent's `map place contact @here` are
the same transcript entry. That equivalence is the whole reason the headless
front-end could exist later.

`src/gis/` was carved out as its own folder on 2026-08-21, and the question
*"should the map be its own Void project?"* was measured before it was
answered — the measurement reordered the question and the map stayed.

---

# The Builder pivot: documents as a canvas

**2026-07-22.** The Builder pivoted from a form-driven editor to a **document
canvas** — near-WYSIWYG, every gesture a verb. The live preview landed the same
week and serves artifacts only.

The website then split from the newsletter (**the website ≠ the newsletter**,
2026-07-23) and became its own track: multi-page sites, authored navigation, a
page manager, band styling with full-bleed themed sections, templates, image
grids with display modes, site chrome and meta (favicon, Open Graph, sitemap,
404), and a Style tab backed by real style axes.

**One block graph, many outputs** is the rule that makes this tractable: a
document is a mantle of snapping block runes, and rendering is per
(glyph × domain), so the same `event_grid` becomes table-layout email HTML or a
responsive web page.

---

# Allomone: a rules engine that became a language, then left home

This is the longest arc in the project and the one most worth understanding.

**Phase 1 — a rules engine (2026-08-03).** It started as a way to color cards
by rule. It was named, given a folder, and framed as a declarative
graph-rewriting language. Two decisions from the first week still hold:
**derive-only** (rules compute, they never mutate the model) and
**conflicts-as-a-feature** (two rules that disagree produce ⊤, not a winner
picked by evaluation order).

**Phase 2 — blocks, then text (2026-08-04).** A Scratch-style block canvas was
built, and then *retired within a day* in favour of text. The block editor
worked; text was simply the better substrate for a language, and the entry that
records this is candid that the block work was a detour.

**Phase 3 — a real language (2026-08-04 → 08-05).** A tree-walking interpreter,
then functions, recursion and mutual recursion with a termination budget; graph
traversal so rules refer to runes by *structure* rather than by name; set theory
and quantifiers; graph measures (centrality, community, distance); reading
fields; a tag recommender. Hormiga's **three DSLs** were distinguished from each
other in this period, which is what stopped the language from absorbing jobs
that were not its own.

**Phase 4 — the editor we should not have built (2026-08-05 → 08-11).** A
from-scratch code editor with inline widgets was built in the app. It turned
out upstream already had one. The entry title is the lesson:
*"the editor was upstream's all along, and we built a worse one."*

**Phase 5 — Allomone moves UP (2026-08-06 → 08-11).** Proposed to Void Maiz:
the language belongs in the view library, not in one of its clients. **The
answer came back yes.** Ours was frozen and the upstream engine adopted. Our
domain layer (`src/domain/hormiga_allomone.*`) kept Hormiga's *vocabulary* —
the predicates, the glyphs, the merge laws — and became a thin, view-free,
headless-provable client of the engine.

**Phase 6 — Allomone leaves Void Maiz too (2026-08-29).** The language became
its own repository, `../VoidAllomone`, prompted by a second consumer that is
not C++. Void Maiz kept forwarding headers, so **Hormiga compiled unchanged**;
`with` and `device` stopped being kernel predicates and became host predicates,
which is what let the language stop depending on one host's data structure.
Our namespace alias `namespace allo = hormiga::allomone` is what caught an
upstream naming collision — the rule they wrote down afterwards was that a
library extracted out of its host does not get to claim the short name.

The whole arc is one idea arriving in stages: **a language that belongs to a
domain should not live inside an application, and a language that belongs to
everyone should not live inside a view library.**

---

# Publishing: native, and no runtime anybody has to install

**2026-07-20 → 2026-08-25.** The web domain began as "the same blocks, a real
static site." Making that *publishable* took considerably longer than making it
render.

- **The email domain was fixed first** (2026-07-20): table layout and public
  image URLs, because email HTML is not web HTML.
- **`deploy-site` and the hosted-site holon** (2026-08-19).
- **Publishing went native** (2026-08-20): no npm, no Node, no wrangler, no
  Python. The transport is `curl`, which ships with the OS. A dependency that
  the operator has to install is a dependency that fails on the day of the
  deploy.
- **AWS** (2026-08-21 → 08-25): researched, mapped onto the existing holons,
  SigV4 signed by hand, an object-store holon, and a push that answers the
  "why do I have to redeploy everything" complaint.
- **Preflight, and the green light that lies** (2026-08-20): a credential
  validator that reports success without proving anything is worse than no
  validator. Several entries in this period are variations on that one lesson,
  each found the same way — by a real deploy failing after a check had passed.

**Publishing is not a per-language operation** (2026-08-20). A bilingual site
whose two halves are rendered separately will eventually publish one current
language and one stale one, under one URL. `site/` is one artifact carrying
every language; the render that precedes a publish renders all of them, and the
record names all of them.

---

# Headless: an agent, in another folder, drives Hormiga

**2026-08-18.** A second front-end with no window. Because the model had lived
in Void Core since day one, this was a *declaration* — which glyphs, which
actions, which predicates, which effects — rather than a second code path.
Void Maiz's `voidmaiz_headless` supplies the session, the advisory lock, the
journal, the effect gate and the briefing.

**Headless is the removal of a projection, not a second application.** The
newsletter an agent generates is byte-identical to the one the button
generates, because it is the same function over the same state.

The first real agent runs found a class of bug that this project now watches
for specifically: **silent, wrong, and reported as success.** Network holidays
that were no-ops headless because a platform seam was unset. An effect that
rendered an empty mantle and returned ok. A `.miga` bundle accepted as a state
document, which would have merged an empty document into somebody's archive.
Each of these is recorded in the code at the seam where it happened.

---

# The one-database-one-folder rule

**2026-08-21.** The most expensive bug of the project was not a crash. Launched
from the source tree, the app opened — and then saved — the database sitting
beside the *source*, while the organization's real database sat in its data
folder. Two copies of one database were edited for two days and merged by hand
twice.

`--state <path>` now sets both the document and the base directory, so
everything an organization owns hangs off the folder its document lives in, and
the resolved absolute path is in the title bar where a person can see it.

**2026-09-01** completed the thought: the eight folder names (`assets/`,
`tiles/`, `site/`, `exports/`, `backups/`, `documents/`, `templates/`,
`fonts/`) were string literals at forty-odd call sites, so a database could not
put its map cache on another disk. Each is now `config set paths.<name>`,
absolute or relative to the database. See `src/app/paths.cpp`.

---

# Security, and the seams that enforce it

- **libsodium vendored, the credential vault ships** (2026-07-21). One crypto
  dependency, never a hand-rolled primitive, never a fallback secret.
- **The `.miga` v3 database bundle** (2026-07-23): the whole organization as one
  portable file. Assets are bundled; re-derivable caches (`tiles/`, `site/`,
  `exports/`) deliberately are not.
- **The encrypted backup** (2026-08-21), and a recovery tool that could not
  recover — caught before it mattered. Chunked
  `crypto_secretstream_xchacha20poly1305`, so a *truncated* backup is detected
  rather than silently restoring a prefix.
- **A newline in a value is a command injection** (2026-08-21). Our own
  tokenizer agreed with nobody, and the fix went upstream into Void Core's
  §6.1 quoting rules.
- **Privacy is enforced at a seam, not by convention.** Internal-notes-class
  fields never reach an Output-interface holiday, and the check is at the
  render/export seam where it is testable. Publishing a person requires
  `clearance:public`, and the renderer says how many people were withheld — an
  index that comes out empty because nobody carries the tag looks identical to
  a broken exporter otherwise.

---

# The sibling projects

- **Void Core** — the engine, C ABI. Adopted **0.2.7** on 2026-08-25, at which
  point we stopped implementing the §6.1 codec and started calling it.
- **Void Maiz** — the view. Client #2; the blessed host pattern comes from
  `../InteractionCombinators`.
- **Void Allomone** — the language, extracted 2026-08-29 (above).
- **Void Palabra** — the system layer for Void Core: how state is remembered
  (history), named (versions), merged (convergence), stored (persistence) and
  spoken between devices (sync). Its merge was consumed 2026-08-27.
- **Void Reyna** — founded 2026-08-12 as a sibling out of the Civic Record work
  (below), when the research showed the problem was not Hormiga's.

The **Civic Record** (2026-08-12 → 08-16) is worth its own note: a project to
model policies over time. The research sessions mostly *deleted* the designs
that preceded them, `policy` won as the modelling primitive, and reading a real
document taught two things no amount of design had. The Civic Record window
made the projection visible.

---

# Sync

**2026-08-27.** Built merge-first: the merge is the hard part and everything
else is transport, so the merge was built and tested before any wire existed.
Device identity is an X25519 keypair that never travels, and pairing shows a
short authentication string so a person can see what the machines agreed on.

---

# Dates, and a query language that knows what today is

**2026-08-28.** `date:` predicates threaded through every query-backed block —
`date:future`, `date:recurring`, `date:undated`. Void Core's query verb cannot
know what today is, so the clock enters at Hormiga's seam, and the golden
render pins only the two predicates that do not depend on it. A golden that
expires is a golden nobody trusts.

---

# 2026-09-01 — preparing for publication

The repository was made ready to be public. Changes worth recording:

- **The site colophon is editable.** "Built with Void Hormiga" was hardcoded in
  the footer — the one string on a generated site the operator could not
  change. It is `config set site.colophon` now; unset prints the credit, any
  value replaces it, `none` prints nothing.
- **`render-site` stopped guessing its document.** With no document named, the
  headless renderer inherited the GUI's `cur_doc` initialiser — a hardcoded
  mantle name — and would render a *newsletter* as a website, write it as
  `index.html`, shrink the sitemap to one page, and return ok. It now falls to
  the active mantle. Naming the document still wins and is still the advice.
- **`effect pack-database`.** A `.miga` could previously only be made from the
  GUI, so a database an agent operates could not produce a portable bundle at
  all. Bundle keys now preserve the assets folder's real name, because image
  fields resolve relative to the *database* — a bundle that renamed the folder
  on the way in would restore photos the document could no longer find.
- **The record was de-identified.** A partner organization's field reports,
  data, and name were removed from the repository and this log. Their findings
  remain, credited to "the field agent," because the findings are the useful
  part and several of them are the reason particular code is shaped as it is.
- **Publication hygiene.** `.gitattributes` (the tree was mixed LF/CRLF and a
  stray `sed -i` had silently rewritten an entire file); `.gitignore` extended
  to cover runtime sidecars, the agent config, and two vendored libsodium
  metadata files that hard-code the builder's home directory.
---

# 2026-09-02 — a second client, GitHub Pages, and a decision about language

Two things happened on the same day and they belong in one entry, because the
second is the answer to a question the first asked.

## A field report from a client that is not an outreach organization

The first field report from a client that **is not an outreach organization**.
Adopting it was the point, which is to say finding where the vocabulary runs
out. It ran out in twelve places on day one, and the report keeps six
**defects** apart from six **absences** on purpose. The report itself is not in
this repository: it describes a client's site and data, and those stay with the
client ([what may be public](/concepts/foundation/what-may-be-public.md)). Its
findings are folded in below.

**Two of the six defects were live on a real community organization's website
at the time**, which is the strongest argument the report makes for adopting a
client whose needs are wrong on purpose.

Fixed the same day:

- **D1 — every page this renderer has ever produced was invisible without
  JavaScript.** `.reveal` starts at `opacity:0` and only `app.js` ever added
  `.in`, so a visitor with scripting off got the header, the hero and the
  buttons over an empty page, with nothing to indicate anything was missing.
  Every event card, directory entry and flier on the community site was a
  `.reveal`. The fix is the three-line `<noscript>` that `src/render/site.cpp`
  had already argued for in a different context, and it turns the animation
  *off* rather than faking it: a no-JS visitor is owed the content, not the
  choreography.
- **D2 — `.site-head` hardcoded white.** The one rule in the stylesheet that
  stated a colour instead of reading a token, sitting directly under the block
  that computes label colours from WCAG relative luminance. Its own contents
  were tokens, rescued against `--bg`, so on any dark ground the brand sat at
  about 1.3:1 — and not only on a dark `theme.bg`: with the default `theme.dark
  1`, every dark-mode visitor to the live site got it.
- **D3 — `.meta a` had no colour**, so the "Watch on YouTube" line under every
  `video` block rendered in browser-default `#0000EE`.
- **D4 — `narrative` behaved differently in the two renderers.** The email kept
  the author's line breaks and linkified bare URLs; the website did neither.
  `AGENT-GUIDE.md §8` documents the linkification without distinguishing them,
  and the guide is what an agent trusts — so the fix makes the guide true rather
  than narrowing it. What the divergence had cost, measured: a site with no
  lists at all, two long lists as one hyphen-joined paragraph
  each, and every ordinary paragraph its own block rune. `linkify` grew a style
  seam at the same time, because the email's inline `color:inherit` is right
  there and wrong on a page that has a stylesheet.
- **D6 — the data mantle name is hardcoded, and being wrong about it was
  silent.** Naming the data mantle after the organization is the obvious first
  move for a new client, and it is what this one did: every command succeeded,
  `validate` said `valid`, and `render-site` reported `ok` with every gallery
  empty and no asset staged. The report explicitly asked for the *cheap* fix
  rather than the expensive one — a warning at render time, not a configurable
  name — and that is what shipped. Whether an organization's data namespace
  should permanently be called `demo-org` is now
  [Q57](/developer_questions.md).
- **Part 3 — there was no operator escape hatch for the stylesheet.** Three
  two-line cosmetic defects on a live public site, each unfixable by the person
  whose site it is, because `render_site` unconditionally writes `style.css`.
  A `custom.css` beside the database is now staged and linked after the built
  one. Not a loosening of the render seam and the distinction is the design: a
  *field* would be a way to get authored text into a public page through the
  model, which `video` already refuses; a *file* is the operator's own machine
  and their own hand, and a `<link rel=stylesheet>` cannot execute anything
  whatever it contains. It is the pattern `fonts/` has used since it shipped.

**D5 was a misread, and the guide was the reason.** `related` is Void Core's
*tag*-proximity verb (`usage: related <tag>`) and has never reported edges;
`links <rune>` is the verb that does. `AGENT-GUIDE.md` warned that `link` does
not appear in `related` without ever naming the verb that shows it, which is
how an agent following the guide gets a false negative from the recommended
check. The guide now names `links`, and the observation that Void Core's
`(no neighbors)` is misleading when the ref names a rune with edges went
upstream as `MESSAGE_FOR_VOIDCORE_hormiga-related-verb-2026-09-02.md`.

Also from A6, the "small things, no ask attached", all three of which had an
ask attached the moment anyone looked:

- **`image_grid.columns` was declared, labelled `combo:2,3,4`, offered in the
  inspector, and read by nothing.** Layout came entirely from the stylesheet's
  `auto-fill`, so getting one image to fill its column meant discovering
  empirically that `span 4` yields one tile and `span 5` yields two. The
  report's sentence for it is the one to keep: *a field that does nothing is
  worse than no field.*
- **`og:title` was the page title**, so a home page shares to social as "Home".
  There is a share title on `page` now, and an unset one falls back to
  "<page> - <site>" rather than the bare word.
- **`divider_style` gained `bar`** — a validated coloured swatch strip. A
  brand's repeating device and an organization's banner stripe are the same
  request. The colours are validated rather than escaped, because there is no
  such thing as a safely escaped arbitrary CSS value.

## The language decision

The report's A3 asked for `config set site.languages 'en'` — a way to build one
language, on the grounds that a client with no Spanish copy gets a nav
button promising Spanish and a sitemap of duplicate pairs.

**The author declined it**, and the reasoning is now a commitment rather than a
preference:

> instead of opting to NOT have multi language, the ask should've been "have
> better and more robust translation tools", so its easier for a site to be in
> english and spanish. … the website itself should still prioritize multiple
> languages. We don't want to be lazy in our development. We want MORE
> features, not less.

Two things followed from taking the evidence seriously and the remedy not:

1. **The duplicate-pair worry was already answered and the report did not know
   it.** Every page carries `<link rel="alternate" hreflang="…">` in both
   directions plus `x-default`, which is exactly the mechanism search engines
   document for one page served in two languages. It is not an SEO liability;
   it is the SEO answer.
2. **The real defect is that nobody is told.** `text()` falls back from
   `title_es` to `title_en` silently, so a site can be 0% translated, render
   `ok`, publish, and put a Spanish URL in front of a Spanish-speaking reader
   with an English page behind it — the same class of silence as D6.

So: a render now reports how much of the page was written in the language it
was asked for, and **`effect translation-report [lang]`** writes a *replayable
script* rather than a list — every gap as a `set <rune> <field>_es '<the
English text>'` line with the source text already in place, grouped under the
`use <mantle>` that makes it apply. A translator edits the right-hand sides and
replays it with `--script --atomic --actor`, so translating is a logged,
attributed, replayable batch like every other change. See `src/app/translate.cpp`.

## GitHub Pages

Phase E has said "deploy holidays (folder, GitHub Pages)" since the roadmap was
written, and `hol_github` has been in the Antfarm palette — a label, a colour, a
`site` input port and a `repo` field — with nothing reading any of it. That is
D6's and A6's lesson at the scale of a whole holiday.

`src/publish/github.cpp` speaks the Git Data API: blobs, a tree, a commit, a
ref move. Notes worth keeping:

- **No `base_tree`.** With one, a publish is a patch over the last one and a
  page deleted from the model stays live forever. Without one the tree *is* the
  built folder and the deploy is a mirror — which is what `site/` already is of
  the database.
- **`.nojekyll` goes in the tree, not in `site/`.** GitHub runs Jekyll over the
  branch otherwise and silently drops every path beginning with an underscore.
  It is a property of this host, so a Cloudflare deploy has no business carrying
  it.
- **`CNAME` is written whenever a `hol_dns` node is wired in.** GitHub reads
  that file, not an API field, as the authority on the custom domain — so a
  deploy that omits it silently unsets a domain configured in the web UI.
- **The commit sha is the `vendor_id`.** Rollback is a force-update of the ref
  back onto it and uploads nothing. On Cloudflare the id has to be recovered
  from a preview URL; here the history Hormiga keeps and the thing the host
  needs are the same string, which is the shape `web-platform.md` wants from
  every host.
- **It enables Pages on first publish**, which is half of what A5 said
  `deploy-site` could not do. The other half — creating a Cloudflare Pages
  project — is still manual.

Two host glyphs meant lifting `find_host` and `host_token` out of the two
functions that had a copy of each, and that **fixed a real asymmetry rather
than only removing duplication**: `rollback_site` read `token_file` only, so a
host configured the recommended way — `token_key` in the vault — could publish
and could not undo. The one operation an operator reaches for when something
has gone wrong in public was the one that could not find the credential.

**`effect check-host`** is A5's actual ask: the sibling of `check-store` for the
other one-way door. It performs the smallest *real* reads a deploy performs and
never asks a vendor whether a token is valid — the report supplies fresh proof
for that rule, an account-scoped Cloudflare token that answers `Invalid API
Token` to `/user/tokens/verify` while working perfectly against every account
endpoint. It reports several lines rather than a verdict, because "can I
publish?" is four questions with four different fixes and only one of them is
the credential. The GUI's "Test this token" button became "Test this host" and
calls the same verb.

## What was deferred, and where it went

A1 (an `audio` block, a `release` glyph, a `track_list`), A2 (media into the
object store), A4 (a gated block and a little per-visitor state) are design
conversations, not fixes. They are [Q54–Q56](/developer_questions.md) with a
lean on each. The report's own note that a solver counter is analytics — a
different product and a privacy question this project has not asked — is
recorded there too, so nobody builds it on the way to the other two.

## And a second note arrived the same day

While the above was being built, the author left seven items from a hands-on
session with the app: renaming a note, an error linking images, choosing brand
images from the asset library rather than uploading, a Save button in the
Builder, text wrap on the canvas, a deleted page's old URL, and — the big one —
**registering a custom component with the Builder the way a host registers a
widget with Void Maiz.** Six of the seven were built the same day; what each
turned out to be is below.

## The seven items, and what they turned out to be

Six of the author's seven are built. Written up in
[builder-roadmap](/concepts/sections/builder-roadmap.md); the two that are worth
recording here are the ones where the reported symptom was not the defect.

**"Cant rename notes"** was not a missing widget. The Data tab's detail pane has
had a rename box since it was written, and `draw_data_body` deliberately skips
`note` and `rule` runes because both have their own tab — so the one surface
that could rename a rune never showed the runes in question. The control is in
`ui/widgets.cpp` now and both tabs call it. It returns a bool meaning *your node
reference is now dangling*, because a rename reprojects and a caller that keeps
reading `sel` is reading freed memory; making that the return value is the only
way a third caller cannot get it wrong.

**"Cant link images together? or there's a weird error"** was not about images
and the CLI path was fine. The Data tab built its command by string
concatenation, so a relation typed as `goes with` reached Void Core as
`--relation goes` — the link written, under a relation nobody asked for, in
silence — and one containing an apostrophe produced *unterminated quote (SPEC
§6.1)* at somebody who had typed a word into a text box. That is almost
certainly the weird error. Both halves go through `json_arg` now.

**"A deleted page should route to 404"** contained its own diagnosis in a
parenthetical — *"cuz i guess the link still exists"*. `render_site` wrote one
file per page and removed nothing, so deleting a `page` rune took it out of the
nav, the sitemap and the model, and left its HTML in the folder the deploy
uploads. The old page stayed live at its old URL, forever, showing content the
database no longer contained. There was already a themed 404; what was missing
is that **`site/` is a mirror of the document** — the property the GitHub
deployer builds its commit with (no `base_tree`), applied one layer earlier so
it holds for every host.

The other three: brand images are chosen from the organization's own `image`
runes and a browsed file now mints one (an upload that does not become a rune is
an asset the organization cannot find again); the Builder has a Save button with
a live unsaved count, because the writing was never the missing part and being
told was; and documents can be renamed and deleted, the Void Core verbs that
were listed as blocking having landed some time ago with nothing to tell the
roadmap.

**Two files split, on the ratchet's evidence rather than on a hunch.**
`ui/documents.cpp` took document and template management out of `builder.cpp`
(nothing in it draws a canvas or reads a selection — it is the "documents as
projects" enabler, living in the file it was first typed into), and three
controls moved to `ui/widgets.cpp`, whose header has said since it was written
that a widget every section uses belongs to none of them.

## And the direction that came with them

The seventh item is a registry for custom page elements, and the author opened a
second question in the same breath: a registry for custom **data types**.

> Like do we really think that a 3D object type is as needed as a contact,
> event, or image? Contacts, events, and images are super universal. But 3D
> object is a bit more specific. Heck, what if its a unity game showcase, and
> the data type is webgl Unity games? that's super specific!

That reframes [Q54](/developer_questions.md) — the audio block that report
asked for — from *should we add audio* into *is a glyph per medium the
right shape at all*. Both are written up: [Q58](/developer_questions.md) for
elements, [Q59](/developer_questions.md) for types.

The finding worth carrying into that work is that **most of it already exists**.
A glyph declaration is data; placement, tags, undo, merge, `.miga` and replay
are Void Core behaviour that does not know which glyphs exist. The first rung of
both questions is the same one: let a declaration come from a file beside the
database. What is genuinely new is a render per (glyph × domain) with an
explicit *skip* for email, a canvas preview that resembles the output — the same
wall the canvas text-wrap item runs into — and, only for Q58, script on a public
page. That last one is where every refusal in this codebase already points, and
the shape that survives is the one `custom.css` took the same day: a file beside
the database, never a model field, because model data arrives by import and by
sync from a device somebody else was using.

## Void Core answered the same day, and both "neither blocks us" items were worse

`MESSAGE_FOR_VOIDHORMIGA_related-signpost-and-two-holes-2026-09-02.md`, shipped
in **0.2.13**, consumed and deleted per rule 4.

**The signpost is in, worded as we suggested.** `related <rune>` now answers
`(no tag neighbors; 'x' is a rune with 1 link - try 'links x')` — but *only*
where the answer was already empty and the ref names a rune with at least one
edge. They checked the case our own reasoning implies hardest: a rune name that
doubles as a real tag still answers about the tag and never mentions the link.
They declined to make `related` report edges, which is what we asked for. It
still returns `ok: true`, because it found what it was asked for; nothing that
branches on `ok` moves.

**Q50.2 was not "ignores the flag".** `relate <tagA> <tagB> [weight]` takes the
weight *positionally* and there is no flag parsing at all, so `--relation`
landed in the weight slot and reached `atof("--relation")` — **0.0**. The
association was written at weight zero, "not near at all", which in a proximity
graph is the inverse of the intent, recorded as success. A silently inverted
fact rather than a dropped name, and plain typos (`relate a b abc`) went the
same way. It refuses now. **We are not exposed**: nothing in `src/`, the seeds,
the templates, the demo transcripts or the tests calls `relate` at all, and the
one hit is `reyna_import_smoke.cpp`'s list of allowed verb names.

Their framing is worth keeping, because it is a correction to how we reported
it: *"neither blocks us"* was too generous, and a defect we had characterised as
cosmetic was writing wrong data.

**Q50.1 was four verbs, not one.** `link`, `links`, `unlink` and `journal` were
all missing from the flat `verbs` string `--describe` prints — including the
verb we had just told an agent to use instead of `related`. They acted on the
*diagnosis* rather than the symptom: there is nothing to introspect (the router
is an if/else chain across five files with no registry), so instead of
pretending otherwise the list is now **checked** by a CI test that extracts every
verb the families answer to and diffs both directions, phantoms included.

**And one back to us.** They point out that the half of the incident that
actually misled the field agent was ours: their empty answer was ambiguous, but
our guide sent the agent to the wrong verb and told them to expect nothing from
it. They also note that `relate`/`link` have the same shape-confusion one layer
up, with no fix available on their side that would not be guessing at intent —
an agent writing `relate a b` when it means `link a b` gets tag proximity, `ok:
true`, and no signpost. The guide now says plainly that `relate` is about tags
and takes no flags.

Upgrading is drop-in — additive, ABI unchanged. The vendored DLL is picked up by
the ordinary build.

## Sound, and icons that were already in the building

**The `audio` block.** That report's A1 rung 1, and the reason it
went in ahead of the registry questions is that it is the part that is certainly
right: an organization with a podcast, a recorded meeting or a
Spanish-language radio spot has the same absence that client's site had, and for
that organization the recording is often the most accessible thing on the site
because it does not require reading.

Two decisions worth keeping:

- **No facade, which is the opposite of `video` and for the same reason.**
  `video` ships a click-to-load facade because a YouTube iframe reports every
  visitor to Google whether or not they press play. Nothing here leaves the
  organization's own site, so the honest thing is the plain element:
  `preload="none"` fetches no audio until somebody presses play — the same
  promise, kept by the standard rather than by our JavaScript — and a native
  `<audio controls>` works with scripting off, which after the `.reveal` finding
  earlier the same day is a property to choose on purpose.
- **`src` is a file and not a data rune, and that is a decision with a
  deadline.** There is no `audio` glyph to tag, query or link to the event it
  was recorded at, because [Q59](/developer_questions.md) asks whether a glyph
  per medium is the right shape at all. Adding one now would pre-empt that
  question in the direction it argues against. The block that plays the file is
  certainly right; where the file's metadata lives is still being decided.

The MIME tables in `publish/cloudflare.cpp` and `platform/preview_server.cpp`
both learned audio at the same time. Neither knew what a `.mp3` was, so the
block would have played locally and offered a download on the deployed site —
the worst place to find that out.

**Icons, and nothing was downloaded.** The ask was *"if we can download some
icon assets from somewhere"*, and the answer is that both halves were already
vendored, each for the surface it suits: **Font Awesome 6 Solid** merged into
the ImGui atlas (right for a GUI — one glyph, one draw call, inherits colour and
DPI) and **Lucide** as SVG path data for the web renderer (right for a page,
where an icon font blocks first paint, renders as a box when it fails, and is
invisible to a screen reader). Font Awesome had been loaded since the map
markers shipped and used for nothing else.

So `glyph_icon()` is one table in `app/app_internal.hpp` rather than a tenth
parameter on `block()` — an icon is a property of THIS front-end, and putting it
in the glyph declaration would push a desktop concern into the model that the
web renderer, the newsletter and every headless run have to ignore. An unlisted
glyph falls back to a neutral square, because a palette where some rows have an
icon and some have blank space reads as broken rather than as sparse.

The one mechanic worth remembering: window titles are
`ICON " Name###Name"`. ImGui hashes the part after `###`, so every window kept
the id it has always had and nobody's saved dock layout moved. Without it,
adding an icon would have silently renamed four windows and reset the workspace
of everyone who upgraded.

Still owed: the Antfarm and Allomone palettes are drawn by Void Maiz
(`maiz::edit_canvas`), so icons there are an upstream ask rather than something
to patch in here.

## A third client, and the evening the app would not open

A third client, and the difference that produced every finding: **one person
publishing about themselves**, where the first two clients were organizations.
A multi-page site deployed to GitHub Pages — and
`check-host` passed all four checks on the first try, which is the first
independent use of the day's earlier work.

### The crash, which was ours twice over

The author, in the middle of it: *"i can't open hormiga. i double click the
desktop shortcut … it briefly opens for a bit (with the terminal) then it
closes."*

`std::clamp(v, lo, hi)` has a precondition — `hi >= lo` — and violating it is UB
that libstdc++ with assertions turns into `abort()`. `draw_data_section`
computes two pane widths as *at least this readable, at most this share of the
space*, and both bounds cross in a narrow window: the first below 275px, the
second whenever the remaining width is under 270px, **which its own 160px floor
guarantees**. The pattern is the natural way to write that constraint, it is
everywhere in layout code, and it is a hard abort rather than a visible glitch.
`clamp_fit` now takes `lo` when the bounds cross, on the reasoning that a
minimum readable size that overflows can still be read and dragged back, while
taking `hi` collapses the pane to nothing — which looks exactly like the crash
it replaced. A third crossing site in the calendar (an event longer than the
visible hour range) was found by the same grep and fixed.

**Why it fired that evening was the second half, and that half was mine.** The
same day's icon work put icons on window titles as `ICON " Data###Data"`, on the
reasoning that ImGui hashes what follows `###` so the window id would not move
and no dock layout would either. The id was right and **the reasoning was
wrong**: `imgui.ini` keys settings by a different hash —
`CreateNewWindowSettings` skips to the `###` marker and hashes from *there*, so
a saved `[Window][Data]` is `hash("Data")` while a window named
`"X Data###Data"` looks itself up as `hash("###Data")`. Every saved entry was
orphaned. Position, size and dock assignment gone, silently, and the Data
section came up narrow enough to cross the clamp.

The titles are plain names again. Icons stay everywhere they cost nothing — the
Builder palette and its drag ghost, the document toolbar, the Data "+ New" menu,
the Notes tab. **Putting one on a window title needs an `imgui.ini` migration
first**, and that is a deliberate piece of work rather than a decoration; the
note lives at the call site so nobody re-adds it casually.

Two lessons worth separating. The clamp was a latent crash any narrow window
would have found, and it was not mine. The rename was mine, and its shape is the
one to remember: **a change that "keeps the id stable" is a claim about two
hashes agreeing, and I checked one of them.**

### The `download` block

That client's blocking gap, and their diagnosis was unusually complete: three
of the four pieces already existed. `link` emits the right markup,
`stage_site_asset` is type-agnostic and would have staged a PDF correctly, and
`resource` (`path`, `topic`) was declared, editable in the GUI, and **rendered
by nothing** — the third instance of that trap in a week, after
`image_grid.columns` and the whole of `hol_github`.

Their four leans were all taken, and two are worth recording:

- **`file` accepts either a path or a `resource` rune name.** One field, two
  forms, and the dead glyph becomes reachable without inventing a second block —
  the way `audio.cover` already resolves an `image` rune name.
- **`.html`, `.svg`, `.js` and friends are refused, out loud.** They raised this
  against their own proposal, and the comparison they drew is exact:
  `custom.css` is a file and not a model field precisely because model data
  arrives by import and by merge, and a merge that can publish an executable
  page on the organization's own origin is a hole. The refusal is a closed list
  of dangerous extensions rather than an allow-list, because an allow-list would
  refuse the `.zip` of photos an organization actually wants to publish.

**No clearance gate, deliberately.** `directory` publishes a query result so it
must ask permission per person; this publishes the one file an author pointed
at, and their sentence for it is the right one: *naming the file is the
consent.* A `download_grid` over `resource` runes would inherit `directory`'s
question and can arrive later with that conversation attached.

One personal document surfaced it; the thing is general. A flier PDF, the bylaws, an annual
report, a know-your-rights sheet, a printable calendar — the documents an
outreach organization is most often asked for, and until now the answer was to
host them somewhere Hormiga does not manage.

### `site.languages`, which was accepted, stored and ignored

The trust bug, and it is partly a documentation-shape failure of mine.
`app/translate.cpp` opens by QUOTING the earlier client's ask — `config set
site.languages 'en'` — in order to record that the author declined it. An
unlabelled blockquote reads as a contract, the next client's agent set the key, Void
Core's free-form `config` accepted and returned it, and nothing anywhere read
it. Their framing is the one to keep:

> A config key that accepts, stores and returns a value it does not act on is
> worse than a missing one, because the read-back confirms it.

The feature is still declined, so the fix is that the key stops pretending:
`render_site` warns once, names the decision, and points at
`effect translation-report`. The quote in `translate.cpp` is now labelled as
declined. Void Core's config cannot know which keys an application honours — the
check has to live at the seam that would have honoured it, which is why it sits
in `translate.cpp` rather than in the renderer.

### What was recorded rather than built

`role` before `project` ([Q60](/developer_questions.md),
[Q61](/developer_questions.md)), on the report's own ordering: *"`role` removes
a parser that will break; `project` removes labels that are merely wrong."* The
client's site currently parses its history back out of `narrative` prose with
a line-shape convention — a parser over presentation, which inverts this repo's
first ground rule and breaks the day a person edits the block by hand.

And one diagnostic worth stealing, from A2: **a privacy control that is
meaningless for the data it guards means the data is not what the block is
for.** `directory` refusing to publish a creative project without
`clearance:public` is not the gate misbehaving; it is the gate correctly
reporting that the block is being borrowed.

## 2026-09-03 — the third client's second round, and four asks that were already on the list

Five of the seven items were built the day they arrived. What makes this round
worth its own entry is that **most of it was already somewhere in the OKF**, and
the report is what made the connections legible.

### D2 — a bundle that was correct, and a site that was correct, and a broken combination

The worst-shaped bug in a while, and the report's own sentence for it is the one
to keep: *"the site was correct, the bundle was correct, and the combination was
broken."*

`download.file` is documented as "a path relative to the database", so they put
a document in `papers/` beside the database. The render staged it, the deploy
published it, and `effect pack-database` wrote a `.miga` that **silently did not
contain it** — because `pack()` bundled the assets folder and nothing else.
Opened anywhere else, the block reported "This file is not available", correctly
and unhelpfully. Every individual step said `ok`, and the AGENT-GUIDE's own
table *documents* that only `assets/` travels — so nothing was wrong except that
no one connected the rule to the block that invites you to break it.

`pack()` now takes every file the MODEL points at, and the interesting part is
where the list comes from. Not a hardcoded set of field names — that is exactly
the trap this codebase has paid for three times (`image_grid.columns`,
`hol_github`, `resource` were all declared-and-read-by-nothing) and pointing it
at data loss would be worse. It asks the **glyph declaration**: a projected
`SceneField` carries its `editor`, so a field an operator picks a file for is
declared `path`. Add a glyph tomorrow with a `path` field and it is bundled
without anybody editing that function.

**And a credential does not come along.** `hol_static_host.token_file`,
`hol_object_store.secret_file` and `hol_sqlite.file` are all paths beside the
database, and a `.miga` is *not encrypted* — its own docstring says it carries
the organization's data in readable form. None of them is declared with a `path`
EDITOR, because an operator types those through the Antfarm rather than through
the widget registry, so asking the declaration is what keeps them out. That is
not luck but it is not a guarantee either, so there is a second lock by file
shape (`.key`, `.token`, `*secret*`, …). Both would have to be wrong at once.

### A5 — the bilingual commitment, one layer down

The sharpest argument in the report, and it is ours quoted back at us:

> Given the position you took declining `site.languages` — that Spanish is not a
> translation of the site, for many readers it *is* the site — this is the same
> commitment applied one layer down.

`organization` declared `bio` and no `bio_es`; `image` declared `description` and
`alt` and no `_es` for either. So `directory` and `image_grid` — the two blocks
that put an organization's own **content** on a page — published one language of
prose whatever page they were on, and `translation-report` called the site 96%
done while every project description printed in English on the Spanish page.
The one text a visitor came to read was the one text that could not be
translated.

The rule that resolves it was already written in the guide: *per-language
THINGS get sibling runes and a `lang:` tag, per-language STRINGS on one thing get
the `_en`/`_es` suffix.* A description is a string on one thing. `bio_en`/
`bio_es`, `alt_en`/`alt_es`, `description_en`/`description_es`, with the legacy
field still read last so no existing database loses a word, and one shared
`lang_text` helper so `published.hpp` and the renderer cannot drift.

**And the warning can be cleared now**, which was the other half. An email
address has no Spanish, so counting `label_es "someone@example.org"` as
untranslated made 100% unreachable — and their observation is the one that
mattered: *"a warning that cannot be cleared is a warning people stop reading."*
That costs every other warning this renderer prints, several of which were
expensive to earn. `untranslatable()` excludes addresses, URLs and
number-shaped values; a rune tagged `lang:none` opts out wholesale. A site whose
only untranslated values are a phone number now renders in silence.

### A6 and A9 — one field each, and each deletes a client's CSS

`hero` had `image`, `image_filter`, `image_dim`, `band_image`, `band_bg` — **every
one of them the background** — so a portrait put there was cropped to a 340px
band. `hero.portrait` is a round inset in front of it, which is the shape
`.card.person` already draws for a contact: a pattern the codebase had, on a
block that lacked it. It replaces 23 lines of their `custom.css`.

`narrative` rendered as one `<p>`, so a role, an employer, a date range and four
bullets were one paragraph at one weight. Their workaround was
`::first-line{font-weight:800}` — *"the first line of this paragraph is secretly
a heading."* `heading_en`/`heading_es` says it instead. Line breaks (2026-09-02)
had made the structure expressible and left the hierarchy not.

### Where this lined up with what was already planned

The author asked for exactly this reading, and four of the six absences turned
out to be things already on the list:

| the report's ask | what it meets |
|---|---|
| **A10** a glyph registry | **[Q59](/developer_questions.md)**, opened by the author the day before. Same question, from a client instead. |
| **A7** materials and gradients | **`🔨 presets`** in [builder-roadmap](/concepts/sections/builder-roadmap.md), started in July and never finished — now [Q63](/developer_questions.md). |
| **A8** a card that opens | `event_grid`'s `detail` axis, which already exists at the block level; `directory` has `display` (layout) and no depth axis. |
| **A9** heading hierarchy | **[Q60](/developer_questions.md)** (`role`) arriving as a visual complaint. |

Two of those collapse further. **A10's `record_grid` idea is what unblocks
Q59**: the hard half of [Q58](/developer_questions.md) is that a block needs a
renderer per output domain, and a *generic* grid over a declared type needs one
renderer total — so the data-glyph registry can ship without opening the
block-registry door at all. And **A7's preset-as-authored-bundle wants the same
loader** the registries want: a declared thing that ships beside the database.
Building either one carelessly builds half of the other badly.

They also supplied the constraint that makes a registry safe, unprompted, and it
is now recorded in Q59 as a hard rule: **the privacy seam must not become
configurable.** `directory`'s clearance gate is trustworthy *because* it knows it
is publishing people; a generic grid over user-declared types cannot make that
promise, so a declared glyph must never flow through `directory`.

### What they are owed

An answer, not a feature. Their closing question — *is a declared data glyph a
thing Void Hormiga wants to have, or does the glyph set grow by hand?* — is a
decision only the author can make, and it has now been asked twice in two days
from two directions. They maintain workarounds that are written differently
depending on whether they are temporary, which is a fair reason to want to know.

## 2026-09-03 — what a glyph actually is, and a message that is architecture

A long design conversation with the author, sent upstream as
`MESSAGE_FOR_VOIDCORE_hormiga-rune-kinds-and-the-glyph-split-2026-09-03.md`. It
started from [Q59](/developer_questions.md) — may an organization declare its own
record type — and did not stay there, because the honest answer turned out to
depend on what a glyph *is*.

**The finding: `glyph` is doing two unrelated jobs.** It is the SCHEMA — which
fields exist, what shape `content` has, a fact true in every mantle and every
context — and it is the PRESENTATION — `hints.color`, `face`, `ports`,
`editors`, `labels`, plus our own `else if (n->glyph == …)` chains, which are
facts about a rune *in a modality*, one per modality.

The conflation was natural: for every application built so far there is exactly
one presentation per type per surface, so the two are in bijection and the
distinction never pays rent. It stops working the moment a rune has more than one
representation — a sprite, a sound, a card, a paragraph in an email — because
then the presentation is not a property of the rune, it is a **function from the
rune to a modality**. And once it is a function it can be *derived* rather than
authored, which is the author's original intent for the whole structure: a rune
is the representation-independent thing, and a glyph is what some renderer —
eventually a model — makes of it.

**This changed the Q59 recommendation's reasoning, and strengthened it.** A
hand-written renderer per type is a stopgap standing in for a generative one, so
hand-adding `project` with bespoke render cases deepens the stopgap. A generic
`record_grid` is a rendering *derived from the declaration* — a dumb deriver in
the right shape, swappable later. It is not a compromise made to keep the
registry cheap; it is the only option pointed where the architecture is going.

**Three kinds of rune** ([Q64](/developer_questions.md)). Entity, action,
attribute — because *"superman flying across the sky"* is two entities, an
action and a domain, and Void Core can express only the entities. The argument
that carries it is **arity**: an edge label can express only a binary relation,
and that sentence is ternary. Reifying the verb as a node with typed ports is the
standard answer (RDF reification; neo-Davidsonian event semantics) and is exactly
an interaction net agent — the model Void Maiz already implements. Not a new
mechanism; the existing one applied to verbs instead of only to nouns.

The author's first naming — Gamma/Delta/Epsilon — was withdrawn on evidence:
`../VoidMaiz/include/voidmaiz/reduce.hpp` already uses those letters in Lafont's
own sense *about glyphs*, and ε is the arity-zero **eraser**, close to the
opposite of "a concept carrying a value". "Verb" is likewise taken by the
dispatcher. Suggested `entity` / `act` / `measure`.

**Values on edges** ([Q65](/developer_questions.md)). When an edge points at an
attribute rune, the weight is the value: `player --[5.0]--> speed`. The attribute
rune supplies the **unit**, which is the strongest thing about it. The author's
criterion for when to use it is the useful part — *how much the number actually
interacts with the mantle* — sharpened here to: **if a number is read by rules
that produce new structure it belongs on an edge; if it is read only by renderers
it belongs in a field.**

**Hormiga's answer is no, for a mathematical reason rather than a conservative
one.** A weight is a magnitude; a date has no magnitude, it has a position. Dates
and coordinates are **points in an affine space** — subtract two to get a
duration or a displacement, add one of those to a point, but never add or scale
two points — while health and speed are **vectors**. That is exactly why "half of
September 3rd" is meaningless while "a quarter past twelve" is fine. Most of
Hormiga's numbers are points, so most of Hormiga keeps fields.

**A belief of ours that was wrong, corrected here.** We had assumed Void Core
stored numbers as text. It does not: `verbs_edit.c` parses every `set` value and
stores a JSON *number* when the token parses completely. The stringiness is our
own read side — `field_value()` stringifies and `doc_field_int()` re-parses. That
is one accessor to fix locally, not an upstream overhaul, and no change to number
storage was requested.

What we asked for instead is that a value **say what it is**: a field-level
annotation naming its measurement level (nominal / ordinal / interval / ratio)
and its unit. Four different things are all called "number", distinguished by
which operations are legal, and nothing in the model currently records which.

The two older asks went in the same message: glyph descriptors as a documented
host contract (which deletes our hand-maintained `glyph_fields()` duplicate), and
**glyph declarations living in the state document** — the one that actually
blocks Q59, because descriptors live on `VC_Manager` and a `.miga` therefore
carries runes without their meaning.

**Where the weight of that message actually is, on the author's correction.** The
first draft measured every ask in diff size and kept calling them small, which
understated it: the code changes really are additive, and **what is being asked
for is a moderate rethink of Void Core's own OKF.** Their `concepts/glyph.md`
opens with the conflation verbatim — *"it declares the rune's content fields,
which editor drives it, and how to summarize it"*, one schema clause and two
presentation clauses — and `concepts/rune.md`, `concepts/links.md`,
`concepts/tag-system.md` and `interaction-nets.md` each carry a sentence this
changes. The message now names those pages and separates the two costs in its own
table, because a small diff landing against documentation that says otherwise is
the worse outcome.

We also offered to draft a **quantity** concept page for them — measurement
levels, points versus vectors, units — since no such page exists and we worked
the material out for our own dates and coordinates. Offered as a message for them
to take or discard, not as an edit: ground rule 4 runs both directions.

## 2026-09-04 — Void Core answered all five, Void Mago tried to ship us, and a font path that was never resolved

Two messages arrived and both were consumed here (ground rule 4: the log is the
durable record, not the message file).

### Void Core 0.2.14 — all five asks shipped, one name declined on our evidence

`MESSAGE_FOR_VOIDHORMIGA_voidcore-all-five-shipped-0.2.14-2026-09-03.md`,
answering our message of the day before. Everything in
[the 2026-09-03 entry](/log.md) is now built: `glyphs` as a documented host
contract, `state.glyphs` + `glyph declare`, field-level `kind`, `kind` on the
descriptor, and attribute assertions with the `values` verb.

They varied us in three places and each variance is better than the ask:

1. **`glyphs` grew a resolver**, so a host reads one shape whether a descriptor
   was declared or registered, with `fields`, `kind` and `source` always
   present. `source` is what makes a declaration shadowing a registration
   visible rather than silent.
2. **Declarations joined the undo slice** (`mantles + active + glyphs`). Their
   reasoning: a schema is *authored content*, so a rune must never survive an
   undo that removed the declaration explaining it. The cost is O(the type
   vocabulary), not O(the data).
3. **The unit lives on the RUNE, not the glyph** — a new `measure` verb writing
   a `quantity` object beside `content`. We had written that the attribute rune
   supplies the unit and then asked for it on the glyph anyway; `health`,
   `speed` and `strength` share one schema and differ only in what they
   measure, so a glyph could not have carried it.

**Q64 and Q65 are answered and cleared from
[developer_questions](/developer_questions.md).** The naming is
`entity` / `act` / `measure`, taken with our reasoning — γ/δ/ε was declined
because Void Maiz already uses those letters in Lafont's own sense *about
glyphs*, and ε is the arity-zero eraser. They also declined the one thing we
suggested that would have quietly broken something: kinds are **not** a reserved
`kind:<k>` tag, because `kind:` is already an ordinary application namespace and
reserving it would have changed what every existing `kind:vegetable` tag
matches.

They offered to take our **quantity** page and wrote it themselves —
`../VoidCore/okf/concepts/quantity.md`. The offer was the useful part.

### What we did with it

- **`hormiga::glyph_fields()` is deleted**, which was ask 1's whole point. It
  was a hand-maintained second copy of every `"fields":[...]` in
  `register_glyphs`, and it was **already wrong**: `job` appeared twice, so the
  first arm won and answered `{org, deadline, url}` for a glyph that declares
  twelve fields and no `url`. A CSV of jobs mapped two real columns, wrote a
  field nothing declares, and reported that `pay`, `location`, `description`
  and six others were "no such job field" — a wrong answer delivered with a
  diagnostic. Nothing could have caught it, because a duplicate of a
  declaration never disagrees with the declaration; it disagrees with the other
  duplicate. It now reads `glyphs <name>` from the core.
- **`hormiga::declare_glyph()`** is a one-line helper and it earns its keep for
  the reason Core's Python binding grew the same thing: `register_glyph` takes
  JSON across the C ABI where a string is a string, but `glyph declare` is a
  *dispatcher command*, so the descriptor is one SPEC §6.1 argument. A label of
  `"Garden bed"` pasted in raw is three arguments and a refusal. It calls
  `maiz::arg` — Core's own exported encoder — never a quoter written here.
- **Their one question, answered with a test rather than a reading.** They
  asked whether Hormiga ever *reconstructs* a state document rather than
  round-tripping it, because reconstruction drops `glyphs`. Reading the code
  says we round-trip (`Storage::save` stores `export_state()` verbatim; the
  Palabra merge replaces only `mantles`). "We currently round-trip" is a
  property of today's code and a dropped declaration does not error — it turns
  an organization's own record type into runes nobody can read. So
  `tests/spine_smoke.cpp` now declares a glyph, saves through SQLite, reopens on
  a **core that registers nothing**, and asserts the fields come back and the
  descriptor is stamped `document`. It also asserts the other half: a merely
  *registered* glyph must NOT travel.
- **Five glyphs gained `"kind":"act"`** — `statement`, `revision`,
  `submission`, `deployment`, `incident`. Each records a happening whose subject
  is another rune, and each was already reified for Q64's arity reason. `event`
  deliberately is not one: an event here is the thing a person attends, and its
  fields are read by renderers rather than filled as the roles of a verb.
  Marking it would be reading the English word rather than the model. `measure`
  is unused, which is Q65's answer standing: Hormiga's numbers are points.
- `link --weight`'s new refusal touches nothing — we never call it. The floor in
  `void.json` moved to `>=0.2.14`, because a 0.2.13 core answers `glyphs` with
  an empty descriptor rather than an error, which is the shape of failure a
  floor exists to refuse.

### Void Mago — two blockers, and the half of updating that is ours

`MESSAGE_FOR_VOIDHORMIGA_mago-shipping-and-the-update-client-2026-09-04.md`.
Mago staged this repository for the first time and refused to produce a package.
Both refusals were right and both fixes are here. The whole distribution story
is now [a concept page](/concepts/platform/distribution.md).

**`libwinpthread-1.dll`.** Both executables imported it. It lives in the ucrt64
toolchain directory and on no other machine in the world, and **no manifest
could have mentioned it** — it is a fact about how the binary was linked, not
about what the project declares. Found by reading the PE import directory, which
is a check nothing here does. `-static` under MinGW; `objdump -p` afterwards
names only Windows system DLLs and `libvoidcore.dll`.

**`fonts/` was promised and did not exist**, and fixing it found a third
blocker nobody had reported. `ships_beside_binary` resolves against the
checkout; there is no `fonts/` in this repository. But `desktop.cpp` had been
loading Lato, JetBrains Mono and Font Awesome from
`current_path()/vendor/fonts` — and an installed copy has no `vendor/` and is
not launched from a checkout. **Every `if (exists)` would have fallen through to
`AddFontDefault()`**, so the first device this was ever tested on would have
opened a window in a bitmap face with **no icons at all**: every section tab,
toolbar button and map marker is a Font Awesome codepoint, and a merge that
never happened draws them as blanks.

That is August's empty `site/fonts/` again, in the other front-end, and it is
worth stating as a rule:

> **A path that resolves on the developer's machine because two folders happen
> to be the same folder is not resolved; it is unfalsified.** `ship_dir` and
> `base_dir` are equal in a build tree and different everywhere else.

The whole vendored family is now staged as `vendor/fonts/` — the name it
actually has — so the build tree and the install tree have one shape, and
`fonts/` beside the binary stops colliding with `fonts/` beside the *database*,
which `void.json` declares as the organization's own faces.

`mago stage voidhormiga --platform windows-x64` now reports six files, no
unresolved imports and nothing missing.

### The update client

Built, in three pieces with one decision-maker.

- **`src/update/`** holds every decision and links the standard library,
  libsodium and the vendored JSON — no window, no Void Core, no session, no
  org. `tools/check_layering.py` enforces that, and the reason is not tidiness:
  *the one machine you cannot attach a debugger to is the one an update broke*,
  and the ordinary reason somebody wants a newer Hormiga is that this one will
  not open their database.
- **`voidhormiga-cli update`** runs in `main()` before any session exists — the
  same argument as `--restore-backup`: **a recovery tool that requires a
  working system is not a recovery tool.**
- **`src/ui/updates.cpp`** contains a thread, a modal and a settings block, and
  no decisions. Both surfaces print `update::describe()` on the same offer, so
  the window and the terminal say the same words.

`void.json` said *"no silent updates: the user is told an update exists and
chooses it"*, and taking the first half seriously is what shaped the design. **A
check is a network request a person did not make.** So the preference starts at
`unasked` and a fresh install's first update-related event is a question about
*the check*, before one exists. Two things fell out of that:

1. **The preference is not `config set`.** Everything else in Settings is
   config-tier and rides the saved org — so "don't ask me about updates" would
   have been attached to whichever database was open and would have travelled to
   another device on the next merge, answering a question that device was never
   asked. It lives in `%LOCALAPPDATA%/VoidHormiga/updates.json`, the suite
   folder, which is also the parent of each side-by-side version folder, so the
   answer survives the update it was given for.
2. **A near-miss, recorded because it was one line from shipping.** The obvious
   guard for "is a person looking at this?" was `on_shell_capture` — and the
   headless front-end sets it too, building a throwaway `HormigaApp` to render a
   newsletter from. An agent asking for a newsletter would have made a network
   request. It is an explicit `offer_updates` flag that only the desktop shell
   sets.

`tests/update_smoke.cpp` runs with no network at all. Most of its cases are the
*wrong* inputs, because every failure this client can have is silent: a version
compare that reads `0.1.10` as older than `0.1.9` does not error, it just means
nobody is ever told. A login page where a feed should be prints "up to date". A
mismatched installer left on disk is how a bad download gets run a week later by
somebody who found it in Downloads — so the digest check deletes the file.

`void.json` gained the `release` block Mago asked for. Without it a prompt can
only say "a new version is available"; with it, it says what changed and who it
affects — and `behavior_changes` is exactly the category **a version number
cannot express and a dependency resolver cannot see**.

### What is not proven, said plainly

`makensis` has not been run, no second machine has installed anything, and
nothing is signed. `voidhormiga-cli update --check` reaches GitHub and gets a
404, which is the correct answer while no release exists — a real exercise of
the transport and the status handling, and no exercise at all of a published
feed. The exit test is the same shape as collaboration's: **a second computer.**
The author's instruction was to get the installer ready and not launch it while
Allomone and Palabra are still moving, and that is exactly where this stops.

### One thing that is not ours

`ctest` reports `reduce_conformance` failing 8 of 25 cases. It is **Void
Maiz's** test, registered into our build by `add_subdirectory`, running Void
Core's reduce corpus. That corpus grew boxes, adapter ports and a `patch` rule
through Core 0.2.8–0.2.12; `../VoidMaiz/src/reduce/reduce.cpp` is untouched
since Maiz's initial commit. It is drift between two siblings, it fails our
build for a reason that has nothing to do with us, and per ground rule 4 it is
reported rather than patched. Every one of Hormiga's own 33 tests passes.

## 2026-09-05 — the download page, planned rather than built

The author asked for a plan for the other end of
[distribution](/concepts/platform/distribution.md): a stranger, a web page, a
button. Written as [download-page](/concepts/platform/download-page.md) and
deliberately tagged `status:proposed` — nothing on it exists yet, and a concept
page that reads like a record when it is a proposal is how an OKF starts lying.

It is addressed to two readers at once, which is unusual here and was the ask:
the reasoning is written out for the author, and §6 is a build brief an agent
can run.

**The finding that made it worth writing down.** The author's instinct was that
downloads should be simple, *"but due to the nature and structure of the void
core, it's possible"* they are not. That was right, and the specific place is
narrower and more interesting than expected:

> The website is GENERATED FROM THE DATABASE, so a download button is a rune
> with fields. Which means **a version number on the download page is data, and
> data goes stale** — the page, the update feed and `void.json` become three
> places one number lives, and only one of them is checked by anything.

**The fix is not to solve it but to remove it.** Attach a second, byte-identical
copy of each release's installer under a version-less name, and
`releases/latest/download/VoidHormiga-windows-x64-setup.exe` is permanently
correct. The page then states no version at all, cannot be stale about one, and
**a new release never requires redeploying the website.** The versioned asset
stays attached beside it, so a specific build is still citable.

**The blocks needed already exist**, which was worth checking rather than
assuming — the author's question was whether Hormiga can even put a download
button on a static site.

- `link` (`target` takes a page slug **or an external URL**, `link_style
  button`) is the installer button.
- `download` (2026-09-02, from a client's field report) stages a named file
  into the site, emits `<a download>`, and prints its type and size. It is right
  for `SHA256SUMS.txt` and for PDFs.

`download` is deliberately **not** the installer's route, and the reason is
hosting rather than capability: release assets sit outside git's object
database, while a 25 MB binary in a Pages branch is in that repository's history
forever, once per release — and `hol_github` base64-encodes every file into a
JSON body, so it would be a ~33 MB request on every deploy of the whole site.

**Two things the page states because the application already does.** Nothing is
signed, so SmartScreen will warn; the page has to say what Windows will say
*before* Windows says it, in the same words the update prompt already uses —
*the checksum proves the download arrived intact, not who built it.* And there
is no macOS or Linux build, which a page should say rather than let a visitor
discover by clicking.

**One HTML fact recorded so nobody rediscovers it as a bug:** the `download`
attribute on an anchor is ignored cross-origin, so a link to GitHub cannot force
a save on its own. It saves anyway, because GitHub sends `Content-Disposition:
attachment`. The result is right and the reason is the header, not the
attribute — which matters the day the hosting moves.

**Left open with a lean, not decided.** Whether the page should state the
current version at all. Lean: no, for the staleness reason above. The third
option — a little JavaScript reading `void-updates.json` at load time — is
named and explicitly *not* improvised: an author-controlled `<script>` is the
thing `download_refusal` and the `custom.css`-is-a-file decision both exist to
prevent, so it would be a block proposal with a design conversation attached,
the way `download` itself arrived.

---

# 2026-09-08 — the page detects your computer, and hides nothing

The author's instruction, in full: *"it should detect the system (linux,
windows, mac), and then provide the correct download for hormiga."* Also, the
same day: **the first download button is going on a client's site**, because
that site is experimental enough to be safe to break — so the first page that
offers Void Hormiga to a stranger is hosted by a client that is not an outreach
organization, and rendered by the same binary it is offering.

## The report that said no, and was right

The client's agent built the download page from
[download-page.md](/concepts/platform/download-page.md) §6 and then declined the
detection ask, which is the correct answer to a request that cannot be
expressed. Three walls, and the third is the one worth keeping:

1. It needs JavaScript, and there is no seam for author-supplied script. That is
   not an oversight — `custom.css` is a *file* and CSS-only for a stated reason,
   and an OS-detecting `<script>` in a rune field is the same shape as the
   `<style>` field that was refused. **They explicitly did not ask us to loosen
   it.**
2. §5(d) argued against detection on its own merits, and the argument is the one
   D6 and the `image_grid` language filter both taught: silence that looks like
   emptiness.
3. There is one build. Detection today can only tell a Mac visitor there is
   nothing for them, which is a sentence, not a feature.

So the page states all three platforms in three cards, and a Mac visitor learns
the truth without clicking. **Until the capability existed they did not fake
it**, because the fake would have been the thing §5(d) warns about. That is the
second time a client has been more disciplined about this codebase's own rules
than a shortcut would have been.

## What was built: platform sets

Their proposed shape, taken almost unchanged, with one deliberate widening.

- **`download` and `link` gained a `platform` field** — `windows-x64`, `macos`,
  `macos-arm64`, `linux-x64`, or `any` (the default, so nothing changed for the
  résumé and the flier PDF `download` was built for). It is the vocabulary
  `void.json` and `mago plan <app> --platform <name>` already speak, which is
  what makes it compose past the page that asked for it.
- **The widening: `link` carries it too, and had to.** The report asked for
  `download` only. But §3 puts the 7 MB installer on GitHub Releases, so **the
  installer button is a `link`** — a navigation to another origin, not a staged
  file. A `platform` field that reached only `download` could not have served
  the one page that motivated it.
- **A grid row holding two or more of them is a platform set**, decided by the
  renderer at build time and stated in the markup: `class="wrow platform-set"`,
  `data-yours="For your computer"`, `data-platform` per candidate. The badge
  text rides the markup rather than the script because one `app.js` serves both
  the English and the Spanish page.
- **`app.js` moves the matching card first and labels it. It has no branch that
  hides anything.** §5(d) is now satisfied by construction rather than by an
  author remembering it, which is the difference between a rule and a design.
  With scripting off none of it runs and the author's order stands — the same
  guarantee D1's `<noscript>` bought.

Two decisions inside it that are easy to get wrong:

- **Only the OS family is matched, never the architecture.** A browser will not
  tell you what architecture it is on; `navigator.platform` still says `Win32`
  on a 64-bit machine. Matching a family is a guess that is usually right and
  costs a mislabelled badge when it is wrong. Matching an arch would be a guess
  that is often wrong about the one thing the visitor cannot check. The arch is
  carried for the author, the filename and the release.
- **When the guess is unsafe, nothing is said.** Android and Chrome OS both
  report themselves as Linux, and a phone, a tablet and a Chromebook run none of
  these installers — badging the Linux card *"for your computer"* on one of them
  would be exactly the confident wrongness the whole design is arranged against.
  Unsure means silent, and silent means the page as rendered.

A `platform` value the renderer does not know is **reported and treated as
`any`**, because a typo that read as `any` in silence would give an author a row
that *looks* like a platform set and marks nobody's computer. That is the
`image_grid.columns` failure in a shape that matters more.

`src/render/site.cpp`'s budget went 2270 → 2295 for it, with everything that
could leave already gone: the vocabulary, the attribute and the complaint are in
`render/download.hpp`, the behaviour is `app.js`'s, and what is left in the
driver is the part that needs to know what shares a row.

## Three corrections to a page that had never been run

All measured by the client, all folded in:

- **The installer is 7.0 MB, not ~25 MB.** NSIS `/SOLID lzma` compresses the
  46 MB staged tree to 7,327,237 bytes — 15.8%. §3's argument for Releases over
  the site's `assets/` still stands on permanent git history and base64
  inflation, but 25 MB was carrying most of its rhetorical weight, and the page
  now says so about itself.
- **The apostrophe warning was over-cautious.** It read as though escaping were
  unavailable; a backslash-escaped apostrophe inside single quotes works exactly
  as `--describe`'s house rule #3 documents, and ten of them round-tripped
  through it on the live page. The true, narrower claim is that an *unescaped*
  apostrophe ends the argument.
- **§6.2's transcript is runnable**, which it was not when written. It was used
  nearly verbatim. That is the standard a build brief should be held to.

`translation-report` was accepted as the better answer to their withdrawn A3 —
and specifically the warning it prints (*"the es site fell back 90 times out of
90"*), because the silence was the problem, not the second build.

## What is actually blocking the button

**Not us, and this is worth stating plainly because it looks like it is.** There
are zero releases on `migriv24/VoidHormiga`, so the stable
`releases/latest/download/…` URL 404s. The page ships with a sentence where the
button goes, saying so.

And the release is blocked on a real bug that §7 step 3 caught, which is the
argument for that step existing: **Mago's generated `.nsi` writes a
`SetOutPath` with a forward slash in `vendor/fonts`, NSIS collapses it, and the
fonts install into a folder called `vendorfonts`.** An installed Hormiga
therefore has no icons and warns `no webfonts found beside the binary` on every
`render-site`. Diagnosed by rebuilding with backslashes; the write-up went to
the Mago agent. **No release until that lands**, because an install with no
icons is the first thing a stranger would see.

Phase E's exit test is *"a stranger downloads Void Hormiga from a page Void
Hormiga deployed, and it updates itself."* The page half is live and now knows
which computer it is talking to. The other half needs one character in Mago and
a second machine.

## Two messages drafted for the author to relay

Both at the repo root, both uniquely titled per the 2026-07-21 convention, and
both to be folded into this log and deleted when their replies land.

- a message to the client on platform sets — the capability
  they proposed, the one place it differs from their proposal (`link` carries
  `platform` too, and had to), the §6.2b transcript, the three corrections, and
  the D6 question back to them: **does their `demo-org` have anything in it?**
  That single answer decides whether the narrow gap above is what they hit or
  whether there is a third thing going on.
- `MESSAGE_FOR_VOIDMAGO_hormiga-installer-paths-and-the-stable-asset-name-2026-09-08.md`
  — the slash, with what the client could not see from outside: that `mago stage` is
  correct because `fs::path` forgives a forward slash and NSIS does not, so **a
  correct staging tree compiles into an installer that puts the files somewhere
  else** and nothing that inspects the tree can find it. Plus the survey that
  explains why nobody hit it: `vendor/fonts/` is the **first nested
  `ships_beside_binary` entry in the family** — every other project declares a
  single top-level segment — so it is the next project's bug as much as ours.
  A chokepoint `nsis_path()` is the suggested fix rather than the two lines.

  A second item is marked an **ask, not a defect**, and declinable: Mago emits
  only the versioned installer name, so the version-free copy the download page
  needs is a human duplicating a file at release time. It is the one unversioned
  manual step in a generated pipeline and its failure mode is the worst
  available — **updates keep working while the website button 404s**, because
  the feed points at the versioned name and only the page uses the stable one.

Recorded as NOT asked for, so it does not come back as somebody else's ask:
`mago feed` already warns correctly about a feed with no hashes and no base URL,
and the sha256 warning is load-bearing at our end — `update.cpp` refuses to
download a release with no usable digest, so a feed built without `--artifacts`
fails closed here and Mago's warning is what explains why.

## D6 is reported still open, and did not reproduce as written

The report says a data mantle not named `demo-org` still renders an empty site
with no warning. Reproduced against the binary, per the rule for reports: it
**warns correctly** — `mantle new theirorg`, an image rune, `render-site`,
and the output says *"the data mantle 'demo-org' is empty, but 1 image rune(s)
live in 'theirorg'"*.

What is true is narrower, and is a real gap: `warn_if_data_is_elsewhere`
(`render/assets.cpp`) returns early when the data mantle is **not** empty, so a
database with anything at all in `demo-org` and its real data somewhere else
gets no warning and a nearly-empty site. That is almost certainly the state the
report was written from. Not fixed here — lifting the guard costs one scene
projection per mantle on every render, which is exactly what the guard is for,
so the fix is a design call rather than a line. Recorded so it is not
rediscovered as new.

---

# 2026-09-08, later — Mago fixed it in a day, and we checked rather than believed

The reply to `MESSAGE_FOR_VOIDMAGO_hormiga-installer-paths-and-the-stable-asset-name-2026-09-08.md`
arrived the same day, shipping **mago 0.1.6**, and it opens with *"Item 1 has
landed. Go and release."* The message is folded in here and deleted, per the
convention. What follows is what we verified ourselves, because a claim that
something is fixed is a claim, and this project's rule for reports applies to
replies too.

## The separator: fixed, and checked against OUR manifest

They took the chokepoint rather than the two lines. `src/emit_nsis.cpp` has one
`nsis_path()` and every path written into the script goes through it. Their
argument for **not** normalizing at manifest parse is better than our suggestion
was, and it is worth keeping:

> `ships_beside_binary` entries are *portable* paths, and the declared form is
> correct exactly as written. The error was never in the manifest — it was in
> treating a script as a filesystem. Normalizing upstream would make `stage`,
> `feed` and `wizard` all speak NSIS's dialect to make one of them happy.

They verified by diffing the regenerated script against the hand-fixed one the
client compiled and installed, and reported it identical. **We verified
differently, on purpose** — a diff against a tested file is a claim about a file,
not about our manifest:

- `mago wizard voidhormiga --platform windows-x64` against this repository's own
  `void.json` now emits `SetOutPath "$INSTDIR\voidhormiga-0.1.0\vendor\fonts"`
  and `File /r "..\dist\voidhormiga\vendor\fonts\*.*"`. Both backslashed.
- Ran their general assertion over that real script rather than the toy: **23
  quoted path arguments, zero forward slashes.**
- Their whole suite passes, `nsis_smoke` included, and their test carries a
  `checked > 0` guard — *"an assertion that inspected nothing passes for the
  wrong reason."*

The toy family now declares a nested `vendor/fonts/` of its own. Our survey
table was what earned that: every declaration in the family had been one
top-level segment, so the fixtures only ever exercised the shape that cannot
break. The toy carries the hard shape now, permanently.

## The stable name: they took option 1 and added the part that matters

`stable_file` is in the feed beside `file`, produced by one rule differing in one
segment so the two cannot drift. They declined `stable_url`, correctly: the
versioned asset and the stable one do not share a base, so a URL composed from
`--base-url` would be confidently wrong. **The feed states the name; the page
that knows its own hosting composes the URL.**

The part we did not ask for is the part that fixes the failure:

> `stable_file` alone would have made the name checkable by a person. It would
> not have made anything *check* it — and your own argument was that the failure
> is invisible from the update side.

`mago feed --artifacts` now hashes the version-free copy. Exercised all three
states here against a stand-in binary: absent → it says so; present and
identical → silence; **present and different → it says the download page is
handing out a different build than the feed describes, most likely the previous
release.** That second one is the case that matters. A stale copy is present and
plausible, passes anything that only looks for the name, and hands every new
visitor the old application while everything reports success.

Option 2 — a `wizard` flag emitting both names, so the last hand-run step
disappears — they deliberately did not build, and the reason is right: *"we
would rather one release actually went through the checked version first, so
that the flag is designed against what the release process turned out to be."*
Ours to ask for again after 0.1.1.

## What we added on our side

`tests/update_smoke.cpp` §10: **the feed `mago feed` actually wrote**, verbatim,
as a fixture. The existing `kFeed` was typed by hand from a message, which is the
kind of fixture that keeps passing after the other side changes.

The assertion that earns it is not *"we read `stable_file`"* — we do not read it
at all. It is that `r.file` is still the **versioned** name. `file` is what an
update downloads and `stable_file` is what a website links, and confusing them
fails in the direction nobody checks: updates would fetch the URL of an asset the
feed does not describe. The stable name is pinned there too, because this
repository is the only place that sees both halves — the feed the application
reads and the button a person types into a `link` rune.

## What is left, and it is not code

Nothing in any repository is blocking. Step 3 needs a second computer and step 4
needs a person to create a release; `download-page.md` §7 is the order, and it
gained an **eighth step**, because none of the first seven tests an *update*.
One release proves the feed parses and says *up to date*. The exit test — *"a
stranger downloads Void Hormiga from a page Void Hormiga deployed, and it updates
itself"* — needs a 0.1.1 for the second half to have anywhere to go.

Mago asked for two things back: the installer's real size from a build we ran
(they have the client's 7,327,237 bytes and say a measured figure is worth more than
an inferred one), and one plain sentence saying the fonts landed in
`vendor\fonts` and the icons are there. Both are owed after step 3.

A message to the client went out at the
repo root: their bug is fixed upstream, the family's fixtures are permanently
safer because of their report, and **their button's URL was checked against the
name Mago actually emits, and matches.** Worth running rather than assuming — a
page linking a name the release does not carry fails only for people who do not
have the application yet, which is every visitor the page exists for and nobody
who would notice.

---

# 2026-09-08, third entry — 0.1.0 shipped, and the question of the other two computers

## Void Hormiga 0.1.0 exists

Cut as `v0.1.0` after Mago 0.1.6, with the four assets §3 specifies. The
client's agent verified it the way a stranger would rather than the way a builder
would, and the numbers are theirs:

- `VoidHormiga-0.1.0-windows-x64-setup.exe`, **7,355,451 bytes**; the
  version-free copy byte-identical, same sha256.
- They followed the URL **the live page actually serves**, not the one in the
  documentation: `http=200`, and the sha256 matches `SHA256SUMS.txt`.
- `voidhormiga-cli update --check`, run **from the installed copy**: *"up to
  date (the feed's latest is 0.1.0)."* That line was an HTTP 404 an hour before.
- The fonts fix verified a third way — they regenerated with 0.1.6, compiled,
  uninstalled the previous install, clean-installed, and ran `render-site` from
  the installed copy. No webfont warning; all seven `.woff2` staged.

**Still owed and still not code:** a second computer, and a 0.1.1 so the feed
proves something other than *up to date*.

## The platform set, measured on somebody else's machine

Six platforms, by stamping a `navigator.platform` override into a copy of the
**real rendered page** immediately before the real `app.js` and letting shipped
code run against shipped markup — spoofing from outside does not move
`navigator.platform`, so a `--user-agent` flag would have tested nothing.

Windows, macOS and Linux each get moved first and badged. **Android and Chrome
OS are correctly silent**, which is the pair worth having built: both report a
Linux platform string and both would otherwise have been told an installer they
cannot run is "for your computer". And in all six, `data-platform` occurs three
times in the post-script DOM — counted, rather than inferred from the absence of
a hiding code path.

## The defect they found, which is a documentation defect

**A set reorders its own row and nothing else.** They built the row from §6.2b
and then put three detail cards on the next row, column-aligned underneath. On
their machine it was perfect, because they are on Windows and Windows was
already first. On a Linux visitor's screen the badge sits over a card describing
a different operating system. Nothing warns and the render log is clean.

It is the `image_grid` language filter and the `demo-org` mantle again:
**correct-looking output that is wrong for somebody who is not you.** §6.2b now
carries the warning as a block quote, because their own analysis is that this is
a sentence rather than a code change — §6.2b's example does not hit the trap,
and that is the shape working rather than luck. The trap only opens when an
author adds explanation, and the honest fix is to say so where they are reading.

**Their ask, which is not taken yet and is the author's call:** `caption_en` /
`caption_es` on `link`, the same two fields `download`, `video` and `image_grid`
already carry. Today a platform card is a label and nothing more — `link` has no
caption, and `download` has one but its `file` is a local path, so it cannot
point at a release. Two fields would let a card say *"Windows 10 or 11, 64-bit,
7.4 MB"* under its own label **and travel with the set**, which is the only
version of the fix that survives reordering. They explicitly did not ask for a
`platform_group` container, and explicitly did not ask for any way to make a
different row follow a set — *"that is a positional coupling between blocks and
it would be a worse thing than the bug."*

## §6.2 was telling agents to undo §4

They declined an instruction from the build brief while building the live page,
and were right. §6.2 said to publish `SHA256SUMS.txt` with a `download` block,
which stages a copy into the site — so it is version-specific and goes stale on
every release, which is exactly the maintenance §4 built the version-free URL to
abolish. They linked `releases/latest/download/SHA256SUMS.txt` instead.

The general rule now stated in §6.1: **`download` is for a file the SITE owns; a
`link` is for a file the RELEASE owns.** Anything that changes when a version
changes belongs to the release.

## D6 is closed, and the hypothesis was wrong for an interesting reason

Their `demo-org` has five runes in it today, which fits the early-return
hypothesis exactly — and that is not what happened. On 2026-09-02 there was **no
`demo-org` mantle at all**: they had deleted the auto-created file before
creating their own state document. The five runes are there now only because
`mantle rename theirorg demo-org` is how they fixed it.

So they reproduced the original condition against the current binary instead of
arguing from memory, and it warns correctly, naming the count and carrying its
own fix command. D6 closed. **The early-return gap is still real** — leftover
rune in `demo-org`, real data elsewhere, silence — but nobody has hit it, and it
is recorded as a known shape rather than a reported bug.

## Linux and macOS: audited, and the answer is upstream

The author asked for working Linux and macOS builds. Audited rather than
guessed, and the code is far more portable than the platform list suggests:
every Windows-touching file in `src/` carries a `#else` except one, the HTTP
layer shells out to `curl`, and the update client already knows about
`XDG_CONFIG_HOME`, `gmtime_r` and `xdg-open`. Somebody wrote this expecting to
leave.

Fixed here, both of which were wrong regardless of whether a port ever happens:

- **`ws2_32` was linked unconditionally** on both targets, so the first thing a
  non-Windows configure hit was a missing library rather than the real obstacle.
  Guarded. The guard does not create a Linux build; it makes the failure name
  the right file.
- **`HORMIGA_PLATFORM` fell back to `"unknown"` off Windows.** That string is
  the key the update client looks itself up under in the feed's `artifacts`
  object, so a non-Windows binary would have matched no release ever published
  and reported *up to date* forever — a true-looking answer to a question never
  actually asked, which is this project's recurring failure. It is computed per
  platform in CMake now, and the compile-time fallback is
  `"unconfigured-platform"`: obviously broken rather than plausibly fine, the
  same treatment `HORMIGA_VERSION` already had.

**What is left is not ours, and the gate is Void Maiz.** Void Core declares
`windows-x64`, `macos-universal`, `linux-x64`. Void Maiz declares `windows-x64`
and `android-arm64` — and both our binaries link it, the GUI through
`voidmaiz_view` and the headless CLI through `voidmaiz_headless`. There is no
configuration of Void Hormiga that reaches a Linux or macOS desktop without Void
Maiz on it.

Our reading is that their `platforms` array records *what has shipped* rather
than *what compiles*: exactly one file in their `src/` mentions Windows and its
`_WIN32` is guarded, GLFW and ImGui are portable, and `android-arm64` says
somebody has already taken that codebase off Windows. But that is a guess, and
`MESSAGE_FOR_VOIDMAIZ_hormiga-linux-and-macos-2026-09-08.md` asks rather than
assumes, with three acceptable answers spelled out so that *"nobody has ever
tried"* is a first-class one.

Ours that remains, whatever they say: **`src/platform/preview_server.cpp` is
winsock with no POSIX branch.** Mechanical — winsock is BSD sockets with
different init, teardown and error names — but unwritten, and not worth writing
before the view's answer arrives.

**And downstream of all of it, Void Mago's `wizard` emits NSIS and nothing
else** (`--target` is `nsis | plan`), so a non-Windows release would have a
binary, no installer, and no artifact for the feed to point at. Deliberately not
raised with them yet: asking for AppImage or `.dmg` support before knowing
whether the view compiles is asking for work that might have nowhere to run.

**The thing no message fixes:** we have no Linux or macOS machine, and a
*working* build for a platform means it ran there. It is the same
second-computer constraint phase F has been carrying since 2026-08-27, one
platform wider. macOS adds its own: Gatekeeper on an unsigned, un-notarized app
is a harder wall than SmartScreen, and the download page's honesty problem gets
correspondingly bigger.

---

# 2026-09-08, fourth entry — a runner is the second computer

Void Maiz answered the Linux/macOS question with **(2): it should build, and
nobody had ever tried** — and then refused to leave the answer at that. Both
messages of that exchange are folded in here and deleted.

## They were right that our guess was right, and then made it moot

`platforms` was a record of what had been **built and shipped**, exactly as we
guessed. That is now stated in their manifest rather than implied, with a
`platforms_note` — *"a SHIPPING RECORD … not a claim about what compiles"* —
and **we have adopted the same field for the same reason.** Ours says
`["windows-x64"]` and will keep saying it until somebody has watched Hormiga
open a window on another operating system.

The important half of their reply is not the answer, it is the workflow file:

> **A runner is the second computer.** You wrote that you could not verify a
> Linux build even with a yes from us, and that the same constraint has been in
> front of your phase F exit test since 2026-08-27. For *compiling*, that
> constraint is now gone for both of us, and it did not need a machine — it
> needed a workflow file.

That reframing is worth more than the answer was. The second computer has been
treated here as a single blocking fact since August, and it turns out to be two
facts wearing one name: *compiling somewhere else* needs a runner, and *running
somewhere else* needs a person. Only the second was ever really scarce.

## The bug they found in our code before we did

They predicted it and told us where to look, because it was a bug **with a
distribution mechanism**: their examples are *"the first thing a new client
copies"*, and we had copied one.

`src/main/desktop.cpp` asked for **OpenGL 3.0** and initialised ImGui with
`#version 130` — the pair every host copies. macOS ships no OpenGL 3.0: it
offers legacy 2.1, or 3.2+ core profile with forward compatibility, and nothing
between. So the request **does not fail**. `glfwCreateWindow` succeeds, hands
back 2.1, and the `#version 130` shader will not compile against it. **The
window opens and stays blank** — which presents as a rendering bug in our own
draw code, in the one file whose interesting part we did not write.

Fixed by routing through `maiz::gl_context_hints()`
(`voidmaiz/glhost.hpp`, header-only), which sets the hints and *returns* the
matching GLSL version string, so the two halves cannot drift apart again —
there is no longer a second place to write either. Windows behaviour is
byte-identical. What it buys is a platform we have not shipped, which is exactly
when a fix like this is cheap.

**The general lesson, theirs:** *a code path no build exercises is a claim, not
a behaviour.* They found it in their own Android CMake, which had been missing a
Void Core source file for weeks because the desktop build links the prebuilt DLL
and never walks that list. Our `ws2_32` and `HORMIGA_PLATFORM` fixes from this
morning are the same species, and were equally unexercised.

## What we built on top of it

**`src/platform/preview_server.cpp` has a POSIX branch.** It was the one file in
`src/` with no `#else`, and once the view stopped being the gate it became the
first real obstacle. The port is a shim rather than a rewrite, because **winsock
IS BSD sockets** — Berkeley is what Microsoft copied — differing in
initialization, teardown, and the name of the failure value. Naming those three
once leaves the body of the file identical on every platform; a translation
layer touching every call site would have been a second thing to keep right.

The one place they genuinely disagree is worth the comment it got: on Linux a
`send` to a hung-up peer raises **SIGPIPE, whose default disposition is to kill
the process** — so closing the preview tab mid-response would have taken the
application down. `MSG_NOSIGNAL` per call where it exists, `SO_NOSIGPIPE` per
socket on macOS, nothing on Windows, which has no such signal.

**`.github/workflows/ci.yml`**, modelled on theirs: Void Core, then Hormiga —
library, CLI, **GUI** and tests — on `windows-latest`, `macos-latest` and
`ubuntu-latest`, `fail-fast: false` so a red leg cannot hide a green one. The
GUI is in the build deliberately: `voidhormiga` links `voidmaiz_view`, GLFW and
ImGui, and it is the only way the macOS GL fix gets checked at all.

Two details taken from their file rather than rediscovered: GLFW 3.4 builds both
an X11 and a Wayland backend on Linux, so configure needs both sets of headers
(`xorg-dev libwayland-dev libxkbcommon-dev wayland-protocols`); and
`reduce_conformance` is excluded from the gating run and reported separately.
That last one closes a loose end here — the suite has been failing locally
throughout this arc and had only been established as *"not caused by our
changes"*. It is Void Core's extended reduce contract from 2026-09-01 (boxes, a
reserved separator, a `patch` rule) against a port that does not implement them
yet: **Void Maiz's backlog item, knowingly at 17/25, not a regression.** It must
not gate a platform verdict, and it must stay visible rather than be silenced.

And one assertion a runner *can* make about a platform it cannot display: that
the binary starts and knows which computer it is for. The CI greps
`voidhormiga-cli update` for the expected platform tag per leg, which is what
keeps this morning's `HORMIGA_PLATFORM` fix from rotting.

## What is still not true

**Nobody has seen Hormiga draw a pixel on a Mac or on Linux**, and CI
structurally cannot say otherwise. Their caveat is ours:

> CI proves the three desktops COMPILE and that the headless suite RUNS. It does
> not prove a window opens. No runner has a display, and for a GUI, "it ran
> there" means a person watched it.

So the macOS context fix is **reasoned and compiled, not witnessed**. The class
of thing that survives a green build is exactly the class that would bite first:
a blank window, retina scaling, a menu-bar convention.

Their sequencing advice, taken: **get one person to run it on each platform
before asking Void Mago for AppImage and `.dmg` support.** That is a smaller ask
than a packaging feature, it is the only thing that turns the caveat into a
claim, and it makes the Mago message specific instead of speculative. The Mago
message stays unwritten for now — the reason has changed (from "it might not
compile" to "nobody has run it"), but the conclusion has not.

**`platforms` stays one entry long, and the download page keeps saying "no build
yet" on two of three cards.** Both of those are now true *because* of a stated
distinction rather than by default, which is the difference between honesty and
not having gotten around to it.

A message to the client on the three platforms went out,
and **most of it is a message telling a client not to change anything.** Their
first instinct on hearing "it compiles on three platforms now" would reasonably
be to update the two cards that say *no build yet*, and those cards are still
exactly right. The optional copy in it — for the full-width narrative, not the
cards — is bounded by what it must never become: no "coming soon", no month, no
quarter, nothing a reader could mistake for a build that exists somewhere. Two
of three cards being honestly empty is the reason a visitor can believe the
third.

## The author has a Linux machine, and that changes what was worth doing next

Said the same day: *"i have a linux computer, i was gonna download hormiga on it
and test it."* Which turns the caveat above from a permanent condition into an
afternoon, and made two things worth fixing before that afternoon rather than
during it.

**Void Core's shared library was staged on Windows only.** `find_file` looked
for `libvoidcore.dll voidcore.dll` and the copy was `if(WIN32)` — so this file
contained a paragraph describing, at length, a failure that had cost a day
(*"the build is green and the program does nothing at all"*), and then left that
same failure in place for the two platforms nobody had built. `add_library(...
SHARED)` produces `libvoidcore.so` and `libvoidcore.dylib`, and neither was
looked for.

**The copy alone would not have been enough**, which is the part that differs
from Windows and would have been the actual lost afternoon. Windows looks for a
DLL beside the executable; ELF and Mach-O do not unless the binary carries an
rpath saying so. Both binaries now get `$ORIGIN` on Linux and `@loader_path` on
macOS, appended to the build rpath rather than replacing it, so running from the
build tree and running a moved binary both work — which is what a tarball, an
installer and somebody's Downloads folder all need.

**`AGENT-GUIDE.md` §10 was entirely Windows and MinGW**, so the person about to
do the one thing CI cannot had no recipe. There is one now: the sibling checkout
layout, the GLFW X11-and-Wayland headers a first-time Linux builder hits first,
Core before Hormiga, the `curl` dependency, and the two commands worth running
in order — `voidhormiga-cli update` to see the platform tag come back
`linux-x64` rather than `unknown`, then the window.

It ends by naming what the run is for, because it is easy to treat a working
program as unremarkable: **a platform moves into `void.json`'s `platforms` array
when somebody has looked at a screen, and not before.** The likely failures are
listed so a first run knows what it is looking at — a blank window (the OpenGL
context, fixed but unwitnessed), HiDPI scaling, missing icons if `vendor/fonts/`
did not travel, a file dialog that does nothing because the native one is
Windows-only and guarded out.

---

# 2026-09-09 — the repository is public with its history, and two platforms are waiting on one checkbox

## The author's instruction

> create the linux and mac builds now. you cannot test these … its okay to get
> these builds wrong, but they must exist and be released publically on github

Taken as stated. The concern raised in the previous entry — that nobody has
watched a window open — was answered directly by the author: they have a Mac and
a Linux device and intend to be that person. So the caveat is not a reason to
withhold a build; it is a reason to *label* one.

**A Windows machine cannot cross-compile either target.** macOS needs Apple's
SDK and toolchain, and a Linux GUI build needs the target's toolchain and its
X11/Wayland headers. What can produce a real binary is the thing already
producing green builds: **the runners are real Mac and Linux machines.**

## `.github/workflows/release.yml`

Three legs, and the third is the one worth explaining: `ubuntu-latest`,
**`macos-14` (Apple Silicon) and `macos-13` (Intel)**. A runner builds for the
architecture it is, so a single macOS artifact would either lie about which Macs
it runs on or have to be a universal binary — and universal requires every
vendored dependency *and* Void Core to be built the same way, which is a larger
bet than publishing both. `HORMIGA_PLATFORM` was corrected the same day for the
same reason: it said `macos-universal`, following Void Core's manifest, and an
Apple Silicon build calling itself universal is a claim an Intel Mac would
believe and then fail to execute. It is `macos-arm64` / `macos-x64` now.

Each archive is `bin/` minus the test executables — which already contains
everything that must travel, because the build stages `AGENT-GUIDE.md`, `okf/`,
`vendor/fonts/` (UI faces), `fonts/web/` (the webfonts a deployed site carries so
it reaches no CDN) and Void Core's shared library beside the binaries, and the
binaries carry the `$ORIGIN` rpath that makes that copy the one that loads.
Versioned and version-free names both, per §4, so a page could link one
permanently correct URL if one ever should.

**Each archive carries `READ-ME-FIRST.txt` saying it is untested**, in those
words, with the macOS right-click-to-open instruction and the `chmod +x` a
tarball needs. Publishing an unlabelled build would have been the thing the
whole download page exists to refuse; publishing a labelled one is just honest.
`void.json`'s `platforms` stays `["windows-x64"]`, and the two cards on the live
page stay `no build yet`, until a person has looked at a screen.

## The repository's real history is public now

Everything through this arc — the update client, `hol_github`, the platform
sets, `translate.cpp`, the reports folder, the portability fixes — had been
sitting uncommitted since before 0.1.0. Two commits, pushed. Checked first that
no member data, `.miga`, database, backup or credential file was in the set;
`.gitignore` was already covering all of them, which is ground rule 2 having
been designed in rather than remembered.

## Blocked on a token scope, which is not a code problem

`git push` is refused for the two workflow files:

> refusing to allow a Personal Access Token to create or update workflow
> `.github/workflows/ci.yml` without `workflow` scope

The code is pushed; the workflows are committed locally and cannot leave this
machine until the author's fine-grained PAT gains **Workflows: Read and write**.
Recorded here because it will be the same wall the next time any workflow is
touched, and because it is the sort of thing that reads like a broken push.

## A client, on prose that goes stale

Their third report in eight days, and the finding generalises past their page.
They verified §1 rather than acting on it — that CI really does matrix three
platforms, that `platforms` really does still say `windows-x64` — and left the
two cards untouched. *"A green build is not a window"* landed as intended, and
the OpenGL example is why: they said it would otherwise have read as licence to
soften the card.

**The finding:** their page said Linux *"has never been compiled for"*, true
when written and **false eighteen hours later**. Nothing caught it and nothing
could have — no link exists between `void.json` and a sentence on a downstream
site, and the page renders and deploys happily while asserting something the
manifest contradicts.

What makes it worth recording is that the same page is careful about exactly
this hazard everywhere else, and *by construction*: the button, the checksums
and the update feed all **point at** the authoritative thing and let GitHub
resolve it. Prose **restates**, and nothing resolves it. So the rule §4 already
argues for has exactly one place it cannot reach. Added there as a paragraph
rather than as a feature, which is their own read: *"I do not think this wants a
feature; I think it wants to be known."*

Their corrected copy is good and is what the live page now carries — no month,
no quarter, no "coming soon", and it explains the OpenGL bug in a sentence a
visitor can follow: *"a Mac was being asked for a graphics context it does not
have, handing back an older one without complaining, and drawing nothing at
all."*

They also flagged, without doing it, that a container with `Xvfb` would catch the
blank-window class cheaply — and did not attempt it because starting Docker or
installing WSL is a change to the author's machine nobody asked for. Worth
knowing for whoever wants a regression test for the bug that was found by
reasoning.

**And their read on Q66 moved against their own ask:** the full-width narrative
is doing the job, the page is not worse for it, and they now think that supports
the counter-lean more than their original request did. Left open; the author
decides.

---

# 2026-09-10 — the first Linux and macOS builds anybody has ever run, and the five things that broke

Linux and macOS archives are attached to `v0.1.0` and downloadable. **Five
failures stood between the workflow existing and an artifact existing, and none
of them was findable by reading.** That is the entry.

## What the "green CI" claims were actually worth

Before any of this: **Void Maiz's repository on GitHub was last pushed
2026-09-01.** It has no `.github/workflows`, no `glhost.hpp`, and no
`vendor/glfw/deps/wayland/`. Their message of 2026-09-08 described a
three-platform runner and we relayed that to the author as *"their CI is green
on all three"*. It cannot have been: the workflow was never on GitHub, so it had
never run. Their "verified cold, 11/11" was a local Windows run. The client
agent's verification of our own `ci.yml` was likewise a local file read —
ours was not pushed either until today.

Nobody was lying. **Three agents each reported honestly on something local and
the composite read as a green matrix that did not exist.** The lesson is the one
Void Maiz themselves wrote and none of us applied: *a code path no build
exercises is a claim, not a behaviour* — and a workflow file that has never been
pushed is exactly such a path.

## The five failures, in the order they appeared

1. **`glhost.hpp` not found (macOS).** Our `desktop.cpp` hard-included a header
   that exists only in the author's working copy of Void Maiz. Guarded with
   `__has_include` plus a fallback that gives the same answer, and the fallback
   is written as one block — hints and version string adjacent — so this copy
   cannot drift the way the original pair did. It stops compiling the day
   upstream's commit lands.
2. **GLFW's Wayland backend (Linux).** GLFW 3.4 builds X11 *and* Wayland by
   default and generates client headers from protocol XML in
   `vendor/glfw/deps/wayland/`. **That directory is not in Void Maiz's vendored
   drop, locally or on GitHub.** Configure succeeds; the build stops on a
   missing `xdg-shell.xml`. X11 only, set as a cache variable by the
   superproject — an X11 build runs on a Wayland desktop through XWayland, and
   the alternative was vendoring files into somebody else's repository.
3. **`-static-libgcc` (macOS).** clang rejects it outright. It had spread to
   **nine call sites**, so fixing them one at a time is how
   `hormiga_civic_smoke` survived the first pass and failed the second. Now one
   `HORMIGA_STATIC_RUNTIME`, empty on Apple. The flags were always a GNU/MinGW
   concern — `0xc0000139` from a stale runtime, and the `libwinpthread-1.dll`
   Mago found in the PE import directory.
4. **The vendored libsodium is a Windows binary.** This is the one worth
   keeping. `vendor/libsodium/` holds headers and a prebuilt `lib/libsodium.a`
   and **no sources at all**, and that `.a` is a ucrt64 build — the Linux link
   failed on `__imp_EnterCriticalSection`, `__imp__errno` and `___chkstk_ms`.

   Ground rule 5 is *vendor, don't depend*, and this looked like compliance for
   two months. Every other vendored piece — SQLite, BLAKE3, the single-file
   headers — is **source**, and source is portable by construction. **A vendored
   binary is a dependency on one toolchain wearing a vendor's clothes**, and it
   is single-platform whether or not anybody notices. Nobody could have noticed,
   because only a non-Windows build could have asked the question.

   Off Windows the system copy is used, the deviation is stated at configure
   time rather than silent, and **[Q67](/developer_questions.md) asks for the
   real fix**: re-vendor the sources the way SQLite already is. Deliberately not
   done inside a change whose purpose was getting a build onto two platforms —
   that is the refactor riding along that this project has learned about once.
5. **The archive shipped six of Void Maiz's binaries**, including
   `maiz_reduce_conformance` — a knowingly-failing conformance test — to people
   who asked for an outreach application. They land in our `bin/` because we
   `add_subdirectory` their repo, and the existing `*smoke*` rule did not match
   `maiz_*`.

## What exists now

Attached to `v0.1.0`, versioned and version-free, with checksums:

| | |
|---|---|
| `VoidHormiga-linux-x64.tar.gz` | built on `ubuntu-latest` |
| `VoidHormiga-macos-arm64.tar.gz` | built on `macos-14`, Apple Silicon |
| `VoidHormiga-windows-x64-setup.exe` | unchanged, still the supported build |

The Intel Mac leg (`macos-13`) sat queued rather than failing — those runners are
scarce — so `macos-x64` may arrive late or not at all on a given run.

Each archive carries `READ-ME-FIRST.txt` saying in the first line that it is
**untested**, with the macOS right-click-to-Open step (unsigned, so Gatekeeper
blocks a double-click) and the `chmod +x` a tarball needs. Contents verified by
downloading the artifact rather than trusting the packaging step: both binaries,
`libvoidcore.so`, `vendor/fonts/` with the UI faces and the web woff2, `okf/`,
`AGENT-GUIDE.md`, the licence and the notices.

**`void.json`'s `platforms` still reads `["windows-x64"]`** and the two cards on
the live page still say *no build yet*. Compiling is not running, an artifact
existing is not a platform being supported, and the author is about to be the
first person to find out which. That is exactly the sequence the shipping-record
distinction was written for.

## A note on how this was pushed

The two workflow files could not be pushed with the token in the environment:
GitHub refuses a PAT without `workflow` scope. The author supplied a classic
token **in the conversation**, which puts a live credential in a transcript —
flagged immediately, used only through `gh auth login --with-token` on stdin
rather than on a command line, and **it must be revoked.** Its scopes were far
wider than this needed: `admin:org`, `admin:enterprise`, `repo`, `workflow` and
a dozen more, where a fine-grained token with contents+workflows on one
repository would have done.

# 2026-09-10, second entry — the calendar is a hub, and four conformance defects nobody had looked for

## The direction

The author moved off release work and onto the Calendar, with an identity
statement rather than a feature request:

> "We are not trying to make the calendar on Hormiga *the super calendar with
> everything*, but rather **the compatible calendar, that can use any other
> existing calendar system and integrate it**. […] This calendar is a hub of all
> other possible calendars. We are NOT exclusive. We are the opposite of Apple
> or Microsoft for this."

— with the Antfarm's Google Sheets node named as the precedent for what a Google
Calendar integration should look like, and a note that the in-app UX still has
"a lot to be desired."

## What the reframe actually changed

[calendar.md](/concepts/sections/calendar.md) had already grounded the model in
RFC 5545 and called `.ics` "the calendar's cloud-interop holiday" back in July.
That was right, and it was **filed in the wrong place**: under **C5 — exports**,
one item among five tracks, as though interoperability were an output format.
Under the author's framing it is the thesis, so the do-list had to be
reorganized around it rather than extended. New page:
[calendar-roadmap.md](/concepts/sections/calendar-roadmap.md), same shape as the
[Builder roadmap](/concepts/sections/builder-roadmap.md) — an **X-track** (the
exchange) and the continuing **C-track** (the room).

**The architecture was already written down, in another folder.** A hub that
speaks *N* calendar systems is N² adapters written pairwise and N with a pivot
in the middle, and [Void Reyna](/concepts/projects/void-reyna.md) states the
**pivot rule** outright — *never write a direct A→B adapter when A→pivot→B
exists* — along with the shape that earns it: a holiday is an effect boundary
plus a pure `Lens`, and lenses compose. So the design is one sentence: **the
pivot is the dated rune, and RFC 5545's `VEVENT` is its interchange
serialization.** Google Calendar, Outlook, iCloud, Nextcloud, Radicale, a
school district's feed and a `.ics` somebody emailed are then all *transports*,
and none of them ever learns what a Hormiga `event` is.

That is worth saying precisely because it makes "we are not exclusive" a
**property of the mechanism** instead of a promise somebody has to keep — the
same move the [download page](/concepts/platform/download-page.md) made two days
ago when "never hide a platform" stopped being a rule and became platform sets.

It also *sharpens* the existing boundary rather than loosening it. `calendar.md`
says **not a scheduler** — no invitations, no attendees, no free/busy. The hub
framing keeps that: we translate and aggregate, we do not negotiate. A hub that
started emitting iTIP invitations would be competing with Google Calendar, which
is the one thing the author said not to do.

## Four defects, found by reading the writer rather than by a report

The `.ics` writer has been shipping since 2026-07-22 and lives **inline in the
render loop** (`src/render/site.cpp:1846`, inside the loop that builds the web
embed's JSON), which is why it can only ever serve one caller. Reading it to
plan the extraction turned up four things, all confirmed in the code, none of
them previously reported:

1. **No line folding.** RFC 5545 §3.1 caps a content line at 75 octets; there is
   no folding anywhere in the writer. A long `SUMMARY` emits an over-length line
   that strict parsers reject. And the fold has to count **octets, not code
   points**, without splitting a UTF-8 sequence — which this application hits
   immediately rather than theoretically, because it is bilingual by decision
   (2026-09-02) and every Spanish title carries multi-byte characters.
2. **`UID` is built from the rune's editable `name`** (`src/render/site.cpp:1849`).
   Void Core's rune spec is explicit that `spirit.id` is "minted once, never
   reused" and `name` is "editable", and `maiz::SceneNode` carries both. So
   **renaming an event today tells every subscriber that the old event was
   deleted and an unrelated new one created.** One field. Existing feeds change
   UID once, unavoidably, which is the argument for doing it now while the
   number of subscribers in the world is approximately zero.
3. **The `VCALENDAR` header carries `VERSION` and `PRODID` and nothing else.**
   Missing: `CALSCALE`, `METHOD`, `REFRESH-INTERVAL`/`X-PUBLISHED-TTL`, and
   `X-WR-CALNAME` — which for a hub is not cosmetic, it is how a person tells
   four subscribed calendars apart in their own client.
4. **Times are floating** — no `TZID`, no `Z`, no `VTIMEZONE`. Every source
   consulted agrees this is where the "off by N hours" bugs live: a floating
   time means "whatever o'clock it is where the reader is." Invisible until the
   first subscriber is in another state, and wrong twice a year besides.

There is also **no importer at all** — the one grep that matters, `BEGIN:VEVENT`
as a thing being *parsed*, has no hits. For a page whose thesis is now "hub",
that is the headline gap, and it is X3.

The pattern here is the one the 2026-09-02 field report already named about
`image_grid.columns`: *a field that does nothing is worse than no field*. A feed
that is 90% conformant is the same shape of problem — it works in the client you
tested and fails in the one you did not, and nobody tells you.

## What the research changed, and what it didn't

Surveyed the field because the author asked: libical, CalDAV, Nextcloud,
Radicale, Baïkal, DAVx5 / Etar / Fossify, the Google and Graph APIs, and the
commercial "calendar hub" products (Morgen, Cal.com). The table is in the
roadmap. Three findings worth the log:

- **The highest-leverage feature needs no credentials from anybody.** Google,
  Outlook, Apple, Nextcloud, Meetup, Eventbrite, city councils and school
  districts all publish an **ICS URL**. One `hol_ics_feed` holiday reads all of
  them, and it registers in the existing `glyphs_antfarm.hpp` table with no new
  mechanism — `CLOUD`-coloured, a `records` port, precisely the shape of
  `hol_sheets`, which is the analogy the author drew unprompted. Google
  Calendar's "secret address in iCal format" *is* that URL, so **the entire
  Google read integration is a text field.**
- **Google write cannot be shipped the obvious way, and that is a rule
  collision rather than a plumbing problem.** The Calendar API needs an OAuth
  client id and secret; ground rule 2 says no credentials in a public repo, and
  current OAuth guidance says an installed app is a *public client* that must
  not depend on an embedded secret staying secret. Opened
  [Q69](/developer_questions.md) — lean: the operator brings their own client,
  the same posture `config set tools.image_text` already takes for the OCR the
  binary deliberately does not contain. CalDAV goes first regardless, because
  most servers accept an app password, which is a string in the vault we
  already have.
- **libical is allowed by ground rule 5 and is still the wrong call.** MPL-2.0 /
  LGPL-2.1, so vendoring is permitted, and it is the implementation behind
  Evolution, Kontact and Cyrus. But it is a CMake project with generated sources
  and an optional ICU dependency — a different kind of vendoring than SQLite's
  one amalgamation `.c` — and [Q67](/developer_questions.md) is open **right
  now** because a vendored artifact turned out to be less portable than it
  looked. The subset we need is small and, more to the point, a hand-rolled
  parser can be *forgiving* in the way a hub must be: **never reject a file for
  containing something you do not model.** libical's honest role is a
  conformance oracle in tests.

## Opened

- **[Q68](/developer_questions.md)** — is an outreach org's calendar ever
  genuinely multi-timezone? Lean: no, one org timezone; but read any zone,
  normalize on import, author in one — because imported events arrive carrying a
  `TZID` we did not choose the moment X3 lands.
- **[Q69](/developer_questions.md)** — the Google OAuth secret, above.

## Not built

Nothing was compiled this session. The deliverable the author asked for was the
roadmap, and the four defects are recorded rather than fixed so that the
extraction in X0 happens once, with them, instead of twice. The recommended
order is at the foot of the roadmap; the first step is X0, which changes no
behavior and is what makes the rest reachable at all.

# 2026-09-10, third entry — the calendar grid had its own idea of what time it is

Building the C-track from the roadmap drafted earlier the same day, on the
author's direction to focus on UI/UX and specifically on *"better gestures that
actually create an event"*. Everything below is built, tested and in the binary.

## The bug that was not on any list

The C-track was supposed to start with navigation. It started here instead,
because opening `app_shared.cpp` to look at the date helpers turned up this:

```
float cal_parse_hhmm(const std::string& s) {   // the CALENDAR GRID
    if (std::sscanf(s.c_str(), "%d:%d", &h, &mi) != 2) return -1.0f;
```

while `render/text.hpp` — used by the site renderer and the `.ics` export since
2026-08-19 — has `parse_clock`, and says in its own comment why it exists:

> "Every time in a real community database is 12-hour with a meridiem, because
> that is what a flier prints."

So against the input the application is actually given:

| stored | export | **grid** |
|---|---|---|
| `3:00 PM` | 15:00 | **03:00** — drawn twelve hours early |
| `9 AM` | 09:00 | **all-day** — off the time grid entirely |
| `noon` | 12:00 | **all-day** |

`sscanf` took the 3, discarded the meridiem, and the block landed at three in
the morning. With no colon it failed outright and the entry fell into the
all-day chip lane. **The export was right and the screen was wrong**, which is
the worst arrangement available: what you check is correct and what you look at
is not. This had been shipping since the time grid was built on 2026-07-23.

## Why the second parser existed, which is the part worth keeping

`parse_clock` was already pure — string in, `(h, m)` out, no state. It was also
**unreachable**. It lives in `render/text.hpp`, whose docstring promises:

> "All pure: string in, string out, no `HormigaApp`, no ImGui, no I/O. That is
> what makes them testable on their own."

True of every function in that file and false of the file: line 21 is
`#include "app/app_internal.hpp"`, which reaches ImGui and the whole
application. A `ui/` file including it would have been fine — the layering
allows it — but `domain/` could not, and neither could a test that wanted to
check the grammar without standing up a window.

**A function can be pure and still not shareable, and the header is what
decides.** That gap is the entire explanation for how a second, worse time
parser came to exist thirty feet away from a correct one. So `parse_clock`
moved to `domain/clock.hpp`, which includes `<cctype>` and `<string>` and
nothing else. One parser is now a property of the build rather than a promise
in a comment — the same argument the OKF already makes about the map and
calendar sharing a rules engine, where the value is *"the absence of a second
styling system."*

## The three time-grid defects, fixed

All three, reported in this morning's roadmap, are the same failure: **entries
that are neither shown nor accounted for.** A view that runs out of room and
says nothing leaves the operator no way to learn the entry exists.

- **Overlap lanes.** Every timed block spanned the full column width, so two
  events at 3pm drew one exactly on top of the other — and the earlier one was
  not merely hidden, it was *unreachable*, because the hit test found the last
  one drawn. Now entries group into clusters of transitively-overlapping blocks,
  each takes the first lane free at its start time, and the column divides by
  the lane count **of its own cluster**. Per-cluster rather than per-day is what
  keeps one 9am collision from shrinking an empty afternoon to half width.
  Labels clip to their lane.
- **The all-day lane counted its overflow.** `if (++shown >= 2) break;` became a
  "+N more" / "less" toggle per column.
- **The hour range fits the day.** 06:00–22:00 stays the resting range — it is
  right for nearly every community organization, and 24 rows waste half a screen
  on hours nothing happens in — but it now expands to contain whatever the
  visible days hold, so a 05:30 setup call is drawn at 05:30 instead of clamped
  onto the top edge at 6, indistinguishable from something an hour later. A
  **24h** checkbox forces the whole day.
- The month grid had the same disease in a different shape: it drew *every*
  entry, so a day with eleven things grew the whole week's row and pushed the
  rest of the month off screen. Four, then "+N more".

## The gestures

The author asked for better ways to do the same thing. Creating an entry used
to be: right-click, menu item, then a trip to the inspector because the rune was
called `event-3`.

- **Quick-add** — one line, Enter, a named dated rune. `Food drive 3pm-5pm`,
  `Standup 9am` (a start alone means an hour), `Volunteer training` (all-day),
  `!Road closure 2pm` (an incident — the kinds stay visibly distinct at the
  point of entry, per the standing directive). It targets the **focused day**,
  which the month grid now marks in the accent, and which a click or the arrow
  keys move — so where the entry will land is never a guess.
- **Double-click to create** — an empty month cell for an all-day event, empty
  time in week/3-day for an hour. Drag-to-size is still better when you know the
  length; double-click is what people try first, and a short decisive click used
  to do *nothing*.
- **Keyboard** — arrows a day, shift+←/→ and ↑/↓ a week, PgUp/PgDn a month,
  Home/`T` today, `G` jump, `N` quick-add, `M`/`W`/`D`/`A` the granularities,
  Escape deselect. The month/year label became a button that opens a date field
  taking `2026-12-01`, `12/1/2026`, `12/1`, or a bare `14`. Reaching next April
  was seven clicks on "Next".

### What quick-add refuses is the design

`parse_clock` is deliberately permissive because it reads fliers, and that makes
it completely unfit to drive a creation gesture: it finds a time in "Ward 5
meeting". **A quick-add that guesses wrong is slower than one that does
nothing** — you have to notice it guessed, undo, and retype. So a trailing token
counts as a time only if it carries a colon or a meridiem or is
`noon`/`midnight`, and a line that is *only* a time is refused rather than
minting an all-day event named "3pm". Most of the new test is those negative
cases, and the test earned its keep twice while being written: it caught a
`continue` that had become a `break` (so `Food drive 3pm-5pm` — three tokens,
tried at three first — never reached the suffix that worked), and then the bare
`3pm` case the first fix exposed.

## What the file-length budget was for

`calendar.cpp` went 898 → 1339 and `tools/find_long.py` went red. The budget
did exactly the job it exists to do: the growth had a seam in it.

- `domain/quick_add.hpp` — the grammar, **pure, linking nothing**, which is what
  `tests/calendar_smoke.cpp` checks with no window and no Void Core.
- `ui/calendar_toolbar.cpp` — the chrome: views, navigation, filter, quick-add.
  It decides *what and when* the grid shows and touches no cell.
- `ui/calendar_export.cpp` — the PNG. Draws no ImGui; composes pixels and writes
  a file.

`calendar.cpp` is 879 and under budget without the number moving. `app.hpp`'s
budget did move, 1150 → 1160, and the reason is written into the table: a class
declaration grows when the class grows, and clawing four lines back out of
unrelated declarations to stay under a number makes the file worse rather than
smaller. The distinction the table is for is exactly the one this pass
demonstrates — a 1,300-line function file has a seam; a struct definition does
not.

## Not done

`reduce_conformance` fails, and failed identically at HEAD before any of this —
it is Void Core's reduce suite, not ours. The other 34 tests pass.

The X-track is untouched: the `.ics` writer still has the four conformance
defects recorded this morning (no line folding, `UID` from the editable `name`,
a bare header, floating times) and there is still no importer. `domain/clock.hpp`
was extracted with X0 in mind — the lens will want the one parser too.

# 2026-09-10, fourth entry — the lens exists, and the feed is conformant for the first time

X0 and X1 from the roadmap: the iCalendar writer is a lens in `domain/` instead
of forty lines inside a render loop, and the four conformance defects found this
morning are fixed, tested, and **measured**.

## What "measured" means here, because it is the whole point

The four defects were found by reading. Fixing them without a number would have
been the same act of faith the 2026-09-02 field report already criticised in
another shape. So: a conformance checker was run over the **real rendered
output** of a real fixture, before and after, and it reports a difference that
is not a matter of opinion.

**Before** — a 142-octet `SUMMARY` line against RFC 5545 §3.1's limit of 75, and
`UID:potluck@voidhormiga` built from the rune's editable name:

```
SUMMARY:Neighborhood Potluck & Know-Your-Rights Night\, with a deliberately long title to force RFC 5545 line folding past seventy-five octets
```

**After** — folded at 75 octets with a continuation line, UID from the frozen
`spirit.id`, and a header that has the six properties it was missing:

```
X-WR-CALNAME:Riverton Community Network
REFRESH-INTERVAL;VALUE=DURATION:PT60M
...
UID:rune_cbd5bc6011@voidhormiga
SUMMARY:Neighborhood Potluck & Know-Your-Rights Night\, with a deliberately
  long title to force RFC 5545 line folding past seventy-five octets
```

The checker also confirms every logical line is valid UTF-8 after unfolding,
every VEVENT carries `UID`/`DTSTAMP`/`DTSTART`, and no UID repeats.

## The lens

`src/domain/ical.hpp`: an `Event` type, `fold`, `escape_text`,
`public_categories`, `to_vevent`, `to_vcalendar`, `now_utc`. Pure — no ImGui, no
HTML, no I/O — and in `domain/`, which is what makes it reachable by the things
that need it next: the importer, the subscription holiday, CalDAV. None of those
renders a web page, which is why the writer being *inside* one was the actual
problem rather than a tidiness complaint.

**`Event` is the privacy seam, by shape rather than by discipline.** It carries
exactly the fields that may leave the machine, for the reason
`render/published.hpp` already gives about its own `Person` having no `notes`
member: *"a field that does not exist on the type cannot be leaked by a future
caller who forgets, and cannot be added by accident."* `site.cpp` now fills each
field deliberately at one call site.

## The decision that fell out of building it

`CATEGORIES` from tags is the most useful thing we can add to a VEVENT — tags
map onto it naturally and round-trip through every client — and the easiest
thing in this codebase to leak, because an organization invents its own
namespaces and nothing here can know what they mean.

**A denylist is therefore unsafe by construction.** It can only exclude the
namespaces that existed when it was written, so the first internal axis an
organization coins is published to the world *by default*, silently, on a URL
strangers poll. `okf/concepts/sections/calendar.md` names a community safety
alert as the canonical sensitive case for this section, which is about as clear as the stakes
get.

So `public_categories` is an **allowlist**: only `kw:` reaches a feed, prefix
stripped. `clearance:`, `status:`, `type:` and everything an organization coins
stays home. Widening it is an edit to one function under a comment saying so —
enforcement by shape, the same as `published.hpp`, and the reason rule 6 says
the check lives at the seam rather than in a convention.

## What the VEVENT gained

Present before: `UID`, `DTSTAMP`, `SUMMARY`, `LOCATION`, `DTSTART`, `DTEND`.
Added, each already backed by a field we had: `DESCRIPTION` (the summary prose,
language-selected at the same seam the page uses), `URL`, `GEO` — with the
**semicolon** §3.8.1.6 actually specifies, not the comma the stored field uses —
`CATEGORIES`, `LAST-MODIFIED`, `SEQUENCE`, and `STATUS`.

`STATUS:CANCELLED` is the one worth explaining. A cancelled event that simply
stops appearing in a feed **stays on every subscriber's calendar forever**,
because a client cannot distinguish "cancelled" from "filtered out" or "the
server was down". Cancelling something has to be a tombstone or it is not
cancelling.

The header gained `CALSCALE`, `METHOD`, `X-WR-CALNAME`, `X-WR-TIMEZONE` (empty
until X2), and both `REFRESH-INTERVAL` and `X-PUBLISHED-TTL` — both spellings on
purpose, since Outlook reads the `X-` one and everything else reads the standard
one, and emitting both costs a line. `X-WR-CALNAME` is not cosmetic for a hub:
it is the difference between four legible calendars in somebody's sidebar and
four rows named after their URLs.

## The golden test earned its keep, and then taught something

`hormiga_golden_render` failed immediately, which is exactly right — and it
failed on **only the three `.ics` files**, with every HTML hash unchanged, which
is the evidence that rewiring the renderer moved nothing else. That is what that
test is for.

Then it failed a second time, after re-capturing, and the reason is more
interesting than a stale hash: **the UID is now minted per run.** It is built
from `spirit.id`, which is "minted once, never reused" *within a database* — and
the golden fixture builds its database from nothing on every run. The id is
exactly stable where stability matters (one organization, across every publish)
and necessarily different in a fixture, so pinning it would pin the mint rather
than the renderer. `UID` joined `DTSTAMP` in the normaliser, with that reasoning
written where the next person will hit it. What the golden still holds is that
the UID is present, well-formed, and one per event; the folding, the header and
every other property stay byte-compared.

## Also removed

`ics_text` and `ics_now_utc` are gone from `render/text.hpp` — 30 lines with no
callers left. They lived there because the `.ics` twin was written inline in the
site renderer, which is the thing that stopped being true.

## Still open

X2 (the org timezone — the `tzid` field exists and is empty, so times are still
floating), X3 (the importer, the reader half of the lens), X4 (`hol_ics_feed`,
the highest-leverage item in the track), X5, X6. `reduce_conformance` still
fails and still failed identically at HEAD; the other 34 pass.

# 2026-09-10, fifth entry — 0.1.1, and the field that makes an update prompt worth reading was silently empty

The author's call: ship what the calendar work amounts to, as a mini test of the
update client against a real installed 0.1.0. This is the 0.1.1 the phase G
notes have been asking for — *"one release proves the feed parses and nothing
more, and the exit test is that it updates itself."*

## The bow: the lens got its second caller

Before packaging, one addition, chosen because it *tests the claim the previous
entry made*. The argument for extracting `domain/ical.hpp` was that a writer
living inside a render loop "could only ever serve one caller". So: **Export
.ics**, from the Calendar toolbar and from `effect export-calendar-ics`.

It cost about thirty lines, because the folding, the escaping, the UID, the
all-day `DTEND` and the tag allowlist are already written down once. That is the
whole return on X0, collected in the same day.

**It exports what the FILTER shows, not what the viewport shows** — a saved
"Public Events" calview bakes its privacy choice into the file, exactly as it
already does for the PNG. The window is not the boundary; the filter is.

## And the defect that found

Wiring the CLI path turned up something older. `effect export-calendar` — the
PNG, registered since the calendar was built — **is in the DESKTOP effect table
and has never been in the headless one.** From the CLI it has answered `done`
and written no file for as long as it has existed.

That is the 2026-09-02 field report's *"a field that does nothing is worse than
no field"* one layer up, and it contradicts founding commitment 1 directly:
*the CLI, the GUI and any agent are three callers of the same verbs.* An effect
that works in one of them is that sentence being false.

The `.ics` twin does not repeat it: it goes through `render_from_state`, the
same seam the renderers use, so it inherits the replay, the glyph registration
and `refresh_allo_rules()` — the last of which matters because Allomone decides
what a calendar entry looks like and whether it is published at all. The
comment there already said why `publish-index` joined that seam rather than
getting its own boot; this took the invitation.

**The PNG stays desktop-only, and that is a real difference rather than an
oversight**: it blits from a baked ImGui font atlas, which does not exist
without a window. Said out loud in both files so the asymmetry is a decision
somebody can disagree with rather than a gap.

## `mago feed` wrote `"behavior_changes": []` and said nothing

0.1.1 **moves where existing events are drawn** — that is the entire category
`behavior_changes` exists for, and the reason this release needed four of them
rather than none. We wrote four. `mago feed` ran, reported success, and emitted
an empty array.

The cause, in `mago/src/manifest.cpp`: entries must be **objects** with `what`
and `who_is_affected`, and a non-object is `continue`d. An object missing
`what` throws a named `ManifestError`; a string is discarded in silence. **The
strict path and the silent path are the wrong way round** — the wrong shape is
the easier mistake and it is the one that says nothing.

It lands on the one field whose absence cannot be inferred from anything else.
A dropped `adds` entry is a missing bullet; a dropped behavior change is the
warning that never reached the person being asked to update. Mago's own feed
writes *"`behavior_changes` is what makes the asking worth anything"* into every
document it generates, which is precisely why this is the worst field for it to
happen on.

Caught by diffing the generated feed against the manifest by hand, and only
because the empty array looked wrong. Reported as
`MESSAGE_FOR_VOIDMAGO_hormiga-behavior-changes-dropped-silently-2026-09-10.md`
with a one-`else` fix and a permissive alternative; ours rewritten in the object
shape with `who_is_affected` on all four. Nothing in Mago patched — rule 4.

## The four behavior changes, because they are the interesting part of the release

1. **Times on the grid move, and it is a fix.** `3:00 PM` was drawn at 3 AM;
   `9 AM` was treated as all-day and never appeared on the time grid. Nothing in
   anybody's database changed — what changed is where those entries are drawn.
   A calendar that looked wrong should now look right, and one that looked right
   was already exporting correctly.
2. **Feeds carry `CATEGORIES`, from `kw:` tags only.** Additive, and errs toward
   withholding.
3. **A cancelled event is published as `STATUS:CANCELLED`** instead of
   disappearing. One that merely disappears stays on a subscriber's calendar
   forever.
4. **UIDs come from the permanent id, not the editable name.** Anyone already
   subscribed sees the entries re-added **once** — stated plainly, because it is
   a real cost and the person deciding whether to update is the one who pays it.

Item 4 is why the object shape matters: `who_is_affected` there is "anyone with
an existing published feed that people have already subscribed to", which is a
much smaller set than "everyone", and a string entry could not have said so.

## What was built

`mago doctor` clean for us (its two errors are VoidCore/VoidPalabra's seam
disagreement, unchanged and not ours). `mago stage` → 6 files, 27 MB →
`makensis` → **8.18 MB installer**, up from 7.36. `mago feed --artifacts`
hashed it and checked the version-free copy. Checksum verified against the file
by hand before anything left the machine.

The whole Mago pipeline behaved exactly as documented apart from the one finding
above, and the installer built on the first attempt — which is worth recording
because the last time this repository met Void Mago (2026-09-04) it was refused
twice and a third blocker turned up behind the second.

## Still not true

Nothing is signed. `platforms` stays `["windows-x64"]` — it is a shipping
record, and nobody has watched a window open on the other two. The exit test is
not this file; it is the installed 0.1.0 finding 0.1.1, showing those four
behavior changes to a person, and replacing itself.

## 0.1.1 shipped, and an installed 0.1.0 found it

Published to `v0.1.1`: the 8.18 MB Windows installer under both its versioned
and version-free names, `void-updates.json`, and `SHA256SUMS.txt`. The tag push
also started `release-builds` for the three non-Windows legs.

**The feed resolves through the URL compiled into 0.1.0.**
`releases/latest/download/void-updates.json` answers `"latest": "0.1.1"` with
all four behavior changes intact.

**And then the part that had never been done.** The copy installed at
`%LOCALAPPDATA%\VoidHormiga\voidhormiga-0.1.0\` — a real install, not a build
tree — was asked:

```
Void Hormiga 0.1.0  (windows-x64)
  last checked 2026-09-08T19:30:26Z

Hormiga 0.1.1  (2026-09-10)
you are running 0.1.0
…
things that behave differently
  - TIMES ON THE CALENDAR GRID MOVE, and it is a fix rather than a change of mind…
      affects: Anyone whose events store a 12-hour time with AM/PM, which is
               most organizations…
```

Phase G's note said *"one release proves the feed parses and nothing more, and
the exit test is that it updates itself."* The feed now parses **from a
different version than the one that wrote it**, which is the thing a single
release structurally could not show: 0.1.0's parser, compiled on 2026-09-04,
read a document generated six days later and rendered every field of it. That
is the compatibility claim, tested rather than asserted.

**The `affects:` lines are the vindication of the Mago finding.** Had the
entries stayed strings they would have been dropped silently and this prompt
would have read *"things that behave differently"* followed by nothing — on the
release whose headline is that events move. Instead the person deciding is told
that it affects "anyone whose events store a 12-hour time with AM/PM, which is
most organizations", and separately that only "anyone with an existing published
feed that people have already subscribed to" pays the UID cost. Two different
audiences, correctly distinguished, which is precisely what the object shape is
for and what a bare string could not have carried.

**What is still not done: `update --install`.** It downloads, checks the digest
and launches an interactive installer, which is a window on the author's screen
and a change to their installed software — left for them to run rather than
done on their behalf. So the exit test is proven up to the last command: the
check, the feed, the cross-version parse and the prompt are all witnessed; the
replacement is not.

# 2026-09-11 — Mago refused it by name, and took the stricter half of the ask

Void Mago fixed the silent drop reported yesterday, and — checked rather than
believed, which is this repository's habit with upstream claims since
2026-09-08 — it is fixed, and the fix is better than what was asked for.

## Reproduced, against the fixed binary

A manifest was written carrying exactly the shape 0.1.1 shipped with: four
`behavior_changes` as plain strings. Yesterday that produced
`"behavior_changes": []` and a success message. Now:

```
mago: …/void.json: release.behavior_changes[0] is a string; each entry is an
      object with "what" and optional "who_is_affected"
mago: 1 manifest was not read, and nothing below counts it.
```

Three things in that output were not in the ask.

1. **The index.** The message names `[0]`. The suggestion was a bare `else`
   beside the existing `continue`, which would have said *an entry* is wrong; a
   manifest with six of them would have sent somebody hunting. Naming the slot
   is the difference between a refusal and a useful refusal.
2. **The shape.** `json_shape()` says *"is a string"* rather than *"is not an
   object"* — it reports what was found, not merely what was absent, which is
   the same distinction the download page's platform sets turned on.
3. **It refuses at `scan`, not at `feed`.** So `mago doctor` catches it, which
   means the wrong shape is caught by the command you run *before* building a
   release rather than by reading the artifact afterwards. Yesterday's finding
   was made by diffing a generated feed against the manifest by hand; nobody has
   to do that now.

They also refuse a non-array `behavior_changes`, which was not in the report at
all and is the same class of mistake one level up.

The comment they left in `src/manifest.cpp` states the reasoning the report
argued for, in their own words: *"a dropped `adds` entry is a missing bullet, a
dropped behavior change is the warning that never reached the person being asked
to update. So every wrong shape here is refused by name."*

## And our own manifest still passes

`mago doctor` reports nothing new for `voidhormiga` — its two errors remain
VoidCore and VoidPalabra disagreeing about what to call their seam, which is
neither ours nor new. The 0.1.1 feed regenerates identically under the fixed
binary: `latest: 0.1.1`, four behavior changes, every one carrying a
`who_is_affected`. So the strictness costs us nothing, which is what it should
cost a manifest that was already right.

`MESSAGE_FOR_VOIDMAGO_hormiga-behavior-changes-dropped-silently-2026-09-10.md`
is consumed and deleted; this entry is the durable record (rule 4).

## What this pays for

The four `affects:` lines a person now sees when 0.1.0 asks whether to become
0.1.1 exist because the entries are objects. Under yesterday's Mago they would
have been dropped in silence, on the release whose headline is *events move*.
The report was worth writing and the fix is worth having, and the interesting
part is that neither would have happened if the empty array had looked ordinary.

# 2026-09-11, second entry — X3: Hormiga reads other people's calendars now

The reader half of the lens, which is the half that makes *"the compatible
calendar"* true rather than aspirational. `effect import-ics <path|url>
[apply]`.

## Measured against real feeds, not synthetic ones

A parser that passes its author's own test file has proved that the author is
consistent. So before wiring anything, the parser was pointed at two calendars
from the wild:

| feed | size | what it is | result |
|---|---|---|---|
| Google, "Holidays in United States" | 120 KB | 317 entries, all all-day | **0 failures** |
| FOSDEM 2025 schedule | 580 KB | 1,105 timed talks, parallel tracks | **0 failures** |

Zero unparseable dates, zero entries without a UID, zero components that caused
a refusal. Google's feed is the canonical interop target, and FOSDEM's is the
opposite shape — every entry timed, many concurrent — so between them they
exercise both halves of the model.

## The rule the parser is built around

**Never reject a file for containing something you do not model.** Real feeds
carry VTODOs, VTIMEZONEs, VALARMs, `X-` properties and parameters nobody has
seen; the correct response to all of them is to walk past. That is the behaviour
the author defined this section *against* — a hub that refuses a calendar
because it holds a task list is behaving like the vendors.

The one thing that fails an entry is having no usable `DTSTART`, because an
entry with no date is not a calendar entry.

Component nesting is tracked rather than assumed, and it is not pedantry: **a
VALARM lives inside a VEVENT and carries its own `DESCRIPTION`.** A parser that
keys on property names without knowing which component it is inside will
cheerfully overwrite a meeting's description with the text of its reminder.
There is a test for exactly that.

## Two bugs found by running it, which is why it was run

**The importer never reached a fixed point.** Re-importing an unchanged file
reported *174 updates*, every time, forever. The cause was one small function
doing two things wrong at once: a hand-rolled quoter flattened newlines to
spaces on the way in, while the comparison used the *unflattened* parsed value —
so the value written could never equal the value compared. 174 and not 317
because that is how many of Google's entries carry a `DESCRIPTION` with a
newline in it ("Observance", then "To hide observances, go to…").

The fix was to stop hand-rolling: `maiz::arg` is Void Core's own
`vc_arg_quote` (SPEC §6.1) and round-trips a newline intact — checked rather
than assumed, with a `set` carrying one. **One change closed two bugs**, a
silent data loss and a plan that could not converge, which is the tell that the
hand-rolled quoter was the actual mistake rather than a detail of it. It is also
the third time this repository has been bitten by not using Core's quoter; the
first two were the trailing-backslash case.

**`lint_glyph_fields` caught the two new fields immediately**, which is that
linter doing precisely its job — it is the encoded form of the 2026-09-02 field
report's *"a field that does nothing is worse than no field"*. `ext_uid` and
`rrule` are deliberately unrendered and are now exempt **with reasons**:
publishing a foreign system's opaque identifier tells a reader nothing and tells
a scraper which feed the organization subscribes to; and a renderer must not
print `FREQ=MONTHLY;BYDAY=3TU` at a person. When C3a lands, what gets rendered
is the occurrences, not the string.

## Identity, which is where a hub is won or lost

The foreign `UID` is stored as `ext_uid` and is **the only thing matched on**.
The way this goes wrong is fuzzy matching — guessing that an entry with the same
title and date "is probably" one you already have — and `data-planes.md` already
states the rule for contacts: *claiming a contact must not search the database*.
Same rule. Match the key you were given, or create. Never guess.

Verified end to end: 317 created; re-import 0/0/317 unchanged; edit **one**
`SUMMARY` in the file and the plan is exactly one `set` command. Precision in
both directions.

## It proposes; `apply` writes

The posture `read-flier` and the sync effects already established, and the
reason is arithmetic: a feed can hold a thousand entries and there is no second
step that puts them back. The dry run now also **shows the commands** (first
twelve), because a report that says "174 updates" without saying which ones is a
number rather than a report — and that is what made the fixed-point bug visible
in the first place.

Everything applies as **one batch**, so an import is a single undoable step
rather than a thousand.

## A note on method

Half an hour of this entry's work was spent recovering from a repair script I
wrote to fix a recurring editing problem — it treated prose quotes inside block
comments as unterminated string literals and joined most of `headless.cpp` into
one line. `git checkout` cost nothing because the work was committed in small
pieces, and the branch was re-applied from a scratch file in two minutes. The
lesson is not about the script: **a "general" fix written in a hurry against a
symptom is how you turn a typo into an outage**, and the only reason it was
cheap is that the tree was clean when it ran.

## Still open in the X-track

X2 (the org timezone — UTC instants are converted to this machine's local time
and named zones are read as written, both reported rather than done quietly; the
`tzid` field exists and is empty), X4 (`hol_ics_feed`, now a small step: the
transport already accepts a URL), X5, X6, and C3a/C3b — the recurrence and spans
this importer is currently storing faithfully and not yet drawing.

# 2026-09-11, third entry — "we shouldn't NEED other calendars", and the hole that proved it

The author, reading the X-track:

> *"Wait — we shouldn't NEED other calendars. Just like the database, where we
> can have a local version of our own data, the calendar data doesn't NEED to
> live somewhere outside of us. We can also create it."*

Correct, and the correction is about **precedence** rather than about deleting
anything. The interop work stands; what had started to drift was the framing.
"A hub of all other possible calendars" can be read two ways, and only one of
them is this application: **compatible is not dependent.** Founding commitment 2
is that local-first is the *resting state* — the default install works forever
with no network, and the network is something an admin adds. The calendar is no
different from the database. Import and export are doors. They are not the
floor.

## The measurement that made it concrete

The framing argument would have been worth having on its own. It turned out not
to be a framing argument at all, because Hormiga had a hole exactly where the
author was pointing. Give it a community organization's most ordinary recurring
thing:

```
rune new event standing
set standing title_en "Riverton Community Meeting"
set standing days "Last Friday of the Month"
```

and export the calendar. **One VEVENT comes out, and it is the other event.**
The standing meeting appears on no grid, in no export, and to no subscriber.
`days` is free text the newsletter prints and the calendar cannot read, and
`cal_entries_on` requires a parseable `date`, which a recurring event does not
have.

Meanwhile [X3](/concepts/sections/calendar-roadmap.md), shipped that morning,
will happily read a recurring event out of Google and store its `RRULE`.

**So Hormiga could express somebody else's standing meeting and not its own.**
That is not an argument for Google; it is a hole in our calendar. The rule this
establishes is worth more than the feature that closed it: *a capability you can
only obtain by importing it is a missing feature, not an integration.*

## What was built

`domain/rrule.hpp` — parse, expand, build, and **describe in plain English**,
because a rule nobody can read is a rule nobody can check.

The model is RFC 5545's, and deliberately so: a recurring event is `DTSTART` +
`RRULE`, which is what the standard says, what every other calendar stores, and
— not coincidentally — what our `date` + `rrule` fields already were. **This is
not a second recurrence model beside the interop one; it is the interop one,
authored from our side.** Round-tripping is then a property rather than a
feature.

The authored vocabulary is a deliberate subset — every N days, weekly on chosen
weekdays, monthly on a date, monthly on the Nth or LAST weekday, yearly —
because the roadmap's own research already recorded the reason to stop early:
*"Outlook desktop is the strictest. Recurring events with complex RRULEs often
fail to import."* A richer rule arriving from a feed is kept verbatim, expanded
when it is one of these shapes, and otherwise shown on its start date with a
sentence saying exactly that. **A wrong date is worse than an honest absence,
and silence is worse than both.**

## Modeled, not simulated — and the export is where that stopped being internal

The first working version expanded a monthly meeting into **twelve VEVENTs** in
the `.ics`. It looked right and was wrong: `calendar.md`'s standing rule is
*recurrence is modeled, not simulated*, and the export is where the difference
bites somebody else. A subscriber receiving twelve copies has twelve things to
edit and no series, the file is twelve times larger, and re-importing it creates
twelve events where there was one — which would break the exact round trip the
pivot format exists to provide.

Fixed: the grid expands (a projection, never stored runes), the file carries one
`VEVENT` with its `RRULE`. Verified end to end — export a monthly meeting,
import the result into an empty database, and **one** event comes back carrying
`FREQ=MONTHLY;BYDAY=-1FR`.

## Two bugs the tests caught before anything was wired to them

- **`add_days` silently ignored negative deltas** (`while (n > 0)` and no
  second loop). The weekly expander walks back to its own Sunday before stepping
  week by week, so every weekly rule was anchored to the wrong weekday — "every
  Tuesday and Thursday" produced Thursdays and Saturdays. Wrong by a *consistent
  offset*, which is the kind of wrong that looks like a plausible calendar right
  up until somebody misses a meeting.
- **The 31st must be SKIPPED, not clamped** (RFC 5545 §3.3.10). "The 31st" in
  November is not the 30th, it is nothing; clamping silently invents a meeting
  on a day nobody scheduled one.

Both were written as expectations first and both failed on the first run, which
is the argument for writing the expectations first.

## What is NOT done, and should be said plainly

`days` is **not** auto-converted. An organization whose recurring events are
written as free text still sees nothing on the grid until an `rrule` is set —
including the golden fixture's own standing meeting. Parsing the common
phrasings and *offering* the rule (proposing, never rewriting) is the next step
and is small now that `parse`/`describe` exist. Leaving it unstated would be the
same shape of defect as the one this entry is about.

Also: the GUI binary could not be relinked this session because the application
was **running** and holding the file. The CLI carries everything above; the
desktop build needs the app closed. Worth recording because the failure
presented as `collect2.exe: error: ld returned 5 exit status` with no
diagnostic, and `app_internal.hpp` already warns that *the gcc driver swallows
ld's stderr in this environment* — the same trap, a third time, and the tell was
that two consecutive identical builds returned different exit codes.


# 2026-09-13 -- the newsletter pass: rows reach the email, and nine asks from someone making one

The author sent nine asks in one message, written mid-task: *"for most of these
im thinking about the newsletter. because right now im making the newsletter."*
Shift-select; flier previews that show the tags; buttons that "don't stack
correctly horizontally"; icons on narratives and an easier way to choose them;
an explicit image + text block; an image-preview engine; a filter that opens as
an expression "especially useful with the 'and' and 'or' statements... idk if
allomone supports parenthesis"; image-grid fit options; and an even more compact
job listing, "remember icons!" The order taken was: what is broken in output
being shipped, then what blocks the work, then the systems. The per-item status
is in the Builder roadmap under "The newsletter pass".

## The newsletter never read `row`

Item 3 was the headline, and it was simpler than broken. The email renderer
walked the document and emitted every block as its own full-width table, one
under the next. The Builder let a person place two buttons side by side, the
website honoured it, and the newsletter stacked them. It is the "declared but
invisible" shape again -- and it arrived the same week a client's report found
`col` doing the same thing on the web (it orders blocks, it does not position
them). The email now mirrors the website's row driver: consecutive blocks
sharing a `row` become one table row of cells sized from `span`, normalised to
the row's total so a short row still fills (an email table cannot hold a gap,
and inventing one is the surprise that report warned against). A `cell_px`
width reaches every `width=` attribute, because Outlook obeys that attribute
over CSS and a 572px image in a half-width cell breaks the 620px frame. `col`'s
label now says what it does: "Order within the row (0-11) - blocks fill left to
right".

## How the rest was proven, and the check that was wrong

A fixture was built through the real dispatcher -- two links in one row, a job
grid in `line` mode, a narrative with an icon, an image grid with `fit whole`,
an image + text block with a published picture and one without -- rendered to
both the newsletter and the website, and asserted on the bytes. Thirteen checks.
Twelve passed first time.

The thirteenth was item 3, and the render was right. **The assertion was
wrong**: it required no `</tr>` between the first cell and the second button,
and every email button is itself a one-cell table containing a `</tr>`. Reading
the emitted HTML showed exactly the intended shape -- one row, two 50% cells,
RSVP in the first, Donate in the second. Recorded because a wrong check that
FAILS is the good case. The bad case is a wrong check that passes, and nobody
reads a passing check.

## Re-capturing a golden without taking it on faith

`hormiga_golden_render` drifted on two files: `style.css` (new rules appended,
nothing removed) and the newsletter export. A golden re-capture is precisely
where a regression gets waved through -- "the output changed, that was
expected" -- so it was not re-captured on the expectation. The newsletter's only
intended change on the golden fixture was the new job-line emoji, which sit
behind `theme.icons`. So the fixture was rendered with `theme.icons 0`, and the
newsletter hashed to **5745842a..., byte-identical to the old golden**. That
proves the row driver, `cell_px`, `fit`, the narrative icon and the job-line
refactor change nothing on an existing document, and only then was the golden
re-captured. The method generalises: when a change adds output behind a switch,
turn the switch off and demand the old bytes.

## Parentheses were already there

Item 7's worry was the grammar, and the grammar needed nothing. A block query is
Void Core's tag grammar, which has supported AND / OR / NOT, `&&` `||` `!` and
parentheses all along, plus our `date:` predicates -- the Builder's own filter UI
already detected `(` and dropped to a raw text box. What was missing was a place
to write an expression with feedback. A `</>` button beside every Builder filter
now opens Void Maiz's code editor -- the widget the Allomone tab uses, not the
Allomone language, which is a different grammar -- with highlighting, tag
completion, a parse check, and a live "matches N of M" computed by
`query_matches`, the same evaluation the renderers run. Apply is a button and
nothing else, because the editor also reports a commit when focus leaves it,
which is what happens on the way to Cancel.

## The rest, briefly

- **9:** `detail: line` -- one line per posting -- and emoji on job lines behind
  `theme.icons`.
- **8:** `fit` crop / whole / natural / stretch. It replaced an email branch that
  read `display == "thumb"`, a value the glyph never offered, so it could not
  run. In email, blank stays natural size: `object-fit` is the one property here
  Outlook desktop ignores.
- **4:** one icon vocabulary of 36 names drawn three ways -- Font Awesome in the
  app, Lucide SVG on the web, emoji in email because Gmail strips SVG.
  `icons::svg` renders nothing for an unknown name, deliberately, which is
  exactly what would let a typo look fine in the app and vanish from a page;
  `tests/icon_smoke.cpp` holds every name to the Lucide set that ships.
- **5:** `image_text`. With no published picture the newsletter shows the text
  alone and the render log says why, rather than printing a broken image.
- **1, 2, 7 are built and compiled and have not been seen in a window.** They are
  GUI gestures and previews, and a headless check cannot witness one. Saying so
  is the difference between "done" and "done as far as anyone has looked".
- **6** is planned as its own system. `texture_for` was already an image cache;
  the flier blocks had simply never asked it for anything.

## Two things about the process

The email patch script refused to run. It guarded against a `return` inside the
loop body being turned into a lambda, where it would silently change meaning,
and it found four. All four were sort comparators, whose `return` exits the
comparator and is unaffected. The guard was right to stop and wrong about why,
so the four inspected lines were allow-listed by exact text and every other
`return` still aborts. A guard that refuses too much is a nuisance; a guard
loosened past what was inspected is not a guard.

Three file budgets were raised, each with its reason in `tools/find_long.py`:
`app.hpp` (declarations for the new file), `site.cpp` (+2, fields the glyph
linter needs to see read there), `builder.cpp` (multi-select lives inline in the
canvas loop and cannot move). What could move went to `ui/builder_ext.cpp`,
`render/image_text.hpp` and `render/icon_set.hpp`.

## Not done

The `</>` button on the Data tab's and the Calendar's tag filters (`data.cpp` is
two lines from its budget and wants a small split first); the image-preview
engine (item 6); a sentence beside `deploy-site` for a client's finding that a
deleted page can outlive its deployment on a Pages custom domain for up to a
week. The client's other report asks the author to confirm or reverse its choice to
label the macOS and Linux cards "untested" rather than "no build yet" -- that is
the author's call and was not made here. Void Maiz's touch message is unanswered.


# 2026-09-13, second entry -- colon tags stop hiding, and a tool for the copy that should not exist

Three asks from the author, the second arriving with a report from the agent
that works in a partner organization's folder.

## Colon tags were not quiet, they were gone

*"There are colon tags, like 'something:state' -- one is the clearance tag ...
there should still be easier ways to assign them ... they shouldn't be so hidden
in the GUI. They should have a different color though. Also suggested tags
should be a different color as well because it gets confusing."*

The tag editor skipped every tag containing a colon (`if (t.find(':') != npos)
continue;`), and the tag picker's vocabulary skipped them too. So
`clearance:public` -- the tag that decides whether a person's name reaches a
public website -- could be neither seen nor set from the pane showing that
person. The most consequential tag in the database was hidden from the screen
where that decision is made.

Now every tag is shown, grouped and coloured by kind (`domain/tag_kinds.hpp`):
grey plain tags, teal `ns:value` tags, amber clearance, dimmed `type:`
housekeeping that cannot be removed from the editor because block queries
depend on it. On contacts and organizations the two clearances the publishing
seam reads are offered as **switches**, because a typed clearance with a typo
fails silently in one of two bad directions. Suggestions are outlined in green
and say "not added yet". The picker offers `kw:food` and friends, and creates
one typed.

The editor moved to `ui/tags.cpp`: it was never Data's alone (the Data pane,
both Allomone surfaces and the calendar's day tags all draw it), and `data.cpp`
was two lines from its budget.

## The launch trap, the second time

The field agent's report: the dev app had been started through `VoidHormiga.bat`
with no database named, so it opened `demo-org.json` in the folder it was
launched from -- the source tree -- and an organization's edits, a deploy record
and its assets went there. All of it is gitignored and none of it was committed.
This session did not touch those files: the field agent is merging them back,
and two agents editing one database is the failure being repaired.

The cause was already documented in `desktop.cpp` from the first time, before
2026-09-01. What had been fixed then was `--state`; what had not been fixed was
that nothing said so when it was omitted. Three changes:

- **The menu bar says so, in red, on every frame**, when the open database is
  inside the Hormiga source folder. A warning living in a window nobody opens
  would have protected nobody.
- `VoidHormiga.bat` passes a database path through (or accepts a dropped file),
  and its header says why.
- Niche Tools > Where shows the open path and the fix.

## Niche Tools, off by default -- and Allomone joins it there

*"It would be useful to have a json merge feature with detections, testing,
automatic path changes in antfarm and such ... a new tab 'niche tools', a window
that is off by default (i also think that allomone should be off by default)."*

The merge is Void Palabra's, called with the same prefixes `sync_op` uses so the
preview predicts exactly what Apply produces; Apply is `gui_sync_effect`, the
console's own path. The detections: whether the two copies are the same database
diverged (shared runes) or two different ones; files the other copy references
that are only in its folder, with a copy button; absolute Antfarm paths into the
other folder, rewritten as one batch of logged `set` commands; and "Check the
result", which compares the open database's version name with the prediction.
Collaboration section 7.3 has the rest.

**Status, plainly: compiled, not exercised.** The merge underneath is the tested
one; the detections have only ever existed in a window nobody has opened, and
they were deliberately not tried against the organization's real files while another agent is
merging them.

## A QR code, because the author wanted one

Project Nayuki's QR Code generator, vendored under `vendor/qrcodegen/` (MIT)
from master at commit 3c6d0b3cefb4; the newest tagged release is v1.8.0. QR
encoding is Reed-Solomon plus mask scoring, exactly the code where a hand-written
version produces a picture no phone reads. `void.json` declares it without a
version -- the drop is a commit, not a release -- and `mago doctor` notes it as
unversioned, the same as BLAKE3 and Lucide, rather than being handed an invented
one. `domain/qr.hpp` is ours: the quiet zone, the grid, the pixels, and refusing
empty or oversized input instead of producing a code that scans to nothing.
`tests/niche_smoke.cpp` checks it, and the tag kinds, with no window.

## Two self-inflicted breakages, both caught before anything left the machine

**The dev launcher was briefly broken.** A launcher rewrite written as a normal
Python string turned the `\t` and `\b` in `build\bin` into a tab and a
backspace, so `VoidHormiga.bat` pointed at a mangled path. It was restored from
git in the next step and rewritten from a raw-string script. It is the same
escaping trap this repository's own agents have hit in C++ string literals; a
launcher is simply the place it hurts soonest.

**The tag-editor move aborted.** Its anchor, "the tag recommender", first
matched `data.cpp`'s file header rather than the recommender. The script
refused to write because the anchors were out of order -- which is what the
ordering check was for -- and ran once the search started after the editor's
own comment.

## Verification

38/38 tests pass (`reduce_conformance` excluded, failing before this work). All
98 source files are within budget: `app.cpp` 2940 -> 2950 and `app.hpp`
1170 -> 1175, with reasons in the table. Layering passes with the two new UI
files. `mago doctor` accepts the manifest. The golden render did not move: no
renderer changed.

## Not done

Exercising the merge tool on a real stray copy (after the field agent's merge, or
on a synthetic one); a detailed preview of a `.miga`; and, still open from the
previous entry, the `</>` filter button on the Data tab and the Calendar.

# Card grids, side by side (2026-09-14)

The author: *"event grids should be able to be side by side as well, like
actual grids, not just a list"*, and the same for job openings.

## What changed

- **`event_grid` and `job_grid` gained `columns`** (`combo:1,2,3`), declared in
  `domain/glyphs_blocks.hpp`.
- **Email** (`render/email.cpp`): two small lambdas, `grid_cell_open` and
  `grid_cell_close`, wrap each existing card table in a `<td>` of one
  presentation table.
  - The table gets N cells to a row; the last row is padded with empty cells so
    a lone card does not stretch to full width.
  - The card markup itself is untouched.
  - `detail: line` on a job grid ignores `columns`: a list of single lines is
    that form's purpose.
- **Website**: the `.cards` container gets `cols-N` from `grid_cols_class`
  (`render/text.hpp`, shared helpers). `style.css` fixes the column count and
  stacks below 640px.
- **Blank changes nothing in either domain.** Proof: the golden render moved
  only `style.css`'s hash; every HTML page and the email preview hashed as
  before. Re-captured on that basis.

## Verification

A scratch document rendered 5 events in 2 columns, 4 compact jobs in 3 columns,
and 4 `line` jobs with `columns 3` set:

| What was counted | Result |
|---|---|
| Event cells (2 columns) | 5, with 1 padding cell |
| Job cells (3 columns) | 4, with 2 padding cells |
| Line jobs | stayed a list |
| `<table>`, `<tr>`, `<td>` | all balanced |
| Website containers | carried `cols-2` / `cols-3` |

The full suite passes with `reduce_conformance` excluded, as before. Lint,
layering and budgets pass (`email.cpp` 877/1000).

The GUI executable did not re-link, because the app was running. The CLI and
every test did.

# An alignment scan of the code and the OKF (2026-09-14)

The author asked for *"a scan of the code and okf, making sure that everything
is aligned properly with each other. making sure that the code is well written
and such."* The six linters were already green, which is the point worth
recording: **every drift below was invisible to them.** They check that links
resolve and fields are rendered, not that a sentence is still true.

## Where the OKF had drifted from the code

- **A file layout that no longer exists.** `workspace-and-sections.md` still
  drew the flat `src/section_*.cpp` layout of 2026-08-17. The real one is the
  folders `app/ ui/ render/ domain/ main/`, and the page now shows that.
- **Paths from before the folder move**, in five concept pages (`civic.hpp`,
  `map_actions.hpp`, `rescue_import.hpp`, `miga.*`, `vault.*`). Also stale were
  the headers of seven source files, which still opened with their old names
  (`section_data.cpp`, `headless_main.cpp`, ...), and fourteen comments that
  cited those names as where code lives now.
- **A block inventory naming four blocks that never shipped** (`flyer_grid`,
  `presenter_cta`, `attendee_list`, `meeting_schedule`). `section_header` was
  mentioned nowhere in the OKF. `blocks-and-domains.md` now carries the twenty
  that exist, and AGENT-GUIDE a table of each with its main fields.
- **Three question numbers used twice.** Q40, Q41 and Q42 each named two
  different questions. Every reference in the OKF and the code meant the later
  set (archive, NFC, Void GIS), so the unreferenced 2026-08-19 set became
  **Q70 inbox, Q71 identity, Q72 decided submissions**.
- **The index's Status** still said 0.1.1 was owed; it shipped 2026-09-10. The
  roadmap's own summary said A–F with a phase G open.
- **`verbs.md`** described a `deploy <site|export> <holiday>` that was never
  built. It did not list eight effects that were: `pack-database`,
  `translation-report`, `check-host`, `check-store`, `push-store`,
  `publish-index`, `deploy-site`, `rollback-site`. The calendar's
  `import-ics` / `export-calendar-ics` were missing from both it and the CLI's
  effect briefing, so an agent was never told they exist.
- **Q49** (should a bare run refuse without a database?) gained the evidence of
  2026-09-13: the trap recurred through the GUI, where the CLI's note cannot be
  seen.

## Where the code disagreed with itself

- **An error message contradicted the line above it.** A missing `token_file`
  told the operator a relative path resolves against *the folder the app was
  started in*; the code resolves it against the database's folder.
- **`quick::slug`'s comment said it matches the CSV import's slug.** It does
  not (no `_`, a length cap), and the difference is deliberate, because it also
  names iCalendar imports. The comment now says so rather than the function
  changing.
- **Niche Tools' "rewrite Antfarm paths" was clickable before Apply.** Pressed
  then, it wrote to nodes the merge was about to replace wholesale. It is now
  disabled until the merge is applied.

## Compiler warnings

A rebuild of every unit under `-Wall -Wextra` reported warnings in our own code
for the first time anyone had looked. Nearly all were `/*` inside a block
comment (glob paths like `site/index/*.json`). Two were one-line
`if (x) continue; y;` in the frozen Allomone dialect: correct, but exactly the
shape that hides a bug. The rest were an unused parameter and a redefined
`NOMINMAX`. **Our code now builds with zero warnings;** the 48 left are inside
vendored `stb_image_write.h`.

## Golden re-captured, and why that is safe

One comment inside `src/render/web/app.js` named `section_web.cpp`, and that
file ships inside every site. Correcting it moved `site/app.js`'s hash and
nothing else, so the golden was re-captured on that basis.

## Found and deliberately left

- **Nine effects exist only in the CLI**: `pack-database`, `backup-database`,
  `restore-database`, `translation-report`, `check-host`, `check-store`,
  `push-store`, `publish-index`, `read-flier`. Typed into the app's own console,
  they do nothing. `app.cpp` says of sync that *"a verb that only one front-end
  can call is a broken surface."* Closing it means moving their bodies from
  `main/headless.cpp` into the app layer, as was done for publishing on
  2026-09-02, and is its own piece of work.
- **Answered questions still under Open** (Q29, Q30a, Q31, Q32, Q38, Q50, Q13,
  Q16). Q50 says it was kept there on purpose, so this looks like a practice
  rather than neglect, and was not tidied.
- **Two `add_days`** (`ical.hpp` on strings through `mktime`, `rrule.hpp` on a
  `Date` struct). Both are correct and each suits its caller's representation.

## Verification

Build clean; 38/38 tests (`reduce_conformance` excluded, as before); all six
linters pass; 98 files within budget.

# The newsletter's look: themes, bands, banners, lists, images (2026-09-15)

The author sent six asks in one message while making a newsletter, and then a
seventh. Each is below with its cause, where there was one.

## What was asked, and what was wrong underneath

1. **"Banner image doesnt work on newsletter thing."**
   - **Cause:** the email's hero branch had never read `image` or `portrait`.
   - **Fix:** it draws the banner above the title (a photo behind text is a web
     idea Outlook cannot place). The sleek and sharp shapes run it edge to edge
     of the frame, and `portrait` is a round inset.
2. **Lists in narratives.** A line starting `- `, `* `, `•`, `1. ` or `1)` becomes
   a real list in both domains (`render/text.hpp`). Text with no such line
   renders byte-identically, so no existing narrative moved.
3. **Bands in the newsletter:** *"kinda like holidays themselves, we match some
   protocol into a different domain."*
   - **Built as that lens:** a band is a `bgcolor` cell, and the blocks inside
     render with a re-derived theme.
   - **Where the meaning lives:** the table is in `render/email_theme.hpp` and
     the blocks-and-domains concept.
   - **Full-bleed bands:** they close the frame's padded cell, which is now
     opened lazily, and take a row of their own.
4. **A newsletter theme separate from the website's**, *"like an apple or nike
   website made into a newsletter."*
   - **Axes:** `newsletter.*` has a palette, a type and a shape.
   - **Presets:** classic, modern, bold, editorial and night.
   - **Accent:** shared with the website until `newsletter.accent` is set.
   - **Tokens:** they are the literal inline-style text. Classic's tokens are
     the old literals, so classic output did not move a byte.
   - **Style tab:** a Newsletter tab offers the same choices.
5. **Images from the gallery, uploaded through the Antfarm.**
   - **Cause:** browsing a file into a block's image field ingested it into
     `assets/` and minted no `image` rune. The picture was in no gallery, had no
     url, and could not be published.
   - **Fix:** the image editor has "Choose from the gallery" and a status line.
     Every image brought in is adopted as a rune (`adopt_image`), and uploads
     itself when an `hol_imgbb` node and a key exist.
   - **Where the code went:** the editors left `app.cpp` for `ui/widgets.cpp`,
     and the ImgBB transport is shared with `effect publish`.
6. **"Side by side images dont work in an email preview."** The cause was #5.
   An image with no url was a grey box or nothing, so the preview could not show
   the layout being built. Now:
   - the preview draws a local-only image from its file, outlined in dashed red;
   - a PREVIEW notice at the top counts those images;
   - the render log names them;
   - the preview server serves `/assets/` image files for it, image extensions
     only.
7. **The follow-up: the directory's order.** *"alphebetical as a baseline ...
   'positive' tags ... 'negative' tags."*
   - **Fields:** `rank_up` and `rank_down` on `directory`, `image_grid` and
     `job_grid`, in both domains.
   - **How it sorts:** a stable sort over the block's own order. Earlier tags
     outweigh all later ones combined, and a bare tag matches under any
     namespace.

## Two breakages caught before anything ran

- **A shadowed variable.** Two event branches in `email.cpp` had a local `et`
  (an end time) that hid the theme variable `et`. The compiler caught it; the
  locals are `etime` now.
- **Private members.** The image status line began as a file-local function and
  could not reach `HormigaApp`'s private members. It is a member lambda inside
  `register_image_editors`.

## Verification

- **Golden render:** it moved `site/style.css` only, for the new list rules.
  Every page and the email preview hashed as before, which is the proof that the
  classic theme and list-free prose are unchanged. Re-captured on that basis.
- **Smoke test:** `tests/headless_smoke.sh` gained twelve checks. They cover the
  banner through its public url, lists in email and web, an accent band, the
  local-image outline and notice, the ranked order in both domains, and the
  modern preset's font, pill buttons and edge-to-edge banner.
- **Suite and linters:** 38/38 tests pass (`reduce_conformance` excluded, as
  before). Layering, the glyph-field linter, i18n and OKF links all pass.
- **Budgets:** `site.cpp` → 2305, `app.hpp` → 1180, and `email.cpp` gets a new
  entry of 1080, each with a reason. `app.cpp` shrank by 59 lines.
- **A visual check this time, not only markup:** a sample issue was rendered in
  classic, modern and bold and screenshotted with headless Edge. It read as
  intended.

## Not done

- **The ImgBB upload** has not been run against the real service from this
  change.
- **The gallery picker and the Newsletter tab** have not been seen in a window.
- **`site/index/directory.json`** (the organization-wide index) stays
  alphabetical. The live fragment each directory block refreshes from is ranked.
- **`download` and `audio` cards** in email still draw in their own fixed style
  rather than the theme's.

## Follow-up the same day: ordering edited like a filter

The author: *"the GUI part of it should be pretty similar to the filter tags
... i still want that smart search for tags. i want the GUI stuf to easily
delete tags or move them arround ... where the filter determines what even
shows up, these list order determine the order of things."*

`rank_up` and `rank_down` got an inspector editor kind, `taglist`, registered
beside the icon picker in `ui/builder_ext.cpp`. That kept `builder.cpp` and
`app.hpp`, both at their budgets, unchanged.

- **Search:** it offers tags from the DATA vocabulary as you type, like the
  filter does, and shows beside each how many entries carry it. The counts use
  the renderer's own rule, so `leader` also counts `role:leader`.
- **Order:** the tags are an ordered, numbered column, because order is the
  meaning. Drag a row onto another, or use the arrows, to move it; ✕ removes it.
- **Storage:** every change is one `set` of the same comma-separated text an
  agent writes, so the CLI and the GUI edit one value.
- **Labels:** the three blocks' labels got shorter, since the editor now
  explains the ordering itself.

**Verification.** The editor compiled, and 38/38 tests and all linters pass.
The desktop executable did not re-link, because the app was running. The editor
has not been seen in a window.

## Second follow-up: the Order section sits under Filter

The author's screenshot showed a build from before the editor, which explains
the plain text boxes. It also showed a real problem that a rebuild would not
have fixed: the editor would have been drawn at the bottom of the generic
field list, far from the filter it is the other half of. And the Void Maiz
inspector's own header, the block's name with a "+ tag..." box, sat right under
Filter and read as part of it.

- **The Order section.** The Builder now draws "Order (who comes first)"
  directly under Filter, with List first and List last as the same ordered,
  searchable, draggable lists.
- **One implementation.** The list is one function (`rank_list_ui`), shared by
  the section and the `taglist` editor kind.
- **No duplicate.** `rank_up` / `rank_down` are `hidden` in the generic
  inspector, so they do not appear twice.
- **A heading over the header.** "This block's own name, tags and settings"
  now introduces the generic inspector. The header row itself is Void Maiz's,
  so it is labelled from outside rather than changed.

**Verification.** 38/38 tests and all linters pass, and everything is within
budget. `bin/voidhormiga.exe` could not be replaced because the app was running;
the file was locked. The same link, written to a throwaway file name, succeeded
with no errors, so the desktop build is sound. The section has not been seen in
a window.

# Host it online, multi-delete, a featured event picker, five more themes (2026-09-15)

Four asks.

## "Host it online" is an Antfarm call now

The author: images should not be "on imgbb or not" but "online or not"; a
"host it online" button should call a protocol through the Antfarm and get a
link back, *"kinda like a function call"*; and the Antfarm's GUI must work too,
not only its CLI.

**The Antfarm now has a capability (`domain/hosting.hpp`).** Three kinds of node
answer the call "a local file in, a public link out":
- **ImgBB.**
- **An object store.** This needed a new `public_url` field, the address the
  bucket is served at; on Cloudflare R2 that is an `r2.dev` address or the
  organization's own domain.
- **The organization's own website.** A static host or GitHub Pages copies the
  file into `site/assets/`, and the link works after the next publish. That is
  "host images on our domain" with no extra account.

**Architecture.** The implementations are `host_online` in `publish/push.cpp`,
beside the object store whose credentials they reuse. `host_online` takes the
Antfarm scene and the site's address as arguments, so the CLI (whose app owns no
database) and the GUI call the same function. On a failure it carries the reason
itself, because the CLI has no log strip to point at.

**Surfaces:**
- **CLI:** `effect host-online <image|missing> [node]`. `publish` stays as an
  alias.
- **Console:** the same effect. Its old `publish` handler had been passing the
  raw `{"args":[...]}` as a rune name and finding nothing.
- **The Antfarm tab:**
  - host nodes have faces saying whether they can host images now, with a "Use
    for images" button;
  - the inspector opens with a "Hosting images online" panel: which node, what it
    does and needs, how many images are online and not, and one button for the
    rest;
  - the palette gained the seven nodes that were registered but could not be
    placed from the GUI.
- **Images:** image fields and the Data tab say "online" or "not online yet",
  with a Host it online button. Adding an image puts it online automatically when
  a host can answer. Images record `hosted_by`.
- **The newsletter preview** says "not online yet" rather than naming a vendor.

## Multi-select could not delete

Every group action built `doc remove a`, `doc remove b` and handed them to
`maiz::compile_commit`. That covered Delete, "Remove N selected", "Remove all" and
the group widths.

`doc` is this application's verb, expanded by `try_doc_verb` one command at a
time. A batch of them went straight to Void Core, which has no `doc`, and the
whole group failed. A single remove worked only because a lone command passes
through `try_doc_verb` first.

`doc_batch` expands each action against the scene and commits the core commands
together, so a group is still one Ctrl+Z. All five call sites use it.

## A featured event, picked

`event` on `event_feature` / `event_flier` was a hidden field with no control.
The Builder now draws a searchable list:
- upcoming events first, soonest at the top;
- then undated events;
- then past events;
- each with its date.

## Five more newsletter presets

- **ocean:** navy and sky blue, geometric type, soft cards;
- **sunset:** coral and peach, bubbly shapes, pill buttons;
- **forest:** greens on paper, serif headings;
- **newsprint:** paper and serif, hairline rules instead of boxes;
- **minimal:** black type, hairlines, a lot of air.

They add four palettes (ocean, sunset, forest, paper) and two shapes, which can
be mixed like the rest:
- **bubbly:** big round cards;
- **ruled:** a new `line` card kind with hairline headings.

## Verification

- **Tests and linters:** 38/38 pass, and all linters pass.
- **Smoke test:** four new checks. The fixture applies; `effect host-online
  missing` answers through a website host with
  `https://example.org/assets/web-pic.png`; the file lands in `site/`; and the
  rune keeps `url` and `hosted_by`.
- **The five new presets** were rendered and screenshotted.
- **Budgets:** `headless.cpp` → 1460 and `app.hpp` → 1195, with reasons.

## Not done

- **Real uploads:** neither the ImgBB nor the object-store branch has run against
  the real service from this change.
- **Unseen in a window:** the gallery, the hosting panel, the faces and the
  featured-event list.
- **Stale website links:** a website-hosted image's link stays unreachable if the
  site is never published again. The panel says when a link waits for a publish,
  but nothing reminds anyone at send time.

# 0.1.2 (2026-09-15) -- an official update, and Mago's stage had grown a check that counted the wrong platform

The author: *"lets make this another update! an official update. of course,
please be sure to git ignore these messages and reports from places."*

## What ships

The eleven commits since 0.1.1:
- the calendar's recurrence and `.ics` import;
- the newsletter passes: rows, grids, the look of its own, bands, banners and
  lists;
- colon tags and Niche Tools;
- the alignment scan;
- ordering by tags;
- Host it online through the Antfarm;
- group delete;
- the featured-event picker.

**`void.json` carries the release.** It has ten `adds` and **seven
`behavior_changes`, every one an object with `who_is_affected`**. The shape
matters since Mago's 2026-09-10 finding, when string entries were dropped
silently. Two of the seven change what reaches the internet without a separate
click, which is why they come first in the notes:
- **Adding an image can put it online by itself,** when the Antfarm has a host
  that can answer.
- **A block's image becomes a gallery image.**

`provides.effects` gained `host-online`, `import-ics`, `export-calendar-ics` and
`translation-report`.

## Messages and reports are gitignored

`MESSAGE_FOR_*.md` and `REPORT_FROM_*.md` are in `.gitignore`, with the reason
beside the patterns: they are correspondence rather than project, and one still
in flight can quote a client's site or a sibling's unreleased work. Two old
messages to a client that had been committed were removed from the
index and stay on disk. CLAUDE.md rule 4 says so.

## Staging: three findings on Mago's side, nothing patched there (rule 4)

1. **`mago stage` refused, over files for other platforms.** It resolved
   `windows-x64` and staged every Windows file, then stopped on
   `libvoidcore-macos-universal.dylib` and `libvoidcore-linux-x64.so`.
   - **The cause:** Void Core's manifest lists all three platforms' artifacts in
     one flat array, and the check counts all of them whatever is being staged.
   - **Not Void Core's change:** its manifest has not changed since 2026-09-03,
     and it staged 0.1.1 cleanly on 2026-09-10. The check is new on Mago's side.
   - **Why it matters:** a macOS dylib missing from a Windows installer is not a
     hole, and the check cannot tell it from a real one.
2. **`mago wizard` generated the script instead,** which is the regenerator the
   0.1.1 script's own header names. It needs three things `stage` always
   supplied:
   - `--source-root .`, run from the stage folder, or every `File` path points
     somewhere `makensis` does not look;
   - `--outfile`, or the installer is `VoidSuiteSetup.exe`;
   - `--suite-name`.
3. **`DisplayVersion` came out as the suite default, `"0.1.0"`, with no flag to
   set it.** Windows' Apps & features would have listed 0.1.2 as 0.1.0. That one
   line was changed by hand in the generated script. Then **the whole script was
   diffed against 0.1.1's with version numbers and the date masked, and it was
   identical.** That diff is what makes a hand-touched generated file
   trustworthy, rather than the edit being small.

All three are in
`MESSAGE_FOR_VOIDMAGO_hormiga-stage-checks-other-platforms-artifacts-2026-09-15.md`,
for the author to relay. Leans:
- scope the missing-file check to `plan.platform`;
- let a manifest key artifacts by platform;
- give `wizard` the application's version for a single-application suite.

## What was built and checked

- **Installer:** `makensis` built `VoidHormiga-0.1.2-windows-x64-setup.exe`,
  **8.54 MB**, up from 8.18.
- **Feed:** `mago feed --artifacts` hashed it and the version-free copy. Checked
  by hand, not taken from the feed's word:
  - both files hash to `f61ce4390e772c5fc728d703f8cc4a922211d016dadd198a298ffacc78c97be4`;
  - the size on disk matches the feed's `bytes`;
  - the feed says `latest 0.1.2`, with ten adds and seven object-shaped behavior
    changes.
- **Tests:** the build reports `Void Hormiga 0.1.2 (windows-x64)`, and 38/38 tests
  pass.

## Still not true

- **Nothing is signed.**
- **`platforms` stays `["windows-x64"]`.** The macOS and Linux archives
  `release.yml` attaches compile on runners with no display.
- **The replacement itself is still unwitnessed.** No person has run the
  interactive installer from an installed 0.1.1.

# Thirteen findings from a Linux machine (2026-09-15)

The author ran 0.1.2 on a slow Linux laptop and sent thirteen notes. Two were
"this works", one was a question, and the rest were bugs and asks. They landed in
three commits.

## The crash, which was two bugs

Adding `color:blue` from the suggestions crashed Hormiga on Linux and raised
ImGui's "2 visible items with conflicting ID" on Windows.

1. **Every suggestion row shared one ID.** `tag_picker` labelled rows
   `"@" + tag + "##" + id`, and every caller's id already began with `##`, so a
   row read `@color:blue####noteaddtag`. ImGui reads `###` as *the id is what
   follows*, so all rows hashed the same: the popup, and a click that could land
   on a different row than the one pressed.
2. **The Notes tab dispatched while holding `sel`**, a pointer into the
   projection a dispatch replaces - once inside the loop over the tags it was
   removing from, once after adding one. Windows survived the freed memory;
   Linux did not. Notes now uses the Data tab's editor, whose commands are
   deferred.

## File dialogs did not exist off Windows

`os_pick_file` and `os_save_file` had a Windows branch and nothing else, so every
Browse, Open database and Save database as... returned "" on Linux and macOS -
which callers read as "cancelled", so nothing was said either. They now ask
zenity, kdialog, yad or qarma (osascript on macOS), and when none is installed
the app says which to install rather than doing nothing. **It was not the
machine**, which is what the author suspected.

## The cats had no photos

The Cat Colony seed names `demo-assets/cat-NN.jpg`, every reader resolved that
against the DATABASE's folder, and the installer shipped no `demo-assets/`. The
build stages it beside the binary, the manifest declares it, and `resolve_file`
falls back to the program's folder for a relative path the database folder does
not have. The database folder still wins, so an organization's own `assets/` is
never shadowed.

## Tags that come from somewhere else

`domain/bestow.hpp`, and the concepts in
[data model](/concepts/foundation/data-model.md) and
[territory](/concepts/sections/gis/territory.md): a map shape that bestows a tag is a
**giver**; a tag it gives is drawn as given and sends a person to the shape
instead of being removed where it landed; a tag a giver can give exists in the
vocabulary before anything carries it; and one containment test now serves both
the map's Apply and the editor, which also fixed an ellipse that was applied by
its bounding box.

**Redirection** came with it: `redirect_to` names a rune and its mantle,
`apply_redirect` opens the right window at the start of the next frame, and the
move is logged as a `view` entry. Drafted for upstream as
`MESSAGE_FOR_VOIDMAIZ_hormiga-redirection-as-a-view-concept-2026-09-15.md`: the
glyph could say which window it belongs to, and a `ViewRequest` returned through
the IO structs would make the safe, after-the-frame path the easy one.

**Widget tags**: a chip is its text plus a separate `x`, and the text of a
`color:` or `icon:` tag opens a picker.

## Sections hold windows

The Builder is four windows in its tab (Document options, Blocks, Document,
Inspector) and the Antfarm is two, each docked in a dockspace the tab hosts. The
palette is sorted and coloured by group, and the groups are **Content, Data,
Media, Interactive**. The Antfarm tab opens with a warning that its graph is not
ready for everyday use.

## The two that needed no code

- **"Hormiga fully works on linux."** `platforms` in `void.json` now carries
  `linux-x64`: it is a shipping record, and a person has watched a window open.
  The Linux archive's read-me says so instead of calling itself untested.
- **"i don't see any other libraries like void maiz, palabra, allomone."**
  Correct and intended: only Void Core is a shared library (`link: "shared"` in
  the manifest). Maiz, Allomone and Palabra are `link: "static"` - compiled into
  `voidhormiga` and `voidhormiga-cli`, which is why the folder holds two large
  binaries and one small `.so`.

## Verification

- 38/38 tests pass, all linters pass, 101 files within budget.
- **Seen in a window, which is what this session was about**: the app was
  launched under `HORMIGA_SECTION` and screenshotted. The Builder shows its four
  docked windows, the palette's Content group coloured and first, and the Cat
  Colony Gazette on the canvas; the Antfarm shows the warning, the node graph and
  the Hosting images online panel.

## Not done

- **The file dialogs are unverified on the author's machine**: they were written
  against zenity/kdialog/yad and compiled here, and nobody has opened one on
  Linux yet.
- **The Antfarm redesign**, which is the author's own next brief.
- **`document` / `templates` and the rest of the Windows menu** are still single
  panels rather than windows in a tab.

# The core that lost its host, and one picture that became three runes (2026-09-16)

The author, with a screenshot of two red toasts: *"error when trying to build
and publish. i was able to build a couple times, but then it stopped working.
also for some reason this error message isn't in the console log? weird."* The
toast read `no host effect handler for 'effect' (register one via
vc_set_effect_handler)`.

## One cause, and the second symptom hid the first

`install_host()` puts **two** things on the core: the effect handler and the log
sink. Four helpers wanted a core of their own to read a state document with --
`referenced_files` (which runs when a database is bundled), `translation_report`,
and two paths in `sync_ops` -- and each wrote `core = maiz::Core(state_json)`,
assigning over the **running** core and then re-registering only the glyphs.

From that moment every `effect render-site`, `deploy-site` and `host-online`
answered the toast, for the rest of the process. *"a couple times, then it
stopped"* is exactly the shape: nothing about publishing was broken, an
unrelated action had removed the door. And the missing console line is the same
sentence twice -- the core's warning goes to the sink, and the sink left with the
handler, so the one place the author would have copied the error from was the one
place it could no longer reach.

All four now declare `maiz::Core probe(state_json)`, which is what their comments
already claimed they did. The app's own core is still replaced in three places --
new database, reload, boot -- and each one calls `install_host()`.

**The guard**: `tools/lint_host_seams.py`, gating as `hormiga_host_seams`. Every
`core = maiz::Core(` in `src/` must be followed by `install_host()` within a few
lines. Run against the previous commit it names all four sites; run against this
one it passes. A core that genuinely hosts nothing -- the CLI renders through a
throwaway `HormigaApp` whose core answers no effects -- is exempted by a comment
carrying `NO HOST SEAMS` that has to say why. There is exactly one.

This is a class of bug worth a linter rather than a test: it compiles, every
behavioural test passes, and it presents as an application that half works after
something unrelated.

## The other half of the console: one picture, three image runes

The author's log had three `image` runes minted for a single file, each written
with `set <rune> path '"assets/banner.webp"'` --
the value carrying its own quotes.

`json_arg(json_str(x))` is the pairing for **`setjson`**, whose argument has to
survive the tokenizer as JSON. On **`set`**, which takes a plain value, the
quotes are stored as part of the value. So `adopt_image` looked for a rune whose
`path` was `assets/x.webp`, found `"assets/x.webp"` instead, concluded the
picture was new, and minted another rune -- every time the same file was chosen.
Three call sites were wrong this way (`adopt_image`, and the two `set`s that
record a hosted image's URL and node).

Fixed at the source, and tolerated at the seams for databases that already have
them: `resolve_file` strips a surrounding pair of quotes at the one door every
local file goes through, the gallery matcher unquotes before comparing, and the
newsletter renderer compares *resolved paths* rather than strings. A quoted path
that cannot be opened is a picture that is silently not there.

## A failed command reaches the strip, not just a toast

`dispatch_and_reproject` surfaced `!ok` as a toast and nothing else -- four
seconds, then gone, which is why the author had nothing to paste. Failures now
also push an `error` row into the console log with the command that caused them.
The core's own sink cannot cover this case for the reason above, so the
application says it itself.

## Verification

- The four sites, before and after, through the new linter: 4 named, then clean.
- 26/26 gating tests pass, all linters pass, build clean with no warnings.
- The one red test in the run is Void Maiz's `reduce_conformance` at its known
  17/25 -- upstream's, documented in their README as a real gap and non-gating
  there; it appears in our list only because the build directory now picks up
  Maiz's subdirectory tests. Not ours to patch (rule 4).

## Not done

- **The author's database still holds the duplicate image runes** this made:
  `banner`, `banner-4c4a3d10` and `banner-4c4a3d10-2`. They
  resolve again now, but they are clutter, and nothing prunes them.

# Keys beside the database mean beside the .miga (2026-09-16, second entry)

The author: *"we have the IDs and stuff correct in the antfarm, but still can't
publish? or it still ask for keys or something, even though it exists in the
antfarm. make sure the paths and such are properly configured."*

## What was actually wrong

Nothing in the Antfarm. The pages node carried the right project and account id,
`out-imgbb` named its key, and both named their key files **relatively** --
`cloudflare_token.txt`, `imgbb.key` -- which is what the glyph hints recommend
("a token file beside the database"). The files were exactly there, beside
`<org>_*.miga` in the organization's folder.

Every reader resolved a relative key file against `base_dir`, and `base_dir` is
the folder the program was **launched** from: the working copy lives there, and a
`.miga` is extracted into it. So the IDs, which travel inside the database,
always arrived, and the keys, which deliberately do not, were looked for in the
launch folder. The same database published when Hormiga was started from one
place and asked for keys when started from another -- and the previous turn had
just pointed the author at `build/bin` rather than the installed program. The
Publish panel's own comment recorded this failure once before (2026-08-20)
and treated it as a message problem: the absolute path was printed so a person
could see where it looked. That made the error readable and left the behaviour
wrong.

## The fix

`hormiga::find_key_file(name, dirs, &tried)` in `app/paths.hpp`, and
`HormigaApp::key_dirs()`: the opened `.miga`'s folder first, then the working
folder, so every setup that already worked still does. A failure lists every
path tried. Seven readers now use it -- deploy, rollback and `check-host`
(`host_token`), the Publish panel's readiness check, the object store's
`secret_file`, and ImgBB's `key_file` in both `host_problem` and `host_online` --
plus `load_secrets`, so a plain `imgbb.key` beside the bundle is picked up, and
re-read after Open.

**Which `.miga` a working copy came from is remembered on this machine**, in
`<state>.bundle` beside the working copy (already covered by `demo-org.json.*` in
`.gitignore`). Open and Save as write it; New database removes it. Not `config`:
config travels inside the database, and a path into one person's Documents
folder must not travel to the next. Not `cur_miga` either: restoring that on
boot would also change what Save does after a restart, which is a separate
decision nobody asked for.

The CLI's `wire()` now passes `state_name`, so a `--state` other than
`demo-org.json` reads the right note.

## Verification

- Offline-shaped proof through the CLI: a working folder with no token, and a
  fake org folder holding a deliberately malformed token beside a `.miga`.
  Without the note, `check-host` says `cannot read token file: looked for
  <work>\cloudflare_token.txt`; with it, the token is found and the check moves on
  to judging it. The shape test turned out to be a warning rather than a gate, so
  the second run did reach Cloudflare -- with that fake 16-character token and an
  all-zero account id -- and was refused (9106), which is the expected answer.
- 26/26 gating tests, every linter, 101 files within budget. The GUI links (to a
  throwaway name; the real `voidhormiga.exe` was held open by the running app).
- `okf/concepts/platform/security.md` and `AGENT-GUIDE.md` say where a key file
  is looked for.

## Not done

- An existing working copy has no note until its `.miga` is opened or saved-as
  once. The author's was seeded by hand this session.
- `hol_dns` names `cloudflare_token.txt` too, but nothing reads that node yet.

# A priority folder, and the note becomes JSON (2026-09-16, third entry)

The author, straight after: *"the niche tools like 'where is this database' we
should also have an option of selecting like, the folder where things live. and
it looks for a json that has the information. there should be a 'priority
folder' where the files there will be searched first."*

**Read as:** a person can name the folder where an organization's files live;
Hormiga keeps that answer in a JSON file and searches that folder first. The
`<state>.bundle` text note from the entry above lasted an hour and is replaced
by **`<state>.local.json`** (`{"about", "bundle", "priority_dir"}`), still beside
the working copy, still gitignored, still never `config`. The author's own note
was migrated by hand; nothing else had ever written one, so there is no reader
for the old format.

**The order a relative key file is looked for in:** the priority folder, then
beside the `.miga` it was opened from or saved to, then the working folder.
Duplicates collapse, so a priority folder that IS the `.miga`'s folder is listed
once.

**Niche Tools > Where is this database?** now has a *Where its files live*
section: the numbered search order with each folder's role and a red *missing*
for a folder that no longer exists, *Choose a priority folder...* / *Clear*, the
note's file name, and *Check the Antfarm's key files* -- every `token_file`,
`key_file` and `secret_file` on every Antfarm node, **found** with the path that
answered, or **MISSING** with every path tried. That last list is the answer to
"it exists in the antfarm but still asks for keys" without opening a console.

**A folder dialog**, which the app had never had: `on_pick_folder`, the
`on_pick_file` pattern -- `SHBrowseForFolder` on Windows (links `shell32`,
`ole32`), `choose folder` on macOS, and zenity/kdialog/yad/qarma directory modes
on Linux, with the same "install one of these" notice when none exists.

Paths go into the JSON as UTF-8 and come back through `std::u8string`, because
nlohmann refuses non-UTF-8 and a user folder with an accent is ordinary.

## Verification

- Through the CLI, with no token anywhere so the check stops locally and
  nothing is sent: no note -> `work\cloudflare_token.txt`; a note with a bundle ->
  the `.miga`'s folder, then work; a note with a bundle and a priority folder
  named `Llaves de José` -> that folder, then the `.miga`'s, then work.
- **A trap worth recording:** the first run of that proof showed the note being
  ignored. Ninja stops scheduling after the first failure, and the first failure
  was the GUI link, held open by the running app -- so the CLI had not been
  relinked and the proof ran the previous binary. A target build of the CLI
  fixed it; the tests were re-run after it for the same reason.
- 26/26 gating tests, every linter, 101 files within budget; the GUI links (to a
  throwaway name, the real one being open).

## Not done

- **The dialog and the Niche Tools section are unseen in a window**: they
  compile and link, and nobody has clicked *Choose a priority folder...* yet --
  on Linux, the folder dialog is as unverified as the file dialogs were.
- The priority folder applies to **key files only**. Images and other relative
  paths still resolve database folder, then program folder (`resolve_file`),
  because putting a folder of keys and backups ahead of an organization's own
  `assets/` would let it shadow them. Widening it is the author's call.

# Image presets: + Flier, + Banner (2026-09-16, fourth entry)

The author: *"for the images, instead of just 'add new image' there should be a
preset like 'add flier' or 'add banner option' or something (we can think of
others latter)."*

**A preset is an image rune with its purpose already said**, not a new glyph. A
flier is still an `image` -- same gallery, same hosting, same publishing. What
the preset adds is the tag a block looks for, so the picture turns up where it
is meant to without a person knowing the query: the seed's flier grid is
`type:image AND flier`, and Void Maiz's filter grammar matches a bare word
against a rune's tags (and its name), so `+flier` is what makes it appear.

- `domain/image_presets.hpp`: `{id, label, tags, hint}` rows. Flier (`flier`),
  Banner (`banner`). The next preset is one row.
- The Data tab's Images list: **+ Flier** and **+ Banner** side by side, then
  **+ Blank image** (the old button, renamed so the difference is visible). The
  "+ New..." menu lists the presets under Image. Each has its hint as a tooltip.
- `new_image_preset` picks the **file first** -- "add a flier" means a picture,
  so cancelling adds nothing -- ingests it, then between frames (`run_busy`:
  adopting can upload, and the button is mid-draw) runs `adopt_image`, adds the
  preset's tags as one undo step, selects the rune and toasts what it did.
- `adopt_image` now returns the rune's name. It already deduplicated by content,
  so choosing a picture that is already in the gallery tags that rune rather
  than minting a second.

## Verification

- Compiles with no warnings; the GUI links (to a throwaway name -- the app was
  open); 26/26 gating tests, every linter, 102 files within budget.
- That `+flier` satisfies `type:image AND flier` is from Void Maiz's documented
  grammar (`node_matches`: tags + name + `glyph:`), not from a render run; the
  CLI's `find` verb turned out not to take the block query language, so it could
  not stand in.

## Not done

- **Not clicked in a window.**
- **Banner has no consumer that asks for it yet.** A Hero block's banner field
  uses the gallery picker, which does not sort `banner`-tagged images first.
  That is the natural next step, and the author's call.

# LAN sharing: profiles, joining, presence, private notes (2026-09-16, fifth entry)

The author's brief was long and exact — a profile window independent of any
database; "share database" offering *share over local LAN* when the Antfarm
allows it; "discover databases" on the other device; the host asked *"cool_
username_123 wants to be part of the network, allow?"*; everything the Antfarm
says cannot be fetched sent end to end encrypted, keys included; seeing each
other working with one colour per person; private and shared notes; admins and
permissions as bones; an eye on an AWS-hosted future; and whether Void Palabra
should own the "ledger". The design is
[LAN sharing](/concepts/platform/lan-sharing.md); this is what was built and
what it cost.

## The decisions that shape it

- **Joining is not syncing.** Collaboration's rule that credentials never travel
  stands for sync; joining is a separate path that carries keys on purpose, and
  only after a person allows it with the code on both screens.
- **A profile is per computer; a membership is per database.** Identity.md's
  per-database admin profile is revised, not contradicted: still a credential,
  never a person.
- **The Antfarm decides what is sent.** `hol_lan_share` (allow, presence, port,
  room key file, private tags, send_hosted) and `hol_membership` (store, file,
  default role, precedence) — new databases and a fresh Cat Colony have both.
  `domain/collab.hpp` is the capability table, with a planned `hol_sync_relay`.
- **The members registry is its own Void Core document** beside the `.miga`.
- **Presence is sealed to a room key** that only members hold; a name in a
  beacon in the clear would be a leak.
- **The ledger is Palabra's.** No chain and no consensus here; asked for signed
  utterances, capabilities, the transport and an ephemeral channel in
  `MESSAGE_FOR_VOIDPALABRA_hormiga-lan-sharing-ledger-and-trust-2026-09-16.md`.

## What was built

- `platform/profile.*` — username, colour, picture, crypto_kx keypair in the user
  settings folder (`HORMIGA_PROFILE_DIR` overrides); device facts detected live.
- `sync/peer.*` — the beacon carries an opaque `extra` and can listen without
  announcing; `Session` gained a receive ceiling and a timeout. Still ignorant of
  runes.
- `platform/miga.*` — `pack` takes a skip list (hosted pictures).
- `app/lan_wire.*` — offer and presence codecs, room ids, the file-name rule.
- `app/lan_share.*`, `lan_threads.cpp`, `lan_presence.cpp`, `lan_cli.cpp`,
  `lan_internal.hpp` — the plan, the host and join threads, the members
  registry, presence and colours, and the CLI verbs. Split along its seams when
  the first version passed 1,000 lines.
- `ui/share.cpp`, `ui/profile_window.cpp` — Share database (name, description,
  icon; Allow LAN sharing for a database without the node; the plan; members),
  Discover databases (destination folder, offers, Ask to join, the code), the
  Allow/Deny window, the presence strip in the menu bar, marks on Data and Notes
  rows, outlines on the Builder canvas.
- Notes: **Private / Shared** on every note; private runes are withheld at the
  join and at the LAN exchange (`sync_ops.cpp`).
- CLI: `effect profile`, `lan-offers`, `lan-share [seconds] [approve]`,
  `lan-join <address> <port> <folder>`. `HORMIGA_WINDOWS` opens the windows at
  boot for screenshots.

## Bugs the first runs found

- **Colours ran out at about twenty people.** The golden-angle fallback only
  moved hue, every candidate clashed, and the loop gave up and repeated a colour.
  `hormiga_lan_smoke` caught it at 34 people; saturation and brightness now cycle
  too, and the clash distance relaxes until an exact repeat is the only clash.
- **The joiner's code was never printed** when the whole join finished inside
  one 150 ms poll on loopback. Printed after the loop too.
- **The members registry rode inside the bundle** as well as beside it, because
  its node's `file` is a path field; a stale copy would have landed in the
  joiner's working folder. Skipped in a share.
- **A connect could land between the host's listening windows.** Six tries.
- **A new profile picture under the old file name** would have kept showing the
  cached one; each picture gets its own name.

## Verification

- `hormiga_lan_smoke` (new, gating): refused file names, sealed presence with
  wrong-key and tamper refusal, one-datagram beacon with an offer and presence,
  unique and deterministic colours. 27/27 gating tests; every linter.
- **Two processes, two profiles, loopback** (CLI host with `approve`, CLI
  joiner): the offer discovered; the same code on both sides; `Test-Colony.miga`,
  `imgbb.key`, `members.json` (both people) and the host's own room key arrived;
  the local picture inside the bundle and the hosted one not; the private note
  absent; nothing written outside the destination. **A refusal** sent nothing and
  created no folder.
- **Seen in a window:** the Profile (facts detected: Windows 11 build, memory,
  threads, versions), Share database for a fresh Cat Colony (the button live), and
  Discover databases listing the CLI host's offer. Windows Firewall prompted for
  `voidhormiga.exe` on first listen; that is left to the person.
- `headless.cpp` budget 1460 -> 1480 for the four verbs' catalogue rows.

## Not done

- **Two real machines.** The author's test.
- **Clicked in the GUI:** Share, Allow, and the joiner's open-and-download path.
- **Presence between two running windows** — the pieces are unit-tested, the
  live view is not.
- Sync after joining (Q76), room-key rotation when someone leaves (Q73), vault
  secrets for a joiner without a vault (Q74), roles enforced, a relay.

# The author's answers on LAN sharing (2026-09-16, sixth entry)

Four questions went to the author with leans (Q73-Q76) and came back the same
day. Folded into [LAN sharing](/concepts/platform/lan-sharing.md) and cleared
from `developer_questions.md`:

- **The room key stays the same** (§6). The author's lean was no, with an
  explicit instruction not to let easier testing decide it. Decided on the merits:
  the room key reads presence and nothing else, and what a departed member really
  keeps is the API keys, which the next answer handles. It must change for a relay
  (where it would seal data at rest) or when removing a member for cause.
- **The host's Antfarm wins, and keys are meant to go stale** (§3a). *"someone
  can't just join once, then leave forever with my api key … someone has to be
  actively with me frequently, to recieve the new api keys."* So: short-lived API
  keys rotated at the vendor; the host's credentials and hosting nodes supersede a
  member's when they meet; the data still merges. The credential half of a join,
  repeated, is a **refresh** — the join's path, never the sync's. A joiner with no
  encrypted vault is asked to make one rather than given plaintext secrets.
  Decided, not built.
- **The pairing code stays the same for two people** (§2), revisited when trust
  becomes vouching.
- **Sync after joining is automatic, with a progress bar for the first one**
  (§3b), *"as long as it WORKS correctly"* — which it does not yet: deletions do
  not propagate, and an automatic sync would bring deleted runes back on a timer.
  The build order is written down: progress bar; keep each device's enriched state
  between exchanges (Palabra); automatic exchange with present members; credential
  refresh on the same meeting.

Brushed up in passing: `security.md` §4 still described LAN mode as mDNS and
unbuilt, and §5 predated profiles and the members registry; `collaboration.md`'s
status table gains the automatic-sync decision and what it waits on.

# Palabra answered, deletions propagate, and members sync themselves (2026-09-17)

Void Palabra replied to yesterday's message
(`MESSAGE_FOR_VOIDHORMIGA_palabra-sharing-answered-2026-09-16.md`). It is the most
useful reply this project has had: one feature unblocked, two data-loss bugs in
code we already shipped, and two design answers that ruled out what we had asked
for.

## Two bugs in our merge path, found by them

Both lose data on an ordinary sync, with no attacker and no error:

1. **every mantle's `tags` and `rules`, and every rune's `relations`, were dropped
   on every merge** -- `enrich` never carried them and `flatten` wrote them back
   empty, and our splice then replaced the local ones;
2. **two mantles named `a` and `r` merged to zero mantles**, because a CRDT set was
   recognised by its members being named `a` and `r`.

Fixed upstream; we get them by compiling their new sources. **Checked against the
author's own data** as they asked: the one mantle with `tags` kept them through
every version back to 2026-08-19, and it has no `rules` -- nothing was lost. Worth
recording why the third item could not have bitten us: our links live in each
mantle's `layout.edges`, not in a rune's `relations`.

## The replica, and automatic sync

Their `Replica` keeps a device's enriched document **between** exchanges, which is
the memory a removal needs. `sync/replica.*` is the adapter (strings in and out,
no merge logic); `app/lan_sync.cpp` is the loop, and
[LAN sharing](/concepts/platform/lan-sharing.md) §3b is the design as built.

- One replica per database per device, in the profile folder, keyed by
  `config sync.database`. Saved **before** anything is sent.
- The version a replica shows rides in the **sealed presence beacon**, so two
  members who agree never open a connection. When they differ the lower key
  fingerprint connects; both send whole documents, with a progress bar.
- What arrives is merged at the **start of a frame**, and the swap keeps the
  selection and the open document -- `reload_from_state` would have thrown a
  person's place away every few seconds.
- **A join carries the host's replica document**, adopted under the joiner's own
  fresh id, so a deletion made after they join reaches them. Safe to hand over:
  private runes were never observed into it, and a deleted rune's content does not
  stay in it -- probed rather than assumed, and the probe is now a test.
- **The Antfarm is not merged**: §3a says wiring and keys are the host's. Without
  that exclusion the plan's absolute-to-relative key rewrite travelled back and
  changed the host's own Antfarm.
- **`lan-serve` and `lan-sync` are retired.** Palabra's sharpest sentence: one peer
  still enriching afresh resurrects deletions for *everyone* it syncs with. Their
  replacement is `effect lan-stay`, which is also what made the two-process test
  possible.

## What they refused, and why it was worth asking

- **Signing utterances would protect nothing on our path**: we ship documents, not
  utterances, and a signature on a merged document proves who relayed it. Per-change
  authorship needs signed deltas, which decides a wire format that is still open.
- **Our profile key cannot sign.** X25519 agrees; it does not sign. A separate
  Ed25519 key per member is needed, and using one key in two protocols is how
  cross-protocol attacks happen.
- **"Runes carrying a tag" cannot be a capability region**, because whether a rune
  carries a tag depends on state that changes concurrently: two peers would admit
  and refuse the same change and never reconcile. So `role:admin` as a capability
  is out, for a concrete reason rather than taste.
- **Admins-first fits** -- and only as *offering* a default, because the registry
  that says who is an admin is itself synced state.

Recorded in [collaboration](/concepts/platform/collaboration.md) §2 and §4.

## Verification

- `hormiga_lan_smoke` gained replica checks: a deletion propagates after first
  contact, `observe` of its own output records nothing, private runes survive a
  splice, a copied replica is caught as `identity_collision`, and a deleted rune's
  content is gone from the document.
- **Two processes, two profiles, loopback:** join, then the host deletes a note and
  edits a contact while the joiner adds a note; both run `lan-stay`. The deletion
  stayed deleted, both new changes landed, the private note never left, and each
  side kept its own Antfarm. **Seen in a window:** Share database shows *Keeping in
  sync* and both members, the host marked *here*.
- 27/27 gating tests, every linter, 118 files within budget.
- **A bug the first run found:** `effect lan-share` dispatched the new database id
  onto a throwaway core and never wrote it back, so every CLI run invented a new id,
  loaded an empty replica, and re-recorded the whole database as its own -- which
  produced a spurious conflict on a contact's role. The CLI now writes that document
  back, the way `lan-stay` does.

## 0.1.3

`void.json` carries twelve `adds` and **seven `behavior_changes`**, each an object
naming who is affected; the first two are the ones that change what leaves a
computer (joining hands over the Antfarm's keys; members sync without being asked).
`provides.effects` gained `profile`, `lan-offers`, `lan-share`, `lan-join` and
`lan-stay`, and lost `lan-serve` and `lan-sync`.

- **`mago stage` worked this time** -- the check that refused over other platforms'
  Void Core artifacts for 0.1.2 is gone, and `DisplayVersion` came out as `0.1.3`
  without a hand edit. Both findings we sent Void Mago are answered in their tool.
- The staged script now includes `demo-assets`, so the cat photos the Linux report
  found missing actually reach the installer.
- **Installer:** 13,579,216 bytes (0.1.2 was 8.54 MB; the demo assets are 4.4 MB of
  the difference). **Feed:** checked by hand, not taken from its word -- the
  versioned and version-free copies both hash to `082baa3a…`, the sizes match, and
  it says `latest 0.1.3`.

## Still not true

- **Nothing is signed**, and nobody has run the interactive installer over an
  installed 0.1.2.
- **Two real machines have still not met.** Everything above is one machine.
- **Credential refresh from the host** (§3a) is designed and not built, so a
  member's Antfarm keys go stale until they join again.

# Linux updates, and the release that never built (2026-09-18)

The author's Linux machine refused the 0.1.3 update: *"this release carries no
usable sha256"*. The client was right to refuse. Everything upstream of it was
wrong, in three places, and the author authorised this session to act in Void
Palabra, Void Core and Void Mago for this one update. Each repository's change
was made in that repository and recorded in its own OKF. Nothing was patched on
behalf of an agent that had not already committed it.

## What was wrong

1. **The 0.1.3 Linux and macOS archives were never built.** `release.yml` cloned
   Void Palabra and Void Core from GitHub. Each had a committed and **unpushed**
   commit that 0.1.3 needs: Palabra `4578ed4` (which adds `src/crdt/validate.cpp`)
   and Core `0355351` (0.2.14, our floor). Configure failed on the missing file.
   The same two commits are why `ci.yml` has been red since 0.1.2
   (`spine_smoke`'s glyph checks fail against the older core).
2. **The feed named a file nobody builds.** Mago's `installer_name()` answered
   `VoidHormiga-0.1.3-linux-x64-setup` for Linux. The runner packs
   `...-linux-x64.tar.gz`. `feed --artifacts` found nothing and wrote
   `"bytes": 0, "sha256": null`. **Mago 0.1.8** names the archive. See
   `../VoidMago/okf/concepts/shipping.md`.
3. **Even a checked archive would not have installed.** Off Windows,
   `launch_installer` ran `xdg-open` on it, which opens an archive viewer.
   **0.1.4** unpacks it beside the running install and opens the new binary on
   the same database: [distribution §4a](/concepts/platform/distribution.md).
4. **The Intel macOS leg had never run.** `macos-13` is a retired image, so every
   release run queued on it for 24 hours and was then cancelled. It is now
   `macos-15-intel`.

## 0.1.4

- `update::is_archive`, `unpack_beside`, `launch_unpacked`. The modal offers
  *Unpack and open it* for an archive. `update_smoke` §11 builds a tarball,
  unpacks it beside a fake install, and checks that it refuses to unpack over
  the running folder. Those checks run on POSIX only, because Windows is still
  the installer path.
- 40/40 tests on Windows.
- **Release order, now binding:** tag → the runner attaches the archives →
  download them into the stage folder → `mago feed --artifacts` → upload the
  feed. A feed written before the archives exist repeats 0.1.3.

## Still not true

- **A 0.1.3 Linux install has to be updated to 0.1.4 by hand, once.** After
  that, updates run from inside the app.
- **Nobody has run a macOS archive.** `platforms` stays
  `["windows-x64", "linux-x64"]`, so the feed lists no macOS entry.
- **`ci.yml`'s Windows leg fails at configure.** Void Maiz's `find_library`
  looks in `build/` and `build/bin/`, but an MSVC multi-config build puts the
  core in `build/Release/`. The Windows release is built locally, so this does
  not block shipping. It is noted here and not fixed.

## Shipped (2026-09-19)

- **All three release legs built on the first run**, `macos-15-intel` included.
  The release carries the Windows installer and Linux, Apple Silicon and Intel
  macOS archives, each also under its version-free name.
- **Feed:** the Linux archives were downloaded into the stage folder *before*
  `mago feed --artifacts` ran. Checked by hand: all four files hash to what the
  feed says and match its `bytes`. The Linux digest `d59106f8…` equals the
  runner's own `SHA256SUMS-linux-x64.txt`. The live feed says `latest 0.1.4` with
  a sha256 for both `windows-x64` and `linux-x64`, and `voidhormiga-cli update
  --check` reads it.
- **`ci.yml`, first run with Core 0.2.14 and Palabra `4578ed4` public:** macOS
  passes 37/38. `spine_smoke`'s glyph failures are gone, and `update_smoke` §11
  (the unpack) passed on a real BSD `tar`. The one failure is `golden_render`,
  where BSD `sed` stops with *illegal byte sequence* on UTF-8 input, the same as
  since 0.1.2 (a locale issue in `tools/golden_render.sh`). Windows still fails
  at configure, as noted above.

# The author's two-machine test: fixes, and networking belongs in Void Maiz (2026-09-19)

The author ran 0.1.4 on Windows and Linux against one shared database and sent
nine notes. *"Overall connecting to each other works fantastically."* Their
conclusion is the headline: **Void Maiz should own networking, as an optional
module that requires Void Palabra, and Hormiga should specialize it.** That is
now [Q73](/developer_questions.md) with a lean. It is asked upstream in
`MESSAGE_FOR_VOIDMAIZ_hormiga-networking-belongs-in-maiz-2026-09-19.md` and in a
companion message to Void Palabra.

## Fixed

- **Presence matches on rune id** (note 3). Private `note-1` on one device and
  shared `note-1` on the other: presence matched on the name and marked the
  private note as someone else's. Void Core already gives every rune a random
  40-bit `spirit.id`, and Palabra already merges on it, so the fix was ours. The
  beacon carries `ids`, and `on_rune` matches on them.
  [lan-sharing §6](/concepts/platform/lan-sharing.md). `lan_smoke` checks the
  round trip.
- **Names that two members cannot both mint** (note 3). `mint_name()` replaces
  seven copies of the counting loop: `new_rune`, both Builder palettes, the Map,
  and the Calendar. In a database with a `hol_lan_share` node it mints
  `<glyph>-<4 hex of the device fingerprint>-<n>`.
- **The link picker's ID conflict** (the screenshot). Every row's label ended in
  `"##" + id`, and `id` was already `"##linksearch"`, so all rows shared one ID.
  Now there is one `PushID` per rune.
- **The Document options toolbar wraps** (note 7). A new `flow()` /
  `flow_button()` in `app_internal.hpp` stays on the line only when the next
  item fits. It is available to any other toolbar that runs off its window.
- **Profile edits are written to the log** (note 1). They are deliberately not
  dispatcher commands: the journal travels with a shared database, and a
  replayed "set username" would rewrite the other member's profile.

## Not fixed, and why

- **Pictures do not reach the other member** (note 9). Only the state document
  syncs after a join. This is a protocol feature, and Q73 decides where it lives
  ([Q77](/developer_questions.md)).
- **The Antfarm does not sync** (note 8). That was deliberate (§3a). The author
  now wants it to, so it is [Q78](/developer_questions.md).
- **Tagging the UI, and presence on tabs** (notes 4 and 5) are
  [Q75](/developer_questions.md) and [Q76](/developer_questions.md). Nothing is
  built per view, because the author said not to assume the final Builder,
  Calendar or Map.
- **The document builder on the Linux member** (note 6: empty event and contact
  cards, content that differs and does not update) is **not diagnosed**. It needs
  a reproduction. Candidates to rule out: runes minted with the same name on
  both devices (now mitigated), and the joiner's view of a mantle created after
  the join.
- **The crash adding an image on Linux** (note 9) did not happen again after a
  restart. Nothing is known about it yet.
- **Other people's highlights did not show on Linux until a restart** (note 2).
  This is probably presence not starting after a join, not a Linux problem. It
  needs checking.

40/40 tests on Windows.

# Networking moves to Void Maiz — stage A (2026-09-19, second entry)

Void Maiz answered our proposal by building it:
`MESSAGE_FOR_VOIDHORMIGA_maiz-networking-is-built-here-is-how-to-adopt-it-2026-09-19.md`,
and `../VoidMaiz/okf/concepts/networking.md`. Three stages; this is A, and it is
a **migration, not a redesign** — the application behaves as it did, except that
the Map and the Calendar now have presence, which they never had.

## What changed

- **Views declare, Void Maiz draws.** `HormigaApp` holds a `maiz::Surfaces`
  (rebuilt every frame in `frame()`), a `maiz::Roster` and this device's
  `maiz::NetSettings`. `ui/share.cpp`'s `mark_item` and `outline_nodes` are
  **deleted**. Surfaces so far: `table:data`, `list:notes`, `canvas:builder`,
  `canvas:antfarm`, `map`, `calendar`.
- **One answer to "may this rune leave?"** `share_filter()` reads the Antfarm's
  private tags once; `share_now` holds it for the frame. Sync and presence call
  the same function, so they cannot disagree, and the padlock a person sees is
  that function's answer rather than a second opinion.
- **The wire carries Void Maiz's presence payload** in the sealed beacon's `p`.
  The 0.1.4 fields go out beside it, and a peer that sends none is rebuilt from
  them, so a 0.1.4 client still works both ways.
- **Who a peer is comes from the transport**, not from the payload: the roster
  is keyed on the fingerprint whose key opened the sealed blob. The colour is
  still the members registry's, so no two people are shown alike.

## Void Palabra is a TARGET now, not a copied source list

Configure broke the moment Maiz's networking appeared: Maiz embeds Palabra with
`add_subdirectory`, and our `CMakeLists.txt` compiled its own `voidpalabra`
target from a hand-copied file list. Two targets, one name.

The copied list was already the thing that broke the 0.1.3 release build —
Palabra added `src/crdt/validate.cpp` and nobody updated the list. The original
reason for copying (their tests ran against our source root as a subdirectory)
is gone: Palabra guards its suite behind `VOIDPALABRA_TOP_LEVEL`. So we take the
target if Maiz already brought it, and bring it in ourselves otherwise.

- 42/42 tests, which now include Void Maiz's `presence_smoke` and `net_smoke`.
- The desktop application starts and draws.
- `app.hpp`'s budget 1215 → 1230, with the ratchet note the table asks for: four
  members that REPLACED per-view presence code.

## Still to do

- **Stage B**: the profile editor, the member list and a Networking section in
  Settings, all Void Maiz's.
- **Stage C**: `voidmaiz_net` over Palabra's session, replacing `lan_sync.cpp`.
  **The author decided (2026-09-19):** our room-key-sealed LAN channel MAY carry
  Palabra session frames before Palabra's trust model lands — **on the LAN
  only**. Signing plugs into `NetOptions::sign`/`verify` later.
- **Stage D**: push and release, so both machines can be tested again. **It is
  blocked upstream:** Void Maiz's networking is not committed (its GitHub repo
  still holds only the 2026-09-01 commit) and Void Palabra is two commits ahead
  of its remote. CI and the release runners clone both from GitHub.

## Stage B: the profile, the member list and a Networking section

- **Settings > Networking** is `maiz::draw_network_settings`, drawn whole. The
  author asked for the section; what Void Maiz adds is that the SENDER's
  switches and the RECEIVER's switches stay visibly apart. Saved to
  `network.json` beside the profile, never in the database, because these are
  this device's.
- **Who is here** in the Share window is `maiz::draw_member_list` over the
  roster, with what each person is working in. The members registry below it
  stays ours: who was let in, when, and by whom is not presence.
- **Avatars per workflow**: `presence_surface_badges` at the top of each
  section window, collapsing to "+N" past three. Not on the tab itself — a
  docked tab bar belongs to ImGui. Settings turns them off, which is the
  answer to the author's *"then you'd have these tabs be filled with a ton of
  like, circles and profile icons"*.
- **The Profile window stays ours** (avatar, device facts, the key, the twelve
  colours the members registry assigns from). `maiz::draw_profile_editor` edits
  a name and a colour, and ours edits the thing those are read from. Reported
  back to Void Maiz rather than worked around.

## Stage C: the sync seam is Void Maiz's, and two processes proved it

`app/lan_sync.cpp`'s whole-document exchange is no longer the path. `maiz::Network`
drives Void Palabra's session per link; `app/lan_net.cpp` is what an application
still owns, and it is four things: where the replica is saved (`persist`, which
runs before anything leaves), what may leave (the same `ShareFilter` presence
reads, plus "not the Antfarm"), which fields name files, and moving the bytes.
The 0.1.4 path stays compiled for a build without `voidmaiz_net`.

**Tested between two processes**, two profile folders, two databases, over the
real sealed transport — the first time anything here was proven outside one
document:

- a contact made on A appeared on B, and one made on B appeared on A, with its
  field values;
- a note tagged `private` did **not** travel, while a note beside it did;
- both sides logged the hello, the merge and the goodbye.

## Three defects the test found, none of them Void Maiz's

1. **A quiet socket read as a broken one.** `sync::Session::receive` reported a
   receive timeout and a dropped connection with one message, and every caller
   had read it as "the connection dropped". That was harmless while a receive
   only ever followed a send; Palabra's frames arrive when the peer has
   something to say, so the first 700ms of silence tore the link down and the
   peer reported *"the peer never said hello"*. `recv_all` now distinguishes a
   timeout with nothing read from a frame that stopped halfway.
2. **One member-sync port for every device.** Two Hormigas on one machine dialled
   each other's port — which is to say, their own. A device now announces its
   sync port in its presence (`share.port + 1`). On two machines nothing changes;
   on one, testing is possible at all.
3. **The listener stopped listening while it pumped.** A session moved into its
   own thread, so a second member (or a reconnect) does not meet a closed port.

## Assets are named by their sha256 now

`ingest_asset` used 32 bits of FNV, which deduplicates fine and proves nothing.
A file that travels is verified against its address by the receiver, so the
address has to be a real digest, and `sha256_hex_anywhere()` is what finds it in
the path a rune stores. Files ingested by an older version keep their 8-hex
names: they are not addresses, so they are never asked for, which is what they
do today.

- 42/42 tests, the desktop application starts and draws.
- Conflicts are Void Maiz's `draw_conflicts` over `Network::conflicts()`, and a
  stale answer is refused rather than overwriting a value nobody saw.

# 0.1.5, and four decisions taken in other repositories (2026-09-20)

The author authorised this session to decide for the siblings and for Void Mago,
and to push. Every change was made in the repository that owns it and is
recorded in its own history; nothing was patched from here.

- **Void Maiz** — its networking, touch and mobile work existed only on this
  machine (its GitHub repository held one commit, from 2026-09-01). Built and
  tested it first: 15/16, the sixteenth being `reduce_conformance` at its known
  17/25. Committed and pushed. Its correspondence file was left out of the
  commit, on the family's rule that a message is not project.
- **Void Maiz, second** — `find_library` for Void Core searched `build/` and
  `build/bin/`, and Visual Studio writes to `build/Release/`. So a Windows host
  was told to build a core it had already built. **This is what had made our own
  Windows CI red since 0.1.2**, and it read as a missing step rather than a
  search path. Fixed there and pushed.
- **Void Palabra** — two commits, including the sync protocol stage C needs,
  existed only here. Pushed unchanged.
- **Void Mago 0.1.8** (2026-09-18, this session) — non-Windows artifacts are
  named `.tar.gz`, which is what a release runner actually builds.

## What is still not right, and is not a release blocker

`golden_render` fails off Windows. Two causes, one fixed:

- **macOS**: `sed` refused UTF-8 it could not decode in the runner's locale, on a
  fixture full of Spanish. `LC_ALL=C` — every pattern there is ASCII. Fixed.
- **Linux**: the rendered bytes genuinely differ — the calendar `.ics` and three
  webfonts. Both writes are binary and the fonts are copied with `copy_file`, so
  the cause is not line endings at the seam we looked at, and it was not chased
  during a release. The golden remains a **Windows-captured** net, which is what
  it has always been in practice.

## 0.1.5 shipped (2026-09-20)

- **All three release legs built on the first run**, from GitHub, with Void Maiz
  and Void Palabra finally public — which is what stage D was waiting on.
- **Installer:** 13,919,311 bytes. The staged script is identical to 0.1.4's
  apart from the version, diffed with the version and date masked.
- **Feed:** the Linux archives were downloaded into the stage folder before
  `mago feed --artifacts` ran. Checked by hand: all four files hash to what the
  feed says and match its `bytes`, and the Linux digest `51b8807b…` equals the
  runner's own `SHA256SUMS-linux-x64.txt`. The live feed says `latest 0.1.5`
  with a sha256 for both platforms, and the client reads it.
- **The macOS archives are built and unrun**, so `platforms` stays
  `["windows-x64", "linux-x64"]` and the feed lists no macOS entry.

**The exit test is the two machines.** 0.1.4 and 0.1.5 do not sync with each
other, by design: the whole-document exchange is gone. Both computers take the
update, or neither does.

# The link that died and was never rebuilt, and a console worth typing in (2026-09-20)

The author ran 0.1.5 on two real machines. Presence worked — *"i can see what
profiles are selecting or editing their things"* — and **nothing synced**: not an
edit to an existing rune, not a new one.

## The defect

`net_tick` queued outgoing frames with `rt.link_io[o.link]`, and `operator[]`
CREATES. A finished link thread erased its entry; the next frame put an empty
one back; and that ghost was enough to convince `net_links` a link already
existed. The member was never dialled again, every frame went into a queue
nobody carried, and the two devices sat there present to each other and silent.

**It could not have been caught by the test that passed.** A link lived 25
seconds and the two-process test ran for fewer. So the test now models the
failure instead: B syncs, leaves, makes an edit, and comes back inside one
session on A. The edit arrives, with its field value. A link also lives as long
as its session now, rather than 25 seconds.

The honest lesson is about the shape of the test, not the bug: a test shorter
than the lifetime of the thing it tests proves the first moment and nothing
after it.

## The console (ui/console.cpp), and why it left `maiz::draw_log_strip`

The author asked for per-library tags and colours (CRE / MAZ / PLB / ALM / HRG),
a `clear` that does not destroy the record, selectable text, verbosity that
suits an agent as well as a person, `ls` and `cd` over graphs, and an Apply
button for settings that deserve a second step. All of it is in, written to be
lifted, and offered to Void Maiz
(`MESSAGE_FOR_VOIDMAIZ_hormiga-the-console-is-a-shared-surface-2026-09-20.md`,
[Q81](/developer_questions.md)).

`profile`, `profile username <name>` and `profile color #rrggbb` are typeable
there too — the author's point that Void Maiz owning the profile is *more*
reason for it to be reachable from the console, not less.

## Two asks that are design, not code

- **[Q79](/developer_questions.md)**: the database deserves a profile of its own
  — id, name, description, picture, who made it, and what its Antfarm can do —
  rather than two config keys read at share time.
- **[Q80](/developer_questions.md)**: the room key should change on every new
  share, which reverses 2026-09-16. The hard part is the member who is offline
  when it rotates, and that is the author's call to make.

## 0.1.6 shipped (2026-09-20)

All three release legs built on the first run. Installer 13,951,696 bytes. The
feed was written after the Linux archives were on disk and checked by hand: all
four files hash to what it says and match its `bytes`, and the Linux digest
`3741f4e3…` equals the runner's own. The live feed says `latest 0.1.6` and the
client reads it.

**0.1.5 should not be used for sharing** — its members go quiet after the first
link ends. The release notes say so in the first behaviour change.

# The Antfarm gets a folder, the phone gets a concept, and Void Maiz's September is mapped (2026-09-22)

The author asked for three things at once: integrate what Void Maiz grew (much
of it carried over from Hormiga, demonstrated on Interaction Combinators); begin
thinking about a phone Hormiga that is *"a significantly diminished version"*
and puts UX first; and give the Antfarm the design it has been waiting for,
starting with documentation to study: *"quite possibly one of the most
important structures for hormiga, and i'm still leaving it without a proper
design. This is actually because of the very fact of how important the antfarm
is."* No release.

## The Antfarm is a folder

`okf/concepts/platform/antfarm.md` (342 lines, layered by date, partly
superseded by itself) is now `okf/concepts/platform/antfarm/`: an index with
the invariants any redesign must keep and a dated decision ledger, then
[the graph as built](/concepts/platform/antfarm/model.md),
[holidays](/concepts/platform/antfarm/holidays.md),
[capabilities](/concepts/platform/antfarm/capabilities.md),
[how the outside APIs map on](/concepts/platform/antfarm/mappings.md) (research),
[across devices](/concepts/platform/antfarm/collaboration.md),
[CLI example usage](/concepts/platform/antfarm/cli-examples.md) and
[the redesign workbook](/concepts/platform/antfarm/redesign.md). Nothing was
dropped. 31 inbound links moved, and `lint_okf_links` checks 706.

**Writing it from the code, not the old page, found two things the old page
said were true and are not:**

- **The dispatcher accepts ill-typed links.** `link core site-pages
  --relation 1:1` puts `records` into a `site` port, `--relation 9:1` names a
  port that does not exist, and `validate` answers `valid` after both. Only the
  canvas checks types. [Q83](/developer_questions.md), and
  `MESSAGE_FOR_VOIDCORE_hormiga-ports-at-the-door-2026-09-22.md` asks who owns
  port semantics.
- **No code reads the wiring.** Every consumer finds its node by glyph, so an
  unwired `hol_github` publishes as well as a wired one. "Wiring is
  configuration" is a commitment the code does not keep. That is the
  workbook's question A2.

Also counted: of the 18 kinds a person can place, 11 have code reading their
fields, two are live features with decorative nodes (`hol_csv`, `hol_html`), and
five are placeholders. Two Antfarm effects (`import-rescue`, `serve-site`) have
no CLI twin. The CLI examples were run against the shipped binary in a
throwaway folder, and every output on that page is verbatim.

The redesign's twelve questions are [Q82](/developer_questions.md), with
leans, in the workbook. The one the session could not investigate is B10, the
canvas's own misbehaviour, which needs the author at the canvas.

## The phone

[Hormiga on a phone](/concepts/sections/mobile.md): a member doing field work,
never the host or the composer. Four rooms (People, Calendar, Map,
Publications) and a third front-end (`src/phone/`) over the same core. The
Builder is answered by the query-backed block: on a phone you edit the data,
and the documents follow. What remains is an outline with bilingual text edits.
The gap analysis, for the question *"does maiz have enough ability to carry
that forward?"*: **for chrome and networking, mostly yes. For screens, it gives
primitives by design. For the Builder, nothing would carry the grid, and
nothing should.** The blockers are Void Maiz's accented keyboard, navigation
and Back, and platform intents, plus our own libsodium ([Q67](/developer_questions.md),
now urgent: a phone that cannot build it cannot join). [Q84](/developer_questions.md).
The asks are sent in
`MESSAGE_FOR_VOIDMAIZ_hormiga-phone-gaps-and-two-adoptions-2026-09-22.md`.

## Void Maiz's September, piece by piece

[Void Maiz uptake](/concepts/projects/void-maiz-uptake.md). **Hormiga builds
against today's Void Maiz with no changes**: 48/49, the one failure being
`reduce_conformance` at upstream's known 17/25. Two adoptions:

- **Tag suggestions** are `maiz::suggest_tags` now. Consumed
  `MESSAGE_FOR_VOIDHORMIGA_maiz-tag-suggestions-are-in-the-library-now-2026-09-22.md`
  (deleted after this entry). `compute_tag_suggestions` is deleted and our cache
  stays. Connective mode takes the best link, not the sum: their fix to our
  bug, recorded in [the recommender page](/concepts/allomone/tag-recommender.md).
- **`CanvasStyle::device_tag` is set every frame** from `device_tag()`. Void
  Maiz's canvas mints names through it, and both our canvases place nodes
  through its palette, so **the shared Builder had been minting `<glyph>-1` on
  every member**. That is Interaction Combinators' two-device bug, live here.
  It is a candidate cause for the undiagnosed Builder note of 2026-09-19.

Measured, not adopted: **Void Maiz's update client reads our live feed**
(`maiz_update_smoke --probe`: it offers 0.1.6 to 0.1.5 on both platforms and
nothing to 0.1.6). Migration waits for the phone build, which is what it buys
([Q86](/developer_questions.md)). Kept: our sealed LAN transport over their
unencrypted `LanSession`, and our profile. Open: whether Builder `row`, `col`
and `span` should converge like positions ([Q85](/developer_questions.md)).
Q73 is cleared: networking moved, and we adopted it.

## Verification

- 48/49 on Windows. `reduce_conformance` (upstream, known) is the one failure.
- `check_layering`, `find_long`, `lint_host_seams`, `lint_glyph_fields`,
  `lint_nfc` and `lint_okf_links` (706 links) all pass.
- The GUI was not run this session. The `device_tag` change affects which name
  a newly placed node gets in a shared database (`<glyph>-<tag>-1` instead of
  `<glyph>-1`), and nothing else.

# The phone front-end, scoped by the author and built (2026-09-23)

Void Maiz's networking now works across Linux, Windows and Android (its only
new commit since yesterday makes the Linux build start on somebody else's
machine). The author wants to test that with Hormiga, and scoped the phone
tightly: **no Builder, no Map, no Antfarm, no visible console, no windows**;
screens under a navigation bar; the Data screen is what gets tested across
devices, and the Calendar gets a phone overhaul. Also: Allomone must work
across both forms, and **the navigation bar and UI identity belong to Void
Maiz**. [Mobile](/concepts/sections/mobile.md) is rewritten around it, and Q84
is answered and cleared.

## Built

- **`src/phone/`**: a bottom navigation bar (Data, Calendar, Together, Me),
  app bars, Back, and a stack of screens per destination (`nav.hpp`, written
  to be lifted into Void Maiz), plus the four screens (`phone.cpp`). Run on
  any desktop with `voidhormiga --phone <database>`, and add `--touch` for the
  drawn keyboard. The phone's own window does not write `imgui.ini`, so the
  desktop's dock layout is untouched.
- **`frame()` split**: `frame_prelude()` (merges, jobs, deferred commands) is
  shared, and then the desktop draws its dockspace or the phone draws its
  screens. The phone is a method on `HormigaApp`, not a separate object,
  because the LAN runtime, replica and host seams hang off it. That is recorded
  in the concept, together with why it is still a front-end and not a skin.
- **Layering**: `phone/` may not include `ui/` (`check_layering.py`).
  `LanRuntime::draw_discover` and `draw_profile` were split into bodies the
  desktop windows and the phone screens both call. Their one-line dim hints now
  wrap (`maiz::dim_wrapped`), which helps narrow desktop windows too.
- **Presence stays consistent across forms**: the phone declares the desktop's
  own surface ids (`table:data`, `calendar`). A surface's id is the concept,
  never the form.

## Measured

On one machine, with two profiles (`HORMIGA_PROFILE_DIR`), against the
synthetic Cat Colony in a scratch folder:

- the CLI shared the database (`effect lan-share 300 approve`); the phone's
  Together screen found it, asked to join, and received it sealed ("phone-cat
  joined - 4 files sent, sealed"); the photos came across;
- a name edited on the phone's detail screen reached the host through
  `lan-stay`: `"display_name":"Bandit the Brave"` in the host's database. The
  host's log reported one conflict mid-merge and `conflicts: 0` at the end;
- a quick-added event was minted `food-drive-081f-1`, device-scoped.

**Seen once, not reproduced:** the first phone edit was lost while "a member's
changes arrived" in the same seconds, and the retry committed. If a merge
landing mid-typing drops the field being edited, it is a bug for both
front-ends. It needs a test that types while a merge lands.

48/49 (`reduce_conformance` is upstream's known 17/25). `check_layering`,
`find_long` (`app.hpp` 1242/1245), `lint_host_seams` and `lint_okf_links` pass.

## Asked upstream

`MESSAGE_FOR_VOIDMAIZ_hormiga-navigation-and-ui-identity-2026-09-23.md`: take
the navigation bar (ours is ready to lift), and make a surface's *form*
(window, screen, sheet) and the device's *form factor* readable by Allomone,
the way `device "pen"` reads the input channel. Nothing is tagged "mobile"
here until then.

## What stands between this and an APK

libsodium on Android ([Q67](/developer_questions.md): vendor the 1.0.20
sources, the author's yes needed), then yesterday's Void Maiz gaps: accented
keys, Back routed on a device, and the lifecycle hooks.

# The phone's own keyboard, built in Void Maiz, taken up here (2026-09-23, second entry)

The author gave this session permission to develop Void Maiz directly, and asked
that the two stay distinguishable. The keyboard work is **Void Maiz's**, recorded
in its OKF (`../VoidMaiz/okf/concepts/text-input.md` and its log). What is
**Hormiga's** is below.

The brief: Interaction Combinators' drawn keyboard "doesn't work at all"; the
author does not want a drawn keyboard (*"Custom keyboard is too much of a hassle
(and other apps already deal with that, in fact, we should focus on the
integration of the keyboard)"*); Flutter and Dart were worth investigating, but
complete control of the GUI is not negotiable; and *"the integration of a
keyboard is very similar to a holiday is it not? An external domain that has to
map onto our GUI mantle?"*

It is, and that is how it was built upstream. The pivot is the field's editing
state (text, selection, composing), which is the same value Flutter's
`TextEditingValue` carries. A pure mapping turns it into the keystrokes every
ImGui field already accepts. One Java class (`org.voidmaiz.MaizActivity`) is
the Android crossing. The widget registry picks the keyboard from the field's
key. The Flutter verdict: take its keyboard design, not its runtime, because
Flutter also owns every pixel and still hands the keyboard to the platform
across exactly this seam.

**Hormiga's part:**
- `enable_phone(touch, keyboard)`: the phone takes a `TextInputPlatform` when
  its shell has one, runs `text_input_frame` first thing each frame, and keeps
  the drawn keyboard only as the fallback.
- The phone's own fields declare their kind: search → `Search`, quick add →
  `Text` with a `Go` key. Detail fields come from the registry, so `phone`
  gets a dial pad and `email` an @ row with no Hormiga code.
- The screen ends where the keyboard begins, and an activated field scrolls
  into view above it.
- **Inherited from the Void Maiz change:** `IMGUI_USE_WCHAR32`. Every emoji
  typed into any Hormiga field on the desktop had been turned into U+FFFD. It is
  fixed for this application too, which needed a full rebuild, and the icons and
  the phone still draw correctly (checked on screen).
- `android_system_key` (Back) is in Void Maiz for the Android shell Hormiga does
  not have yet. When it does, that shell calls it, and the phone's Back
  navigation works on a device.

**What still stands between Hormiga and an APK:** libsodium for Android
([Q67](/developer_questions.md)), then an Android shell. Interaction Combinators'
`main_android.cpp` is the template, and it now shows the keyboard hookup.

50/51 (`reduce_conformance`, upstream's known gap). `check_layering`,
`find_long` (`app.hpp` exactly at its 1245 budget) and `lint_host_seams` pass.

# Cryptography leaves Hormiga (2026-09-23, third entry)

The author asked what Q67 really involved, whether another library could stand
beside libsodium, what "hand-rolling" means, and what Signal does. The answers
are in the conversation, with sources. The findings that shaped the decision:
- **libsodium is open source**: ISC-licensed, maintained by Frank Denis, and a
  fork of NaCl.
- **Android's platform crypto cannot speak Hormiga's protocol.** It is Java-only,
  and it offers neither Argon2 nor XChaCha20.
- **Monocypher** (two files, CC0/BSD-2) has every primitive Hormiga uses except
  libsodium's streaming format, SHA-256 and an RNG.
- **Signal bundles one crypto library for every platform** (libsignal, Rust,
  AGPLv3).

Then the author decided the larger thing: **a crypto protocol is not Hormiga's
concern.** Hormiga needs it (for the vault, backups, the LAN seal) but it is
not what Hormiga is about. It should live elsewhere and serve an ESP32, iOS and
any transport (Reticulum was named). Platform-only crypto is out.

Recorded as [Q87](/developer_questions.md): the move is decided, and the owner
is open. The lean is a new sibling for identity and sealing, with Void Palabra
keeping its 2026-09-19 hooks and the question of *who may*. Q67 is superseded
by it. Nothing in the code changed.

# Void Snape is founded; Q87 answered (2026-09-23, fourth entry)

The author named the owner of cryptography: **a new sibling, Void Snape**, at
`../VoidSnape`. Its primary goal is *"a cryptography library that owns the
protocols and bind vetted primatives that ANY DEVICE can run"*, and it should be
**compatible with Reticulum**. It is about compatibility and holidays, with
security taken as given, and it is not built on Void Core (the Void Mago
treatment). This session wrote Snape's founding OKF at the author's request:
- boundaries with Void Palabra, Void Maiz, Void Core and applications;
- four holidays: primitives, interfaces, custody, entropy;
- Reticulum compatibility from its manual;
- ten open questions;
- a roadmap whose first two phases need no hardware.

It also drafted messages to Void Palabra (the seam) and Void Core (the author's
question whether Core should split into pure structures and the command layer).

**The finding that shapes Snape:** no single vetted library covers Reticulum's
authoritative suite. libsodium has no AES-CBC, mbedTLS has no Ed25519, and
Monocypher has no AES and no SHA-256. So primitives are a holiday chosen per
operation, composed across providers.

**Hormiga's side:** [Void Snape](/concepts/projects/void-snape.md). The vault
and backups move first, in their current formats. The LAN moves to Reticulum
links later, as a wire change. The phone links Snape instead of a Windows
libsodium. Q87 is answered and cleared, and Q67 points there. No Hormiga code
changed.

# Reticulum for all of Hormiga's peer networking (2026-09-23, fifth entry)

The author: *"reticulum is just the way to go here"*, and asked whether Void
Palabra can use it, whether that covers Hormiga and all of Void Maiz's
networking, and whether it works on Android and iOS. The answers are recorded in
Void Snape's log. For Hormiga:
- **Member sharing and sync move onto Reticulum links.** This replaces the
  sealed UDP beacon, the join code, the short authentication string and
  `secretstream`.
- **Who may join, the members registry, and what stays private remain
  Hormiga's.**
- **Publishing, object stores, image hosts and the update feed stay HTTPS.**
- **On an iPhone**, the practical shape is a TCP link to the organization's
  always-on node, because iOS allows no background peer-to-peer and gates LAN
  multicast behind an Apple entitlement.

No code changed.

# Reticulum for everything; Void Snape archived (2026-09-23, sixth entry)

The author: *"let's not use void snape at all! apologies, it can just be
archived thing ... let's just use reticulum for everything! all our netoworking
needs, with palabra as its void based translation! ... hormiga shouldn't need to
actually ddeal with too much of ths, just re-implementing things."*

- **Void Snape is archived**: a banner in its README, CLAUDE.md and index, and a
  log entry. Its research is kept as history.
- **Void Palabra** gains a Reticulum concept (`status:planned`,
  `../VoidPalabra/okf/concepts/reticulum.md`) and a log entry. The core stays
  zero-dependency, Reticulum lives in an optional `voidpalabra_reticulum`,
  frames ride links, and a link's identity answers `sign` / `verify`. None of
  Palabra's rulings are reversed, and its OKF checker passes.
- **Void Maiz**'s LAN page now says its sockets become Reticulum interfaces.
- **Measured in a scratch clone of microReticulum** (C++17, Apache 2.0,
  `40fa628`): the host drives its I/O; Resources are built; there is no
  AutoInterface; `Transport` is static; and **it builds on Windows with MinGW
  after four small portability fixes**. These are candidates for upstream, with
  the author's yes.
- **Hormiga:** the [Snape page](/concepts/projects/void-snape.md) now says what
  Hormiga re-implements and what stays its own. **Q88** opens: at-rest
  encryption (the vault, backups) has no home in Reticulum. The lean is that it
  stays in Hormiga, unchanged, and a phone that joins over Reticulum needs no
  libsodium.
- The author's Void Core question (split the pure structures from the command
  layer?) is re-drafted from here:
  `MESSAGE_FOR_VOIDCORE_hormiga-should-core-split-2026-09-23.md`.

No code changed in any repository.

# Reticulum built in Void Palabra; tests over a bad network (2026-09-24)

The author: *"we probably can't talk to reticulum's author, so count that out
entirely, and work around the bugs instead ... with netowkring and such, tests
are going to be very important to be able to run ... the split of the void core
is something for LATER"*.

- **Void Palabra now has `voidpalabra_reticulum`** (the author allowed edits
  there), and its Reticulum page is `status:current`. It vendors microReticulum,
  pinned and patched in the open (`vendor/reticulum/VENDORED.md`). It is proven
  against the official Python Reticulum: identical destination hashes, links,
  packets and Resources both ways, and a Palabra replica converging over a link.
- **Tests on one device.** A seeded UDP relay drops and reorders datagrams
  between two processes. It found five defects a clean loopback never showed:
  no link watchdog, a single-thread deadlock, silently dropped Resources, a lost
  proof holding a link for 50 s, and a half-open handshake that only the sync
  session can see. All ten defects found so far are worked around in Palabra.
  No message goes upstream.
- **Void Maiz has `RnsSession`** (the author allowed edits there too): its LAN
  session's job over Reticulum, with the same join flow and a person's Allow,
  and "allowed" kept by proven identity. Its test runs host and joiners as
  separate processes. It compiles for Android inside Interaction Combinators'
  APK build. No app uses it yet, and moving IC is Void Maiz's Q37.
- **What it means here.** Hormiga's member sharing would re-implement on
  `RnsSession` (or Palabra's `Node` directly, since Hormiga's sync is its own),
  not on `LanSession`. Two limits bind that design.
  One Reticulum node per process (Hormiga is one process, so that fits). A peer
  must send Resources uncompressed (every peer is ours, so that fits).
- The Void Core split stays parked (the drafted message is unchanged).

No Hormiga code changed.

# 0.1.7: the first Android build, and a release on three platforms (2026-09-24)

The author: *"lets now work on publishing this new hormiga with the windows,
linux, and android release."* Asked how, the author chose: **all three, with the
APK labelled experimental**; **a new signing key for Hormiga**, kept beside the
build script and gitignored; and (for Interaction Combinators) Reticulum only.

**Hormiga had never been built for a phone.** Since this morning it has:

- **libsodium for Android.** Built from the 1.0.20-stable tarball, after checking
  its minisign signature against libsodium's published key. The build uses
  libsodium's own `build.zig` defines, without autotools, less
  `HAVE_PTHREAD_PRIO_INHERIT`, which API 26 lacks. Stripped, it is 678 KB. The
  recipe is committed in `vendor/libsodium/android/`, and the hashes are in its
  README. Q67 has the entry.
- **One source list.** The desktop and the CLI each carried a copy of the app's
  source list, and a copied list is how 0.1.3 broke. It is now
  `HORMIGA_APP_SOURCES`, and each target adds only its entry point.
- **The Android library.** `android/hormiga_android.cmake`, included when the root
  is configured with the NDK. **All of Hormiga compiled for arm64 with one
  change:** `publish/panel.cpp` passed a built string as a format, which the NDK
  refuses (`-Werror=format-security`). It is now `"%s"`.
- **The shell.** `android/src/main_android.cpp` (IC's shape) runs the phone
  front-end. The fonts ship as APK assets and load from memory at the screen's
  density. Without the Font Awesome merge, the navigation bar's icons would
  draw blank.
- **Density.** `apply_theme` rebuilds the style from scratch, so a scale applied
  once at startup would be undone by the next theme change. The screen's
  density is now a member (`app.hpp` 1245 → 1246, recorded in `find_long.py`),
  and `apply_theme` calls `maiz::apply_touch_metrics(density)` on a phone. The
  phone front-end's few fixed sizes scale with it.
- **The APK.** `android/build_apk.ps1`: NDK CMake, strip (the NDK compiles
  `-g` even in Release: 136 MB unstripped), aapt2 with the fonts as assets, Void
  Maiz's `MaizActivity` dex, zipalign, apksigner. It is 4.4 MB.
- **The release key** was minted by the script's first run. Its certificate
  SHA-256 is `37d0ee2427d8e1714fc73c8494f90d3feaf7cbaed974a20dae63e205d35521f4`,
  and `android/README.md` says what to back up and why. The first attempt died
  halfway through minting: Windows PowerShell treats keytool's progress on
  stderr as an error when output is redirected. No key had been written, so
  its orphan password file was removed, and the script now judges native tools
  by exit code.

**What the APK is and is not.** It is the phone front-end: Data, Calendar,
Together, Me. It joins a desktop's shared database through Hormiga's current
sealed LAN, which is why it needs libsodium. **Nobody has run it on a phone:**
no device was attached, so it is published as experimental. It is attached to
the GitHub release but not offered by the in-app updater, which uses `curl`,
and a phone has none. `void.json`'s `platforms` does not list it: that field
records what a person has run.

**Measured:** 51/52 (`reduce_conformance` is upstream's known red), layering
ok, every file within budget, 720 OKF links resolve. The desktop and CLI build
unchanged.

## 0.1.7 shipped (2026-09-24)

All three runner legs built on the first run: linux-x64, macos-arm64 and
macos-x64, the Reticulum stack included (Void Maiz now turns it on by default).
Installer 14,147,444 bytes; APK 4.39 MB, signed with the Hormiga key
(certificate `37d0ee24…`). The feed was written after the Linux archive was on
disk and checked by hand: every artifact hashes to what the feed says, and the
Linux digest `c5b01b63…` equals the runner's own. The live feed says
`latest 0.1.7`, and `voidhormiga-cli update --check` reads it. The APK is on the
release page (and as the stable `VoidHormiga-android-arm64.apk`), not in the
feed: Hormiga's updater uses `curl`, which a phone does not have.

**CI is red, and not because of this release:** `hormiga_golden_render` fails
on the Linux and macOS runners (it did on 2026-09-20 too), and the Windows CI
leg builds with MSVC, which cannot link the MinGW-built libsodium. That was
also the case before. On the way, Void Maiz's MSVC CI found that the vendored Crypto in
Palabra's Reticulum companion is GCC/Clang only. Palabra now switches the
companion off under MSVC.

**Still owed:** a person running the APK on a phone, and an Android button on
the download page (the stable APK URL is ready for it).

# 0.1.8 prepared: the phone works, Settings / Preferences / Profile, the Antfarm syncs (2026-09-25)

The author ran 0.1.7 on their phone and wrote nine points: *"the mobile app is
very bad."* They also said more about the desktop and the Antfarm. What was
done, by the author's numbering:

**1-4, 9: the phone.** Every point had a cause, recorded in
[mobile](/concepts/sections/mobile.md) §"The first phone":
- the fonts were stored under a Windows path Android could not find, which is
  why everything was tiny and icon-less;
- nothing reserved the status bar and the gesture strip, so Void Maiz gained a
  safe area and both shells use it;
- Void Maiz's speed dial drew its entries as slivers;
- the Data screen is cards now.

**A phone harness came first**: the desktop takes a phone's screen, density,
safe area and a script of taps, and writes screenshots. It found its own first
bug (the desktop's real cursor dragging the "finger" away mid-tap) before
finding the app's.

**5: files and the database.** One owner for this device's folders,
`platform/device_paths.hpp`: the profile and joined databases had been guessed
from `HOME` and `APPDATA`. A real join ran through the harness end to end (the
CLI hosting, the phone joining by taps, "received 4 files from host"). The
Antfarm's local nodes were already portable (relative paths); what was not
portable was the application around them.

**6: File.** Recent databases; a "Networking" group; New and Open leave a shared
database (`LanRuntime::leave_database`); no "Encrypt credentials", because
credentials now always are: the vault is sealed with a key derived from the
profile's secret key ([security](/concepts/platform/security.md) §2, with the
changed threat model stated).

**7: Settings, Preferences, Profile.** The old Settings window split: Settings
is the application's, on this device (appearance, effects, console,
networking, updates, and "Starting Hormiga": the default database, empty unless
chosen). Preferences is a database's (local: where its files are; global:
what everyone in it shares). Q89 asks whether appearance's STORAGE should move
to the device too. The Profile window is on the File menu, with log out typed
to confirm and the warning the author wrote. Profile sync is shown as not built.
**Starting**: the first start keeps the database a person already uses as the
default, and nothing replaces a working copy at start without packing it into
backups first. `cur_miga` is now restored at start, which nothing did: a saved
database had said "unsaved working copy" after every restart.

**8: the Antfarm.** Q78 answered and built: the whole Antfarm syncs, except
nodes that name a credential file. New "This device" and "Device paths" nodes
show each device its own answer. Arrange lays the graph out left to right, and
the default colony is seeded that way; the old one put every consumer to the
core's left, so every wire looped. See
[across devices](/concepts/platform/antfarm/collaboration.md). Not measured
across two machines.

**Files moved to stay within budget, not budgets raised:** the database's life
to `app/database.cpp`, and the Antfarm tab to `ui/antfarm.cpp`. `app.hpp` grew
by two lines (1246 to 1248: Preferences, and `open_default_database`).

**Measured:** 51/52 (`reduce_conformance`, upstream's known red); layering ok;
every file within budget; OKF links resolve. The 0.1.8 APK is built and signed
with the Hormiga key, and its entries are checked by name. Interaction
Combinators' APK builds with the safe area. **Not published, not committed**:
that is the author's call.

**Later the same day: test nodes.** The author: *"simple 'math' nodes and
'string' nodes ... useful for testing"*, and a polygon node *"mostly to test the
limits of the shape of a node, and how its ports connect ... kinda just act as
a router node"*. Added to the Antfarm's palette under "Test":
- Number, Add and Multiply on a new `number` payload;
- Text, Join and Upper case on a new `text` payload;
- `poly_router`, a polygon body with untyped ports (the canvas fits them to
  anything), 6 sides by default and a per-rune `sides` field (3 to 24; Void
  Maiz reads `content.sides` now).

None computes anything, because wiring is not read yet. They exist to stress
the synced graph between devices. Placed and wired from the CLI and seen
arranged on the canvas: the triangle and the octagon draw, and their ports
take wires.

## 0.1.8 shipped (2026-09-25)

All three runner legs built on the first run. Installer 14,241,207 bytes; APK
4.42 MB, signed with the Hormiga key (certificate `37d0ee24…`), its entries
checked by name. The feed was written after the Linux archive was on disk:
every artifact hashes to what the feed says, and the Linux digest `\078e9ae…`
equals the runner's own. The live feed says `latest 0.1.8`, and
`voidhormiga-cli update --check` reads it. **Still owed:** the author's phone
running 0.1.8.

# The phone, second pass: scrolling, pictures that travel, eight screens, Migos and Migas (2026-09-25, later)

The author, after 0.1.8: *"the mobile app is ALMOST really good!"*, and six
points. By their numbering:

**1. Scrolling did nothing.** ImGui scrolls with a wheel, and a finger has none.
Void Maiz now has `touch_scroll` (drag, then glide; the press under the finger is
cancelled, so a scroll never taps the card it started on), and both shells call
it. The harness found a second, older bug on the way: **swipe-to-delete had
never worked in a list**. Every row eased the one shared offset toward its own
rest, so the rows below the dragged one reset it each frame. Fixed in Void Maiz
(one row owns the offset). Both measured in the harness.

**2. Pictures could not be shared or uploaded.** Four causes, all fixed:
- a phone had no way in: the photo field offered only pictures already in the
  database. Void Maiz's new documents holiday (`voidmaiz/documents.hpp`, Java in
  `MaizActivity`) opens the system's photo picker; the file is copied into the
  app and ingested like a desktop pick. **No "allow access to photos" prompt**,
  on purpose: Android 13+'s picker needs no permission (the pick is the
  consent), and asking for all photos is what the platform now tells apps not
  to do. That differs from what the author expected, so it is Q90.
- **a contact's picture never synced, from any device.** Member sync fetches
  files only for fields listed as naming files, and the list had `path` and
  `photo`; a contact's picture is `avatar`. Now every field the glyphs give the
  image editor is listed.
- **a link deadlocked on large frames.** One thread per link sent everything
  queued, then read. Two members each sending a big frame (a document, a
  picture) both blocked in send with nobody reading, both timed out ("the
  connection dropped mid-send"), and Palabra resent on the rebuilt link. The
  link is full duplex now: a reader thread always drains the socket. A timeout
  in the middle of a message now ends the link instead of desynchronising it.
- a sync frame over 4 MiB broke the link (a phone photo often is). The ceiling
  is Palabra's own, 64 MiB.

**Measured end to end**: a CLI host shared; the phone harness joined by taps,
set a 5.8 MB photo on a contact through a played picker, and the host received
it (5,817,146 bytes, the same SHA-256), while the phone's Migos screen showed
the bar filling ("360 KB of 5.5 MB", then done). To run two devices on one
machine, `HORMIGA_SYNC_PORT` moves one member-sync listener. Before it existed,
the second device dialled its own listener.

**Transfers, ping, signal.** Every sync frame of 128 KB or more, and every
join's files, is a transfer with a bar (`LanRuntime::transfers`). Sending shows
a fraction. Receiving shows bytes so far, because the sealed stream does not
say a message's length until it ends. Signal is the share of a member's beacons
that arrived over ~30 s; ping is half the last sealed handshake. Both are said
on the screen for what they are.

**3. Notes on the phone.** The desktop's own `note` rune, shared or private by
the Antfarm's private tag as on the desktop. The first line is its title. A note
being typed is committed when its editor stops being drawn: Back acts before
the screen draws, so the text box never sees itself lose focus.

**4. A navigation bar the person arranges.** Eight screens (Data, Calendar,
Notes, Migos, Migas, Profile, Settings, Antfarm). Any four go on the bar, set in
the phone's Settings and kept in this device's settings, around **one locked
centre button**, the Hormiga button. It is an ant drawn from shapes, since no
icon font has one, and the author can replace it. It opens a gallery of every
screen.

**5. Network, and databases.** The network screen is **Migos** (the author's
lean: "migos" is also "friends"). The database manager is **Migas**, a miga
being a crumb, which is what an ant carries home. Migas creates, opens, imports,
exports ("Save a copy to...", through the system's save dialog), marks the
default and removes databases. Switching saves the open database first; one
never saved gets a dated name instead of vanishing. `open_database` alone had
never saved what it replaced. **`.miga` onto a phone**: Import, and "Open with
Void Hormiga" from a chat or a file manager (a VIEW intent). The desktop has the
same list as File > Databases. **The phone can host**: Migos has "Share from
this phone". The share code had no desktop in it, only a temp folder: Android
has no /tmp, so the shell points TMPDIR inside the app.

**6. A default database of the phone's contacts.** Recorded as a plan in
[mobile](/concepts/sections/mobile.md), not built.

**Also fixed on the way:**
- Android destroys the GL context in the background, and the picker sends the
  app there: every cached picture was a dead texture on return. The cache is
  dropped with the context.
- A phone whose database lacked the data mantle retried `use` every frame and
  queued a toast each time.
- The sync panel said the Antfarm stays on this computer; it has synced since
  0.1.8.
- Void Maiz's canvas: on glass a drag on empty canvas pans, since a phone has no
  middle button, Alt or wheel. The phone's Antfarm shows it with zoom buttons.
- A link that ends now says why, in the log.

**Budget:** `app.hpp` 1248 → 1257. The document seams need a start hook, a save
hook and one door for answers; also the photo entry point, the database
manager's flag and draw call, and `gl_context_lost`. The phone's own state went
into `PhoneUi` (`phone/phone_ui.hpp`), and the phone is now six files instead of
two.

**Measured:** Hormiga 51/52 and Void Maiz's suite, each with only
`reduce_conformance` red (upstream's known red); layering ok; every file within
budget. The Hormiga APK builds, with the new Java; so does Interaction
Combinators'. **Not on a device yet, not committed, not published.**

## 0.1.9 shipped (2026-09-26)

The author asked for a release: 0.1.8 on the release page still could not
scroll on a phone. Everything in the entry above is in it. All three runner
legs built on the first run. Installer 14,385,747 bytes; APK 4.49 MB, signed
with the Hormiga key (certificate `37d0ee24…`), so it installs over 0.1.8. The
feed was written after the Linux archive was on disk; every artifact hashes to
what the feed says, and the Linux digest `e51d2486…` equals the runner's own.
The live feed says `latest 0.1.9`, and `voidhormiga-cli update --check` reads
it. **Still owed:** the author's phone running 0.1.9.

# The phone, third pass: a tap is not a scroll, pinch, safe switching; right-click in Data (2026-09-27)

The author, on 0.1.9 on their phone: scrolling works *"but it feels weird ...
i still highlight things i hover over when scrolling ... i don't think there's
a difference between the 'tap' and 'scroll'"*; the Antfarm graph had no zoom a
finger could use; switching databases *"causes errors, and the app stops
responding correctly and has to be closed"*; and on the desktop, right-click to
delete in Data.

**A tap is not a scroll.** 0.1.9's `touch_scroll` read a finger ImGui had
already been told about, so whatever was under a scrolling finger was pressed,
and lit, and stayed hovered after it lifted. Void Maiz's new **touch gate** sits
between Android's touch events and ImGui and tells ImGui only what a finger
turned out to be:
- a tap, if it lifted without moving;
- a press, after 0.11 s still;
- a scroll, which ImGui never hears of, so nothing lights up;
- a pinch, for two fingers.

The scroll follows the finger exactly. A fling's speed comes from Android's own
timestamped samples (including the historical ones a move event batches) over
the last 100 ms, and it slows the way iOS lists do. After a lift the pointer is
withdrawn, so nothing stays hovered. Touching a list that is still flying stops
it without tapping.

**Each place keeps its own scroll.** All phone screens are one window, so a card
opened from halfway down a list opened halfway down its own detail. Now a place
starts at the top, and Back returns to where the list was.

**Pinch** zooms the Antfarm's graph about the point between the fingers, and
moving both pans; the zoom buttons stay.

**Switching databases** ran in the middle of drawing a screen. The database was
replaced under the rest of that frame, which then applied the old screen's
commands, and a note still being typed, to the new one. Each switch also packed
the whole open database, every picture in it, on the phone's only thread. Now a
switch:
- is deferred to the start of the next frame, behind "Opening...";
- saves the open database only if its state changed since it was last packed
  or opened;
- makes the phone forget everything that belonged to the old database (screen
  stacks, scroll positions, a half-typed note, filters, the photo target).

The author's hang was not reproduced in the harness, so what it was is still
open; these were the ways the code could produce it.

**Toasts on a phone**: the newest two, wrapped to the screen (they had stacked
off its edge and over the buttons).

**Desktop: right-click in Data.** A card or a row has Open, Copy name and
Delete. With several selected, Delete removes the selection. Undo brings them
back.

**The harness** drives its finger through the same gate, and has `hold`,
`pinch` and `rclick`.

**Measured:** Hormiga 51/52 and Void Maiz 24/25 (`reduce_conformance`,
upstream's known red); layering ok; every file within budget.

## 0.1.10 shipped (2026-09-27)

All three runner legs built. Installer 14,404,207 bytes; APK 4.5 MB, signed with
the Hormiga key (certificate `37d0ee24…`). Every artifact hashes to what the
feed says; the Linux digest `5160ad89…` equals the runner's own. The live feed
says `latest 0.1.10`, and an install on 0.1.9 or 0.1.8 is offered it: the first
two-digit patch number, and the updater compares versions as numbers, not text.
**Still owed:** the author's phone running 0.1.10, and the database-switch hang
seen on 0.1.9, which the harness never reproduced.

# Antfarm v2 designed (2026-09-28)

No code. The author opened the Antfarm redesign with an outside proposal (a
"Blender Geometry Nodes" socket taxonomy: Mantle, Path, Document, API Key,
Domain, Device Context) and asked for robust criticism first. The critique
found it restated the workbook's leans as resolved, mixed three kinds of thing
on one wire (payloads, dependencies, placement), made location the thing that
flows (undoing content addressing), used "document" for the compiled output,
and proposed a silent fallback. The author answered in depth, and delegated
what was still open to the leans. The result is
[Antfarm v2](/concepts/platform/antfarm/v2/index.md), ten pages. The decisions
that came from the author:

- **A new version, internally too**, not compatible with v1, with
  documentation for agents on migrating. Reached by `farm migrate`: a backup,
  then one logged batch. v1 glyphs stay registered so old logs replay. A v2
  member refuses to sync a migrated database with a v1 member.
- **Everything controlled is on a mantle.** The `.miga` is a set of chambers:
  Data, **Assets** (new: one `asset` rune per file, the bytes' identity),
  **Network** (profiles and devices) and **Documents**. The Antfarm configures
  how they speak to each other and to the world.
- **Mantles are filtered like geometry** (the author's "index feature"):
  Separate chambers, Filter with a diamond Query input, Join, Count, Measure.
  Mantles have sizes, and growth is read from the log.
- **Path became river**, the author's word: a named place data goes into and
  comes out of, mapped closely onto an S3 bucket, local first, over
  reservoirs (folder, peer, bucket, image host, website-as-host) whose
  abilities are declared. Management nodes emerged: Gauge, Check, Store,
  Distributary, Dam. Reticulum peer reservoirs are researched, not designed.
- **Keys are shared between members** (reversing 2026-09-16 and 2026-09-25 on
  credentials): the rune syncs, the value travels only over a sealed session
  into each vault, is never shown raw, and is attributed to the profile and
  device that added it. Keys declare the documents they serve. Monitor nodes
  for usage (from our own log first), vendor usage, budget and expiry.
- **Profiles and devices are one thing** (lean): a `profile` rune per device
  with a device facet. Links between profiles take both sides; a shared
  username only suggests one.
- **Calendars and maps are documents**, several per database, still in their
  own tabs. Every document has `preview` and `publish`; a domain is where they
  go; local domains need no key; no domain means nowhere to go, said plainly.
  **The Antfarm grants, the document chooses, the seam removes**, so the two
  places to filter cannot conflict.
- **Many strands per wire** as the author asked, drawn as a real quantity on a
  log scale, never an invented one. The one-wire rule for keys moved to the
  input: a node uses one key, and a key serves many nodes.
- **No widget without a verb**: every live face has a `farm` twin.

The leans the author delegated, to confirm: named ports; socket shapes rather
than three wire grammars; placement as a ring, not a wire; **tunnel** for
mappings between chambers, so that "holiday" still means an effect (Q95); the
canvas as an ant farm's cross-section with gates on the surface line (Q96);
wires never write by themselves; v2 built in `src/antfarm/` as a separable
layer (Q92). New questions Q92–Q97. The workbook's twelve questions are folded
into v2 and Q82 now waits on the author's feedback. Deferred by the author: the
network itself and the router as a device (Q97), and live data on hosted
websites.

# Antfarm v2, the prototype (2026-09-28, later)

The author: *"lets begin building. I'll be able to give better feedback after
messing around with a prototype. Be sure to also build the mobile version as
well"*, with desktop first and the phone sharing it. Built beside v1, which is
untouched and still runs every publish; the Antfarm tab now opens on v2 with
*Antfarm v1* one button away. What exists, where, and what is still design is
in [v2's index](/concepts/platform/antfarm/v2/index.md) §"What is built".

- **`src/antfarm/`, the separable core (Q92's lean, enforced).** Types, 38 node
  kinds (7 *planned*), the named-port graph, the door (`check_plug`), the
  audit, a live evaluator and readiness faces, and the `farm` verbs. It knows
  Void Maiz and nothing of Hormiga's; `check_layering.py` has a rule for it,
  and `tests/farm_smoke.cpp` tests it with a hand-made host.
- **No Void Maiz change was needed for V0.** Named wires are resolved in the
  projected scene by the host; the canvas's existing `WireWriter` hook writes
  them by name and runs the type check and the one-wire rule on a drag; socket
  shapes and colours are its existing `port_types`. Strands, gates and
  placement rings do need Void Maiz and are not built.
- **`voidhormiga-cli farm …` is a subcommand of the process**, like `update`,
  because Void Maiz's headless session has no host-verb hook. It opens its own
  session on the same document, with the same lock and journal.
- **A key's value is sealed into this device's vault** (`farm key set` from
  standard input in the CLI; a password box in the desktop Inspector). The
  phone never takes one. Sharing between members is V3.
- **The phone shows why readiness is per device.** On a phone the website and
  the map say *nowhere to go from this device*, because a phone cannot serve
  the local preview; on the desktop the same nodes are ready. The harness's
  second profile also cannot open a vault sealed to the desktop profile, and
  its key nodes say *the vault is locked*: the problem V3 exists to solve, seen
  in the prototype.
- **Found while building:** `list_documents()` treats every mantle except the
  data and `antfarm` mantles as a Builder document, so the `farm` mantle would
  have appeared in the Builder's document list. It is excluded.
- **Measured:** `hormiga_farm_smoke` ok; 52 of 53 tests, the red one
  `reduce_conformance`, Void Maiz's known red; layering ok; `app.hpp`'s budget
  raised by ten lines for the v2 declarations (its state is one member), and
  the farm CLI split out of `headless.cpp` to keep that file in budget.

# Antfarm v2, the second pass: real chambers, real effects, the Cat Colony (2026-09-28, later still)

The author tried the prototype and refused its central shortcut: *"i don't see
how we can even have a prototype yet when the assets, network, and documents
dont even exist as mantles yet ... Do not underestimate the amount of
structural change that might need to be done due to this antfarm overhaul."*
And four GUI problems, one of them an old Void Maiz bug. What changed:

- **The chambers are real mantles** (`domain/chambers.hpp`): `assets` (one
  rune per file, named from its content address), `network` (one profile per
  device, written by that device about itself), `documents` (one entry per
  Builder document, calendar view and map view). Every database gets them at
  boot. A reconcile keeps them in step and writes nothing when nothing changed.
  **Two decisions the design pages had not made:**
  - references in Data stay paths, because every path already carries its
    file's sha256 and every file goes through `resolve_file`;
  - the Documents chamber owns a document's identity and deployment, while its
    content stays where its tab edits it, so no tab broke.
  A removed document is marked `gone`, never deleted.
- **v2 nodes do things**, each as `effect farm-…` under the same gate as
  `deploy-site`:
  - import a CSV as one batch;
  - store files into folder reservoirs, or online through v1's `host_online`;
  - check a folder, domain, bucket or key;
  - preview or publish every document mounted on a domain as one site: a
    calendar as a real `.ics`, a map as a GeoJSON layer.
  **There is no second deploy path**: publishing hands v1's `deploy_site` a
  v1-shaped host built from the v2 web domain and its key.
- **The Cat Colony showcase** (`farm showcase`, and every fresh database). It
  includes:
  - a website document and a birthdays calendar view, made for it;
  - a CSV of six newly arrived cats to import;
  - filters and a join;
  - a photo river over a folder, a USB-stick folder and a CDN bucket held behind
    a dam;
  - keys that honestly need values, one expiring in twelve days;
  - a GitHub Pages domain with three documents mounted;
  - planned nodes where the future goes.
  Everything that can run locally does.
- **The four GUI problems, fixed, the last three in Void Maiz** (the author's
  permission; logged in its OKF):
  - the add box has categories and one more click, as a list for Shift+A and as
    submenus on right-click;
  - a wire dropped on empty canvas offers only kinds with a port that fits, and
    wires the new node by that port;
  - `"max":"many"` inputs take several wires, drawn as a pill with a count;
  - a released move keeps its position one more frame, so the node no longer
    flashes back.
  Strands are drawn too.
- **A mistake made and caught**: the CLI's farm effects first ran in a
  throwaway app pointed at the process's folder, not the database's. One store
  run wrote the demo photos into the repository root. Nothing was committed, and
  both folders (only this run's files, checked before deleting) were removed. The
  CLI now updates its database folder before any effect runs.
- **Measured:** 53 of 54 tests, the red one `reduce_conformance`, Void Maiz's
  known red; `hormiga_chambers_smoke` and `hormiga_farm_smoke` new; layering,
  host seams and file budgets ok; screenshots of the desktop and the phone on the
  showcase. The move flicker is a one-frame effect a screenshot cannot catch; the
  fix is argued from the frame order.

# Two sibling applications founded: Void Verguenza and Void Chisme (2026-10-01)

No code. The author founded two applications separate from Hormiga and gave them
to this session *"because there's a lot we can take from hormiga, or plan with
hormiga in mind"*. OKF only for now; desktop first.

- **Void Verguenza** (`../VoidVerguenza`): secrets several people share. Each
  value is sealed separately to every device allowed to open it; devices enrol in
  person with a code compared on two screens; actions can need several devices to
  approve (labelled as enforced by the app or by encryption); every use is signed
  and logged; sync is Void Palabra over Reticulum. **Hormiga is its first client**:
  the Antfarm's Key node will name a Verguenza secret and ask for the value at the
  moment of use, carrying the effect's consequence sentence to whoever approves.
  So Antfarm v2's key sharing (V3) waits for Verguenza, and **Q88's condition is
  met** (a second application wanting the vault format).
- **Void Chisme** (`../VoidChisme`): seeing and managing a network one owns, as a
  graph, for the store the author is about to run. It starts with a networking
  primer, because the author is learning. It would measure a Hormiga database's
  members through an **observer** role (Q99).
- **A privacy finding, from reading Void Maiz while designing Chisme**: Void
  Maiz's Reticulum announces carry the person's name, colour and the database's
  name in the clear (`VoidMaiz/src/net/rnslink.cpp`). Hormiga's LAN path seals
  presence for this reason, so the Reticulum move should not undo that (Q98).
- Hormiga's view of each seam: [Void Verguenza](/concepts/projects/void-verguenza.md),
  [Void Chisme](/concepts/projects/void-chisme.md). The Key node page (`keys.md`)
  points at Verguenza.

# Antfarm v2: the grant enforced, and the migration (2026-10-01, later)

The author: *"continue with development"* (Verguenza and Chisme stay OKF-only).

- **A promise the code did not keep, found by checking it.** documents.md said
  the Antfarm's grant bounds what a document may publish, *"where the Builder
  cannot undo it"*. A v2 preview or publish called the ordinary renderers, which
  project the whole data mantle, so a rune the Antfarm filtered out still reached
  the page if a block asked for it. Now the renderers narrow their projection to
  the document's grant (`farmhost::apply_grant`) during a v2 build, and an
  unwired document is refused. Measured both ways on the showcase (Garfield,
  tagged `staff-only`, in the Builder's build and not in the v2 preview). The
  test needed three attempts: `private` is already dropped by the renderer, and a
  directory block publishes only `clearance:public` contacts, so the first two
  controls proved nothing. The Builder now shows the grant under its document
  picker.
- **`farm migrate`** (V7): rehearse, then apply, building the v2 graph from v1's
  in one batch, with key files sealed into the vault. The v1 mantle stays in
  force, because LAN sharing and the Publish tab still read it, and once a
  database records `migrated_from`, v2 members stop sharing the v1 mantle. A hard
  refusal of v1 peers needs a version in Void Maiz's handshake.
- **Measured:** 53 of 54 tests (`reduce_conformance`, the known red), layering,
  host seams and budgets ok.

# The map on the phone, notes on the map, and the pin redrawn (2026-10-04)

The author: *"lets begin work on the map, specifically on mobile ... right now
the clients need a map on mobile!"*, with GPS, notes linked to places, real
location markers drawn by our own method, research on mobile map and GIS UX,
and minimal changes to the desktop. This reverses the 2026-09-23 "No Map". The
design, the research table, the gesture table and **every desktop map feature
with what it became** are in [the map on a phone](/concepts/sections/gis/phone.md).

- **The phone's Map screen** (`src/phone/phone_map.cpp`, the canvas;
  `phone_map_sheet.cpp`, the sheet and the map's own screens; `phone_map.hpp`,
  their shared state. Split the same day when it outgrew one file's budget,
  and the harness scripts re-run after the split gave identical results): one finger always pans
  (and coasts); pinch, double tap, two-finger tap and tap-then-drag zoom, on a
  continuous zoom (`src/gis/view.hpp`). A tap selects into a bottom sheet (open,
  move, a note here, centre; colour, icon and form, one tap each; notes within
  40 m; the reference point it is grouped at; take off the map or delete, both
  with UNDO). A tap on two markers too close to tell apart asks which. Markers
  that would overlap cluster into a counted disc. A long press on empty map
  offers six kinds to add there; a long press on a marker picks it up, riding
  above the finger. The + button places precisely, with a pin fixed in the
  middle and the map moved under it. Search, views and base map are screens of
  their own. Back closes the sheet before it leaves. Its camera has its own key
  (`view.phone.map.camera`), so a phone does not move a desktop's map. Every
  change is the desktop's command: `place`/`move` actions, `tag`, `set`, `rm`.
- **The phone's location**: Void Maiz's new location holiday, asked for only
  from the locate button, drawn with its accuracy, followed while the map is on
  screen and stopped on any other. A refusal says so in a snackbar. The Add sheet
  offers *Where I am instead*, the placement bar *Here*.
- **Tiles on a phone**: a phone has no `curl`, so the tile fetcher takes an HTTP
  function (`on_http_get`, `app.hpp` 1267 -> 1269); Android's shell gives it
  `android_http` with a User-Agent naming the app, for OSM's tile policy. The
  manifest asks for ACCESS_FINE/COARSE_LOCATION, both requested at runtime only.
- **Notes on the map**, both front-ends: the `note` glyph has the location facet;
  *Add here → Note*, *Note* in a marker's sheet (a note about this place), *Pin
  to a place* / *Show on the map* in the note editor, *Put on the map* / *Show on
  the map* in the phone's Data detail, *New note here* on the desktop. A note on
  the map is an amber balloon with its first line. **The PNG export now skips
  notes**, as the website's widget did, so a note's position never leaves in a
  picture.
- **The pin, redrawn** (`src/gis/marker.hpp`): every marker is one outline,
  filled by the canvas, the PNG (supersampled) and the website (a JS port). The
  pin is built from its tangent construction with curved sides; a fifth form,
  the balloon. Labels and the desktop's hit test aim at a pin's head. `gis_smoke`
  checks the geometry and the continuous zoom.
- **One look resolver**, `marker_look`, for both front-ends (glyph, rule, tags,
  Allomone), replacing the desktop canvas's own copy.
- **Void Maiz** (the author's standing permission to edit it): the touch gate's
  long press, double tap, two-finger tap, quick zoom and canvas fling, the
  location holiday, and a User-Agent on `android_http`. See its log.
- **Default bar** for a new install: Data, Map | Calendar, Migos (Map takes
  Notes' place; Notes is in the gallery). A bar someone arranged is untouched.
- **Found while running it, and fixed**: Back on the map went to Data instead of
  closing the sheet; changing the sheet from inside its own content left its
  child window open (an ImGui error); a region's sheet closed the frame it was
  made, before its rune existed; a place chosen low on the map was hidden by the
  sheet asking about it (the map now slides it into view); the search field did
  not take the keyboard; a refused location left the button following.
- **Measured** in the phone harness at 412x785@2 against a fictional fixture:
  the map, selection, the sheet at full height, a cluster opened, long press to
  add (with the slide into view), a person added, the locate button with a
  stand-in fix and refused, precise placement for an unplaced contact found by
  search, a long-press move (logged with UNDO), double tap, two-finger tap, quick
  zoom, pinch, a region drawn, a note written from the map, Data's *Show on the
  map*. On the desktop: the new pins and the note balloon on the canvas, and a
  PNG export at two zooms with no note in it. The Android library builds and
  links (`libvoidhormiga.so`); the Java compiles to dex. Getting there found
  that **Void Palabra no longer built for Android**: its newest commit's
  `entropy.cpp` calls `getrandom`, which bionic declares only from API 28, and
  the APK targets 26. Fixed there (bionic's `arc4random_buf` on Android, the
  author's standing permission), as its own change. Tests: 54 of 55
  (`reduce_conformance`, the known red); the golden render moved in exactly one
  file, the website's `app.js` (the pin's JS port), and was re-captured. **Nothing has run on a phone**, and no APK was cut (the
  version is the author's to raise). Nothing is committed in any of the three
  repositories; that is the author's call too. The harness's new script lines: `dtap`,
  `tap2`, `qzoom`, `holddrag`, `location`.
- **Open**: Q100 (store a GPS place's accuracy), Q101 (notes on public maps:
  never), Q102 (polygons).

# The GIS folder, worlds, and 0.1.11 prepared (2026-10-05)

The author: *"the map should have its own folder in the OKF ... under a GIS
general okf stuff ... we won't [separate it] yet, but we should begin
modularizing in the okf"*, a place for research and things to keep in mind, and
*"which concepts could only exist in a normal earth map"* (GPS cannot work on a
D&D map). Then publish 0.1.11 for desktop and phone.

- **`okf/concepts/sections/gis/`**, organized around application-boundaries'
  four layers: [index](/concepts/sections/gis/index.md) (the boundary and reading
  order), [territory](/concepts/sections/gis/territory.md) and
  [phone](/concepts/sections/gis/phone.md) (moved; every inbound link rewritten),
  **[worlds](/concepts/sections/gis/worlds.md)** (new), **[research](/concepts/sections/gis/research.md)**
  (new: the phone's research moved there, plus what to keep in mind before a map
  feature and what to read next), **[roadmap](/concepts/sections/gis/roadmap.md)**
  (new: every map item, built or wanted, tagged by the world it needs).
- **Worlds**: three kinds (Earth; *anchored*, an image pinned to Earth by
  control points, so a floor plan or a fair's site map can have GPS; *authored*,
  a fantasy world with its own units). Every spatial idea classified as
  universal, anchored or Earth-only. **The rule: a feature asks the world
  whether it can exist there, and is absent, not broken, where it cannot.**
  Made true in code for the phone: the locate button, the blue dot, *Here* and
  *Where I am instead* exist only when the source's metric is haversine
  (`phone_map.cpp`). What the code still assumes about Earth is written down on
  the page, not hidden.
- **0.1.11**: version raised in CMakeLists.txt and void.json, with release notes
  and three behaviour changes (Map replaces Notes on a new phone's bar; the PNG
  export leaves notes out; the pin looks different). Void Maiz (`778511a`) and
  Void Palabra (`b0128bf`) committed and pushed first, because the release
  runners clone them. 54 of 55 tests (`reduce_conformance`, the known red).
- **A credential note**: the token pasted into the session was rejected by
  GitHub (401); this machine's existing GitHub sign-in did the work. No token was
  written to any file.

## 0.1.11 shipped (2026-10-05)

All three runner legs built (linux-x64, macos-arm64, macos-x64), from Void Maiz
`778511a` and Void Palabra `b0128bf`. Installer 15,165,602 bytes; the staged NSIS
script is identical to 0.1.10's with versions and dates masked. APK 5.1 MB,
version code 111, signed with the Hormiga key (certificate `37d0ee24…`), and its
manifest carries ACCESS_FINE_LOCATION and ACCESS_COARSE_LOCATION. The Linux
archive was downloaded into the release folder before `mago feed --artifacts`
ran; checked by hand, both feed artifacts hash to what the feed says and match
its `bytes`, and the Linux digest `364c45f7…` equals the runner's own. The live
feed says `latest 0.1.11`, and the stable `VoidHormiga-android-arm64.apk` URL
serves the new APK. Release page: https://github.com/migriv24/VoidHormiga/releases/tag/v0.1.11
**Still owed:** the author's phone running 0.1.11 (the map, the location
prompt, tiles over Android's HTTP), and the macOS archives remain unrun.

# The map as a drawing application, one search, names, Save (2026-10-05, later)

The author sent ten points after 0.1.11. What each became:

1. **Zoom buttons on the desktop map**: + / - at the canvas's bottom right.
2. **A name set on the phone never showed on the map**: the desktop labelled
   markers with the rune's handle (`event-0140-1`), so the title typed on the
   phone, which did sync, was never drawn. `rune_title` now names a rune
   everywhere a map shows it (canvas, Overview, PNG). Taps on the bar or the
   back arrow do end a phone field's edit before the screen changes, so the
   name was not lost on the way; that was checked, not assumed.
3. **Notes have names**: a `title` field on `note`, in the inspector, the
   desktop Notes tab and the phone's note editor; blank, the first line stands
   in. Lists, search and the map use it.
4. **Giving tags looks like adding tags**: a region gives a *list*, edited as
   indigo chips with the tag editor's picker and a "give them now to N inside"
   button, one registry editor (`bestow`) for the desktop inspector and the
   phone's sheet. Registered at start-up rather than when the Builder opens.
5. **One search everywhere** (`search_match`): words match titles, handles and
   tags; `@tag`, `#tag` and `ns:value` match tags; `-` excludes. In every
   search bar on both front-ends. See [data model](/concepts/foundation/data-model.md).
6–7. **Views are layers, and the map is windows**: the top bar is gone (find and
   filter only); Inspector, Overview, Layers and Actions dock beside the canvas
   as tabs that can be torn off; tools and zoom on the canvas. A layer has a
   name, an order, an eye, its look under others, shared or own positions, its
   rules and labels, and a `filter` (a tag query: honoured, no UI, as the
   author asked). See [territory](/concepts/sections/gis/territory.md).
8. **Actions**: export a picture of the layer; make the view on screen its home;
   add the layer to a newsletter or website as a map block (the Builder's own
   `doc place`, at the end of the chosen document).
9. **Save on a rune**: lets a field being typed commit, saves the database on
   this device, and then checks, line by line: in the database, saved, named
   (not just its handle), on the map, and who it goes to (private, not shared,
   or the members as they connect). Desktop inspector and phone detail.
10. **"We're using Reticulum, right?" Not yet**, and nearby phones cannot share
    without a network in common today. Hormiga's sharing is still Void Maiz's
    LAN session; Reticulum is built in Palabra and unused by Hormiga. Written up
    as Q103 with the three ways to get there.

**Measured**: desktop harness (the new windows and tabs, the canvas tools and
zoom, markers labelled by name, a region given two tags through the chip editor
and stored as `canvassed, outreach-zone`, Save's checklist on a contact); phone
harness (`type:organization` in Data's search, a region's sheet with the same
editor, Save's checklist on a detail screen). 54 of 55 tests (the known red);
layering, budgets (`app.hpp` 1269 -> 1272; the panels are `ui/map_panels.cpp`),
glyph fields, host seams, i18n and OKF links all pass. Not released, not
committed.

# The radios: members in sync with no Wi-Fi in common; the phone's layers (2026-10-05, later still)

The author's ask, in order of size: "the bigger ask right now is the networking
between mobile devices": Wi-Fi Direct between Android phones and Bluetooth
("substantially slower (so a lot more progress bars and such will be needed),
however, it would be compatible with an iOS device"), Reticulum on top, and
**no hotspot** ("a big waste of data plans and money ... not everyone can
easily do hotspot"). The small ask: the phone's GUI aligned with the desktop's
new layer system, **no Actions on the phone yet**. Permission was given to
change Void Maiz for the networking. Q103 is answered by
[radios](/concepts/platform/radios.md) and cleared.

**Across three repositories, each its own part.**
- **Void Palabra**: a Reticulum *pipe* (an interface whose packets the host
  carries), HDLC framing as Reticulum's own TCP and serial interfaces frame,
  interfaces added and removed while the node runs, and `transfers()` (each
  Resource's progress). Also `arc4random_buf` on Android, where `getrandom` is
  API 28. Suite 29/29; the new interop tests run Reticulum over a throttled pipe
  against the Python reference.
- **Void Maiz**: the radio holiday (`voidmaiz/radio.hpp`; LE GATT in both roles,
  Wi-Fi Direct DNS-SD and groups, the permissions, in `MaizRadio.java`), a
  desktop stand-in (`loopback_radio`, a throttled local TCP stream), and the
  bridge (`voidmaiz/rnsradio.hpp`: an LE peer is a pipe, a Wi-Fi Direct group a
  UDP interface). `maiz_radio_smoke`: two processes, 30 KB over "LE" at 8 KB/s.
- **Hormiga** (`app/lan_radio.cpp`): who may connect (a keyed room tag, then a
  proof over each link before any frame), and `Network`'s frames onto Reticulum
  links. A radio link is an ordinary `link_io` entry keyed by the member's
  fingerprint, so one carrier per member and nothing above it changes.

**What the first two-process run found.** The edits did not arrive: Palabra
sends a member's state *whole* when a session starts, and for the Cat Colony a
one-field edit is a **600 KB** frame, the same on the LAN (checked: 599,672
bytes there too, unnoticed because it is fast). At 6 KB/s that is a hundred
seconds. Frames on a radio are now deflated (stb's compressor and inflater,
already vendored): **600 KB crosses as 70 KB**. Deltas are Palabra's; Q104.

**Measured.**
- Two CLI members, no LAN beacon (`HORMIGA_NO_BEACON`, a test hook), met over the
  loopback radio at 6 KB/s, proved membership and synced: each one's edit landed
  on the other, no conflicts. (An earlier run showed two conflicts and empty
  names: a joiner unpacked by hand never got the join's starting replica. A
  test-setup artifact, recorded so nobody chases it.)
- Phone harness against a CLI member: Migos' new *Nearby, no Wi-Fi needed*,
  Bluetooth switched on, ana found and connected (-40 dBm), on *Here now*, a bar
  "36 KB of 68 KB, 3 KB/s", and the member's edit in the phone's database.
- The APK builds with the manifest's new permissions and the radio installed.
  **Nothing has run on a phone**; Wi-Fi Direct has no stand-in at all.

**The phone's layers.** *Layers* is the desktop's panel at a finger's size: the
stack top first with eyes, tap to edit, reorder, *New layer on top* (at the
phone's camera: `map_new_earth` now takes a centre and zoom), the edited
layer's name, opacity, brightness, own positions, labels and delete; the base
map as the bottom row with brightness and fade. The canvas draws the layers in
the desktop's order, hides a hidden layer, honours a layer's `filter`, and
ghosts the other visible layers underneath. See
[the map on a phone](/concepts/sections/gis/phone.md).

**Opened**: Q104 (send only what a member lacks), Q105 (join over a radio).
55 of 56 tests (the known red), every linter, every budget. Not committed.

## 0.1.12 shipped (2026-10-06)

All three runner legs built (linux-x64, macos-arm64, macos-x64), from Void Maiz
`9186a10` and Void Palabra `603a7db`, both pushed before the tag. Installer
16,057,760 bytes; the staged NSIS script is identical to 0.1.11's with versions
and dates masked. APK 5.29 MB, signed with the Hormiga key (certificate
`37d0ee24…`), its manifest carrying the Nearby-devices permissions. The Linux
archive was downloaded into the release folder before `mago feed --artifacts`;
checked by hand, both feed artifacts hash to what the feed says and match its
`bytes`, and the Linux digest `2fac2490…` equals the runner's own. The live feed
says `latest 0.1.12`. Release page: https://github.com/migriv24/VoidHormiga/releases/tag/v0.1.12

**The `ci` workflow on main is red, as it was for 0.1.11**, for the same two
reasons and no new one: on Windows (MSVC) the vendored MinGW libsodium does not
link (`___chkstk_ms`), and on macOS and Linux `hormiga_golden_render` fails. The
release workflow does not run either, which is why the release is green. Both
are owed a fix of their own.

**Still owed:** two phones running the radios (Bluetooth and, for the first
time anywhere, Wi-Fi Direct); the macOS archives remain unrun.

# Canvases with data, the first floor plan, and workspaces (2026-10-06)

The author: maps generalize into **"canvases with data"**, as documents
generalize newsletters and websites; next is **"a 2D map builder"**, "a 2D plane
where we are placing geometry and associating geometry with data ... more so
with data categories", starting with **indoor layouts** and **a grocery store
with aisles and product locations**; and Hormiga should be set up for more than
outreach organizations: **grocery stores, smart homes, volunteer
organizations, D&D campaigns**. Two concepts opened:
[canvases](/concepts/sections/gis/canvases.md) and
[workspaces](/concepts/platform/workspaces.md).

**What a canvas is.** A world with its own layers, regions and positions: a
`canvas` rune, and a `canvas` field on layers, regions and reference points,
**blank meaning Earth**, so no existing database changes. The first drawn world
is a **plan**: metres from the top-left corner, a grid, no tiles, no GPS. It is
the engine's flat projection, which had no caller until now.

**The decision that matters most: positions on a drawn canvas never fall back
to Earth.** A canvas's channel is named `cv_<canvas>`, and `view_geo` refuses
the Earth `geo` for any such channel. Latitude 47.6 is not 47.6 metres into a
store. Kept as a naming rule so every caller obeys it without being told.
Containment learned the same: a region gives its categories to what is on its
own canvas (`bestow::covering`).

**Geometry meets data three ways** (canvases.md): placed, contained (a region
gives `aisle:3`, `dept:snacks`), and a region that is a thing. Data categories
are tag namespaces, so the one search, layer rules and filters understand them
already.

**Built.**
- Desktop: a canvas picker beside the map's search, with *New floor plan*; the
  floor drawn with its grid, edge and size; pan, zoom, drawing regions, placing
  and moving on it; a camera per canvas; on a plan, Layers shows the floor's
  name, width, depth and grid instead of the base map; region labels stay
  inside their region. Exports of a plan are not built and the Actions window
  says so.
- Phone: the canvas list on the Layers screen; `SlippyView` gained a flat mode
  (tested); the floor fitted to the screen; no tiles, credit or locate button;
  *Add here* offers a product first. `phone_map.cpp` passed its budget, so the
  ground (tiles or floor) moved to `phone_map_ground.cpp`.
- **Workspaces**: *New database* asks which: Organization (what it always
  made), **Grocery store** (built), and Smart home, Volunteer organization,
  D&D campaign listed as *not yet*. Desktop File menu, the Databases window,
  the phone's Migas, and the `new-database` effect.
- **The grocery store**: Corner Market, made up: a 40 x 24 m sales floor,
  produce, dairy, bakery and frozen along the walls, six aisles, checkout; 25
  products (the new `product` glyph: price, unit, SKU, stock) placed in them
  and carrying the categories their regions give; layer rules colour them by
  department and flag low stock.

**Found on the way.** A config value loaded from a saved database comes back
from `config get` quoted (`"store-floor"`), one set in the same session does
not; the phone opened on Earth until both were read alike
(`canvas::config_name`).

**Measured.** Desktop harness: *New database > Grocery store*, the floor with
its regions and products, Layers' floor fields, Overview listing 11 regions
and 25 products. Phone harness: the floor fitted, a product tapped open, the
Layers screen's canvas list and floor fields; the Cat Colony's Earth map
unchanged. `spine_smoke` replays the grocery transcript and checks the floor,
the products, containment per canvas and the no-fallback rule; `gis_smoke`
checks the flat viewport. 55 of 56 tests (the known red), every linter, every
budget.

**Opened**: Q106 (a canvas as its own document), Q107 (how much a workspace
changes the application). Not committed.

# Kinds are yours: the next major version begins (2026-10-06, later)

The author: "what we want is to be able to organize and name our data whatever
we want. so contact, organization, event, etc. could be renamed to: product,
vendor, invoice, expiration date ... this will begin the NEXT major version of
hormiga. while to the user, this next major version won't seem like such a big
change, to us internally, it certainly will." With three new cat demos to mark
it, and the rule that the demos are the RESULT, not the goal. Concept:
[kinds](/concepts/foundation/kinds.md).

**The audit.** About 340 string literals name a built-in kind across ~25
files. Read one by one they ask four questions: how does it look, what can it
do, which kind does this block show, and which kind does this importer make.
Only the last is genuinely about a name. Recorded in kinds.md with counts.

**The design.** A kind is a `kind` rune in a `kinds` mantle that travels with
the database: title, plural, icon, colour, palette group, fields (as JSON),
date and subtitle fields, and TRAITS as tags (`trait:located`, `trait:dated`,
`trait:listed`). A rune named like a built-in renames it (stored data never
changes: a renamed contact is still glyph `contact`); any other name is a new
kind, registered as a glyph from its fields. `domain/kinds.hpp` merges the
built-ins and the database's kinds into one registry at every projection.

**Two measurements decided the mechanism.** Void Core refuses a rune of an
unknown glyph, so a kind is registered before anything is made of it (a demo
is kinds, registration, data; the CLI registers at load). And a glyph the
document declares (`glyph declare`) shadows one the app registers, which would
drop the canvas position channels, so kinds are registered from their runes,
as layer channels always were. `spine_smoke` pins the shadowing.

**Built.**
- The registry, the `kind` glyph, registration in `reproject` and the CLI.
- *Looks* from the registry: Data's list (plural names, icons), the add
  palette, `glyph_icon`, map markers, the phone's cards (colour, icon,
  subtitle, plural chips), calendar entries (colour, icon, and names instead of
  handles, for every kind).
- *Traits* replacing names: what can be placed (phone map, *Add here*, the
  desktop right-click), and the calendar for a database's own dated kinds,
  including moving one to another day (its own date field, not `date`).
- **The Kinds window** (Data > *Edit kinds*): rename (one, many, palette
  group), icon and colour, traits, fields (add, relabel, editor, remove), the
  date and subtitle fields, a new kind. Each change is one batch in the `kinds`
  mantle. Measured: Contacts renamed to Patrons through the window, the batch
  in the console, "Patrons (0)" in Data.
- **Canvases** gained a unit and a span that grows with their size, and open
  fitted to the view, so a 2400 ft campaign map and a 14 m house both start
  whole.
- **Three demos, kinds as data only** (`domain/demos.hpp`): **the
  Whiskerwood** (7 cat adventurers of 5e races with abilities, 7 SRD
  creatures, places, quests with deadlines, sessions, items, a map in feet);
  **Whisker Mart** (18 products, vendors BIG FISH, M.E.O.W. Distribution and
  three more, customers, sales and purchase orders: the first shape of a point
  of sale; replaces last session's Corner Market); **the House of Cats** (11
  smart devices, residents, supplies whose expiration dates are on the
  calendar, chores). The Cat Colony is unchanged. The `product` glyph left the
  C++: it is Whisker Mart's own kind now.

**Measured.** `spine_smoke` replays all three demos (kinds, registration,
data) and checks counts, data-defined fields projecting, containment per
canvas, dates from each kind's own field, and a built-in renamed. Desktop
harness: each demo made from *New database*, its kinds in Data, the Kinds
window, the Whiskerwood map, the House of Cats map and calendar. Phone
harness: the House of Cats' cards and floor. 55 of 56 tests (the known red;
`radio_smoke` timed out once while a GUI harness ran beside it and passed alone
in 45 s), every linter and budget (`headless.cpp` +1 for the kinds hook).

**Not yet** (kinds.md, the order of work): the directory blocks and the
website and newsletter renderers choosing a kind by trait; a built-in kind's
field labels and extra fields (Q109); field keys renamed by migration.
**Opened**: Q108 (call it 0.2.0), Q109. Not committed.

# 0.2.0 begins: built-in fields renamed, blocks choose a kind (2026-10-06, later still)

The author took both leans (Q108, Q109) and asked to continue. Both answers
folded into [kinds](/concepts/foundation/kinds.md) and cleared.

**The version is 0.2.0** (CMakeLists, `void.json` and its release notes);
nothing is published yet.

**A built-in kind's fields are the database's to name (Q109).** Every
built-in registration in `register_glyphs` is now remembered
(`kinds::remember_builtin`); a `kind` rune for a built-in may carry `fields`,
where an entry for one of its keys relabels it and any other key is a field of
the database's own, and `kinds::apply` registers the built-in again with those
over the application's descriptor (and back to the application's own when the
database stops saying anything). The Kinds window lists a built-in's fields:
relabel any, add your own, remove only your own; only what differs is stored.
Measured in `spine_smoke`: a contact's `role` shown as "Favourite fish", an
extra `loyalty` field projecting its value, the key `role` unchanged, the
application's fields all present, and the override undone.

**Directory blocks list by trait.** One rule, `kinds::in_directory` (every
`listed` kind; "" or "both" for all), and one for the line under a name,
`kinds::directory_line`, which never releases `notes`, `email` or `phone`
whatever a kind's subtitle says. The website (`published::directory`), the
newsletter and the Builder's preview all ask them; the copies of the filter in
email.cpp and builder.cpp are gone. The block's kind is a picker of listed
kinds by their names (`listedkind`). Both consent gates unchanged.

**Event grids may show a database's dated kind** (`kind` on `event_grid`,
picker `datedkind`): blank is events, as always; a database's own dated kind is
shown only when it carries `clearance:public` (a kind somebody made may hold
anything: a store's sales name its customers), sorted by its own date, and
its card is its name, date and `directory_line` only
(`published::dated_card`, and the newsletter's equivalent).

**Measured.** The golden render is unchanged, so a database of contacts and
organizations publishes byte for byte what it did. `spine_smoke`: Q109 as
above; Whisker Mart's vendors listed by trait, not its products; a subtitle set
to `notes` never reaches a directory; a session in an event grid only after
`clearance:public`. 55 of 56 (the known red), every linter; budgets:
`site.cpp` +5 for the event grid's kind, the editors moved to `ui/kinds.cpp`
so `builder_ext.cpp` stays inside its own. The glyph-fields lint counts
`render/published.hpp` and `domain/kinds.hpp` as helpers both renderers share,
which is what they now are.

**Next in the kinds release**: the job grid and the remaining name checks in
the renderers' map widget and assets list; the phone's Kinds screen (it reads
renames today, it cannot make them).

# The kinds release, reviewed at its seams (2026-10-07)

The author: "continue with general development, please make sure to check ur
work carefully. we are changing some fundemental structures, gotta be
thorough." So this session read the changed structure where it meets
everything else, and measured each path rather than trusting it. What held,
what did not, and what was fixed ([kinds](/concepts/foundation/kinds.md), "at
the public seams").

**Held, now pinned in `spine_smoke`.**
- A database with its own kinds, saved and opened again by a core that knows
  only the built-ins: every product, vendor and sale back, every field, through
  the JSON state and the SQLite mirror; editable, undoable, and new ones made.
  Void Core keeps runes of a glyph it does not know when a STATE is loaded; it
  refuses only `rune new`.
- A member's merge: Void Maiz's `Network` splices with `replace_state`, the
  same state-level door, and every mantle travels, `kinds` included.

**Found and fixed.**
1. **A kind could take an application glyph's name** ("Directory", "Note",
   "Map") and register over the block or the notes. The Kinds window refuses
   it; `kinds::apply` refuses a kind rune that arrives any other way, reports
   it, and the window shows it. Pinned with a kind rune called `note`.
2. **The website's map widget published by subtraction**, so a database's own
   placed kinds (a home's residents, its door sensor) would have been on a
   public map. Now `on_public_map`: own kinds only with `clearance:public`. A
   layer on a drawn canvas puts nothing on the Earth map (its metres are not
   latitude), and only Earth's regions are drawn.
3. **The calendar embed and its `.ics`** published any dated rune its query
   matched. A database's own kind now needs `clearance:public` and leaves as
   name and date (and its safe line as the place): no times, description or
   position.
4. **The CLI rendered a database's own kinds with no fields.** Its render, its
   effects and the Antfarm throwaway each build a fresh core and registered only
   the application's glyphs. Every core that projects a database now applies
   its kinds last. Found by rendering Whisker Mart's vendor directory: listed,
   but named "Big Fish" (its handle) with no terms.
5. **A directory named an own kind by its handle**: `published::listed_name`
   (its `title`).
6. **The phone could not add a database's own kinds** (a fixed Contact,
   Organization, Event): its add button now offers the database's kinds first.
7. **A kind could not be let go**: delete one nothing is of; a renamed built-in
   back to the application's own.
8. The block pickers had no label and a long label collapsed them to nothing.

**Measured end to end.** Whisker Mart rendered from the CLI with a vendor
directory: the consented vendor named and its terms shown; its contact person,
email, phone and notes absent; the four unconsented vendors absent; with
`clearance:contact` added, exactly its email and phone appear. Desktop harness:
the Builder's directory picker (Contacts, Organizations, Vendors, All of them),
choosing Vendors logging `set dir-test kind "vendor"` and the preview reading
"0 listed, 5 withheld". Phone harness: the add button offering Device,
Resident, Supply, Chore, then the built-ins; a new device opening on its own
fields. 54 of the 55 tests run (the known red; `radio_smoke` was not run,
nothing it covers changed), every linter; `headless.cpp` +3 lines, one for each
core that now applies kinds.

**Found while writing 0.2.0's release notes: a 0.1.12 grocery database would
have opened with every product blank.** 0.1.12 registered `product` in C++ for
Corner Market; 0.2.0 makes products a kind the database defines (Whisker Mart)
and no longer registers it. The data survives a load (Void Core keeps runes of
an unknown glyph) but projection drops every field. So `product` is now a
LEGACY kind (`kinds::legacy_kinds`): always known with exactly 0.1.12's fields,
overridden by a database that defines its own `product`, offered in Data and
the Kinds window only where products exist, and under the directory's consent
rule like any kind of a database's own. Pinned in `spine_smoke` with 0.1.12's
descriptor: a product made under it opens in 0.2.0 with its title, price and
store-floor position, and a new one can still be made. The Data palette is now
rebuilt on every projection, because whether the legacy kind is listed depends
on the data, not on the kinds.

## 0.2.0 shipped (2026-10-09)

All three runner legs built (linux-x64, macos-arm64, macos-x64) from Void Maiz
`9186a10` and Void Palabra `603a7db` (unchanged since 0.1.12). Installer
16,285,194 bytes; the staged NSIS script is identical to 0.1.12's with versions
and dates masked. APK 5.43 MB, signed with the Hormiga key (certificate
`37d0ee24…`). The Linux archive was downloaded into the release folder before
`mago feed --artifacts`; checked by hand, both feed artifacts hash to what the
feed says and match its `bytes`, and the Linux digest `07645d68…` equals the
runner's own. The live feed says `latest 0.2.0`, and the stable
`VoidHormiga-android-arm64.apk` URL serves the new APK. Release page:
https://github.com/migriv24/VoidHormiga/releases/tag/v0.2.0

**CI on main found a bug in the new tests, not in the product.** The `ci`
workflow (red for its two known reasons since 0.1.11) also failed
`hormiga_spine_smoke` on Linux and macOS, not Windows: six new checks did
`project(core, ...).find(name)` and read through the pointer, but `project`
returns a temporary `Scene`, so the pointer dangled at the end of the
statement. Windows' allocator left the old bytes in place; the others reused
them, so the checks read garbage. Each now keeps its scene in a local. A search
found the pattern nowhere in `src/`; the four older test lines with it only
compare the pointer with null. The shipped binaries are unaffected.

**Still owed:** the main CI's two known reds (MSVC and the vendored MinGW
libsodium; `hormiga_golden_render` off Windows), two phones running the radios,
and a person running the macOS archives.

# Fourteen things from an afternoon of use (2026-10-15)

The author sent a list after using 0.2.0: networking on a Pixel, a crash, names
and titles, the inspector, colours, shapes, labels, overlap, the calendar's
export and layout, and naming a thing the moment it is made. All but the first
are built here and were driven in the real application on a scratch copy of the
Cat Dataset (`--script`, `--state`), never on an organization's database. Not
committed, not released.

**1. The Pixel.** Already in the working tree from 2026-10-14, uncommitted and
until now unlogged: the beacon sent by every path there is (each interface, the
subnet broadcasts, the gateway, known members, typed addresses), Android's
multicast lock held while it runs, and a notice when members exist and none has
been heard for 20 s. Why each was needed is in
[collaboration](/concepts/platform/collaboration.md) ("Every path there is").
It builds and `sync_smoke` passes; **it has not been run on a phone.**

**2. The crash.** Naming a rune what another is called crashed, more often the
more it was tried. The core refused the rename, correctly; `dispatch_and_reproject`
re-projects whatever the answer, so the name box's `sel` was freed, and on a
refusal the box returned "nothing happened" and the Data form went on drawing
from the freed scene. It now returns "the scene changed" either way, and a taken
name is made unique before it is sent (`birthday` → `birthday-2`, said in the
toast).

**3, 13, 14. Names follow titles; a thing is named when it is made.**
`domain/naming.hpp` and [data model](/concepts/foundation/data-model.md). A
`set` of a rune's title field gains the `rune rename` it implies in the same
batch, while the name is minted or still its old title's slug. Measured in the
GUI: typing "Garfield's Big Birthday" into `garfield-birthday`'s Title sent one
batch, set and rename, one undo. Every "New X here" (map, calendar, + New, a
drawn shape) opens a focused box where the pointer is; "Bake sale" made
`event-081f-1` into `bake-sale-081f`, and the grid now draws it as "Bake sale".
Found while doing it: a rename never repointed the Builder's featured-event
blocks, which hold their event's name as a value (measured with the CLI: still
`"event": "fair"` after `rune rename fair spring-fair`). Every rename now
carries the `use`/`set`/`use` that repoints them, inside its batch, and undoes
with it (`spine_smoke`). Opened [Q110](/developer_questions.md) (the device tag
in a shared database's names; kept, without its counter).

**4, 5, 6, 9. The inspector is widgets** ([workspace](/concepts/sections/workspace-and-sections.md)).
`ui/inspector.cpp` draws one form for Data, the map and the calendar: When (the
date in words, *Edit in calendar view*), the fields as cards, style widgets
(Colour with a wheel, Icon, Marker shape, a shape's Label) and **+ Add a
widget**, tags, and Advanced properties (closed) holding the raw date and
times and the node size. `draw_person_detail` is gone; people use the same form
with their photo on top. A colour is any colour: `color:` takes six hex digits,
read by one `color_value` where seven copies of a named-colour loop were. Picked
on the wheel in the GUI: one `tag whiskers-birthday +color:b45d3c` on release.

**7, 8. Shapes** ([territory](/concepts/sections/gis/territory.md)). The size
box never resized a shape (it was the node size). A selected rectangle or
ellipse has eight handles and moves when dragged inside; one `geo1`+`geo2` batch
on release, measured. Labels have a size, colour, bold, italic and nine places,
drawn by one function on the canvas and the phone, and now in the PNG and on
the website's map, which drew no shape labels before. `label_css` styles the
website's label only and is cleaned at the seam (refused whole if anything in it
could load a resource; `calendar_smoke`). Seen: a red, bold, italic, centred
"Downtown" in the app, the PNG and Chrome; "RIVER ZONE" letter-spaced by its
CSS on the website, and a `url(` in Downtown's CSS refused. The canvas field is
hidden, not removed: it is what puts an aisle on a floor plan.

**10. Overlapping shapes give each other their tags.** `bestow::covers` (and
`receivers`, now the one list Apply and the tag editor read, which also ends the
channel asymmetry territory.md had recorded). Pinned in `spine_smoke`,
including an ellipse whose box touches a rectangle's corner and gives nothing.
Seen in the GUI: Downtown offered `+ flood-risk (river-zone-081f)`.

**11, 12. The calendar.** The `.ics` export wrote handles for anything untitled;
it writes the title the grid draws. The calendar is a dockspace like the map:
the grid, and Inspector (the selection or the focused day), Upcoming, Views and
Export ([calendar](/concepts/sections/calendar.md)).

**Found, opened, not fixed:** the website map's CARTO tiles now answer "API KEY
REQUIRED" ([Q111](/developer_questions.md)); `json_str` stores `"` as a
backslash ([Q112](/developer_questions.md)).

**Measured.** 55 of 56 tests (`reduce_conformance`, the known red); the golden
render moved only in `app.js` and `style.css` and was re-captured; every linter.
Budgets: `app.hpp` 1280 → 1304 (+6 of it the 2026-10-14 networking, which had
already crossed the line) and `site.cpp` 2310 → 2331, both recorded in
`find_long.py`; `follow_title` went to `ui/widgets.cpp` to keep `app.cpp` inside
its own. The phone harness boots and draws its Data list and map, but its
shapes were never brought into view, so the phone's labels are unseen (they are
one call into the desktop's `draw_shape_label`). Not run: the APK, and a phone.

# Answers, and six more: layers, colour, clicks, the clock, speed (2026-10-15, later)

**Q110** answered ("sounds good"): a shared database's names keep the device
tag; folded into [data model](/concepts/foundation/data-model.md), cleared.
**Q111**: a temporary fix, as the author asked: the website's map draws OSM's
own tiles (CARTO now answers every request with "API KEY REQUIRED"), marked
TEMPORARY in `render/site.cpp` and `app.js`; the question stays open for the
real fix. **Q112** answered: names and titles strict, descriptions loose. A
title is cleaned at the dispatch door (`naming::clean_title`: one line, no
markup characters, typographic quotes, 120 characters); every `set` of free
text is single-quoted now (`text_arg`, 64 call sites moved by a script that
touched only `set` statements; `config set` and JSON results keep `json_str`),
so a description keeps `"` and `\`. Folded and cleared.

Then the author's six ([territory](/concepts/sections/gis/territory.md),
[calendar](/concepts/sections/calendar.md)):

1. **A shape's colour is given live** to what it covers, everywhere a colour is
   drawn, writing nothing; its own colour wins; larger shapes colour smaller ones,
   never the reverse (`bestow::given_values`; `spine_smoke`).
2. **A click on empty map selects nothing**; a click on a marker no longer
   rewrites its position.
3. **A layer holds what was made on it** (`layer:` tags; the bottom layer holds
   everything untagged), every visible layer draws its own things, the
   Inspector moves a thing between layers, and the phone, the PNG and the
   website's map block follow. Seen in the GUI: hiding either layer hid only its
   own things.
4. **The map is faster**, measured: 49 ms a frame at 2,056 places is 6 ms; any
   tab of the Cat Dataset went from 11-14 ms to under 1.5. Most of it was not
   the map: two per-frame projections of the Antfarm mantle cost 10.6 ms on
   every tab. Two causes were Void Maiz's and were fixed there (its log,
   2026-10-15): an O(n²) presence list, and 16-bit ImGui indices, which on this
   machine's GL 3.0 driver made a 2,000-marker map unreadable garbage.
   `HORMIGA_FRAME_TIMING` (the desktop) prints the app's CPU per frame and the
   GL context's large-mesh support. What is left and worth doing next:
   clustering on the desktop, tiles decoded off the UI thread, the PNG on a
   worker; the Data list at 2,000 rows (4 ms) draws every row.
5. **A double-click on a shape (or a marker) edits its label (or title)** in
   the namer, pre-filled and selected.
6. **The calendar says "3 PM"**; Settings > Time has the 24-hour clock.

**Measured**: 55 of 56 tests (the known red), every linter, the golden render
re-captured (only `app.js` and `style.css` moved); the GUI driven on the
scratch Cat Dataset and its 2,000-place copy. Budgets: `site.cpp` 2331 → 2334
(recorded). Not run on a phone; not committed.

# The networking stack, audited (2026-10-18)

Void Maiz moved its networking engine to **Void Hammer** on 2026-10-17, and
several adjacent surfaces landed with it. The author asked for an investigation
before any update, and for the current behaviour of each library to be written
down because several are still moving.

**Measured on 2026-10-18.** Sibling versions: Void Core `859ef17`, Void Maiz
`5ea6720`, Void Palabra `603a7db`, Void Allomone `327732d`, Void Verguenza
`ce2db3a`, Void Chisme `d200eeb`, Hormiga `80881fd`. **Void Hammer has no Git
repository and no public remote.** The existing build configured with
`VOIDHAMMER_ROOT` built clean. `ctest` under `cmd.exe`: **53 of 56**, with all
five networking tests green — `lan_smoke`, `net_smoke`, `lanlink_smoke`,
`radio_smoke`, `rnslink_smoke`. The reds were `reduce_conformance` at its known
17/25 and two shell tests that need Unix tools and a working `/tmp`; neither
touches networking.

**What the audit found.** Hormiga still links `voidmaiz_lan` / `voidmaiz_net`
and includes `voidmaiz/lan.hpp`, `net.hpp`, `radio.hpp` and `rnsradio.hpp`; the
Void Maiz aliases and forwarding headers are why the move did not break it. The
default LAN sync is still Hormiga's sealed session (`sync/peer.*`,
`app/lan_wire.*`), not Reticulum. The radios drive `voidpalabra::reticulum::Node`
and `maiz::RadioBridge` directly with an HZP1 room proof, not `RnsSession`.
`members.json` has a libsodium key but no Reticulum identity. `RnsSession`'s
announces carry the person's name, colour and the database's name in the clear
(Q98), so moving LAN sync to it as-is would undo the sealed presence.

**Written:** [the networking stack](/concepts/platform/networking-stack.md) (the
durable map) and
[the audit report](/audits/networking-stack-audit-2026-10-18.md) (the
measurements, inventory and delta ledger). Corrected the stale ownership in
[LAN sharing](/concepts/platform/lan-sharing.md), [radios](/concepts/platform/radios.md),
[Antfarm collaboration](/concepts/platform/antfarm/collaboration.md),
[mobile](/concepts/sections/mobile.md), the [project index](/concepts/projects/index.md),
[Void Maiz uptake](/concepts/projects/void-maiz-uptake.md), [Void Snape](/concepts/projects/void-snape.md),
[Void Chisme](/concepts/projects/void-chisme.md) and [Void Verguenza](/concepts/projects/void-verguenza.md).
README, AGENT-GUIDE, CI, release and the Android notes now name Void Hammer and
state that CI builds without networking until it has a public remote. Opened
Q113–Q118: direct Hammer adoption, the Reticulum transport gate, the navigation
bar, the CI gap, the members registry's Reticulum identity, and the portable
shell's timing. Nothing in `src/`, `CMakeLists.txt`, the Android build or the
workflows changed behaviour.

# A database is its own room (2026-10-18, later)

The author: a test networking database, devices connected to it, the tests
ended, and *"even if i switch to another database, the transfer of data from the
previous device is still there and it attempts to transfer everything over"*.
They want a temporary trip from a volunteer group's database to a family one to
carry no fear of leaking, and they did not want a "log off" button to be the
answer.

**The cause was in the code, not in a habit.** The room key and the members
registry were found by file name beside the `.miga`, then in the working copy's
folder, which every database searches; a phone keeps every database in one
folder. Presence defaults to on. A member link was let in on its fingerprint
alone, and Palabra's session has no notion of a database, so two databases in
one room merged. The radios kept their Reticulum links across a switch and, in
a branch commented *"a new database: carry again"*, gave them the new database's
frames.

**The author decided** (same day): a copy is a new database (*"a copy is a copy
… effectively an entirely new database"*); Save as makes a new one; and the
Antfarm, which *"decides where data lives (including the folder … on a device
itself)"*, should hold networking nodes from Void Hammer, Palabra, Verguenza and
Chisme.

**Built** ([a database is its own room](/concepts/platform/database-separation.md)):
- the room key and the registry in this device's keyring under the database's
  sync id, with a one-time copy-in of the old files for a database shared before
  (never from the working copy's folder);
- the key in use is the file bound to the id (`database_room`), so one file in
  two databases is two rooms;
- an `HZL1` room proof on every LAN member link, both ways, before any frame;
  the radios' `HZP1` proof now proves the same per-database room;
- `leave_database` forgets the room at once; a radio room change closes every
  link and brings the radios back in the new room only; a radio link whose
  device leaves the registry closes;
- Save as gives a new id (and gives it back if the save fails); opening a file
  copy of a database whose file this device knows gives a new id and saves it;
  a join is never taken for a copy.

**Found on the way:** `effect open-database` / `save-database` / `new-database`
replaced the core inside a dispatch, mid-frame, and `open-database` crashed the
desktop every time, on the unchanged build too. They now go through
`run_busy` like the File menu, and `run_busy` keeps every action asked for in
one frame, in order, instead of only the last.

**Measured:** two profiles on loopback with the CLI: same-database members
connect and sync through the new proof; the author's bug staged on purpose
(test key and registry loose beside `family`, `family` given an id) gives
`present: 0` on both sides and unchanged databases. The desktop through
`HORMIGA_BOOT_CMD`: open keeps an id, Save as and a file copy each get a new
one. `hormiga_lan_smoke` gained the room and proof checks. 55/56
(`reduce_conformance`, upstream's known red); layering, budgets, host seams,
glyph fields, i18n and OKF links pass. **Not on two real devices yet**, and no
test switches databases while a radio link is up.

**Every device must update**: an older Hormiga derives no room and sends no
proof. A member list that sat beside several databases is copied into each,
with a warning; the rooms keep them apart, and removing a member is Q121.

**Designed, not built:** [the networking nodes](/concepts/platform/antfarm/v2/networking-nodes.md),
node families by owner (home, reach, room and sync, members and join, keys,
observer), and the rule that every networking node belongs to one database.
Opened Q119–Q122: those families, whether restoring a backup is a copy,
removing a member and leaving a database, and one Reticulum identity per device
or per database.

## 0.2.2 built, not published (2026-10-18)

The author: *"make new build of hormiga with these edits and changes, go with
what your leaning towards for now"*. The leans became decisions (Q119–Q121;
Q122's lean is to decide it with Q98/Q114, so it stays open), and two were
built before the build:

- **Remove and Leave (Q121).** `LanRuntime::remove_member` (an admin; by
  fingerprint or username) marks the row `left`, drops the member from
  `member_fps` and erases its link queue, so the link thread closes now.
  `leave_for_good` marks this device's row, leaves the database, and deletes its
  room key from the keyring; the data stays. Desktop: a Remove button per member
  row and *Leave this database...* with a confirmation, in Share database.
  Phone: *Leave this database* on Migos. CLI: `effect lan-remove-member <who>`,
  `effect lan-leave`.
- **Where this database lives (Q119's first step).** `LanRuntime::home_lines`
  (file, working copy, identity, network files, room), shown in Share database,
  on Migas, and by `effect home`.
- `effect open-database`/`save-database`/`new-database` deferred (the crash in
  the entry above) and `run_busy` chaining are in this build.
- `headless.cpp` budget 1483 → 1489 for the three verbs' catalogue rows.

**Measured:** a removed member's edit did not arrive, a second removal and a
second leave are refused, and `home` reads as intended. 55/56
(`reduce_conformance`), every linter. **Not looked at in a window**: the new
buttons were built and driven through the CLI only.

**Built:** `mago stage` (the 2026-09-18 `build/bin/mago.exe`; the older
`build-desktop` one still writes `vendor/fonts` with a forward slash, the
2026-09-08 bug, so it must not be used), then `makensis`: the staged script is
identical to 0.2.1's with versions and dates masked.
`VoidHormiga-0.2.2-windows-x64-setup.exe`, 16,549,155 bytes, SHA-256
`90fc795d…67960a` (restaged once so the bundled OKF holds this entry); the staged CLI reports `Void Hormiga 0.2.2 (windows-x64)`.
`VoidHormiga-0.2.2.apk`, 5,817,024 bytes, SHA-256 `ecab7c9f…d3ff4d`, version code
202, signed with the Hormiga key (certificate `37d0ee24…`), so it installs over
0.2.1. Both, with their version-free copies, in `../VoidMago/stage/release-0.2.2/`.

**Not done:** no commit, tag, push, Linux/macOS runner legs, feed or GitHub
release. The feed is what offers an update to every installed copy, and 0.2.2
cannot sync with 0.2.1, so publishing is the author's call.

## 0.2.2 shipped (2026-10-19)

The author: *"you can make the release, let mago know about us too and an
update as well."*

- **Commit `8de1bee`, tag `v0.2.2`.** The first push was refused: the token
  on this machine has no `workflow` scope, and the commit carried comment-only
  edits to `ci.yml` and `release.yml`. The unpushed commit was rebuilt without
  them; they stay in the working tree for a push with a token that may touch
  workflows.
- **All three runner legs built** (linux-x64, macos-arm64, macos-x64) against
  Void Maiz `main` `8cd88ef`, which predates the move to Void Hammer and so
  carries networking of its own (`maiz_net_smoke` built). The Windows installer
  and the APK were built here against Void Maiz's local `ios` branch
  (`5ea6720`, the move) with Void Hammer. One wire protocol, two code paths: the
  release workflow's comment now says so.
- **Assets:** the installer and the APK with their version-free copies and
  `SHA256SUMS.txt`, uploaded beside the runners' archives (15 assets, as 0.2.1).
  The Linux archive was downloaded into the release folder before `mago feed
  --artifacts`, and its digest `088f6cbe…` equals the runner's own. Checked by
  hand: both feed artifacts hash to what the feed says and match its `bytes`.
- **Live:** `releases/latest/download/void-updates.json` says `latest 0.2.2`;
  the stable `VoidHormiga-android-arm64.apk` and
  `VoidHormiga-windows-x64-setup.exe` URLs serve the new files (`ecab7c9f…`,
  `90fc795d…`). The release notes lead with *update every device*.
- **Void Mago told**: `MESSAGE_FOR_VOIDMAGO_hormiga-0.2.2-shipped-and-three-findings-2026-10-18.md`,
  delivered to its root as earlier Hormiga messages were. The stale `mago.exe`
  that brings back the 2026-09-08 slash bug; Void Hammer having no manifest, so
  Mago cannot see our networking; and the missing word for "old installs
  cannot sync with new ones" (lean: a `peers` field the update prompt renders).

**Still owed:** two phones on 0.2.2 (the radio change has not met hardware),
the new buttons seen in a window, and a person running the macOS archives.

# One Antfarm (2026-10-19)

The author: *"we dont want the user to be able to choose to use the old
antfarm. rather, we just wanna convert the old to the new. we can support the
old systems, but we are no longer using them ... often times 'legacy' is
associated with more stable and better working. We shouldn't give off that vibe
at all. we dont want to confuse agents who want to 'play it safe' ... the
safest choice IS the new antfarm."*

**The safe choice had to be safe first.** Three things the new Antfarm could not
honestly be the safer road without:
- **Its map broke ground rule 6** (found on a copy of a real database on
  2026-09-28, never closed): `farm preview`/`publish` wrote every place-bearing
  rune the filter kept into `places.geojson`, people included, with names and
  tags. It now asks `kinds::on_public_map`, the website map's own seam, for the
  GeoJSON and for the picture, and says how many it withheld. Measured on the
  Cat Colony: 50 cats, all contacts, 0 published (50 before).
- **It could publish and not take it back.** `farm rollback <web-domain>
  [deployment]` lists a domain's deployments, or puts one back, through the same
  `rollback_site` the Publish tab uses. A `farm publish` into a database with no
  `antfarm` mantle had its deployment record refused, so it could never have
  been rolled back; it now makes the mantle. It also handed the record the
  host's synthetic scene instead of the history, so the previous live
  deployment was never superseded.
- **It had never published to Cloudflare.** The web domain's `cloudflare`
  reached the deploy code as provider `cloudflare`, which has no built-in upload
  (`cloudflare-pages` does). Fixed, and the web domain gained `deploy_cmd` and
  `rollback_cmd`, which the conversion now carries over instead of leaving them
  on the old node.

**Then the choice went.**
- **The screens.** The desktop's "Try Antfarm v2" / "Antfarm v1" buttons, the
  old graph's tab (and its "not ready" warning) and the phone's old graph screen
  are removed, with the old palette. The tab is the Antfarm, titled so, with no
  "prototype" label. The Hosting images panel moved to its Inspector.
- **Every database is converted when it opens** (`convert_antfarm`, at the next
  frame's start after any load, once queued commands have run). A database with
  an old graph gets `farm migrate apply`; one with none, or a new one, gets `farm
  init` (a new database still carries the old seed for the settings below, and a
  conversion of that seed is not the designed default). One logged batch each.
  The CLI never converts on its own.
- **Agents.** `--describe` files every `hol_*` glyph under *Antfarm format
  before 2026-09-28 - converted on open; build with farm*. `use antfarm` and
  `rune new hol_*` print a note pointing at `farm`. The `farm` help and messages
  say "the Antfarm", never "v2" or "v1". AGENT-GUIDE has a new section, *The
  Antfarm is `farm`*, with a GitHub Pages setup run for real through `farm` (a
  dummy token, and the domain *ready*), and marks the `hol_*` recipes as the old
  format for databases already wired that way.
- **The OKF.** The Antfarm folder's front page says there is one Antfarm; the
  graph-as-built and CLI-examples pages are tagged `status:superseded` with a
  banner; the concept pages note their node names are the old format. The v2
  index is `status:current`. The migration page lists what still reads the old
  format, the next work, one row each: LAN sharing's settings, the Publish
  tab's hosts, `push-store`, the deployment history,
  `import-rescue`, and the new-database seed.

**Measured.** The desktop, isolated: a Cat Colony state with no Antfarm opened
and saved with `farm` and `migrated_from = antfarm`; `effect new-database` got
the default colony. The phone harness converted the same way and quit cleanly.
55/56 (`reduce_conformance`), every linter, every file within budget. **Not
looked at:** the new tab and the phone screen in a window.

**Image hosting moved to the Antfarm.** Removing the old palette left Hosting
images online telling people to "drag one in from the palette", which no longer
existed, and `effect host-online` could use only old-format hosts. Now one
function, `image_host_scene`, gives the panel, the app's Host it online and the
CLI the Antfarm's image hosts, buckets and web domains first (through the
translation `farm publish` uses), then any old-format host by a name the
Antfarm did not use. An Antfarm ImgBB host carries its key's vault entry. The
panel's empty state says how to add one with `farm`. Measured: on the Cat
Colony, `host-online` picked the Antfarm bucket and said it needs its bucket
name, then put a picture on the web domain (`hosted_by: cats-on-pages`).

**Found, not changed:** "legacy" is also the word on Allomone's old dialect,
the Builder's *elements (legacy)* and Settings' *Show legacy tools*. They are
outside the Antfarm and were left alone.

# Nothing from somebody's database, ever (2026-10-23)

The author found a client's name in `okf/reports/` on the public repository and
asked for the damage, the repeats and a rule that holds. The finding is
[what may be public](/concepts/foundation/what-may-be-public.md): **only
Hormiga's development is committed.**

**What had happened.** On 2026-09-01 a partner organization's field reports
were removed before publication, and this log says so. On 2026-09-02 the folder
came back: field reports from two more clients, one of them a person's own
portfolio, were committed to `okf/reports/`, and the index described the folder
as where such reports are kept. They quoted a client's site and local folder, a
phone number and a personal email. `okf/` is staged beside the binary, so the
reports shipped inside every installer and archive from 0.1.0 to 0.2.2. Their
names, details about the partner organization's members, real slugs, venues,
file names and counts spread into this log, the questions, the concepts,
`AGENT-GUIDE.md`, source comments and tests.

**Done in the working tree.** The six reports left the repository (kept on the
author's machine, outside any repo). The networking audit, which measures only
code, moved to `okf/audits/`. Every remaining mention was rewritten as a fact
about Hormiga with the client unnamed, and the fixtures were made fictional. The
build no longer stages `bin/okf/reports`. Five stale copies of the first
partner's reports were found there, never committed but one packaging step away
from shipping. `void.json` lists the OKF's parts instead of `okf/`.

**The mechanisms**, because the rule had failed twice as prose:

- `tools/lint_public.py` runs as the `hormiga_public` test. It checks forbidden
  paths, emails, phones, home directories and credential shapes, plus the names
  in a local gitignored `.private-terms`. The list of names cannot be committed,
  because the list is itself the secret.
- `tools/hooks/pre-commit` runs the lint over staged files, and also over the
  commit author email (`git config core.hooksPath tools/hooks`).
- CLAUDE.md rule 2 says what the rule covers, and `AGENT-GUIDE.md` §11 tells a
  field agent where its notes go: beside the database, never into Hormiga.

**Not done, and the author's to decide:** git history still holds every
removed line, every commit's author email names a client, and sixteen releases'
assets still carry the reports. See the page's last section.

# A way in for everybody else (2026-10-23, later)

The author: contributions had only been thought about in passing and should be
a pipeline of their own, and *do not assume this device will always be the
admin.* The design is [contributing](/concepts/contributing/index.md); the rule
under it is that **a role is an account, not a device**.

**Built (working tree, nothing pushed):**

- **`voidhormiga-cli report`** (`src/report/`). It prints the version, the
  platform, whether networking was built in, and a link that opens the bug or
  feature form pre-filled. Every value is a compile-time constant. It opens no
  database, reads no path or name, and makes no request. `check_layering.py`
  forbids `src/report/` from including the application, and
  `headless_smoke.sh` checks that it runs in an empty folder, creates nothing
  there and names no path. The tracker URL is `void.json`'s `repository`, read
  by CMake.
- **The front door:** `CONTRIBUTING.md`, `SECURITY.md` (GitHub private
  advisories, which reach whoever maintains the project rather than one inbox),
  two issue forms with no blank issues, a pull request checklist that is
  CLAUDE.md's ground rules written for people, and `CODEOWNERS`.
- **`intake` workflow:** every new issue, PR and comment goes through
  `tools/intake_scan.py`, which reuses `lint_public.py`'s new `scan_text()` and
  reads the names from the `PRIVATE_TERMS` secret. A finding gets the
  `privacy-review` label and a comment that gives line numbers and reasons,
  never the text. It is safe on forks because it checks out only our `tools/`.
- **`privacy` workflow:** the lint on every PR (patterns only, since a fork
  cannot see secrets) and on every push to `main` and weekly (with the names).
  The lint now also takes the list as text (`HORMIGA_PRIVATE_TERMS_TEXT`) and
  can scan another checkout (`--root`).
- **`tools/maintainer/`:** `setup-github.sh` (labels, private advisories, the
  secret, optional protection of `main`, acting on whatever `origin` is) and
  `review-pr.sh` (a PR's tree in a temporary worktree, checked with *our* lint
  and the names, nothing of theirs run).

**Asked of Void Mago** (`MESSAGE_FOR_VOIDMAGO_hormiga-contributors-and-a-second-machine-2026-10-23.md`):

- `mago bootstrap`, which is their own §8.1;
- `mago notify --issue`, so family messages reach repositories nobody has on disk;
- a `contribute` block in `void.json`;
- a warning when `ships_beside_binary` would stage untracked files;
- whether `stage`/`wizard`/`feed` can run on a CI runner.

**Opened:**

- Q123: bootstrap belongs to Mago.
- Q124: family messages as issues.
- Q125: protect `main`.
- Q126: where the master names list lives.
- Q127: build and sign every release in CI, the last thing tied to one machine.

**Not done:** a "Report a problem" button in the desktop and the phone. Pushing
the workflows needs a token with `workflow` scope. The repository settings wait
on `setup-github.sh`.

# A client at 10^5 runes, measured (2026-10-24 to 25)

Issues #1 and #2 came from a client two orders of magnitude past the
documented scale. They proposed fixes. We measured first, against synthetic
databases of 5×10^3 to 10^5 runes and a 208 MB bundle, and fixed what the
measurements found. See [scale](/concepts/platform/scale.md) for the numbers.

**The bundle.** `miga.cpp` is a scanner now. The state goes to Void Core as
text, pictures are decoded in parallel and written only when they differ, and
pack streams. Open went from 3.1 s to 0.6 s, reopen from 3.5 s to 0.7 s with
nothing rewritten, pack from 6.2 s to 1.7 s. Open is a mirror of the bundle,
not delete-then-write.

**The window.** Open and save run on a worker (`app/busy.*`), with a
determinate bar weighted by measured cost per byte, the phase in words, and
an estimate shown only once it is honest. While a database is replaced,
nothing else is drawn, so nothing can be clicked.

**The Data tab.** Its rows are cached on what they depend on and drawn through
the clipper, so a frame costs O(visible). Every row has the same leading slot, so
the names line up.

**What the running app showed, and the stack trace confirmed:**
- Two visible sections each claimed the context every frame, two full
  projections a frame. A scene is now kept per mantle until something changes.
- `kinds::apply` projected the whole active mantle inside every reprojection.
- **A data-damaging bug that predates this work:** when the remembered document
  was not in the opened database, the Builder drew the data mantle as a document
  and queued `doc migrate`, which wrote row, col and span into every record. A
  `doc` verb now refuses when it cannot reach its document, and the canvas says
  the document is missing instead of drawing another mantle.

**In Void Maiz** (built there, logged there):
- the projection's edge loop was O(E·N), now O(N+E);
- layout runs in topological order;
- one mantle is sliced out of the export without parsing the rest;
- `Scene::find` is indexed;
- `measures.hpp` gives values on edges, and only the statistics a level admits
  ([measures](/concepts/foundation/measures.md)).

**For Void Core** (message drafted, not relayed):
- one `set` is 4.8 µs per rune, all of it the undo memento;
- a batch copies the slice twice;
- per-command lookup inside a batch makes imports superquadratic. After the
  open, the Antfarm's 2,400-command chamber reconcile spends most of its three
  minutes there;
- a host cannot export one mantle.

**Answered:** Q123 (bootstrap is Mago's, built), Q124 (family messages are
issues, CLAUDE.md rule 4), Q125 (protect `main`), and Q127 (release in CI). Q126
is researched and still the author's. Q128 is opened.

**Reporting a problem, in the app.** Settings > About and the phone's Me screen
have Report a problem. It produces a text to send to whoever helps, or opens the
form. On a phone it uses the share sheet once the app runs on Void Maiz's
portable shell.

**Mago's audiences** (Void Mago `okf/concepts/audiences.md`): no user ever needs
Mago; a fork maintainer uses it by choice; a family contributor needs it. On a
phone the store is the only updater, by Play and App Store policy. Hormiga's
manifest now states its `identity` and `contribute` blocks.

# 5×10^5 runes from public data, opened until it opened (2026-10-25, later)

The author asked for a database large enough to stand in for a weak device. It
had to be built from a real open dataset if possible, with links and clustering
at its centre. They wanted to test the file themselves.

**The tool** is `tools/datasets/stressgen.cpp` (README beside it), in C++,
because CSV-to-mantle should become a Hormiga capability. It takes:
- 2.7×10^5 real organizations from the IRS exempt-organization file (public
  domain), with the "in care of" name and the street left out;
- ZIP centroids from the Census gazetteer;
- synthetic contacts and events.

The links are membership, colleagues, volunteering, hosting, attending,
partnering, and revenue and assets as values on measure edges. Void Maiz's new
Leiden hierarchy clusters the result: 23,609 level-1 clusters at modularity
0.977, NMI 0.77 with city and 0.14 with field. It writes the `.miga` directly,
because at this size Void Core cannot build it command by command. The bundle
is 296 MB. It, and the downloads, live outside the repository.

**Opening it** in the real app froze the window and climbed past 18 GB. We
sampled the main thread's stack and fixed whatever held it longest, then ran
again, about a dozen rounds in all
([scale](/concepts/platform/scale.md) has the table). Hormiga's side:
- **the save is off the UI thread:** `app/save_writer`, coalescing, flushed at
  quit; the SQLite mirror prepares each statement once;
- **no re-projection after a save;**
- **a scene is kept when its mantle's digest is unchanged;**
- **Allomone derives nothing until a script exists.** Also: `allo_style` is now
  cleared on every refresh. It never was before, so a script switched off kept
  its colours, labels and `hide` until a restart;
- **Antfarm contexts read the data lazily,** once per change, from the scene the
  window holds (`held_data`). A `farm::Rune` is now an index into a shared
  scene, not a copy;
- **the date query** reads a rune's own wires (`Scene::wires_at`), and does no
  date work for an expression without `date:`. Tags match exactly in Void Core,
  so this changes no answer;
- **the calendar** indexes dated runes once per change;
- **the tag picker** gathers its vocabulary only when typed into;
- **the Builder's grant line** recomputes on a change, not every 2 s;
- **the image-host panel** counts from the held scene.

**In Void Maiz** (built there, logged there): `graph.hpp`; layout by strongly
connected components; `Core::revision` with one export per change and reads
that are reads; glyph re-registration as a no-op; `mantle_digest` and
`Scene::source`; `Scene::wires_at`.

**Where it stands, on this laptop:**
- the window is usable after about 280 s;
- frames then take a median of 11 ms;
- memory is about 18 GB.

Most of the 280 s is the first open's Antfarm creation and chamber reconcile.
Those are command sequences, and each command pays Void Core's undo copy plus a
projection. Quitting waits minutes for the working copy's write.

**For Void Core** (message drafted, section 5 added):
- `save` keeps a full copy of every mantle inside the state: 28 MB became 57 MB;
- `validate` is quadratic;
- a host cannot tell whether a command changed anything;
- graph analysis is Python-only, and Void Maiz's C++ implementation is on offer.

**Opened:**
- Q129: is the unit a device holds a cluster as a mantle, or a cluster loaded
  out of one? The lean is one mantle, loaded by cluster.
- Q130: should Hormiga strip `_baseline` from its files? The lean is to wait
  for Core.

The research is in [clusters](/concepts/platform/clusters.md): Leiden,
hierarchical aggregation (Elmqvist & Fekete), Shneiderman's overview first, and
dynamic-frontier updates.

**The test file is not the fixture.** The bundle is in the author's own folder
and is never committed. It is made of public records and invented people.

## 0.2.3 (2026-10-26)

The author: *"push a new release"*. This is everything since 0.2.2:
- one Antfarm;
- nothing private in the repository, or in the installer that ships its OKF;
- a way in for contributors;
- issues #1 and #2;
- the 5×10^5 stress work.

`void.json`'s release block says it to users: one Antfarm, large databases,
and Report a problem. It also has four behaviour changes, the first of which
is that the Antfarm's map no longer publishes people. `change` is
`compatible`: the sync protocol is untouched, so 0.2.3 and 0.2.2 sync.

**Built:**
- **Windows installer.** Staged with `mago stage`, compiled with `makensis`.
  Staging found a Void Mago bug, fixed in Mago the same day. The OKF has
  shipped by its parts since the privacy work (`okf/index.md`, not `okf/`), and
  a file declared inside a folder was staged flat while the script still read
  it from the folder. It would also have installed it at the root. Mago now
  keeps the folder in both, and its toy family carries a file inside a folder.
  Against 0.2.2, the script differs only in the OKF's lines.
- **The APK**, version code 203, signed with the Hormiga key (certificate
  `37d0ee24…`, as 0.2.2), so it installs over it.
- **The Linux and macOS archives** are the release runners', built against Void
  Maiz `main` `5be4c3c`. That commit carries this release's fixes ported onto
  the networking it had for 0.2.2. The installer and the APK are built here
  against Void Maiz's local `ios` branch, with Void Hammer, as 0.2.2 was.

**Tests:** 59/60 (`reduce_conformance`), against both Void Maiz branches. CI's
`hormiga_golden_render` drifts on Linux and macOS, where fonts and calendar
files hash differently than on Windows. That drift predates this release: it
failed on macOS for 0.2.2 too. CI's MSVC leg still fails to link libsodium, as
before; the Windows release is built with MinGW.

**Not done:** two phones on 0.2.3, and the large-database work on a weak device.
The stress database was opened on this laptop only (scale.md).

## 0.2.3 shipped (2026-10-26)

- **Commit `9ae8124`, tag `v0.2.3`.** All three runner legs built (linux-x64,
  macos-arm64, macos-x64) against Void Maiz `main` `5be4c3c`.
- **Assets** (15, as 0.2.2): the installer `ec5febc9…` and the APK `7c5f9fd6…`,
  each with its version-free copy, `SHA256SUMS.txt`, and the runners' archives.
  The Linux archive was downloaded into the release folder before `mago feed
  --artifacts`. Its digest `3acd832e…` equals the runner's own, and both feed
  artifacts hash to what the feed says and match its `bytes`.
- **Live:** `releases/latest/download/void-updates.json` says `latest 0.2.3`, and
  the stable installer and APK URLs serve the files above.
- The intake and privacy workflows are still unpushed: the token cannot write
  workflow files.

# Opening a database aborted 0.2.3; the store becomes Void Rancho's (2026-11-02)

The author: *"theres a big glitch, when i try to open a datbase the program
crashes ... recently maiz has adopted a new library in charge of databases and
such. can you make sure to implement the stuff from void rancho?"*

**The crash, found from Windows' own record of it.** The event log had one
abort of 0.2.3, a second after a database finished opening. The exception was
`0xc0000409`, parameter 7: a fail-fast, which is what `std::terminate` becomes.
A crash dump was in the user's CrashDumps folder. With no debugger on the
machine, a small reader (minidump streams; the crashing thread's saved stack;
return addresses resolved against the binary's symbol table) gave the path:
`frame` → `draw_farm_section` → `draw_hosting_panel` → `image_host_scene` →
`v1_scene_for` → `v1_node` → `farm::json_quote` → the JSON library's
serializer throwing `type_error` (316: invalid UTF-8) → nothing catching it.

The data held no invalid UTF-8 (scanned: the bundles and the working copy,
raw bytes and lone surrogate escapes). The bytes were garbage, and the cause
was this, in `image_host_scene`:

    const farm::Graph g = farm::read(hormiga::farmhost::project_farm(core));

`farm::Node::sn` pointed into the scene `read` was given, here a temporary,
destroyed at the end of the line. Every `n.field(...)` after it read freed
memory. Usually that still held the old text, which is why the bug outlived
its commit (2026-10-19). 0.2.3's caching of projections reuses memory sooner,
and on the author's database the freed bytes were not UTF-8. It is reached
only when the Antfarm tab shows the hosting panel and the Antfarm has an image
host, a bucket or a web domain, which is why opening other databases, or the
same one on another tab, did not crash.

**The fix is the cause, not the call.** A `farm::Graph` now owns a copy of
the scene its nodes point into (`Graph::source`), so a graph read from a
temporary is safe and no caller can repeat this. `farm::json_quote` replaces
invalid bytes instead of throwing, so a bad string can no longer end the app
from a frame. `farm_smoke` reads a graph from a temporary, churns the heap,
and reads its fields. The old `read` makes that test crash (exit 139); the new
one passes.

**Void Rancho.** On 2026-10-30 the store built here on 10-27 became the
family's database library (`../VoidRancho`), and Void Maiz adopted it on
11-02: `maiz::RanchoLink` and graph analysis moving to Rancho. Hormiga now uses
it:
- `src/store/{store,json_stream,working_set,plan}` and their three tests are
  removed. They live in Rancho (`rancho::`), where its suite runs them (8/8);
- `src/platform/process_memory.hpp` is removed for `rancho/memory.hpp`;
- the program's one SQLite is Rancho's (`sqlite3` is an alias of
  `rancho_sqlite3` when Rancho is beside us);
- the `.miga` v4 bundle stays Hormiga's, now on Rancho's API: `purge` and
  `put_blob` on the packed copy, `blob` on open. It writes no SQL of its own
  against Rancho's schema;
- the bundle test, `open_probe` and the 2 GB harness run on Rancho, with the
  app's Core through `maiz::RanchoLink`.

Rancho has no public repository, so a checkout without it builds without the
store's targets, with a warning.

**What Void Mago committed on 2026-10-30 did not compile.** It took the working
tree as found, including the first step of the app's move to the store: a save
writer rewritten for a store the app did not use yet. The shipped writer is
restored. Stage 5 (the app on the store) restarts on Rancho
([store](/concepts/platform/store.md)).

**Measured on Rancho:** the stress database (5×10^5 runes) under a 512 MB cap,
planned for a 2 GB machine, opens and takes edits with a 290 MB peak and a
0.5 ms write-back per edit. Import takes 32 s, against 20 s for the code it
replaced, because Rancho also fills its typed-field and tag-source columns.
Suite: 61/62 (`reduce_conformance`, as before).

**Found, not fixed:** after an open, the Builder dispatches
`use issue-demo` every frame when the database has no such document, and the
console fills with the refusal. Minor, and older than this.


# 0.2.4: the crash fix, every public library, and the one that is not (2026-11-02)

The author: *"rancho is published, and so hormiga should be able to properly
use every library it needs to work ... then try a new release for hormiga, one
that is properly using void rancho, and other libraries correctly (if there
are libraries that can't be used correctly yet, arent public somewhere, or
idk, let void mago know in a message so it can get things sorted out)"*

**Void Rancho is required.** It is public, so CMake stops without it and says
where to clone it from, instead of building a Hormiga with another SQLite and no
store. `void.json` lists it in `requires` (`>=0.1.0`, static). CI and the
release workflow clone it.

**What CI had been failing on since 2026-10-19.** Every run on `main` was red.
There were two reasons, and neither was a code bug:
- **Void Hammer is not public.** Void Maiz's `main` carries the networking move
  (2026-11-02), so `voidmaiz/lan.hpp` forwards to `voidhammer/lan.hpp`, and
  `src/sync/peer.cpp` does not compile on a machine without a Hammer checkout.
  `void.json` called Hammer optional, which stopped being true with that merge;
  it now says it is required. The workflows clone Hammer from where its
  repository will be. Until it exists, CI warns, and a release leg stops with an
  error naming it.
- **The Windows leg used Visual Studio**, and the vendored libsodium is a
  ucrt64 GCC build (`___chkstk_ms`), as every Windows release is. The leg now
  builds with MSYS2 ucrt64 and Ninja, the toolchain the releases use.

**0.2.4 is held on Void Hammer: committed, not tagged.** Hammer blocks it twice:
- **It has no manifest.** With Hammer required, `mago stage voidhormiga`
  refuses: *"voidhormiga requires voidhammer, which has no manifest."* 0.2.3
  was staged only because the manifest called Hammer optional. Hammer vendors
  nothing of its own (it uses Void Maiz's cJSON), so its manifest would add no
  notices. The choice offered was to write Hammer's manifest, to mark Hammer
  optional again for one release, or to wait. **The author chose to wait.**
- **It has no public repository**, so the Linux and macOS runners cannot build.
  A release with only Windows and Android would have been safe: an install
  whose platform the feed does not list says so and offers nothing
  (`update.cpp`, `has_artifact`).

Void Mago is told:
`MESSAGE_FOR_VOIDMAGO_hormiga-0.2.4-and-void-hammer-is-not-public-2026-11-02.md`.
Publishing Hammer is the author's and Hammer's decision. When Hammer has both a
manifest and a public repository, 0.2.4 is tagged and every platform builds.

**Iscariot's flag #29** (`tests/vault_smoke.cpp:33`, a test value shaped like an
API key) is fixed: the value is now obviously fake and keeps the same length.
Iscariot's scan verified it. The same value is still in one old commit, which
only a history rewrite removes, and that is the author's decision.

**Void Mago's 2026-10-30 reply, consumed.** On our three 10-18 asks:
- `mago --version` is built;
- the doctor check for a sibling with no manifest is accepted, not built
  (Hammer is the live case);
- `peers.syncs_with` is accepted in principle.

Iscariot (`../VoidMago/iscariot/`) is the family-wide form of our
`lint_public.py`. Ours stays ours. Both messages are deleted.

**The token** the author provided for this release lives in a file at the
repository root that `.gitignore` lists. It is passed to one command at a time
through the environment.

`void.json`'s release block: `compatible`, no behavior changes, two adds (the
crash fix, and the database code coming from Void Rancho). The sync protocol is
untouched, so 0.2.4 and 0.2.3 sync.

**Tests:** 61/62 (`reduce_conformance`, as before); every linter.

## Void Hammer is public; 0.2.4 is unblocked (2026-11-02)

Void Mago answered (issue #1 on VoidMago, and a letter, consumed and deleted).
The author decided both blocks, and Mago did the work as Hammer:
- **Void Hammer 0.1.0** has a manifest (`runtime`; requires Void Maiz and Void
  Palabra; no vendors, so no notices) and an MIT licence.
- **It is public** (`github.com/migriv24/VoidHammer`). It has no tag, so our
  `"*"` edge takes its default branch.
- `mago doctor` now warns about a required sibling with no manifest or no
  remote: the check we asked for on 10-18.
- Iscariot's history flag #95 is the vault test value in `3ed775c`. Mago
  confirms it was never a real credential, so nothing is revoked.

Here, `void.json`'s Hammer note says Hammer is public, and both workflows clone
it as a plain required step. Every sibling on this machine was checked against
its public remote before the release builds: Core `cb692e2` (`v0.2.15`), Maiz
`34274a8`, Allomone `e4719c0`, Palabra `2da33cf`, Hammer `2962fa0` and Rancho
`abeb6ba` (`v0.1.0` + 1). All are clean and equal to `origin`.

## CI on three platforms: the last two failures, and both were real (2026-11-02)

With Void Hammer cloned, all three CI legs built for the first time since
2026-10-19. Two tests failed.

**`hormiga_bundle_test` on Linux and macOS.** POSIX reads `C:/Windows/evil.txt`
as a relative path and `..\x` as one name, so the bundle's path guard accepted
them there. Both still landed inside the working copy, so this was harmless,
but the verdict depended on where the bundle was opened, and a bundle comes from
another machine. `place()` now refuses any path with a drive colon or a
backslash, on every platform. The test adds a backslash path to the v3 case and
a drive path to the v4 case.

**`hormiga_golden_render` on all three, which earlier releases had called
"font drift".** It was not drift:
- Git Bash's `sed` drops the CR of every CRLF it reads, and Linux's and
  macOS's `sed` keep it. The golden was captured on Windows, through `sed`, so
  it held hashes of altered calendars (CRLF by their standard) and of two fonts
  whose bytes happen to contain CRLF. Linux and macOS were right. The
  normaliser is now `perl`, which keeps every byte on every platform.
- That exposed a real difference in what Hormiga publishes. `app.js` and
  `style.css` are embedded at build time from `src/render/web/`, which a Windows
  checkout gives CRLF, so a site published by a Windows build carried different
  bytes from a Linux build's. `tools/embed_asset.py` now writes LF whatever the
  checkout did.
- CI's Windows checkout gave `golden.sha256` itself CRLF, so every line
  differed. `.gitattributes` pins `*.sha256` to LF.

The recaptured golden differs from the old one in exactly the five hashes that
Linux and macOS computed. 61/61 here (`reduce_conformance` aside).

## 0.2.4 shipped (2026-11-02)

- **Commit `71e3706`, tag `v0.2.4`.** CI was green on all three platforms on
  that commit, the first green run since 2026-10-19. The tag's tagger is the
  no-reply address, unlike `v0.2.3`'s.
- **All three runner legs built** (linux-x64, macos-arm64, macos-x64) against
  the public siblings: Void Core `v0.2.15`, Void Maiz `34274a8`, Void Allomone,
  Void Palabra, Void Hammer `2962fa0` and Void Rancho. The installer and the
  APK were built here against the same commits, each checked equal to its
  `origin`.
- **Windows installer:** staged by `mago stage`, which now resolves Hammer.
  Against 0.2.3 the script differs only in Void Core 0.2.15 and in Rancho and
  Hammer joining the compiled-in list. The staged CLI reports `Void Hormiga
  0.2.4 (windows-x64)`. `3cd8b3d3…`, 16,717,282 bytes.
- **APK:** version code 204, signed with the Hormiga key (certificate
  `37d0ee24…`, as 0.2.3), so it installs over it. `86444a26…`.
- **Feed:** the Linux archive was downloaded into the release folder before
  `mago feed --artifacts`. Its digest `33b789ab…` equals the runner's own, and
  both feed artifacts hash to what the feed says and match its `bytes`.
- **Live:** 15 assets, as 0.2.3. `releases/latest/download/void-updates.json`
  says `latest 0.2.4`, and the stable installer, APK and Linux URLs serve the
  files above.

**Not done:** 0.2.4 on a phone, and the crash fix seen in a window on the
database that crashed (the test reproduces the cause).


# The frontier: a database that never finishes loading (2026-11-03)

The author: *"so there's still a big issue with hormiga, and it can't open the
stress test ... it begins to load, then ends up eating all my ram until it
crashes. I dont want this software to just completely consume a host device's
ram and resources."* And: *"from now on, les really assume we have infinately
large datasets, and we still need to traverse it all."*

**What failed is ours.** The app still opens a database as one Void Core
document. The stress database measured about 18 GB that way on 2026-10-25.
Rancho's working set opened it at 290 MB under a 512 MB cap on 2026-11-02. The
app reads only bundles through Rancho, and nothing checks the cost before an
open. The fix for this database is stage 5.

**The stress database is not the interwoven case.** Its links cluster at
Q = 0.977. The author's concern, a graph where everything links to everything,
is the premise from now on, and it is answered in
[frontier](/concepts/platform/frontier.md):
- an interwoven graph still loads in pieces, because a piece's boundary is a
  constant factor of the piece, and only the radius explodes;
- every answer is settled, growing or open (the knowledge order, certain
  answers, completeness statements);
- questions sort by locality into four classes (Gaifman), answered by the
  working set, by the store, by summaries over the cluster tree, or by passes;
- loading is a Z-set delta (DBSP);
- a loading vocabulary with a fringe of stubs and a certificate.

Two facts were checked in the siblings' code, not assumed:
- Void Core already allows a dangling edge (SPEC §3.7), so the fringe needs
  nothing from Core.
- Allomone's kernel conditions read only the subject, so its rules are exact on
  any loaded rune. A map bestowal is the one cross-rune dependency in use, and
  it needs its covering shapes loaded with the rune.

**Asked of Void Rancho** in
`MESSAGE_FOR_VOIDRANCHO_hormiga-the-frontier-2026-11-03.md`:
- the fringe, and a certificate with every selection;
- summaries per cluster node, and the covering closure;
- questions answered with a status;
- passes for recursive questions;
- two tests: an interwoven database and an endless one.

**Opened:** Q131 (nothing leaves Hormiga from an answer that is not settled)
and Q132 (refuse an open the device cannot afford, until stage 5).

**Consumed:** Rancho's reply of 2026-11-02 (`rancho-blobs-drop-and-graph-moved`):
- `remove_blob`, `clear_blobs` and `compact` exist. `clear_blobs` on the source
  before `vacuum_into` writes a copy without the pictures. Otherwise call
  `compact` after dropping.
- `cmake/voidrancho_graph.cmake` has landed, and `maiz::graph` names
  `rancho::graph`, so nothing of ours needs to change. We will move to the
  `rancho::graph::` names with stage 5.

Our message that it answered is deleted.


# Stage 5: any database opens, on Void Rancho's store (2026-11-03)

The author, on the frontier page's two questions and its vocabulary:
- *"lets implement that fix so that rancho is properly integrated"*;
- *"dont frame it as a 'palabra for loading' but we should give it its own
  name ... (bonus points if its in spanish related to these concepts)"*;
- on exports: *"we have to be able to completely traverse the database and
  encapsulate it fully in some way ... a final singualr thing (even if it would
  be petabytes in size)"*;
- on refusing an open: *"no, we should always be able to open any database ...
  i dont want a temporary bandaid, i want the issue to not exist."*

**Answered, and folded into [frontier](/concepts/platform/frontier.md):**
- **Q131.** An export is a *rodeo* of the whole store. Its output is an
  *embarque*: one manifest naming content-named *partidas*, so it is one thing
  in identity and many in storage, never a petabyte file. An output made on
  demand (*el molino*) stays possible for Void Squid.
- **Q132.** Never refuse an open. The budget decides how much of a database
  Core holds, never whether it opens. A database that does not open is a bug.
- **The vocabulary is *el lindero*:** potrero, corral, manada, lindero, mojón,
  arrear and soltar, cuenta, cabal, creciente and suelto, reseña, rodeo,
  embarque, partida, molino. It is offered to Rancho, and the author decides.

**Built** ([store](/concepts/platform/store.md) stage 5):
- `src/app/working_store.*`, the working copy as a Rancho store with a working
  set;
- the open, boot, save, save as and backup paths on it;
- the save effect as Rancho's `sync`, after the command returns. In store
  mode, Core's own `save` is not dispatched, because its `_baseline` copy and
  revision move sent every write-back to the full comparison;
- commands through `WorkingSet::dispatch`, so a write-back costs what the
  command named;
- `mint_name` and CSV import checked against the store;
- exports read the whole data mantle from the store;
- LAN sync, share and file merge wait on a partial load and say why;
- the Data tab's strip (`src/ui/store_strip.cpp`): what is held, every part
  loadable, and a search of the whole database;
- `--open <file.miga>` and a bare `.miga` path on the desktop binary;
- `HORMIGA_MACHINE_MB`, to plan as a smaller machine;
- `voidhormiga-cli store-check`.

**Measured.** The stress database (5×10^5 runes, a 310 MB v3 bundle), opened by
the app's own path (`store-check`), planned for a 2 GB machine, under
`tools/lowmem` at 1 GB:

| | |
|---|---|
| open | 39.6 s: import 29.1 s, clustering 9.4 s, plan 5 ms, the part's document 0.5 s; peak 141 MB |
| held | 9,276 of 500,000 runes |
| an edit with its write-back | 274 ms (first build: 3.3 s, every save a full comparison) |
| Save As | 5.2 s; v4, 786.6 MB, all 500,000 runes |
| restart, from the store | 3.4 s, the edit kept |
| whole process | **peak 531 MB under the 1 GB cap**, against about 18 GB before |

**The busy curtain's estimate.** In the window, the open's progress bar said
*"about 460 minutes left"* during one SQLite index build. The bar stood still,
and the smoothed rate decayed toward zero. Now nothing is said while the bar has
not moved for 3 s, and the rate is never taken as slower than the average so far
(`app/busy.cpp`).

**Not yet:**
- The v4 bundle is 2.5 times the v3 (asked of Rancho).
- Exports cost the data mantle's memory. Bounded exports need Rancho's rodeo
  and partidas.
- Sync on the store is stage 7.
- The phone's screens do not use the store yet.
- The first open of a large v3 bundle takes about 40 s.

Asked in `MESSAGE_FOR_VOIDRANCHO_hormiga-el-lindero-2026-11-03.md`.


# A discussion section, and stage 5 committed (2026-11-04)

The author: *"Something i'd also like to try and start logging is the reasons
for WHY we messed up originally, and what could improve ... This discussion
section is speculative and intentionally so."*

**Opened [discussion](/discussion/index.md).** It is the one part of the OKF
that records hypotheses rather than what exists. Each entry is one file per
event, and none is rewritten to look right later. An agent can skip it to start
working. The first entry,
[the database that would not open](/discussion/2026-11-03-the-database-that-would-not-open.md),
asks why 0.2.4 shipped as the crash fix while the stress database still
exhausted memory. The main hypothesis is that we measured Rancho's path, not
the app's. `CLAUDE.md` rule 1 now asks for an entry after a mistake.

Stage 5 ([store](/concepts/platform/store.md)) and the frontier work of
2026-11-03 are committed and pushed in this commit, unreleased.


# 0.2.5: any database opens (2026-11-04)

The author: *"this looks alright, now lets release this"*.

`void.json`'s release block: `compatible`, five adds (stage 5, the Data tab's
strip, exports from the whole database, the busy estimate, `--open`), and two
behavior changes:
- **a database too large to load whole, and any v4 file, is saved as v4.**
  0.2.4's app never opens a v4 bundle (its open reads v3 only), so the notes
  ask for every device that opens one to be updated;
- **LAN sync, share and merge wait on a partial load.**

The sync protocol is untouched, so 0.2.5 and 0.2.4 sync. Before the tag:
- CI was green on `7c07e86` on all three platforms;
- 62/62 tests passed here, with `reduce_conformance` excluded as before;
- the APK built with the store linked (version code 205, the same certificate).

## 0.2.5 shipped (2026-11-04)

- **Commit `a73bdeb`, tag `v0.2.5`.** CI was green on all three platforms, and
  all three runner legs built (linux-x64, macos-arm64, macos-x64) against the
  same siblings as 0.2.4, each checked equal to its `origin`.
- **`okf/discussion/` was missing from the installer.** `ships_beside_binary`
  lists the OKF by parts, and the new folder was not listed. The runners' archives
  copy the whole OKF, minus `reports/`, so they had it. The installer did not,
  and its index linked to a missing folder. The line is added after the tag, in
  the commit after this entry, and the installer was staged with it. Against
  0.2.4, its script differs only in that folder.
- **Windows installer:** `mago stage`, then `makensis`. The staged CLI reports
  `Void Hormiga 0.2.5 (windows-x64)`. `44522a1a…`, 17,149,388 bytes.
- **APK:** version code 205, the Hormiga key (certificate `37d0ee24…`), so it
  installs over 0.2.4. `d1b9036b…`.
- **Feed:** the Linux archive was downloaded before `mago feed --artifacts`. Its
  digest `6e0ca398…` equals the runner's own, and both feed artifacts hash to what
  the feed says and match its `bytes`.
- **Live:** 15 assets. `releases/latest/download/void-updates.json` says
  `latest 0.2.5`, and the stable installer, APK and Linux URLs serve the files
  above.

**Not done:** 0.2.5 on a phone, and an interwoven database opened through the
app ([discussion](/discussion/2026-11-03-the-database-that-would-not-open.md)).


# The connections view, bounded by what it shows (2026-11-05)

The author: *"stress test opens, but then the connections view breaks. we'll
have to rethink how we do that and open it (maybe that's a maiz thing, but
unsure). the good part is that the stress test opens! lets continue the
implementation of rancho, and the continued development of it"*

**Why it broke.** The view's repulsion compared all pairs of runes through
string-keyed maps: 3.6×10^9 steps an iteration at the 59,719 runes held. It
also reset every frame on a partial load, because a link to an unloaded rune
added a position for a name the scene did not hold.

**Rebuilt** ([connections](/concepts/sections/connections.md)), in two places:
- **Void Maiz** got `voidmaiz/overview.hpp`, built and logged there, which
  answers the author's "maybe that's a maiz thing": a tree of groups over a
  graph, a cut for what is open, a Barnes–Hut layout per connected piece, and
  packing.
- **Hormiga** got `src/domain/connections.*`, the model off the UI thread with
  links leaving the loaded part counted as mojones, and `src/ui/connections.cpp`,
  the view. A click opens a group, a right-click closes one, and at most 1,500
  bodies are on screen. A selected rune with mojones offers *load the part
  around it*.
- `hormiga_connections_smoke` checks the model: 6×10^4 runes are gathered in
  41 ms and built in 408 ms, giving 193 roots.

**The stress database through the real window** (59,719 runes held): 58,674
linked runes in 382 bodies, 6 ms frames, and a group opening on a click. Two
faults were found only that way:
- lowering Leiden's resolution fused the part into one group of 56,611, so
  merging is now under a size cap;
- global repulsion pushed 130 unlinked pieces into a far ring, so layout is now
  per component, with packing.

**Also found and fixed:** *Other parts...* called `Store::leaves`, which takes
12.4 s on the stress store. It now calls `leaf_estimates`, which returns the
same 25,998 leaves in 4 ms.

**Measured, so as not to be misread again.** The window harness's `wait`
counts frames, not milliseconds (`phone_harness.cpp`). A run that seemed to
take minutes to boot and quit was waiting 30,000 frames. The real costs, on a
restart from the stress store:

| | |
|---|---|
| `init()` | 10–14 s: the store's plan 3.5–4.8 s, the working set's attach 1.2–2.1 s, the first projection 3.1–6.4 s |
| the first frame | 11.4 s, not yet explained |
| quitting | 1.4 s, one full write-back with nothing to write (the boot's commands do not go through the working set) |

**Not a leak:** the store grew by 10 runes between the first open and the
first restart, then by none across three more boots. This is the one-time
Antfarm conversion every database gets on its first open.

**Asked of Void Rancho** (`MESSAGE_FOR_VOIDRANCHO_hormiga-the-overview-2026-11-05.md`,
local until Void Maiz's overview is pushed, because it points at that code):
- upper levels for the cluster tree, which has 23,607 top-level clusters on the
  stress database;
- per-cluster link counts (the *reseña*), so the whole database can have an
  overview;
- the costs of `leaves`, `matrix_view` and `cluster_of`, measured.

**Discussion:** [the view nobody opened](/discussion/2026-11-05-the-view-nobody-opened.md).


# 0.2.6: the connections view, on a database of any size (2026-11-13)

The author: *"lets make sure to get hormiga updated on git, and a new release
made! we've made some changes recently and i want those reflected on the mobile
and desktop side of things"*

`void.json`'s release block: `compatible`, three adds (the grouped connections
view, mojones counted with *load the part around it*, *Other parts...* at
once) and one behavior change: **with more than 400 linked runes the view
shows groups**, at most 1,500 bodies, and proximity springs only rune by rune.
The `.miga` format and the sync protocol are untouched, so 0.2.6 syncs with
0.2.5.

**Void Maiz first.** The view links Void Maiz's `voidmaiz/overview.hpp`, which
was built on 2026-11-05 and never pushed. The runners clone Void Maiz's `main`,
so it is committed and pushed in Void Maiz before this tag, together with that
repository's later `HostApp::document_io` session. Void Rancho's unpushed
2026-11-09 session (the reseña, the frontier, el rodeo) is **not** in this
release: Hormiga uses nothing from it, and its answer
(`rancho-frontier-overview-and-lindero-built-2026-11-09`) waits, unconsumed,
for the session that adopts it.

Before the tag: 64/64 tests passed here, with `reduce_conformance` excluded as
before.

**CI's Linux leg hung, twice, in `hormiga_sync_smoke`** (6 s on 0.2.5's run,
over 30 min on this one, with no test named: ctest has no default limit). Two
changes:
- **Every test now times out at 600 s**, ours and Void Maiz's built beside us
  (`hormiga_test_timeout` in `CMakeLists.txt`). That run named the test.
- **The bug was the beacon's, not the test's.** `Beacon::stop()` closed the
  socket to wake the receiving thread's `recvfrom`. Windows wakes it; Linux
  does not, so `stop()` waited for one more datagram, which a runner that
  delivers no multicast to itself never sends. Android is Linux, so a phone
  could stall the same way turning discovery off. The receiving thread now
  waits at most 200 ms in `select` and looks at `stop` again, and the socket is
  closed after both threads leave, which also ends a race on a reused
  descriptor. The test's output is unbuffered, so a killed run shows its last
  section. Nothing in the sync code had changed since 0.2.5; the runner had.

## 0.2.6 shipped (2026-11-13)

- **Commit `e0e2e9c`, tag `v0.2.6`.** CI was green on all three platforms;
  `hormiga_sync_smoke` passed on Linux in 5–7 s. Void Maiz was pushed first
  (`2575a4f`). Its own CI is green on Linux and macOS and red on MSVC, in Void
  Hammer's `radio_loopback.cpp` (`::min`/`::max` against `windows.h`), which
  this release did not touch; Hormiga's Windows build is MinGW.
- **Runners:** linux-x64 and macos-x64 built. **macos-arm64 never started:**
  GitHub retired `macos-14` (*"The configuration 'macos-14-arm64-us-default' is
  not supported"*). The fix is `macos-15` in `release.yml`, which this
  machine's token cannot push (no `workflow` scope), so it waits for the
  author. The release page says so. The feed lists no macOS, so updates are
  unaffected.
- **Windows installer:** `mago stage`, then `makensis`. Its script equals 0.2.5's
  with versions and dates masked; Void Core's DLL is byte-identical.
  `cdb5332b…`, 17,333,500 bytes.
- **APK:** version code 206, the Hormiga key (certificate `37d0ee24…`), so it
  installs over 0.2.5. `b4227d8e…`. Both were rebuilt after the beacon fix.
- **Feed:** the Linux archive was downloaded before `mago feed --artifacts`. Its
  digest `6b41e276…` equals the runner's own, and both feed artifacts hash to
  what the feed says and match its `bytes`.
- **Live:** 12 assets (0.2.5's 15, less the Apple Silicon archive, its
  version-free copy and its sums). `releases/latest/download/void-updates.json`
  says `latest 0.2.6`, and the stable installer, APK and Linux URLs serve the
  files above.

**Not done:** 0.2.6 on a phone; the connections view on a phone; Void Rancho's
2026-11-09 answer, unconsumed.


# The map builder: polygons, perimeters, several selected, and the ground (2026-11-14)

The author: *"lets start working a bit more on the UI and UX of the map builder
in hormiga"*, in six items: polygon areas; perimeters (*"computationally they
are the same ... i just want an outline ... a bit like a dashed line"*);
shift-selecting several and acting on them; snapping, abstracted (*"for google
maps based maps ... 'snap to street' ... for grocery store maps ... maybe it's
literally just a grid"*), with paths that follow the roads; loading bars for
whatever is generated; and *Generate perimeter* around selected areas, built on
the ground under the map. And: *"if this isn't possible, that should be decided
first."*

**Decided first: snapping to streets is possible from street data, never from
the tiles.** The base map is raster tiles, pictures of streets. QGIS's tracing
tool, which is exactly the author's "path that uses the road geometries", works
only on vector features. The vector data is OpenStreetMap's, published as
regional `.osm.pbf` extracts under the ODbL. Asked how a person gets it, **the
author chose: import a file** (over a one-time download, or both). The design is
[the ground](/concepts/sections/gis/ground.md): one graph per canvas (streets on
Earth, the grid on a plan) and five operations on it (snap, trace, polygons that
follow streets, blocks as the graph's faces with bridges and tunnels left out,
perimeters as the union of the blocks a hull meets), each bounded by area,
behind a bar when long. Research in [research](/concepts/sections/gis/research.md)
"The ground".

**Built** ([territory](/concepts/sections/gis/territory.md), "Polygons and
perimeters"):
- `gis/polygon.hpp`: rings, even-odd containment, distance to an outline, area,
  the convex hull and a padded hull, dashes that keep their pace round corners,
  and grid snapping. `domain/shape_geom.hpp`: a shape's kind, style and ring, and
  `vertex_commands`, the one writer of `pts` with its box.
- **Polygons** (`kind = polygon`, `pts`, the box kept in `geo1`/`geo2` so a
  box-only reader is still right): a fourth tool; corner handles, edge handles
  that add a corner, right-click to remove one, drag inside to move.
- **Perimeters** (`style = perimeter`, any kind): dashed, unfilled, hit on the
  border only, giving exactly what an area gives. A toggle sets what the tools
  draw.
- **Several selected**: shift-click toggles a shape; a shift-drag adds markers
  and whole shapes; a right-click on the selection opens its menu (generate a
  perimeter, perimeters or areas, colour all, delete the shapes).
- ***Generate perimeter***: a padded convex hull, eight steps round each point
  (14 vertices around two shapes), named "Around A, B". The ground's version
  will follow streets and run behind the busy bar; this one takes microseconds,
  so it shows none.
- **Snap** (off by default): a plan's grid, for corners, vertices and handles.
  On Earth the magnet is disabled and says street data is needed.
- **Every surface**: the desktop canvas and the phone share `draw_map_shape`
  and `map_shape_hit`; the PNG fills polygons by the same test and dashes
  perimeters with the same segments; the website publishes `p` (vertices) and
  `pm` (perimeter) and draws them with `setLineDash([9,6])`.
- **The right button stopped pressing**: every press handler on the canvas read
  a right press as a left one ([discussion](/discussion/2026-11-14-the-button-that-pressed-twice.md)).
- The window harness gained `shift down|up` and `key escape|backspace`.
- **Split:** the polygon tool, a polygon's handles, *Generate perimeter* and the
  multi-selection menu are `ui/map_shapes.cpp`, called from `draw_map_section`
  with a `MapFrame` (`ui/map_shapes.hpp`): what the frame knows. `ui/map.cpp`
  stays within its budget (1,885 of 1,950); `app.hpp` (1,338) and
  `render/site.cpp` (2,335) were raised by what this added, with the reasons in
  `tools/find_long.py`.

**Measured in the window** (harness scripts on a 40 × 24 m floor): a polygon
drawn with snap on stored `2,24;2,36;10,36;10,27` from clicks a few tenths of a
metre off the grid; a concave L fills correctly; two shapes shift-selected
reach the multi-selection menu; *Generate perimeter* drew one outline round two
shapes that do not touch; a click on a marker inside a perimeter selected the
marker. The PNG export drew an L polygon, a dashed polygon perimeter and a
dashed rectangle perimeter on Earth.

**Tests:** `gis_smoke` 12 new checks (an L's notch is outside it, the hull, the
padded hull's margin, dash totals, a ring's round trip, snapping);
`spine_smoke` dispatches a polygon through Core (its `;`-separated `pts`
survives), and an L area and an L perimeter give the same tags, and nothing to
the notch. The golden render's `app.js` hash was re-captured (the website's
shape drawing changed on purpose; every other output byte-identical). 64/64.

**Not done:** the website's polygons seen in a browser (`app.js` parses; not
rendered); drawing a polygon on the phone; everything on the ground past the
plan's grid snap (Q131, Q132).


# The map builder, second round: grade, one generation system, paths, and roads (2026-11-14, later)

The author, in one message:
- *"bottom most street wins for drawing ... there's often highways and freeways
  that go over while neighborhoods. We want to use the bottom most layer of
  things as our baseline"*, then, at once: *"when I said 'bottom wins' for layers
  I was referring to the 3D aspect of roads ... They were not related to our
  layer system ... We shouldn't mix up terminologies here."*
- *Generate perimeter* looked at again so it generalizes, with *Generate path*
  through selected points in the order selected: *"the modules and code that
  create this SHOULD work for both."*
- the web export left alone with a note; Q131 and Q132 answered; how paths fit
  Void Core and how they *"interact"*; and road design documented with real
  places as edge cases and tests.

**Words and the ruling.** Asked, the author chose **grade** (grade-separated,
at-grade) for the vertical order of roads, so *layer* only ever means a drawing
layer, and **the lowest surface grade wins**: tunnels are below the surface and
never bound blocks, though a path may go through one (the literal "lowest"
would have cut downtown Boston's blocks along the I-93 tunnel).
OpenStreetMap's `layer` is relative (it orders two features only where they
cross), so grades are compared per crossing. [Roads](/concepts/sections/gis/roads.md)
documents the data, the ruling, fourteen edge cases and nine test places, each
chosen for what it breaks.

**One generation system** ([generation](/concepts/sections/gis/generation.md)),
`gis/generate.hpp`: seeds (what was selected, in order: points or areas), a
ground (`snap`, `trace`, `cover`, `cover_cost`; free space and a plan's grid
today, streets later) and generators composed of them: `perimeter` (the cover
of a padded hull), `path` (traced legs through the stops in order), `loop`. A
plan's grid is now a full ground: a path is a staircase along its lines, a
perimeter is whole cells with holes filled (`cells_outline`). The ground
follows snap.

**Stored the Void Core way** (`domain/generated.hpp`): vertices and box, so it
never needs the ground again, plus a recipe: `made_by`, `ground`, and a link to
each seed, `stop-N` for a path (the order in the relation's label: a weight is
a magnitude, a place in a sequence is not) and `around` for a perimeter.
Links, not a field of names, because names follow titles and Core repoints
links on a rename and drops them on a removal. *Regenerate* reads the recipe
back and runs it again. `map generate` compiles through the same code headless.
Generation is split into `prepare` (reads the database), `make` (pure, may run
on a worker) and `finish`, so long work goes behind the busy bar (past 200,000
units of a ground's work).

**Interactions** ([interactions](/concepts/sections/gis/interactions.md)),
`gis/relate.hpp`: distance, proper crossings, the length two lines run
together, containment; named with the OGC/DE-9IM words. Derived on demand,
never stored, and not Core bindings (nothing should *happen* because two paths
cross; and a binding per pair would be quadratic). A path gives its tags to
what lies within its `reach` and meets the shapes and paths it touches.

**Paths on the canvas:** a `path` kind, drawn as a line on the desktop, the
phone and the PNG, edited by its points (no closing edge; it keeps two); a box
selection joins nearest-first so its order means something.

**Q131 answered:** the `.miga` keeps a **ground ledger** (sources: file,
provider, address, date, hash; chunks with their use; the preload set) while
the tiles stay a rebuildable cache; counts are config tier, written at save.
**Q132 answered:** credit OpenStreetMap everywhere; the PNG now stamps it on
every Earth picture. **Web export:** paths are left out of the website's map,
and the Actions panel says *"Complex features of the map are currently
unsupported for web export."* New: Q133 (a path through an area: centre or
edge), Q134 (should a generated shape follow its seeds).

**Found on the way:** `domain/naming.hpp` used `temper::` without including it,
relying on whoever included it first; it includes it now.

**Measured in the window:** three markers shift-selected on the test floor with
snap on, *Generate path through them*: the path stepped along the grid
(`5,6;5,26;19,26;19,32;16,32`), linked `stop-1` apples, `stop-2` milk, `stop-3`
bread, in one batch, and showed point handles on its open edges only.

**Tests:** `gis_smoke` 17 more (free and grid paths, a loop, perimeters on both
grounds, `cover_cost`, a ring of cells with its hole filled, crossings, a shared
run, near, within and contains, metres per degree); `spine_smoke` a path made
by `map generate` through Core, its recipe read back in the order chosen,
regenerated after a stop moved, and its reach giving a tag 14 m away and not a
kilometre away.

**Not done:** streets (the importer, the ledger, the test extracts), Allomone's
relation predicates, a loop on the menu, and anything on the website.


# GitHub issues read; capabilities declared on node kinds (2026-11-14, evening)

The author: *"let's read some submitted issues from our GitHub page, and begin
work there."* Three open issues, all from one client:

- **#1** (opening a large database froze the window) and **#2** (a database two
  orders of magnitude past the documented scale: values on edges, the Data tab,
  determinate progress, a stale comment) were worked on 2026-10-24 to 25 and
  shipped in 0.2.3: open and save on a worker with a determinate bar, the Data
  tab drawn O(visible), the bundle five times faster, the measures
  investigation, the comment corrected. Never answered on GitHub. Replies are
  drafted for the author to approve; nothing is posted. Still synchronous from
  #1: *New database*, joining a shared database, publishing.
- **#3** (filed today): run the stock application with a whole workflow (a
  catalogue, a queue of scanned barcodes, a label printer) carried in one
  `.miga`, across four layers. The author chose to start with Hormiga's own:
  capabilities as data.

**Built** ([capabilities](/concepts/platform/antfarm/capabilities.md), "Built"):
decision A5, leaned in the redesign and never built. Every v2 kind carries an
`answers` list (what it does when asked, what it needs, what leaves the
device, whether it waits for a publish), registered with its glyph as
`hints.answers`; a catalogue of seven questions (`host-file`, `publish-site`,
`keep-copy`, `import-rows`, `send-newsletter`, `lookup-product`,
`print-label`); two **planned** kinds named for #3 (*Product lookup*, *Label
printer*), placeable and configurable, with no code answering them yet;
`farm kinds --answers <cap>` and `farm capabilities`. `farm_smoke` checks them.

**Corrected:** the capabilities page claimed glyph declarations travel in the
state document, so a `.miga` would carry what its Antfarm can answer. Measured:
the Antfarm's kinds are *registered* by the binary and not stored in the file;
only a database's own *declared* kinds travel, and a declaration shadows a
registration (Void Core, glyph.md), so declaring built-ins into files would let
an old file override a newer Hormiga. What travels is the nodes and their
settings, which is what #3 asks for.

**For the author:** Q135 (a step that changes the database: Allomone stays
derive-only and *proposes*, lean), Q136 (a window as data: a `panel` rune in
Hormiga first, lean), Q137 (ship the label printer and the product lookup in
the stock binary, lean yes).

**Also:** the client's handle is now in the local private-terms list, which the
October work had not done.


# The application as data: the shell, screens, and devices (2026-11-15)

The author, after reading issue #3's plan: *"the hormiga application itself, the
layout of the tabs, the tabs it has, etc, should be able to be modifiable. New
tabs and functionalities should be modifiable and those modifications should be
able to store themselves in a miga file. It's not just the database that's
being loaded anymore, but the configuration of the application itself."* And:
*"We shouldn't have specific stuff for printers or label printers ... give
clients the tools to implement the functionality themselves ... hardware
communication should be what we offer ... Drivers, connecting to other
devices, and sending data somewhere to do an action (like printing), would be
something for the ant farm as well."* No GitHub replies: *"just build something
good, quality, and working."*

**Asked and decided:** new tabs are a **Builder document kind, `screen`**
(over a separate tab editor or data only), and the **database carries a
default layout while a person's arrangement stays theirs** until they save it
to the database. Design: [the application as data](/concepts/platform/shell.md).

**Removed:** the planned *Product lookup* and *Label printer* kinds and their
two capabilities, added the day before for issue #3 (Q137 answered: no).

**Built:**
- **The shell** (`domain/shell.hpp`, `app/shell_app.cpp`): `shell.tabs` (order,
  which start closed, a screen's title), `shell.layout` (ImGui's docking text,
  windows and docking sections only) and `shell.id`, all config, so they travel
  in the `.miga`. A built-in tab can be reordered or start closed, never
  removed. A device applies a database's default once per `shell.id`, recorded
  in a section of its own `imgui.ini` (a settings handler), decided only after
  the first frame has read that file, and loaded between frames. The dock
  seeds in the database's tab order, and reseeds when `shell move` runs or a
  database with an order but no saved layout first opens here. *Windows > Save
  this layout to the database* and *Use the database's layout*; `shell`,
  `shell move|hide|show|title`, `shell save-layout`, `shell use-layout`.
- **Screens** (`ui/screens.cpp`): a document whose `document` rune says
  `kind: screen` is drawn live as a dockable tab named by its title.
  `ui_list` (the one search grammar, columns, a clipper), `ui_form` (the
  selection's fields, each edit a `set`), `ui_input` (Enter runs its action
  with `{{input}}` and keeps focus for the next scan) and `ui_button` (shows its
  lines on hover) are Builder blocks under *Screen*. Content blocks draw as
  text; anything else says it is not shown in a tab yet.
- **Actions** (`domain/actions.hpp`): console lines with `{{input}}`,
  `{{selected}}`, `{{selected.<field>}}`, `{{new}}`, `{{today}}`. A value is
  always one argument quoted by Void Core's rule (`maiz::arg`); a name goes in
  bare only when command-safe; an unknown or unfillable placeholder refuses the
  whole action. Commands run in the data mantle as one batch; verb lines run as
  verbs.
- **Devices** (`platform/device_link.*`): the Antfarm's `device` kind (TCP;
  address, port, line ending, a Void Hammer model, placement) answers
  `send-to-device`; `effect send <node> <text>` queues the bytes, moved once a
  frame through Void Hammer's non-blocking `Tcp` (by Void Maiz's forwarding
  header), with a report and anything the device answered.
- Screens are kept out of what publishes: the conversion of the old Antfarm
  format, the seed's choice of a website, and Allomone's `published`.

**Found on the way:** `domain/generated.hpp` (2026-11-14) quoted a label with
backslash escapes inside double quotes; Void Core's tokenizer has none there,
so a label with a quote would have been stored wrong. It and every new
command now use `maiz::arg`, the one rule (SPEC §6.1).

**Measured in the window:** a screen built by commands appeared as a tab; typing
*Ana O'Brien* made the contact in one batch; selecting her filled the form;
editing the email wrote it; *Mark done* tagged her and not Ben; a button running
`effect send printer {{selected.display_name}}` against a device node at a
local stand-in listener delivered exactly `Ben\r\n` and reported *"sent 5 bytes
to 127.0.0.1:9911; it answered: OK"*.

**Two devices, one database:** on the first, `shell move screen:counter 1`,
`shell hide notes`, `shell save-layout`; the database opened on a second (a
folder with no `imgui.ini`) arrived with Counter first and Notes closed, and the
second device recorded the layout's id in its own `imgui.ini`, so its own
rearranging is kept. **Two things found doing it:** ImGui orders a rebuilt tab
bar by each window's `DockOrder`, and `DockBuilderDockWindow` resets it, so the
database's order is written after docking; and `config set` keeps its argument
as text, so a value written as a JSON string comes back wrapped twice and is
unwrapped on reading (the layout must stay one command line).

**Tests:** `screen_smoke` (an action's values through a real Void Core: quotes,
an apostrophe, a backslash and a newline followed by `rm ana`, stored exactly
and nothing else ran; the refusals; the shell's tabs and their round trip),
`device_smoke` (a loopback device received exactly the bytes and answered; a
dead port fails plainly), `farm_smoke` (`device` answers `send-to-device`).
`app.hpp`'s budget rose by the entry points (`tools/find_long.py`).

**Not done:** screens on the phone; `ask` over HTTP mapped onto fields; UDP,
Bluetooth LE and serial; device names looked up; a Hammer model filling a
node's port; `ui_list` over the store rather than what is loaded.


# 0.2.7: polygons and paths on the map, and tabs a database can shape (2026-11-17)

The author: *"commit and publish"*, after the map builder (2026-11-14) and the
application as data (2026-11-15).

`void.json`'s release block: `compatible`, seven adds (polygons and dashed
perimeters, several shapes selected, snap to grid, generate perimeter / path
with progress, a database's tabs and layout, Screen documents as tabs, Device
nodes) and one behavior change: **a polygon or path opened in 0.2.6 or earlier
is drawn as its bounding box** (its `geo1`/`geo2`,
[generation](/concepts/sections/gis/generation.md)), and a Screen document is an
ordinary document there. Nothing is lost; the `.miga` format and the sync
protocol are otherwise untouched, so 0.2.7 syncs with 0.2.6.

Every sibling was already pushed (Void Maiz, Void Palabra, Void Core, Void
Hammer, Void Allomone at `origin/main`), so nothing goes upstream first.
`mago doctor`'s one error and three warnings are in other projects.

## 0.2.7 shipped (2026-11-17)

- **Commits `b5ab46e` (the work) and `9caf131` (the version), tag `v0.2.7`.**
  66/66 tests passed here at 0.2.7, `reduce_conformance` excluded as before.
  CI passed on Windows and Linux. **Its macOS job never ran:** *"The job was
  not acquired by Runner of type hosted even after multiple attempts"*, with
  GitHub's notice of capacity limits on macOS arm64 runners. That is not a test
  result.
- **Runners:** linux-x64 and macos-x64 built. macos-arm64 was cancelled again on
  the retired `macos-14` image (0.2.6 shipped); the `macos-15` edit still waits
  for a token with `workflow` scope.
- **Windows installer:** `mago stage`, then `makensis`. Its script equals 0.2.6's
  with versions and dates masked; Void Core's DLL is byte-identical.
  `25b63e07…`, 17,619,756 bytes. The staged CLI reports `Void Hormiga 0.2.7`.
- **APK:** version code 207, the Hormiga key (certificate `37d0ee24…`), so it
  installs over 0.2.6. `f42f998d…`.
- **Feed:** the Linux archive was downloaded before `mago feed --artifacts`. Its
  digest `1c7413bd…` equals the runner's own, and both feed artifacts hash to
  what the feed says and match its `bytes`.
- **Live:** 12 assets, as in 0.2.6. `releases/latest/download/void-updates.json`
  says `latest 0.2.7`, and the stable installer, APK and Linux URLs serve the
  files above.

**Not done:** 0.2.7 on a phone; screens on the phone; a database's layout
applied on a second real machine (it was checked on two folders of this one).


# Shapes of real size: the inspector freeze, several rings, ~1 cm positions (2026-11-17)

The author opened a database with imported administrative boundaries in 0.2.7:
*"when i went to the inspector, the program [froze]"*, and asked whether the
vertex count was the cause, whether snapping, curves or more stored information
would help, and allowed new systems to be built and the imported data rewritten
in them as a test. Nothing about the data or its owner is recorded here (the
report stays beside the database).

**Measured first** (window harness, `HORMIGA_FRAME_TIMING`, `perf`): Data 6 ms a
frame, the map 54 ms, the map's Inspector on one selected shape 900 ms. The
vertex count was not the problem; recomputing per frame what changes only with
the data was. See the [discussion](/discussion/2026-11-17-the-boundary-that-froze-the-inspector.md).

- **Parsed once per change:** `shape::geometry` (`domain/shape_geom.hpp`).
- **Asked once per change:** `bestow::receivers_memo`, `covering_memo`; an
  overlap test reads each region once (`bestow::Region`).
- **Triangulated once:** `gis::triangulate` (ear clipping on a linked ring),
  `gis::triangulate_rings` (holes bridged to their outline, as earcut does); the
  desktop and phone write the triangles straight to the draw list.
- **Drawn to the pixel:** off-screen shapes skipped, outlines and vertex
  handles thinned (10 px between corner handles, 24 px edges for add-a-corner).
- **Several rings:** a polygon's `rings` field (holes and detached parts,
  `pts|pts`), read with `pts` by the even-odd rule, drawn, hit, contained,
  exported to the PNG (now a row-by-row fill) and to the website (further
  subpaths). `pts` stays the main outline, which an older Hormiga draws.
  [territory](/concepts/sections/gis/territory.md).
- **Positions at ~1 cm:** `format_geo` wrote `%.7g` (four decimals at a
  three-digit longitude); it now writes seven decimals, and the seven
  hand-written `%.7g` formats call it.
- **A counter-clockwise polygon** filled its notches through ImGui's fill; the
  fallback orients a ring before filling, and stored polygons use their own
  triangles.

Measured after, on the same database, idle machine: the map 54 → 6 ms, the
Inspector 900 → 8.5 ms. Re-imported with `rings` (beside the database, by its
own Lens), each boundary is one shape; map 10 ms, Inspector 10.5 ms.

The author's other ideas: **snapping** reduces the corners a person draws, not
those an import brings; **curves** do not fit boundaries made of straight
survey lines; **more stored information** turned out to be the right one (the
rings).

Tests: `gis_smoke` (triangles of an L both ways and of a keyhole, seven
decimals at any longitude), `spine_smoke` (the memo sees an edit, the memos
answer what the scans do). 66/66. `site.cpp`'s budget rose by five lines for
the rings (`tools/find_long.py`). Golden: `app.js` only.

Found and not fixed: **`gis_smoke` takes ~72 s** on its own, already so at
0.2.7 (measured from a worktree at `02f9938`).

**Not done:** a GeoJSON importer in Hormiga; a shape of 10^5 corners (its
triangles are cut on the frame's thread); the web export's rings are untested
in a browser; dragging a whole multi-ring shape hides its other rings while the
drag lasts.


# 0.3.0: large map shapes stay fast, and shapes with holes and parts (2026-11-17)

The author: *"now please bump the version (minor change), commit, push, and
release"*. A minor version: `rings` is a new field in the `.miga`'s map shapes.

`void.json`'s release block: `compatible`, six adds (the freeze fixed, holes
and separate parts, thinned handles, the faster PNG, positions at ~1 cm, the
counter-clockwise fill) and one behavior change: **a shape with `rings`, opened
in 0.2.7 or earlier, shows only its main outline**; its other rings stay in the
file. The sync protocol is untouched, so 0.3.0 syncs with 0.2.7. Every sibling
was already pushed.

## 0.3.0 shipped (2026-11-17)

- **Commits `4b0ae93` (the work) and `597ee1c` (the version), tag `v0.3.0`.**
  66/66 tests passed here at 0.3.0, `reduce_conformance` excluded as before.
  CI passed on Windows, Linux **and macOS** (its job ran this time).
- **Runners:** linux-x64 and macos-x64 built; macos-arm64 cancelled again on the
  retired `macos-14` image (the `macos-15` edit still waits for a token with
  `workflow` scope).
- **Windows installer:** `mago stage`, then `makensis`. Its script equals 0.2.7's
  with versions and dates masked; Void Core's DLL is byte-identical.
  `3a2231d2…`, 17,664,571 bytes. The staged CLI reports `Void Hormiga 0.3.0`.
- **APK:** version code 300, the Hormiga key (certificate `37d0ee24…`), so it
  installs over 0.2.7. `7b7b08d6…`.
- **Feed:** the Linux archive was downloaded before `mago feed --artifacts`; its
  digest `44e8444e…` equals the runner's own, and both feed artifacts hash to
  what the feed says and match its `bytes`. (A first `mago feed` run from the
  wrong folder wrote an empty feed; it was re-run before upload. Run it from
  Void Mago's root.)
- **Live:** 12 assets. `releases/latest/download/void-updates.json` says
  `latest 0.3.0`, and the stable installer, APK and Linux URLs serve the files
  above.
- **A stray `members.json`** (this machine's own member record) appeared at the
  repository root during the 0.3.0 test run. It was not committed and was moved
  out; what wrote it is not known yet.

**Not done:** 0.3.0 on a phone; a GeoJSON importer; `gis_smoke`'s 72 s.


# Every list selects the same way, and the application as a program (2026-11-17)

The author: *"in the overview tab for the map, i should be able to shift select
multiple things. or ctrl select individual things and such. UI/UX features like
that should just come with any sort of list view that exists ... build systems
such that they are in every list thing ... we should definitely have some rules
and lines to hold ... we need to consider how UI changes effect the MOBILE app
... it comes down to our programming language of allomone ... What even ARE its
scripts? what does allomone need to work on to really work?"*

**Built (phase 0 of the plan below):**

- **The contract is Void Maiz's** (`../VoidMaiz/okf/concepts/conventions.md`,
  recorded in its log): `maiz::ListSelect` over ImGui's multi-select, and the
  model rule `voidmaiz/select.hpp`. Tested there headless, clicks included.
- **Every selection list in Hormiga is on it** ([conventions](/concepts/platform/conventions.md)):
  the Data list and cards, the map's Overview (one order across its groups),
  Notes, the calendar's day list and Upcoming, the Antfarm's connections, and a
  screen's `ui_list`. Delete deletes the selection as one batch
  (`delete_selected_on_key`); several selected show one shared panel
  (`draw_many_selected`: how many, which, tag all, delete all) in Data, the
  map's and the calendar's inspectors.
- **Screens keep the contract with no setting**, and a button whose action
  names `{{selected}}` runs once per selected rune in one batch.
- **Canvases:** Ctrl is Shift on the map; the middle button pans the map and
  the connections view; the connections view clears on a click on nothing and on
  Escape, and Ctrl/Shift toggles a node.
- **A line held:** Settings can never be hidden (`shell hide settings` is
  refused, and a stored list that hides it is overruled), so there is always a
  way back.
- **The harness** takes `ctrl down|up` and `key delete|a`.

**Found:** the Data list's rows were a selectable with the picture and name laid
over it as items (`AllowOverlap`). Such a selectable is pressed only if it was
hovered the frame before, which a tap never is, so on a touch screen (and in the
harness) the converted row never selected. Each row is now one plain
selectable with its contents painted on it.

**Checked in the window:** a fresh database with six contacts: a click selected
one; Shift+click four, with the shared panel; Ctrl+click took one away; a click
on empty space cleared; Ctrl+A selected six; Escape cleared; Delete removed five
as one batch and one undo brought all five back. The map's Overview: a click,
Shift+click across three, Ctrl+click adding a fourth, Ctrl+click removing one,
and the Inspector showing the three with the map's own actions.

**Investigated:** [the application as a program](/concepts/platform/app-as-program.md):
the lines a database cannot move (interaction, commands, built-in tabs, privacy,
capabilities, quoting, a phone form for every component, per-person
arrangement); every component's phone renderer, and editing from both at once;
what an Allomone script is today (a rune, a set of rules, derive-only) and what
it should become (rules, *views*, *plans*); plans as the write path (derived so
the dry run is free, shown, scoped, budgeted, one batch, tested, never feeding
each other until the effect graph allows, never writing scripts); Allomone as
the language of every Void application, with Voidscript as the mechanism and a
domain library per host; and what Allomone needs (plans, aggregates, name-to-id
references, host context predicates, bounded evaluation, errors, tests as data).
Phases 1–5 and Q138–Q141 (Q135 annotated). The asks to Void Allomone are
drafted locally (`MESSAGE_FOR_VOIDALLOMONE_hormiga-plans-views-and-the-app-as-a-program-2026-11-17.md`),
not posted.

**Not done:** arrow-key navigation (needs ImGui keyboard navigation); the
phone's long-press selection; screens on the phone (phase 1); a choice of what
the wheel does on a node canvas (Q138).


# Void Allomone 0.1.1 adopted: ties are called ties (2026-11-18)

The author: *"allomone has updated, you should update accordingly."* Void
Allomone 0.1.1 (2026-11-17, `2a0a8e3`) corrected the merge's accounts: a tie
decided by content order says `tiebreak` (it said `strength`, or `agreement`
under `Any`), recency across maps is order-free, a lone `Tally` source is
`arithmetic`, and conformance vectors pin it. No derived value changed. Its log
names our gap: *"`explain()` sends `tiebreak` to its default branch ... a
`tiebreak` branch is theirs to add."*

- `explain()` has the branch; the Allomone tab lists ties under *Decided by a
  tie* with *keep this*; `allomone_smoke` §10b pins it; `void.json` requires
  `>=0.1.1` ([adoption](/concepts/allomone/adoption.md), "Void Allomone 0.1.1").
- Nothing else here reads `settled_by`, verdicts or the interaction graph's
  outcomes (checked in Hormiga and Void Maiz).
- Our answer to its VA4 (keep a within-source tie a labelled tie, not ⊤) is
  added to the drafted message
  (`MESSAGE_FOR_VOIDALLOMONE_hormiga-plans-views-and-the-app-as-a-program-2026-11-17.md`),
  still not posted.


# The .miga is in charge: the working copy is its cache (2026-11-18)

The author, on finding a `demo-org.json` beside every database: *"i would want the
miga to be the main thing people are opening. we can keep json stuff for loading
purposes ... the miga file is what will be shared and moved around ... If for some
reason the json file gets deleted, oh well ... this structure on how files are
stored and what is really in charge belongs to void rancho to set a foundation
first. so i give you permission to edit void rancho, and then continue
development."*

**Found first:** the working copy was the folder the app was STARTED in
(`base_dir = current_path()`), shared by every database: a double-clicked `.miga`
was unpacked there, beside whatever else was in it; every start loaded that
folder's state and then opened the default database over it; edits reached the
`.miga` only on *Save database*; and `org.miga` beside it was the credentials
vault, not a database.

**Void Rancho, first** (its log, 2026-11-18): [authority](/concepts/platform/miga-format.md)
as a concept (four kinds of file, seven rules) and `rancho/authority.hpp`
(per-user cache and keepsake roots, a cache per authority FILE found by an index,
a note saying how cache and file stand, Save As by reassigning). Six promises
tested; Rancho 12/12. It answers Rancho's open questions 16 and 17.

**Hormiga, adopting it** (`app/working_copy.cpp`;
[the format](/concepts/platform/miga-format.md), "The authority"):
- a `.miga` is worked on in its own cache, chosen before init, so init loads it
  and nothing is opened twice; a new or stale cache is filled from the file; a
  cache holding last session's unsaved edits is used, and says so;
- File > Open switches cache (the lock, the SQLite mirror, the store and the
  saver let go and are taken again); leaving a database keeps its edits in its
  cache; a database with no file is packed into the backups when left;
- Ctrl+S and File > Save write the `.miga`; closing writes it when it has
  changes; Save As makes the cache the new file's; edits during a background
  save keep the cache marked ahead;
- the title names the `.miga`;
- credentials and backups are keepsakes (`rancho::keep_root`); exports go beside
  the `.miga`; a relative `paths.<name>` is relative to the `.miga`'s folder;
- the first start keeps an older launch-folder working copy among the backups,
  takes its `.miga` as the default, and copies the old vault;
- `--state`, the phone and a scripted run naming no `.miga` are unchanged.

**Checked in the window**, with the cache and keepsake roots in a scratch folder:
opened, two contacts added, closed: only the `.miga` beside the `.miga`, holding
both; the cache `current`; a backup kept. Reopened from the cache; then with the
cache deleted, from the `.miga`: both there each time. 67/67 here (the budget of
`app.hpp` raised by four lines, `tools/find_long.py`).

**Consumed:** Void Rancho's *the deed* (2026-11-06). Its two questions: *is
`.miga` v4 a bale?* Yes: Hormiga's bale, and its database's authority, in its own
form; a Rancho bale form would be offered, not imposed. *Whose id?* The `.miga`
carries it (`sync.database`); a cache records it and is keyed by the file. Both
answers are now Rancho's open questions 16 and 17. Its news (the deed, mantles by
id, expectations) needed nothing of us. Folded here and deleted.

**Not done:** `imgui.ini` still in the launch folder; the phone and the CLI on
caches; relative pointers written after an open; a merge for a diverged cache;
the start with no database not yet run in the harness.


# Small things, before 0.4.0 (2026-11-18)

The author: *"find some other things to fix up, then bump version, push, and
release (dont waste a new release, find several small things you can do to give
this new release some weight."*

- **A path's reach took seconds; `gis_smoke` took 72 s.** `gis::shared_length`
  sampled every segment every `tol`, and every caller passes 1e-9: L / 1e-9
  samples, past an int's range, each tested against every segment of the other
  shape. It ran wherever a path's reach is tested (`domain/bestow.hpp`) and in
  the test of an area containing a line (20 s alone). Capped at 2,048 samples a
  segment: right to 1/2,048 of each. `gis_smoke` 72 s → 0.06 s; the suite 80 s
  → 45 s.
- **A `.miga` without its data mantle, or its default document,** opened onto
  "no such mantle" errors in every tab. It gets empty ones at open and at start
  (`adopt_core`, `init`), as an older database gets its Allomone mantle.
- **The window layout (`imgui.ini`) was written to whatever folder the app
  started in.** In cache mode it is a keepsake (`rancho::keep_root`); one in the
  launch folder is carried over once.
- **"saved demo-org.json"** was still said on every save: the cache's name, the
  one thing a person should not meet. A cache is now written without a word; the
  `.miga`'s save says so.
- **Projected every frame, now once per change:** the Notes tab projected the
  whole Antfarm to read one setting (~5 ms a frame on a large database, the same
  cost `share_settings_now` was written to remove in 2026-10), and three
  Allomone panes projected the rules mantle (one cached helper,
  `allo_scene_now`).
- **The harness** takes `key s` (with `ctrl down`: save).

**Checked in the window** (scratch cache and keepsake folders): a `.miga` with
no data mantle opened with no errors; a contact added and Ctrl+S: one toast, the
`.miga`'s; `imgui.ini` and `credentials.vault` among the keepsakes, nothing in
the launch folder but the harness's own files, nothing beside the `.miga` but
it. 67/67.


# 0.4.0: the .miga is the file you work in, and every list selects the same way (2026-11-18)

A minor version: how every database is opened and saved changed (the working
copy is a cache of the `.miga`), with the list contract, Allomone 0.1.1's ties,
the line that keeps Settings visible, and the small fixes above. `void.json`'s
release block: `compatible` (the `.miga` format and the sync protocol are
unchanged), eleven adds, two behavior changes (saving means the `.miga`; the
working files moved). Released with Void Maiz (`ListSelect`) and Void Rancho
(`rancho/authority.hpp`) pushed first: the runners clone both.

## 0.4.0 shipped (2026-11-18)

- **Commits `48bd36e` (the work) and `46b6007` (the version), tag `v0.4.0`.**
  Void Maiz (`423f8f5`, ListSelect) and Void Rancho (`c73524f`, authority, with
  its working tree as found since 2026-11-03; `.github/` left out, which this
  machine's token cannot push) were pushed first. 67/67 here.
- **Caught before shipping:** the first installer staged the 0.3.0 binaries
  (the version was bumped in `CMakeLists.txt` without a rebuild; the staged CLI
  said `Void Hormiga 0.3.0`). Rebuilt, restaged and recompiled; both binaries
  inside report 0.4.0. **Check the staged CLI's version every release.**
- **CI:** Windows and Linux passed; macOS failed in Void Maiz's `select_smoke`,
  because ImGui's macOS behaviour makes the contract's Ctrl the Cmd key. The test
  now asks for the same keys everywhere (Void Maiz `10d76a2`); the app was right.
- **Runners:** linux-x64 and macos-x64 built; macos-arm64 cancelled (the retired
  `macos-14` image, unchanged).
- **Windows installer:** `fdb590ab…`, 17,769,918 bytes; its script equals 0.3.0's
  but for the comment naming Void Allomone 0.1.1; Void Core's DLL byte-identical.
- **APK:** version code 400, the Hormiga key (`37d0ee24…`). `fcbbbd45…`.
- **Feed:** the Linux archive (`478b3e4e…`, the runner's own digest) downloaded
  before `mago feed`, run from Void Mago's root; both artifacts match.
- **Live:** 12 assets; `latest 0.4.0`; the stable installer, APK and Linux URLs
  serve the files above.

**Not done:** 0.4.0 on a phone; the start with no database run by a person.


# The website comes first (2026-11-18)

The author, after reading two field messages from a client's database: *"lets
work on the website generator a bit"*, followed by eleven asks. The directory's
buttons, links and missing photos; a gallery *"not a simple grid display, but
something bigger"*; what a regional family hub's calendar does well (*"the
events have a 'fee' thing"*, *"the top bar can follow you down"*, *"another one
sort of forms and follows the user"*); templates in the direction of a design
agency's site and an athlete's personal site; cat sites that test every
feature; and *"websites … are actually now a bit more important than
newsletters. we need a lot of documentation on them"*. That documentation is
the new [website folder](/concepts/website/index.md). This entry records what
was decided and found.

**The split `site.cpp` had been waiting for.** Its budget had recorded "NEXT
SPLIT: per-glyph emit away from the page shell" since August, and it sat at
its ceiling. The directory and event grid moved to `render/web_directory.cpp`
and `render/web_events.cpp`, and every new block is written against one
context, `hormiga::web::Ctx` (`render/web_blocks.hpp`): the page's answers as
values and functions. 2340 → 2102 lines, with the budget lowered.

**Built:** the header condenses on scroll, a phone menu, back-to-top, and the
page's own sticky section bar with scroll-spy ([chrome](/concepts/website/chrome.md));
the directory's fixes ([blocks](/concepts/website/blocks.md)); `cost`, `ages`
and `register` on events, the Free badge, facet chips, the Free-only switch and
Show more ([events](/concepts/website/events.md)); the `gallery` block
([gallery](/concepts/website/gallery.md)); `marquee`, `faq` and `feature`; the
Studio and Hub presets and a theme per document, `<doc>:theme.*`
([themes](/concepts/website/themes.md)); the Community Hub, Studio and Spotlight
templates, and the cat colony's three sites ([templates](/concepts/website/templates.md)).

**Found while building it, and fixed:**

- **The directory's carousel arrows were never wired.** `app.js` looked for
  `.gallery.carousel`. A directory carousel is `.cards.directory.carousel`.
- **The directory's card wall was itself drawn as a card**: its display mode
  name became a class, and `card` is the class that draws one.
- **Every JPEG on every Hormiga website kept its GPS position.** Staging was a
  byte copy. Now `render/exif.hpp` zeroes the GPS directory (and blanks an XMP
  position) in the staged copy, in place, at the same size.
- **Every GIF in an image grid stood still**: its "thumbnail" was a JPEG of its
  first frame. Animations are no longer thumbnailed.
- **Fluid type had never applied.** Fourteen `clamp(a,b+c,d)` declarations
  without spaces around `+`, which is invalid, so the browser dropped them.
  ([discussion](/discussion/2026-11-18-the-size-nobody-saw.md))
- **Cards stayed white on a dark ground** with the dark-mode switch off.
  `--card` and `--line` now follow `theme.bg`.
- **A past event kept its Register button.** It no longer shows one.
- **"Starts with free" is not free**: "Free parking, $10 entry" would have been
  badged FREE. Only whole phrases count.
- **`lint_glyph_fields.py` had not read a block glyph since 2026-08-20**, when
  blocks moved to `glyphs_blocks.hpp`. Turned on, it found fourteen
  newsletter gaps. Three were rendered (`divider bar`, `link_style text`, an
  event flier's named `flier`); the web-only ones are exempted with reasons;
  and one is recorded as **not built**: `map_embed` in email prints its
  caption, not the static PNG an older page describes.
- **`catgen` never registered the block glyphs**, so its snapshot never held
  the sample newsletter.

**From the field messages** (a client's database, relayed by the author;
written here as facts about Hormiga):

- *A directory card never shows the person's organization*: built, under the
  organization's own consent ([privacy](/concepts/website/privacy.md)), because
  a membership can say more about a person than their phone number.
- *Some buttons do not click on 0.4.0*: the website directory's carousel arrows
  were one (fixed). The other half, a single click on an app tab sometimes
  being lost in the window harness when no hover came first, **was not
  investigated in this session**.
- *The Publish tab could ship the sample newsletter as the website*: its WHAT
  defaulted to the open document, which every open sets to the sample. It now
  defaults to a document with pages. **Not done** from the same report: the
  Publish tab and `deploy-site`/`check-host`/`rollback-site` still read hosts
  only from the old Antfarm format; a database's older vault beside the `.miga`
  is not merged into the keepsake vault; `key_state` looks for the vault at the
  old path; a `.miga` does not carry `fonts/`; the headless CLI does not unlock
  the vault for old-format effects.
- *Keys belong in the `.miga`*: a reversal of 0.4.0's keepsake rule, which the
  author asked for. It needs the author to choose the seal, so it is
  [Q142](/developer_questions.md) with a lean, not built.

**Left untracked:** `demo-assets/gifs/`, whose licenses are unknown
([Q143](/developer_questions.md)). The cat sites skip a missing file and say so.

**Checked:** `hormiga_web_smoke` (new: short links, initials, "is it free",
EXIF read, GPS strip) and seventeen new headless smoke checks pass. The golden
render was recaptured on purpose (the two pages in each language, the stylesheet,
the script). Every lint passes. The three cat sites were rendered and
screenshotted in headless Chrome at 1280 wide, and those screenshots found the
type, card and layout bugs above. `reduce_conformance`, a sibling's
interaction-combinator conformance test, fails on a spec rule its engine does
not know yet. It is unrelated to this work. Not yet: the GUI itself (the
Builder's palette with the four new blocks, the Templates window with the three
website templates, the Style tab's own-theme notice), and any page at phone
width.


# Hormiga splits into Calendar, Maps and Notes; Notes becomes a workspace (2026-11-30)

The author: split Hormiga *"into separate mobile applications while keeping a
full-featured desktop Hormiga intact"*: a Calendar, a Maps app for annotation
(*"not ... competing with Waze"*) and a Notes app *"similar to Obsidian"*, all
on *"the same miga file"*, all with *"an antfarm at their core"*. A first
session wrote the plan (`plans/app-split-calendar-maps-notes.md`) and the
flavour scaffolding and left it unlogged; this session reviewed it, fixed it,
and built the Notes workspace on it. The durable record is two new concepts,
[sibling apps](/concepts/sections/sibling-apps.md) and
[notes](/concepts/sections/notes.md).

**The shape: one application, several faces.** `phone/flavor.hpp` picks the
home screen, the screens on offer and the default bar; nothing else differs,
so an edit in Hormiga Calendar is an ordinary dispatcher command everywhere.
Every flavour keeps Migos and Migas, so each app joins and shares on its own.

**Fixed in the first session's work:**

- **The desktop compiled the whole application four times.** The three
  sibling targets were `add_executable(${HORMIGA_APP_SOURCES} ...)` with one
  define, read by one function. They are now the full binary copied under three
  names (`hormiga_sibling_apps`), the flavour read from the program's name;
  `--app` still overrides. Android keeps the define (one APK at a time).
- **Arranging one app's bar rearranged every app's.** All flavours saved to
  the one `phone_nav` setting. Each sibling now has its own (`app_nav`).

**Built (Notes):** `domain/notes.hpp` (pure) and `app/notes_app.cpp`:
`[[links]]` resolved by name, slug or title and kept as real `mentions` edges,
in the same batch as the text and **by difference** with it, so a renamed
target's edge is never swept away; daily notes (`date` on the `note` glyph, a
`daily` tag, a template); templates (`template` tag, `{{date}}` and friends);
to-dos as `- [ ]` lines. The phone's Notes screen (now `phone/phone_notes.cpp`)
has Today's note, All / Daily / Tasks / Templates, a formatted view that ticks
boxes, `[[` completion and "Link to…", Links (with "Create note" for a link to
nothing) and "Linked here". The desktop's Notes tab (now `ui/notes_tab.cpp`,
out of `ui/data.cpp`) has Today's note, the same text-and-edges commit, and
"Linked here". The phone Calendar shows a day's notes beside it, a second dot
for a day with notes, and "Write the day's note". A `note` verb
(`daily|new|text|links`) gives agents the same batches.

**Found while building it, and fixed before it shipped:**

- **A shared database's names are not their titles' slugs.** Every minted name
  carries the device's tag (`venue-walk-244d`), so `[[Venue walk]]` resolved to
  nothing in the harness. Links now resolve through a title index rebuilt per
  change, and the day finds its daily note by its date, not its name — which
  also means two offline phones starting the same day's note mint two names,
  not one colliding name.
- **A dated note would have been published.** The website's calendar block
  places any dated rune its query matches. `kinds::withheld()` now withholds
  every note, and notes are kept out of the calendar's entries (what `.ics`
  export reads) and shown beside the day instead.
- **`note text` with non-UTF-8 input fell through as "unknown verb".** It now
  says the line could not be read. (The input was a Windows environment
  variable in the ANSI code page: a test-harness artifact, not a user path.)

**Decisions opened:** [Q144](/developer_questions.md) (one file or a replica
per app on a phone; lean: a replica each), Q145 (a calendar layer is a
`calview` rune; lean), Q146 (reminders: lead on the event, notifying a device
setting, never before asked), Q147 (the application ids before the first
ships).

**Not done:** calendar layers, month/agenda views on the phone, reminders,
anything in the Maps app beyond its name and screens, rewriting `[[old]]` on a
rename, the formatted view on the desktop, any flavour APK built or installed,
and the Hormiga Server relay. `ui/widgets.cpp` is over its length budget from
an earlier session's uncommitted work, so `hormiga_file_length` fails until
that is split or its budget raised; that work is not this session's to decide.

**Checked:** `hormiga_notes_smoke` (new: links, resolution by title in a
shared database, the by-difference rule with a renamed target, tasks,
templates, days). The full suite: 69 of 71 pass; the two that fail are
`hormiga_file_length` (`ui/widgets.cpp`, above) and `reduce_conformance`, a
sibling's, as on 2026-11-18. `lint_public`, `check_layering` and
`lint_glyph_fields` pass. In the phone harness (412x915), Hormiga Notes made
today's note from the template, ticked its boxes in the formatted view,
resolved `[[Venue walk]]` to its device-tagged rune, and offered "Create note"
for a link to nothing; Hormiga Calendar, opened on the same working copy
afterwards, showed the day's event as an entry and its two notes beside it.
The `mentions` edges are in the saved state, in the data mantle. Not yet: the
desktop Notes tab looked at by a person, and any phone.


# Hormiga Server reviewed against a real ask; a station on Ubuntu Server (2026-12-03)

A client is about to host its website **and its `.miga`** on one Ubuntu Server
machine, with members in different states collaborating through it. The
2026-11-30 server plan said: the ciphertext-only relay first, the headless host
(Q43) later and only on request. This session reviewed that plan against the
code and the request, and flips the order: **the relay needs Palabra to
exchange sealed batches with an offline member, which it cannot do today; a
joined member that never sleeps and has an address (the OKF's reserved
`device: station`) needs reachability and a daemon, not a protocol.** Custody is
the author's call: [Q148](/developer_questions.md), with the lean that the
member-facing surface stays identical so relay mode can replace it later.
Joining from another state needs invites: [Q149](/developer_questions.md).

**Found in the code, quote-verified, nothing changed:**

- **The member-sync listener can hang for good.** `sync/peer.cpp`
  `accept_one` runs the greeting on the listener thread with no receive
  deadline; a connection that sends nothing blocks it until a restart. It also
  listens with a backlog of one and rebinds per connection. Harmless on a LAN,
  certain on a public address.
- **Members find each other only by LAN multicast**, and the lower fingerprint
  dials, so over the internet nobody is present and a station could be the
  side that waits. Links end after ten minutes and are rebuilt only for present
  members, with no keepalive through NAT.
- **`voidhormiga-cli` links `voidmaiz_view`, hence `libGL.so.1`**, so it
  probably does not start on a minimal Ubuntu Server. Not verified (no Linux
  machine this session); `ldd` in a clean container settles it.
- **`platform/backup.cpp` deletes the destination when a rename fails**, which
  on Linux happens only on a real error, so it can delete the last good
  backup. Already noted 2026-11-30; still there.
- Members in several states make Q68 (floating `.ics` times) real.

**Designed, not built** (`plans/hormiga-server-station-review-2026-12-03.md`):
`voidhormiga-cli server plan|install|run|invite|doctor|backup|update|guide`.
The setup is a transcript of verbs that a person types and an agent runs. Every
step prints what it will do, has `--json`, and every doctor failure carries its
fix. Secrets come from a TTY or a file, never argv. A person reads the short
code and sets DNS. One systemd unit per database (`ReadWritePaths` per profile
folder), state in `/var/lib/voidhormiga` through the existing
`HORMIGA_PROFILE_DIR`. Caddy serves the website from
`releases/<n>` behind a `current` symlink, and members publish by
content-addressed upload over the sealed link, rendered on their own machine so
the render seam stays where it is tested. The first time, a reverse share runs
from the admin's desktop to the station's invite.

**Not done:** any code; the `ldd` check; an upstream message to Void Palabra
for asynchronous sealed batches (relay mode), to be drafted when Q148 is
answered.


# The Calendar doubles as a tasks app; icons, palettes and permissions for the sibling apps (2026-12-03)

The author, after the split: *"make sure these are available somewhere on github
to download"*, *"i would like for the calander app to also double as a 'tasks'
app ... some events aren't tasks. some tasks aren't events, this should be
flexible and to the user's discretion"*, the answers to Q144–Q147, icons as
*"basic shapes and colors"*, and *"a set color scheme and basic pallete ...
configured in the app's miga file"*.

**Tasks are facets, not a kind** ([tasks](/concepts/sections/tasks.md)). On
the calendar (a `date`), a task (the tag `task`) and done (`status:done`) are
three independent switches on any entry; who may see it is the kind — `event`,
or the new private `task` kind, withheld by `kinds::withheld`, off the public
map and map pictures, and skipped by the `.ics` export. Void Core has no
retype, so "Make it a public event" / "Make it a private task" rebuild the rune
under the same name in one batch, mapping fields and writing the ones the other
kind lacks into its prose. A recurring private task moves to its next
occurrence when ticked; a recurring event is only marked. Built:
`domain/tasks.hpp`, `app/tasks_app.cpp` (the list, the batches, the `task`
verb), `phone/phone_tasks.cpp` (the Tasks screen, the box on the calendar's
day, the switches on every event's and task's detail), a **Task** box on the
calendar's one-line add. The Calendar's bar is now Calendar · Tasks · Notes ·
Migos.

**Icons are geometry** (`render/app_icon.hpp`): the ant on amber, a blue
square, a green circle, a purple triangle, antialiased by signed distance. The
desktop window takes its icon from it at run time; `tools/app_icons.cpp` writes
Android's mipmaps into `android/res/<flavour>/` (committed), which
`build_apk.ps1` now compiles into each APK with `android:icon`.

**A palette per sibling app, in the `.miga`**: `app.<flavour>.accent` and
`app.<flavour>.mode` in the database's config, the shape's colour by default,
applied where the style is rebuilt (`apply_theme`) and again when a flavour is
enabled. Nothing more is customizable there, as asked.

**Decided:** Q144 (a replica per app: the resilient one), Q145 (a `calview` is
a layer; not built), Q146 (declare notifications, exact alarms, boot and
vibration; asking waits on Void Maiz), Q147 (the ids stay; Fossify's
`org.fossify.<app>` is the precedent). Researched for Q146/Q147: Android 13
made notifications a runtime permission; `USE_EXACT_ALARM` is granted at
install and reserved by Play for alarm and calendar apps.

**Upstream, not patched:** Void Maiz's `MaizActivity` can ask only for location
and the radios. A general permission request and notifications are drafted as
`MESSAGE_FOR_VOIDMAIZ_hormiga-ask-for-a-permission-and-notify-2026-12-03.md`,
kept local because Void Maiz's working tree carries another client's unreleased
work, which is also why Void Maiz was not touched for this release.

**Found and fixed on the way:**
- **`task done <name>` could not find a task an agent had just made**: in a
  shared database its name carries the device's tag. The verb resolves by name
  or title, as `[[links]]` do.
- **`ui/widgets.cpp` over budget** (the bulk-editing panel, an earlier
  session's): `draw_many_selected` moved to `ui/many_selected.cpp` rather than
  raising the budget. `app.hpp`'s budget rose by six lines for the task entry
  points.
- **`lint_glyph_fields` flagged `task.details` as unrendered**: a private kind
  is never rendered; it joins `note` among the glyphs no renderer draws.

**Not done:** reminders and asking for notifications (Void Maiz); the desktop
Calendar tab's Tasks list and boxes; calendar layers; a note's `- [ ]` line
turned into a task.

**Checked:** `hormiga_tasks_smoke` (new). The full suite: 71 of 72; the one that
fails is `reduce_conformance`, a sibling's, as before. `lint_public`,
`check_layering`, `lint_glyph_fields` and `find_long` pass. In the phone harness
(412x880), `voidhormiga-calendar` on a shared database: four tasks made with the
verb (someday, today, yesterday, in three days), one ticked by its title; the
calendar's day showed boxes, the Tasks screen showed Overdue (red), Upcoming,
Someday and "Show done 1"; a task's detail showed the switches, and "Make it a
public event" rebuilt it as an event under the same name with its title, date
and task box carried. The palette took the Calendar's blue.



## 0.5.0 shipped (2026-12-03)

- **Commits `9105002` (the work and the version), `9869509` and `06d44a9` (two
  exploitable bugs, found and fixed by a concurrent session; see its entry),
  tag `v0.5.0`.** No sibling needed pushing: every one was in step with GitHub.
  Void Maiz's working tree carries another client's unreleased work, which
  Hormiga does not use, and it was left alone. `.github/` (the Ubuntu 22.04
  pin for issue #4) stays out: this machine's token cannot push it.
- **Staging took only committed text.** `mago stage` copies `ships_beside_binary`
  from the working tree, which held a concurrent session's uncommitted OKF and
  the unlicensed `demo-assets/gifs/` (Q143). The staged `okf/`, `AGENT-GUIDE.md`,
  `vendor/fonts/` and `demo-assets/` were replaced from `git archive` of the
  commit before `makensis`. **Do this every release while the working tree is
  shared.** `mago stage` also needs `--platform windows-x64` now: without it,
  Void Core's undelivered macOS and Linux libraries abort the stage.
- **Windows installer:** `966fff32…`, 18,348,845 bytes. Its script equals 0.4.0's
  but for three Start-menu shortcuts (Hormiga Calendar, Maps, Notes:
  `voidhormiga.exe --app <flavour>`, added to the generated `.nsi` by hand) and
  their removal on uninstall. The staged binaries are byte-identical to the build
  whose CLI reports `Void Hormiga 0.5.0`.
- **APKs:** four, version code 500, the Hormiga key (`37d0ee24…`), each its own
  id, label and icon (checked from each APK's own `ic_launcher.png`): Hormiga
  `e9d7c8c5…`, Calendar `6fe3048e…`, Maps `f2b14ddf…`, Notes `5f2f6082…`.
- **Runners:** linux-x64 built (`211dc97f…`, 52,655,407 bytes; it now carries the
  three sibling copies). macos-x64 **failed in a test**: `"\xc3\xb1ez"` in
  `web_smoke.cpp` is one escape, `\xb1e`, which clang refuses and GCC truncates.
  Fixed on main (`fe28b5a`); 0.5.0 has no macOS archive. macos-arm64 cancelled
  (the retired `macos-14` image, unchanged).
- **Feed:** the Linux archive downloaded first and matched the runner's digest;
  `mago feed --artifacts … --base-url …/releases/latest/download`, from Void
  Mago's root (without `--base-url` every URL is null). Both artifacts match.
- **Live:** 15 assets (the four APKs each with a version-free name).
  `releases/latest/download/void-updates.json` says `latest 0.5.0`.

**Not done:** 0.5.0 and the sibling apps on a phone; a macOS archive; issue #4's
Linux pin.

# The internet, seeding, a light station, hostile neighbours; two exploitable bugs fixed (2026-12-03)

The author, after the station review: Hormiga is not ready for a client to use
a server, and five things come first. A message to Void Palabra, because *"the
internet hadn't really been considered before, but now it will have to be"*. An
OKF that stops treating local-only as a law, while still holding that *"the
best network would be a mesh network of peers over reticulum"*. Seeding like a
torrent swarm, but invented from our architecture. A background process that
stays light for a small organization. Railguards for users who are not friends,
and post-quantum cryptography. The author asked for Void Fruta to be used; the
whole design is `plans/internet-and-trust-2026-12-03.md`.

**Fixed, with tests that fail without the fix** (both in 0.5.0):

- **A heap overflow any handshaken peer could cause** (`sync/peer.cpp`,
  `Session::receive`, 9869509). Frames up to 1 MiB were decrypted into a
  one-chunk buffer once they authenticated. The handshake proves no identity,
  so a stranger asking to join qualified. A frame over one chunk is now refused.
  The test is a hand-written peer speaking the real protocol.
- **A crafted `.miga` could write outside the working copy**
  (`platform/miga.cpp`, `dest_for`, 06d44a9). `assets/` was stripped after the
  path checks, so `assets//etc/x` or `assets/C:/x` became absolute. It now
  gives the same verdict as `store/bundle.cpp`'s `place`.

**The posture**, a new foundation concept:
[network posture](/concepts/foundation/network-posture.md). Three tiers: this
device; a Reticulum mesh, the network Hormiga is designed for; and the internet
as a first-class interface of it. What loosens, what never moves (end-to-end
encryption, private runes, the seams, plaintext-free third-party clouds,
libsodium only, admin approval), three tests for any networking feature, and
other users assumed hostile. Commitment 2 and the one-sentence summary in the
index now say so. Nine platform pages were revised from a swarm audit that
quoted 40 statements and kept 20 of them as real privacy rules. `security.md`
gains a station mode. The 2026-09-19 "LAN only" decision gets a dated note and
is *not* extended. `AGENT-GUIDE.md` waits until the station is built.

**Designed:**

- **Seeding**: one sealed object per utterance, sealed once by its author with
  a random salt and relayed unchanged, addressed by the hash of its bytes, so
  nothing links across rooms. Reconciliation runs over sealed addresses.
  Members stripe address ranges across seeders instead of picking pieces.
  Epoch tags and private interest overlap stop a swarm from mapping who holds
  what. Blind seeders hold a seed capability, not the key. The swarm's
  manifest-signing authority key was dropped, because it is a centre.
- **A light station**: an event loop in Void Hammer instead of today's 200 ms
  tick and 15 ms pumps. One systemd unit and user per organization (not per
  station). Databases mounted on demand. Socket activation. Tiny, small and
  large profiles. Disk soft and hard limits. A measurement plan with simulated
  members in a memory-limited container.
- **A threat model** with the verified findings placed in it. Any member can
  claim to be any other (the room proof is a MAC under a shared key). The join's
  6-character code has no commitment, so a man in the middle can match it in
  about 2^15 tries each. A removed member keeps a room key that never changes.
  The minimum before a station faces the internet is listed.
- **Post-quantum, inside the libsodium-only rule**: libsodium 1.0.22 has X-Wing
  (ML-KEM-768 + X25519). The order: vendor 1.0.22 from source (Q67); seal the
  room key to the joiner with X-Wing (the cheapest and biggest win, since a
  recorded join reveals the room key once X25519 falls); rotate room keys
  (Q80); then handshake v2 with ephemeral classical and post-quantum keys, a
  transcript hash and a committed code, after outside review.

**Delivered as files (2026-12-04):** messages to Void Palabra (reconciliation, several
peers at once, a sealed unit for blind seeders, algorithm ids and room for
ML-DSA, private interest overlap, an inner post-quantum seal in Reticulum
links, one libsodium) and to Void Hammer (a reach that is not a LAN, Reticulum
transport nodes over TCP, carrier-grade NAT, the station guide in its format).
The author chose a file in each recipient's root (gitignored there, as here)
over a `family-message` issue.

**Decisions opened or refined:** Q148 (refined: host mode only on a station an
organization runs alone; shared stations seed blind), Q150 (a post-quantum join
breaks old joiners; lean yes), Q151 (how a blind seeder forgets), Q152 (who
reviews handshake v2), Q153 (an organization's own station before signed
deltas; lean yes).

**The swarm:** 30 fruit, six DeepSeek flies, 33 calls, ~716k tokens, 12.7
minutes, 30 eaten, 3 answers refused by the quote check and redone. The quote
check proves a line exists, not that the claim is right. Of five criticals
checked by hand, two were exploitable (fixed), one was a false alarm, and two
restated design gaps. `plans/fruta-internet-trust/harvest.md` holds the
rest.

**Not done:** any of the designed work; the radio decompression bound and the
Argon2 parameter bounds (found, medium, after the code freeze); filing the
messages.

# Hormiga Calendar gets its own layout; periods of time; task phases (2026-12-04)

**The ask.** The author, after using 0.5.0: the Calendar "looks too much like
hormiga", it should not have a Notes tab ("we have a separate notes app"), and
"the main reason i wanted a whole app just for the calendar is because i don't
quite like the ui of the current calendar." The brief, in nine points: open on
the current month; a tapped day opens that day; a search beside the month's
name that finds a month; a button that opens tasks; a hamburger menu with
Schedule, Day, 3 days, Week, Month, Year; a year view that stretches across
years ("a student [could] see their terms"); events and tasks as periods of
time at every scale, a task existing in time once it is done and passing
through phases (initialization, progression, reevaluation, completion); layers
in the menu; settings below them. Maiz is optional for the screens ("dart,
kotlin, or flutter"); research first.

**Research.** Google Calendar on Android keeps exactly that drawer (views,
then calendars, then settings; a tapped day opens Day since its 2015 month
view); linear-calendar planners (Lineyear, The Linear Calendar, AnnuCal,
Birdseye, Timeliner) are the multi-year view; month grids pack spans into lanes
with "+N" (super-calendar's docs, Fossify's 2026 month-widget fix). On
toolkits: `dart:ffi` calls a C interface directly on every platform; Slint has
reached Android from C++ in 2026; Dear ImGui's own README excludes
accessibility, and screen-reader bridges for it are a late-2026 third-party
effort. On tasks: splitting a task does not by itself reduce the planning
fallacy unless the parts surface forgotten steps (ACM 2024), which is why a
split here is the person's act of reevaluation and never automatic.

**What was built.**
- **Its own layout** (`src/phone/calapp*.cpp`, [calendar-app](/concepts/sections/calendar-app.md)):
  the Calendar flavour hands the whole frame to its shell. A top bar (≡, the
  month, *Find a month*, today, Tasks); a drawer (the six views, the layers,
  then Tasks, Settings, Sharing, Databases, Profile); a + for an event or a
  task. Month on opening; a tapped day opens Day; a swipe steps any view.
  Year is a linear year per row-of-months, years down the screen. An entry's
  page is a calendar's: first and last day with pickers, times, repeats, layer,
  where, notes, and for a task its phase, its parts and *Split*. No Notes.
- **Periods of time** (C3b, open since 2026-09): `end_date` on `event` and
  `task`; the day index puts a span on each day it covers (and a recurring span
  after each occurrence); `.ics` export writes it into `DTEND`, the importer
  reads it back. The scale (an hour … years) is derived, never stored.
- **Task phases** (`domain/tasks.hpp`): `status:started`, `status:rethinking`,
  `status:done` + `done_at`. Completion writes the moment; a finished task sits
  on the calendar there. Splitting makes private tasks linked `part_of` the
  whole. The `task` verb gained `phase` and `split`.
- **Layers** (Q145, now built): a `calview` rune with a colour; on and off per
  device (`app_settings.prefs`, new), never in the database.
- **Pure layout** (`domain/timeline.hpp`, `hormiga_timeline_smoke`): days,
  spans, lanes, hour columns, views, the month grid, the month search.

**Decisions opened:** Q154 (what draws the sibling apps' screens; lean: stay on
Maiz, build a C interface over the model next, decide after the author has
used this on the phone; if screen readers are required, Android's own views
first), Q155 (showing what a rethink changed, from the journal).

**Not done:** the desktop Calendar tab still lists spans per day rather than
drawing bars; no pinch between views or drag-to-move on the phone; range reads
are per day (fine for an organization, an interval index before decades of
spans); Maps and Notes keep the phone Hormiga's chrome until the author's
feedback; not yet run on the author's phone.

**Reviewed with Void Fruta** (DeepSeek flies over the new files, every finding
quote-checked, then triaged by hand). Fixed: a crash on a very long number in
*Find a month*; `parse_minutes` taking "13:00am" and "24:30"; a double tap
landing on the button that just swapped in under the finger (Delete → *Delete
it*, private ↔ the organization's: half a second's settle); "+N" in the hour
views' all-day strip now opens every lane; Schedule's window was a day long by
one; *Show more* and *More years* are capped (two years, twelve years);
finger-sized day picker, part rows and the small buttons. Wrong and dropped:
the weekday label "out of range" (it wraps), the Year grid "half width" (it is
not), "pm" alone reading 11:00 (it does not). From the harness: a layer chip
off its layer showed a filled square that read as ticked — now "+ School", and
"✓ School" in the layer's colour when on; an entry's length reads "109 days,
about 4 months" (`timeline::length_label`).
The day index's review found two more: a span whose repeat rule could not be
read was filed as a plain span but then dropped on every day after its first
(the lookup now asks the index's own list of recurring entries); and a day's
entries were ordered by comparing the time *text*, so "10:00 AM" came before
"9:00 AM" — older than this work, now by the clock (`parse_minutes`).

## 0.5.1 shipped (2026-12-04)

- **Commit `07660b5` (the work and the version), tag `v0.5.1`.** The author, on
  the redesigned Calendar: *"push this as new release"*. Committed by hash from
  a shared working tree: a concurrent session's uncommitted OKF (the internet
  and trust entries, Q148–Q153, `okf/index.md`, `foundation/network-posture.md`)
  and `.github/` (issue #4's Ubuntu 22.04 pin; this machine's token cannot push
  it) stay out. Every sibling was in step with GitHub; nothing needed pushing.
- **Staging took only committed text** again: the staged `okf/`,
  `AGENT-GUIDE.md`, `vendor/fonts/` and `demo-assets/` came from `git archive`
  of `07660b5`. The generated `.nsi` equals 0.5.0's but for the three Start-menu
  shortcuts, added by hand as before (Mago does not write them yet).
- **Windows installer:** `61cc766c…`, 18,547,211 bytes; the staged binary is
  byte-identical to the build that passed the suite (72 of 72 of Hormiga's own;
  Void Maiz's `reduce_conformance` fails on Void Core's newer cases, not ours).
- **APKs:** four, version code 501, the Hormiga key (`37d0ee24…`), ids and
  labels checked from each APK: Hormiga `6613d994…`, Calendar `ed753b1b…`, Maps
  `d366fec4…`, Notes `e6acffc7…`.
- **Runners:** linux-x64 built (`227250cc…`; it carries the three sibling
  copies). macos-arm64 failed at once on the retired `macos-14` image (a
  workflow edit, waiting on a token with workflow scope). macos-x64 built and attached its archive (38086325 bytes); nobody has run it, so the feed lists no macOS entry.
- **Feed:** the Linux archive downloaded first and matched the runner's digest;
  `mago feed --artifacts … --base-url …/releases/latest/download`. Both
  artifacts match. Live: `releases/latest/download/void-updates.json` says
  `latest 0.5.1`.

**Not done:** the redesigned Calendar on a phone; Maps and Notes await the
author's feedback; issue #4's Linux pin; an Apple Silicon build.


# Calendar, round two: the flow; one folder the apps share (2026-12-04)

The author, having used 0.5.1 (quoted in
[calendar-app.md](/concepts/sections/calendar-app.md), "Round two"): scroll the
month, draw events on the timeline, make things on the selected layers, layers
that give tags, a swipe on tasks for edit / evolve / delete with delete not the
same as done, a trash, an evolve screen that keeps how things went; and for
databases, *"save to folder"* in place of save, a minimal template, and the
profile from a folder, *"so they can reference the same data and share
files"*. *"We already have most of this functionality ... it just doesn't
really 'flow' easily."*

**Built** (the concepts say what each is; this is what was learned building it):

- **The month scrolls** as one list of months. Two bugs on the way, both from a
  child window's first frames: `SetNextWindowScroll` on a new window is clamped
  to zero (content size unknown), which read as "near the top" and prepended a
  year — fixed with `SetNextWindowContentSize` and re-applying the target until
  it lands; and the row height depends on the screen height, which changes in
  the first frames — a change of row height now re-targets the month.
- **Drawing on the hours** arms on a hold (~0.3 s), then the hours stop
  scrolling for that finger: Void Maiz's touch gate hands a held, moving press
  to the scroll whenever the window under it can scroll, so an un-armed drag
  scrolled instead of drawing.
- **Layers** are selected in the drawer (`calendar.into`), edited on their page,
  and give tags (`bestows` on `calview`, `domain/bestow.hpp`, which was not
  self-contained and now is).
- **Tasks**: the swipe (Edit / Evolve / Delete), the trash
  (`domain/trash.hpp`: a real `rm` plus a `trashed` receipt that rebuilds it,
  byte for byte, links and history included — `tests/trash_smoke.cpp`), the
  Evolve page with *How it got here*, and the history verbs `renamed`,
  `trashed`, `dropped` once per evolve.
- **One folder the apps share** ([sibling-apps.md](/concepts/sections/sibling-apps.md)):
  `Documents/Hormiga` as the meeting place (`device::Paths::shared`); *Save to
  folder* moves the database and keeps its identity
  (`save_database_as(..., same_database)`); *Open from folder*; starting or
  coming back to the front reloads a file another app changed, or merges when
  both did (`app/folder_sync.cpp`). **Found by driving two harness runs on one
  file** (new harness verbs `pause`, `resume`, `sleep`): the plan leaned on Void
  Rancho's note of the file's stamp, but a phone's working copy has no note,
  and a phone wrote its `.miga` only on a switch or a save, never on leaving
  the front — so one app's changes would never have reached another. A phone
  now records the stamp and a state fingerprint itself (`miga-seen.txt`) and
  writes the file on pause when it changed, unless another app wrote it first;
  a `calendar`
  workspace for Calendar's New database; the person in `hormiga-profile/`,
  never the keys. Android: `MANAGE_EXTERNAL_STORAGE` (and the pre-11 storage
  permissions), asked through the system's switch by a JNI call in Hormiga's
  own shell (Q156, Q157).

**Two mistakes that shipped in 0.5.1, found here** (why:
[the focus that ate the tap](/discussion/2026-12-04-the-focus-that-ate-the-tap.md)):
the drawer called `SetNextWindowFocus` every frame, which in Dear ImGui clears
a press begun in any other window; and the shared Tasks quick-add field was
wider than its row by the item spacing, so the body scrolled sideways and the
touch gate gave a row's swipe to that scroll. Both are fixed, Calendar's
copies and the same width in the full app's `phone_tasks.cpp`.

# Palabra answered; the station is built, and doubles as a host for websites (2026-12-05)

The author: *"void palabara has updated, make sure we update accordingly, then
continue with creating hormiga server. it should be able to double as a hosting
service as well"*.

**Void Palabra's answer (2026-12-04), folded in and the message deleted.**
Reconciliation is built (`reconcile.hpp`, frames `range`/`need`/`delta`,
on by default when both `hello`s offer it): one field edited in a 1.22 MB state
crosses as 3,225 bytes instead of 1,224,375. **Nothing here had to change**:
Hormiga rebuilt against it, and every sync test passed (`reduce_conformance`,
Void Maiz's reducer cases read from another repo, fails on rules unrelated to
Palabra). Its corrections to our seeding design are in
`plans/internet-and-trust-2026-12-03.md` §3:

- the unit a blind seeder carries is Palabra's **authored delta** (the atoms one
  replica added and retired in a burst, signed by its author), not an
  utterance; removes travel only inside one;
- the **signature goes inside the seal**, so a seeder never learns who wrote
  what; it gates uploads on a room-scoped seed capability instead;
- a checkpoint **lists** the addresses it supersedes (hashed addresses are
  scattered, so no "range" exists): Q151's lean revised;
- private interest overlap comes after capabilities; until then a station
  serves a room only to peers that are already members;
- an ML-DSA-44 signature (2,420 bytes) costs more than a whole reconciled edit,
  so a delta covers a burst, not a keystroke;
- the frame's `auth` slot now holds 8,192 bytes, and every signature carries an
  algorithm id and a length; the inner post-quantum seal is Palabra's, in
  `voidpalabra_reticulum`, after outside review.

The two messages of 2026-12-03 were delivered as files in the recipients' roots
on 2026-12-04, the author's choice over a `family-message` issue.

**The station, built** ([station](/concepts/platform/station.md)). A member
that never sleeps and has an address, with two jobs of different trust:
custody of one organization's database (one process, OS user, folder and port
per organization), and **hosting websites, which are public, so one station
hosts many organizations' sites**. Caddy serves them; Hormiga owns the
releases and the swap, and never runs an internet-facing HTTP server.

- `voidhormiga-cli server guide | plan | install | status | doctor | profiles |
  tenant | site | set | caddy | unit | run` (`server/station.cpp`). Every verb
  has `--json`; `plan` is `install` with nothing done; every doctor failure
  carries its fix; custody needs a person at a terminal or `--accept-custody`;
  `--root` puts the whole layout under one folder.
- Profiles tiny / small / large become systemd limits per organization
  (`MemoryHigh`/`MemoryMax`, `CPUWeight`, `Nice`, I/O priority, `TasksMax`), plus
  the handshake cap and a per-site quota.
- Sites: `site publish` copies a rendered folder into a new release and swaps
  `current` atomically (a symlink renamed over the old one; a copy and two
  renames where a symlink cannot be made); `rollback`; releases pruned to
  `keep`. Symbolic links are skipped, never followed (a link to a secret must not
  become a public file), and `.git` is never published. Names and domains are
  validated wherever they reach a shell, a path or Caddy, including on load of a
  hand-edited `station.json`.
- **The listener, rebuilt for the internet** (station review B1, B2):
  `sync::Listener` binds once (dual-stack), only accepts, and caps handshakes in
  total and per address; `Session::adopt` runs each handshake on its own thread
  with a five-second deadline. `Session::connect` takes a name, IPv4 or IPv6,
  with connect and greeting deadlines. Member links ask for TCP keepalive.
  The join port's `accept_one` got the same greeting deadline.
- **Members reach a station by a line**, kept per device and per database
  (`stations.txt` in its keyring; `effect lan-station add host:port key`),
  because across states there is no beacon to hear. The line pins the station's
  whole public key; a 64-bit fingerprint alone works and warns. Whoever has no
  address dials; a station never dials; failures back off to five minutes.
- `server run` is `effect station-run`: `lan-stay` without an end, writing the
  document two seconds after a merge settles, `READY`/`WATCHDOG`/`STOPPING` to
  systemd's notify socket, a last write on SIGTERM.
- **Found while building it**: the members registry is per device and never
  travels, so a station admitting only its own copy would refuse everyone who
  joined through another member. **Q158**: the built default admits any device
  that proves the room and is not marked left, which is no wider than today's
  real boundary. And a release marker named `CURRENT` beside the folder
  `current` is one name on Windows and macOS; it is `current.txt`.
- **B6 fixed** (`platform/backup.cpp`): when the rename over an old backup
  failed, the code deleted the old backup and retried. On Linux that branch
  only runs on a real error (a full disk, no permission), so it destroyed the
  one backup that still worked. Now the old one is moved aside and put back if
  the new one cannot take its place, and the new one is kept either way.

**Verified**: `station_smoke` (configuration, validation, publish, the swap,
rollback, pruning, the plan, the unit, Caddy, the doctor) and `sync_smoke`'s
new listener test (a silent connection does not delay a member dialling by
name; over-cap connections refused; slots come back when a greeting times out).
`backup_smoke` and `lan_smoke` still pass with the B6 change. **And the whole
path on one machine, over loopback** (a script, not yet a test in the suite): an
admin shares, a second profile joins as the station, `server tenant add`,
`server adopt` the `.miga`, `server run`; the admin adds the printed line with
`lan-station add` (key pinned), makes an edit after the join, and syncs. The
station logs "a member connected", and the edit is in the station's own state
file. Two things the script needed are worth saying: a database made by CLI
verbs has no Antfarm, so it cannot be shared until the `default_nodes` commands
are run (`collab.hpp`); and `profile username` is an effect
(`--allow-effects=profile`). **Not verified**: install on a real Ubuntu machine,
and two members syncing through a station across the internet. Both need machines this session does not
have. Not built: the reverse share and invites (Q149), publishing over the
sealed link, Hammer's event loop, bandwidth caps, blind seeding, handshake v2.

## 0.5.2 shipped (2026-12-05)

- **Commit `1193893` (the work and the version), tag `v0.5.2`.** The author,
  wanting the new APK on a phone: *"bump the version and upload to github ...
  there are other agents currently working on parts of hormiga. be sure that
  you pick out what to upload."* Committed by hand from a shared working tree:
  the shared OKF files (`log.md`, `developer_questions.md`,
  `discussion/index.md`) were staged as HEAD plus only this work's text, so a
  concurrent session's internet-and-trust entries, Q148–Q153, the Q149 move,
  `okf/index.md`, the platform concepts and `.github/` stay out.
- **Built from the commit, not the working tree.** Two other sessions were
  editing source in the shared tree (the website renderer; `src/sync`), and two
  siblings carry unreleased work in theirs: Void Maiz (`mobile.hpp`,
  `mobile.cpp`, `shell_android.cpp`, all compiled into an APK) and Void Palabra
  (the sync session and wire). The release was built in a folder of its own: a
  worktree of `1193893`, `git archive` exports of Void Maiz `10d76a2` and Void
  Palabra `2da33cf` (both `origin/main`, what the runners clone), junctions to
  the clean siblings, and a copy of the release key (the APK script mints a new
  key when it finds none, which would have made every APK uninstallable over
  the last). **Do this every release while siblings or the tree are shared.**
  The suite passed there, 73 of 73 (Void Maiz's `reduce_conformance` excluded as
  before). `-j 12` ran out of memory beside the other sessions' builds; `-j 3`
  did not.
- **Windows installer:** `8a291133…`, 18,778,039 bytes. `mago stage` took the
  binaries and text from the shared tree, so both `.exe` were replaced by the
  clean build's and every `ships_beside_binary` path by `git archive` of the
  commit; the staged file list is 0.5.1's plus one discussion entry. The `.nsi`
  equals 0.5.1's with versions masked, once the three Start-menu shortcuts were
  added by hand and its comment corrected to Void Palabra 0.1.0 (Mago read 0.2.0
  from Palabra's uncommitted manifest; the binary compiles `main`).
- **APKs:** four, version code 502, the Hormiga key (`37d0ee24…`), ids, labels
  and `MANAGE_EXTERNAL_STORAGE` checked from each APK: Hormiga `53d9b30e…`,
  Calendar `a493484c…`, Maps `720f02eb…`, Notes `41e42d89…`. `build_apk.ps1`
  refuses `-Flavor ""`: the plain app is built with no flavour argument.
- **Runners:** linux-x64 (`19c21102…`, the downloaded archive matched the
  runner's digest) and macos-x64 built; macos-arm64 cancelled (the retired
  `macos-14` image, unchanged). CI on `main` passed.
- **Feed:** `mago feed voidhormiga --artifacts … --base-url
  …/releases/latest/download --output …` (the flag is `--output`). Both
  artifacts match. Live: 18 assets; `releases/latest/download/void-updates.json`
  says `latest 0.5.2`, and the stable Calendar APK URL serves `a493484c…`.

**Not done:** the shared folder and all-files access on a real phone (the
author is testing these APKs now); issue #4's Linux pin; an Apple Silicon build.

# The website moves, stacks and answers itself; the header that never stuck (2026-12-05)

**The ask.** The cat colony's flagship test site came back with seven bugs and a
wishlist for studio-grade sites (motion, moving type, scroll, pointer), and a
store client wants "a very professional" site with "a lot of images, and
visuals". The author: assume a website has assets; support layering images
with transparent backgrounds, animation, "reactions to each other (like live
reactions between them somehow)", symbols and icons throughout, and all of it
"properly implemented in the GUI as well for the document builder, as well as
generally being registered in our void based infrastructure". In passing: the
contacts carousel's arrows do not work.

**One vocabulary, decided by the renderer.** `src/render/web_motion.hpp` holds
every word: eleven entrances, ten text presets, loops, hovers, reactions and
their triggers, blends, row layouts, drifts, picture shapes and shadows. The
renderer writes words into the markup (`data-motion`, `data-reaction` ...), and
`app.js` only reacts. A word outside the lists is dropped with a log line,
numbers are clamped, and a length must match a short list of units. Splitting a
heading into words or letters happens at render, in whole UTF-8 characters,
with the sentence in `aria-label`. A block with nothing that moves is not
wrapped, so an existing site's pages are unchanged. Details:
[motion](/concepts/website/motion.md).

- **The site's level is `theme.motion`** (0 still, 1 gentle, 2 expressive),
  with page cross-fades by `@view-transition`. `theme.cursor` adds a pointer
  companion. Both are on the Style tab.
- **Every block has motion fields**: `motion`, `motion_delay`,
  `motion_stagger`, `loop`, `hover`, `react_to`/`react_on`/`reaction`,
  `parallax`, `depth`, `blend`. They are declared once in the `block()` lambda
  of `glyphs_blocks.hpp`, so `--describe` lists them for every block.
- **Reactions**: a block names another, and does its reaction when that one is
  hovered, clicked or scrolled into view. A `react_to` naming no block on the
  page is logged and dropped.
- **Count-up** on stats, a hero's background video and slow zoom or pan, a
  band's video, drift and own scroll speed, a reading bar.

**Layers.** `band_layout stack` makes a row one frame; each block is placed by
`layer_x/y/w` in percent and stacked by `layer_z`. `deck` is a sticky pile,
`pin` a row that slides sideways while the page holds. Two blocks were added:
`picture` (an image as an object: a transparent cut-out, `alt` blank =
decorative, shape, shadow) and `icon` (one symbol, sized, framed, coloured by a
theme token). **All of Lucide** is vendored (2,184 icons), with the table moved
out of the header into `vendor/icons/lucide_icons.cpp` and searched by halves.
`:name:` in any text draws a symbol on the web and the curated emoji in an
email. Details: [layers](/concepts/website/layers.md).

**The Builder.**
- A *Motion & interaction* section on every block (`src/ui/builder_motion.cpp`).
  It has the vocabulary's own lists with their descriptions, a reaction picker
  of the page's blocks, a list of who reacts to this block, and depth sliders
  that write one command on release.
- In a layered row, a small picture of the frame on which the selected layer
  is dragged.
- The Band section gained layout, height, video, drift and photo speed.
- The icon picker searches the whole symbol set by name.
- The canvas paints the document's own accent.

**The Storefront template** uses all of it on purpose:
- a layered front window;
- promises as symbols, arriving one by one;
- a pinned shelf of departments;
- numbers that count up;
- a sticky deck;
- a band whose cat symbol jumps when its button is hovered.

Every picture field is empty, because a template carries no assets.
`cat-store` fills them with original transparent SVGs drawn for Hormiga
(`demo-assets/shapes/`).

**Email.** A moving heading prints as its sentence (`plain()`): marks dropped,
a rotating slot's first option. `picture` and `icon` render. The motion fields
are web-only and listed in the field linter's EXEMPT with reasons.

**The seven bugs:**
- B1: map tiles on a `file://` page were OpenStreetMap's "blocked" picture, which
  loads, so no `onerror` ever fired. Such a page asks for no tiles and says why.
- B2: Save as template and the newsletter preview read the organization's theme,
  not the document's.
- B3: stats, quotes and icons on a coloured band ignored the band's ink.
- B4: gradient text contrast was judged against one end only; now against both.
- B5: `calendar_embed mode agenda` was ignored. It reaches the widget, which
  opens as a list.
- B6: nothing ever removed an asset from `site/assets`. A render now prunes what
  no page of any language asked for.
- B7: a photo narrower than 70% of its slot is warned about.

**The carousel arrows were not reproduced.** `tools/web_probe.py` (new: drives a
page in headless Chrome over the DevTools protocol) pressed them on every cat
site at two widths and they moved every time. What changed anyway: the live
preview keeps scroll and carousel positions across its reload, and an arrow
that cannot move is disabled, both hidden when the row fits.
[Discussion](/discussion/2026-12-05-the-arrows-we-fixed-by-reading.md).

**Seen by scrolling, not by a screenshot.** `tools/web_probe.py --shots` takes one
screen at a time while scrolling. A full-page capture never scrolls, and its
`vh` is as tall as the page. Going through the Storefront that way found:

- **No sticky element has ever stuck.** `html,body{overflow-x:hidden}`, there
  since 0.1, made the body a scroll container, so the header, the section bar,
  the facet bar, a deck and a pinned row all scrolled away. The fix is
  `overflow-x:clip` under `@supports`.
  [Discussion](/discussion/2026-12-05-the-header-that-never-stuck.md);
  [chrome](/concepts/website/chrome.md) now says so.
- **The wipe hid what it wiped.** Chrome counts an element's own `clip-path`
  when it decides whether the element is on screen, so a block clipped to
  nothing never arrived. The wipe now runs on the inner wrapper. Its window
  reaches 140px past the block, and a block that has arrived is no longer
  clipped (it had kept `inset(0)`, which cut every drop shadow off square).
- **A lazy picture with no size never loaded** under a clip. The renderer now
  writes every staged picture's own `width`/`height` (`site_image_size`: stb
  for photos, attributes or `viewBox` for SVG).
- **A pinned row was a fixed height.** Its height is now its sideways travel
  plus one screen, measured on the page.
- **On a phone, layered words covered their picture.** A frame with art opens
  an art band at its top, where the pictures keep their places, and the words
  follow below it. A layer's heading is set at display size.

Checked in the browser: the hover reaction (the cat jumps, the pin appears),
count-up, rotating words, the pinned shelf, sticky header and section bar, at
1280 and 412 pixels wide. `golden.sha256` was recaptured after checking that
each page's change was the `<noscript>` line alone (the stylesheet and script
change by design). The length budgets of `site.cpp`, `email.cpp` and `app.hpp`
were raised, with reasons, in `tools/find_long.py`.

**Split for the length ratchet.** The motion wrapper, bands and row layouts moved
out of `site.cpp` into `web_layers.cpp` (`fx_open`, `band_of`, `layout_row`).

Open: Q159 (Lottie), Q160 (variable fonts), Q161 (smooth scrolling). Not built
from the wishlist: tabs, a timeline, a vertical span, a type specimen, nav
dropdowns, a dark/light switch, a live motion preview in the canvas
([roadmap](/concepts/website/roadmap.md)). The colony's message is folded here
and deleted (rule 4).

# Calendar, round three: moving, tags, the views' edges; Save on the first press (2026-12-06)

The author, having used 0.5.2, asked for eight things; all eight are built and
were driven in the harness
([calendar-app, round three](/concepts/sections/calendar-app.md)):

1. **A held block moves** in Day, 3 days and Week: hold it still, drag it, in
   quarter hours and to another day; it lands as one batch, undone in one, and
   says where it went (`tl::moved_start`, `tl::move_commands`, tested).
2. **Tags on an entry's page**, and 3. **Hormiga's tag giving carried over**
   (`calapp_tags.cpp`): chips; a tag a layer gives in the layer's colour, a
   link not an x, a tap to the layer; what a layer gives and the entry lacks,
   offered; the database's tags suggested as you type, as chips under the box.
4. **Room to the right of the blocks in Day** (36 dp), only in Day.
5. **A row to step by in 3 days and Week**: ‹, the range, This week / Today, ›.
6. **Save on the first press.** Pressing Save ended the field, the keyboard
   went down under the finger, the sheet dropped, and the release missed.
   `CalUi::keyboard_cover` holds the keyboard's height from press to release.
   The harness gained a keyboard (`HORMIGA_SIM_KEYBOARD=<dp>`, `SimKeyboard`),
   which reproduced it, and proved the fix both ways.
7. **The sideways swipe** was not reproduced. The harness's new `probe` verb
   lists windows a sideways drag could scroll; Tasks had none, the hours did
   (by a scrollbar's width). The Calendar's body and hours now cannot scroll
   sideways (`CalUi::pin_sideways`).
8. **Tags on a task's subtitle and a Filter** beside Someday / Today /
   Tomorrow: layer and tag chips with counts; tasks carrying all the picked
   ones stay ([tasks](/concepts/sections/tasks.md)). The task Edit sheet uses
   the same tag field, kept until Save.

Found on the way, before shipping: the tag suggestions were outlined in colour
0, transparent, so they were invisible buttons; an outlined chip with no colour
is now drawn in the text colour. Why the two shipped bugs got out:
[what the harness could not feel](/discussion/2026-12-06-what-the-harness-could-not-feel.md).

**Recorded, not built.** The author likes Save to folder and the folder
browser and wants that flow for Maps and Notes
([sibling apps](/concepts/sections/sibling-apps.md)); and foresees several
`.miga` open at once, organised as layers, with other people's calendars
imported, shared, hidden, kept secret, people added and removed, asking that
Hormiga Server handle it: **Q162**, leaning to one database per sharing
boundary, a layer that may be a whole database, and a server that holds rooms
without knowing which ones one person reads together.

## 0.5.3 shipped (2026-12-06)

- **Commit `c5faede` (the work and the version), tag `v0.5.3`.** The author:
  *"release as new github thing plz"*. Staged as in 0.5.2: this work's files
  whole, and the shared ones (`CMakeLists.txt`, `log.md`,
  `developer_questions.md`, `discussion/index.md`) as HEAD plus only this
  work's lines, so the station, website and LAN sessions' work stays out.
- **Built from the commit in a folder of its own** (a worktree of `c5faede`,
  Void Maiz `10d76a2` and Void Palabra `2da33cf` exported from `origin/main`,
  junctions to the clean siblings, the release key copied in). 73 of 73 tests
  and every lint passed there; in the shared tree `hormiga_file_length` fails
  on other sessions' files, which are not in the commit.
- **Windows installer:** `f25ea7cd…`, 18,826,248 bytes; both `.exe` from the
  clean build, the shipped text from `git archive` of the commit (0.5.2's file
  list plus one discussion entry); the `.nsi` equals 0.5.2's with versions
  masked, once the Start-menu shortcuts were added back by hand.
- **APKs:** four, version code 503, the Hormiga key (`37d0ee24…`): Hormiga
  `4d203104…`, Calendar `4a6d6d7d…`, Maps `68e2dc96…`, Notes `1b1e4bd6…`.
- **Runners:** linux-x64 built (`556e71d0…`, the download matched). macos-x64
  built but **its upload failed** (`CreateArtifact: ENOTFOUND`, GitHub's side),
  and the token cannot re-run a job, so 0.5.3 has no macOS archive until the
  author re-runs it from the Actions page. macos-arm64 cancelled (the retired
  `macos-14`, unchanged). CI on `main` passed.
- **Feed:** Windows and Linux; `releases/latest/download/void-updates.json`
  says `latest 0.5.3`, and the stable Calendar APK URL serves `4a6d6d7d…`.
- **Two slips on the way, no harm done:** `python -` hung the shell again (a
  heredoc to stdin; the rule is a script file), and a `printf` turned `\22` in
  a Windows path into a control byte.

**Not done:** the round-three features on a real phone (the author has the
APKs now); a macOS archive for 0.5.3.

# Reticulum everywhere: the ruling, the plan, and Reticulum over TCP (2026-12-07)

**The author's ruling** (in a conversation about reaching a home server from a
phone on mobile data, with no router login at hand): Reticulum is the network
for members and servers alike; a server that has an open port should help the
whole Reticulum network, with its bandwidth under the owner's control; a
server is *"a device that's always nearby"*, *"a reliable node, not like, the
CENTER or the BRAIN of everything"*; nearby device-to-device sharing stays the
priority and must work with no Wi-Fi and no data plan; the tested LAN sharing
must keep working. Also asked, for the plan: post-quantum tools, DDoS buffers
on top of Reticulum's own, a GUI for the server, website hosting considered,
storage limits per application, media as blobs any device may hold, and
Hormiga Media (a NAS with tags and links) kept in mind, not built.

- **Q114 answered (yes)**, into [network posture](/concepts/foundation/network-posture.md)
  as the ruling of 2026-12-07. **Q163–Q166 opened**: which public entry points
  and who runs ours; how much a station carries for others; a storage budget
  per application; a server's destination in the database.
- **The plan:** `plans/reticulum-everywhere-2026-12-07.md`, phases R1–R8, with
  what already exists checked first. Most of the stack is built: Palabra's node
  has links, Resources, transport and pipes; Hormiga's radios already run
  members over it with a room proof. Missing: a TCP interface, announces safe
  for a public network (the radio path's announce carries the person's name),
  a Reticulum identity per database, the station on Reticulum.
- **Measured before building:** Palabra's HDLC pipe carried over TCP speaks to
  the reference's `TCPServerInterface` unchanged, and two of our nodes that
  both dial out to a reference transport node link through it.
- **R1 built: `sync/rns_tcp`**, Reticulum over TCP as host code for Palabra's
  node (Palabra's contract: the host carries pipes). Clients keep a connection
  to an entry point and dial again with backoff (2 s after a drop, then 5 s
  doubling to 5 minutes), each dial on its own short thread so a slow name
  lookup never stalls the node. The server accepts many connections, each its
  own interface so the node routes per connection as the reference does, with
  caps in total and per address, an outbound buffer cap (a peer that stops
  reading is dropped), and a frame cap. **`hormiga_rns_tcp`** (label
  `network`): our client to the reference's server, the reference's client to
  ours, two of our nodes through a reference transport node and through our
  own, a 60 KB Resource through ours, and a client that starts dialing before
  its entry point exists. All six pass. The test skips the reference's three,
  and says so, where `rns` is not installed.
- **The LAN path is untouched**: no source the app builds changed; R1 adds a
  test target only. R2 wires it in.
- **A test station outlived its test** (found when the author changed Wi-Fi
  networks): the loopback script of 2026-12-05 killed the shell wrapper, not
  the Windows program inside it, so a `server run` kept listening for a day. It
  held a throwaway database behind a room proof. The script now stops every CLI
  it started on any exit. Scratch tooling, not shipped.
- **Offered to Void Hammer**, which owns sockets: a message beside its root.

**Later the same day: R2, and a swarm (Void Fruta) for the parts that could be
checked exactly.**

- **R2 built: members over Reticulum on any interface** (`app/lan_radio.cpp`).
  A device with entry points (`profile/rns/entry_points.txt`, edited by the
  new `effect rns-entry add|list|remove <host:port>`, or `HORMIGA_RNS_CONNECT`
  for tests) dials them, re-read every ten seconds; `HORMIGA_RNS_LISTEN` makes
  it an entry point too, with transport on. With the network on, the public
  announce is only **a room tag**: a keyed hash of the room key and the hour,
  so it rotates and a stranger can tell neither who nor which database. A
  link opened on a tag starts with a **challenge** (`HZC1`, a MAC over the
  link id with the room key); only after checking it does the other side send
  its member proof (`HZP1`), so a device without the room key learns no name
  and no fingerprint. Of two members who hear each other's tag, the lower
  destination opens the link. The radio's older announce and flow still work,
  for devices on an older version. At most 16 unproven links at once.
  **`hormiga_rns_members`** (`tests/rns_members_e2e.sh`, label `network`):
  two members with the LAN beacon off sync both ways through an entry point
  alone, and a reference Reticulum observer on the same entry point hears two
  announces that name no one. It passes; so do the LAN, sync, station and
  interop tests after it. The log says "over the internet" for such a link.
- **The swarm**: eight fruits to DeepSeek flies, each answer judged by an exact
  check (compile and run against a harness written first; every quote found at
  its line). What it brought: `sync/meter` (the transit meter for R3),
  `server/device_probe` (the wizard's first page; `voidhormiga-cli server
  probe` prints it, never a host or user name), an adversarial review of
  `rns_tcp` whose eight findings were all real and are fixed (POSIX `poll()`
  instead of `select()`, a frame budget per pump, a checked non-blocking
  switch, the outbound cap per frame, backoff that climbs on accept-and-drop,
  a final `close()`, a thread start that may fail, and silent connections that
  give their slot to a newcomer when the entry point is full; no plain idle
  timeout, which would cut off other applications' quiet clients), the
  reference's own ingress defences for R3 to mirror, and four surveys
  (torrent-client screens, setup wizards, packaging, router mapping) for R4–R6.
  Summary and trust levels: `plans/reticulum-everywhere-swarm-2026-12-07.md`.
  The reference's source excerpts stayed in scratch space.
- **Two slips the new tests caught:** the Reticulum test peer and three smokes
  linked the GCC runtime dynamically, so they ran only with a compiler on PATH
  (`0xc0000139` under ctest); they now take the static runtime like the CLI.

**Then R3, with a second swarm.**

- **R3 built: the station on Reticulum.** station.json gains a `reticulum`
  block (`port`, `open`, `entry_points`, `transit_bytes_per_second`,
  `transit_bytes_per_month`; `server set reticulum.*`). Palabra's node is one per
  process and every organization is its own process, so a station runs **one
  transit**: `voidhormiga-cli server transit` (unit `voidhormiga-transit`,
  `DynamicUser`, its own state folder), a Reticulum transport node that listens
  on the port (every interface when `open`, loopback otherwise) and dials the
  upstream entry points; each organization's `server run` dials it on loopback.
  `install` writes and starts the unit, and opens the port in ufw only when
  `open`. [Station](/concepts/platform/station.md) has the section.
- **The defences an entry point needs, in `rns_tcp`**: every connection from
  the internet (loopback is exempt) passes a new **ingress gate**
  (`sync/ingress`): announces and path requests per connection at the
  reference's own thresholds, with its 15 s penalty and its 128-hop limit, and
  IFAC-flagged packets dropped. The path-request destination was derived and
  checked against the reference. And the **meter** caps what is taken in, rate
  and month, by leaving connections unread so TCP slows the senders.
  `Tcp::totals()` counts it all for the log and, later, the screen.
- **`hormiga_station_rns`** (`tests/station_rns_e2e.sh`, label `network`): an
  organization on a station and a member sync with LAN presence off on both
  sides and no station line, through the transit alone. It passes; so do the
  members test, the interop, LAN, sync and station tests after it. It stops
  its Windows programs by their own process id, since `kill` on the shell's
  wrapper did not (2026-12-05).
- **The second swarm** (four coders, one adversary; 10 calls, about 370k
  tokens, 8 minutes, 5 bruises before 5 passed). The adversary reviewed R2's
  privacy and found four holes, all real: the older announce, replayable over
  the internet to make a device name itself; links we opened on a copied tag
  escaping the cap; two maps that grew without end; and one stable destination
  per device, so announces can be linked across hours. The first three are
  fixed (the older announce is ignored while the internet is on; unproven links
  capped both ways; the maps trimmed). The fourth needs Palabra (a destination
  that rotates), and is recorded as a limit:
  [discussion](/discussion/2026-12-07-the-privacy-we-tested-from-one-side.md).
  The coders wrote `sync/ingress` and, for R6, `reach/natpmp` (NAT-PMP and PCP
  MAP, byte for byte, and the UDP exchange), `reach/igd` (UPnP IGD as text:
  SSDP, the device description, SOAP) and `reach/address` (address kinds,
  CGNAT, and the ladder of ways a server can be reached), each against a
  harness written first, now its test (`hormiga_ingress_smoke`,
  `hormiga_natpmp_smoke`, `hormiga_igd_smoke`, `hormiga_reach_address_smoke`).
- **What reading the flies' code found** before it went in, each now in a test
  where a test can hold it: the gate passed IFAC-flagged packets unlimited (the
  spec said so; the spec was wrong: one bit would skip every limit); the
  NAT-PMP exchange accepted a reply from any address (now a connected socket,
  as RFC 6886 requires) and used `select()` (now `poll()`); the SOAP reader let a
  forged chunk size wrap past its bound, and refused HTTP/1.0 routers.
- **R6 is not wired yet**: the reach modules are built and tested, and nothing
  calls them; the server's network page and a `server reach` verb come next.

# Hormiga Pagina: the brief, the research, the bestow fixes (2026-12-07)

**The author's brief:** Hormiga Pagina, an authoring front-end that replaces
Notes: *"a normal Google Docs-style editor, except every reference is a live
node in the graph, and the document itself is a rune"*, desktop first, with
meeting notes as the flagship template. The brief asked for a research pass
before any design, every claim checked against the code. Written up as
[Pagina](/concepts/sections/pagina.md), **proposed, not built**, with ten
decisions as Q167–Q176.

- **What the research found**, against the brief: a launch mode is a
  *flavour*, and every flavour but Full is a phone, on the desktop too (Pagina
  is the first with a desktop layout); glyph `presentations` exist in Void Core,
  are read only by Void Maiz (`canvas`) and fit chips without a second
  mechanism; a Builder document is a mantle, and a link lives inside one
  mantle, so a chip cannot be an edge from a website to a contact (hence Q167:
  documents in the data mantle, like notes and canvases); there is no hidden
  tag, and the 2026-09-13 ruling went the other way (Q170); the user graph is
  used nowhere, and tag suggestions are rightly about the data, not the
  person (Q174); tasks have no assignee (Q172); Palabra merges per field, so
  two people in one paragraph conflict, and its Fugue sequence cannot yet be
  reached through the dispatcher (Q171); there is no PDF path (Q175); and the
  editor itself, unaddressed by the brief, is the largest piece (Q173).
- **Audited by a Void Fruta swarm** before designing on it: 42 claims, each
  answer admitted only if its quotes stood at their lines in the committed
  files; 27 confirmed, 15 true with a qualification, none contradicted.
  Committed text only was sent. The qualifications changed the design (see
  `plans/pagina-research-swarm-2026-12-07.md`); one of them found the glyph
  name `page` already taken by the website's pages, so the document glyph is
  `pagina`.
- **The five calendar-layer inconsistencies the brief listed were real, and are
  fixed** (the brief asked for them first, and they wait on no Pagina decision):
  a `color:` is now given live by every giver and written by none
  (`bestow::live_only`, `written_tags`, layers in `given_values`); the layer
  page reads `receivers_memo`; the phone no longer offers a giver's colour; the
  `calview` registry declares the `bestow` editor; the words name the giver
  (`giver_noun`, `receivers_phrase`). And a sixth the brief did not list: the
  calendar's own copy of `on_layer`, now `on_layer` itself, which asks a new
  `on_calendar` (a database's own dated kinds included). `trash_smoke` and
  `spine_smoke` test it.

# Hormiga Calendar on a desktop (2026-12-07)

The author asked for the phone's Calendar as a desktop application (Windows and
Linux), with its philosophy and its UI/UX, everything on the phone synced and
present, *"mostly tasks, as tasks are unique and not really on the current
hormiga desktop thing"*; the full Hormiga stays the overview of everything
([calendar-desktop](/concepts/sections/calendar-desktop.md)). Built in the
same session as the Pagina research, by another agent, and kept out of its way:
new files under `src/desk/`, and a few lines in the shared ones.

- **`voidhormiga-calendar` (and `--app calendar`) opens a desktop window**
  (1320×840, titled Hormiga Calendar) instead of the phone-shaped one;
  `--phone` and its kin still play the phone's. The other flavours are
  unchanged. `HormigaApp::desk_cal` holds it; `frame()` hands over to it as it
  does to the phone.
- **Translated, not redrawn**: a sidebar that stays (Create, a small month, the
  views with their keys, the layers, the rest), a toolbar (Today, ‹ ›, the
  month, Find a month, the views, Tasks), Tasks as a pane beside the calendar,
  the phone's pages in a panel on the right, press-and-drag to draw, move and
  stretch, a span of days dragged in Month, a quick popover where you clicked,
  Google Calendar's keys. The table of each translation, and why, is in the
  concept.
- **Underneath it is the phone's `CalUi`**, in a `PhoneUi` the window owns (not
  `app.phone`, so the app stays a desktop app). One change to it: `make` takes
  a last day, so a dragged span is one entry with an `end_date`.
- **Tasks on the desktop**, the author's point: the pane lists them in the
  phone's buckets, adds them in a line that keeps the cursor, ticks them in the
  box, and **plans one by dragging it onto a day or an hour** (an hour of it,
  on the quarter hour; one batch, one undo); a right-click holds the rest.
- **Its own cache of the same `.miga`** (`wc_cache_app()`, `hormiga-calendar`),
  so it and Hormiga can have one database open side by side; it **takes turns
  through the file**: on leaving the front it writes its changes in (when the
  file did not change meanwhile), and on coming back it reads or merges the file
  (`resumed()`). The full Hormiga does not take turns yet: **Q178**.
- **A crash caught before shipping**: the Tasks pane read the task list before
  a quick-added task was dispatched, and dispatching reprojects the scene, so
  the rows held dangling pointers. The phone's pane already read it after; the
  desktop's now does too.
- **A harness finding**: a scripted `drag` straight after typing jumps the
  pointer and presses in one frame, and ImGui, having seen keys, ignores hover
  until the mouse moves, so the press missed the task's row. A real mouse
  always moves first; a script now puts a `move` before such a drag.
- **Driven in the harness** (Month, Week, drawing a block, the popover, Tasks,
  a task dropped on an hour and on a day, the entry's panel, a span in Month,
  the right-click menu) with no ImGui errors. **Not yet driven:** its letter
  keys (the harness types only Enter, Back, Escape and Backspace), the two apps
  side by side on one file, and a Linux build.

## 0.5.4 shipped (2026-12-07)

- **Commit `cd7e57c` (the desktop Calendar and the version), tag `v0.5.4`.** The
  author: *"release these as a new version and new update and stuff. git push
  and release."* Staged as in 0.5.3, from a working tree other sessions share:
  this work's files whole, and the shared ones (`app.hpp`, `app.cpp`,
  `calapp.cpp`, `CMakeLists.txt`, `find_long.py`, the sections concepts,
  `developer_questions.md`, `log.md`) composed as HEAD plus only this work's
  lines and written to the index (`git hash-object` + `update-index`), so the
  working tree was never touched and the station, website and Pagina sessions'
  work stays out.
- **Built from the commit in a folder of its own** (a worktree of `cd7e57c`, Void
  Maiz `10d76a2` and Void Palabra `2da33cf` exported from `origin/main`,
  junctions to the clean siblings, the release key copied in). 73 of 73 tests
  and every lint passed there; the release binary opened the desktop Calendar.
- **Windows installer:** `dcb5ee8e…`, 18,988,433 bytes; both `.exe` from the
  clean build, the shipped text from `git archive` of the commit (0.5.3's file
  list plus `calendar-desktop.md`); the `.nsi` equals 0.5.3's with versions
  masked, once the Start-menu shortcuts were added back and the Palabra comment
  corrected to 0.1.0 (Mago read 0.2.0 from Palabra's uncommitted manifest again).
  The Start menu's *Hormiga Calendar* (`--app calendar`) now opens the desktop
  window.
- **APKs:** four, version code 504, the Hormiga key (`37d0ee24…`): Hormiga
  `00f1dbe0…`, Calendar `926c7345…`, Maps `87784ce2…`, Notes `2c656eea…`.
- **Runners:** linux-x64 built (`ddc4ab18…`, the download matched) and macos-x64
  built; macos-arm64 cancelled (the retired `macos-14`, unchanged). CI on `main`
  passed.
- **Feed:** Windows and Linux; `releases/latest/download/void-updates.json`
  says `latest 0.5.4`, and the stable Calendar APK and Windows installer URLs
  serve this release's files.
- **A desktop shortcut for the author**, outside the repo: a copy of the
  release's staged files in the user's local programs folder, and *Hormiga
  Calendar* on the desktop (`--app calendar`, the Calendar's blue square as its
  icon, made from `android/res/calendar`). It ran from another folder with only
  Windows on the PATH.

**Not done:** the desktop Calendar on a Linux screen (the archive is built, not
yet run); its letter keys driven by a script; an Apple Silicon build.

## A phone that rests, and a Discover that says why (2026-12-07)

- **The report.** The author: *"i tried sharing from my phone, and on the
  computer, it couldn't find anything"*, and *"sharing a database drains battery
  super quick"*; no logs. Reviewed both ends' networking; the why is in
  [the phone that never rested](/discussion/2026-12-07-the-phone-that-never-rested.md).
- **Measured on the author's computer:** multicast passes on the Wi-Fi (other
  devices' mDNS arrived), and every installed Hormiga has a firewall allow rule
  on the network's profile. So the likeliest cause is the phone itself: asleep or
  in the background, its process is paused and the beacon stops.
- **The Android shell rests** (`android/src/main_android.cpp`): it draws at
  the screen's rate only while something moves (a finger, a glide, a scroll,
  typing, and 2.5 s after any touch or system event) and otherwise wakes four
  times a second, enough for the LAN's own rhythm (3 s announcements). The
  multicast lock is held only while the app is in front (focus and resume take
  it; pause lets it go). While sharing or joining, the screen stays on
  (`LanRuntime::wants_screen_on`, `AWINDOW_FLAG_KEEP_SCREEN_ON`), and only then.
- **The phone's sharing screen says so** (`phone/phone_migos.cpp`): keep Hormiga
  open while someone joins, and this phone's address, for the other device to
  type.
- **Discover answers "nothing"** (`ui/share.cpp`): after eight seconds with
  nothing found it says what keeps devices apart (the sharing device asleep, a
  different Wi-Fi, the Windows firewall on a desktop, public Wi-Fi), shows this
  device's addresses, and asks by address (`addr` or `addr:port`, the share
  port by default). It is the same join: the code on both screens and the
  host's Allow. The desktop Share window shows this computer's address too.
  Discover still never announces while looking.
- **Driven in the harness:** the desktop Calendar, with no beacon so nothing
  could be found, showed the help after eight seconds; typing `127.0.0.1` asked a
  CLI host sharing on this machine, which allowed it and sent the database, and
  the joined database opened. A harness note: a single `sleep` longer than a
  second looks like the window being reopened to the eight-second timer, so the
  wait is stepped in half seconds. The Android objects compile.
- **Not verified on a phone.** The frame rate at rest, the battery use, the
  screen staying on while sharing, and a laptop finding a phone that shares:
  for the author to try. Released as 0.5.5.

# Hormiga Pagina: chips per modality, through one gate (2026-12-08)

The author: continue Pagina, alongside other agents working on it. Another
session had the model (`domain/pagina.hpp`, `domain/page_templates.hpp`,
`tests/pagina_smoke.cpp`, the first milestone's item 1) in progress and
uncommitted, so this one took item 3, the chip renderer, in new files only,
and touched none of theirs.

- **`src/render/chips.hpp`**: a chip read in `interactive`, `web`, `email`,
  `print` or `plain`, with `resolve` the one place its target is read and the
  renderers seeing only what it returns (a label, a line, a date: the shape is
  the enforcement, as in `published.hpp`). Outside the device a target is named
  only if it is not `kinds::withheld`, not a Pagina document or paragraph, not
  hidden by `web-hide`, and is an event or carries `clearance:public`. What is
  held back reads as a neutral word in the page's language (*someone*, *a task*;
  *alguien*, *una tarea*) or as nothing, with no title, rune name or class that
  spells one. Inside, a trashed target resolves to its receipt through an index
  built once per render. A paragraph's marks and external links render too
  (links only to `http(s)`); `plain` is gated, being a copy that leaves.
- **`tests/chips_smoke.cpp`** renders a paragraph naming every withheld kind in
  every outgoing modality under every hint and finds none of their titles or
  names. **The test was checked by breaking the gate**, six ways in a scratch
  copy; one break survived the first version (dropping the
  `kinds::withheld` check), because no target was both always-withheld and
  consented, so a task, a note and a document tagged `clearance:public` were
  added and it fails now. The same pass found an event's `card` printing its
  date twice (an event's directory line is its date); said once now.
- **Built and run standalone** against the built Void Maiz, while two other
  sessions' builds were running; registered as `hormiga_chips_smoke` beside
  the notes test. Layering, public, i18n, NFC and host-seam lints pass.
- **Q179 opened**: a printed document's audience. As built, `print` is public,
  so minutes printed for the board that met read *someone* for every attendee
  without consent. Lean: a *members* print chosen at export, never inferred.
- **Q179 answered the same day, and folded into the concept.** The author:
  *"prints aren't necessarily public, they could be private as well, like on a
  personal printer. however, either way, maybe chips themselves can have tag
  filters or something so we only select what we want?"* So the gate has two
  axes beside the modality: the **audience** (`public` or `private`, chosen at
  export; `web` and `email` always public; a private export names everything,
  tasks and notes too, and links nothing) and a **tag filter** over chip
  targets that alone decides for a private audience and only narrows for a
  public one. The tests try six filters against every outgoing modality asked
  to be private, and none widens what the public reads.
- **A false claim caught by breaking it.** The filter was first written to
  *fail closed* on a malformed expression, with a test. Breaking the catch
  changed nothing: Void Core never rejects an expression (`vc_tag_match`
  returns -1 only for a malformed tag bag; `(board` reads as `board`, a lone
  `!` matches everything), though Void Maiz's `embed.hpp` says `tag_match`
  throws on malformed input. The claim and its test were replaced by what is
  true: the filter only narrows, so a half-typed one can at worst name more of
  what a private export already shows. A gap to raise upstream: the filter
  grammar has no way to say an expression is not one.
- **A document as one file** (`render/pagina_html.hpp`, the milestone's item 5,
  on Q175's lean): HTML with a print stylesheet, or plain text, every chip
  resolved once through the gate. The template's roles are header lines made
  from the document's edges, and pass the same gate, which a test proves by
  breaking: printing the roles' titles directly fails it 13 ways.
  `chips::Options::held` counts what was held back, for the export screen to
  say before anything is sent. `tests/pagina_html_smoke.cpp` exports meeting
  notes every way: public (web and email asked to be private, too) leaks no
  private name or task, private names all and ticks the task's to-do, a filter
  narrows it, and the plain text is checked whole. The export screen is not
  built: it waits on the desktop Pagina.
- **A document gives, by role, along its own edges** (the milestone's item 2,
  `domain/bestow.hpp`, additive): `bestows` to what it references,
  `bestows_attendee` to everyone at the meeting, `bestows_task` to the tasks
  assigned in it. `covering` reads the receiver's edges and `receivers` the
  document's, O(degree), so the third giver adds no scan; `written_tags_for`
  is what a "give them" path writes, per receiver. `tests/doc_giver_smoke.cpp`;
  breaking the roles fails it 15 ways and reading edges in either direction 2.
  `spine_smoke` (built from the build's own flags into scratch space, the
  shared builds being busy) and `trash_smoke` pass over the change, and the
  app's files that use the givers compile. The registry's `bestow` editors for
  a document wait for the `pagina` glyph's registration.
- **The editor component is in Void Maiz** (the milestone's item 4, its first
  half; the author: *"sounds good, continue"*, to building it there first, as
  the piece that collides least). `voidmaiz/prose.hpp` (recorded in Void
  Maiz's own log): a page of paragraphs with marks and styles, chips as atoms
  drawn live by a registry, `[[` completion. Its commit is a list of changes
  that maps onto Pagina's commands one for one: set a `para`'s `runs`, make a
  `para` keyed between two kept ones, trash one. A handshake names the
  paragraphs Hormiga made, so an undo across a commit cannot make one twice.
  The risk was found by reading the seam, and a test now pins it. The desktop
  Pagina that hosts it waits on item 1.

# Hormiga Server, checked as if it were already attacked; the sync handshake goes post-quantum (2026-12-08)

The author: check Hormiga Server's readiness, *"because once something is
available to the internet, then it'll likely instantly come under attack"*,
and make sure it is *"not just about getting on the internet, but providing
protection AFTER one is on the internet"*. Then the ruling: **assume RSA and
elliptic-curve cryptography are not very secure any more; keep them as an
extra padding layer.** Also: make sure everything builds, that everything can
be driven from the CLI, check Void Palabra for what post-quantum work exists,
and use Void Fruta swarms (other agents working beside this one). The author
allowed code in Void Palabra the same day.

- **The review**: `plans/hormiga-server-security-review-2026-12-08.md`, by hand
  first. Four exploitable faults in the station's listener were fixed that
  morning:
  - (A1) The handshake slot was freed when the handshake ended, though the
    handshake proves nothing. The slot is now held until the room proof
    passes (`Session::release_slot`). The room proof could be dripped a byte
    at a time; it now has a deadline for the whole proof. 1 MiB was allocated
    before a length was checked; the check comes first now. A thread the
    system would not start threw and ended the process; that is now caught.
  - (A2) A link was reserved under a member's key before its holder had proven
    anything, so a stranger who had seen the key could hold that member out.
    Nothing is reserved before the proof now; the link is capped by
    `HORMIGA_LINKS` from the station profile.
  - (A3) IPv6 was counted per address. It is counted per /64 now
    (`sender_group`).
  - (A4) One sender could spend the transit's whole meter. Each sender now
    has a share: a quarter of the rate, a sixteenth of the month.
  - Smaller fixes: Argon2 costs read from a vault or backup are bounded. A
    radio frame's decompression is bounded. An avatar cache name must be
    16 hex.
- **The swarm**: `plans/fruta-server-readiness-2026-12-08/` (checks, planter,
  harvest). 34 files were read as an adversary, 12 as a quantum attacker, plus
  a CLI audit and three plans. 50 fruit eaten, 2 rotten and replanted. Each
  finding must quote the file exactly. Severities ran high, so every finding
  was checked by hand.
- **Real, and fixed:**
  - A database's `key_file` could name any absolute path to overwrite
    (`database_file` refuses `/ \ :`, `.` and `..`).
  - Vault secrets arriving at a join overwrote different local ones; now
    they warn.
  - The room proof was replayable for ever (below).
  - `lan-share approve` admitted whoever came. It asks for the code to be
    typed now; `approve-unverified` is for test scripts, and says so.
  - A spent monthly meter never saw the month end (`Meter::roll`).
  - Opening a bundle deleted the live store before the new one had opened;
    it opens into `.opening` and renames over now.
  - A bundle path with an embedded NUL was judged as one name and written as
    another; control characters are refused now, and a rune's extra files go
    through the same gate.
  - A restore that could not rename deleted the old database; it is moved
    aside now.
  - The vault wrote by remove-then-rename; it is one replacing rename now.
  - `.peerkey` was not owner-only.
  - The preview server read `//etc/passwd` in host mode and answered any
    Host header. A DNS-rebinding page could have read it; it answers only
    127.0.0.1 and localhost now.
  - A UPnP reply cut off inside its headers made `substr` throw, and a URL
    with a line break split our request.
- **Checked and not defects:**
  - a curl argument (`url_ok` gates it);
  - nlohmann `get` on numbers (a cast, never a throw);
  - `referenced_files` (confined to the database's folder);
  - `generichash` output lengths;
  - Palabra's reconcile answering an empty list with everything (that is a
    first sync, behind the room proof).
- **Handshake v3, post-quantum, X25519 as padding** (`src/sync/peer.cpp`,
  [security](/concepts/platform/security.md) §4a):
  - KEMTLS-style mutual authentication with X-Wing, since libsodium has no
    post-quantum signature.
  - An ephemeral X-Wing key for forward secrecy.
  - A static X25519 DH mixed in as padding.
  - An HKDF-SHA256 chain over a BLAKE2b transcript, five messages, and
    identities sealed.
  - The short code is MANA-IV (one nonce committed before the other is seen).
  - A channel binding, which the room proof is bound to now.
  - Protocol 1 is refused, with a message an older Hormiga prints.
  - Each device has an X-Wing key drawn on its own: `profile.kem`, and the
    third 32 bytes of `.peerkey`.
  - Member rows gain `kem` (the key proved at the join), and station lines
    gain `pq=`. A link proving another key is refused.
  - `sync/peer_detail.hpp` exposes the handshake on a bare socket for tests,
    so hostile-peer tests stop carrying a copy of the protocol.
  - Tested: a full man in the middle (the codes differ, and each side proves
    the middle's key), a bit flipped in each message, a claimed key, protocol
    1, and fresh codes.
  - The design the swarm proposed had a flaw: its code could be ground. It
    was not used.
- **libsodium 1.0.22 vendored as source** (Q67 closed): signature checked, a
  CMake translated from its `build.zig`, one build for every platform.
  libsodium's own tests pass.
- **Void Palabra** (its own log): it has no post-quantum code yet. The X-Wing
  inner seal is designed there and not built; that is still the case. Today's
  changes: the node caps inbound links (`Options::max_inbound_links`, 256),
  cancels a resource over `max_resource_bytes` (512 MiB), and `SyncLinks`
  caps sessions. Palabra's `sync/session.cpp` findings (an unbounded `want`;
  a `delta` accepted outside range mode) are left for whoever has that file
  open; the swarm's text is in the harvest.
- **The CLI**:
  - `lan-members [--json]` lists the registry with each member's
    post-quantum pin;
  - `profile` prints the post-quantum fingerprint;
  - `lan-station add` takes `pq=`;
  - `station-run` prints the full line.
  - `server transit status [--json]`: the transit's settings, and the
    counters it now writes to `status.json` in its folder each minute.
  - Still missing, by the audit: `server logs`,
    `update --rollback`, a sync status, room key rotation (Q80), a pending-join
    list.
- **Questions**:
  - Q150 answered and built;
  - Q67 closed;
  - Q152 updated (protocol 3, still unreviewed);
  - Q180 opened: members who joined before protocol 3 have no pin (lean: pin
    on first proof).
- **The machine around Hormiga** (review D):
  - `server doctor` now checks the host. Is ufw on? Is SSH password login
    off? Are automatic security updates on? Is anything listening on a port
    the station did not open? Each check reads and changes nothing; one that
    needs root says so.
  - Caddy sends `Strict-Transport-Security` (a year, no subdomains, no
    preload) and a CSP that restricts only what no Hormiga page uses.
  - Both units filter system calls (`@system-service`, not `@privileged`),
    forbid writable code, and hide other processes.
  - **None of this has run on a real Ubuntu machine yet.**
- **Discussion**: [proofs bound to what never changes](/discussion/2026-12-08-proofs-bound-to-what-never-changes.md).
- **`credentials_key`** was derived from the X25519 secret alone, so whoever
  could compute that secret from the public key could open the saved logins.
  It now comes from both secrets. A vault sealed the old way opens with the
  old key once and is resealed (`profile::unlock_credentials`, used by the
  app, the farm effects and the farm CLI). No test covers the migration yet:
  the profile code does not link into a small test.
- **Still classical**:
  - the Reticulum path;
  - the room key (never rotated, Q80).

# Hormiga Plaza begins: tags given person to person, and the tags share (2026-12-09)

The author: keep going on Hormiga Server, and start **Hormiga Plaza**,
*"an application for JUST sharing things"*. It is the device's manager of
databases, and nearby people on an open, local plaza give each other tags
instead of friending. A separate page maps tags to whole databases with a
right. A station is now the main path, the LAN the backup and Bluetooth the
worse one. The brief and the design are in
[plaza](/concepts/sections/plaza.md); the questions are Q181 to Q190.

- **Built: the book** (`domain/plaza.hpp`). It is a small Void Core document
  beside the profile, never in a database, and every change to it is a
  dispatcher command. It has four kinds: a tag I can give, a gift, a grant
  (tag → databases, `*` minus `except`, view < edit < share), and a tag given
  to me. People are named by their post-quantum pin, never by a name anyone can
  copy. Tags add and never subtract; the strongest right wins and names the
  tags that gave it. `tests/plaza_smoke.cpp` resolves the author's own example
  policy (made generic) and checks taking back, giving again, replacing and
  removing a grant, the book surviving export and import, and refusing a label
  or database name that could break a command or name a path.
- **Built: tokens** (`sync/plaza_token.cpp`). A tag's key is derived one way
  from the X-Wing seed: BLAKE2b keyed by the seed gives a master, and BLAKE2b
  keyed by the master gives one tag's key. A token is `crypto_auth` over the
  tag, the receiver's pin and an epoch. It is symmetric, so it holds under the
  2026-12-08 ruling. It is checked against the tag, the person, the epoch and
  the giver; moving the epoch on revokes every token of the tag at once.
- **Built: `voidhormiga-cli plaza`** (`main/plaza_verbs.cpp`): `me`, `tag new |
  retire`, `give`, `take-back`, `grant`, `ungrant`, `access <pin>`, `who <db>`,
  `book`, `tags`, and `databases`. That last one is the transfer page's first
  line on a terminal: for each database here, does it reach a station? Every
  verb takes `--json`. Driven end to end on a scratch profile; it found that
  two databases with one file name are one name to the book (Q188).
- **Designed, not built**: the open plaza on Bluetooth, which advertises
  nothing stable, fetches cards over GATT, is visible only while open (Q182),
  never relays, and has no iOS radio yet. The giving moment is one
  protocol-3 session in which **both screens show the code** and the giver
  compares it with the person in front of them, which defeats a relay as well
  as a man in the middle; after that, never again. Access by policy is the
  existing join with the approval given in advance. Edit and share need a
  write key and an admit key (Q184), built with room key rotation (Q80); until
  then *view* is a promise the app keeps, and the pages say so. Then the
  ladder's rank, and Hormiga Server's backends (tunnel, cloud, storage) reusing
  the SigV4 and Cloudflare clients publishing already has.
- **Fruta**: a research orchard of six designs on the deep model (Bluetooth
  mesh, bestowal, access, the ladder, server backends, the pages) and a
  red-team review of the concept (`plans/fruta-plaza-2026-12-09/`). Their
  designs were read and folded in by hand. Where one contradicted the code
  (a fly gave `crypto_auth` 16 bytes; it is 32) the code won.
- **What the red team changed** (16 threats on the first draft of
  plaza.md):
  - Its strongest point: a card carrying the long-term key makes a person
    followable for life. Cards now carry a throwaway key, and people who
    already know each other recognise each other by pairwise secrets.
  - Both people confirm the code. So a look-alike is caught (the real
    person's phone shows no code), and each moment gets one attempt.
  - A station holds hashes of tokens, never a tag key, so it can check a gift
    but not mint one.
  - A database is *offered*, not pushed: one tap the first time.
  - A station line is a proposal, never a silent redirect.
  - `*` covers only the databases that existed when the grant was made
    (Q190).
  - Children: guarded profiles (Q189).
  - *View* gets a first step buildable now: editors and stations drop changes
    arriving on a link from a viewer's pin (Q184).
  - Two fixes were built at once: `plaza give` says what the gift opens (and
    `--dry-run` says it without giving), and `plaza take-back` says every time
    that it is not yet revocation.
  - One threat was already answered: grinding the code is what the
    handshake's commitment (MANA-IV) prevents.
  - Not answered yet: a stolen seed is the person, and there is no way to
    retire a pin.
- **Server, the same day**:
  - `hormiga_file_length` failed after yesterday's work. peer.cpp split
    into peer.cpp and `handshake.cpp` (the keys and handshake v3) with
    `peer_internal.hpp` between them. station.cpp split into station.cpp,
    `doctor.cpp` and `station_cli.cpp`. The `server` verbs left headless.cpp for
    `main/server_verbs.cpp`; headless.cpp's budget rose by 26 lines for four
    catalogue rows and the `plaza` hand-off.
  - The prebuilt libsodium (`lib/`, `include/`, the Android recipe) is
    deleted. It is built from source since yesterday, and nothing referred to
    it.
  - `hormiga_rns_members` and `hormiga_station_rns` fail under `ctest -j 6`
    and pass alone: they compete for the network, not a regression.
    `reduce_conformance` is Void Core's test (17-box-splice), not ours.

# Plaza, second round: the author's answers, view as a refusal, and what view cannot be (2026-12-09)

The author answered six of round one's questions the same day and pointed at
liboqs. Answers are in `developer_questions.md` under *By the author,
2026-12-09*; the new questions are Q191 to Q195.

- **Answers folded in.**
  - Plaza is a Hormiga app that replaces every sharing screen; the phone's
    Migos becomes it (Q181).
  - A phone is on the plaza while Plaza is open; a station whenever it runs,
    drawn as a box figure, never a person (Q182).
  - *View* gets the database and its keys, and Hormiga will not pass it on
    (Q184).
  - The Cloudflare tunnel comes first, and stations come in tiers: reference
    point, holder, large (Q187).
  - No guarded profiles, because the audience is adults (Q189).
  - `*` excludes later databases, with an option, and the policy belongs in
    Allomone under the buttons (Q190).
- **Built: view, as the author defined it.**
  - The sharer's book decides a joiner's right, by the joiner's proven X-Wing
    pin and the database's file name (`plaza::join_right`). It is share when
    the book says nothing, and never more than the sharer holds.
  - The welcome carries the right. The database's vault (its API keys), which
    went to every joiner, now goes only with share.
  - The joined device records the right in the database's keyring
    (`app/plaza_device.cpp`). No file means share; a garbled one means view.
  - Hosting a share, `plaza grant` (`*` leaves such databases out) and the
    phone's *Send a copy* each refuse below share. `plaza databases` shows
    what is held.
  - `tests/plaza_join_e2e.sh` runs it for real between three profiles.
- **Found while testing.**
  - A database opened from a state file is sent as `<stem>.miga`, so the
    book must name it that way (added to Q188).
  - The sharing thread's messages reach the CLI only with
    `HORMIGA_SYNC_TRACE`.
  - The three tests that join on port 47733 failed each other under
    `ctest -j`. They now share a `RESOURCE_LOCK`, and the full suite passes
    in parallel (88 of 88, Void Core's `reduce_conformance` excluded).
    `hormiga_sync_smoke` failed once under load and passed on rerun.
- **liboqs, checked.**
  - Its README says *"WE DO NOT CURRENTLY RECOMMEND RELYING ON THIS LIBRARY
    IN A PRODUCTION ENVIRONMENT"*.
  - Its ML-DSA comes from **mldsa-native**, which AWS-LC uses and which is
    formally checked.
  - Lean (Q191): vendor mldsa-native alone, ML-DSA-65 hybrid with Ed25519,
    when the author agrees. Nothing is vendored yet.
- **Fruta, round two** (`plans/fruta-plaza-r2-2026-12-09/`).
  - Six designs, all eaten on the first try: online-only view, leak tracing,
    the policy as Allomone, the tunnel and tiers, post-quantum signatures,
    and Plaza replacing every sharing screen.
  - Then a red team on the view designs, with 13 findings. The swarm was
    given checked facts (liboqs, mldsa-native, Cloudflare, Allomone's
    grammar), since a fly cannot browse.
  - What changed because of the red team:
    - **An online viewer never holds the room key** (Q192). Holding it, even
      in memory, lets one viewer keep someone removed current.
    - **A report is a tip, never a sanction** (Q195). Without a signature,
      any member can forge one.
    - **Per-copy fingerprints are a tripwire, not a control.**
- **Not built**:
  - edit enforcement (first hop, then signatures);
  - online-only view (needs Q80);
  - the tunnel's WebSocket wire (Q193);
  - the policy as Allomone;
  - stations on the plaza;
  - the move from Migos.

# Plaza, third round: post-quantum signatures vendored, online view as a right, Apple planned for (2026-12-09)

The author answered Q191 to Q195 the same evening and left Q193 to me.
Answers are in `developer_questions.md` under *By the author, 2026-12-09
(Hormiga Plaza, the second answers)*.

- **Built: post-quantum signatures (Q191, "yeah that should be fine").**
  - **mldsa-native v2.0.0** vendored in `vendor/mldsa-native/` (the `mldsa/`
    directory and its licence, Apache-2.0 or ISC or MIT). The tarball's
    SHA-256 was
    `97a7305c32b62cbcae97891823176e18ca96d9eaafc3728587d75bb113862a40`.
    v2.0.0 rather than v2.1.0, which was 13 days old.
  - Built as `hormiga_mldsa`: ML-DSA-65 only, portable C, no assembly.
    libsodium supplies its randomness and its wipe
    (`src/sync/mldsa_config.h`), and its symbols carry `hz_mldsa65_`, so
    nothing collides with libsodium's own `randombytes`.
  - `src/sync/sign.hpp`, the only door: Ed25519 and ML-DSA-65 over the same
    labelled message, both must verify. One 32-byte seed gives both keys.
    Public key 1985 bytes, signature 3374.
  - Every profile gets a signing seed (`profile.sign`, owner-only) on first
    load; `plaza me` shows its pin.
  - `tests/sign_smoke.cpp`: mldsa-native as built here against its own
    ML-DSA-65 known answers, then the hybrid's refusals (another label,
    message or key; either half broken; halves mixed from two keys).
  - CLAUDE.md ground rule 6 now reads *libsodium, plus mldsa-native for
    post-quantum signatures*. Nothing signs yet.
- **Built: `online view` as a right (Q192, "sure, if you can make it
  work").**
  - `Right` is now none < online view < view < edit < share, stored by name
    (`online-view`), so no stored book changes meaning.
  - A host whose book gives a joiner only online view turns them away before
    asking anyone, because a join hands over the room key and the files.
    That is fail-closed until the live view is served.
  - The design, settled by the third swarm (plaza §5c): admitted by pin and
    a member row with role `online-view`, no room proof; a snapshot and then
    changes, into memory only; the serving peer accepts only ping, resume and
    close. Revoking needs no rotation, because nothing was handed over.
  - The key fact behind it: the room key seals only presence, beacons and
    proofs. The data rides each link's own protocol-3 stream.
- **Decided: the tunnel's wire (Q193, left to me).** `wss://` on every public
  line, from the operating system's own TLS where it has one; plain `ws://`
  only on the station's loopback behind `cloudflared`; never a public plain
  fallback. The TLS is padding; the pq pin decides. Plaza §9.
- **Planned: Apple (Q194).** App Groups and keychain access groups let Plaza
  be the hub on an iPhone too, if every Hormiga app ships under one
  developer team. Plus the lock discipline iOS demands of a shared
  container, Bonjour instead of the UDP beacon, and Bluetooth only on screen.
  GitHub's macOS runners can build for the simulator. Plaza §13. Nothing is
  built or tested on Apple.
- **Decided: a station is not nosy (Q195).** What it relays for strangers it
  does not record; what it holds as a member of a database that opted in, it
  counts, never content. Odd behaviour is said in Void Chisme's way and
  written in Void Verguenza's way: signed, attributable, a readout, never an
  automatic sanction. Plaza §5d.
- **Fruta, round three** (`plans/fruta-plaza-r3-2026-12-09/`): eight designs
  from four Pro and two Flash flies, all eaten first try, 191k tokens. Apple
  hub, the wire, room key rotation (twice), online view (twice), the
  not-nosy station, signed changes. Then a red team on each.
- **Feedback for Void Fruta** drafted as a local message: money limits, not
  only tokens; a live ledger; follow-up fruit planted on eaten fruit; priced
  search.
- **The red team on round three** (five of eight eaten when this was
  written; the Apple, wire and first online-view red teams were still being
  retried). Folded into plaza §5b, §5c and §5d:
  - **Signed member rows come before signed changes and before online
    view.** A signature is checked against a member row, and today any
    member can write one, so a station or modified peer could mint an editor
    or an online viewer.
  - **A change names the current head of the member chain**, so a removed
    member cannot sign under an old grant with old parents.
  - **Rotation by "smallest id wins" is grindable for free**; rotations form
    a chain, and a fork is settled by the other share holders' co-signatures.
  - **The online page says *not stored by Hormiga*, never *no copy*;** a
    lagging station refuses online view past a staleness bound.
  - **A station counts only what it measured itself**, and the privacy
    notice must say the operator can read the counts.
- **Checked: the transit is already not nosy.** Void Palabra builds
  microReticulum with its disk stores off, Reticulum logs errors only, and
  the transit writes whole-station totals. `server doctor` now says so
  (`privacy.transit`), worded as it is today.
- **A mistake the tests caught**: `platform/profile.cpp` first included
  `sync/sign.hpp`, and `hormiga_layering` refused it (platform may not depend
  on sync). The profile now keeps only the signing seed, drawn from
  libsodium; whoever needs the public key derives it with
  `sync::sign::public_of`.
- **Checks**: `ctest -E reduce_conformance` 89 of 89, `lint_public` 0,
  `find_long` within budget.

# 0.6.0 prepared: Hormiga Plaza, the app; a sibling app is this computer's person (2026-12-10)

The author: *"let's try to really finish up these features, and get
something ready to commit on github, new releases for the various
applications"* (Hormiga, Calendar, Maps, Pagina, Server, Plaza), checked with
Void Mago before any final decision.

- **Hormiga Plaza, the fifth app** (`phone/phone_plaza.cpp`, the `plaza`
  flavour; plaza §12, [sibling apps](/concepts/sections/sibling-apps.md)).
  - Its home is the **Plaza** screen, which the full app has too: my pin as
    text in groups of four (for reading aloud) and as a pattern of sixteen
    colours; the tags I give, each with who holds it (take back, confirmed),
    what it opens (open a database or every one at a right; close), and give
    it to a typed pin, saying first what the gift would open; a new tag; the
    tags given to me; and how a tag reaches its person today.
  - Every change goes through `plaza::change_book`, the same commands the CLI
    runs; the CLI now uses it too, so the book has one write path.
  - Screens: Plaza, Migos, Migas, Settings, Profile; bar Plaza, Migos, Migas.
    Its icon is a coral diamond (a box on its corner); `voidhormiga-plaza` on
    a desktop, `HormigaPlaza-<version>.apk` (`org.voidhormiga.plaza`).
  - Pure helpers in `domain/plaza.hpp` (`pin_for_reading`,
    `pin_from_typed`), tested in `plaza_smoke`.
- **A bug found by it, fixed**: Maps and Notes from the Windows Start menu
  played a simulated phone in the version's install folder, another person
  from Void Hormiga on the same computer. The simulated phone is now set up
  only when a phone is asked for. See
  [the discussion](/discussion/2026-12-10-the-phone-inside-the-install-folder.md).
- **Void Palabra 0.2.0 pushed** (the author's choice): its reconciliation
  (prepared 2026-12-04, its tests 31 of 31) and the bounds for a node anyone
  can reach (2026-12-08), so the release runners build the station with them.
- **The release workflow**: the Apple Silicon leg moves to `macos-15` (GitHub
  retired `macos-14`; 0.5.3 to 0.5.5 waited on it until cancelled), and Linux
  is built on Ubuntu 22.04 (issue #4).
- **0.6.0 is breaking**: the post-quantum handshake (2026-12-08) refuses the
  old one, so every device that shares a database updates together. Existing
  members keep working once both sides run 0.6.0: a member row without a pin
  is accepted (Q180 is still open).
- **`void.json`** now names libsodium 1.0.22 (it said 1.0.20) and
  mldsa-native 2.0.0 (`vendor/mldsa-native/README.md` records its hash).
- **Hormiga Pagina is not an app yet**: its chips, export and the document
  giver ship inside the core, and Hormiga Notes remains the notes app. Its
  editor is in Void Maiz, unpublished.

# 0.6.0, before the tag: CI found a macOS compile error and a Linux image without packages (2026-12-10)

CI on the 0.6.0 commit was red on two of three legs, so the tag waited.

- **macOS did not compile**: two socket timeouts new in 0.6.0
  (`sync/peer.cpp`, accepting with a deadline; `sync/handshake.cpp`,
  `recv_timeout`) built a `timeval` in braces from `long` values. `tv_usec`
  is an `int` on macOS, and clang refuses the narrowing. Both now set the
  fields one by one, each cast to its own type. Windows never compiles that
  branch, which is why the local tests passed.
- **Linux CI found no Ubuntu packages**: `ubuntu-latest` became Ubuntu 26.04
  that day, and its image's `apt` saw only Microsoft's repository
  (`Unable to locate package xorg-dev`). CI's Linux leg is now pinned to
  `ubuntu-22.04`, the same image the release archive is built on (issue #4),
  so CI tests the oldest glibc the archive promises.
- The workflow commits went out with a token with `workflow` scope, which the
  author supplied for those pushes only.
- **Linux and Android did not compile either**: `server install`, in
  `server/station_cli.cpp` (split from `station.cpp` the day before), called
  `q` and `write_atomic`, private to `station.cpp`, inside `#ifdef __linux__`.
  Android defines `__linux__`, so the first APK build of the release failed
  the same way. The station now exposes `shell_quote` and
  `write_file_atomic`. See
  [the discussion](/discussion/2026-12-10-a-release-checked-on-windows-only.md).
- **A POSIX check without a Linux box**: the Android NDK's clang with
  `-fsyntax-only` and the APK build's include folders compiled every changed
  file with platform branches (all but `desktop.cpp`, which needs desktop
  OpenGL headers); it failed on the unfixed file and passed after. *Lean*:
  make it a tool the release runs before the push.
- macOS CI got no runner on the second try ("not acquired… capacity").
- **The licences travel with the binary**: mldsa-native was missing from
  `THIRD-PARTY-NOTICES.md` (added). The Windows installer had carried only
  the MIT `LICENSE` since 0.1.0; `void.json` now ships the notices and each
  vendored library's licence text at the path the notices name, and the
  Linux archive copies the same files, read from that list.
- **The author, the same day: macOS is not needed for this release**;
  Windows, Linux and the APKs are. The macOS legs stay in the workflows and
  cancel themselves when GitHub has no runner.

# Hormiga Pagina on the desktop: the page in the prose editor, through one batch (2026-12-18)

The author: continue Pagina, identify what changed (Hormiga Plaza, 0.6.0),
read the GitHub issues, and use Void Fruta.

- **What changed since 2026-12-10.** 0.6.0 shipped Plaza, post-quantum
  sharing, the hardened Server, and Pagina's core pieces (the model, chips,
  the export, the document giver). None of Plaza touches Pagina: a Plaza tag
  bestows on runes in a database, and its book is a separate document that no
  `.miga` can write. **Issues:** #3 (workflows and screens carried in the
  `.miga`) and #5 (database-defined screens on the phone) are about the
  application as data. Pagina's templates are still compiled
  (`page_templates.hpp`). Carrying templates in the `.miga` would be #3's
  pattern; not opened as a question yet. #1, #2, #4 and #6 do not touch Pagina.
- **The model's test had never run** ([the
  discussion](/discussion/2026-12-18-the-test-nothing-ran.md)).
  `tests/pagina_smoke.cpp` was not in `CMakeLists.txt` and did not compile.
  It is fixed and registered, and it passes. `tools/lint_tests_registered.py`
  (CTest `hormiga_tests_registered`) now fails on any `tests/*.cpp` that CMake
  does not name.
- **The bridge** (`domain/pagina_prose.hpp`): a document's paragraphs as the
  prose editor's blocks, and the editor's commit as one batch of commands.
  Set writes only what changed; New gets an order key walking the page top to
  bottom; a removed paragraph is `rm`; a paragraph an undo brings back is
  made again under its own name; the `mentions` edges follow by difference
  over the whole document; a to-do that is a task's chip ticks the task. The
  same file has a new document from a template, and a word-prefix index for
  `[[`, built once per model change. `tests/pagina_prose_smoke.cpp` runs the
  app's own loop against a real Void Core, including a 600-step random walk
  that commits as it goes. It is mutation-checked six ways. One ordering
  mistake was fixed before the test ran: a new paragraph beside a returning
  one took its upper bound from a paragraph not yet placed.
- **The glyphs** `pagina` and `para` are registered (`seed.hpp`), and **both
  are withheld by kind** (`kinds::withheld`, `on_public_map`) in the same
  change. A paragraph carries `type:para`, which a website block could
  otherwise publish. A test tags both `clearance:public` and checks they are
  still withheld.
- **The desktop window** (`ui/pagina_tab.cpp`): the rail of documents, a new
  document from a template, the title, the roles as header lines with a picker,
  the page in the prose editor with live chips (a click selects the rune),
  *Copy as text* (private, plain), and a page that follows the store when it
  has nothing unwritten. It is a window of the full application, closed until
  opened from Windows ("Pagina (documents, preview)"), while Q168 is open.
  Its state is `hormiga::PaginaUi` (`app/pagina_ui.hpp`), so `app.hpp`
  grew four lines; its budget in `tools/find_long.py` went from 1401 to 1405,
  with the reason beside it. `pagina` and `para` join `SKIP_GLYPHS` in
  `tools/lint_glyph_fields.py`: their fields are written by the bridge,
  never typed into the Data tab's form. The window was driven with the
  desktop script harness on a demo database (open, type, `[[` completion,
  commit), with the settings folders pointed at scratch space; the commit
  was one undo step, and the document's `mentions` edge was kept.
- **A Fruta review of the bridge, the chip gate and the export** (one fly,
  four calls, seven findings admitted by the quote check). Four were real
  and are fixed with a pinned test each: a chip to a task already done,
  typed into an open to-do, reopened the task (the box now acts only when
  it differs from what the store says, and the page follows the store after
  a commit); a new to-do holding a task chip also wrote its own `checked`; a
  paragraph refused (its name taken) still made `mentions` edges; and the
  pick scan was not bounded by its limit. One was a misreading: the chip
  filter does not narrow the interactive screen, by design, as `chips_smoke`
  says. The fix was reverted, and a comment on `Options::filter` now says
  so. Two were not defects (the paragraphs are already sorted; each role
  edge passes the gate on its own). The test caught four more deliberate
  mutations aimed at those fixes.
- **A second Fruta review, of the window** (one call, seven findings
  admitted). Four were real and are fixed. Clicking another document
  committed the page, which rebuilt the list the rail was walking and moved
  the scene under a reference to it; the switch now happens after the
  list. A commit the core refused still switched documents and dropped the
  page's edits; the page now stays open with its error. Two people with
  one name shared an ImGui ID in the role picker. The rail drew every
  document each frame; it is now filtered once per search or model change
  and clipped to the rows in view. A fifth pointed at a better design: a
  paragraph an undo brought back whose name was taken was refused, and its
  text vanished when the page then followed the store. It is now made again
  under a fresh name (`Commit::renamed`), and `pagina::committed` carries
  the new name into the editor and its undo history, so a second commit
  does not make it twice; the pinned test drives that through the editor.
  Two were not defects: a rune's name is one token and a relation is a
  constant, so the link commands need no quoting, and the title is written
  on the press that leaves it, before the release that switches documents
  (it is now also written on leaving, which costs one comparison).
- **The toolbar** of styles (text, three headings, two lists, to-do, quote,
  code), marks (bold, italic, strike, code) and indent, showing what the
  caret's paragraph and marks are. A button takes the focus, so the typing
  is written first and the button's change is its own step; Void Maiz's new
  `ProseEditorState::want_focus` gives the caret back.
- **Void Maiz** gained `ProseEditorOptions::marks`, the marks a host keeps
  (Pagina keeps no underline), and a review of the editor by a Fruta swarm on
  2026-12-10 (recorded in Void Maiz's log).
- **The order this must ship in:** Void Maiz's prose editor first (it is
  uncommitted there), then Hormiga. The release builds against Void Maiz's
  published tree, which does not have `prose.hpp` yet.

# Hormiga Pagina as an app: a desktop, a phone, an APK and an AppImage (2026-12-18)

The author: continue, and get Pagina to where it can be released as an
application; an AppImage, an `.exe` and an APK are the ones that matter, and
macOS not yet.

- **The flavour** (Q168, the key, binary and id of its lean): `Flavor::Pagina`,
  key `pagina`, "Hormiga Pagina", screens Pagina, Tasks, Calendar, Migos,
  Migas, Settings and Profile, a bar of Pagina, Tasks and Migos. Teal
  (`0x1f8a8a`), and an icon of a page with three lines (`render/app_icon.hpp`;
  `android/res/pagina` written by `app_icons`, the other icons unchanged byte
  for byte). `voidhormiga-pagina` is staged beside the other siblings, and
  `libvoidhormiga-pagina.so` is built for `build_apk.ps1 -Flavor pagina`
  (`HormigaPagina-<version>.apk`, `org.voidhormiga.pagina`). `notes` is NOT
  its alias yet: Notes keeps working as its own app until Pagina reads notes
  (Q169).
- **The desktop app** (`desk/deskpagina.cpp`): as Hormiga Calendar's, a frame
  of its own with the database in its menu, its own cache and window layout,
  and taking turns through the `.miga`. Every menu item that opens, replaces,
  saves or closes the database writes the page first and stops if the core
  refuses it; Ctrl+S works while typing. `shutdown` writes a page being
  written, so closing any app (or a phone pausing) keeps it.
- **One page, two screens.** `draw_pagina_body` is now the rail plus
  `draw_pagina_page(phone)`, which the phone screen (`phone/phone_pagina.cpp`)
  draws too. The indexes, the rail's filter and the list of templates moved
  to `app/pagina_ui.hpp` and `pagina::document_templates()`, and
  `pagina_new` makes a document for both. On the phone a tap on a chip or a
  role opens its card, the toolbar is shorter, and the title and roles fold
  away while the keyboard is up.
- **The phone's keyboard in the prose editor** (Void Maiz,
  `text_input_custom`): without it the APK would have drawn a page no
  keyboard could type into, because the keyboard holiday bound only to
  ImGui's InputText. Recorded in Void Maiz's log, with a headless test.
- **AppImages** (`tools/make_appimage.sh`; `release.yml`'s Linux leg): one per
  app with a desktop of its own (Void Hormiga, Hormiga Calendar, Hormiga
  Pagina), each the archive's own folder with only its binary kept, started
  by that binary's name. The tool and the runtime are pinned releases
  (appimagetool 1.9.1, type2-runtime 20251108), checked by sha256 before they
  run. An AppImage cannot update itself in place: its update offer opens the
  release page instead of unpacking beside a read-only image
  (`ui/updates.cpp`). **Pushing `release.yml` needs a token with workflow
  scope** (the usual one has none).
- **Releasing Pagina, beyond the usual steps:** Void Maiz first (its prose
  editor, `want_focus` and `text_input_custom` are not on its `main` yet);
  `build_apk.ps1 -Flavor pagina` beside the other four APKs; a "Hormiga
  Pagina" Start-menu shortcut (`voidhormiga-pagina.exe`, or `--app pagina`)
  added to the `.nsi` by hand with the other three; the AppImages come from
  the runner.
- **A Fruta review of the new parts** (four calls; nothing in the AppImage
  script). Fixed: a database switched from the databases window, by joining
  or by a new identity went past an unwritten page, so the page is now
  written in `LanRuntime::leave_database`, which every path that replaces
  the open database passes; the phone opened another document or a card past
  a commit the core refused (it now stays, with the error); in Void Maiz a
  declared cursor could fall inside a UTF-8 character, and the keyboard shown
  again after the platform's Back kept a stale copy of the text. Not changed:
  Save not checking whether another app changed the `.miga` (the apps take
  turns through the file as the window's focus moves, as Calendar's Save
  does); a LAN change arriving while a page is unwritten (a commit sets only
  the paragraphs it changed, Q171); the keyboard's one-frame lag behind a
  widget that lets go, which the glue cannot avoid because it runs before
  the widgets draw (said in a comment).

# Before the next release: the apps checked against each other; priority as a measure; Plaza as the hub; a station on Windows (2026-12-18)

The author asked for every app to reach a "complete" form before anything is
pushed: each with a release for Linux, Windows and Android (the server for
Linux and Windows only), able to talk to the others, with Plaza presentable
and the server ready, using Void Fruta widely.

- **Void Fruta, three swarms** (DeepSeek; audits by app, reviews per changed
  file, then designs for Plaza's hub, the avatars and the Windows server; about
  2.1M tokens). What the audits said, checked by hand before acting: Plaza
  was not presentable (Migas and Migos beside it, no avatars, `*` meaning
  later databases against Q190); the server did not run on Windows (paths
  under `C:\etc`, install refused, no service); the release was broken (0.5.5
  and 0.6.0 carry only the Linux and macOS archives, and
  `releases/latest/download/void-updates.json` is a 404, so every installed
  copy's update check fails); Notes' daily note was not on the day rune.
  Several findings were false and were not acted on (a shell injection through
  tenant names, which are validated; `weekday_letter` out of range; an
  unlocked `present`, which only the UI thread touches; a sideways scroll from
  the order row). The core audit's "tasks and notes have no verbs" was false
  too: `task` and `note` exist.
- **Priority is a measure, not an integer** (the author: "connecting the task
  rune to a rune concept of priority, and the weight of that priority (the
  weighted edge) is the actual priority"; and asked: one queue now, several
  later). A `priority` glyph of kind `measure` (`domain/seed.hpp`), one rune
  `priority` per database, and an edge `task -[priority, weight w]-> priority`
  per ordered task (Void Core SPEC §3.7.1, an attribute assertion). Higher is
  first. A move is one `link --weight` to the midpoint of its neighbours;
  the list is numbered n..1 only when a neighbour has no edge or the gap is
  worn below 1e-9 (`domain/priority.hpp`, `tests/priority_smoke.cpp` through
  the real core). The rune is withheld and never on the public map. Every
  function takes the queue's name, so several queues need no new shape.
- **Hormiga Calendar's tasks** (the author's list): the Someday/Today/Tomorrow
  chips beside the add line are gone (a task is added with no day; the
  Overdue/Today/Upcoming/Someday/Done sections stay); filters have three
  states, off, show only and hide (a right-click hides on the desktop), and a
  hidden tag shows with a ban icon; an Order button turns the list into rows
  with a grip and up/down arrows (44 dp on a phone) that move a task in its
  section by priority. `voidhormiga-cli task priority <name>
  top|bottom|none|above <x>|below <x>` does the same headless. The Day view's
  swipe was already there (64 dp, mostly sideways); it is unchanged.
- **A task's history stayed private when it became an event**
  (`domain/tasks.hpp`): `convert()` pasted it into the event's public
  summary; it now moves as the same field. Mutation-checked.
- **Notes:** the daily note links to the day rune (`day-YYYY-MM-DD`, relation
  `on_day`), making the rune if the Calendar has not, so a day's note, events
  and tasks are one place. A note's page flushes the previous note before it
  reads the next (a pointer kept across a commit could dangle).
- **The phone-shaped desktop apps take turns too.** Maps, Notes and Plaza
  started as themselves on a desktop now have their own Rancho cache
  (`hormiga-<app>`) and, as Calendar and Pagina do, write the `.miga` when
  they lose focus and read it when they get it back (`take_turns`,
  `app/folder_sync.cpp`). A named database is opened as named, a scripted run
  never opens the person's own, and these apps keep no `imgui.ini` (a review
  found they would have overwritten Hormiga's docks).
- **Plaza is the hub.** Its screen has three tabs: People (the card, the tags,
  what was given), Databases (the Migas screen) and Sharing (the Migos
  screen, with discovery on while it is open). Plaza's own bar is Plaza,
  Profile and Settings; Migas and Migos stay reachable for routes that name
  them. **`*` follows Q190:** "every database" is written as the names here
  now (`plaza::freeze`), and `*` stays in the book only when the person ticks
  "and any database made later" (`plaza grant ... --and-new`). Books with an
  older `*` keep it: the screen said "and any made later" when they were made.
  Adding a database to a `*` grant now removes it from the exceptions (before,
  it stayed excepted).
- **Avatars: an ant per person, a box per station** (`render/avatar.hpp`,
  pure; `ui/avatar_draw.hpp`). A person without a picture is an ant on a disc
  of their colour, its proportions (head, waist of one or two nodes, legs,
  antennae, mandibles, stripes, a slight turn) grown from their name and
  colour, which travel with presence, so they look the same on every device.
  A station is a crate on a rounded square (never round), from its
  fingerprint; Sharing lists the stations a database has, and draws a station
  member as one. Under 18 px the initial stays. Tested for purity, a thousand
  distinct looks, and staying inside the square.
- **A station on Windows** (`server/station_windows.cpp`). The paths are
  `%ProgramData%\voidhormiga` (configuration, `state`, `www`, `caddy`); under
  `--root` the Linux tree, everywhere. `server install` runs in an
  administrator terminal: each organization that holds a database is a
  service `voidhormiga-<name>` running as LocalService with its own service
  SID, let into its own folder only; the SCM restarts it on failure; a
  firewall rule opens its sync port. The configuration and websites folders
  are readable by all and written by administrators; the state, by
  administrators only. `server run --service <name>` hands the process to the
  SCM, `notify()` reports to it as it reports to systemd, and the SCM's Stop
  sets the stop flag SIGTERM sets (one flag now, `station::stop_flag`, in the
  station loop and the transit). Caddy on Windows is the person's to install;
  the doctor checks the services and Caddy's file. `server plan --for
  windows` prints the Windows plan from any machine, and the station test
  checks it. **Not run under a real SCM yet**: creating a service needs an
  elevated terminal, which no session here has.
- **Plaza and server fixes from the reviews:** the device's right file is
  renamed over, never removed first (a crash between the two left no file,
  which reads as share); `give` checks its tag; `grant`/`ungrant` and `set
  tenant.X.profile` validate before they write; a copied `.miga` arrives as a
  part file renamed into place; leaving a database asks again for a
  different one; a profile changed here is pushed before one there is taken.
  Later in the day: a database whose id no right can be filed under is held
  at view, not share (`plaza_device.cpp`, `held()`); a phone note longer than
  16 KB was cut when opened and the cut committed at the first keystroke (the
  box now holds the whole note and grows); two identical task lines split
  from one could name a rune the database already had; `miga-seen.txt` and
  the station's files are written whole before they are renamed into place.
  The audit's "the desktop Calendar and Pagina skip the profile sync" was
  false: on a desktop every app reads one profile folder, and the folder sync
  is for phones, where each app has its own.
- **A fourth swarm reviewed today's files** (12 calls, 337k tokens; a Pro
  reviewer for the Windows service, Plaza's grants and the server verbs).
  Fixed: the Windows `ServiceMain` now stays until the station reports its
  stop, as the SCM expects; a tenant folder's grant reaches what is already
  inside it (`icacls /T`); `server adopt` checks its write before renaming; a
  phone note opened again after its text changed elsewhere is read again
  rather than edited from the old copy. Not changed, with reasons: calling
  the service dispatcher off the main thread (it must be called within 30 s
  of start, which it is; the main thread keeps the station loop as under
  systemd; unproven until the first real install), keeping `*` when a database
  is added to an "and new ones" grant (that is what the grant already says),
  and the repeated claims answered above (names are single tokens, tenant
  names are validated, presence is the UI thread's).
- **Question opened:** Q196, CI building the installer and the APKs.
- **The release check** (`tools/check_release.py <tag>`): the 32 assets a
  release must carry (installer, archives, AppImages and APKs for six apps,
  sums, the feed) and that `releases/latest/download/void-updates.json`
  names the latest tag. Against 0.6.0: 3 of 32 present. The release order
  (distribution §4b) now ends with it. `tools/make_appimage.sh` makes
  AppImages for Maps, Notes and Plaza too. See the discussion entry
  [the release that lost its assets](/discussion/2026-12-18-the-release-that-lost-its-assets.md).
- **Two failing tests that are not this work:** `hormiga_public` (a
  `seed.hpp` comment from another session names a private term) and
  `reduce_conformance` 17-20 (box-splice fixtures ahead of the reducer this
  build links).

# 0.7.0 shipped: six apps on Windows, Linux and Android (2026-12-19)

The author: *"publish void maiz first then … how were we building apks before?
just do that … then please publish"*, with a token of workflow scope for the
pushes (kept outside the repository, read into one command's environment).

- **Void Maiz `4eab5bc`** pushed first: the prose editor and the keyboard's
  `text_input_custom`, which Pagina needs. Another client's unreleased Android
  shell work in Maiz's working tree (raw fingers, a kept GL context) stayed
  out, uncommitted, with its log entry.
- **Commits** `417f1b4` (the work and the version), `a66afdc` (`release.change`
  is `compatible`: Mago refuses any other word, and 0.7.0 syncs with 0.6.0),
  `cf1f997` (a test fix), **tag `v0.7.0`** on `cf1f997`. The private term in a
  `seed.hpp` comment was taken out before the commit.
- **CI on `417f1b4` was red on Linux and macOS**, one test:
  `pagina_prose_smoke` pointed into the temporary Scene `project()` returns.
  Windows read the freed memory intact. The test now holds the scene; CI on
  `cf1f997` passed on all three. The tag waited for it.
- **Built from the commit in a folder of its own** (a worktree, Maiz and
  Palabra exported, junctions to the clean siblings, the release key copied
  in): 96 of 96 tests (Maiz's `reduce_conformance` excluded as in CI).
- **Windows installer:** `d39e9c0e…`, 20,643,949 bytes, staged by Mago from
  that folder (`--root`), so the shipped text is the commit's. First release to
  carry the licence files. By hand in the `.nsi`: five Start-menu shortcuts
  (Calendar, Maps, Notes, Plaza, Pagina) and their removal, and the two
  extensionless licences (`vendor/libsodium/LICENSE`,
  `vendor/mldsa-native/LICENSE`), which Mago names `LICENSE.exe` (a Mago bug).
- **APKs:** six, version code 700, the Hormiga key (`37d0ee24…`), id and label
  checked from each: Hormiga `7e53ad74…`, Calendar `3b72f431…`, Maps
  `6bc8fdb9…`, Notes `39ef75c7…`, Plaza `e28fb937…`, Pagina `ef811984…`.
- **AppImage tools:** the pinned `appimagetool` 1.9.1 and runtime 20251108
  were downloaded and their sha256 matched the workflow's pins.
- **Runners:** linux-x64 (`40fb1de8…`; the downloaded archive matched the runner's
  sum) with six AppImages, macos-x64 and, for the first time since the
  retired `macos-14`, macos-arm64 all built and attached.
- **Feed:** `mago --root <release folder> feed voidhormiga --artifacts …
  --base-url …/releases/latest/download --output …`; Windows and Linux.
  `tools/check_release.py v0.7.0`: every app on every platform, 32 assets,
  and `releases/latest/download/void-updates.json` says `latest 0.7.0`.

**Not done:** the Windows service under a real SCM (`server install` in an
administrator terminal); the APKs on a phone; the AppImages on a Linux screen;
macOS run by a person; Mago's `LICENSE.exe` naming (a message for Void Mago).

# The README brought up to 0.7.0 (2026-12-19)

The author: *"the readme generally needs an update."* It still said Hormiga
was "ready rather than released" (it has shipped since 0.1.0), described one
desktop app with X25519 sync, called Void Hammer private, left out Void Rancho,
and linked Void Mago outside the repository. Now: the six apps and Hormiga
Server in one table; installing per platform from the latest release; the
updates rules (unchanged); the ideas, with meaning kept in the graph (priority
as an edge weight, the shared day rune, Plaza's tags); post-quantum sharing;
the siblings linked on GitHub, Hammer optional; the Android, AppImage and
installer builds; the current source layout. Checked against the code: no
`place` glyph and no publishing to a station, so neither is claimed.
`android/README.md` is still stale ("Data, Calendar, Together, Me"; "never the
host"), not yet changed.

# Reliability: measured, not declared (designed 2026-12-19)

The author: *"we need multiple different classes of server … a "reliable" and
"unreliable" type … different forms of measurements and tiers. nodes in a
graph … when is it on. how mobile it is. what concepts is the device connected
to? … if we already have better systems, then those are fine, but we need to
make sure there are systems in general."*

- **What existed:** an `always_on` yes/no on a profile (a claim),
  `server probe` (a moment, and the person's answers), `last_seen`, Plaza's
  station sizes and its fixed ladder, Void Hammer's field-kit brain. **Nothing
  measured reliability**, here or in Palabra, Hammer or Rancho.
- **Designed** in [reliability](/concepts/platform/reliability.md): two axes,
  a **role** (host, new; reference point; holder; large) and a **tier**
  (unknown, occasional, scheduled, dependable, always). "Reliable" is a tier,
  not an install. Six measures (availability as a week of 168 hourly slots,
  reach, mobility, power, capacity, record), kept bounded on the device and
  never in a database; published as edges to `measure` runes, the same shape
  as a task's priority; the tier derived by a pure function and then an
  Allomone rule, so a claim that disagrees is a visible conflict. Privacy: raw
  measurements never leave the device, personal devices publish nothing by
  default, mobility is a count never a place, observers do not publish.
- **Uses:** the ladder ranks by tier; "no dependable holder"; placement of
  night rules; the tier on a station line offer; `server status` and `doctor`.
- **Questions opened:** Q197 (the thresholds), Q198 (observers publishing),
  Q199 (personal devices), Q200 (where a summary lives), Q201 (Reticulum's
  `roaming` mode). Four phases, none built.

# Reliability, phase 1: a device measures itself (2026-12-19)

The author answered Q197-Q201 the same day: *"lets implement this new design
direction"*, with research behind the thresholds; quiet by default (*"i don't
want the whole world knowing my ip adress and being able to remote access my
laptop ... hormiga people should be able to like, use a server? like
reticulum"*); a plaza card with *"name, device info, and some other basic
things. but nothing that would ever give access to anything"*; and a practical
aim: *"host my personal database from my laptop. though of course, the laptop
isn't very reliable."*

- **Research (Q197, Q201),** in [reliability](/concepts/platform/reliability.md)
  §1a. Tor's authorities measure relays (Stable: weighted MTBF of 7 days;
  Guard: weighted fractional uptime of 98%; both decay 0.95 per 12 hours). P2P
  and desktop studies show a daily and weekly shape. Reticulum expires a path
  through a `roaming` interface in 6 hours, an access point's in 1 day and any
  other in 7 days (read in `RNS/Transport.py`, and the same in the
  microReticulum Void Palabra vendors). **Found:** Void Palabra registers every
  interface as `gateway` and lets its host choose nothing, so Hormiga computes
  the mode and cannot set it yet (phase 1b, a change in Void Palabra).
- **Thresholds decided:** always 98% of 30 days, 7 days between stops, mains,
  reachable, still. Dependable 90%, 12 hours between stops, at most about one
  network change a day. Scheduled: 10 usual hours a week, on 85% of them, at
  most about three changes a day. Unknown under 7 days. Two calibrations came
  from the smoke test. A machine that restarts nightly is still dependable
  (12 hours, not 24). A phone on a new network every two hours is not
  "scheduled" (the mobility floor).
- **Built:** `domain/reliability.{hpp,cpp}`, pure. It holds the ledger (168
  local week-hour slots, 30 days of counters, Tor-weighted runs), the six
  measures, the tier and what holds it back, the schedule sentence, the
  Reticulum mode, and the publishable `Summary` (no slots, no address).
  `app/reliability_log` writes the heartbeat once a minute from the LAN tick
  (the window, `lan-stay`, `server run`), with clean stops on exit, into
  `reliability.json` in the profile. It counts each minute once when the app
  and the server share a profile, and keeps the network fingerprint in memory
  only. `voidhormiga-cli reliability [show|summary|forget] [--json]`.
  `server status` and `server doctor` report each held database's tier, as a
  warning, never a failure. `hormiga_reliability_smoke` simulates seven
  devices on a fake clock; the file is 3.5 KB after a simulated year.
- **Changed:** `server run` in a terminal now uses the organization's own
  profile (`<state>/<tenant>/profile`), as the service always did. Before, it
  used the person's own, which is the app's key on the same laptop, while the
  join in `server guide` had given the station its own. A trial station that
  ran in a terminal before this has a new key, and its members re-add its line.
  `HORMIGA_PROFILE_DIR` set by hand still wins.
- **Documented:** [station](/concepts/platform/station.md), "A laptop or a desk
  as a host": two copies with two identities on one machine; reached by
  destination with no port (the quiet default) or through a forwarded port
  whose line goes only to chosen people. What answers on the port is the
  handshake, not a shell. Plaza's card (§3) gains the device's kind and its
  tier when it serves. Q197-Q201 moved to Decided.
- **Not done:** members' views (phase 2), publishing and the `reliability`
  glyph (phase 3), the ladder's rank (phase 4), the heartbeat as a holiday on
  the Antfarm's face, Void Palabra's interface `mode` (1b). Not yet verified
  on two machines across the internet.

# Reliability, phase 2: each member's own view of the servers it tries (2026-12-19)

The author: *"continue to phase 2"*.

- **Built:** `Observations` in `domain/reliability`. For each server it tries,
  a member keeps 30 days of tries and successes and its run of failures, by
  link fingerprint, never by address. The list holds at most 64 servers, about
  480 bytes each. `view_of()` marks a server *down* after two failed tries in a
  row, and since when; it is up again at the first success. `ladder()` ranks a
  database's paths: down ones below all others, then the published tier, then
  station, LAN, radio, then success. `beyond_lan()` tells an address from
  outside the LAN apart (loopback, private, link-local and unique-local are
  inside; carrier NAT is outside).
- **Wired:** `net_dial` records every dial to a station line or a LAN member,
  succeeded or failed, in `reliability_seen.json` beside the ledger. The
  listener records an accepted link that proved the room; from beyond the LAN,
  that sets the device's reach to 1, so a forwarded port shows that it works.
  New: `voidhormiga-cli reliability seen [--json]`. `lan-station list` gives a
  sentence under each line. `reliability forget` deletes both files.
- **Found by the end-to-end test:** a server never reached read *"not reached
  for 20 h"* after 12 seconds, because it was counted from the start of the
  local day. The view now records when the current run of failures began.
- **Tests:** `hormiga_reliability_smoke` covers a station down a day on the
  member's backoff (294 tries, not 86,400). It falls below the LAN and the
  radio and returns to the top at its first answer. It also covers a single
  failure (not down), the tier ordering, the 64-server bound and the address
  rules. New: `hormiga_station_seen`, end to end on loopback. A real member
  keeps a line for a real station. Its view says down while the station is off
  and up after one dial, `lan-station list` says both, the station keeps its
  own record, and nothing about reliability reaches the database.
- **Not done:** radio peers are not observed yet. The app still dials every
  path at once, so nothing consumes the ladder's order yet (phase 4).
  Publishing is phase 3.

# Reliability, phase 3: a serving device publishes, and a member doubts it (2026-12-20)

The author: *"continue to phase 3, use void fruta to help you complete it"*.

- **Built:** `domain/reliability_graph.hpp` (header-only). It holds the
  `reliability` glyph (kind `measure`) and its six runes `rel-<measure>` in
  the `network` mantle. The profile rune gains four fields: `serves`, `tier`,
  `measured` (a date) and `schedule`. It also holds the edges from the profile
  (`--relation reliability`, weight rounded to 0.01) and the quiet-write rule:
  write a number that moved 0.02, a new tier, or the date once a week.
  Withdrawing is one batch. The defensive reading reads a stale,
  future-dated, self-contradicting or incomplete summary as unknown, with a
  conflict. A boot reconcile publishes through
  `farmhost::network_self_commands`. A station publishes at start and hourly,
  and writes its copy straight after. New:
  `voidhormiga-cli reliability publish [hours] [on|off]`.
- **Changed from the design:** the tier is published beside the numbers
  rather than derived from them, because the device's own ledger holds more
  than six numbers. A reader checks the two against each other instead.
- **Void Fruta, three rounds** (`plans/fruta-reliability-2026-12-20`, DeepSeek
  flies):
  - *Round 1 (adversary and privacy, phases 1 and 2 code)*: 17 and 5 findings.
    The ones that held were fixed and pinned in `reliability_smoke`:
    - a clock that went back froze the ledger;
    - an inbound time in the future counted as reach;
    - the MTBF divided by a zero weight;
    - JSON of the wrong type threw past `load`;
    - a slot weight of 1e39 or a far-future `first` was accepted;
    - `beyond_lan` misread `::ffff:` and `fe80::` forms;
    - files were read whatever their size;
    - two processes shared one temporary file;
    - errors printed whole local paths.
  - *Round 1b (threat models of the phase 3 design)*:
    - **A forged tier steers members**, because deltas are unsigned. The
      ladder now puts a path this device has reached above any path it has
      not. A claimed tier counts only while the member's own success rate is
      0.9 or more.
    - **A station's hours are a person's routine** when the station is their
      laptop. The schedule is now published only on request
      (`publish hours on`).
    - **Write amplification** was already prevented by the quiet rule, which
      is tested.
    - An open port's timing is the open port's, not this feature's; the
      quiet, Reticulum-only posture is the answer to it.
  - *Round 2 (the phase 3 code)*, fixed and tested:
    - a NaN weight was never repaired;
    - a future `measured` date never fell due;
    - an edit just under 0.02 could push a station across a threshold and
      leave it there (what contradicts the tier is now put back);
    - `today` was not checked to be a date;
    - a damaged ledger left old claims standing (they are now withdrawn);
    - failed removal of a flag file reported success;
    - `forget` left `.damaged` copies behind;
    - the temporary file was readable by others until the chmod (now 0600
      from `open`);
    - the 1 MiB cap was checked on the path, not on the bytes read;
    - the date buffers were 16 bytes.
  - Not taken:
    - an inter-process lock on the record: separate profiles since
      2026-12-19, and a lost beat is a missed minute;
    - publishing as a farm_host decision rather than in `publish_commands`:
      the gate is already in one place.
- **Found by the end-to-end test:**
  - A station's first publish computed its edges against a scene without its
    profile, so they waited an hour. The first upsert now carries them.
  - The station's copy was written only after a merge, so a station stopped
    before anyone synced lost what it published. It now writes after
    publishing.
  - **Open, and not ours to fix:** once a station edits its own copy, a
    member's merge with it shows a `values` conflict on one random empty facet
    of the member's newest rune (both sides empty). Void Hammer's net layer
    warns *"a splice did not round-trip"*. It happened in 6 of 7 runs that
    published (some publishing only a part) and in 0 of 3 that did not. In one run the rune arrived with no name.
    The conflict shows on the merged copy, not as a lost write, but the
    nameless rune is a lost write. Drafted to Void Hammer (rule 4). Also
    noticed: a station never takes the host's starting history
    (`sync-start.replica.json` stays unread beside its copy), so it shares
    its first merge from scratch; that may be part of it.
    *(Later the same day: the conflict's cause was in Void Palabra, and the
    unread history was a separate bug of ours. Both are fixed, see the next
    entry.)*
- **Tests:** `hormiga_reliability_graph_smoke` (new) and
  `hormiga_reliability_smoke` cover each point above. `hormiga_station_seen`
  now checks what a station publishes into its copy: its profile, a tier, a
  date, six rounded edges, no hours, and none of the record's own keys.
- **Not done:**
  - the Allomone rule over the edges;
  - the measuring holiday's face;
  - signed deltas, which would turn rule 7's doubt into proof;
  - the app dialing in the ladder's order (phase 4).

## Reliability, phase 4, and the merge that wrote nulls (2026-12-20)

- **The conflict from phase 3 was Void Palabra's, and is fixed there.** Range
  reconciliation delivers a rune in batches, and the network layer splices
  after each one. Palabra's flatten shows a field whose register has not
  arrived yet as null. `observe` then wrote that null as the replica's own
  edit, which raced the creator's value, and null (the lowest) won: a `values`
  conflict, "a splice did not round-trip", and once a rune with no name. Palabra
  now leaves a null alone for a rune it already holds; its own log and a new
  replica test record it. The station end-to-end test went from 9 of 10 runs
  showing the warning to 0 of 7.
- **The starting history was never read** (a separate bug of ours, since
  2026-09-19; see [the discussion](/discussion/2026-12-20-the-starting-history-nobody-read.md)).
  The host now hands over the network replica's own history, as the database
  shares it (`Network::starting_history()`, added to Void Hammer with
  the author's leave, with a `net_smoke` case where the founder deletes a card
  between the copy and the first meeting). `net_open` merges it into a new
  replica, saves that, then removes the file. A HAVE_NET build's older path no
  longer consumes it. `hormiga_station_seen` deletes a contact in the same
  window and checks it stays deleted.
- **A station names a standing conflict in its log**, once per change
  (`sync: conflict: <kind> in <mantle>, <rune> <field>`), so the next one is
  not found by reading JSON. A conflict seen at one merge and gone by the next
  tick is a merge in progress, not a fault, and is not logged.
- **Phase 4, the uses** ([reliability §6 and §7](/concepts/platform/reliability.md)):
  - `lan-station list` is in the ladder's order (`reliability::rank_stations`):
    the member's own record first, then the tier each station publishes.
    Each line says `publishes: <tier>`, and why it is not believed when it is
    not.
  - The list ends with who holds the database (`graph::holding_of`): "no
    dependable holder: if the station is off, members in other places cannot
    sync" when none of them is dependable, and "not known" when nothing is
    published.
  - Two mistakes caught by the tests before shipping: `holding_of` read
    profiles by their immutable rune id instead of their name, and
    `rank_stations` built the profile's name from the station key's 32 raw
    bytes instead of their hex. Each read every holder as unknown.
- **Not built, and why:** placement by tier waits for profile placement,
  which `farm plug` does not have; `server status` naming the holders would
  bring the Core into the server-only target for one sentence; dialing stays
  "every path at once", because a member must stay current with every path
  it has, and the ladder orders what is shown, not what is tried.
- **Noticed:** `hormiga_sync_smoke` failed once under `ctest -j4` ("a
  protocol-1 peer reads a whole greeting naming protocol 3") and passed alone
  twice. It looks like timing under load, not a fault; it is written down here
  in case it returns. Also `hormiga_station_smoke`'s "keep 2: older releases
  are pruned": 3 of 40 runs failed while two builds ran, and 30 of 30 passed
  alone. That code has not changed since 0.7.0. Our guess is that Windows
  holds a just-written file for a moment, so `remove_all` fails and the prune
  skips that release until the next publish. The prune is best-effort by
  design; the test is not. Not fixed in this session.

## The open plaza: who is around me (2026-12-20)

The author's fourteen points on Hormiga Plaza, a brainstorm
(`plans/plaza-square-brainstorm-2026-12-20.md`, local) and four answers:
the engine in Void Buzz, one word list for all, *"1 left, Plaza, 1 right"*,
and *"lets release with everything ... we should clarify in this release that
this is still in testing"*. Built across five repositories; untested on phones.

- **The square** ([plaza](/concepts/sections/plaza.md) §3, §8). Plaza is
  Hormiga Plaza's centre button (an `all_out` face drawn in `phone/nav.cpp`),
  and its screen is a ground with me in the middle and everyone near as
  figures, names above, stations as boxes; drag, zoom, back to me. The scale
  fits the farthest person, and figures push apart on screen so none covers
  another (the first harness run drew three people on one spot). Tap a figure
  for its card: the kind of device, how far in words, and tags given to the
  pin they read out (`phone/phone_square.cpp`).
- **The beacon** (`domain/plaza_square.hpp`, pure, `tests/plaza_square_smoke.cpp`):
  thirteen bytes, pages every half second, a session id per opening of the
  app; who (kind, look, serves, tier, name length, strength at a metre), the
  name, and the eight nearest I hear. No pin, key, address, database or room.
  Through Void Hammer's new `beacon()` (its log) and `MaizRadio.java` (Void
  Maiz's log). The 2026-12-09 design (a near-silent advertisement, a card over
  GATT) is replaced where they differ; plaza §3 says what that costs, and
  Q210 asks whether to rotate the id within an opening.
- **Where they stand**: Void Buzz's first code, `voidbuzz/locate` (its log):
  per-link median and half-life smoothing, log-distance metres, stress
  majorization, Procrustes so the square never spins. Optional in Hormiga's
  build (`HORMIGA_HAVE_LOCATE`, found at `../VoidBuzz` or `../Void Buzz`);
  without it, a radial fallback. CI and the release workflow clone it
  (`VoidBuzz`), so the archives ship the engine too.
- **`app/plaza_live.cpp`**: on from a tap until the app closes (Q205), the
  radio shared with the LAN's loop (beacons forwarded, one poll a frame),
  `effect plaza-near [seconds] [json]` for the CLI, and the desktop stand-in
  `HORMIGA_SIM_BEACON`. **`tests/plaza_near_e2e.sh`**: three CLIs on one
  computer see each other by name, kind and look, the nearer one nearer, the
  distances between the others, and no pin crosses.
- **The figure** (Q209): head and shoulders, a patterned shirt; a look of
  five versioned bytes (`domain/look.hpp`) in the profile and on the beacon.
  The Profile opens on a **maker** (`LanRuntime::draw_look_maker`, both
  front-ends): the figure, then each part as a row of figures. The head sat
  above the shoulders in the first screenshot; it rests on them now.
  CLI: `plaza look`, `plaza device`.
- **Pins as words** (Q204): twelve BIP39 words (`vendor/bip39/`, MIT;
  `sync/pin_words.hpp`), four-letter prefixes accepted, hex still accepted;
  the join code also as three words, on both front-ends and the CLI.
  `plaza pin [--hex]`; `give`, `take-back`, `access` take either.
- **Local tags** (point 7): `plaza tag new --local`, *Only for me* on the
  card and the tags page; never sent, may still open databases here.
- **The rest of the fourteen points**: Databases is its own screen in Hormiga
  Plaza, with a Sharing side, and says whether the open database has a
  station; Settings is a gear; log out, the bar's arranging and the profile
  the apps share are in **Settings > Advanced** (and log out in the desktop's
  Settings > Advanced); no light/dark toggle anywhere; the Profile no longer
  promises carrying the person to another device (*"we can just grant
  multiple devices the same capabilities"*, Q206 stays open).
- **Caught**: `plazalive::snapshot()` never set its `radio` flag, so the
  square said there was no radio even with the stand-in; the field is gone and
  the screen asks the radio. And the layering check's phone rule had never
  been able to fail ([discussion](/discussion/2026-12-20-the-layering-rule-that-never-fired.md));
  fixed, and `ui/avatar_draw.hpp` is now `app/avatar_draw.hpp`.
- **Not built**: blocking a pin from my square; silent recognition between
  people who know each other; the giving moment over protocol 3 (§4); a
  class of UI commands (Q207); moving the radio Java to Void Hammer (Q208);
  the plaza on iOS.
- **Folded**: Q202–Q205 and Q209 into plaza §3 and §8 and
  [mobile](/concepts/sections/mobile.md); Q210 opened.

## 0.8.0's first CI: two tests that read their own harness (2026-12-20)

CI on `cec8992` was green on Windows and red on Linux and macOS, in tests,
not in what they test:

- **`station_seen_e2e.sh`** (Linux, macOS): *"the view did not say down"*. It
  did say down; it also counted one success. `stop_all` sent `kill` and went
  on, and a station asked to stop still answered the member's first dial while
  it shut down. On Windows `taskkill /F` ends it at once. `stop_all` now waits
  for each process to be gone (ten seconds, then `kill -9`).
- **`sync_smoke`, "an oversized frame from a hostile peer"** (macOS): the
  handshake succeeded; the test's own 200 KB send then failed because the
  listener rightly refused the frame and closed while it was arriving, and the
  test read the send's failure as the handshake's. The two are kept apart now,
  and the send never raises SIGPIPE (`MSG_NOSIGNAL`, `SO_NOSIGPIPE`).
- In the release folder, `headless_smoke` failed once while six APKs built
  beside the suite, and passed alone: load, not logic.
- The Plaza APK's first build failed on the new Java (a local named like the
  method's parameter in `MaizRadio.beacon`): fixed in Void Maiz before its
  commit. The compile in the APK build is the only Java check there is.

## 0.8.0's installer, read by hand: the word list's licence (2026-12-20)

- **The BIP39 licence was not going to ship.** 0.8.0 vendored the word list
  and named its MIT `LICENSE` in `THIRD-PARTY-NOTICES.md`, but not in
  `void.json`'s `ships_beside_binary`, so the staged installer carried the
  words compiled in and their notice nowhere. Found by reading the staged
  `.nsi` before `makensis`. Added; and `tools/lint_shipped_licences.py`
  (test `hormiga_shipped_licences`) now holds the three facts that keep it
  from recurring: every `vendor/` folder has a notices row, the row's licence
  is on disk, and it ships.
- **`rnslink_smoke` under load**: in the release folder's full suite (`-j6`)
  it failed after 131 s and passed alone in 12 s, as `headless_smoke` did
  earlier. Two network tests that are slow to fail under load; not changed
  for this release, noted so the next one is not a surprise.

## 0.8.0 shipped, in testing (2026-12-20)

The author: *"lets release with everything … we should clarify in this release
that this is still in testing"*, then *"make sure i have a local version of
these applications as well … and a desktop shortcut to all the hormiga
things"*.

- **Commits** `cec8992` (the work and the version), `1aec586` (two test
  fixes), `2f478dd` (the word list's licence, above); **tag `v0.8.0`** on
  `2f478dd`, after CI passed on all three systems for both later commits.
  Sibling commits first: Void Palabra `bb6b648`, Void Hammer `8325fae`, Void
  Buzz `9370740`, Void Maiz `2a9557a`.
- **In testing, said where it is read**: the release notes open with it and
  the feed's summary starts `IN TESTING:`. Not a GitHub pre-release: the feed
  and the README link `releases/latest/download`, which a pre-release never is,
  so marking it one would have left every installed copy on 0.7.0.
- **Built from the commit in a folder of its own**, as 0.7.0: 101 tests, one
  failure under load (`rnslink_smoke`, above), passed alone.
- **Windows installer:** `a95a82a5…`, 21,098,255 bytes. By hand in the
  `.nsi`, now by a script beside the release folder: the five Start-menu
  shortcuts and their removal, and `LICENSE.exe` back to `LICENSE` (the Mago
  naming bug, still open). Carries the BIP39 licence.
- **APKs:** six, version code 800, the Hormiga key (`37d0ee24…`), id and label
  read from each: Hormiga `eaed2292…`, Calendar `4f745a8c…`, Maps `e716445c…`,
  Notes `012f104f…`, Plaza `a450db68…`, Pagina `7c505d38…`. The Plaza APK asks
  for `BLUETOOTH_SCAN` (never for location), `_ADVERTISE` and `_CONNECT`.
- **Runners:** linux-x64 (`adc56287…`; the downloaded archive matched the
  runner's sum) with six AppImages, macos-arm64 and macos-x64, all built and
  attached.
- **Feed:** `latest 0.8.0`, hashes for the installer and the archive.
  `tools/check_release.py v0.8.0`: every app on every platform, 32 assets,
  and the feed says it (the first read 404'd for a minute after the upload:
  propagation).
- **On the author's laptop:** installed per user beside the earlier versions,
  six Start-menu entries, and six desktop shortcuts to the same binary
  (`--app calendar|maps|notes|plaza|pagina`). The installed CLI made a pin as
  words in a scratch folder, and the Plaza app opened.
- **Found while installing, not fixed:** `--state` naming a folder that does
  not exist answers *"held by another session (human, since unknown)"*. The
  lock beside the state file cannot be created, and Void Maiz's headless
  session reads every failed create as someone else's claim. It should say
  the folder is missing. A Void Maiz fix.

**Not done:** the plaza on two real phones (what this release is for); the
AppImages on a Linux screen; macOS run by a person.

## Agents on a person's databases: `.miga` from the CLI, `plaza search` (2026-12-21)

The author, after 0.8.0: *"make sure that like, cli stuff still works and
agents can also help with managing these files too. maybe plaza should have
some helper tools for this for database searching and stuff?"* Asked, they
chose: an agent may **open a `.miga` and save back** into it; a **search of
names and tags, capped**, across every database on the device; and the test
entries removed from their list.

- **What the check found.** The CLI's banner and `--describe` briefing said
  `"version": "0.1"` (a literal since the start; now `HORMIGA_VERSION`).
  `plaza databases` listed only `.miga` files and every verb refused a
  `.miga`, so an agent could see a person's databases and open none. And the
  test suite had been writing into the person's own list of databases
  ([discussion](/discussion/2026-12-21-the-tests-that-wrote-into-the-persons-list.md)).
- **`--state X.miga`** ([miga-format](/concepts/platform/miga-format.md), "The
  command line on a `.miga`"; `main/miga_cli.cpp`): the CLI's own working copy
  in Rancho's cache, saved back after a run that logged a change, with a
  backup first; refused before it starts while a person has the file open in
  any Hormiga app (`--no-save` reads). Driven against the real desktop app
  holding the file: refused while open, `--no-save` read it, saved once it
  closed. A v4 file checked by hand (23 MB, 20,000 cards).
- **The first version repacked on a read**: it judged "changed" by the
  document's bytes, and every session rewrites the document. Found on a
  database packed elsewhere; now a run counts as a change only if it logged a
  command, and the test has that case.
- **`plaza search <text> [--tag] [--in] [--limit] [--per-db]`**
  ([plaza §12](/concepts/sections/plaza.md)); `app/plaza_search.cpp`: an index
  per database in `rancho::cache_root("hormiga-search")`, built from the
  `.miga` without its pictures (`store::open_bundle` with no assets folder),
  kept while the file is unchanged.
- **Sandboxes**: `HORMIGA_DATA_DIR` moves every per-user folder of Hormiga's,
  and every test gets one, with `RANCHO_CACHE_DIR` and `RANCHO_KEEP_DIR`. A
  sandboxed search before that change read the author's databases folder;
  read only, the files checked unchanged.
- **AGENT-GUIDE.md**: how to work on a `.miga`, the floor, `plaza search`, a
  sandbox; the Plaza section brought to 0.8.0 (pins as words, `--local` tags,
  `look`, `device`, `plaza-near` as an effect to ask about first).
- **Test**: `hormiga_miga_cli` (`tests/miga_cli_e2e.sh`), 11 checks. The
  2026-08-18 guard in `headless_smoke.sh` ("a .miga bundle is refused")
  failed, as it should once the refusal went; it now guards what the refusal
  was for: a read leaves the bundle byte-identical, and an edit lands inside
  the envelope with no phantom document beside it. Full suite: 103 tests,
  `rnslink_smoke` failing only under load, as before.

## Agents read a large database a piece at a time; Pagina builds websites (2026-12-22)

The author: *"make sure there are also sufficient help commands and
documentation in the okf so agents know how to use all these tools … miga
files can be quite large, so simple listing a miga file isn't exactly the best
choice, there should be ways to section things, preview the miga file … miga
files often contain sensative information … make sure that in this release
that hormiga pagina is also properly set up to actually work with antfarms …
a true website builder now … both for a user and an agent."*

- **`voidhormiga-cli guide [topic]`** (`main/guide_text.hpp`): the map an agent
  starts from, with topics databases, privacy, website, antfarm, plaza,
  changes. AGENT-GUIDE.md opens on it.
- **`miga info|list|show|forget`** ([agents and
  databases](/concepts/foundation/agents-and-databases.md);
  `main/miga_read.cpp`): what a database holds by section and kind, without
  reading a card (Void Rancho's new `Store::glyph_counts`); one page of cards
  (25 by default, at most 500, `--offset`, `next_offset` in `--json`) by kind,
  tag expression or part of a name; one card. All read the search index
  (`plaza search`'s), never the file twice, and never write it; `forget`
  drops the indexes. With no `--mantle` they read the organization's data
  section.
- **What an agent is not shown** (`domain/sensitive.hpp`): every field is one
  of four classes. Personal (email, phone, address, birth, health, money; on a
  person also place, age, guardian …) and internal (notes, the text of notes
  and tasks) are withheld as `[class, N bytes: --reveal class]` until the run
  names the class; a secret (password, token, key, credential) is never shown,
  even with `--reveal all`. Names and tags show: a person's own choice
  (2026-12-21). What is still open: a log of what an agent read (Q212).
- **`site`** (`main/site_cli.cpp`, `domain/site_build.hpp`): templates, new
  (with a template, applied by an agent for the first time: the `doc` verbs
  are the app's console's), outline, page add, add, set, move, rm, theme,
  check, mark, connect, preview, publish. Each change one batch, one `undo`.
- **Pagina's Websites** (`ui/pagina_site.cpp`; [builder for
  everyone](/concepts/website/builder-for-everyone.md),
  [Pagina](/concepts/sections/pagina.md)): New website and the list beside the
  documents; an open site is the Builder's own windows under a strip with its
  Antfarm wiring, Connect, Check, Templates, Style, Preview and Publish (asked
  first). In Hormiga's own window a website opens in the Builder tab.
- **The Antfarm took every website for a newsletter**
  ([discussion](/discussion/2026-12-22-the-websites-filed-as-newsletters.md)):
  only the showcase wrote the `document` rune that says *website*. Now a new
  site and a template write it, and a document with pages counts as a website
  without it. `connect_site` (`app/farm_host.cpp`) adds the site's node, its
  data, its local preview (taking the domain over from another site: two at
  `/` fail) and its web domain, refusing one that already publishes a site
  (several per domain: Q211). `site` reconciles the chambers itself, so a site
  made after the Antfarm is in it.
- **An Antfarm edit on a `.miga` was never saved back**: `farm` returned before
  the save. Fixed in `headless.cpp`; the test has it.
- **Tests**: `hormiga_miga_cli` grew the readers, the withheld classes, a
  secret never printed, `guide`, and the farm save-back;
  `hormiga_site_cli` (`tests/site_cli_e2e.sh`) builds a site from a template,
  edits it, checks it, connects it before and after the Antfarm and a web
  domain, previews it (and a second one taking the preview over), and has
  publish refused without the grant, rehearsed with `--dry-run-effects`, and
  refused on a taken domain. Asked: Q211, Q212, Q213 (forms).
- **CI on Linux failed the new site test, not the code**: it looked for the
  preview with `find … | head -1`, and Linux lists a folder in another order
  than Windows, so it read another `index.html` in the sandbox. It reads the
  folder the preview says it built into now. The same run failed
  `hormiga_station_rns` ("bob is not in the station's copy") after the sync had
  reached the station: it reads the station's file 4 s later, a race of its
  own, first seen here.

## 0.9.0 shipped, in testing (2026-12-22)

The author asked for this release with the work above: *"after you've thought
about these other things, make sure to commit and give a new release."*

- **Commits** `b116f78` (the work and the version), `68cc922` (the site test on
  Linux, above); **tag `v0.9.0`** on `68cc922`, after CI passed on Windows and
  Linux. macOS CI got no runner twice ("not acquired … capacity"); the
  release workflow's macOS legs did run. Sibling commit first: Void Rancho
  `f38cc95` (`glyph_counts`). Maiz, Palabra, Hammer, Buzz unchanged since 0.8.0.
- **In testing**, said in the notes' first line and the feed's summary, as
  0.8.0.
- **Built from the commit in 0.8.0's release folder** (its worktree moved to
  the commit; the clean Maiz and Palabra copies reused, unchanged; junctions
  to the rest). Its suite, run beside the APK builds: 103 of 104, and
  `hormiga_station_seen` failed with *"a conflict is standing"* (a card
  deleted after the copy, present on the other side); alone it passed. It
  passed in both full runs in the working tree. A merge that loses a race under
  load is worth a look of its own; not changed for this release.
- **Windows installer:** `cb72cf46…`, 21,343,795 bytes, staged by Mago from the
  commit, `.nsi` patched by the same script (five Start-menu shortcuts and
  their removal, `LICENSE.exe` back to `LICENSE`). The staged folder carries
  the new OKF pages and AGENT-GUIDE.md.
- **APKs:** six, version code 900, the Hormiga key (`37d0ee24…`), id and label
  read from each: Hormiga `952b5efe…`, Calendar `e0049e9b…`, Maps
  `1dd0336a…`, Notes `9950f1fa…`, Plaza `b5ebefa4…`, Pagina `38a56d0c…`.
- **Runners:** linux-x64 (`9818785f…`; the downloaded archive matched the
  runner's sum) with six AppImages, and macos-arm64; macos-x64 still building
  when the feed went up.
- **Feed:** `latest 0.9.0`, hashes for the installer and the archive.
  `tools/check_release.py v0.9.0`: every app on every platform, 32 assets,
  and the feed says it.
- **On the author's laptop:** installed per user beside 0.8.0; the Start menu
  and the six desktop shortcuts open 0.9.0. The installed CLI answered `guide`
  and `site templates`.

**Not done:** the website screen used by a person (it was driven by a script
and photographed: the rail, an open site, Check); a publish to a real web
domain (rehearsed with `--dry-run-effects` only); the plaza on two real phones.

## The map as a drafting table; Hormiga Maps gets the desktop map (2026-12-24)

The author's five asks for Hormiga Maps: box select that does not need the
whole thing inside, keys for the tools, labels that turn to fit a tall room,
CAD as the model for a floor plan (*"maintain ratio distance, even if I move
multiple objects"*), and pictures on the map. Asked how, they chose: Maps gets
the desktop map; Shift-drag stays the box, catching by overlap with a
tolerance, on the edited layer, on Earth too; moving several keeps spacing,
dimensions shown, sizes typed (units per canvas later); pictures on Earth and
plans, stretched, cropped and faded. New page:
[drafting](/concepts/sections/gis/drafting.md).

- **Box catch** (`domain/map_select.hpp`, `ui/map_draft.cpp`): the share of a
  shape inside the box, its area clipped to the box (a line: its length);
  caught when no more than the tolerance lies outside. Default 100 %: touching
  is enough. Only the edited layer; Shift-click still reaches anything. The
  old gather moved out of `ui/map.cpp` (1931 → 1909 lines with every hook).
- **Keys**: V R E P I G, Delete (shapes and pictures), Ctrl+A (the edited
  layer), arrows nudge (a grid step; Shift ten); only while the pointer is on
  the map and nothing is typed. Each tool's tooltip says its key; the keyboard
  button among the tools lists them. The phone harness learned letters and
  arrows (`key r`, `key left`).
- **Labels turn** (`domain/label_fit.hpp`, the shared `draw_shape_label`):
  horizontal when it fits, else along the long side of the smallest rectangle
  holding the outline; `label_orient` blank/`horizontal`/`vertical`, three
  radio buttons in the label card. Desktop and phone alike. A turned label is
  laid out flat first, and ImGui drops glyphs outside the clip rectangle as it
  lays them out: the first screenshot showed "ha" of "Long hallway". The clip
  rectangle now holds the flat text too.
- **CAD**: several selected move by one offset in one batch (a plan's offset
  in its own units, so spacing is exact; with snap, the pressed one lands on
  the grid); dimensions for one shape (width and height, a polygon's sides)
  and between two (centres, dashed); *Size and place* card (centre, width,
  height; `350 cm`, `12 ft`, `4'6"` converted; keep proportions); Shift on a
  corner keeps proportions (`domain/map_measure.hpp`).
- **Pictures** (`ui/map_image.cpp`): `mapshape` `kind=image` with `image`,
  `crop`, `opacity`; drawn before every other shape; placed by the picture
  tool at their own proportions; Crop with the handles moves the frame over a
  picture that stays put (the whole file ghosted while dragging); *Picture*
  card with change, crop, show all, opacity.
- **Hormiga Maps on a desktop** (`desk/deskmaps.cpp`): the full map in its own
  window, a Maps / Edit / Help menu, Ctrl+S, Ctrl+Z/Y, Ctrl+Q, its own cache
  (`hormiga-maps`) and layout file (`maps-imgui.ini`), turns through the
  `.miga` on focus. `--phone` still plays the phone's map.
  `card_begin`/`card_end` left `inspector.cpp`'s anonymous namespace so the
  map's cards are cards.
- **Checked** in the harness on a sandbox floor plan with two layers: a box
  over part of a desk and part of a hallway caught only the desk (the edited
  layer); dimensions 4 m × 2 m; two selected showed 9.22 m between centres;
  dragging one of two moved both; R armed the rectangle (and did nothing while
  the namer had the keyboard); Ctrl+A caught the two things on Furniture;
  two right arrows moved both 2 m; Delete removed a shape; "20 ft" with keep
  proportions made 13 × 8 m into 6.1 × 3.75 m; a crop of the bottom edge by
  1 m wrote `0.1,0.1,0.6,0.4666`. `hormiga_map_draft_smoke`: 31 checks.
- **Not checked**: the picture tool's file dialog (the harness cannot answer
  a desktop dialog; the picture was made from the CLI), box select on Earth,
  a turned label on a slanted polygon on screen (the domain test has it).
  Asked: Q214 (where the tolerance lives), Q215 (Delete on a marker).
