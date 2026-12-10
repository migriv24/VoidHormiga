---
type: Discussion
title: A release checked on Windows only
description: "The 0.6.0 commit went to main with every test and lint green, and did not compile on Linux, macOS or Android: code inside `#ifndef _WIN32` and `#ifdef __linux__` branches is never built on the machine where the checks run. Found by CI and the APK build before the tag. Hypotheses on why the checks said yes."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-10T00:00:00Z
---

# A release checked on Windows only (2026-12-10)

## What happened

The 0.6.0 commit (`4c40b15`) was pushed to `main` after 89 of 89 tests, every
lint, the layering check and `mago doctor` passed. CI then went red on two of
three legs, and the first APK build of the release failed:

- **macOS**: two socket timeouts new in 0.6.0 built a `timeval` in braces from
  `long` values; `tv_usec` is an `int` there, and clang refuses the narrowing.
- **Linux and Android**: `voidhormiga-cli server install` (new in 0.6.0, the
  Hormiga Server) called two helpers that are private to `server/station.cpp`.
  The call sits inside `#ifdef __linux__`, and Android defines `__linux__`
  too, so the phone library failed with it.

None of it reached a tag: the fixes went in before `v0.6.0` was made. But as
committed, 0.6.0 would have shipped no APK, no Linux archive and no Mac build.

## Hypotheses

- **The checks run where the branch is dead.** Every local check builds on
  Windows, where `#ifndef _WIN32` code is not compiled at all — not tested,
  not even parsed. A green Windows run says nothing about those lines, and
  0.6.0 added more of them than any release before (the server, a socket
  listener, the Reticulum TCP interface). *Would be wrong if* the earlier
  releases' POSIX code had been checked some other way; the log shows CI as
  the only place it ever compiled.
- **A file split moved code away from its helpers.** `station_cli.cpp` was
  split out of `station.cpp` on 2026-12-09; the Windows build of the split
  was clean because the one block that still used the old file's private
  helpers is Linux-only. *Suggests* that a split of a file with platform
  branches needs a compile on each platform, not one.
- **CI was read after the push, not before.** The plan was to check CI before
  tagging, which held; but CI was red on `main` for a while, and CI's own
  Linux image broke the same day (`ubuntu-latest` became 26.04), which made
  the first red look like the runner's fault rather than the code's.

## What changed, and what is unknown

- Fixed: the `timeval` fields set one by one, each cast to its own type; the
  station exposes `shell_quote` and `write_file_atomic` for `install`.
- Found a way to check POSIX branches on this machine: the Android NDK's
  clang (`--target=aarch64-none-linux-android26 -fsyntax-only`, with the APK
  build's include folders) compiles `__linux__` code without a Linux box. It
  failed on the unfixed file and passed on the fixed one. It cannot reach
  `desktop.cpp` (no desktop OpenGL headers in the NDK) or `__APPLE__` code.
- Unknown: whether that check should become a tool every release runs, or
  whether CI before the push is enough. Open as a lean in the log, not a
  question yet.
