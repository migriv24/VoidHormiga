---
type: Discussion
title: The tests that wrote into the person's own list of databases
description: "Every run of hormiga_store_check, from the day it was added, opened its test databases through the app's own path, which remembers each database it opens in the person's per-user settings. On the author's machine 8 of the 10 entries in the recent-databases list were test files, two per build folder (the development build and three release folders). HORMIGA_PROFILE_DIR, the one override tests set, moves only the profile. Found on 2026-12-21 while checking that the command line still works for agents, because a scratch profile still listed the author's databases. Hypotheses on why a test suite that sandboxes the profile never sandboxed the rest."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-21T00:00:00Z
---

# The tests that wrote into the person's own list (2026-12-21)

## What happened

`hormiga_store_check` (`src/app/store_check.cpp`) proves that a database
larger than the machine opens, takes an edit, saves and opens again. It does
that through the app's own open path, and that path does what it should for
a person: it remembers the database in `settings.json`'s recent list, in the
per-user folder (`%APPDATA%\VoidHormiga` on Windows). The test never moved
that folder. So every run, in every build folder, put its `saved.miga` and
`synthetic-20000.miga` into the author's own list, beside their real
databases, where `plaza databases` and the app's open screen show them.

The one override the tests used, `HORMIGA_PROFILE_DIR`, moves the profile
(the keys, the look, the book) and nothing else. Settings, the databases
folder and Void Rancho's caches and backups stayed the person's.

Found while checking the command line for agents: a run with a scratch
profile still listed the author's databases. The same afternoon, a sandboxed
`plaza search` (new that day) read the author's databases folder, because
that folder is found from the home folder, not the settings folder. It only
read them, and their files were checked unchanged afterwards.

## Why we think it happened (hypotheses)

1. **The override was named for what it moved, and read as if it moved
   everything.** `HORMIGA_PROFILE_DIR` came first, when the profile was the
   only per-user thing a test touched. Later per-user state (settings, the
   list of databases, working copies in a cache, backups as keepsakes) each
   found its own folder by its own rule, and no test asked again whether the
   profile override still meant "nothing of the person's is touched".
2. **Nothing failed.** The extra entries pointed at real files, so the list
   worked; they only crowded it. A test that leaks into a person's data fails
   nobody's assertion, and the only witness is the person's own list, which
   no test reads.
3. **Tests run on the author's machine, as the author.** CI runners start
   empty every time, so the leak never showed there; locally it accumulated
   across four build folders without anyone looking at the list it was
   accumulating in.

## What changed

- `HORMIGA_DATA_DIR` is a whole per-user sandbox: settings, the list of
  databases, the profile and the databases folder
  (`platform/device_paths.hpp`).
- `CMakeLists.txt` gives **every** test of ours its own `HORMIGA_DATA_DIR`,
  `RANCHO_CACHE_DIR` and `RANCHO_KEEP_DIR`, so a new test is sandboxed
  without having to remember to be.
- The author's list was cleaned of the 8 test entries, with a backup of the
  file first, at their word.

## Open

Whether the app should notice an entry in its list that lives inside a build
folder; and whether a test should check, after it runs, that the person's
per-user folders are as they were (a canary).
