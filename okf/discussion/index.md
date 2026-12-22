---
type: Index
title: Discussion
description: The speculative part of the OKF, and intentionally so. After a mistake, why we think it happened and what might have prevented it, written as hypotheses that may turn out wrong. Not needed to start working.
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-11-04T00:00:00Z
---

# Discussion

Everything else in this OKF records what exists, and is kept short so an
agent can find out what is going on and start working. **This folder is
different, on purpose.** It holds reflection: why a thing went wrong, what
might have caught it sooner, and guesses about the next one. It is allowed to
be unnecessary, and allowed to be wrong.

**An agent starting work can skip it.** Nothing here is a requirement or a
design. When a hypothesis here proves true and changes how we work, the change
goes into a concept, a test or `CLAUDE.md`, and the entry links to it. The
entry itself stays as it was written.

## How an entry is written

- **One file per event**, named `<YYYY-MM-DD>-<topic>.md`, dated to when the
  mistake was found.
- **Short anyway.** A page or two: what happened (facts, linked to the
  [log](/log.md)), then the hypotheses, then what changed and what is still
  unknown.
- **Hypotheses are marked as hypotheses**, with what would show each one
  wrong, if anything would.
- **Never rewritten to look right later.** A later entry can answer an earlier
  one, and the earlier one gains a line that points to it.
- **The [public rule](/concepts/foundation/what-may-be-public.md) still
  applies.** A mistake found on somebody's database is written as a fact about
  Hormiga, with nothing that names the database or its people.

## Entries

- [2026-11-03 — the database that would not open](/discussion/2026-11-03-the-database-that-would-not-open.md):
  0.2.4 shipped as "the crash fix" and the stress database still exhausted
  memory. We measured the library's path, not the one the person uses.
- [2026-11-05 — the view nobody opened](/discussion/2026-11-05-the-view-nobody-opened.md):
  0.2.5 opened the stress database, and the connections view froze on it. We
  tested "opens", not "is usable". And a harness that counts frames was read
  as milliseconds.
- [2026-11-13 — the close that woke nothing](/discussion/2026-11-13-the-close-that-woke-nothing.md):
  the LAN beacon stopped by closing a socket, which wakes a blocked receive on
  Windows and not on Linux or Android. It shipped from 0.1, and hung 0.2.6's CI
  with no test named.
- [2026-11-14 — the button that pressed twice](/discussion/2026-11-14-the-button-that-pressed-twice.md):
  the map's canvas read a right press as a left one in every handler, so a
  right-click re-selected what it touched. Found when multi-selection needed
  its own menu.
- [2026-11-17 — the boundary that froze the inspector](/discussion/2026-11-17-the-boundary-that-froze-the-inspector.md):
  imported administrative boundaries froze 0.2.7's map Inspector at 900 ms a
  frame. Every polygon measure had been made on shapes of four to six corners,
  and the position writer's "~1 cm" was a comment, not a test.
- [2026-11-18 — the size nobody saw](/discussion/2026-11-18-the-size-nobody-saw.md):
  every fluid font size in the website's stylesheet was invalid CSS (no spaces
  around `+` inside `clamp`), so headings had rendered at the browser default
  since the first site. Found by screenshotting a template; every check before
  had read the output as text.
- [2026-12-03 — the peer we trusted to be polite](/discussion/2026-12-03-the-peer-we-trusted-to-be-polite.md):
  any handshaken peer could overflow a heap buffer, and a crafted `.miga` could
  write outside the working copy. Found by a swarm reading the code as a hostile
  tenant; every test before had spoken our own, polite protocol.
- [2026-12-04 — the focus that ate the tap](/discussion/2026-12-04-the-focus-that-ate-the-tap.md):
  in Calendar 0.5.1 a drawer focused every frame swallowed taps behind it, and a
  field a few pixels too wide turned row swipes into a sideways scroll. Found by
  touching, not looking, while building on top of them.
- [2026-12-05 — the arrows we fixed by reading](/discussion/2026-12-05-the-arrows-we-fixed-by-reading.md):
  the directory carousel's arrows were declared fixed from reading the script,
  and reported dead two weeks later. A browser that pressed them could not make
  them fail; the live preview's reload and arrows with nowhere to go are the
  suspects, both now handled.
- [2026-12-05 — the header that never stuck](/discussion/2026-12-05-the-header-that-never-stuck.md):
  since 0.1, one line meant to stop sideways scrolling made the body a scroll
  container, and every sticky header, section bar and facet bar scrolled away.
  Full-page screenshots cannot show it. Found by a pinned row that drew a blank
  screen, with three smaller misses of the same kind beside it.
- [2026-12-06 — what the harness could not feel](/discussion/2026-12-06-what-the-harness-could-not-feel.md):
  Save had to be pressed twice because the keyboard went down under the finger,
  and the harness had no keyboard; a sideways swipe came back after its fix and
  was not reproduced. The harness has a keyboard and a `probe` now.
- [2026-12-07 — the privacy we tested from one side](/discussion/2026-12-07-the-privacy-we-tested-from-one-side.md):
  members over Reticulum passed a test that listened for names, and a review
  that sent things found four holes: a replayed older announce, uncapped links
  on a copied tag, maps that grew, one stable destination. Three fixed.
- [2026-12-07 — the phone that never rested](/discussion/2026-12-07-the-phone-that-never-rested.md):
  a laptop could not find a phone sharing a database, and sharing drained the
  phone. Its shell drew every vsync, held the multicast lock in the background,
  and let the phone sleep while it was the one being looked for; Discover had
  nothing to offer but *Looking...*.
- [2026-12-08 — proofs bound to what never changes](/discussion/2026-12-08-proofs-bound-to-what-never-changes.md):
  a review before Hormiga Server faces the internet found a room proof that
  could be replayed for ever (a MAC over a code made from two public keys), a
  database that could name any file to write, a CLI `approve` that compared no
  code, and a monthly meter that could not see the month end. All fixed.
- [2026-12-10 — the phone inside the install folder](/discussion/2026-12-10-the-phone-inside-the-install-folder.md):
  Hormiga Maps and Notes from the Windows Start menu played a simulated phone
  in the version's install folder, a different person from Void Hormiga on the
  same computer. Found when Hormiga Plaza showed a stranger's pin. Fixed.
- [2026-12-10 — a release checked on Windows only](/discussion/2026-12-10-a-release-checked-on-windows-only.md):
  the 0.6.0 commit passed every local check and did not compile on Linux,
  macOS or Android: POSIX branches are never built on Windows. Found by CI
  and the APK build before the tag. Fixed.
- [2026-12-18 — the test nothing ran](/discussion/2026-12-18-the-test-nothing-ran.md):
  Pagina's model test shipped in 0.6.0 unregistered and not compiling; another
  session had seen it unregistered and said nothing. Fixed, and a lint now
  fails on any test source CMake does not name.
- [2026-12-18 — the release that lost its assets](/discussion/2026-12-18-the-release-that-lost-its-assets.md):
  0.5.5 and 0.6.0 went out with the Linux and macOS archives only; no Windows
  installer, no APK, no update feed, so every update check answered 404. Found
  by a release audit. A release check now fails on any missing asset.
- [2026-12-20 — the starting history nobody read](/discussion/2026-12-20-the-starting-history-nobody-read.md):
  from 2026-09-19 a joiner's sync history started empty: the older sync path
  read and deleted the host's history, and the network replica never looked
  for it, so a card deleted between the copy and the first sync came back.
  Found by the reliability end-to-end test. Fixed, and two tests now delete
  in that window.
- [2026-12-20 — the layering rule that never fired](/discussion/2026-12-20-the-layering-rule-that-never-fired.md):
  from 2026-09-24 the check that keeps the phone out of desktop panels could
  not fail: its patterns kept the include's quote, the path they were matched
  against had none. 0.7.0 shipped a phone screen including `ui/`. Found while
  adding a second one. Fixed; a new lint rule now gets one deliberate
  violation before it is trusted.
- [2026-12-21 — the tests that wrote into the person's own list](/discussion/2026-12-21-the-tests-that-wrote-into-the-persons-list.md):
  `hormiga_store_check` opened its test databases through the app's own path
  and added them to the person's list of databases, on every run, in every
  build folder: the tests sandboxed the profile and nothing else. Found when
  a scratch profile still listed the author's databases. Every test now gets
  a whole per-user sandbox.
- [2026-12-22 — the websites filed as newsletters](/discussion/2026-12-22-the-websites-filed-as-newsletters.md):
  the Antfarm decided a document's kind from a `document` rune only its
  showcase ever wrote, so every website made from a template was a newsletter
  to it; and applying a template was a GUI method the agent recipe told agents
  to replay from the source. Found making Pagina a website builder. A document
  with pages is a website now, and `site new --template` exists.
