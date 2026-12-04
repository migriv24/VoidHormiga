---
type: Concept
title: The community calendar — events on a website
description: "How a Hormiga website shows events the way a community hub does: cost, ages and a registration link on every card; a Free badge; a sticky facet bar of chips built from the events' own tags, with counts, a Free-only switch, search, a result count and Clear; Show more instead of a wall; the month widget and the .ics. Patterns learned from a regional family hub's activity calendar, not copied from it."
tags: [status:built, audience:all, confidence:asserted]
timestamp: 2026-11-18T00:00:00Z
---

# The community calendar

The author pointed at a regional family hub's activity calendar as the model
for how events should work on a website: *"the events have a 'fee' thing where
they say if the event will cost money or not. also the way the hub works, and
the top bar can follow you down."* What was taken from it is the **pattern**,
not the page. Nothing of its wording, styling or assets is used.

What that calendar does well, and what Hormiga now does:

| on the hub's calendar | in Hormiga |
|---|---|
| every card says what it costs | `cost` on `event`; a free one gets a **FREE** badge |
| every card says who it is for | `ages` on `event` |
| a way to sign up | `register` on `event`: a Register button, **hidden once the event is past** |
| a region line above the title | the card's eyebrow: the value of its first facet tag |
| filters for region and age, with counts | `facets` on `event_grid`: chips from the events' own tags |
| a "free events only" checkbox | `free` in `facets`: a Free-only switch |
| a search box, a result count, "clear filters" | in the facet bar |
| the filter bar sticks while you scroll the list | `position:sticky` under the header |
| "load more" | `page_size` and a Show more button |
| an empty state that offers to clear | "No events match these filters" |

## The three facts (`render/event_facts.hpp`)

Free text, typed the way a person says it, because a tag cannot hold "$5
suggested":

- **`cost`**: `Free`, `$5`, `Sliding scale`, `$5 suggested`. These count as
  free: free, gratis, gratuito/a, $0, 0, no cost, sin costo, free admission,
  free entry, free event, entrada gratuita, entrada libre, free to attend. A
  free event prints "Free" or "Gratis" in the page's language, whatever was
  typed. **Blank is not free**: an event that does not say has made no
  promise. **"Free parking, $10 entry" is not free**: nothing *starting* with
  "free" counts.
- **`ages`**: `0-4`, `Teens`, `All ages`. A bare range or number gets "Ages"
  in front of it; words are printed as written.
- **`register`**: a URL. A Register button on the card, **not shown once the
  event's date has passed**. The newsletter gets the same button.

## The facet bar

`set <grid> facets 'region,age,free'` names tag **prefixes**. For each prefix
the bar shows one chip per value found on the events in the grid, with a
count: `region:north` gives a chip "North 3". `free` adds the Free-only
switch, shown only when at least one event is free.

- Within one facet, chips are **OR** (north or south). Across facets they are
  **AND** (north *and* ages 0-4). Free-only and the search box narrow further.
- The count reads "12 events" and follows the filters. Clear appears once
  anything is on.
- **A filter shows every match**, past the `page_size` too: paging is for
  browsing, not for finding.
- With scripting off the chips are hidden and every card is shown.
- A facet named on the block that no shown event carries is reported in the
  render log, with the tag to add.

So the way to give a calendar its filters is **to tag the events**:
`tag storytime +region:north +age:0-4`. Values are humanized for the chip
(`eugene-metro` → "Eugene Metro"); values with digits are kept as written.

## Show more

`page_size 9` shows nine cards and a Show more button that reveals nine more
each press. The extra cards are in the HTML (`data-more`) and hidden only by
`html.js` CSS, so a visitor without scripting sees them all.

## The rest of the block

`query` (with `date:future` for "coming up"), `sort date|date-desc|name`,
`limit`, `columns 1-3`, `detail compact|title|full`, `search auto|on|off`,
`caption`. A database's own dated kinds (`kind`) appear as simple cards.

## The month view

`calendar_embed` is the other half: a read-only month/week/3-day widget with an
"add to Google Calendar" link per entry and the site's `.ics`
(`calendar-<lang>.ics`) to subscribe. It becomes an agenda list on a phone.
Incidents appear only when the query asks for them.

## In the newsletter

The same cards with the same facts: one line of cost and ages, and a Register
button. Facets and Show more are web-only (an email cannot hide a card).
