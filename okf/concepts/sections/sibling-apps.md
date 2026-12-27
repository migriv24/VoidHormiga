---
type: Concept
title: The sibling apps — Calendar, Maps and Notes over one Hormiga
description: "Opened 2026-11-30. Hormiga's phone front-end split into dedicated apps (Hormiga Calendar, Hormiga Maps, Hormiga Notes) that are the SAME application: one core, one dispatcher, one sync, one .miga. A flavour picks the home screen, the screens on offer and the default bar; nothing else differs. Desktop: the full binary copied under three names. Android: one library and APK per flavour, each its own application id. What is built, what each app is meant to become, and what is still open."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-11-30T00:00:00Z
---

# The brief

The author, 2026-11-30: split Hormiga "into separate mobile applications while
keeping a full-featured desktop Hormiga intact": a **Calendar** that is "a
genuinely excellent calendar application", a **Maps** app for "map annotation
and drawing, functioning as a user-friendly GIS", and a **Notes** app "similar
to Obsidian". All of them "should reference the same miga file", "use an
antfarm at their core", work over LAN and with Hormiga Server, and changes in
one "must transfer cleanly back into the main Hormiga app and vice versa".

# What they are: faces, not applications

[Application boundaries](/concepts/foundation/application-boundaries.md) names
three kinds of dependency and warns that a **sibling application** costs a user
a second mental model and a version skew. The sibling apps are none of the
three. They are **one application with several faces**: the same sources, the
same `HormigaApp`, the same dispatcher, the same Antfarm, the same sync and the
same `.miga`. A flavour restricts the *view*, never the write path, so an edit
made in Hormiga Calendar is an ordinary dispatcher command that the desktop,
the CLI and every member's device see — "transfer cleanly" holds by
construction, not by a sync between apps.

| app | home | screens it offers | default bar |
|---|---|---|---|
| **Hormiga** (full) | Data | all eleven | Data · Map · Calendar · Migos |
| **Hormiga Calendar** | Month | its own layout since 2026-12-04: a top bar and a drawer ([calendar-app](/concepts/sections/calendar-app.md)); Tasks, Sharing, Databases, Settings, Profile | none: the drawer |
| **Hormiga Maps** | Map | Map, Notes, Migos, Migas, Settings, Profile | Map · Migas · Migos |
| **Hormiga Notes** | Notes | Notes, Calendar, Tasks, Migos, Migas, Settings, Profile | Notes · Calendar · Migos |
| **Hormiga Plaza** (2026-12-10) | Plaza | Plaza, Migos, Migas, Settings, Profile | Plaza · Migos · Migas |

**Hormiga Plaza** is the sharing hub ([plaza](/concepts/sections/plaza.md)):
its home is the Plaza screen (my pin and its pattern, the tags I give, who
holds each and what it opens, the tags given to me), and it has no data
screens of its own. The full app has the Plaza screen too (Q181: *"the base
hormiga application can do what plaza can do"*). Its icon is a coral diamond,
a box on its corner.

Every flavour keeps **Migos** (sharing, LAN, members) and **Migas** (the
databases), so each app joins, shares and opens a `.miga` on its own. Notes
keeps the Calendar for its daily notes; **Hormiga Calendar has no notes**
(the author, 2026-12-04: "why does it have a notes tab? when we have a
separate notes app?").

**A flavour may have its own layout (2026-12-04).** Restricting the screens was
not enough for the Calendar: *"this is fundamentally a different layout than
hormiga and requires a different UX."* So the Calendar flavour hands the whole
frame to its own shell ([calendar-app](/concepts/sections/calendar-app.md));
underneath it is still the same core, dispatcher and sync. Maps and Notes keep
the phone Hormiga's chrome until the author's feedback on them.

`src/phone/flavor.hpp` is the whole mechanism: `Flavor`, its keys
(`full|calendar|maps|notes|plaza`), its names, its screens, its bar and its home. The
gallery, Back, the bar and the bar-arranger read it. Each flavour keeps **its
own arranged bar** on a device (`app_settings` `app_nav`), so arranging the
Calendar's bar never rearranges Hormiga's.

# How each is built

- **Desktop.** `voidhormiga-calendar`, `-maps`, `-notes` and `-plaza` (since
  2026-12-10) are the full `voidhormiga` binary **copied under other names** (`hormiga_sibling_apps` in
  `CMakeLists.txt`); the flavour is read from the name it was started as, and
  `--app calendar|maps|notes|plaza|full` overrides it on any of them. Notes
  and Plaza start in phone mode; **Hormiga Calendar opens a desktop window of its own
  since 2026-12-07** ([calendar-desktop](/concepts/sections/calendar-desktop.md)),
  Hormiga Pagina since 2026-12-18 and **Hormiga Maps since 2026-12-24** (the
  full application's map, [drafting](/concepts/sections/gis/drafting.md)),
  and `--phone` still plays the phone's. (They were first written as three
  executables compiled with a define; that compiled the whole application four
  times for one string.)
- **Android.** One library per flavour (`HORMIGA_BUILD_FLAVORS=ON`, the
  `HORMIGA_APP_FLAVOR` define, `android/hormiga_android.cmake`), and
  `build_apk.ps1 -Flavor calendar|maps|notes|plaza` packages it as its own app —
  its own application id (`org.voidhormiga.calendar`, …), label and APK name,
  signed with the one release key, so all five install side by side (Q147,
  decided 2026-12-03: these ids stay).
- **iOS.** Still gated on the portable app shell; the flavour code is
  platform-free.

# One `.miga`, several apps

On the desktop every app opens the same working copy and `.miga`, so "the same
file" is literal. On a phone, Android's sandbox gives each application id its
own folder, so four apps on one phone are four replicas of one database that
**sync like any two members** (the same room, the same sealed session). That is
the design working as intended rather than a workaround: a replica per app is
exactly a replica per device. **Decided 2026-12-03 (Q144): a replica per app
stays**, because it is the resilient one — a lost file in one app comes back
from its siblings, and no two processes write one SQLite file. One file served
by one app to the others (a signature-protected document provider; an app group
on iOS) is the answer if the replicas ever cost real space.

**A database lives in a folder the person chose (2026-12-04, the author):**
*"instead of 'save' we should have a button 'save to folder' where then we
select a folder on the phone where the file will be stored ... this way we know
for sure they are referencing the same data. they can even share other files
with each other if they know where everything is. i like having things in a
folder."* Q144's replicas stay underneath — each app still works in its own
private working copy, so no two processes write one SQLite file — but the
**`.miga` they open is the same file**, in a folder the person can see:

- **The meeting place is `Documents/Hormiga`** in the phone's shared storage
  (`device::Paths::shared`; on a desktop, where the apps already share their
  folders, it is `Documents/HormigaFiles`). Every app lists the databases there
  beside its own without being told, a new database is made there once the app
  may reach it, and the folder browser starts there. Any other folder works;
  that one needs no choosing.
- **Save to folder** replaces Save. It picks a folder and **moves** the database
  there: the same database, keeping its identity (Save As makes a new one, the
  2026-10-18 rule; `save_database_as(..., same_database)`), and its copy in the
  app's private folder is removed so one database is never in two places
  drifting apart. From then on that file is its home (`cur_miga`), saved on
  every pause as before, and it is the one the app opens at start.
- **Open from folder** browses folders and opens a `.miga` in place (no copy into
  the app). Importing a copy through the system picker stays, renamed "Import a
  copy".
- **One browser, four errands** (`phone/phone_folders.cpp`): keep the database
  here, open one from here, share the person here, take the person from here.
  It draws in place of the Databases or Profile screen, so the full app's
  screens and Calendar's own layout both have it; Back goes up a folder, then
  closes it at a place.
- **Taking turns through the file.** On resume, an app whose `.miga` changed on
  disk since it last read or wrote it **reloads** it when it has nothing unsaved,
  and **merges** it (`sync-merge`, Void Palabra) when both moved, then writes it
  back. Reloading first matters: Palabra's merge cannot tell a deletion from an
  addition, so merging an untouched copy would bring deleted things back. Which
  case it is: on a desktop, Void Rancho's working copy already records the
  file's stamp as it last matched it ("changed elsewhere" is its `Stale`,
  "both" its `Diverged`). A phone keeps a working copy of its own with no
  Rancho note, so it records the same two facts itself — the file's stamp and a
  fingerprint of the state it held then — in `miga-seen.txt`, on disk because
  Android ends a process without warning (`app/folder_sync.cpp`). The check runs
  on start as well as on resume: an app reopened after another changed the file
  must not write its old copy over it.
- **A phone writes its `.miga` on leaving the front** when its state changed
  since it last matched the file (`pause_into_file`) — before this it wrote the
  `.miga` only on a switch or a save, so another app would never have seen its
  changes. It does not write when another app changed the file meanwhile (that
  would overwrite theirs); coming back merges first. So `Diverged` is rare: a
  write that failed, or one held back for that reason.
- **New database**, in Hormiga Calendar, is the minimal `calendar` workspace:
  events, tasks and layers, nothing else.
- On Android a folder outside the app needs **all-files access**
  (`MANAGE_EXTERNAL_STORAGE`, asked for through the system's own switch) — Q156.
  Without it the app's own folder is the only one offered.

**One profile, from the folder.** Each app keeps its own keys (four apps are
four members to sync, as before), but the **person** — name, colour, picture —
is read from and written to `hormiga-profile/` in the folder, so Calendar, Maps,
Notes and Hormiga show the same person. Keys never go into a shared folder
(Q157). Profile has **Get from folder** and **Share to folder**; once a folder
holds the person it follows itself — a change made on Profile is put there, and
an app that starts or comes back to the front takes a differing one from there
(`PhoneUi::person_sync`).

# How each looks

**Its icon is its shape** (the author, 2026-12-03): Hormiga the ant on amber,
Calendar a blue square, Maps a green circle, Notes a purple triangle. They are
geometry, `src/render/app_icon.hpp`, drawn at run time for the desktop window
and written once to `android/res/<flavour>/` by `tools/app_icons.cpp` for the
launcher, so the two cannot disagree.

**Its colours are a set palette, kept in the `.miga`**: the shape's colour on
every control that takes an accent, from the database's config —
`app.calendar.accent "#2f7fd8"`, and `app.calendar.mode light|dark` (unset: the
device's choice). The author wants no more customization than that in the
sibling apps yet; the full Hormiga keeps its Style tab.

# What a phone is asked for

Q146, decided: every app declares what its features use — location and the
radios (asked when used), and since 2026-12-03 notifications, exact alarms,
start-at-boot and vibration, for reminders. No camera or microphone. Asking for
notifications at first run waits on a general permission request in Void Maiz's
Android activity.

# What each app is becoming

**Notes becomes Hormiga Pagina** (the author, 2026-12-07; proposed in
[pagina](/concepts/sections/pagina.md)): a document editor that is the first
flavour with a desktop layout of its own rather than a phone's. Until then, **Notes** is furthest along: see [notes](/concepts/sections/notes.md) —
`[[links]]` that are real edges, daily notes, templates and to-dos, on the
desktop's Notes tab, the phone's Notes screen and the `note` verb alike.

**Calendar has a desktop window** (2026-12-07,
[calendar-desktop](/concepts/sections/calendar-desktop.md)): the phone's layout
translated for a mouse, with Tasks beside the calendar, over the same `CalUi`;
on one `.miga` beside the full Hormiga it works in a cache of its own and takes
turns through the file. **So do Maps, Notes and Plaza on a desktop**
(2026-12-18): started as themselves they are phone-shaped windows (Maps
until 2026-12-24, when it got the desktop map), each with
a Rancho cache of its own (`hormiga-<app>`) that writes the `.miga` when the
window loses focus and reads it when it gets focus back (`take_turns`,
`app/folder_sync.cpp`), and with no window layout file of their own. Every
app has an AppImage (`tools/make_appimage.sh`). **Calendar** doubles as a tasks app ([tasks](/concepts/sections/tasks.md),
2026-12-03): any entry can be a task, a task need not be on a day, and a
private task becomes the organization's event and back. Since 2026-12-04 it
has **its own layout** ([calendar-app](/concepts/sections/calendar-app.md)):
Month on opening, Schedule / Day / 3 days / Week / Year in a drawer, **layers**
(Q145, built), spans of days, task phases. Still to come: reminders and
notifications ([Q146](/developer_questions.md)), and sharing one layer with
another device; its UI toolkit is [Q154](/developer_questions.md).

**Maps** on a phone is the phone's map under its own name. **On a desktop it
is the full application's map since 2026-12-24** (`desk/deskmaps.cpp`): the
canvas with its Inspector, Overview, Layers and Actions filling a window of
its own under a menu that holds the database, with a Rancho cache of its own
(`hormiga-maps`), turns taken through the `.miga` on focus, and its own window
layout (`maps-imgui.ini`). That map became a drafting table the same day
([drafting](/concepts/sections/gis/drafting.md)). Its work is drawing and
annotation — measured shapes, the layer list as the centre of the screen,
sharing a layer — and no navigation.

**The folder flow goes to Maps and Notes next** (the author, 2026-12-06: *"i
do like the 'save to folder' ... we should really save that sort of flow for
later, for implementing on the map and notes app (we should probably put things
in those apps too)"*). Their Databases screen already has Save to folder and
Open from folder (`phone_migas.cpp`, `phone_folders.cpp`); what is kept for
them is the *flow*: a place you step into, Back to step out, and the errand
done where you stand, as the way into their own things too, notes and map
layers, when those apps get their own layouts as the Calendar did. Several
databases open at once, as layers, is [Q162](/developer_questions.md).

**Hormiga Plaza** (opened 2026-12-09, [plaza](/concepts/sections/plaza.md))
is a Hormiga app, not a product of its own (Q181, answered 2026-12-09): the
base application does everything Plaza does, and Plaza replaces the sharing
screens of every face. People nearby on an open plaza, tags given person to
person instead of friending, and a page mapping tags to whole databases with a
right. The phone's Migos becomes Plaza; Migas moving in is Q194. Its book of
tags and grants is built and on the CLI (`voidhormiga-cli plaza`), and so is
the first enforcement of a right (a device holding less than share will not
pass a database on); its screens and its radio are not.

**Hormiga Server** is unchanged by the split: every flavour is a member like
any other device, so the relay in `plans/hormiga-server-design.md` serves them
with no per-app work.
