---
type: Concept
title: Hormiga Plaza — giving people tags, and letting the tags share
description: "Opened 2026-12-09. Hormiga Plaza is the app for sharing: a local, visible plaza of the people nearby (Bluetooth first, never the internet), where instead of friending someone you GIVE them a tag only you chose, and a separate page maps tags to whole databases with a right (view, edit, share). Once set, sharing happens by itself, over a station first, the LAN second and Bluetooth last. It is also the device's manager of databases: where each came from, who gave it, with what right, and whether it reaches a station. The book of tags and grants is built (domain/plaza.hpp, `voidhormiga-cli plaza`), and so is the first enforcement of a right: the sharer's book decides a joiner's right, and a device holding less than share will not pass a database on. Since 2026-12-20 the open plaza is built (untested on phones): a square of who is near over Bluetooth, placed by Void Buzz, with figures, cards, pins as words and local tags. The giving moment, online-only view, the tunnel and the policy as Allomone are designed here and not built. Second round the same day: the author's answers (Q181, Q182, Q184, Q187, Q189, Q190) are folded in."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-09T00:00:00Z
---

# The brief

The author, 2026-12-09, after the Hormiga Server security pass:

> basically just going to be an application for JUST sharing things

Sharing a database had become an ordeal, mostly the part where people verify
each other, and reconnecting afterwards was a second one. Hormiga Server (a
[station](/concepts/platform/station.md)) is set up once and hopefully not
touched again. Plaza is the opposite: used constantly, above all on phones, and
it *"will actually be the manager for databases on a device, databases coming
in and from where"*. The author called it a big shift. Host and client still
exist, but the ideal is being connected to "the mesh".

The rules as given:

1. **Assume every device has Bluetooth, and ask for it.** Bluetooth LE works
   between Android and Apple phones, so Plaza connects to any and all devices
   nearby and makes a mesh of them.
2. **What the plaza shares is very limited**: a profile (who am I) and what the
   device can do. It is visible to anyone running Hormiga nearby.
3. **The plaza is a visible place**: people as avatars, gamified and fun. It is
   **not** trustworthy by itself, but its people are assumed to be local and
   nearby. **Plaza is never open to the internet**: you join a plaza only
   through a local connection.
4. **Give tags, don't add friends.** Pick a person ("who's mark2424?") and give
   them a tag you made up and will remember ("trusted"). They see that they
   were given it. Several tags per person: tags are how a person defines their
   own levels of privilege. Internally a tag is "decently long" and encrypted,
   a kind of second factor.
5. **Tags do not grant access by themselves.** A separate page maps databases
   to tags, with how much access. Whole databases only for now. Once set,
   sharing and access happen by themselves.
6. **View is not share**: someone may see a database without being allowed to
   pass it on. That is managed on the sharer's device.
7. **The transfer page's first question is whether a database reaches a
   server.** Stations are nodes, the most reliable ones; a transfer *points the
   person to a server*.
8. **Server becomes a shell over any backend**: one language for a station
   that can be stood up on this machine, behind a Cloudflare tunnel, or on a
   rented machine from pasted credentials. Local hosting stays first (§9).
9. **The paths, in order**: a station is the new main way devices connect, the
   local LAN is the backup, and Bluetooth is the worse backup (§7).

The author's example policy, with the names made generic:

| tag | opens |
|---|---|
| family | every database except `personal.miga` and `love.miga` |
| partner | `love.miga` (that person holds *family* too) |
| friend | `hangouts.miga` |
| coworker | `work.miga` |
| club | `CLUB.miga`, an organization's database whose members all trust each other |
| club_volunteer | `CLUB.miga`, **view only** |

`tests/plaza_smoke.cpp` resolves exactly this table.

# 1. What Plaza is, among the apps

**Plaza is a Hormiga app, not a product of its own** (Q181, answered
2026-12-09): *"the base hormiga application can do what plaza can do (or we
should add things to it, such that it can). The phone's migos is going to
become plaza. Plaza is basically replacing all the migos and sharing of the
mobile applications and everything else in hormiga."* It is a face of the one
application ([sibling apps](/concepts/sections/sibling-apps.md)): the same
core, the same dispatcher, the same `.miga`. In the author's words it is
*"mostly moving things around a bit, now with better cryptography"*, for an
easy experience of sharing.

What moves where (the second swarm's map, `plans/fruta-plaza-r2-2026-12-09/`):

| today | in Plaza |
|---|---|
| the phone's **Migos** screen ([mobile](/concepts/sections/mobile.md)): who is here, SIGNAL and PING | the **square** of avatars; signal and ping become a person's reachability on their card |
| Migos's transfer bars, hosting from a phone, approving with the code, leaving for good | the **Transfers** page |
| Migos's radio switches | Plaza's settings |
| the Calendar's drawer entry *Sharing* | Plaza |
| the desktop **Share window** (`ui/share.cpp`) and the databases list (`ui/databases.cpp`) | Plaza's pages on the desktop: the base app does all of it |
| **Migas**, the databases on the phone | Plaza's **Databases** page (Q194: lean, Migas moves in; each app's drawer keeps *open* and *new*) |
| nothing | giving a tag, the book, the tags-to-databases page |

The move is a series of small steps, each keeping every current flow
working: an open presence with no new screen, then Plaza beside Migos until
it does everything Migos does, then the card and the tags, then the giving
moment, then stations on the plaza, then the desktop Share window, and
Migas last.

What it adds to what was built:

| exists | Plaza adds |
|---|---|
| a profile per device, outside every database ([LAN sharing](/concepts/platform/lan-sharing.md) §1), with a post-quantum key since 2026-12-08 | an avatar small enough to cross Bluetooth, and a public **card** |
| discovery per database: a LAN beacon and a Bluetooth advertisement carrying only a keyed hash of the room key, so devices of other databases are never shown ([radios](/concepts/platform/radios.md) §2) | an **open** plaza beside it, where anyone with Hormiga nearby is shown. A new layer, not a change to the old one: room discovery keeps hiding databases |
| joining a database: offer, a typed code, approval, the bundle and the room key sent under handshake v3 ([collaboration](/concepts/platform/collaboration.md)) | approval by **policy**: a grant in the book stands in for the person tapping Approve |
| tags on runes, and *givers* that bestow them by a rule (`domain/bestow.hpp`) | tags given **person to person**, kept outside every database |
| permissions are tags, never a role table ([identity](/concepts/platform/identity.md) §4) | the same rule, at the level of whole databases |

# 2. The book: built

**Who I trust is a fact about me, not about any database**, the way the
profile is. So Plaza's records live in a small Void Core document of their own
beside the profile (`<profile>/plaza.json`), and every change to it is a
dispatcher command, logged and replayable like any other. The members registry
is built the same way. `domain/plaza.hpp` holds it, purely:

| kind | one rune per | fields |
|---|---|---|
| `plaza_tag` | tag I can give | a random 128-bit id (what the crypto binds, never shown), the label, a colour, an epoch |
| `plaza_gift` | tag I gave to one person | the tag, the person's pin, the name they used then, the date, taken back |
| `plaza_grant` | (tag, right) | the databases (`*` = all on this device), `except`, the right |
| `plaza_given` | tag someone gave me | their pin, their name then, **their** label for me, the token, the date |

**A person is named by their post-quantum pin**: the BLAKE2b-128 of their X-Wing
public key, the same pin a member row and a station line hold. A name and an
avatar are what someone *calls* themselves, and anyone can copy both. The pin is
what a protocol-3 handshake proves. So a gift is made to a pin, and the name
beside it is only a note.

**Rights are ordered: view < edit < share. Tags add and never subtract.** For
each database, a person gets the strongest right any of their tags grants, plus
the list of tags that gave it. An `except` limits only its own grant, so
*family* (everything except `love.miga`) and *partner* (`love.miga`) together
open both. A grant naming a database that is not on this device opens nothing.

**Labels are typed by people and must never break a command**: 1 to 32
letters (any script), digits, spaces, `-` or `_`. Database names are file
names. Both are checked before anything is dispatched.

The CLI (`main/plaza_verbs.cpp`; every verb takes `--json`):

```
voidhormiga-cli plaza me                          # my card, and my pin
voidhormiga-cli plaza tag new family --color '#2e7d32'
voidhormiga-cli plaza grant family '*' --except personal.miga,love.miga --right edit
voidhormiga-cli plaza grant club_volunteer CLUB.miga --right view
voidhormiga-cli plaza give family <pin> --name cousin
voidhormiga-cli plaza access <pin>                # what the book opens to them here, and why
voidhormiga-cli plaza who CLUB.miga               # everyone the book opens it to
voidhormiga-cli plaza take-back family <pin>
voidhormiga-cli plaza tag retire family           # every token of it stops verifying
voidhormiga-cli plaza databases                   # each database here: does it reach a station?
voidhormiga-cli plaza book | tags | ungrant
```

**A database is named by its file name for now**, so two `notes.miga` files
in different folders are one name to the book (Q188; lean: its id, once it
has one).

# 3. The open plaza (built 2026-12-20, untested on phones)

A one-hop Bluetooth LE presence, over Void Hammer's radio holiday. **Rebuilt on
2026-12-20** from the author's fourteen points: *"the plaza button is meant for
'who is arround me?' and a visual representation of that"*, *"we should not be
sharing confidential information such as what databases a user is actually a
part of ... users in a single plaza aren't necesarily friends. they still see
each other though. There is no 'ghost mode'"*. The design below replaces the
2026-12-09 one (a near-silent advertisement and a card fetched over GATT) where
they differ; what changed and what it costs is said at the end.

- **The beacon** (`domain/plaza_square.hpp`, pure). Thirteen bytes under the
  Plaza service UUID `6d61697a-0004-…`, in the scan response of a
  non-connectable advertisement (`MaizRadio.java`, API 26+). A device turns
  pages every half second: byte 0 is a version and a page type, bytes 1–4 a
  **session id** (random each time the app opens, never stored), bytes 5–12 the
  page. Page 0, *who*: the device's kind, its look (4 bytes), whether it serves
  and its [reliability](/concepts/platform/reliability.md) tier, the name's
  length and the strength read at one metre. Pages 1–3: the name, 24 bytes at
  most. Pages 8–11: *what I hear*, up to the eight nearest, each three bytes of a
  session id and a dBm. A receiver puts the pages back into a card.
- **The card says who, never what they hold**: a name, a figure, a kind of
  device, whether it serves. **Never** a pin, a key, an address, a database or a
  room (Q199, and the author's point 5). The e2e test checks that no pin crosses
  (`tests/plaza_near_e2e.sh`). To give a tag, the other person reads their pin
  aloud (§4, and the pin as words below): nothing in the air is enough to name
  someone.
- **Where everyone stands** is Void Buzz's locate (`voidbuzz/locate.hpp`, Q203,
  the author: *"this functionality belongs to Void Buzz"*): each device's own
  readings and the readings each neighbour pages out, smoothed per link (a
  median, then a half-life average), turned into metres by the log-distance
  model, laid out by stress majorization, aligned to the last frame so the
  square never spins, and glided. Weaker means further, roughly: *"we don't need
  this to be super accurate right now"*. GPS stays out (point 6). A build
  without Void Buzz places each person at the distance my own radio reads, in a
  direction of their own.
- **On from a tap until the app closes** (Q205, adopted): the first visit asks
  for Bluetooth (Android's Nearby devices) and says what being on means. **No
  ghost mode**, and "hide me" is dropped; "block this pin" on my own square
  stays designed. A station is on whenever it runs.
- **A crowd is bounded**: the nearest 24 are drawn and the screen says how many
  more it hears. The locate engine holds at most 32.
- **The CLI sees the same square**: `voidhormiga-cli --json --allow-effects=plaza-near
  effect plaza-near [seconds] json` prints who is near, their kind, look,
  distance and uncertainty, and the distances between the others.
- **The desktop stand-in**: `HORMIGA_SIM_BEACON="listen:P;to:P1,P2;rssi:dBm"`
  makes the loopback radio send beacons as datagrams on 127.0.0.1, so three
  processes on one computer stand in a square (the e2e test, and the phone
  harness on a desktop).
- **"Local" still cannot be proven by the radio**: signal strength is not
  distance, and a relay can make a far phone look near. §4's moment stays what
  proves it.
- **iOS has no radio yet**, as before.

**What changed from 2026-12-09, and what it costs.** The card is broadcast,
not fetched: a phone that only listens learns the names and looks around it
without connecting, which is what the author asked the plaza to be. The session
id lasts for one opening of the app, not a minute, so a listener can follow a
phone **for as long as the app is open** (the red team's finding stands for
that span), and cannot link two openings. The throwaway X-Wing key, the
silent recognition between people who know each other, and the one-connection
rule are not built: the plaza no longer connects at all. Whether to rotate the
session id within an opening is Q210.

**Stations on the plaza.** A station runs in the background, so it is
visible **whenever it runs** (Q182: *"servers should be visible too, but like,
maybe they don't get an avatar? or they get a weird box avatar"*). It is drawn
as a **box figure**, a cube with a face that its owner may customize, and never
as a person. A station is usually far away, so it does not stand in the
square: it has its own row, *servers you reach*. Its card shows its tier
(§9), which of my databases it carries and with what right, how it is reached
now (LAN, tunnel, Reticulum), and its pq pin as a pattern. The card and the
row are not built; the box is (2026-12-18, `render/avatar.hpp`): a crate on a
rounded square, its proportions, vents, mast and light grown from the
station's fingerprint, and the Sharing tab draws it. Since 2026-12-20 a station
near enough to hear stands in the square as its box, and its card says what it
is and its tier.

# 4. Giving a tag: one moment, face to face (designed, not built)

The ordeal the author named is verifying people. Plaza puts all of it in one
moment and never asks again:

1. I tap a person on the plaza and choose a tag (or make one). **Before
   anything is sent, my phone shows what the gift opens**: *"with 'family',
   they could open 14 databases here, 9 with edit"*
   (`voidhormiga-cli plaza give ... --dry-run` says the same today).
2. Our phones open a **protocol-3 session** over Bluetooth, or over the LAN when
   we share one: the post-quantum handshake built 2026-12-08, each side proving
   its X-Wing key by decapsulation.
3. **Both screens show the same 6-character code**, the committed code that
   handshake already makes, and **both people confirm**: I look at their
   screen and they look at mine. This binds the key on my phone to the person
   in front of me. It defeats a man in the middle, because the code is
   committed before either side can steer it, so a man in the middle gets one
   guess in about a billion. It defeats a relay, because a relay's far end is
   not standing there holding a phone that shows my code. It defeats a
   look-alike: if I tapped the copy of my coworker, my real coworker's phone
   shows no code at all. **One attempt per moment**: a mismatch ends the
   session, and that card cannot ask again for an hour.
4. In that session my phone sends the **gift**: my label for them, the
   colour, the tag's epoch, and a **token** =
   `crypto_auth(tag key, "hormiga-bestowal-v1|" tag_id "|" their pin "|" epoch)`.
   The tag key is derived one way from my X-Wing seed: BLAKE2b keyed by the seed
   gives a master, and BLAKE2b keyed by the master and the tag id gives the
   tag's key (`sync/plaza_token.cpp`, built and tested). It is symmetric, so it
   stands under the ruling that elliptic curves are padding.
5. Their phone keeps it (`plaza_given`) and shows *"you were given 'trusted'"*.
   My phone pins their key in a `plaza_gift`. **From then on we never compare
   codes again**: every later connection proves the same pins, silently.

**What the token is for.** My own phone needs no token; it has the book. The
token lets someone **acting for me** check a gift while my phone is asleep.
A station never holds a tag key, because whoever holds one can mint gifts
for anyone (the red team's finding). It holds an **allowlist of
BLAKE2b-256(token)**, one entry per (tag, pin, epoch) it serves, pushed by
my phone. A presented token is hashed and looked up, and checked against the
pin the channel proved. So a station can check a gift but cannot make one, and
a copied token is useless to anyone who cannot be that pin. Taking a tag back
removes the entry; moving a tag's epoch on (`plaza tag retire`) empties the
tag's entries and revokes every token of it at once.

**What the receiver sees**: the giver's label (the author: "Mark sees he was
bestowed 'trusted'"). **What everyone else sees: nothing**, not even a count.
Gifts never touch the open plaza (Q183).

**What this cannot do**: anyone who has my X-Wing seed *is* me, to every peer
and station that pinned me. They pass every handshake, derive every tag key,
and mint any gift. Today the seed is a file in the profile folder, owner-only,
unsealed by the author's earlier instruction (no password yet,
[LAN sharing](/concepts/platform/lan-sharing.md) §1). Sealing it, and a way to
**retire a pin** (a new key, re-bound in a face-to-face moment, with every tag I
made retired at once), are the answers. Neither is built.

# 5. Access: what a right means, and what it cannot mean

When a tagged person is reachable, my device resolves the book for their pin.
For each database the book opens to them that they do not have yet, it
**offers** it: the existing join, with my side's approval already given by the
grant. (Designed, not built: today a join still starts from the joiner.)

**The receiver takes a database once, by hand.** The first time a database
arrives from someone, it shows on their Databases page as *offered*, with
who it is from, its size and its station lines, and one tap takes it. Then its
updates flow by themselves. The red team's finding: a grant that pushes
databases with no tap on the other side fills a phone with whatever a giver
chooses. The exception is mutual: a database from someone I have also given a
tag to arrives without asking.

**`*` does not include databases made later, unless the grant says so**
(Q190, answered: *"It shouldn't. however, i guess there could be an option"*).
In the Allomone policy (§11) both fall out of how a rule is written.

**5a. View, as the author defined it (built 2026-12-09).** *"'view only' still
gets the whole database and the keys and stuff. However, hormiga will just not
permit the user to SEND the database to anyone easily."* So:

- **The sharer's book decides the joiner's right.** When a join is approved,
  the sharing device resolves its book for the joiner's **proven** pin (the
  X-Wing key the handshake decapsulated, never a claimed one) and this
  database's file name. When the book says nothing, the right is share: a join
  approved by comparing the code is today's full membership. A sharer never
  gives more than it holds (`plaza::join_right`). The welcome carries the
  right.
- **Below share, the vault stays with the sharer.** The database's vault (its
  deploy tokens and API keys) used to go to every joiner. Now it goes only
  with share: *"no api keys or anything"*.
- **The joiner's device records what it holds**: a `right` file in the
  database's keyring (`app/plaza_device.cpp`), written when the joined
  database opens. No file means share (the device's own databases, and
  everything joined before this). A file that says something unknown means
  view: a garbled record fails closed.
- **Every path that passes a database on asks first**: hosting a share
  (`start_sharing`), granting it in the book (`plaza grant`; `*` leaves such
  databases out), and the phone's *Send a copy*. Below share each refuses
  with the same sentence. `plaza databases` shows what this device holds.
  A station adopting a database is not gated: it is its owner's own always-on
  member, not a new person.
- `tests/plaza_join_e2e.sh` runs it for real: the sharer gives a volunteer a
  tag that opens the database with view, the volunteer joins and is told view,
  a friend the book does not name joins with share, and the volunteer's
  device refuses to host the database again.

**What this cannot do, and the author said so first**: a `.miga` can be
copied and sent outside Hormiga, and Hormiga is open source, so a modified
build skips every refusal. *"we can't just 'encrypt it' and we don't want a
miga file to only be opened if another person is on the network"*, and no
central server holds secure information. The rest is research, shared with
Void Palabra, and must not change what a `.miga` is: 5b to 5d.

**5b. Edit.** Today every member holds the room key and any member's change
merges, so a viewer's app could send changes. **First, at the first hop, by
role (buildable now)**: every link proves a pin and every member row has a
`role`, so an editor's device and a station drop changes arriving from a
viewer's pin and refuse a new member row from anyone who is not a sharer. A
dishonest editor could still pass a viewer's changes on as their own. **Then
signatures**: with a post-quantum signature (Q191, §10), each change carries
its author's signature, and **every** peer and station drops a change whose
author lacks edit. A shared editor MAC key was the alternative, and it lets
any editor forge another; signatures are the better answer if mldsa-native is
vendored. Not built.

**The third red team (2026-12-09) put an order on it**:

- **Member rows come first.** A signed change is checked against its
  author's member row, so a row anyone can write proves nothing: a station or
  a modified peer that supplies a row for a key it just made gets edit for
  that key. **A member row must itself be signed** by someone holding share,
  in a chain that starts where signing starts (the cut-over), and a row that
  arrives unsigned is never fetched and trusted to check a change. The pin
  is recomputed from the row's keys, never read from it. The same hole lets
  any member mint an `online-view` row (5c), so this comes before both.
- **A removed member must not choose an old past.** A change that names old
  parents, or none, and an old grant, would pass a check that asks only
  whether a removal lies in its own ancestry. So a change must name the
  current head of the member chain it was written under, and a check refuses
  a change under a grant the chain has since revoked.

**5c. Online-only view (designed, Q192).** The author's idea: *"the person
looses access to the file once they loose connection"*, assuming the database
has at least one station; a disconnected copy gets no new information. The
first design kept the room key in the viewer's memory only. **The red team
broke it**: a modified client keeps what it is handed, so one viewer can pass
every new key to someone who was removed, and two viewers together defeat
revocation. So **an online viewer never holds the room key**. The author
approved it (*"sure, if you can make it work"*), and the third swarm settled
how:

- **A right below view**: none < **online view** < view < edit < share. A tag
  can grant it like any other; it can never cause a welcome that carries the
  room key, a `.miga` or the vault.
- **Admission by pin, not by room.** The room key seals only presence,
  beacons, room proofs and member proofs; the data itself travels inside each
  link's own protocol-3 stream. So a serving peer (a station, or an editor
  with a station line) admits a viewer by the X-Wing key the handshake proved
  and a member row for that pin with role `online-view`. No room proof is
  asked for, and none could be given.
- **What it is sent**: a snapshot, then each change as it lands, into memory
  only. The viewer stores the database's name and its station lines, never a
  rune. The page says *Online only: this disappears when you go offline*,
  and offers nothing that edits or sends.
- **What the serving peer accepts from it**: ping, resume and close. Anything
  else (a change, a join, a member row) closes the link and is noted. The
  viewer's own app hiding the edit buttons is a courtesy; this is the rule.
- **Revoking** deletes the member row and closes that pin's live links.
  Nothing to rotate: the viewer was never given a key. A station that has not
  yet seen the deletion can still serve until it does.
- **Cost**: a session per live viewer (a bounded send queue, no disk), one
  seal per change per viewer, one snapshot per new session, capped. Nothing
  scales with the database except the first snapshot.

What it still cannot do: an online viewer keeps and passes on whatever it was
shown. What it does do: nothing written after its access ended, or while it
was offline, reaches it, and it never holds a key to hand anyone. On a plane,
an honest viewer has nothing to read; the page says so plainly. Rotation
(Q80) is still owed, but to full members, not to online viewers.

The red team on this design added three things. The page must never say *no
copy*: it says *not stored by Hormiga*, because a modified viewer writes down
whatever it is shown. An `online-view` row must be signed by a share holder
before any station honours it (5b). And revocation is eventual across
stations: a lagging station serves a removed viewer until the removal
reaches it, so a station refuses to serve online view when its copy of the
member rows is older than a bound it can state.

**Rotation, when it is built (Q80)**: the first design settled two
rotations at once by *smallest rotation id wins*. The red team showed that
id can be ground offline for free (the signature is not part of it), so one
share holder would win every contest, including the one that removes them.
Rotations form a chain instead: each names the one before it, and a fork is
settled by co-signatures of the other share holders, never by a hash
value.

**5d. Noticing odd behaviour (designed, Q195).** The author: *"maybe instead
of trying to just prevent someone from stealing the data, we could try and
track 'odd behavior' and notify the network"*, knowing a detector is evaded
once its rules are known. What the swarm and its red team found:

- **Useful even when evadable**: one pin proving from two places at once (a
  copied identity); bulk pulls of whole histories; a pin asking for databases
  it was never given. A station sees these without reading content.
- **Weak**: invisible marks in each recipient's copy (fingerprinting codes,
  Tardos and Boneh-Shaw). A modified client deletes them, and two recipients
  comparing copies find them. At best a tripwire for the careless.
- **Dangerous if trusted**: a report. Without a signature any member can forge
  one naming anyone. So a report goes sealed to the database's sharers, never
  to the plaza, names its reporter, and is a tip, never a sanction. Nothing
  automatic follows one. A roaming phone, a VPN or two devices look like a
  clone, so a single signal decides nothing.

**A station is not nosy** (Q195, answered: *"a server is also contributing to
reticulum a bit. therefore, it can't be too nosy now can it?"*). A station
carries two kinds of traffic, and they get two rules:

- **What it relays for strangers** (it is a Reticulum transport node): only
  the routing state Reticulum itself keeps and expires, plus whole-station
  totals (bytes, drops) kept per minute for an hour and per hour for a week,
  then deleted. Never a destination, an announce, a payload, or a history of
  any one device. No detector ever looks at this traffic.
- **What it holds as a member** of a database that opted in: counts per
  member pin (minutes present, sync exchanges, bytes, conflicts, how far
  behind), never content, kept per minute for a day, per hour for a month,
  per day for a year. Totals are shown to the database's members, each member
  sees their own, and sharers see everyone's. Counts never decide access.
- **Odd behaviour is said the way Void Chisme says it**: a device outside
  *its own* usual rhythm, compared with its own past, never a verdict
  ([Void Chisme](/concepts/projects/void-chisme.md)).
- **It is written down the way Void Verguenza keeps standing**: an
  observation signed by the station (the hybrid, §10) into the database,
  naming the station, the measure, what was seen and what was expected. The
  person it is about can see who said it and answer. It feeds a readout
  people can look at, never a rule that acts by itself
  ([Void Verguenza](/concepts/projects/void-verguenza.md)).
- **`server doctor` and `server guide` say so**, in plain words: the station
  relays sealed traffic for other people and keeps no history of who used
  the network, except for the databases it is a member of, where it counts
  activity for their health and shows those counts to their members.

**The first rule already holds**, checked 2026-12-09: Void Palabra builds
microReticulum with its three disk stores off (paths, known destinations, the
packet hash list), so a station's routing state lives in memory and is gone
on restart. Reticulum's own log prints errors only, and the transit writes
whole-station totals once a minute (`status.json`, and the journal). `server
doctor` now says so in one line (`privacy.transit`), worded as it is today.
The retention schedule for those totals, the member counts, and the signed
observations are not built.

The red team on this design: a member's modified client can make traffic
look odd, so a station counts only what it measured itself on links that
pin proved, and one observation moves nothing without a person reading it.
And whoever runs the machine can read what the station writes down, so the
member counts must be the least that serves health, and the privacy notice
must say that the operator can see them.

**A database with several sharers** (a club with three admins) has several
books. Each sharer's book governs only what that sharer gives, so the union of
their grants is what happens (Q185).

# 6. The book and a person's other devices

A person's laptop and phone are one person. Since tag keys derive from the
X-Wing seed and a profile moves whole between a person's devices
(`profile::take_person`), both compute the same tag keys. **The book itself
should follow the person**: lean, it becomes a replica the person's own devices
sync like any database, under a room key only they hold (Q186). Until then, a
book is one device's.

# 7. The ladder: station, then LAN, then Bluetooth (designed, not built)

The author's order is now the rule for every database on a device:

1. **A station**: on the internet, always on, and the most reliable node. Dialled
   from its station line (`host:port key pq=<pin>`, pinned since 2026-12-08).
2. **The local LAN**: the beacon and the direct link, as built.
3. **Bluetooth**: the radio, as built for rooms, and slow.

`maiz::Network` already carries a member over whichever link is up and lets an
idle one take over. The ladder adds a **rank** (since 2026-12-19 by measured tier first, then
by kind of link: [reliability](/concepts/platform/reliability.md) §6): when a better path appears,
traffic moves to it, and the person sees nothing change. A database with no
station is shown as such, because that is the one thing a person can fix.

**"Pointing a person to a server"**: when access is granted (§5), the offer of
a database includes its station lines, pq pins included, inside the protocol-3
session. The receiver's phone reaches the station from then on, even when the
giver is far away and asleep. This is what makes sharing seamless after the
first moment.

**A station line is a proposal, never a silent redirect** (the red team: a
hostile giver's line would carry a database's whole traffic to a node of their
choosing, forever). Lines arrive with the offer and are shown on it: *"lives at
this station, pattern ..."*. Taking the database takes them, and each can be
removed with one tap. A known station whose pq pin changes is refused until
someone confirms it face to face. Serving a database never makes a station an
editor: write keys go only to pins a person named.

**When a station dies** (its owner stopped paying, say), no database lived
only there: every member holds a replica ([collaboration](/concepts/platform/collaboration.md)).
The page shows the station as gone and the database as still here, and offers
the stations other members know.

# 8. The pages

Phone first, finger-sized, within the safe area
([the author's phone](/concepts/sections/mobile.md)). Since 2026-12-20,
Hormiga Plaza has four places (Q202, answered: *"1 left, Plaza, 1 right"*):
**Profile** on the bar's left, **Plaza** the locked centre button (Material's
`all_out`, drawn: the author, *"plaza is the central button, not the hormiga
button"*), **Databases** on the right, and **Settings** a gear on the app bar.
The bar is fixed in Hormiga Plaza; the full app keeps the Hormiga button and
its arrangeable bar, and its Plaza screen is the same square.

| page | what it shows | what it dispatches |
|---|---|---|
| **Plaza** (the square) | me in the middle, everyone near as figures with their names above, stations as boxes; drag to move, zoom, a button back to me (*"take inspiration from the Mii menu"*) | nothing: who is around is the radio's, not the database's |
| **A card** (tap a figure) | the figure, large; the kind of device (phone, tablet, laptop, computer, station) and its tier when it serves; *right next to you* … *at the edge of hearing*; then their pin typed from what they read out, the tags I gave them, one tap to give another, and a new tag made and given at once, public or only mine | `plaza give`, `plaza take-back`, `plaza tag new [--local]` |
| **Tags** (the square's tag button) | my pin as words and pattern; my tags, each with who holds it and what it opens; tags given to me | `plaza tag new`, `grant`, `ungrant`, `give`, `take-back` |
| **Profile** | the **maker** (a big figure, then each part as a row of figures to tap: head, shirt, pattern, pattern colour; *Surprise me*; *Back to my own*), the device's kind on the plaza, username, colour, a picture for where people work together, my pin as words | profile changes (not commands: a profile is the device's, not a database's) |
| **Databases** | the databases on this device and how the open one is shared (two sides, the second is Migos); **whether the open one has a station**, and what this device has seen of it | transfers, adding a station line |
| **Settings** | files from others, this device, *Something wrong?*, and **Advanced** closed: arranging the bar (the full app), the profile this phone's Hormiga apps share, and **log out** (the author: *"logging out should be hidden in an advance settings tab"*). No dark mode toggle (*"no dark mode for now"*); the theme code stays | — |

**The figure** (Q209, adopted): head and shoulders, a patterned shirt
(`render/avatar.hpp`, `domain/look.hpp`). The look is five bytes, versioned
(version, head 0–7, shirt 0–11, pattern 0–7, pattern colour 0–11), kept as ten
hex in the profile and paged on the beacon; a person who never chose gets one
grown from their pin. Six skin tones and two that are no one's. The same bytes
can be drawn otherwise later (a 3D character, perhaps with Void Squid) without
anyone choosing again. The ant stays as the app's emblem. The CLI makes the
same figure: `plaza look set head= shirt= pattern= pattern-color=`, `plaza look
reset`, `plaza device phone|tablet|laptop|desktop|auto`.

**The pin as words** (Q204, answered: one list for all). A pin is 128 bits and
public, so it can be easy to say: **twelve words** from the BIP39 English list
(2048 words, vendored with its MIT licence), with a four-bit check, shown in
three groups of four (`sync/pin_words.hpp`). Typing accepts each word's first
four letters, and still the 32 hex. A swipe pattern was weighed and set aside:
about eighteen bits cannot stand for a pin. The handshake's six-letter code is
also shown as three words. `plaza pin` prints the words, `plaza pin --hex` the
hex; `give`, `take-back` and `access` accept either.

**Two people called mark2424.** A name and a look can be copied. So every card
also draws the **pin as a pattern** (a few cells coloured from the pin's
bytes) once the pin is known, and a person I have given a tag to is marked as
such: their pin is in my book. A copy can match the name and the look but not
the pattern, and it cannot pass the handshake.

**Local tags** (the author, point 7: *"Some tags can be just for you, local and
not public"*): a tag made *only for me* is my own note on a person. It is never
sent and carries no token; it may still open databases here, since the book is
mine. Public tags stay the ones designed around.

# 9. Hormiga Server as a shell over any backend (designed, not built)

The station language already exists: `station.json`, with its tenants, sites,
profiles and transit, run by `voidhormiga-cli server`. What it lacks is a
**backend**: where the station runs. **The Cloudflare tunnel comes first**
(Q187, answered: *"its much cheaper"*).

**Stations come in sizes** (a size is a role, what a station offers; how
much it can be counted on is its measured tier, [reliability](/concepts/platform/reliability.md)) (the author: *"different levels of needs from a
server"*):

| tier | what it does | runs on |
|---|---|---|
| **reference point** | connects people: always reachable, relays sealed bytes between members, keeps nothing it can read | any old computer |
| **holder** | a member that never sleeps: keeps the databases (most `.miga` are small) | any computer, behind a tunnel or with a port |
| **large** | big storage, or compute, later | a rented machine or a bucket (AWS-class) |

| backend | what it is | what exists |
|---|---|---|
| `local` | this machine, with an open port or a forwarded one | everything today |
| `tunnel` | this machine behind NAT, reached through a Cloudflare tunnel; no port forwarding | the Cloudflare API client (`publish/cloudflare.cpp`) |
| `cloud` | a rented machine made from pasted provider credentials, then `server install` on it | AWS SigV4 on libsodium's HMAC, with no SDK (`publish/aws.cpp`) |
| `storage` | a rented bucket a station writes only sealed blobs to | S3 PUT/GET (`publish/aws.cpp`), the sealed backup |

**The tunnel, as designed** (facts checked against Cloudflare's pages on
2026-12-09):

- `cloudflared` runs on the station and dials out; nothing listens on the
  internet. A tunnel's public hostname carries **HTTP and WebSocket** to any
  client. Anything else needs Cloudflare's software on the client too, which a
  phone will not have. So **protocol 3 rides WebSocket binary frames**, one
  frame per message, to a local listener.
- **`wss://` on every public line, never a public `ws://`** (Q193, left to
  me and decided against the earlier lean). Plain HTTP to a tunnel is
  upgraded or redirected on many zones, and captive portals and carriers
  meddle with port 80, so a plain line would fail in the places people
  actually are. TLS comes from the operating system where it exists:
  `URLSessionWebSocketTask` on Apple, WinHTTP's WebSocket on Windows,
  `SSLSocket` with our framing on Android. Linux vendors a TLS library, last.
  **The TLS is still padding**: no certificate authority decides anything;
  the line's pq pin does, inside protocol 3. A line reads
  `wss://host/v3 pq=<pin>`.
- **Plain `ws://` only on the station's loopback**, between our listener and
  `cloudflared`, which ends TLS at Cloudflare's edge. The listener needs one
  SHA-1 for the WebSocket accept header, vendored public domain, and used
  for nothing else. The framing is ours and is framing only, never
  cryptography.
- **A quick tunnel** needs no account, but its hostname changes every time
  it starts, it has no uptime promise, and Cloudflare calls it a test tool.
  When the name changes, the station tells its members over a link they
  already trust (a station line proposal, §7). **A named tunnel** needs an
  account, a domain and a token, kept in the profile's vault.
- **What Cloudflare learns**: addresses, times, sizes and the hostname. Not
  content, not who is a member, not which database.
- `cloudflared` itself is downloaded at a pinned version and hash, never
  trusted for anything but carrying bytes.
- Verbs: `server tunnel quick|named|status|stop [--dry-run]`. Tests need no
  Cloudflare account: a WebSocket loopback first (phase 0), then a quick
  tunnel by hand and each platform's client through it, then a named tunnel
  with *Always use HTTPS* on.

Everywhere:

- **Credentials live in the profile's vault**, the one the Antfarm's logins
  already use (`credentials_key` v2 since 2026-12-08). Never in a `.miga`, a
  log or `station.json`, which names a credential only by its id.
- **Provisioning is a plan, then steps**, like `server plan` and `install`:
  idempotent, logged, with `--dry-run`.
- **A rented machine is a replica, never the only copy.** When it goes, nothing
  is lost (§7).

# 10. Post-quantum signatures (Q191: vendored 2026-12-09, nothing signs yet)

libsodium has no post-quantum signature, and every design above stops at the
same wall: who wrote a change (5b), who wrote a report (5d), whether a station
line or a release is genuine. The author pointed at **liboqs**. Its README:
*"WE DO NOT CURRENTLY RECOMMEND RELYING ON THIS LIBRARY IN A PRODUCTION
ENVIRONMENT OR TO PROTECT ANY SENSITIVE DATA"*; it is for research. Its ML-DSA
is **mldsa-native** (Post-Quantum Cryptography Alliance; Apache-2.0, ISC or
MIT; C90; checked by CBMC for undefined behaviour, its assembly proved correct
and constant-time; used by AWS-LC and Mbed TLS). The lean:

- vendor **mldsa-native alone**, as **ML-DSA-65** (public key 1952 bytes,
  signature 3309), never liboqs;
- **hybrid with Ed25519 as padding**: both signatures over the same labelled
  message, both must verify, 3374 bytes in all, inside Palabra's 8192-byte
  signature slot;
- a 32-byte signing seed in the profile beside the X-Wing seed;
- what it signs, in order: changes (so every peer enforces edit), station
  lines, reports, releases; then gifts any of the giver's stations can check
  without an allowlist. **The handshake stays KEM-only**: decapsulation
  already proves a key.

**Answered 2026-12-09** (*"yeah that should be fine"*) and built the same day:

- **mldsa-native v2.0.0** in `vendor/mldsa-native/` (its `mldsa/` directory
  and its licence), ML-DSA-65 only, portable C with no assembly, built as
  `hormiga_mldsa`. Its randomness is libsodium's `randombytes_buf` and its
  wipe is `sodium_memzero` (`src/sync/mldsa_config.h`), and its symbols carry
  the `hz_mldsa65_` prefix. v2.0.0 and not the newer v2.1.0, which was 13
  days old: a release that young has had no time to be wrong in public.
- **`src/sync/sign.hpp`** is the only door: `new_seed`, `public_of`, `sign`,
  `verify`, `pin_of`. One 32-byte seed gives both keys, each derived with
  BLAKE2b keyed by the seed over its own label. A signature carries a label
  (`change-v1`, `station-line-v1`, ...), so a signature over one kind of
  thing can never pass as another. Both halves must verify, always.
- **Every profile has a signing seed** (`profile.sign`, owner-only), made on
  first load, and `plaza me` shows its pin.
- `tests/sign_smoke.cpp` checks the library as built here against its own
  ML-DSA-65 known answers, then the hybrid: another label, message or key
  fails, and so does either half broken alone, or a signature mixing two
  keys' halves. On the development machine a signature takes about 2 ms and
  a check about 1 ms.

Ground rule 6 now reads *libsodium, plus mldsa-native for signatures*.
**Nothing signs yet**: the first user is signed changes (5b), then station
lines, observations (5d) and releases.

# 11. The policy as an Allomone script (designed, not built)

The author: *"this feels like a task for allomone language ... much more user
friendly in hormiga plaza. buttons and good ui/ux for things, not a scripting
language"*. [Allomone](/concepts/allomone/index.md) is derive-only:
scripts say what should be true, a lattice merge combines them, nothing runs in
an order. Access fits it:

- **Subjects** are (person, database) pairs: the pins in the book times the
  databases on this device. People times databases, never a database's
  contents.
- **`right`** is 0 to 4 (none, online view, view, edit, share) under the
  **Max** law: tags
  only add, and Max never conflicts. **`because`** collects the tags under
  **All**.
- **The trap**: under a combining law like Max, a broad rule's value is always
  an ingredient, so a sharper rule cannot lower it. **An exception belongs in
  the condition** (`not db "x"`), never in a second rule with a lower right.
- **Frozen versus *and new ones* falls out of the wording**: a rule that
  lists databases covers only those; a rule with exclusions covers every
  database the next derivation sees, including new ones.

```
when all then right 0
when has "family" and not db "personal.miga" and not db "love.miga" then right 3, because "family"
when has "partner" and db "love.miga" then right 3, because "partner"
when has "club" and db "CLUB.miga" then right 4, because "club"
when has "club_volunteer" and db "CLUB.miga" then right 2, because "club_volunteer"
```

The buttons write the script and read it back; a script a person wrote by hand
is shown read-only with its `because` list. A script is a rune in the book, so
changing it is a dispatcher command. The built C++ `resolve()` stays the
reference, and a test holds the two to the same answers. Allomone's write path
is not built and is not needed: deriving is enough.

# 12. What is built, and what is not

| piece | state |
|---|---|
| the book: tags, gifts, grants, given tags as dispatcher commands; resolution; refusals | **built 2026-12-09**, `domain/plaza.hpp`, `tests/plaza_smoke.cpp` |
| tag keys and tokens (symmetric, bound to tag, pin, epoch and giver) | **built**, `sync/plaza_token.cpp`, tested |
| `voidhormiga-cli plaza ...`, including `plaza databases`: per database, whether it reaches a station, its members, whom the book opens it to, and what this device holds | **built**, `main/plaza_verbs.cpp` |
| `voidhormiga-cli plaza search <text> [--tag]`: a card in every database on this device, by part of its name or by tag expression, capped per database and in all; each `.miga` only read, through an index of its own in the per-user cache (`rancho::cache_root("hormiga-search")`), built once and kept while the file is unchanged. The author: *"agents can also help with managing these files too. maybe plaza should have some helper tools for this for database searching"* | **built 2026-12-21**, `app/plaza_search.cpp`; test `hormiga_miga_cli`. Not yet: display text (Rancho indexes names and tags), and the same search in the app's Databases screen. A database never searched pays one pass over its file (a growing cost, the [infinite-dataset premise](/concepts/platform/frontier.md)): the name match itself reads the names of a mantle until it has enough |
| view (5a): the book decides a joiner's right, the vault stays below share, the right is recorded, hosting, granting and *Send a copy* refuse below share | **built 2026-12-09**, `app/plaza_device.cpp`, `tests/plaza_join_e2e.sh` |
| the open plaza on Bluetooth (Android) | **built 2026-12-20, untested on phones** (§3): the beacon and its pages (`domain/plaza_square.hpp`), `MaizRadio.java`'s advertising set and scan, Void Hammer's `beacon()`, Void Buzz's locate, the square and the card (`phone/phone_square.cpp`), `effect plaza-near`; tested on one computer over the loopback stand-in (`tests/plaza_near_e2e.sh`) |
| the plaza on iOS | designed; needs the CoreBluetooth radio (Void Maiz, Void Hammer) |
| stations as box figures | **built 2026-12-18** as a drawn crate on a rounded square, grown from the station's fingerprint (`render/avatar.hpp`); Sharing lists a database's stations and draws a station member as one. On the plaza itself, designed (§3) |
| a person's avatar | **built 2026-12-18**: without a picture, an ant on their colour; **since 2026-12-20 a person is a figure** (head, patterned shirt) with a look of five bytes, chosen in the Profile's maker or with `plaza look`, grown from the pin until chosen (§8) |
| the pin as words | **built 2026-12-20**: twelve BIP39 words, prefixes accepted, the hex still accepted; the join code as three words (§8) |
| local tags | **built 2026-12-20**: `plaza tag new --local`, "Only for me" on the phone (§8) |
| the giving moment over protocol 3 | designed (§4); the handshake and its code exist |
| grants acting on their own (the join by policy) | designed (§5) |
| edit at the first hop; then signed changes | designed (5b); signatures wait on Q191 |
| online-only view | designed (5c, Q192), after Q80 |
| odd-behaviour counts and sealed reports | designed (5d, Q195) |
| the ladder's rank | designed (§7) |
| **Hormiga Plaza, the app** (its own APK and desktop entry) and the **Plaza screen** in every Hormiga: my pin as text and pattern, tags I give (who holds each, what it opens, give by pin, take back, open and close), tags given to me | **built 2026-12-10**, `phone/phone_plaza.cpp`, the `plaza` flavour; changes go through `plaza::change_book`, the same commands as the CLI |
| online view as a right | **built 2026-12-10** as a right (none < online view < view < edit < share); a joiner with only online view is turned away until the live view is served |
| post-quantum signatures | **built 2026-12-10** (§10); nothing signs yet |
| Plaza as the hub of the device | **built 2026-12-18**, **rearranged 2026-12-20**: Profile, the square in the centre, Databases (its Sharing side is Migos), Settings as a gear (§8). Per-database facts beyond Migas's (where it came from, who gave it, which app opened it) are designed; whether the open one has a station is shown |
| `*` and databases made later (Q190) | **built 2026-12-18**: "every database" is written as the names here now (`plaza::freeze`); `*` stays only with "and any database made later" (`--and-new`) |
| backends, tunnel, provisioning | designed (§9, Q193) |
| the policy as Allomone | designed (§11) |
| Plaza as the hub on Apple | designed (§13); nothing built or tested on Apple |

# 13. Apple devices: Plaza as the hub there too (designed, Q194)

The author: *"on android we can have stuff in a shared folder, and the apps
can speak to each other on there. Apple doesn't make this so easy for us ...
many of our clients will be using apple devices (specifically iphones)"*.
Apple does give apps a shared place, under one condition: **every Hormiga app
ships under the same Apple developer team.** Then:

- **An App Group container** holds the databases, one folder every Hormiga app
  on that phone can open. Plaza manages it (Migas becomes Plaza's *Databases*
  page on every platform); Calendar, Maps and Notes open the same `.miga`
  files.
- **A keychain access group** holds the profile's secrets (the X-Wing and
  signing seeds). They never sit in the shared folder; the public card (name,
  colour, avatar, pins) does.
- **The lock rule.** iOS kills a suspended app that still holds a file or
  SQLite lock in a shared container (the crash code is `0xdead10cc`). So an
  app **closes every database when it leaves the screen**, holds no open
  handle between turns of its run loop, and finishes each write inside a
  background task. Only one app is on screen at a time, so there is never a
  second writer.
- **Telling the other apps**: after a write, the app bumps a generation number
  in a small state file in the container and posts a Darwin notification
  (which carries no payload). The others reread the state file and reopen what
  changed.
- **Finding peers on Wi-Fi**: Bonjour with a declared `_hormiga._tcp` service,
  which needs no special entitlement, where the UDP beacon would need Apple's
  multicast entitlement. Protocol 3 rides the TCP link as everywhere else.
- **Bluetooth**: an iPhone advertises a Plaza card only while Plaza is on
  screen; in the background iOS hides the service where Android cannot see it.
  That is already the rule (§3, Q182).
- **The station is what makes an iPhone sync while it sleeps.** Without one,
  two phones sync when both are open near each other, and not otherwise. That
  is local-first, and the Databases page says when a database has no station.

**If App Groups were ever unavailable**, each app becomes its own member with
its own copy and syncs only through peers and stations, which is what the
author foresaw. Nothing needs designing differently for that: it is today's
membership.

**Building it**: GitHub's macOS runners can build Hormiga for the iOS
simulator and run its tests for this public repository, so the first step
needs no Mac and no developer account. A real iPhone needs the developer
account (USD 99 a year) and is the author's call. The CoreBluetooth radio and
the Apple platform layer belong to Void Maiz and Void Hammer, so they are
upstream asks. Until then, **plan for Apple when developing**: nothing new may
assume a folder another app can watch, a background radio, or a broadcast
socket.

# Boundaries

- Plaza **never reaches the internet**. Stations carry databases, never
  plaza cards.
- A tag is **never a permission by itself**; only a grant opens anything.
- Policy **never lives inside a database**: a database never learns who
  tagged whom. A giver rune that arrives inside a database (a map shape, a
  layer, a document) bestows tags on runes in that database and nothing else.
  The book is a separate document, and nothing in a `.miga` can write to it.
- **Whole databases only**, by the author's ruling. Sharing part of a database
  is a later question, and the private runes stay on their device whatever
  the grant says.
- **libsodium only**: symmetric primitives and X-Wing. Classical keys are
  padding. mldsa-native for signatures is proposed (Q191), not decided.
- **No lock pretends to be one.** Every refusal of an honest client is called
  a refusal, and the pages say what a modified client can still do.
