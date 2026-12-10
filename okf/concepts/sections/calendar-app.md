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

# Round two: the flow (2026-12-04, after 0.5.1)

The author, having used 0.5.1: *"i would like to be able to scroll in the month
view ... more easily just add an event on the day view, not with the plus button
and manually putting in times, but using gestures to create the event on the
timeline ... select layers and depending on what i have selected, the items that
i create ... will be on that layer"*; layers get *"a little edit button"* for
name, colour and tags, and *"should be able to bestow tags onto the things
underneath it"*; tasks get a swipe with **delete**, **evolve** and **edit**,
deletion and completion not the same, a **trash** that can be emptied; evolving
is *"another screen"* that keeps *"how things went, and how they evolved over
time"*; Databases can **load** a `.miga` and **save to a folder**, a new
database is *"a very minimal template that's just events and tasks"*; and one
**profile from a folder**, shared by every app on the device. *"we already have
most of this functionality ... it just doesn't really 'flow' easily."*

**Month scrolls.** Months are stacked down the screen and scroll continuously
(the iOS and Outlook month list, not a pager): each month its name, then its
weeks; a day outside the month is blank, so no week is drawn twice. The top
bar names the month at the top of the screen; *today* and *Find a month* scroll
to theirs. Months are added above and below as the scroll nears an end, and only
those on screen are drawn. The arithmetic (a month's height, the month at an
offset) is pure, in `timeline.hpp`.

**Drawing an event on the timeline.** In Day, 3 days and Week: **tap** empty
time and a one-hour block appears there; **hold still, then drag** and the
block follows the finger in quarter hours. Either way a **quick
sheet** rises: the title (the keyboard up), Event or Task, its layers (the
selected ones already on), the time it covers, **Save** and **More…** (saves and
opens the whole page). Nothing is written until Save, so a stray tap leaves
nothing behind. The **+** opens the same sheet, on the day in view. This is
Google Calendar's long-press-and-drag. **The hold is what arms it**: a finger
held still about a third of a second shows the block (that is the sign it
took), and from then the hours stop scrolling for that finger. Built and found
on the desktop playing a phone: Void Maiz's touch gate makes a still finger a
press, but a press that then moves inside a window that can scroll is still
given to the scroll, so the hours' window drops its mouse-wheel scrolling
(`NoScrollWithMouse`) once armed, and the gate, finding nothing to scroll there,
hands the movement to ImGui as a drag. A quick swipe still scrolls the hours,
and a scroll's release (which the gate sends nowhere) never counts as a tap.

**Selected layers.** Each layer in the drawer is a row of three: its **eye**
(shown or hidden here), its **name** (tap: new things go on it; tapped again,
not; a tick and its colour say so), and **✎** (its page). Which are selected is
this device's (`calendar.into`), like which are hidden. Everything made with a
layer selected — from the sheet, the +, Tasks — is put on it.

**A layer gives tags** (the author's *"bestow"*), as a map shape does
(`domain/bestow.hpp`): a `calview` has a `bestows` field, the tags it gives.
Putting something on the layer writes them with the layer's own tag, and the
layer's page has *Give them to the N already on it*. The tag editor's *given by*
reads layers too, so a bestowed tag points at its layer. **A `color:` a layer
gives is live, as a shape's is** (2026-12-07): it colours what is on the layer
and is never written, so a thing taken off the layer loses it. Before that it
was written as a real tag. See [Pagina](/concepts/sections/pagina.md), which
found it.

**Tasks swipe** (`calapp_tasks.cpp`): a row swiped left shows **Edit**,
**Evolve** and **Delete**; the box on its left ticks it done. Delete is not
done: it goes to the **Trash** (in the drawer, and a *Trash N* link under the
list), from which a thing is restored as it was or deleted for good, and the
trash can be emptied. **Edit** is a sheet: its name, its tags, its notes
(history line `renamed` when the name changed). **Evolve** is its own page: the
name and a note, the parts (each kept or dropped), new parts one per line, and
the phase — and below, *How it got here*, its history and its parts' merged,
newest first, with how long passed between steps. The whole of it is in
[tasks.md](tasks.md); the trash in `domain/trash.hpp`.

**Databases and profile** are the shared folder model in
[sibling-apps.md](sibling-apps.md) ("One `.miga`, several apps"): *Save to
folder*, *Open from folder*, a minimal `calendar` workspace for a new database,
and the person shared through the folder.

# Round three: moving, tags, the views' edges (2026-12-06, after 0.5.2)

The author, having used 0.5.2: move an event *"by a long hold press on an
event, and then it can be draggable"*; *"a tag thing"* on an entry's page, with
Hormiga's tag giving carried over *"still keeping in mind the UX of the calander
app"*; *"a little bit of space to the right of events in the day view ... so we
can put new things in"* (the Day view only); buttons to step through weeks in 3
days and Week; Save in the quick sheet that had to be pressed twice; a Tasks
swipe that sometimes scrolled the screen sideways instead; little tags in a
task's subtitle, and a **Filter** beside Someday, Today and Tomorrow.

**Moving a block.** In Day, 3 days and Week, **hold a block still** (about a
third of a second, as drawing does) and it lifts: the block dims where it was,
a ghost follows the finger by the point it was held at, in quarter hours, to
another day too, and the hours scroll at the edges. **Let go and it lands**: one
batch (`tl::move_commands`: the day shifted for `date` and `end_date`, the start
and the end keeping its length), undone in one, with a snackbar naming where it
went — and, for a repeating entry moved to another day, that every repeat moves
with it (the rune holds the rule; moving one occurrence alone is an exception
the Calendar does not write yet). A press that moves before the hold is a
scroll or a swipe, as before; a tap still opens the entry. Done tasks and
incidents do not move.

**Room to the right in Day.** The Day view keeps a 36 dp gutter right of its
blocks, overlapping or not, so empty time is always there to tap or draw in. 3
days and Week stay as they were, the author's choice.

**Stepping in 3 days and Week.** A row above the hours: **‹**, the range
("Dec 6 – 12", a year when not this one), *This week* / *Today* when today is
out of view, and **›**, a step of the view's length (`tl::view_step`). Swiping
still steps too; the buttons are what can be found.

**Tags on an entry's page and in a task's Edit** (`calapp_tags.cpp`). Hormiga's
tag editor (`ui/tags.cpp`) tells a tag a thing carries from one a giver gives
it; that carries over, drawn for a finger:

- its own tags are chips, and the whole chip removes it (a snackbar undoes);
- a tag a layer over it gives wears the layer's colour, a link instead of an
  x, and a tap opens the layer, where it is changed (removing it here would
  only have it given back);
- a tag a layer gives and it lacks is offered, outlined;
- the box suggests the database's tags as you type, as chips under the box
  (prefix matches first, then the most used), and *New tag: …* for a new one.
  The suggestions are counted once per model change, not per frame;
- what the Calendar shows elsewhere stays out: the kind, the phase, who may see
  it, and a layer's own tag (the Layer row shows that).

The page sends each change at once; the Edit sheet keeps them until Save, one
batch with the name and the notes.

**Tasks: pills and a filter.** A task's subtitle carries its layers (their
titles, in their colours) and then its tags, as small pills, cut where the row
ends. **Filter**, at the end of the Someday / Today / Tomorrow row, opens chips
of the layers and tags the open tasks carry, with counts; tasks carrying **all**
the picked ones stay. The button says how many are picked; *Clear the filter*
ends it. Which are picked is the screen's, not saved.

**Save twice, found.** The quick sheet stands on the keyboard. Pressing Save
ends the title field, so the keyboard goes down **while the finger is still on
the button**, the sheet drops with it, and the release lands where Save no
longer is: a click needs press and release on the same widget. The harness
never showed it because it had no keyboard. Now: `CalUi::keyboard_cover` holds
the keyboard's height steady from a press until its release, for every sheet
and page that stands on the keyboard; and the harness has one
(`HORMIGA_SIM_KEYBOARD=<dp>`, a `maiz::TextInputPlatform` that covers that
much of the screen while a field is in use). Proved in the harness: without the
hold, one tap on Save wrote nothing; with it, one tap saves. The tag
suggestions keep themselves shown through such a press for the same reason. See
[the discussion entry](/discussion/2026-12-06-what-the-harness-could-not-feel.md).

**The sideways scroll.** Not reproduced: a new harness verb, `probe`, lists
every window a sideways drag could scroll, and Tasks had none. It did find the
hours could scroll sideways by a scrollbar's width, a window the touch gate
would hand a sideways drag to. The Calendar's body and the hours now pin their
sideways scroll to nothing (`CalUi::pin_sideways`), so no sideways drag is ever
a scroll, whatever a long title or a wrapped line measures. If the author sees
it again, what text was in the row is the next clue.

# On a desktop (2026-12-07)

The same Calendar has a desktop window: a sidebar instead of the drawer, Tasks
beside the calendar, these pages in a panel, press-and-drag instead of
hold-then-drag. See [calendar-desktop](/concepts/sections/calendar-desktop.md).
A change to the Calendar's logic here reaches it by construction; a change to
how the phone draws does not.

# Where the code is

- `src/domain/timeline.hpp` — pure: civil days, spans and their scale, lanes
  (`run_segments`), hour columns (`overlap_columns`), the views' ranges and
  steps, the month grid, the month search. `tests/timeline_smoke.cpp`.
- `src/phone/calapp.hpp`, `calapp.cpp` (shell, drawer, search, +, settings),
  `calapp_views.cpp` (Month, Year, Day/3 days/Week, Schedule, drawing on the
  hours), `calapp_edit.cpp` (an entry's page), `calapp_add.cpp` (the quick
  sheet), `calapp_layers.cpp` (the drawer's layers, a layer's page, what a
  layer gives), `calapp_tasks.cpp` (Tasks, its swipe, Edit, Evolve, Trash,
  the filter), `calapp_tags.cpp` (the tag field, a task's pills).
- `src/main/phone_harness.hpp/.cpp` — the harness's keyboard (`SimKeyboard`)
  and `probe`.
- `src/domain/trash.hpp` (a removal that can be undone: the receipt rune) and
  `src/domain/tasks.hpp` (evolving, history). `tests/trash_smoke.cpp`.
- `src/phone/phone_folders.cpp` (the folder browser, the shared person) and
  `src/app/folder_sync.cpp` (moving a database, reading another app's changes).
- `src/phone/phone.cpp` hands the whole frame to `PhoneUi::cal_app` when the
  flavour is Calendar; the other flavours are unchanged.

# Known limits

- **Reading a range is per day.** `CalUi::range` asks `cal_entries_on` for each
  day of the range, and that index checks every span and every recurring rune
  on each day. Fine for an organization's calendar; against the
  [infinite-dataset premise](/concepts/foundation/index.md) it wants an
  interval index (spans by first day, a bounded look-back) before Year view
  over decades meets a database with a million spans.
- **No pinch to zoom between views** yet (the year view is a scroll). An entry
  moves on the phone (round three) but is not **resized** there yet, and an
  entry without a time (all day) does not move by dragging.
- **One occurrence of a repeating entry** cannot be moved alone; moving it to
  another day moves the rule (the snackbar says so).
- **Accessibility**: Dear ImGui exposes nothing to a screen reader. This is the
  strongest argument in Q154.
