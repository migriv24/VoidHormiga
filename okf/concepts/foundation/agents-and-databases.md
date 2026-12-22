---
type: Concept
title: Agents and a person's databases — reading in pieces, and what not to spread
description: "Since 2026-12-22. What a .miga holds and why an agent must not read one whole; the tools that read it a piece at a time (miga info, list, show, forget; plaza search; guide) and the index they share; the four classes of field (plain, personal, internal, secret) and what each tool shows of each; the rules an agent keeps with a person's data; and what is not built."
tags: [status:built, audience:all, audience:agent, confidence:asserted]
timestamp: 2026-12-22T00:00:00Z
---

# Why this page exists

The author, 2026-12-22, asking for the CLI's database tools to grow: *"note
that miga files can be quite large, so simple listing a miga file isn't
exactly the best choice, there should be ways to section things, preview the
miga file, etc. also note again, miga files often contain sensative
information, and a lot of other things to take into account."*

Since 2026-12-21 an agent can open a `.miga` with `--state` and save into it
([the .miga format](/concepts/platform/miga-format.md), "The command line on a
.miga"), and `plaza search` finds a card in every database on the device. That
made the database reachable. This page is about reaching it well.

# What a .miga is, to an agent

- **Large.** The [infinite-dataset premise](/concepts/platform/frontier.md)
  is that a database may hold millions of cards. A v3 `.miga` is one JSON
  envelope, often a single line, with its pictures inside it as base64. A v4 is
  a SQLite file. Neither is a thing to `cat`, open in an editor, or hand to a
  JSON parser: the first wastes a context window, the second can take the
  machine's memory, and both copy everything into wherever the output goes.
- **Private.** It is an organization's or a person's whole record: names, how to
  reach people, where they live, notes written about them, photos, who may see
  what, and the Antfarm's wiring (never its keys: those are in the vault,
  [security](/concepts/platform/security.md)).
- **Someone's, and maybe in use.** A person may have it open in Hormiga, and a
  shared database syncs whatever changes to every member.

# Reading it in pieces (built 2026-12-22, `main/miga_read.cpp`)

All of these read; none opens a session, takes a lock or writes to the `.miga`.

| command | answers |
|---|---|
| `miga info <db>` | its size, format (v3 or v4), when it was saved, whether a person has it open, whether an agent's edits are waiting to be saved into it, and **each section** (mantle) with its card, link and byte counts and its cards counted by kind |
| `miga list <db> [--mantle M] [--kind K] [--tag EXPR] [--name TEXT] [--offset N] [--limit N]` | **one page** of cards (25 by default, at most 500): name, kind, the words a person reads, tags. `--count` answers how many instead. A page says the offset of the next one |
| `miga show <db> <card> [--mantle M] [--fields a,b] [--reveal personal,internal\|all] [--full]` | **one card**, with its fields by class (below). Long values cut at 400 bytes unless `--full` |
| `miga forget <db>\|--all` | remove the index this machine keeps for reading it |
| `plaza search <text> [--tag] [--in a,b]` | a card in every database on the device, by name or tag |
| `guide [topic]` | the map: which family to reach for, and the rules below in short |

`<db>` is a path or a name `plaza databases` lists. `--json` everywhere.

**Every one reads through the same index.** The first read of a database
streams it once into a Void Rancho store in the per-user cache (host
`hormiga-search`, `app/plaza_search.hpp`); the index is kept while the `.miga`
is unchanged (Rancho's cache note: *current* or *stale* from the file's stamp
alone) and rebuilt when it changed. After that a read costs what it shows: a
page is `Store::page` or `Store::select` with an offset, a card is one row, a
count is one query over the tag or glyph index, and `miga info`'s counts by
kind are `Store::glyph_counts`, a `GROUP BY` over the glyph index that Void
Rancho gained for it on 2026-12-22. The index holds no pictures. Nothing is
O(database) after the first pass, except that first pass itself.

**The index is a copy of the database's text**, so it is treated as one: it
lives in the per-user cache, never beside a repository; `miga forget` removes
it; `miga forget --all` removes every one this machine has built.

# The four classes of field (`domain/sensitive.hpp`)

| class | what | `miga show` | elsewhere |
|---|---|---|---|
| **plain** | names, titles, dates, an event's place, a block's words | shown | |
| **personal** | how to reach or find a person: email, phone, address, birthday, medical or money details; on a person, also their location, age, guardian or emergency contact | hidden unless `--reveal personal` | the website shows email and phone only with `clearance:contact` |
| **internal** | private writing: a contact's `notes` (the internal-notes class of CLAUDE.md rule 6), a note's, a task's or a Pagina page's text | hidden unless `--reveal internal` | never in any public output |
| **secret** | keys, tokens, passwords, passphrases | **never shown**, whatever is asked | never a field by design (the Antfarm's rule 4) |

A hidden field reads `[personal, 18 bytes: --reveal personal]`: its class and
size, never a piece of it. **The rule is by the field's key, not its value**:
a classifier that read values would have to recognise every way a phone number
is written, and a database's own kinds name their fields freely. So it errs
toward hiding: a field called `parent_email` is personal on any kind.

**What it does not cover, said plainly.** Void Core's own `get` and `ls`, in a
session, print every field; the classes are applied by `miga show`, the reader
for agents, and the website's seam, not by the engine. A card's name and the
words on it are plain, and on a contact those are a person's name: an agent
working for an organization needs names to do anything. The classes keep the
details that let a stranger reach or locate someone, and what was written
about them, out of an agent's context unless the task needs them.

# The rules an agent keeps

These are in `guide privacy` and in `AGENT-GUIDE.md` (it ships beside the
binary), and here because the OKF is where they are argued.

1. **Read the least that does the job.** `miga info`, then a count, then a
   page, then a card. A summary is counts and kinds, not rows.
2. **What is read stays on the machine.** Not into a web search, an issue, a
   commit, a pull request, a message, another service, or a file outside the
   database's own folder. This repository's own rule (CLAUDE.md rule 2,
   [what may be public](/concepts/foundation/what-may-be-public.md)) is the
   same rule applied to Hormiga's development.
3. **Consent is a person's, not an agent's.** `clearance:public` lets a website
   show someone, `clearance:contact` their email and phone. An agent never adds
   either on its own judgement.
4. **A person who has it open has the floor.** A change is refused while any
   Hormiga app holds the database; `--no-save` reads it anyway.
5. **A change says what it reaches.** A shared database syncs every change to
   every member; a publish is a one-way door (`site publish`, `farm publish`,
   `effect deploy-site`): ask first.
6. **No copies.** Do not copy a `.miga`, unpack it beside a repository, or keep
   the exports made while working.

# Not built

- **Reading the links of a card.** `miga show` shows a card's fields and tags,
  not its edges: Rancho answers edges for a selection (`Store::frontier`), and
  a per-card form is not asked for yet. `--state X.miga --no-save get <card>`
  shows them, with every field.
- **Search inside fields.** Rancho indexes names and tags, not text
  ([plaza §12](/concepts/sections/plaza.md)).
- **An audit of what an agent read.** The session log records changes, not
  reads. Whether reads should be logged too, and where, is Q212.
- **The classes in the GUI.** The Data tab shows a person's own database to
  that person; the classes are for output that leaves the person's eyes.
