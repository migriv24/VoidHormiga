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

# Where

- `src/domain/tasks.hpp` (pure, `hormiga_tasks_smoke`): the switches, the
  buckets, ticking, converting.
- `src/app/tasks_app.cpp`: the per-change task list, the batches, and the verb —
  `task new <title> [--date YYYY-MM-DD]`, `task done|undone|on|off|convert
  <name>`, `task date <name> <YYYY-MM-DD>|none`, `task list`.
- `src/phone/phone_tasks.cpp`: the **Tasks** screen (Overdue, Today, Upcoming,
  Someday, then Done on request; a line to add one to someday, today or
  tomorrow; the count of open to-dos in notes, one tap from the notes' own
  list), the box a task wears on the calendar's day, and the switches on every
  event's and task's detail. The calendar's one-line add has a **Task** box.
- The Calendar app's bar is Calendar · Tasks · Notes · Migos; Notes offers Tasks
  too ([sibling apps](/concepts/sections/sibling-apps.md)).

**Not yet:** the desktop's Calendar tab draws tasks as entries but has no
Tasks list or boxes; reminders ([Q146](/developer_questions.md), decided, needs
a Void Maiz permission call); a note's `- [ ]` line turned into a task rune.
