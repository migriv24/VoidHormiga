---
type: Concept
title: Hormiga Calendar on a desktop — the phone's Calendar, for a mouse and a wide screen
description: "Built 2026-12-07. `voidhormiga-calendar` (and `--app calendar`) opens a desktop window instead of a phone-shaped one: the phone Calendar's layout translated, not redrawn. A sidebar that stays (Create, a small month, the views, the layers, the rest); a toolbar (Today, ‹ ›, the month, Find a month, the views, Tasks); Tasks as a pane beside the calendar, its rows dragged onto a day or an hour to plan them; the phone's pages (an entry's, a layer's, Evolve, Trash, settings) in a panel on the right; press-and-drag to draw, move and stretch on the hours; Google Calendar's keys. Underneath it is the phone's CalUi, not a copy. It works on the same .miga as Hormiga in a cache of its own and takes turns with it through the file."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-07T00:00:00Z
---

# The brief

The author, 2026-12-07: *"make the hormiga calander into a desktop application
as well. take the philosophies and UI/UX of the current calander application
and convert it into a desktop version as well. (windows and linux). again, we
already have normal hormiga that is an overview of everything. but these more
specific applications allow for a more focused perspective on building and
managing a shared database. I would mostly want everything from a calander app
on the phone to be able to sync and be present for the desktop version a well
(mostly tasks, as tasks are unique and not really on the current hormiga
desktop thing)."*

Before this, `voidhormiga-calendar` on a desktop was the phone's Calendar in a
phone-sized window (the harness's mode). It is now a desktop application.
`--phone` still plays the phone's, for testing it.

# Translated, not redrawn

Every decision in [the phone's layout](/concepts/sections/calendar-app.md)
stands; what changed is the input and the room:

| on the phone | on the desktop | why |
|---|---|---|
| ≡ drawer: views, layers, the rest | a **sidebar that stays**: + Create, a **small month**, the views (with their keys), the layers, then Tasks, Trash, Settings, Sharing, Databases, Profile | a wide screen has the room; a drawer hides what a desktop can show |
| top bar: ≡, the month, Find a month, today, Tasks | a **toolbar**: ≡, Today, ‹ ›, the month (the range in Week), Find a month, the views as one control, Tasks | ‹ › and the views are what a mouse reaches for; the phone swipes |
| Tasks, a screen | Tasks, a **pane beside the calendar** (Ctrl+T) | the author: tasks are what the desktop Hormiga lacks |
| an entry's page, a screen | the **same page, in a panel on the right** | the calendar stays in view while an entry is changed |
| hold still, then drag, to draw or move | **press and drag**: draw on empty hours, move a block (across days too), and **stretch a block by its lower edge** (new) | a mouse does not scroll by dragging, so nothing has to arm first |
| tap a day in Month | click a day's number: its Day; **drag across days: a span of days** | a span is a period, the author's point 7, drawn as one |
| the quick sheet | a **quick popover** where you clicked, with the times typed | a sheet across 1300 pixels reads as a banner |
| swipe a task: Edit, Evolve, Delete | **hover** shows Evolve and Delete; a click opens it (Edit is its page); **right-click** for the rest | a pointer has hover and a second button |
| (none) | **drag a task onto a day or an hour** to plan it | the desktop's reason to have Tasks beside the calendar |
| (none) | **Google Calendar's keys**: T, D X W M Y A, J K, C, Shift+C, /, Esc, Delete; `?` lists them | the phone copied that calendar's arrangement; the desktop copies its keys |

**Month scrolls by weeks.** The phone stacks months and scrolls them
continuously (round two). A wheel moves a week a notch; the month most of the
window is in names the toolbar, and its days are the unshaded ones. A new
anchor (Today, Find a month, ‹ ›, the small month) puts its month's first week
at the top. Six weeks show where they fit.

**Year is the phone's.** The linear years draw to the window's width and work
with a mouse as they are, so the desktop calls `CalUi::year` unchanged.

**Day keeps room on the right** (round three), a little wider on a desktop.

# One Calendar, two front-ends

The desktop window owns a `PhoneUi` of its own (never `app.phone`, so the app
stays a desktop app: its device paths, its farm device record, its saving) and
the phone's `CalUi` inside it. So these are the phone's, unchanged and shared:
what is on a range of days (`CalUi::range`), layers and what a layer gives,
making an entry (`CalUi::make`, which now takes a last day so a dragged span is
one batch), the tag field, the trash, task phases, history and Evolve, and the
pages themselves. The prefs are read under the same keys (`calendar.hidden`,
`calendar.into`, `calendar.week_start`, `calendar.show_done`); the desktop adds
its own (`calendar.desk.*`: the sidebar and panel widths, whether each shows).

A change to the phone's Calendar logic reaches the desktop by construction. A
change to how the phone draws does not, on purpose.

# The same database, side by side

Hormiga and Hormiga Calendar may be open at once on one `.miga`. Each works in
**a cache of its own** (`wc_cache_app()`, "hormiga-calendar" for the Calendar),
so no two processes write one SQLite file: Q144's rule, kept on the desktop.
They meet in the file, as the phone apps do
([sibling apps](/concepts/sections/sibling-apps.md), "One `.miga`, several
apps"):

- **leaving the front**, the Calendar writes what changed here into the `.miga`
  (a background save), unless another app changed the file meanwhile;
- **coming back**, it reads the file again when nothing is unsaved here, or
  merges (`sync-merge`) when both changed, and writes the merge back.

Its first database is the default one Settings names, the one Hormiga opens;
with none, a new `calendar` workspace (events, tasks, layers). Sharing,
joining, Databases and Profile are the desktop Hormiga's own windows, opened
from the sidebar or the Calendar menu, and *Save to folder* moves the database
into a folder every app finds, as the phone's does. A phone sees the
desktop's tasks through the same paths it sees Hormiga's: the LAN, a shared
folder, Hormiga Server.

# Where the code is

- `src/desk/deskcal.hpp` — the state (`HormigaApp::DeskCal`) and the map of the
  translation, in its header comment.
- `src/desk/deskcal.cpp` — the shell: menu, toolbar, sidebar, small month,
  layers, the panel and its routes, keys, find, taking turns.
- `src/desk/deskcal_views.cpp` — Month, Day / 3 days / Week, Schedule; what a
  released gesture writes (`land`); a task dropped (`plan_task`).
- `src/desk/deskcal_tasks.cpp` — the Tasks pane and the quick popover.
- `src/main/desktop.cpp` — which window: `desk_calendar` unless `--phone`.
- `src/app/working_copy.hpp` — `wc_cache_app()`.

# Known limits

- **The full Hormiga does not yet re-read on coming to the front.** The
  Calendar does; Hormiga still reads the `.miga` at start and on Open. Two
  windows side by side are only fully live when both take turns:
  [Q178](/developer_questions.md).
- **Pages are the phone's, drawn at desktop size**: their wording says *tap* in
  places, and they are a column of controls, not a desktop form.
- **No resizing by the top edge, no copy by Ctrl-drag, no multi-select** yet.
- **One occurrence of a repeating entry** still cannot move alone (the
  snackbar says the rule moves), as on the phone.
- **Reading a range is per day**, the phone's limit, and Month asks for six
  weeks at a time.
