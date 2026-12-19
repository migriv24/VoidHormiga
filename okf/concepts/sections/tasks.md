---
type: Concept
title: Tasks — the Calendar's second half, as facets on any entry
description: "Built 2026-12-03 for Hormiga Calendar. A task and an event are not two kinds a thing must live in: being on the calendar (a `date`), being a task (the tag `task`) and being done (`status:done`) are three independent switches on one rune, each one undoable command. Who may see it is the kind: `event` is the organization's, the new `task` kind is a person's own and withheld from every public output. Converting between the kinds rebuilds the rune under the same name in one batch. A Tasks screen (overdue, today, upcoming, someday, done), boxes on the calendar's day, the switches on every event's and task's detail, and a `task` verb."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-03T00:00:00Z
---

# The brief

The author, 2026-12-03: *"i would like for the calander app to also double as a
'tasks' app ... sort of convert back and fourth between tasks and events. some
events aren't tasks. some tasks aren't events, this should be flexible and to
the user's discretion."*

# Facets, not kinds

Void Core has no retype, and a design that made "task" and "event" two boxes
would make every conversion a migration. So the things a person decides are
**switches on one rune**, each a tag or a field the dispatcher already writes:

| switch | stored as | off means |
|---|---|---|
| on the calendar | its `date` | a someday task |
| a task | the tag `task` | no box to tick, not in Tasks |
| done | the tag `status:done` (beside `status:cancelled`) | still to do |

Any combination is legal: an event that is also a task ("bring the chairs" is
the food drive itself), a task on a day, a task on no day, a private
appointment that is no task. Every switch is one command, so it is undoable,
in the transcript, and synced like any edit.

**Who may see it is the kind**, because privacy is enforced at the
public-output seam by kind ([what may be public](/concepts/foundation/what-may-be-public.md)):

- `event` — the organization's, published wherever its tags and the outputs say;
- `task` — **a person's own** (title, date, times, rule, details, where, place),
  withheld by `kinds::withheld`, off the public map and map pictures, out of the
  website's event grid (a built-in kind is never in another kind's grid), and
  skipped by the `.ics` export. It is the internal-notes class's sibling.

A database's own dated kinds (a chore's `due`) take the `task` tag and the
done switch, but keep their own kind and date field.

# Converting

"Make it a public event" and "Make it a private task" rebuild the rune **under
the same name, in one batch**: removed, made again as the other kind, its fields
mapped (`title` ↔ `title_en`, `details` ↔ `summary_en`; date, times, rule,
place copied), every field the other kind has no place for written into the
prose as a `Label: value` line, its tags and its edges carried, its `type:`
retagged. The name staying is what keeps every `[[link]]`, `ref` and query
working. The frozen id is new: an `.ics` subscriber never had the private one.
The import key (`ext_uid`) is dropped, because the rebuilt rune is no longer
that source's.

# Ticking

A one-off task (or any event) is marked `status:done`. A **recurring private
task moves to its next occurrence** instead ("water the plants" every Monday),
as every task app does. A recurring *event* is only marked: its date is the
series' anchor, which a website and an `.ics` carry.

# Phases (2026-12-04)

The author: *"tasks are different from events because yes, they will be
associated with a period of time, once they are done. a task doesn't have a
specific time that it exists in, until it is checked off ... tasks can have
phases like: initialization, progression, reevaluation, completion."* So a task
has four phases, each one tag on the same rune (one undoable command, synced):

| phase | stored as | means |
|---|---|---|
| **Not started** (initialization) | `task`, no status | made; what doing it means may not be clear yet |
| **In progress** (progression) | `status:started` | progress is being made |
| **Rethinking** (reevaluation) | `status:rethinking` | it may split, shrink or change |
| **Done** (completion) | `status:done` + **`done_at`** | it happened, at that moment |

**Completion is the phase that writes a time.** Ticking a task (the box, the
phase, or `task done`) writes `done_at` ("YYYY-MM-DD HH:MM", local), and the
calendar places a finished task **at that moment**, not on the day it was
planned for; unticking clears it. A task "exists in time" once it is done.
Giving an event a phase makes it a task. Moving phase removes the other
phases' tags only where they are, so each move is exactly the edit it is.

**Reevaluation's commonest act is splitting.** *Split into smaller tasks* (on a
task's page, or `task split <name> <part>...`) makes each part a private task
linked **`part_of`** the whole; the whole stays, shows "2/5 parts", and moves to
*In progress* when split from *Not started* or *Rethinking*. What a rethink
*changed* — the deltas the author points at Void Allomone and Void Palabra for —
is the rune's own history (every edit is a logged command, and Palabra holds the
whole partial order); showing it on the task's page is [Q155](/developer_questions.md).

# Evolving, and a task's history (2026-12-04, round two)

The author answered Q155 by example: *"we have a task 'get groceries' we made
this at 10am on friday. at 2pm ... we get a grocery list. we evolve the task ...
into a bunch of sub tasks ... it becomes our grocery list. but we still track
how things went, and how they evolved over time."* And: *"make a song"* split
into five, then *"find musician"* dropped, then more added. *"the process of
creating tasks, completing them, and tracking what was actually done, is
important ... so we can actually get time data on things."*

**A task keeps its own history**, in a `history` field: one line per moment,
`YYYY-MM-DD HH:MM|what|detail`, appended by the same batch that makes the
change, so it syncs, undoes and replays with it:

| what | written when |
|---|---|
| `made` | it is made (from the sheet, the +, Tasks) |
| `started`, `rethinking`, `new` | its phase moves |
| `evolved` | it is evolved: the old title → the new, and the note given |
| `split` | it gains parts (their titles) |
| `dropped` | one of its parts goes to the trash |
| `done`, `undone` | it is ticked or unticked |
| `restored` | it comes back from the trash |
| `renamed` | its name is changed on the swipe's Edit sheet |
| `trashed` | it goes to the trash (kept on the receipt, so a restore brings it back) |

The time between two steps is shown as a gap ("· 4 h 20 min later"), only when
time passed (`tasks::gap_label`); dropping a part while evolving writes
`dropped` once, on the evolve, not again for each part.

Why a field and not the journal (Q155's lean was the journal): the journal is
this device's log of commands, compacted and not shared, and reading a task's
past from it means reading everyone's past ([infinite dataset](/concepts/foundation/index.md)).
A field travels with the task and is read in O(its own length).

**Evolve** is its own screen (swipe a task → *Evolve*): what it becomes (the
title, and what changed), its parts (keep or drop each; add new ones, one per
line — a pasted grocery list becomes ten parts), its phase after, and below,
**how it got here**: its history merged with its parts' (when each was made,
done or dropped), newest first, with the time between.

# Delete is not done: the trash (2026-12-04)

*"deletion and completion are not the same. We should have a 'trash' folder ...
so we know what got deleted. and the ability to clear the trash permanently."*

Deleting an event or a task (its page, or a swipe) **moves it to the trash**: one
batch removes the rune and makes a **`trashed`** rune holding its title, its kind,
when, and **the commands that rebuild it** (`rune new`, its fields, its tags, its
links: the same rebuild `convert` uses). *Restore* replays them and removes the
`trashed` rune; *Delete forever* removes only that; *Empty trash* removes them
all. So the thing itself is gone from every list, calendar, website and export
the moment it is trashed — nothing has to remember to skip it — and `trashed` is
withheld from every public output by kind, like a note or a task. Restoring
under a name taken since is refused and said.

# Swiping a task

In Hormiga Calendar's Tasks, a row swiped left shows **Edit** (a sheet: rename,
notes, tags), **Evolve** (above) and **Delete** (the trash). The box ticks it.
A tap opens its page.

Since round three (2026-12-06) the Edit sheet's tags are the Calendar's tag
field (chips, given tags in their layer's colour, suggestions as you type; kept
until Save, one batch). A row's subtitle carries its layers and tags as small
pills, and **Filter** keeps the tasks that carry every picked layer or tag (and,
since 2026-12-18, none of the hidden ones) ([the Calendar's round
three](/concepts/sections/calendar-app.md)). A held task on the hour views
moves like an event.

# Priority, Order mode, and filters that hide (2026-12-18)

The author: *"remove the 'someday' and 'today' [chips] ... filters are the most
useful. Also being able to include 'negate' filters"*, *"being able to ORDER
tasks ... a small button ... and then i go into 'order' mode, where i can move
tasks up and down in priority"*, and, for the model: *"instead of just storing
an integer, we are actually connecting the task rune to a rune concept of
priority, and the weight of that priority (the weighted edge) is the actual
priority ... even when creating linear concepts like queues, priorities, and
time based tasks, we always maintain our rune/mantle/holiday structure."*

- **A priority is a rune; a task's place in it is an edge.** One rune named
  `priority`, glyph `priority`, **Void Core kind `measure`** (the first measure
  Hormiga declares), made the first time anything is ordered. A task is linked
  to it, relation `priority`, and the edge's **weight is the task's priority**:
  Void Core SPEC §3.7.1 reads an edge to a measure rune as an attribute
  assertion. Higher is listed first; a task with no edge has none and is listed
  after the ones that do, by day and time as before. Withheld from every public
  output by kind. `src/domain/priority.hpp`, `hormiga_priority_smoke`.
- **A move is one command.** Moving a task between two ordered neighbours
  writes only its own edge, at the midpoint of theirs, so two devices that each
  move a different task merge without touching each other's edges. A list is
  renumbered (one batch, one undo) only when a neighbour has no edge yet, or the
  gap has worn too thin to halve; the test wears one out on purpose.
- **One queue now, several later** (the author's choice): every function takes
  the queue's name, so a "work" or "home" ordering is another rune of the same
  glyph and no new model.
- **Order mode**: the **Order** button beside Filter (a sort icon, not a
  settings one). Each row becomes a card with up and down arrows (a finger's
  width on a phone); a move stays within its group (Overdue, Today, Upcoming,
  Someday). **Done** leaves it. The same code draws the phone's list and the
  desktop's pane (`CalUi::order_row`).
- **Filters that hide**: a filter chip has three states. A tap shows only the
  tasks carrying it, a second hides the tasks carrying it, a third lets it go;
  on a desktop a right-click hides at once. A chip stays while it filters, even
  when no task carries it any more, so it can always be let go.
- **The add line has no chips**: a new task has no day until it is given one
  (its page, a right-click, or dragging it onto the calendar). The groups stay
  (the author kept them; it was the chips that went).
- **Swiping days** in Day, 3 days and Week already worked in the phone harness;
  see the [log](/log.md) for what was changed so it is felt.

# Where

- `src/domain/tasks.hpp` (pure, `hormiga_tasks_smoke`, `hormiga_timeline_smoke`):
  the switches, the buckets, ticking, converting, the phases, splitting.
- `src/app/tasks_app.cpp`: the per-change task list, the batches, and the verb —
  `task new <title> [--date YYYY-MM-DD]`, `task done|undone|on|off|convert
  <name>`, `task date <name> <YYYY-MM-DD>|none`, `task phase <name>
  new|started|rethinking|done`, `task split <name> <part>...`, `task list`.
- `src/phone/phone_tasks.cpp`: the **Tasks** screen (Overdue, Today, Upcoming,
  Someday, then Done on request; a line to add one to someday, today or
  tomorrow; the count of open to-dos in notes, one tap from the notes' own
  list), the box a task wears on the calendar's day, and the switches on every
  event's and task's detail. The calendar's one-line add has a **Task** box.
- Hormiga Calendar opens Tasks from its top bar and its drawer
  ([its layout](/concepts/sections/calendar-app.md)); an entry's page there
  carries the phase, the parts and the split. Hormiga Notes offers Tasks too
  ([sibling apps](/concepts/sections/sibling-apps.md)).

**Not yet:** the desktop's Calendar tab draws tasks as entries but has no
Tasks list or boxes; reminders ([Q146](/developer_questions.md), decided, needs
a Void Maiz permission call); a note's `- [ ]` line turned into a task rune.
