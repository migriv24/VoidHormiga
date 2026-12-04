---
type: Concept
title: What a website may publish
description: "The render-seam rules for websites in one place: consent tags (clearance:public, clearance:contact), the organization line's own consent, internal notes, web-hide, contacts never on the map, photo locations stripped, a photo's people named only with consent, video click-to-play, no third party on load, live fragments. Each rule with the mechanism that holds it."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# What a website may publish

A website is where an organization's data leaves for strangers, and some of
the people in it can be harmed by being found. So the rules are **enforced at
the render seam, in code, and tested**, never left to template convention
(CLAUDE.md rule 6, [security](/concepts/platform/security.md)).

| rule | mechanism | test |
|---|---|---|
| A person or organization appears only with `clearance:public` | `render/published.hpp`, the one gate the website, the newsletter and the live index share; it counts and logs what it withheld | headless smoke "directory: …" |
| An email or phone needs `clearance:contact` too | read only inside the gate, only for a rune with the tag | same |
| **A person's organization is printed only if the organization is itself `clearance:public`** (2026-11-18) | the gate's one pass over membership edges skips any organization without its own consent | "…an organization that is not clearance:public is never named" |
| Internal notes (`notes`) reach no output | never read by any renderer; exempt in the field linter with that reason | "internal notes reach no output" |
| `web-hide` removes a rune from every block | the Allomone predicate passed to every query-backed block | existing smoke |
| Contacts never appear on the map | the map block skips them | existing smoke |
| **A published photo carries no location** (2026-11-18) | `render/exif.hpp` `strip_gps`, run on every JPEG staged into `site/assets/`; XMP positions blanked | `tests/web_smoke.cpp` |
| **People linked to a photo are named only with consent** (2026-11-18) | the gallery names linked contacts and organizations only if `clearance:public` | by construction, same rule as the directory |
| Visitors are not reported to a video host by reading a page | `video` ships a poster; the iframe is created on click | existing smoke |
| Nothing third-party loads with the page | fonts self-hosted, no CDN, no analytics; the map's tiles are the documented exception | existing smoke ("reference no external host") |
| A field cannot inject markup | every value is escaped; a video takes a URL and is shape-checked; `custom.css` is a file beside the database, not a field | existing smoke |

## Why the organization line needed its own rule

A person who consents to being listed has not consented to the name of every
group they belong to. "Member of" a support group, a clinic's patient circle
or a legal-aid caseload can say more about someone than their phone number.
The organization's own `clearance:public` is the consent that publishes the
organization, so it is the consent that publishes the line. A real directory
had worked around the missing line by typing organizations into `role` by
hand. That is the operator's choice, and the renderer cannot tell it apart
from a role.

## Why the location had to be stripped

Until 2026-11-18 staging was a byte copy, so every JPEG on every Hormiga
website kept its EXIF, and a phone writes the GPS position of every photo it
takes. The copy in `site/` is the one cleaned, in place and at the same size
(staging compares sizes). The file beside the database is untouched, because
it is the organization's. **WebP and PNG metadata are not yet cleaned**
([roadmap](/concepts/website/roadmap.md)).
