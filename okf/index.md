---
okf_version: "0.1"
type: Index
title: Void Hormiga
description: The front door — what Void Hormiga is, the founding commitments, and where every other document lives.
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-07-16T00:00:00Z
---

# Void Hormiga

**The outreach organization's application.** A native C++20 desktop app, founded
2026-07-15, built on Void Core (`../VoidCore`, the engine) and Void Maiz
(`../VoidMaiz`, the view — we are its client #2, the first data-heavy one).

One sentence: **Void Hormiga keeps a community-outreach organization's people,
events, images, and resources as tagged runes — and composes newsletters and
static websites out of that data as snapping content blocks — local-first,
encrypted, and collaborative across a room or across states.**

> **Name.** *Hormiga* — ant. **Void Hormiga is the full official name; the UI
> drops the "Void"** (author, 2026-07-16) — like Adobe Photoshop: the family
> prefix is formal, "Hormiga" is what users see and say. Repo and stack-facing
> artifacts stay `VoidHormiga`/`voidhormiga`. The ant metaphor is structural,
> not decorative: the organization's backends form the
> **[Antfarm](/concepts/platform/antfarm/index.md)**, and its colony of small tagged things
> does the work.

# The founding commitments

1. **The model lives in Void Core; the dispatcher is the only door.** Every
   contact edit, block snap, tag pass, and deploy is a logged, replayable
   dispatcher command. The CLI (the command bar *inside* the app), the GUI, and
   any agent are three callers of the same verbs — one interaction surface.
2. **Local-first is the resting state, not a feature.** The default install
   works forever with no network: embedded SQLite, local filesystem assets, a
   JSON snapshot fallback so no failure mode is a dead app. The network is
   something an admin *adds*, as [Antfarm](/concepts/platform/antfarm/index.md) holidays.
   **Since 2026-12-03, adding it is expected, not exceptional:** a Reticulum
   mesh of peers is the network Hormiga is designed for, and the internet is
   a first-class interface of that mesh, so members in different states can
   share one database. Encryption and the privacy seams do not loosen with
   it. See [network posture](/concepts/foundation/network-posture.md).
3. **End-to-end encryption is a pillar, not a feature.** One vendored crypto
   dependency (libsodium); a mandatory passphrase on the org registry; privacy
   enforced at seams, not by template convention; collaboration protocols are
   E2EE by design. See [security](/concepts/platform/security.md). Corollary: **the repo
   root is a public artifact** — no member data, exports, or credentials beside
   the code, ever.
4. **One block graph, many outputs.** A document is a mantle of snapping block
   runes; rendering is per (glyph × domain) — the same `event_grid` becomes
   table-layout email HTML or a responsive web page. A theme is a renderer
   pack. See [blocks & domains](/concepts/sections/blocks-and-domains.md).
5. **A conformant client, never an upstream editor.** Void Core and Void Maiz
   gaps go through their `MESSAGE_*` files; this repo never patches them. We
   consume the sibling-repo pattern (`add_subdirectory`) like every Void Maiz
   host, and we report real measurements upstream (scale, gaps) as evidence.

# Map

**The concepts live in seven folders** (restructured 2026-08-27 — seventeen
files in one directory had stopped being a structure and started being a pile).
Each folder has its own index explaining its boundary, and
`tools/lint_okf_links.py` runs in CI so a moved page takes its inbound links
with it.

| folder | what belongs there |
|---|---|
| [foundation](/concepts/foundation/index.md) | what the application *is*, prior to any feature |
| [sections](/concepts/sections/index.md) | the rooms: Data, Builder, Calendar, the map (a GIS folder), the phone |
| [website](/concepts/website/index.md) | **the first output since 2026-11-18**: chrome, blocks, the community calendar, the gallery, themes, templates, privacy, and the recipe an agent follows |
| [platform](/concepts/platform/index.md) | the machine underneath: storage, backends, privacy, network |
| [allomone](/concepts/allomone/index.md) | the rules engine, adopted from Void Maiz |
| [projects](/concepts/projects/index.md) | the neighbours: sibling repos and the test colony |
| [contributing](/concepts/contributing/index.md) | how somebody who is not the author changes Hormiga |

## foundation — what this is

- [Application boundaries](/concepts/foundation/application-boundaries.md) —
  the three kinds of dependency (runtime / capability package / sibling
  application), what a separation costs a *user*, and the four-layer
  decomposition of the map that says which part of it is actually separable.
- [Hormiga's three DSLs](/concepts/foundation/dsls.md) — **Builder** = layout
  DSL (grid, no logic), **Antfarm** = interface/protocol DSL (node-graph, the
  I/O boundary), **Allomone** = logic/scripting language (text) that consumes
  the other two. Answers "does changing a card color need the Antfarm?" (no —
  the app is the interior/default output).
- [Network posture](/concepts/foundation/network-posture.md) — **2026-12-03**:
  local-first, mesh-optimal, internet-capable; what loosened, what never
  moves, the three tests for any networking feature, and other users assumed
  hostile.
- [Data model](/concepts/foundation/data-model.md) — the five kinds of things
  an outreach org runs on, as glyphs; tag axes + temper hygiene; relations as
  edges.

## sections — the rooms

- [Workspace & sections](/concepts/sections/workspace-and-sections.md) — the
  application's shape: Data / Builder / Antfarm / Territory / Calendar as the
  main sections over one core; the panels/windows overhaul; the widget-toolkit story.
- [Builder](/concepts/sections/builder.md) — the Q20 pivot (a data-bound
  Figma): components on a grid, Newsletter (HTML) vs Website (JS), live
  preview, bands, multi-page, authored navigation, a real theme; every gesture
  a `doc` verb.
- [Builder roadmap](/concepts/sections/builder-roadmap.md) — the do-list: every
  planned Builder feature with a ✅/🔨/⬜ status.
- [Blocks & domains](/concepts/sections/blocks-and-domains.md) — documents as
  block stacks (Node Blocks applied); query-backed blocks and `materialize`;
  renderer packs per (glyph × domain); themes; the website story and the
  dogfood target.
- [Calendar](/concepts/sections/calendar.md) — dated runes on a time grid:
  3-day/week/month views styled by the map's rules engine; static + web
  exports; grounded in RFC 5545 (model) and FullCalendar (view vocabulary).
- [Calendar roadmap](/concepts/sections/calendar-roadmap.md) — the calendar's
  do-list, reorganized 2026-09-10 around the author's identity statement: Hormiga
  is **the compatible calendar, a hub of all other calendars**, not a super
  calendar. The X-track (exchange) makes "we are not exclusive" a property of the
  mechanism — one `VEVENT ⟷ rune` lens, and every calendar system a transport
  onto it.
- [GIS](/concepts/sections/gis/index.md) — **a folder since 2026-10-05**, the
  map's documentation boundary drawn where a code boundary would one day be
  (the author: modularize in the OKF now, separate later, if ever). Inside:
  [Territory](/concepts/sections/gis/territory.md) (the map: location-faceted
  runes over a swappable source, layers as tags, views and channels, rules,
  shapes, reference points, exports); [the map on a phone](/concepts/sections/gis/phone.md)
  (built 2026-10-04: one finger pans, a long press adds or picks up, a sheet
  answers, location on a tap, notes on places, pins from their own geometry);
  [worlds](/concepts/sections/gis/worlds.md) (universal, anchored and
  Earth-only ideas: a feature asks the world whether it can exist there);
  [the ground](/concepts/sections/gis/ground.md) (2026-11-14: snapping, paths
  and perimeters that follow streets, from an imported OSM extract; one graph
  per canvas); [roads](/concepts/sections/gis/roads.md) (grade, the lowest
  surface grade wins, the edge cases and the places that test them);
  [generation](/concepts/sections/gis/generation.md) (perimeters and paths as
  one system, stored as a recipe of ordered links);
  [interactions](/concepts/sections/gis/interactions.md) (how drawn things
  meet, derived, never stored); [research](/concepts/sections/gis/research.md); and the
  [roadmap](/concepts/sections/gis/roadmap.md).
- [Hormiga on a phone](/concepts/sections/mobile.md) — **opened 2026-09-22**:
  a significantly smaller Hormiga that puts UX first, as the author asked. The
  phone is a member doing field work, never the host or the composer. On a
  phone the Builder is the Data tab, because blocks are query-backed. A third
  front-end, and what Void Maiz does and does not yet carry for it.
- [Hormiga Pagina](/concepts/sections/pagina.md) — **opened 2026-12-07,
  proposed**: writing with the graph. A document editor in which every
  reference is a chip (a rune id and a presentation hint, never a copy) and
  the document is a rune that gives context to what it references. Replaces
  Notes; meeting notes is the flagship template.

## website — the first output

- [The website](/concepts/website/index.md) — **its own folder since
  2026-11-18**, when the author made websites "a bit more important than
  newsletters". The rules every part keeps (the database is the model,
  progressive enhancement, the compute boundary, the render seam as the
  privacy seam, generic blocks, bilingual). Then: [chrome](/concepts/website/chrome.md)
  (a header that condenses, a phone menu, the page's own sticky section bar),
  [blocks](/concepts/website/blocks.md) (every block, on a page and in an
  inbox), [events](/concepts/website/events.md) (cost, ages, register, facet
  chips, Free-only, Show more), [gallery](/concepts/website/gallery.md) (views,
  a viewer with palettes and EXIF, albums, shareable photos),
  [motion](/concepts/website/motion.md) (entrances, moving headings, loops,
  hovers, blocks that react to each other, depth, count-up; 2026-12-05),
  [layers](/concepts/website/layers.md) (layered rows of transparent pictures
  and symbols, decks, pinned rows, the whole symbol set),
  [themes](/concepts/website/themes.md) (Studio and Hub presets, a document's
  own theme, the motion level), [templates](/concepts/website/templates.md)
  (Community Hub, Studio, Spotlight, Storefront; the cat colony's four sites),
  [privacy](/concepts/website/privacy.md), the
  [recipe](/concepts/website/recipe.md) for an agent, and the
  [roadmap](/concepts/website/roadmap.md).

## platform — the machine underneath

- [.miga v3 format](/concepts/platform/miga-format.md) — the whole database as
  one portable, switchable, backup-able bundle: every mantle + assets +
  encrypted secrets; working-copy vs bundle (git-shaped); re-derivable vs
  irreplaceable; online/offline load. Resolves Q17 + Q19.
- [The application as data](/concepts/platform/shell.md) — **2026-11-15.** The
  `.miga` carries the application as well as the database: its tabs, their
  order, a default layout, and *screens* a client builds in the Builder (lists,
  forms, inputs, buttons whose actions are console lines). Devices are reached
  through the Antfarm's general `device` node.
- [The Antfarm](/concepts/platform/antfarm/index.md) — **a folder since
  2026-09-22**, for the redesign the author is about to lead: holidays as the
  visible nervous system (one rune per backend, payload-typed ports, gated
  effects, capabilities instead of vendors). Seven pages: the graph as built,
  holidays, capabilities, how outside APIs map on (research), across devices,
  **CLI example usage** (real transcripts), and the redesign workbook. Writing
  it found two things: the dispatcher accepts ill-typed links, and no code
  reads the wiring. **Antfarm v2 was designed 2026-09-28** in
  [v2/](/concepts/platform/antfarm/v2/index.md): the `.miga` as chambers
  (Data, Assets, Network, Documents) whose mantles flow and are filtered like
  Blender geometry, tunnels between them, rivers where data rests, shared keys,
  documents (calendars and maps included) that render to domains, and a canvas
  drawn as an ant farm's cross-section with the effect boundary as its surface.
  A new version with a migration. **Built the same day, in two passes**: the
  chambers are real mantles, v2 nodes run gated effects (import, store, check,
  preview, publish), and the Cat Dataset ships with a showcase Antfarm. **Since 2026-10-19 it is
  the only Antfarm**: every database is converted on open, and the older
  format is read only where a feature still keeps settings there. Before that, v1 ran
  beside it.
- [Security](/concepts/platform/security.md) — the E2EE posture: at-rest
  encryption, the render-seam privacy rule, the three collaboration modes,
  signed releases.
- [Scale](/concepts/platform/scale.md) — **opened 2026-10-24 by issues #1 and
  #2**: a database of 10^5 runes, measured before anything changed. Open 3.1 s
  to 0.6 s off the UI thread, the Data tab O(visible), the projection's O(E·N)
  and the section ping-pong removed, and the core's undo memento reported upstream.
  Then a 5×10^5 stress database, opened in the app and sampled until it opened.
- [Clusters](/concepts/platform/clusters.md) — **proposed 2026-10-25**: the
  author's "smaller and smaller clusters" as the unit a weak device holds; Void
  Maiz's Leiden hierarchy, measured, and what loading by cluster would take.
- [Data planes](/concepts/platform/data-planes.md) — the admin database, the
  publication and the inbox: what is authoritative in each, why they must never
  merge, the two kinds of "cloud save", and why claiming a contact must not
  search the database.
- [The web platform](/concepts/platform/web-platform.md) — domain and hosting;
  what a visitor is allowed to do; the AWS mapping and the order to build it.
- [Identity](/concepts/platform/identity.md) — **opened 2026-08-27**: the admin
  profile, the signed-in identity and the contact as three different things,
  and why a profile is a credential on a device rather than a person. Many
  profiles, one contact; never a `contacts.is_admin` column.
- [The download page](/concepts/platform/download-page.md) — **built and live
  (2026-09-08), on a client's site**: where the installer is hosted and how a
  stranger gets it. GitHub Releases rather than the website (release assets live
  outside git's history; a 7 MB binary in a Pages branch does not, once per
  release forever), and **the button carries no version number** — a
  stable-named copy of each release makes one URL permanently correct, so
  shipping a new version never means redeploying the site. **§5(d) is the OS
  detection the author asked for**, in the only shape it survives: a `platform`
  field on `download` and `link`, a grid row of them as a *platform set*, the
  visitor's own moved first and labelled, and **none of them ever hidden** — a
  rule turned into a property of the mechanism. Also the honest part: nothing is
  signed, so the page says what SmartScreen will say before it says it.
- [Distribution](/concepts/platform/distribution.md) — **opened 2026-09-04**:
  how the application reaches a machine that is not the developer's, and how the
  person on it hears about a newer one. Void Mago compiles `void.json` into a
  side-by-side per-user installer; the update client is ours. **The hub is a
  file** — one `void-updates.json` beside the installers, read by each
  application about itself — because a hub is an application you must install
  before the application you actually wanted. The rule the whole design turns
  on: *a check is a network request a person did not make*, so the preference
  starts at "unasked" and lives beside the install rather than in the org.
- [The networking stack](/concepts/platform/networking-stack.md) — **the map,
  dated 2026-10-18.** Void Hammer now reaches devices and runs the sync engine;
  Void Maiz owns what networking looks like; Void Palabra owns what crosses;
  Hormiga owns who may join and what may leave. The current APIs, what Hormiga
  still uses by compatibility, the Reticulum announce privacy gate, and the
  approved order of work. Evidence: [the audit](/audits/networking-stack-audit-2026-10-18.md).
- [A database is its own room](/concepts/platform/database-separation.md) —
  **built 2026-10-18**, after the author's test colony kept syncing into the
  next database opened. Joining is the only way two files are the same
  database; every copy is a new one. A database's room key and member list live
  in this device's keyring under its id, its room is bound to that id, every
  link proves it, and switching ends every link. Where it goes next is the
  Antfarm: [the networking nodes](/concepts/platform/antfarm/v2/networking-nodes.md),
  which say where a database lives on a device and whom it speaks to.
- [Reliability](/concepts/platform/reliability.md) — **designed 2026-12-19,
  phases 1-2 built the same day, phase 3 (publishing) 2026-12-20**: how much a
  device can be counted on as a server, measured, never declared.
  Six measure runes a device is connected to by weighted edges (availability,
  reach, mobility, power, capacity, record), a tier (unknown, occasional,
  scheduled, dependable, always), and a role (host, reference point, holder,
  large) as a separate axis. Raw measurements never leave the device; a
  station, or a device whose person turns it on, publishes its tier and six
  rounded numbers, its hours only when asked. A published tier is a claim:
  each member's own record outranks it. The thresholds come from Tor's relay
  flags (98%, 7 days between stops). Q197-Q201 decided.
  `voidhormiga-cli reliability [show|seen|summary|publish [hours] [on|off]]`.
- [LAN sharing](/concepts/platform/lan-sharing.md) — **opened 2026-09-16**: a
  profile that belongs to the person at the computer; sharing a database as the
  sealed, approved provisioning of another device (the database, the files the
  Antfarm says cannot be fetched, the keys); a members registry of its own;
  presence sealed to a room key with one colour per person; private notes; and
  the Antfarm nodes that decide it. What is Void Palabra's, and what an AWS relay
  would change.
- [Collaboration](/concepts/platform/collaboration.md) — **opened 2026-08-27**:
  one database, several devices. The merge is Void Palabra's and is built; the
  transport is ours for now, LAN first, with a UDP beacon, an out-of-band short
  authentication string, and a sealed TCP stream. Sync writes through the
  dispatcher like everything else.

## allomone — the rules engine

- [Allomone](/concepts/allomone/index.md) — a folder. **Adopted from Void Maiz
  2026-08-10** (we proposed the move; they built it): the grammar, evaluator
  and composition engine are upstream's, and what is ours is a domain library —
  subjects, our property vocabulary and its **merge laws**, twenty-two domain
  predicates (dates, geography, roles, the graph), our glyphs. Rules are a
  **set, not a sequence**: many independent sources state what should be true, a
  lattice merge composes them, and a genuine disagreement *across* sources
  surfaces as a conflict a human settles with a logged command instead of being
  decided by evaluation order. Derive-only. Start at
  [adoption](/concepts/allomone/adoption.md) — the rest of the folder is the
  history that earned the move.

## contributing — how others change Hormiga

- [Contributing](/concepts/contributing/index.md) — **opened 2026-10-23**: the
  pipeline as its own thing, from `voidhormiga-cli report` through the issue
  forms, the intake scan, triage, review and merge. The rule underneath it is
  that **a role is an account, not a device**, so nothing in it needs the
  machine the author happens to use. [Intake](/concepts/contributing/intake.md)
  keeps a report from carrying anyone's data;
  [maintainers](/concepts/contributing/maintainers.md) lists what a maintainer
  needs on a new computer, and what is still tied to one (the Windows
  installer, the Android key, the names list's master copy).

## projects — the neighbours

- [Void Reyna](/concepts/projects/void-reyna.md) — **a sibling project, founded
  2026-08-12 at `../VoidReyna` with its own OKF** (this page is Hormiga's view
  of the seam; that repo is the source of truth): the dataset generator, and
  the place **holidays get taken seriously as the transformation primitive**.
  Harvest → archive → extract → emit, with the impure crossing quarantined at
  the boundary and everything interesting on the pure side (Void Core's own
  invariant). A holiday is *an effect boundary plus a pure `Lens`*, lenses
  compose, and that makes the **pivot rule** — never write a direct A→B adapter
  when A→pivot→B exists — a theorem rather than a preference.
- [The Civic Record](/concepts/projects/civic-record.md) — **proposed
  2026-08-12**: a public website monitoring one city's government (Springfield,
  Oregon) — council members as contacts, meetings as mantles of attributed
  statements, and `policy`/`revision`/`provision`: a versioned DAG over a tree,
  because a policy is defined by its delta. Votes are edges onto a revision.
  Also where the "should Hormiga become five applications?" question is
  answered: four views over one model stay together, the dataset generator does
  not.
- [Networking is Reticulum](/concepts/projects/void-snape.md) — **decided
  2026-09-23**: all device-to-device networking runs over Reticulum, with Void
  Palabra as its Void translation (a short-lived sibling, Void Snape, was
  archived). Hormiga re-implements its member sharing on it.
- [Void Maiz, September 2026](/concepts/projects/void-maiz-uptake.md) — what
  Void Maiz absorbed from Hormiga and built on Interaction Combinators, and what
  we take up, piece by piece. Hormiga builds against it unchanged.
- [Void Verguenza](/concepts/projects/void-verguenza.md) and
  [Void Chisme](/concepts/projects/void-chisme.md) — **sibling applications
  founded 2026-10-01**, each with its own OKF. Both have phase-0 code as of
  early October: a single-device vault, and a network library with a CLI and a
  window. Their Hormiga-facing seams (the client protocol and the observer
  role) are later phases, so neither is integrated today.
- [The Cat Dataset](/concepts/projects/cat-dataset.md) — a public, synthetic
  test colony (50 tag-rich fictional cats + linked birthday events) built by a
  C++ generator through the real dispatcher; replaces testing Allomone on the
  private partner organization, with the set-theory example baked into its tags.

## The documents that are not concepts

- [Verb & noun inventory](/verbs.md) — the CLI vocabulary Hormiga adds to the
  voidscript surface (Q8); seed status, validated in phase C.
- [Roadmap](/roadmap.md) — phases A–F, gated by exit tests, not calendar.
- [Developer questions](/developer_questions.md) — open decisions with leans.
- [Developer explanations](/developer_explanations.md) — a living tutor doc:
  concepts unpacked in plain language for the author (derive vs materialize,
  conflict resolution, reactivity, round-tripping, …).
- [Log](/log.md) — the running history.
- [Discussion](/discussion/index.md) — **opened 2026-11-04**: the one speculative
  part of the OKF. After a mistake, why we think it happened and what might
  have prevented it, as hypotheses that may be wrong. Skip it to start working.
- `okf/audits/` — **dated measurements of this codebase and its siblings**,
  such as the [networking stack audit](/audits/networking-stack-audit-2026-10-18.md).
  An audit measures Hormiga, never a database it runs on.
- **There is no `okf/reports/`, and there must not be.** Field reports from
  agents running Hormiga against a real database stay beside that database. Their
  findings reach this OKF as facts about Hormiga, with the client unnamed. See
  [what may be public](/concepts/foundation/what-may-be-public.md): the folder
  existed twice, and the second time it shipped in sixteen releases.
- `DESIGN.md` (repo root) — the dated founding design document, the one place
  that references the predecessor project freely. This OKF supersedes it
  concept by concept as things stabilize.
- **Inter-project messages** (repo roots, relayed by the author) — the seam
  with Void Maiz / Void Core. **Uniquely titled since 2026-07-21** (a bare
  generic name lets an agent read a stale message as the live one): outgoing
  `MESSAGE_FOR_<RECIPIENT>_hormiga-<topic>-<YYYY-MM-DD>.md`, replies arrive
  as `MESSAGE_FOR_VOIDHORMIGA_<sender>-<topic>-<date>.md`. A consumed message
  is folded into the [log](/log.md) and deleted — the log is the durable
  record of every exchange (founding 2026-07-15 through the canvas-actions
  reply 2026-07-21), not the message files.

# Status

**2026-11-18: the website comes first.** The website has its own OKF folder,
and its features are now designed for the web rather than adapted from email:
a header that follows, a section bar per page, a community calendar with
facets and a Free switch, a photo gallery with a viewer, marquee/FAQ/feature
blocks, the Studio and Hub presets, a theme per document, and three templates
the cat colony builds as three live sites. Two long-standing defects were
found by looking at screenshots: fluid type had never applied, and photos were
published with their GPS position. See [the website](/concepts/website/index.md).

**2026-10-19: one Antfarm.** The old Antfarm is no longer a choice, on any
screen or in the CLI: every database is converted to the Antfarm when it
opens. Before that, the Antfarm was made the safe road in fact: its map
output now passes the privacy seam, it can roll a published site back, and
it can publish to Cloudflare. See [the Antfarm](/concepts/platform/antfarm/index.md).

**2026-10-18: databases are separate by construction.** A test database can no
longer reach a real one: rooms belong to databases, not folders, every link
proves its room, a switch ends every link, and a copy is a new database. Not
yet on two real devices. See [a database is its own room](/concepts/platform/database-separation.md).

**2026-10-04: the map is on the phone.** A Map screen with the gestures every
phone map has (Void Maiz's touch gate learned long press, double tap, two-finger
tap, one-handed zoom and a canvas fling), the phone's location through a new
Void Maiz location holiday, notes placed on the map on both front-ends, and pins
redrawn from one outline on the canvas, the PNG export and the website. Run in
the phone harness end to end; not yet on a device. See
[the map on a phone](/concepts/sections/gis/phone.md).

**2026-09-29: 0.1.10 is current, and Antfarm v2 is a prototype.** Five
releases since the phone opened: **0.1.7** (09-24) the first Android build,
**0.1.8** Settings, Preferences and Profile and an Antfarm that syncs,
**0.1.9** photos from the phone and pictures that sync, **0.1.10** (09-27) a tap
that is not a scroll, pinch, and safe database switching. **Antfarm v2** was
designed and prototyped on 09-28 ([v2](/concepts/platform/antfarm/v2/index.md)).
Its migration is not built, and a trial on a copy of a real database found a
privacy-seam gap in the map rendition and the chambers reaching v1 databases
([Q98](/developer_questions.md)). A consistency review on 09-29 found five
stand-ins whose replacement has landed in a sibling ([Q99](/developer_questions.md))
and two messages to Void Core that were drafted and never relayed
([log](/log.md)).

**2026-09-23: the phone exists.** `voidhormiga --phone` is a phone-shaped
Hormiga, scoped by the author: a bottom navigation bar over Data, Calendar,
Together and Me, and no Builder, Map, Antfarm, console or windows. It joined a
shared database and synced an edit back from the phone screen, between two
profiles on one machine. An APK waits on libsodium building for Android
([Q67](/developer_questions.md)). See [mobile](/concepts/sections/mobile.md).

**2026-09-22: the Antfarm, the phone, and Void Maiz's September.** No release.
The Antfarm is a folder of its own, written for the author's redesign, with real
CLI transcripts and a workbook of twelve questions. The phone has a concept:
diminished on purpose, a member doing field work, and a gap list for Void Maiz
(accented keys, a Back button, platform intents) plus our own libsodium
blocker. Void Maiz's September work is mapped piece by piece. Two pieces are
adopted (tag suggestions, and device-scoped names on the canvas, which was a
live bug on the shared Builder), and the update client is proven to read our
feed. See the [log](/log.md).

**As of 2026-09-15.** **Void Hormiga 0.1.2 shipped on 2026-09-15**: the newsletter look of its own, Host it online through the Antfarm, ordering by tags, recurrence and `.ics` import. **0.1.1 shipped on 2026-09-10**, and an
installed 0.1.0 found it and updated itself through the feed, which is the half
of phase G's exit test one computer can prove. Since then the work has followed
the author making real newsletters:
- the calendar became authorable and exchangeable: quick-add, recurrence, and
  iCalendar in and out (see the [calendar roadmap](/concepts/sections/calendar-roadmap.md));
- the newsletter learned rows and card grids (see the
  [builder roadmap](/concepts/sections/builder-roadmap.md));
- colon tags and clearance became visible in the GUI;
- a Niche Tools window now repairs a database copy that landed in the wrong
  folder.

The paragraphs below are the status as each phase opened, kept for the
reasoning; the [log](/log.md) is the running record.

**Phase C — the data spine — in progress (since 2026-07-19); phase F started
early (2026-08-27).** Phase A exited
2026-07-16 (OKF + founding exchange; all eight founding questions answered);
phase B's exit test went green the same week (GUI transcript replays headless)
and the sections shell + widget-protocol UI grew through 2026-07-16/18 with
Void Maiz shipping our asks same-day. Now landed: the vendored-SQLite Data
holiday (state + normalized rows, snapshot fallback), CSV import compiling to
one replayable batch, content-hashed asset ingestion with tag suggestion,
live Antfarm cards.

**Phase F (collaborate) was started out of order on 2026-08-27**, on the author's
direction that working from several devices is the main thing. Void Palabra's
merge is adopted (Q40 answered) and measured: two divergent copies of a database
converge to the same cut, conflicts surface as values, and syncing structurally
cannot move a credential. A LAN transport — discovery, an out-of-band pairing
code, a sealed stream — is built and verified up to the socket. The exit test
(two separate laptops) needs a second machine rather than more code. See
[collaboration](/concepts/platform/collaboration.md).

Remaining for C's exit: the rescue-dump import (deadline
**2026-08-02**, run right rather than rushed — the import infrastructure is
ready for it), Sheets import, temper hygiene, the table view
(see [roadmap](/roadmap.md) and the [log](/log.md)).

**The download page went live 2026-09-08**, on a client's site — the author's
choice, because that site is experimental enough to be safe to break. It was
built by that client's agent from §6 of the concept, which is how three of that
page's numbers got corrected (the installer is 7.0 MB, not 25) and how the OS
detection arrived as a *design* rather than a script: the agent refused to fake
it, proposed platform sets, and platform sets are what shipped. **Void Hormiga 0.1.0 shipped on 2026-09-08** — installer, update feed,
checksums, a live download page, and `update --check` answering *up to date*
from an installed copy instead of 404. The road there:
the forward slash in Void Mago's generated `.nsi` that installed the fonts into
a folder called `vendorfonts` was reported there and **fixed the same day** (mago
0.1.6), at a chokepoint, verified here against this repository's own manifest.
What is left is a second computer, and then a 0.1.1 — because one release
proves the feed parses and nothing more, and the exit test is that it *updates
itself*.

**Linux and macOS are asked for and gated upstream.** The code is more portable
than the platform list suggests — every Windows-touching file carries a `#else`
but one, the HTTP layer shells out to `curl`, and the update client already
knows `XDG_CONFIG_HOME` and `xdg-open` — and two real gaps were closed on
2026-09-08 (`ws2_32` linked unconditionally; `HORMIGA_PLATFORM` answering
`"unknown"`, which is the key the update client looks itself up under in the
feed). But **Void Maiz declares `windows-x64` and `android-arm64`**, and both
our binaries link it, so the question is theirs before it is ours; Void Mago's
`wizard` emits NSIS and nothing else, which is the next gate after that. See
the [log](/log.md).

**Phase G — ship it — opened 2026-09-04**, when Void Mago staged this
repository for the first time and refused to produce a package. Both refusals
were right and both fixes are here; fixing the second found a third blocker
nobody had reported, which would have opened the application on the first test
device with no icons at all. The package now stages clean and the **update
client is built** — the feed reader, the version comparison, the prompt, the
digest check, and `voidhormiga-cli update`. Nothing is signed, `makensis` has
not been run, and no second machine has installed anything: the exit test is a
second computer, like phase F's, and the author's instruction was to have this
ready rather than launched while Allomone and Palabra are still moving. See
[distribution](/concepts/platform/distribution.md).

**Void Core 0.2.14 landed the same week** and answered all five of our asks
(2026-09-03). Glyph descriptors are a documented host contract, so the
hand-maintained `glyph_fields()` duplicate is deleted — it was already wrong —
and glyph **declarations travel in the state document**, which is what makes a
`.miga` self-describing and unblocks [Q59](/developer_questions.md). Runes now
have a `kind` (`entity` / `act` / `measure`); five of ours are `act` and none is
`measure`, because Hormiga's numbers are points and a point has no magnitude.
Q64 and Q65 are answered and cleared.

**Phase E gained its second deploy holiday on 2026-09-02**: `hol_github`
publishes to GitHub Pages natively, alongside the Cloudflare Pages path, which
is what turns *every cloud host is disposable* from an argument into a property
an organization can exercise. The same day brought the first field report from a
client that is **not** an outreach organization, six one-line
render fixes it found — two of them live on a real community website — and the
author's decision that a site may never be published in one language: the answer
to "translating is tedious" is **better translation tooling**, not a switch. See
the [log](/log.md).
