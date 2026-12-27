---
type: Questions
title: Developer questions
description: Open decisions for the author, each with a lean. The eight founding questions were answered 2026-07-16; three new ones opened by those answers.
tags: [status:current, audience:dev, confidence:asserted]
timestamp: 2026-12-22T00:00:00Z
---

Open decisions, with leans so a non-answer has a sensible default. Answers
fold into concepts and clear from here.

# Open

*Q214–Q215 opened 2026-12-24, with the map as a drafting table
([drafting](/concepts/sections/gis/drafting.md)).*

- **Q214 — where the box's tolerance lives.** It is a `config` value in the
  database (`view.map.select_tolerance`), like the map's open canvas and
  camera, so everyone who opens that database starts with the same catch. How
  much a box catches is more a person's hand than the organization's drawing.
  **Lean: move it to this device's settings** (`app_settings`) once a second
  person says the shared one surprised them; until then it stays beside the
  other view settings, where an agent can set it too.

- **Q215 — Delete on a marker.** On the map, Delete removes selected shapes
  and pictures only. A marker is a contact, an event or a place that lives
  beyond the map, so deleting it from a key press would remove far more than
  what is drawn. **Lean: Delete takes a marker off the map** (clears its
  position in this layer's channel, as the marker menu's "Remove from map" does), never the
  rune; the rune is deleted where it is edited.

*Q211–Q213 opened 2026-12-22, with Pagina as a website builder and the
`miga` readers for agents ([the builder](/concepts/website/builder-for-everyone.md),
[agents and databases](/concepts/foundation/agents-and-databases.md)).*

- **Q211 — several websites on one domain?** Every website renders into
  `site/` and mounts at `/`, so a domain serves one website: Preview hands the
  local domain to the site being previewed, and Publish refuses a web domain
  that already publishes another site. An organization with a main site and an
  event microsite needs two web domains (two repositories) today. **Lean: keep
  one website per domain**, and let a second site mount under a path
  (`/festival/`) once the renderer can write a site into a subfolder with its
  links relative to it; a custom name per site is what most organizations want
  anyway.

- **Q212 — log what an agent reads?** The session log records changes; the
  `miga` readers and `plaza search` read without a session and leave no trace
  but their index. A person cannot later ask "what did the agent look at?".
  **Lean: yes, a line per read in a per-user log beside the indexes** (which
  database, which section or card, which classes were revealed, never the
  values), shown on the database's screen in the app; reads with `--reveal`
  first, since those are the ones a person would ask about.

- **Q213 — forms on a website.** A visitor cannot send anything back: a
  submission is a proposed command transcript (web platform §4) that needs a
  host to receive it, and the publication plane never writes back. Every
  website builder has a contact form. **Lean: a `form` block whose submissions
  go to an inbox the organization already has** (an email address through the
  mail domain when it is built, or a station that holds them for the next
  member who connects), never a third-party form service by default; until
  then a `link` block to an outside form, said plainly in the builder.

*Q202–Q209 opened 2026-12-20 from the author's fourteen points on Plaza as
the centre; the brainstorm behind them is `plans/plaza-square-brainstorm-2026-12-20.md`
(local). Q202–Q204 were answered the same day and Q205 and Q209 adopted as
leaned; all five are folded into [plaza](/concepts/sections/plaza.md) §3 and §8.*

- **Q210 — rotate the plaza's session id while the app is open?** The beacon's
  session id lasts one opening of the app (plaza §3), so a listener can follow a
  phone for as long as it is open: the 2026-12-09 red team's finding, for that
  span. Rotating it every few minutes would cut the trail, but every figure would
  vanish and reappear as a stranger at each turn, and the square's smoothing
  would start over. **Lean: keep one id per opening for now**, since there is no
  ghost mode and a person on the plaza is visible by choice; rotate when silent
  recognition between people who know each other (plaza §3, 2026-12-09) is built,
  because then a turn need not lose anyone.

- **Q206 — one person, several devices, without copying the person.** The
  author: no more "share user"; give several devices the same capabilities.
  **Lean: each device keeps its own key; my phone links my laptop face to face
  and signs "this pin acts for me" (ML-DSA), revocable.** Tag keys then need a
  secret of their own shared only among my linked devices, because they are
  derived from the one seed today (plaza §6). Not in the next release.

- **Q207 — a class of UI commands.** **Lean: in Void Maiz**, grown from the
  config tier it already has (`view.*`): `ui go plaza`, `ui open card <id>`,
  logged and scriptable for the CLI and the phone harness, never in the
  document, never synced or undone. If a second device should see it, it is a
  model command.

- **Q208 — what networking still sits in Void Maiz.** **Lean: move the
  Android radio Java (`MaizRadio.java`) and `http.hpp` to Void Hammer**, Maiz
  forwarding as it did in October; `update.hpp` stays (an application behaviour
  that uses http), `presence.hpp` and `netview.hpp` stay (how networking
  looks), and `location.hpp` may follow positioning to Void Buzz later.

- **Q196 — should CI build the Windows installer and the APKs?** (Opened
  2026-12-18, [distribution](/concepts/platform/distribution.md) §4b.) 0.5.5
  and 0.6.0 shipped with only what the runner builds (the Linux and macOS
  archives): the installer and the APKs are made by hand, and both releases
  went out without them, and without the update feed, so every installed copy's
  update check fails. `tools/check_release.py` now says so before anyone
  announces a release, but it cannot make the missing assets. **Lean: yes.** A
  Windows leg that runs `mago stage` and `makensis`, and an Android leg that
  runs `build_apk.ps1` for all six apps, with the signing key as a repository
  secret; the feed made last, from the runner's own assets. Two things only the
  author can give: the Android signing key as a secret (it never enters the
  repository), and a token with workflow scope to push the workflow. Until
  then, the hand-made order in distribution §4b, ending with the check.

- **Q183 — who sees a gift?** (Opened 2026-12-09, plaza §4.) **Lean: the
  receiver sees the giver's label** (the author's own flow: "Mark sees he was
  bestowed 'trusted'"), the colour and the giver's card; **nobody else sees
  anything, not even a count**, and a gift never touches the open plaza. A giver
  who wants a label kept from the person can call it something neutral. What
  the label says is the giver's choice.

- **Q185 — a database with several sharers.** (Opened 2026-12-09, plaza §5.)
  Each sharer's book governs what that sharer gives, so a club with three
  admins opens its database to the union of three books. **Lean: accept the
  union, and show it.** The transfer page lists, per database, everyone it is
  open to through *any* member's grants that this device knows of. Putting
  policy inside the database is the alternative, and Plaza's first rule is
  that a database never learns who tagged whom.

- **Q186 — the book on a person's other devices.** (Opened 2026-12-09, plaza
  §6.) Tag keys already agree across a person's devices (they derive from the
  X-Wing seed, and the profile moves whole). The book does not follow yet.
  **Lean: the book becomes a replica that only the person's own devices
  share**, synced like any database under a room key only they hold, so a gift
  made on the phone shows on the laptop. Until then a book is one device's.

- **Q188 — the book names databases by file name.** (Opened 2026-12-09.) Two
  databases called `notes.miga` in different folders are one name to the book.
  `voidhormiga-cli plaza databases` shows them as two rows with the same name.
  **Lean: a grant names a database by its id (its keyring's name) once it has
  one, and by file name only until then.** The page shows names and stores
  ids. Not built: the book takes names today. Found again the same day: a
  database opened from a state file is sent as `<stem>.miga`, so a grant
  must name it that way (`tests/plaza_join_e2e.sh`).

- **Q180 — the members who joined before protocol 3 have no post-quantum pin.**
  (Opened 2026-12-08.) A member row names an X25519 key, and since the ruling
  that elliptic curves may fall that is a name, not a proof. Rows written by a
  join since protocol 3 carry `kem`, the X-Wing key the joiner proved, and a
  link that proves another is refused. Older rows have none, and are admitted
  as before, by the room proof. **Lean: pin on first proof.** The first protocol-3
  link from a row's key writes the key it proved into the row (through the
  dispatcher, like any registry change, and logged), and from then on only that
  key is admitted. The window is one link, and an attacker who wins it needs
  the room key as well. The alternative, every member joining again, is
  certain and costs every organization an afternoon. Not built: today such a row
  stays unpinned until the member joins again.

- **Q163 — which public Reticulum entry points does Hormiga offer, and who runs
  ours?** (Opened 2026-12-07.) A device with no open port joins Reticulum by
  dialing out to an entry point; the community runs public ones, and any station
  with an open port can be one (`plans/reticulum-everywhere-2026-12-07.md`).
  **Lean: no entry point is used silently. The server wizard and the app's
  network page offer a short list (the ones Reticulum's own manual names, plus
  the organization's own stations) and a person chooses; the author's station
  becomes the family's first entry point once its port is open.**

- **Q164 — how much does a station carry for others by default?** (Opened
  2026-12-07.) A transport node forwards sealed packets for every Reticulum
  application, which helps the whole network and costs bandwidth. **Lean:
  routing for local devices (the building's Wi-Fi and radios) is on; being an
  entry point for the internet is off until a person turns it on, and then
  capped (1 Mbit/s and 50 GB a month to start, both shown and editable). A
  station's own databases are never throttled by the transit cap.**

- **Q165 — a storage budget for every Hormiga application?** (Opened
  2026-12-07.) The author: *"maybe all hormiga applications should have limits
  for storage usage?"*, with an offline local copy always kept, as much as the
  device can or wants to hold. **Lean: yes, one budget per device in the
  profile, split per database; the database's own document always stays local;
  large blobs (pictures, media) may be evicted only when another member or a
  server is known to hold them, and are fetched back on demand.**

- **Q166 — does a server's Reticulum destination travel in the database?**
  (Opened 2026-12-07.) On Reticulum a station is reached by its destination hash,
  not an address, so it can be part of the database (the author: *"a database can
  have a server profile on it"*). **Lean: yes, as the server's member profile,
  after the public-safe announce (R2) is in; no address is ever stored in the
  database, and a station's own entry points stay in its device settings.**

- **Q167 — where does a Pagina document live?** (Opened 2026-12-07,
  [pagina](/concepts/sections/pagina.md).) A Builder document is a mantle of its
  own, and a link lives inside one mantle, so a chip in a document mantle cannot
  be an ordinary edge to a contact in the data mantle. **Lean: a Pagina document
  is a `pagina` rune in the data mantle with `para` runes beside it (`page` is
  taken by the website's page glyph), as notes and
  canvases already are (Q106);** `para` is withheld like a note and listed under
  its document, never on its own. Websites and newsletters stay Builder
  documents (Q176). Costs: paragraph runes count against the data mantle, so the
  Data tab, Connections and the sync must group them by document.

- **Q168 — Pagina's flavour key, binary and Android id.** (Opened 2026-12-07.)
  Pagina replaces Notes, whose key `notes` is saved in every device's bar and
  whose application id `org.voidhormiga.notes` Q147 kept. **Lean: a new key
  `pagina`, with `notes` read as its alias so a saved bar and `--app notes` keep
  working; `voidhormiga-pagina` on the desktop; a new id
  `org.voidhormiga.pagina`, and the Notes APK retired once Pagina reads notes.**
  Unlike every other flavour, Pagina on the desktop is not a phone (§1 of the
  concept): `--phone` gives its phone screens. **Partly built 2026-12-18**, when
  the author asked for Pagina as a releasable app (an AppImage, an `.exe`, an
  APK): the key `pagina`, `voidhormiga-pagina`, `org.voidhormiga.pagina` and the
  desktop that is not a phone. Still open: `notes` as its alias and retiring
  the Notes APK, which wait for Pagina to read notes (Q169).

- **Q169 — does Pagina reverse "a note is markdown in one field"?** (Opened
  2026-12-07.) The notes brainstorm (2026-11-24) settled that a note's richness
  is markdown inside its `text`, read and never stored twice; the Pagina brief
  rules out prose stored as Markdown. **Lean: yes, for documents: a `pagina` is
  paragraph runes with `runs`. Existing notes stay readable as they are; Pagina
  opens a note read-only and converts it to a `pagina` on its first edit (one batch,
  the note's name kept, its `mentions` edges carried, as `tasks::convert`
  rebuilds a rune).** Daily notes become documents with a date; `note` verbs keep
  working on what is still a note.

- **Q170 — what is a "hidden" tag?** (Opened 2026-12-07.) The brief expects a
  document to give mostly hidden tags; Hormiga has none, and on 2026-09-13 the
  author ruled that hiding colon tags was backwards because it hid clearance.
  **Lean: a declared fifth tag kind, Context, for the namespace `ctx:`: shown
  folded and dimmed in tag editors (*"3 context tags"*), not counted by the
  recommender, left out of a phone's pills, searchable like any tag, and never
  applied to `clearance:` or any other namespace.** Shown quietly, never
  invisible.

- **Q171 — how fine is the merge for prose?** (Opened 2026-12-07.) Palabra
  merges per field, so two people typing in one field conflict; it also has a
  Fugue sequence CRDT, but nothing in Hormiga or the dispatcher writes "insert
  at index" into a field. **Lean: v1 merges at the paragraph (one rune each,
  ordered by a fractional key), so people writing different paragraphs never
  conflict, and a same-paragraph collision shows both versions to pick from in
  the document (read through `conflicts()`, since `flatten` alone silently keeps
  one). Ask Void Core and Void Palabra for a sequence field writable
  through the dispatcher, so `runs` can merge by character (with marks, as
  Peritext does) in v2.**

- **Q172 — roles as edges, and who a task is for.** (Opened 2026-12-07.) The
  brief has a meeting give a chair `role:chair`; a tag on the contact would
  outlive the meeting and make them a chair of everything. Tasks have no
  assignee. **Lean: chair, attendee, note-taker and the event are edges from the
  document (`chair`, `attendee`, `note_taker`, `documents`); a task is assigned by
  an `assignee` edge to a contact and linked `assigned_in` from the document. What a
  document gives by tag is context (`project:`, `ctx:`), by role.**

- **Q173 — the editing surface.** (Opened 2026-12-07.) Dear ImGui has no
  rich-text editor; `maiz::CodeEditor` owns its layout so widgets sit inside
  text, but it is a code editor, and only regular font faces are vendored.
  **Lean: a prose editor component in Void Maiz beside `code.hpp`, built in that
  repository (allowed): proportional wrapped text, sizes and marks, a caret and
  selection across paragraphs, IME through the existing text-input platform,
  chips drawn by the same `kind -> renderer` binding; vendor Lato Bold, Italic
  and Bold Italic (OFL) for it.** Accessibility is Q154's problem and grows
  here: a document editor a screen reader cannot read is a real gap.

- **Q174 — how far does the user graph go in v1?** (Opened 2026-12-07.) The
  author wants it used everywhere; Hormiga uses it nowhere. **Lean: one use:
  Pagina's `[[` picker ranks matches by coherence with the runes the open
  document references, from a frame per open document, in memory, on this
  device, never compiled or synced (Q20 upstream is undecided).** Tag
  suggestions stay data co-occurrence, which is what they describe. Compiling a
  meeting's frame into "who works with whom" waits for Q20.

- **Q175 — what is a PDF?** (Opened 2026-12-07.) Hormiga has no PDF writer and
  no print stylesheet. **Lean: v1 "print" is a static HTML snapshot with a print
  stylesheet, opened in the browser to print or save as PDF; a native PDF
  writer is a later, separate choice (a vendored single-file writer, rule 5).**

- **Q176 — do Pagina's website and newsletter templates make a new kind of
  document?** (Opened 2026-12-07.) **Lean: no. They are the Builder's documents
  (mantles); Pagina lists them, previews them, and converts a document into one
  (upward) or one into a document (downward, marked lossy). Editing their sections
  in Pagina's writing surface, rather than the Builder's canvas, is phase two.**
  A chip carried into a website is rendered in the `web` modality at each
  render, so it stays as live as the published site.

- **Q178 — should the full Hormiga take turns through the `.miga` too?**
  (Opened 2026-12-07, with the desktop Calendar,
  [calendar-desktop](/concepts/sections/calendar-desktop.md).) Hormiga Calendar
  on a desktop works in a cache of its own and takes turns with other apps
  through the file: it writes its changes into the `.miga` when it leaves the
  front, and reads or merges the file when it comes back. The full Hormiga
  still reads the file only at start and on Open, and writes it on Ctrl+S and
  on close, so with both open side by side the Calendar sees Hormiga's changes
  only after a save there, and Hormiga sees the Calendar's only on reopening.
  **Lean: yes, the same two steps (on focus lost, save if this copy changed and
  the file did not; on focus gained, `resumed()`), behind a setting that
  defaults on; it is a change to the full app's saving, so it waits for the
  author.**


- **Q162 — several `.miga` open at once, as layers?** (Opened 2026-12-06.) The
  author foresees *"using multiple miga files at the same time, and more or less
  organizing them with layers"*: importing other people's calendars, sharing
  one, not showing some, keeping some secret, adding and removing people —
  *"for now ... make sure to have hormiga server function properly with this."*
  Today a Calendar layer is a filter inside the one open database (Q145).
  **Lean: one `.miga` is one sharing boundary, and a layer may be a whole
  database.** A database is already its own room (its own key, members and
  replicas; `plans/hormiga-server-design.md`), so
  "share this calendar with these people" is that database's membership, "remove
  someone" is its member removal and key rotation (Q80), "secret" is a database
  nobody else is a member of, and "not shown" stays this device's hidden set.
  The Calendar would keep several databases open side by side, drawing each
  one's ranges into one view (never merged into one scene: by the
  [infinite-dataset premise](/concepts/foundation/index.md) each is asked for
  its own range), and **every change still goes to one database's dispatcher**,
  the one its thing lives in; a new thing goes into the selected layer's
  database. **For Hormiga Server this means: one device in many rooms at once,
  rooms that know nothing of each other, and nothing on the server that says
  which rooms one person reads together** (that grouping is the device's, like
  the hidden set). Not built; the folder browser (`phone_folders.cpp`) is where
  "open another calendar beside this one" would start.

- **Q159 — a vector animation format (Lottie) for websites?** (Opened
  2026-12-05.) A design client listed animated illustrations; the store wants
  "visuals". A Lottie player is a vendored script of roughly a quarter of a
  megabyte that would load with any page holding one animation. Hormiga can
  already layer SVG cut-outs that float, sway and react (`band_layout stack`,
  [motion](/concepts/website/motion.md)) and publishes animated GIF and WebP.
  **Lean: not yet. Revisit when a client arrives with Lottie files of their
  own; then vendor one player, loaded only by a page that uses it, with the
  first frame as a still for reduced motion.**

- **Q160 — variable fonts?** (Opened 2026-12-05.) The embedded families are
  static weights. Variable versions would make `weight-wave` and a
  scroll-driven weight smooth instead of stepped, and could replace several
  weight files with one. **Lean: yes for Inter, if the variable file is no
  larger than the static weights it replaces; checked by size before it
  ships.**

- **Q161 — smooth (inertial) scrolling?** (Opened 2026-12-05.) Studio sites
  often replace the browser's scroll with a script that eases it. **Lean: no.
  It fights a visitor's own settings, keyboards and screen readers, and every
  effect built on 2026-12-05 works with native scroll. Pinned rows and
  parallax already read the real scroll position.**

- **Q148 — may a station hold the database?** (Opened 2026-12-03.) A client
  wants the website *and* the `.miga` on one Ubuntu Server machine, with
  members in different states collaborating through it. That is Q43 asked by a
  real deployment. The dumb relay cannot be built yet (it needs Palabra to
  exchange sealed batches asynchronously); a joined member that never sleeps
  and has an address can, from what exists. **Lean: yes, as an explicit
  per-station choice recorded at setup, with private runes and vault secrets
  still never reaching it, and the member-facing surface (address, invite,
  publish upload) kept identical so relay mode can replace it later without a
  migration.** Review and setup design:
  `plans/hormiga-server-station-review-2026-12-03.md`. **Refined later the
  same day** by the threat model (`plans/internet-and-trust-2026-12-03.md` §5):
  **host mode only on a station an organization runs for itself; a station
  shared by several organizations seeds blind**, because root cannot be
  contained in software. The 2026-09-19 "Palabra frames on the LAN only"
  decision is not extended to stations until this is answered.

- **Q151 — how does a blind seeder forget?** (Opened 2026-12-03.) It cannot
  read which sealed deltas a members' checkpoint covers. **Lean (revised
  2026-12-04 on Palabra's reply): a checkpoint lists the addresses it
  supersedes, with a fingerprint the seeder can verify, and the seeder drops
  them after a grace period.** Addresses are hashes of sealed bytes, so they are
  scattered and no "range" exists to name. The list leaks that a checkpoint
  happened and how many objects it replaced, never what they were.

- **Q152 — who reviews handshake v2 before it ships?** (Opened 2026-12-03.)
  Ephemeral X25519 + ephemeral and long-term X-Wing + a committed short code is
  built only from libsodium calls, but a handshake is the one place where
  "never hand-roll" is at risk. **Lean: follow a published pattern (PQNoise or
  KEMTLS) exactly, write it up, and ask for outside review before it ships.
  The join seal (Q150) and room key rotation (Q80) do not wait for it.**
  **2026-12-08: built as protocol 3, still unreviewed.** It is no longer "v2":
  the ruling that elliptic curves are padding made X-Wing carry the
  authentication too, KEMTLS-style (Schwabe, Stebila and Wiggers, 2020), with
  an ephemeral X-Wing key for forward secrecy, a static X25519 DH as padding,
  and a MANA-IV commitment for the short code. Its description is in
  `src/sync/peer.cpp` and [security](/concepts/platform/security.md) §4a; a
  reviewer starts there. Its tests check what it refuses; a test is not a
  proof.

- **Q153 — may an organization's own station face the internet before Palabra
  signs deltas?** (Opened 2026-12-03.) Without signed deltas, any member can
  claim to be any other (the room proof is a MAC under the shared key). **Lean:
  yes for a station one organization runs for itself, once the minimum in
  `plans/internet-and-trust-2026-12-03.md` §5 is in; no for shared stations.**

- **Q158 — whom does a station let in?** (Opened 2026-12-05.) The members
  registry is per device and does not travel: a member who joined through
  another member is in that member's copy and not in the station's. A station
  that admitted only its own copy's fingerprints would refuse them all.
  **Lean, and the built default (`admit room`): a station admits any device
  that proves it holds the room key and is not marked left in the station's
  copy, and logs the ones its copy does not know.** That is no wider than
  today's real boundary, since the room key is what admits a device, and a
  removed member keeps it until rotation (Q80). `server set tenant.<t>.admit
  registry` restores the strict rule. The real answer is a registry that
  travels, signed, which waits on Palabra's trust model
  ([station](/concepts/platform/station.md)).

- **Q154 — what should the sibling apps' screens be drawn with?** (Opened
  2026-12-04, the author: *"you don't have to use maiz as the mobile backend ...
  internally in the code, it is hormiga, but the appearance could be with dart,
  kotlin, or flutter."*) The new Calendar layout is built on Void Maiz (Dear
  ImGui), with everything that is arithmetic pure (`domain/timeline.hpp`) so
  another front-end would reuse it. The choices, researched 2026-12-04:
  **(A) stay on Void Maiz** — one codebase for Windows, Linux and Android, no new
  dependency (ground rule 5), and the complaint was the layout, which is now a
  calendar's; but Dear ImGui says outright that it does not do accessibility,
  so **a screen reader (TalkBack) hears nothing**, and right-to-left text is
  not supported. Bridges through AccessKit exist (late 2026) but are young.
  **(B) Flutter over a C interface to Hormiga's core** (`dart:ffi` calls C
  directly, one binding for Android, iOS and desktop) — accessibility and iOS
  come with it; it brings a framework, Gradle and a package manager (against
  rule 5), and the full desktop Hormiga stays on Maiz, so two UIs.
  **(C) Android's own views in Java, platform SDK only** — no AndroidX, no
  Gradle (our APK is already built with aapt2 and d8 by hand), accessible and
  native, no new dependency; Android only, so iOS would need its own.
  **(D) Slint** — a C++ declarative toolkit that reaches Android from C++ since
  2026 and has a royalty-free licence for apps; needs a Rust toolchain to build,
  and its Android screen-reader support is unclear. **All of B, C and D first
  need the same thing: a C interface over Hormiga's model** (open a `.miga`,
  query, dispatch a command, run sync), which today is tangled with Maiz's
  scene. **Lean: stay on Maiz for now; build that C interface next, because it
  costs nothing to keep and makes any of B–D a pilot on the Calendar alone;
  decide after the author has used the new Calendar on the phone.** If
  screen-reader support is required for the organizations Hormiga serves, the
  lean moves to (C) for Android first.

- **Q155 — how should a task show what a rethink changed? Answered
  2026-12-04 by the author's examples** ("get groceries" evolving into a grocery
  list; "make a song" split, a part dropped, more added): *"we still track how
  things went, and how they evolved over time."* Built as a `history` field on
  the task, one line per moment, written by the batch that makes the change, and
  an **Evolve** screen that shows it merged with its parts'
  ([tasks](/concepts/sections/tasks.md)). Not the journal: it is per device and
  compacted, and reading one task's past from it reads everyone's. Allomone
  rules over the history ("rethinking for two weeks: split it?") stay open.

- **Q156 — how does an Android app reach a folder the person chose?** (Opened
  2026-12-04, built as leaned.) The author wants every app to *"save to folder"*
  and open the same `.miga` there. Android offers two doors: the **Storage
  Access Framework** (a folder picked in the system's picker, reached through
  content URIs — no file paths, so SQLite and our `.miga` code cannot use it
  without copying, and the picker's result needs Java in Void Maiz's activity,
  which holds another client's unreleased work), or **all-files access**
  (`MANAGE_EXTERNAL_STORAGE`, granted by the person in a system switch, after
  which `/storage/emulated/0/...` are ordinary paths). **Lean, built: all-files
  access**, asked for from Databases with the system's own switch (a JNI call in
  Hormiga's Android shell, no Java), because the APKs are installed from GitHub
  and the folder model is exactly ordinary paths. Google Play allows that
  permission only for file managers and the like; if Hormiga ever ships there,
  the SAF route (a Void Maiz message) is the answer.

- **Q157 — what of the profile do the apps share through the folder?** (Opened
  2026-12-04, built as leaned.) The author: *"use the same profile across all the
  applications."* **Lean, built: the person (name, colour, picture), never the
  keys.** A secret key in a folder any app with file access can read is a
  credential on a shelf; and each app being its own member is what lets two apps
  on one phone sync. If the author wants one identity across apps, that is a
  sealed key file (the vault primitive), not a copied one.

- **Q149 — one-time invites instead of approval + short code?** (Opened
  2026-12-03.) A member who is never in the room as an admin cannot join
  today. **Lean: an admin-made invite, single use, expiring, stored only as a
  hash in the members registry, carrying the station's fingerprint; the member
  list says "joined by invite". It relaxes the short code into a bearer secret
  sent out of band, which is why it is a question.**

- **Q142 — credentials inside the `.miga`: what unseals them?** (Opened
  2026-11-18 by a field report, relayed by the author.) The author: *"keys
  should be in the miga file though? that's the point? ... the whole point is i
  would be able to easily share the miga file with others and they also have
  access to things, such as keys and credentials."* 0.4.0 made the credentials
  vault a per-user keepsake (Void Rancho's authority rule 6), which contradicts
  the 2026-07-22 Antfarm design ("the `.miga` saves the node topology **and its
  encrypted credentials**") and three interface strings that still say a vault
  key "travels with the .miga". The ask: the `.miga` carries every key node's
  value, sealed, in a table of its own; opening it puts them in the person's
  vault; the bundle wins on a difference; and a "Save a copy without
  credentials" for a file leaving the organization. **The decision is the
  seal**: (a) none, so anyone holding the file can publish the site, and every
  backup and attachment is a live token; (b) **a passphrase for the
  database's keys** (Argon2id + XChaCha20, already in `platform/vault.cpp`),
  told out of band, asked once and then kept in the person's vault; (c) sealed
  to the database's room key, so members who joined open it with no prompt but
  a file emailed to someone new stays sealed. **Lean (the report's, and
  ours): (b) now, (c) once joining is how people normally arrive**, with
  Void Verguenza's per-member vault replacing both later
  ([keys](/concepts/platform/antfarm/v2/keys.md)). Q93 ("which members receive
  key values") then becomes "who is told the passphrase". **Not built:** until
  the author picks, the three interface strings should say what is true.

- **Q143 — the moving pictures in `demo-assets/gifs/`: commit them?** (Opened
  2026-11-18.) The author added six GIFs and animated WebPs so the cat sites
  "have more life". `.gitignore` ships `demo-assets/` on purpose, so they would
  be committed and go into every installer (about 12 MB). Their source and
  license are not recorded, and at least one filename looks like it came from
  a social-media upload. CLAUDE.md rule 5 vendors third-party pieces *with
  their licenses*, and the cat photos' source is written down in the cat
  dataset page. **Lean: leave them untracked** (the cat sites skip a missing
  file and say so) **until each has a known license**, then commit them with a
  line on the cat dataset page, or replace them with animations made for
  Hormiga. **Left untracked on 2026-11-18.**

- **Q138 — the mouse wheel on a canvas: zoom, or pan?** (Opened 2026-11-17,
  [conventions](/concepts/platform/conventions.md).) The author: *"to pan over
  a canvas like area, you should be able to use the mouse wheel."* Every canvas
  today zooms on the wheel (the map, as web maps do; the node canvases; the
  connections view) and now pans on a **middle-button drag** everywhere, which
  may be what was meant. Design tools (Figma, Miro) instead **scroll to pan and
  Ctrl+wheel (or a pinch) to zoom**. **Lean: keep wheel = zoom on the map**
  (what every map does) **and make it a setting for the node canvases**, wheel
  pans and Ctrl+wheel zooms there if the author wants the design-tool feel.
  **What would change it:** the author meant the wheel itself, everywhere.

- **Q139 — scripts that change data: plans.** (Opened 2026-11-17,
  [the application as a program](/concepts/platform/app-as-program.md) §5;
  refines Q135.) The author: *"it's scary to use allomone to actually transform
  or modify data ... its seeming like that's something we're gonna need to
  figure out now."* **Lean: Allomone gains a *plan* kind**: rules whose effects
  are commands, derived like any rule (so the dry run is free), shown before
  they apply, scoped to what they declare they write, budgeted, applied as one
  batch with one undo and attributed to the script, carrying their own tests,
  never feeding each other until the effect graph allows it, never writing
  scripts. Built in Void Allomone (rule 4), adopted here by phase 3.

- **Q140 — screens on the phone: by rule, or a second layout?** (Opened
  2026-11-17, app-as-program §3.) **Lean: by rule.** Components are meanings
  (a list, a form, an input, a button), each with a phone renderer; a screen's
  rows become the phone's order and a list with its form becomes a list that
  opens a sheet. A screen may hint (`phone.order`, `phone.hide`), never carry a
  second layout, and a new component kind is accepted only with both renderers.

- **Q141 — view scripts: a component's state from Allomone.** (Opened
  2026-11-17, app-as-program §4.) Derive-only, so safe now: visible, enabled,
  label, and a list's members as an Allomone condition instead of a search
  string. **Lean: yes, as phase 2**, once Allomone can name the host's context
  (`screen`, `selected`, `input`).

- **Q135 — a workflow step that changes the database: Allomone, or beside
  it?** (Opened 2026-11-14, issue #3,
  [capabilities](/concepts/platform/antfarm/capabilities.md) "Issue #3".) A
  client's workflow needs "when a scanned item matches, create a product" and
  "print this label" from data in the `.miga`. Allomone is **derive-only on
  purpose**: its merge laws, its refusal of fixpoints and its place beside
  Palabra and Rancho all rest on it never writing (Void Rancho's *the algebra*
  §12 found the same). **Lean: keep Allomone derive-only, and let it
  *propose*.** A script derives a proposal ("create product 0123 with these
  fields", "print a label for 0123"), shown to a person and applied by a button,
  or applied by an Antfarm run as one batch with one undo. Allomone's own
  principle is *propose, do not generate*; the mutation stays a dispatcher
  command a person or a run is accountable for (rule 3). A call by capability id
  from a script is then a proposal of a call. **What would change the lean:** a
  workflow that must act with no person present and no run to attach it to.
  *2026-11-17:* the author asked that changing data with Allomone be worked out
  now. The proposal becomes a **plan** (Q139): the same lean, made concrete.

- **Q133 — a path through an area: to its centre, or to its edge?** (Opened
  2026-11-14, [generation](/concepts/sections/gis/generation.md).) A path's stop
  that is a shape is reached at the shape's centre today. For a route that
  visits a neighbourhood, the centre is a fair stand-in; for a large park or a
  building's outline, the nearest point of its edge (or its entrance, if one is
  ever marked) is where a person arrives. **Lean: the centre for now** (simple,
  the same every time, and a person can drag the path's point); the edge as an
  option once paths follow streets, where "the nearest street to the area" is
  the real question.

- **Q134 — should a generated shape follow its seeds when they move?** (Opened
  2026-11-14.) A generated shape keeps its recipe (links to its seeds), and
  *Regenerate* rebuilds it on request. It could instead rebuild by itself
  whenever a seed moves. **Lean: on request, with a mark when it is out of
  date.** A shape someone has adjusted by hand would be silently overwritten by
  a live rebuild, and a rebuild on the ground can be long (a bar every time a
  marker is nudged). The mark (the shape drawn as stale when a seed has moved
  since it was made) needs the seeds' positions at making time, which the
  recipe does not keep yet.

- **Q129 — what is the unit a device holds: a cluster as a mantle, or a cluster
  loaded out of one?** (Opened 2026-10-25, from the author's "smaller and smaller
  clusters", see [clusters](/concepts/platform/clusters.md).) Leiden hierarchies
  are built and measured, but a device still holds and projects the whole data
  mantle. There are two seams:
  - **clusters as mantles**, composed into one view through Void Core's mantle
    composition. Each edit then costs the cluster's mantle, and this works today
    with what Core has, but the cut becomes part of the data, and moving a rune
    to another cluster becomes a move between mantles;
  - **one mantle, loaded by cluster**, which needs Core to export and load by a
    tag. The cut stays a view, and nothing in the data changes when the
    clustering does.

  **Lean: one mantle, loaded by cluster.** A clustering is an opinion about the
  links, and it changes with every new contact, so it should not be written
  into where a rune lives. Ask Void Core for the seam, show the overview
  (clusters as nodes, Elmqvist & Fekete) in Void Maiz first, and use the
  `c1:`/`c2:` tags until then.

- **Q130 — strip Void Core's `_baseline` from the files Hormiga writes?**
  (Opened 2026-10-25.) Core's `save` copies every mantle into `_baseline`,
  inside the state, so every working copy and every bundle saved after it holds
  the database twice. Measured: 28 MB became 57 MB. Hormiga counts unsaved
  edits itself and never reads Core's `status`, `diff` or `revert`, but a person
  can type them in the console. After a reload with the copy stripped, they
  would show every rune as added. **Lean: wait for Core**, which has the report
  (a digest instead of a copy). If disk becomes the constraint first, strip it
  in the bundle only (`pack`), not in the working copy, so the console verbs keep
  working within a session.

- **Q126 — where does the master private-terms list live?** (Opened 2026-10-23;
  researched 2026-10-24 at the author's request.) It cannot be in this
  repository (the list is the secret), and a repository secret cannot be read
  back, so the `PRIVATE_TERMS` secret can be written from a list but cannot be
  the list. How other groups keep material that must not be public:
  - Kubernetes keeps embargoed security work in a private committee with private
    channels, membership granted by role;
  - SOPS with age encrypts values inside a file in the repository, and
    git-crypt encrypts whole files. Both leave ciphertext in a public history
    forever, both need every maintainer's device to hold a key, and a removed
    recipient can still read every old version;
  - GitHub's custom secret-scanning patterns can block a push server-side, but
    that needs a paid plan for private repositories.

  **Lean, sharpened by the research: a private repository readable by the
  maintainers' accounts, holding `.private-terms` and nothing else that needs
  code.** It is the only option that is an account rather than a device (the
  rule in [contributing](/concepts/contributing/index.md)), it leaves nothing
  in public history, and removing a maintainer is removing an account.
  `setup-github.sh --terms` pushes it to the secret after each change. If the
  plan ever allows custom patterns with push protection, add them as the
  server-side lock.

- **Q128 — move the demo workspaces' magnitudes onto measures?** (Opened
  2026-10-25, from issue #2, see [measures](/concepts/foundation/measures.md).)
  The grocery workspace's price and stock, and the smart home's quantities, are
  magnitudes read by rules (the "low stock" warning) and by totals, which is
  exactly SPEC §3.7.1's case. The organization workspace has none. **Lean: yes,
  for the demos, when a feature first reads them as numbers (a sales total, a
  stock rule on a value rather than a tag), using Void Maiz's measures.hpp, and
  never for dates, coordinates or grid positions.**

- **Q113 — adopt Void Hammer's names directly, or keep the aliases?** (Opened
  2026-10-18, after the networking audit.) Void Hammer owns `voidhammer_reach`
  and `voidhammer_net`; Hormiga still includes `voidmaiz/*` and links
  `voidmaiz_lan` / `voidmaiz_net`. The aliases are compatibility and are
  scheduled to disappear once both hosts move. **Lean: adopt
  `voidhammer/*.hpp` and the `voidhammer_*` targets, measured, and keep the
  aliases until the build and the five networking tests are green.**
  ([the networking stack](/concepts/platform/networking-stack.md))

- **Q115 — adopt `voidmaiz/nav.hpp` now?** (Opened 2026-10-18.) The library now
  has Hormiga's navigation bar, app bar, Back and per-destination `Stack`.
  Hormiga still ships `src/phone/nav.*`. **Lean: yes, in its own change, passing
  `draw_ant_button` as the `CentreFace`.** The phone harness is the measure.

- **Q116 — what does green CI mean while Void Hammer has no public
  repository?** (Opened 2026-10-18.) CI clones four siblings and no Hammer, so
  it configures without networking; the result is green but untested on the
  network. **Lean: an explicit configure warning and a documented gap, never a
  silent green. Add the Hammer clone when it has a public remote, and run the
  five networking tests there.** ([the audit](/audits/networking-stack-audit-2026-10-18.md))

- **Q117 — does the members registry gain a Reticulum identity?** (Opened
  2026-10-18.) `members.json` holds a libsodium `crypto_kx` key and a
  fingerprint. `RnsSession` re-admits a peer by its proven Reticulum identity,
  which is a different value. **Lean: add a `rns_identity` field when Q114 is
  yes; keep the libsodium key for the sealed LAN path.**

- **Q118 — when does the portable `maiz::App` migration start?** (Opened
  2026-10-18.) It is the iOS path and deletes Hormiga's Android shell, but it is
  larger than the networking update and changes lifecycle, HTTP, textures and
  the frame loop. **Lean: after Q113–Q115, and only when iOS work begins.**
  Document it now, do not bundle it.

- **Q122 — one Reticulum identity per device, or per database?** (Opened
  2026-10-18.) The radios' Reticulum node keeps one identity in
  `<profile>/rns`, and its announces carry this device's fingerprint. Rooms are
  now per database, but an observer near two of a device's rooms can tell it is
  the same device. **Lean: per database, under the database's keyring, decided
  together with Q98 and Q114, since all three are about what an announce
  reveals.** (The author, 2026-10-18: *"go with what your leaning towards for
  now"* — so it stays open, to be decided with those two.)

- **Q111 — the website map's tiles now ask for an API key.** (Opened
  2026-10-15, found rendering a site to check shape labels.) The map widget
  draws CARTO's `rastertiles/voyager` (and the two `nolabels` styles); today
  every tile comes back as an image saying "API KEY REQUIRED", so a published
  map shows that watermark instead of streets. The desktop's own tiles are
  unaffected. **Lean: make the website's tile source an Antfarm choice, like the
  image host**, defaulting to a keyless source whose terms allow it, and say on
  the Publish panel which one a site uses. A key, if a source needs one, is a
  vault credential like every other.
  **Temporary fix in place (2026-10-15)**, the author's word: the widget draws
  OSM's own tiles for every style, marked TEMPORARY in `render/site.cpp` and
  `render/web/app.js`; the no-label looks draw the standard map meanwhile. The
  lean stands for the real fix; the website map is not a priority now.

- **Q104 — should Palabra send a member only what it lacks?** (Opened
  2026-10-05, [radios](/concepts/platform/radios.md) §3.) Measured: when two
  members meet, Palabra's session sends each one's shareable state **whole**
  (`Kind::doc`); for the Cat Colony a one-field edit is a 600 KB frame, on the
  LAN as on a radio. Compressed on the radio it is 70 KB, about twelve seconds
  of Bluetooth LE; uncompressed it was a hundred. Two ways further: (a) **delta
  states**: the sender keeps, per peer, the digest the peer last acknowledged
  and sends only what joined in since (the replica already knows its history);
  (b) **compression in Palabra's frame** for every transport, not only ours.
  **Lean: (b) now, as a frame flag Palabra owns (it is ours on the radio
  today); (a) as Palabra's next design**, because it changes what a `doc`
  message means and so belongs in Palabra's OKF first. Either is Palabra's to
  decide; this is the message for it.

- **Q106 — should a canvas be its own document?** (Opened 2026-10-06,
  [canvases](/concepts/sections/gis/canvases.md).) The author wants canvases to
  become documents, as newsletters and websites are. Today a canvas (its rune,
  layers and regions) lives in the data mantle, because placement and
  containment work on one scene. As its own mantle it could be opened from the
  Builder's document list, copied, published as a page, and shared or kept
  private as a unit; the cost is that its regions would give categories to runes
  in another mantle, which nothing does yet. **Lean: yes, in two steps**: first
  a canvas is listed and opened like a document (the Builder's list shows it,
  opening it shows the map on it) while its runes stay where they are; then,
  when a second consumer needs it, its layers and regions move into its own
  mantle and containment learns to look across one.

- **Q107 — how much should a workspace change the application?** (Opened
  2026-10-06, [workspaces](/concepts/platform/workspaces.md).) Built today, a
  workspace only seeds the database and records its kind. It could also choose
  the first screen (a store opens on its floor), the phone's bar, the Data
  list's order, and words ("Products" before "Contacts"; "Customers" for a
  store). **Lean: screens, order and the phone's bar yes, from
  `workspace.kind`, each overridable in Settings; words no**, except where a
  kind is the workspace's own: renaming "Contact" per workspace splits the
  documentation and the search grammar in two.

- **Q105 — should a phone be able to JOIN a database over a radio?** (Opened
  2026-10-05.) Today the radios keep members in sync, but joining (the sealed
  transfer of the database, files, room key and members registry, approved on
  both screens) still runs on the LAN, once. In the field that means the first
  meeting needs a network. Over Wi-Fi Direct the existing join could run as is
  (a group is an IP network); over Bluetooth it would be a Reticulum Resource of
  the bundle, minutes for a database with photos. **Lean: yes, Wi-Fi Direct
  first** (the join code needs no change, only the beacon on the group's
  address), then Bluetooth for a database small enough to wait for, with the
  bar and an honest estimate before anyone taps Allow.

- **Q100 — should a place set from the phone's location remember how sure it
  was?** (Opened 2026-10-04, [the map on a phone](/concepts/sections/gis/phone.md).)
  A phone's fix comes with a radius (often 5 m outdoors, 40 m indoors). Today a
  "where I am" place stores only its coordinates; the accuracy is shown when it
  is chosen and then forgotten. **Lean: yes, as a `geo_acc` field (metres)**,
  written by the same `place`/`move` action when the place came from a fix and
  cleared by any later hand placement, drawn as a faint circle on the selected
  marker. Not done now because it is a field on six glyphs and every export
  would have to decide whether to show it.

- **Q101 — may a note ever appear on a public map?** (Opened 2026-10-04.) Notes
  are the internal-notes class, so the PNG export and the website's widget skip
  them. **Lean: never.** A note somebody wants the public to see is really an
  event, an incident or an organization's description, and the Add sheet makes
  those one tap away. The alternative (a `public` note) would be the first hole
  in the render seam made on purpose.

- **Q88 — where does at-rest encryption live, now that the network is
  Reticulum?** (Opened 2026-09-23.) Reticulum seals what *travels*. It has no
  format for a file that *rests*: the credential vault (Argon2id +
  XChaCha20-Poly1305) and the encrypted backups. **Lean: it stays in Hormiga,
  unchanged, for now.** It is Hormiga's own data, it works, and existing vaults
  and backups must keep opening, so moving it buys no one anything today. The
  phone does not need it: a member that never holds credentials has no vault.
  **What would change the lean:** a second application wanting the same vault
  format, which would make it a Palabra companion (or a small library) rather
  than Hormiga's.
  **Update 2026-10-01: the condition is met.** Void Verguenza
  (`../VoidVerguenza`) is a second application wanting a sealed-secret format, and
  its envelope library is designed to have no UI. The lean becomes: **keep
  Hormiga's vault working, and move its format onto Verguenza's library when that
  library exists**. ([Void Verguenza](/concepts/projects/void-verguenza.md))

- **Q98 — Reticulum announces carry names in the clear.** (Opened
  2026-10-01, found while designing Void Chisme; the code moved to Void Hammer on
  2026-10-17.) `RnsSession::about_json` puts the person's display name, colour,
  the host flag and the database's name in every announce, and Reticulum
  announces are public. Hormiga's LAN path seals presence to the room key for
  exactly this reason. **Lean: before Hormiga moves its sharing to Reticulum,
  ask Void Hammer for announces that carry only the application and an opaque
  room id, with names inside sealed presence.** This is the gate on Q114.
  (The author allows direct sibling edits; this one changes what every Maiz and
  Hammer application tells strangers, so it is the author's call.)
  ([Void Chisme](/concepts/projects/void-chisme.md),
  [the networking stack](/concepts/platform/networking-stack.md))

- **Q99 — An observer member, for Void Chisme?** (Opened 2026-10-01.) Chisme
  would measure a Hormiga database's activity (who is present, sync volume per
  member, conflicts) as a member that receives presence and sync statistics and
  never the database. **Lean: yes, when Chisme reaches its Reticulum phase**; it
  reuses the join approval, and Hormiga's members registry gains a role.
  ([Void Chisme](/concepts/projects/void-chisme.md))

- **Q92 — Antfarm v2 as a package: when does it leave, and what is it
  called?** (Opened 2026-09-28.) The author: *"other applications may eventually
  want to use some functionality that the antfarm provides."* **Lean: a
  separable layer in `src/antfarm/` from V0, held to it by the layering
  checker, and a package the day a second application (Portfolio Manager or
  Void Reyna) asks, not before.** Reyna already owns the holiday-as-Lens theory,
  so the two must not define "holiday" twice. Offering the protocol core to Void
  Core, which names a holiday registry as planned, stays open. **What settles
  it:** a second caller, and a name from the author.
  ([v2](/concepts/platform/antfarm/v2/index.md))

- **Q93 — which members receive shared key values?** (Opened 2026-09-28.) The
  author decided keys are shared between devices and placed the risk with the
  network. **Lean: members whose role is `admin`**, which is every member today,
  so the rule costs nothing now and becomes "viewers don't receive keys" when
  roles are enforced. ([keys](/concepts/platform/antfarm/v2/keys.md) §2)

- **Q94 — the Network chamber's door.** (Opened 2026-09-28.) `members.json` was
  kept out of the data on 2026-09-16 so that an admin-only rule could be
  enforced at its own door. v2 moves members into the `.miga` as the Network
  chamber. **Lean: a host-side guard refuses Network writes from non-admins, in
  the CLI and GUI alike, until signatures let every member verify it.**
  ([network](/concepts/platform/antfarm/v2/network.md) §5)

- **Q95 — "tunnel" for the mappings between chambers.** (Opened 2026-09-28.)
  The author called the Data↔Assets mapping a holiday. v2 calls it a **tunnel**,
  because both ends are inside the `.miga` and only holidays pass the effect
  gate. **Lean: keep the two words apart.** **What settles it:** the author
  confirming the word, or choosing another.
  ([v2 index](/concepts/platform/antfarm/v2/index.md) §"The four words")

- **Q96 — the canvas as an ant farm's cross-section.** (Opened 2026-09-28.) The
  author delegated how to show the effect boundary. **Lean: three strata
  (Chambers, Ground, Surface) with gates on the surface line**, a node's stratum
  following from what it touches rather than where it is dragged.
  ([canvas](/concepts/platform/antfarm/v2/canvas.md) §1)

- **Q97 — stations: the router, the NAS, the small server.** (Opened
  2026-09-28, deferred by the author.) Is a Wi-Fi router a reservoir, a domain
  (the address the network reaches a preview at), a reach (the LAN itself), or
  all three? v2 reserves `device: station` on the profile facet and decides
  nothing. ([network](/concepts/platform/antfarm/v2/network.md) §6)

- **Q99 — the stand-ins whose trigger has fired.** (Opened 2026-09-29.) Five
  pieces were written to be replaced "when X lands", and X has landed:

  | stand-in | written to leave when | that happened | what it costs to keep |
  |---|---|---|---|
  | `sync/peer.cpp`, `app/lan_wire.cpp` (our sealed LAN session) | Palabra's device-to-device layer exists | `voidpalabra_reticulum`, and the 2026-09-23 ruling | a second transport to secure and test |
  | `src/update/` (≈1,100 lines) | Q86: the phone build starts | 0.1.7, the first APK, 2026-09-24 | two update clients; the phone cannot apply an update with ours |
  | `src/phone/nav.*` | Maiz's `mobile.hpp` has a bar | never offered in a form Maiz received | Interaction Combinators has no bar |
  | the 0.1.4 whole-document exchange in `app/lan_sync.cpp` | every peer speaks `voidmaiz_net` | 0.1.5 on | a second sync path, compiled in every build |
  | `domain/allomone_legacy.hpp` (882 lines) | the last legacy `script` rune is migrated | **never, by construction**: `seed_cat_scripts_transcript()` seeds twelve into every new Cat database | a frozen interpreter kept alive by our own fixture |

  And one decision made by building, never written down: v2 wires are **named
  relations written through `WireWriter`**, not Void Maiz's `wires.hpp` (wires
  as runes), which the uptake page left waiting on A2. **Lean: order them by
  risk, not size:** the transport first (security surface), then the update
  client (the phone), then rewriting the Cat scripts as `allo-script` so the
  legacy file can go; record the wires decision in
  [v2 types](/concepts/platform/antfarm/v2/types.md). **What settles it:** the
  author's order. ([Void Maiz uptake](/concepts/projects/void-maiz-uptake.md)
  §"Since the table")

- **Q82 — the Antfarm redesign: twelve questions, one workbook.** **Updated
  2026-09-28: the author led the redesign in conversation and delegated the
  unsettled points to the leans, which are now written as
  [Antfarm v2](/concepts/platform/antfarm/v2/index.md).** A1, A2, A3, A4, A5,
  A6, A7, A11 and A12 went in as leaned. A8 (sync) stays yes and now carries
  keys. A9 became Q92. A10 (wrappers) is partly overtaken: fallback and mirroring are
  now river policy. **What remains open is the author's feedback on v2 as a
  whole.** The original entry follows. (Opened
  2026-09-22.) The author is about to lead the redesign and asked for the
  documentation to study first. The questions are in
  [the redesign workbook](/concepts/platform/antfarm/redesign.md) §3 rather than
  here, because they only make sense together. Each has options and a lean:
  **A1** payload types checked at the door (lean: a checked `plug` verb and a
  host guard now, and an upstream ask); **A2** is wiring authoritative (lean:
  yes, with the seed doing the wiring); **A3** a connections dashboard first
  and the graph second; **A4** credentials as their own visible objects;
  **A5** capabilities declared on node kinds; **A6** a readiness contract;
  **A7** placeholders shown as *planned*; **A8** sync (this is Q78); **A9** a
  separable layer, not a separate application; **A10** wrappers as face
  properties; **A11** the phone gets the dashboard only; **A12** every effect
  confirms with its consequence. **What settles it:** the author's reading of
  the workbook. **B10**, the canvas's own misbehaviour, needs a short screen
  recording, since nobody but the author has the failing cases.

- **Q83 — the dispatcher accepts ill-typed Antfarm links. Fix it where?**
  (Opened 2026-09-22.) **Lean: a Hormiga guard now, and ask Void Core and Void
  Maiz who owns port semantics.** `link core site-pages --relation 1:1` wires
  `records` into a `site` port and succeeds, and `--relation 9:1` names a port
  that does not exist and also succeeds
  ([CLI examples](/concepts/platform/antfarm/cli-examples.md) §8). The canvas
  refuses both. Ground rule 3 says the dispatcher is the only door, so the type
  is not really enforced. `hints.ports` is Void Maiz vocabulary that Void Core
  carries without reading, which is why this is a question and not a patch.
  **What settles it:** upstream's answer on whether ports, and port names in
  relation labels, become part of the glyph contract. Asked in
  `MESSAGE_FOR_VOIDCORE_hormiga-ports-at-the-door-2026-09-22.md`.
  **Updated 2026-09-29:** the Hormiga half is built (v2's `farm plug` refuses
  ill-typed wires; `farm status` audits raw `link`s in the `farm` mantle). The
  upstream half cannot settle: **the message was never relayed**, and is not in
  Void Core's repository.

- **Q85 — when two members move the same Builder block at once, converge or
  conflict?** (Opened 2026-09-22.) **Lean: converge `row`, `col` and `span`
  (last one wins, as ruled for view state on 2026-09-20), and keep `page` as
  content.** Today they are content fields, so a simultaneous move is a
  conflict. A block's place is part of the published document, which is why
  this is asked rather than assumed. One line in `NetOptions::joins` once
  decided. See [Void Maiz uptake](/concepts/projects/void-maiz-uptake.md)
  §"Builder layout under sync".

- **Q86 — move to Void Maiz's update client?** (Opened 2026-09-22.) **Lean:
  yes, with mobile stage M0 rather than before it.** Theirs is ours,
  generalized, and **already reads our live feed correctly** (probed
  2026-09-22: it offers 0.1.6 to 0.1.5 on both platforms and nothing to 0.1.6).
  The gain is the Android apply path. The one hazard is a person's earlier
  *Never*: our preference file must be read once and carried over, or the
  migration performs a check nobody asked for. **What settles it:** when the
  phone build starts. **It has** (0.1.7, 2026-09-24), and ours is still the
  one that ships. **2026-10-18: still not migrated.** The client lives in
  `voidmaiz_update`, which Hormiga already links; the general HTTP seam it uses
  is `voidmaiz/http.hpp`. The lean is to migrate after Q113 and carry the
  consent file over. See [the audit](/audits/networking-stack-audit-2026-10-18.md).

- **Q79 — the database needs a profile of its own, and today it is three
  config keys.** (Opened 2026-09-20.) **Lean: a dedicated structure, minted
  when a database is first shared, carrying a stable id, a name, a
  description, a picture, who made it, when, and a summary of what its
  Antfarm can do. It travels in the bundle and shows on the Discover card.**

  The author: *"hormiga should handle a 'database profile' ... but this needs
  to be a more dedicated structure, because it's important! it includes the
  antfarms and everything!"* Today `org.name` and `org.description` are
  config keys read at share time, and the Antfarm is described nowhere a
  joiner can read before joining. **What settles it:** whether the profile is
  a rune (undoable, synced, conflictable) or a config block (device-tier,
  unmergeable). The lean is a rune in its own mantle, because two admins
  editing the description is exactly the merge Palabra is for, and because
  the Discover card wants a picture and pictures are runes here.

- **Q80 — should the room key change on every new share?** (Opened
  2026-09-20.) **Lean: yes, and this reverses the 2026-09-16 decision that it
  never changes. Each new member forces a new key, every current member is
  handed it over their existing trusted link, and a member who was removed
  keeps only a key that no longer opens anything.**

  The author: *"for every new share of the database, the key should change,
  however, those already on it can stay on it and their keys will be updated
  ... being a bit more mindful of cryptography will be useful later."* The
  2026-09-16 reasoning was that rotation buys nothing while nobody can be
  removed. That is still true, and it stops being true the moment removal
  exists, which it will. **The cost is the hard part:** a member who is
  offline when the key rotates cannot read the beacon and cannot be handed
  the new key by the thing they can no longer hear. So rotation needs either
  a grace period where both keys open presence, or a rejoin for anyone who
  missed it. **What settles it:** the author's tolerance for "a member who was
  away last week must ask to rejoin". Not built until then, because a
  half-built rotation is worse than none.

- **Q81 — the console is a shared surface, and Hormiga now has its own.**
  (Opened 2026-09-20.) **Lean: keep ours while it earns its keep, and offer
  it upstream. If Void Maiz takes it, we delete ours the way we deleted our
  presence drawing.**

  The author: *"the CLI is home to MANY different groups. different
  libraries, all with the void core in common"*, and asked for per-library
  tags and colours (CRE, MAZ, PLB, ALM, HRG), a clear that does not destroy
  the record, selectable text, and verbosity settings that suit an agent as
  well as a person. All of that is now in `ui/console.cpp`, written to be
  lifted. Asked in
  `MESSAGE_FOR_VOIDMAIZ_hormiga-the-console-is-a-shared-surface-2026-09-20.md`.
  Also open there: `ls` and `cd` mean holidays to Void Core and graphs to a
  person, and we answer them as graphs before dispatch. One of those two
  meanings should win upstream rather than each host inventing its own.

- **Q74 — Rune names collide across members. Is the name or the id the
  identity people work with?** (Opened 2026-09-19.) **Lean: the id is the
  identity everywhere the machine decides (presence, highlighting, sync).
  The name stays the human handle. A shared database mints names that cannot
  collide.**

  Two devices each made `note-1`. Void Core already gives every rune a random
  40-bit `spirit.id`, and Palabra merges on it, so these were two runes that
  shared a name. Presence matched on the name, so a private note showed the
  other person's colour. **Done 2026-09-19:** presence carries and matches
  `spirit.id`. A database with a `hol_lan_share` node mints
  `<glyph>-<4 hex of the device fingerprint>-<n>`. That is the author's "ID
  parameterized by the device", made from the profile key rather than the
  username, because two people can pick the same username. **Still open:**
  names a person types (a contact called `tigger`) can still collide.
  Palabra is asked whether a duplicate name after a merge should be reported
  as a conflict. **2026-09-22:** Void Maiz's canvas mints names too, and
  Hormiga had not given it the device tag, so the shared Builder's palette
  minted `<glyph>-1` on every member. Fixed (`CanvasStyle::device_tag`). It is a
  candidate cause for the undiagnosed Builder note from 2026-09-19.

- **Q75 — Tag the application's own UI so presence and highlighting follow
  rules instead of hand-written code.** (Opened 2026-09-19.) **Lean: every
  surface that shows a rune (row, card, cell, marker, block) registers the
  rune's id and a presence tag (outline, badge, tint). Build it on Void Maiz's
  widget-registry "tag awareness". Q73 was answered by Void Maiz building networking (2026-09-19): surfaces are declared per view and one renderer marks them, so this is now a question about which surfaces to declare.**

  The author: *"we need to start tagging UI elements themselves (internal to
  the GUI, these tags are not really on the database …)"* and *"Please do NOT
  assume the final state"* of the Builder, Calendar and Map. So nothing is
  built per view now. The Map has no presence today, and that is the
  motivating gap.

- **Q76 — Show which tab and window each person is in, with a setting to hide
  it?** (Opened 2026-09-19.) **Lean: yes. Presence already carries the
  section. Extend it to "which registered surfaces are visible", draw small
  avatars on tabs, and add a Networking setting to turn it off (default on).**
  The author warned it could fill tabs with icons, so the setting ships with
  the feature.

- **Q77 — Files over sync, a Networking section in Settings, and "cautious
  file transfer".** (Opened 2026-09-19.) **Lean: a present member pulls
  missing `assets/` files by their content hash, with a progress bar.
  Cautious mode shows a placeholder colour instead. All networking settings
  move into one Settings section.**

  Today only the state document syncs after a join, so a picture added later
  shows on the other device as a path to a missing file. Asset names are
  already content-hashed, so this is well defined. It waited on Q73 (answered 2026-09-19: Void Maiz and Palabra) for *where*
  it lives (Maiz, Palabra, or here).

  **Built as leaned (2026-09-25), for the author to confirm and clear:** a
  present member pulls missing files by content hash (it had silently skipped
  contacts' pictures, and large ones broke the link;
  [LAN sharing](/concepts/platform/lan-sharing.md) §3b), each large transfer
  has a bar on the phone's Migos screen, and "Ask before downloading pictures"
  is the cautious mode, in the phone's Settings and the desktop's Networking
  settings.

- **Q90 — a phone's photos: the system picker (no prompt), or the "allow access
  to photos" permission?** (Opened 2026-09-25.) The author expected the
  permission prompt to appear. **Lean: the picker, as built.** Android 13+'s
  photo picker needs no permission: the person chooses the photos, and the
  choice is the consent. Asking for all photos (`READ_MEDIA_IMAGES`) is what
  Android now tells apps not to do when they only need what a person picks,
  and an app that asks for every photo to attach one is a worse neighbour on
  someone's phone. The prompt would only be needed for a feature that browses
  the whole library without asking, which nothing here does.

- **Q91 — the names Migos and Migas, and the Hormiga button's face.** (Opened
  2026-09-25.) The author left the network screen's name to us, with a lean
  toward "Migos" (friends). Chosen: **Migos** for the network (the people you
  share with), **Migas** for the database manager (a miga is a crumb, what an
  ant carries home). The centre button is an **ant drawn from shapes** on the
  accent colour, because no icon font has one; the author said they may
  supply an icon and assets. **Lean: keep the names; replace the drawn ant
  with the author's icon when it exists** (one function, `draw_ant_button`).

- **Q89 — should appearance move from the database to the device?** (Opened
  2026-09-25, by the Settings / Preferences split.) **Lean: yes.** Light or
  dark, the UI scale and the visual effects are a person's taste on a device,
  and they sit in Settings now, but they are still STORED in the database's
  config (`ui.scale`, `ui.fx.*`), so they travel with the database and a member
  who turns effects off turns them off for everyone. Moving them is a migration
  (read the database's value once, then keep it in `platform/app_settings`),
  which is why it was not slipped into the split.

- **Q69 — Google Calendar WRITE needs an OAuth client secret, and this repo is
  public. Do we ship one?** (Opened 2026-09-10, by the calendar hub reframe.)
  **Lean: the operator brings their own client; the secret ICS address is the
  path that needs none of it.**

  Reading a Google calendar is already solved and costs nothing: every Google
  calendar exposes a **"secret address in iCal format"**, which is an ordinary
  ICS URL, which is
  [X4](/concepts/sections/calendar-roadmap.md)'s `hol_ics_feed` with no
  credential, no OAuth consent screen, and nothing to revoke. **Writing** is the
  question, and it needs the Calendar API, and the API needs a client id and
  secret.

  **Why this is a rule question and not a plumbing question.** Ground rule 2:
  *the repo root is a public artifact — no credentials, ever, in any commit.*
  And a desktop binary is not a secret store either; current OAuth guidance is
  explicit that installed apps are **public clients** and must not depend on an
  embedded secret staying secret. So "ship a client secret with Hormiga" is not
  a thing that can be done badly — it is a thing that cannot be done.

  **The two honest options.** (i) The operator creates their own Google Cloud
  project and pastes the client id into the holiday, credential in the
  passphrase-locked vault — the exact posture `config set tools.image_text`
  already takes for the OCR recognizer the binary deliberately does not contain,
  and `hol_github`'s `token_key` already takes for a deploy token. (ii) We do
  not ship Google *write* at all, and CalDAV — which most servers accept an
  **app password** for — is the two-way story.

  **What settles it:** whether any real organization asks to push events *into*
  Google rather than read from it. Reading covers the hub thesis; writing is a
  convenience with a setup cost that (i) makes visible and honest. Until
  somebody asks, (ii) is free and (i) is a page of documentation nobody reads.

- **Q68 — is an outreach org's calendar ever genuinely multi-timezone?**
  (Opened 2026-09-10, by the calendar hub reframe.) **Lean: no — one org
  timezone, stated once, with a per-event override field reserved and unused.**

  The `.ics` we publish today emits **floating** times: no `TZID`, no trailing
  `Z`, no `VTIMEZONE`. A floating time means "whatever o'clock it is where the
  reader is," which is invisible until the first subscriber is in another state
  and then is wrong twice a year besides. It has to be fixed
  ([X2](/concepts/sections/calendar-roadmap.md)); the question is how much
  machinery the fix buys.

  **For one org timezone:** a community organization's events are where the
  community is. `config set org.timezone "America/Los_Angeles"` alongside
  `deploy_cmd`, one `VTIMEZONE` per file, done. And it avoids the real cost —
  full per-event timezones want the IANA tzdb, which is a vendored dataset with
  a release cadence, and [Q67](/developer_questions.md) was open (until
  2026-12-08) precisely because a vendored artifact was less portable than it looked.

  **Against:** a partner org one state over, a virtual event announced in two
  timezones, and — the one that will actually happen — **imported** events that
  arrive carrying a `TZID` we did not choose. That last one is not hypothetical
  the moment X3 lands, and it means the *import* side needs to understand
  arbitrary zones even if the *authoring* side only offers one.

  **The shape of the lean, then:** read any zone, normalize to the org zone on
  import, author in one. Ship a table of the ~40 zones a US / Latin-American
  community org actually uses, and for anything outside it fall through to
  floating **with a visible warning rather than silently** — compatible for the
  95%, and honest about where it stops, which is the same posture the
  [download page](/concepts/platform/download-page.md) took with SmartScreen.

- **Q66 — should `link` carry `caption_en` / `caption_es`?** (Opened
  2026-09-08, a client's platform-set report §3.) **Lean: yes, and only
  that — two fields, no container.**

  A platform card today is a label and nothing more, and the report shows why
  that is a real limit rather than a cosmetic one. They built §6.2b's row, put
  three explanatory cards in the row beneath it column-aligned under the
  buttons, and produced a page that is correct on the author's machine and wrong
  for every visitor whose computer is not the author's — because **a set
  reorders its own row and nothing else**, so the badge ends up over a card
  describing a different operating system. Nothing warns.

  The reason it could not be fixed by keeping the cards is the part that turns
  this into a question:

  - a card that both **moves with the set** and **explains itself** has to be
    one block, because the unit of movement is one `.wcol`;
  - `link` carries `platform` but no caption;
  - `download` carries `platform` *and* `caption_*`, but its `file` is a local
    path beside the database, so it cannot point at a GitHub release — and §3 of
    [the download page](/concepts/platform/download-page.md) says it should not.

  So the explanation and the thing being explained cannot currently be the same
  block, and any arrangement that puts them in different blocks makes a
  positional promise the set will break.

  **What is asked for is exactly the two fields `download`, `video` and
  `image_grid` already carry**, which is the argument for it: it is existing
  vocabulary reaching one more block, not a new concept. It lets a platform card
  read *"Windows 10 or 11, 64-bit, 7.4 MB"* under its own label and travel with
  it, and it is useful well outside platform sets — every `link_style 'button'`
  on every site has wanted a subtitle at some point.

  **Two things deliberately NOT asked for**, both by the reporter, and both
  worth keeping refused:

  - a `platform_group` container — *"a new concept for a problem two fields
    solve"*;
  - any way to make a *different* row follow a set — *"that is a positional
    coupling between blocks and it would be a worse thing than the bug."*

  **Why it is a question and not just done:** `link` is the most-placed block in
  the vocabulary and it is currently the one element whose entire contract is
  *label plus target*. Growing it is cheap; growing it wrongly means every nav
  link in every site acquires a field that means nothing there. The counter-lean
  worth stating is that the layout warning now in §6.2b already prevents the
  reported bug at zero cost, so this buys a nicer page rather than a correct
  one.

  The interim fix is shipped either way: §6.2b carries the warning, and the
  reporter's own read is that a sentence is the right size of fix, since
  §6.2b's example does not hit the trap.

- **Q63 — the theme configures ONE MATERIAL, and presets are the axis that
  already exists.** (Opened 2026-09-03, portfolio report A7.) **Lean: their
  option 2 — presets as authored bundles — and it is the same item the Builder
  roadmap has carried as 🔨 since July.**

  The author of a portfolio, on his own built site:

  > we need more options for gradient backgrounds. honestly im thinking like
  > early 2000s frutiger aero. like lots of gradients, smooth bezier curves,
  > complex abstract art in the background, skeuomorphism, etc. we're pretty
  > limited in our current themes and styles available to us.

  The diagnosis in the report is the useful part. Read as a set, the sixteen
  theme axes — `accent`, `bg`, `ink`, `contrast`, `radius`, `scale`, `font`,
  `texture`, `preset`, … — configure **one material**: flat fills, one shadow,
  one radius. `band_bg`'s `gradient` is a single two-stop the operator cannot
  influence. So *"an organization cannot currently look unlike another
  organization. It can be a different colour."*

  What their `custom.css` had to add, as a specification of what is missing:
  multi-stop gradients with an angle; radial "bloom" layers (two or three soft
  off-centre radials are the whole of the aero look and `linear-gradient` cannot
  do them); a gloss sweep on a band; a card *material* — gradient fill, inset
  top highlight, coloured border, coloured shadow — versus today's single
  `--card`; and a decorative background layer that is art rather than a photo.

  ## Why this is one bird with two stones

  **[builder-roadmap](/concepts/sections/builder-roadmap.md) already carries
  `🔨 presets — Clean / Soft-neumorphic / Bold-maximal`**, started and never
  finished, and `theme.preset` is already an integer axis. The report's own
  preferred option is that a preset become *"a named, authored bundle — palette
  + material + gradient recipes + background art"*, at which point "Frutiger
  Aero", "Civic", "Zine" and "Print" are things a designer writes once and every
  organization picks.

  That is the same argument the block palette already won:
  `builder-roadmap`'s opening note is that the palette comes from the glyph
  declarations rather than a hand-maintained list, so *uniqueness lives in the
  palette, not in per-site code*. Twenty more scalar axes (their option 1) ends
  as twenty knobs that still only make one look — which is exactly what the
  sixteen we have already did.

  It also touches [Q58/Q59](/developer_questions.md): a preset that carries
  *background art* is an authored asset bundle, which is the same "declared
  thing that ships beside the database" shape the registries need. If presets
  are built as files, the registries get their loader for free, and vice versa.

  ## The reading worth acting on first

  The report's closing observation is the cheapest thing here and the most
  useful: *"When a client's `custom.css` grows past about twenty lines it is a
  reading on the theme system, not on the client."* Three clients now have one.
  Their contents are a specification, and the first move is to read all three
  rather than to design from this list alone.

- **Q60 — a `role` glyph: a work history is not a job posting.** (Opened
  2026-09-02, portfolio report A3.) **Lean: build it, and before `project`.**

  `job` has one date, `deadline`, and `job_grid` renders `Closes <date>`. A held
  role has a **start and an end** and is not an opening anyone can apply to;
  `job_grid`'s whole frame — availability, deadline sort, `date:future` meaning
  still open — is about vacancies.

  **What makes this urgent rather than cosmetic** is where the cost landed. With
  no glyph, six roles became six `narrative` blocks, and the résumé builder now
  parses them back out of block prose with a line-shape convention:

      <role title>
      <org> - <dates>
      (blank)
      - bullet

  In the report's own words, *"a parser over presentation — the exact inversion
  of 'the model is the source of truth', in a repo whose first ground rule is
  that concepts come first. It works because one agent writes and reads it, and
  it breaks the day a person edits a block in the Builder and puts the org on
  line one."*

  That is the strongest argument in either document, and it is an argument this
  project has made to itself before: an `event` has `start_time` and `end_time`
  as fields rather than as a convention inside `summary`, for exactly this
  reason.

  **`role` is not a portfolio glyph**, which is what makes it eligible. A board
  roster, a staff page and a term of office want the same shape — and the civic
  set already ships `term` ("Term of office"), which suggests the concept is
  half-present under another name. The first design question is therefore
  whether `role` and `term` are one glyph; the second is whether `bullets` is a
  repeated field or a newline-separated one (`narrative` now keeps line breaks,
  so the cheap answer works).

- **Q61 — a `project` glyph, or is `organization` close enough?** (Opened
  2026-09-02, portfolio report A2.) **Lean: yes, but after `role`, and the
  interesting part is not the fields.**

  A portfolio project was modelled as an `organization` rune queried by a
  `directory` block. It nearly fits — `display_name`/`abbreviation`/`bio`/
  `avatar`/`url` carry title/subtitle/description/thumbnail/live-link — and it
  fails in four places, of which only the last is structural:

  1. the thumbnail renders as a round portrait (two lines of `custom.css`);
  2. cards centre their text, right for a staff list, wrong for prose (ditto);
  3. a project has two URLs — live and source — and `organization` has one, so
     the repo link went into the prose;
  4. **every GUI label lies.** The author edits a portfolio in a form headed
     *Organization*, with *Abbreviation*, *Logo / photo* and *Kind*.

  The report's sharpest observation is about the consent gate, and it is worth
  quoting because it is a diagnostic technique rather than a complaint:

  > `directory` publishes nothing without `clearance:public` — exactly right for
  > the 84-contact database it was built for, and pure ceremony for a rune
  > describing a Blender project. **That is not an argument against the gate.**
  > It is a clean signal that the block is being borrowed: a privacy control
  > that is meaningless for the data it is guarding means the data is not what
  > the block is for.

  So: a meaningless clearance check is evidence of a missing glyph. Worth
  keeping as a test to apply elsewhere.

  This sits behind `role` on the report's own ordering — *"`role` removes a
  parser that will break; `project` removes labels that are merely wrong"* —
  and behind [Q59](/developer_questions.md), because if organizations can
  register their own types then `project` may be the first thing that proves it
  rather than the next thing we hardcode.

- **Q62 — clearance annotates runes, but a résumé is a third destination.**
  (Opened 2026-09-02, portfolio report A4. Offered as an observation, not a
  request.) **Lean: no change yet; record the shape and wait for the second
  instance.**

  A mailing address belongs on a résumé handed to an employer and on no web page
  ever. The only field guaranteed never to reach a render is `notes`, so it
  lives there — three labelled lines in one free-text field, parsed back out.

  The report is explicit that the privacy answer is right and they would not
  change it: `notes` is enforced at the seam rather than by convention, which is
  the pillar working. What the episode shows is that `clearance:public` /
  `clearance:contact` annotate **runes** while the destinations are binary —
  published or private. A résumé is a third destination. So is a printed
  directory, a grant report, and a roster handed to a partner organization.

  This is the same argument one dimension over from the one
  [security](/concepts/platform/security.md) already makes about clearance being
  *annotations, not a rank*. The honest position today is that we have one
  instance and a hypothesis; a second real destination is what should move it.

- **Q58 — a registry for custom ELEMENTS: can an agent build a page component
  and register it with Hormiga, the way a host registers a widget with Void
  Maiz?** (opened 2026-09-02 by the author, sharpened by them the same day.)
  **Lean: yes. The declaration and the placement are nearly free; the script is
  the whole design problem, and the answer to it is the one `custom.css` just
  took.**

  The author's requirements, which are the specification:

  > 1. it has an appearence in the document builder (doesn't need to be
  >    accurate, just like at least a square i could theoretically position
  >    elsewhere, or even reuse or something)
  > 2. it still has tags, is within the void core framework, etc
  > 3. if it needs to access the database and display something accordingly,
  >    then that should also be allowed as well, but within a framework that's
  >    consistent

  And, on the output side: *"it'd also be nice if the representation it had in
  the document builder was close to what it is in the final website. Also it
  would be nice if it could translate to an email thing too, or at least be
  'skipped over' when generating an email."*

  ## What is already there, and it is most of (1) and (2)

  **A glyph declaration is DATA.** It is a JSON blob naming fields, editors,
  labels, a colour and a face size, and `register_block_glyphs()` is a function
  that reads a pile of them. Everything the author lists under (1) and (2) —
  placeable on the grid, positionable, spannable, taggable, movable between
  pages, editable in the inspector, undoable, in the `.miga`, replayable from a
  transcript — falls out of *being a rune with a declared glyph*, and needs no
  new mechanism at all. The canvas draws from the declaration too, so "at least
  a square I could position" is already what an unrecognised glyph would get.

  So the first rung is small and worth building on its own: **let a glyph
  declaration come from a file beside the database instead of only from a
  `.hpp`.** That alone gives a custom element a name, fields, an inspector, a
  place on the grid, tags, and a square on the canvas.

  ## What is genuinely new, hardest last

  1. **A render per (glyph × domain).** Renderer packs are per (glyph, domain)
     by design ([blocks & domains](/concepts/sections/blocks-and-domains.md)), so a
     registered element needs at least a web rendering. The author is right that
     email should be optional — and **"skipped over" has to be a declared
     property, not an accident.** A newsletter that silently omits a section is
     exactly the class of failure this project watches for; the declaration
     should say `email: skip` or `email: <fallback>` and the renderer should say
     which it did.
  2. **A canvas preview that resembles the output.** The honest options are a
     labelled placeholder, a thumbnail rendered by the live preview server, or
     an embedded browser view — and only the first is cheap. This is the same
     wall item 5 of the 2026-09-02 feedback runs into (canvas text wrap), and
     the two should be answered together.
  3. **The script, which decides everything else.** A registered element that
     ships JavaScript is **arbitrary code on a public page**, and every refusal
     in this codebase points the other way: `video` refuses embed markup, the
     render seam validates colours rather than escaping them, `custom.css` is a
     *file* and not a field precisely so it cannot carry script, `push-store`
     refuses a path. A registry that accepts JS *through the model* walks all of
     that back through one door — and unlike a stylesheet, model data arrives by
     import and by sync, from a device somebody else was using.

     **The shape that survives is `custom.css`'s.** The element's code is a file
     beside the database — a manifest plus a script the operator put there with
     their own hands. What lives in the *model* is the rune: which element,
     which field values, where on the grid. A `.miga` that carries element runes
     whose code the recipient does not have should say so loudly and render a
     placeholder, never silently fetch or execute anything.

  ## (3), which is the requirement with a trap in it

  *"if it needs to access the database and display something accordingly"* —
  and the framework that has to be consistent is one that already exists:
  **a query-backed block does not read the database, it is HANDED a result at
  render time.** `event_grid` declares a `query`; the renderer evaluates it,
  applies the language filter and the clearance seam, and passes the survivors
  in. That is the consistency the author is asking for, and it is also the only
  version that is safe: a component that could query from the browser would be a
  hole in the one rule this project treats as non-negotiable, because the
  clearance seam is enforced at render and cannot be enforced in a visitor's
  browser.

  So: a custom element declares a query like any other block, and receives its
  rows as data baked into the page. It never gets a live connection, and it
  never gets rows that did not clear the seam.

  ## Should this be built first?

  **The test is the one the Civic Record answered for `policy`: does a second,
  unrelated caller want it?** The 2026-09-02 field report's A4 asked for a gated
  block and a little per-visitor state as *built-in* blocks, which is evidence
  that the registry may be the wrong first move — build those two, see what the
  third request looks like, and let the registry be the thing that stops us
  building a fourth. The author's own instinct points the same way: *"of course,
  things officially supported by hormiga are most likely to work well."*

- **Q59 — a registry for custom DATA TYPES: should an organization be able to
  declare its own glyph, or does Hormiga ship every type it will ever have?**
  (opened 2026-09-02 by the author, alongside Q58.) **Lean: yes, and this is the
  more interesting half — but it is a smaller build than Q58 and should probably
  come first.**

  > **UNBLOCKED 2026-09-04.** The thing that actually stood in the way is built:
  > Void Core 0.2.14 put glyph declarations in the state document
  > (`state.glyphs`, `glyph declare`), so a declared type **travels inside the
  > `.miga`** and a rune can no longer arrive somewhere without the descriptor
  > explaining it. Before that, descriptors lived on `VC_Manager` and a bundle
  > carried runes without their meaning, which made "an organization declares
  > its own type" a promise the format could not keep. `tests/spine_smoke.cpp`
  > pins the property — a core that registers nothing reads a declared glyph's
  > fields — and `hormiga::declare_glyph` is the one door.
  >
  > What remains is Hormiga's, and it is the part the author decides: the
  > generic `record_grid` renderer, the declaration UI, and how much of the
  > three-way split from [Q64](/developer_questions.md) to expose (a declared
  > *entity* is the safe one; a declared *act* is where the interesting and
  > dangerous parts live). No longer waiting on anybody.

  The author's argument, and it is a good one:

  > something like "audio file" is a bit specific. Yes, plenty of things might
  > eventually need "audio file" but some may not need it. Something even more
  > specific might be a "3d object". Like do we really think that a 3D object
  > type is as needed as a contact, event, or image? Contacts, events, and
  > images are super universal. But 3D object is a bit more specific. Heck, what
  > if its a unity game showcase, and the data type is webgl Unity games? that's
  > super specific!

  This reframes [Q54](/developer_questions.md) (the audio block, from the Click
  LaFont report) from *"should we add audio?"* to *"is adding a glyph per medium
  the right shape at all?"* — and the answer to the second question changes what
  we do about the first. `release`, in Q54, was already flagged as the first
  crack in a five-glyph model chosen for outreach organizations.

  ## Why this is a smaller build than Q58

  Q58's hard part is *arbitrary code on a public page*. A data type has no such
  problem. A glyph declaration is already data — a JSON blob of fields, editors
  and labels — and everything a custom type needs (create, edit, tag, query,
  link, merge, `.miga`, replay, undo) is Void Core behaviour that does not know
  or care which glyphs exist. **Loading a declaration from a file beside the
  database is the whole first rung**, and it is the same rung Q58 needs.

  The open questions are the ones about *what happens at the edges*:

  - **Rendering.** A custom type with no renderer is a rune that cannot appear
    on a page. Same answer as Q58: declared per domain, with an explicit skip.
    A type that only ever appears in the Data section is a legitimate thing to
    declare and needs no renderer at all.
  - **A database that outlives its declaration.** Open a `.miga` on a machine
    without the type file and the runes are still there — Void Core stores
    content regardless. They must survive untouched, be visible as "a rune of a
    type this install does not know", and above all **not be silently dropped by
    a merge or a save.** This is the failure mode that matters and it is worth
    testing before anything is shipped.
  - **Namespacing.** Two organizations both declaring `release` with different
    fields, meeting in a merge, is the collision to design against now rather
    than later.
  - **The relationship to what ships.** The author: *"eventually we will want to
    support as many different data types and modalities as possible."* So a
    registry is not a substitute for good built-ins — it is what lets a real use
    exist before we know whether it generalises. A custom type that three
    organizations independently declare is the evidence that it should become a
    built-in, which is a better promotion path than guessing.


  **2026-09-03 — the portfolio agent asked the same question independently, and
  narrowed it usefully.** Their A10 is this question arriving from a client
  rather than from the author, which is the strongest evidence a question can
  get. They tabulate four separate gaps they had already filed — a `project`
  glyph, a `role` glyph, `bio_es` on a data rune, `hero.portrait` — and observe
  that all four are one shape:

  > **the glyph set is fixed at compile time, and an organization that is not
  > shaped like the first partner organization has to borrow.** Borrowing works … but each borrow costs a
  > lie in the GUI, a workaround in CSS, or a parser over presentation.

  Three things they contribute that this entry did not have:

  1. **A concrete syntax**, which makes the scope visible — `glyph new project`
     with `field title_en title_es text`, `field thumbnail image`, `category
     Content`. A *declared record type*: typed fields, GUI labels, `--describe`
     introspection, defined in the document rather than in C++.
  2. **A rendering answer that does not open [Q58](/developer_questions.md).**
     A generic `record_grid` over a query, plus a `record_detail`, would render
     project cards, board members, publications, courses and equipment
     inventories *without a renderer per type*. That is the observation that
     unblocks this: the hard half of Q58 is that a block needs a renderer in two
     output domains, and a generic grid needs one renderer total.
  3. **The counter-argument, stated by them rather than by us**, and it is the
     one that matters:

     > a registry is how a focused tool becomes a generic database with a worse
     > UI. `directory`'s clearance gate is only trustworthy *because* it knows
     > it is publishing people; a generic `record_grid` over user-declared types
     > cannot make that promise. Whatever the answer is, **the privacy seam must
     > not become configurable** — that pillar is the reason a real
     > organization's data is safe in this thing, and it is worth more than a
     > `project` glyph.

  So the design constraint is now explicit and it is a hard one: **a declared
  glyph may not be publishable through a block that makes a consent promise.**
  `directory` stays for `contact`/`organization` and keeps its gate; a
  `record_grid` over a declared type publishes what the author placed, the way
  `download` does, and naming it is the consent. Any answer that lets a declared
  type flow through `directory` is the wrong answer.

  **2026-09-03 — this question now has a dependency and a better
  decomposition.** Two things moved underneath it the same day:

  1. **It is blocked on Void Core.** Glyph descriptors live on `VC_Manager`, not
     in the state document, so a `.miga` carries runes without their meaning —
     a declared type would not survive being handed to anybody. Asked upstream
     (`MESSAGE_FOR_VOIDCORE_hormiga-rune-kinds-and-the-glyph-split-2026-09-03.md`).
  2. **[Q64](/developer_questions.md) splits it into three cleaner questions.**
     If a descriptor gains a `kind`, then "declare a type" means three different
     things: a declared **attribute** is nearly free (a named dimension), a
     declared **entity** is the case discussed here, and a declared **action** is
     where both the interesting and the dangerous parts live. Answering per kind
     is likely better than answering this as one question.

  Also settled on 2026-09-03, and it strengthens the lean rather than changing
  it: a hand-written renderer per type is a **stopgap for a generative one**, so
  adding `project` with bespoke render cases deepens the stopgap while a generic
  `record_grid` is a rendering *derived from the declaration* — the right shape,
  with a dumb deriver that can be swapped later. See the log.

  **What they are actually asking**, which is a decision only the author can
  make and is the reason this stays open:

  > is a declared data glyph — typed fields, GUI labels, `--describe`, no custom
  > renderer — a thing Void Hormiga wants to have, or is the right answer that
  > the glyph set grows by hand and `project` and `role` simply get added to it?

  Either answer closes [Q60](/developer_questions.md) and
  [Q61](/developer_questions.md) for them; they want to know which, because the
  workarounds they maintain are written differently depending on whether they
  are temporary. **That is a fair thing to be told and it has now been asked
  twice.**

- **Q54 — can Hormiga play a sound? RUNG 1 BUILT 2026-09-02; rungs 2-3 open.**
  (Opened 2026-09-02, from a client's field report A1.) **Lean: yes, and in
  three steps, smallest first.**

  **Rung 1 shipped the same day.** An `audio` block: a file the organization
  owns, staged into `site/assets/`, played by a native `<audio controls
  preload="none">` with no facade — nothing leaves this site, so the standard
  keeps the promise our JavaScript keeps for `video`. Card and Listen button in
  the newsletter. It is placeable from the Builder palette, not just by an
  agent. See `render/audio.hpp`.

  **Rungs 2 and 3 are still open, and rung 2 is now entangled with
  [Q59](/developer_questions.md)** — which is the better question. What follows
  was written before Q59 existed and the middle of it is what Q59 reframes.

  `--describe` lists 69 glyphs and none of them is audio. `video` takes YouTube
  and Vimeo and correctly refuses everything else. So a music artist's website
  cannot play the artist's music: two album covers, links to somebody else's
  player, and forty-four minutes of masters sitting in the folder beside the
  database.

  **This is not a niche of one**, which is the whole reason it is a question
  rather than a client accommodation. An organization with a podcast, a recorded
  meeting, or a Spanish-language radio spot has exactly this absence — and for
  that organization the recorded meeting is often the most accessible thing on
  the site, because it does not require reading.

  1. **An `audio` block.** File, title, duration, optional cover. The same
     posture as `video`: no autoplay, no third-party fetch, a poster card until
     somebody presses play. A native `<audio>` element behind that card needs no
     library and no script we do not already ship. This alone is the difference
     between *cannot* and *can*, and it is the smallest thing on this page.
  2. **A `release` glyph and a `track_list` block.** The report's argument is
     the right one: a release is a first-class thing in this domain the way an
     `event` is in an outreach organization's — title, year, cover, an ordered
     catalogue of tracks, links per service — and the `detail`/`limit`/`sort`
     machinery on `event_grid` carries straight over, as do `title_en` and
     `summary_en`. Today a release is an `image_grid` with `limit 1`
     impersonating a card.

     The open part is whether `release` belongs in the *core* glyph set or in a
     domain pack. Hormiga's five kinds of thing were chosen for outreach
     organizations; a sixth that only a music project uses is the first crack in
     that. The honest test is the one the Civic Record answered for `policy`:
     does a second, unrelated caller want it? A church with a sermon archive and
     a school with a recital series both do, which suggests the general glyph is
     not `release` but *an ordered collection of media with a date* — and that
     naming it `release` would be modelling one client's word.
  3. **A player that survives a page change.** Later, and probably a real
     conversation about whether a static output can host one at all. Deferred
     explicitly rather than silently: it is the one of the three that changes
     what a Hormiga site *is*.

- **Q55 — how does media reach the object store?** (opened 2026-09-02, from the
  client's field report A2.) **Lean: a third `what`, named `assets`, and a
  `base_url` on `hol_object_store`.**

  `effect push-store` takes `index` or `backup` and explicitly not a path. The
  comment at the top of `src/publish/push.cpp` gives the reason and the reason
  is right: an effect that uploads an arbitrary path is a way to send the
  unencrypted database, the vault or a token file to a bucket in one command.
  The report agrees with the reasoning and points at the consequence — there is
  no way to get media into object storage **at all**, and media is exactly what
  should not ride in a static-site deploy. Forty minutes of audio is ~40 MB
  re-hashed and re-uploaded on every publish of a site whose text changes
  weekly.

  The proposed shape keeps the safety argument entirely intact: a third kind,
  `assets`, that pushes `assets/` and nothing else. Still not a path; the caller
  still cannot name a file; and it is the one folder Hormiga already designates
  as irreplaceable originals. The other half is a `base_url` on
  `hol_object_store` so `stage_site_asset` can emit a store URL instead of
  copying the file into `site/`.

  What is genuinely open is the second half, not the first. `stage_site_asset`
  is the choke point every image passes through and it is also where the
  downscaled gallery derivative is made; a version of it that sometimes returns
  a remote URL has to decide what a *thumbnail* of a remote file is, whether a
  site built on a machine that has never seen the bucket is still valid, and
  what happens to `.miga` portability when a page points at a bucket the
  recipient cannot read. **Every cloud host is disposable** is the acceptance
  test, and an asset URL is the first thing on the page that would not survive
  walking away.

- **Q56 — can a rendered page do anything?** (opened 2026-09-02, from the Click
  LaFont report A4.) **Lean: two primitives, and explicitly not the third.**

  What Hormiga renders is static HTML plus a fixed `app.js` — lightbox, filter
  box, scroll-reveal, map, calendar. There is no seam for a page that *does*
  something. The brief that surfaced it was a site that should be "FUN and
  INTERACTIVE" and eventually ARG-shaped, but both asks generalise well past
  that:

  - **A gated block** — content that renders only after a visitor supplies a
    passphrase. Client-side, no server, no account. For an ARG it is a door; for
    an organization it is a members-only page; for a newsletter archive it is an
    unlisted issue. It **must** say plainly in its own documentation that it is
    a doorknob and not access control, because somebody will otherwise put a
    member list behind it — and this project's answer to "who may see this" is
    the clearance seam, which is enforced at render and cannot be enforced in a
    browser.
  - **A little per-visitor state.** "You have found 3 of 7." A visitor who has
    done something being shown something different is the minimum an ARG needs,
    and it is also "you have read this update" everywhere else.

  **Not asked for, and flagged so nobody builds it on the way: a solver
  counter.** A count of who got through is analytics — a different product, a
  privacy question this project has not asked, and one our posture would make
  expensive. The report flagged it before we could.

  One primitive already exists and is doing this work: `page.in_nav 0`. A live
  site has an unlisted page that renders, is in the sitemap, and is linked from
  exactly one text link. That single field establishes the contract the rest
  would rest on — *this site has more in it than the menu admits* — and it cost
  nothing.

- **Q57 — should an organization's data mantle be permanently called
  `demo-org`?** (opened 2026-09-02, from a client's field report D6.)
  **Lean: rename the default, do not make it configurable.**

  `kDataMantle` is `"demo-org"`, hardcoded, and every block query, `effect
  query` and the published index read that mantle and no other. The silent
  failure that follows is fixed — a render now says when data-shaped runes live
  in a mantle nothing reads, and names the one command that fixes it. What is
  left is the smaller, real observation the report makes in a parenthesis: *an
  organization's own data namespace being permanently called `demo-org` reads
  strangely in a `mantles` listing on a real client.*

  Making it configurable is the expensive version and it buys a new failure
  mode: a database whose data mantle is named in config, and config that has
  been lost or copied from another install, renders empty for a reason that is
  harder to diagnose than the one we just fixed. Renaming the default — to
  `org`, say — costs a migration for every existing database and a decision
  about what an unmigrated one does. Both are the author's call; neither is
  urgent now that the failure is loud.

- **Q47 — the advisory engine: how does Hormiga help with a mistake instead of
  accepting it or refusing it?** (opened 2026-09-01, from agent feedback.)
  **Lean: build it, as a third thing beside the dispatcher and Allomone.**

  The complaint, fairly put: `set` accepts any field name and reports success,
  so an agent can type `locaiton` instead of `venue`, run a whole script, see
  `ok` on every line, and discover thirty minutes later that the data is
  invisible. *"That is a data integrity crisis, not a convenience."*

  The obvious fix — reject undeclared fields — is the wrong one, and the reason
  is worth stating because it will be proposed again. **We cannot know that
  `venue` and `location` mean the same thing.** A hard block is too strict: it
  stops a person doing the thing they came to do, and it offers nothing in
  return. But the author's judgement is that a bare warning is *equally* lazy:

  > simply telling the user "that was wrong" and not offering anything is just
  > lazy and it doesn't have the user in mind at all. a user just wants to do
  > things. […] letting everything be a warning, and creating a hard stop, are
  > both equally lazy in design.

  The real answer is a system that *notices*: this database has used `venue`
  ninety times and has never seen `location`; the two are close; ask. That
  needs the graph we already have plus something language-shaped — an NLP layer
  over field names, tag vocabulary and prior usage.

  It is **not Allomone.** Allomone derives properties from rules the operator
  wrote. This observes what the database already looks like and proposes.
  Closest existing relative: `../FaultSack` (a different language, but the
  observation behaviour is the thing to study).

  Sequenced after the first release. It is the largest open design item here.

- **Q48 — numbers, axes and infinity in a graph model.** (opened 2026-09-01, by
  the author.) **Lean: wait for Void Core; do not solve it in Hormiga.**

  Everything in a Void Core document is a rune on a graph, and Hormiga stores
  numbers as strings because it barely has any — a zoom level, a span, a
  weight. That sacrifice is invisible here and is **not** affordable elsewhere:
  Void Unity needs character stats that go up and down, which means real
  numeric semantics, ordering, and something coherent to say about infinity.

  The author's note: numeric values as a concept may shift in Void Core. When
  they do, Hormiga's string-typed numbers become a migration, not a redesign —
  which is the argument for not inventing a private answer first.

- **Q49 — should a bare run refuse when there is no database?** (opened
  2026-09-01, from agent feedback.) **Lean: not yet; the note may be enough.**

  A run with no `--state` used to invent `demo-org.json` in the working
  directory in complete silence. That is the root of the worst bug this project
  has had — two copies of one database, edited for two days. **Fixed 2026-09-01
  to the extent that it now announces itself and names `--state`.**

  What remains open is whether it should refuse outright. The argument for: a
  missing database is the bedrock, and a wrong one poisons everything after it.
  The argument against: a genuine first run has to start somewhere, and every
  "cd somewhere new and begin" flow breaks. If it does refuse, it must offer the
  alternatives in the same breath — an error with no way forward is the lazy
  half of Q47 wearing a different hat.

  **New evidence, 2026-09-13: it happened again, through the GUI.**
  `VoidHormiga.bat` launched the desktop app with no database named, the app
  opened `demo-org.json` in the source tree, and an organization's live edits
  and a deploy record went there. The announcement did not help, because the
  desktop app has no console for a note to appear in. What was built in response
  stops short of refusing: a red menu-bar warning whenever the open database is
  inside the source tree, a launcher that passes a path through, and Niche Tools
  to merge a stray copy back. **The lean may want revisiting for the desktop app
  specifically** — the "first run has to start somewhere" argument is about the
  CLI, while the GUI already has File > Open database to offer instead.

- **Q50 — three upstream defects in the relation verbs. ANSWERED AND SHIPPED
  2026-09-02 (Void Core 0.2.13).** Kept here rather than moved to Decided
  because of what the closing taught.

  All three are fixed. What is worth remembering is that **our severity call was
  wrong on two of them**, and the lean said *"report and wait; neither blocks
  anything."*

  1. `link` missing from the `--describe` verb list — it was **four** verbs
     (`link`, `links`, `unlink`, `journal`), including the one we had just told
     agents to use instead of `related`. Fixed, and the list is now diffed
     against the router by a CI test in both directions.
  2. `relate --relation <name>` "ignored" — it was **writing weight zero**. The
     weight is positional and there is no flag parsing, so `--relation` reached
     `atof()` and the association was written at 0.0: "not near at all", the
     inverse of the intent, reported as success. A silently inverted fact, not a
     dropped name. It refuses now. We are not exposed — nothing in this
     repository calls `relate`.
  3. `related <rune>` answering `(no neighbors)` for a rune with edges — the
     signpost shipped, worded as we suggested, firing only where the answer was
     already empty and the ref names a rune with edges. `related` still returns
     `ok: true`; nothing branching on `ok` moves.

  **The lesson to carry:** a defect that does not block us can still be writing
  wrong data, and "neither blocks anything" is a statement about our roadmap
  rather than about the defect. Reporting it as *"not a defect, a message that
  is correct and reads as false"* is what made it actionable — Void Core said so
  explicitly — but the severity should have been theirs to set, not ours.

- **Q51 — does bilingual output need its own translation engine?** (opened
  2026-09-01, by the author.) **Lean: yes, eventually, and it is not Palabra.**

  Void Palabra is the *system layer* — history, versions, merge, persistence,
  sync. The name misleads (it has misled this repository's own README), but it
  has nothing to do with language. Hormiga's bilingual requirement is real and
  currently manual: parallel `_en`/`_es` fields, authored by hand. Q5 already
  said bilingual "must be an ENGINE."

  **2026-09-02 — the first half is built, and the author sharpened the
  question.** A client's field report asked for a way to publish ONE language;
  the author declined it in the terms that make this question's answer
  non-negotiable:

  > instead of opting to NOT have multi language, the ask should've been "have
  > better and more robust translation tools" … We want MORE features, not less.

  What shipped: a render reports how much of the page it just built was actually
  written in the language asked for (the fallback was silent, which is how a
  site can be 0% translated and report `ok`), and `effect translation-report
  [lang]` writes a **replayable script** — every gap as a `set <rune>
  <field>_es '<the English text>'` line with the source already in place, under
  the `use <mantle>` that makes it apply. Editing it and replaying it with
  `--script --atomic --actor` makes translating a logged, attributed batch like
  every other change. See `src/app/translate.cpp`.

  What is still open is the ENGINE half, and it is now a narrower question:
  given a file whose right-hand sides need filling, what fills them? A model
  holiday (the reserved `model` node) is the obvious answer and brings its own
  question — a machine translation of an outreach organization's own words,
  published under its name, is a thing a person should approve rather than a
  thing a pipeline does. The script shape was chosen partly for that: it puts a
  human between the proposal and the dispatcher by construction.

- **Q52 — `deploy_cmd` is readable in the state document.** (opened 2026-09-01,
  from agent feedback.) **Lean: accept, and say so.**

  Tokens go to the vault and never reach `argv`. But the *command* is a field:
  anyone reading a stolen `.state.json` learns which provider and CLI version an
  organization uses. That is reconnaissance, not a credential. Worth writing
  down as accepted rather than leaving it to be rediscovered as a finding.

- **Q53 — is "distrustful of its operator" a stance we keep?** (opened
  2026-09-01, from agent feedback.) **Lean: keep it, and say it out loud.**

  The feedback: the tool is *"defensive, noisy, and distrustful of its own
  operators,"* and a reader would verify every `set` with a `get`. Offered as a
  design smell; the author's answer is that it is the design:

  > we cannot assume the intelligence of an ai agent. […] i am trying to design
  > this for GPT 3 and the latest Fable 5. […] the user might not know
  > themselves.

  An operator may be a state-of-the-art model, a weak self-hosted one, or a
  volunteer, and the database holds real people's information. The cost is
  tokens spent on verification; the trade is deliberate. It belongs in a
  concept page so a future contributor does not "fix" it.

- **Q43 — does a headless Hormiga run in the cloud, holding the `.miga`?**
  (opened 2026-08-21.) **Lean: yes eventually, no for H1–H3, and it is the gate
  on posts.** Full argument in
  [web platform](/concepts/platform/web-platform.md) §7.4.

  The tension is structural, not incidental. Ground rule 3 says the dispatcher
  is the only door; that dispatcher runs on a volunteer's desktop when they
  open the app; and a live website with member posts needs writes to appear
  without a person at a keyboard.

  The good news is that the architecture already permits the answer:
  `voidhormiga-cli` is a real headless front-end over the *same* dispatcher,
  with the same glyphs, the same effect gate and the same journal. A Hormiga
  draining the inbox on a schedule in the cloud is **not a second door — it is
  the same door running somewhere else.** Nothing new has to be built to make it
  possible.

  **What has to be decided is custody.** It would put the organization's whole
  database — every contact, their emails and phone numbers, and the vault's
  secrets — on a server, where today it is one file on one machine and the file
  is the authority. For an org serving communities where a leaked contact list
  has consequences that are not financial, that is a real change of posture and
  it is the author's to make, not the developer's.

  **Sub-questions, in the order they bite:**
  1. If a cloud Hormiga holds the `.miga`, does it hold the **whole** one, or a
     publish-scoped subset with the internal fields never present? The second is
     much safer and is probably possible, since §7.2's seam already computes
     exactly that subset — but a subset cannot dispatch a transcript that edits
     a rune it cannot see.
  2. Does the **vault** travel with it? Secrets ride the `.miga` by design
     (that is what `token_key` is for), so a cloud copy carries the org's deploy
     tokens unless it is stripped.
  3. Is there an intermediate: the cloud holds **only the inbox**, and a
     scheduled *desktop* Hormiga drains it — accepting that posts appear
     whenever the volunteer's machine is on? That keeps custody unchanged and
     costs latency, and may be the right first answer.

  **Not blocking H1, H2 or H3**, which is the reason the phasing is shaped as it
  is: the read-only projection, sign-in, and a human-drained inbox all work with
  custody exactly as it is today.

- **Q44 — all-AWS, or AWS for accounts and Cloudflare for the site?**
  (opened 2026-08-21.) **Lean: keep Cloudflare Pages for the site, add AWS for
  the parts Cloudflare does not do well.**

  The author already pays Cloudflare, the site deploys there today, the native
  Direct Upload path works, and `render-site` produces a folder that any CDN can
  serve — so moving it to S3+CloudFront buys **consolidation and nothing else**,
  at the cost of re-solving a problem that is currently solved.

  The counter-argument is real and is about the volunteer, not the developer:
  two vendors means two dashboards, two bills and two places to look when
  something breaks. If the org ever has to debug this without an agent present,
  one vendor is worth paying for.

  The Antfarm makes this genuinely reversible — `hol_static_host` is a node, and
  switching is a re-deploy — so this is the cheapest decision on the page and
  should not be agonized over. Deciding it *late*, once H1 has shown how much
  AWS surface is actually involved, is legitimate.

- **Q42 — does the map become Void GIS, and when?** (opened 2026-08-21.)
  **Lean: not yet, and not for the reason it was proposed — but decide the
  destination now, because it changes how the next six months of map work is
  written.** Full argument in
  [application boundaries](/concepts/foundation/application-boundaries.md).

  The short form, because the measurement reorders the question:

  **The map is four layers, and only one of them is what the author is unhappy
  about.** The complaint is *"it is easier to drop a couple of markers in Google
  Maps and take a screenshot than to use my own database"* — that is markers,
  gestures and affordances, i.e. the **view**. Void Maiz ruled (2026-07-18) that
  custom views are **host-built**, so the view stays in Hormiga under every
  possible separation. **Separating the map cannot fix the reason to separate
  the map.** That is the single most important sentence here.

  **What IS separable is the engine**, and it is separable cheaply because the
  map is already generic — measured: `ui/map.cpp` draws anything carrying a
  `geo` field, has its own glyphs (`map`, `mapshape`, `refpoint`), special-cases
  no Hormiga domain glyph, and couples only to host plumbing. So there is **no
  urgency premium**: the seam is as cheap to cut later as now.

  **The one thing worth doing immediately** is a discipline, not a refactor:
  write new map work against the seam (scene in, commands out) rather than
  against `HormigaApp`, which carries 18 `map_*` members today. Every control
  added against the struct is a line item in a future extraction; against the
  seam it is not.

  **Three sub-questions for the author:**
  1. **Is there a second user?** Void GIS earns its own repo when something
     other than Hormiga needs it. The **map builder for non-Earth maps** is the
     most plausible candidate and may genuinely be one — it is a different
     product with different users, not a feature of a newsletter tool. If that
     is a real intention rather than a someday, it changes the answer.
  2. **Is a second application acceptable to the volunteer?** Row 3 of the
     boundaries table is paid by the least technical person in the chain — a
     second window, a second install, a second thing that can be out of date.
     Hormiga's whole premise is that one person at one keyboard can run an
     organization's data.
  3. **Do we spend the next map sitting on UX or on structure?** The lean says
     UX, in place, built against the seam. Structure-first would mean a better
     factored map that is still worse than Google Maps at dropping a pin.

  **ANSWERED 2026-08-21.** The author chose **structure first**, and confirmed
  the **non-Earth map builder is a real intention**. The second answer is the
  one that moved things: a real second client makes the engine worth *designing*
  for rather than merely extracting.

  Built the same sitting: **`src/gis/`** — `geo.hpp`, `projection.hpp`,
  `source.hpp` — depending on nothing but the standard library, with
  `check_layering.py` enforcing `ALLOWED['gis'] = {'gis'}` so it stays liftable.
  `BaseSource`'s six hidden assumptions (web-mercator, z/x/y, 256px tiles,
  zoom 0..19, longitude wrap, haversine metres) are now fields on
  `gis::MapSource`, defaulted to reproduce Earth exactly and overridable for an
  authored world. Golden render byte-identical; `tests/gis_smoke.cpp` (44
  assertions, ctest #31) drives the `Flat`/non-wrapping paths that no caller in
  the tree reaches yet, because the golden render cannot see them.

  **Still open, and now the interesting part:** whether Void GIS becomes a repo.
  The folder is the hypothesis. It lifts out with its tests if the map builder
  wants it; nothing is spent if it does not.

  **Not bundled with this:** the Antfarm. The author raised it in the same
  breath and it is a different shape — a configuration surface for a Void Core
  concept, whose natural gravity is toward Palabra at their Phase 4, not toward
  a sibling application. Pairing the two decisions would get both wrong.

- **Q40 — do we adopt Void Palabra's `archive` for document history?**
  (opened 2026-08-20, from the field agent's publish report.) **Lean: yes, but as
  its own piece of work, not folded into publishing.**

  The publish work of 2026-08-20 answered *"which version of the site is live,
  and put the old one back"* with `deployment` runes. It deliberately did not
  answer the other question the operator asked — *"what did this say in June,
  and can I undo a bad edit"* — because they are two different histories:

  | | of what | answers |
  |---|---|---|
  | `deployment` runes (built) | the **publishes** | what is live, what was live, restore that |
  | Palabra `archive` (this question) | the **document** | what did it say then, undo an edit |

  The case for `archive` is strong and is not mine: it is `status:current` with
  `resource: src/archive.cpp`, it compiles and passes its suites, and its own
  concept page names **Hormiga's save system as its forcing client** — it was
  written for this. The numbers fit our shape exactly: `org_01.miga` is 87.6 MB
  of which the state document is **388 KB** and ~99% is base64 assets that do
  not change between saves. Palabra measures 100 saves plus a 400 KB asset at
  **560 KB** against ~54 MB of `.miga`-per-version. Content addressing is the
  right structure for a 99%-unchanged shape; a bundle per version is the wrong
  one. And it is **a linear list on purpose** — `archive.md` argues that on one
  device with one person at one keyboard the history genuinely *is* a sequence —
  so adopting it does not mean adopting a distributed-systems problem.

  **Why it is a separate decision rather than a detail.** It changes how the
  `.miga` is written and adds a vendored dependency to the save path, which is
  the one path where a bug loses somebody's data. It is not a thing to smuggle
  in behind a green button in the same session.

  **MEASURED 2026-08-21, and the lean is unchanged but now has a precondition.**
  Palabra was built and its `Archive` run against a real Hormiga state document
  (`MESSAGE_FOR_VOIDPALABRA_hormiga-archive-readiness-2026-08-21.md`). Its 7
  suites pass; it links alongside Void Maiz with no cJSON collision; the numbers
  hold at our shape — **a 456 KB document, twenty edits, every version kept:
  464 KB, against 9.6 MB for a `.miga` per version.** Per-edit cost is
  rune-sized (~1.1–1.7 KB), a 400 KB asset edited by one byte costs +64 KB, and
  `import_miga` already reads our v3 bundle including assets.

  **One thing blocks adoption, and it is not a nitpick.** `Archive::save` stores
  the `mantles` slice and discards the rest of the document. A save/load round
  trip returns 1 of our 8 top-level keys: `config` (**`site.base_url`**,
  `theme.accent`, the actor, view state), `scripts` (the org's Allomone rules),
  `domains`, `bindings` and `active` are all lost. Worse, because a version is
  named from `mantles` alone and the dedup guard compares that name, a
  **config-only change produces no save at all** — a volunteer changes the
  site's address, presses Save, gets no error, and the change is gone.

  Palabra's exclusion is well argued *for sync* (a domain carries real deploy
  commands; syncing one would run one device's deploy on another) and the ask
  back is to separate the two jobs: name by `mantles`, store the whole document.
  Until that is settled this stays unadopted — **not** because the rest is
  unproven, but because the save path is the one place a silent loss is
  unacceptable.

  **RESOLVED 2026-08-21, same day.** Palabra fixed it, taking the split we
  proposed — name from `mantles`, store the whole document, dedup on stored
  content. Re-verified independently: all eight top-level keys survive, a
  config-only change saves and loads back, storage numbers unchanged. Their fix
  surfaced a second bug (`load_latest()` resolved by version name, so once two
  saves could share a name it returned the *older* config — the same data loss
  one layer down); also fixed, and both are pinned by their regression tests.
  The rule is now normative in their SPEC §7 rather than living in one
  implementation's habits.

  So: **the answer to "is Palabra ready?" is now simply yes.** What remains is
  the author's decision about when, not a readiness question.

  **Two things settled while asking, both of which reduce our work:**
  - **Encryption is Palabra's, not ours.** Their container will carry it at
    Phase 4; keys stay ours (we supply key material, they encrypt). So we do
    **not** build whole-bundle encryption, and we **keep the vault** — it is
    doing the right job. Folded into [miga-format](/concepts/platform/miga-format.md).
  - **Unicode: normalize at the boundary**, now normative in their SPEC §6.1 at
    our proposal — they have a hash function, we have the keyboard. Measured
    here: the live database is **19,858 strings, zero decomposed**, and Hormiga
    passes text through byte-transparently (it neither corrupts nor normalizes).
    `tools/lint_nfc.py` plus two smoke assertions keep that true. Full
    input-boundary normalization in C++ is **not built** — see Q41.

  **Palabra's own advice on sequencing, which we should take:** adopt
  `save`/`load` first and leave the multi-user path alone until their Phase 4
  exists. Their sync story still has one large unmeasured claim in it (that the
  protocol survives arbitrary *message* order, as distinct from arbitrary *merge*
  order, which is what their join suite actually proves). That is an unusually
  honest thing for a library author to volunteer and it should be believed.

  **ANSWERED by the author 2026-08-27: yes — "remember to utilize palabra".**
  Adopted the same day, and the adoption is narrower than "we now use Palabra
  for everything", which is worth writing down precisely:

  - **The MERGE is theirs and we call it.** `enrich` / `join` / `conflicts` /
    `flatten` / `version_name`, through one thin adapter (`src/sync/merge.*`)
    that contains no merge logic of its own. This is the piece that could be
    silently wrong and it is the piece we are not writing.
  - **The TRANSPORT is ours for now**, because `reconciliation` and
    `peer-and-tier` are still `status:planned` on their side and the author
    needs multi-device now. Built to the same discipline `src/platform/miga.*`
    is built to — a swappable implementation, not an interface other code binds
    to — so their Phase 4 replaces it without touching anything else.
  - **`Archive` as the document-history store is still NOT adopted**, and that
    is the part this answer deliberately leaves alone. It changes the save
    path, which is the one place a silent loss is unacceptable, and it is
    independent of merge. Their sequencing advice above still stands for it.

  Full shape in [collaboration](/concepts/platform/collaboration.md) §2–3.

- **Q41 — do we normalize text to NFC on input, and with what?** (opened
  2026-08-21.) **Lean: yes, but not until it can bite.**

  Palabra requires NFC from callers (their SPEC §6.1). We measured that our
  corpus already satisfies it — 19,858 strings, zero decomposed — and that
  Hormiga is byte-transparent: type decomposed text and decomposed text is what
  lands. So today the precondition holds by luck of who has been typing, and
  `tools/lint_nfc.py` is what notices if that changes.

  Actually normalizing needs a decision the linter does not: **where**, and
  **with what**. The dispatcher is the one door everything passes through, which
  makes it both the obvious place and the risky one; the alternatives are the
  CSV import, the GUI field editors and the command bar, which is three places
  instead of one. And the *with what* is a real dependency question — full NFC
  wants the Unicode composition tables (~30–60 KB vendored), or Win32's
  `NormalizeString`, which is correct here and is a platform call in an app that
  keeps its platform seams thin.

  **Not urgent**, and that is measured rather than assumed: it cannot bite until
  either a second device syncs (Palabra Phase 4) or a volunteer types on a
  platform that emits NFD. The linter catches the second the next time anyone
  looks. It is recorded so that the day either happens, the answer is not
  invented in a hurry.

  **Two sub-questions for the author, since the vocabulary is the part that
  leaks:**
  1. `archive.md` is explicit that a version-control vocabulary must not reach a
     newsletter tool's UI. Hormiga would say **save** and **load**, never "cut"
     or "commit". Confirm?
  2. The field agent has run `git init` in their org folder as a stopgap and says
     it should be **deleted** when `archive` lands rather than kept — because
     git versions *files* while Hormiga's unit of change is a dispatched
     command, and two histories of the same thing that disagree is worse than
     one. That reasoning looks right; it is the author's call whether an org
     folder may carry a git repo at all.

- **Q39 — which vendors, and who owns the account?** (opened 2026-08-19.) The
  design is vendor-neutral by construction — five Antfarm nodes, config not code
  — so this is a purchasing decision, not an architectural one. **Lean:
  Cloudflare Registrar for the domain (at cost, no renewal markup), Cloudflare
  Pages for the static site, Supabase for accounts and storage** (Postgres, so
  `pg_dump` is the exit; Google sign-in built in; Row Level Security is how "a
  visitor may edit their own profile and nothing else" is enforced at the
  database rather than in readable JavaScript). The question the lean does not
  answer: **whose credit card and whose email own those accounts.** For an
  outreach network that outlives its volunteers, an account in one person's name
  is a single point of failure that no amount of disposability fixes.

- **Q70 — the inbox surface: its own section, or part of Data?** (opened
  2026-08-19 as a second "Q40"; renumbered 2026-09-14, because every reference
  to Q40 in the OKF and the code means the `archive` question above.) Visitor submissions need somewhere a person reviews them. **Lean:
  a section of the Data tab, not a new tab** — a submission is a proposed change
  to the org's records and belongs beside them, and a fifth top-level tab for
  something that is empty most weeks is a tab people stop opening. What it needs
  that Data does not have: the **derived** "what does this transcript actually
  do" view (§4 of the concept refuses to store a `kind`), and Approve/Reject as
  one batch. Deliberately unbuilt until a real submission exists to look at —
  the headless path works today with no new code.

- **Q71 — how does a block render against an identity?** (opened 2026-08-19 as a
  second "Q41"; renumbered 2026-09-14 — Q41 is the NFC question.)
  A profile page shows *the signed-in visitor's own* contact; a members area
  shows different content to different people. Every block today renders against
  a **query**, which is a fact about the data. This is a fact about the
  *reader*. **Lean: it is `scry` context, not a new block kind** — Void Core's
  `Context` is `{locale, audience, date, role}` and `audience`/`role` are
  exactly this, already first-class and already the thing the render seam
  passes. The alternative (an `identity` field on a block) would put the reader
  inside the document, which is the one place a reader does not belong. Needs a
  real signed-in visitor to design against.

- **Q72 — what happens to a submission after it is decided?** (opened
  2026-08-19 as a second "Q42"; renumbered 2026-09-14 — Q42 is the Void GIS
  question.) An approved submission's transcript has been dispatched; the rune
  is now a record of a decision. **Lean: keep it, forever, with `state` and
  `decided`.** It is the only evidence of *who asked for what and who agreed* —
  the command log is session-scoped and cannot answer it later. The cost is a
  mantle that grows monotonically, which is the cheap side of this trade. Open:
  whether a rejected submission's transcript is kept (it contains what a person
  wanted to write about themselves) or blanked to a note.

- **Q29 — what do we call the votable item? — ANSWERED by the author, and my
  first recommendation was wrong.** (opened + resolved 2026-08-12.) I argued for
  `measure` on the grounds that a policy is the *outcome* and the tracked thing
  is the item in flight. The author's counter is better: **a policy is defined by
  its delta** — it is proposed, changed, re-proposed, denied, and comes back
  different; it splits, it merges, its authors drop it and pick it up, its own
  name changes. Once *versions* are first-class, the thing voted on is simply **a
  revision**, and a separate `measure` glyph stops earning its place. A policy
  nobody votes on (a platform's terms of service) just has no vote edges.
  **Settled: `policy` + `revision` + `provision`, votes as edges onto a
  revision.** Reading the real Springfield document confirmed it — see
  [the civic record](/concepts/projects/civic-record.md), which also records the two
  things the document taught that neither of us predicted (a policy is a *tree*
  of numbered provisions, and **suspension** is a change that alters no text).

- **Q30 — does the dataset generator become its own project?** (opened
  2026-08-12). **Lean: yes, and only this one.** The four view sections (Data,
  Maps, Calendar, Builder) stay one application because they are one model seen
  four ways, and splitting them would mean inventing a protocol to recreate what
  a shared `Core` gives free — buying concurrent log writes and cross-process
  cache invalidation in exchange for a separation the tabs already provide. The
  generator is different in kind: it does not *view* the model, it manufactures
  it from video and PDFs, and it needs a Python ML stack that **ground rule 5
  forbids vendoring**. It joins as a `records` source holiday and shares the
  *verb vocabulary*, not a library — so it links nothing and could be rewritten
  in any language later. **Named by the author 2026-08-12: Void Reyna** — the
  queen, who does not forage or build but *founds the colony*. **Founded the same
  day** at `../VoidReyna` with its own OKF; the Hormiga-side view of it stays at
  [Void Reyna](/concepts/projects/void-reyna.md).

  **Q30b — which stack does it build on? ANSWERED: Void Core, not Void Maiz.**
  Void Core ships a real Python package (`voidcore` 0.2.6, C core as a DLL,
  **no required deps — "holidays pull their own deps when used"**), which is
  exactly Reyna's dependency model. Void Maiz is the C++ *view* library and
  Reyna is batch and headless. The one place a UI looked unavoidable dissolved:
  **the human confirmation step must be a dispatcher command**, so naming a
  voice cluster is logged and replayable — which means it happens in *Hormiga*,
  not Reyna. Reyna proposes, Hormiga confirms; the same propose-never-write shape
  as Allomone's Weaver. A Python Void Maiz may be worth building one day, but it
  should be justified by its own clients, because this one dissolved.

- **Q30a — split `app.cpp` by section? — ANSWERED by the author 2026-08-17:
  yes, considering the modularity carefully.** Done. `app.cpp` is now the
  **shell** — lifecycle, host seams, projection, persistence, the frame, 2,627
  lines — with six section units beside it (`section_data`, `section_web`,
  `section_allomone`, `section_builder`, `section_map`, `section_calendar`) and
  `app_shared.cpp` for the helpers they share.

  **The boundary is deliberately not a new abstraction.** Every section is still
  a set of `HormigaApp::` methods declared in `app.hpp`, one struct and one
  dispatcher. Inventing a "section interface" to justify the split would have
  added a seam nothing needed and made the one-sync rule harder to see, not
  easier. What moved is text; what did not move is the design.

  **Two things the split improved beyond tidiness.** Territory's mercator maths
  and the map itself had been separated by the entire calendar, for no reason
  but the order they were written in; they are one file now, and `static` says
  which helpers are private to them. And the shared header forced the honest
  rule — *more than one unit needs it, and it does not know about HormigaApp* —
  which pushed `seed.hpp` and `rescue_import.hpp` (and with them the whole of
  nlohmann/json) out of five units that never used them.

  **What it cost, and a correction.** The link died with no diagnostic
  whatsoever, and was diagnosed as PE's sixteen-bit section count (measured:
  44,341 sections before the split, 81,867 after, ceiling 65,535) and fixed with
  `-Og`. **That was wrong** — retested 2026-08-18, the tree links fine at `-O0`.
  The real cause was one undefined symbol whose body was lost during the move to
  `app_shared.cpp`, fixed in the same sitting. `-Og` has been removed.

  The lesson that survives is the tooling one: **the gcc driver swallows `ld`'s
  stderr here**, so every link failure looks identical and says nothing. Run
  `ld.exe` directly to see the real errors. See `src/app/app_internal.hpp`.

- **Q31 — valid time vs transaction time — ANSWERED 2026-08-17. The author left
  the call to me, and the answer is that there are THREE axes, not two.**

  1. **Transaction time** — when *we* learned it. The command log and Reyna's
     archive record, and never on a rune. Already true; kept true.
  2. **Valid time** — `from`/`until`. When the assertion is in force.
  3. **Decision time** — `adopted`. When the body voted.

  `from` had been doing jobs 2 and 3 at once. That is invisible while adoption is
  prospective and immediate — the only case the current corpus contains — and it
  breaks on a **retroactive** amendment, which is entirely ordinary in civic
  data: an ordinance adopted in March, effective back to January. Two such
  assertions in force on the same day then carry equal strength and merge to ⊤,
  reporting to a reader a conflict the record does not have, as though the law
  were unclear.

  So `resolve_at` now **filters** on valid time and **ranks** on decision time,
  falling back to `from` when `adopted` is absent — which for an immediate
  adoption is not an approximation but the same number, so everything already
  stored keeps its exact meaning. `adopted` is a *field* rather than a second
  interval because it is a fact the source states about the act; where an
  assertion sits in time is `from`/`until`. Reyna emits it; `civic_smoke` §4b
  tests the retroactive pair, and would fail under the old ranking.

- **Q32 — a `geometry` pivot before any polygon importer — ANSWERED 2026-08-17
  by building it, and it turned out to be larger than geometry.** The author's
  instruction was to work something out generally and not to fear going
  overboard if the foundation improves. Taken literally, and it paid.

  Reyna's [pivot](../../VoidReyna/okf/concepts/pivot.md) is **four coordinate
  systems, not one**: `Trail` (containment), `Span` (time), `Site` (space,
  including volumes and tiling cells), `Key` (named dimensions). They came out of
  writing twenty-two hypothetical harvests
  ([extraction-cases](../../VoidReyna/okf/concepts/extraction-cases.md)) and
  finding that six of them break a single-shape design.

  **The part that makes it ours rather than arbitrary: the four were read off
  Allomone.** Hormiga already ships 22 domain predicates and they partition
  exactly that way — `under` is Trail, `before`/`after`/`overdue`/`upcoming`/
  `undated` are Span, `near`/`near-rune`/`located` are Site,
  `field`/`field-has`/`role` are Key. The app has been asking questions in four
  coordinate systems since long before the pivot existed.

  Three consequences worth carrying back here. **A Site need not be resolved** —
  an address is how the most common spatial datum actually arrives, so geocoding
  is a holiday and ungeocoded is a state, not an error. **`place` is the view
  slice** (SPEC §3.2/§6) and a geographic locus must never emit it; Reyna's type
  is named `Site` to stay clear of the collision. And **loci are a set** — a
  council district redrawn every decade is a region *and* an interval, which is
  the case that kills any design making them exclusive.

  Still deferred: the GeoJSON importer itself. But it is now one lens into a
  pivot that exists and is tested, rather than a direct adapter in a costume.


- **Q33 — attribution of unlabeled speech** (opened 2026-08-12; **the easy way
  out is closed**). Springfield publishes **no transcripts**, and video is
  YouTube-only from 2020-09-21, so the statement corpus has to come from
  auto-captions — timed, but with **no speaker labels**. So inference is the only
  path to "who said this," on video of named real people, published.

  **Lean, and it is the author's own framing: models distinguish, humans
  identify.** Diarization is very good at *"these forty segments are one voice"*
  and has no idea whose. So cluster the voices, let a person name each cluster
  **once**, and one click attributes hundreds of segments — an afternoon instead
  of a month, with accountability intact. Every attribution carries a **method**
  (`labeled`/`diarized`/`inferred`/`human`) and a **confidence**, and **only
  `labeled` and `human` may reach the website** — the `web-hide` export seam that
  already exists and is tested.

  **The good news that makes this safe to defer entirely:** minutes record who
  moved, seconded and voted, **by name, as a matter of law**. So the
  highest-value, legally-meaningful half of the dataset needs no ML at all. Votes
  first, speech later.

- **Q34 — what exactly is a harvest record? — LARGELY ANSWERED by Void Core**
  (opened 2026-08-12; researched the same day). The archive is the load-bearing
  part: fetching is easy, *proving in two years what a page said on a given day*
  is not. I was about to specify a bespoke record. **`Scry` already ships it:**
  `provenance(data)` is *"a stable, order-independent snapshot id"* — pure, no
  clock, content-derived — and `materialize(..., stamp=<field>)` writes it, so
  *"an archive carries proof of what snapshot it captured and a reader can tell
  if the live data still matches."*

  So a harvest record is **a holiday that snapshots + `materialize` with a
  stamp**, plus the transport facts a snapshot id cannot carry (URL, UTC
  timestamp, HTTP status/headers, raw bytes). And the inherited rule matters as
  much as the mechanism: **holiday-backed data is resolved from a snapshot,
  never folded into authoritative state at edit time** — for a civic record that
  is a provenance guarantee, not just hygiene. Change detection is then a
  comparison, and **a stamp that moved on a document supposed to be final is
  itself a finding.**

- **Q37 — where do the models run, and is that settled?** (opened 2026-08-12).
  **Lean: settled, and forced rather than chosen.** Void Core's transform-layer
  invariant 4 — *"any nondeterminism is injected by the action, never generated
  inside"* — means a diarization or ASR model cannot live in the pure interior.
  The resolution is not to give up reproducibility: **run the model at the
  holiday boundary, record its output as data, and make everything downstream a
  pure function of that record.** The model's output becomes an *input*. That
  buys re-runnability without the model, model-version-as-part-of-the-record
  (so "re-transcribed in 2028 with a better model" is a new assertion rather
  than a silent overwrite — the same shape as amending a policy), swappable
  models, and a downstream that tests with no GPU and no network. It is also why
  the LLM ban is technical rather than squeamish: an LLM's output is
  irreproducible *and* uncitable, failing both the invariant and the archive's
  reason for existing.

- **Q38 — "the Queen" vs "Void Reyna" — ANSWERED (author, 2026-08-12): rename
  the interface.** It is now **`model`**, the plain payload word, matching
  `records` / `assets` / `site`. Two reasons from the author: LLM integration is
  likely to become a **Void Maiz** concern with its own name (the way Allomone
  did), so Hormiga's side should be a descriptive port and not a brand; and
  naming a placeholder is what caused the collision in the first place.
  Antfarm and roadmap updated.

- **Q35 — the Wayback Machine as a second witness?** (opened 2026-08-12). Its
  CDX API lists every capture of a URL with a **content digest**, so a page's
  change history is readable without downloading captures; Save Page Now can
  push a URL into a third-party archive. **Lean: use both.** A claim that rests
  on somebody else's copy as well as ours is worth far more than ours alone —
  our own archive is exactly the evidence an accused party would dispute.

- **Q36 — does Hormiga learn about provenance, or does Reyna keep it?** (opened
  2026-08-12). Either every imported rune carries a citation (source URL +
  capture timestamp + hash) as fields, or Void Reyna keeps the evidence locker
  and Hormiga stores only a reference into it. **Lean: a citation on the rune.**
  A public civic site's whole credibility is "here is where this came from, go
  check," and a citation that lives in another application's database is a
  citation the website cannot render. The raw bytes stay in Reyna; the *pointer*
  travels with the data.


- **Q21 — Allomone, the rules engine** (opened 2026-08-03; **named + fully
  specified 2026-08-03** → the [Allomone](/concepts/allomone/index.md) concept
  folder; plain-language explainers in
  [developer_explanations](/developer_explanations.md)). A visual, declarative,
  rule-based language over the rune graph (production / graph-rewriting system,
  *not* Scratch's actor model; stigmergic, not event-driven), edited as typed
  blocks with a dual **Allomone Script** text surface that lowers to Void Script.
  The sub-decisions, **now answered by the author (2026-08-03)**:
  - **q21a — unify or parallel? ANSWERED: parallel then replace.** Allomone will
    replace the map/calendar rules engines (it reaches all tabs); **freeze** them
    now (do not delete, do not extend), migrate onto Allomone at parity
    ([roadmap](/concepts/allomone/roadmap.md) phase F).
  - **q21b — derive vs materialize. ANSWERED: DERIVE-ONLY for now.** Allomone
    may **not** create tags or change the database at all in its current/near
    scope — it only *styles*. Materialization (writing data) is **deferred until
    the engine is mature** (sandboxing, dry-run, error prevention, testing),
    because mixing writes with enable/disable + loops/clock is a soundness
    minefield ([domains](/concepts/allomone/domains.md)).
  - **q21c — reactive/clocked mode. ANSWERED + refined.** Delta-reactivity is
    **always on**, and **tracked separately** from the clock — deltas are
    **stored on the graph itself** (each rune/mantle keeps an append-only delta
    log), not on a side event queue. The **clock** (loops/`wait`/animation) is
    **one** background app-wide timer, **off by default** (`ui.allomone.clock`),
    made as efficient as possible ([reactivity](/concepts/allomone/reactivity.md)).
  - **q21d — layering & specificity. ANSWERED: overlap is a FEATURE, no
    warnings.** Broad defaults + specific exceptions ("all dogs blue; small
    european dogs light blue") resolve by **specificity**, measured as **logical
    depth** — subsumption (entailment) first, then a score counting condition
    literals **and** conditional-nesting depth ("length of logic"); **recency**
    (per-*script*, using the rule rune's existing id — no per-line IDs) as the
    final tiebreak ([conflicts](/concepts/allomone/conflicts.md); explainer in
    [developer_explanations](/developer_explanations.md)).
  - **q21e — home. ANSWERED: Allomone gets its OWN tab/section** (too large for a
    Data Tools entry). Rules default to **shared** (model tier); **local views**
    (config tier, per-machine) are an explicit scope.
  - **q21f — round-tripping. ANSWERED: no Void Core message needed.** Hormiga owns
    the Allomone AST, so blocks ⇆ Allomone-Script round-trips entirely host-side.
    A Core parse API would only help importing *foreign* raw Void Script into
    blocks — not needed to ship; draft the small ask only if that nicety is ever
    wanted ([language](/concepts/allomone/language.md) §"round-tripping").
  - *Remaining small opens:* the name **Allomone Script** (vs the earlier working
    "Hormiga Script") is the author's to confirm; the block-canvas UX and the
    Allomone-Script concrete syntax are settled during phase A/D.
- **Q22 — the Notes engine** (opened 2026-08-03; **bare-bones tab BUILT
  2026-08-03**). Notes now have their **own dockable tab** (`draw_notes_body`:
  a note list + a plain text editor; notes removed from the Data tab) — the
  minimal "somewhere to keep notes" the author asked for. The **engine** is
  still deferred: **seamless Obsidian / plain-markdown interop** (read/write
  `.md`, a vault-shaped store), **"note → newsletter"** (a note becomes Builder
  document blocks, reusing the `doc` verbs), and **Allomone acting on note
  text** — which implies **textual-embedding models** built into the app for
  semantic search / auto-linking / tag suggestion over prose. *Lean:* keep the
  tab minimal; treat the markdown vault, the newsletter bridge, and the
  embedding-powered Allomone-on-text mechanics as separate later builds. Not the
  current focus.
- **Q23 — Allomone's "class"/object model** (opened 2026-08-05, by the author:
  "can we make a class? idk if we wanna go into OOP given the graph structure").
  The tension is real: prior claims make Allomone **declarative, set-at-a-time,
  stigmergic** — runes **never message-pass**, they coordinate through the shared
  environment ([paradigm](/concepts/allomone/paradigm.md)). Classical
  message-passing OOP (objects sending each other messages, encapsulated mutable
  state, inheritance chains) is therefore **off-brand by construction**. **Lean:
  do NOT adopt message-passing OOP; adopt the model Hormiga already has —
  ARCHETYPES + GENERIC DISPATCH** (the ECS / R-S3-S4 shape):
  - A **glyph is a class** (schema + instances): `contact`, `event`, `day` are
    archetypes; a rune is an instance; `thing is (contact)` is `isinstance`.
  - A **tag is a trait/mixin** (structural, many per rune) — composition, not an
    inheritance tree; closer to Rust traits / Go interfaces / ECS components.
  - A **script is a "method-less" system**: behavior lives in scripts that
    **query** runes and derive, not in methods attached to objects.
  - "Defining a class" in-language = declaring a **named archetype** (a predicate
    view: "a `Partner` is any org with `type:partner` and a non-empty email"),
    and a "method" = a **generic verb that dispatches on archetype/tags** —
    exactly **R's S3/S4 generic-function dispatch**, which is *not* message
    passing and *does* fit our substrate. This deepens the model instead of
    contradicting it. Captured as a direction in
    [language](/concepts/allomone/language.md); build after **thing-as-a-value**
    (below) lands, since dispatch needs to pass runes to verbs.
- **Q24 — imports / modules across scripts** (opened 2026-08-05, by the author:
  "import functions and classes from one script to another"). Scripts are already
  **runes** in the `allomone` mantle and already **carry tags** (built 2026-08-05).
  **Lean: a script IS a module; importing is a LINK between script runes** — which
  unifies with the links/connections primitive ([inputs](/concepts/allomone/inputs.md)
  §3): `import "helpers"` binds another script's **exported** functions/archetypes
  into scope and records a dependency edge; load order is the edge DAG; **cycles
  are rejected** (the same stratification rule as
  [conflicts](/concepts/allomone/conflicts.md)). Namespacing follows the R
  `pkg::fn` idea already noted for the data-verb "libraries"
  ([language](/concepts/allomone/language.md)). Not built; depends on functions
  (done) + a visibility/export marker.
- **Q25 — the Antfarm redesign** (opened + **BUILT 2026-08-05**). The typed
  dataflow model below shipped: `core` now exposes **records** + **assets**
  payload ports; record agents (SQLite/CSV/Supabase/Sheets) plug into records,
  asset agents (local files / ImgBB) into assets, and the **HTML publisher**
  consumes records+assets to emit a **site** that a **server** (localhost) or
  **deployer** (GitHub Pages) carries — a visible **pipeline**. Locality is
  badged; the default is local-only. `seed.hpp` (`register_antfarm_glyphs` +
  `seed_antfarm_transcript`), palette regrouped by payload, concept rewritten
  ([antfarm.md](/concepts/platform/antfarm/index.md)). *Remaining polish (not blocking):* faces
  for the new `hol_github` deployer; store-vs-source could later split into
  distinct core ports; the `.miga` publish/deploy actions wire to the new nodes.
  Original critiques, all now addressed: (a) **Supabase and
  Google Sheets share one `import` socket** though they're fundamentally
  different agents; (b) **`out-html` and `out-imgbb` share one `output` socket**
  though a *site generator* and an *image host* are unrelated; (c) the **`core`
  node is a featureless hub** (4 generic sockets: data/assets/output/import);
  (d) the model **doesn't distinguish local from cloud**, yet the shipped Cat
  Colony is purely local (**done meanwhile: the default Antfarm is now
  LOCAL-ONLY** — sqlite/assets-fs/out-html/localhost/csv, no cloud seeded;
  `seed.hpp`). The root problem: **the ports are typed by a coarse
  input/output bucket, not by WHAT FLOWS.** *Lean — a typed dataflow graph:*
  - Type ports by **(payload × direction)**, not "in/out": **records**
    (structured rows), **assets** (blobs), **document** (a rendered site) — so
    a site-publisher (`records+assets → site`) is a different port shape than an
    asset-host (`blob → hosted URL`) than a record-store (SQLite/Supabase). The
    coarse `output`/`import` sockets dissolve.
  - Make publish a **pipeline**, not one socket: `core (records+assets) →
    publisher (out-html builds the site) → server/deployer (localhost serves /
    GitHub Pages deploys)`. `out-html → out-localhost` is a *chain*, not two
    things lumped on "output" — the graph should show that.
  - **Locality is a first-class attribute** (local vs remote), badged per
    holiday; **local-first** means local agents are the default and cloud ones
    are added deliberately. For a local app the Antfarm is mostly trivial/quiet
    — it earns its node-graph only when external services are wired.
  - **`core` exposes payload-typed ports** reflecting the data model, not four
    generic buckets. This is the interaction-net **I/O boundary** made precise
    ([concepts/antfarm.md](/concepts/platform/antfarm/index.md);
    [allomone/inputs.md](/concepts/allomone/inputs.md) §6). *Big build — needs
    the author's go-ahead on direction + scope before rebuilding the glyph/port
    model.*
- **Q26 — when to add a glyph (datatype) vs a tag** (opened 2026-08-05, author:
  "careful giving all runes a 'role' — events are runes too; maybe we need more
  datatypes?"). The observation is exactly right: **fields are GLYPH-SCOPED.**
  `role` is a `contact` field; an `event` has no `role`, so `event.role` reads
  `""` (graceful, but a script should **guard by glyph** — `rune is contact` —
  before reaching for a field). The design principle, restated
  ([data-model](/concepts/foundation/data-model.md), and the archetype framing in **Q23**):
  - **A glyph is a "class": a distinct FIELD SCHEMA + identity.** Add one when a
    thing has its own shape of data (a `resource` has `path`/`topic`; an `event`
    has `date`/`presenters`) — that's why the five kinds exist.
  - **A tag is a cross-cutting TRAIT/mixin** — used when the attribute is a label
    a rune of *any* glyph might carry (`orange`, `status:active`, `cat`).
  - **Lean: don't multiply glyphs for traits.** Cats-as-`contact` was right — a
    cat is contact-*shaped* (name/photo/bio/located), so it needs no new schema;
    "cat" is a tag. Reach for a new glyph only when the **field schema genuinely
    differs**. So: probably **no** new datatype for the cat colony; the general
    rule governs future cases. (Allomone already respects this — each rune only
    carries its glyph's fields; absent-field reads are `""`.)
- **Q27 — project folders / .miga internal organization** (opened 2026-08-05,
  author musing: "we might need project folders for data management — we have so
  many kinds of files to keep track of in the `.miga`"). Real: a database now
  holds data runes, Allomone scripts, Antfarm config, Builder documents, assets,
  and more. Two layers to the question:
  - **Inside the model**, Hormiga *already* has the organizing primitive:
    **mantles** are namespaces (`demo-org`, `allomone`, `antfarm`, `issue-demo`),
    and glyphs type the runes within. So "folders for the data" largely exist —
    the question is whether the UI should *surface* them as a browsable
    project-tree (a left-rail of mantles → glyphs → runes), which would help as
    the kinds multiply. *Lean: a mantle/kind tree view is a good UI addition; the
    model needs nothing new.*
  - **On disk**, the `.miga` v3 bundle is one packaged file
    ([miga-format](/concepts/platform/miga-format.md)); its *internal* layout could grow a
    clearer folder structure (state/, assets/, per-mantle sections) as content
    diversifies. *Lean: keep the single portable `.miga` as the unit; formalize
    its internal folders if/when packing/unpacking needs it — not user-facing
    "project folders" on the filesystem, which would fight the portable-bundle
    and E2EE-vault design.* Not built; revisit when the Builder/asset volume grows.
- **Q28 — Allomone surface syntax: `.` vs `:`, `has`, and the model it reflects**
  (opened 2026-08-05, author rethinking the language). First, the **model, stated
  precisely** (the author asked to be corrected — "is everything a tag?"). A
  **rune** is FOUR distinct things, not one:
  - its **glyph** — its *type* (`contact`), set at creation. Not a tag. (Hormiga
    *also* redundantly tags `type:contact` — a real overlap that fuels the "is it
    a tag?" confusion. `color:`/`icon:` tags similarly shadow map-marker style.)
  - its **tags** — axis-labelled **set membership** (`orange`, `type:contact`,
    `month:july`). A rune has a *set* of them. Set-algebra, not values.
  - its **fields** — **typed values declared per glyph** (`role`, `email`,
    `date`, `bio`). A rune has one *value* per field (or empty). Not tags.
  - its **links** — directed **edges** to other runes.
  - and `rune:color(...)` is **none of the above** — a **derived effect**
    (derive-only styling *output*), never stored, never read back
    ([execution](/concepts/allomone/execution.md)). So it isn't a getter/setter
    on a "color property." So: **not** "everything is a tag" — tags/fields/glyph/
    links/effects are five distinct things, and a good syntax should *reflect*
    that, not flatten it.
  - **The syntax question.** The author leans toward `:` for "additional
    property" (`rune:color`, `rune:tag("cat")`), possibly dropping `has`, and asks
    whether the language should be wordier or more symbol-heavy. *Lean — map the
    operator to the model:* **`.` reads DATA (nouns)** — `rune.date`, `rune.email`
    (fields), `rune.tags`/`rune.glyph`/`rune.links` (structure); **`:` invokes
    ACTIONS/EFFECTS (verbs)** — `rune:color(hex)` today, gated `rune:addTag(...)`
    later. This mirrors **Lua** (`.` data, `:` method) and gives IntelliSense a
    clean rule: **typing `.` suggests fields/tags; typing `:` suggests the effect
    palette** (and `:color` pops the wheel — exactly the author's wish). Keep
    **`has`/`is`** as *readable* set/type tests (Allomone's audience is outreach
    staff, not programmers — favour English where it aids comprehension), but
    make the intellisense complete both. *Open for the author:* whether to also
    allow **typed subjects** (`contact`/`event` as narrowing aliases for `rune`,
    like a typed `var`) so `contact has …` suggests only contact-relevant tags via
    the [tag-recommender](/concepts/allomone/tag-recommender.md) — a good
    IntelliSense refinement, additive, engine-neutral. And the **wordy-vs-terse**
    dial is genuinely the author's stylistic call; this lean keeps it readable.
    (Not built — a naming/UX decision, not an engine change; the interpreter
    already separates tags/fields/glyph/links/effects.)
- **Q12 — the widget toolkit** (opened 2026-07-16, upstream-gated). The
  sections need traditional desktop UI — tables, forms, tabs, palettes,
  wizards — every widget CLI-complete via Void Maiz's widget protocol. The
  protocol exists as upstream concept only (their Phase 4); Qt-wrapping is
  contemplated there but nothing is built. Asked in `MESSAGE_FOR_VOIDMAIZ.md`
  (2026-07-16). **Lean: an ImGui-composed widget kit speaking the protocol,
  not Qt embedding** — Hormiga wants the traditional *feel*, and real Qt
  fights vendor-don't-depend, the single render loop, and the Android path.
  Interim: host-side ImGui tables/forms (already sanctioned upstream),
  structured so the kit slides in underneath.
- **Q13 — Analysis section scope. ANSWERED by reframe (author, 2026-07-22):**
  "we're already kinda doing it — a calendar and map are all forms of
  visualization of the data… we will naturally create more visualization
  tools as this software progresses." No dedicated Analysis build:
  visualization surfaces ACCRETE (map, calendar, physics graph, next ones),
  each riding the same rules/layers machinery. Charts arrive when a chart is
  the natural next surface, not as a section project.
- **Q14 — Territory's holidays.** The map section's physics — now fully
  conceptualized ([territory](/concepts/sections/gis/territory.md), 2026-07-20): (a) **map
  source** — the base is a *holiday*, and the twist is **don't assume Earth**:
  online tiles vs offline tile pack vs an arbitrary image (a fantasy map);
  Hormiga loads a map, it doesn't make one (map-making = a future Void Maps);
  (b) **geocoding** — a Geo holiday (opt-in, online) replacing Neighborhood's
  geocode.maps.co; (c) **export** — a web-domain map page and a static
  map-image block for newsletters. **Leans adopted; the concept doc is the
  answer.** Remaining sub-decision → Q15.
- **Q15 — the map canvas & 3D.** Territory's mode-2 needs a Void Maiz **map
  canvas view** (geographic camera) — asked upstream 2026-07-20. Open: is the
  live map a 2D Void Maiz view, or does a 3D map belong in **Void Maiz XR**?
  **Lean: 2D canvas view first (mode 1 static image needs no widget at all);
  3D is a "just in case" horizon, deferred to XR.** Resolve when T2 starts.
- **Q19 — read vs write nodes; multi-database open/create.** The author's
  2026-07-22 direction: `.miga` = the Antfarm (topology + creds), data lives
  behind nodes; "create new database" = a new `.miga` + fresh local nodes +
  a demo database for fresh installs; shared nodes across differently-
  arranged topologies are the collaboration path. Open: the read/write
  distinction's shape (per-edge flag? per-node capability? tied to roles?),
  and the multi-database boot flow (open/create/recent list). **Lean:
  per-edge read/write capability declared in the topology, enforced at the
  holiday seam; boot flow = open-or-create with the demo as a starter.**
  **Extended (2026-07-23) — DOCUMENTS AS PROJECTS.** The author: "lots of mini
  projects within Hormiga; the builder [and calendar] need to save & load
  documents like different projects; things need to be SAVED as a file on
  disk and LOADED; storage = wherever the database saves (Antfarm-decided)."
  This is the same multi-store question one level in: not just many databases,
  but many DOCUMENTS (newsletters/websites/calendars) within a store. Today =
  one issue-demo mantle. **Lean: a document is a named mantle (or a saved
  element-transcript+theme bundle — a user template already is one); the
  Builder/Calendar/Map gain a create/open/rename/switch document picker; the
  store is the Data holiday.** Design with the multi-database flow in one
  session (they are the same shape at different scopes).
  **RESOLVED (2026-07-23) → [.miga v3](/concepts/platform/miga-format.md).** The
  dedicated session happened. A `.miga` file is the WHOLE database (all
  mantles: data + every document + maps + calendars + the Antfarm topology) +
  assets + encrypted secrets — you switch `.miga` files like projects.
  Architecture is git-shaped: the working copy (`base_dir` `.db`+`assets`) is
  the working tree; the `.miga` is the bundle; Save packs, Open unpacks.
  Re-derivable data (tiles/site/exports) rebuilds from protocols (the Antfarm
  graph IS the protocol layer); irreplaceable data (state/assets/secrets) is
  bundled. Online/offline handled at load (offline always opens; cloud nodes
  degrade). Read/write-node distinction folds into the sharing model (still
  future). Documents-as-projects (built 2026-07-23) is the same shape one
  scope in. Sharing (LAN/P2P) documented, empty window, built later.
- **Q20 — the Builder pivot: components + live preview** (author direction,
  2026-07-22 — "not blocks, but actual components… a live preview… like
  website builders today; newsletter mode and website mode; we may be
  ditching the blocks soon"). The MODEL survives (content units, query-backed
  sources, bilingual fields, per-domain render packs, logged edits); the
  EDITING SURFACE becomes direct manipulation of the rendered thing. The
  open question is the preview's engine in a native ImGui app: (a) an
  ImGui approximation of the output (fast; but two renderers drift apart),
  (b) a vendored HTML renderer (litehtml-class: faithful, heavy, a real
  dependency), (c) a **hot-reload browser preview** — every edit re-renders
  site/ (or the email preview) and the browser beside the app auto-
  refreshes; the web page previews AS a web page, the native canvas stays
  the arranger. **Lean: (c) first — it is honest WYSIWYG at near-zero cost
  and forces no renderer duplication; graduate to (a) for in-canvas
  arrangement feel once component drag/resize gestures need pixel-true
  feedback. Blocks are not deleted until the component surface covers their
  jobs** (the map/calendar widgets, grids, and render packs carry over
  regardless).
  Sandbox/simulate modes: recorded, deliberately not designed yet.
  **Author (2026-07-22): direction sharpened.** The Builder 'builds'
  MULTIPLE things — newsletter builder and website builder now,
  presentations/PDFs as an open future — with a **very distinct
  difference**: the newsletter builder focuses on **HTML components**, the
  website builder on **JavaScript interactable components**. Live preview +
  drag-and-drop wanted; "we likely need to think through this a lot more" —
  plan drafted for author review (okf/concepts/sections/builder.md, 2026-07-22).
  Q12 note, same pass: more widgets/GUI polish deferred — "functionality
  and features" first. Q19: crucial (Antfarm is foundational) but wants a
  DEDICATED design session — deliberately not folded here.
- **Q18 — canvas actions as first-class, agent-legible commands** (asked
  upstream 2026-07-21). A map canvas has pseudo-GUI *inside* it (place/move/
  region/radius-select/measure). The WRITE side is already first-class (custom
  view emits `set geo`/`rune new`, logged + agent-reproducible). Open: the
  generalizable engine for (a) a host-registered, introspectable action/tool
  vocabulary on custom views (Void Maiz), (b) spatial/custom query predicates
  for agents — `ls --near`/`--in-region` (likely Void Core, relayed), (c) the
  one-definition-two-front-ends prize (a gesture AND a CLI verb → the same
  logged command). **Lean: we supply needs+context (the map), upstream owns
  the generalization; the one-definition property matters more than where the
  registry lives.** Blocked on the upstream reply; not on our critical path
  (map mode-1 needs none of it).
  **Author (2026-07-22): elevated — this is the Builder pivot's spine.**
  "The builder itself is another visualization of the data… the map and
  calendar are different ways of visualizing; the builder is a way to
  EXPORT this. We can't really have layers — we have GRIDS, and we place
  things on a grid. The newsletter will have grids within grids… newsletters
  are a lot more constrained; websites have a bit more freedom." Canvas
  actions + agent-legible commands are the required foundation: every
  builder gesture must be a `doc` verb the way every map gesture is a `map`
  verb. Folded into the Q20 plan.
- **Q17 *(direction set by the author, 2026-07-22 — see [antfarm](/concepts/platform/antfarm/index.md)
  "the door, not the warehouse")* — the `.miga` v2 container: how much does it hold?** The credential
  vault shipped (2026-07-20) as a passphrase-locked secrets file. The author
  wants `.miga` to be the full **org bundle** (topology, roles, templates,
  local tags, notes, media refs — potentially large with images/video).
  Open: keep `.miga` a *small encrypted secrets file* + a *separate* encrypted
  bundle/manifest referencing a content-addressed blob store (the lean, from
  the earlier .miga-architecture discussion — media as hash refs, not inline),
  or one growing container? **Lean: small secrets vault (built) + an encrypted
  manifest bundle that references `assets/`-style content-hashed blobs; never
  inline large media in one monolithic encrypted file.**
  **RESOLVED (2026-07-23) → [.miga v3](/concepts/platform/miga-format.md).** The author
  chose the OPPOSITE of the old lean, deliberately: `.miga` v3 IS the whole
  database in one bundle — state + assets INLINE (base64) + encrypted secrets —
  "large files now are fine; I want something that stores everything." The old
  "hash-refs, never inline" lean was optimizing a constraint the author
  waived. What's kept from it: the content-addressed dedup idea returns as the
  COMMIT-GRAPH future (unchanged blobs dedupe by hash once Save becomes a
  commit). v2 (secrets-only) is now LEGACY. The re-derivable/irreplaceable
  split (tiles re-fetch; assets bundle) replaces "everything or nothing."
- **Q16 — movable panels — CLOSED (author, 2026-07-22): "they work just
  fine for me right now."** ImGui docking shipped 2026-07-20 (all panels
  dock/float/close/restore via the Windows menu). Allmusely remains the
  eventual general answer; nothing further needed here.
- **Q9 — email image delivery.** The `email` domain's hard physics: a
  newsletter's images must be loadable by the recipient's mail client, which
  means a public URL or an embedded attachment — and v1 ships entirely local
  (Q4). Options: (a) **CID-embedded attachments** stamped at send/export time
  (works fully offline, bloats message size), (b) a **self-hosted static
  asset host** on the org's own domain (the Q10 infrastructure), (c) a
  third-party image host as an explicitly opt-in holiday (never default,
  never subscription-assumed). **Lean: make image `src` resolution a holiday
  call at the render seam** — an asset-URL resolver the renderer asks, so
  export-with-CID, self-hosted URLs, and third-party URLs are three resolvers
  behind one seam and the block model never knows the difference. v1 exports
  can inline/CID; the self-hosted host is the destination.
  **Partially resolved (2026-07-20):** the email render now resolves image
  `src` to the published ImgBB **`url`** (table layout too — Gmail-safe),
  while the web render uses the local `path` (self-hosted assets). Two
  resolvers behind the seam, live. CID-embedding and self-hosted-URL resolvers
  remain for the Courier/self-host paths.
  **Author (2026-07-22): destination set** — self-hosted on a purchased
  domain when things leave the device; until then the discipline is
  **render-as-if-real**: "EVERYTHING should render and be exported as if it
  were real (it just so happens to be using a local database as the hosting
  service)." The resolver seam is exactly the slot the future self-host
  fills; nothing about message assembly is decided now.
- **Q10 — the self-hosted infrastructure scope.** The author's direction:
  no subscription services; Hormiga should provide the tools to run your own
  — the Antfarm as the org's own Backend-as-a-Service, hosting files and
  sites on a domain the org purchases (domains stay external purchases). The
  same infrastructure serves website deployment AND newsletter assets. Open:
  what is the first online rung — a static-host deploy holiday (push to a
  VPS/object store the org controls), or Hormiga itself running a serving
  process? **Lean: push-to-something-org-owned first** (deploy holiday to a
  self-hosted static host; rsync/SFTP/S3-compatible-self-hosted class), and
  "Hormiga as the server" stays a recorded horizon — it reopens the
  no-server-in-the-runtime boundary, so it must be argued for on evidence,
  as its own hosted component if ever.
  **Author (2026-07-22): confirmed as PLANNED** — local focus now; "the
  self-hosting domain infrastructure will come soon. we should plan it."
  The lean stands; it enters the roadmap when the local builders settle.
  **First rung BUILT (2026-07-23): the LOCAL WEB HOST.** The author: websites
  are "getting complex enough that we need localhost versions, not just an
  html file… simulate what it might be like with a real domain… adding extra
  nodes to the antfarm." Done: a **`hol_localhost` Antfarm node** (Output,
  wired to core) serves the built `site/` clean on `127.0.0.1:8780` — a
  stand-in for a real domain, distinct from the dev preview (host = no reload
  injection, deploy-faithful, site/ as root; preview = artifact-whitelisted,
  reload-injected). `effect serve-site` / the node's "Serve site locally"
  button start it. **Newsletters stay static HTML** (their nature); only the
  website is hosted. The real remote-domain deploy node is the next rung
  (rsync/SFTP/object-store to org-owned space) — the local host proves the
  node shape it will fill.
- **Q11 — OS keychain for convenience unlock** (carried from Q6, unanswered).
  The passphrase is mandatory; is the OS keychain offered to soften daily
  unlocks? **Lean: decide when the unlock flow is built; not assumed.**


# Philosophical

*Opened as a section 2026-08-27, at the author's request.* These are not
blocked builds. They are questions about **what this thing is**, and they earn
a place here because the OKF has twice discovered that an unexamined answer to
one of them was quietly steering a decision — the Q20 Builder pivot and the Q42
map-separation question were both really this kind of question wearing a
feature's clothes.

The discipline that makes them useful rather than decorative: **a philosophical
question stays open until a build forces it**, and when it is forced, the answer
lands in a concept and the question moves to *Decided* with the build that
settled it named. They are not a place to think out loud forever.

- **Q45 — what is Void Hormiga?** (opened 2026-08-27, by the author.)

  > is it the builder? or is it the antfarm? its definitely not the map (we've
  > even thought of separating that). is it the database representation? idk.

  The question arrived from a real observation: **the `.miga` holds the keys to
  the entire Antfarm and its configuration.** All someone needs is that file.
  So whatever Hormiga is, the file seems to be more of it than any window is.

  **Lean: Hormiga is the `.miga` — a database that carries its own backends —
  and every section is a projection of it.** The argument, in four steps:

  1. **The sections are already interchangeable and the file is not.** Data,
     Builder, Calendar and Territory talk only through the dispatcher and the
     mantles. Any of them could be deleted and the database would still be the
     organization's database; delete the `.miga` and there is nothing to
     project. [Application boundaries](/concepts/foundation/application-boundaries.md)
     and Q42 already established that the map is separable — that separability
     is evidence for this answer rather than a threat to it.
  2. **The Antfarm is the part of the file that makes it self-describing.** The
     topology *is* the protocol layer
     ([.miga format](/concepts/platform/miga-format.md)): a local-SQL node says
     the data lives in a local db, a tile-source node says where tiles come
     from, an object-store node says where the backup goes. A database that
     carries the recipes for rebuilding everything derivable about it is a
     genuinely different kind of object from a database plus a config file, and
     it is the unusual thing here.
  3. **So the Antfarm is not a rival answer; it is a property of the file.**
     "Is it the builder or the antfarm" has the shape of a false choice: the
     Builder is a projection, the Antfarm is part of the thing being projected.
  4. **And this is why sync is the load-bearing feature it turned out to be.**
     If Hormiga is a file, then "work on it from multiple devices" is not a
     feature request — it is the question of whether the file can exist in two
     places and still be one thing, which is the only question that could
     falsify the whole framing. See
     [collaboration](/concepts/platform/collaboration.md).

  **What would change if the author answers differently.** If Hormiga is *the
  Builder* — a publishing tool that happens to keep a database — then the data
  spine is infrastructure, the Civic Record is a different product, and the map
  should have been separated already. If Hormiga is *the Antfarm* — an
  integration surface — then the sections are demos of it and the real roadmap
  is more holidays. Both are coherent; they are just different projects, and
  it is worth knowing which one is being built before the next big commitment
  rather than after.

  **The thing this lean does NOT license.** "It is the file" must not become an
  argument for putting more into the file. The bundle already refuses to store
  re-derivable data, and the discipline of `.miga` being the *irreplaceable*
  set is what keeps it portable. An answer to a philosophical question is not a
  budget.

- **Q46 — do the three kinds of people get invented names?** (opened
  2026-08-27, from the user-profiles proposal.) The proposal named them
  **Barriga** (a person using the desktop app), **Ramon** (a person using the
  website) and **Chavo** (a person in the database), on the reasoning that
  semantically empty names *force* a developer to read the documentation.

  **Lean: no — keep admin / identity / contact, and the author overrules this
  if the names are wanted.** Four reasons, and the first is the one that
  matters:

  1. **The system already names all three, and the existing names carry a
     distinction the new ones lose.** `src/domain/seed.hpp` is emphatic that an
     `actor` is *"the identity the sign-in provider vouched for, NOT a person"*
     — and [identity](/concepts/platform/identity.md) extends the same rule to
     the admin profile, which is a **credential on a device**, not a human. A
     naming scheme whose whole premise is "these are three kinds of *person*"
     re-collapses exactly the distinction that lets Ada have a laptop and a
     phone without a device table.
  2. **It re-opens a refusal.** [web platform](/concepts/platform/web-platform.md)
     §4 says an admin "is not a row in a table with a boolean. It is a contact
     whose runes carry a tag." Three classes with "clear object types in code"
     is the roles column returning under a new name.
  3. **"Forcing a developer to read the docs" is an anti-goal in this repo.**
     The OKF is written to be read cold, by agents, in a terminal, beside a
     binary. And the vocabulary budget is already spent: rune, mantle, glyph,
     holiday, temper, colony, Antfarm, Allomone, Scry. Three more opaque terms
     is a real cost against a benefit that is a slogan.
  4. **They are not semantically empty in Spanish**, which is half of this
     application's audience: *barriga* is a belly, *ramón* is a common given
     name, and *chavo* is everyday Mexican slang for a kid or a guy. Labelling
     every person record in a Spanish-speaking organization's database a "Chavo"
     is likelier to read as flippant than as neutral.

  **What is worth keeping from the proposal's instinct**, because it is a real
  one: the *three-way distinction* is correct and was under-documented. That is
  now [identity](/concepts/platform/identity.md), written with the existing
  words. If the author wants the invented names anyway, the concept page is
  where they would be applied, and it is a rename rather than a redesign — the
  structure does not depend on the words.

# Decided

## By the author, 2026-12-19 (reliability, measured)

- **Q197 — where are the tiers' lines drawn?** (Opened 2026-12-19, [reliability](/concepts/platform/reliability.md) §1.)
  Lean: 7 days, 90% in usual hours, 95% of 30 days, 99.5% on mains.
  **2026-12-19: "we would need to back this with some research, then i'll let
  you decide."** Decided from research (reliability §1a): Tor's directory
  authorities measure relays the same way. Stable needs a weighted mean time
  between failures of 7 days, Guard a weighted fractional uptime of 98%, both
  decaying 0.95 per 12 hours. So `always` is Tor's Guard bar: 98% of 30 days, 7
  days between stops, mains and awake, reachable from outside, rarely moving.
  99.5% would refuse every home machine that restarts for updates. `dependable`
  is 90% of 30 days, 12 hours between stops, at most about one network change a
  day. `scheduled` is at least 10 usual hours a week, on 85% of them, at most
  about three network changes a day. `unknown` lasts 7 days, because a schedule
  is weekly. Built: `domain/reliability.cpp`, `tests/reliability_smoke.cpp`.
- **Q198 — may a member publish what it observes of a server?** (Opened
  2026-12-19, [reliability](/concepts/platform/reliability.md) §5.) Lean: no.
  **2026-12-19: "some stuff is going to be exposed, but i don't want the
  system itself to be completely exposed ... i would like to semi-host from my
  laptop, and i don't want the whole world knowing my ip address and being
  able to remote access my laptop. so for the most part, things stay quiet and
  secret. however, hormiga people should be able to like, use a server? like
  reticulum, because 'servers' are really just nodes in a larger mesh
  network."** Observers do not publish (as leaned). The broader rule this sets
  is *quiet by default*: a serving device is reached by its Reticulum
  destination, never by an address written anywhere. Its address is in a
  station line only for the people handed one. No published summary carries an
  address, a network or an hour-by-hour record. An open port admits nobody: it
  is the sync handshake, which proves the room. See reliability §5 and
  [station](/concepts/platform/station.md), "A laptop or a desk as a host".
- **Q199 — what does a personal device publish?** (Opened 2026-12-19, [reliability](/concepts/platform/reliability.md) §5.)
  Lean: nothing unless turned on, then the tier alone. **2026-12-19: "with
  bluetooth via plaza (also plaza should be asking devices for permission to
  use bluetooth to discover other nearby devices), it should give away like,
  name, device info, and some other basic things. but nothing that would ever
  give access to anything."** Decided: in a database, a personal device
  publishes nothing about its reliability. On the open plaza, its card (fetched,
  never broadcast, [plaza](/concepts/sections/plaza.md) §3) carries a name, a
  colour, an avatar, the device's kind (phone, laptop, desktop), what it can do,
  and its tier when it serves. Never a key, an address or anything that admits.
  Plaza asks for the Bluetooth permission (Android's Nearby devices) before it
  looks. The radio already asks when it is switched on.
- **Q200 — where does a published summary live?** (Opened 2026-12-19, [reliability](/concepts/platform/reliability.md) §4.)
  **2026-12-19: "i'll let you decide."** Decided as leaned: in each database the
  device holds or serves, as edges from its profile rune to that database's
  `reliability` measure runes; nowhere else.
- **Q201 — does mobility follow Reticulum's `roaming` interface mode?** (Opened
  2026-12-19, [reliability](/concepts/platform/reliability.md) §2.) **2026-12-19:
  "yes, i agree with your lean, and yes we should double check how networking
  currently works."** Checked (reliability §1a). The reference expires a path
  learned through a `roaming` interface after 6 hours, through an access point
  after 1 day, and through any other after 7 days (`RNS/Transport.py`).
  microReticulum, vendored by Void Palabra, does the same. Void Palabra
  registers every interface as `gateway` and offers its host no way to choose.
  So `reliability::reticulum_mode()` computes `roaming` for a device that
  changes network more than three times a day, and Void Palabra needs a `mode`
  on its interfaces before Hormiga can set it (the next step).

## By the author, 2026-12-09 (Hormiga Plaza, the second answers)

- **Q191 — vendor mldsa-native, the one exception to "crypto is libsodium
  only"?** (Opened 2026-12-09, from the author pointing at liboqs;
  [plaza](/concepts/sections/plaza.md) §10.) liboqs's README says *"we do not
  currently recommend relying on this library in a production environment"*;
  its ML-DSA is mldsa-native (the Post-Quantum Cryptography Alliance,
  Apache-2.0/ISC/MIT, used by AWS-LC). **Lean: vendor mldsa-native alone, as
  ML-DSA-65, hybrid with Ed25519 as padding (both must verify); never liboqs.**
  **2026-12-09: answered — "yeah that should be fine".** Vendored the same
  day: mldsa-native v2.0.0 in `vendor/mldsa-native/` (portable C, no
  assembly), libsodium's randomness and wipe, checked against its own known
  answers; `sync/sign.hpp` is the hybrid; every profile now has a signing
  seed beside its X-Wing seed. Ground rule 6 reads "libsodium, plus
  mldsa-native for signatures". Nothing signs yet (plaza §10).

- **Q192 — online-only view: a viewer that never holds the room key.**
  (Opened 2026-12-09, plaza §5c.) A viewer handed the room key, even only in
  memory, can pass every new key to someone removed. **Lean: a fourth right,
  `online view`**: a serving peer seals each change again to that one viewer's
  session, so the viewer never holds the room key.
  **2026-12-09: answered — "sure, if you can make it work".** The design
  settled in the third swarm: the order is none < online view < view < edit
  < share; the viewer is admitted by its pin in a member row with role
  `online-view`, needs no room proof, and gets a snapshot and then changes
  over its own protocol-3 stream into memory only; the serving peer accepts
  nothing from it but ping, resume and close, and closes the link on
  anything else. Revoking deletes the row and closes the live links, with no
  rotation, because nothing was handed over. Rotation (Q80) is still owed to
  full members. Plaza §5c.

- **Q193 — the tunnel's wire.** (Opened 2026-12-09, plaza §9.) **Lean: plain
  `ws://` first.**
  **2026-12-09: the author left it to me ("you decide, do some research and
  thinking before the decision").** Decided against the lean: **`wss://` on
  every public line, never a public `ws://` fallback.** Cloudflare's edge
  upgrades and redirects plain HTTP on many zones, captive portals and
  carriers meddle with plain port 80, and TLS from the operating system costs
  nothing to vendor on three of four platforms: `URLSessionWebSocketTask` on
  Apple, WinHTTP's WebSocket on Windows, `SSLSocket` and our own framing on
  Android. Linux vendors a TLS library last. The TLS is still padding: no
  certificate decides anything, the line's pq pin does. Plain `ws://` lives
  only on the station's loopback, between our listener and `cloudflared`, with
  a vendored public-domain SHA-1 for the one accept header. A line reads
  `wss://host/v3 pq=<pin>`. Plaza §9.

- **Q194 — Migas: inside Plaza, or beside it?** (Opened 2026-12-09, plaza §1.)
  **Lean: Migas becomes Plaza's *Databases* page.**
  **2026-12-09: answered, with Apple as the hard part.** *"While on android
  we can have stuff in a shared folder, and the apps can speak to each other
  on there. Apple doesn't make this so easy for us ... for every other
  device, it does seem like we should be able to have plaza be the main "hub"
  ... We need to plan for apple devices when developing."* Folded into plaza
  §13. Apple does give apps from one team a shared place: an **App Group**
  container for the databases and a **keychain access group** for the
  profile's secrets, so on an iPhone Plaza can be the hub too, if every
  Hormiga app ships under one developer team. The cost is discipline: iOS
  kills a suspended app that holds a file lock in a shared container, so an
  app closes its databases when it leaves the screen and finishes each write
  inside a background task. Without App Groups, each app is its own member
  and syncs only through peers. Nothing is built or tested on Apple yet;
  GitHub's macOS runners can build and run the simulator for this public
  repository.

- **Q195 — what a station may notice, and what a report may do.** (Opened
  2026-12-09, plaza §5d.) **Lean: counts per pin, kept for days; a report
  sealed to the sharers, a tip, never a sanction.**
  **2026-12-09: answered — not nosy.** *"a server could notice devices and
  such, however, a server is also contributing to reticulum a bit. therefore,
  it can't be too nosy now can it? this feels like something that would
  involve also considering void chisme and void verguenza."* Folded into
  plaza §5d. Two kinds of traffic: what a station **relays** for strangers it
  never records beyond the routing state Reticulum itself expires; what it
  **holds as a member** of a database that opted in, it may count (activity
  and volume, never content), shown to that database's members. Odd
  behaviour is said in Void Chisme's way (a device outside its own usual
  rhythm, never a verdict) and written as a signed, attributable observation
  in Void Verguenza's sense of standing, never an accusation and never acted
  on automatically. `server doctor` shows a plain privacy notice.

## By the author, 2026-12-09 (Hormiga Plaza, the first answers)

- **Q181 — is Hormiga Plaza its own app, and what happens to Migos and Migas?**
  (Opened 2026-12-09, [plaza](/concepts/sections/plaza.md) §1.) **Lean: a
  fifth face of the one application** (a `Plaza` flavour, its own APK, the full
  binary under its name on a desktop), the way Calendar, Maps and Notes are.
  In the full app, **Migos becomes Plaza** (the people, now with tags) and
  **Migas grows** the transfer columns (where a database came from, who may
  have it, whether it reaches a station). There are not two screens for
  people.
  **2026-12-09: answered — Plaza is a Hormiga app, not its own product.**
  *"the base hormiga application can do what plaza can do (or we should add
  things to it, such that it can). The phone's migos is going to become
  plaza. Plaza is basically replacing all the migos and sharing of the mobile
  applications and everything else in hormiga ... this is really just moving
  things around a bit, now with better cryptography!"* Folded into plaza §1;
  Migas is Q194.

- **Q182 — when is a phone on the open plaza?** (Opened 2026-12-09, plaza §3.)
  The card a phone shows holds a stable pin, and anyone nearby running
  Hormiga can read it, so being on the plaza means being followable while you
  are on it. **Lean: on the plaza while Plaza is open, and for five minutes
  after; never advertising the card in the background unless the person turns
  that on.** The room radios (databases already shared) keep running in the
  background as they do now. They show nothing to strangers.
  **2026-12-09: answered — while Plaza is open; a station whenever it runs.**
  *"a server could be visible whenever (because servers run in the
  background) ... maybe they don't get an avatar? or they get a weird box
  avatar"*, customizable. Folded into plaza §3: a station shows as a box
  figure, in its own row, never as a person.

- **Q184 — what does *view only* mean before it can be enforced?** (Opened
  2026-12-09, plaza §5.) Today every member of a room holds the room key and
  any member's change merges, so a view-only person's app could send changes.
  **Lean, in two steps. First, at the first hop, by role:** every link already
  proves a pin and every member row has a `role`, so editors and stations drop
  changes arriving from a viewer's pin and new member rows from anyone who is
  not a sharer. This is buildable now. **Then capabilities**: the write key
  (changes carry a MAC under a key viewers never get) and the admit key
  (share), with room key rotation (Q80), which they need. Until the first step,
  *view* is a promise the app keeps, and the pages say so. A person who can view a database can always copy what
  they see; no design changes that, and the pages say that too.
  **2026-12-09: answered — view gets the database and its keys; Hormiga will
  not pass it on.** *"'view only' still gets the whole database and the keys
  ... hormiga will just not permit the user to SEND the database to anyone
  easily"*, knowing a copy can leave outside Hormiga, so the rest is research
  for Void Palabra, without changing what a .miga is, without a central
  server, keeping the mesh. The author's ideas, an *online-only view* and
  *tracking odd behaviour*, are Q192 and Q195. **Built the same day**: a
  device records the right it joined with, the sharer's book decides it, the
  vault stays with sharers, and hosting, granting and *Send a copy* refuse
  below share (plaza §5).

- **Q190 — does `*` include databases made after the grant?** (Opened
  2026-12-09, plaza §5, from the red team.) The author's example: *family*
  opens everything except two databases. Read literally, a database made next
  month is shared with family too, because nobody added it to `except`.
  **Lean: `*` means the databases on this device when the grant was made,
  plus new ones only if the grant says *and new ones*.** A new database then
  asks, once, which tags should open it. Not built: the book expands `*` when
  it resolves.
  **2026-12-09: answered — no, with an option.** *"It shouldn't. however, i
  guess there could be an option to do that ... this feels like a task for
  allomone language ... much more user friendly in hormiga plaza. buttons and
  good ui/ux ... not a scripting language"*. Folded into plaza §5 and §11:
  the policy is an Allomone script under the buttons, where *and new ones* is
  a rule with exclusions and a frozen grant lists names. Not built.

- **Q189 — guarded profiles: children on an open plaza.** (Opened 2026-12-09,
  [plaza](/concepts/sections/plaza.md) §3, from the red team.) An open,
  gamified plaza near a school gate shows named avatars to any adult with
  Hormiga, and a tag that sounds like a game can open a database. **Lean: a
  profile can be guarded.** A guarded profile shows its card only to pins in
  a guardian's book, and takes no gift that opens a database without a second
  confirmation naming the databases. It keeps a one-tap *hide me* and *block
  this pin*. Who may set and lift the guard is the open part: lean, the person
  and the guardian whose pin the profile names, together.
  **2026-12-09: answered — no guarded profiles.** *"what defines a 'child'?
  there's no way to verify this ... Assume the audience is adults."* Dropped
  from plaza §3; *hide me* and *block this pin* stay, for everyone.

- **Q187 — which backend first, for Hormiga Server as a shell?** (Opened
  2026-12-09, plaza §9.) **Lean: `tunnel` first**: a laptop with no open port
  becomes a station through a Cloudflare tunnel, keeping the author's "local
  hosting is the priority" and needing no rented machine. Then `cloud` from
  pasted credentials (AWS first, since SigV4 is already built), then
  `storage`. Credentials go in the profile's vault, and `station.json` names
  them only by id.
  **2026-12-09: answered — the Cloudflare tunnel, and stations come in
  sizes.** *"its much cheaper ... Sometimes we just want like, an online
  reference point to connect people together, which any old computer can do
  ... larger things should be possible too. maybe an AWS thing could be
  needed in the future to store data or even compute things"*. Folded into
  plaza §9 as three tiers; the wire is Q193.

## By the author, 2026-12-08 (post-quantum, ECC as padding)

- **Q150 — may the join protocol break compatibility to become post-quantum?**
  (Opened 2026-12-03.) Sealing the room key to the joiner with X-Wing, and a
  short code with a commitment step (today's 6 characters can be matched by a
  man in the middle in about 2^15 tries each), both change the join's wire. An
  older Hormiga could not join a newer host. **Lean: yes. Joins are rare and
  both sides are in contact, so "update first" is a fair message, and every
  join made before it stays exposed to a future quantum computer.** Member
  sync keeps its own version gate.
  **2026-12-08: answered yes, by the author's ruling** (*"assume for RSA and
  ECC based cryptography to not be very secure anymore ... just like, extra
  padding layer"*), and built: protocol 3 authenticates with X-Wing, commits
  the short code, and refuses protocol 1 for the join and member sync alike
  ([security](/concepts/platform/security.md) §4a). An older Hormiga is told
  "a different sync protocol"; both sides update.

- **Q67 — libsodium is vendored as a WINDOWS BINARY. Re-vendor the sources?**
  (Opened 2026-09-10, found by the first Linux build.) **Lean: yes, vendor the
  sources, the way SQLite already is.**

  `vendor/libsodium/` holds headers and a prebuilt `lib/libsodium.a` and **no
  sources at all**. That `.a` is a ucrt64 build, so the first Linux link failed
  on `__imp_EnterCriticalSection`, `__imp__errno` and `___chkstk_ms` — Windows
  symbols inside a file this tree calls vendored.

  **Why this is a rule question and not a build question.** Ground rule 5 says
  *vendor, don't depend*, and for two months this looked like compliance. Every
  other vendored piece — SQLite as one amalgamation `.c`, BLAKE3, the
  single-file headers — is **source**, and source is portable by construction.
  A vendored **binary** is a dependency on one toolchain wearing a vendor's
  clothes: it is single-platform, it cannot be audited by reading it, and its
  provenance is whoever built it. The rule was doing one job and appearing to do
  two, which is the same shape as the `_vendors_note` in `void.json` — *"the
  rule decided how third-party code is ACQUIRED and quietly decided it need not
  be WRITTEN DOWN."*

  **The interim, which is a real deviation and is stated rather than silent:**
  off Windows the system libsodium is used (`apt install libsodium-dev`, `brew
  install libsodium`), and the configure step says so out loud and fails with a
  sentence naming the fix if it is absent. That is a package-manager dependency
  on two platforms, which ground rule 5 exists to prevent.

  **Against doing it now:** it is a re-vendor with a version to record and a
  build to wire up, and it was found inside a change whose entire purpose was
  getting an artifact onto two platforms. This project has learned once what
  happens when a refactor rides along with a fix.

  **What settles it:** whether Linux and macOS become supported platforms at
  all. If they stay untested curiosities the interim is honest and cheap; the
  moment either is a platform an organization runs on, a package-manager
  dependency is not acceptable and the sources have to come in.
  **2026-09-22: Android makes it urgent.** The LAN transport is sealed with
  libsodium, so a phone that cannot build it cannot join a database at all. It
  is the first item of mobile stage M0 ([mobile](/concepts/sections/mobile.md)).
  **2026-09-23:** the phone front-end now exists and syncs on the desktop
  (`--phone`), so this is the one thing standing between it and an APK that
  can join. **What settles it now:** the author's yes to vendoring the
  libsodium 1.0.20 sources (the tarball already named in
  `vendor/libsodium/README.md`), built by CMake for every platform.
  **2026-09-23, later: superseded.** The author moved cryptography out of
  Hormiga. Network cryptography is now Reticulum, through Void Palabra
  ([the Snape page](/concepts/projects/void-snape.md) says how), so a phone
  that joins over Reticulum needs no libsodium. What remains is at-rest
  encryption, [Q88](/developer_questions.md), and this question's hygiene half:
  the vendored `.a` becomes source when Linux or macOS become supported.
  **2026-09-24: Android has its libsodium, as a prebuilt.** The first APK needed
  one today (the phone still joins through Hormiga's own sealed LAN until member
  sharing moves to Reticulum), so `lib/android-arm64-v8a/libsodium.a` was built
  from the 1.0.20-stable tarball after checking its minisign signature against
  libsodium's key, by a CMake recipe that is now in `vendor/libsodium/android/`
  (`vendor/libsodium/README.md` has the hashes). That is the README's own
  "prebuilt per platform" path, with the recipe committed beside it, so the
  hygiene half of this question is no worse and no better: still a binary,
  now a reproducible one.
  **2026-12-08: closed, by doing it.** The post-quantum handshake needed
  libsodium 1.0.22 (X-Wing), and the author's ruling the same day (elliptic
  curves are padding) made that unavoidable, so the 1.0.22 sources were
  vendored, their signature checked, and built by a CMake translated from
  libsodium's `build.zig` for every platform, Android included. The prebuilt
  `.a` files are gone. `vendor/libsodium/README.md` has the hashes.

## By the author, 2026-12-07 (Reticulum everywhere)

- **Q114 — is Reticulum Hormiga's main transport? Answered: yes.** *"is there a
  way to set us up so we are like, basically completely using reticulum? ...
  this sounds like the best next step!"* Reticulum becomes the network for
  members and servers alike, with the gate the audit set kept: no announce
  carries a name before an interface reaches past the local network (Q98's
  direction). The sealed LAN session stays as the fallback until Reticulum is
  proven on phones and with large files; the author: *"just make sure that it
  still works with our tested lan sharing stuff"*. A server is *"a reliable
  node, not like, the CENTER or the BRAIN of everything"*. The plan and its
  phases: `plans/reticulum-everywhere-2026-12-07.md`; the ruling:
  [network posture](/concepts/foundation/network-posture.md).

## By the author, 2026-12-03 (the sibling apps)

- **Q144 — one `.miga` per phone, or a replica per app? Answered: a replica
  each, synced.** *"i would like for them to share a file, i think its easier.
  and uses less space. however, whatever you think is more resiliant is best."*
  A replica per app is the more resilient: a lost or corrupt file in one app is
  restored from its siblings by the next sync, and no two processes ever write
  one SQLite file. On the desktop they already share the file literally. What
  would revisit it: replicas costing real space, which a signature-protected
  document provider (one file, served by one app to the others) would answer
  without giving up a single writer.
- **Q145 — a calendar layer. Answered: up to us; a `calview` rune**, as leaned:
  it syncs, is undoable, and sharing a layer is sharing a rune. Built
  2026-12-04 in Hormiga Calendar's drawer (a colour, switched off per device).
- **Q146 — permissions. Answered: ask for what the apps use, notifications
  above all.** *"almost all these apps should ask for basically all permissions
  ... right now we don't need camera, and kinda don't need microphone? but like,
  location yes (map). alarm and other yes - calander ... especially
  notifications."* Every app now declares notifications, exact alarms
  (`USE_EXACT_ALARM`, the calendar apps' permission; `SCHEDULE_EXACT_ALARM` up
  to Android 12), start-at-boot and vibration beside location and the radios;
  no camera, microphone, contacts or device calendar until a feature uses one.
  ASKING for notifications at first run needs a general permission request in
  Void Maiz's Android activity (it has only location's); drafted as a message,
  not patched, because Void Maiz carries another project's unreleased work.
  Researched: Android 13 made notifications a runtime permission, and Play
  reserves `USE_EXACT_ALARM` for alarm and calendar apps that notify.
- **Q147 — application ids. Answered: ours to decide; kept.**
  `org.voidhormiga.app`, `.calendar`, `.maps`, `.notes`: the shape a family of
  apps from one publisher uses (Fossify's `org.fossify.calendar` and
  `org.fossify.notes`), one release key for all four.
- **Icons: shapes and colours.** *"Green Circle = maps, blue square = calander,
  purple triangle = notes, hormiga sybmol = hormiga"*. Drawn as geometry
  (`render/app_icon.hpp`), one source for the window and the launcher.
- **A set palette per sibling app, in the `.miga`, and little else.** *"having
  a set color scheme and basic pallete is ok (this should be configured in the
  app's miga file) ... i don't want too much customization on those other apps
  yet."* `app.<flavour>.accent` and `app.<flavour>.mode` in the database's
  config; the shape's colour by default.
- **Tasks in the Calendar, at the person's discretion**: built as facets
  ([tasks](/concepts/sections/tasks.md)).

## By the author, 2026-11-15 (the application as data)

- **The application is in the `.miga`, not only the database.** *"the layout of
  the tabs, the tabs it has, etc, should be able to be modifiable ... those
  modifications should be able to store themselves in a miga file."* Built:
  [the application as data](/concepts/platform/shell.md).
- **Q136 — a small window as data. Answered: a Builder document kind,
  `screen`**, rendered live as a tab, with interactive components in the
  palette; asked and chosen over a separate tab editor.
- **Layout: the database carries a default; a person's arrangement is theirs**
  until they save it to the database. Asked and chosen.
- **Q137 — a label printer and a product lookup in the stock binary. Answered:
  no.** *"We shouldn't have specific stuff for printers or label printers ...
  give clients the tools to implement the functionality themselves. Printers
  sound like hardware, and hardware communication should be what we offer."*
  The general `device` node and `send-to-device` replaced them.

## By the author, 2026-11-14 (the map builder, second round)

- **Grade, and the lowest surface grade wins.** The vertical order of real
  roads is their *grade* (grade-separated, at-grade), never *layer*, which is
  only ever a drawing layer (the author: *"We shouldn't mix up terminologies
  here"*). Where roads cross without meeting, the lowest surface road is the
  baseline for drawing, snapping and blocks; tunnels are below the surface and
  never win, though a path may go through one
  ([roads](/concepts/sections/gis/roads.md)).
- **Q131 — where the street index lives. Answered: the `.miga` keeps a ledger.**
  *"the miga should store ... some way of tracking the most loaded areas and the
  things that should be downloaded when the miga is loaded ... Which chunks are
  most frequent ... smarter loading between shared files ... when reopening the
  same miga file ... where we are downloading things from."* The ledger
  (sources, chunks with their use, the preload set) travels in the database;
  the tiles are a rebuildable cache beside it
  ([the ground](/concepts/sections/gis/ground.md), "The ledger").
- **Q132 — crediting OpenStreetMap. Answered: everywhere.** *"we can be liberal
  in crediting open street map. We are already open source, so let's just credit
  it everywhere, just to be on the safe side for legal things."* The PNG export
  stamps the credit on every Earth picture (built); every surface that draws
  street data will.
- **Generation is one system.** Perimeters and paths (and whatever comes next)
  are compositions of the same seeds and grounds
  ([generation](/concepts/sections/gis/generation.md)), stored as Void Core
  stores things: vertices, a recipe, and ordered links.
- **Complex map features are unsupported for web export, for now.** The
  website's map leaves paths out, says so where a map is added to a website,
  and is not where the effort goes yet.

## By the author, 2026-11-14 (the map builder)

- **Q102 — polygons, and on which surface first? Answered: the desktop first.**
  The author asked for polygons, perimeters and selecting several on the map
  builder. Built: a `polygon` kind with `pts`, drawn by clicking corners and
  edited by its handles, contained by the even-odd rule
  ([territory](/concepts/sections/gis/territory.md), "Polygons and perimeters").
  The phone draws them; drawing one on the phone waits for the author's use of
  the phone's map.
- **Street data comes from a file a person imports**, not from a download
  Hormiga makes. Asked the same day (*"if this isn't possible, that should be
  decided first"*): snapping to streets is possible offline only from vector
  street data, and the author chose *"Import a file"* over a one-time download
  or both ([the ground](/concepts/sections/gis/ground.md)).

## By the author, 2026-10-19 (one Antfarm)

- **The old Antfarm is no longer a choice.** The author: *"we don't want the
  user to be able to choose to use the old antfarm. rather, we just wanna
  convert the old to the new. we can support the old systems, but we are no
  longer using them ... often times 'legacy' is associated with more stable
  and better working. We shouldn't give off that vibe at all ... the safest
  choice IS the new antfarm."* Built the same day: the Try/Back switch is gone
  on desktop and phone, every database is converted on open (`farm migrate
  apply`, or `farm init` for one with no graph or a new one), the old glyphs
  are never offered and `--describe` files them as the older format, and
  `use antfarm` prints a note in the CLI. Making the safe choice actually safe
  came first: the map rendition's privacy-seam gap was closed, `farm
  rollback` was added, and `farm publish` to Cloudflare, which had never
  worked, was fixed. What still reads the old format is listed in
  [the migration](/concepts/platform/antfarm/v2/migration.md).
- **Q98 (the chambers one; the number is shared with the Reticulum
  question): should the chambers reach a database with no v2 Antfarm?
  Answered by the decision above.** Every database is given its Antfarm on
  open, chambers included, so writing them on the first frame is intended.

## By the author, 2026-10-18 ("go with what your leaning towards for now")

- **Q119 — the networking nodes: the families stand, as leans.** Home, reach
  (Void Hammer), room and sync (Void Palabra), members and join (Hormiga), keys
  (Void Verguenza), observer (Void Chisme); every networking node belongs to one
  database. **Built in 0.2.2:** `home`'s read-only first step, *Where this
  database lives* in Share database and on the phone's Migas screen, and
  `effect home`. Splitting `hol_lan_share` waits for the v2 migration.
  [The networking nodes](/concepts/platform/antfarm/v2/networking-nodes.md).
- **Q120 — restoring a backup is a copy.** Opening a backup while the original
  exists makes a separate database, the safe direction. A *Restore over the
  original* verb is for when restoring is wanted; not built.
- **Q121 — Remove and Leave, built in 0.2.2.** An admin's *Remove* marks a member
  `left` (they stay in the record) and ends their links at once; *Leave this
  database* marks this device `left`, deletes its room key and keeps the data,
  so only a new invitation brings it back. Desktop: Share database. Phone: Leave
  on Migos (Remove is desktop-only for now). CLI: `effect lan-remove-member`,
  `effect lan-leave`. [A database is its own room](/concepts/platform/database-separation.md).

## By the author, 2026-09-25

- **Q78 (should the Antfarm sync between members?): yes, all of it, for now.**
  The author: *"for now we can have a design such that, all devices share the
  complete antfarm with each other, maybe we have a 'device detection' node ...
  i still need to give you a better design, but i kinda feel like we need
  SOMETHING to look good right now."* Built the same day: every mantle syncs,
  including the Antfarm; one kind of node stays home, a node that NAMES A
  CREDENTIAL FILE (`collab::device_only`: the host decides whose keys publish,
  and a key's path differs on every device). New `hol_device` and
  `hol_device_paths` nodes show each device its own answer. Wiring is still not
  READ ([redesign](/concepts/platform/antfarm/redesign.md) A2), so a device
  branch is drawn and shared, not yet followed. The bigger Antfarm overhaul is
  the author's to give. [Across devices](/concepts/platform/antfarm/collaboration.md).


- **Q64 — three kinds of rune** and **Q65 — may an edge weight BE a value?**
  ANSWERED 2026-09-03/04, upstream, and cleared from Open. Void Core 0.2.14
  built both. Read
  [the log](/log.md) for the exchange; the durable statements are:

  **Q64 → `entity` / `act` / `measure`**, a `"kind"` on the glyph descriptor,
  default `entity`, nothing migrates. The naming is ours and the reasoning that
  carried it was evidential rather than aesthetic: the author's first proposal
  (γ/δ/ε, after the interaction combinators) was withdrawn because
  `../VoidMaiz/include/voidmaiz/reduce.hpp` already uses those letters in
  Lafont's own sense *about glyphs*, and ε is the arity-**zero** eraser — close
  to the opposite of "a concept carrying a value". Two sibling projects using
  the same three letters for different things, both about glyphs, in one stack
  would have been a confusion created on purpose. "Verb" was unavailable to the
  dispatcher.

  Core varied us in one place worth remembering: kinds are **not** a reserved
  `kind:<k>` tag the way `glyph:<name>` is, because `kind:` is already an
  ordinary application namespace and reserving it would have silently changed
  what every existing `kind:vegetable` tag matches. The queries are
  `ls --kind <k>` and `glyphs --kind <k>`.

  Hormiga's adoption: five glyphs carry `"kind":"act"` — `statement`,
  `revision`, `submission`, `deployment`, `incident` — each recording a
  happening whose subject is another rune, each already reified for the arity
  reason. `event` deliberately is not one, because an event here is the thing a
  person attends and its fields are read by renderers rather than filled as the
  roles of a verb; marking it would be reading the English word rather than the
  model.

  **Q65 → yes in Void Core, and NO for Hormiga's own data**, for a mathematical
  reason rather than a conservative one. An edge whose `to` endpoint is a rune
  of a `measure`-kind glyph is an **attribute assertion** and the weight *is*
  the value; the `values` verb reports them. But **a weight is a magnitude, and
  a date has no magnitude — it has a position.** Dates and coordinates are
  points in an affine space (subtract two for a duration or a displacement, add
  one of those to a point; never add or scale two points), while health and
  speed are vectors. *"Half of September 3rd"* is meaningless for exactly that
  reason while *"a quarter past twelve"* is fine. Most of Hormiga's numbers are
  points, so most of Hormiga keeps fields, and `measure` is unused here.

  The criterion for anyone choosing, which is the transferable part:
  **if a number is read by RULES that produce new structure it belongs on an
  edge where the rules can see it; if it is read only by renderers it belongs in
  a field.**

  Core varied us on where the unit lives — **on the RUNE, not the glyph**, via a
  new `measure` verb writing a `quantity` object beside `content`. We had
  written that the attribute rune supplies the unit and then asked for it on the
  glyph anyway; `health`, `speed` and `strength` share one schema and differ
  only in what they measure, so a glyph could not have carried it. They also
  declined a numeric-array weight, out of two rules that were already true:
  `concepts/links.md` says anything beyond relation/direction/weight must be
  reified as a rune, and a position is a point, so it was never a weight.

  Core wrote the **quantity** page we offered to draft
  (`../VoidCore/okf/concepts/quantity.md`).

## By the author, 2026-07-16 (the sections restructure — second batch)

- **The application is three main sections** — Data (management, traditional
  UI), Builder (Scratch-shaped: palette panel + block canvas), Antfarm (node
  graph + a user-friendliness layer the graph alone lacks) — over one core,
  one dispatcher, one global command bar. The bar is the FULL application:
  old Hormiga's whole surface, rebuilt better, not a demo canvas.
  See [workspace & sections](/concepts/sections/workspace-and-sections.md).
- **Analysis tools are wanted** (a mini-Tableau; scope → Q13).
- **Neighborhood is absorbed as Territory** — the map-making application
  (`../Neighborhood`) becomes a planned section on the spine: runes with
  location facets, the map as a view, geocoding/tiles/export as holidays
  (physics → Q14). The Geo interface reserved in the Antfarm now has its
  client.
- **Every section's widgets register with Void Maiz** so the CLI stays
  complete — the widget-toolkit question went upstream (→ Q12).

## By the author, 2026-07-16 (the founding eight, answered)

- **Q1 — name & identity: "Void Hormiga" is the full official name; the UI
  drops the "Void."** Like Adobe Photoshop — the family prefix is formal,
  "Hormiga" is what users see and say. Repo and stack-facing artifacts keep
  `VoidHormiga`/`voidhormiga`.
- **Q2 — schemas: redesign.** New shapes that still cover the original's
  purpose but fit the greater Void Core design (bio/internal-notes born
  separate, presenters 1–N as edges, axis-typed tags native). The import
  holiday owns the old→new mapping.
- **Q3 — PDF previews: ship without.** The feature never fully worked in the
  predecessor anyway; resources render as typed cards. Revisit on demand.
- **Q4 — Sheets and the cloud posture: v1 ships entirely local.** A 2-way
  Sheets holiday exists eventually as *some aspects* — never integral to the
  application. The deeper directive recorded here and in
  [the Antfarm](/concepts/platform/antfarm/index.md): most of Hormiga's features must work
  with NO internet connection; online holidays (image host, Sheets, email
  dispatch) are the exception, not the spine — and where they're needed, the
  strong preference is **self-hosted over third-party subscription services**
  (→ new Q9, Q10).
- **Q5 — bilingual: parallel EN/ES fields, and it must be an ENGINE.**
  Translation as content you can fix, not a render side-effect — but the
  behavior ships configured: the user does not assemble nodes to get
  bilingual newsletters. Generalized into the Antfarm principle:
  **defaults, not assembly** — the Antfarm is where behavior is *seen and
  reconfigured*, not where it must be *built* ([the Antfarm](/concepts/platform/antfarm/index.md)).
- **Q6 — encryption: confirmed as a headline feature.** E2EE, password-
  protected files, at-rest sealing — a big feature, not a checkbox
  ([security](/concepts/platform/security.md) stands as written; keychain → Q11).
- **Q7 — core linkage: follow Void Maiz's per-target pattern.** No third
  pattern invented.
- **Q8 — the verb surface: yes, a whole new vocabulary.** Hormiga is a large
  application and gets a real library of verbs and nouns added to the
  voidscript surface — seeded now in [the verb inventory](/verbs.md),
  validated against the predecessor's route inventory during phase C.

## At founding, by the author, 2026-07-15 (recorded in `DESIGN.md`)

- **A new native C++20 application, the whole shell on Void Maiz** — reversing
  the predecessor's convergence plan (no-new-app, keep-Python) and the old
  web/protocol lean, because the premise changed: Void Maiz exists, and the
  Python-specific surface audited small. Upstream trued up same day (their
  Q10 supersession note; we are client #2).
- **SQLite as the default Data holiday** (not MeshDB) — the native-host trade
  flips the old call; MeshDB stays the mesh growth path behind the same
  interface ([Antfarm](/concepts/platform/antfarm/index.md)).
- **No cloud BaaS, no hosted image service** — removed by design; cloud is
  opt-in holidays only.
- **E2EE as a pillar**; libsodium as the one crypto dependency; the old
  hardcoded-secret design is burned and stays burned
  ([security](/concepts/platform/security.md)).
- **Workspace shell built on upstream primitives** (splitter + touch metrics +
  the blessed InteractionCombinators pattern); no docking framework is coming
  — per Void Maiz's Q11 ruling (proposed, awaiting their author's
  confirmation; we build against the primitives either way).
- **Kept from the predecessor's plan because it was right**: the model mapping
  (block/event/contact = rune, newsletter = mantle, Antfarm node = holiday,
  `.miga` v2 = holiday registry), the undo boundary (owned mantle state
  undoable; holiday writes logged, not undoable), the compute boundary, tag
  hygiene as temper, and the public-repo posture.
