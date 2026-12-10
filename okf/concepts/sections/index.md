---
type: Index
title: Sections — the application's rooms
description: "The main sections over one core, and the documents they author: workspace shape, Builder, blocks and domains, Calendar, the GIS folder (Territory, the map on a phone, worlds, research, roadmap), and the phone."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-08-27T00:00:00Z
---

**One core, several rooms.** A section is a view over the same state document,
and the rule that keeps them honest is that sections never call each other —
they talk only through the dispatcher and the mantles
([workspace & sections](/concepts/sections/workspace-and-sections.md)). That
discipline is what makes the possible split into several applications cheap
rather than a rewrite ([application boundaries](/concepts/foundation/application-boundaries.md)).

- [Workspace & sections](/concepts/sections/workspace-and-sections.md) — the
  application's shape: Data / Builder / Antfarm / Territory as four sections
  over one core; the panels and windows overhaul; the widget-toolkit story.
- [Builder](/concepts/sections/builder.md) — the Q20 pivot (a data-bound
  Figma): components on a grid, Newsletter (HTML) vs Website (JS), live
  preview, bands, multi-page, authored navigation, a real theme; every gesture
  a `doc` verb.
- [Builder roadmap](/concepts/sections/builder-roadmap.md) — the do-list: every
  planned Builder feature with a ✅/🔨/⬜ status.
- [Blocks & domains](/concepts/sections/blocks-and-domains.md) — documents as
  block stacks (Node Blocks applied); query-backed blocks and `materialize`;
  renderer packs per (glyph × domain); themes; the website story and the
  dogfood target.
- [The connections view](/concepts/sections/connections.md) — the Data tab's
  force-directed picture of the links, **rebuilt 2026-11-05** to be bounded by
  what it shows: groups found from the links, opened one at a time, at most
  1,500 bodies, Barnes–Hut forces, and links leaving the loaded part counted.
- [Calendar](/concepts/sections/calendar.md) — dated runes on a time grid:
  3-day / week / month views styled by the map's rules engine; static and web
  exports; grounded in RFC 5545 (model) and FullCalendar (view vocabulary).
- [Calendar roadmap](/concepts/sections/calendar-roadmap.md) — the do-list: the
  **X-track** (the exchange — the iCalendar lens, conformance, time, import,
  subscriptions, two-way) added by the 2026-09-10 reframe of the calendar as a
  *hub* rather than a destination, plus the continuing C-track (the room).
- [GIS](/concepts/sections/gis/index.md) — **a folder since 2026-10-05**:
  everything spatial. The Territory section (the desktop map), the map on a
  phone, **worlds** (which ideas exist on any map and which only on Earth, so GPS
  never appears on a fantasy map), the research the map rests on, and its
  roadmap. The first step toward a separable GIS, taken in the OKF before the
  code.
- [The sibling apps](/concepts/sections/sibling-apps.md) — **opened
  2026-11-30.** Hormiga Calendar, Maps and Notes: the same application with
  three faces (one core, one dispatcher, one `.miga`), a flavour choosing the
  home screen, the screens and the bar. The desktop's are the full binary under
  three names; Android's are an APK each.
- [Hormiga Plaza](/concepts/sections/plaza.md) — **opened 2026-12-09.** The
  app for sharing: an open, local plaza of the people nearby (Bluetooth first,
  never the internet), tags given person to person instead of friending, and
  a page mapping tags to whole databases with a right (view, edit, share).
  Sharing then happens by itself, over a station, the LAN or Bluetooth, in
  that order. It is also the device's manager of databases. The book is built
  (`domain/plaza.hpp`, `voidhormiga-cli plaza`), and so is *view* as the author
  defined it: the sharer's book decides a joiner's right, and below share a
  device will not pass a database on. The radio, the giving moment,
  online-only view, the tunnel and post-quantum signatures are designed.
- [Hormiga Calendar's own layout](/concepts/sections/calendar-app.md) — **built
  2026-12-04.** A calendar's layout, not Hormiga's: a top bar (≡, the month, a
  search that finds a month, today, Tasks), a drawer of views (Schedule, Day,
  3 days, Week, Month, Year) and layers, Month on opening. Events as periods at
  any scale (`end_date`, C3b); a linear year view across years.
- [Hormiga Calendar on a desktop](/concepts/sections/calendar-desktop.md) —
  **built 2026-12-07.** The phone's Calendar translated for a mouse and a wide
  screen: a sidebar that stays, a toolbar, Tasks as a pane beside the calendar
  (drag a task onto a day or an hour), the phone's pages in a panel,
  press-and-drag to draw, move and stretch, Google Calendar's keys. The phone's
  `CalUi` underneath; its own cache of the same `.miga`, taking turns through
  the file.
- [Tasks](/concepts/sections/tasks.md) — **built 2026-12-03.** The Calendar
  doubles as a tasks app: on the calendar, a task and done are three switches on
  any entry; who may see it is the kind (`event`, or a private `task`).
- [Notes](/concepts/sections/notes.md) — **built 2026-11-30.** Notes as a
  workspace: `[[links]]` that are real edges kept in step with the text, daily
  notes beside their day, templates, to-dos; never public.
- [Hormiga Pagina](/concepts/sections/pagina.md) — **opened 2026-12-07,
  proposed.** The authoring front-end that replaces Notes: a normal document
  editor whose references are live nodes in the graph and whose document is a
  rune. The research pass (what the code does, and where the brief disagrees
  with it) and the proposed design; Q167–Q176 hold the decisions.
- [Hormiga on a phone](/concepts/sections/mobile.md) — **opened
  2026-09-22.** Which rooms exist on a phone, and in what form. The phone is a
  *member doing field work*, never the host or the composer. The Builder is
  answered by the query-backed block: you edit the data, and the documents
  follow. The phone is a third front-end over the same core, not a responsive
  desktop. Includes a gap analysis of what Void Maiz carries, has staged and
  lacks (accented keys, a Back button, platform intents), and Hormiga's own
  blocker: libsodium on Android.

# The one section documented elsewhere

**The Antfarm** is a section too, but its folder lives in
[platform](/concepts/platform/antfarm/index.md) rather than here, because it is a
section *of* the machine underneath: it is where backends are configured, and
it is the protocol layer the `.miga` bundle stores. The Antfarm's
user-interface story is here in
[workspace & sections](/concepts/sections/workspace-and-sections.md); what it
*is* is there.
