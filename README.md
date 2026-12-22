# Void Hormiga

**The outreach organization's application.** Void Hormiga keeps a
community-outreach organization's people, events, tasks, images and resources
as **tagged runes**, and composes newsletters, websites and pages out of that
data. It is local-first and encrypted, and members share one database
device to device. Native C++20 on **Windows, Linux and Android**; no browser, no
account, no cloud required.

Every change (a contact edit, a block snap, a task moved, a deploy) is a
logged, replayable dispatcher command, so the apps, the CLI and an agent all
work through the same door.

## The apps

Hormiga is one application with several faces. Every app below is the same
core, the same sync and the same `.miga` database file: an edit made in one is
seen by all the others, on every member's device.

| App | What it is for |
|---|---|
| **Void Hormiga** | Everything: the data, the newsletter and website builder, the map, publishing. The base the others are faces of. |
| **Hormiga Calendar** | Events and tasks: month, week and day views, tasks you can put in order, filters that show or hide. |
| **Hormiga Maps** | The organization's territory: a map with layers and shapes you draw to tag what falls inside. |
| **Hormiga Notes** | Notes in markdown, with `[[links]]` to anything in the database and a daily note for each day of the calendar. |
| **Hormiga Plaza** | Who is around you, as figures on a square, over Bluetooth (in testing since 0.8.0); the tags you give people and which databases each tag opens, with what right; your databases, and your pin as twelve words. |
| **Hormiga Pagina** | Documents: pages written in a prose editor whose words can point at anything in the database. Websites: start from a template, edit pages and blocks, check, preview and publish through the Antfarm (in testing since 0.9.0). |
| **Hormiga Server** | A machine that never sleeps: it keeps an organization's database in sync for members in other places, and hosts its websites. Part of `voidhormiga-cli`, on Windows and Linux. |

## Installing

Download from **[the latest release](https://github.com/migriv24/VoidHormiga/releases/latest)**.

- **Windows:** `VoidHormiga-windows-x64-setup.exe` installs every app, each with
  its own Start-menu entry, plus `voidhormiga-cli`. It installs per user, under
  `%LOCALAPPDATA%\VoidHormiga\`, and needs no administrator.
- **Linux:** one AppImage per app (`HormigaCalendar-x86_64.AppImage`, …): mark it
  executable and run it. The `VoidHormiga-linux-x64.tar.gz` archive holds every
  app and `voidhormiga-cli`. Built on Ubuntu 22.04, so it runs on any
  distribution with glibc 2.35 or newer.
- **Android:** one APK per app (`HormigaCalendar-android-arm64.apk`, …), for
  64-bit ARM phones. Every release is signed with the same key, so a new one
  installs over the old.
- **macOS:** archives are built, but nobody has run them yet.

**Side by side.** On Windows and Linux each version installs into its own
folder, so installing a new one leaves the old one working. Taking an update
is a decision you can take back, and nothing here ever deletes a version
folder.

**Running a server.** `voidhormiga-cli server guide` prints every step of
setting up a Hormiga Server, as commands a person or an agent can run. On Linux
it runs under systemd; on Windows each organization is its own Windows service
(`server install`, in an administrator terminal). See
[the station](okf/concepts/platform/station.md).

### Updates

There is no updater to install and no hub to sign in to. Each release carries
one static `void-updates.json`, and each installed copy reads its own entry:

```
voidhormiga-cli update            what is installed, and the setting
voidhormiga-cli update --check    ask the feed (a network request)
voidhormiga-cli update --install  check, download, verify, launch
voidhormiga-cli update --startup  let the app ask the feed when it opens
voidhormiga-cli update --never    never offer updates again
```

The desktop apps do the same thing behind a prompt, and both say the same words
about the same release. **Two rules it keeps:**

- **It never checks without being asked.** A check is a network request a person
  did not make, so a new install asks permission before its first check. "Don't
  ask again" is real, is stored beside the installation rather than in your
  database, and is never asked again.
- **It never installs without being told.** The download is checked against the
  feed's SHA-256 before it can run, and a file that fails is deleted. Releases
  are not signed yet, and the prompt says so: the checksum proves the download
  arrived intact, not who built it.

On Android the APK is the update: install the new one over the old.

## The ideas

- **Documents are block stacks.** A newsletter issue or a website page is a
  stack of block runes, and snapping a block into the stack *is* the ordering
  gesture. Query-backed blocks stay live against the database. One block graph
  renders to many outputs: the same `event_grid` becomes email HTML or a
  responsive web page. See [blocks & domains](okf/concepts/sections/blocks-and-domains.md).
- **Meaning lives in the graph.** A task's priority is the weight of its edge to
  a `priority` rune; a daily note and the calendar share one `day` rune; a tag
  in Plaza is an edge that opens databases. Nothing is a hidden field one app
  understands and another does not.
- **The Antfarm is the organization's backends made visible:** one node per
  configured service (data, assets, deploy, import, translate…), with typed ports
  and live status. The default Antfarm is entirely local: embedded SQLite,
  files on disk, and a snapshot fallback, so no failure leaves a dead app. Cloud
  is something an admin *adds*. See [the Antfarm](okf/concepts/platform/antfarm/index.md).
- **Encryption is a pillar.** Sharing between devices uses post-quantum
  cryptography (ML-KEM with X25519), and every profile has a post-quantum signing
  key (ML-DSA-65 with Ed25519). The crypto is vendored libsodium and
  mldsa-native, never hand-rolled. Private fields are kept out of anything
  published at the render seam, where a test can check it. See
  [security](okf/concepts/platform/security.md).

## Status

Working software, still before 1.0. What runs today:

- **One database, many front-ends.** The six apps on a desktop or a phone, and a
  headless CLI so an agent in another folder can drive the same database. None
  is a second code path: the newsletter an agent builds is byte-identical to the
  one the button builds. `voidhormiga-cli guide` is where an agent starts: it
  reads a large database a section and a page at a time, and withholds what is
  personal, internal or secret unless the run asks for it.
- **Data:** contacts, events, organizations, tasks, notes and resources
  as tagged runes, over an embedded SQLite spine with CSV import.
- **The Builder:** documents as a canvas of snapping block runes with a live
  preview, rendering to bilingual email HTML and a multi-page static website.
  **Pagina** writes pages as prose, and builds websites with the Builder's
  blocks (`site` on the CLI does the same).
- **Territory:** a native map with layers, drawn shapes that tag what they
  cover, and PNG export.
- **Allomone:** a rules language over the rune graph, derive-only, where two
  rules that disagree produce a visible conflict instead of a silent winner.
- **Publishing:** static sites to Cloudflare Pages or GitHub Pages, plus
  S3-compatible storage, all spoken natively. No Node, no npm, no
  Python at runtime.
- **Sharing:** device to device on the local network or through a Hormiga
  Server, merge-first. Plaza decides what each person may do with a database:
  online view, view, edit or share.

The development history is [okf/log.md](okf/log.md); open design questions are
[okf/developer_questions.md](okf/developer_questions.md). Start reading the
design at **[okf/index.md](okf/index.md)**. [DESIGN.md](DESIGN.md) is the dated
founding document, the one place that refers to the project Hormiga replaced.

## Building

Hormiga is built on its sibling projects in the Void family, each its own
repository, cloned beside this one:

| Folder | Repository | What it gives Hormiga |
|---|---|---|
| `../VoidCore` | [void-core](https://github.com/migriv24/void-core) | the engine, behind a C ABI |
| `../VoidMaiz` | [VoidMaiz](https://github.com/migriv24/VoidMaiz) | the view library: node graphs, the prose editor, the phone shell |
| `../VoidAllomone` | [VoidAllomone](https://github.com/migriv24/VoidAllomone) | the rules language |
| `../VoidPalabra` | [VoidPalabra](https://github.com/migriv24/VoidPalabra) | history, versions, merge, persistence and sync |
| `../VoidRancho` | [VoidRancho](https://github.com/migriv24/VoidRancho) | the cache the apps share a database through |
| `../VoidHammer` | [VoidHammer](https://github.com/migriv24/VoidHammer) | networking: finding devices and reaching them (optional: without it the apps build with networking absent, and CMake says so) |

A missing required sibling fails configuration with a message naming the
variable to set. Then, with a C++20 compiler, CMake and Ninja:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure -E reduce_conformance
build/bin/voidhormiga                      # the full app; --app calendar|maps|notes|plaza|pagina for the others
build/bin/voidhormiga-cli --describe       # the headless briefing
```

`reduce_conformance` is Void Maiz's test against Void Core's newer fixtures;
CI leaves it out too.

- **Android:** `powershell -File android\build_apk.ps1` builds the full app's
  APK, and `-Flavor calendar` (or `maps`, `notes`, `plaza`, `pagina`) the
  others. It needs the Android SDK and NDK, and no Gradle. See
  [android/README.md](android/README.md).
- **AppImages:** `tools/make_appimage.sh`, run by the release workflow on the
  Linux archive.
- **The Windows installer** is staged by [Void Mago](https://github.com/migriv24/VoidMago)
  from [`void.json`](void.json) and compiled with NSIS. The whole release
  procedure is in [distribution](okf/concepts/platform/distribution.md).

**Layout:** `src/app` (the shell all apps share) · `src/main` (the desktop, the
CLI and its verbs) · `src/desk` (desktop windows) · `src/phone` (the phone
screens and the app flavours) · `src/domain` · `src/render` · `src/publish` ·
`src/gis` · `src/sync` · `src/server` (Hormiga Server) · `src/update` ·
`src/platform` · `src/ui`, with `tests/`, `tools/` (linters, release checks),
`android/`, `okf/` (the design) and `vendor/` (every third-party dependency,
with its license). No package manager, no CDN, no framework.

## The family manifest

[`void.json`](void.json) declares what this project is, which Void projects it
requires and at what versions, and what it provides: the build-time twin of
`voidhormiga-cli --describe`. Void Mago reads it to resolve the family and to
build the installer; every Void repository carries one at its root. Its
`release` block is what the update prompt shows a person, including
`behavior_changes`: what changed for people that a version number cannot say.

## Contributing

Reports, requests, platform testing and pull requests are welcome; start at
[CONTRIBUTING.md](CONTRIBUTING.md). `voidhormiga-cli report` prints what a bug
report needs and a link to the form. Security problems go privately through
[SECURITY.md](SECURITY.md). Agents working in this repository start at
[AGENT-GUIDE.md](AGENT-GUIDE.md).

Hormiga holds other people's information, so nothing from a real organization
belongs in an issue or a pull request: show the problem on the demo cat colony
instead.

## License

MIT; see [LICENSE](LICENSE). Third-party components are vendored, never
fetched, and each ships its license beside the code it covers; they are indexed
in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
