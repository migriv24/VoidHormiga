---
type: Concept
title: Hormiga Calendar's own layout — views, layers, periods of time
description: "Built 2026-12-04 after the author found 0.5.0's Calendar 'looks too much like hormiga'. Hormiga Calendar drops the phone Hormiga's chrome for a calendar's: a top bar (≡, the month, a search that finds a month, today, Tasks), a drawer (Schedule, Day, 3 days, Week, Month, Year; then layers; then settings), Month on opening, a tapped day opening that day. An event is a period of time at any scale (minutes to years): `end_date` makes spans real (C3b). A task has phases (not started, in progress, rethinking, done) and exists in time once done (`done_at`). The layout arithmetic is pure (domain/timeline.hpp) so a later front-end reuses it; the UI toolkit itself is Q154."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-04T00:00:00Z
---

# The brief

The author, 2026-12-04, after 0.5.0: *"the calander app looks too much like
hormiga honestly. also why does it have a notes tab? when we have a seperate
notes app? also the main reason i wanted a whole app just for the calander is
because i don't quite like the ui of the curren calander."* Then, point by
point:

1. it opens on a calendar view of the **current month**, with everything on it;
2. tapping a **day** opens that day's view;
3. beside the month's name, a **search bar to find the month**;
4. at the top, a button to **open tasks**;
5. a **hamburger menu** with the views: schedule, day, 3 days, week, month, year;
6. the **year view** is for stretching out across **several years** ("a student
   [could] see their terms, or their long term plans");
7. events and tasks are **periods of time at different scales** — most events
   under an hour, some days (trips), weeks, months, years; a **task** "doesn't
   have a specific time that it exists in, until it is checked off", and has
   **phases**: initialization, progression, reevaluation, completion;
8. the menu also holds **layers** (calendars, or kinds of event);
9. below the layers, **settings and the rest**.

*"this is fundamentally a different layout than hormiga and requires a
different UX."* And: *"you don't have to use maiz ... internally in the code, it
is hormiga, but the appearance could be with dart, kotlin, or flutter"* — Q154.

# Grounded in what people already know

The author's list is, almost item for item, the layout of the most used phone
calendar: Google Calendar on Android keeps **Schedule, Day, 3 days, Week,
Month** in its navigation drawer (moved there from the overflow menu in 2015),
with the **list of calendars** below them and **Settings** below that, and a
tap on a day in Month opens **Day**. A layout a person already knows is a
layout they do not have to learn; we copy the arrangement, never the look.

The **year view across years** is the *linear calendar*: one row per month, one
column per day of the month, so a period is a bar along the rows it crosses
(Lineyear, The Linear Calendar, AnnuCal's timeline, Birdseye; Timeliner goes to
five years). Hormiga's is a linear year **repeated down the screen**, so a
degree, a grant or a lease reads as one continuous column of bars.

Multi-day **bars in lanes** with **"+N"** past what fits is the month grid's
standing convention (Business Calendar; Fossify's month widget learned it in
2026): each week row packs its spans so a long bar keeps its lane.

# The layout

| place | what is there |
|---|---|
| **top bar** | ≡ · the month's name (the year's, in Year; the year added when it is not this one) · **Find a month** · today (the calendar icon with today's date) · **Tasks** |
| **body** | the view; **Month** when the app opens, on today |
| **drawer** (≡) | Hormiga Calendar · Schedule, Day, 3 days, Week, Month, Year · **Layers** (each switch-able; *Everything else*; *New layer*) · Tasks, Settings, Sharing, Databases, Profile |
| **corner** | **+** : Event or Task, on the day in view (an event at the next hour) |

No Notes anywhere in Hormiga Calendar: Notes is its own app (the author). The
phone Hormiga's bar and ant button are gone from it; Sharing, Databases and
Profile are the same screens, reached from the drawer.

**The views.** *Month*: every day a cell, a span a bar across the days of each
week it touches, a timed entry a dot and its title, today on a disc; tap a day
→ its Day; swipe sideways → the next month. *Day / 3 days / Week*: hours down
the screen (opening at the working day, or now), whole-day spans in a strip
above them, overlapping hours sharing the width, a red line at now; tap empty
time → a new event on that half hour; tap a day's head → that Day. *Schedule*:
day by day from today, a month's name where a month begins, a span on each of
its days ("Day 2 of 3"). *Year*: the linear years described above; tap a
month's name → Month, a day → Day, a bar → its page; *Earlier years* / *More
years* stretch it.

**Finding a month.** "march" is the March coming up (this month counts), "mar
2027", "marzo 27", "2027-03", "3/2028", "2029" (the year view), "next month",
"last month"; Spanish month names too. Entries whose title holds the words are
listed under the months it reads as. Enter takes the first.

**An entry's page** is a calendar's, not the generic form: the title; for a task
its phase, its parts and *Split into smaller tasks*; **When** — all day or not,
the first day and the **last day** (each its own day picker), times; how it
**repeats** (the subset every calendar honours); its **layer**; where; notes;
then *A task*, who may see it, delete. A database's own dated kinds and
incidents keep Hormiga's generic page, because their fields are theirs.

# Periods of time (the author's point 7)

**A span is an event with a last day.** `end_date` (inclusive) joined the
`event` and `task` kinds; the calendar index puts a span on every day it covers
(this was C3b, open since 2026-09; a two-day festival was invisible on its
second day); a recurring span is on a day if an occurrence began up to its
length before; the `.ics` export writes the last day into `DTEND` and the
importer reads it back. Its **scale** — up to an hour, hours, a day, days,
weeks, months, years — is derived from its length (`timeline::scale_of`), never
stored: the same entry is a bar in Month and in Year, a block in Day.

**A task is in time once it is done.** See [tasks](/concepts/sections/tasks.md):
completion writes `done_at`, and the calendar puts a finished task at that
moment. Before that a task is on its planned day, or on none (someday).

# Layers (the author's point 8; Q145)

A layer is a **`calview` rune** — the stored calendar view the desktop already
had — with a title, a filter (by default a single tag, `layer:<name>`), the
kinds it shows and now a **colour**. An entry is on a layer when the layer's
filter matches it; it takes the colour of its first shown layer; it is shown
when any of its layers is switched on, or, if it is on none, when *Everything
else* is. Putting an entry on a layer is one `tag` command from its page.
Being a rune, a layer syncs, undoes and is shared like any rune; **which layers
are switched off is this device's**, kept in the device settings
(`app_settings.prefs["calendar.hidden"]`), never in the database.

# Where the code is

- `src/domain/timeline.hpp` — pure: civil days, spans and their scale, lanes
  (`run_segments`), hour columns (`overlap_columns`), the views' ranges and
  steps, the month grid, the month search. `tests/timeline_smoke.cpp`.
- `src/phone/calapp.hpp`, `calapp.cpp` (shell, drawer, search, +, layers,
  settings), `calapp_views.cpp` (Month, Year, Day/3 days/Week, Schedule),
  `calapp_edit.cpp` (an entry's page).
- `src/phone/phone.cpp` hands the whole frame to `PhoneUi::cal_app` when the
  flavour is Calendar; the other flavours are unchanged.

# Known limits

- **Reading a range is per day.** `CalUi::range` asks `cal_entries_on` for each
  day of the range, and that index checks every span and every recurring rune
  on each day. Fine for an organization's calendar; against the
  [infinite-dataset premise](/concepts/foundation/index.md) it wants an
  interval index (spans by first day, a bounded look-back) before Year view
  over decades meets a database with a million spans.
- **No pinch to zoom between views** yet (the year view is a scroll); no drag to
  move or resize an entry on the phone (the desktop has both).
- **Accessibility**: Dear ImGui exposes nothing to a screen reader. This is the
  strongest argument in Q154.
