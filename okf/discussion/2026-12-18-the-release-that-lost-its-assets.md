---
type: Discussion
title: The release that lost its assets
description: "Void Hormiga 0.5.5 and 0.6.0 were published on GitHub with the Linux and macOS archives only: no Windows installer, no APK, and no void-updates.json. Every installed copy's update check has answered 404 since 0.5.5, and no phone could download 0.6.0. Found on 2026-12-18 by a release audit, not by a user report. Hypotheses on how two releases went out half made, and what now fails when it happens again."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-18T00:00:00Z
---

# The release that lost its assets (2026-12-18)

## What happened

A Hormiga release is made in two places. The release workflow on GitHub builds
the Linux and macOS archives and attaches them to the tag. Everything else is
made on the author's Windows computer and uploaded by hand: the Windows
installer (`mago stage`, then `makensis`), the APKs (`build_apk.ps1`, one per
app), and the update feed (`mago feed --artifacts`, which must run after the
archives exist, so it hashes them).

0.5.4 carried 22 assets. **0.5.5 and 0.6.0 carried 6**: the two archives, their
version-free copies, and their checksums. `void.json` points every installed
copy at `releases/latest/download/void-updates.json`, and GitHub's *latest* has
been a release without that file since 0.5.5, so the update check has answered
**404** for every Windows and Linux install since then, and every phone app has
had no 0.6.0 to download. 0.6.0 is the release that made the sync handshake
post-quantum and refuses the old one, so a device that cannot update cannot
sync with one that did.

It was found on 2026-12-18 by asking GitHub for the release's assets during an
audit before the next release, not by anybody reporting it.

## Why we think it happened (hypotheses)

1. **The release order was prose.** The order (tag, the runner attaches,
   download into the stage, `mago feed`, upload) is a paragraph in the 0.1.4
   log entry, and the APKs and the installer are paragraphs in each release's
   entry. A paragraph is followed by whoever reads it. 0.5.5 and 0.6.0 were each
   made by a session that ended once CI was green; nothing told it that green
   CI was half a release.
2. **CI's success said nothing about the rest.** The workflow creates the
   release if it does not exist, with notes, so a tag pushed alone produces a
   release that looks published. Nothing fails, and the page has assets on it.
3. **The failure is silent where it lands.** An update check that cannot read
   the feed is a network failure to the client, the same as being offline. The
   person sees nothing, so there is nobody to report it.
4. **The steps are tied to one computer.** The Android key and the NSIS build
   are on the author's machine ([maintainers](/concepts/contributing/maintainers.md)),
   so a session that had GitHub but not that machine's attention could not have
   finished the release even had it known.

## What changed

- **`tools/check_release.py <tag>`** asks GitHub for the release and fails,
  naming each missing asset, unless every app is there for every platform the
  author asked for: the Windows installer, an AppImage and an APK per app, the
  Linux archive, the checksums, and `void-updates.json`. For the latest
  release it also reads the feed as an installed copy does and checks that it
  names this version. Run against 0.6.0 it reports 29 missing assets and the 404.
  **A release is not done until it passes.** The release order in
  [distribution](/concepts/platform/distribution.md) now ends with it.
- Making the Windows installer and the APKs on a runner would remove
  hypothesis 4. That needs the Android key as a repository secret and a token
  with workflow scope, both the author's call; it is in the developer
  questions.
