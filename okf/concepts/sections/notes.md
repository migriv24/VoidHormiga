---
type: Concept
title: Notes as a workspace — links, days, templates, to-dos
description: "Built 2026-11-30 for Hormiga Notes. A note is still one rune with one `text` field; richness is markdown inside it, read, never stored twice. [[links]] resolve to any rune by name, slug or title and are kept as real `mentions` edges by difference with the text; a daily note is a note tagged `daily` with its `date`; a template is a note tagged `template`; a to-do is a `- [ ]` line. Notes stay the internal-notes class: a dated note sits beside its day, never among the calendar's entries, and every public output withholds it."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-11-30T00:00:00Z
---

> **To be replaced by [Hormiga Pagina](/concepts/sections/pagina.md)** (the
> author, 2026-12-07). Proposed, not built: until it is, this page is what
> Notes does. Q169 is whether a note's markdown `text` gives way to paragraph
> runes.

# The brief

The author, 2026-11-30: Notes should be "similar to Obsidian", and "the main
use case is not necessarily creating new data ... but gradually linking existing
data together"; "a daily note links to its corresponding day, and the Calendar
app might preview that day's notes."

The model was settled in the notes brainstorm (2026-11-24) and is kept: **a
note is one rune with one `text` field, and richness is markdown inside that
field** — a projection, never a second stored copy. What a note's text means
is `src/domain/notes.hpp` (pure, tested by `hormiga_notes_smoke`); the batches
that write it are `src/app/notes_app.cpp`; the desktop's Notes tab is
`src/ui/notes_tab.cpp` and the phone's Notes screen `src/phone/phone_notes.cpp`.

# Links are edges, and the text owns them

`[[target]]` and `[[target|shown as]]`, as Obsidian writes them. A target
resolves by the rune's **name**, by the **slug** of what was typed, or by its
**title** — the third is needed because in a shared database every name carries
its device's tag (`venue-walk-3fa9`), so a title's slug is not the name. Each
lookup is O(1); the title index is rebuilt once per model change.

A resolved link is also a real edge, `link <note> <target> --relation
mentions`, written in the **same batch** as the text, so the Connections canvas,
Allomone's `linked` and every "what links here" see it, and a backlink is the
edge read from the other end (O(degree)). The edges follow the text **by
difference**: what the old text linked and the new one does not is unlinked;
what the new one links and no edge says yet is linked. Never "every `mentions`
edge the text does not resolve": a target renamed since the text was written no
longer resolves, and a sweep would drop a link nobody removed. An edge of any
other relation is never the text's to remove.

Writing a link puts `[[Title]]` when the title finds the rune, and
`[[name|Title]]` when it does not (two events called "Birthday"). A link to
nothing offers **Create note**, named so the link then finds it.

**Not yet:** rewriting `[[old]]` in the notes that link to a rune when it is
renamed (Obsidian does; the backlinks make it O(degree)); a graph view.

# Days

A **daily note** is a note tagged `daily` whose `date` is its day (the `note`
glyph gained `date` on 2026-11-30; any note may name the day it is about). It
is titled `Daily 2026-11-30` and named from that title, with the device's tag in
a shared database, so two phones that start the day's note offline mint two
names, never one. The day **finds its note by its date** (indexed per change),
the first by name winning, so every device opens the same one.

**The daily note is on the day rune** (2026-12-18): `note daily` makes the
day's `day-YYYY-MM-DD` rune if the Calendar has not (the same commands
`ui/calendar.cpp` uses) and links the note to it with relation `on_day`. So a
day's note, its events and its tasks are one place in the graph, whichever
app made the day first.

A dated note shows **beside its day and never among the calendar's entries**,
because the entries are what the calendar exports (`.ics`) and publishes.

# Templates and to-dos

A **template** is a note tagged `template`; one also tagged `daily` is the one
each day's note starts from (a built-in one otherwise). `{{date}}`,
`{{weekday}}`, `{{title}}` and `{{time}}` are filled in when a note is made
from it; any other `{{…}}` is kept.

A **to-do** is a line `- [ ] …` (or `- [x]`, `*`, `+`, indented for a sub-task).
It is ticked by rewriting that one line — there is no task rune to keep in step.
The phone's formatted view ticks them; its **Tasks** list gathers every open,
non-blank to-do in the database.

# The privacy seam

A note is the internal-notes class (Q101: never public). Giving notes a `date`
opened one hole that was closed in the same change: the website's calendar
block places *any* dated rune its query matches, so `kinds::withheld()` — the
one public-output check — now withholds every note. A private note's edges stay
on the device with it (sharing removes the rune, and its edges go with it).

# The verb

`note daily [YYYY-MM-DD]`, `note new <title> [--from <template>] [--date
YYYY-MM-DD]`, `note text <note>|<YYYY-MM-DD> <text>`, `note links <note>` —
the command bar's and `HORMIGA_BOOT_CMD`'s, each one batch.
