---
type: Concept
title: Reliability — how much a device can be counted on as a server
description: "Designed 2026-12-19; phases 1 and 2 built the same day, phase 3 (publishing) on 2026-12-20 with two Void Fruta rounds (the device measures itself, and a member keeps its own view of each server it tries; `voidhormiga-cli reliability [show|seen]`; `server status` and `server doctor` report it; the ladder that ranks paths, pure). Q197-Q201 answered and folded in, with the research behind the thresholds (Tor's relay flags, Reticulum's path expiry). Any device can serve others while it is on; what differs is how much it can be counted on, and that is MEASURED, never declared. A device rune is connected by weighted edges to six measure runes (availability, reach, mobility, power, capacity, record): the weight is the measured value, as a task's priority is. From them a pure rule derives a tier (unknown, occasional, scheduled, dependable, always), and the tier, not the install, makes a server 'reliable' or 'unreliable'. Raw measurements never leave the device; a serving device publishes a bounded summary (its tier, six rounded numbers, a date) as one batch when something moved, and a member believes it only as far as its own record agrees. A role (reference point, holder, large, host) is a second, separate axis: what a server offers, not how much it can be counted on. What exists today, what this replaces, the privacy rules (a schedule and a mobility count describe a person's life), the uses (the ladder, placement, holders), the phases and the open questions (Q197-Q201)."
tags: [status:building, audience:all, confidence:decided]
timestamp: 2026-12-19T00:00:00Z
---

# The ask

> we need multiple different classes of server. Specifically, a "reliable" and
> "unreliable" type of server. Reliability itself needs to have different forms
> of measurements and tiers. nodes in a graph that are connected in such a way
> that we can figure out how much reliability a device has as a server. when is
> it on. how mobile it is. what concepts is the device connected to?
> — the author, 2026-12-19

It extends a ruling that stands: *"we are treating the server as a reliable
node, not like, the CENTER or the BRAIN of everything"*
([network posture](/concepts/foundation/network-posture.md), 2026-12-07). A
server is a member that is more available than others. This concept says how
"more available" is known.

# What exists, and what it lacks (2026-12-19)

| piece | where | what it is | what it lacks |
|---|---|---|---|
| `always_on` yes/no on a profile | the device facet, [network](/concepts/platform/antfarm/v2/network.md) §1; `domain/chambers.hpp` | a person's claim | any check: a laptop can say yes |
| `server probe --always-on --dedicated` | [station](/concepts/platform/station.md), `server/device_probe.cpp` | cores, memory, disk, battery, and the person's answers, to suggest a size | it is a moment, not a history |
| `last_seen` | the members registry (a date) and `sync/peer.hpp` (seconds, in memory) | when a device was last heard | how often, at what hours, for how long |
| station sizes: reference point, holder, large | [plaza](/concepts/sections/plaza.md) §9 | what a station offers | how much it can be counted on |
| the ladder: station, then LAN, then Bluetooth | [plaza](/concepts/sections/plaza.md) §7 | a fixed rank by kind of link | a station that is down outranks a desk that is up |
| the brain of a field kit | Void Hammer, `field-network.md`, `cells.md` | the always-on copy in a room with no internet | nothing measures that it is |
| backoff and keepalive | station §"Members reach the station by a line" | retrying a station that cannot be reached | remembering how often it could not be |

So there are claims, sizes and a rank, and **no measurement**. Nothing in the
family measures reliability: not Void Palabra, not Void Hammer, not Void Rancho
(searched 2026-12-19). Reticulum, the network underneath
([network posture](/concepts/foundation/network-posture.md)), has interface
modes, among them one for interfaces that move (`roaming`), which change how
long it trusts a path; §4 aligns mobility with them rather than inventing a
second meaning (to be checked against Reticulum's manual before it is built).

# 1a. The research behind the lines (2026-12-19, Q197 and Q201)

The author: *"we would need to back this with some research, then i'll let you
decide."*

- **Tor already does this, for relays.** Its directory authorities do not ask a
  relay whether it is reliable. They measure it
  ([dir-spec, "Assigning flags in a vote"](https://spec.torproject.org/dir-spec/assigning-flags-vote.html)).
  `Stable` needs a *weighted mean time between failures* of at least 7 days,
  or the median. `Guard` needs a *weighted fractional uptime* at or above the
  median of familiar relays, capped at 98%, and about 8 days known. Both weigh a
  past period by 0.95 per 12 hours (`STABILITY_ALPHA`, `STABILITY_INTERVAL` in
  Tor's `rephist.c`), so a relay that changes its habits is re-judged within
  days. Hormiga takes the method (measure, decay, a time between failures as
  well as a share) and the two numbers that matter: 98% and 7 days.
- **Availability has a daily and weekly shape on machines people use.**
  Studies of peer-to-peer hosts found availability depends on time of day
  ([Bhagwan, Savage and Voelker, IPTPS 2003](https://cseweb.ucsd.edu/~voelker/pubs/avail-iptps03.pdf)).
  Douceur found daily cycles in a corporation's desktop PCs, and none in the
  file-sharing traces (as reported in
  [Steiner et al., *Long Term Study of Peer Behavior*](https://www.eurecom.fr/publication/2885/download/rs-publi-2885.pdf)).
  Later work splits the day into 24 slots to use it
  ([*Diurnal Availability for Peer-to-Peer Systems*](https://uregina.ca/~nss373/papers/ccnc-diurnal.pdf)).
  So the ledger keeps a week of hourly slots, and `scheduled` is a tier of
  its own: an office PC is predictable, not unreliable.
- **One availability number hides how a machine is on**
  ([Stutzbach and Rejaie, IMC 2006](http://ix.cs.uoregon.edu/~reza/PUB/churn.pdf)).
  50% can be one 12-hour session or four of 3 hours. Hence a share, a time
  between stops and a schedule, never one number alone.
- **Reticulum already has a notion of a moving interface.** Since 2026-12-19
  this is checked against the code, not the manual alone, because the manual
  gives no numbers. The reference expires a path learned through a `roaming`
  interface after 6 hours (`ROAMING_PATH_TIME`), through an `access_point` after
  1 day, and through any other after 7 days (`PATH_TIMEOUT`, `RNS/Transport.py`).
  The microReticulum that Void Palabra vendors does the same. **But Void
  Palabra registers every interface as `gateway` and gives its host no way to
  choose** (`register_named`, `src/reticulum/node.cpp`). So Hormiga computes
  the right mode (`reticulum_mode()`) and cannot set it yet: Void Palabra needs
  a `mode` on its interfaces first.

# 1. Two axes: what a server offers, and how much it can be counted on

**Role** says what a device offers others. **Tier** says how much they can count
on it. They are independent: a large machine can be switched off every night, and
an old laptop can run for a year.

| role | offers | today |
|---|---|---|
| **host** (new) | holds and serves databases while it happens to be on: a member's desktop, the office PC, a field kit's brain | the desktop app and `voidhormiga-cli lan` already serve whoever joins while they run |
| **reference point** | always reachable, relays sealed bytes, keeps nothing it can read | plaza §9, designed |
| **holder** | keeps the databases, so members in other places sync through it | `server run`, built |
| **large** | big storage or compute | plaza §9, later |

| tier | means | measured as (decided, Q197, §1a) |
|---|---|---|
| **unknown** | not enough history to say | under 7 days since its first heartbeat |
| **occasional** | on sometimes, with no pattern to rely on | none of the below |
| **scheduled** | on at hours that can be predicted: "weekdays 9 to 17" | at least 10 usual hours a week (a week hour whose slot share is 50% or more), on at least 85% of them, and mobility at least 0.5 (about three network changes a day at most) |
| **dependable** | on nearly always | on at least 90% of the last 30 days, at least 12 hours between stops on average (Tor-weighted), mobility at least 0.8 (about one network change a day) |
| **always** | a machine that is never off | at least 98% of 30 days (Tor's Guard), at least 7 days between stops (Tor's Stable), power at least 0.95 (mains, awake), reach at least 0.5 (an entry point, a forwarded port or a name), mobility at least 0.9 |

Twelve hours between stops, not a day, because a home machine that restarts
every night for updates is still one members can count on. Its record measure
shows the restarts. `voidhormiga-cli reliability` always says what holds a
device below the next tier (*"runs 1 days between stops on average (always
needs 7); cannot be reached from outside its network"*).

**What is measured is Hormiga, not the machine.** A heartbeat is written while
the app, `lan-stay` or `server run` is running. That is what a member who wants
to sync cares about: a desktop that is powered but has Hormiga closed serves
nobody.

**"Reliable" is a tier, not an install.** A *reliable server* is a device whose
tier is dependable or always; an *unreliable server* is one that serves while it
is on and is occasional or scheduled. Hormiga Server on a machine that keeps
crashing is unreliable; a desktop that never sleeps becomes reliable without
installing anything. The install (`server install`, systemd, a Windows service)
is how a device *tries* to be reliable; the tier is whether it is.

**A scheduled server is useful, not second-rate.** The office PC that is on
during working hours is exactly where a team's database should sync during
working hours. The ladder (§6) uses the schedule: "the office PC will be on at
9" is an answer a phone can act on.

# 2. The measurements

Six dimensions. Each is a number from 0 to 1 that a device can compute about
itself, in a fixed amount of memory (§3).

| measure | the question | computed (built, `domain/reliability.cpp`) | 1 means |
|---|---|---|---|
| **availability** | when is it on? | seconds with a heartbeat over seconds in the last 30 days (or since its first). A heartbeat is written once a minute, and a silence over 150 s is off. A gap after a clean stop is a *shutdown*. A gap inside one running process is a *suspend* (the lid). A gap after no stop is *unclean* (a crash, a power cut, a kill) | on all the time |
| **reach** | can others get to it? | 1 if a link from beyond the LAN was accepted in 30 days (phase 2), 0.7 for a station with a name or a port the person said is open (`reticulum.open`), 0.5 if it dials a Reticulum entry point (reachable by destination), 0.2 otherwise | anyone can dial it |
| **mobility** | how much does it move? (inverted: 1 is still) | 1 minus a sixth of the network changes per day it was on. A change is a new set of local addresses, compared through a hash held in memory only | never changes network |
| **power** | what keeps it on? | its share of on-time on mains, less 0.1 per suspend a day (the probe reads the battery every 10 minutes) | mains, never suspends |
| **capacity** | how much can it carry? | half memory against 8 GiB, a quarter cores against 4, a quarter free storage against 100 GiB | the large size |
| **record** | does it keep working when it is on? | links that succeeded over links tried (phase 2), less 0.1 per unclean stop in 30 days | every link succeeds, no crashes |

**Availability has a shape, not only a percentage.** It is kept as a week of
168 hourly slots in the device's local time, Monday first. Each holds the
share of that hour the device was on, as an average in which each week weighs
0.7 of the week after it, so a change of habit shows within a month. From it come the 30-day share
(the tier), *is it usually on now* (the ladder), and a sentence a person reads:
*"usually on weekdays 9–17"*.

**Two points of view.** A device measures itself (it knows when it ran). Members
measure it too: each member keeps, per station or host it tries, the attempts
and the successes (built 2026-12-19: every dial to a station line or a LAN
member is counted, in `reliability_seen.json` beside the ledger). A server is
*down* in a member's view after two tries in a row fail, and up again at the
first that succeeds; `lan-station list` and `reliability seen` say it in a
sentence (*"not reached for 26 h (41 tries in a row failed)"*, *"reached 3 min
ago, 40 of 41 tries in 30 days"*). A server that accepts a link from an
address beyond its LAN records that it was reached, never from where: that is
how a person learns a forwarded port works (reach 1). The two disagree when a device is on but cannot be reached
from where a member is: the self view says up, the member's view says down, and
both are true. A member's ladder uses its own view; the published tier uses the
device's self view, corrected by reach (§5 for why observers do not publish).

# 3. Bounded, by construction

The [infinite-dataset premise](/concepts/platform/frontier.md) rules out
anything that grows with time or with the database. So no event log:

- per device about itself: the 168 slots, 30 days of counters (seconds on and
  on battery, network changes, suspends, starts, shutdowns, unclean stops,
  links), and a Tor-weighted run length: **3.5 KB, measured after a simulated
  year, the same as after 30 days** (`reliability_smoke`);
- per member about each server it tries: 30 days of attempts and successes, by
  link fingerprint, never by address: about 500 bytes each (505 measured,
  `reliability_smoke`), **at most 64 servers** (the least recently tried is
  dropped), so about 32 KB at most;
- kept in the device's profile folder (`reliability.json`, written atomically),
  **never in a database**: like a station line, it is a fact about one device.
  A station's service keeps its own, under the organization's folder.
  `voidhormiga-cli reliability forget` deletes it.
- since 2026-12-19 `server run` uses the organization's own profile, so the
  app and a station on one laptop keep separate records. Two processes on one
  profile (the app and `lan-stay`) can still meet: each minute is counted once
  (a heartbeat less than 45 s after the last is skipped), each writes through a
  temporary file of its own and a rename, and a beat lost to a race between
  them is a minute missed, never a damaged file. A file that will not parse is
  kept aside as `.damaged` and a new record begins; `forget` removes those too.
- **published** (phase 3): per device per database, one profile rune's four
  fields and six edges, rewritten only when a number moves 0.02 or the tier
  changes, and the date once a week; so a steady station writes about once a
  week, whatever the database's size.

# 4. In the graph

The author asked for nodes connected so that reliability can be read off the
graph. It is the same shape as a task's priority
([tasks](/concepts/sections/tasks.md), `domain/priority.hpp`): an edge to a
`measure` rune whose weight is the value (Void Core SPEC §3.7.1).

```
office-pc --[availability, 0.31]--> availability      office-pc --[role]--> host
office-pc --[reach, 0.40]--------> reach              office-pc --[holds]--> the database
office-pc --[mobility, 0.98]-----> mobility           office-pc --[serves]--> its website
office-pc --[power, 1.0]---------> power              office-pc --[same-person]--> ana-laptop
office-pc --[capacity, 0.55]-----> capacity
office-pc --[record, 0.97]-------> record             tier (derived): scheduled
```

- **The device** is its profile rune `p-<12 hex>`, which exists
  ([network](/concepts/platform/antfarm/v2/network.md)). It gains four fields
  (phase 3): `serves` (station or host), `tier`, `measured` (a date, never a
  time) and `schedule` (empty unless asked for, §5). `always_on` stays, now
  read as *the person's claim*, and is shown beside the measurement (*"says
  always on; on 71% of the last 30 days"*). The edges come from the profile:
  `link p-… rel-availability --relation reliability --weight 0.99`, the
  weight rounded to 0.01.
- **The six measures** are runes of glyph `reliability`, Void Core kind
  `measure`, one of each per database, made the first time a device publishes
  into it, as `priority` is. **Which databases (Q200, decided):** each one the
  device holds or serves, and nowhere else.
- **The tier is published, and checked (changed in phase 3).** The device
  derives it from its own ledger, which holds more than the six numbers (the
  run length, the week's slots), so the six weights alone cannot re-derive it.
  It writes the tier beside them, and a reader checks the one against the
  other (`graph::reading_of`): a tier its own numbers cannot reach (`always`
  under 98% availability, 0.95 power or 0.5 reach; `dependable` under 90%), or
  fewer than six edges, is read as **unknown, with a conflict shown**; so is a
  date more than 14 days old, or one in the future. A claim of `always_on`
  beside a tier that is not reliable is shown as a conflict too. The Allomone
  rule over the same edges is still to come, and would make that conflict a
  visible relation, which is what [Allomone](/concepts/allomone/index.md) is
  for.
- **The concepts a device is connected to** are the edges it already has or
  gains: the databases it `holds`, the sites it `serves`, its `role`, the person
  (`same-person` links between profiles), and the room it was last heard in. A
  question such as *"which databases have no dependable holder?"* is a query
  over these edges, not a new table.
- **It is a mantle and a holiday, like everything else.** The six edges are the
  device's reliability mantle, drawn together on its face. The measuring is a
  holiday in the Antfarm, `reach: reliability`, placed **each** (every device
  measures itself), whose face shows the device's own numbers.

# 5. Privacy: a schedule is a person's life

When a phone is on, and how often it changes network, describe where a person
goes and when they sleep. The [network posture](/concepts/foundation/network-posture.md)
assumes other users may be hostile.

**Quiet by default (Q198, the author, 2026-12-19):** *"i would like to
semi-host from my laptop, and i don't want the whole world knowing my ip
adress and being able to remote access my laptop. so for the most part, things
stay quiet and secret. however, hormiga people should be able to like, use a
server? like reticulum, because 'servers' are really just nodes in a larger
mesh network."* So a serving device is **a destination, not an address**. It
dials out to an entry point and is reached through the mesh, by members who
already hold the room. When the person forwards a port, the address goes only
into station lines they hand to people, never into a database, a card or an
announce. What listens on that port is the sync handshake, which proves the
room before anything else; it is not a remote shell, and it opens nothing else
on the machine. The rules:

1. **Raw measurements never leave the device.** Only the six numbers and the
   tier are ever published; the 168 slots are not.
2. **Publishing is per device and off for personal devices (Q199, decided).**
   A station or a device with role `host` publishes its summary into the
   databases it holds or serves, because that is the point of it. A phone or
   laptop with no serving role publishes nothing about its reliability. On the
   open plaza its card, fetched and never broadcast
   ([plaza](/concepts/sections/plaza.md) §3), says a name, a colour, an avatar,
   the device's kind (phone, laptop, desktop), what it can do, and its tier
   when it serves. It never carries a key, an address, or anything that admits.
   Plaza asks for the Bluetooth permission before it looks.
3. **Mobility is a count, never a place.** No network name, address, gateway or
   location is stored, only that the attachment changed. The comparison uses a
   salted hash held only in memory.
4. **The schedule sentence is shown to the device's owner**, and published
   only by a station **whose person asked for it**
   (`voidhormiga-cli reliability publish hours on`; off by default). Changed
   in phase 3 after Void Fruta's threat models: a laptop that runs `server
   run` is a station too, and its hours are its person's routine. A host never
   publishes them. Without them a member learns a station's hours from its own
   dials, which it keeps (rule 5).
5. **Observers do not publish.** A member's view of a server stays on the
   member's device. Otherwise a hostile member could write that a good station
   is down. A member's own ladder already uses its own view; nothing else
   needs it.
6. A published summary is the internal-notes class: no output (a newsletter,
   a site, an export) ever carries it, checked at the render seam
   (`kinds::withheld` and `kinds::on_public_map` refuse `profile` and
   `reliability`).
7. **A published tier is a claim, not a fact (phase 3).** Sync deltas are not
   signed, so anyone holding the room key could write another device's tier
   and edges, or erase them. So the member's own record outranks it: in the
   ladder, a path this device has reached in 30 days goes above every path it
   has not, whatever that one claims, and among reached paths a claimed tier
   counts only while this device's own success rate is 0.9 or more. A forged
   `always` can order paths nobody has tried, and nothing else. A device that
   serves puts back what it published, even an edit under the 0.02 that keeps
   writes quiet, when what is there contradicts its own tier.

# 6. What it is for

- **The ladder** (plaza §7): paths are ranked by tier, then by kind of link. A
  dependable station outranks the LAN, and a station that has been down for a
  day does not. A scheduled host that is usually on now ranks as dependable for
  this hour.
- **Holding** (plaza §7, "when a station dies"): a database whose only holders
  are occasional is shown as such: *"no dependable holder: if Ana's laptop is
  off, members in other places cannot sync"*. That is the one thing a person
  can fix, so it is the one thing shown.
  Built in phase 4 as `graph::holding_of`, shown at the end of `lan-station
  list`.
- **Placement** (network §3; not built: profile placement comes first): a rule that must run at night may be placed only
  on a profile whose tier is dependable or always. `farm plug` says why it
  refuses.
- **Station lines** (station, plaza §7): an offer shows the station's tier with
  its lines: *"lives at this station: dependable, on 99.2% of 30 days"*.
- **Hormiga Server itself**: `server status` and `server doctor` report the
  station's own measures and say what lowers them (*"on battery"*, *"restarted
  four times today"*).

# 7. Phases

| phase | what | test |
|---|---|---|
| 1 (**built 2026-12-19**) | `domain/reliability.hpp`: the ledger, the measures, the 168 slots and their decay, Tor's weighted run length, the tier and what holds it back, the schedule sentence, the Reticulum mode, the publishable `Summary`, pure. `app/reliability_log`: the heartbeat in the LAN tick (the window, `lan-stay`, `server run`), clean stops, `reliability.json`. `voidhormiga-cli reliability [show\|summary\|forget] [--json]`. Also from phase 4: `server status` and `server doctor` report each held database's tier, as a warning and never a failure. The heartbeat is not yet a holiday on the Antfarm's face | `hormiga_reliability_smoke`: a station (always), an office PC six hours west of UTC (scheduled, "weekdays 9-17"), a laptop that sleeps and moves (not reliable), a phone on a new network every two hours (occasional, `roaming`), a desktop that crashes nightly (dependable, its record low), a new device (unknown), two processes counting one minute once, shutdown, unclean and suspend told apart, the file bounded after a year |
| 1b | Void Palabra: a `mode` on its interfaces, so Hormiga sets `roaming` from `reticulum_mode()` | a phone's TCP client interface registered `roaming` |
| 2 (**built 2026-12-19**) | members' views: `observe()` on every dial to a station line or LAN member (`net_dial`), `note_inbound()` on every accepted link that proves the room (reach 1 when beyond the LAN); `reliability seen`; `lan-station list` says what this device saw. The ladder as a pure function (`ladder()`): down paths below every other, then the published tier (a scheduled host counting as dependable in its hours), then station, LAN, radio, then success. Not yet: radio peers observed, and the app dialing in the ladder's order (it dials every path at once today) | `hormiga_reliability_smoke`: a station down a day on the backoff (294 tries, down 24 h, below the LAN and the radio) is back on top at its first answer; one failure is not down; a dependable desk outranks an unknown station; 64 servers kept. `hormiga_station_seen` (end to end, loopback): a real member's view says down while the station is off and up after one dial, `lan-station list` says both, the station keeps its own record in its own profile, nothing reaches the database |
| 3 (**built 2026-12-20**) | publishing (`domain/reliability_graph.hpp`, header-only): the `reliability` glyph (kind `measure`) and its six runes `rel-<measure>` in the `network` mantle, made the first time a device publishes; the profile's four fields; quiet writes; withdrawing; the defensive reading. When: every boot reconcile of a database (`farmhost::network_self_commands`, in the same batch as the profile's first upsert), and a station at start and hourly (`station-run`), writing its copy straight after. Who: a station always; a device whose person ran `reliability publish on` (role `host`); nobody else, and turning it off takes it all back on the next open. `reliability publish hours on` for a station's schedule. The ladder trusts the member's own record over a claim (§5 rule 7). Not yet: the Allomone rule, the measuring holiday's face, signed deltas | `hormiga_reliability_graph_smoke` (a real Core): six runes and edges, withheld by kind; the same numbers or a wobble write nothing; a change writes its edge and the date; a week writes the date; a member reads stale, inconsistent and claimed-but-unmeasured as unknown with a conflict; a second publisher reuses the runes; withdrawing; a first start publishes in one batch; a nudge across a threshold is repaired; a future date is due; `today` that is not a date writes nothing. `hormiga_reliability_smoke`: a forged `always` loses to a reached path. `hormiga_station_seen`: the station's copy holds its profile, tier, date, six rounded edges and no hours, and none of the record's own keys |
| 4 (**built 2026-12-20**, in part) | the uses. Built: `lan-station list` in the ladder's order (`rank_stations`, the member's own record first, then each line's published tier), each line saying what its station publishes (`publishes: dependable`, and the conflict when it is not believed), and the list ending with who holds the database (`graph::holding_of`: every profile in `network` that publishes it serves, most dependable first; "no dependable holder: if …" when none is dependable, "not known" when none publishes). Not built, and why: **placement** waits for profile placement itself, which `farm plug` does not have yet; **`server status` naming holders** would bring the Core into the server-only target for one sentence; **dialing in the ladder's order** stays "every path at once", because a station never dials and a member must stay current with every path it has: the ladder orders what is shown, not what is tried | `hormiga_reliability_graph_smoke`: no holder is "not known"; a laptop host alone is "no dependable holder" naming it; a dependable station is named first and makes the database held; the same station a month later is stale and the database is not held; a phone that does not serve is no holder. `hormiga_station_seen`: `lan-station list` says what the station publishes and who holds the database |

# Decided questions

[Q197–Q201](/developer_questions.md), answered 2026-12-19 and folded in above:
the thresholds (§1a and §1, decided from research), observers do not publish
and a serving device stays quiet (§5), what a personal device shows (§5), where
a summary lives (§4), and mobility following Reticulum's `roaming` (§1a; phase
1b).
