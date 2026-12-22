---
type: Concept
title: Hormiga Pagina — writing with the graph
description: "Opened 2026-12-07. The author's brief for Pagina, an authoring front-end that replaces Hormiga Notes: a normal document editor in which every reference is a live node in the graph and the document is itself a rune. What the code does today, checked claim by claim before any design (eight research items, with the places the brief and the code disagree), and the proposed design: a `pagina` rune with `para` runes in the data mantle, chips as ids with a presentation hint and a `mentions` edge, per-modality presentations in the glyph descriptor, a third kind of giver resolved through edges, a template registry, a conversion seam, and the first honest use of the user graph. Proposed, not built: Q167–Q176 hold the decisions."
tags: [status:proposed, audience:all, confidence:asserted]
timestamp: 2026-12-07T00:00:00Z
---

# The brief

The author, 2026-12-07: Hormiga Pagina is *"the focused surface where a person
writes with the graph — prose, references, meeting notes, websites,
research"*, as Calendar is the time surface and Maps the space surface. It
replaces [Hormiga Notes](/concepts/sections/notes.md), and is not a tab of the
desktop Hormiga, which stays the administration and overview surface. In one
line: *"it should feel like a normal Google Docs-style editor, except every
reference is a live node in the graph, and the document itself is a rune."*
And the sentence to keep: **Pagina is where the graph becomes readable.**

Desktop first: the desktop gets the full editor; the phone reads, edits
lightly and taps chips. The meeting-notes template is the flagship: an event,
a chair, attendees and a note-taker as explicit fields, tasks assigned in the
meeting made as real tasks in the same batch, several people writing at once,
and the document bestowing context onto what it references.

The brief asked for a research pass before any design, with every "the model
already does X" checked against the code. That pass is below; where the brief
and the code disagree, the code is stated and the disagreement named. **The
pass was then audited by a Void Fruta swarm** (seven fruits, one per area, each
answer admitted only if every quote it cited stood at its line in the committed
file): of 42 claims, 27 confirmed, 15 true with a qualification, none
contradicted. The qualifications are folded in below; how it ran is in
`plans/pagina-research-swarm-2026-12-07.md`.

# What the code does today

## 1. A front-end is a flavour, and every flavour but Full is a phone

There is no `--pagina`-style mode to copy. The sibling apps are **flavours**
(`src/phone/flavor.hpp`): `Full | Calendar | Maps | Notes`, chosen from the
compile-time default (`HORMIGA_APP_FLAVOR`, the Android builds), then from the
name the binary was started as (`voidhormiga-notes` is the full binary copied
by the `hormiga_sibling_apps` target), and `--app` overrides both. **Any
flavour other than Full starts in phone mode, on the desktop too**
(`src/main/desktop.cpp`, `phone_mode = flavor != Full`), and `--app` sets phone
mode whatever it names, `--app full` included, so no flag today picks a
flavour and keeps a desktop frame. Pagina's has to be the exception. A front-end is a nested type of `HormigaApp`
held by pointer (`struct PhoneUi; std::shared_ptr<PhoneUi> phone`, enabled by
`enable_phone`), and `HormigaApp::frame()` hands it the whole frame. Screens
are static members of the nested type in their own files because `app.hpp` is
at its size budget (`phone/phone_ui.hpp`). Calendar went one step further and
hands the frame to its own shell (`PhoneUi::cal_app`).

**So no flavour has a desktop layout yet.** Pagina's desktop editor is the
first. The smallest clean shape is the same pattern a second time: a
`Flavor::Pagina`, a nested `PaginaUi` held by pointer and enabled like the
phone, and `frame()` handing it the frame when the flavour is Pagina and the
mode is not phone. On a phone (or `--phone`) the flavour's phone screens draw
as today. It shares everything else: core, dispatcher, sync, `.miga`, Antfarm.

## 2. Presentations exist in Void Core, are read only by Void Maiz, and fit

Void Core 0.2.14 split a glyph descriptor into the schema (`fields`, `kind`,
`kinds`) and **`presentations`, an object keyed by modality whose values are
objects** (`VoidCore/core/src/glyph/glyph.c`). Core validates that shape and
interprets nothing; the `glyphs` verb returns it as part of the host contract.
Void Maiz reads one modality, `presentations.canvas`, layered over `hints` per
key (`VoidMaiz/src/project/project.cpp`). **Hormiga declares and reads no
presentation at all.** It fits chip rendering without an extension: a
modality is a key, a chip's look in that modality is a sub-object, and a
database's own kinds carry theirs in the state document like the rest of the
descriptor. What Core leaves to the host is the vocabulary of the values,
which is ours to define.

## 3. A block is a rune in a document mantle

Every block glyph is declared by one `block()` helper in
`src/domain/glyphs_blocks.hpp`, which records it in the Builder's palette and
appends the grid, band, motion and layer fields to every block; blocks chain
through `prev`/`next` flow ports. **A document is a mantle** (everything but
the data, Antfarm, Allomone and civic mantles; `src/ui/documents.cpp`) holding
one `document` rune whose `kind` is `newsletter | website | screen`. A template
is a list of build commands plus theme values (`DocTemplate`,
`src/domain/templates.hpp`). The web pack writes each block from a context
that carries only the granted data mantle (`render/web_blocks.hpp`), which is
the privacy seam. Text inside a block is a plain field per language
(`text_en`, `text_es`): `narrative` is one paragraph with `-`/`1.` lines read
as a list, and there is **no inline markup vocabulary**; the code says so on
purpose (a light markup "is a real design conversation", 2026-09-03).

**The disagreement with the brief:** the brief has a Pagina document be *a rune
that appears in the mantle like anything else*, with block content and live
chips. A Builder document is a mantle of its own, and **a link lives in one
mantle's `layout.edges`**, so an edge from a website's paragraph to a contact
in the data mantle cannot be the ordinary `link` the brief wants. That is why
[canvases](/concepts/sections/gis/canvases.md) and notes live in the data
mantle today (Q106). See Q167.

## 4. Bestowing has two givers, and the calendar layer's path is uneven

`givers()` gives only for `mapshape` and `calview` (`src/domain/bestow.hpp`).
`covers()` decides who is covered; `receivers()` and `covering()` scan every
node of the scene on each call, and `receivers_memo` / `covering_memo` keep
the answers until the model changes. A tag is written by applying; who gave it
is recomputed, never stored. `given_values()` makes a `color:` a shape gives
live and unwritten, and reads **map shapes only**.

The brief listed five inconsistencies in the calendar layer's path. All five
are real:

| # | what | where |
|---|---|---|
| a | the layer page finds what lacks its tags by scanning `app.scene.nodes` with `on_layer`, with its own static cache, not `receivers_memo` | `phone/calapp_layers.cpp` |
| b | putting a thing on a layer, and *Give them to the N*, write every bestowed tag, `color:` included, as a real tag; `given_values` ignores layers, so a layer's colour is never live | `calapp_layers.cpp` `tags_of_layer`; `bestow.hpp` |
| c | the desktop tag editor never offers a giver's `color:` (*"given live, never written"*); the phone calendar's tag field offers every tag a giver gives | `ui/tags.cpp`; `phone/calapp_tags.cpp` |
| d | `calview` declares `bestows` with no `bestow` editor; `mapshape` declares it | `domain/seed.hpp` |
| e | the desktop wording names only map shapes (*"could be given - this is inside (or overlaps) a map shape"*, *"Gives these tags to everything inside it"*) | `ui/tags.cpp`; `seed.hpp` |

And one the brief did not list: `calapp.cpp` keeps its own `layer_has`, a copy
of `on_layer`'s kind and filter test without its restriction to events, tasks
and incidents, so the drawer and the giver can disagree about what is on a
layer.

**For Pagina, one more thing matters:** every giver today is found by scanning
the scene (`covering()` asks every node whether it covers this rune). A document
giver reaches its receivers through its own edges, so it can be found from the
receiver through `wires_at`, O(degree), which the
[infinite-dataset premise](/concepts/foundation/index.md) wants.

## 5. There is no hidden tag, and the precedent is against one

The tag kinds are plain, namespaced, clearance and housekeeping
(`src/domain/tag_kinds.hpp`). **On 2026-09-13 the author ruled the other way
from "hidden"**: the tag editor had skipped every colon tag, which hid
`clearance:public` from the screen where it is decided, and the fix was to show
every tag and give each kind its own colour
([data model](/concepts/foundation/data-model.md)). The nearest things to
"hidden" today are three local filters: the housekeeping kind (`type:`) is shown
dimmed and cannot be removed; the type-ahead picker leaves out the namespaced
tags that have their own UI (`icon:`, `color:`, `month:`), which is the
closest precedent: shown on what carries them, set elsewhere, not typed; and the calendar's tag field leaves out `type:`,
`status:`, `clearance:`, the task tag and a layer's own tag
(`CalUi::shown_tag`). `kinds::withheld` is a different axis: it keeps notes,
tasks and trash receipts out of every public output always, and a database's
own kinds until they carry `clearance:public`; `kinds::on_public_map` is a
second gate of the same kind for the map. See Q170.

## 6. The user graph is absent from Hormiga

`maiz::UserGraph` (`VoidMaiz/include/voidmaiz/usergraph.hpp`) is a symmetric,
timeless graph of affordances touched inside one working frame, kept in memory
for a session; compiling it into a mantle is opt-in and the host's choice.
Hormiga's domain predicates take a `const maiz::UserGraph*` and none uses it;
`with` and `device` are never registered; nothing calls `open_frame`, `touch`
or `compile`. **Nothing in Hormiga does co-touch work that should have been the
user graph.** Tag suggestions (`maiz::suggest_tags`) are co-occurrence over the
*data*, Jaccard similarity of same-glyph peers' tags, which is the right home
for them: they describe the data, not the person. The only "recent" list is
recent databases. The privacy rule upstream is that a user graph must not be
materialized into a synced mantle before Q20 is decided
(`VoidAllomone/okf/concepts/multi-user.md`).

**The first honest adoption point is Pagina's reference picker**: rank `[[`
candidates by coherence with what this person has touched while writing this
document, in memory, on this device, never compiled. See Q174.

## 7. Tasks are switches on ordinary runes; a task has no owner

As described (`src/domain/tasks.hpp`, [tasks](/concepts/sections/tasks.md)):
on the calendar is a `date`, a task is the tag `task`, done is `status:done`
plus `done_at`; the kind (`event` or `task`) decides who may see it, `task`
being withheld from every public output. Phases are `status:started` /
`status:rethinking`; splitting links the parts to the task by the `part_of`
**relation**. **There is no assignee**: no field or relation names who is to do
a task. Meeting notes need one; see the design below.

**A note's to-do is not a task**: `- [ ]` is a line in its text, ticked by
rewriting the line, with no task rune behind it. Meeting notes must keep both
and say which is which (below).

Notes (`src/domain/notes.hpp`) already have most of what a chip needs: `[[`
completion, resolution by name, slug or, given a title index, title (the first of two
equal titles wins, so a link is written `[[name|Title]]` when the title is
ambiguous), `mentions` edges kept **by
difference** with the text (never by sweep), and backlinks O(degree). Pagina
reuses that machinery; it does not keep a second copy.

## 8. Concurrent edits merge per field

Void Palabra joins per field: two concurrent writes to one field both survive
as a conflict a person settles. A declared `FieldJoin` (`Latest`, `Pick`) is a
**read-time projection**, applied by `flatten` and `conflicts`, never by `join`;
and `flatten` by default keeps the lowest-ordered value silently, so **an editor
that shows a paragraph must ask `conflicts()` first** or it hides a colleague's
words. Hormiga's replica observes whole states (`sync/replica.hpp`), so an
edit to a text field arrives as a new value for the whole field. **Two people
typing in one note's `text` at once is a conflict today.** Palabra also has a
**sequence CRDT (Fugue)** for an ordered content field, built for our
newsletter's block order, which does not interleave two concurrent runs of
typing (`voidpalabra/crdt/sequence.hpp`); nothing in Hormiga uses it, and the
dispatcher has no verb that writes "insert at index" into a field. LAN sync
observes and publishes every few seconds when the document changed, and two
members exchange when their presence shows different versions.

So: **one rune per paragraph turns most concurrent writing into disjoint
footprints** (two people writing two paragraphs never conflict), and a
same-paragraph collision surfaces as a conflict. Character-level merging
inside a paragraph needs a sequence field reachable through the dispatcher,
which is an upstream ask. See Q171.

## What the brief and the code disagree on

1. **The launch mode** is a flavour, and today a flavour is a phone; the desktop
   Pagina is the first desktop flavour (§1).
2. **The document** cannot be both a Builder-style mantle and a rune whose chips
   are ordinary edges (§3, Q167).
3. **Notes' prose is markdown in one `text` field**, a decision of 2026-11-24
   that the brief now reverses (Q169).
4. **"Hidden tags"** do not exist and were ruled against once (§5, Q170).
5. **Roles as bestowed tags** (`role:chair`) would make a contact a chair of
   everything forever; the role belongs to the meeting (Q172).
6. **PDF export** has no code under it: no PDF writer and no print stylesheet
   (Q175).
7. **The editing surface** is unaddressed by the brief and is the largest
   piece: Dear ImGui has no rich-text editor; `maiz::CodeEditor`
   (`voidmaiz/code.hpp`) owns its layout so widgets can sit inside text, but it
   is a code editor, and only regular font faces are vendored (Q173).

# The proposed design

**Proposed 2026-12-07, not built.** Each choice below is a lean in
[developer questions](/developer_questions.md) (Q167–Q176).

## The document and its paragraphs

- **A document is a `pagina` rune in the data mantle** (Q167): `title`,
  `template`, `theme` and the template's own scalar fields. Being in the data
  mantle is what lets a chip be an ordinary edge, a giver read one scene, and
  "what references this rune" be one `wires_at`, as notes and canvases already
  do.
- **Its content is paragraph runes** of one glyph, `para`: `doc` (the document
  it belongs to), `style` (`p`, `h1`–`h3`, `li`, `ol`, `todo`, `quote`, `code`,
  `image`, `table`), `order` (a fractional index, so two people inserting at
  one place both get a place and neither conflicts), `indent`, `tab` (which tab
  of the document), and `runs`. A `para` is withheld from every public output
  like a note, listed under its document and never on its own in the Data tab,
  and sent wherever its document is sent.
- **`runs` is the paragraph's inline content**: a JSON array of spans, each
  either text with marks (`b`, `i`, `u`, `s`, `code`, `color`, `hl`, `link`) or
  a chip. It is a field of the record, never HTML or Markdown, and every
  renderer reads the same array. It is shaped so it converts losslessly into
  the v2 form (Q171): one character sequence with marks and chips as range
  annotations over stable positions, as Peritext does.
- **The `order` key, not prev/next ports**, because Void Core rune order is not
  meaningful and a chain of ports rewritten by two people breaks.
  The Builder's blocks keep their ports. (`page` is taken: it is the website's
  page glyph, title, slug and order, since 2026-07-23.)

## Chips

- **A chip is `{"ref": "<rune>", "as": "<hint>"}`**: a pointer and a
  presentation hint (`name`, `full`, `card`, `date`), never a resolved name,
  photo or value. **An external reference** is the second variant:
  `{"url", "title", "seen"}`, a URL with the title cached when it was inserted,
  never a rune.
- **Every chip is a `mentions` edge from the `pagina` rune**, kept by difference
  across all its paragraphs in the same batch as the text, with the notes
  machinery (`notes::link_commands`, generalized to a set of targets). The edge
  is from the document so that "what does this document reference" is one
  `wires_at`.
- **Renaming** a rune rewrites the chips that name it in the same batch,
  found through its backlinks (O(degree)). Notes' `[[old]]` has the same gap
  and is fixed by the same pass. Converting a rune's kind keeps its name
  (`tasks::convert`), so chips survive it.
- **A chip whose target was trashed resolves to the trash's receipt**, which
  keeps the title, the kind and the name and rebuilds the rune with its links:
  the chip reads *"Maria López, in the trash"* with **Restore**, and restoring
  brings the edge back. No text is copied into the document. A target deleted
  for good reads *a reference to something removed* and offers to relink.

## Presentations, per modality

- **A chip's look is the target glyph's `presentations.<modality>.chip`**
  (§2 says this fits without a parallel mechanism): `interactive` (Pagina,
  the phone), `web` (a published page, resolved at each render), `print`,
  `email` and `plain`. A glyph without one falls back to its title.
- **Interactive resolves live against the mantle. Static modalities resolve
  once into the artifact**, which is a snapshot; the document is not.
- **The privacy seam holds at the chip.** In every modality but `interactive`,
  a chip whose target is withheld (`kinds::withheld`, or a contact without
  `clearance:public`) renders as plain words or nothing, checked where the
  chip is rendered, the same seam the web pack's blocks pass through. A chip
  never lets a task, a note or a private person into a public output.
- **Built 2026-12-08: `src/render/chips.hpp`**, one header, with `resolve` the
  only place a chip's target is read. `plain` counts as leaving the device (a
  copy, a `.txt`); search and previews use `pagina::plain`, which is local. A
  target is named outside only if it is not `kinds::withheld`, not a `pagina`
  or `para` (private writing until published), not hidden by `web-hide`, and
  is either an event (published by default, as every public output treats
  one) or carries `clearance:public`: the directory's rule, whose default is
  that nothing leaves. **Consent on an always-withheld kind changes nothing**
  (a task tagged `clearance:public` is still *a task*). What the gate holds back
  reads as a neutral word for its kind, in the page's language (*someone*,
  *a task*; *alguien*, *una tarea*), or as nothing; it carries no title, no
  rune name and no class that spells either (a database's own kind's class is
  `own`). A trashed target outside is the same word; inside, it resolves to
  its receipt (an index built once per render, never a scan per chip). Hints:
  `full` adds `kinds::directory_line` (never notes, email or phone), `date` the
  stored date, `card` both. Links only in `web` and `email`, and only to
  `http(s)`. Presentations will be read in `resolve` when a kind declares
  `presentations.<modality>.chip`.
- **Who reads it is its own axis, the audience** (the author, 2026-12-08,
  answering Q179: *"prints aren't necessarily public, they could be private as
  well, like on a personal printer"*). `public` or `private`, chosen at export
  and never inferred; `web` and `email` are always public, `interactive` always
  private, and `print` and `plain` are what the person chose, public when
  nothing was chosen. A private export names everything, tasks and notes
  included, and links nothing; only the editor can open or restore.
- **And what it names is a tag filter** (the author: *"maybe chips themselves
  can have tag filters so we only select what we want"*): a tag expression over
  chip targets, in the block grammar, `date:` included. For a private audience
  it alone decides; for a public one it can only narrow the gate, never widen
  it, as a directory's query cannot. What it leaves out reads as the neutral
  word, like anything withheld. **Void Core reads every expression leniently
  and rejects none** (`(board` is `board`, a lone `!` matches everything), so a
  half-typed filter can name more than meant; narrowing-only is what keeps that
  inside a private export the person already chose. The filter is per export
  for now; a document's own default (a field on its `pagina` rune) comes with
  the export screen.

## Templates

A **template registry** in `src/domain/page_templates.hpp`: a template is a
name, the paragraph styles and blocks it offers, its own fields and roles, its
defaults (the paragraphs a new one starts with), and the givers it declares.
Adding one is one entry. The first are `prose`, `meeting-notes`, `research`
(prose with source chips), `website` and `newsletter`. The last two open the
existing Builder documents (§3) and convert to and from them; they are not a
second block system.

## Meeting notes

- **The event** is an edge `documents` from the document to the event rune (from
  Calendar). **The chair, attendees and note-taker are edges** `chair`,
  `attendee`, `note_taker` from the document to contact runes. They are explicit:
  nothing infers them, and the user graph never touches them. Being edges, they
  are queryable both ways ("which meetings did this person attend?") and
  Allomone's `linked` reads them.
- **A plain to-do and a task are two things**, as in notes: a `todo` paragraph
  is a checkbox in the document; **Assign** turns it into a task. A task
  assigned in the meeting is an ordinary `task` rune, made in the
  same batch as the paragraph that names it, linked from the document (relation
  `assigned_in`) and to its contact (relation `assignee`, the field tasks lack
  today, Q172). It is a `todo` paragraph whose run holds a chip to the task:
  ticking it in the document is the task's `status:done`. Tasks made in one
  meeting may be linked to each other with `part_of`, as tasks already are.
- **They inherit context through the document giver**, not by copying tags.

## Documents as givers

- A third kind of giver in `bestow.hpp`: a **`pagina` with `bestows`** gives its
  tags to the runes it reaches through its own edges, by **role**: to its
  attendees, to the tasks assigned in it, to everything it mentions, each
  role its own list (`bestows`, `bestows_attendee`, `bestows_task`). Its rule
  in `covers()` is an edge test, so `covering()` finds document givers from
  the receiver's incoming edges in O(degree) instead of scanning.
- **The rule stays:** a given tag is never stored on the giver and never
  assumed on the receiver until applied; who gave what is recomputed; a
  `color:` is live-only and never written. That means `given_values()` reads
  every giver, layers and documents included, which is fix (b).
- **What a document gives is context, and roles are not tags** (Q172): a meeting
  about the garden gives `project:garden` to the tasks assigned in it; the
  chair is a `chair` edge, not a `role:chair` tag that would outlive the meeting.
- **Context tags are a declared kind, not hidden ones** (Q170): a namespace
  `ctx:` that tag editors show folded and dimmed (*"3 context tags"*), that the
  recommender does not count as meaningful, that a phone's pills leave out,
  and that is never applied to `clearance:` or any other namespace.
- **Built 2026-12-08** (`domain/bestow.hpp`, "A DOCUMENT GIVES THROUGH ITS
  EDGES"; `tests/doc_giver_smoke.cpp`). The three lists and the edges they reach
  along: `bestows` to what the document references (`mentions`, and the event it
  `documents`), `bestows_attendee` to everyone at the meeting (`chair`,
  `note_taker`, `attendee`: a chair and a note-taker were there too), and
  `bestows_task` to the tasks `assigned_in` it. `covering` finds a document from
  the receiver's own edges and `receivers` from the document's, each O(degree);
  `covers(data, giver, rune)` is the form that can answer for a document (the
  old `covers(giver, rune)` has no edges to read and says no). A rune reached
  two ways gets both lists, each tag once. **What is written is per receiver**
  (`written_tags_for`), so tags meant for the people never land on the tasks;
  every "give them" path must write from it, not from `written_tags`. A colour
  is live by role, after a shape's and a layer's. **Not yet:** a `pagina` entry
  in the registry with the `bestow` editors (which waits for the glyph's
  registration), and `ctx:` (Q170, open).

## The bestow fixes: built 2026-12-07, before the document giver

The brief asked for them first, so the document giver is built on level
ground, and none of them waits on a Pagina decision:

- **a `color:` is given live by every giver.** `bestow::live_only` names it,
  `written_tags` is a giver's list without it, and every path that writes
  given tags uses that list: a shape's *Give them now*, putting a thing on a
  layer, a layer's *Give them*. `given_values` reads layers as well as shapes; a
  shape's colour wins over a layer's (a place is more particular than a
  layer), and between layers the first in the data gives it (fix b).
- **the layer page reads `receivers_memo`**, the one list of what a giver
  covers (fix a).
- **no tag editor offers a `color:`** a giver gives; the phone calendar's tag
  field now agrees with the desktop (fix c).
- **`calview` declares the `bestow` editor** in its registry entry (fix d).
- **the words name the giver**: `bestow::giver_noun` and `receivers_phrase`
  (*shape / inside it*, *layer / on it*), read by the tag editor, its tooltips
  and the registry's `bestow` editor (fix e).
- **one answer to "is this on a layer?"**: `bestow::on_calendar` is what a
  calendar shows (an event, a task, an incident, or a database's own `dated`
  kind), `on_layer` asks it, and the drawer's `layer_has` asks `on_layer`. A
  layer of everything now gives to a database's own dated kinds, which the
  drawer already showed on it.

Tested in `trash_smoke` (a layer's colour reaches what is on it, and nothing is
written) and `spine_smoke` (a database's own dated kind is on a layer of
everything; a product is not).

## Conversion

Every template can be converted to every other; nothing in the model forbids
one. **Upward** first: prose to website (headings become `section_header`,
paragraphs `narrative`, images `picture`, each chip rendered in the `web`
modality), prose to meeting notes (the fields added, empty). **Downward** is
honest: a result is marked `converted_from` and given a list of what was lost
(*"3 motion settings dropped; the calendar block became a list of 12 dates"*),
shown before it is accepted. **The seam for a future conversion holiday** is
one function, `pagina::demote(from, to, block) -> Demotion`, which every downward
conversion calls for each block and chip; the holiday attaches there and
nowhere else.

## The user graph, first use

One adoption, the smallest honest one (Q174): while a document is open, its
editor is one **frame**; each rune a person opens, inserts or taps there is a
**touch**. The `[[` picker ranks candidates that match what was typed by
`coherent_with` the runes this document already references. In memory, on this
device, never compiled, never synced, never used to decide who attended
anything. *Who works with whom* compiled from meetings is a v2 question, after
Q20.

## The surfaces

- **Desktop** (`ui/pagina_tab.cpp`, its state `hormiga::PaginaUi` in
  `app/pagina_ui.hpp`; **built
  2026-12-18** as a window of the full application, closed until opened from
  Windows, while Q168 is open): a quiet left rail of documents with a search
  and *New document* (a title and a template); the page, with its title, the
  template's roles as the document's own header lines (*"Chair: Ana Ruiz ×  +"*,
  each an edge, with a picker that searches by any word of a title), never a
  form above it; then the paragraphs in the prose editor. A chip is drawn from
  its rune every frame (its title, its kind's colour, *"(gone)"* when nothing
  has that name), and clicking it selects the rune for the inspector. The page
  is written when you click away, press Ctrl+Enter, open another document or
  close the window, as **one batch** (`domain/pagina_prose.hpp`). A page with
  nothing unwritten follows the store when someone else changes it. *Copy as
  text* is the export for this person (private, plain). A toolbar shows the
  caret's style and marks and changes them (the keys do the same: Ctrl+B,
  Ctrl+I, Ctrl+Shift+X, Ctrl+E, Tab); a button's change is written as its own
  step and the caret goes back to the page. Leaving a page (another document,
  a new one) writes it first, and a page the core refused stays open with its
  error. It is not the Builder: no canvas, no grid, no palette. **Not yet:**
  tabs, the export screen, and trashing a document.
- **The bridge** (`domain/pagina_prose.hpp`, `tests/pagina_prose_smoke.cpp`):
  - A paragraph is a block whose id is the `para` rune's name. A chip is an
    atom `chip` whose value is the rune, or `rune|hint`, and a URL is an atom
    `url`.
  - A commit maps onto commands one for one. Set writes only the fields that
    changed. A to-do that is a task's chip shows the task's status, and its
    box acts only when it differs from that status (a chip to a task already
    done never reopens it); after a commit the page follows the store. New
    makes the `para` rune, with order keys given top to bottom between the
    paragraph before it and the next one the scene holds. A removed paragraph
    is `rm`: deleting while you write is an edit, not something to put in the
    trash. A paragraph an undo brings back is made again under its own name,
    or under a fresh one when that name was taken meanwhile; the editor's
    block, and its undo history, take the name it was written under.
  - The `mentions` edges follow, by difference over the whole document.
  - `[[` offers every rune by any word of its title, through an index built
    once per model change, never a pass per keystroke. Paragraphs and the
    trash are not offered; the open document is never offered to itself.
  - The test runs the app's loop against a real Void Core (load, edit in the
    editor's model, commit, apply, project, compare), with a 600-step random
    walk of edits and commits. It is mutation-checked ten ways: keys between
    neighbours, the edges, returning paragraphs, ticking a task, removing,
    indenting, and the four fixes a Fruta review found on 2026-12-18 (the
    box against the task's status, a refused paragraph making no edges,
    titles before words in a pick, the pick limit).
- **Both kinds are withheld by kind** (`kinds::withheld`, 2026-12-18): a
  document is the internal-notes class, and a paragraph carries `type:para`,
  which a website block's tag query could otherwise match. `clearance:public`
  does not release either. Out of the application, a document goes only
  through `render/pagina_html.hpp` and the chip gate. Registering the glyphs
  (`seed.hpp`) and withholding them landed in the same change. Paragraphs are
  listed in the Data tab as runes, as trash receipts are; grouping them by
  document is Q167's stated cost, still to pay.
- **The editor** (Q173) is a component that owns its layout, as
  `maiz::CodeEditor` does: proportional text, wrapping, mixed sizes and marks,
  and inline chips drawn by the same `kind -> renderer` binding. It belongs in
  Void Maiz, beside `code.hpp`, so the next host gets it.
- **Its own app** (Q168, 2026-12-18): **Hormiga Pagina**, the flavour key
  `pagina`. On the desktop `voidhormiga-pagina` (or `--app pagina`) opens
  `desk/deskpagina.cpp`: the rail and the page filling the window under a menu
  that holds the database (new, open, recent, save, save to folder, a copy,
  sharing), its own cache and window layout, taking turns with the other apps
  through the `.miga` as Hormiga Calendar does. Nothing replaces or closes the
  database before the page is written; a page the core refuses keeps it open.
  On Android it is `org.voidhormiga.pagina` (`build_apk.ps1 -Flavor pagina`),
  and on Linux an AppImage (`tools/make_appimage.sh`). Its colour is teal and
  its icon a page with three lines. Notes stays its own app until Pagina reads
  notes (Q169); the `notes` alias of Q168's lean waits for that.
- **Phone** (`phone/phone_pagina.cpp`, built 2026-12-18; the full app's phone
  gallery has it too): the documents, searched by title, and a + that makes one
  from a template; a document is the SAME page the desktop draws
  (`draw_pagina_page(true)`), in the same prose editor, typed into with the
  phone's own keyboard (Void Maiz's `text_input_custom`). A tap on a chip or
  a role opens its card; a shorter toolbar (text, heading, list, to-do, bold,
  italic); the title and roles fold away while the keyboard is up. Leaving the
  page (Back, a card, another screen, the app going to the background) writes
  it. No tables.

## Websites (built 2026-12-22)

The author, 2026-12-22: Pagina *"should be able to act as a true website
builder now, with all the features of a website builder (plus the things for
hormiga). both for a user and an agent"*. The `website` template had said
*"Opens the Builder"* and was hidden from New document. Now the rail has **New
website** and lists the database's websites above its documents; an open
website is **the Builder's own four windows** under a strip with Check,
Templates, Style, Preview, Publish and where the site goes in the Antfarm
(`ui/pagina_site.cpp`). Pagina inside the full Hormiga opens a website in the
Builder tab. An agent does the same with `site` (`main/site_cli.cpp`). Both
build through `domain/site_build.hpp`. The design, the feature list and what is
missing are in [the builder](/concepts/website/builder-for-everyone.md).

## The first milestone, revised

1. The model behind tests, no UI: `pagina` and `para` glyphs, `runs`, the order
   key, chip edges by difference, the template registry
   (`tests/pagina_smoke.cpp`). **Built 2026-12-08, shipped in 0.6.0, and its
   test first run on 2026-12-18**: it had never been registered and did not
   compile ([the discussion](/discussion/2026-12-18-the-test-nothing-ran.md)).
   It passes now, and the glyphs are registered (`seed.hpp`).
2. The document giver behind tests (the five bestow fixes are in; `spine_smoke`,
   the calendar's and a new giver test). **Built 2026-12-08** (`tests/doc_giver_smoke.cpp`;
   `spine_smoke` and `trash_smoke` still pass over the changed `bestow.hpp`).
3. The chip renderer per modality with the privacy seam, behind
   `web_smoke`-style tests that prove a withheld target never reaches `web`,
   `email` or `print`. **Built 2026-12-08** (`render/chips.hpp`,
   `tests/chips_smoke.cpp`, which renders every withheld kind in every
   outgoing modality under every hint and finds none of their titles or names).
4. The editor component, then the desktop Pagina: `prose` and
   `meeting-notes`, `[[` chips, tabs. **The component is built 2026-12-08** in
   Void Maiz (`voidmaiz/prose.hpp`; its concept is Void Maiz's
   `prose-editor.md`): paragraphs with marks and styles, chips as atoms drawn
   live by a `kind -> look` registry, `[[` completion, a pure model under a
   fuzzed test. A commit is a list of changes (set a paragraph, make one
   between two kept ones, remove one), and that list maps onto this page's
   commands: set the `para` rune's `runs`, make a `para` with an order key
   between its neighbours, remove one (`rm`; see the bridge above). The
   handshake that names the paragraphs Hormiga made keeps undo across a
   commit from making one twice. **The desktop Pagina is built 2026-12-18**
   (see the surfaces), with `prose` and `meeting-notes` and the rest of the
   templates, and `[[` chips. It depends on the prose editor, so a Hormiga
   that includes it needs a Void Maiz that has published `prose.hpp`.
   **Not yet:** tabs, and the phone's keyboard for a whole document.
5. Export to HTML (and print, per Q175) with chips as snapshots. **The
   renderer is built 2026-12-08** (`render/pagina_html.hpp`,
   `tests/pagina_html_smoke.cpp`): one HTML file with a print stylesheet (the
   browser prints it or saves a PDF), or plain text; the title, the
   template's roles as header lines (*Chair: …*, each an edge passed through
   the chip gate), paragraphs in key order with lists grouped and empty ones
   left out, and how many chips were held back. **Not yet:** the export screen
   that chooses the audience and the filter, shows that count and writes the
   file, and a document's saved default filter.
6. The phone reads documents and ticks todos.

# Where this sits

[Sibling apps](/concepts/sections/sibling-apps.md) is the flavour mechanism
Pagina joins; [notes](/concepts/sections/notes.md) is what it replaces
(Q169); [tasks](/concepts/sections/tasks.md) and
[calendar-app](/concepts/sections/calendar-app.md) are what meeting notes lean
on; [blocks and domains](/concepts/sections/blocks-and-domains.md) and the
[website](/concepts/website/index.md) are the render packs it shares.
