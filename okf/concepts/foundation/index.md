---
type: Index
title: Foundation — what Void Hormiga is made of
description: "The concepts that hold before any section exists: what the application's parts are, which of them are separable, and what the data actually is."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-08-27T00:00:00Z
---

**The layer everything else assumes.** These three pages answer questions that
are prior to any feature: what kind of thing is this application, what are its
seams, and what is the shape of the data underneath.

If you are reading the OKF for the first time, read this folder before
[sections](/concepts/sections/index.md).

- [Application boundaries](/concepts/foundation/application-boundaries.md) —
  the three kinds of dependency (runtime / capability package / sibling
  application), what a separation costs a *user* rather than a developer, and
  the four-layer decomposition of the map that says which part of it is
  actually separable. The page to read before proposing that anything be split
  out.
- [Hormiga's three DSLs](/concepts/foundation/dsls.md) — **Builder** = layout
  DSL (a grid, no logic), **Antfarm** = interface/protocol DSL (a node graph,
  the I/O boundary), **Allomone** = logic/scripting (text) that consumes the
  other two. Answers "does changing a card's colour need the Antfarm?" — no,
  the app is the interior default output.
- [Data model](/concepts/foundation/data-model.md) — the five kinds of thing an
  outreach org runs on, as glyphs; tag axes and temper hygiene; relations as
  edges.
- [Network posture](/concepts/foundation/network-posture.md) — **2026-12-03**:
  local-first, mesh-optimal, internet-capable. What loosened (the internet is
  a supported path, a station may be trusted by choice), what did not move at
  all (end-to-end encryption, private runes, the privacy seams, libsodium
  only), the three tests every networking feature must pass, and why every
  other Hormiga user is assumed hostile.
- [Agents and a person's databases](/concepts/foundation/agents-and-databases.md)
  — **2026-12-22**: a `.miga` is large and private. Reading it a piece at a
  time (`miga info`, `list`, `show`, `forget`; `plaza search`; `guide`), the
  four classes of field (plain, personal, internal, secret) and what each tool
  shows of each, and the rules an agent keeps with a person's data.
- [What may be public](/concepts/foundation/what-may-be-public.md) — **read
  before writing down anything a real deployment told you.** Only Hormiga's
  development is committed: no report about a database, no client or person,
  no real slug, count or path. Why the rule failed twice as prose, and the
  lint, hook and staging rule that now hold it.
- [Measures](/concepts/foundation/measures.md) — **2026-10-25, issue #2**: which of
  Hormiga's numbers are values on edges (magnitudes rules compute with) and
  which stay fields (points, positions, identifiers), and the statistics a
  measure's level admits (Stevens, 1946), enforced by Void Maiz's measures.hpp.
- [Kinds are yours](/concepts/foundation/kinds.md) — **the next major version
  (2026-10-06).** Those kinds stop being the application's and become the
  database's: renamed, recoloured, and new ones made, as `kind` runes in a
  `kinds` mantle, with traits (located, dated, listed) that the code asks
  instead of names. The audit, the design, the order of work, the demos.

# What does not live here

The **`.miga` bundle**, the **Antfarm**, **security** and the **data planes**
are in [platform](/concepts/platform/index.md) — they are the machine
underneath rather than the definition of the thing. The open question of what
Hormiga *is* at all (the builder? the antfarm? the database?) is
[Q45](/developer_questions.md), and it is filed as a philosophical question
because the answer changes what this folder should contain.
