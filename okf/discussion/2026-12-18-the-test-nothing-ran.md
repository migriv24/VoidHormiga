---
type: Discussion
title: The test nothing ran
description: "Hormiga Pagina's model test, tests/pagina_smoke.cpp, shipped in 0.6.0 without ever running. CMakeLists.txt never named it, and it did not compile: an edit had turned a `\\n` into a real newline inside a string. 0.6.0's release notes and the OKF described the model as tested. Found on 2026-12-18, when the next piece of work needed the model. Hypotheses on how a test can be written, cited and shipped without anything running it."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-18T00:00:00Z
---

# The test nothing ran (2026-12-18)

## What happened

The [Pagina](/concepts/sections/pagina.md) model (`domain/pagina.hpp`,
`domain/page_templates.hpp`) was written on 2026-12-08 together with its test,
`tests/pagina_smoke.cpp`. The test checks the runs and their edit form, chip
edges kept by difference, the order key, the templates, and a note read as
paragraphs. It shipped in 0.6.0 (2026-12-10).

On 2026-12-18 the next piece of work needed the model, so the test was built
first. It had never been in `CMakeLists.txt`, so no build compiled it and no
CTest or CI run ran it. It also did not compile. In one line, an edit had
turned `<< "\n";` into a string broken across two lines: a `\n` written
through a shell heredoc or a Python edit became a real newline, a trap agents
here had already hit in other files. Once that line was fixed and the test
registered, it passed. So the model was right, but the claim "behind tests"
had been unsupported for ten days. 0.6.0's own notes say the Pagina pieces
"ship inside the core".

The three Pagina tests added in the same days (`chips_smoke`,
`pagina_html_smoke`, `doc_giver_smoke`) were registered and ran. So one session
registered its tests and the other did not.

## Hypotheses

1. **The build ran, so the work felt tested.** The session that wrote the model
   had the shared build busy and probably compiled the test by hand, or meant
   to. Registering it is a separate step, and nothing fails when you skip it.
   What would show this wrong: a transcript where the test was built from CMake
   and the line was dropped later.
2. **The escape broke it after it last passed.** A later scripted edit (the
   test's comment beside that line names a "break-it swarm" check)
   wrote the `\n`. If so, the test passed once by hand and broke afterwards,
   and nothing re-ran it. The same trap had already broken other files.
3. **A release counted files, not runs.** The release session checked "every
   test passes" (89/89). A test missing from CTest is not in that 89, and
   nothing compares the tests in `tests/` with the tests CTest knows. A count
   that is right about what it counts can still miss the file that matters.
4. **Two sessions, one feature, and a known gap left alone.** The model and
   its consumers (chips, export, the giver) were written by different sessions
   on the same days. **The session writing this entry built the consumers and
   saw on 2026-12-08 that `pagina_smoke.cpp` was not registered. It left the
   file alone because the file was another session's, and it did not say so
   when the release asked which files were whose.** Keeping out of another
   session's files was the right rule. Staying silent about a gap in them was
   not. The 0.6.0 release coordination asked every session which files were its
   own and whether they were finished. It did not ask whether each test was
   registered. This one is not a hypothesis: it is what happened.

## What changed

- `tests/pagina_smoke.cpp` is fixed and registered (`hormiga_pagina_smoke`).
- **`tools/lint_tests_registered.py`** runs under CTest
  (`hormiga_tests_registered`) and fails when a `tests/*.cpp` is not named in
  `CMakeLists.txt`. Run against the 0.6.0 tree, it would have failed.

## Still unknown

Whether the test ever passed before 0.6.0, and when the line broke. Nothing in
the logs says.
