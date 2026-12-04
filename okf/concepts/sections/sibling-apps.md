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
| **Hormiga** (full) | Data | all ten | Data · Map · Calendar · Migos |
| **Hormiga Calendar** | Calendar | Calendar, Tasks, Notes, Migos, Migas, Settings, Profile | Calendar · Tasks · Notes · Migos |
| **Hormiga Maps** | Map | Map, Notes, Migos, Migas, Settings, Profile | Map · Migas · Migos |
| **Hormiga Notes** | Notes | Notes, Calendar, Tasks, Migos, Migas, Settings, Profile | Notes · Calendar · Migos |

Every flavour keeps **Migos** (sharing, LAN, members) and **Migas** (the
databases), so each app joins, shares and opens a `.miga` on its own. Calendar
and Notes keep each other: a day and its notes are one tap apart.

`src/phone/flavor.hpp` is the whole mechanism: `Flavor`, its keys
(`full|calendar|maps|notes`), its names, its screens, its bar and its home. The
gallery, Back, the bar and the bar-arranger read it. Each flavour keeps **its
own arranged bar** on a device (`app_settings` `app_nav`), so arranging the
Calendar's bar never rearranges Hormiga's.

# How each is built

- **Desktop.** `voidhormiga-calendar`, `-maps` and `-notes` are the full
  `voidhormiga` binary **copied under three names** (`hormiga_sibling_apps` in
  `CMakeLists.txt`); the flavour is read from the name it was started as, and
  `--app calendar|maps|notes|full` overrides it on any of them. A flavour starts
  in phone mode. (They were first written as three executables compiled with a
  define; that compiled the whole application four times for one string.)
- **Android.** One library per flavour (`HORMIGA_BUILD_FLAVORS=ON`, the
  `HORMIGA_APP_FLAVOR` define, `android/hormiga_android.cmake`), and
  `build_apk.ps1 -Flavor calendar|maps|notes` packages it as its own app —
  its own application id (`org.voidhormiga.calendar`, …), label and APK name,
  signed with the one release key, so all four install side by side (Q147,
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

**Notes** is furthest along: see [notes](/concepts/sections/notes.md) —
`[[links]]` that are real edges, daily notes, templates and to-dos, on the
desktop's Notes tab, the phone's Notes screen and the `note` verb alike.

**Calendar** doubles as a tasks app ([tasks](/concepts/sections/tasks.md),
2026-12-03): any entry can be a task, a task need not be on a day, and a
private task becomes the organization's event and back. It shows a day's notes
beside it and starts the day's note in one tap; still to come are calendar layers (a `calview` is already a stored query
with a name and rules, the natural layer; [Q145](/developer_questions.md)),
month and agenda views on the phone, reminders and notifications
([Q146](/developer_questions.md)), and sharing one layer with another device.

**Maps** is today the phone's map under its own name. Its work is drawing and
annotation — measured shapes, the layer list as the centre of the screen,
sharing a layer — and no navigation.

**Hormiga Server** is unchanged by the split: every flavour is a member like
any other device, so the relay in `plans/hormiga-server-design.md` serves them
with no per-app work.
