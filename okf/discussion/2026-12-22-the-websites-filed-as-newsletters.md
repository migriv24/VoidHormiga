---
type: Discussion
title: The websites the Antfarm filed as newsletters, and the template only a person could apply
description: "Two faults found on 2026-12-22 while making Hormiga Pagina a website builder for a person and an agent. The Antfarm's Documents chamber decides a document's kind from a `document` rune that only the Antfarm's showcase ever wrote, so every website made from a template or the Builder's New was filed as a newsletter since the chambers were built (2026-09-28). And the agent recipe told an agent to apply a template by reading `site_templates.hpp` and replaying it by hand, because applying one was a method of the GUI. Hypotheses on why each lasted."
tags: [status:current, audience:all, confidence:speculative]
timestamp: 2026-12-22T00:00:00Z
---

# The websites filed as newsletters (2026-12-22)

## What happened

**One.** A document mantle tells the Antfarm what it is through one rune:
`document`, with `kind` newsletter, website or screen (`glyphs_blocks.hpp`).
The chambers (`farm_host.cpp` `chamber_commands`, and `migrate_plan`) read that
rune and fall back to *newsletter* when there is none. The only code that ever
wrote one was the Antfarm's showcase (`farm_host.cpp`, `site-doc`). The website
templates (`site_templates.hpp`), the Builder's New, Save as template and a
captured document wrote pages and blocks and no `document` rune. So every
website a person built was a newsletter to the Antfarm: listed as one, mounted
at `/<name>/` instead of `/`, and offered a newsletter's wiring.

Found by the first test of `site connect`: the Connections view said of a site
made from Community Hub *"there is no website called our-garden"*.

**Two.** The [recipe](/concepts/website/recipe.md) for an agent said, at step 1:
*"Headless, a template's commands are in `src/domain/site_templates.hpp`;
replay them into a new document."* Applying a template was
`HormigaApp::apply_template`, reached from the Builder's Templates window; the
`doc` verbs that look like a CLI run only in the app's console (`try_doc_verb`,
`app.cpp`), never in `voidhormiga-cli`. An agent with the shipped binary had no
templates, and an agent without the source had no way to find them.

## Why we think it happened (hypotheses)

1. **The rune was designed for a future that arrived elsewhere.** `document`
   was declared on 2026-07-23 as *"the THEME socket ... from day one"*, for a
   Style tab that would grow into it. The Style tab grew into config keys
   instead (`<doc>:theme.*`), so nothing a person did ever needed the rune, and
   it was never written. Two months later the chambers chose it as the source
   of truth for kind, because it was the declared one.
2. **The showcase is what the Antfarm was tested with.** Every Antfarm test and
   demo builds its websites through the showcase, which writes the rune. A
   fixture that does the right thing hides that nothing else does.
3. **"Newsletter" was a safe default when it was chosen.** Before websites
   mattered more (2026-11-18, [the website](/concepts/website/index.md)), a
   document was a newsletter unless it said otherwise. The default outlived the
   reason for it, and a wrong default fails silently: the site was still
   listed, still editable, still rendered by the Builder's own buttons.
4. **The console's verbs looked like the CLI's.** `doc place`, `note new` and
   `task` are typed into a command line inside the app and are documented as
   verbs. That they do not exist in `voidhormiga-cli` is written nowhere an
   agent reads, and the recipe was written by someone who could see the source.

## What changed

- `domain/site_build.hpp`: `is_website` (the rune says so, or the document has
  pages), `mark_website`, and `new_site`, which writes `kind website` first.
- The chambers and `farm migrate` count a document with pages as a website, so
  every site made before is recognised when its database is opened.
- Applying a website template in the Builder adds the rune.
- `voidhormiga-cli site new --template <id>`, and the recipe uses it.

## Open

Whether the other console-only verbs (`doc`, `note`, `task`, `bulk`, `map`)
should be reachable from `voidhormiga-cli` as process subcommands, as `farm`
and `site` are; and whether `--describe` should list which verbs a session
cannot run.
